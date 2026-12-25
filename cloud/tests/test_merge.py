import json
from dataclasses import replace
from datetime import date, datetime, timedelta, timezone
from pathlib import Path

from fdb.budget import Budget
from fdb.config import load_config
from fdb.deals import deal_from_json
from fdb.run import build_payload, merge_deals

SHARED = Path(__file__).resolve().parents[2] / "shared"
EXAMPLE = json.loads((SHARED / "deals.example.json").read_text(encoding="utf-8"))
BASE = deal_from_json(EXAMPLE["deals"][0])
TODAY = date(2026, 12, 18)
NOW = datetime(2026, 12, 18, 10, 0, tzinfo=timezone.utc)
CFG = load_config('home="ORD"\nfavorites=["LIS","KEF"]\ntz="America/Chicago"')


def deal(iata, *, kind="favorite", outbound=date(2027, 3, 4), pct=36, fetched=NOW, price=824):
    return replace(BASE, dest_iata=iata, kind=kind, outbound=outbound,
                   return_=outbound + timedelta(7), below_typical_pct=pct, fetched_at=fetched, price_total=price)


def test_merge_drops_past_outbound():
    old = [deal("LIS", outbound=date(2026, 12, 10))]
    assert merge_deals(old, [], checked=set(), today=TODAY) == []


def test_merge_drops_checked_destination_no_longer_low():
    assert merge_deals([deal("LIS")], [], checked={"LIS"}, today=TODAY) == []


def test_merge_keeps_unchecked_recent_deal():
    assert merge_deals([deal("KEF")], [], checked={"LIS"}, today=TODAY) == [deal("KEF")]


def test_merge_drops_unchecked_deal_older_than_7_days():
    old = [deal("KEF", fetched=NOW - timedelta(days=8))]
    assert merge_deals(old, [], checked=set(), today=TODAY) == []


def test_merge_fresh_replaces_previous_same_destination():
    fresh = deal("LIS", pct=50)
    assert merge_deals([deal("LIS", pct=10)], [fresh], checked={"LIS"}, today=TODAY) == [fresh]


def test_merge_other_dates_only_replace_when_better():
    old = deal("LIS", pct=0, outbound=date(2027, 5, 11), price=900)
    worse, better = deal("LIS", pct=0, price=1200), deal("LIS", pct=0, price=800)
    assert merge_deals([old], [worse], checked={"LIS"}, today=TODAY) == [old]
    assert merge_deals([old], [better], checked={"LIS"}, today=TODAY) == [better]


def test_merge_same_dates_always_take_the_new_price():
    old, new = deal("LIS", pct=20, price=900), deal("LIS", pct=0, price=1200)
    assert merge_deals([old], [new], checked={"LIS"}, today=TODAY) == [new]


def test_merge_below_typical_beats_a_cheaper_normal_fare():
    low, normal = deal("LIS", pct=10, price=900), deal("LIS", pct=0, price=800, outbound=date(2027, 5, 11))
    assert merge_deals([], [low, normal], checked={"LIS"}, today=TODAY) == [low]


def test_merge_shows_below_typical_before_normal_fares():
    fresh = [deal("LIS", pct=0, price=500), deal("KEF", pct=0, price=400), deal("SJU", kind="surprise", pct=6)]
    out = merge_deals([], fresh, checked=set(), today=TODAY)
    assert [d.dest_iata for d in out] == ["SJU", "KEF", "LIS"]


def test_merge_sorts_favorites_first_then_by_pct_and_caps_at_12():
    fresh = [deal(f"S{i:02d}", kind="surprise", pct=60 + i) for i in range(10)]
    fresh += [deal("LIS", pct=10), deal("KEF", pct=20), deal("SJU", pct=30)]
    out = merge_deals([], fresh, checked={d.dest_iata for d in fresh}, today=TODAY)
    assert len(out) == 12
    assert [d.dest_iata for d in out[:3]] == ["SJU", "KEF", "LIS"]
    assert all(d.kind == "surprise" for d in out[3:])
    assert out[3].below_typical_pct == 69


def test_payload_matches_example_contract_keys():
    p = build_payload(CFG, [deal("LIS")], Budget("2026-12", 5), None, NOW)
    assert set(p) == set(EXAMPLE) and p["schema"] == 1
    assert p["generated_at"] == "2026-12-18T10:00:00Z"
    assert (p["home"], p["tz"], p["quiet_start"], p["quiet_end"]) == ("ORD", "America/Chicago", "23:00", "07:00")
    assert p["budget_used_this_month"] == 5 and p["firmware"] is None
    assert set(p["deals"][0]) == set(EXAMPLE["deals"][0])


def test_payload_carries_firmware_pointer():
    fw = {"version": 4, "url": "https://x/firmware-4.bin"}
    assert build_payload(CFG, [], Budget("2026-12", 0), fw, NOW)["firmware"] == fw
