# MDP-OS release gate checklist (G1–G10)

A successful compile is **not** a release gate. Record evidence in the requirements register.

## Gate ↔ subsystem ↔ prefix matrix

| Gate | Name | Primary subsystems | Prefixes | Question | Typical evidence |
|---|---|---|---|---|---|
| G1 | Architecture | S01, ADRs, master spec | CORE-, CTRL-, REL- | Interfaces match ADRs/spec? | Approved master spec |
| G2 | Functionality | S02–S14 claimed services | ACQ-…APPFW- | Claimed behaviors pass host tests? | Host/CTest |
| G3 | Hardware | S01 board matrix | CORE-, HW- | Claimed boards built/booted? | Boot logs (**deferred in 4.0.0-SW**) |
| G4 | Security | S10 | SEC- | Boot/update/credential negative tests? | Lab signing (**lab deferred; host retained**) |
| G5 | Safety | S03, S11 | SAFE-, PWR- | Alarms/watchdog/safe-state? | Lab fault injection (**deferred; host retained**) |
| G6 | Reliability | S09, S11, S02 | STOR-, PWR-, ACQ- | Power-loss/recovery? | Power-cut lab (**deferred; host retained**) |
| G7 | Interoperability | S06, S04 | CONN-, MEDDATA- | Transports/gateways? | RF lab (**deferred**) |
| G8 | Manufacturing | S08, S12, S16/MFG | DEVMGMT-, CAL-, MFG- | Factory procedures? | Soft templates OK for SW track |
| G9 | Quality | S16/QMS | QMS-, QUAL-, DOCS- | V&V/risk consolidated? | Soft index OK for SW track |
| G10 | Release approval | Release | REL-400 / REL-410 | Approver record for claimed track? | SW-track release notes + approver record |

## Per-release minimum

| Release band | Minimum gates |
|---|---|
| 3.11–3.59 historical | As previously documented |
| **4.0.0-SW** | G1 PASS, G2 PASS, G3–G7 deferred/N/A, G8–G9 soft PASS, G10 SW-track PASS |
| **4.1.0** | Same as 4.0.0-SW plus host tests for 4.1 streams; G10 → `docs/release/SW_TRACK_APPROVER_RECORD_v4.1.0.md` |
| Future HW qual | Reopen G3–G7 with physical evidence |

## Recording

Record: release version, gate id, pass / fail / not_applicable / deferred_until_gate, evidence path, evaluator, date, requirement IDs.
