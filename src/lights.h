#pragma once
#include <stdint.h>

// Draws the strip. Never decides what to show.
namespace lights {
enum class Scene : uint8_t { Lamp, Test, Sunrise, RingSteady, RingPulse };

struct Lamp {
  bool on = false;
  float level = 60;         // 0-255
  bool slow = false;        // fade gently instead of quickly
  uint16_t colour = 0;      // position on the looped palette, 256 per stop
};

void begin();               // clears the strip
void update(uint32_t nowMs);
void setScene(Scene scene, uint32_t nowMs);
void setLamp(const Lamp& lamp);
void setSunrise(float progress);              // 0-1, for Scene::Sunrise
void setCurrentLimit(uint32_t milliamps);
void flash(uint8_t r, uint8_t g, uint8_t b, uint32_t nowMs);   // brief signal over the scene
uint16_t paletteLength();   // in the same units as Lamp::colour
}
