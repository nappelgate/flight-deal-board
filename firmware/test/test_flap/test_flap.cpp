#include <unity.h>

#include "flap_motion.h"

using namespace fdb;

constexpr int N = 45;

void setUp() {}
void tearDown() {}

void test_no_change_is_done_at_once() {
  const auto f = flap_at(5, 5, N, 0);
  TEST_ASSERT_TRUE(f.done);
  TEST_ASSERT_EQUAL(5, f.to);
}
void test_steps_through_letters_in_order() {
  auto f = flap_at(1, 3, N, 0);
  TEST_ASSERT_EQUAL(1, f.from);
  TEST_ASSERT_EQUAL(2, f.to);
  TEST_ASSERT_EQUAL(0, f.phase);
  f = flap_at(1, 3, N, FLAP_STEP_MS + FLAP_STEP_MS / 2);
  TEST_ASSERT_EQUAL(2, f.from);
  TEST_ASSERT_EQUAL(3, f.to);
  TEST_ASSERT_INT_WITHIN(4, 128, f.phase);
  TEST_ASSERT_FALSE(f.done);
  f = flap_at(1, 3, N, 2 * FLAP_STEP_MS);
  TEST_ASSERT_TRUE(f.done);
  TEST_ASSERT_EQUAL(3, f.to);
}
void test_wraps_past_the_last_letter() {
  const auto f = flap_at(N - 1, 1, N, FLAP_STEP_MS);
  TEST_ASSERT_EQUAL(0, f.from);
  TEST_ASSERT_EQUAL(1, f.to);
}
void test_long_trips_skip_ahead() {
  auto f = flap_at(2, 40, N, 0);
  TEST_ASSERT_EQUAL(2, f.from);
  TEST_ASSERT_EQUAL(40 - FLAP_MAX_STEPS + 1, f.to);
  f = flap_at(2, 40, N, FLAP_MAX_STEPS * FLAP_STEP_MS);
  TEST_ASSERT_TRUE(f.done);
  TEST_ASSERT_EQUAL(40, f.to);
}
void test_waits_for_its_turn() {
  const auto f = flap_at(1, 3, N, -10);
  TEST_ASSERT_EQUAL(1, f.from);
  TEST_ASSERT_EQUAL(0, f.phase);
  TEST_ASSERT_FALSE(f.done);
}

// Which line of which letter shows on line y of a 68-line cell
void test_lines_at_the_start_show_the_old_letter() {
  for (int y = 0; y < 68; ++y) {
    const auto l = flap_line(y, 68, 0);
    TEST_ASSERT_FALSE(l.next);
    TEST_ASSERT_EQUAL(y, l.y);
  }
}
void test_lines_halfway_are_new_above_old_below() {
  TEST_ASSERT_TRUE(flap_line(0, 68, 128).next);
  TEST_ASSERT_TRUE(flap_line(33, 68, 128).next);
  TEST_ASSERT_FALSE(flap_line(35, 68, 128).next);
  TEST_ASSERT_FALSE(flap_line(67, 68, 128).next);
}
void test_falling_flap_shrinks_towards_the_hinge() {
  const auto edge = flap_line(0, 68, 85);  // 60 degrees: the flap covers the lower half of the top
  TEST_ASSERT_TRUE(edge.next);
  const auto flap = flap_line(25, 68, 85);
  TEST_ASSERT_FALSE(flap.next);
  TEST_ASSERT_INT_WITHIN(2, 16, flap.y);
}
void test_lines_stay_inside_their_half() {
  for (int p = 0; p < 256; ++p)
    for (int y = 0; y < 68; ++y) {
      const auto l = flap_line(y, 68, p);
      TEST_ASSERT_TRUE(l.y >= (y < 34 ? 0 : 34) && l.y < (y < 34 ? 34 : 68));
    }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_no_change_is_done_at_once);
  RUN_TEST(test_steps_through_letters_in_order);
  RUN_TEST(test_wraps_past_the_last_letter);
  RUN_TEST(test_long_trips_skip_ahead);
  RUN_TEST(test_waits_for_its_turn);
  RUN_TEST(test_lines_at_the_start_show_the_old_letter);
  RUN_TEST(test_lines_halfway_are_new_above_old_below);
  RUN_TEST(test_falling_flap_shrinks_towards_the_hinge);
  RUN_TEST(test_lines_stay_inside_their_half);
  return UNITY_END();
}
