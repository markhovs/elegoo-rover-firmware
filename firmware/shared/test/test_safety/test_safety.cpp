#include <safety.h>
#include <unity.h>

using namespace rover;

void setUp() {}
void tearDown() {}

static constexpr Distance kClear = {DistanceState::NoEcho, 0};
static constexpr Readings kGood = {kClear, Motion::Steady, Battery::Good, false};
static constexpr Readings kLifted = {kClear, Motion::Steady, Battery::Good, true};

static Readings at(uint16_t cm) {
  return {{DistanceState::Valid, cm}, Motion::Steady, Battery::Good, false};
}
static Readings with(Motion motion) { return {kClear, motion, Battery::Good, false}; }

static Decision ask(int16_t left, int16_t right, const Readings &readings) {
  Safety safety;
  safety.request(left, right, 1000);
  return safety.decide(readings, 1000);
}

static void expect(int16_t left, int16_t right, Reason reason, const Decision &decision) {
  TEST_ASSERT_EQUAL_INT16(left, decision.left());
  TEST_ASSERT_EQUAL_INT16(right, decision.right());
  TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(reason), static_cast<uint8_t>(decision.reason()));
}

static void test_stands_still_until_asked() {
  Safety safety;
  expect(0, 0, Reason::Idle, safety.decide(kGood, 0));
}

static void test_passes_a_safe_request_through() {
  expect(200, 150, Reason::Moving, ask(200, 150, kGood));
}

static void test_limits_absurd_requests() {
  expect(255, 255, Reason::Moving, ask(32767, 32767, kGood));
  expect(-100, -100, Reason::Slowed, ask(-32768, -32768, kGood));
}

static void test_stops_when_commands_stop() {
  Safety safety;
  safety.request(200, 200, 1000);
  expect(200, 200, Reason::Moving, safety.decide(kGood, 1300));
  expect(0, 0, Reason::CommandLost, safety.decide(kGood, 1301));
}

static void test_a_finished_stop_is_not_a_lost_command() {
  Safety safety;
  safety.request(0, 0, 1000);
  expect(0, 0, Reason::Idle, safety.decide(kGood, 2000));
}

static void test_a_lost_command_never_comes_back_when_the_clock_wraps() {
  Safety safety;
  safety.request(200, 200, 1000);
  safety.decide(kGood, 2000);
  expect(0, 0, Reason::CommandLost, safety.decide(kGood, 1000));
}

static void test_keeps_driving_across_the_clock_wrap() {
  Safety safety;
  safety.request(200, 200, 0xFFFFFFF0);
  expect(200, 200, Reason::Moving, safety.decide(kGood, 100));
  expect(0, 0, Reason::CommandLost, safety.decide(kGood, 400));
}

static void test_slows_down_with_distance_then_stops() {
  expect(200, 200, Reason::Moving, ask(200, 200, at(80)));
  expect(167, 167, Reason::Slowed, ask(200, 200, at(50)));
  expect(82, 82, Reason::Slowed, ask(200, 200, at(21)));
  expect(0, 0, Reason::Obstacle, ask(200, 200, at(20)));
  expect(0, 0, Reason::Obstacle,
         ask(200, 200, {{DistanceState::TooClose, 0}, Motion::Steady, Battery::Good, false}));
}

static void test_slowing_keeps_the_curve() {
  expect(167, 83, Reason::Slowed, ask(200, 100, at(50)));
}

static void test_may_turn_away_or_reverse_from_an_obstacle() {
  expect(150, -150, Reason::Moving, ask(150, -150, at(5)));
  expect(-90, -90, Reason::Moving, ask(-90, -90, at(5)));
}

static void test_crawls_without_a_working_sensor() {
  const Readings noDistance = {{DistanceState::Fault, 0}, Motion::Steady, Battery::Good, false};
  expect(80, 80, Reason::Slowed, ask(200, 200, noDistance));
  expect(80, -80, Reason::Slowed, ask(200, -200, noDistance));
  expect(-80, -80, Reason::Slowed, ask(-200, -200, noDistance));
  expect(80, 80, Reason::Slowed, ask(200, 200, with(Motion::Fault)));
}

static void test_reverses_slowly_and_briefly() {
  Safety safety;
  for (uint32_t now = 0; now <= 1500; now += 100) {
    safety.request(-200, -200, now);
    expect(-100, -100, Reason::Slowed, safety.decide(kGood, now));
  }
  safety.request(-200, -200, 1600);
  expect(0, 0, Reason::ReverseLimit, safety.decide(kGood, 1600));
  safety.request(0, 0, 1700);
  safety.decide(kGood, 1700);
  safety.request(-200, -200, 1800);
  expect(-100, -100, Reason::Slowed, safety.decide(kGood, 1800));
}

static void test_a_bump_tilt_or_lift_stops_until_the_driver_lets_go() {
  const Readings causes[] = {with(Motion::Bump), with(Motion::Tilt), kLifted};
  const Reason reasons[] = {Reason::Bump, Reason::Tilt, Reason::Lift};
  for (uint8_t i = 0; i < 3; ++i) {
    Safety safety;
    safety.request(200, 200, 0);
    expect(0, 0, reasons[i], safety.decide(causes[i], 0));
    safety.request(200, 200, 100);
    expect(0, 0, reasons[i], safety.decide(kGood, 100));
    expect(0, 0, Reason::CommandLost, safety.decide(kGood, 401));
    safety.request(200, 200, 500);
    expect(200, 200, Reason::Moving, safety.decide(kGood, 500));
  }
}

