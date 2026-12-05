#include "lights.h"
#include <Arduino.h>
#include <FastLED.h>
#include "config.h"
#include "pins.h"

#ifndef DEV_POWER
#error "Choose a current limit for the external supply before building without DEV_POWER"
#endif

namespace lights {

static const CRGB kPalette[] = {
    CRGB(255, 140, 50),   // warm white
    CRGB(255, 90, 10),    // candle
    CRGB(255, 20, 0),     // red
    CRGB(255, 30, 70),    // rose
    CRGB(120, 30, 255),   // violet
    CRGB(20, 60, 255),    // blue
    CRGB(0, 160, 120),    // teal
};
static constexpr int kStops = sizeof kPalette / sizeof kPalette[0];
static const CRGB kDawnRed(255, 40, 0);

static CRGB leds[kLedCount];
static Scene scene = Scene::Lamp;
static uint32_t sceneStartMs = 0;
static Lamp lamp;
static float sunrise = 0;
static float shown[3] = {0, 0, 0};    // lamp colour now on the strip, eased toward the target
static CRGB flashColour;
static uint32_t flashStartMs = 0;
static bool flashing = false;

static CRGB scaled(CRGB colour, uint8_t level) {
  return colour.nscale8(level);       // plain scaling: the _video variant shifts hue when dim
}

static void drawLamp() {
  const int stop = (lamp.colour >> 8) % kStops;
  const CRGB colour = blend(kPalette[stop], kPalette[(stop + 1) % kStops], lamp.colour & 0xFF);
  const float scale = lamp.on ? lamp.level / 255.0f : 0;
  CRGB out;
  for (int i = 0; i < 3; i++) {
    const float target = colour[i] * scale;
    shown[i] += (target - shown[i]) * (lamp.slow ? kLampEaseSlow : kLampEase);
    if (fabsf(target - shown[i]) < 0.5f) shown[i] = target;
    out[i] = uint8_t(lroundf(shown[i]));
  }
  fill_solid(leds, kLedCount, out);
}

// Lowest current first: one walking pixel, then red, green, blue, dim white.
static void drawTest(uint32_t elapsedMs) {
  static const CRGB colours[] = {CRGB(255, 0, 0), CRGB(0, 255, 0), CRGB(0, 0, 255),
                                 CRGB(255, 255, 255)};
  const uint32_t walkMs = kLedCount * kTestWalkStepMs;
  const uint32_t t = elapsedMs % (walkMs + 4 * kTestColourMs);
  if (t < walkMs)
    leds[t / kTestWalkStepMs] = scaled(CRGB::White, kTestLevel);
  else
    fill_solid(leds, kLedCount, scaled(colours[(t - walkMs) / kTestColourMs], kTestLevel));
}

// progress 0-1. First light more LEDs at the minimum level, then brighten all
// of them by equal ratios, which looks even to the eye.
static void drawSunrise(float progress) {
  int litCount = kLedCount;
  float level = kSunriseMinLevel;
  if (progress < kSunriseFillFraction) {
    litCount = 1 + progress / kSunriseFillFraction * (kLedCount - 1);
  } else {
    const float ramp = (progress - kSunriseFillFraction) / (1 - kSunriseFillFraction);
    level *= powf(float(kSunriseMaxLevel) / kSunriseMinLevel, ramp);
  }
  const CRGB colour = blend(kDawnRed, kPalette[0], uint8_t(progress * 255));
  fill_solid(leds, litCount, scaled(colour, uint8_t(lroundf(level))));
}

static void drawRing(uint32_t elapsedMs, bool pulse) {
  float level = kRingLevel;
  if (pulse) level *= 0.55f + 0.45f * cosf(2 * PI * (elapsedMs % kRingPulseMs) / kRingPulseMs);
  fill_solid(leds, kLedCount, scaled(kPalette[0], uint8_t(lroundf(level))));
}

void setCurrentLimit(uint32_t milliamps) { FastLED.setMaxPowerInVoltsAndMilliamps(5, milliamps); }
void setSunrise(float progress) { sunrise = constrain(progress, 0.0f, 1.0f); }

void begin() {
  FastLED.addLeds<WS2812B, PIN_LED_DATA, GRB>(leds, kLedCount);
  FastLED.setDither(DISABLE_DITHER);  // dithering flickers visibly at 50 fps
  setCurrentLimit(kLedMaxMilliamps);
  FastLED.clear(true);                // the strip keeps its last frame across a reset
}

void setScene(Scene newScene, uint32_t nowMs) {
  scene = newScene;
  sceneStartMs = nowMs;
}

void setLamp(const Lamp& newLamp) { lamp = newLamp; }

void flash(uint8_t r, uint8_t g, uint8_t b, uint32_t nowMs) {
  flashColour = CRGB(r, g, b);
  flashStartMs = nowMs;
  flashing = true;
}

uint16_t paletteLength() { return kStops << 8; }

void update(uint32_t nowMs) {
  static uint32_t lastFrameMs = 0, lastShowMs = 0;
  static CRGB sent[kLedCount];
  if (nowMs - lastFrameMs < kLightFrameMs) return;
  lastFrameMs = nowMs;

  const uint32_t elapsedMs = nowMs - sceneStartMs;
  fill_solid(leds, kLedCount, CRGB::Black);
  switch (scene) {
    case Scene::Test:       drawTest(elapsedMs); break;
    case Scene::Sunrise:    drawSunrise(sunrise); break;
    case Scene::RingSteady: drawRing(elapsedMs, false); break;
    case Scene::RingPulse:  drawRing(elapsedMs, true); break;
    case Scene::Lamp:       drawLamp(); break;
  }
  if (flashing && nowMs - flashStartMs >= kFlashMs) flashing = false;
  if (flashing) fill_solid(leds, kLedCount, flashColour);

  // Send changes at once. Otherwise refresh slowly, so a glitched pixel heals.
  const bool changed = memcmp(sent, leds, sizeof leds) != 0;
  if (!changed && nowMs - lastShowMs < kLightRefreshMs) return;
  lastShowMs = nowMs;
  memcpy(sent, leds, sizeof leds);
  FastLED.show();
}

}  // namespace lights
