# MDP-OS v2.8.0 — Medical acquisition foundations

## Added
- Versioned per-sensor calibration records with instance identity, revision, rational scale, offset, raw limits and CRC-32 integrity check.
- Calibration backend registration and load/atomic-store contract. No concrete NVS provider is claimed by this increment.
- Bounded acquisition conversion with 64-bit intermediate scaling, output-range checks and explicit lead-off, saturation, uncalibrated, out-of-range and sequence-gap flags.
- Quality handling that rejects uncalibrated, disconnected and saturated samples and downgrades samples following a sequence gap.
- ECG/PPG target integration checklist and explicit boundary documentation.

## Not included / not claimed
- No ECG or PPG analog-front-end driver, DMA/ADC timing implementation, lead-off detector or optical signal-quality algorithm.
- No verified physical-unit calibration constants; exact hardware and reference equipment are required.
- Calibration storage is only persistent when a product registers an atomic backend.
- No Zephyr target build, unit/integration test, physical acquisition test, clinical validation or regulatory qualification was performed.
