#pragma once
// Every GPIO in the project, so conflicts are visible in one place.
// Classic ESP32 dev kit (WROOM-32). Never use: 6-11 (flash), 0, 2, 5, 12, 15
// (strapping), 1, 3 (USB serial). 34-39 are input only.

constexpr int PIN_SDA       = 21;   // DS3231 RTC
constexpr int PIN_SCL       = 22;
constexpr int PIN_RADAR_RX  = 26;   // ESP32 receives  <- radar TX
constexpr int PIN_RADAR_TX  = 25;   // ESP32 transmits -> radar RX
constexpr int PIN_LED_DATA  = 18;   // WS2812B DIN
constexpr int PIN_BUZZER    = 23;   // passive piezo
constexpr int kTouchPins[]  = {14, 27, 33};   // Brightness, Colour, On/Off (touch T6, T7, T8)
