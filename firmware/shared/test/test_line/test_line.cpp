#include <command.h>
#include <flash_text.h>
#include <line.h>
#include <string.h>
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

static void test_opens_a_good_line_only() {
  char good[] = "123456789*29B1";
  TEST_ASSERT_TRUE(rover::openLine(good));
  TEST_ASSERT_EQUAL_STRING("123456789", good);
  const char *const damaged[] = {"", "*", "*29B1", "123456789", "123456788*29B1", "123456789*29b1",
                                 "123456789*29B12", "123456789*29B"};
  for (const char *text : damaged) {
    char copy[32];
    strcpy(copy, text);
    TEST_ASSERT_FALSE_MESSAGE(rover::openLine(copy), text);
  }
}

static void test_writes_fields() {
  char text[64];
  rover::LineWriter line(text, sizeof text);
  line.begin(ROVER_TEXT("sensors"));
  line.add(ROVER_TEXT("a"), 0);
  line.add(ROVER_TEXT("b"), -2147483647 - 1);
  line.add(ROVER_TEXT("c"), 1023);
  line.addText(ROVER_TEXT("d"), ROVER_TEXT("ok"));
  TEST_ASSERT_TRUE(line.seal());
  TEST_ASSERT_TRUE(rover::openLine(text));
  TEST_ASSERT_EQUAL_STRING("sensors a=0 b=-2147483648 c=1023 d=ok", text);
}

static void test_a_line_that_does_not_fit_is_refused() {
  for (size_t capacity = 1; capacity < 5 + rover::kSealSize; ++capacity) {
    char text[16];
    memset(text, 'x', sizeof text);
    rover::LineWriter line(text, capacity);
    line.begin(ROVER_TEXT("a"));
    line.add(ROVER_TEXT("b"), 5);
    TEST_ASSERT_FALSE(line.seal());
    TEST_ASSERT_EQUAL('x', text[capacity]);
  }
}

static void expectCommand(rover::CommandType type, int16_t left, int16_t right, const char *text) {
  const rover::Command command = rover::parseCommand(text);
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(static_cast<uint8_t>(type), static_cast<uint8_t>(command.type), text);
  TEST_ASSERT_EQUAL_INT16(left, command.left);
  TEST_ASSERT_EQUAL_INT16(right, command.right);
}

static void test_reads_commands() {
  using rover::CommandType;
  expectCommand(CommandType::Stop, 0, 0, "stop");
  expectCommand(CommandType::Drive, 160, -90, "drive 160 -90");
  const char *const wrong[] = {"", "stopp", "drive", "drive 1", "drive 1 ", "drive a 1", "drive 1 2 3",
                               "drive 1 256", "drive 99999999999 1", "drive - 1", "drive  1 2"};
  for (const char *text : wrong) expectCommand(CommandType::Unknown, 0, 0, text);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_appends_the_checksum_in_hex);
  RUN_TEST(test_fits_exactly);
  RUN_TEST(test_refuses_when_one_byte_short);
  RUN_TEST(test_opens_a_good_line_only);
  RUN_TEST(test_writes_fields);
  RUN_TEST(test_a_line_that_does_not_fit_is_refused);
  RUN_TEST(test_reads_commands);
  return UNITY_END();
}
