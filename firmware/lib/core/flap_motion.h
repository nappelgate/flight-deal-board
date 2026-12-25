#pragma once
#include <cstdint>

namespace fdb {

constexpr int FLAP_STEP_MS = 80;    // one letter to the next: about 3 frames of this panel
constexpr int FLAP_MAX_STEPS = 12;  // longer trips skip ahead, so a card settles in about a second

struct FlapState {
  int from, to;  // indexes into FLAP_CHARSET
  int phase;     // 0..255: how far the flap has fallen from `from` to `to`
  bool done;     // `to` is the target and it's at rest
};

// Where a cell is `ms` after it set off from `start` for `target`. Letters only go forward, wrapping.
FlapState flap_at(int start, int target, int n_chars, int64_t ms);

struct FlapLine {
  bool next;  // take the line from the new letter, not the old one
  int y;
};

// What shows on line y of a cell `height` lines tall: the old letter's top half falls to the
// hinge, then the new letter's bottom half drops from it.
FlapLine flap_line(int y, int height, int phase);

}  // namespace fdb
