# MDP-OS v3.7.0 — Safety Runtime and Alarm/Watchdog Lifecycle Integration

## Added
- Added `mdp_safety_runtime`, a periodic Zephyr thread that evaluates the alarm manager, supervises the fallback alarm path and conditionally services a hardware watchdog.
- Registered the main application loop as a required safety task with a bounded heartbeat deadline.
- Main-loop heartbeats are emitted after each completed event-loop iteration; a blocked or stalled main loop therefore stops authorizing watchdog feeds.
- The fallback alarm supervisor receives the application heartbeat and checks primary alarm-output errors on each supervision pass.
- Optional hardware discovery uses explicit Devicetree aliases: `mdp-fallback-alarm` (node with `gpios`), `mdp-alarm-feedback` (optional node with `gpios`) and `watchdog0`.
- Added Kconfig controls for supervisor polling interval, main-loop heartbeat deadline and watchdog timeout.

## Safety behaviour and boundaries
- The watchdog is fed only when all registered required software heartbeats are fresh. A failed heartbeat withholds feeding and allows the configured hardware watchdog to reset the SoC.
- The fallback alarm is asserted on a stale application heartbeat, primary alarm output error or failed optional feedback check. Faults remain latched until explicit recovery through the supervisor API.
- The safety thread and main application execute on the same MCU. This is not independent hardware supervision and cannot guarantee annunciation after total MCU, clock, power or GPIO failure.
- If the board does not provide the named Devicetree aliases, the corresponding hardware function remains unavailable and is reported in logs. No pin numbers or watchdog instances are inferred.
- The main event wait was reduced to one second so it can meet the default three-second heartbeat deadline under normal operation. Long blocking work in the main loop must be moved to managed threads or bounded accordingly.

## Verification status
- Source-level integration and host-stub syntax checks are performed for the new runtime module.
- No Zephyr SDK/board build, watchdog reset test, GPIO circuit test, fallback annunciator test, scheduler stress test, hardware fault-injection campaign, clinical validation or regulatory qualification is claimed.
