# S09 — Storage and recovery

**Subsystem ID:** S09  
**Requirement prefix:** STOR-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S09 (Storage and recovery) as defined for MDP-OS 4.0.

## Capabilities

- Unified storage abstraction
- Flash/NVS/external backends
- SD/eMMC support
- Transactional record writing
- Power-loss recovery
- Wear management
- Integrity checksums
- Storage encryption
- Retention policies
- Circular/archival storage
- Capacity monitoring
- Atomic configuration updates
- Record sequencing
- Corruption isolation
- Export/recovery tools

## Dependencies

S01, S10 for encryption where used

## Existing interfaces (v3.14.0)

`mdp_storage.h, mdp_zephyr_nvs.h, mdp_config.h, docs/STORAGE_RECOVERY_V3_10.md`

## Maturity (v3.14.0)

host_tested recovery; lab_required on target

## Acceptance tests

Host: corruption isolation. Lab: power-cut flash tests.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `STOR-`.
