#include "alarm_logic.h"
#include "config.h"

namespace alarmLogic {

static int currentSpeed = 1;
void setSpeed(int s) { currentSpeed = s > 0 ? s : 1; }
int speed() { return currentSpeed; }

// The alarm's fire time on the local day `offset` days from now, or 0 if it
// doesn't ring that day. mktime() applies the daylight-saving rule.
static time_t fireOnDay(const Alarm& alarm, time_t now, int offset) {
  tm day;
  localtime_r(&now, &day);
  day.tm_mday += offset;
  day.tm_hour = alarm.minuteOfDay / 60;
  day.tm_min = alarm.minuteOfDay % 60;
  day.tm_sec = 0;
  day.tm_isdst = -1;
  const time_t t = mktime(&day);      // also normalises the date and weekday
  return alarm.days & (1 << day.tm_wday) ? t : 0;
}

// An armedAt well ahead of now was saved while the clock ran fast. Ignore it, or
// alarms would be silently skipped once the clock is corrected.
static bool alive(const Memory& m, time_t fireAt, time_t now) {
  const bool armed = fireAt > m.armedAt || m.armedAt > now + kRtcMaxStepSec;
  return fireAt > 0 && armed && fireAt != m.dismissed;
}

static int64_t snoozeEnd(const Memory& m, int64_t fireAt) {
  return m.snoozedAlarm == fireAt ? m.snoozeUntil : 0;
}

Status evaluate(const Alarm& alarm, const Memory& memory, time_t now) {
  Status s;
  if (!alarm.on) return s;

  const time_t sunriseSec = scaled(alarm.sunriseMin * 60);
  for (int offset = -1; offset <= 1; offset++) {
    const time_t fireAt = fireOnDay(alarm, now, offset);
    if (!alive(memory, fireAt, now)) continue;
    if (now < fireAt - sunriseSec || now >= fireAt + scaled(kAlarmForgetSec)) continue;

    s.fireAt = fireAt;
    const int64_t snoozedUntil = snoozeEnd(memory, fireAt);
    const int64_t ringStart = snoozedUntil > fireAt ? snoozedUntil : fireAt;
    if (now < snoozedUntil) {
      s.phase = Phase::Snoozed;
    } else if (now < fireAt) {
      s.phase = Phase::Sunrise;
      s.progress = 1 - float(fireAt - now) / sunriseSec;
    } else {
      s.ringSec = int32_t(now - ringStart);
      s.phase = s.ringSec < scaled(kRingMaxSec) ? Phase::Ringing : Phase::Expired;
    }
    return s;
  }
  return s;
}

bool snooze(Memory& memory, const Status& status, time_t now) {
  if (status.phase != Phase::Sunrise && status.phase != Phase::Ringing) return false;
  if (memory.snoozedAlarm != status.fireAt) {
    memory.snoozedAlarm = status.fireAt;
    memory.snoozes = 0;
  }
  if (memory.snoozes >= kSnoozeMax) return false;
  memory.snoozes++;
  memory.snoozeUntil = now + scaled(kSnoozeSec);
  return true;
}

void dismiss(Memory& memory, const Status& status) {
  if (status.phase != Phase::Idle) memory.dismissed = status.fireAt;
}

time_t nextFire(const Alarm& alarm, const Memory& memory, time_t now) {
  if (!alarm.on) return 0;
  for (int offset = 0; offset <= 7; offset++) {
    const time_t fireAt = fireOnDay(alarm, now, offset);
    if (fireAt > now && alive(memory, fireAt, now)) return fireAt;
  }
  return 0;
}

}  // namespace alarmLogic
