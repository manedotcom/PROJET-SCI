#include <unity.h>
#include "payload.h"

void setUp() {}
void tearDown() {}

void test_pack_matches_codec_bytes() {
  const uint8_t expected[6] = {0x1B, 0x00, 0x08, 0x34, 0x7F, 0xFF};
  uint8_t out[6];
  packUplink(27, false, 2100, out);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, out, 6);
}

void test_relay_on_sets_byte_1() {
  uint8_t out[6];
  packUplink(27, true, 2100, out);
  TEST_ASSERT_EQUAL_UINT8(1, out[1]);
}

void test_percent_limits() {
  TEST_ASSERT_EQUAL_UINT8(0, moistureToPercent(3000, 3000, 1300));
  TEST_ASSERT_EQUAL_UINT8(100, moistureToPercent(1300, 3000, 1300));
  TEST_ASSERT_EQUAL_UINT8(0, moistureToPercent(4095, 3000, 1300));
  TEST_ASSERT_EQUAL_UINT8(100, moistureToPercent(500, 3000, 1300));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_pack_matches_codec_bytes);
  RUN_TEST(test_relay_on_sets_byte_1);
  RUN_TEST(test_percent_limits);
  return UNITY_END();
}
