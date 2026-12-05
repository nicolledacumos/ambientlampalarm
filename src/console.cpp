#include "console.h"
#include <Arduino.h>
#include "alarm_logic.h"
#include "buzzer.h"
#include "config.h"
#include "clock_rtc.h"
#include "controller.h"
#include "lights.h"
#include "portal.h"
#include "presence_radar.h"
#include "room.h"
#include "settings.h"
#include "touch_buttons.h"
#include "touch_probe.h"

namespace console {

static uint32_t slowestLoopMs = 0;

static void printStatus(uint32_t nowMs) {
  char time[9];
  clockRtc::format(time, sizeof time);
  Serial.printf("clock  %s  up %lu s  heap %lu  slowest loop %lu ms\n", time,
                (unsigned long)(nowMs / 1000), (unsigned long)ESP.getFreeHeap(),
                (unsigned long)slowestLoopMs);
  slowestLoopMs = 0;
  presenceRadar::printStatus(nowMs);
  static const char* states[] = {"unknown", "present", "empty"};
  Serial.printf("room   %s, nobody seen for %lu s (empty after %lu s)\n", states[int(room::state())],
                (unsigned long)(room::quietForMs(nowMs) / 1000),
                (unsigned long)(room::emptyAfterMs() / 1000));
  controller::printStatus();
  touchButtons::printStatus();
}

void help() {
  Serial.println("S status | T<yyyy-mm-ddThh:mm:ss> set clock | C touch test | R touch stream | D radar log | E fast empty test\n"
                 "B0-B2 buzzer off/chirp/ring | L0 lamp | L1 LED test\n"
                 "A1-A9 alarm in that many minutes, every day (replaces yours) | A0 alarm off | W phone page | X demo speed");
}

// The digit after the letter, or -1 if it isn't exactly one digit in [lo, hi].
static int digit(const char* line, int lo, int hi) {
  const int d = line[1] - '0';
  return line[1] && !line[2] && d >= lo && d <= hi ? d : -1;
}

// Bench test: ring in `minutes`, or turn the alarm off with 0.
static void setTestAlarm(int minutes) {
  time_t now;
  if (!clockRtc::now(now)) {
    Serial.println("Set the clock first");
    return;
  }
  alarmLogic::Alarm a = settings::alarm();
  a.on = minutes > 0;
  if (a.on) {
    const time_t at = now + minutes * 60;
    tm t;
    localtime_r(&at, &t);
    a.days = 0x7F;
    a.minuteOfDay = t.tm_hour * 60 + t.tm_min;
  }
  settings::save(a, settings::quiet(), now);
  Serial.printf("Alarm %s %02d:%02d\n", a.on ? "on" : "off", a.minuteOfDay / 60, a.minuteOfDay % 60);
}

static bool run(const char* line, uint32_t nowMs) {
  int d;
  switch (toupper(line[0])) {
    case 'H': help(); return true;
    case 'S': printStatus(nowMs); return true;
    case 'D': presenceRadar::toggleLog(); return true;
    case 'E':
      room::setFastTest(!room::fastTest());
      Serial.printf("Room counts as empty after %lu s\n", (unsigned long)(room::emptyAfterMs() / 1000));
      return true;
    case 'R': touchButtons::toggleStream(); return true;
    case 'X': {
      const bool demo = alarmLogic::speed() == 1;
      alarmLogic::setSpeed(demo ? kDemoSpeed : 1);
      room::setFastTest(demo);
      Serial.println(demo ? "DEMO SPEED: sunrise 1 min, buzzer from +6 s, snooze 27 s, empty room 15 s"
                          : "Normal speed");
      return true;
    }
    case 'W':
      if (portal::isOpen()) portal::close();
      else if (!portal::open(nowMs)) Serial.println("Wi-Fi failed");
      return true;
    case 'A':
      if ((d = digit(line, 0, 9)) < 0) return false;
      setTestAlarm(d);
      return true;
    case 'T':
      Serial.println(clockRtc::setLocal(line + 1) ? "Clock set" : "Bad time. Use T2026-11-28T14:30:00");
      return true;
    case 'C': touchProbe::start(nowMs); return true;
    case 'B':
      if ((d = digit(line, 0, int(buzzer::Pattern::Count) - 1)) < 0) return false;
      buzzer::play(buzzer::Pattern(d), nowMs);
      Serial.printf("Buzzer %d\n", d);
      return true;
    case 'L':
      if ((d = digit(line, 0, int(lights::Scene::Test))) < 0) return false;
      lights::setScene(lights::Scene(d), nowMs);
      Serial.printf("Scene %d\n", d);
      return true;
  }
  return false;
}

void update(uint32_t nowMs) {
  static uint32_t lastMs = 0;
  if (lastMs) slowestLoopMs = max(slowestLoopMs, nowMs - lastMs);
  lastMs = nowMs;

  static char line[32];
  static size_t n = 0;
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[n] = '\0';
      if (n && !run(line, nowMs)) {
        Serial.printf("Not understood: \"%s\"\n", line);   // monitors don't echo
        help();
      }
      n = 0;
    } else if (c == '\b' || c == 0x7F) {
      if (n) n--;
    } else if (c > ' ' && n < sizeof line - 1) {           // no command contains spaces
      line[n++] = c;
    }
  }
}

}  // namespace console
