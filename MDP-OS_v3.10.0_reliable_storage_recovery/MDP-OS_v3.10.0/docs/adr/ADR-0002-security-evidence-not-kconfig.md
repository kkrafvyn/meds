# ADR-0002 — Security evidence is not inferred from Kconfig

## Status

Accepted

## Context

Enabling `CONFIG_BOOTLOADER_MCUBOOT`, PSA, or related Kconfig options does not prove that secure boot, flash encryption, debug lock, or credential protection are active on a device.

## Decision

- `mdp_security_assess()` and production policy consume `mdp_security_evidence` obtained from board/boot providers.
- Evidence must never be inferred solely from Kconfig or compile-time feature flags.
- Missing evidence under production policy fails closed (`BLOCKED`).
- Development policy may report `DEGRADED` without claiming security readiness.

## Consequences

- Board ports must register evidence providers before production images.
- Host tests use explicit fake evidence; they do not simulate hardware trust.
- Release gate G4 requires negative tests and lab evidence for hardware claims.
