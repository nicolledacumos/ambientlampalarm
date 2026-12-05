#include "buzzer.h"
#include <Arduino.h>
#include "config.h"
#include "pins.h"

namespace buzzer {

struct Step {
  uint16_t hz;                        // 0 = rest
  uint16_t ms;
  uint16_t duty;                      // of 1023; a narrow pulse is quieter
};
struct Tune {
  const Step* steps;
  uint8_t count;
  bool repeat;
};

// One note, quiet, long, with long gaps. Ringing never gets louder.
static constexpr Step kChirp[] = {{1500, 150, 30}};
static constexpr Step kRing[]  = {{1500, 400, 30}, {0, 6000, 0}};
static constexpr Tune kTunes[] = {{nullptr, 0, false}, {kChirp, 1, false}, {kRing, 2, true}};
static_assert(sizeof kTunes / sizeof kTunes[0] == size_t(Pattern::Count), "one tune per pattern");

static const Tune* tune = &kTunes[0];
static uint8_t stepIdx = 0;
static uint32_t stepStartMs = 0;

static void sound(const Step& s) {
  if (s.hz) ledcChangeFrequency(PIN_BUZZER, s.hz, kBuzzerBits);
  ledcWrite(PIN_BUZZER, s.hz ? s.duty : 0);
}

void begin() {
  if (!ledcAttach(PIN_BUZZER, 2000, kBuzzerBits)) Serial.println("Buzzer PWM failed");
  ledcWrite(PIN_BUZZER, 0);
}

void play(Pattern pattern, uint32_t nowMs) {
  tune = &kTunes[size_t(pattern)];
  stepIdx = 0;
  stepStartMs = nowMs;
  if (tune->count) sound(tune->steps[0]);
  else ledcWrite(PIN_BUZZER, 0);
}

void update(uint32_t nowMs) {
  if (!tune->count || nowMs - stepStartMs < tune->steps[stepIdx].ms) return;
  stepStartMs = nowMs;
  if (++stepIdx >= tune->count) {
    if (!tune->repeat) return play(Pattern::Silent, nowMs);
    stepIdx = 0;
  }
  sound(tune->steps[stepIdx]);
}

}  // namespace buzzer
