# S11 — Power management

**Subsystem ID:** S11  
**Requirement prefix:** PWR-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S11 (Power management) as defined for MDP-OS 4.0.

## Capabilities

- PMIC integration
- Battery fuel-gauge integration
- Brownout detection
- Controlled shutdown
- Power-state policies
- Energy budgeting
- Power-failure coordination

## Dependencies

S01, coordinates S03/S09/S10

## Existing interfaces (v3.14.0)

`mdp_power_recovery.h, mdp_display_power.h`

## Maturity (v3.14.0)

scaffolded

## Acceptance tests

Host: recovery checklist. Lab: brownout/shutdown on board.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `PWR-`.
