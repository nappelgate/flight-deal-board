#include "flap_row.h"

#include <cstring>
#include <vector>

#include "card_text.h"

namespace {

constexpr uint32_t STEP_MS = 50;
constexpr uint32_t JITTER_PCT = 30;  // chance a cell skips a tick, so cells don't move in lockstep

struct Cell {
  lv_obj_t* box;
  lv_obj_t* label;
  int cur;     // index into FLAP_CHARSET
  int target;  // index into FLAP_CHARSET
};

struct Row {
  std::vector<Cell> cells;
  lv_timer_t* timer = nullptr;
};

const int N_CHARS = static_cast<int>(std::strlen(fdb::FLAP_CHARSET));

int char_index(char c) {
  const char* p = std::strchr(fdb::FLAP_CHARSET, c);
  return (p && c) ? static_cast<int>(p - fdb::FLAP_CHARSET) : 0;
}

void set_cell_char(Cell& cell) {
  char s[2] = {fdb::FLAP_CHARSET[cell.cur], 0};
  lv_label_set_text(cell.label, s);
}

void squash_exec(void* obj, int32_t v) {
  lv_obj_set_style_transform_scale_y(static_cast<lv_obj_t*>(obj), v, 0);
}

void squash(lv_obj_t* box) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, box);
  lv_anim_set_exec_cb(&a, squash_exec);
  lv_anim_set_values(&a, LV_SCALE_NONE / 4, LV_SCALE_NONE);
  lv_anim_set_duration(&a, STEP_MS - 10);
  lv_anim_start(&a);
}

void tick(lv_timer_t* t) {
  Row* row = static_cast<Row*>(lv_timer_get_user_data(t));
  bool moving = false;
  for (Cell& c : row->cells) {
    if (c.cur == c.target) continue;
    moving = true;
    if (lv_rand(0, 99) < JITTER_PCT) continue;
    c.cur = (c.cur + 1) % N_CHARS;
    set_cell_char(c);
    squash(c.box);
  }
  if (!moving) lv_timer_pause(t);
}

void on_delete(lv_event_t* e) {
  Row* row = static_cast<Row*>(lv_event_get_user_data(e));
  if (row->timer) lv_timer_delete(row->timer);
  delete row;
}

}  // namespace

lv_obj_t* flap_row_create(lv_obj_t* parent, size_t width, lv_color_t text_color) {
  lv_obj_t* cont = lv_obj_create(parent);
  lv_obj_remove_style_all(cont);
  lv_obj_set_size(cont, LV_SIZE_CONTENT, FLAP_CELL_H);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(cont, 3, 0);

  Row* row = new Row();
  for (size_t i = 0; i < width; ++i) {
    Cell c{};
    c.box = lv_obj_create(cont);
    lv_obj_remove_style_all(c.box);
    lv_obj_set_size(c.box, FLAP_CELL_W, FLAP_CELL_H);
    lv_obj_set_style_bg_color(c.box, lv_color_hex(0x222222), 0);
    lv_obj_set_style_bg_opa(c.box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(c.box, 3, 0);
    lv_obj_set_style_transform_pivot_y(c.box, FLAP_CELL_H / 2, 0);

    c.label = lv_label_create(c.box);
    lv_obj_set_style_text_color(c.label, text_color, 0);
    lv_obj_set_style_text_font(c.label, &lv_font_montserrat_32, 0);
    lv_obj_center(c.label);

    lv_obj_t* split = lv_obj_create(c.box);  // the hinge line across the middle
    lv_obj_remove_style_all(split);
    lv_obj_set_size(split, FLAP_CELL_W, 1);
    lv_obj_set_style_bg_color(split, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(split, LV_OPA_COVER, 0);
    lv_obj_align(split, LV_ALIGN_LEFT_MID, 0, 0);

    set_cell_char(c);
    row->cells.push_back(c);
  }
  row->timer = lv_timer_create(tick, STEP_MS, row);
  lv_timer_pause(row->timer);
  lv_obj_set_user_data(cont, row);
  lv_obj_add_event_cb(cont, on_delete, LV_EVENT_DELETE, row);
  return cont;
}

void flap_row_set(lv_obj_t* cont, const std::string& target) {
  Row* row = static_cast<Row*>(lv_obj_get_user_data(cont));
  for (size_t i = 0; i < row->cells.size(); ++i) {
    row->cells[i].target = char_index(i < target.size() ? target[i] : ' ');
  }
  lv_timer_resume(row->timer);
}
