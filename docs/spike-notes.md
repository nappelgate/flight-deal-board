# SerpApi spike notes (cloud Task 0)

Run 2026-12-18. 8 of the 12 allowed searches were used. Raw responses are in `cloud/spike/out/` (git-ignored).
Home `SNA,LAX`. Favorites tested: OGG, HND.

## Answers

| Question | Finding |
|---|---|
| Multiple home airports? | `departure_id=SNA,LAX` works on both `google_flights` and `google_travel_explore` (no `arrival_id`). |
| Flights: totals or per person? | **Totals for the party.** OGG, 2 adults: `lowest_price` 773, which is also the cheapest flight's `price`. Typical range `[530, 1200]`. No multiplying by `adults`. |
| Booking link | `search_metadata.google_flights_url`. It encodes the dates, both home airports, 2 adults and USD. Flights have only `departure_token`, no direct link. |
| Airline / stops | `best_flights[]` / `other_flights[]` → `flights[].airline`; stops = `len(layovers)` (the key is missing when nonstop). |
| City name | `airports[0].arrival[0].city`. |
| Explore, no destination | Returns ~85 destinations with `destination_airport.code`, `flight_price` (total for 2), `start_date`, `end_date`, `number_of_stops`, `airline`. Many have no price. With no filter it is North-America-only (cheapest is always SFO/LAS). |
| Explore look-ahead | **Default: about the next 3 months.** With `month=N` it covers that month, but only **"within the next 6 months"** (HTTP 400 otherwise). `travel_duration=2` = about one week. |
| Explore regions | `arrival_area_id=/m/02j9z` (Europe) returned MXP, STN, FCO, CPH, KEF, LIS… So surprises can be international. |
| Explore with a favorite `arrival_id` | HTTP 200 with `error: "Empty results…"`. **Not usable for favorites.** |
| Empty results | HTTP 200 with an `error` key that starts `Empty results`. Treat it as "no candidates", not a failure. |
| `price_level` seen | Only `typical` (OGG Mar 4, HND May 6). A `low` response wasn't seen live; the `low` fixture is a real response with `price_level` and the price edited (see the ledger ruling). |

## Date strategy: neither A nor B as written — a hybrid

- **Favorites: month rotation (B), via `google_flights`.** Explore can't target a favorite. Each favorite check = 1 Flights call for the dates below. Months rotate so every favorite sees all 12 months over about 24 days.
  - target month = today's month + offset, offset 1..window_months
  - offset = `1 + (today.toordinal() // days_per_cycle + 5 * favorite_index) % window_months`
  - outbound = first **Tuesday** on or after the 10th of that month; return = outbound + `trip_days`
- **Surprises: Explore-led (A), within 6 months.** 1 Explore call per day: `departure_id=home`, `month` = rotates through the next 6 months, `travel_duration=2`, `arrival_area_id` rotates through regions (none = North America, Europe, Asia, Caribbean, Central America, South America, Oceania). Choose `surprise_count` destinations among the 6 cheapest priced results (not favorites, de-duplicated by airport code), picked with a date-seeded random choice so it isn't SFO every day. Then 1 Flights call each, on Explore's dates, for `price_insights`.

## Daily budget

| | calls/day |
|---|---|
| Favorites (`FAVORITES_PER_DAY = 3`) | 3 |
| Explore | 1 |
| Surprise Flights checks | 2 |
| **Total** | **6** (≤ `DAILY_LIMIT = 7`) |

All 6 favorites are checked every 2 days, plus 2 surprises every day. That meets "≥ 4 favorites + 2 surprises every 2 days".
6 × 31 = 186/month, which leaves 34 of the 220 cap for manual reruns and tests.

## Caveats

- The `low` label depends on the exact date. One date per favorite per check means some weeks may show few deals. The merge keeps a deal for up to 7 days unless it's rechecked.
- Region IDs other than Europe (`/m/02j9z`) are standard Freebase IDs and were not live-tested. An empty region just means no surprises that day.
