#include <unity.h>

#include "ota_rules.h"

using fdb::ota_due;

static const char* PRE = "https://example.github.io/fdb/";
static const char* URL = "https://example.github.io/fdb/firmware-2.bin";

void setUp() {}
void tearDown() {}

void test_newer_version() { TEST_ASSERT_TRUE(ota_due(2, 1, 0, 0, URL, PRE)); }
void test_same_or_older() {
  TEST_ASSERT_FALSE(ota_due(1, 1, 0, 0, URL, PRE));
  TEST_ASSERT_FALSE(ota_due(0, 1, 0, 0, URL, PRE));
}
void test_gives_up_on_a_bad_version() {
  TEST_ASSERT_TRUE(ota_due(2, 1, 2, 1, URL, PRE));
  TEST_ASSERT_FALSE(ota_due(2, 1, 2, 2, URL, PRE));
  TEST_ASSERT_TRUE(ota_due(3, 1, 2, 2, URL, PRE));
}
void test_untrusted_links() {
  TEST_ASSERT_FALSE(ota_due(2, 1, 0, 0, "https://evil.example/firmware-2.bin", PRE));
  TEST_ASSERT_FALSE(ota_due(2, 1, 0, 0, "http://example.github.io/fdb/firmware-2.bin", PRE));
  TEST_ASSERT_FALSE(ota_due(2, 1, 0, 0, "", PRE));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_newer_version);
  RUN_TEST(test_same_or_older);
  RUN_TEST(test_gives_up_on_a_bad_version);
  RUN_TEST(test_untrusted_links);
  return UNITY_END();
}
