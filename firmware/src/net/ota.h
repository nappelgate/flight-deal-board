#pragma once
#include "deal.h"

// Installs the feed's firmware if it is newer, then restarts. Returns if there is nothing to do or it failed.
void ota_check(const fdb::Feed& f);

// Call after a good fetch: keeps the running firmware. Until then a restart goes back to the previous one.
void ota_mark_good();

// Call regularly: new firmware that can't fetch within OTA_PROVE_MS gives up and goes back.
void ota_watch();
