#pragma once
#include <lvgl.h>

#include <cstddef>
#include <string>

#include "card_cycle.h"
#include "card_text.h"

// A row of split-flap cells made of glass. Each cell flips forward along its reel, wrapping, to
// its target letter; fdb::flap_at() has the timing. The glass and the letters are drawn once, up
// front, and a flip only copies lines from them, which is what keeps it smooth.

struct FlapStyle {
  int w, h, gap;
  float radius;
  const lv_font_t* font;
  bool cut;  // the hinge cuts through the letter; small letters read better whole
};
extern const FlapStyle FLAP_BIG, FLAP_MID, FLAP_SMALL;

// x, y: where the row sits on the screen. It can't be moved, as moving cells are drawn straight there.
// `tone`: how strongly the letters show, 1 for the full text colour.
lv_obj_t* flap_row_create(lv_obj_t* parent, int x, int y, size_t width, const FlapStyle& style, float tone = 1,
                          const char* reel = fdb::FLAP_CHARSET);

// Sets the row's target text (already formatted to the row width by to_flap()).
void flap_row_set(lv_obj_t* row, const std::string& target);
// The same, but the tiles start out of sight and flip out of the plain background.
void flap_row_reveal(lv_obj_t* row, const std::string& target);

// Colours of every row, there or yet to come. Redraws the ones on show.
void flap_look(const fdb::Look& look);
