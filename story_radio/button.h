// Turns a push button's raw signal into single presses.
// No Arduino calls in here, so it can be tested on a computer.
#pragma once
#include <stdint.h>

class Button {
 public:
  // Feed the raw state on every loop. Returns true once for each press.
  bool pressed(bool down, uint32_t nowMs) {
    // Debounce: metal contacts bounce for a few milliseconds, which would
    // otherwise count as several presses.
    if (down != raw_) {
      raw_ = down;
      since_ = nowMs;
    }
    if (raw_ == stable_ || nowMs - since_ < kSettleMs) return false;
    stable_ = raw_;
    return stable_;
  }

 private:
  static constexpr uint32_t kSettleMs = 30;
  bool raw_ = false;
  bool stable_ = false;
  uint32_t since_ = 0;
};
