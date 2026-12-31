// Milestone 0: proves that we can build, flash and read the Uno. It never moves the car.
#include <Arduino.h>
#include <line.h>

namespace {

constexpr uint8_t kMotorStandbyPin = 3;
constexpr uint32_t kStatusIntervalMs = 1000;

void printStatus(uint32_t now) {
  char line[64];
  snprintf_P(line, sizeof line, PSTR("rover-uno version=0.1.0 uptime_ms=%lu"),
             static_cast<unsigned long>(now));
  if (rover::sealLine(line, sizeof line)) Serial.println(line);
}

}  // namespace

void setup() {
  // Low before output, so the motor driver never sees a high pulse.
  digitalWrite(kMotorStandbyPin, LOW);
  pinMode(kMotorStandbyPin, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static uint32_t lastStatus = 0;
  const uint32_t now = millis();
  if (now - lastStatus >= kStatusIntervalMs) {
    lastStatus = now;
    printStatus(now);
  }
}
