# MDP-OS 4.0.0 release conditions (software platform track)

## Release identity

**4.0.0-SW** — software platform release.  
This is **not** a hardware-qualified production release.

It does **not** authorize clinical use, market clearance, board qualification, RF qualification, or ISO/IEC certification.

A future **hardware qualification band** (e.g. 4.2-HW) must reopen G3–G7 with physical evidence before any board/transport production claim.

## Preconditions (control set)

- `docs/architecture/MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md`
- `docs/adr/ADR-0006-sixteen-subsystem-platform.md`
- `docs/adr/ADR-0007-independent-safety-for-high-risk-devices.md`
- `docs/release/REQUIREMENTS_REGISTER.csv` (+ README)
- `docs/release/VERSION_MILESTONE_MAP_V4.md`
- `docs/release/GAP_TO_4_0_0.md`
- `docs/release/MONDAY_ARCHITECTURE_REVIEW.md`
- `docs/architecture/INTERFACE_INVENTORY_V4.md`
- `docs/architecture/PRODUCT_APPLICATION_CATALOGUE_V4.md`

## Claimed software scope (4.0.0-SW)

| In claim | Out of claim / deferred |
|---|---|
| Architecture control set + ADRs | G3 board flash/boot evidence |
| Host-tested platform APIs through v3.16+ (S01–S14 contracts) | G4 HW RoT / fuse / debug-lock lab |
| Host CTest suite green | G5 target watchdog/alarm GPIO / fault injection lab |
| Register + gate docs | G6 flash power-cut / reconnect endurance lab |
| API freeze posture (`PLATFORM_API_FREEZE_V3_48`) | G7 RF transport qualification |
| QMS/QUAL **templates** + soft traceability index | Filled product clinical evidence packs |
| | Therapy APPFW market clearance |

## Gate evaluation for 4.0.0-SW

| Gate | 4.0.0-SW result | Evidence class |
|---|---|---|
| G1 Architecture | **PASS** | Master spec + ADR-0006/0007 |
| G2 Functionality | **PASS** | Host/CTest for claimed software services |
| G3 Hardware | **N/A deferred** | `deferred_until_gate` |
| G4 Security (lab) | **N/A deferred** (host Phase1 remains) | Lab rows deferred; host tests retained |
| G5 Safety (lab) | **N/A deferred** (host safe-state/actuator retained) | Lab rows deferred |
| G6 Reliability (lab) | **N/A deferred** (host storage proxies retained) | Lab rows deferred |
| G7 Interop (RF) | **N/A deferred** | Transport lab deferred |
| G8 Manufacturing | **PASS soft** | Procedures/templates present; stations not executed |
| G9 Quality | **PASS soft** | Templates + platform traceability index |
| G10 Release | **PASS SW-track** | `RELEASE_NOTES_v4.0.0.md` + REL-400 record |

## Non-claims

- Not clinical / regulatory clearance
- Not board- or radio-qualified
- Not 78 product dossiers
- Product programmes remain ADR-0001 separately controlled

## Post-4.0.0 bands

- **4.0.1 / 4.0.2** — software maintenance on 4.0.0-SW
- **4.1.0** — software feature band closed (see `SW_TRACK_APPROVER_RECORD_v4.1.0.md`) — hardware still out
- **4.2-HW** (or later) — hardware qualification resumes G3–G7
