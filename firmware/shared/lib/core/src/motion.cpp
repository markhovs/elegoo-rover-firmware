#include "motion.h"

namespace rover {

namespace {

// 8192 is 1 g. Measured on the car: crawling reaches 4500, hitting a box at that speed 5600.
// Measure again before driving faster.
constexpr int32_t kBump = 5000;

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
  if (sideways > knock_) knock_ = static_cast<uint16_t>(sideways > 0xFFFF ? 0xFFFF : sideways);
  x_ += x - x_ / 16;
  y_ += y - y_ / 16;
  z_ += z - z_ / 16;

  // Tilted by more than about 27 degrees: z is under 89% of gravity, 4/5 when squared.
  const int32_t ax = x_ / 64;
  const int32_t ay = y_ / 64;
  const int32_t az = z_ / 64;
  if (az <= 0 || 5 * az * az < 4 * (ax * ax + ay * ay + az * az)) return Motion::Tilt;

  return sideways > kBump ? Motion::Bump : Motion::Steady;
}

uint16_t MotionWatch::takeKnock() {
  const uint16_t taken = knock_;
  knock_ = 0;
  return taken;
}

}  // namespace rover
