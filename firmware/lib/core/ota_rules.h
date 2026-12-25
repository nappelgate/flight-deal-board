#pragma once
#include <string>

namespace fdb {

constexpr int OTA_MAX_TRIES = 2;  // a version that keeps getting rolled back is left alone after this

// Whether to install the offered version. `tried` is the last version installed and `tries` how often.
// Only https links under `trusted_prefix` are accepted.
bool ota_due(int offered, int running, int tried, int tries, const std::string& url,
             const std::string& trusted_prefix);

}  // namespace fdb
