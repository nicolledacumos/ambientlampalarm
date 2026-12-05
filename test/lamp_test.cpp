// Pads, lamp, radar and alarm together, through the real controller.
#include "fakes.h"

void lampBasics() {
  tap(2);
  CHECK(lamp.on && lamp.level == 60);
  tap(0);
  CHECK(lamp.level == 120);
  tap(1);
  CHECK(lamp.colour == 256);
  hold(0, 4000);
  CHECK(lamp.level == 255);              // first hold brightens
  hold(0, 4000);
  CHECK(lamp.level == 4);
  const uint16_t c = lamp.colour;
  hold(1, 2000);
  CHECK(lamp.colour != c);
  tap(2);
  CHECK(!lamp.on && flashes == 0);       // no alarm set: no flash
}

void leakageAndGrip() {
  tap(2);                                // on
  const lights::Lamp before = lamp;
  for (int i = 0; i < 20; i++) tap(1); // pad 2 leaks into 1 and 3
  CHECK(lamp.on && lamp.colour == ((before.colour >> 8) + 20) % 7 * 256 && lamp.level == before.level);
  tap(2);
  holdAll(3500);
  CHECK(portalOpen);
  holdAll(3500);
  CHECK(!portalOpen);
}

void leaveAndReturn() {
  radarDetects = false;
  runSec(700);
  radarDetects = true;
  runSec(3);
}

void radarRoom() {
  radarConnected = radarDetects = true;
  tap(2);
  CHECK(lamp.on);
  radarDetects = false;
  runSec(590);
  CHECK(lamp.on);
  runSec(20);
  CHECK(!lamp.on);                       // empty 10 min
  radarDetects = true;
  runSec(3);
  CHECK(lamp.on);                        // back
  tap(2);
  leaveAndReturn();
  CHECK(!lamp.on);                       // you turned it off: stays off
  tap(2);
  forcedHour = 23;
  leaveAndReturn();
  CHECK(!lamp.on);                       // quiet hours
  forcedHour = -1;
  radarConnected = false;
}

void armIn(int seconds) {
  tm t;
  const time_t at = fakeNow + seconds;
  localtime_r(&at, &t);
  savedAlarm.on = true;
  savedAlarm.days = 0x7F;
  savedAlarm.minuteOfDay = t.tm_hour * 60 + t.tm_min;
  savedMemory = alarmLogic::Memory();
  savedMemory.armedAt = fakeNow;
}
void untilRinging() {
  armIn(1800);
  for (int i = 0; i < 4000 && scene != lights::Scene::RingSteady; i++) runSec(1);
}

void alarm() {
  using lights::Scene;
  using buzzer::Pattern;
  armIn(1800);
  runSec(1);
  const int flashesBefore = flashes;
  tap(2);
  tap(2);
  CHECK(flashes == flashesBefore + 1);                  // green: alarm within a day
  runSec(900);
  CHECK(scene == Scene::Sunrise && tune == Pattern::Silent);
  portalOpen = true;
  runSec(1000);
  CHECK(scene == Scene::RingSteady && !portalOpen);
  runSec(130);
  CHECK(scene == Scene::RingPulse && tune == Pattern::Ring);
  tap(0);
  CHECK(scene == Scene::Sunrise && tune == Pattern::Silent);   // snoozed
  runSec(560);
  CHECK(scene == Scene::RingSteady);
  hold(1, 1200);
  CHECK(scene == Scene::Sunrise);        // a sleepy long press snoozes too
  runSec(560);
  tap(2);
  CHECK(scene == Scene::Lamp && tune == Pattern::Silent);      // dismissed

  untilRinging();
  hold(0, 5600);
  CHECK(scene == Scene::Lamp);           // any pad held 5 s dismisses
  untilRinging();
  holdAll(3500);
  CHECK(scene == Scene::Lamp && !portalOpen);                  // grip dismisses
  untilRinging();
  radarConnected = true;
  radarDetects = false;
  runSec(700);
  CHECK(scene == Scene::RingPulse && tune == Pattern::Ring);   // radar can't touch the alarm
  runSec(2200);
  CHECK(scene == Scene::Lamp && lamp.on && tune == Pattern::Silent);   // gave up, light on
  radarConnected = false;
  const int writes = memoryWrites;
  runSec(600);
  CHECK(memoryWrites == writes);         // no flash writes while idle
}

void demoSpeed() {
  using lights::Scene;
  alarmLogic::setSpeed(kDemoSpeed);
  armIn(60);
  for (int i = 0; i < 70 && scene != Scene::RingSteady; i++) runSec(1);
  CHECK(scene == Scene::RingSteady);
  runSec(7);
  CHECK(tune == buzzer::Pattern::Ring);
  tap(0);
  runSec(26);
  CHECK(scene == Scene::Sunrise);
  runSec(3);
  CHECK(scene == Scene::RingSteady);
  tap(2);
  CHECK(scene == Scene::Lamp);
  alarmLogic::setSpeed(1);
}

int main() {
  setenv("TZ", kTimeZone, 1);
  tzset();
  Serial.quiet = true;
  runSec(3);                             // baseline calibration, hands off
  lampBasics();
  leakageAndGrip();
  radarRoom();
  alarm();
  demoSpeed();
  return report("lamp");
}
