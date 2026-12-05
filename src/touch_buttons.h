#pragma once
#include <stdint.h>

// Three capacitive pads turned into gestures. What a pad means is the
// controller's business. A pad is pressed when its reading falls
// kTouchPressDrop below its own slowly tracked untouched baseline.
namespace touchButtons {
constexpr int kPads = 3;              // order of kTouchPins

enum class Gesture : uint8_t { Tap, HoldBegin, HoldEnd, AllHeld };   // AllHeld ignores pad
struct Event {
  uint8_t pad;
  Gesture gesture;
};

void update(uint32_t nowMs);          // call every loop pass
bool next(Event& out);                // oldest waiting event, false if none
int32_t value(int pad);               // latest filtered reading
void toggleStream();                  // raw readings of all pads every sample, as CSV
void printStatus();
}
