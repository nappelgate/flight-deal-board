#pragma once
#include "deal.h"

// Made-up fares for testing the screen before the real feed is live.
inline fdb::Feed sample_feed() {
  auto deal = [](const char* kind, const char* city, int price, int pct, const char* out, const char* ret,
                 const char* airline, int stops, const char* url) {
    fdb::Deal d;
    d.kind = kind; d.dest_city = city; d.price_total = price; d.adults = 2; d.below_pct = pct;
    d.outbound = out; d.ret = ret; d.airlines = {airline}; d.stops = stops; d.booking_url = url;
    return d;
  };
  fdb::Feed f;
  f.deals = {
      deal("favorite", "Lisbon", 824, 36, "2027-03-04", "2027-03-11", "TAP Air Portugal", 0,
           "https://www.google.com/travel/flights?q=Flights%20to%20LIS%20from%20ORD%20on%202027-03-04%20through%202027-03-11"),
      // Same length as a real booking link (204 characters), to test the QR code at its densest
      deal("surprise", "Reykjav\xC3\xADk", 578, 38, "2027-04-02", "2027-04-09", "Icelandair", 0,
           "https://www.google.com/travel/flights?q=Flights%20to%20KEF%20from%20ORD%20on%202027-04-02%20through%202027-04-09"
           "&curr=USD&hl=en&gl=us&sample=0123456789012345678901234567890123456789012345678901234567890123"),
      deal("surprise", "New York", 1198, 22, "2027-05-14", "2027-05-21", "WestJet", 2,
           "https://www.google.com/travel/flights?q=Flights%20to%20JFK%20from%20ORD%20on%202027-05-14%20through%202027-05-21"),
  };
  return f;
}
