# ADR-0005 — AI is non-authoritative for safety-critical control

## Status

Accepted

## Context

Embedded AI can assist monitoring and diagnostics but must not become the sole path for alarms, protective control, or therapy actuation.

## Decision

- AI outputs are advisory only.
- AI must never clear, suppress, or override alarm/fail-safe logic.
- AI must never directly command therapy actuators (for example infusion rates).
- Model deployment requires integrity verification and rollback to last-good.
- Unavailable, low-confidence, invalid, or timed-out inference must fall back safely without changing safety state toward a less protective mode.

## Consequences

- Alarm and safety APIs remain independent of AI backends.
- Host tests prove AI fault does not clear alarms.
- Product validation is required for each deployed model.
