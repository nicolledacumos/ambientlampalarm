#pragma once
#include <stddef.h>
#include <stdint.h>
#include <time.h>

// DS3231 holding UTC. It sets the chip's own clock at boot and corrects it every
// minute, so one bad I2C read can't disturb an alarm. A clock that lost power
// stays invalid until it is set.
namespace clockRtc {
void begin();
void update(uint32_t nowMs);          // call every loop pass
bool now(time_t& utc);                // false if the time can't be trusted
bool local(tm& out);
bool setUtc(time_t utc);
bool setLocal(const char* iso8601);   // "2026-11-28T14:30:00"
void format(char* buf, size_t len);   // local "14:30:05" or "--:--:--"
}
