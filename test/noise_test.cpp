// Hands-off noise as measured in the lamp on 2026-12-02 (sd: Brightness 0.66 %,
// Colour 1.56 %, On/Off 0.85 %; worst dips 1.2 / 2.7 / 1.5 %), plus a slow shared
// wander. Nothing may fire, and real taps must still register.
#include <random>
#include "fakes.h"

std::mt19937 rng(11);
int events = 0;

void noisyMs(int n, double sd2, double sdOthers) {
  std::normal_distribution<double> fast(0, 1);
  static double slow = 0;             // shared, wanders over seconds
  for (int i = 0; i < n; i += 10) {
    slow += fast(rng) * 0.08;
    slow = std::clamp(slow, 0.0, 0.7);
    for (int p = 0; p < 3; p++) extraDrop[p] = slow * (p == 1 ? 3 : 1) + fast(rng) * (p == 1 ? sd2 : sdOthers);
    runMs(10);
  }
}

int main() {
  setenv("TZ", kTimeZone, 1);
  tzset();
  Serial.quiet = true;
  runSec(3);
  tap(2);                             // lamp on
  const lights::Lamp start = lamp;
  noisyMs(600000, 0.9, 0.5);          // 10 minutes hands off
  const bool unchanged = lamp.on == start.on && lamp.level == start.level && lamp.colour == start.colour;
  CHECK(unchanged);
  if (!unchanged) printf("  lamp changed: colour %u -> %u, level %.0f -> %.0f\n", start.colour, lamp.colour, start.level, lamp.level);

  int registered = 0;                 // real taps in the same noise
  for (int k = 0; k < 60; k++) {
    const int p = k % 3;
    const lights::Lamp before = lamp;
    padDown[p] = true, noisyMs(200, 0.9, 0.5), padDown[p] = false, noisyMs(500, 0.9, 0.5);
    registered += p == 2 ? lamp.on != before.on : lamp.colour != before.colour || lamp.level != before.level || !before.on;
    if (!lamp.on) tap(2);
  }
  printf("  taps registered in noise: %d/60\n", registered);
  CHECK(registered == 60);
  return report("noise");
}
