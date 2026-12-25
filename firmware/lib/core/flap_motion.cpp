#include "flap_motion.h"

#include <cmath>

namespace fdb {

FlapState flap_at(int start, int target, int n, int64_t ms) {
  const int steps = ((target - start) % n + n) % n;
  if (ms < 0) ms = 0;
  if (ms >= static_cast<int64_t>(steps) * FLAP_STEP_MS) return {target, target, 0, true};
  const int i = static_cast<int>(ms / FLAP_STEP_MS);
  return {(start + i) % n, (start + i + 1) % n, static_cast<int>(ms % FLAP_STEP_MS) * 256 / FLAP_STEP_MS, false};
}

static float flap_height(int height, int phase) {  // as we see it
  return std::fabs(std::cos(phase * 3.14159265f / 256)) * (height / 2);
}

static FlapLine line_at(int y, int height, int phase, float flap) {
  const int half = height / 2;
  const bool top = y < half;
  const int d = top ? half - 1 - y : y - half;  // lines away from the hinge
  const bool on_flap = top == (phase < 128) && d < flap;
  int src = d;
  if (on_flap) src = static_cast<int>(d * half / flap);
  if (src >= half) src = half - 1;
  return {top ? !on_flap : on_flap, top ? half - 1 - src : half + src};
}

FlapLine flap_line(int y, int height, int phase) { return line_at(y, height, phase, flap_height(height, phase)); }

void flap_lines(int height, int phase, FlapLine* out) {
  const float flap = flap_height(height, phase);
  for (int y = 0; y < height; ++y) out[y] = line_at(y, height, phase, flap);
}

std::string countdown_text(int s) {
  if (s < 0) return "  ";
  if (s > 99) s = 99;
  return {s < 10 ? ' ' : static_cast<char>('0' + s / 10), static_cast<char>('0' + s % 10)};
}

}  // namespace fdb
