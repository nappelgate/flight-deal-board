import pytest

from fdb.config import load_config


def test_load_config_defaults():
    c = load_config('home="ORD"\nfavorites=["LIS","KEF"]\ntz="America/Chicago"')
    assert (c.window_months, c.trip_days, c.adults, c.surprise_count) == (12, 7, 2, 2)
    assert (c.quiet_start, c.quiet_end) == ("23:00", "07:00")
    assert c.favorites == ["LIS", "KEF"]


def _with_favorites(n):
    favs = ",".join(f'"AA{chr(65 + i)}"' for i in range(n))
    return f'home="ORD"\nfavorites=[{favs}]\ntz="UTC"'


def test_load_config_allows_nine_favorites():
    assert len(load_config(_with_favorites(9)).favorites) == 9


def test_load_config_rejects_ten_favorites():
    with pytest.raises(ValueError):
        load_config(_with_favorites(10))


def test_load_config_rejects_window_13():
    with pytest.raises(ValueError):
        load_config('home="ORD"\nfavorites=[]\ntz="UTC"\nwindow_months=13')


def test_load_config_rejects_bad_home():
    with pytest.raises(ValueError):
        load_config('home="chicago"\nfavorites=[]\ntz="UTC"')


def test_load_config_requires_tz():
    with pytest.raises(ValueError):
        load_config('home="ORD"\nfavorites=[]')


def test_load_config_accepts_two_home_airports():
    assert load_config('home="SNA,LAX"\nfavorites=["OGG"]\ntz="America/Los_Angeles"').home == "SNA,LAX"


def test_load_config_rejects_four_home_airports():
    with pytest.raises(ValueError):
        load_config('home="SNA,LAX,LGB,ONT"\nfavorites=[]\ntz="UTC"')


def test_load_config_rejects_bad_code_in_home_list():
    with pytest.raises(ValueError):
        load_config('home="SNA,la"\nfavorites=[]\ntz="UTC"')


def test_example_config_loads():
    from pathlib import Path
    load_config((Path(__file__).resolve().parents[1] / "config.example.toml").read_text(encoding="utf-8"))
