import json
from datetime import date
from pathlib import Path
from urllib.parse import parse_qs, urlparse

import pytest
import requests
import responses

from fdb.budget import Budget, BudgetExceeded
from fdb.serpapi import ENDPOINT, SerpApi, SerpApiError

FIX = Path(__file__).parent / "fixtures"


def load(name):
    return json.loads((FIX / name).read_text(encoding="utf-8"))


def query(i=0):
    return {k: v[0] for k, v in parse_qs(urlparse(responses.calls[i].request.url).query).items()}


@responses.activate
def test_flights_sends_two_adults_round_trip_economy():
    responses.get(ENDPOINT, json=load("flights_low.json"))
    SerpApi("k", Budget("2026-12", 0)).flights("SNA,LAX", "HND", date(2027, 5, 6), date(2027, 5, 13), adults=2)
    q = query()
    assert (q["engine"], q["adults"], q["type"], q["travel_class"]) == ("google_flights", "2", "1", "1")
    assert (q["departure_id"], q["arrival_id"]) == ("SNA,LAX", "HND")
    assert (q["outbound_date"], q["return_date"]) == ("2027-05-06", "2027-05-13")
    assert (q["currency"], q["hl"], q["api_key"]) == ("USD", "en", "k")


@responses.activate
def test_explore_sends_month_area_and_week_trip():
    responses.get(ENDPOINT, json=load("explore_europe.json"))
    SerpApi("k", Budget("2026-12", 0)).explore("SNA,LAX", month=4, area="/m/02j9z", trip_days=7, adults=2)
    q = query()
    assert (q["engine"], q["month"], q["arrival_area_id"], q["travel_duration"]) == (
        "google_travel_explore", "4", "/m/02j9z", "2")
    assert "arrival_id" not in q


@responses.activate
def test_explore_omits_area_for_north_america():
    responses.get(ENDPOINT, json=load("explore_na.json"))
    SerpApi("k", Budget("2026-12", 0)).explore("SNA,LAX", month=4, area=None, trip_days=7, adults=2)
    assert "arrival_area_id" not in query()


@responses.activate
def test_call_counts_against_budget_before_request():
    responses.get(ENDPOINT, status=500)
    b = Budget("2026-12", 0)
    api = SerpApi("k", b)
    with pytest.raises(SerpApiError):
        api.flights("SNA", "HND", date(2027, 5, 6), date(2027, 5, 13), adults=2)
    assert b.used == 1 and api.calls == 1  # a failed call still costs a search


@responses.activate
def test_timeout_raises_serpapi_error():
    responses.get(ENDPOINT, body=requests.Timeout("slow"))
    with pytest.raises(SerpApiError):
        SerpApi("k", Budget("2026-12", 0)).flights("SNA", "HND", date(2027, 5, 6), date(2027, 5, 13), adults=2)


@responses.activate
def test_no_call_when_budget_exhausted():
    with pytest.raises(BudgetExceeded):
        SerpApi("k", Budget("2026-12", 220)).explore("SNA", month=4, area=None, trip_days=7, adults=2)
    assert len(responses.calls) == 0


@responses.activate
def test_empty_results_is_not_an_error():
    responses.get(ENDPOINT, json={"error": 'Empty results for departure_id: "SNA"', "search_information": {}})
    raw = SerpApi("k", Budget("2026-12", 0)).explore("SNA", month=4, area="/m/05nrg", trip_days=7, adults=2)
    assert raw.get("destinations", []) == []


@responses.activate
def test_other_api_error_in_200_raises():
    responses.get(ENDPOINT, json={"error": "Invalid API key."})
    with pytest.raises(SerpApiError):
        SerpApi("k", Budget("2026-12", 0)).flights("SNA", "HND", date(2027, 5, 6), date(2027, 5, 13), adults=2)


@responses.activate
def test_no_flights_found_is_not_an_error():
    # seen live: PDX 340 days ahead, past airline schedules
    responses.get(ENDPOINT, json={"error": "Google Flights hasn't returned any results for this query."})
    raw = SerpApi("k", Budget("2026-12", 0)).flights("SNA,LAX", "PDX", date(2027, 11, 16), date(2027, 11, 23), adults=2)
    assert raw.get("best_flights", []) == []
