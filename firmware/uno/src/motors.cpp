#include "motors.h"

#include <ramp.h>

#include "pins.h"

namespace motors {

namespace {

rover::Ramps ramps;

void drive(uint8_t speedPin, uint8_t forwardPin, int16_t speed) {
  digitalWrite(forwardPin, speed >= 0 ? HIGH : LOW);
  analogWrite(speedPin, speed >= 0 ? speed : -speed);
}

}  // namespace

void begin() {
  // Low before output, so the motor driver never sees a high pulse.
  digitalWrite(kPinMotorStandby, LOW);
  pinMode(kPinMotorStandby, OUTPUT);
  constexpr uint8_t pins[] = {kPinRightSpeed, kPinLeftSpeed, kPinRightForward, kPinLeftForward};
  for (const uint8_t pin : pins) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
}

void apply(const rover::Decision &decision, uint32_t now) {
  const bool moving = decision.left() != 0 || decision.right() != 0;
  if (!moving) digitalWrite(kPinMotorStandby, LOW);
  ramps.update(decision.left(), decision.right(), now);
  drive(kPinLeftSpeed, kPinLeftForward, ramps.left());
  drive(kPinRightSpeed, kPinRightForward, ramps.right());
  if (moving) digitalWrite(kPinMotorStandby, HIGH);
}

}  // namespace motors
