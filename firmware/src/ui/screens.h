#pragma once
#include <string>

#include "card_text.h"

// Each call switches to that screen if needed and updates it. Call from the LVGL thread only.
void deal_screen_show(const fdb::CardText& c, const std::string& booking_url);
void deal_screen_age(const std::string& age);
void idle_screen_show(const std::string& home, const std::string& clock_hhmm);
void setup_screen_show(const char* ssid);
void offline_dot(bool show);