static void test_does_not_start_while_tilted() {
  Safety safety;
  safety.decide(with(Motion::Tilt), 0);
  safety.request(200, 200, 100);
  expect(0, 0, Reason::Tilt, safety.decide(with(Motion::Tilt), 100));
}

static void test_battery() {
  expect(200, 200, Reason::Moving, ask(200, 200, {kClear, Motion::Steady, Battery::Warn, false}));
  expect(0, 0, Reason::BatteryLow, ask(200, 200, {kClear, Motion::Steady, Battery::Low, false}));
  expect(0, 0, Reason::BatteryLow, ask(100, -100, {kClear, Motion::Steady, Battery::Low, false}));
}

static void test_combined_faults_use_the_strictest_rule() {
  const Distance fault = {DistanceState::Fault, 0};
  expect(0, 0, Reason::Tilt, ask(200, 200, {fault, Motion::Tilt, Battery::Low, false}));
  expect(0, 0, Reason::Lift, ask(200, 200, {fault, Motion::Fault, Battery::Low, true}));
  expect(0, 0, Reason::BatteryLow, ask(200, 200, {fault, Motion::Fault, Battery::Low, false}));
  expect(0, 0, Reason::Obstacle,
         ask(200, 200, {{DistanceState::Valid, 10}, Motion::Fault, Battery::Warn, false}));
}

static void test_a_curve_in_reverse_is_slowed_too() {
  expect(-25, -100, Reason::Slowed, ask(-50, -200, kGood));
  expect(-100, -25, Reason::Slowed, ask(-200, -50, kGood));
}

static void test_an_obstacle_stop_survives_confusing_readings() {
  const Readings confused = {{DistanceState::Fault, 0}, Motion::Steady, Battery::Good, false};
  Safety safety;
  safety.request(200, 200, 0);
  expect(0, 0, Reason::Obstacle, safety.decide(at(15), 0));
  safety.request(200, 200, 100);
  expect(0, 0, Reason::Obstacle, safety.decide(confused, 100));
  expect(0, 0, Reason::CommandLost, safety.decide(confused, 500));
  safety.request(200, 200, 600);
  expect(80, 80, Reason::Slowed, safety.decide(confused, 600));
}

static void test_drives_on_when_the_obstacle_is_gone() {
  Safety safety;
  safety.request(200, 200, 0);
  expect(0, 0, Reason::Obstacle, safety.decide(at(15), 0));
  expect(200, 200, Reason::Moving, safety.decide(kGood, 100));
  const Readings confused = {{DistanceState::Fault, 0}, Motion::Steady, Battery::Good, false};
  expect(80, 80, Reason::Slowed, safety.decide(confused, 200));
}

static void test_the_button_stops_until_the_driver_lets_go() {
  Safety safety;
  safety.request(200, 200, 0);
  safety.halt();
  expect(0, 0, Reason::Button, safety.decide(kGood, 0));
  safety.request(200, 200, 100);
  expect(0, 0, Reason::Button, safety.decide(kGood, 100));
  safety.decide(kGood, 500);
  safety.request(200, 200, 600);
  expect(200, 200, Reason::Moving, safety.decide(kGood, 600));
}

static void test_the_button_does_not_undo_a_bump_stop() {
  Safety safety;
  safety.request(200, 200, 0);
  safety.decide(with(Motion::Bump), 0);
  safety.halt();
  safety.request(200, 200, 100);
  expect(0, 0, Reason::Bump, safety.decide(kGood, 100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_stands_still_until_asked);
  RUN_TEST(test_passes_a_safe_request_through);
  RUN_TEST(test_limits_absurd_requests);
  RUN_TEST(test_stops_when_commands_stop);
  RUN_TEST(test_a_finished_stop_is_not_a_lost_command);
  RUN_TEST(test_a_lost_command_never_comes_back_when_the_clock_wraps);
  RUN_TEST(test_keeps_driving_across_the_clock_wrap);
  RUN_TEST(test_slows_down_with_distance_then_stops);
  RUN_TEST(test_slowing_keeps_the_curve);
  RUN_TEST(test_may_turn_away_or_reverse_from_an_obstacle);
  RUN_TEST(test_crawls_without_a_working_sensor);
  RUN_TEST(test_reverses_slowly_and_briefly);
  RUN_TEST(test_a_bump_tilt_or_lift_stops_until_the_driver_lets_go);
  RUN_TEST(test_does_not_start_while_tilted);
  RUN_TEST(test_battery);
  RUN_TEST(test_combined_faults_use_the_strictest_rule);
  RUN_TEST(test_a_curve_in_reverse_is_slowed_too);
  RUN_TEST(test_an_obstacle_stop_survives_confusing_readings);
  RUN_TEST(test_drives_on_when_the_obstacle_is_gone);
  RUN_TEST(test_the_button_stops_until_the_driver_lets_go);
  RUN_TEST(test_the_button_does_not_undo_a_bump_stop);
  return UNITY_END();
}
