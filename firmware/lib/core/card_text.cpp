#include "card_text.h"

#include <cstring>

namespace fdb {

namespace {

// Uppercase ASCII base letter for U+00C0..U+00FF; '*' = multi-letter (see fold()).
constexpr const char* LATIN1 =
    "AAAAAA*CEEEEIIIIDNOOOOO OUUUUY**"
    "AAAAAA*CEEEEIIIIDNOOOOO OUUUUY*Y";

// U+0100..U+017F (Latin Extended-A); '*' = multi-letter.
constexpr const char* EXT_A =
    "AAAAAA" "CCCCCCCC" "DDDD" "EEEEEEEEEE" "GGGGGGGG" "HHHH" "IIIIIIIIII" "**" "JJ" "KKK"
    "LLLLLLLLLL" "NNNNNNNNN" "OOOOOO" "**" "RRRRRR" "SSSSSSSS" "TTTTTT" "UUUUUUUUUUUU" "WW"
    "YYY" "ZZZZZZ" "S";

std::string fold(unsigned cp) {
  if (cp < 0x80) {
    char c = static_cast<char>(cp);
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return std::string(1, c);
  }
  switch (cp) {
    case 0xC6: case 0xE6: return "AE";
    case 0xDE: case 0xFE: return "TH";
    case 0xDF: return "SS";
    case 0x132: case 0x133: return "IJ";
    case 0x152: case 0x153: return "OE";
  }
  if (cp >= 0xC0 && cp <= 0xFF) return std::string(1, LATIN1[cp - 0xC0]);
  if (cp >= 0x100 && cp <= 0x17F) return std::string(1, EXT_A[cp - 0x100]);
  return " ";
}

// Decodes one UTF-8 code point at s[i], advancing i. Invalid bytes decode as U+FFFD.
unsigned next_cp(const std::string& s, size_t& i) {
  const unsigned char c = static_cast<unsigned char>(s[i]);
  size_t len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
  if (len == 0 || i + len > s.size()) {
    ++i;
    return 0xFFFD;
  }
  unsigned cp = len == 1 ? c : c & (0x7F >> len);
  for (size_t k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
  i += len;
  return cp;
}

std::string pad(std::string s, size_t width) {
  if (s.size() > width) s.resize(width);
  s.append(width - s.size(), ' ');
  return s;
}

std::string month_day(const std::string& iso) {
  static const char* M[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                            "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  if (iso.size() < 10) return "     ";
  const int m = (iso[5] - '0') * 10 + (iso[6] - '0');
  if (m < 1 || m > 12) return "     ";
  return std::string(M[m - 1]) + iso.substr(8, 2);
}

}  // namespace

std::string to_flap(const std::string& utf8, size_t width) {
  std::string out;
  for (size_t i = 0; i < utf8.size() && out.size() < width;) {
    for (char c : fold(next_cp(utf8, i))) {
      out += std::strchr(FLAP_CHARSET, c) && c != '\0' ? c : ' ';
    }
  }
  return pad(out, width);
}

CardText card_text(const Deal& d, const std::string& age) {
  CardText c;
  c.dest = to_flap(d.dest_city, W_DEST);
  const int price = d.price_total > 9999 ? 9999 : (d.price_total < 0 ? 0 : d.price_total);
  c.price = pad("$" + std::to_string(price), W_PRICE);
  const int pct = d.below_pct > 99 ? 99 : (d.below_pct < 0 ? 0 : d.below_pct);
  c.pct = pad(pct ? "-" + std::to_string(pct) + "%" : "", W_PCT);
  if (pct || (d.typical_low > 0 && d.price_total < d.typical_low)) c.price_note = "BELOW\nTYPICAL";
  else if (d.typical_high <= 0) c.price_note = "LOWEST\nFOUND";  // Google gave no range to compare with
  else c.price_note = d.price_total > d.typical_high ? "ABOVE\nTYPICAL" : "TYPICAL\nPRICE";
  c.dates = pad(month_day(d.outbound) + "-" + month_day(d.ret), W_DATES);
  c.via = to_flap(d.airlines.empty() ? "" : d.airlines.front(), W_VIA);
  c.price_suffix = "FOR " + std::to_string(d.adults);
  c.stops_label = d.stops <= 0 ? "NONSTOP" : d.stops == 1 ? "1 STOP" : "2+ STOPS";
  c.kind_label = d.kind == "surprise" ? "SURPRISE PICK" : "FAVORITE";
  c.age = age;
  return c;
}

}  // namespace fdb
