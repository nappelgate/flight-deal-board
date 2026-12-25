#include "rules.h"

#include <cstdio>

namespace fdb {

namespace {

// Civil date from days since 1970-01-01 (Howard Hinnant's algorithm), as "YYYY-MM-DD".
std::string date_from_days(int64_t z) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  const int64_t y = static_cast<int64_t>(yoe) + era * 400 + (m <= 2);
  char buf[16];
  std::snprintf(buf, sizeof buf, "%04lld-%02u-%02u", static_cast<long long>(y), m, d);
  return buf;
}

int64_t floor_div(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

}  // namespace

std::vector<Deal> visible_deals(const Feed& f, std::optional<int64_t> now, int tz_offset_s) {
  if (!now) return f.deals;
  if (*now - f.generated_at >= STALE_HIDE_S) return {};
  const std::string today = date_from_days(floor_div(*now + tz_offset_s, 86400));
  std::vector<Deal> out;
  for (const auto& d : f.deals) {
    if (d.outbound >= today) out.push_back(d);  // ISO dates compare lexicographically
  }
  return out;
}

std::string age_note(int64_t fetched_at, std::optional<int64_t> now) {
  if (!now) return "";
  const int64_t age = *now - fetched_at;
  const long long hours = age < 0 ? 0 : static_cast<long long>(age / 3600);
  if (age >= STALE_NOTE_S) return "LAST UPDATED " + std::to_string(hours) + "H AGO";
  if (hours < 1) return "CHECKED <1H AGO";
  return "CHECKED " + std::to_string(hours) + "H AGO";
}

int parse_hhmm(const std::string& s) {
  int h = -1, m = -1;
  if (s.size() != 5 || std::sscanf(s.c_str(), "%2d:%2d", &h, &m) != 2 || h < 0 || h > 23 ||
      m < 0 || m > 59)
    return -1;
  return h * 60 + m;
}

bool in_quiet_hours(int minutes_local, int start_min, int end_min) {
  if (start_min < 0 || end_min < 0 || start_min == end_min) return false;
  if (start_min < end_min) return minutes_local >= start_min && minutes_local < end_min;
  return minutes_local >= start_min || minutes_local < end_min;
}

int Rotation::index(int64_t elapsed_ms, size_t count) const {
  if (count == 0 || period_ms_ <= 0) return -1;
  return static_cast<int>((elapsed_ms / period_ms_) % static_cast<int64_t>(count));
}

int Rotation::seconds_left(int64_t elapsed_ms, size_t count) const {
  if (count < 2 || period_ms_ <= 0) return -1;
  return static_cast<int>((period_ms_ - elapsed_ms % period_ms_ + 999) / 1000);
}

}  // namespace fdb
