# MDP-OS v3.8.0 — Persistent calibration recovery

- Added a Zephyr NVS-backed calibration provider for the existing versioned per-instance calibration service.
- Added bounded calibration slots with alternating copies, revision selection, envelope CRC and recovery to a prior valid record when the newest copy is damaged.
- Integrated provider registration into startup when the optional NVS backend is configured.
- Added a host test for the calibration service provider contract and record integrity.

NVS remains opt-in and requires a board-validated `storage_partition`. No Zephyr board build, flash power-cut test, physical sensor calibration, metrological verification, clinical validation or regulatory qualification is claimed. See `docs/PERSISTENT_CALIBRATION_V3_8.md`.
