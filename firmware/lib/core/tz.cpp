#include "tz.h"

namespace fdb {

std::string posix_tz(const std::string& iana) {
  static const struct { const char *iana, *posix; } ZONES[] = {
      {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
      {"America/Detroit", "EST5EDT,M3.2.0,M11.1.0"},
      {"America/Indiana/Indianapolis", "EST5EDT,M3.2.0,M11.1.0"},
      {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
      {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"},
      {"America/Boise", "MST7MDT,M3.2.0,M11.1.0"},
      {"America/Phoenix", "MST7"},
      {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"},
      {"America/Anchorage", "AKST9AKDT,M3.2.0,M11.1.0"},
      {"Pacific/Honolulu", "HST10"},
  };
  for (const auto& z : ZONES)
    if (iana == z.iana) return z.posix;
  return "UTC0";
}

}  // namespace fdb
