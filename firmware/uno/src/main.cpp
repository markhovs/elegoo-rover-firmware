// Milestone 1: drives with the remote or over USB, always through the safety layer.
#include <Arduino.h>
#include <avr/wdt.h>
#include <battery.h>
#include <command.h>
#include <flash_text.h>
#include <lift.h>
#include <line.h>
#include <motion.h>
#include <safety.h>

#include "gyro.h"
#include "memory.h"
#include "motors.h"
#include "pins.h"
#include "pulses.h"

namespace {

// Keys of the ELEGOO remote.
constexpr uint8_t kKeyForward = 0x46;
constexpr uint8_t kKeyBack = 0x15;
constexpr uint8_t kKeyLeft = 0x44;
constexpr uint8_t kKeyRight = 0x43;
constexpr uint8_t kKeyOk = 0x40;

constexpr int16_t kDriveSpeed = 160;
constexpr int16_t kTurnSpeed = 130;

rover::Safety safety;
rover::BatteryWatch batteryWatch;
rover::MotionWatch motionWatch;
rover::LiftWatch liftWatch;
// Until each sensor has been read, assume the worst.
rover::Readings readings = {
    {rover::DistanceState::Fault, 0}, rover::Motion::Fault, rover::Battery::Low, false};
uint16_t floorLeft, floorMiddle, floorRight;
gyro::Sample acceleration;
uint8_t lastKey = 0;

// True every `interval` ms.
bool isDue(uint32_t &last, uint16_t interval, uint32_t now) {
  if (now - last < interval) return false;
  last = now;
  return true;
}

void readSensors(uint32_t now) {
  static uint32_t motionAt, floorAt, batteryAt;
  readings.distance = pulses::distance(now);
  if (isDue(motionAt, 10, now)) {
    readings.motion = gyro::read(now, acceleration)
                          ? motionWatch.update(acceleration.x, acceleration.y, acceleration.z)
                          : rover::Motion::Fault;
  }
  if (isDue(floorAt, 20, now)) {
    floorLeft = static_cast<uint16_t>(analogRead(kPinFloorLeft));
    floorMiddle = static_cast<uint16_t>(analogRead(kPinFloorMiddle));
    floorRight = static_cast<uint16_t>(analogRead(kPinFloorRight));
    readings.lifted = liftWatch.update(floorLeft, floorMiddle, floorRight);
  }
  if (isDue(batteryAt, 100, now)) {
    readings.battery = batteryWatch.update(static_cast<uint16_t>(analogRead(kPinBattery)));
  }
}

void readRemote(uint32_t now) {
  uint8_t key;
  if (!pulses::remoteKey(key)) return;
  lastKey = key;
  switch (key) {
    case kKeyForward: safety.request(kDriveSpeed, kDriveSpeed, now); break;
    case kKeyBack: safety.request(-kDriveSpeed, -kDriveSpeed, now); break;
    case kKeyLeft: safety.request(-kTurnSpeed, kTurnSpeed, now); break;
    case kKeyRight: safety.request(kTurnSpeed, -kTurnSpeed, now); break;
    case kKeyOk: safety.request(0, 0, now); break;
    default: break;
  }
}

void runCommand(char *line, uint32_t now) {
  if (!rover::openLine(line)) return;
  const rover::Command command = rover::parseCommand(line);
  if (command.type == rover::CommandType::Stop) safety.request(0, 0, now);
  if (command.type == rover::CommandType::Drive) safety.request(command.left, command.right, now);
#ifdef ROVER_HANG_TEST
  // Only in the test build: hangs while driving, to prove that the watchdog stops the car.
  if (command.type == rover::CommandType::Drive && command.left == 99) {
    while (millis() - now < 300) {  // until the wheels are up to speed
      motors::apply(safety.decide(readings, now), millis());
      wdt_reset();
    }
    while (true) {
    }
  }
#endif
}

void readUsb(uint32_t now) {
  static char line[24];
  static uint8_t length = 0;
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n') {
      if (length < sizeof line) {
        line[length] = '\0';
        runCommand(line, now);
      }
      length = 0;
    } else if (length < sizeof line) {
      line[length++] = c;  // a line that is too long fills up and is dropped
    }
  }
}

const char *text(rover::DistanceState state) {
  switch (state) {
    case rover::DistanceState::NoEcho: return ROVER_TEXT("clear");
    case rover::DistanceState::TooClose: return ROVER_TEXT("close");
    default: return ROVER_TEXT("fault");
  }
}

