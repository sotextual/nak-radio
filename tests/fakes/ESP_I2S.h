#pragma once
#include "Arduino.h"
enum i2s_mode_t { I2S_MODE_STD };
enum i2s_data_bit_width_t { I2S_DATA_BIT_WIDTH_16BIT = 16 };
enum i2s_slot_mode_t { I2S_SLOT_MODE_MONO = 1, I2S_SLOT_MODE_STEREO = 2 };
struct I2SClass {
  void setPins(int8_t, int8_t, int8_t, int8_t = -1, int8_t = -1) {}
  bool begin(i2s_mode_t, uint32_t rate, i2s_data_bit_width_t, i2s_slot_mode_t) { heardRate = rate; return true; }
  void end() {}
  size_t write(const uint8_t* b, size_t n) {
    const int16_t* s = reinterpret_cast<const int16_t*>(b);
    heard.insert(heard.end(), s, s + n / 2);
    fakeMs += n / 4 * 1000.0 / heardRate;  // sound takes real time to play
    return n;
  }
};
