#include <Arduino.h>
#include <esp_timer.h>
#include <lvgl.h>
#include <time.h>

#include "board/board.h"
#include "card_cycle.h"
#include "card_text.h"
#include "config.h"
#include "net/feed_store.h"
#include "net/net.h"
#include "qr_view.h"
#include "rules.h"
#include "sample_feed.h"
#include "ui/screens.h"

namespace {

fdb::Feed feed;
uint32_t feed_rev = 0;
std::string shown;      // which card is up, so the flaps only move when it changes
int64_t shown_turn = -1;
bool backlight = true;
fdb::QrView qr;
fdb::CardText card;     // the fare on screen, for the QR code
std::string card_url;

int64_t now_ms() { return esp_timer_get_time() / 1000; }

void open_qr() {
  screens_look(fdb::look_steady(fdb::card_number(qr.card_time(now_ms()))));  // the fare may be mid-fade
  if (qr_screen_show(card, card_url)) qr.open(now_ms());
}

void close_qr() {
  qr.close(now_ms());
  shown.clear();  // brings the fare screen back; the flaps already match, so they stay still
}

std::optional<int64_t> clock_now() {
  const time_t t = time(nullptr);
  if (t < 1700000000) return std::nullopt;  // not synced yet
  return static_cast<int64_t>(t);
}

int tz_offset(time_t t) {
  struct tm local, utc;
  localtime_r(&t, &local);
  gmtime_r(&t, &utc);
  int days = local.tm_yday - utc.tm_yday;
  if (days > 1) days = -1;   // the two fall in different years
  if (days < -1) days = 1;
  return days * 86400 + (local.tm_hour - utc.tm_hour) * 3600 + (local.tm_min - utc.tm_min) * 60;
}

void update() {
  static const fdb::Rotation rotation(fdb::CARD_MS);
  const NetState net = net_state();
  if (net.feed_rev != feed_rev) {
    feed = net_feed();
    feed_rev = net.feed_rev;
    shown.clear();
  }
  if (qr.is_open() && !qr.update(now_ms())) shown.clear();
  const bool sample = SHOW_SAMPLES && !net.have_feed;
  const auto now = clock_now();
  struct tm local = {};
  if (now) {
    const time_t t = *now;
    localtime_r(&t, &local);
  }

  static const fdb::Feed samples = sample_feed();
  const auto deals = sample ? samples.deals : fdb::visible_deals(feed, now, now ? tz_offset(*now) : 0);
  const int i = rotation.index(qr.card_time(now_ms()), deals.size());
  const bool setup = net.portal && (sample || i < 0);
  const int64_t card_ms = qr.card_time(now_ms()), turn = fdb::card_number(card_ms);
  screens_look(setup || i < 0 ? fdb::look_steady(0) : qr.is_open() ? fdb::look_steady(turn) : fdb::look_at(card_ms));

  if (qr.is_open()) {
    qr_screen_countdown(qr.seconds_left(now_ms()));
  } else if (setup) {
    setup_screen_show(SETUP_SSID);
    shown.clear();
  } else if (i < 0) {
    char hhmm[6] = "";
    if (now) snprintf(hhmm, sizeof hhmm, "%02d:%02d", local.tm_hour, local.tm_min);
    idle_screen_show(feed.home, hhmm);
    shown.clear();
  } else {
    const fdb::Deal& d = deals[i];
    const std::string age = sample ? "SAMPLE FARES, NOT REAL" : fdb::age_note(d.fetched_at, now);
    const std::string key = std::to_string(turn) + d.booking_url;
    if (key != shown) {
      card = fdb::card_text(d, age);
      card_url = d.booking_url;
      deal_screen_show(card, turn != shown_turn);
      shown = key;
      shown_turn = turn;
    }
    deal_screen_age(age);
    deal_screen_timer(rotation.seconds_left(card_ms, deals.size()));
  }
  offline_dot(!setup && !net.fetch_ok);

  const int from = fdb::parse_hhmm(feed.quiet_start), to = fdb::parse_hhmm(feed.quiet_end);
  const bool quiet = !setup && now && from >= 0 && to >= 0 &&
                     fdb::in_quiet_hours(local.tm_hour * 60 + local.tm_min, from, to) && !board_awake();
  if (quiet && qr.is_open()) close_qr();
  if (backlight == quiet && board_backlight(!quiet)) {
    backlight = !quiet;
    Serial.printf("screen: %s\n", backlight ? "on" : "off for the night");
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("\nFlight Deal Board v%d\n", FW_VERSION);
  if (!board_init()) {
    Serial.println("board: FAILED");
    while (true) delay(1000);
  }
  if (!store_begin()) Serial.println("storage: FAILED, fares won't survive a restart");
  screens_begin(open_qr, close_qr);
  net_begin();
}

void loop() {
  static uint32_t next_update = 0, next_log = 0;
  const uint32_t now = millis();
  if (static_cast<int32_t>(now - next_update) >= 0) {
    next_update = now + 200;
    update();
  }
  if (static_cast<int32_t>(now - next_log) >= 0) {
    next_log = now + 60000;
    Serial.printf("up %lu min, heap %u, lowest %u\n", now / 60000, ESP.getFreeHeap(), ESP.getMinFreeHeap());
  }
  switch (Serial.available() ? Serial.read() : 0) {  // for tools/screenshot.py
    case 's': board_send_screen(); break;
    case 'q': open_qr(); break;
    case 'c': close_qr(); break;
  }
  lv_timer_handler();
  delay(5);
}
