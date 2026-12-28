// Just enough of Arduino to run the sketch on a computer.
#pragma once
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

extern double fakeMs;
extern int fakeKnob;
extern bool fakeHeart, fakeLight;  // button held down, light on
extern std::string fakeCard, serialLog;
extern std::vector<int16_t> heard;
extern uint32_t heardRate;

inline uint32_t millis() { return uint32_t(fakeMs); }
inline void delay(uint32_t ms) { fakeMs += ms; }
inline int analogRead(int) { return fakeKnob + rand() % 41 - 20 < 0 ? 0 : std::min(4095, fakeKnob + rand() % 41 - 20); }
constexpr int LOW = 0, HIGH = 1, OUTPUT = 3, INPUT_PULLUP = 5;
inline void pinMode(int, int) {}
inline int digitalRead(int) { return fakeHeart ? LOW : HIGH; }
inline void digitalWrite(int, int v) { fakeLight = v == HIGH; }
inline long random(long a, long b) { return a + rand() % (b - a); }

struct FakeSerial {
  void begin(int) {}
  void println(const char* s = "") { serialLog += s; serialLog += "\n"; }
  void printf(const char* f, ...) {
    char b[256];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    serialLog += b;
  }
};
extern FakeSerial Serial;
