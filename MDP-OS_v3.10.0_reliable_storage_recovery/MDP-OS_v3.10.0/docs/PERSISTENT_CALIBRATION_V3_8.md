# MDP-OS v3.8.0 — Persistent calibration records

## Implemented

- Connects the existing per-instance calibration service to the optional Zephyr NVS provider.
- Uses 16 bounded, collision-free instance slots; each instance has two alternating NVS IDs.
- Stores a versioned envelope containing the calibration record and an envelope CRC. The record retains its own schema and CRC checks.
- Chooses the highest valid revision on load. A damaged or interrupted newest slot can be bypassed when the previous slot remains valid.
- Uses the existing NVS write ordering: payload is written before metadata, so incomplete writes without committed metadata are ignored by NVS.
- Registers the provider only when `CONFIG_MDP_NVS_BACKEND` is enabled and the board supplies a valid `storage_partition` fixed partition.

## Important constraints

- The 16 slots are a deliberate bounded limit. The backend returns `-ENOSPC` when all are allocated; no slot eviction is performed.
- This is persistence of calibration *records*, not calibration generation, traceability, metrological traceability, or clinical validation.
- The NVS partition geometry and flash endurance must be established for each target. No partition size, offset, erase geometry, or board overlay is guessed or enabled by default.
- NVS CRC and the MDP envelope CRC detect accidental corruption; neither authenticates records against malicious modification.
- Dual-slot recovery is best-effort at the application layer. Power-cut testing on each target is still required.
- Calibration record layout is a versioned binary format. Future incompatible layouts require explicit migration or safe rejection.

## Verification status

Host tests cover the calibration service's provider contract, per-instance lookup, CRC validation and corruption rejection. They do not execute the Zephyr NVS implementation, emulate flash power loss, prove flash endurance, or validate physical sensors.
