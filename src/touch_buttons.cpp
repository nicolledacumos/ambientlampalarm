#include "touch_buttons.h"
#include <Arduino.h>
#include "config.h"
#include "pins.h"

namespace touchButtons {

static_assert(sizeof kTouchPins / sizeof kTouchPins[0] == kPads, "one pin per pad");

struct Pad {
  int32_t recent[3] = {0, 0, 0};
  uint8_t recentIdx = 0;
  int32_t raw = 0;
  int32_t value = 0;
  float baseline = 0;
  float drop = 0;                     // fall below baseline, 0-1. 0 while faulty or calibrating
  int calSamples = 0;
  int above = 0;                      // consecutive samples well above baseline
  int disagree = 0;                   // consecutive samples that contradict `pressed`
  bool pressed = false;
  bool holding = false;
  bool low = false;                   // below the release line
  bool fault = false;
  uint32_t pressedAtMs = 0;
  uint32_t lowSinceMs = 0;
};
static Pad pads[kPads];
static bool streaming = false;        // raw CSV for measuring noise

// Small ring buffer: events wait here until the controller takes them.
static constexpr uint8_t kQueue = 8;
static Event queue[kQueue];
static uint8_t head = 0, tail = 0;

static void push(uint8_t pad, Gesture gesture) {
  const uint8_t nextTail = (tail + 1) % kQueue;
  if (nextTail == head) return;       // full: drop the newest
  queue[tail] = {pad, gesture};
  tail = nextTail;
}

bool next(Event& out) {
  if (head == tail) return false;
  out = queue[head];
  head = (head + 1) % kQueue;
  return true;
}

static bool combo = false;            // two or more pads were down: single gestures wait

static void endHold(int i) {
  if (pads[i].holding) push(i, Gesture::HoldEnd);
  pads[i].holding = false;
}

static void setPressed(int i, bool pressed, uint32_t nowMs) {
  Pad& p = pads[i];
  if (p.pressed == pressed) return;
  p.pressed = pressed;
  p.disagree = 0;
  if (pressed) {
    p.pressedAtMs = nowMs;
  } else if (p.holding) {
    endHold(i);
  } else if (!combo && !p.fault) {
    push(i, Gesture::Tap);
  }
}

// Median of 3 removes single-sample spikes.
static int32_t median3(const int32_t v[3]) {
  return max(min(v[0], v[1]), min(max(v[0], v[1]), v[2]));
}

// Reads one pad and measures its drop.
static void samplePad(int i, uint32_t nowMs) {
  Pad& p = pads[i];
  p.drop = 0;
  const int32_t raw = p.raw = int32_t(touchRead(kTouchPins[i]));

  // Touch reads LOW on this chip, so a short or failed read would look like a
  // press. Treat it as a fault: never a press.
  p.fault = raw < kTouchMinValid;
  if (p.fault) {
    p.low = false;
    setPressed(i, false, nowMs);
    return;
  }

  p.recent[p.recentIdx] = raw;
  p.recentIdx = (p.recentIdx + 1) % 3;
  p.value = median3(p.recent);

  if (p.calSamples < kTouchCalSamples) {            // startup: settle, then average. Hands off
    const int n = ++p.calSamples - kTouchWarmupSamples;
    if (n > 0) p.baseline += (p.value - p.baseline) / n;
    return;
  }

  p.drop = 1 - p.value / p.baseline;
}

// How far a pad has fallen, in units of its own press line (1 = just pressed).
static float strength(int i) { return pads[i].drop / kTouchPressDrop[i]; }

// Debounced press state. Touching one pad also lowers its neighbours, so a pad
// must be near the strongest pad, or far enough past its own line (a grip).
static void updatePress(int i, float strongest, uint32_t nowMs) {
  Pad& p = pads[i];
  const float cutoff = p.pressed ? kTouchReleaseDrop[i] : kTouchPressDrop[i];
  const bool ownTouch = strength(i) >= kTouchDominance * strongest || strength(i) >= kTouchSure;
  const bool want = p.drop > cutoff && ownTouch;
  p.disagree = want != p.pressed ? p.disagree + 1 : 0;
  if (p.disagree >= kTouchDebounceSamples) setPressed(i, want, nowMs);
}

// Baseline: follows the average reading over a few seconds, so noise can't lift
// it to its peaks. Jumps up only after staying well above it (a finger lifted
// during startup), never for the brief spike a landing finger causes.
// Frozen below the release line. If it stays low too long the pad itself has
// changed, so start over.
static void updateBaseline(int i, uint32_t nowMs) {
  Pad& p = pads[i];
  if (p.fault || p.calSamples < kTouchCalSamples) return;
  if (p.drop <= kTouchReleaseDrop[i]) {
    p.low = false;
    p.above = p.drop < -kTouchRiseBand ? p.above + 1 : 0;
    const bool risen = p.above >= kTouchRiseSamples;
    p.baseline += (risen ? kTouchRiseAlpha : kTouchDriftAlpha) * (p.value - p.baseline);
    return;
  }
  if (!p.low) p.lowSinceMs = nowMs;
  p.low = true;
  if (nowMs - p.lowSinceMs >= kTouchStuckMs) {
    p.baseline = p.value;
    p.low = false;
    setPressed(i, false, nowMs);
  }
}

static void findGestures(uint32_t nowMs) {
  static uint32_t allSinceMs = 0;
  static bool allDown = false, allFired = false;

  int down = 0;
  for (const Pad& p : pads) down += p.pressed;

  if (down >= 2 && !combo) {
    combo = true;
    for (int i = 0; i < kPads; i++) endHold(i);
  }
  if (!combo) {
    for (int i = 0; i < kPads; i++) {
      Pad& p = pads[i];
      if (p.pressed && !p.holding && nowMs - p.pressedAtMs >= kTouchHoldMs) {
        p.holding = true;
        push(i, Gesture::HoldBegin);
      }
    }
    return;
  }

  if (down < kPads) {
    allDown = false;
  } else if (!allDown) {
    allDown = true;
    allSinceMs = nowMs;
  } else if (!allFired && nowMs - allSinceMs >= kTouchAllHeldMs) {
    allFired = true;
    push(0, Gesture::AllHeld);
  }
  if (down == 0) combo = allFired = false;
}

void update(uint32_t nowMs) {
  static uint32_t lastMs = 0;
  if (nowMs - lastMs < kTouchSampleMs) return;
  lastMs = nowMs;
  float strongest = 0;
  for (int i = 0; i < kPads; i++) {
    samplePad(i, nowMs);
    strongest = max(strongest, strength(i));
  }
  for (int i = 0; i < kPads; i++) {
    if (!pads[i].fault) updatePress(i, strongest, nowMs);
    updateBaseline(i, nowMs);
  }
  findGestures(nowMs);
  if (streaming)
    Serial.printf("TOUCH,%lu,%ld,%ld,%ld,%.0f,%.0f,%.0f\n", (unsigned long)nowMs, (long)pads[0].raw,
                  (long)pads[1].raw, (long)pads[2].raw, pads[0].baseline, pads[1].baseline, pads[2].baseline);
}

int32_t value(int pad) { return pads[pad].value; }

void toggleStream() {
  streaming = !streaming;
  Serial.println(streaming ? "TOUCH,ms,raw1,raw2,raw3,base1,base2,base3" : "Touch stream off");
}

void printStatus() {
  for (int i = 0; i < kPads; i++) {
    const Pad& p = pads[i];
    Serial.printf("pad %d  gpio%d  value %ld  baseline %.0f  ratio %.2f%s%s\n", i + 1,
                  kTouchPins[i], (long)p.value, p.baseline,
                  p.baseline > 0 ? p.value / p.baseline : 0.0f, p.pressed ? "  PRESSED" : "",
                  p.fault ? "  FAULT" : "");
  }
}

}  // namespace touchButtons
