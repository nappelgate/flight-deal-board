#pragma once
#include <cstddef>
#include <string>

#include "deal.h"

namespace fdb {

constexpr const char* FLAP_CHARSET = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$-%.:/<+";

constexpr size_t W_DEST = 12, W_PRICE = 5, W_PCT = 4, W_DATES = 11, W_VIA = 12;
constexpr size_t W_KIND = 13, W_NOTE = 7, W_STOPS = 8, W_AGE = 21;  // the small rows

// UTF-8 -> exactly `width` flap characters: accents folded to ASCII, uppercased,
// anything outside FLAP_CHARSET becomes a space, truncated or right-padded.
std::string to_flap(const std::string& utf8, size_t width);

struct CardText {
  std::string dest, price, pct, dates, via;  // flap rows (fixed widths above)
  std::string price_suffix;                  // small text, e.g. "FOR 2"
  std::string price_note;                    // beside the fare, two lines; pct is blank unless below typical
  std::string stops_label;                   // small text: NONSTOP / 1 STOP / 2+ STOPS
  std::string kind_label;                    // FAVORITE / SURPRISE PICK
  std::string age;                           // from age_note()
};

CardText card_text(const Deal& d, const std::string& age);

}  // namespace fdb
