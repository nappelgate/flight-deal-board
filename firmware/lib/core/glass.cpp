#include "glass.h"

#include <algorithm>
#include <cmath>

namespace fdb {

namespace {

struct Rgb {
  float r, g, b;  // 0..1
};
float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
Rgb rgb(uint32_t c) { return {(c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f}; }
Rgb mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }

uint16_t pack(Rgb c, int x, int y) {  // dithered, so the sheen doesn't show bands
  static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const float d = (BAYER[y & 3][x & 3] + 0.5f) / 16;
  const int r = std::min(31, static_cast<int>(clamp01(c.r) * 31 + d));
  const int g = std::min(63, static_cast<int>(clamp01(c.g) * 63 + d));
  const int b = std::min(31, static_cast<int>(clamp01(c.b) * 31 + d));
  return static_cast<uint16_t>(r << 11 | g << 5 | b);
}

}  // namespace

uint16_t to565(uint32_t c) { return static_cast<uint16_t>((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x1F)); }

void draw_glass(int w, int h, float radius, uint32_t bg, uint32_t fg, float strength, uint16_t* out, int stride) {
  const uint16_t plain = to565(bg);
  const Rgb back = rgb(bg), ink = rgb(fg), white = {1, 1, 1};
  const bool pale = back.g > 0.5f;  // white hardly shows on a pale colour, so the tint does more there
  const float tint = pale ? 0.13f : 0.10f, sheen = pale ? 0.34f : 0.11f, lit = pale ? 0.75f : 0.38f;
  const int corner = static_cast<int>(std::ceil(radius)) + 1;
  for (int j = 0; j < h; ++j) {
    // Away from the rim the colour only changes from line to line, so the middle is quick to fill.
    const int from_edge = std::min(j, h - 1 - j);
    const int flat = strength <= 0 || from_edge < 2 ? w : from_edge < corner ? corner : 2;
    if (flat < w - flat) {
      const float down = static_cast<float>(j) / h;
      const Rgb c = mix(back, mix(mix(back, ink, tint), white, sheen * (1 - down) * (1 - down)), clamp01(strength));
      uint16_t four[4];
      for (int i = 0; i < 4; ++i) four[i] = pack(c, i, j);
      for (int i = flat; i < w - flat; ++i) out[j * stride + i] = four[i & 3];
    }
    for (int i = 0; i < w; ++i) {
      if (i == flat && flat < w - flat) i = w - flat;
      uint16_t& px = out[j * stride + i];
      px = plain;
      if (strength <= 0) continue;
      const float x = i + 0.5f - w / 2.0f, y = j + 0.5f - h / 2.0f;
      const float qx = std::fabs(x) - (w / 2.0f - radius), qy = std::fabs(y) - (h / 2.0f - radius);
      const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
      const float len = std::sqrt(ox * ox + oy * oy);
      const float inside = radius - len - std::min(std::max(qx, qy), 0.0f);  // distance in from the edge
      const float cover = clamp01(inside + 0.5f) * strength;
      if (cover <= 0) continue;
      const float down = static_cast<float>(j) / h;
      Rgb c = mix(back, ink, tint);
      c = mix(c, white, sheen * (1 - down) * (1 - down));
      const float rim = clamp01(1.8f - inside);
      if (rim > 0) {
        float nx = len > 0 ? ox / len : qx > qy ? 1 : 0, ny = len > 0 ? oy / len : qx > qy ? 0 : 1;
        if (x < 0) nx = -nx;
        if (y < 0) ny = -ny;
        const float up = -0.45f * nx - 0.89f * ny;  // 1 where the edge faces the light, upper left
        c = up > 0 ? mix(c, white, rim * lit * up) : mix(c, ink, rim * 0.22f * -up);
      }
      px = pack(mix(back, c, cover), i, j);
    }
  }
}

}  // namespace fdb
