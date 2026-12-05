#pragma once
#include <stdint.h>

// Turns raw radar detections into a slow, reliable "occupied or empty". Pure
// logic with no hardware, so it can be tested on a computer.
namespace room {
enum class State : uint8_t { Unknown, Present, Empty };
enum class Change : uint8_t { None, BecameEmpty, BecameOccupied };

// Call every loop pass. Losing the radar restarts the empty timer.
Change update(bool radarConnected, bool detected, uint32_t nowMs);
void noteActivity(uint32_t nowMs);    // a touch proves someone is here
State state();
uint32_t quietForMs(uint32_t nowMs);  // time since anyone was seen
uint32_t emptyAfterMs();
void setFastTest(bool on);             // short empty time for bench tests and demos
bool fastTest();
}
