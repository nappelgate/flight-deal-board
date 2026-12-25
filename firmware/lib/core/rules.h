#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "deal.h"

namespace fdb {

constexpr int64_t STALE_NOTE_S = 36 * 3600;  // age note switches to "LAST UPDATED"
constexpr int64_t STALE_HIDE_S = 72 * 3600;  // feed this old: hide all deals

// Deals to show now. With no clock (`now` empty) every deal is shown.
// Otherwise: nothing if the feed is >= 72 h old; deals departing before today's
// local date (now + tz_offset_s) are dropped.
std::vector<Deal> visible_deals(const Feed& f, std::optional<int64_t> now, int tz_offset_s);

// "CHECKED <1H AGO" / "CHECKED 6H AGO" / "LAST UPDATED 40H AGO"; "" with no clock.
std::string age_note(int64_t fetched_at, std::optional<int64_t> now);

// "HH:MM" -> minutes since midnight (-1 if malformed).
int parse_hhmm(const std::string& s);

// True if minutes_local is inside [start, end), wrapping midnight when start > end.
bool in_quiet_hours(int minutes_local, int start_min, int end_min);

class Rotation {
 public:
  explicit Rotation(int period_ms) : period_ms_(period_ms) {}
  // Index of the card to show, or -1 when there are no cards.
  int index(int64_t elapsed_ms, size_t count) const;
  // Whole seconds until the next card, or -1 when there is nothing to change to.
  int seconds_left(int64_t elapsed_ms, size_t count) const;

 private:
  int period_ms_;
};

}  // namespace fdb
