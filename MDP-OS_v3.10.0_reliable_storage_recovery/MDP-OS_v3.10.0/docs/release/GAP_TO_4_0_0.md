# Gap report — 4.0.0-SW / 4.1.0 and beyond

**Baseline:** v4.1.0 (4.0.0-SW + 4.1 software feature band closed)  
**Hardware:** deferred (`deferred_until_gate`) until a future HW qualification band

## Finish lines

| Finish line | Status |
|---|---|
| Control set | Done |
| **4.0.0-SW** software platform | Done (loud non-claims) |
| **4.1.0** software features | Done (host-tested stubs/helpers + UI work-role/catalogue) |
| Hardware-qualified production (G3–G7 verified) | Deferred |
| Product clearances | Product-owned (outside platform) |

## Gate snapshot (4.1.0 SW track)

| Gate | Status |
|---|---|
| G1 | PASS |
| G2 | PASS (host, 22/22) |
| G3–G7 | deferred_until_gate |
| G8–G9 | PASS soft (templates/index) |
| G10 | PASS SW-track (`SW_TRACK_APPROVER_RECORD_v4.1.0.md`) |

## After 4.1.0

- **4.0.x / 4.1.x maint** — software maintenance on the SW claim class
- **4.2-HW** (or later) — reopen G3–G7 with physical evidence (board flash, security lab, safety/watchdog, power-cut, RF)
- Do not claim board/RF/clinical qualification from the SW track
