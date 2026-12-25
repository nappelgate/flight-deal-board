#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_timer.h>

#include "board.h"
#include "tap_wake.h"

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

constexpr uint8_t OUT_TOUCH_RESET = 0x18;  // touch chip held in reset, backlight off

constexpr int TOUCH_INT = 4;
constexpr uint8_t GT911 = 0x5D;
constexpr uint16_t GT911_ID = 0x8140;
constexpr uint16_t GT911_STATUS = 0x814E;  // bit 7: new data, low bits: number of fingers
constexpr uint16_t GT911_POINT = 0x8150;   // x low, x high, y low, y high

constexpr int DRAW_LINES = 40;

esp_lcd_panel_handle_t panel = nullptr;
bool lit = false;
fdb::TapWake wake;

int64_t now_ms() { return esp_timer_get_time() / 1000; }

bool i2c_write(uint8_t addr, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool touch_read(uint16_t reg, uint8_t* out, size_t n) {
  Wire.beginTransmission(GT911);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission() != 0 || Wire.requestFrom(GT911, n) != n) return false;
  for (size_t i = 0; i < n; ++i) out[i] = Wire.read();
  return true;
}

// The interrupt pin held low while reset is released selects address 0x5D.
bool touch_init() {
  pinMode(TOUCH_INT, OUTPUT);
  digitalWrite(TOUCH_INT, LOW);
  i2c_write(CH422G_OUT, OUT_TOUCH_RESET);
  delay(20);
  i2c_write(CH422G_OUT, OUT_BACKLIGHT_OFF);
  delay(60);
  pinMode(TOUCH_INT, INPUT);
  delay(50);
  uint8_t id[3] = {};
  const bool ok = touch_read(GT911_ID, id, 3);
  Serial.printf("touch: %s\n", ok ? String(reinterpret_cast<char*>(id), 3).c_str() : "no answer");
  return ok;
}

void touch_poll(lv_indev_t*, lv_indev_data_t* data) {
  static bool down = false;
  static lv_point_t at = {0, 0};
  uint8_t status = 0;
  if (touch_read(GT911_STATUS, &status, 1) && (status & 0x80)) {
    uint8_t p[4];
    down = (status & 0x0F) > 0 && touch_read(GT911_POINT, p, 4);
    if (down) at = {p[0] | (p[1] << 8), p[2] | (p[3] << 8)};
    Wire.beginTransmission(GT911);  // tell the chip the data was read
    Wire.write(GT911_STATUS >> 8);
    Wire.write(GT911_STATUS & 0xFF);
    Wire.write(0);
    Wire.endTransmission();
  }
  data->point = at;
  data->state = wake.touch(down, lit, now_ms()) ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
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
  const bool ok = i2c_write(CH422G_MODE, MODE_OUTPUT) &&
                  i2c_write(CH422G_OUT, on ? OUT_BACKLIGHT_ON : OUT_BACKLIGHT_OFF);
  if (ok) lit = on;
  return ok;
}

void board_draw(int x, int y, int w, int h, const uint16_t* px) {
  if (panel) esp_lcd_panel_draw_bitmap(panel, x, y, x + w, y + h, px);
}

bool board_awake() { return wake.awake(now_ms()); }

lv_display_t* board_init() {
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  if (!board_backlight(false)) Serial.println("expander: no answer");  // dark until there's a picture
  const bool touch = touch_init();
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
  if (touch) {
    lv_indev_t* in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, touch_poll);
  }
  board_backlight(true);
  return disp;
}

// "SCREEN <w> <h>\n", then runs of (count, colour low byte, colour high byte).
void board_send_screen() {
  void* fb = nullptr;
  if (!panel || esp_lcd_rgb_panel_get_frame_buffer(panel, 1, &fb) != ESP_OK) return;
  const uint16_t* px = static_cast<const uint16_t*>(fb);
  constexpr int N = BOARD_W * BOARD_H;
  Serial.printf("SCREEN %d %d\n", BOARD_W, BOARD_H);
  Serial.flush();
  Serial.updateBaudRate(921600);  // the picture is big: over a minute at the usual speed
  delay(300);                     // while the PC switches too
  for (int i = 0; i < N;) {
    const uint16_t c = px[i];
    int n = 1;
    while (n < 255 && i + n < N && px[i + n] == c) ++n;
    const uint8_t run[3] = {static_cast<uint8_t>(n), static_cast<uint8_t>(c), static_cast<uint8_t>(c >> 8)};
    Serial.write(run, 3);
    i += n;
  }
  Serial.flush();
  delay(300);
  Serial.updateBaudRate(115200);
}
