import json
from pathlib import Path

from fdb.deals import deal_from_json, deal_to_json

SHARED = Path(__file__).resolve().parents[2] / "shared"
EXAMPLE = json.loads((SHARED / "deals.example.json").read_text(encoding="utf-8"))
EXAMPLE_DEAL = EXAMPLE["deals"][0]


def test_example_contract_round_trips():
    assert [deal_to_json(deal_from_json(o)) for o in EXAMPLE["deals"]] == EXAMPLE["deals"]


def test_accented_city_survives_round_trip():
    o = {**EXAMPLE_DEAL, "dest_city": "Reykjavík"}
    assert deal_to_json(deal_from_json(o))["dest_city"] == "Reykjavík"


def test_deal_fields_are_typed():
    d = deal_from_json(EXAMPLE_DEAL)
    assert d.outbound.isoformat() == "2027-03-04"
    assert d.fetched_at.tzinfo is not None
    assert d.airlines == ("TAP Air Portugal",)


def test_confusing_city_names_are_replaced_even_on_saved_fares():
    def name(iata, city):
        return deal_to_json(deal_from_json({**EXAMPLE_DEAL, "dest_iata": iata, "dest_city": city}))["dest_city"]
    assert name("SJO", "San José") == "Costa Rica"
    assert name("OGG", "Kahului") == "Maui"
    assert name("SJC", "San Jose") == "San Jose"  # the one in California keeps its name
