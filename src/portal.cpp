#include "portal.h"
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include "buzzer.h"
#include "clock_rtc.h"
#include "config.h"
#include "lights.h"
#include "portal_page.h"
#include "settings.h"

namespace portal {

static WebServer server(80);
static bool opened = false;
static bool routed = false;
static uint32_t lastUseMs = 0;

// A whole number in [lo, hi]. Rejects anything else.
static bool number(const char* name, long long lo, long long hi, long long& out) {
  if (!server.hasArg(name)) return false;
  const String text = server.arg(name);
  char* end;
  out = strtoll(text.c_str(), &end, 10);
  return text.length() && *end == '\0' && out >= lo && out <= hi;
}

static void sendPage() {
  lastUseMs = millis();
  server.send_P(200, "text/html", kPage);
}

static void sendState() {
  lastUseMs = millis();
  const alarmLogic::Alarm& a = settings::alarm();
  const settings::Quiet& q = settings::quiet();
  char clock[24] = "", next[24] = "";
  tm t;
  if (clockRtc::local(t)) {
    strftime(clock, sizeof clock, "%a %H:%M:%S", &t);
    time_t utc;
    clockRtc::now(utc);
    const time_t fireAt = alarmLogic::nextFire(a, settings::memory(), utc);
    if (fireAt) {
      localtime_r(&fireAt, &t);
      strftime(next, sizeof next, "%a %H:%M", &t);
    }
  }
  char json[256];
  snprintf(json, sizeof json,
           "{\"clock\":\"%s\",\"next\":\"%s\",\"on\":%d,\"days\":%u,\"time\":%u,\"sunrise\":%u,"
           "\"quietFrom\":%u,\"quietTo\":%u}",
           clock, next, a.on, a.days, a.minuteOfDay, a.sunriseMin, q.startMin, q.endMin);
  server.send(200, "application/json", json);
}

static void setClock() {
  lastUseMs = millis();
  long long utc;
  const bool ok = number("utc", 0, 4102444800LL, utc) && clockRtc::setUtc(time_t(utc));
  server.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad time");
}

static void saveSettings() {
  lastUseMs = millis();
  long long on, days, time, sunrise, from, to;
  time_t now;
  if (!clockRtc::now(now)) return server.send(409, "text/plain", "Set the clock first");
  alarmLogic::Alarm a;
  settings::Quiet q;
  bool ok = number("on", 0, 1, on) && number("days", 0, 127, days) &&
            number("time", 0, 1439, time) && number("sunrise", 1, 60, sunrise) &&
            number("quietFrom", 0, 1439, from) && number("quietTo", 0, 1439, to);
  if (ok) {
    a.on = on;
    a.days = uint8_t(days);
    a.minuteOfDay = uint16_t(time);
    a.sunriseMin = uint16_t(sunrise);
    q.startMin = uint16_t(from);
    q.endMin = uint16_t(to);
    ok = settings::save(a, q, now);
  }
  if (!ok) return server.send(400, "text/plain", "Choose at least one day and valid times");
  buzzer::play(buzzer::Pattern::Chirp, millis());   // a dead buzzer is noticed now, not at 7 am
  server.send(200, "text/plain", "ok");
}

bool open(uint32_t nowMs) {
  if (opened) return true;
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  lights::setCurrentLimit(kLedWifiMilliamps);       // Wi-Fi shares the USB supply
  if (!WiFi.softAP(kApName, kApPassword)) {
    close();
    return false;
  }
  if (!routed) {
    server.on("/", HTTP_GET, sendPage);
    server.on("/state", HTTP_GET, sendState);
    server.on("/clock", HTTP_POST, setClock);
    server.on("/save", HTTP_POST, saveSettings);
    server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
    routed = true;
  }
  server.begin();
  lastUseMs = nowMs;
  opened = true;
  Serial.printf("Phone page: join Wi-Fi \"%s\", then open http://%s\n", kApName,
                WiFi.softAPIP().toString().c_str());
  return true;
}

void close() {
  if (opened) {
    server.stop();
    Serial.println("Phone page closed");
  }
  opened = false;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  lights::setCurrentLimit(kLedMaxMilliamps);
}

bool isOpen() { return opened; }

void update(uint32_t nowMs) {
  if (!opened) return;
  server.handleClient();
  // Signed: a request handled just now may be stamped slightly after nowMs.
  if (int32_t(nowMs - lastUseMs) >= int32_t(kPortalIdleMs)) close();
}

}  // namespace portal
