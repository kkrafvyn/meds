# MDP-OS v3.4.0 — AD8232 ECG Acquisition Foundation

## Added
- Thread-context AD8232 analog-front-end acquisition adapter using Zephyr ADC.
- Bounded caller-owned sample blocks with configurable ADC channel, resolution and requested inter-sample interval.
- Optional lead-off positive/negative GPIO inputs.
- ADC rail detection, monotonically increasing block sequence numbers and estimated first-sample timestamps.
- P01 profile build-source integration and explicit ESP32-S3 ECG wiring contract.

## Important limitations
- This is an ADC acquisition adapter, not an AD8232 digital bus driver: AD8232 OUT is analog.
- `adc_sequence_options.interval_us` is a requested interval. The selected ADC driver determines support and timing; this code does not guarantee a hardware timer trigger, DMA, deterministic jitter or a particular sample rate.
- Lead-off is sampled after the ADC block and therefore flags the block, not each individual sample.
- The P01 ECG pin routing is deliberately not assigned until the exact carrier/wiring is confirmed. No unverified ADC/GPIO pins are claimed.
- No Zephyr SDK target build, physical AD8232 test, signal-chain characterization, electrical-safety test, calibration, clinical validation or regulatory assessment is claimed.
