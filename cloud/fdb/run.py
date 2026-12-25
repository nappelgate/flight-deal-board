"""Daily run: merge fresh deals with the previous ones and build deals.json."""
from __future__ import annotations

import argparse
import json
import os
import sys
from datetime import date, datetime, timedelta, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

from .budget import Budget, BudgetExceeded
from .config import Config, load_config
from .deals import Deal, deal_from_json, deal_to_json, parse_flights
from .planner import FAVORITES_PER_DAY
from .serpapi import SerpApi, SerpApiError
from .strategy import Candidate, explore_params, fill_candidates, pick_surprises, todays_favorites

MAX_DEALS = 12  # up to 9 favorites, plus surprises
MAX_UNCHECKED_AGE = timedelta(days=7)


def _rank(d: Deal) -> tuple[int, int]:
    """Smaller is better: furthest below typical, then cheapest."""
    return -d.below_typical_pct, d.price_total


def merge_deals(previous: list[Deal], fresh: list[Deal], checked: set[str], today: date) -> list[Deal]:
    """One fare per destination: the best of what's known, where a new price replaces the old one
    for the same dates. A destination checked today with nothing to show is dropped. Previous
    fares last until they depart or are more than 7 days old."""
    by_dest: dict[str, Deal] = {}
    fresh_dests = {d.dest_iata for d in fresh}
    rechecked = {(d.dest_iata, d.outbound, d.return_) for d in fresh}
    for d in previous:
        if d.dest_iata in checked and d.dest_iata not in fresh_dests:
            continue
        if (d.dest_iata, d.outbound, d.return_) in rechecked:
            continue
        if d.outbound < today or today - d.fetched_at.date() > MAX_UNCHECKED_AGE:
            continue
        by_dest[d.dest_iata] = d
    for d in fresh:
        old = by_dest.get(d.dest_iata)
        if d.outbound >= today and (old is None or _rank(d) <= _rank(old)):
            by_dest[d.dest_iata] = d
    ordered = sorted(by_dest.values(), key=lambda d: (d.below_typical_pct == 0, d.kind != "favorite", *_rank(d)))
    return ordered[:MAX_DEALS]


def build_payload(cfg: Config, deals: list[Deal], budget: Budget, firmware: dict | None,
                  now: datetime) -> dict:
    return {
        "schema": 1,
        "generated_at": now.astimezone(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "home": cfg.home,
        "tz": cfg.tz,
        "quiet_start": cfg.quiet_start,
        "quiet_end": cfg.quiet_end,
        "budget_used_this_month": budget.used,
        "firmware": firmware,
        "deals": [deal_to_json(d) for d in deals],
    }


def _read_json(path: Path) -> dict | None:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return None


def _write_json(path: Path, obj: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(obj, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def collect(cfg: Config, api, budget: Budget, today: date, now: datetime, fill: bool = False) -> tuple[list[Deal], set[str], str | None]:
    """Run today's searches. Returns (fresh fares, destinations checked, error or None).
    `fill` checks every favorite in several months instead, limited only by the monthly cap.

    Stops at the first SerpApiError so partial results are kept, and stops quietly at the
    daily limit or the monthly cap.
    """
    fresh: list[Deal] = []
    checked: set[str] = set()

    def room() -> bool:
        return budget.remaining_today(api.calls) > 0

    def check(c: Candidate) -> None:
        raw = api.flights(cfg.home, c.dest_iata, c.outbound, c.return_, adults=cfg.adults)
        checked.add(c.dest_iata)
        d = parse_flights(raw, dest_iata=c.dest_iata, dest_city=c.dest_city, kind=c.kind,
                          outbound=c.outbound, return_=c.return_, fetched_at=now, adults=cfg.adults)
        if d:
            fresh.append(d)

    try:
        if fill:
            for c in fill_candidates(cfg.favorites, today, window_months=cfg.window_months,
                                     trip_days=cfg.trip_days):
                check(c)
            return fresh, checked, None
        for c in todays_favorites(cfg.favorites, today, window_months=cfg.window_months,
                                  trip_days=cfg.trip_days, per_day=FAVORITES_PER_DAY):
            if not room():
                return fresh, checked, None
            check(c)
        if cfg.surprise_count > 0 and room():
            month, area = explore_params(today)
            raw = api.explore(cfg.home, month=month, area=area, trip_days=cfg.trip_days, adults=cfg.adults)
            exclude = set(cfg.favorites) | set(cfg.home.split(","))
            for c in pick_surprises(raw, cfg.surprise_count, exclude, today):
                if not room():
                    break
                check(c)
    except BudgetExceeded:
        pass
    except SerpApiError as e:
        return fresh, checked, str(e)
    return fresh, checked, None


def main(argv: list[str] | None = None, *, make_api=SerpApi, now: datetime | None = None) -> int:
    ap = argparse.ArgumentParser(prog="fdb.run")
    ap.add_argument("--site-dir", required=True, help="published folder holding deals.json and state/")
    ap.add_argument("--fill", action="store_true", help="check every favorite now, in several months")
    args = ap.parse_args(argv)
    site = Path(args.site_dir)

    key = os.environ.get("SERPAPI_KEY", "").strip()
    try:
        cfg = load_config(os.environ.get("FDB_CONFIG", ""))
        ZoneInfo(cfg.tz)
    except Exception as e:  # bad TOML, bad values, unknown tz
        print(f"config error: {e}", file=sys.stderr)
        return 2
    if not key:
        print("SERPAPI_KEY is not set", file=sys.stderr)
        return 2

    now = now or datetime.now(timezone.utc)
    today = now.astimezone(ZoneInfo(cfg.tz)).date()
    budget = Budget.load(_read_json(site / "state" / "budget.json"), today)
    prev_doc = _read_json(site / "deals.json")
    previous = [deal_from_json(o) for o in (prev_doc or {}).get("deals", [])]

    api = make_api(key, budget)
    fresh, checked, error = collect(cfg, api, budget, today, now, fill=args.fill)

    if api.calls:
        _write_json(site / "state" / "budget.json", budget.to_json())
    if error and not checked and prev_doc is not None:
        print(f"run failed before any search succeeded ({error}); previous deals.json kept", file=sys.stderr)
        return 1

    merged = merge_deals(previous, fresh, checked, today)
    payload = build_payload(cfg, merged, budget, _read_json(site / "firmware.json"), now)
    _write_json(site / "deals.json", payload)
    print(f"searches today: {api.calls}, month: {budget.used}; checked {len(checked)} places; "
          f"{len(fresh)} new fares; publishing {len(merged)}")
    if error:
        print(f"run stopped early: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
