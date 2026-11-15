# S01 — Core and HAL

**Subsystem ID:** S01  
**Requirement prefix:** CORE-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S01 (Core and HAL) as defined for MDP-OS 4.0.

## Capabilities

- HAL contract
- Unified driver framework
- Device discovery/registration
- Peripheral resource manager
- Thread/scheduling policy
- Memory ownership controls
- Interrupt management policy
- IPC / messaging
- Service lifecycle
- Hardware capability detection
- Board configuration profiles
- Runtime feature/dependency management
- Standardized error codes/diagnostics
- Platform API versioning

## Dependencies

Zephyr kernel, board DTS

## Existing interfaces (v3.14.0)

`mdp_board.h, mdp_pinmux.h, mdp_event.h, mdp_profile.h, boards/board_matrix.json`

## Maturity (v3.14.0)

scaffolded / partial host_tested

## Acceptance tests

Host: board status/pinmux tests. Lab: claimed board boot.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `CORE-`.
