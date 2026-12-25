import json
from datetime import datetime, timezone
from pathlib import Path

import pytest

from fdb.budget import DAILY_LIMIT
from fdb.deals import DISPLAY_NAMES
from fdb.planner import FAVORITES_PER_DAY, favorites_for_today
from fdb.run import main
from fdb.serpapi import SerpApiError

FIX = Path(__file__).parent / "fixtures"
SHARED = Path(__file__).resolve().parents[2] / "shared"
NOW = datetime(2026, 12, 18, 9, 17, tzinfo=timezone.utc)
FAVS = ["OGG", "OKA", "PDX", "HND", "ICN", "SJO"]
CONFIG = ('home="SNA,LAX"\nfavorites=["OGG","OKA","PDX","HND","ICN","SJO"]\n'
          'tz="America/Los_Angeles"\n')
TODAY_FAVS = favorites_for_today(FAVS, NOW.date(), FAVORITES_PER_DAY)


def load(name):
    return json.loads((FIX / name).read_text(encoding="utf-8"))


class Fake:
    """Stands in for SerpApi. `flights_plan` maps dest -> fixture name or an exception."""

    def __init__(self, flights_plan=None, explore="explore_na.json", default="flights_typical.json"):
        self.flights_plan, self.explore_fixture, self.default = flights_plan or {}, explore, default
        self.calls, self.flight_dests, self.budget = 0, [], None

    def __call__(self, key, budget):  # used as make_api
        assert key == "test-key"
        self.budget = budget
        return self

    def _spend(self):
        self.budget.spend()
        self.calls += 1

    def explore(self, home, *, month, area, trip_days, adults):
        self._spend()
        if isinstance(self.explore_fixture, Exception):
            raise self.explore_fixture
        return load(self.explore_fixture)

    def flights(self, home, dest, outbound, return_, *, adults):
        self._spend()
        assert home == "SNA,LAX" and adults == 2
        self.flight_dests.append(dest)
        r = self.flights_plan.get(dest, self.default)
        if isinstance(r, Exception):
            raise r
        return load(r)


@pytest.fixture
def env(monkeypatch):
    monkeypatch.setenv("FDB_CONFIG", CONFIG)
    monkeypatch.setenv("SERPAPI_KEY", "test-key")


def run(tmp_path, fake, *extra):
    return main(["--site-dir", str(tmp_path), *extra], make_api=fake, now=NOW)


def deals(tmp_path):
    return [d["dest_iata"] for d in json.loads((tmp_path / "deals.json").read_text(encoding="utf-8"))["deals"]]


def seed_previous(tmp_path, iatas, budget_used=10):
    doc = json.loads((SHARED / "deals.example.json").read_text(encoding="utf-8"))
    base = doc["deals"][0]
    doc["deals"] = [{**base, "dest_iata": i, "outbound": "2027-03-04", "return": "2027-03-11",
                     "fetched_at": "2026-12-17T09:17:00Z"} for i in iatas]
    (tmp_path / "deals.json").write_text(json.dumps(doc), encoding="utf-8")
    (tmp_path / "state").mkdir(exist_ok=True)
    (tmp_path / "state" / "budget.json").write_text(json.dumps({"month": "2026-12", "used": budget_used}))


def test_success_writes_low_deal_budget_and_payload(env, tmp_path):
    (tmp_path / "firmware.json").write_text('{"version": 4, "url": "https://x/fw-4.bin"}')
    fake = Fake({TODAY_FAVS[0]: "flights_low.json"})
    assert run(tmp_path, fake) == 0
    doc = json.loads((tmp_path / "deals.json").read_text(encoding="utf-8"))
    assert [d["dest_iata"] for d in doc["deals"]][0] == TODAY_FAVS[0]
    assert {d["dest_iata"] for d in doc["deals"]} == set(TODAY_FAVS)  # normal fares are kept too
    assert doc["deals"][0]["kind"] == "favorite" and doc["deals"][0]["dest_city"] == DISPLAY_NAMES.get(TODAY_FAVS[0], "Tokyo")
    assert doc["home"] == "SNA,LAX" and doc["tz"] == "America/Los_Angeles"
    assert doc["firmware"] == {"version": 4, "url": "https://x/fw-4.bin"}
    assert doc["budget_used_this_month"] == fake.calls
    assert json.loads((tmp_path / "state" / "budget.json").read_text()) == {"month": "2026-12", "used": fake.calls}


