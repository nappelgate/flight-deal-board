"""SerpApi spike (Task 0). Spends at most MAX_CALLS searches and saves raw JSON.

Usage:
    python cloud/spike/probe.py HOME FAVORITE [--calls explore,explore_dest,flights]

Reads SERPAPI_KEY from the environment or from flight-deal-board/.env.
Responses go to cloud/spike/out/<name>.json (git-ignored).
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from datetime import date, timedelta
from pathlib import Path

import requests

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent / "out"
ENDPOINT = "https://serpapi.com/search.json"
MAX_CALLS = 12
LEDGER = OUT / "_calls.txt"


def api_key() -> str:
    key = os.environ.get("SERPAPI_KEY", "").strip()
    env = ROOT / ".env"
    if not key and env.exists():
        for line in env.read_text(encoding="utf-8").splitlines():
            if line.startswith("SERPAPI_KEY="):
                key = line.split("=", 1)[1].strip()
    if not key:
        sys.exit("SERPAPI_KEY is empty: paste it into flight-deal-board/.env")
    return key


def calls_so_far() -> int:
    return len(LEDGER.read_text().splitlines()) if LEDGER.exists() else 0


def call(name: str, params: dict) -> dict:
    if calls_so_far() >= MAX_CALLS:
        sys.exit(f"Spike budget of {MAX_CALLS} searches used up.")
    OUT.mkdir(exist_ok=True)
    r = requests.get(ENDPOINT, params={**params, "api_key": api_key()}, timeout=60)
    with LEDGER.open("a") as f:
        f.write(f"{name} {r.status_code}\n")
    data = r.json()
    (OUT / f"{name}.json").write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"{name}: HTTP {r.status_code}, top-level keys: {sorted(data)[:12]}")
    if "error" in data:
        print(f"  error: {data['error']}")
    return data


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("home")
    ap.add_argument("favorite")
    ap.add_argument("--calls", default="explore,explore_dest,flights")
    ap.add_argument("--outbound", help="YYYY-MM-DD for the flights call")
    ap.add_argument("--return", dest="ret", help="YYYY-MM-DD for the flights call")
    a = ap.parse_args()
    which = a.calls.split(",")
    common = {"hl": "en", "gl": "us", "currency": "USD"}

    if "explore" in which:
        call("explore", {**common, "engine": "google_travel_explore", "departure_id": a.home,
                         "adults": 2, "travel_class": 1})
    if "explore_dest" in which:
        call("explore_dest", {**common, "engine": "google_travel_explore", "departure_id": a.home,
                              "arrival_id": a.favorite, "adults": 2, "travel_class": 1})
    if "flights" in which:
        out = a.outbound or (date.today() + timedelta(days=60)).isoformat()
        ret = a.ret or (date.fromisoformat(out) + timedelta(days=7)).isoformat()
        call("flights", {**common, "engine": "google_flights", "departure_id": a.home,
                         "arrival_id": a.favorite, "outbound_date": out, "return_date": ret,
                         "type": 1, "travel_class": 1, "adults": 2})
    print(f"Searches used by the spike so far: {calls_so_far()}/{MAX_CALLS}")


if __name__ == "__main__":
    main()
