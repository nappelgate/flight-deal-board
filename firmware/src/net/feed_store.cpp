#include "feed_store.h"

#include <Arduino.h>
#include <LittleFS.h>

#include "deal_parse.h"

namespace {
constexpr const char* FEED = "/deals.json";
constexpr const char* TMP = "/deals.tmp";

bool read_all(const char* path, std::string& out) {
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  out.resize(f.size());
  const size_t n = f.read(reinterpret_cast<uint8_t*>(&out[0]), out.size());
  f.close();
  return n == out.size() && n > 0;
}
}  // namespace

bool store_begin() { return LittleFS.begin(true); }

bool feed_load_cached(fdb::Feed& out) {
  std::string json, err;
  if (!LittleFS.exists(FEED) || !read_all(FEED, json)) return false;
  if (fdb::parse_feed(json, out, err)) return true;
  Serial.printf("cache: %s\n", err.c_str());
  return false;
}

bool feed_save_atomic(const std::string& json) {
  std::string old;
  if (LittleFS.exists(FEED) && read_all(FEED, old) && old == json) return true;  // spare the flash
  File f = LittleFS.open(TMP, "w");
  if (!f) return false;
  const size_t n = f.write(reinterpret_cast<const uint8_t*>(json.data()), json.size());
  f.close();
  std::string back, err;
  fdb::Feed parsed;
  if (n != json.size() || !read_all(TMP, back) || !fdb::parse_feed(back, parsed, err)) {
    LittleFS.remove(TMP);
    return false;
  }
  return LittleFS.rename(TMP, FEED);
}
