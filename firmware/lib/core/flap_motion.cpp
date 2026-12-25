#include "flap_motion.h"

#include <cmath>

namespace fdb {

FlapState flap_at(int start, int target, int n, int64_t ms) {
  const int trip = ((target - start) % n + n) % n;
  const int steps = trip < FLAP_MAX_STEPS ? trip : FLAP_MAX_STEPS;
  if (ms < 0) ms = 0;
  if (ms >= static_cast<int64_t>(steps) * FLAP_STEP_MS) return {target, target, 0, true};
  const int i = static_cast<int>(ms / FLAP_STEP_MS);
  const auto letter = [&](int k) { return k == 0 ? start : ((target - steps + k) % n + n) % n; };
  return {letter(i), letter(i + 1), static_cast<int>(ms % FLAP_STEP_MS) * 256 / FLAP_STEP_MS, false};
}

FlapLine flap_line(int y, int height, int phase) {
  const int half = height / 2;
  const float flap = std::fabs(std::cos(phase * 3.14159265f / 256)) * half;  // its height as we see it
  const bool top = y < half;
  const int d = top ? half - 1 - y : y - half;  // lines away from the hinge
  const bool on_flap = top == (phase < 128) && d < flap;
  int src = d;
  if (on_flap) src = static_cast<int>(d * half / flap);
  if (src >= half) src = half - 1;
  return {top ? !on_flap : on_flap, top ? half - 1 - src : half + src};
}

}  // namespace fdb
