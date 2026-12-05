#include "clock_rtc.h"
#include <Arduino.h>
#include <Preferences.h>
#include <RTClib.h>
#include <sys/time.h>
#include "config.h"

namespace clockRtc {

static RTC_DS3231 rtc;
static Preferences prefs;
static bool found = false;
static bool trusted = false;

static bool plausible(time_t utc) {
  tm t;
  gmtime_r(&utc, &t);
  return t.tm_year + 1900 >= kRtcMinYear && t.tm_year + 1900 <= kRtcMaxYear;
}

// lostPower() alone is not enough: this module has come up with impossible and
// year-2000 dates without raising it.
static bool readRtc(time_t& utc) {
  const DateTime t = rtc.now();
  if (!t.isValid()) return false;
  utc = t.unixtime();
  return plausible(utc);
}

static void setSystem(time_t utc) {
  const timeval tv = {utc, 0};
  settimeofday(&tv, nullptr);
}

void begin() {
  setenv("TZ", kTimeZone, 1);
  tzset();
  prefs.begin("clock");
  found = rtc.begin();
  time_t utc;
  // "utc" marks an RTC set by this version; earlier ones stored local time.
  trusted = found && prefs.getBool("utc") && !rtc.lostPower() && readRtc(utc);
  if (trusted) setSystem(utc);
  char text[9];
  format(text, sizeof text);
  Serial.printf("RTC %s, local time %s%s\n", found ? "found" : "NOT FOUND", text,
                trusted ? "" : "  (set it with the phone page or T<yyyy-mm-ddThh:mm:ss>)");
}

void update(uint32_t nowMs) {
  static uint32_t lastMs = 0;
  if (!trusted || !found || nowMs - lastMs < kRtcSyncMs) return;
  lastMs = nowMs;
  time_t utc;
  if (!readRtc(utc)) return;
  const int64_t error = int64_t(utc) - int64_t(time(nullptr));
  if (llabs(error) > kRtcMaxStepSec) Serial.printf("RTC disagrees by %lld s, ignored\n", (long long)error);
  else if (llabs(error) >= 2) setSystem(utc);
}

bool now(time_t& utc) {
  utc = time(nullptr);
  return trusted;
}

bool local(tm& out) {
  time_t utc;
  if (!now(utc)) return false;
  localtime_r(&utc, &out);
  return true;
}

bool setUtc(time_t utc) {
  if (!plausible(utc)) return false;
  if (found) {
    rtc.adjust(DateTime(uint32_t(utc)));   // also clears the lost-power flag
    prefs.putBool("utc", true);
  }
  setSystem(utc);
  trusted = true;                     // without an RTC, only until the next reboot
  return true;
}

bool setLocal(const char* iso8601) {
  if (strlen(iso8601) != 19) return false;
  const DateTime d(iso8601);
  if (!d.isValid()) return false;
  tm t = {};
  t.tm_year = d.year() - 1900;
  t.tm_mon = d.month() - 1;
  t.tm_mday = d.day();
  t.tm_hour = d.hour();
  t.tm_min = d.minute();
  t.tm_sec = d.second();
  t.tm_isdst = -1;
  return setUtc(mktime(&t));
}

void format(char* buf, size_t len) {
  tm t;
  if (local(t)) strftime(buf, len, "%H:%M:%S", &t);
  else snprintf(buf, len, "--:--:--");
}

}  // namespace clockRtc
