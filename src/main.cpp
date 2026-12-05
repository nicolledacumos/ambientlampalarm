// Aware lamp: starts the modules and runs them in order. Behaviour lives in
// controller.cpp, hardware details in each module.

#include <Arduino.h>
#include <Wire.h>
#include "buzzer.h"
#include "clock_rtc.h"
#include "config.h"
#include "console.h"
#include "controller.h"
#include "lights.h"
#include "pins.h"
#include "portal.h"
#include "presence_radar.h"
#include "settings.h"
#include "touch_buttons.h"
#include "touch_probe.h"

void setup() {
  // Hold the strip quiet until FastLED takes over, so it can't latch noise.
  pinMode(PIN_LED_DATA, OUTPUT);
  digitalWrite(PIN_LED_DATA, LOW);

  Serial.begin(kSerialBaud);
  // 1 = power-on, 4 = crash, 9 = brownout (supply sagged: lower kLedMaxMilliamps)
  Serial.printf("\nAware lamp  reset reason %d\n", int(esp_reset_reason()));
  lights::begin();
  buzzer::begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  settings::begin();
  clockRtc::begin();
  presenceRadar::begin();
  console::help();
}

void loop() {
  const uint32_t now = millis();
  console::update(now);
  clockRtc::update(now);
  presenceRadar::update(now);
  touchButtons::update(now);
  touchProbe::update(now);
  controller::update(now);
  portal::update(now);
  buzzer::update(now);
  lights::update(now);
}