def test_daily_plan_is_three_favorites_explore_two_surprises(env, tmp_path):
    fake = Fake()
    assert run(tmp_path, fake) == 0
    assert fake.calls == 6 <= DAILY_LIMIT
    assert fake.flight_dests[:3] == TODAY_FAVS
    surprises = fake.flight_dests[3:]
    assert len(surprises) == 2 and not set(surprises) & set(FAVS + ["SNA", "LAX"])


def test_main_writes_partial_results_and_returns_1_on_error(env, tmp_path):
    fake = Fake({TODAY_FAVS[0]: "flights_low.json", TODAY_FAVS[1]: SerpApiError("HTTP 429")})
    assert run(tmp_path, fake) == 1
    assert deals(tmp_path) == [TODAY_FAVS[0]]
    assert fake.calls == 2  # stops at the first error


def test_main_keeps_previous_file_when_first_call_fails(env, tmp_path):
    seed_previous(tmp_path, ["KEF"])
    before = (tmp_path / "deals.json").read_bytes()
    fake = Fake({TODAY_FAVS[0]: SerpApiError("HTTP 500")})
    assert run(tmp_path, fake) == 1
    assert (tmp_path / "deals.json").read_bytes() == before
    assert json.loads((tmp_path / "state" / "budget.json").read_text())["used"] == 11  # failed call still counted


def test_previous_unchecked_deal_survives_a_good_run(env, tmp_path):
    seed_previous(tmp_path, ["KEF"])
    assert run(tmp_path, Fake()) == 0
    assert deals(tmp_path)[0] == "KEF"


def test_checked_surprise_no_longer_low_is_dropped(env, tmp_path):
    first = Fake()
    run(tmp_path, first)
    surprise = first.flight_dests[3]
    seed_previous(tmp_path, [surprise, "KEF"])
    assert run(tmp_path, Fake()) == 0
    assert surprise not in deals(tmp_path) and "KEF" in deals(tmp_path)


def test_fill_checks_every_favorite_in_three_months(env, tmp_path):
    seed_previous(tmp_path, ["KEF"])
    fake = Fake()
    assert run(tmp_path, fake, "--fill") == 0
    assert sorted(fake.flight_dests) == sorted(FAVS * 3) and fake.calls == 18
    assert set(deals(tmp_path)) == set(FAVS) | {"KEF"}
    assert json.loads((tmp_path / "state" / "budget.json").read_text())["used"] == 28


def test_fill_still_obeys_the_monthly_cap(env, tmp_path):
    seed_previous(tmp_path, ["KEF"], budget_used=216)
    fake = Fake()
    assert run(tmp_path, fake, "--fill") == 0 and fake.calls == 4


def test_monthly_cap_reached_makes_no_calls(env, tmp_path):
    seed_previous(tmp_path, ["KEF"], budget_used=220)
    fake = Fake()
    assert run(tmp_path, fake) == 0
    assert fake.calls == 0 and deals(tmp_path) == ["KEF"]


def test_new_month_resets_budget(env, tmp_path):
    seed_previous(tmp_path, [], budget_used=220)
    (tmp_path / "state" / "budget.json").write_text(json.dumps({"month": "2026-11", "used": 220}))
    fake = Fake()
    assert run(tmp_path, fake) == 0 and fake.calls == 6


def test_explore_failure_keeps_favorite_results(env, tmp_path):
    fake = Fake({TODAY_FAVS[2]: "flights_low.json"}, explore=SerpApiError("timeout"))
    assert run(tmp_path, fake) == 1
    assert deals(tmp_path)[0] == TODAY_FAVS[2] and len(deals(tmp_path)) == 3


def test_bad_config_returns_2_without_calls(monkeypatch, tmp_path):
    monkeypatch.setenv("FDB_CONFIG", 'home="Santa Ana"\ntz="UTC"')
    monkeypatch.setenv("SERPAPI_KEY", "test-key")
    fake = Fake()
    assert run(tmp_path, fake) == 2 and fake.calls == 0
    assert not (tmp_path / "deals.json").exists()


def test_missing_key_returns_2(monkeypatch, tmp_path):
    monkeypatch.setenv("FDB_CONFIG", CONFIG)
    monkeypatch.delenv("SERPAPI_KEY", raising=False)
    assert run(tmp_path, Fake()) == 2
