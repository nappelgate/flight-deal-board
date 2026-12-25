#include "flap_row.h"

#include <Arduino.h>

#include <cstring>
#include <map>
#include <vector>

#include "card_text.h"
#include "flap_motion.h"

namespace {

constexpr int GAP = 4;
constexpr int PITCH = FLAP_CELL_W + GAP;
constexpr uint32_t FRAME_MS = 25;   // the panel redraws every 26 ms
constexpr int COLUMN_DELAY_MS = 25;  // each cell sets off a little after the one before

using Tiles = std::vector<lv_draw_buf_t*>;  // one finished picture per FLAP_CHARSET letter

struct Cell {
  int start = 0, target = 0;
  int shown = 0;       // the letter on show, or being flipped to
  uint32_t since = 0;  // when it sets off
  bool moving = false;
};

struct Row {
  std::vector<Cell> cells;
  const Tiles* tiles = nullptr;
  lv_draw_buf_t* buf = nullptr;
  lv_timer_t* timer = nullptr;
};

const int N_CHARS = static_cast<int>(std::strlen(fdb::FLAP_CHARSET));

int char_index(char c) {
  const char* p = std::strchr(fdb::FLAP_CHARSET, c);
  return (p && c) ? static_cast<int>(p - fdb::FLAP_CHARSET) : 0;
}

lv_draw_buf_t* draw_tile(lv_obj_t* canvas, char c, lv_color_t color) {
  lv_draw_buf_t* buf = lv_draw_buf_create(FLAP_CELL_W, FLAP_CELL_H, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  if (!buf) return nullptr;
  lv_canvas_set_draw_buf(canvas, buf);
  lv_canvas_fill_bg(canvas, lv_color_hex(FLAP_BACKDROP), LV_OPA_COVER);
  lv_layer_t layer;
  lv_canvas_init_layer(canvas, &layer);

  lv_draw_rect_dsc_t box;
  lv_draw_rect_dsc_init(&box);
  box.bg_color = lv_color_hex(0x222222);
  box.radius = 3;
  const lv_area_t all = {0, 0, FLAP_CELL_W - 1, FLAP_CELL_H - 1};
  lv_draw_rect(&layer, &box, &all);

  const char text[2] = {c, 0};
  lv_draw_label_dsc_t label;
  lv_draw_label_dsc_init(&label);
  label.font = &lv_font_montserrat_40;
  label.color = color;
  label.align = LV_TEXT_ALIGN_CENTER;
  label.text = text;
  label.text_local = 1;
  const int h = lv_font_get_line_height(label.font);
  const lv_area_t middle = {0, (FLAP_CELL_H - h) / 2, FLAP_CELL_W - 1, (FLAP_CELL_H - h) / 2 + h - 1};
  lv_draw_label(&layer, &label, &middle);

  lv_canvas_finish_layer(canvas, &layer);
  return buf;
}

// Kept for good: rows of the same colour share them.
const Tiles* tiles_for(lv_color_t color) {
  static std::map<uint32_t, Tiles> all;
  Tiles& t = all[lv_color_to_u32(color)];
  if (t.empty()) {
    lv_obj_t* canvas = lv_canvas_create(lv_layer_top());
    for (int i = 0; i < N_CHARS; ++i) {
      t.push_back(draw_tile(canvas, fdb::FLAP_CHARSET[i], color));
      if (!t.back()) Serial.println("flaps: no memory for the letters");
    }
    lv_obj_delete(canvas);
  }
  return &t;
}

void draw_cell(Row& row, size_t i, int from, int to, int phase) {
  const lv_draw_buf_t* a = (*row.tiles)[from];
  const lv_draw_buf_t* b = (*row.tiles)[to];
  if (!row.buf || !a || !b) return;
  uint8_t* out = row.buf->data + i * PITCH * sizeof(uint16_t);
  for (int y = 0; y < FLAP_CELL_H; ++y, out += row.buf->header.stride) {
    if (y == FLAP_CELL_H / 2 - 1) {  // the hinge
      std::memset(out, 0, FLAP_CELL_W * sizeof(uint16_t));
      continue;
    }
    const fdb::FlapLine l = fdb::flap_line(y, FLAP_CELL_H, phase);
    const lv_draw_buf_t* src = l.next ? b : a;
    std::memcpy(out, src->data + l.y * src->header.stride, FLAP_CELL_W * sizeof(uint16_t));
  }
}

void tick(lv_timer_t* t) {
  lv_obj_t* canvas = static_cast<lv_obj_t*>(lv_timer_get_user_data(t));
  Row& row = *static_cast<Row*>(lv_obj_get_user_data(canvas));
  const uint32_t now = lv_tick_get();
  int first = -1, last = -1;
  bool moving = false;
  for (size_t i = 0; i < row.cells.size(); ++i) {
    Cell& c = row.cells[i];
    if (!c.moving) continue;
    const auto f = fdb::flap_at(c.start, c.target, N_CHARS, static_cast<int32_t>(now - c.since));
    draw_cell(row, i, f.from, f.to, f.phase);
    c.shown = f.to;
    c.moving = !f.done;
    moving |= c.moving;
    if (first < 0) first = i;
    last = i;
  }
  if (first >= 0) {
    lv_area_t a;
    lv_obj_get_coords(canvas, &a);
    a.x2 = a.x1 + last * PITCH + FLAP_CELL_W - 1;
    a.x1 += first * PITCH;
    lv_obj_invalidate_area(canvas, &a);
  }
  if (!moving) lv_timer_pause(t);
}

void on_delete(lv_event_t* e) {
  Row* row = static_cast<Row*>(lv_event_get_user_data(e));
  if (row->timer) lv_timer_delete(row->timer);
  if (row->buf) lv_draw_buf_destroy(row->buf);
  delete row;
}

}  // namespace

lv_obj_t* flap_row_create(lv_obj_t* parent, size_t width, lv_color_t text_color) {
  Row* row = new Row();
  row->cells.resize(width);
  row->tiles = tiles_for(text_color);
  row->buf = lv_draw_buf_create(width * PITCH - GAP, FLAP_CELL_H, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);

  lv_obj_t* canvas = lv_canvas_create(parent);
  if (row->buf) {
    lv_canvas_set_draw_buf(canvas, row->buf);
    lv_canvas_fill_bg(canvas, lv_color_hex(FLAP_BACKDROP), LV_OPA_COVER);
    for (size_t i = 0; i < width; ++i) draw_cell(*row, i, 0, 0, 0);
  } else {
    Serial.println("flaps: no memory for a row");
  }
  lv_obj_set_user_data(canvas, row);
  row->timer = lv_timer_create(tick, FRAME_MS, canvas);
  lv_timer_pause(row->timer);
  lv_obj_add_event_cb(canvas, on_delete, LV_EVENT_DELETE, row);
  return canvas;
}

void flap_row_set(lv_obj_t* canvas, const std::string& target) {
  Row* row = static_cast<Row*>(lv_obj_get_user_data(canvas));
  const uint32_t now = lv_tick_get();
  for (size_t i = 0; i < row->cells.size(); ++i) {
    Cell& c = row->cells[i];
    const int t = char_index(i < target.size() ? target[i] : ' ');
    if (t == c.target) continue;
    c.start = c.shown;
    c.target = t;
    c.since = now + i * COLUMN_DELAY_MS;
    c.moving = true;
  }
  lv_timer_resume(row->timer);
}
