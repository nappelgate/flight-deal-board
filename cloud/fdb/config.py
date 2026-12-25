"""Recipient config, read from the FDB_CONFIG Actions variable (TOML text)."""
from __future__ import annotations

import re
import tomllib
from dataclasses import dataclass, field

_IATA = re.compile(r"^[A-Z]{3}$")
MAX_FAVORITES = 9  # three a day, so each is still checked every 3 days
_HHMM = re.compile(r"^([01]\d|2[0-3]):[0-5]\d$")


@dataclass(frozen=True)
class Config:
    home: str  # 1-3 IATA codes, comma-separated (SerpApi accepts the list as-is)
    tz: str
    favorites: list[str] = field(default_factory=list)
    surprise_count: int = 2
    window_months: int = 12
    trip_days: int = 7
    adults: int = 2
    quiet_start: str = "23:00"
    quiet_end: str = "07:00"


def load_config(text: str) -> Config:
    raw = tomllib.loads(text)
    if "tz" not in raw:
        raise ValueError("config: tz is required")
    cfg = Config(**raw)
    homes = cfg.home.split(",")
    if not 1 <= len(homes) <= 3 or not all(_IATA.match(h) for h in homes):
        raise ValueError(f"config: home must be 1-3 IATA codes like 'SNA,LAX', got {cfg.home!r}")
    if len(cfg.favorites) > MAX_FAVORITES:
        raise ValueError(f"config: at most {MAX_FAVORITES} favorites")
    for f in cfg.favorites:
        if not _IATA.match(f):
            raise ValueError(f"config: favorite {f!r} is not a 3-letter IATA code")
    if not 1 <= cfg.window_months <= 12:
        raise ValueError("config: window_months must be 1..12")
    if not (_HHMM.match(cfg.quiet_start) and _HHMM.match(cfg.quiet_end)):
        raise ValueError("config: quiet hours must be HH:MM")
    return cfg
