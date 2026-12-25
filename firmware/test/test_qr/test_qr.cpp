#include <unity.h>

#include "qr_fit.h"
#include "qr_view.h"

using fdb::QrView;

void setUp() {}
void tearDown() {}

void test_closes_after_30_s() {
  QrView q;
  q.open(1000);
  TEST_ASSERT_EQUAL(30, q.seconds_left(1000));
  TEST_ASSERT_TRUE(q.update(30999));
  TEST_ASSERT_EQUAL(1, q.seconds_left(30999));
  TEST_ASSERT_FALSE(q.update(31000));
  TEST_ASSERT_EQUAL(0, q.seconds_left(31000));
}
void test_same_card_afterwards() {
  QrView q;
  q.open(5000);
  TEST_ASSERT_EQUAL(5000, q.card_time(20000));
  q.close(20000);
  TEST_ASSERT_EQUAL(5000, q.card_time(20000));
  TEST_ASSERT_EQUAL(6000, q.card_time(21000));
}
void test_second_tap_does_not_extend() {
  QrView q;
  q.open(0);
  q.open(20000);
  TEST_ASSERT_FALSE(q.update(30000));
}
void test_close_when_not_open() {
  QrView q;
  q.close(9000);
  TEST_ASSERT_EQUAL(9000, q.card_time(9000));
}

void test_fit_short_link() {  // 112 bytes: 45 squares
  const auto f = fdb::qr_fit(112, 456);
  TEST_ASSERT_EQUAL(45 * 9, f.code);
  TEST_ASSERT_EQUAL(49 * 9, f.box);
}
void test_fit_real_link() {  // 204 bytes: 57 squares
  const auto f = fdb::qr_fit(204, 456);
  TEST_ASSERT_EQUAL(57 * 7, f.code);
  TEST_ASSERT_EQUAL(61 * 7, f.box);
}
void test_fit_too_long() { TEST_ASSERT_EQUAL(0, fdb::qr_fit(5000, 456).code); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_closes_after_30_s);
  RUN_TEST(test_same_card_afterwards);
  RUN_TEST(test_second_tap_does_not_extend);
  RUN_TEST(test_close_when_not_open);
  RUN_TEST(test_fit_short_link);
  RUN_TEST(test_fit_real_link);
  RUN_TEST(test_fit_too_long);
  return UNITY_END();
}
