# MDP-OS v3.5.0 — Secondary Alarm-Path Supervision

## Added
- Secondary alarm-path supervisor API with heartbeat deadline monitoring.
- Latched fault states for stale/missing supervisor heartbeat, primary alarm-output
  failure, and optional secondary-output feedback failure.
- Dedicated fallback annunciator callback, status reporting, and explicit recovery.
- Recovery is deliberately manual: faults are not silently cleared when the
  primary path appears healthy again.

## Safety and integration limits
- The supervisor is software executing on the main MCU. It is **not** an
  independent safety controller and cannot guarantee annunciation after MCU,
  clock, power, or common-cause failure.
- A second GPIO on the same MCU is only output-path redundancy. A genuinely
  independent alarm path requires separately powered/supervised hardware or a
  dedicated safety controller, with an appropriate electrical design.
- The board callback must drive a dedicated fallback annunciator and must be
  bounded/non-blocking. The optional feedback callback must report real output
  circuit feedback, not merely echo the requested GPIO state.
- The caller must run `mdp_alarm_supervisor_poll()` periodically and feed it the
  result of `mdp_alarm_output_error_get()`. A missed poll cannot be detected by
  this software module itself.
- No board-specific fallback pins are assigned: exact carrier wiring and alarm
  transducer selection are not established in this release.

## Verification status
- Source-level strict GCC compilation and a host state-machine smoke test are
  performed for this release.
- No Zephyr board build, electrical output test, watchdog fault-injection test,
  acoustic/visual alarm performance test, or medical-device validation is claimed.
