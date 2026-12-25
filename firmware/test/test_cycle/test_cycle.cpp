#include <unity.h>

#include <cmath>
#include <initializer_list>

#include "card_cycle.h"

using namespace fdb;

void setUp() {}
void tearDown() {}

static double lum(uint32_t c) {
  double v[3];
  for (int i = 0; i < 3; ++i) {
    const double x = (c >> (16 - 8 * i) & 255) / 255.0;
    v[i] = x <= 0.03928 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
  }
  return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}

void test_every_pair_is_readable() {  // WCAG AA for text
  for (int i = 0; i < N_PALETTE; ++i) {
    const Look l = look_steady(i);
    const double a = lum(l.bg), b = lum(l.fg), hi = a > b ? a : b, lo = a > b ? b : a;
    TEST_ASSERT_TRUE_MESSAGE((hi + 0.05) / (lo + 0.05) >= 4.5, "contrast");
  }
}
void test_full_contrast_until_the_fade() {
  const Look l = look_at(FADE_FROM_MS);
  TEST_ASSERT_EQUAL_HEX32(PALETTE[0], l.bg);
  TEST_ASSERT_EQUAL_HEX32(PALETTE[1], l.fg);
  TEST_ASSERT_TRUE(l.glass == 1 && l.labels == 1);
}
void test_background_moves_steadily_to_the_text_colour() {
  float last = 1;
  for (int t = FADE_FROM_MS + 500; t < FADE_TO_MS; t += 500) {
    const Look l = look_at(t);
    TEST_ASSERT_EQUAL_HEX32(PALETTE[1], l.fg);
    TEST_ASSERT_TRUE(l.glass < last);
    last = l.glass;
  }
}
void test_five_seconds_of_one_colour() {
  TEST_ASSERT_EQUAL(5000, CARD_MS - FADE_TO_MS);
  for (int t : {FADE_TO_MS, FADE_TO_MS + 2500, CARD_MS - 1}) {
    const Look l = look_at(t);
    TEST_ASSERT_EQUAL_HEX32(PALETTE[1], l.bg);
    TEST_ASSERT_EQUAL_HEX32(PALETTE[1], l.fg);
    TEST_ASSERT_TRUE(l.glass == 0);
  }
}
void test_next_card_grows_out_of_that_colour() {
  for (int64_t n = 0; n < 2 * N_PALETTE; ++n) {
    const Look end = look_at((n + 1) * CARD_MS - 1), next = look_at((n + 1) * CARD_MS);
    TEST_ASSERT_EQUAL_HEX32(end.bg, next.bg);
    TEST_ASSERT_TRUE(next.fg != next.bg);
    TEST_ASSERT_TRUE(next.labels == 0);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_pair_is_readable);
  RUN_TEST(test_full_contrast_until_the_fade);
  RUN_TEST(test_background_moves_steadily_to_the_text_colour);
  RUN_TEST(test_five_seconds_of_one_colour);
  RUN_TEST(test_next_card_grows_out_of_that_colour);
  return UNITY_END();
}
