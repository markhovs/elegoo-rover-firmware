#include <battery.h>
#include <distance.h>
#include <lift.h>
#include <motion.h>
#include <unity.h>

using namespace rover;

void setUp() {}
void tearDown() {}

static constexpr uint16_t kUsPerCm = 58;
static constexpr uint16_t kNoEchoUs = 38000;

static void expect(DistanceState state, uint16_t cm, const Distance &distance) {
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(state), static_cast<uint8_t>(distance.state));
  if (state == DistanceState::Valid) TEST_ASSERT_EQUAL_UINT16(cm, distance.cm);
}

static Distance feed(DistanceFilter &filter, uint16_t cm, uint8_t times) {
  Distance distance = {};
  while (times-- > 0) distance = filter.update(true, static_cast<uint16_t>(cm * kUsPerCm));
  return distance;
}

static void test_distance_is_a_fault_until_it_is_known() {
  DistanceFilter filter;
  expect(DistanceState::Fault, 0, feed(filter, 50, 1));
  expect(DistanceState::Fault, 0, feed(filter, 50, 1));
  expect(DistanceState::Valid, 50, feed(filter, 50, 1));
}

static void test_no_echo_and_too_close_are_different() {
  DistanceFilter open;
  DistanceFilter close;
  Distance far = {};
  Distance near = {};
  for (uint8_t i = 0; i < 3; ++i) {
    far = open.update(true, kNoEchoUs);
    near = close.update(true, 100);
  }
  expect(DistanceState::NoEcho, 0, far);
  expect(DistanceState::TooClose, 0, near);
}

static void test_one_wrong_reading_is_ignored() {
  DistanceFilter filter;
  feed(filter, 60, 8);
  expect(DistanceState::Valid, 60, feed(filter, 3, 1));
  expect(DistanceState::Valid, 60, feed(filter, 60, 1));
}

static void test_an_approaching_wall_is_followed() {
  DistanceFilter filter;
  Distance distance = {};
  for (uint16_t cm = 90; cm >= 10; cm = static_cast<uint16_t>(cm - 4)) distance = feed(filter, cm, 1);
  expect(DistanceState::Valid, 14, distance);
}

// Like the car's original sensor: random values, mostly 0 to 20 cm.
static void test_random_near_values_are_a_fault() {
  const uint16_t random[] = {3, 17, 0, 9, 20, 1, 14, 6, 19, 2, 11, 0, 16, 5, 13, 1};
  DistanceFilter filter;
  uint8_t faults = 0;
  for (uint8_t i = 0; i < 16; ++i) {
    if (feed(filter, random[i], 1).state == DistanceState::Fault) ++faults;
  }
  TEST_ASSERT_GREATER_OR_EQUAL(14, faults);
}

static void test_a_fault_clears_after_steady_readings() {
  DistanceFilter filter;
  for (uint8_t i = 0; i < 4; ++i) {
    feed(filter, 2, 1);
    feed(filter, 30, 1);
  }
  expect(DistanceState::Fault, 0, feed(filter, 30, 7));
  expect(DistanceState::Valid, 30, feed(filter, 30, 1));
}

static void test_far_echoes_that_come_and_go_are_not_a_fault() {
  DistanceFilter filter;
  Distance distance = {};
  for (uint8_t i = 0; i < 10; ++i) {
    distance = feed(filter, 250, 1);
    distance = filter.update(true, kNoEchoUs);
  }
  TEST_ASSERT_NOT_EQUAL(static_cast<uint8_t>(DistanceState::Fault),
                        static_cast<uint8_t>(distance.state));
}

static void test_a_silent_sensor_is_a_fault() {
  DistanceFilter filter;
  feed(filter, 60, 8);
  expect(DistanceState::Valid, 60, filter.update(false, 0));
  expect(DistanceState::Valid, 60, filter.update(false, 0));
  expect(DistanceState::Fault, 0, filter.update(false, 0));
}

static constexpr int16_t kG = 8192;

static Motion hold(MotionWatch &watch, int16_t x, int16_t y, int16_t z, uint16_t samples) {
  Motion motion = Motion::Steady;
  while (samples-- > 0) {
    const Motion next = watch.update(x, y, z);
    if (next != Motion::Steady) motion = next;
  }
  return motion;
}

static void expectMotion(Motion wanted, Motion actual) {
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(wanted), static_cast<uint8_t>(actual));
}

// The numbers in the next four tests were measured on the car on 2026-12-31.
static void test_taps_and_sliding_are_not_a_bump() {
  MotionWatch watch;
  hold(watch, 178, -243, 8052, 50);
  expectMotion(Motion::Steady, hold(watch, 178, -243 - 2732, 8052, 1));
  expectMotion(Motion::Steady, hold(watch, 178 + 1825, -243, 8052 + 797, 3));
}

// Peaks measured while crawling over the floor, and the softest hit against a box.
static void test_driving_is_not_a_bump_but_hitting_a_box_is() {
  MotionWatch watch;
  hold(watch, 178, -243, 8052, 50);
  expectMotion(Motion::Steady, hold(watch, 178 + 2703, -243 - 2100, 8052, 1));
  hold(watch, 178, -243, 8052, 50);
  expectMotion(Motion::Bump, hold(watch, 178 - 4675, -243 - 898, 8052, 1));
}

