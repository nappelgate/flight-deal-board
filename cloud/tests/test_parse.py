import copy
import json
from datetime import date, datetime, timezone
from pathlib import Path

import pytest

from fdb.deals import parse_flights

FIX = Path(__file__).parent / "fixtures"
NOW = datetime(2026, 12, 18, 9, 58, 12, tzinfo=timezone.utc)


def load(name):
    return json.loads((FIX / name).read_text(encoding="utf-8"))


def parse(raw, **kw):
    args = dict(dest_iata="HND", kind="favorite", outbound=date(2027, 5, 6),
                return_=date(2027, 5, 13), fetched_at=NOW)
    args.update(kw)
    return parse_flights(raw, **args)


def test_parse_low_fare_returns_deal():
    d = parse(load("flights_low.json"))
    assert d.price_total == 1690  # spike: insight prices are already totals for 2
    assert (d.typical_low, d.typical_high) == (2050, 3000)
    assert d.below_typical_abs == 2050 - 1690
    assert d.below_typical_pct == round(100 * 360 / 2050)
    assert d.booking_url.startswith("https://www.google.com/travel/flights")
    assert d.adults == 2 and d.currency == "USD"


def test_parse_takes_airline_and_stops_from_cheapest_flight():
    d = parse(load("flights_low.json"))
    assert d.airlines == ("Philippine Airlines",)
    assert d.stops == 1


def test_parse_reads_city_from_response_when_not_given():
    assert parse(load("flights_low.json")).dest_city == "Tokyo"


def test_parse_explicit_city_wins():
    assert parse(load("flights_low.json"), dest_city="Tokyo Haneda").dest_city == "Tokyo Haneda"


def test_parse_typical_favorite_is_kept_as_not_below():
    d = parse(load("flights_typical.json"))
    assert d.price_total > 0 and d.typical_low > 0
    assert d.below_typical_pct == d.below_typical_abs == 0


def test_parse_typical_surprise_returns_none():
    assert parse(load("flights_typical.json"), kind="surprise") is None


def test_parse_favorite_without_insights_uses_cheapest_flight():
    raw = copy.deepcopy(load("flights_low.json"))
    raw.pop("price_insights")
    d = parse(raw)
    assert d.price_total == min(f["price"] for f in raw["best_flights"] + raw["other_flights"] if "price" in f)
    assert (d.typical_low, d.typical_high, d.below_typical_pct) == (0, 0, 0)


def test_parse_missing_insights_surprise_returns_none():
    assert parse(load("flights_no_insights.json"), kind="surprise") is None


def test_parse_low_without_flight_lists_returns_none():
    raw = copy.deepcopy(load("flights_low.json"))
    raw.pop("best_flights"); raw.pop("other_flights")
    assert parse(raw) is None


def test_parse_low_without_booking_url_returns_none():
    raw = copy.deepcopy(load("flights_low.json"))
    raw["search_metadata"].pop("google_flights_url")
    assert parse(raw) is None
