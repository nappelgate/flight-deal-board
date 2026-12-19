# Flight Deal Board

A split-flap-style display of below-typical airfares from the home airport(s).

- `cloud/` - daily price job (Python, GitHub Actions) that publishes `deals.json`
- `firmware/` - ESP32-S3 7" LCD firmware (PlatformIO, LVGL)
- `shared/deals.example.json` - the contract between the two
- Design: `../docs/superpowers/specs/2026-12-17-flight-deal-board-design.md`

## Price job setup (GitHub)

1. Repo **Settings → Pages**: deploy from branch `gh-pages` (it appears after the first run).
2. **Settings → Secrets and variables → Actions**:
   - Secret `SERPAPI_KEY`: the SerpApi key.
   - Variable `FDB_CONFIG`: TOML in the shape of `cloud/config.example.toml` (the real one is kept locally in the git-ignored `cloud/config.local.toml`).
3. **Actions → daily-deals → Run workflow** for a first run. It then runs daily at 09:17 UTC.
4. The board's feed URL is `https://<user>.github.io/<repo>/fdb-874del/deals.json`.

Budget: 6 searches/day (3 favorites, 1 Explore, 2 surprise checks), about 186/month against a 220 cap (free plan: 250). See `docs/spike-notes.md`.

Run locally (spends real searches):

```powershell
cd cloud
$env:FDB_CONFIG = Get-Content config.local.toml -Raw
$env:SERPAPI_KEY = (Select-String '^SERPAPI_KEY=' ..\.env).Line.Split('=',2)[1]
.venv\Scripts\python -m fdb.run --site-dir ..\site\fdb-local
```
