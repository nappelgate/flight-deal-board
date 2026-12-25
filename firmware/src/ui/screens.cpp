#include "screens.h"

#include <Arduino.h>

#include <lvgl.h>

#include "../board/board.h"
#include "flap_row.h"
#include "qr_fit.h"

namespace {

constexpr uint32_t INK = 0xF2EFE6, DIM = 0x8B8B8B, YELLOW = 0xF5C518, GREEN = 0x3DDC84;
constexpr int X0 = 72;
constexpr int BOX_SETUP = 260;  // most room each white box may take
constexpr int BOX_BOOK = 456;

void (*qr_cb)() = nullptr;
void (*close_cb)() = nullptr;

struct { lv_obj_t *scr = nullptr, *dest, *price, *pct, *note, *dates, *via, *kind, *suffix, *stops, *age; } deal;
struct { lv_obj_t *scr = nullptr, *dest, *price, *dates, *left, *qr; } book;
struct { lv_obj_t *scr = nullptr, *home, *clock; } idle;
lv_obj_t* setup_scr = nullptr;
lv_obj_t* dot = nullptr;

lv_obj_t* screen() {
  lv_obj_t* s = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(s, lv_color_hex(FLAP_BACKDROP), 0);
  lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

lv_obj_t* label(lv_obj_t* p, int x, int y, const lv_font_t* font, uint32_t color, const char* s = "") {
  lv_obj_t* l = lv_label_create(p);
  lv_label_set_text(l, s);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

lv_obj_t* flaps(lv_obj_t* p, int x, int y, size_t width, uint32_t color) {
  lv_obj_t* r = flap_row_create(p, width, lv_color_hex(color));
  lv_obj_set_pos(r, x, y);
  return r;
}

lv_obj_t* qr_box(lv_obj_t* p) {
  lv_obj_t* box = lv_obj_create(p);
  lv_obj_remove_style_all(box);
  lv_obj_set_style_bg_color(box, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, 4, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);  // taps go to the screen behind it
  lv_obj_t* q = lv_qrcode_create(box);
  lv_qrcode_set_dark_color(q, lv_color_black());
  lv_qrcode_set_light_color(q, lv_color_white());
  lv_obj_center(q);
  return q;
}

// Draws the code as large as max_box allows, with the white box trimmed to it.
bool qr_set(lv_obj_t* q, const std::string& data, int max_box) {
  const fdb::QrFit fit = fdb::qr_fit(data.size(), max_box);
  if (data.empty() || !fit.code) return false;
  lv_obj_set_size(lv_obj_get_parent(q), fit.box, fit.box);
  lv_qrcode_set_size(q, fit.code);
  const lv_draw_buf_t* buf = lv_canvas_get_draw_buf(q);  // set_size only logs when memory runs out
  if (!buf || static_cast<int>(buf->header.w) != fit.code) {
    Serial.printf("qr: no memory for %d px\n", fit.code);
    return false;
  }
  return lv_qrcode_update(q, data.data(), data.size()) == LV_RESULT_OK;
}

void on_qr(lv_event_t*) { if (qr_cb) qr_cb(); }
void on_close(lv_event_t*) { if (close_cb) close_cb(); }

void build_deal() {
  lv_obj_t* s = deal.scr = screen();
  const lv_font_t* small = &lv_font_montserrat_14;
  const lv_font_t* mid = &lv_font_montserrat_20;
  deal.kind = label(s, X0, 12, mid, YELLOW);
  const struct { const char* name; int y; } rows[] = {{"TO", 44}, {"FARE", 122}, {"DATES", 200}, {"VIA", 278}};
  for (const auto& r : rows) label(s, 14, r.y + 26, small, DIM, r.name);
  deal.dest = flaps(s, X0, 44, fdb::W_DEST, INK);
  deal.price = flaps(s, X0, 122, fdb::W_PRICE, YELLOW);
  deal.suffix = label(s, 358, 144, mid, INK);
  deal.pct = flaps(s, 430, 122, fdb::W_PCT, GREEN);
  deal.note = label(s, 662, 132, mid, GREEN);
  deal.dates = flaps(s, X0, 200, fdb::W_DATES, INK);
  deal.via = flaps(s, X0, 278, fdb::W_VIA, INK);
  deal.stops = label(s, X0, 360, mid, INK);
  deal.age = label(s, X0, 434, mid, DIM);

  lv_obj_t* b = lv_button_create(s);
  lv_obj_set_size(b, 200, 64);
  lv_obj_align(b, LV_ALIGN_BOTTOM_RIGHT, -20, -18);
  lv_obj_set_ext_click_area(b, 16);
  lv_obj_set_style_bg_color(b, lv_color_hex(YELLOW), 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_add_event_cb(b, on_qr, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, "SCAN TO BOOK");
  lv_obj_set_style_text_font(l, mid, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(0x141414), 0);
  lv_obj_center(l);
}

void build_book() {
  lv_obj_t* s = book.scr = screen();
  lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s, on_close, LV_EVENT_CLICKED, nullptr);
  const lv_font_t* mid = &lv_font_montserrat_20;
  label(s, 30, 40, mid, DIM, "SCAN TO BOOK");
  book.dest = label(s, 30, 90, &lv_font_montserrat_32, INK);
  book.price = label(s, 30, 145, &lv_font_montserrat_32, YELLOW);
  book.dates = label(s, 30, 205, mid, INK);
  book.left = label(s, 30, 390, mid, DIM);
  label(s, 30, 420, mid, DIM, "Tap anywhere to close");
  book.qr = qr_box(s);
  lv_obj_align(lv_obj_get_parent(book.qr), LV_ALIGN_RIGHT_MID, -12, 0);
}

void load(lv_obj_t* s) {
  if (lv_screen_active() != s) lv_screen_load(s);
}

}  // namespace

void screens_begin(void (*qr)(), void (*close)()) {
  qr_cb = qr;
  close_cb = close;
}

void deal_screen_show(const fdb::CardText& c) {
  if (!deal.scr) build_deal();
  load(deal.scr);
  flap_row_set(deal.dest, c.dest);
  flap_row_set(deal.price, c.price);
  flap_row_set(deal.pct, c.pct);
  const bool below = c.pct[0] != ' ';  // otherwise the note takes the percentage's place
  lv_obj_set_flag(deal.pct, LV_OBJ_FLAG_HIDDEN, !below);
  lv_label_set_text(deal.note, c.price_note.c_str());
  lv_obj_set_x(deal.note, below ? 662 : 430);
  lv_obj_set_style_text_color(deal.note, lv_color_hex(c.price_note[0] == 'B' ? GREEN : DIM), 0);
  flap_row_set(deal.dates, c.dates);
  flap_row_set(deal.via, c.via);
  lv_label_set_text(deal.kind, c.kind_label.c_str());
  lv_label_set_text(deal.suffix, c.price_suffix.c_str());
  lv_label_set_text(deal.stops, c.stops_label.c_str());
  deal_screen_age(c.age);
}

bool qr_screen_show(const fdb::CardText& c, const std::string& url) {
  if (!book.scr) build_book();
  if (!qr_set(book.qr, url, BOX_BOOK)) return false;
  lv_label_set_text(book.dest, c.dest.c_str());
  lv_label_set_text_fmt(book.price, "%s %s", c.price.c_str(), c.price_suffix.c_str());
  lv_label_set_text(book.dates, c.dates.c_str());
  load(book.scr);
  return true;
}

void qr_screen_countdown(int seconds) {
  static int last = -1;
  if (!book.scr || seconds == last) return;
  last = seconds;
  lv_label_set_text_fmt(book.left, "Closes in %d s", seconds);
}

void deal_screen_age(const std::string& age) {
  if (deal.scr && age != lv_label_get_text(deal.age)) lv_label_set_text(deal.age, age.c_str());
}

void idle_screen_show(const std::string& home, const std::string& clock) {
  if (!idle.scr) {
    idle.scr = screen();
    idle.clock = flaps(idle.scr, 0, 0, 5, INK);
    lv_obj_align(idle.clock, LV_ALIGN_CENTER, 0, -40);
    idle.home = label(idle.scr, 0, 0, &lv_font_montserrat_20, DIM);
    lv_obj_align(idle.home, LV_ALIGN_CENTER, 0, 40);
  }
  load(idle.scr);
  flap_row_set(idle.clock, fdb::to_flap(clock, 5));
  const std::string t = home.empty() ? "WAITING FOR FARES" : "WAITING FOR FARES FROM " + home;
  if (t != lv_label_get_text(idle.home)) lv_label_set_text(idle.home, t.c_str());
}

void setup_screen_show(const char* ssid) {
  if (!setup_scr) {
    lv_obj_t* s = setup_scr = screen();
    label(s, 40, 40, &lv_font_montserrat_40, YELLOW, "LET'S GET ONLINE");
    lv_obj_t* l = label(s, 40, 130, &lv_font_montserrat_20, INK);
    lv_label_set_text_fmt(l,
                          "1.  On your phone, scan the code,\n"
                          "     or join the Wi-Fi network\n"
                          "     %s\n\n"
                          "2.  A setup page opens. Tap\n"
                          "     Configure WiFi. If it doesn't open,\n"
                          "     go to 192.168.4.1\n\n"
                          "3.  Pick your home network and\n"
                          "     type its password.\n\n"
                          "This board needs 2.4 GHz Wi-Fi.",
                          ssid);
    const std::string join = std::string("WIFI:T:nopass;S:") + ssid + ";;";
    lv_obj_t* q = qr_box(s);
    lv_obj_align(lv_obj_get_parent(q), LV_ALIGN_TOP_RIGHT, -40, 130);
    qr_set(q, join, BOX_SETUP);
  }
  load(setup_scr);
}

void offline_dot(bool show) {
  if (!dot) {
    dot = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, 5, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xD9534F), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -12, 12);
  }
  lv_obj_set_flag(dot, LV_OBJ_FLAG_HIDDEN, !show);
}
