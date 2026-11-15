# MDP-OS v2.9.0 — Acquisition handoff and sensor health

## Added
- Fixed-capacity, allocation-free acquisition ring buffer for raw samples; explicit caller-serialized/IRQ-safe locking contract; drop-newest overflow policy and saturating drop counter.
- Sensor health monitor for monotonic timestamps, sequence continuity, missed-sample accounting, stale timeout detection and invalid sequence rejection.
- CMake registration for both modules.

## Boundaries
- These are generic acquisition infrastructure modules, not ADC/DMA or ECG/PPG device drivers. A target must supply the sampling driver, monotonic clock, synchronization, interrupt/workqueue handoff and sensor-specific electrical configuration.
- No medical sampling rates, diagnostic algorithms, clinical units or alarm thresholds are asserted.
- The generic sensor-health module passed strict host syntax checking. The acquisition-buffer module was not independently compiled because its public header includes Zephyr-dependent sensor declarations; a Zephyr SDK build is still required. No board build, physical acquisition, performance benchmark or clinical validation is claimed.
