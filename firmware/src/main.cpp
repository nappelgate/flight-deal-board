// Board bring-up: a test pattern, a flap row and a backlight blink every 10 s.
// Task 6 replaces this with the real loop.
#include <Arduino.h>
#include <lvgl.h>

#include "board/board.h"
#include "card_text.h"
#include "ui/flap_row.h"

namespace {
lv_obj_t* row = nullptr;
bool lit = true;
uint32_t next_ms = 10000;

lv_obj_t* text(const char* s, int x, int y, uint32_t color) {
  lv_obj_t* l = lv_label_create(lv_screen_active());
  lv_label_set_text(l, s);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

lv_obj_t* block(int x, int y, int w, int h, uint32_t color) {
  lv_obj_t* o = lv_obj_create(lv_screen_active());
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  return o;
}

void draw_pattern() {
  lv_obj_set_style_bg_color(lv_screen_active(), lv_color_black(), 0);
  // One 2 px line on each edge: all four must be visible
  block(0, 0, BOARD_W, 2, 0xFFFFFF);
  block(0, BOARD_H - 2, BOARD_W, 2, 0xFFFFFF);
  block(0, 0, 2, BOARD_H, 0xFFFFFF);
  block(BOARD_W - 2, 0, 2, BOARD_H, 0xFFFFFF);
  const struct { const char* name; uint32_t color, ink; } bars[] = {
      {"RED", 0xFF0000, 0xFFFFFF},  {"GREEN", 0x00FF00, 0x000000}, {"BLUE", 0x0000FF, 0xFFFFFF},
      {"WHITE", 0xFFFFFF, 0x000000}, {"YELLOW", 0xF5C518, 0x000000}};
  for (int i = 0; i < 5; ++i) {
    block(20 + i * 152, 60, 152, 150, bars[i].color);
    text(bars[i].name, 30 + i * 152, 70, bars[i].ink);
  }
  for (int i = 0; i < 32; ++i) block(16 + i * 24, 220, 24, 40, 0x010101 * (i * 255 / 31));
  text("TOP", 380, 14, 0xFFFFFF);
  text("Backlight turns off for 1 second, every 10 seconds", 130, 430, 0xAAAAAA);
  row = flap_row_create(lv_screen_active(), fdb::W_DEST, lv_color_hex(0xF2EFE6));
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 310);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("\nFlight Deal Board bring-up\nflash %u MB, psram %u KB\n",
                ESP.getFlashChipSize() / 1048576, ESP.getPsramSize() / 1024);
  if (!board_init()) {
    Serial.println("board: FAILED");
    while (true) delay(1000);
  }
  draw_pattern();
  Serial.println("board: OK");
}

void loop() {
  static int n = 0;
  if (millis() >= next_ms) {
    lit = !lit;
    const bool ok = board_backlight(lit);
    if (lit) flap_row_set(row, fdb::to_flap(n++ % 2 ? "Reykjavik" : "Lisbon", fdb::W_DEST));
    Serial.printf("up %lu s, backlight %s (%s), heap %u, lowest %u\n", millis() / 1000, lit ? "on" : "off",
                  ok ? "ok" : "NO ANSWER", ESP.getFreeHeap(), ESP.getMinFreeHeap());
    next_ms = millis() + (lit ? 9000 : 1000);
  }
  lv_timer_handler();
  delay(5);
}
