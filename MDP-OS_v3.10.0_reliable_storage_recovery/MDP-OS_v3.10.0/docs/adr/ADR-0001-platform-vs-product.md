# ADR-0001 — Platform vs product application

## Status

Accepted

## Context

MDP-OS must support many medical IoT products without becoming many unrelated operating systems. Each product remains a separately controlled device application with its own safety, security, regulatory, and validation evidence.

## Decision

- MDP-OS provides the shared operating foundation: board abstraction, services, security/safety contracts, connectivity managers, AI interfaces, and profile frameworks.
- Each medical product implements a separately controlled application on top of MDP-OS with its own hardware configuration, safety profile, security posture, compliance path, and validation evidence.
- Platform releases may claim platform capability readiness only. Product clinical/regulatory claims are never inherited automatically from a platform version bump.

## Consequences

- Requirements and evidence are traced separately for platform (`SEC-*`, `SAFE-*`, …) and product packs.
- Product profiles are evidence frameworks, not mere config files.
- Platform APIs must remain stable enough for multiple product lines (see later API freeze).
