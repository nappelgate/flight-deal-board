#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>

#include "board.h"

// Pins, timings and expander values follow Waveshare's own demo:
// github.com/waveshareteam/ESP32-S3-Touch-LCD-7, examples/ESP-IDF/09_lvgl_v9_demo

namespace {

constexpr int I2C_SDA = 8;
constexpr int I2C_SCL = 9;

// CH422G: each register is its own I2C address.
constexpr uint8_t CH422G_MODE = 0x24;
constexpr uint8_t CH422G_OUT = 0x38;
constexpr uint8_t MODE_OUTPUT = 0x01;
// Bits: 1 touch reset, 2 backlight, 3 LCD reset, 4 SD chip select (idle high), 5 USB/CAN select
constexpr uint8_t OUT_BACKLIGHT_ON = 0x1E;
constexpr uint8_t OUT_BACKLIGHT_OFF = 0x1A;

constexpr int DRAW_LINES = 40;

esp_lcd_panel_handle_t panel = nullptr;

bool i2c_write(uint8_t addr, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool panel_init() {
  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = 16 * 1000 * 1000;
  cfg.timings.h_res = BOARD_W;
  cfg.timings.v_res = BOARD_H;
  cfg.timings.hsync_pulse_width = 4;
  cfg.timings.hsync_back_porch = 8;
  cfg.timings.hsync_front_porch = 8;
  cfg.timings.vsync_pulse_width = 4;
  cfg.timings.vsync_back_porch = 8;
  cfg.timings.vsync_front_porch = 8;
  cfg.timings.flags.pclk_active_neg = 1;
  cfg.data_width = 16;
  cfg.in_color_format = LCD_COLOR_FMT_RGB565;
  cfg.out_color_format = LCD_COLOR_FMT_RGB565;
  cfg.num_fbs = 1;
  // Feeds the panel from internal RAM, so Wi-Fi and flash activity don't shift the picture
  cfg.bounce_buffer_size_px = BOARD_W * 10;
  cfg.hsync_gpio_num = GPIO_NUM_46;
  cfg.vsync_gpio_num = GPIO_NUM_3;
  cfg.de_gpio_num = GPIO_NUM_5;
  cfg.pclk_gpio_num = GPIO_NUM_7;
  cfg.disp_gpio_num = GPIO_NUM_NC;
  const int data[16] = {14, 38, 18, 17, 10,       // B3..B7
                        39, 0,  45, 48, 47, 21,   // G2..G7
                        1,  2,  42, 41, 40};      // R3..R7
  for (int i = 0; i < 16; ++i) cfg.data_gpio_nums[i] = static_cast<gpio_num_t>(data[i]);
  cfg.flags.fb_in_psram = 1;

  esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &panel);
  if (err == ESP_OK) err = esp_lcd_panel_init(panel);
  if (err != ESP_OK) Serial.printf("panel: %s\n", esp_err_to_name(err));
  return err == ESP_OK;
}

void flush(lv_display_t* disp, const lv_area_t* a, uint8_t* px) {
  esp_lcd_panel_draw_bitmap(panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);  // copies before returning
  lv_display_flush_ready(disp);
}

uint32_t tick_ms() { return millis(); }

}  // namespace

bool board_backlight(bool on) {
  return i2c_write(CH422G_MODE, MODE_OUTPUT) &&
         i2c_write(CH422G_OUT, on ? OUT_BACKLIGHT_ON : OUT_BACKLIGHT_OFF);
}

lv_display_t* board_init() {
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  if (!board_backlight(false)) Serial.println("expander: no answer");  // dark until there's a picture
  if (!panel_init()) return nullptr;

  lv_init();
  lv_tick_set_cb(tick_ms);
  const size_t bytes = BOARD_W * DRAW_LINES * sizeof(uint16_t);
  void* buf = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf) {
    Serial.println("display: no memory for the draw buffer");
    return nullptr;
  }
  lv_display_t* disp = lv_display_create(BOARD_W, BOARD_H);
  lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(disp, flush);
  lv_display_set_buffers(disp, buf, nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  board_backlight(true);
  return disp;
}
