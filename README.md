# Flight Deal Board

A split-flap-style display of below-typical airfares from one home airport.

- `cloud/` - daily price job (Python, GitHub Actions) that publishes `deals.json`
- `firmware/` - ESP32-S3 7" LCD firmware (PlatformIO, LVGL)
- `shared/deals.example.json` - the contract between the two
- Design: `../docs/superpowers/specs/2026-12-17-flight-deal-board-design.md`
