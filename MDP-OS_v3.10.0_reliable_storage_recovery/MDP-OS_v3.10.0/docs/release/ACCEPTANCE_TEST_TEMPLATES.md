# Acceptance test templates (MDP-OS 4.0)

Every master-spec acceptance bullet must name one of these four classes.

## Class H — Host / unit

**Purpose:** Automated policy and contract tests without target hardware.

| Field | Content |
|---|---|
| Requirement IDs | e.g. `SEC-008`, `STOR-014` |
| Test binary / CTest name | e.g. `tests/host/...` |
| Pass criteria | Asserted outputs / return codes |
| Evidence path | Log or JUnit/CTest output path |
| Owner | Platform engineering |

## Class L — Lab / board

**Purpose:** Exact-board physical or HIL verification.

| Field | Content |
|---|---|
| Requirement IDs | e.g. `SEC-001`, `CONN-001` |
| Board target | Exact Zephyr board id |
| Instrumentation | Logic analyzer, RF, power rail, etc. |
| Procedure steps | Numbered, reproducible |
| Pass / fail criteria | Measurable thresholds |
| Evidence path | Boot log, photo, capture file |
| Owner | Board BSP + platform |

## Class P — Procedure

**Purpose:** Formal HIL, EMC, usability, manufacturing, or QMS procedure execution.

| Field | Content |
|---|---|
| Requirement IDs | e.g. `SAFE-017`, `QUAL-352-01` |
| Procedure ID | QUAL-### or MFG-### |
| Inputs / fixtures | Station, fixtures, software versions |
| Records | Forms, serials, yields |
| Pass criteria | Procedure acceptance section |
| Evidence path | Filled procedure pack |
| Owner | Qual / manufacturing / QARA as RACI |

## Class E — Product evidence pack

**Purpose:** Product-programme evidence for APPFW / clinical / particular standards.

| Field | Content |
|---|---|
| Requirement IDs | e.g. `APPFW-008`, `QMS-008` |
| Evidence pack path | `docs/profiles/.../EVIDENCE_PACK.md` |
| Intended use | Product-owned statement |
| Risk / V&V links | Product file references |
| Pass criteria | Product programme gate (not platform compile) |
| Owner | Product application (R/A) |

## Mapping reminder

| Class | Typical gates |
|---|---|
| H | G1, G2, G4 host |
| L | G3, G4 lab, G5–G7 lab |
| P | G5–G9 procedures |
| E | G2 product claims, G9 product packs |

Catalogue entry ≠ market clearance. Template completion ≠ verified.
