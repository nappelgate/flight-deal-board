"""Which favorites get checked on a given day."""
from __future__ import annotations

from datetime import date
from math import ceil

# Confirmed by the spike (docs/spike-notes.md): 3 favorites + 1 Explore + 2 surprise checks = 6/day.
FAVORITES_PER_DAY = 3


def favorites_for_today(favorites: list[str], today: date, per_day: int) -> list[str]:
    """Deterministic rotation: every favorite is covered within ceil(len/per_day) days."""
    if not favorites or per_day <= 0:
        return []
    if len(favorites) <= per_day:
        return list(favorites)
    groups = ceil(len(favorites) / per_day)
    g = today.toordinal() % groups
    return favorites[g * per_day:(g + 1) * per_day]
