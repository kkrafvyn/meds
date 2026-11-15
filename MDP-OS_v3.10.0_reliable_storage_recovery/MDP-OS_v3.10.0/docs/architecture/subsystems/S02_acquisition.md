# S02 — Acquisition and signal processing

**Subsystem ID:** S02  
**Requirement prefix:** ACQ-  
**Master spec:** [MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md](../MDP_OS_4_0_MASTER_ENGINEERING_SPEC.md)

## Purpose

Platform subsystem S02 (Acquisition and signal processing) as defined for MDP-OS 4.0.

## Capabilities

- Multi-channel sync acquisition
- Hardware-triggered sampling
- DMA pipelines
- Timestamp synchronization
- Calibration/recalibration hooks
- Sensor fusion interface
- Signal-quality assessment
- Motion-artifact detection
- Missing-sample detection
- Filtering/conditioning
- Measurement validity
- Configurable sampling rates
- Waveform buffering/streaming
- Acquisition integrity monitoring
- Sensor disconnection detection

## Dependencies

S01, S12, sensors

## Existing interfaces (v3.14.0)

`mdp_acquisition*.h, mdp_stream.h, mdp_zephyr_dma_stream.h, mdp_dsp.h, mdp_sensor*.h, mdp_calibration.h, mdp_sensor_plausibility.h`

## Maturity (v3.14.0)

scaffolded / partial host_tested

## Acceptance tests

Host: stream/calibration/plausibility. Lab: DMA timing on target.

## Non-goals

Product clinical clearance is not conferred by this subsystem existing. See ADR-0001 and register status rules.

## Related requirements

See `docs/release/REQUIREMENTS_REGISTER.csv` rows with prefix `ACQ-`.
