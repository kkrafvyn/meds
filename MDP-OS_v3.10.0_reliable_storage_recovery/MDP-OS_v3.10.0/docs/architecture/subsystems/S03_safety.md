# S03 — Safety and alarm management

**Subsystem ID:** S03  
**Requirement prefix:** SAFE-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S03 (Safety and alarm management) as defined for MDP-OS 4.0.

## Capabilities

- Independent safety supervisor
- Independent alarm hardware path
- HW watchdog + external supervisor
- Safe-state management
- Fault detection/isolation
- Fault-tolerant services
- Redundant sensor inputs
- Alarm prioritization/escalation
- Alarm ack + event history
- Power-failure safety
- Brownout/controlled shutdown
- Startup self-tests
- Continuous diagnostics
- Safety interlocks
- Actuator command validation
- Output feedback verification
- Fault injection framework

## Dependencies

S01, S11, S13; must not depend on S05 for authority

## Existing interfaces (v3.14.0)

`mdp_safety*.h, mdp_alarm*.h, mdp_safe_state.h, mdp_watchdog_zephyr.h, mdp_power_recovery.h, mdp_health.h`

## Maturity (v3.14.0)

scaffolded / partial host_tested

## Acceptance tests

Host: safe-state/alarm tests. Lab: watchdog/fault injection. High-risk apps: ADR-0007.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `SAFE-`.
