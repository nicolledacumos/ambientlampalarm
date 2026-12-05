// Feeds a recorded raw stream (serial R) through the real touch code and prints
// the gestures it would produce. Usage: replay <log> [from_s to_s]
// The optional range also prints pad levels for those seconds.
#include <fstream>
#include <sstream>
#include <string>
#include "Arduino.h"
#include "pins.h"
#include "touch_buttons.h"
FakeSerial Serial;
int fakeTouch[40];

int main(int argc, char** argv) {
  std::ifstream in(argc > 1 ? argv[1] : "");
  if (!in) {
    fprintf(stderr, "usage: replay <log> [from_s to_s]\n");
    return 1;
  }
  const double from = argc > 2 ? atof(argv[2]) : -1, to = argc > 3 ? atof(argv[3]) : -1;
  std::string line;
  static const char* names[] = {"Brightness", "Colour", "On/Off"};
  static const char* gestures[] = {"tap", "hold", "release", "all held"};
  uint32_t first = 0, last = 0;
  int counts[3][4] = {};
  while (std::getline(in, line)) {
    if (line.rfind("TOUCH,", 0) != 0) continue;
    std::stringstream ss(line.substr(6));
    std::string f;
    long v[7];
    int n = 0;
    while (n < 7 && std::getline(ss, f, ',')) {
      char* end;
      v[n] = strtol(f.c_str(), &end, 10);
      if (end == f.c_str()) break;
      n++;
    }
    if (n < 4) continue;
    if (!first) first = v[0];
    const bool garbled = last && (v[0] < last || v[0] - last > 1000);
    if (garbled) continue;          // a damaged line, not a jump in time
    last = v[0];
    for (int p = 0; p < 3; p++) fakeTouch[kTouchPins[p]] = v[1 + p];
    touchButtons::update(v[0]);
    const double t = (v[0] - first) / 1000.0;
    static double lastPrint = -1;
    if (t >= from && t <= to && t - lastPrint >= 0.1) {
      lastPrint = t;
      printf("%5.1f ", t);
      touchButtons::printStatus();
    }
    touchButtons::Event e;
    while (touchButtons::next(e)) {
      counts[e.pad][int(e.gesture)]++;
      printf("  %5.1f s  %s %s\n", (v[0] - first) / 1000.0, e.gesture == touchButtons::Gesture::AllHeld ? "pads" : names[e.pad],
             gestures[int(e.gesture)]);
    }
  }
  for (int p = 0; p < 3; p++) printf("%-10s taps %d, holds %d\n", names[p], counts[p][0], counts[p][1]);
}
