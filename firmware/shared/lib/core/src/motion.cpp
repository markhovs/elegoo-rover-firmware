#include "motion.h"

namespace rover {

namespace {

// Starting values, to be tuned on the car. 8192 is 1 g.
constexpr int32_t kBump = 6000;
constexpr int32_t kLift = 2500;
constexpr uint8_t kLiftSamples = 3;

int32_t size(int32_t value) { return value < 0 ? -value : value; }

}  // namespace

Motion MotionWatch::update(int16_t x, int16_t y, int16_t z) {
  if (!started_) {
    started_ = true;
    x_ = static_cast<int32_t>(x) * 16;
    y_ = static_cast<int32_t>(y) * 16;
    z_ = static_cast<int32_t>(z) * 16;
  }
  const int32_t sideways = size(x - x_ / 16) + size(y - y_ / 16);
  const int32_t upwards = size(z - z_ / 16);
  x_ += x - x_ / 16;
  y_ += y - y_ / 16;
  z_ += z - z_ / 16;

  // Tilted by more than about 35 degrees: z is under 82% of gravity, 2/3 when squared.
  const int32_t ax = x_ / 64;
  const int32_t ay = y_ / 64;
  const int32_t az = z_ / 64;
  if (az <= 0 || 3 * az * az < 2 * (ax * ax + ay * ay + az * az)) return Motion::Tilt;

  rising_ = upwards > kLift ? static_cast<uint8_t>(rising_ + 1) : uint8_t{0};
  if (sideways > kBump) return Motion::Bump;
  if (rising_ >= kLiftSamples) {
    rising_ = kLiftSamples;
    return Motion::Lift;
  }
  return Motion::Steady;
}

}  // namespace rover
