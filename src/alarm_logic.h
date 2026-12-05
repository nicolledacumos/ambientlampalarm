#pragma once
#include <stdint.h>
#include <time.h>

// When the alarm sleeps, glows, rings and stops. Pure time rules: no hardware
// and no counters, so the answer is the same before and after a reboot.
namespace alarmLogic {

enum class Phase : uint8_t { Idle, Sunrise, Ringing, Snoozed, Expired };

struct Alarm {
  bool on = false;
  uint8_t days = 0x7F;                // bit 0 = Sunday
  uint16_t minuteOfDay = 7 * 60;      // local time
  uint16_t sunriseMin = 20;
};

// What must survive a reboot. An alarm is identified by its fire time (UTC).
struct Memory {
  int64_t armedAt = 0;                // alarms at or before this never ring
  int64_t dismissed = 0;
  int64_t snoozedAlarm = 0;
  int64_t snoozeUntil = 0;
  int32_t snoozes = 0;
  int32_t reserved = 0;               // no padding bytes, so memcmp works
};

struct Status {
  Phase phase = Phase::Idle;
  int64_t fireAt = 0;
  float progress = 0;                 // sunrise, 0-1
  int32_t ringSec = 0;                // since this bout of ringing began
};

Status evaluate(const Alarm& alarm, const Memory& memory, time_t now);
bool snooze(Memory& memory, const Status& status, time_t now);   // false if none left
void dismiss(Memory& memory, const Status& status);
time_t nextFire(const Alarm& alarm, const Memory& memory, time_t now);   // 0 = none in a week

// Divides every alarm duration, so a whole wake-up fits a demo. Not saved.
void setSpeed(int speed);
int speed();
inline int32_t scaled(int32_t seconds) { return seconds / speed(); }
}
