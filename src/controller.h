#pragma once
#include <stdint.h>

// Decides what the lamp does. The only place that knows what each pad means.
// Priority: alarm, then lamp.
namespace controller {
void update(uint32_t nowMs);          // call every loop pass
void printStatus();
}
