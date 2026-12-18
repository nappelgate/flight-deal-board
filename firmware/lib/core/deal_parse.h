#pragma once
#include <string>
#include "deal.h"

namespace fdb {

// "2026-12-18T10:00:00Z" -> Unix seconds. Returns false on any other format.
bool parse_iso_utc(const std::string& s, int64_t& out);

// Parses deals.json (schema 1). On failure returns false, fills err, and leaves `out` untouched.
bool parse_feed(const std::string& json, Feed& out, std::string& err);

}  // namespace fdb
