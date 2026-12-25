#include "screens.h"

#include <lvgl.h>

#include "../board/board.h"
#include "flap_row.h"

namespace {

constexpr uint32_t INK = 0xF2EFE6, DIM = 0x8B8B8B, YELLOW = 0xF5C518, GREEN = 0x3DDC84;
constexpr int X0 = 64;
// 228 px is 4 px per module for the 57-module code a real 204-character booking link needs: 44 mm
constexpr int QR = 228, QR_PAD = 10, QR_BOX = QR + 2 * QR_PAD;

struct {
  lv_obj_t *scr = nullptr, *dest, *price, *pct, *dates, *via, *kind, *suffix, *stops, *age, *qr;
  std::string url;
} deal;
struct { lv_obj_t *scr = nullptr, *home, *clock; } idle;
lv_obj_t* setup_scr = nullptr;
lv_obj_t* dot = nullptr;

lv_obj_t* screen() {
  lv_obj_t* s = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(s, lv_color_hex(0x0C0C0C), 0);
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

lv_obj_t* qr_box(lv_obj_t* p, int x, int y) {
  lv_obj_t* box = lv_obj_create(p);
  lv_obj_remove_style_all(box);
  lv_obj_set_pos(box, x, y);
  lv_obj_set_size(box, QR_BOX, QR_BOX);
  lv_obj_set_style_bg_color(box, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, 6, 0);
  lv_obj_t* q = lv_qrcode_create(box);
  lv_qrcode_set_size(q, QR);
  lv_qrcode_set_dark_color(q, lv_color_black());
  lv_qrcode_set_light_color(q, lv_color_white());
  lv_obj_center(q);
  return q;
}

void build_deal() {
  lv_obj_t* s = deal.scr = screen();
  const lv_font_t* small = &lv_font_montserrat_14;
  const lv_font_t* mid = &lv_font_montserrat_20;
  deal.kind = label(s, X0, 14, mid, YELLOW);
  const struct { const char* name; int y; } rows[] = {{"TO", 50}, {"FARE", 120}, {"DATES", 190}, {"VIA", 260}};
  for (const auto& r : rows) label(s, 10, r.y + 20, small, DIM, r.name);
  deal.dest = flaps(s, X0, 50, fdb::W_DEST, INK);
  deal.price = flaps(s, X0, 120, fdb::W_PRICE, YELLOW);
  deal.suffix = label(s, 266, 136, mid, INK);
  deal.pct = flaps(s, 350, 120, fdb::W_PCT, GREEN);
  label(s, 516, 126, mid, GREEN, "BELOW\nTYPICAL");
  deal.dates = flaps(s, X0, 190, fdb::W_DATES, INK);
  deal.via = flaps(s, X0, 260, fdb::W_VIA, INK);
  deal.stops = label(s, X0, 328, mid, INK);
  deal.age = label(s, X0, 442, mid, DIM);
  label(s, 552, 194, mid, INK, "SCAN TO BOOK");
  deal.qr = qr_box(s, BOARD_W - 10 - QR_BOX, 222);
}

void load(lv_obj_t* s) {
  if (lv_screen_active() != s) lv_screen_load(s);
}

}  // namespace

void deal_screen_show(const fdb::CardText& c, const std::string& url) {
  if (!deal.scr) build_deal();
  load(deal.scr);
  flap_row_set(deal.dest, c.dest);
  flap_row_set(deal.price, c.price);
  flap_row_set(deal.pct, c.pct);
  flap_row_set(deal.dates, c.dates);
  flap_row_set(deal.via, c.via);
  lv_label_set_text(deal.kind, c.kind_label.c_str());
  lv_label_set_text(deal.suffix, c.price_suffix.c_str());
  lv_label_set_text(deal.stops, c.stops_label.c_str());
  deal_screen_age(c.age);
  if (url != deal.url) {
    // A link too long to encode hides the code: a stale one would open the wrong trip
    const bool ok = !url.empty() && lv_qrcode_update(deal.qr, url.data(), url.size()) == LV_RESULT_OK;
    lv_obj_set_flag(lv_obj_get_parent(deal.qr), LV_OBJ_FLAG_HIDDEN, !ok);
    deal.url = url;
  }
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
    lv_qrcode_update(qr_box(s, BOARD_W - 40 - QR_BOX, 130), join.data(), join.size());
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
