"""Monthly SerpApi search budget (free plan: 250/month; we cap at 220)."""
from __future__ import annotations

from dataclasses import dataclass
from datetime import date

MONTHLY_CAP = 220
DAILY_LIMIT = 7  # floor(220 / 31)


class BudgetExceeded(RuntimeError):
    """Raised before a search that would exceed the monthly cap."""


@dataclass
class Budget:
    month: str  # "YYYY-MM"
    used: int

    @classmethod
    def load(cls, o: dict | None, today: date) -> "Budget":
        month = today.strftime("%Y-%m")
        if not o or o.get("month") != month:
            return cls(month, 0)
        return cls(month, int(o.get("used", 0)))

    def remaining_today(self, spent_today: int) -> int:
        return max(0, min(DAILY_LIMIT - spent_today, MONTHLY_CAP - self.used))

    def spend(self, n: int = 1) -> None:
        if self.used + n > MONTHLY_CAP:
            raise BudgetExceeded(f"{self.used}+{n} > {MONTHLY_CAP} searches in {self.month}")
        self.used += n

    def to_json(self) -> dict:
        return {"month": self.month, "used": self.used}
