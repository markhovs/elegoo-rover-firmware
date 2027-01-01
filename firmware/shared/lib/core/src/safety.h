#pragma once

#include <stdint.h>

#include "readings.h"

namespace rover {

// Starting values, to be tuned on the car. Speeds are motor PWM, 0 to 255.
constexpr uint16_t kCommandTimeoutMs = 300;
constexpr uint16_t kMaxReverseMs = 1500;
constexpr int16_t kFullSpeed = 255;
constexpr int16_t kCrawlSpeed = 80;
constexpr int16_t kReverseSpeed = 100;
constexpr uint16_t kStopCm = 20;
constexpr uint16_t kSlowCm = 80;

enum class Reason : uint8_t {
  Idle,
  Moving,
  Slowed,
  CommandLost,
  Obstacle,
  Bump,
  Tilt,
  Lift,
  ReverseLimit,
  BatteryLow,
  Button,
};

// What the motors may do. Only Safety can make one that moves, and the motor driver
// accepts nothing else.
class Decision {
 public:
  constexpr Decision() = default;  // stopped
  constexpr int16_t left() const { return left_; }
  constexpr int16_t right() const { return right_; }
  constexpr Reason reason() const { return reason_; }

 private:
  friend class Safety;
  constexpr Decision(int16_t left, int16_t right, Reason reason)
      : left_(left), right_(right), reason_(reason) {}

  int16_t left_ = 0;
  int16_t right_ = 0;
  Reason reason_ = Reason::Idle;
};

class Safety {
 public:
  // A mode asks for a movement. It must keep asking, or the car stops.
  void request(int16_t left, int16_t right, uint32_t now);

  // The stop button. Like a bump, it holds until the driver lets go of the controls.
  void halt();

  Decision decide(const Readings &readings, uint32_t now);

 private:
  int16_t left_ = 0;
  int16_t right_ = 0;
  uint32_t requestedAt_ = 0;
  uint32_t reversingSince_ = 0;
  bool fresh_ = false;
  bool lost_ = false;
  bool reversing_ = false;
  bool obstacleAhead_ = false;
  // Set by a bump, tilt, lift, long reverse or the button. Stays until the driver lets go.
  Reason blocked_ = Reason::Idle;
};

}  // namespace rover
