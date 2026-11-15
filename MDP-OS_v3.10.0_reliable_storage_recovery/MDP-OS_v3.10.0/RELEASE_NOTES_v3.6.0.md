# MDP-OS v3.6.0 — Zephyr GPIO Fallback Alarm Adapter

## Added
- Zephyr GPIO adapter for a dedicated fallback alarm output.
- Optional physical healthy-feedback GPIO input with Devicetree polarity support.
- Device readiness checks, output/input configuration and error propagation.
- No board pin numbers or aliases are guessed; the carrier's wiring must supply
  the GPIO specifications.

## Integration boundary
- The GPIO adapter provides an output path and optional readback. It does not
  prove that the buzzer/LED is audible/visible or that the signal reaches the
  patient; physical transducer and circuit verification are still required.
- A second GPIO on the same MCU is not independent of MCU, clock, power or
  firmware failure. A truly independent alarm controller requires separate
  control/power/fault architecture.
- If no feedback GPIO is supplied, feedback checking is unavailable; the
  supervisor still detects software heartbeat and primary-output errors.

## Verification status
- Strict GCC syntax compilation and a host smoke test of the supervisor
  state machine are performed. The GPIO adapter is checked against local Zephyr
  API stubs only.
- No Zephyr board build, GPIO electrical test, alarm transducer test, acoustic
  level test, fault-injection campaign, or clinical/regulatory validation is
  claimed.
