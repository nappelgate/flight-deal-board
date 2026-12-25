"""A fare to show, and its JSON form in deals.json (schema 1)."""
from __future__ import annotations

from dataclasses import dataclass
from datetime import date, datetime, timezone
from typing import Literal

Kind = Literal["favorite", "surprise"]

# Shown instead of Google's city name where that would be confusing
DISPLAY_NAMES = {"SJO": "Costa Rica", "OGG": "Maui"}


@dataclass(frozen=True)
class Deal:
    kind: Kind
    dest_iata: str
    dest_city: str
    price_total: int  # total for `adults` travellers
    currency: str
    adults: int
    typical_low: int
    typical_high: int
    below_typical_abs: int
    below_typical_pct: int
    outbound: date
    return_: date
    airlines: tuple[str, ...]
    stops: int
    booking_url: str
    fetched_at: datetime  # UTC


def _iso_utc(t: datetime) -> str:
    return t.astimezone(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def _parse_utc(s: str) -> datetime:
    return datetime.strptime(s, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=timezone.utc)


def deal_to_json(d: Deal) -> dict:
    return {
        "kind": d.kind,
        "dest_iata": d.dest_iata,
        "dest_city": DISPLAY_NAMES.get(d.dest_iata, d.dest_city),
        "price_total": d.price_total,
        "currency": d.currency,
        "adults": d.adults,
        "typical_low": d.typical_low,
        "typical_high": d.typical_high,
        "below_typical_abs": d.below_typical_abs,
        "below_typical_pct": d.below_typical_pct,
        "outbound": d.outbound.isoformat(),
        "return": d.return_.isoformat(),
        "airlines": list(d.airlines),
        "stops": d.stops,
        "booking_url": d.booking_url,
        "fetched_at": _iso_utc(d.fetched_at),
    }


def deal_from_json(o: dict) -> Deal:
    return Deal(
        kind=o["kind"],
        dest_iata=o["dest_iata"],
        dest_city=o["dest_city"],
        price_total=int(o["price_total"]),
        currency=o["currency"],
        adults=int(o["adults"]),
        typical_low=int(o["typical_low"]),
        typical_high=int(o["typical_high"]),
        below_typical_abs=int(o["below_typical_abs"]),
        below_typical_pct=int(o["below_typical_pct"]),
        outbound=date.fromisoformat(o["outbound"]),
        return_=date.fromisoformat(o["return"]),
        airlines=tuple(o["airlines"]),
        stops=int(o["stops"]),
        booking_url=o["booking_url"],
        fetched_at=_parse_utc(o["fetched_at"]),
    )



def _cheapest_flight(raw: dict) -> dict | None:
    flights = raw.get("best_flights", []) + raw.get("other_flights", [])
    priced = [f for f in flights if isinstance(f.get("price"), int)]
    return min(priced, key=lambda f: f["price"]) if priced else None


def _arrival_city(raw: dict) -> str | None:
    try:
        return raw["airports"][0]["arrival"][0]["city"]
    except (KeyError, IndexError, TypeError):
        return None


def parse_flights(raw: dict, *, dest_iata: str, kind: Kind, outbound: date, return_: date,
                  fetched_at: datetime, dest_city: str | None = None, adults: int = 2) -> Deal | None:
    """Turn a SerpApi google_flights response into a Deal, or None if there's nothing to show.

    Favorites are kept at any price, with below_typical_pct = 0 unless they're below typical, and
    typical_low = typical_high = 0 when Google gives no range. Surprises must be rated "low".

    Spike finding: lowest_price and typical_price_range are already totals for the party.
    """
    ins = raw.get("price_insights") or {}
    rng = ins.get("typical_price_range") or []
    url = (raw.get("search_metadata") or {}).get("google_flights_url")
    flight = _cheapest_flight(raw)
    if not url or flight is None:
        return None
    if kind == "surprise" and (ins.get("price_level") != "low" or len(rng) != 2):
        return None
    price = int(ins.get("lowest_price", flight["price"]))
    low, high = (int(rng[0]), int(rng[1])) if len(rng) == 2 else (0, 0)
    below = max(0, low - price)
    airlines = tuple(dict.fromkeys(s["airline"] for s in flight.get("flights", []) if s.get("airline")))
    return Deal(
        kind=kind, dest_iata=dest_iata,
        dest_city=dest_city or _arrival_city(raw) or dest_iata,
        price_total=price, currency="USD", adults=adults,
        typical_low=low, typical_high=high,
        below_typical_abs=below, below_typical_pct=round(100 * below / low) if low else 0,
        outbound=outbound, return_=return_,
        airlines=airlines, stops=len(flight.get("layovers") or []),
        booking_url=url, fetched_at=fetched_at,
    )
