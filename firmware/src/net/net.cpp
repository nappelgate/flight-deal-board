#include "net.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include <mutex>

#include "../config.h"
#include "deal_parse.h"
#include "feed_store.h"
#include "ota.h"
#include "tz.h"

namespace {

std::mutex mu;
NetState state;
fdb::Feed feed;

template <class F>
void with_state(F f) {
  std::lock_guard<std::mutex> l(mu);
  f();
}

void publish(const fdb::Feed& f) {
  setenv("TZ", fdb::posix_tz(f.tz).c_str(), 1);
  tzset();
  with_state([&] {
    feed = f;
    state.have_feed = true;
    ++state.feed_rev;
  });
}

bool fetch_feed(fdb::Feed& f) {
  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle();  // checks the server's certificate
  HTTPClient http;
  http.setConnectTimeout(15000);
  http.setTimeout(15000);
  if (!http.begin(tls, FEED_URL)) return false;
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("fetch: HTTP %d\n", code);
    http.end();
    return false;
  }
  const String body = http.getString();
  http.end();
  const std::string json(body.c_str(), body.length());
  std::string err;
  if (!fdb::parse_feed(json, f, err)) {
    Serial.printf("fetch: rejected, %s\n", err.c_str());
    return false;
  }
  if (!feed_save_atomic(json)) Serial.println("cache: save failed");
  publish(f);
  Serial.printf("fetch: ok, %u deals\n", static_cast<unsigned>(f.deals.size()));
  ota_mark_good();
  return true;
}

bool fetch() {
  fdb::Feed f;
  if (!fetch_feed(f)) return false;
  // Only now that the feed's secure connection is closed: there isn't memory for two at once
  ota_check(f);
  return true;
}

void net_task(void*) {
  fdb::Feed cached;
  if (feed_load_cached(cached)) publish(cached);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFiManager wm;
  wm.setDebugOutput(false);
  wm.setConfigPortalBlocking(false);
  wm.setTitle("Flight Deal Board");
  std::vector<const char*> menu = {"wifi", "exit"};
  wm.setMenu(menu);

  const bool saved = wm.getWiFiIsSaved();
  Serial.printf("wifi: %s\n", saved ? "trying the saved network" : "none saved, opening setup");
  if (saved) WiFi.begin();

  bool was_online = false, portal = false, first = true;
  uint32_t offline_since = millis(), portal_since = 0, last_try = 0;
  bool ok = false;

  for (;;) {
    const uint32_t now = millis();
    const bool online = WiFi.status() == WL_CONNECTED;

    if (online && !was_online) {
      Serial.printf("wifi: joined, signal %d dBm\n", WiFi.RSSI());
      configTzTime(getenv("TZ") ? getenv("TZ") : "UTC0", "pool.ntp.org", "time.google.com");
      first = true;
    }
    if (!online && was_online) {
      Serial.println("wifi: lost");
      offline_since = now;
    }
    was_online = online;

    if (portal) {
      wm.process();
      if (online || now - portal_since > PORTAL_OPEN_MS) {
        if (wm.getConfigPortalActive()) wm.stopConfigPortal();
        WiFi.mode(WIFI_STA);
        portal = false;
        offline_since = now;
        if (!online && wm.getWiFiIsSaved()) WiFi.begin();
        Serial.println("setup: closed");
      }
    } else if (!online && (!wm.getWiFiIsSaved() || now - offline_since > PORTAL_AFTER_MS)) {
      wm.startConfigPortal(SETUP_SSID);
      portal = true;
      portal_since = now;
      Serial.printf("setup: join %s\n", SETUP_SSID);
    }

    if (online && !portal && (first || now - last_try > (ok ? FETCH_EVERY_MS : FETCH_RETRY_MS))) {
      first = false;
      ok = fetch();
      last_try = millis();
    }
    ota_watch();
    with_state([&] {
      state.online = online;
      state.portal = portal;
      state.fetch_ok = ok && online;
    });
    vTaskDelay(pdMS_TO_TICKS(portal ? 5 : 100));
  }
}

}  // namespace

void net_begin() { xTaskCreatePinnedToCore(net_task, "net", 16384, nullptr, 1, nullptr, 0); }

NetState net_state() {
  std::lock_guard<std::mutex> l(mu);
  return state;
}

fdb::Feed net_feed() {
  std::lock_guard<std::mutex> l(mu);
  return feed;
}
