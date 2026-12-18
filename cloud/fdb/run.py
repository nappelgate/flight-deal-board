"""Daily run: merge fresh deals with the previous ones and build deals.json."""
from __future__ import annotations

from datetime import date, datetime, timedelta, timezone

from .budget import Budget
from .config import Config
from .deals import Deal, deal_to_json

MAX_DEALS = 8
MAX_UNCHECKED_AGE = timedelta(days=7)


def merge_deals(previous: list[Deal], fresh: list[Deal], checked: set[str], today: date) -> list[Deal]:
    """Fresh deals win; a destination checked today and no longer low is dropped;
    unchecked previous deals survive unless departed or more than 7 days old."""
    by_dest: dict[str, Deal] = {}
    for d in previous:
        if d.dest_iata in checked:
            continue
        if d.outbound < today or today - d.fetched_at.date() > MAX_UNCHECKED_AGE:
            continue
        by_dest[d.dest_iata] = d
    for d in fresh:
        if d.outbound >= today:
            by_dest[d.dest_iata] = d
    ordered = sorted(by_dest.values(), key=lambda d: (d.kind != "favorite", -d.below_typical_pct))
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
