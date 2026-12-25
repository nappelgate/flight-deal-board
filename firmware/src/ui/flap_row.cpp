#include "flap_row.h"

#include <Arduino.h>

#include <algorithm>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

#include "../board/board.h"
#include "flap_motion.h"
#include "glass.h"

const FlapStyle FLAP_BIG = {52, 68, 4, 9, &lv_font_montserrat_40, true};
const FlapStyle FLAP_MID = {23, 34, 2, 5, &lv_font_montserrat_20, true};
const FlapStyle FLAP_SMALL = {17, 26, 2, 4, &lv_font_montserrat_16, false};

namespace {

constexpr uint32_t FRAME_MS = 25;    // the panel redraws every 26 ms
constexpr int COLUMN_DELAY_MS = 25;  // each cell sets off a little after the one before
constexpr int REVEAL_DELAY_MS = 300;  // the whole screen is redrawn first, which would hold up the flaps

struct Letter {
  const uint8_t* cover;  // how much of each pixel in the cell it covers, 0..32
  int x0, x1;            // columns it uses
};
// Every FLAP_CHARSET letter in one size. The shapes share one block, big enough for malloc to put
// it in PSRAM: one by one they'd use up the internal RAM that Wi-Fi needs.
struct Letters {
  std::vector<uint8_t> block;
  std::vector<Letter> list;
};
using Pane = uint16_t*;  // an empty cell: w x h pixels

struct Cell {
  int start = 0, target = 0;
  int shown = 0;       // the letter on show, or being flipped to
  uint32_t since = 0;  // when it sets off
  bool moving = false;
  bool hidden = false;  // the first flip is from bare background to the empty tile
};

struct Row {
  const FlapStyle* style;
  int x, y;
  const char* reel;
  int reel_len;
  float tone;
  uint16_t color = 0;
  std::vector<Cell> cells;
  std::vector<const Letter*> letters;  // by position on the reel
  Pane pane = nullptr;
  lv_draw_buf_t* buf = nullptr;        // the row at rest, for LVGL
  lv_timer_t* timer = nullptr;
};

fdb::Look look = fdb::look_steady(0);
std::vector<lv_obj_t*> rows;  // every row there is

uint16_t row_color(const Row& r) { return fdb::to565(fdb::mix_rgb(look.bg, look.fg, r.tone)); }

uint16_t blend(uint16_t fg, uint16_t bg, uint32_t a) {  // a: 0..32
  const uint32_t f = (fg | fg << 16) & 0x07E0F81F, b = (bg | bg << 16) & 0x07E0F81F;
  const uint32_t r = (((f - b) * a >> 5) + b) & 0x07E0F81F;
  return static_cast<uint16_t>(r | r >> 16);
}

Letter draw_letter(lv_obj_t* canvas, const FlapStyle& s, char c, uint8_t* cover) {
  Letter l = {cover, 0, 0};
  if (c == ' ') return l;
  lv_canvas_fill_bg(canvas, lv_color_black(), LV_OPA_COVER);
  lv_layer_t layer;
  lv_canvas_init_layer(canvas, &layer);
  const char text[2] = {c, 0};
  lv_draw_label_dsc_t d;
  lv_draw_label_dsc_init(&d);
  d.font = s.font;
  d.color = lv_color_white();
  d.align = LV_TEXT_ALIGN_CENTER;
  d.text = text;
  d.text_local = 1;
  const int h = lv_font_get_line_height(s.font);
  const lv_area_t middle = {-10, (s.h - h) / 2, s.w + 9, (s.h - h) / 2 + h - 1};
  lv_draw_label(&layer, &d, &middle);
  lv_canvas_finish_layer(canvas, &layer);

  const lv_draw_buf_t* buf = lv_canvas_get_draw_buf(canvas);
  l.x0 = s.w;
  for (int y = 0; y < s.h; ++y) {
    const uint16_t* px = reinterpret_cast<const uint16_t*>(buf->data + y * buf->header.stride);
    for (int x = 0; x < s.w; ++x) {
      const int a = ((px[x] >> 5 & 63) + 1) / 2;
      if (!a) continue;
      cover[y * s.w + x] = a;
      if (x < l.x0) l.x0 = x;
      if (x >= l.x1) l.x1 = x + 1;
    }
  }
  return l;
}

// Kept for good: rows of the same size share them.
const std::vector<Letter>& letters_for(const FlapStyle& s) {
  static std::map<const FlapStyle*, Letters> all;
  Letters& l = all[&s];
  if (!l.list.empty()) return l.list;
  const size_t n = std::strlen(fdb::FLAP_CHARSET), size = s.w * s.h;
  l.block.assign(n * size, 0);
  lv_draw_buf_t* buf = lv_draw_buf_create(s.w, s.h, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  lv_obj_t* canvas = lv_canvas_create(lv_layer_top());
  if (buf) lv_canvas_set_draw_buf(canvas, buf);
  else Serial.println("flaps: no memory for the letters");
  for (size_t i = 0; i < n; ++i) {
    uint8_t* cover = l.block.data() + i * size;
    l.list.push_back(buf ? draw_letter(canvas, s, fdb::FLAP_CHARSET[i], cover) : Letter{cover, 0, 0});
  }
  lv_obj_delete(canvas);
  if (buf) lv_draw_buf_destroy(buf);
  return l.list;
}

struct Panes {
  std::map<const FlapStyle*, Pane> all;
};
Panes panes;

void paint_pane(const FlapStyle& s, Pane p) {
  fdb::draw_glass(s.w, s.h, s.radius, look.bg, look.fg, look.glass, p, s.w);
  uint16_t* hinge = p + (s.h / 2 - 1) * s.w;
  const uint16_t line = fdb::to565(fdb::mix_rgb(look.bg, look.fg == look.bg ? look.bg : 0x101410, 0.75f));
  const uint32_t a = static_cast<uint32_t>((s.cut ? 26 : 11) * look.glass);
  for (int x = 1; x < s.w - 1; ++x) hinge[x] = blend(line, hinge[x], a);
}

Pane pane_for(const FlapStyle& s) {
  Pane& p = panes.all[&s];
  if (p) return p;
  p = static_cast<Pane>(heap_caps_malloc(s.w * s.h * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (p) paint_pane(s, p);
  return p;
}

constexpr int BARE = -1;  // instead of a letter: no tile, just background

// Draws a cell into `to_px`, `stride` pixels per line.
void draw_cell(const Row& row, int from, int to, int phase, uint16_t* to_px, int stride) {
  const FlapStyle& s = *row.style;
  const int hinge = s.h / 2 - 1;
  fdb::FlapLine lines[80];
  fdb::flap_lines(s.h, phase, lines);
  for (int y = 0; y < s.h; ++y) {
    const fdb::FlapLine l = lines[y];
    uint16_t* out = to_px + y * stride;
    const int which = l.next ? to : from;
    if (which == BARE) {
      std::fill(out, out + s.w, fdb::to565(look.bg));
      continue;
    }
    std::memcpy(out, row.pane + l.y * s.w, s.w * sizeof(uint16_t));
    const Letter* c = row.letters[which];
    if ((s.cut && y == hinge) || !c) continue;
    const uint8_t* cover = c->cover + l.y * s.w;
    for (int x = c->x0; x < c->x1; ++x) {
      if (cover[x]) out[x] = cover[x] >= 32 ? row.color : blend(row.color, out[x], cover[x]);
    }
  }
}

void draw_at_rest(Row& row, size_t i) {
  uint16_t* px = reinterpret_cast<uint16_t*>(row.buf->data) + i * (row.style->w + row.style->gap);
  const Cell& c = row.cells[i];
  const int k = c.moving && c.hidden ? BARE : c.moving ? c.shown : c.target;
  draw_cell(row, k, k, 0, px, row.buf->header.stride / 2);
}

// Moving cells go straight to the panel: through LVGL each would be copied twice more, and
// memory traffic is what limits the frame rate.
void tick(lv_timer_t* t) {
  static uint16_t px[52 * 68];  // one FLAP_BIG cell, in internal RAM
  lv_obj_t* canvas = static_cast<lv_obj_t*>(lv_timer_get_user_data(t));
  Row& row = *static_cast<Row*>(lv_obj_get_user_data(canvas));
  const FlapStyle& s = *row.style;
  const bool visible = lv_obj_get_screen(canvas) == lv_screen_active();
  const uint32_t now = lv_tick_get();
  bool moving = false;
  for (size_t i = 0; i < row.cells.size(); ++i) {
    Cell& c = row.cells[i];
    if (!c.moving) continue;
    int32_t ms = static_cast<int32_t>(now - c.since);
    if (ms < 0) {  // not its turn yet
      moving = true;
      continue;
    }
    fdb::FlapState f;
    if (c.hidden && ms < fdb::FLAP_STEP_MS) {
      f = {BARE, c.start, static_cast<int>(ms) * 256 / fdb::FLAP_STEP_MS, false};
    } else {
      if (c.hidden) {
        c.hidden = false;
        c.since += fdb::FLAP_STEP_MS;
        ms -= fdb::FLAP_STEP_MS;
      }
      f = fdb::flap_at(c.start, c.target, row.reel_len, ms);
    }
    c.shown = f.to;
    c.moving = !f.done;
    moving |= c.moving;
    if (visible) {
      draw_cell(row, f.from, f.to, f.phase, px, s.w);
      board_draw(row.x + i * (s.w + s.gap), row.y, s.w, s.h, px);
    }
    if (f.done) draw_at_rest(row, i);
  }
  if (!moving) lv_timer_pause(t);
}

void on_delete(lv_event_t* e) {
  Row* row = static_cast<Row*>(lv_event_get_user_data(e));
  rows.erase(std::remove(rows.begin(), rows.end(), lv_event_get_target_obj(e)), rows.end());
  if (row->timer) lv_timer_delete(row->timer);
  if (row->buf) lv_draw_buf_destroy(row->buf);
  delete row;
}

}  // namespace

lv_obj_t* flap_row_create(lv_obj_t* parent, int x, int y, size_t width, const FlapStyle& s, float tone,
                          const char* reel) {
  Row* row = new Row();
  row->style = &s;
  row->x = x;
  row->y = y;
  row->reel = reel;
  row->reel_len = static_cast<int>(std::strlen(reel));
  row->tone = tone;
  row->color = row_color(*row);
  row->cells.resize(width);
  const auto& letters = letters_for(s);
  for (const char* p = reel; *p; ++p) {
    const char* at = std::strchr(fdb::FLAP_CHARSET, *p);
    row->letters.push_back(at ? &letters[at - fdb::FLAP_CHARSET] : nullptr);
  }

  const int w = width * (s.w + s.gap) - s.gap;
  row->pane = pane_for(s);
  row->buf = lv_draw_buf_create(w, s.h, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  lv_obj_t* canvas = lv_canvas_create(parent);
  lv_obj_set_pos(canvas, x, y);
  if (row->buf && row->pane) {
    lv_canvas_set_draw_buf(canvas, row->buf);
    lv_canvas_fill_bg(canvas, lv_color_hex(look.bg), LV_OPA_COVER);
    for (size_t i = 0; i < width; ++i) draw_at_rest(*row, i);
  } else {
    Serial.println("flaps: no memory for a row");
  }
  lv_obj_set_user_data(canvas, row);
  rows.push_back(canvas);
  row->timer = lv_timer_create(tick, FRAME_MS, canvas);
  lv_timer_pause(row->timer);
  lv_obj_add_event_cb(canvas, on_delete, LV_EVENT_DELETE, row);
  return canvas;
}

static void set(lv_obj_t* canvas, const std::string& target, bool reveal) {
  Row* row = static_cast<Row*>(lv_obj_get_user_data(canvas));
  if (!row->buf || !row->pane) return;
  const uint32_t now = lv_tick_get();
  bool changed = false;
  for (size_t i = 0; i < row->cells.size(); ++i) {
    Cell& c = row->cells[i];
    const char* p = std::strchr(row->reel, i < target.size() && target[i] ? target[i] : ' ');
    const int t = p ? static_cast<int>(p - row->reel) : 0;
    if (t == c.target && !reveal) continue;
    if (reveal) c.shown = 0;
    c.start = c.shown;
    c.target = t;
    if (reveal || !c.hidden) c.since = now + i * COLUMN_DELAY_MS + (reveal ? REVEAL_DELAY_MS : 0);  // a hidden cell keeps its turn
    if (reveal) c.hidden = true;
    c.moving = changed = true;
    if (reveal) draw_at_rest(*row, i);
  }
  if (reveal) lv_obj_invalidate(canvas);
  if (changed) lv_timer_resume(row->timer);
}

void flap_row_set(lv_obj_t* row, const std::string& target) { set(row, target, false); }
void flap_row_reveal(lv_obj_t* row, const std::string& target) { set(row, target, true); }

void flap_look(const fdb::Look& l) {
  look = l;
  for (auto& p : panes.all) {
    if (p.second) paint_pane(*p.first, p.second);
  }
  for (lv_obj_t* canvas : rows) {
    Row& row = *static_cast<Row*>(lv_obj_get_user_data(canvas));
    if (!row.buf || !row.pane) continue;
    row.color = row_color(row);
    lv_canvas_fill_bg(canvas, lv_color_hex(look.bg), LV_OPA_COVER);
    for (size_t i = 0; i < row.cells.size(); ++i) draw_at_rest(row, i);
    lv_obj_invalidate(canvas);
  }
}
