// Minimal Arduino stand-in so the pure logic modules compile on a computer.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using std::max;
using std::min;
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
struct FakeSerial {
  bool quiet = false;                 // tests hide the firmware's own log
  void printf(const char* f, ...) {
    if (quiet) return;
    va_list a;
    va_start(a, f);
    vprintf(f, a);
    va_end(a);
  }
  void println(const char* s) {
    if (!quiet) puts(s);
  }
};
extern FakeSerial Serial;
extern int fakeTouch[40];             // raw reading per GPIO
inline int touchRead(int pin) { return fakeTouch[pin]; }
