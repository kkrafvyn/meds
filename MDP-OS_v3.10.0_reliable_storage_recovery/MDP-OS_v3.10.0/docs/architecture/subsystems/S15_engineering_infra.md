# S15 — Engineering infrastructure

**Subsystem ID:** S15  
**Requirement prefix:** TOOLS-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S15 (Engineering infrastructure) as defined for MDP-OS 4.0.

## Capabilities

- CLI tools
- Project scaffolding generator
- Board configuration generator
- Device profile generator
- Automated build system
- Firmware packaging
- Firmware signing tools
- Flashing/recovery utilities
- Serial diagnostic console
- Log collection/analysis
- HIL test runner
- Unit/integration framework
- Static analysis
- Memory analysis
- Code coverage
- Reproducible builds
- Dependency vulnerability scanning
- SBOM generation
- Release artifact verification
- Docs/API generation

## Dependencies

repository, CI hosts

## Existing interfaces (v3.14.0)

`scripts/boards/*, scripts/security/*, tests/host/*, tools/`

## Maturity (v3.14.0)

partial scripts + host CTest

## Acceptance tests

Procedure: CI green, signed artifact manifest, SBOM emit.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `TOOLS-`.
