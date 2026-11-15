# MDP-OS v2.1.0 release notes

Baseline: v2.0.0 multi-display/waveform/alarm UI package.

## Added in this increment

- `mdp_display_write_all()` attempts a frame write on every registered display and
  reports whether at least one target accepted it. Each display keeps its own backend.
- DMA and accelerated render backends must now declare a provider callback; DMA backends
  must also declare buffer alignment. Cache maintenance remains explicit.
- Per-channel waveform calibration records carry raw zero, rational gain, engineering
  offset/unit and calibration revision. The calibrated renderer requires a valid record
  and explicit engineering display bounds; no per-window normalization is performed.
- Alarm manager now exposes the latest error from the independent visual/audible output
  callbacks through `mdp_alarm_output_error_get()`.
- Display remediation document specifies LVGL per-panel contexts, vendor DMA/GPU provider
  contracts, clinical measurement requirements, independent alarm hardware and usability
  qualification.

## Still not delivered / not qualified

- No vendor-specific DMA/GPU implementation is included or qualified.
- No universal LVGL multi-context implementation is claimed; boards must register each
  display driver/context and provide independent draw buffers/flush callbacks.
- Calibration records are RAM-resident in this increment; product integration must bind
  them to versioned, protected persistent storage.
- Waveform engineering conversion is a framework feature, not evidence of traceable
  calibration, diagnostic accuracy, lead-off detection or clinical validation.
- Alarm manager callback error reporting does not replace a hardware-supervised alarm
  circuit, independent power path, watchdog or fault-injection testing.
- Touch affine calibration remains runtime state; persistent binding and multi-controller
  identity management remain board/product integration tasks.
- No Zephyr build, target flashing, physical hardware verification, EMC/electrical test,
  IEC 62366 usability study or clinical evaluation is claimed in this increment.
