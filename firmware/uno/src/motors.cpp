#include "motors.h"

#include <ramp.h>

#include "pins.h"

namespace motors {

namespace {

rover::Ramp leftRamp;
rover::Ramp rightRamp;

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
  drive(kPinLeftSpeed, kPinLeftForward, leftRamp.next(decision.left(), now));
  drive(kPinRightSpeed, kPinRightForward, rightRamp.next(decision.right(), now));
  if (moving) digitalWrite(kPinMotorStandby, HIGH);
}

}  // namespace motors
