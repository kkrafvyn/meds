# MDP-OS v3.0.0 — Product integration candidate foundations

## Added
- `mdp_zephyr_adc`: Zephyr ADC channel setup and bounded multi-sample block reads using the standard ADC API.
- Caller-owned sample buffers; no allocation in the adapter.
- Resolution and channel validation, device readiness checks, explicit driver error propagation, and block count reporting.
- CMake registration for the adapter.

## Integration boundaries
- This is a synchronous ADC transport adapter, not a deterministic ECG/PPG acquisition engine.
- Conversion cadence and timing are controlled by the selected Zephyr ADC driver; no DMA or hardware-triggered sampling guarantee is made.
- Board-specific ADC channel configuration, analog front ends, input protection, reference accuracy, anti-alias filtering, timestamping, calibration and signal processing remain target/product responsibilities.
- The adapter must be called from a thread context, not an ISR. A target needing high-rate medical sampling should implement a timer/hardware-triggered DMA backend with explicit buffer ownership and overrun handling.

## Verification status
- Source and archive structure checks only. No Zephyr SDK build, board compilation, ADC hardware test, sampling-rate benchmark, electrical safety test or clinical validation is claimed.
