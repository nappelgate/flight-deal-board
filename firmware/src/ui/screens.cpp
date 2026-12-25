#include "screens.h"

#include <Arduino.h>

#include <lvgl.h>

#include <vector>

#include "../board/board.h"
#include "flap_motion.h"
#include "flap_row.h"
#include "glass.h"
#include "qr_fit.h"

namespace {

constexpr int X0 = 72;
constexpr int BOX_SETUP = 260;  // most room each white box may take
constexpr int BOX_BOOK = 456;

void (*qr_cb)() = nullptr;
void (*close_cb)() = nullptr;

struct { lv_obj_t *scr = nullptr, *dest, *price, *pct, *note1, *note2, *dates, *via, *kind, *suffix, *stops, *age, *timer; } deal;
struct { lv_obj_t *scr = nullptr, *dest, *price, *suffix, *dates, *left, *qr; } book;
struct { lv_obj_t *scr = nullptr, *home, *clock; } idle;
lv_obj_t* setup_scr = nullptr;
lv_obj_t* qr_button = nullptr;
lv_draw_buf_t* qr_pane = nullptr;
constexpr int QR_W = 200, QR_H = 64;

fdb::Look look = fdb::look_steady(0);
std::vector<lv_obj_t*> backs, letters;  // screens, and lettering that doesn't flip: coloured by screens_look()
lv_obj_t* dot = nullptr;

lv_obj_t* screen() {
  lv_obj_t* s = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(s, lv_color_hex(look.bg), 0);
  backs.push_back(s);
  lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

lv_obj_t* label(lv_obj_t* p, int x, int y, const lv_font_t* font, const char* s = "") {
  lv_obj_t* l = lv_label_create(p);
  lv_label_set_text(l, s);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(fdb::mix_rgb(look.bg, look.fg, look.labels)), 0);
  letters.push_back(l);
  lv_obj_set_pos(l, x, y);
  return l;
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

void paint_button() {
  if (!qr_pane) return;
  fdb::draw_glass(QR_W, QR_H, 20, look.bg, look.fg, look.glass, reinterpret_cast<uint16_t*>(qr_pane->data),
                  qr_pane->header.stride / 2);
  lv_obj_invalidate(qr_button);
}

void build_deal() {
  lv_obj_t* s = deal.scr = screen();
  const lv_font_t* mid = &lv_font_montserrat_20;
  const struct { const char* name; int y; } rows[] = {{"TO", 44}, {"FARE", 122}, {"DATES", 200}, {"VIA", 278}};
  for (const auto& r : rows) label(s, 14, r.y + 26, &lv_font_montserrat_14, r.name);
  deal.kind = flap_row_create(s, X0, 10, fdb::W_KIND, FLAP_SMALL);
  deal.dest = flap_row_create(s, X0, 44, fdb::W_DEST, FLAP_BIG);
  deal.price = flap_row_create(s, X0, 122, fdb::W_PRICE, FLAP_BIG);
  deal.suffix = label(s, 358, 144, mid);
  deal.pct = flap_row_create(s, 430, 122, fdb::W_PCT, FLAP_BIG);
  deal.note1 = flap_row_create(s, 662, 128, fdb::W_NOTE, FLAP_SMALL);
  deal.note2 = flap_row_create(s, 662, 158, fdb::W_NOTE, FLAP_SMALL);
  deal.dates = flap_row_create(s, X0, 200, fdb::W_DATES, FLAP_BIG);
  deal.via = flap_row_create(s, X0, 278, fdb::W_VIA, FLAP_BIG);
  deal.stops = flap_row_create(s, X0, 358, fdb::W_STOPS, FLAP_SMALL);
  deal.age = flap_row_create(s, X0, 430, fdb::W_AGE, FLAP_SMALL);
  deal.timer = flap_row_create(s, 14, 430, 2, FLAP_SMALL, 0.4f, fdb::COUNTDOWN_REEL);

  lv_obj_t* b = qr_button = lv_button_create(s);
  lv_obj_remove_style_all(b);
  lv_obj_set_size(b, QR_W, QR_H);
  lv_obj_set_pos(b, 580, 398);
  lv_obj_set_ext_click_area(b, 16);
  qr_pane = lv_draw_buf_create(QR_W, QR_H, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  if (qr_pane) lv_obj_set_style_bg_image_src(b, qr_pane, 0);
  lv_obj_set_style_bg_image_opa(b, static_cast<lv_opa_t>(look.labels * 255), 0);
  paint_button();
  lv_obj_set_style_opa(b, LV_OPA_60, LV_STATE_PRESSED);
  lv_obj_add_event_cb(b, on_qr, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* l = label(b, 0, 0, mid, "SCAN TO BOOK");
  lv_obj_center(l);
}

void build_book() {
  lv_obj_t* s = book.scr = screen();
  lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s, on_close, LV_EVENT_CLICKED, nullptr);
  const lv_font_t* mid = &lv_font_montserrat_20;
  label(s, 30, 40, mid, "SCAN TO BOOK");
  book.dest = flap_row_create(s, 30, 90, fdb::W_DEST, FLAP_MID);
  book.price = flap_row_create(s, 30, 136, fdb::W_PRICE, FLAP_MID);
  book.suffix = label(s, 164, 142, mid);
  book.dates = flap_row_create(s, 30, 182, fdb::W_DATES, FLAP_MID);
  label(s, 30, 384, mid, "Closes in");
  book.left = flap_row_create(s, 130, 383, 2, FLAP_SMALL, 1, fdb::COUNTDOWN_REEL);
  label(s, 30, 420, mid, "Tap anywhere to close");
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

void screens_look(const fdb::Look& l) {
  const bool same_colors = l.bg == look.bg && l.fg == look.fg && l.glass == look.glass;
  if (same_colors && l.labels == look.labels) return;
  look = l;
  const lv_color_t ink = lv_color_hex(fdb::mix_rgb(l.bg, l.fg, l.labels));
  for (lv_obj_t* o : letters) lv_obj_set_style_text_color(o, ink, 0);
  if (qr_button) lv_obj_set_style_bg_image_opa(qr_button, static_cast<lv_opa_t>(l.labels * 255), 0);
  if (same_colors) return;  // the flaps are mid-flip then: leave them be
  if (qr_button) paint_button();
  for (lv_obj_t* o : backs) lv_obj_set_style_bg_color(o, lv_color_hex(l.bg), 0);
  flap_look(l);
}

void deal_screen_show(const fdb::CardText& c, bool reveal) {
  if (!deal.scr) build_deal();
  load(deal.scr);
  const auto put = reveal ? flap_row_reveal : flap_row_set;
  put(deal.kind, fdb::to_flap(c.kind_label, fdb::W_KIND));
  put(deal.dest, c.dest);
  put(deal.price, c.price);
  put(deal.pct, c.pct);
  const size_t cut = c.price_note.find('\n');
  put(deal.note1, fdb::to_flap(c.price_note.substr(0, cut), fdb::W_NOTE));
  put(deal.note2, fdb::to_flap(c.price_note.substr(cut + 1), fdb::W_NOTE));
  put(deal.dates, c.dates);
  put(deal.via, c.via);
  put(deal.stops, fdb::to_flap(c.stops_label, fdb::W_STOPS));
  put(deal.age, fdb::to_flap(c.age, fdb::W_AGE));
  if (reveal) put(deal.timer, "  ");
  lv_label_set_text(deal.suffix, c.price_suffix.c_str());
}

bool qr_screen_show(const fdb::CardText& c, const std::string& url) {
  if (!book.scr) build_book();
  if (!qr_set(book.qr, url, BOX_BOOK)) return false;
  flap_row_set(book.dest, c.dest);
  flap_row_set(book.price, c.price);
  lv_label_set_text(book.suffix, c.price_suffix.c_str());
  flap_row_set(book.dates, c.dates);
  load(book.scr);
  return true;
}

void qr_screen_countdown(int seconds) {
  if (book.scr) flap_row_set(book.left, fdb::countdown_text(seconds));
}

void deal_screen_age(const std::string& age) {
  if (deal.scr) flap_row_set(deal.age, fdb::to_flap(age, fdb::W_AGE));
}

void deal_screen_timer(int seconds) {
  if (deal.scr) flap_row_set(deal.timer, fdb::countdown_text(seconds));
}

void idle_screen_show(const std::string& home, const std::string& clock) {
  if (!idle.scr) {
    idle.scr = screen();
    idle.clock = flap_row_create(idle.scr, 262, 166, 5, FLAP_BIG);
    idle.home = label(idle.scr, 0, 0, &lv_font_montserrat_20);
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
    label(s, 40, 40, &lv_font_montserrat_40, "LET'S GET ONLINE");
    lv_obj_t* l = label(s, 40, 130, &lv_font_montserrat_20);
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
    lv_obj_set_size(dot, 14, 14);
    lv_obj_set_style_radius(dot, 7, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xD9534F), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dot, 2, 0);  // so it shows on the red card too
    lv_obj_set_style_border_color(dot, lv_color_hex(0xF2EDE0), 0);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -12, 12);
  }
  lv_obj_set_flag(dot, LV_OBJ_FLAG_HIDDEN, !show);
}
