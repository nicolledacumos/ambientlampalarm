#pragma once
#include <stdint.h>

// HLK-LD2410 radar over UART.
namespace presenceRadar {
void begin();
void update(uint32_t nowMs);          // call every loop pass: parses incoming frames
bool connected(uint32_t nowMs);
bool detected();                      // moving or still target in the last frame
void printStatus(uint32_t nowMs);
void toggleLog();                     // CSV every kRadarLogMs
}