static void test_a_push_like_a_chair_leg_is_a_bump() {
  MotionWatch watch;
  hold(watch, 178, -243, 8052, 50);
  expectMotion(Motion::Bump, hold(watch, 178, -243 - 6291, 8052, 1));
}

static void test_a_tilted_car_is_noticed() {
  MotionWatch side;
  hold(side, 178, -243, 8052, 50);
  expectMotion(Motion::Tilt, hold(side, -3859, -312, 6929, 100));
  MotionWatch upsideDown;
  expectMotion(Motion::Tilt, upsideDown.update(0, 0, -kG));
  MotionWatch ramp;  // 20 degrees
  expectMotion(Motion::Steady, hold(ramp, 2800, 0, 7700, 100));
}

static void test_a_lift_is_seen_by_the_floor_sensors() {
  LiftWatch watch;
  TEST_ASSERT_FALSE(watch.update(41, 39, 43));
  TEST_ASSERT_FALSE(watch.update(987, 985, 991));
  TEST_ASSERT_FALSE(watch.update(987, 985, 991));
  TEST_ASSERT_TRUE(watch.update(987, 985, 991));
  TEST_ASSERT_FALSE(watch.update(941, 990, 990));
  TEST_ASSERT_FALSE(watch.update(989, 988, 993));
}

static void test_remembers_the_hardest_knock() {
  MotionWatch watch;
  hold(watch, 0, 0, kG, 50);
  hold(watch, -5000, 1000, kG, 1);
  hold(watch, 0, 0, kG, 5);
  TEST_ASSERT_EQUAL_UINT16(6000, watch.takeKnock());
  TEST_ASSERT_EQUAL_UINT16(0, watch.takeKnock());
  hold(watch, 32767, 32767, kG, 1);
  hold(watch, -32768, -32768, kG, 1);
  TEST_ASSERT_EQUAL_UINT16(65535, watch.takeKnock());
}

static void test_extreme_samples_do_not_overflow() {
  MotionWatch watch;
  expectMotion(Motion::Tilt, hold(watch, -32768, -32768, -32768, 50));
}

static void expectBattery(Battery wanted, Battery actual) {
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(wanted), static_cast<uint8_t>(actual));
}

static Battery run(BatteryWatch &watch, uint16_t adc, uint8_t samples) {
  Battery battery = Battery::Low;
  while (samples-- > 0) battery = watch.update(adc);
  return battery;
}

// 40.5 mV per step, the same scale as ELEGOO's code.
static void test_battery_levels() {
  BatteryWatch full, warn, low;
  expectBattery(Battery::Good, full.update(200));
  TEST_ASSERT_EQUAL_UINT16(8100, full.millivolts());
  expectBattery(Battery::Warn, warn.update(170));
  expectBattery(Battery::Low, low.update(162));
}

static void test_a_motor_start_is_not_an_empty_battery() {
  BatteryWatch watch;
  run(watch, 190, 10);
  expectBattery(Battery::Good, run(watch, 150, 2));
  expectBattery(Battery::Low, run(watch, 150, 60));
}

static void test_a_low_battery_must_recover_clearly() {
  BatteryWatch watch;
  watch.update(160);
  expectBattery(Battery::Low, run(watch, 167, 100));
  expectBattery(Battery::Warn, run(watch, 172, 100));
}

static void test_the_highest_battery_reading_does_not_overflow() {
  BatteryWatch watch;
  expectBattery(Battery::Good, run(watch, 1023, 100));
  TEST_ASSERT_EQUAL_UINT16(41431, watch.millivolts());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_distance_is_a_fault_until_it_is_known);
  RUN_TEST(test_no_echo_and_too_close_are_different);
  RUN_TEST(test_one_wrong_reading_is_ignored);
  RUN_TEST(test_an_approaching_wall_is_followed);
  RUN_TEST(test_random_near_values_are_a_fault);
  RUN_TEST(test_a_fault_clears_after_steady_readings);
  RUN_TEST(test_far_echoes_that_come_and_go_are_not_a_fault);
  RUN_TEST(test_a_silent_sensor_is_a_fault);
  RUN_TEST(test_taps_and_sliding_are_not_a_bump);
  RUN_TEST(test_driving_is_not_a_bump_but_hitting_a_box_is);
  RUN_TEST(test_a_push_like_a_chair_leg_is_a_bump);
  RUN_TEST(test_a_tilted_car_is_noticed);
  RUN_TEST(test_a_lift_is_seen_by_the_floor_sensors);
  RUN_TEST(test_remembers_the_hardest_knock);
  RUN_TEST(test_extreme_samples_do_not_overflow);
  RUN_TEST(test_battery_levels);
  RUN_TEST(test_a_motor_start_is_not_an_empty_battery);
  RUN_TEST(test_a_low_battery_must_recover_clearly);
  RUN_TEST(test_the_highest_battery_reading_does_not_overflow);
  return UNITY_END();
}
