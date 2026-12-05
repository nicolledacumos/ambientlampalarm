#pragma once
#include <stdint.h>
// Tunables. Units are in the names. Light levels are 0-255.

constexpr uint32_t kSerialBaud = 115200;

// Clock: a date outside these years means the RTC lost its time
constexpr uint16_t kRtcMinYear = 2026;
constexpr uint16_t kRtcMaxYear = 2099;
constexpr char     kTimeZone[]    = "MST7MDT,M3.2.0,M11.1.0";   // Denver
constexpr uint32_t kRtcSyncMs     = 60000;
constexpr int64_t  kRtcMaxStepSec = 300;      // a bigger jump is a bad read, not drift

// Alarm
constexpr uint32_t kAlarmCheckMs       = 250;
constexpr int      kRingSoundSec       = 2 * 60;    // buzzer and pulsing begin
constexpr int      kRingMaxSec         = 45 * 60;   // then give up, light left on
constexpr int      kAlarmForgetSec     = 2 * 3600;  // after a power cut, older alarms are skipped
constexpr int      kSnoozeSec          = 9 * 60;
constexpr int      kSnoozeMax          = 3;
constexpr uint32_t kAlarmHoldDismissMs = 5000;      // any pad
constexpr int      kDemoSpeed          = 20;        // serial X: 20 min sunrise -> 60 s
constexpr int      kAlarmSoonSec       = 24 * 3600; // green flash when turning off

// Phone page. Change the password (8+ characters) before relying on it.
constexpr char     kApName[]         = "Aware Lamp";
constexpr char     kApPassword[]     = "wakegently";
constexpr uint32_t kPortalIdleMs     = 600000;
constexpr uint32_t kLedWifiMilliamps = 200;         // LED limit while Wi-Fi is on

// Radar. The ld2410 library calls it lost after 100 ms, but measured gaps reach
// 580 ms, so that limit flaps. Use our own, with margin.
constexpr uint32_t kRadarBaud    = 256000;
constexpr uint32_t kRadarBootMs  = 500;
constexpr uint32_t kRadarStaleMs = 1500;
constexpr uint32_t kRadarLogMs   = 500;

// Room
constexpr uint32_t kRoomEmptyMs     = 600000;  // nobody seen for 10 min
constexpr uint32_t kRoomEmptyTestMs = 15000;   // bench test value, serial command E
constexpr uint32_t kRoomConfirmMs   = 1500;    // detection must last this long to count as a return

// Strip
constexpr int      kLedCount        = 40;     // 4 corners x 10, snaking up and down
constexpr uint32_t kLedMaxMilliamps = 400;    // FastLED's estimate, strip only
constexpr uint32_t kLightFrameMs    = 20;     // 50 fps
constexpr uint32_t kLightRefreshMs  = 250;    // resend an unchanged frame this often

// Lamp
constexpr uint8_t  kLampLevels[]  = {8, 25, 60, 120, 220};
constexpr uint8_t  kLampMinLevel  = 4;
constexpr uint8_t  kLampMaxLevel  = 255;
constexpr float    kLampEase      = 0.15f;    // fraction of the remaining change per frame
constexpr float    kLampEaseSlow  = 0.02f;    // for radar changes
constexpr uint32_t kLampRampMs    = 3000;     // min to max while held
constexpr uint32_t kColourStopMs  = 1500;     // per palette colour while held
constexpr uint32_t kFlashMs       = 400;
constexpr uint8_t  kFlashLevel    = 25;

// Sunrise, ringing and test pattern
constexpr uint8_t  kSunriseMinLevel     = 4;
constexpr uint8_t  kSunriseMaxLevel     = 90;
constexpr float    kSunriseFillFraction = 0.4f;   // share spent lighting LEDs
constexpr uint8_t  kRingLevel           = 220;
constexpr uint32_t kRingPulseMs         = 2000;
constexpr uint8_t  kTestLevel           = 40;
constexpr uint32_t kTestWalkStepMs      = 100;
constexpr uint32_t kTestColourMs        = 1500;

// Touch pads. A touch lowers the reading; drops are fractions of the pad's baseline.
constexpr uint32_t kTouchSampleMs        = 10;
// Per pad, as a fall below baseline. Measured 2026-12-02 in the lamp:
//   real touches   Brightness 10.3-10.5 %, Colour 10.8-11.6 %, On/Off 6.5-7.0 %
//   false dips     Brightness <= 4.1 %,    Colour <= 6.5 %,     On/Off <= 3.9 %
// Each press line sits between the two; release sits just under it.
constexpr float    kTouchPressDrop[]     = {0.070f, 0.085f, 0.052f};
constexpr float    kTouchReleaseDrop[]   = {0.050f, 0.072f, 0.042f};
// A neighbour's touch lowers a pad too, so a pad also has to be near the
// strongest pad, comparing each drop to its own press line...
constexpr float    kTouchDominance       = 0.60f;
constexpr float    kTouchSure            = 1.25f;  // ...unless this far past its own line (a grip)
constexpr int      kTouchDebounceSamples = 5;      // x kTouchSampleMs
constexpr int      kTouchWarmupSamples   = 100;    // ignored after boot: readings still settling
constexpr int      kTouchCalSamples      = 200;    // warm-up plus baseline average, about 2 s
constexpr float    kTouchRiseAlpha       = 0.05f;
constexpr float    kTouchRiseBand        = 0.02f;  // fast rise only this far above baseline...
constexpr int      kTouchRiseSamples     = 20;     // ...for this long: a finger landing spikes all pads up briefly
constexpr float    kTouchDriftAlpha      = 0.0005f;  // about 20 s: a hovering hand must not lower it
constexpr int32_t  kTouchMinValid        = 20;     // lower = short or failed read
constexpr uint32_t kTouchHoldMs          = 600;
constexpr uint32_t kTouchAllHeldMs       = 3000;
constexpr uint32_t kTouchStuckMs         = 30000;

// Touch test
constexpr uint32_t kTouchPhaseMs    = 5000;
constexpr uint32_t kTouchSettleMs   = 2000;   // ignored at the start of each phase

// Buzzer
constexpr uint8_t kBuzzerBits = 10;
