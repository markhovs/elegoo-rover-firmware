#pragma once

#include <stdint.h>

namespace rover {

// Builds up the speed of one side gradually, so that starting doesn't feel like a bump.
// It never goes above the target, and slows down or stops immediately.
class Ramp {
 public:
  int16_t next(int16_t target, uint32_t now);
  bool turnsAround(int16_t target) const;
  void restart(uint32_t now);

 private:
  int16_t speed_ = 0;
  uint32_t steppedAt_ = 0;
};

// Both sides together. When one side changes direction, both start from zero, so that a turn
// doesn't begin by rolling forward.
class Ramps {
 public:
  void update(int16_t left, int16_t right, uint32_t now);
  int16_t left() const { return leftSpeed_; }
  int16_t right() const { return rightSpeed_; }

 private:
  Ramp left_;
  Ramp right_;
  int16_t leftSpeed_ = 0;
  int16_t rightSpeed_ = 0;
};

}  // namespace rover
