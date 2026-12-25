#pragma once
#include <cstdint>

namespace fdb {

uint16_t to565(uint32_t rgb);  // 0xRRGGBB, cut down the way LVGL does it

// Draws a pane of glass over a plain background: tinted a little towards the text colour, with a
// sheen from above and a lit rim. `strength` 1 is the full effect; at 0 the pane is gone.
// `out` is w x h pixels, `stride` pixels per line.
void draw_glass(int w, int h, float radius, uint32_t bg, uint32_t fg, float strength, uint16_t* out, int stride);

}  // namespace fdb
