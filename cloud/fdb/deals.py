"""A below-typical fare, and its JSON form in deals.json (schema 1)."""
from __future__ import annotations

from dataclasses import dataclass
from datetime import date, datetime, timezone
from typing import Literal

Kind = Literal["favorite", "surprise"]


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
        "dest_city": d.dest_city,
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

