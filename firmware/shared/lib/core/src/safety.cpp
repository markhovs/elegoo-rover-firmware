#include "safety.h"

namespace rover {

namespace {

int16_t clamp(int16_t speed) {
  if (speed > kFullSpeed) return kFullSpeed;
  if (speed < -kFullSpeed) return -kFullSpeed;
  return speed;
}

int16_t size(int16_t speed) { return speed < 0 ? static_cast<int16_t>(-speed) : speed; }

int16_t lower(int16_t a, int16_t b) { return a < b ? a : b; }

int16_t scale(int16_t speed, int16_t limit, int16_t largest) {
  return static_cast<int16_t>(static_cast<int32_t>(speed) * limit / largest);
}

// The highest forward speed at this distance. Zero means stop.
int16_t forwardLimit(const Distance &distance) {
  if (distance.state == DistanceState::TooClose) return 0;
  if (distance.state != DistanceState::Valid || distance.cm >= kSlowCm) return kFullSpeed;
  if (distance.cm <= kStopCm) return 0;
  return static_cast<int16_t>(kCrawlSpeed + static_cast<int32_t>(distance.cm - kStopCm) *
                                                (kFullSpeed - kCrawlSpeed) / (kSlowCm - kStopCm));
}

}  // namespace

void Safety::request(int16_t left, int16_t right, uint32_t now) {
  left_ = clamp(left);
  right_ = clamp(right);
  requestedAt_ = now;
  fresh_ = true;
  lost_ = false;
}

void Safety::halt() {
  if (blocked_ == Reason::Idle) blocked_ = Reason::Button;
}

Decision Safety::decide(const Readings &readings, uint32_t now) {
  // Forget a lost command, so it can't look fresh again when the clock wraps.
  if (fresh_ && now - requestedAt_ > kCommandTimeoutMs) {
    lost_ = left_ != 0 || right_ != 0;
    left_ = right_ = 0;
    fresh_ = false;
  }
  const bool asked = left_ != 0 || right_ != 0;
  if (!asked) {
    blocked_ = Reason::Idle;
    obstacleAhead_ = false;
  }

  const int16_t direction = static_cast<int16_t>(left_ + right_);
  if (direction >= 0) {
    reversing_ = false;
  } else if (!reversing_) {
    reversing_ = true;
    reversingSince_ = now;
  } else if (now - reversingSince_ > kMaxReverseMs) {
    blocked_ = Reason::ReverseLimit;
  }

  if (readings.motion == Motion::Bump) blocked_ = Reason::Bump;
  if (readings.motion == Motion::Tilt) blocked_ = Reason::Tilt;
  if (readings.lifted) blocked_ = Reason::Lift;

  if (blocked_ != Reason::Idle) return {0, 0, blocked_};
  if (!asked) return {0, 0, lost_ ? Reason::CommandLost : Reason::Idle};
  if (readings.battery == Battery::Low) return {0, 0, Reason::BatteryLow};

  int16_t limit = kFullSpeed;
  if (direction > 0) {
    limit = forwardLimit(readings.distance);
    // Something moving close by can look like a faulty sensor. Don't crawl into it.
    if (readings.distance.state != DistanceState::Fault) {
      obstacleAhead_ = limit == 0;
    } else if (obstacleAhead_) {
      limit = 0;
    }
  }
  if (limit == 0) return {0, 0, Reason::Obstacle};
  if (direction < 0) limit = lower(limit, kReverseSpeed);
  if (readings.distance.state == DistanceState::Fault || readings.motion == Motion::Fault) {
    limit = lower(limit, kCrawlSpeed);
  }

  const int16_t largest = size(left_) > size(right_) ? size(left_) : size(right_);
  if (largest <= limit) return {left_, right_, Reason::Moving};
  return {scale(left_, limit, largest), scale(right_, limit, largest), Reason::Slowed};
}

}  // namespace rover
