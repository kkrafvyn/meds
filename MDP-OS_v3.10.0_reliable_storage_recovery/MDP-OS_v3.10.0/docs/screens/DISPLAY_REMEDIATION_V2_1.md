# MDP-OS v2.1 display engineering remediation

This release adds concrete interfaces and contracts for the five display limitations
identified after v2.0. It does not claim clinical qualification or board-level DMA/GPU
qualification.

## 1. Independent display contexts and routing

`mdp_display_register_device()` registers each panel as a separate Zephyr display
instance. Every instance owns its own device handle, geometry, pixel format and optional
`mdp_display_render_backend`. Route selection remains independent for status, waveform,
alarm, configuration and debug views. `mdp_display_write_all()` now fans a frame out to
every registered panel, invoking each panel's own backend. Fan-out intentionally requires
a frame geometry/pixel format acceptable to each target; heterogeneous displays should
use per-display renderers and call `mdp_display_write_to()` individually.

For LVGL, each panel must be registered as a display driver with its own draw buffers,
flush callback, resolution, rotation and invalidation lifecycle. A product may use one
LVGL display per panel or a dedicated non-LVGL renderer. Do not assume a single LVGL
screen is automatically mirrored. Share application/model state, not LVGL object trees,
across independent contexts.

## 2. DMA/GPU backend contract

`mdp_display_render_backend` is the hardware integration boundary. DMA backends must
provide `write_region`, declare a power-of-two buffer alignment and return only after the
hardware no longer reads the caller buffer. Cache-coherent targets may omit cache hooks;
non-coherent targets must set `MDP_DISPLAY_BACKEND_CACHE_MAINTENANCE` and provide
`cache_clean`. Accelerated backends without a provider are rejected at registration.
`-ENOTSUP` from a provider selects the Zephyr display driver's ordinary write path.

No vendor DMA/GPU implementation is asserted by this portable layer. Each provider must
be implemented and benchmarked for an exact SoC, memory region, cache policy, display
controller and Zephyr driver. DMA completion/timeout handling, cache invalidation for
readback, bus arbitration and buffer lifetime require target-specific verification.

## 3. Measurement-calibrated waveform rendering

The waveform ring retains raw ADC/AFE samples, sample rate, timestamps, sequence and
quality. A channel may now register an explicit conversion record:

`engineering = (raw - raw_zero) * gain_numerator / gain_denominator + engineering_offset`

The record includes the engineering unit and calibration revision. The calibrated
renderer refuses to draw without a valid record and uses caller-supplied engineering
range limits; it never auto-normalizes the trace. This prevents a visually attractive
trace from concealing changes in physical amplitude. Calibration provenance, uncertainty,
traceability, lead-off state, AFE gain, electrode configuration, anti-aliasing and clinical
performance still need product-specific design and validation. PPG raw optical counts
must not be labelled as SpO2; a validated algorithm and optical calibration are separate.

## 4. Alarm resilience

The alarm manager's independent `set_visual` and `set_audible` callbacks remain outside
the display renderer. `mdp_alarm_output_error_get()` exposes the last output-driver error
so a supervisor can raise a separate fault. The display alarm route is supplementary.
The hardware product must provide an independent audible transducer and visible alarm
indicator, power supervision, watchdog/reset strategy and alarm-output diagnostics where
required by its risk analysis. A display, backlight, LVGL task, GPU or network must never
be the only path for a safety-related alarm. A failed display should not block the alarm
manager or audible/independent indicator.

## 5. Touch calibration, accessibility and validation

The existing calibration structure supports raw range mapping and a bounded Q16.16
affine transform. A product integration must persist the calibration with a version,
board/panel/touch-controller identity and checksum using the platform's protected
configuration store; it must reject records for a different panel or firmware schema.
Calibration should be performed at several targets and checked at independent points.
Input routing should select an explicit `zephyr,touch` chosen node where possible;
otherwise the bridge may observe multiple input devices and the product must disambiguate
them. Layout profiles must define minimum touch target, text scaling, contrast,
non-colour alarm encoding, orientation and language. Human-factors evaluation is
required for each intended user population and use environment.

## Completion / qualification checklist

- [ ] Implement and register exact-board LVGL display contexts or a dedicated renderer.
- [ ] Add target-specific DMA/GPU providers for qualified SoCs; record buffer/cache rules.
- [ ] Calibrate each acquisition chain and define physical units/ranges per product.
- [ ] Connect independent alarm transducer/indicator circuits and supervise their faults.
- [ ] Add persistent, versioned touch calibration storage and multi-input identity mapping.
- [ ] Run display fault, panel disconnect, DMA timeout, stale waveform, touch fault and
      alarm-output fault injection.
- [ ] Complete IEC 62366-1 usability engineering and relevant IEC 60601 alarm/electrical/
      EMC verification as applicable to the intended device.
- [ ] Build and test each exact board/panel/touch combination; no family-wide inference.

These changes are engineering foundations only. No diagnostic trace, alarm system,
medical device or clinical use is certified by this release.
