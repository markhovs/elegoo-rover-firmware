#include <ramp.h>
#include <unity.h>

using rover::Ramp;

void setUp() {}
void tearDown() {}

// Calls the ramp every millisecond, like the main loop, and returns the last speed.
static int16_t run(Ramp &ramp, int16_t target, uint32_t &now, uint16_t ms) {
  int16_t speed = 0;
  while (ms-- > 0) speed = ramp.next(target, ++now);
  return speed;
}

static void test_speed_builds_up_gradually() {
  Ramp ramp;
  uint32_t now = 5000;
  run(ramp, 0, now, 10);
  TEST_ASSERT_EQUAL_INT16(1, run(ramp, 80, now, 3));
  TEST_ASSERT_EQUAL_INT16(40, run(ramp, 80, now, 117));
  TEST_ASSERT_EQUAL_INT16(80, run(ramp, 80, now, 120));
  TEST_ASSERT_EQUAL_INT16(80, run(ramp, 80, now, 500));
}

static void test_reverse_builds_up_too() {
  Ramp ramp;
  uint32_t now = 5000;
  run(ramp, 0, now, 10);
  TEST_ASSERT_EQUAL_INT16(-40, run(ramp, -80, now, 120));
  TEST_ASSERT_EQUAL_INT16(-80, run(ramp, -80, now, 120));
}

static void test_stopping_and_slowing_are_immediate() {
  Ramp ramp;
  uint32_t now = 5000;
  run(ramp, 0, now, 10);
  run(ramp, 200, now, 1000);
  TEST_ASSERT_EQUAL_INT16(80, run(ramp, 80, now, 1));
  TEST_ASSERT_EQUAL_INT16(0, run(ramp, 0, now, 1));
  TEST_ASSERT_EQUAL_INT16(1, run(ramp, 80, now, 3));
}

static void test_changing_direction_starts_from_zero() {
  Ramp ramp;
  uint32_t now = 5000;
  run(ramp, 0, now, 10);
  run(ramp, 80, now, 1000);
  TEST_ASSERT_EQUAL_INT16(0, run(ramp, -80, now, 1));
  TEST_ASSERT_EQUAL_INT16(-1, run(ramp, -80, now, 3));
}

static void test_a_late_call_does_not_jump() {
  Ramp ramp;
  TEST_ASSERT_LESS_OR_EQUAL_INT16(10, ramp.next(80, 100000));
  TEST_ASSERT_LESS_OR_EQUAL_INT16(20, ramp.next(80, 200000));
}

static void test_survives_the_clock_wrapping() {
  Ramp ramp;
  uint32_t now = 0xFFFFFFFFUL - 60;
  run(ramp, 0, now, 1);
  TEST_ASSERT_EQUAL_INT16(40, run(ramp, 80, now, 120));
}

static void test_turning_does_not_roll_forward_first() {
  rover::Ramps ramps;
  uint32_t now = 5000;
  while (now < 6000) ramps.update(160, 160, ++now);
  TEST_ASSERT_EQUAL_INT16(160, ramps.left());
  TEST_ASSERT_EQUAL_INT16(160, ramps.right());
  while (now < 7000) {
    ramps.update(-130, 130, ++now);
    TEST_ASSERT_EQUAL_INT16(0, ramps.left() + ramps.right());
  }
  TEST_ASSERT_EQUAL_INT16(130, ramps.right());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_speed_builds_up_gradually);
  RUN_TEST(test_reverse_builds_up_too);
  RUN_TEST(test_stopping_and_slowing_are_immediate);
  RUN_TEST(test_changing_direction_starts_from_zero);
  RUN_TEST(test_a_late_call_does_not_jump);
  RUN_TEST(test_survives_the_clock_wrapping);
  RUN_TEST(test_turning_does_not_roll_forward_first);
  return UNITY_END();
}
