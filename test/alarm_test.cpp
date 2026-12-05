// The alarm's time rules, including daylight saving and demo speed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include "alarm_logic.h"
#include "config.h"
using namespace alarmLogic;
int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL line %d  %s\n", __LINE__, #c); } } while (0)

time_t local(int y, int mo, int d, int h, int mi) {
  tm t = {};
  t.tm_year = y - 1900, t.tm_mon = mo - 1, t.tm_mday = d, t.tm_hour = h, t.tm_min = mi, t.tm_isdst = -1;
  return mktime(&t);
}

int main() {
  setenv("TZ", kTimeZone, 1);
  tzset();
  Alarm a;
  a.on = true;
  Memory m;
  auto phase = [&](time_t t) { return evaluate(a, m, t).phase; };
  const time_t f = local(2026, 12, 1, 7, 0);
  m.armedAt = f - 86400;

  // Sunrise, ring, give up, forget
  CHECK(phase(f - 1201) == Phase::Idle);
  CHECK(phase(f - 1200) == Phase::Sunrise);
  CHECK(phase(f) == Phase::Ringing);
  CHECK(evaluate(a, m, f + 300).ringSec == 300);
  CHECK(phase(f + 2700) == Phase::Expired);
  CHECK(phase(f + 7200) == Phase::Idle);
  CHECK(nextFire(a, m, f - 5) == f);
  CHECK(nextFire(a, m, f) == f + 86400);

  // Three snoozes survive a "reboot" (a copy of Memory), then no more
  time_t t = f + 100;
  for (int i = 0; i < 3; i++) {
    CHECK(snooze(m, evaluate(a, m, t), t));
    Memory rebooted;
    memcpy(&rebooted, &m, sizeof m);
    CHECK(evaluate(a, rebooted, t + 539).phase == Phase::Snoozed);
    CHECK(evaluate(a, rebooted, t + 540).phase == Phase::Ringing);
    t += 560;
  }
  CHECK(!snooze(m, evaluate(a, m, t), t));
  dismiss(m, evaluate(a, m, t));
  CHECK(phase(t) == Phase::Idle);
  CHECK(phase(f + 86400) == Phase::Ringing);   // tomorrow unaffected

  // Snoozed during sunrise: still rings at the alarm time
  const time_t g = f + 2 * 86400;
  CHECK(snooze(m, evaluate(a, m, g - 1000), g - 1000));
  CHECK(phase(g - 900) == Phase::Snoozed);
  CHECK(phase(g - 400) == Phase::Sunrise);
  CHECK(evaluate(a, m, g + 5).ringSec == 5);

  // Saving 7:00 at 7:10 must not ring for the past
  m = Memory();
  m.armedAt = g + 600;
  CHECK(phase(g + 601) == Phase::Idle);
  CHECK(nextFire(a, m, g + 601) == g + 86400);

  // Saved at 06:00 by a clock running 3.5 h fast, then corrected: still rings
  m.armedAt = g - 3600 + 12600;
  CHECK(phase(g) == Phase::Ringing);
  CHECK(nextFire(a, m, g - 3600) == g);

  // Weekdays (1 Dec 2026 is a Tuesday) and alarms just after midnight
  m = Memory();
  a.days = 1 << 2;
  CHECK(phase(f) == Phase::Ringing);
  CHECK(phase(f + 86400) == Phase::Idle);
  a.minuteOfDay = 5, a.days = 1 << 3;
  const time_t w = local(2026, 12, 2, 0, 5);
  CHECK(phase(w - 900) == Phase::Sunrise);    // sunrise starts the evening before
  CHECK(phase(w) == Phase::Ringing);
  a.days = 0x7F;
  a.on = false;
  CHECK(phase(w) == Phase::Idle && nextFire(a, m, w) == 0);
  a.on = true;

  // Daylight saving: each awkward time rings exactly once a day, sunrise first
  for (int minute : {60, 90, 120, 150, 170, 180, 420})
    for (time_t day : {local(2026, 3, 7, 12, 0), local(2026, 10, 31, 12, 0)}) {
      a.minuteOfDay = minute;
      m = Memory();
      m.armedAt = day;
      int rings = 0, sunrises = 0;
      Phase before = Phase::Idle;
      for (time_t x = day; x < day + 2 * 86400; x++) {
        const Status s = evaluate(a, m, x);
        if (s.phase == Phase::Sunrise && before == Phase::Idle) sunrises++;
        if (s.phase == Phase::Ringing && before != Phase::Ringing) rings++, dismiss(m, s);
        before = s.phase;
      }
      if (rings != 2 || sunrises != 2) fails++, printf("FAIL DST minute %d: %d rings, %d sunrises\n", minute, rings, sunrises);
    }

  // Demo speed: 20 min sunrise -> 60 s, snooze 27 s, give up after 135 s
  setSpeed(kDemoSpeed);
  a.minuteOfDay = 420;
  m = Memory();
  const time_t d = local(2026, 12, 3, 7, 0);
  CHECK(phase(d - 61) == Phase::Idle);
  CHECK(phase(d - 60) == Phase::Sunrise);
  CHECK(phase(d + 134) == Phase::Ringing);
  CHECK(phase(d + 135) == Phase::Expired);
  CHECK(snooze(m, evaluate(a, m, d + 5), d + 5));
  CHECK(phase(d + 31) == Phase::Snoozed);
  CHECK(phase(d + 32) == Phase::Ringing);
  setSpeed(1);
  m = Memory();
  CHECK(phase(d - 1200) == Phase::Sunrise);

  printf(fails ? "alarm: %d FAILED\n" : "alarm: passed\n", fails);
  return fails != 0;
}
