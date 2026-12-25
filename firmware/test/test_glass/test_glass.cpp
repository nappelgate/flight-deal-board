#include <unity.h>

#include <vector>

#include "card_cycle.h"
#include "glass.h"

using namespace fdb;

void setUp() {}
void tearDown() {}

static std::vector<uint16_t> pane(const Look& l, float strength) {
  std::vector<uint16_t> px(52 * 68);
  draw_glass(52, 68, 9, l.bg, l.fg, strength, px.data(), 52);
  return px;
}
static int luma(uint16_t c) { return (c >> 11) * 2 + (c >> 5 & 63) * 2 + (c & 31); }

void test_565() {
  TEST_ASSERT_EQUAL_HEX16(0xFFFF, to565(0xFFFFFF));
  TEST_ASSERT_EQUAL_HEX16(0xF800, to565(0xFF0000));
  TEST_ASSERT_EQUAL_HEX16(0x0861, to565(0x0C0C0C));
}
void test_corners_match_the_background() {
  for (int n = 0; n < N_PALETTE; ++n) {
    const Look l = look_steady(n);
    const auto px = pane(l, 1);
    for (int at : {0, 51, 67 * 52, 68 * 52 - 1}) TEST_ASSERT_EQUAL_HEX16(to565(l.bg), px[at]);
  }
}
void test_gone_at_zero() {
  const Look l = look_steady(2);
  for (uint16_t p : pane(l, 0)) TEST_ASSERT_EQUAL_HEX16(to565(l.bg), p);
}
void test_letters_stand_out_on_every_pane() {
  for (int n = 0; n < N_PALETTE; ++n) {
    const Look l = look_steady(n);
    const auto px = pane(l, 1);
    const int ink = luma(to565(l.fg)), back = luma(to565(l.bg));
    for (int j = 14; j < 54; ++j)
      for (int i = 10; i < 42; ++i) {
        const int away = ink > back ? ink - luma(px[j * 52 + i]) : luma(px[j * 52 + i]) - ink;
        TEST_ASSERT_GREATER_THAN(60, away);
      }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_565);
  RUN_TEST(test_corners_match_the_background);
  RUN_TEST(test_gone_at_zero);
  RUN_TEST(test_letters_stand_out_on_every_pane);
  return UNITY_END();
}
