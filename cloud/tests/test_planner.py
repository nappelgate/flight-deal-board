from datetime import date, timedelta

from fdb.planner import favorites_for_today

FAVS = ["LIS", "KEF", "SJU", "CDG", "NRT", "MEX"]


def test_rotation_covers_all_favorites_in_two_days():
    d = date(2026, 12, 18)
    two_days = favorites_for_today(FAVS, d, 3) + favorites_for_today(FAVS, d + timedelta(1), 3)
    assert set(two_days) == set(FAVS)


def test_rotation_is_deterministic():
    d = date(2026, 12, 18)
    assert favorites_for_today(FAVS, d, 3) == favorites_for_today(FAVS, d, 3)


def test_rotation_returns_all_when_they_fit():
    assert favorites_for_today(["LIS", "KEF"], date(2026, 12, 18), 3) == ["LIS", "KEF"]


def test_rotation_empty_list():
    assert favorites_for_today([], date(2026, 12, 18), 3) == []


def test_rotation_uneven_split_still_covers_all():
    favs = FAVS[:5]
    d = date(2026, 12, 18)
    seen = set()
    for i in range(2):
        seen |= set(favorites_for_today(favs, d + timedelta(i), 3))
    assert seen == set(favs)
