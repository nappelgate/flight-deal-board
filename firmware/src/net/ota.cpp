#include "ota.h"

#include <Arduino.h>
#include <HTTPUpdate.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <esp_ota_ops.h>

#include "../config.h"
#include "ota_rules.h"

// Stops the Arduino core from approving new firmware at startup, before it has proved it can fetch.
extern "C" bool verifyRollbackLater() { return true; }

namespace {
bool on_trial() {
  esp_ota_img_states_t s;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) == ESP_OK &&
         s == ESP_OTA_IMG_PENDING_VERIFY;
}
}  // namespace

void ota_mark_good() {
  if (on_trial() && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) Serial.printf("ota: v%d kept\n", FW_VERSION);
}

void ota_watch() {
  if (millis() > OTA_PROVE_MS && on_trial()) {
    Serial.println("ota: no good fetch, going back");
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}

void ota_check(const fdb::Feed& f) {
  Preferences prefs;
  prefs.begin("ota", false);
  const int tried = prefs.getInt("tried", 0), tries = prefs.getInt("tries", 0);
  if (!fdb::ota_due(f.fw_version, FW_VERSION, tried, tries, f.fw_url, FW_URL_PREFIX)) {
    prefs.end();
    return;
  }
  Serial.printf("ota: installing v%d, heap %u\n", f.fw_version, ESP.getFreeHeap());
  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle();
  httpUpdate.rebootOnUpdate(false);
  if (httpUpdate.update(tls, f.fw_url.c_str()) != HTTP_UPDATE_OK) {
    Serial.printf("ota: failed, %s\n", httpUpdate.getLastErrorString().c_str());
    prefs.end();
    return;  // a broken download doesn't count as a try
  }
  prefs.putInt("tried", f.fw_version);
  prefs.putInt("tries", f.fw_version == tried ? tries + 1 : 1);
  prefs.end();
  ESP.restart();
}
