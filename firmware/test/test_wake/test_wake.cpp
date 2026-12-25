#include <unity.h>

#include "tap_wake.h"

using fdb::TapWake;

void setUp() {}
void tearDown() {}

void test_asleep_until_touched() {
  TapWake w;
  TEST_ASSERT_FALSE(w.awake(0));
  TEST_ASSERT_FALSE(w.awake(5000));
}
void test_tap_wakes_for_a_minute() {
  TapWake w;
  w.touch(true, false, 1000);
  w.touch(false, true, 1100);
  TEST_ASSERT_TRUE(w.awake(60999));
  TEST_ASSERT_FALSE(w.awake(61000));
}
void test_further_tap_restarts_the_minute() {
  TapWake w;
  w.touch(true, false, 1000);
  w.touch(false, true, 1100);
  w.touch(true, true, 50000);
  TEST_ASSERT_TRUE(w.awake(109999));
  TEST_ASSERT_FALSE(w.awake(110000));
}
void test_waking_tap_presses_nothing_even_if_held() {
  TapWake w;
  TEST_ASSERT_FALSE(w.touch(true, false, 1000));
  TEST_ASSERT_FALSE(w.touch(true, true, 1300));  // the light is on now, same finger
  TEST_ASSERT_FALSE(w.touch(false, true, 1400));
  TEST_ASSERT_TRUE(w.touch(true, true, 2000));   // next tap works as usual
}
void test_daytime_taps_work_as_before() {
  TapWake w;
  TEST_ASSERT_TRUE(w.touch(true, true, 1000));
  TEST_ASSERT_FALSE(w.touch(false, true, 1100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_asleep_until_touched);
  RUN_TEST(test_tap_wakes_for_a_minute);
  RUN_TEST(test_further_tap_restarts_the_minute);
  RUN_TEST(test_waking_tap_presses_nothing_even_if_held);
  RUN_TEST(test_daytime_taps_work_as_before);
  return UNITY_END();
}
