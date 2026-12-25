#include <unity.h>

#include <string>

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
void test_passes_every_letter_on_the_way() {
  for (int k = 0; k < N - 1; ++k) {  // one letter back is nearly a full turn
    const auto f = flap_at(10, 9, N, k * FLAP_STEP_MS);
    TEST_ASSERT_EQUAL((10 + k) % N, f.from);
    TEST_ASSERT_EQUAL((11 + k) % N, f.to);
    TEST_ASSERT_FALSE(f.done);
  }
  TEST_ASSERT_TRUE(flap_at(10, 9, N, (N - 1) * FLAP_STEP_MS).done);
}
void test_countdown_reel_drops_one_flap_a_second() {
  const std::string reel = COUNTDOWN_REEL;
  for (char c = '9'; c > '0'; --c) TEST_ASSERT_EQUAL(reel.find(c) + 1, reel.find(static_cast<char>(c - 1)));
  TEST_ASSERT_EQUAL_STRING("20", countdown_text(20).c_str());
  TEST_ASSERT_EQUAL_STRING(" 9", countdown_text(9).c_str());
  TEST_ASSERT_EQUAL_STRING("  ", countdown_text(-1).c_str());
  TEST_ASSERT_EQUAL_STRING("99", countdown_text(250).c_str());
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

void test_all_lines_at_once_match() {
  FlapLine all[68];
  for (int p = 0; p < 256; p += 5) {
    flap_lines(68, p, all);
    for (int y = 0; y < 68; ++y) {
      const auto l = flap_line(y, 68, p);
      TEST_ASSERT_EQUAL(l.y, all[y].y);
      TEST_ASSERT_EQUAL(l.next, all[y].next);
    }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_no_change_is_done_at_once);
  RUN_TEST(test_steps_through_letters_in_order);
  RUN_TEST(test_wraps_past_the_last_letter);
  RUN_TEST(test_passes_every_letter_on_the_way);
  RUN_TEST(test_countdown_reel_drops_one_flap_a_second);
  RUN_TEST(test_waits_for_its_turn);
  RUN_TEST(test_lines_at_the_start_show_the_old_letter);
  RUN_TEST(test_lines_halfway_are_new_above_old_below);
  RUN_TEST(test_falling_flap_shrinks_towards_the_hinge);
  RUN_TEST(test_lines_stay_inside_their_half);
  RUN_TEST(test_all_lines_at_once_match);
  return UNITY_END();
}
