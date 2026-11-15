# ECG/PPG target integration checklist

- [ ] Identify exact analog front-end / optical sensor part and revision.
- [ ] Document electrode/LED/photodiode topology, gain, bias, ADC resolution and reference.
- [ ] Implement target-specific driver and deterministic sampling trigger.
- [ ] Timestamp at acquisition, not after deferred processing.
- [ ] Implement hardware-specific lead-off / sensor-off detection and saturation detection.
- [ ] Establish calibrated raw-to-physical mapping with traceable reference equipment.
- [ ] Define filter coefficients, phase/group delay and startup transient handling.
- [ ] Implement ECG baseline/noise/mains and PPG perfusion/motion quality algorithms separately.
- [ ] Prove bounded buffering, sequence accounting and overload behavior.
- [ ] Verify unit conversion, calibration persistence, power-loss recovery and fault injection.
- [ ] Complete electrical safety, EMC, usability and device-specific clinical/regulatory work.
