# MDP-OS Architecture

**Current normative control document:** [architecture/MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](architecture/MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)  
**Baseline maturity:** v4.1.0 (4.0.0-SW + 4.1 software band; hardware deferred)  
**Subsystem ADRs:** [ADR-0006](adr/ADR-0006-sixteen-subsystem-platform.md), [ADR-0007](adr/ADR-0007-independent-safety-for-high-risk-devices.md)

This page replaces the historical v0.1 “as current” description. Historical notes below are retained for context only.

## Design rule

MDP-OS is a shared medical-device **platform** on Zephyr. Each medical product is a separately controlled device application (ADR-0001). Do not treat profile templates or APPFW module IDs as completed products or market clearances.

## Layer model (4.0)

1. Hardware  
2. Zephyr RTOS / BSP  
3. S01 Core / HAL  
4. Domain subsystems S02–S14  
5. Product applications (on S14)  
6. S15 engineering infrastructure and S16 quality/production (cross-cuts)

Hard rules: S03 safety authority must not depend on S05 AI; S04 is gateway interfaces not an in-device hospital DB; S06 compile ≠ transport qualification; high-risk therapy products need ADR-0007 independent safety path.

## Sixteen subsystems

See master spec §5 and `docs/architecture/subsystems/`. Interface map: `docs/architecture/INTERFACE_INVENTORY_V4.md`. Product catalogue: `docs/architecture/PRODUCT_APPLICATION_CATALOGUE_V4.md`.

## Traceability

- Requirements: `docs/release/REQUIREMENTS_REGISTER.csv` (+ README)  
- Gates G1–G10: `docs/release/RELEASE_GATE_CHECKLIST.md`  
- Milestones: `docs/release/VERSION_MILESTONE_MAP_V4.md`  
- Gap to 4.0.0: `docs/release/GAP_TO_4_0_0.md`  
- Monday review: `docs/release/MONDAY_ARCHITECTURE_REVIEW.md`

**Resume rule:** firmware/board/tooling changes must cite a `requirement_id`.

## Historical v0.1 note (superseded as “current”)

v0.1 described early boot logging, profile selection, event queue, measurement type, and AI stub. That content is obsolete as a maturity statement; use the master spec and register instead.

