#include "card_cycle.h"

namespace fdb {

int64_t card_number(int64_t ms) { return ms < 0 ? 0 : ms / CARD_MS; }

uint32_t mix_rgb(uint32_t a, uint32_t b, float t) {
  uint32_t out = 0;
  for (int s = 16; s >= 0; s -= 8) {
    const float x = a >> s & 255, y = b >> s & 255;
    out |= static_cast<uint32_t>(x + (y - x) * t + 0.5f) << s;
  }
  return out;
}

Look look_steady(int64_t card) { return {PALETTE[card % N_PALETTE], PALETTE[(card + 1) % N_PALETTE], 1, 1}; }

Look look_at(int64_t ms) {
  Look l = look_steady(card_number(ms));
  const int t = ms < 0 ? 0 : static_cast<int>(ms % CARD_MS);
  if (t < LABELS_IN_MS) l.labels = static_cast<float>(t) / LABELS_IN_MS;
  if (t >= FADE_TO_MS) return {l.fg, l.fg, 0, 0};
  if (t > FADE_FROM_MS) {
    const float x = static_cast<float>(t - FADE_FROM_MS) / (FADE_TO_MS - FADE_FROM_MS);
    const float f = x * x * (3 - 2 * x);  // eases in and out
    l.bg = mix_rgb(l.bg, l.fg, f);
    l.glass = 1 - f;
  }
  return l;
}

}  // namespace fdb
