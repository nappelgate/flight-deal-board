#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace fdb {

struct Deal {
  std::string kind, dest_iata, dest_city, currency, outbound, ret, booking_url;
  std::vector<std::string> airlines;
  int price_total = 0, adults = 0, typical_low = 0, typical_high = 0,
      below_abs = 0, below_pct = 0, stops = 0;
  int64_t fetched_at = 0;  // Unix seconds
};

struct Feed {
  int schema = 0;
  int64_t generated_at = 0;
  std::string home, tz, quiet_start, quiet_end;
  int fw_version = 0;  // 0 when "firmware" is null
  std::string fw_url;
  std::vector<Deal> deals;
};

}  // namespace fdb
