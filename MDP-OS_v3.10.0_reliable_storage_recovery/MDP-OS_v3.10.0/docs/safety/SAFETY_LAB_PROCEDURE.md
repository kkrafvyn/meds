# Safety lab procedure (G5 / SAFE-*)

**Class:** L / P  
**Requirements:** SAFE-002, SAFE-003, SAFE-004, SAFE-012, SAFE-017  
**Related:** `FAULT_CONTAINMENT_V3_26.md`, `QUAL_352_FAULT_INJECTION.md`, `ADR0007_HIGH_RISK_CHECKLIST.md`

## Cases (claimed board)

| # | Case | Pass |
|---|---|---|
| 1 | Watchdog bite | External/HW watchdog resets or enters safe-state within budget |
| 2 | Alarm GPIO path | Independent alarm output asserts without UI thread |
| 3 | Safe-state latch | `MDP_SAFE_STATE_LATCHED_FAULT` holds across fault clear attempt until explicit recovery policy |
| 4 | POST failure | Startup self-test failure blocks therapy outputs |
| 5 | Actuator mismatch | Feedback fail blocks therapy (`mdp_actuator_guard`) |
| 6 | Fault injection sample | At least one QUAL-352 case executed with record |

## Evidence

Console logs, scope/GPIO capture for alarm line, operator sign-off. Host tests alone do not close G5.
