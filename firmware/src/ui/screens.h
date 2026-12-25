#pragma once
#include <string>

#include "card_text.h"

// Each call switches to that screen if needed and updates it. Call from the LVGL thread only.
// `on_qr` runs when the QR button is tapped, `on_close` when the open code is tapped.
void screens_begin(void (*on_qr)(), void (*on_close)());
void deal_screen_show(const fdb::CardText& c);
void deal_screen_age(const std::string& age);
// Returns false if the link is too long to show as a code.
bool qr_screen_show(const fdb::CardText& c, const std::string& booking_url);
void qr_screen_countdown(int seconds);
void idle_screen_show(const std::string& home, const std::string& clock_hhmm);
void setup_screen_show(const char* ssid);
void offline_dot(bool show);
