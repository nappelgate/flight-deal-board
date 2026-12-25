#include <unity.h>

#include "deal_parse.h"
#include "rules.h"

using namespace fdb;

// 2026-12-18T10:00:00Z
static const int64_t T0 = 1797588000LL;
static const int64_t H = 3600;

static Deal deal(const char* iata, const char* outbound) {
  Deal d;
  d.dest_iata = iata;
  d.outbound = outbound;
  d.fetched_at = T0;
  return d;
}

static Feed feed_generated_at(int64_t t) {
  Feed f;
  f.schema = 1;
  f.generated_at = t;
  f.deals = {deal("LIS", "2027-03-04"), deal("KEF", "2027-04-02")};
  return f;
}

void setUp() {}
void tearDown() {}

void test_hides_all_after_72h() {
  TEST_ASSERT_EQUAL(0, (int)visible_deals(feed_generated_at(T0), T0 + 72 * H, 0).size());
}

void test_keeps_all_at_71h() {
  TEST_ASSERT_EQUAL(2, (int)visible_deals(feed_generated_at(T0), T0 + 71 * H, 0).size());
}

void test_hides_past_outbound() {
  Feed f = feed_generated_at(T0);
  f.deals.push_back(deal("SJU", "2026-12-10"));
  auto v = visible_deals(f, T0, 0);
  TEST_ASSERT_EQUAL(2, (int)v.size());
  for (auto& d : v) TEST_ASSERT_TRUE(d.dest_iata != "SJU");
}

void test_outbound_today_still_visible() {
  Feed f = feed_generated_at(T0);
  f.deals = {deal("SJU", "2026-12-18")};
  TEST_ASSERT_EQUAL(1, (int)visible_deals(f, T0, 0).size());
}

void test_local_date_uses_tz_offset() {
  // 2026-12-18T02:00Z is still Dec 17 in Chicago (-6h): a Dec 17 departure is not yet past.
  Feed f = feed_generated_at(T0);
  f.deals = {deal("SJU", "2026-12-17")};
  TEST_ASSERT_EQUAL(1, (int)visible_deals(f, T0 - 8 * H, -6 * H).size());
  TEST_ASSERT_EQUAL(0, (int)visible_deals(f, T0 - 8 * H, 0).size());
}

void test_no_clock_shows_everything() {
  Feed f = feed_generated_at(T0);
  f.deals.push_back(deal("SJU", "2020-01-01"));
  TEST_ASSERT_EQUAL(3, (int)visible_deals(f, std::nullopt, 0).size());
}

void test_age_note_fresh() {
  TEST_ASSERT_EQUAL_STRING("CHECKED 6H AGO", age_note(T0, T0 + 6 * H).c_str());
}

void test_age_note_under_an_hour() {
  TEST_ASSERT_EQUAL_STRING("CHECKED <1H AGO", age_note(T0, T0 + 59 * 60).c_str());
}

void test_age_note_36h() {
  TEST_ASSERT_EQUAL_STRING("LAST UPDATED 36H AGO", age_note(T0, T0 + 36 * H).c_str());
}

void test_age_note_no_clock() {
  TEST_ASSERT_EQUAL_STRING("", age_note(T0, std::nullopt).c_str());
}

void test_parse_hhmm() {
  TEST_ASSERT_EQUAL(23 * 60, parse_hhmm("23:00"));
  TEST_ASSERT_EQUAL(7 * 60 + 30, parse_hhmm("07:30"));
}

void test_quiet_wraps_midnight() {
  TEST_ASSERT_TRUE(in_quiet_hours(23 * 60 + 30, 23 * 60, 7 * 60));
  TEST_ASSERT_TRUE(in_quiet_hours(6 * 60 + 59, 23 * 60, 7 * 60));
  TEST_ASSERT_FALSE(in_quiet_hours(7 * 60, 23 * 60, 7 * 60));
  TEST_ASSERT_FALSE(in_quiet_hours(12 * 60, 23 * 60, 7 * 60));
}

void test_quiet_same_day_window() {
  TEST_ASSERT_TRUE(in_quiet_hours(13 * 60, 12 * 60, 14 * 60));
  TEST_ASSERT_FALSE(in_quiet_hours(11 * 60, 12 * 60, 14 * 60));
}

void test_rotation_every_20s() {
  Rotation r(20000);
  TEST_ASSERT_EQUAL(0, r.index(19999, 3));
  TEST_ASSERT_EQUAL(1, r.index(20000, 3));
  TEST_ASSERT_EQUAL(0, r.index(60000, 3));
}

void test_rotation_empty() { TEST_ASSERT_EQUAL(-1, Rotation(20000).index(5000, 0)); }

void test_seconds_to_the_next_card() {
  Rotation r(20000);
  TEST_ASSERT_EQUAL(20, r.seconds_left(0, 8));
  TEST_ASSERT_EQUAL(20, r.seconds_left(999, 8));
  TEST_ASSERT_EQUAL(19, r.seconds_left(1000, 8));
  TEST_ASSERT_EQUAL(1, r.seconds_left(39999, 8));
  TEST_ASSERT_EQUAL(-1, r.seconds_left(5000, 1));
  TEST_ASSERT_EQUAL(-1, r.seconds_left(5000, 0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_hides_all_after_72h);
  RUN_TEST(test_keeps_all_at_71h);
  RUN_TEST(test_hides_past_outbound);
  RUN_TEST(test_outbound_today_still_visible);
  RUN_TEST(test_local_date_uses_tz_offset);
  RUN_TEST(test_no_clock_shows_everything);
  RUN_TEST(test_age_note_fresh);
  RUN_TEST(test_age_note_under_an_hour);
  RUN_TEST(test_age_note_36h);
  RUN_TEST(test_age_note_no_clock);
  RUN_TEST(test_parse_hhmm);
  RUN_TEST(test_quiet_wraps_midnight);
  RUN_TEST(test_quiet_same_day_window);
  RUN_TEST(test_rotation_every_20s);
  RUN_TEST(test_rotation_empty);
  RUN_TEST(test_seconds_to_the_next_card);
  return UNITY_END();
}
