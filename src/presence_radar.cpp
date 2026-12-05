#include "presence_radar.h"
#include <Arduino.h>
#include <ld2410.h>
#include "config.h"
#include "pins.h"

namespace presenceRadar {

static HardwareSerial radarSerial(1);
static ld2410 radar;
static uint32_t lastFrameMs = 0;
static bool everHeard = false;
static bool logging = false;

void begin() {
  radarSerial.begin(kRadarBaud, SERIAL_8N1, PIN_RADAR_RX, PIN_RADAR_TX);
  delay(kRadarBootMs);                // setup() only
  Serial.println(radar.begin(radarSerial) ? "Radar OK" : "Radar not responding");
}

bool connected(uint32_t nowMs) {
  return everHeard && nowMs - lastFrameMs < kRadarStaleMs;
}

bool detected() { return radar.presenceDetected(); }

void update(uint32_t nowMs) {
  if (radar.read()) {                 // true = one complete frame parsed
    lastFrameMs = nowMs;
    everHeard = true;
  }
  static uint32_t lastLogMs = 0;
  if (!logging || nowMs - lastLogMs < kRadarLogMs) return;
  lastLogMs = nowMs;
  Serial.printf("RADAR,%lu,%d,%d,%u,%u,%d,%u,%u\n", (unsigned long)nowMs, connected(nowMs),
                radar.movingTargetDetected(), radar.movingTargetDistance(),
                radar.movingTargetEnergy(), radar.stationaryTargetDetected(),
                radar.stationaryTargetDistance(), radar.stationaryTargetEnergy());
}

void printStatus(uint32_t nowMs) {
  if (!connected(nowMs)) {
    Serial.println("radar  no data");
    return;
  }
  Serial.printf("radar  moving %s %u cm (energy %u)  still %s %u cm (energy %u)\n",
                radar.movingTargetDetected() ? "yes" : "no", radar.movingTargetDistance(),
                radar.movingTargetEnergy(), radar.stationaryTargetDetected() ? "yes" : "no",
                radar.stationaryTargetDistance(), radar.stationaryTargetEnergy());
}

void toggleLog() {
  logging = !logging;
  Serial.println(logging ? "RADAR,ms,connected,moving,moving_cm,moving_energy,still,still_cm,still_energy"
                         : "Radar log off");
}

}  // namespace presenceRadar
