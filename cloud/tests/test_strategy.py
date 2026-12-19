import json
from datetime import date, timedelta
from pathlib import Path

from fdb.strategy import REGIONS, explore_params, favorite_candidates, favorite_dates, pick_surprises

FIX = Path(__file__).parent / "fixtures"
TODAY = date(2026, 12, 18)
FAVS = ["OGG", "OKA", "PDX", "HND", "ICN", "SJO"]


def load(name):
    return json.loads((FIX / name).read_text(encoding="utf-8"))


def months_ahead(today, d):
    return (d.year - today.year) * 12 + d.month - today.month


def test_favorite_dates_tuesday_on_or_after_10th_and_trip_length():
    out, ret = favorite_dates(0, TODAY, window_months=12, trip_days=7, days_per_cycle=2)
    assert out.weekday() == 1 and 10 <= out.day <= 16
    assert ret - out == timedelta(days=7)
    assert 1 <= months_ahead(TODAY, out) <= 12


def test_favorite_dates_visit_every_month_of_window():
    # each visit is 2 days later, so the month offset shifts; all 12 offsets must appear
    offsets = {months_ahead(TODAY + timedelta(days=2 * k), favorite_dates(3, TODAY + timedelta(days=2 * k), 12, 7, 2)[0])
               for k in range(12)}
    # month 12 is always past the 330-day airline schedule limit, so it folds into 10/11
    assert set(range(1, 11)) <= offsets <= set(range(1, 12))


def test_favorite_dates_respect_short_window():
    for k in range(10):
        day = TODAY + timedelta(days=k)
        assert 1 <= months_ahead(day, favorite_dates(k % 6, day, 3, 7, 2)[0]) <= 3


def test_favorites_spread_across_months_same_day():
    offsets = {months_ahead(TODAY, favorite_dates(i, TODAY, 12, 7, 2)[0]) for i in range(6)}
    assert len(offsets) == 6


def test_favorite_candidates_kind_and_dates():
    c = favorite_candidates(["PDX", "HND"], FAVS, TODAY, window_months=12, trip_days=7, per_day=3)
    assert [x.dest_iata for x in c] == ["PDX", "HND"]
    assert all(x.kind == "favorite" and x.dest_city is None for x in c)


def test_explore_params_month_within_next_five_never_current():
    for k in range(40):
        day = TODAY + timedelta(days=k)
        month, area = explore_params(day)
        ahead = (month - day.month) % 12
        assert 1 <= ahead <= 5
        assert area in REGIONS


def test_explore_params_rotate_regions():
    assert {explore_params(TODAY + timedelta(days=k))[1] for k in range(len(REGIONS))} == set(REGIONS)


def test_pick_surprises_two_surprises_not_favorites():
    c = pick_surprises(load("explore_na.json"), 2, exclude=set(FAVS), today=TODAY)
    assert [x.kind for x in c] == ["surprise", "surprise"]
    assert not {x.dest_iata for x in c} & set(FAVS)
    assert len({x.dest_iata for x in c}) == 2


def test_pick_surprises_from_cheapest_six_with_explore_dates():
    raw = load("explore_na.json")
    priced = sorted((d for d in raw["destinations"] if d.get("flight_price") and d.get("destination_airport")
                     and d["destination_airport"].get("code") not in FAVS), key=lambda d: d["flight_price"])
    cheap = {d["destination_airport"]["code"]: d for d in priced[:6]}
    for x in pick_surprises(raw, 2, exclude=set(FAVS), today=TODAY):
        src = cheap[x.dest_iata]
        assert (x.outbound.isoformat(), x.return_.isoformat()) == (src["start_date"], src["end_date"])
        assert x.dest_city == src["name"]


def test_pick_surprises_deterministic_per_day_but_varies():
    raw = load("explore_na.json")
    assert pick_surprises(raw, 2, set(), TODAY) == pick_surprises(raw, 2, set(), TODAY)
    seen = {x.dest_iata for k in range(10) for x in pick_surprises(raw, 2, set(), TODAY + timedelta(days=k))}
    assert len(seen) > 2


def test_pick_surprises_skips_past_dates_and_handles_empty():
    assert pick_surprises({"destinations": []}, 2, set(), TODAY) == []
    assert pick_surprises(load("explore_na.json"), 2, set(), date(2027, 6, 1)) == []


def test_favorite_trips_stay_within_airline_schedules():
    # seen live: a trip 340 days out returned no results; airlines sell about 330 days ahead
    for k in range(60):
        day = TODAY + timedelta(days=k)
        for i in range(6):
            out, ret = favorite_dates(i, day, 12, 7, 2)
            assert out > day and (ret - day).days <= 330
