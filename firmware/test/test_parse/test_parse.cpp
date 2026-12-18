#include <unity.h>

#include <fstream>
#include <sstream>

#include "deal_parse.h"

using namespace fdb;

static std::string read_file(const char* path) {
  std::ifstream f(path, std::ios::binary);
  std::stringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

static const char* EXAMPLE = "../shared/deals.example.json";

static std::string replace(std::string s, const std::string& from, const std::string& to) {
  auto p = s.find(from);
  if (p != std::string::npos) s.replace(p, from.size(), to);
  return s;
}

void setUp() {}
void tearDown() {}

void test_parses_example_contract() {
  Feed f;
  std::string err;
  TEST_ASSERT_TRUE_MESSAGE(parse_feed(read_file(EXAMPLE), f, err), err.c_str());
  TEST_ASSERT_EQUAL(1, f.schema);
  TEST_ASSERT_EQUAL_STRING("ORD", f.home.c_str());
  TEST_ASSERT_EQUAL_STRING("America/Chicago", f.tz.c_str());
  TEST_ASSERT_EQUAL_STRING("23:00", f.quiet_start.c_str());
  TEST_ASSERT_EQUAL(3, f.fw_version);
  TEST_ASSERT_EQUAL(2, (int)f.deals.size());
  TEST_ASSERT_EQUAL_STRING("LIS", f.deals[0].dest_iata.c_str());
  TEST_ASSERT_EQUAL(824, f.deals[0].price_total);
  TEST_ASSERT_EQUAL(36, f.deals[0].below_pct);
  TEST_ASSERT_EQUAL_STRING("2027-03-11", f.deals[0].ret.c_str());
  TEST_ASSERT_EQUAL_STRING("TAP Air Portugal", f.deals[0].airlines[0].c_str());
  TEST_ASSERT_EQUAL_STRING("Reykjav\xC3\xADk", f.deals[1].dest_city.c_str());
}

void test_parses_generated_at_as_unix() {
  int64_t t = 0;
  TEST_ASSERT_TRUE(parse_iso_utc("2026-12-18T10:00:00Z", t));
  TEST_ASSERT_EQUAL_INT64(1797588000LL, t);
}

void test_rejects_non_utc_timestamp() {
  int64_t t = 0;
  TEST_ASSERT_FALSE(parse_iso_utc("2026-12-18T10:00:00+01:00", t));
}

void test_rejects_truncated_json() {
  auto s = read_file(EXAMPLE);
  s.resize(s.size() / 2);
  Feed f;
  f.home = "KEEP";
  std::string err;
  TEST_ASSERT_FALSE(parse_feed(s, f, err));
  TEST_ASSERT_EQUAL_STRING("KEEP", f.home.c_str());
}

void test_rejects_schema_2() {
  Feed f;
  std::string err;
  TEST_ASSERT_FALSE(parse_feed(replace(read_file(EXAMPLE), "\"schema\": 1", "\"schema\": 2"), f, err));
}

void test_rejects_missing_required_field() {
  Feed f;
  std::string err;
  TEST_ASSERT_FALSE(parse_feed(replace(read_file(EXAMPLE), "\"price_total\"", "\"price_totl\""), f, err));
}

void test_null_firmware_gives_version_0() {
  auto s = read_file(EXAMPLE);
  auto a = s.find("\"firmware\": {");
  auto b = s.find('}', a);
  s.replace(a, b - a + 1, "\"firmware\": null");
  Feed f;
  std::string err;
  TEST_ASSERT_TRUE_MESSAGE(parse_feed(s, f, err), err.c_str());
  TEST_ASSERT_EQUAL(0, f.fw_version);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parses_example_contract);
  RUN_TEST(test_parses_generated_at_as_unix);
  RUN_TEST(test_rejects_non_utc_timestamp);
  RUN_TEST(test_rejects_truncated_json);
  RUN_TEST(test_rejects_schema_2);
  RUN_TEST(test_rejects_missing_required_field);
  RUN_TEST(test_null_firmware_gives_version_0);
  return UNITY_END();
}
