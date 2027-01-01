#include <nec.h>
#include <unity.h>

using rover::NecDecoder;

void setUp() {}
void tearDown() {}

static constexpr uint32_t kHeader = 13500;
static constexpr uint32_t kRepeat = 11250;
static constexpr uint32_t kUp = 0xB946FF00;  // address 0, key 0x46, each with its inverse

static bool send(NecDecoder &decoder, uint32_t frame, uint8_t bits = 32) {
  bool pressed = decoder.onInterval(kHeader);
  for (uint8_t i = 0; i < bits; ++i) {
    pressed = decoder.onInterval((frame >> i) & 1 ? 2250 : 1125);
  }
  return pressed;
}

static void test_decodes_the_up_arrow() {
  NecDecoder decoder;
  TEST_ASSERT_TRUE(send(decoder, kUp));
  TEST_ASSERT_EQUAL_HEX8(0x46, decoder.key());
}

static void test_a_held_key_repeats() {
  NecDecoder decoder;
  send(decoder, kUp);
  for (uint8_t i = 0; i < 3; ++i) {
    TEST_ASSERT_FALSE(decoder.onInterval(97000));
    TEST_ASSERT_TRUE(decoder.onInterval(kRepeat));
    TEST_ASSERT_EQUAL_HEX8(0x46, decoder.key());
  }
}

static void test_a_repeat_after_a_long_gap_is_ignored() {
  NecDecoder decoder;
  send(decoder, kUp);
  decoder.onInterval(250000);
  TEST_ASSERT_FALSE(decoder.onInterval(kRepeat));
}

static void test_a_repeat_after_a_long_disturbance_is_ignored() {
  NecDecoder decoder;
  send(decoder, kUp);
  // No single gap is long, but the remote wasn't understood for over 300 ms.
  for (uint8_t i = 0; i < 4; ++i) TEST_ASSERT_FALSE(decoder.onInterval(80000));
  TEST_ASSERT_FALSE(decoder.onInterval(kRepeat));
}

static void test_a_repeat_without_a_key_is_ignored() {
  NecDecoder decoder;
  TEST_ASSERT_FALSE(decoder.onInterval(kRepeat));
}

static void test_a_damaged_frame_is_ignored() {
  NecDecoder decoder;
  TEST_ASSERT_FALSE(send(decoder, kUp ^ 0x00010000));
  TEST_ASSERT_FALSE(send(decoder, kUp, 31));
}

static void test_a_damaged_frame_does_not_repeat_the_old_key() {
  NecDecoder decoder;
  send(decoder, kUp);
  send(decoder, kUp ^ 0x00010000);
  TEST_ASSERT_FALSE(decoder.onInterval(kRepeat));
}

static void test_other_remotes_are_ignored() {
  NecDecoder decoder;
  TEST_ASSERT_FALSE(send(decoder, 0xB946FE01));
}

static void test_one_missed_repeat_does_not_end_the_press() {
  NecDecoder decoder;
  send(decoder, kUp);
  decoder.onInterval(97000);
  TEST_ASSERT_TRUE(decoder.onInterval(kRepeat));
  decoder.onInterval(205000);  // one repeat never arrived
  TEST_ASSERT_TRUE(decoder.onInterval(kRepeat));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_decodes_the_up_arrow);
  RUN_TEST(test_a_held_key_repeats);
  RUN_TEST(test_a_repeat_after_a_long_gap_is_ignored);
  RUN_TEST(test_a_repeat_after_a_long_disturbance_is_ignored);
  RUN_TEST(test_a_repeat_without_a_key_is_ignored);
  RUN_TEST(test_a_damaged_frame_is_ignored);
  RUN_TEST(test_a_damaged_frame_does_not_repeat_the_old_key);
  RUN_TEST(test_other_remotes_are_ignored);
  RUN_TEST(test_one_missed_repeat_does_not_end_the_press);
  return UNITY_END();
}
