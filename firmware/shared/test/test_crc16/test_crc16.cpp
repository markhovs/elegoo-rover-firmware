#include <crc16.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

static const uint8_t kCheck[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};

static void test_matches_the_published_check_value() {
  TEST_ASSERT_EQUAL_HEX16(0x29B1, rover::crc16(kCheck, sizeof kCheck));
}

static void test_empty_input_gives_the_initial_value() {
  TEST_ASSERT_EQUAL_HEX16(0xFFFF, rover::crc16(nullptr, 0));
}

static void test_any_single_flipped_bit_changes_the_result() {
  const uint16_t good = rover::crc16(kCheck, sizeof kCheck);
  for (size_t bit = 0; bit < sizeof kCheck * 8; ++bit) {
    uint8_t damaged[sizeof kCheck];
    for (size_t i = 0; i < sizeof kCheck; ++i) damaged[i] = kCheck[i];
    damaged[bit / 8] = static_cast<uint8_t>(damaged[bit / 8] ^ (1U << (bit % 8)));
    TEST_ASSERT_NOT_EQUAL(good, rover::crc16(damaged, sizeof damaged));
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_matches_the_published_check_value);
  RUN_TEST(test_empty_input_gives_the_initial_value);
  RUN_TEST(test_any_single_flipped_bit_changes_the_result);
  return UNITY_END();
}
