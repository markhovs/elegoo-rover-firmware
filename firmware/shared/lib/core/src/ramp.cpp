#include "ramp.h"

namespace rover {

namespace {

constexpr uint8_t kMsPerStep = 3;  // crawl speed after 240 ms
constexpr uint8_t kMaxGapMs = 30;  // after a longer gap, don't catch up with a jump

int16_t size(int16_t speed) { return speed < 0 ? static_cast<int16_t>(-speed) : speed; }

}  // namespace

bool Ramp::turnsAround(int16_t target) const {
  return (target > 0 && speed_ < 0) || (target < 0 && speed_ > 0);
}

void Ramp::restart(uint32_t now) {
  speed_ = 0;
  steppedAt_ = now;
}

int16_t Ramp::next(int16_t target, uint32_t now) {
  if (turnsAround(target)) restart(now);
  if (size(target) <= size(speed_)) {
    speed_ = target;
    steppedAt_ = now;
    return speed_;
  }

  if (now - steppedAt_ > kMaxGapMs) steppedAt_ = now - kMaxGapMs;
  while (now - steppedAt_ >= kMsPerStep && speed_ != target) {
    steppedAt_ += kMsPerStep;
    speed_ = static_cast<int16_t>(speed_ + (target > 0 ? 1 : -1));
  }
  return speed_;
}

void Ramps::update(int16_t left, int16_t right, uint32_t now) {
  if (left_.turnsAround(left) || right_.turnsAround(right)) {
    left_.restart(now);
    right_.restart(now);
  }
  leftSpeed_ = left_.next(left, now);
  rightSpeed_ = right_.next(right, now);
}

}  // namespace rover
