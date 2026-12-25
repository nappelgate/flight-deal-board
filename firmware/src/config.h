#pragma once
#include <cstdint>

constexpr int FW_VERSION = 1;
constexpr const char* FEED_URL = "https://nappelgate.github.io/flight-deal-board/fdb-874del/deals.json";
constexpr const char* SETUP_SSID = "FlightBoard-Setup";

// Shows made-up fares, marked SAMPLE, until the first real feed arrives. Set to false before handover.
constexpr bool SHOW_SAMPLES = true;

constexpr uint32_t FETCH_EVERY_MS = 60UL * 60 * 1000;
constexpr uint32_t FETCH_RETRY_MS = 5UL * 60 * 1000;    // after a failed fetch
constexpr uint32_t PORTAL_AFTER_MS = 5UL * 60 * 1000;   // offline this long with a saved network: open setup
constexpr uint32_t PORTAL_OPEN_MS = 10UL * 60 * 1000;   // then close it and try the saved network again
