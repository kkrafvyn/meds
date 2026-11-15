# S08 — Device management

**Subsystem ID:** S08  
**Requirement prefix:** DEVMGMT-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S08 (Device management) as defined for MDP-OS 4.0.

## Capabilities

- Device registration
- Configuration profiles
- Remote diagnostics
- Fleet health monitoring
- Firmware inventory
- Remote update management
- Maintenance schedules
- Calibration schedules
- Service mode
- Factory reset/recovery
- Usage statistics
- Fault history
- Repair records
- Serial-number integration
- HW revision identification
- Decommissioning

## Dependencies

S10, S12, S13, S06

## Existing interfaces (v3.14.0)

`mdp_fleet_rdm.h, mdp_provisioning.h, mdp_production_trace.h, mdp_factory_diagnostics.h, mdp_ota_lifecycle.h`

## Maturity (v3.14.0)

scaffolded

## Acceptance tests

Host: fleet auth gate/provisioning. Lab: factory station dry-run.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `DEVMGMT-`.
