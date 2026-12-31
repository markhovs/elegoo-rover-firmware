#include <line.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

static void test_appends_the_checksum_in_hex() {
  char text[32] = "123456789";
  TEST_ASSERT_TRUE(rover::sealLine(text, sizeof text));
  TEST_ASSERT_EQUAL_STRING("123456789*29B1", text);
}

static void test_fits_exactly() {
  char text[9 + rover::kSealSize] = "123456789";
  TEST_ASSERT_TRUE(rover::sealLine(text, sizeof text));
  TEST_ASSERT_EQUAL_STRING("123456789*29B1", text);
}

static void test_refuses_when_one_byte_short() {
  char text[9 + rover::kSealSize - 1] = "123456789";
  TEST_ASSERT_FALSE(rover::sealLine(text, sizeof text));
  TEST_ASSERT_EQUAL_STRING("123456789", text);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_appends_the_checksum_in_hex);
  RUN_TEST(test_fits_exactly);
  RUN_TEST(test_refuses_when_one_byte_short);
  return UNITY_END();
}
