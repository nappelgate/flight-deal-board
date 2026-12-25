#include "ota_rules.h"

namespace fdb {

bool ota_due(int offered, int running, int tried, int tries, const std::string& url,
             const std::string& trusted_prefix) {
  if (offered <= running) return false;
  if (offered == tried && tries >= OTA_MAX_TRIES) return false;
  return trusted_prefix.rfind("https://", 0) == 0 && url.size() > trusted_prefix.size() &&
         url.compare(0, trusted_prefix.size(), trusted_prefix) == 0;
}

}  // namespace fdb
