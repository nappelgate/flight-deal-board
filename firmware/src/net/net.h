#pragma once
#include "deal.h"

struct NetState {
  bool online = false;      // joined to Wi-Fi
  bool portal = false;      // the setup network is open
  bool fetch_ok = false;    // the last fetch worked
  bool have_feed = false;   // a real feed, fetched or cached
  uint32_t feed_rev = 0;    // goes up each time a new feed arrives
};

// Runs Wi-Fi, setup, the clock and fetching in their own task, so the screen never stalls.
void net_begin();
NetState net_state();
fdb::Feed net_feed();
