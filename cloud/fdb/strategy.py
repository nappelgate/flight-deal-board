"""Which routes and dates to check today. See docs/spike-notes.md ("hybrid" strategy)."""
from __future__ import annotations

import random
from dataclasses import dataclass
from datetime import date, timedelta
from math import ceil

from fdb.planner import favorites_for_today

# Explore arrival_area_id values. None = no filter (Explore then shows North America).
# Europe was live-tested in the spike; the others are standard Freebase IDs.
REGIONS: list[str | None] = [
    None,            # North America
    "/m/02j9z",      # Europe
    "/m/0j0k",       # Asia
    "/m/0261m",      # Caribbean
    "/m/01tzh",      # Central America
    "/m/06n3y",      # South America
    "/m/05nrg",      # Oceania
]
EXPLORE_MONTHS_AHEAD = 5   # SerpApi: month must be within the next 6 months (incl. this one)
MAX_DAYS_AHEAD = 330       # airlines sell about 11 months out; seen live: 340 days -> no results
FILL_MONTHS = (2, 5, 8)     # months ahead that a fill run checks
SURPRISE_POOL = 6          # choose surprises among this many cheapest Explore results


@dataclass(frozen=True)
class Candidate:
    dest_iata: str
    dest_city: str | None  # None: read it from the Flights response
    kind: str              # "favorite" | "surprise"
    outbound: date
    return_: date


def _add_months(d: date, n: int) -> date:
    y, m = divmod(d.month - 1 + n, 12)
    return date(d.year + y, m + 1, 1)


def favorite_dates(index: int, today: date, window_months: int, trip_days: int,
                   days_per_cycle: int, offset: int | None = None) -> tuple[date, date]:
    """Month rotation: each favorite visits every month of the window over successive checks."""
    offset = offset or 1 + (today.toordinal() // max(1, days_per_cycle) + 5 * index) % window_months
    while True:
        tenth = _add_months(today, offset).replace(day=10)
        outbound = tenth + timedelta(days=(1 - tenth.weekday()) % 7)  # first Tuesday on/after the 10th
        ret = outbound + timedelta(days=trip_days)
        if offset == 1 or (ret - today).days <= MAX_DAYS_AHEAD:
            return outbound, ret
        offset -= 1  # past airline schedules: use the latest month that's on sale


def favorite_candidates(favorites_today: list[str], all_favorites: list[str], today: date, *,
                        window_months: int, trip_days: int, per_day: int) -> list[Candidate]:
    cycle = ceil(len(all_favorites) / per_day) if all_favorites and per_day else 1
    out = []
    for iata in favorites_today:
        o, r = favorite_dates(all_favorites.index(iata), today, window_months, trip_days, cycle)
        out.append(Candidate(iata, None, "favorite", o, r))
    return out


def todays_favorites(all_favorites: list[str], today: date, *, window_months: int, trip_days: int,
                     per_day: int) -> list[Candidate]:
    return favorite_candidates(favorites_for_today(all_favorites, today, per_day), all_favorites,
                               today, window_months=window_months, trip_days=trip_days,
                               per_day=per_day)


def fill_candidates(all_favorites: list[str], today: date, *, window_months: int,
                    trip_days: int) -> list[Candidate]:
    """Every favorite in up to three months spread over the window, one month at a time so a run
    that stops early still covers every place."""
    out = []
    for offset in [m for m in FILL_MONTHS if m <= window_months] or [1]:
        o, r = favorite_dates(0, today, window_months, trip_days, 1, offset=offset)
        out += [Candidate(iata, None, "favorite", o, r) for iata in all_favorites]
    return out


def explore_params(today: date) -> tuple[int, str | None]:
    """(month 1..12, region) for today's Explore call; both rotate daily."""
    n = today.toordinal()
    month = _add_months(today, 1 + n % EXPLORE_MONTHS_AHEAD).month
    return month, REGIONS[n % len(REGIONS)]


def pick_surprises(explore_raw: dict, count: int, exclude: set[str], today: date) -> list[Candidate]:
    best: dict[str, tuple[int, dict]] = {}
    for d in explore_raw.get("destinations") or []:
        code = (d.get("destination_airport") or {}).get("code")
        price = d.get("flight_price")
        if not code or code in exclude or not isinstance(price, int):
            continue
        try:
            out, ret = date.fromisoformat(d["start_date"]), date.fromisoformat(d["end_date"])
        except (KeyError, TypeError, ValueError):
            continue
        if out <= today or ret <= out:
            continue
        if code not in best or price < best[code][0]:
            best[code] = (price, {**d, "_out": out, "_ret": ret})
    pool = [v[1] for v in sorted(best.values(), key=lambda v: v[0])][:SURPRISE_POOL]
    chosen = random.Random(today.toordinal()).sample(pool, min(count, len(pool)))
    return [Candidate(d["destination_airport"]["code"], d.get("name"), "surprise", d["_out"], d["_ret"])
            for d in chosen]
