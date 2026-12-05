#pragma once
#include "alarm_logic.h"

// Choices and alarm memory, kept in flash. Written only when something changes.
namespace settings {
struct Quiet {                        // radar never turns the lamp on in here
  uint16_t startMin = 22 * 60;
  uint16_t endMin = 7 * 60;
};

void begin();
const alarmLogic::Alarm& alarm();
const Quiet& quiet();
alarmLogic::Memory& memory();         // change it, then call saveMemory()
bool save(const alarmLogic::Alarm& alarm, const Quiet& quiet, time_t now);   // false if invalid
void saveMemory();
}
