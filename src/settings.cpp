#include "settings.h"
#include <Arduino.h>
#include <Preferences.h>

namespace settings {

using alarmLogic::Alarm;
using alarmLogic::Memory;

static constexpr int kMinutesPerDay = 24 * 60;
static Preferences prefs;
static Alarm savedAlarm;
static Quiet savedQuiet;
static Memory mem, storedMem;

const Alarm& alarm() { return savedAlarm; }
const Quiet& quiet() { return savedQuiet; }
Memory& memory() { return mem; }

static bool valid(const Alarm& a, const Quiet& q) {
  return a.minuteOfDay < kMinutesPerDay && a.days <= 0x7F && (!a.on || a.days) &&
         a.sunriseMin >= 1 && a.sunriseMin <= 60 && q.startMin < kMinutesPerDay &&
         q.endMin < kMinutesPerDay;
}

void begin() {
  if (!prefs.begin("lamp")) Serial.println("Settings unavailable: using defaults");
  Alarm a;
  Quiet q;
  a.on = prefs.getBool("on", a.on);
  a.days = prefs.getUChar("days", a.days);
  a.minuteOfDay = prefs.getUShort("time", a.minuteOfDay);
  a.sunriseMin = prefs.getUShort("sunrise", a.sunriseMin);
  q.startMin = prefs.getUShort("quietFrom", q.startMin);
  q.endMin = prefs.getUShort("quietTo", q.endMin);
  if (valid(a, q)) {
    savedAlarm = a;
    savedQuiet = q;
  }
  if (prefs.getBytesLength("memory") == sizeof mem) prefs.getBytes("memory", &mem, sizeof mem);
  storedMem = mem;
}

bool save(const Alarm& a, const Quiet& q, time_t now) {
  if (!valid(a, q)) return false;
  // Re-arm only when the alarm itself changed, so editing quiet hours can't
  // cancel an alarm that is ringing.
  const bool rearm = a.on != savedAlarm.on || a.days != savedAlarm.days ||
                     a.minuteOfDay != savedAlarm.minuteOfDay;
  savedAlarm = a;
  savedQuiet = q;
  prefs.putBool("on", a.on);          // Preferences skips values that are unchanged
  prefs.putUChar("days", a.days);
  prefs.putUShort("time", a.minuteOfDay);
  prefs.putUShort("sunrise", a.sunriseMin);
  prefs.putUShort("quietFrom", q.startMin);
  prefs.putUShort("quietTo", q.endMin);
  if (rearm) {
    mem.armedAt = now;
    saveMemory();
  }
  return true;
}

void saveMemory() {
  if (memcmp(&mem, &storedMem, sizeof mem) == 0) return;
  if (prefs.putBytes("memory", &mem, sizeof mem) == sizeof mem) storedMem = mem;
  else Serial.println("Alarm memory not saved");
}

}  // namespace settings
