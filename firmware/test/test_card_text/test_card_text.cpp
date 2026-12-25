#include <unity.h>

#include "card_text.h"

using namespace fdb;

static Deal lisbon() {
  Deal d;
  d.kind = "favorite";
  d.dest_iata = "LIS";
  d.dest_city = "Lisbon";
  d.price_total = 824;
  d.adults = 2;
  d.below_pct = 36;
  d.outbound = "2027-03-04";
  d.ret = "2027-03-11";
  d.airlines = {"TAP Air Portugal"};
  d.stops = 0;
  return d;
}

static Deal with_stops(int n) {
  Deal d = lisbon();
  d.stops = n;
  return d;
}

void setUp() {}
void tearDown() {}

void test_folds_accents() { TEST_ASSERT_EQUAL_STRING("REYKJAVIK   ", to_flap("Reykjav\xC3\xADk", 12).c_str()); }
void test_truncates() { TEST_ASSERT_EQUAL_STRING("SAN JOSE DEL", to_flap("San Jos\xC3\xA9 del Cabo", 12).c_str()); }
void test_unknown_char() { TEST_ASSERT_EQUAL_STRING("A B ", to_flap("A&B", 4).c_str()); }
void test_sharp_s_and_others() {
  TEST_ASSERT_EQUAL_STRING("STRASSE", to_flap("Stra\xC3\x9F" "e", 7).c_str());
  TEST_ASSERT_EQUAL_STRING("SAO PAULO   ", to_flap("S\xC3\xA3o Paulo", 12).c_str());
  TEST_ASSERT_EQUAL_STRING("ZURICH", to_flap("Z\xC3\xBCrich", 6).c_str());
}
void test_unknown_multibyte_is_one_space() { TEST_ASSERT_EQUAL_STRING("A B", to_flap("A\xE2\x9C\x88" "B", 3).c_str()); }

void test_card_lisbon() {
  auto c = card_text(lisbon(), "CHECKED 6H AGO");
  TEST_ASSERT_EQUAL_STRING("LISBON      ", c.dest.c_str());
  TEST_ASSERT_EQUAL_STRING("$824 ", c.price.c_str());
  TEST_ASSERT_EQUAL_STRING("FOR 2", c.price_suffix.c_str());
  TEST_ASSERT_EQUAL_STRING("-36%", c.pct.c_str());
  TEST_ASSERT_EQUAL_STRING("MAR04-MAR11", c.dates.c_str());
  TEST_ASSERT_EQUAL_STRING("TAP AIR PORT", c.via.c_str());
  TEST_ASSERT_EQUAL_STRING("FAVORITE", c.kind_label.c_str());
  TEST_ASSERT_EQUAL_STRING("CHECKED 6H AGO", c.age.c_str());
}

static std::string note(int price, int pct, int low, int high) {
  Deal d = lisbon();
  d.price_total = price;
  d.below_pct = pct;
  d.typical_low = low;
  d.typical_high = high;
  const CardText c = card_text(d, "");
  return c.pct + "|" + c.price_note;
}

void test_price_note_is_honest() {
  TEST_ASSERT_EQUAL_STRING("-6% |BELOW\nTYPICAL", note(929, 6, 990, 1300).c_str());
  TEST_ASSERT_EQUAL_STRING("    |TYPICAL\nPRICE", note(990, 0, 990, 1300).c_str());
  TEST_ASSERT_EQUAL_STRING("    |TYPICAL\nPRICE", note(1300, 0, 990, 1300).c_str());
  TEST_ASSERT_EQUAL_STRING("    |ABOVE\nTYPICAL", note(1301, 0, 990, 1300).c_str());
  TEST_ASSERT_EQUAL_STRING("    |BELOW\nTYPICAL", note(989, 0, 990, 1300).c_str());  // under half a percent
  TEST_ASSERT_EQUAL_STRING("    |LOWEST\nFOUND", note(929, 0, 0, 0).c_str());
}

void test_small_rows_can_be_flapped() {
  TEST_ASSERT_EQUAL_STRING("CHECKED <1H AGO", to_flap("CHECKED <1H AGO", 15).c_str());
  TEST_ASSERT_EQUAL_STRING("2+ STOPS", to_flap("2+ STOPS", W_STOPS).c_str());
  TEST_ASSERT_EQUAL_STRING("SURPRISE PICK", to_flap("SURPRISE PICK", W_KIND).c_str());
  TEST_ASSERT_EQUAL_STRING("LAST UPDATED 168H AGO", to_flap("LAST UPDATED 168H AGO", W_AGE).c_str());
}

void test_surprise_label() {
  Deal d = lisbon();
  d.kind = "surprise";
  TEST_ASSERT_EQUAL_STRING("SURPRISE PICK", card_text(d, "").kind_label.c_str());
}

void test_stops_label() {
  TEST_ASSERT_EQUAL_STRING("NONSTOP", card_text(with_stops(0), "").stops_label.c_str());
  TEST_ASSERT_EQUAL_STRING("1 STOP", card_text(with_stops(1), "").stops_label.c_str());
  TEST_ASSERT_EQUAL_STRING("2+ STOPS", card_text(with_stops(3), "").stops_label.c_str());
}

void test_price_cap() {
  Deal d = lisbon();
  d.price_total = 12000;
  TEST_ASSERT_EQUAL_STRING("$9999", card_text(d, "").price.c_str());
}

void test_four_digit_price() {
  Deal d = lisbon();
  d.price_total = 1890;
  TEST_ASSERT_EQUAL_STRING("$1890", card_text(d, "").price.c_str());
}

void test_no_airline() {
  Deal d = lisbon();
  d.airlines.clear();
  TEST_ASSERT_EQUAL_STRING("            ", card_text(d, "").via.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_folds_accents);
  RUN_TEST(test_truncates);
  RUN_TEST(test_unknown_char);
  RUN_TEST(test_sharp_s_and_others);
  RUN_TEST(test_unknown_multibyte_is_one_space);
  RUN_TEST(test_card_lisbon);
  RUN_TEST(test_price_note_is_honest);
  RUN_TEST(test_small_rows_can_be_flapped);
  RUN_TEST(test_surprise_label);
  RUN_TEST(test_stops_label);
  RUN_TEST(test_price_cap);
  RUN_TEST(test_four_digit_price);
  RUN_TEST(test_no_airline);
  return UNITY_END();
}
