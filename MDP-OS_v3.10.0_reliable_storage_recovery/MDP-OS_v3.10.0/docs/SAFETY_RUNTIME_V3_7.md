# Safety Runtime Integration — v3.7.0

## Runtime sequence

1. `mdp_safety_runtime_init()` initializes the software safety registry and registers the main application loop as a required task.
2. If the board declares `mdp-fallback-alarm`, the GPIO adapter and secondary alarm supervisor are initialized.
3. If the board declares `watchdog0`, the Zephyr watchdog adapter attempts to install and start the watchdog using `CONFIG_MDP_SAFETY_WATCHDOG_TIMEOUT_MS`.
4. The main application calls `mdp_safety_runtime_application_heartbeat()` after each completed event-loop iteration.
5. A dedicated supervisor thread runs every `CONFIG_MDP_SAFETY_RUNTIME_POLL_MS`, evaluates registered alarms, checks the secondary alarm supervisor and feeds the watchdog only if the required task heartbeat is fresh.

## Devicetree contract

The product/board Devicetree must provide aliases only after the physical schematic and pin routing have been reviewed. The GPIO aliases must resolve to nodes with a `gpios` property accepted by `GPIO_DT_SPEC_GET`.

```dts
/ {
    aliases {
        mdp-fallback-alarm = &mdp_fallback_alarm;
        /* Optional physical output feedback circuit. */
        mdp-alarm-feedback = &mdp_alarm_feedback;
        /* Optional board watchdog device alias. */
        watchdog0 = &wdt0;
    };
};
```

The labels above are placeholders, not existing P01 pin assignments. A board must define the referenced nodes and binding-compatible GPIO specifications. Do not copy this fragment without reconciling it with the actual board DTS, carrier schematic, output driver and feedback circuit.

## Configuration

- `CONFIG_MDP_SAFETY_RUNTIME_POLL_MS`: supervisor period; default 250 ms.
- `CONFIG_MDP_SAFETY_MAIN_HEARTBEAT_MS`: maximum age of the required main-loop heartbeat; default 3000 ms.
- `CONFIG_MDP_SAFETY_WATCHDOG_TIMEOUT_MS`: requested watchdog timeout; default 10000 ms.

The board watchdog driver may impose different supported timeout windows. Startup errors are logged and the watchdog is not treated as ready if installation/setup fails.

## Important limitations

- Main-loop heartbeat proves only that the main loop reached the heartbeat call. It does not prove sensor acquisition, signal quality, alarm correctness or end-to-end clinical function.
- The fallback GPIO and watchdog may share the same MCU, power rail, clock and firmware. They are not independent safety hardware.
- The supervisor thread can itself be starved or blocked by higher-priority work. Scheduler behaviour and thread priority require target-specific analysis.
- No automatic fault recovery is performed. The supervisor's explicit recovery API remains subject to system-level authorization and product risk controls.
- Board builds, physical reset tests, output-feedback circuit tests, fault injection, EMC/electrical safety and clinical/regulatory validation remain outstanding.