const char *text(rover::Motion motion) {
  switch (motion) {
    case rover::Motion::Steady: return ROVER_TEXT("steady");
    case rover::Motion::Bump: return ROVER_TEXT("bump");
    case rover::Motion::Tilt: return ROVER_TEXT("tilt");
    default: return ROVER_TEXT("fault");
  }
}

const char *text(rover::Battery battery) {
  switch (battery) {
    case rover::Battery::Good: return ROVER_TEXT("good");
    case rover::Battery::Warn: return ROVER_TEXT("warn");
    default: return ROVER_TEXT("low");
  }
}

const char *text(rover::Reason reason) {
  switch (reason) {
    case rover::Reason::Idle: return ROVER_TEXT("idle");
    case rover::Reason::Moving: return ROVER_TEXT("moving");
    case rover::Reason::Slowed: return ROVER_TEXT("slowed");
    case rover::Reason::CommandLost: return ROVER_TEXT("released");
    case rover::Reason::Obstacle: return ROVER_TEXT("obstacle");
    case rover::Reason::Bump: return ROVER_TEXT("bump");
    case rover::Reason::Tilt: return ROVER_TEXT("tilt");
    case rover::Reason::Lift: return ROVER_TEXT("lift");
    case rover::Reason::ReverseLimit: return ROVER_TEXT("reverse_limit");
    case rover::Reason::BatteryLow: return ROVER_TEXT("battery_low");
    case rover::Reason::Button: return ROVER_TEXT("button");
  }
  return ROVER_TEXT("unknown");
}

// Sends a line piece by piece, only as fast as the port can take it.
void report(const rover::Decision &decision, uint32_t now) {
  static char buffer[224];  // the longest sensor line needs 215
  static const char *next = buffer;
  static uint32_t reportedAt;
  static uint8_t round = 0;
  while (*next != '\0' && Serial.availableForWrite() > 0) Serial.write(*next++);
  if (*next != '\0' || !isDue(reportedAt, 200, now)) return;

  rover::LineWriter line(buffer, sizeof buffer - 1);  // room for the line end
  if (round++ % 5 == 0) {
    line.begin(ROVER_TEXT("rover-uno"));
    line.addText(ROVER_TEXT("version"), ROVER_TEXT("0.2.0"));
    line.add(ROVER_TEXT("uptime_ms"), static_cast<int32_t>(now));
    line.add(ROVER_TEXT("restarts"), memory::restarts());
    line.add(ROVER_TEXT("ram_never_used"), memory::neverUsed());
  } else {
    line.begin(ROVER_TEXT("sensors"));
    line.addText(ROVER_TEXT("reason"), text(decision.reason()));
    line.add(ROVER_TEXT("left"), decision.left());
    line.add(ROVER_TEXT("right"), decision.right());
    if (readings.distance.state == rover::DistanceState::Valid) {
      line.add(ROVER_TEXT("distance"), readings.distance.cm);
    } else {
      line.addText(ROVER_TEXT("distance"), text(readings.distance.state));
    }
    line.add(ROVER_TEXT("echo_us"), pulses::rawEchoUs());
    line.addText(ROVER_TEXT("motion"), text(readings.motion));
    line.add(ROVER_TEXT("x"), acceleration.x);
    line.add(ROVER_TEXT("y"), acceleration.y);
    line.add(ROVER_TEXT("z"), acceleration.z);
    line.add(ROVER_TEXT("knock"), motionWatch.takeKnock());
    line.addText(ROVER_TEXT("battery"), text(readings.battery));
    line.add(ROVER_TEXT("battery_mv"), batteryWatch.millivolts());
    line.add(ROVER_TEXT("floor_l"), floorLeft);
    line.add(ROVER_TEXT("floor_m"), floorMiddle);
    line.add(ROVER_TEXT("floor_r"), floorRight);
    line.add(ROVER_TEXT("key"), lastKey);
  }
  if (!line.seal()) buffer[0] = '\0';
  if (buffer[0] != '\0') strcat_P(buffer, PSTR("\n"));
  next = buffer;
}

}  // namespace

void setup() {
  motors::begin();
  wdt_enable(WDTO_120MS);
  pinMode(kPinModeButton, INPUT_PULLUP);
  pulses::begin();
  Serial.begin(115200);
}

void loop() {
  const uint32_t now = millis();
  readSensors(now);
  readRemote(now);
  readUsb(now);
  if (digitalRead(kPinModeButton) == LOW) safety.halt();
  const rover::Decision decision = safety.decide(readings, now);
  motors::apply(decision, now);
  report(decision, now);
  wdt_reset();
}
