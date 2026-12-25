#pragma once
#include <lvgl.h>

// Waveshare ESP32-S3-Touch-LCD-7 (800x480 RGB panel, CH422G I/O expander).

constexpr int BOARD_W = 800;
constexpr int BOARD_H = 480;

// Starts the panel, touch, LVGL and its display, then turns the backlight on.
// Returns nullptr if the panel or its buffers could not be set up.
lv_display_t* board_init();

// The backlight sits behind the I/O expander, so it is on or off with no dimming.
bool board_backlight(bool on);

// Whether the screen was touched in the last minute, lit or not.
bool board_awake();

// Puts w x h pixels straight on the panel, past LVGL. For animation: LVGL doesn't know, so the
// object there must end up looking the same.
void board_draw(int x, int y, int w, int h, const uint16_t* px);

// Sends the picture on the panel over serial for tools/screenshot.py. Takes some seconds.
void board_send_screen();
