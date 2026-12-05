#include "touch_probe.h"
#include <Arduino.h>
#include "config.h"
#include "touch_buttons.h"

namespace touchProbe {

using touchButtons::kPads;

struct Stats {
  uint32_t n = 0;
  float sum = 0;
  int32_t lo = INT32_MAX, hi = INT32_MIN;
  void add(int32_t v) {
    n++;
    sum += v;
    lo = min(lo, v);
    hi = max(hi, v);
  }
  float mean() const { return n ? sum / n : 0; }
};

// Phases alternate: hands off, touch pad 1, hands off, touch pad 2, ...
static constexpr int kPhases = 2 * kPads + 1;
static int phase = -1;                // -1 = idle
static uint32_t phaseStartMs = 0;
static Stats idle[kPads];
static Stats touched[kPads][kPads];   // [pad asked for][pad recorded]

static void announce() {
  if (phase % 2) Serial.printf("TEST %d/%d: >>> TOUCH PAD %d only, and hold\n", phase + 1, kPhases, phase / 2 + 1);
  else Serial.printf("TEST %d/%d: HANDS OFF\n", phase + 1, kPhases);
}

static void report() {
  for (int p = 0; p < kPads; p++)
    Serial.printf("IDLE pad %d: mean %.0f, min %ld, max %ld\n", p + 1, idle[p].mean(),
                  (long)idle[p].lo, (long)idle[p].hi);
  Serial.println("DROP from idle, % (mean, smallest-largest). Rows: pad touched. Columns: pad recorded");
  for (int t = 0; t < kPads; t++) {
    Serial.printf("touch %d:", t + 1);
    for (int p = 0; p < kPads; p++) {
      const float base = idle[p].mean();
      const Stats& s = touched[t][p];
      Serial.printf("   pad %d %5.1f (%.1f-%.1f)", p + 1, 100 * (1 - s.mean() / base),
                    100 * (1 - s.hi / base), 100 * (1 - s.lo / base));
    }
    Serial.println();
  }
  Serial.println("TEST done");
}

void start(uint32_t nowMs) {
  if (running()) {
    Serial.println("Test already running");
    return;
  }
  for (Stats& s : idle) s = Stats();
  for (auto& row : touched)
    for (Stats& s : row) s = Stats();
  phase = 0;
  phaseStartMs = nowMs;
  announce();
}

bool running() { return phase >= 0; }

void update(uint32_t nowMs) {
  static uint32_t lastMs = 0;
  if (!running() || nowMs - lastMs < kTouchSampleMs) return;
  lastMs = nowMs;

  const uint32_t elapsedMs = nowMs - phaseStartMs;
  if (elapsedMs >= kTouchPhaseMs) {
    phaseStartMs = nowMs;
    if (++phase < kPhases) return announce();
    phase = -1;
    report();
  } else if (elapsedMs >= kTouchSettleMs) {   // skip the human reaction time
    for (int p = 0; p < kPads; p++)
      (phase % 2 ? touched[phase / 2][p] : idle[p]).add(touchButtons::value(p));
  }
}

}  // namespace touchProbe
