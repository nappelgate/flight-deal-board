#pragma once
#include <lvgl.h>

#include <cstddef>
#include <string>

// A row of split-flap cells. Each cell steps forward through fdb::FLAP_CHARSET
// (wrapping) until it reaches its target character, ~50 ms per step with a little
// per-cell jitter and a brief vertical squash on every step, like the approved mockup.

constexpr int FLAP_CELL_W = 52;
constexpr int FLAP_CELL_H = 68;

lv_obj_t* flap_row_create(lv_obj_t* parent, size_t width, lv_color_t text_color);

// Sets the row's target text (already formatted to the row width by to_flap()).
void flap_row_set(lv_obj_t* row, const std::string& target);
