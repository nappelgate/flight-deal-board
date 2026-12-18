import pytest

from fdb.config import load_config


def test_load_config_defaults():
    c = load_config('home="ORD"\nfavorites=["LIS","KEF"]\ntz="America/Chicago"')
    assert (c.window_months, c.trip_days, c.adults, c.surprise_count) == (12, 7, 2, 2)
    assert (c.quiet_start, c.quiet_end) == ("23:00", "07:00")
    assert c.favorites == ["LIS", "KEF"]


def test_load_config_rejects_seven_favorites():
    with pytest.raises(ValueError):
        load_config('home="ORD"\nfavorites=["AAA","BBB","CCC","DDD","EEE","FFF","GGG"]\ntz="UTC"')


def test_load_config_rejects_window_13():
    with pytest.raises(ValueError):
        load_config('home="ORD"\nfavorites=[]\ntz="UTC"\nwindow_months=13')


def test_load_config_rejects_bad_home():
    with pytest.raises(ValueError):
        load_config('home="chicago"\nfavorites=[]\ntz="UTC"')


def test_load_config_requires_tz():
    with pytest.raises(ValueError):
        load_config('home="ORD"\nfavorites=[]')
