// Fakes for every module the controller talks to, plus helpers that drive time.
#pragma once
#include "Arduino.h"
#include "buzzer.h"
#include "clock_rtc.h"
#include "config.h"
#include "controller.h"
#include "lights.h"
#include "pins.h"
#include "portal.h"
#include "settings.h"
#include "touch_buttons.h"

FakeSerial Serial;
int fakeTouch[40];
int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

// World state the fakes report
time_t fakeNow = 1764800000 / 60 * 60;
bool clockOk = true, radarConnected = false, radarDetects = false;
int forcedHour = -1;                  // -1 = use fakeNow's hour

lights::Lamp lamp;
lights::Scene scene = lights::Scene::Lamp;
float sunrise = 0;
int flashes = 0;
bool portalOpen = false;
buzzer::Pattern tune = buzzer::Pattern::Silent;
alarmLogic::Alarm savedAlarm;
settings::Quiet savedQuiet;
alarmLogic::Memory savedMemory;
int memoryWrites = 0;

namespace lights {
void setLamp(const Lamp& l) { lamp = l; }
void setScene(Scene s, uint32_t) { scene = s; }
void setSunrise(float p) { sunrise = p; }
void flash(uint8_t, uint8_t, uint8_t, uint32_t) { flashes++; }
uint16_t paletteLength() { return 7 << 8; }
}
namespace presenceRadar {
bool connected(uint32_t) { return radarConnected; }
bool detected() { return radarDetects; }
}
namespace clockRtc {
bool now(time_t& u) { u = fakeNow; return clockOk; }
bool local(tm& out) {
  localtime_r(&fakeNow, &out);
  if (forcedHour >= 0) out.tm_hour = forcedHour, out.tm_min = 0;
  return clockOk;
}
void format(char* b, size_t n) { snprintf(b, n, "--:--:--"); }
}
namespace settings {
const alarmLogic::Alarm& alarm() { return savedAlarm; }
const Quiet& quiet() { return savedQuiet; }
alarmLogic::Memory& memory() { return savedMemory; }
void saveMemory() { memoryWrites++; }
}
namespace portal {
bool open(uint32_t) { return portalOpen = true; }
void close() { portalOpen = false; }
bool isOpen() { return portalOpen; }
}
namespace buzzer {
void play(Pattern p, uint32_t) { tune = p; }
}
namespace touchProbe {
bool running() { return false; }
}

// ---- Driving time and pads ----
uint32_t ms = 1;
constexpr int kIdle[3] = {1122, 1177, 1139};
bool padDown[3];
double extraDrop[3];                  // % added per pad: noise, drift, a body nearby
double leak = 1;                      // 1 = measured leakage between pads, 0 = none

// Measured 2026-12-02 in the lamp: drop in % on [touched][recorded]
constexpr double kDrop[3][3] = {{10.5, 3.1, 1.1}, {2.3, 11.2, 0.1}, {1.6, 6.5, 6.8}};

void setPads() {
  for (int p = 0; p < 3; p++) {
    double drop = extraDrop[p];
    for (int q = 0; q < 3; q++)
      if (padDown[q]) drop += q == p ? kDrop[q][p] : kDrop[q][p] * leak;
    fakeTouch[kTouchPins[p]] = lround(kIdle[p] * (1 - drop / 100));
  }
}
void runMs(int n) {
  for (int i = 0; i < n; i++) {
    ms++;
    if (ms % 1000 == 0) fakeNow++;
    setPads();
    touchButtons::update(ms);
    controller::update(ms);
  }
}
void runSec(int n) { runMs(n * 1000); }
void press(int p) { padDown[p] = true; }
void release(int p) { padDown[p] = false; }
void hold(int p, int msHeld) { press(p); runMs(msHeld); release(p); runMs(300); }
void tap(int p) { hold(p, 150); }
void holdAll(int msHeld) { for (bool& d : padDown) d = true; runMs(msHeld); for (bool& d : padDown) d = false; runMs(400); }
int report(const char* name) {
  printf(fails ? "%s: %d FAILED\n" : "%s: passed\n", name, fails);
  return fails != 0;
}
