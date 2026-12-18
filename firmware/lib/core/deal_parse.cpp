#include "deal_parse.h"

#include <ArduinoJson.h>

#include <cstdio>

namespace fdb {

namespace {

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's algorithm).
int64_t days_from_civil(int64_t y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

bool req_str(JsonObjectConst o, const char* key, std::string& out, std::string& err) {
  if (!o[key].is<const char*>()) {
    err = std::string("missing string field: ") + key;
    return false;
  }
  out = o[key].as<const char*>();
  return true;
}

bool req_int(JsonObjectConst o, const char* key, int& out, std::string& err) {
  if (!o[key].is<int>()) {
    err = std::string("missing integer field: ") + key;
    return false;
  }
  out = o[key].as<int>();
  return true;
}

bool req_time(JsonObjectConst o, const char* key, int64_t& out, std::string& err) {
  std::string s;
  if (!req_str(o, key, s, err)) return false;
  if (!parse_iso_utc(s, out)) {
    err = std::string("bad UTC timestamp in ") + key;
    return false;
  }
  return true;
}

bool parse_deal(JsonObjectConst o, Deal& d, std::string& err) {
  if (!(req_str(o, "kind", d.kind, err) && req_str(o, "dest_iata", d.dest_iata, err) &&
        req_str(o, "dest_city", d.dest_city, err) && req_str(o, "currency", d.currency, err) &&
        req_str(o, "outbound", d.outbound, err) && req_str(o, "return", d.ret, err) &&
        req_str(o, "booking_url", d.booking_url, err) &&
        req_int(o, "price_total", d.price_total, err) && req_int(o, "adults", d.adults, err) &&
        req_int(o, "typical_low", d.typical_low, err) &&
        req_int(o, "typical_high", d.typical_high, err) &&
        req_int(o, "below_typical_abs", d.below_abs, err) &&
        req_int(o, "below_typical_pct", d.below_pct, err) && req_int(o, "stops", d.stops, err) &&
        req_time(o, "fetched_at", d.fetched_at, err)))
    return false;
  if (!o["airlines"].is<JsonArrayConst>()) {
    err = "missing array field: airlines";
    return false;
  }
  for (JsonVariantConst a : o["airlines"].as<JsonArrayConst>()) {
    if (a.is<const char*>()) d.airlines.emplace_back(a.as<const char*>());
  }
  return true;
}

}  // namespace

bool parse_iso_utc(const std::string& s, int64_t& out) {
  int y, mo, d, h, mi, se;
  char z = 0;
  if (s.size() != 20 ||
      std::sscanf(s.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d%c", &y, &mo, &d, &h, &mi, &se, &z) != 7 ||
      z != 'Z' || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60)
    return false;
  out = days_from_civil(y, mo, d) * 86400 + h * 3600 + mi * 60 + se;
  return true;
}

bool parse_feed(const std::string& json, Feed& out, std::string& err) {
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, json);
  if (e) {
    err = std::string("invalid JSON: ") + e.c_str();
    return false;
  }
  JsonObjectConst root = doc.as<JsonObjectConst>();
  Feed f;
  if (!req_int(root, "schema", f.schema, err)) return false;
  if (f.schema != 1) {
    err = "unsupported schema";
    return false;
  }
  if (!(req_time(root, "generated_at", f.generated_at, err) &&
        req_str(root, "home", f.home, err) && req_str(root, "tz", f.tz, err) &&
        req_str(root, "quiet_start", f.quiet_start, err) &&
        req_str(root, "quiet_end", f.quiet_end, err)))
    return false;
  JsonVariantConst fw = root["firmware"];
  if (fw.is<JsonObjectConst>()) {
    if (!(req_int(fw, "version", f.fw_version, err) && req_str(fw, "url", f.fw_url, err)))
      return false;
  } else if (!fw.isNull()) {
    err = "firmware must be an object or null";
    return false;
  }
  if (!root["deals"].is<JsonArrayConst>()) {
    err = "missing array field: deals";
    return false;
  }
  for (JsonVariantConst v : root["deals"].as<JsonArrayConst>()) {
    Deal d;
    if (!v.is<JsonObjectConst>() || !parse_deal(v.as<JsonObjectConst>(), d, err)) {
      if (err.empty()) err = "deal is not an object";
      return false;
    }
    f.deals.push_back(std::move(d));
  }
  out = std::move(f);
  return true;
}

}  // namespace fdb
