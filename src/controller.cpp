#include "controller.h"
#include <Arduino.h>
#include "alarm_logic.h"
#include "buzzer.h"
#include "clock_rtc.h"
#include "config.h"
#include "lights.h"
#include "portal.h"
#include "presence_radar.h"
#include "room.h"
#include "settings.h"
#include "touch_buttons.h"
#include "touch_probe.h"

namespace controller {

using alarmLogic::Phase;
using touchButtons::Event;
using touchButtons::Gesture;

enum Pad : uint8_t { Brightness, Colour, OnOff };   // order of kTouchPins
static constexpr const char* kPadNames[] = {"Brightness", "Colour", "On/Off"};
static constexpr const char* kGestureNames[] = {"tap", "hold", "release", "all held"};
static constexpr const char* kPhaseNames[] = {"idle", "sunrise", "ringing", "snoozed", "expired"};

static lights::Lamp lamp;
static bool radarTurnedOff = false;   // only then may the radar turn it back on
static int heldPad = -1;              // pad being held, -1 = none
static uint32_t heldSinceMs = 0;
static bool adjusting = false;        // the held pad is changing the lamp
static bool rampUp = false;           // flips on each hold, so the first one brightens
static uint32_t lastRampMs = 0;

static alarmLogic::Status alarm;
static bool sounding = false;         // ringing long enough for the pulse and buzzer

static void logEvent(const char* text) {
  char time[9];
  clockRtc::format(time, sizeof time);
  Serial.printf("%s  %s\n", time, text);
}

// ---- Alarm ----

static void showPhase(uint32_t nowMs) {
  switch (alarm.phase) {
    case Phase::Sunrise:
      lights::setSunrise(alarm.progress);
      lights::setScene(lights::Scene::Sunrise, nowMs);
      break;
    case Phase::Ringing:
      if (portal::isOpen()) portal::close();   // give the strip its full current
      lights::setScene(sounding ? lights::Scene::RingPulse : lights::Scene::RingSteady, nowMs);
      break;
    case Phase::Snoozed:
      lights::setSunrise(kSunriseFillFraction);   // every LED at its dimmest
      lights::setScene(lights::Scene::Sunrise, nowMs);
      break;
    default:
      lights::setScene(lights::Scene::Lamp, nowMs);
  }
}

static void updateAlarm(uint32_t nowMs, bool force = false) {
  static uint32_t lastMs = 0;
  if (!force && nowMs - lastMs < kAlarmCheckMs) return;
  lastMs = nowMs;

  time_t now;
  const Phase before = alarm.phase;
  alarm = clockRtc::now(now) ? alarmLogic::evaluate(settings::alarm(), settings::memory(), now)
                             : alarmLogic::Status();

  if (alarm.phase == Phase::Expired) {   // nobody answered: stop and leave a light on
    alarmLogic::dismiss(settings::memory(), alarm);
    settings::saveMemory();
    alarm = alarmLogic::Status();
    lamp.on = true;
    logEvent("alarm gave up, lamp left on");
  }

  const bool wasSounding = sounding;
  sounding = alarm.phase == Phase::Ringing && alarm.ringSec >= alarmLogic::scaled(kRingSoundSec);

  if (alarm.phase != before) {
    if (before == Phase::Idle) heldSinceMs = nowMs;   // a hold from before the alarm doesn't count
    char text[32];
    snprintf(text, sizeof text, "alarm %s", kPhaseNames[int(alarm.phase)]);
    logEvent(text);
  }
  if (alarm.phase != before || sounding != wasSounding) showPhase(nowMs);
  if (sounding != wasSounding)
    buzzer::play(sounding ? buzzer::Pattern::Ring : buzzer::Pattern::Silent, nowMs);
  if (alarm.phase == Phase::Sunrise) lights::setSunrise(alarm.progress);
}

static void dismissAlarm(uint32_t nowMs) {
  alarmLogic::dismiss(settings::memory(), alarm);
  settings::saveMemory();
  logEvent("alarm dismissed");
  updateAlarm(nowMs, true);
}

static void snoozeAlarm(uint32_t nowMs) {
  time_t now;
  if (!clockRtc::now(now) || !alarmLogic::snooze(settings::memory(), alarm, now)) return;
  settings::saveMemory();
  updateAlarm(nowMs, true);
}

// A press is a tap or the start of a hold: a sleepy long press must still work.
static void handleInAlarm(const Event& e, uint32_t nowMs) {
  if (e.gesture == Gesture::AllHeld) return dismissAlarm(nowMs);
  if (e.gesture == Gesture::HoldEnd) return;
  if (e.pad == OnOff) dismissAlarm(nowMs);
  else snoozeAlarm(nowMs);
}

// ---- Lamp ----

static void nextLevel() {
  for (uint8_t level : kLampLevels) {
    if (level > lamp.level + 0.5f) {
      lamp.level = level;
      return;
    }
  }
  lamp.level = kLampLevels[0];
}

static void nextColour() {
  const uint16_t stop = (lamp.colour >> 8) + 1;
  lamp.colour = (stop << 8) % lights::paletteLength();
}

// Turning off answers "will I be woken?": red = clock invalid, green = alarm within a day.
static void toggle(uint32_t nowMs) {
  lamp.on = !lamp.on;
  if (lamp.on) return;
  time_t now;
  if (!clockRtc::now(now)) return lights::flash(kFlashLevel, 0, 0, nowMs);
  const time_t next = alarmLogic::nextFire(settings::alarm(), settings::memory(), now);
  if (next && next - now <= kAlarmSoonSec) lights::flash(0, kFlashLevel, 0, nowMs);
}

static void onTap(uint8_t pad, uint32_t nowMs) {
  if (pad == OnOff) toggle(nowMs);
  else if (!lamp.on) lamp.on = true;  // first tap wakes the lamp as it was
  else if (pad == Brightness) nextLevel();
  else nextColour();
}

static void beginAdjust(uint8_t pad, uint32_t nowMs) {
  if (pad == OnOff) return;
  adjusting = true;
  lastRampMs = nowMs;
  lamp.on = true;
  if (pad != Brightness) return;
  if (lamp.level <= kLampMinLevel) rampUp = true;
  else if (lamp.level >= kLampMaxLevel) rampUp = false;
  else rampUp = !rampUp;
}

static void adjust(uint32_t nowMs) {
  const uint32_t dtMs = nowMs - lastRampMs;
  if (!adjusting || dtMs < kLightFrameMs) return;
  lastRampMs = nowMs;
  if (heldPad == Brightness) {        // equal ratios per second look even
    const float factor = powf(float(kLampMaxLevel) / kLampMinLevel, float(dtMs) / kLampRampMs);
    lamp.level = constrain(rampUp ? lamp.level * factor : lamp.level / factor,
                           float(kLampMinLevel), float(kLampMaxLevel));
  } else {
    lamp.colour = (lamp.colour + dtMs * 256 / kColourStopMs) % lights::paletteLength();
  }
}

static void togglePortal(uint32_t nowMs) {
  if (portal::isOpen()) return portal::close();
  if (portal::open(nowMs)) lights::flash(0, 0, kFlashLevel, nowMs);
  else lights::flash(kFlashLevel, 0, 0, nowMs);
}

static void handleInLamp(const Event& e, uint32_t nowMs) {
  switch (e.gesture) {
    case Gesture::Tap:       onTap(e.pad, nowMs); break;
    case Gesture::HoldBegin: beginAdjust(e.pad, nowMs); break;
    case Gesture::HoldEnd:   break;
    case Gesture::AllHeld:   togglePortal(nowMs); break;
  }
}

// ---- Radar ----

// Night, or a clock that can't prove otherwise.
static bool quietHours() {
  tm t;
  if (!clockRtc::local(t)) return true;
  const int m = t.tm_hour * 60 + t.tm_min;
  const settings::Quiet& q = settings::quiet();
  return q.startMin > q.endMin ? m >= q.startMin || m < q.endMin : m >= q.startMin && m < q.endMin;
}

static void followRoom(uint32_t nowMs) {
  const room::Change change =
      room::update(presenceRadar::connected(nowMs), presenceRadar::detected(), nowMs);
  if (change == room::Change::None) return;

  const bool empty = change == room::Change::BecameEmpty;
  const char* action = "lamp unchanged";
  if (empty && lamp.on) {
    lamp.on = false;
    lamp.slow = radarTurnedOff = true;
    action = "lamp off";
  } else if (!empty && radarTurnedOff) {
    const bool allowed = !quietHours();
    if (allowed) lamp.on = lamp.slow = true;
    radarTurnedOff = false;           // a return in quiet hours is forgotten, not saved up
    action = allowed ? "lamp on" : "lamp stays off (quiet hours or clock invalid)";
  }
  char text[80];
  snprintf(text, sizeof text, "room %s, %s", empty ? "empty" : "occupied", action);
  logEvent(text);
}

// ---- Pads ----

static void handle(const Event& e, uint32_t nowMs) {
  char text[32];
  snprintf(text, sizeof text, "%s %s", e.gesture == Gesture::AllHeld ? "pads" : kPadNames[e.pad],
           kGestureNames[int(e.gesture)]);
  logEvent(text);

  if (e.gesture == Gesture::HoldBegin) {
    heldPad = e.pad;
    heldSinceMs = nowMs;
  } else if (e.gesture == Gesture::HoldEnd) {
    heldPad = -1;
    adjusting = false;
  }
  room::noteActivity(nowMs);

  if (alarm.phase != Phase::Idle) {
    handleInAlarm(e, nowMs);
  } else {
    radarTurnedOff = lamp.slow = false;   // a touch takes the lamp back from the radar
    handleInLamp(e, nowMs);
  }
}

static void handlePads(uint32_t nowMs) {
  Event e;
  while (touchButtons::next(e)) {
    if (touchProbe::running()) {      // a touch test must not change the lamp
      heldPad = -1;
      adjusting = false;
    } else {
      handle(e, nowMs);
    }
  }
  // Backup: any pad held long enough dismisses, so one dead pad can't trap you.
  if (heldPad >= 0 && alarm.phase != Phase::Idle &&
      nowMs - heldSinceMs >= kAlarmHoldDismissMs - kTouchHoldMs)
    dismissAlarm(nowMs);
}

void update(uint32_t nowMs) {
  updateAlarm(nowMs);
  handlePads(nowMs);
  followRoom(nowMs);
  adjust(nowMs);
  lights::setLamp(lamp);
}

void printStatus() {
  const alarmLogic::Alarm& a = settings::alarm();
  Serial.printf("alarm  %s %02d:%02d days 0x%02X, now %s%s\n", a.on ? "on" : "off", a.minuteOfDay / 60,
                a.minuteOfDay % 60, a.days, kPhaseNames[int(alarm.phase)],
                alarmLogic::speed() > 1 ? "   *** DEMO SPEED (X to end, or reboot) ***" : "");
}

}  // namespace controller
