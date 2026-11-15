# ADR-0007 high-risk safety island checklist

**Class:** P / E  
**Requirements:** SAFE-001…017, APPFW-008/009/010, ADR-0007  
**Applies to:** infusion, ventilation, AED (and designated therapy products)

## Architecture questions (must answer in product evidence pack)

| # | Question | Pass criterion |
|---|---|---|
| 1 | Independent path exists? | Protective stop/safe-state achievable without sole reliance on main app CPU non-safety workload |
| 2 | Alarm annunciation independent? | Audible/visual alarm not solely dependent on UI/LVGL path (SAFE-002) |
| 3 | Watchdog / external supervisor? | HW watchdog or external supervisor evidenced (SAFE-003) |
| 4 | Actuator validation? | Commands range-checked (`mdp_actuator_guard_validate`) before drive (SAFE-015) |
| 5 | Output feedback? | Feedback verified or therapy blocked (SAFE-016) |
| 6 | AI non-authority? | S05 cannot be sole path for protective action (ADR-0005) |
| 7 | Connectivity non-authority? | Loss of S06 cannot prevent safe-state entry |
| 8 | Fault injection planned? | QUAL-352 cases mapped (SAFE-017) |

## Platform vs product

Platform supplies S03 contracts and host tests for actuator guard / safe-state. Product clearance still requires filled answers above plus clinical/regulatory evidence.

## Host evidence this release

`mdp_actuator_guard` host tests: out-of-range command and invalid feedback latch therapy block.
