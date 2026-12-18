from datetime import date

import pytest

from fdb.budget import DAILY_LIMIT, MONTHLY_CAP, Budget, BudgetExceeded


def test_caps_match_spec():
    assert (MONTHLY_CAP, DAILY_LIMIT) == (220, 7)


def test_budget_resets_on_new_month():
    assert Budget.load({"month": "2026-12", "used": 219}, date(2027, 1, 1)).used == 0


def test_budget_starts_fresh_with_no_state():
    b = Budget.load(None, date(2026, 12, 18))
    assert (b.month, b.used) == ("2026-12", 0)


def test_budget_keeps_count_same_month():
    assert Budget.load({"month": "2026-12", "used": 40}, date(2026, 12, 20)).used == 40


def test_remaining_today_respects_monthly_cap():
    assert Budget("2026-12", 218).remaining_today(spent_today=0) == 2


def test_remaining_today_respects_daily_limit():
    assert Budget("2026-12", 0).remaining_today(spent_today=7) == 0


def test_remaining_today_never_negative():
    assert Budget("2026-12", 230).remaining_today(spent_today=9) == 0


def test_spend_past_cap_raises():
    with pytest.raises(BudgetExceeded):
        Budget("2026-12", 220).spend()


def test_spend_counts():
    b = Budget("2026-12", 10)
    b.spend()
    assert b.used == 11


def test_to_json_round_trips():
    b = Budget("2026-12", 12)
    assert Budget.load(b.to_json(), date(2026, 12, 31)).used == 12
