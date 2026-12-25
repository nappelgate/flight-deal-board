#include <unity.h>

#include "tz.h"

using fdb::posix_tz;

void setUp() {}
void tearDown() {}

void test_us_zones() {
  TEST_ASSERT_EQUAL_STRING("PST8PDT,M3.2.0,M11.1.0", posix_tz("America/Los_Angeles").c_str());
  TEST_ASSERT_EQUAL_STRING("CST6CDT,M3.2.0,M11.1.0", posix_tz("America/Chicago").c_str());
}
void test_arizona_has_no_dst() { TEST_ASSERT_EQUAL_STRING("MST7", posix_tz("America/Phoenix").c_str()); }
void test_unknown_is_utc() {
  TEST_ASSERT_EQUAL_STRING("UTC0", posix_tz("Mars/Olympus").c_str());
  TEST_ASSERT_EQUAL_STRING("UTC0", posix_tz("").c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_us_zones);
  RUN_TEST(test_arizona_has_no_dst);
  RUN_TEST(test_unknown_is_utc);
  return UNITY_END();
}
