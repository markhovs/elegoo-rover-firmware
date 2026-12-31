#pragma once

#include <Arduino.h>

constexpr uint8_t kPinModeButton = 2;
constexpr uint8_t kPinMotorStandby = 3;
constexpr uint8_t kPinRightSpeed = 5;
constexpr uint8_t kPinLeftSpeed = 6;
constexpr uint8_t kPinRightForward = 7;
constexpr uint8_t kPinLeftForward = 8;
constexpr uint8_t kPinRemote = 9;   // PB1, see pulses.cpp
constexpr uint8_t kPinEcho = 12;    // PB4, see pulses.cpp
constexpr uint8_t kPinTrigger = 13;
constexpr uint8_t kPinFloorRight = A0;
constexpr uint8_t kPinFloorMiddle = A1;
constexpr uint8_t kPinFloorLeft = A2;
constexpr uint8_t kPinBattery = A3;
