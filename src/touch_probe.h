#pragma once
#include <stdint.h>

// Bench tool (serial C): touch each pad in turn while all three are recorded, so it
// shows both each pad's signal and how far a touch leaks into its neighbours.
namespace touchProbe {
void start(uint32_t nowMs);           // ignored while a test is running
void update(uint32_t nowMs);          // call every loop pass
bool running();                       // the controller ignores pads meanwhile
}
