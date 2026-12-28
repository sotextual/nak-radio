// Turns the knob's raw reading (0..4095) into a station number.
// No Arduino calls in here, so it can be tested on a computer.
#pragma once
#include <stdint.h>

class Dial {
 public:
  static constexpr int kMaxRaw = 4095;

  // Feed one reading; returns the current station, or -1 with no stations.
  int update(int raw, int stationCount, uint32_t nowMs) {
    if (stationCount <= 0) return -1;

    // Smoothing: move 1/8 of the way to each new reading, which hides noise.
    if (station_ < 0) smooth_ = raw;
    else smooth_ += (raw - smooth_) / 8.0f;

    const float width = (kMaxRaw + 1) / float(stationCount);
    int target = int(smooth_ / width);
    if (target >= stationCount) target = stationCount - 1;

    if (station_ < 0) {
      station_ = candidate_ = target;
      return station_;
    }

    // Hysteresis: the knob must go a little past the border before we switch.
    // Without it, a knob resting on a border would flicker between two moments.
    const float margin = width * 0.12f;
    const float low = station_ * width - margin;
    const float high = (station_ + 1) * width + margin;
    if (smooth_ >= low && smooth_ <= high) target = station_;

    // Debounce: wait until the knob settles, so sweeping past moments is quiet.
    if (target != candidate_) {
      candidate_ = target;
      candidateSince_ = nowMs;
    }
    if (candidate_ != station_ && nowMs - candidateSince_ >= kSettleMs) {
      station_ = candidate_;
    }
    return station_;
  }

  // True while the knob is on its way to another station.
  bool moving() const { return candidate_ != station_; }

 private:
  static constexpr uint32_t kSettleMs = 150;
  float smooth_ = 0;
  int station_ = -1;
  int candidate_ = -1;
  uint32_t candidateSince_ = 0;
};
