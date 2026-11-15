# Requirements register conventions

**File:** `REQUIREMENTS_REGISTER.csv`  
**Normative parent:** `docs/architecture/MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md`

## Columns

| Column | Meaning |
|---|---|
| `requirement_id` | Stable ID (`PREFIX-NNN` or milestone ID like `SEC-311-01`) |
| `subsystem` | S01–S16 key or release/control band |
| `release_target` | Target milestone (e.g. `3.14.0`, `3.20M`, `4.0.0`) |
| `implementation_status` | Maturity status (see below) |
| `verification_method` | host_unit / lab / procedure / product_evidence / document_review / release_gate / … |
| `evidence_artifact` | Path to header, doc, script, or test evidence |

## ID prefixes

| Prefix | Subsystem |
|---|---|
| CORE- | S01 |
| ACQ- | S02 |
| SAFE- | S03 |
| MEDDATA- | S04 |
| AI- | S05 |
| CONN- | S06 |
| HMI- | S07 |
| DEVMGMT- | S08 |
| STOR- | S09 |
| SEC- | S10 |
| PWR- | S11 |
| CAL- | S12 |
| DIAG- | S13 |
| APPFW- | S14 |
| TOOLS- / ENG- | S15 |
| QMS- / MFG- / DOCS- / HW- | S16 / hardware claims |
| CTRL- / REL- / QUAL- / PROF- / PROD- | Control, release, qualification, profile, production bands |

Legacy milestone IDs (`SEC-311-01`, `CONN-314-01`, …) remain valid and map into the same subsystems.

## Allowed statuses

`planned` → `documented` → `scaffolded` → `implemented_source` → `host_tested` → `lab_required` → `verified`  
Also: `product_owned`, `deferred_until_gate`.

| Status | Promotion rule |
|---|---|
| documented | Master spec + register row exist |
| scaffolded | Header/stub/template path exists |
| implemented_source | Compilable platform code path exists |
| host_tested | Automated host/CTest evidence path |
| lab_required | Waiting on physical/HIL/signing evidence |
| verified | Objective evidence attached and Monday review accepted |
| product_owned | Product programme must complete (not platform alone) |

Never mark APPFW/product clinical capability `verified` from platform code alone.

## Gate linkage

See master spec §12 and `RELEASE_GATE_CHECKLIST.md`. A Monday review may promote status only when `evidence_artifact` exists and matches the verification method class.

## Change rule

Any firmware, board, or tooling PR after this control set must cite at least one `requirement_id`. Unscoped work is rejected in Monday architecture review.
