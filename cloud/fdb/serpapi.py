"""Thin SerpApi client. Every call is charged to the Budget before it is sent."""
from __future__ import annotations

from datetime import date

import requests

from fdb.budget import Budget

ENDPOINT = "https://serpapi.com/search.json"
TIMEOUT_S = 30
# HTTP-200 "errors" that just mean nothing was found (seen in the spike and the first live run).
_NO_RESULTS = ("Empty results", "hasn't returned any results")
_COMMON = {"hl": "en", "gl": "us", "currency": "USD", "travel_class": 1}


class SerpApiError(RuntimeError):
    """HTTP error, timeout, or an API error other than "no results"."""


def _travel_duration(trip_days: int) -> int:
    """Explore's travel_duration: 1 = weekend, 2 = one week, 3 = two weeks."""
    return 1 if trip_days <= 3 else 2 if trip_days <= 10 else 3


class SerpApi:
    def __init__(self, api_key: str, budget: Budget, session: requests.Session | None = None):
        self.api_key = api_key
        self.budget = budget
        self.session = session or requests.Session()
        self.calls = 0  # searches spent by this client (i.e. today)

    def _get(self, params: dict) -> dict:
        self.budget.spend()  # raises BudgetExceeded before any request
        self.calls += 1
        try:
            r = self.session.get(ENDPOINT, params={**_COMMON, **params, "api_key": self.api_key},
                                 timeout=TIMEOUT_S)
        except requests.RequestException as e:
            raise SerpApiError(f"{params.get('engine')}: {type(e).__name__}") from None
        if r.status_code != 200:
            raise SerpApiError(f"{params.get('engine')}: HTTP {r.status_code}")
        try:
            data = r.json()
        except ValueError:
            raise SerpApiError(f"{params.get('engine')}: response is not JSON") from None
        err = data.get("error")
        if err and not any(m in str(err) for m in _NO_RESULTS):
            raise SerpApiError(f"{params.get('engine')}: {err}")
        return data

    def explore(self, home: str, *, month: int, area: str | None, trip_days: int, adults: int) -> dict:
        params = {"engine": "google_travel_explore", "departure_id": home, "month": month,
                  "travel_duration": _travel_duration(trip_days), "adults": adults}
        if area:
            params["arrival_area_id"] = area
        return self._get(params)

    def flights(self, home: str, dest: str, outbound: date, return_: date, *, adults: int) -> dict:
        return self._get({"engine": "google_flights", "type": 1, "departure_id": home,
                          "arrival_id": dest, "outbound_date": outbound.isoformat(),
                          "return_date": return_.isoformat(), "adults": adults})
