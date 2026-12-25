#pragma once
#include <cstdint>
#include <string>

namespace fdb {

constexpr int FLAP_STEP_MS = 80;    // one letter to the next: about 3 frames of this panel
constexpr const char* COUNTDOWN_REEL = " 9876543210";  // runs backwards, so counting down is one flap

struct FlapState {
  int from, to;  // positions on the reel
  int phase;     // 0..255: how far the flap has fallen from `from` to `to`
  bool done;     // `to` is the target and it's at rest
};

// Where a cell is `ms` after it set off from `start` for `target`. Flaps only turn forward, so
// it passes every letter in between, wrapping round the end.
FlapState flap_at(int start, int target, int n_chars, int64_t ms);

struct FlapLine {
  bool next;  // take the line from the new letter, not the old one
  int y;
};

// What shows on line y of a cell `height` lines tall: the old letter's top half falls to the
// hinge, then the new letter's bottom half drops from it.
FlapLine flap_line(int y, int height, int phase);
// The same for every line of the cell at once, which is much quicker.
void flap_lines(int height, int phase, FlapLine* out);

// Two characters, blank below zero.
std::string countdown_text(int seconds);

}  // namespace fdb
