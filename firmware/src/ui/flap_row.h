#pragma once
#include <lvgl.h>

#include <cstddef>
#include <string>

// A row of split-flap cells. Each cell flips forward through fdb::FLAP_CHARSET (wrapping) to its
// target letter; fdb::flap_at() has the timing. The letters are drawn once, up front, and a flip
// only copies lines from them, which is what keeps it smooth.

constexpr int FLAP_CELL_W = 52;
constexpr int FLAP_CELL_H = 68;
constexpr uint32_t FLAP_BACKDROP = 0x0C0C0C;  // the screen colour behind the cells

lv_obj_t* flap_row_create(lv_obj_t* parent, size_t width, lv_color_t text_color);

// Sets the row's target text (already formatted to the row width by to_flap()).
void flap_row_set(lv_obj_t* row, const std::string& target);
