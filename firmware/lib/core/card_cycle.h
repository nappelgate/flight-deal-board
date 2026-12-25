#pragma once
#include <cstdint>

namespace fdb {

// One card: the text flips in, stays, then the background fades into the text's colour. The
// screen rests in that one colour, and the next card's text flips out of it in a new one.
constexpr int CARD_MS = 30000;
constexpr int FADE_FROM_MS = 14000;
constexpr int FADE_TO_MS = 25000;  // leaves 5 s of a single colour
constexpr int LABELS_IN_MS = 700;

// Jogakbo design system, Forest theme. Deep and pale patches take turns, so neighbours contrast.
constexpr uint32_t PALETTE[] = {
    0x26332D,  // heuk-deep, forest night
    0xEAD9A0,  // hwang-pale, gardenia
    0x9A3D34,  // jeok-deep, madder root
    0xE8E6D6,  // baek-pale, birch
    0x2F5F66,  // cheong-deep, spruce shade
    0xC6D6A4,  // nok-pale, new fern
};
constexpr int N_PALETTE = sizeof(PALETTE) / sizeof(PALETTE[0]);

struct Look {
  uint32_t bg, fg;  // 0xRRGGBB
  float glass;      // 1: tiles fully there, 0: gone into the background
  float labels;     // the same for the lettering that doesn't flip
};

int64_t card_number(int64_t elapsed_ms);
Look look_at(int64_t elapsed_ms);
Look look_steady(int64_t card);  // full contrast, for the screens that don't fade
uint32_t mix_rgb(uint32_t a, uint32_t b, float t);

}  // namespace fdb
