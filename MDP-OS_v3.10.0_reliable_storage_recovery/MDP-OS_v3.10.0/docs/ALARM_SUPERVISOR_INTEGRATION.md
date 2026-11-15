# Secondary alarm-path supervisor integration

The supervisor detects three software-visible fault classes: expired supervisor
heartbeat, an error reported by the primary alarm output service, and failed
optional feedback from the secondary annunciator circuit. It latches the first
fault and requests the fallback annunciator. It does not auto-clear the fault.

## Integration sequence

1. Implement `mdp_alarm_supervisor_ops.set_fallback` for the board's fallback
   annunciator. The callback must be bounded and non-blocking.
2. If hardware feedback exists, implement `feedback_ok` from a physical
   monitor/feedback pin or independent circuit status. Do not return success
   merely because a GPIO write succeeded.
3. Initialize the primary alarm service and supervisor with a heartbeat timeout
   appropriate to the supervisor thread's scheduling budget.
4. Have a dedicated supervisor thread call `mdp_alarm_supervisor_heartbeat(now)`
   and `mdp_alarm_supervisor_poll(now, mdp_alarm_output_error_get())` at a
   bounded cadence using a monotonic clock.
5. Treat any latched fault or non-zero supervisor return as a service condition.
   Recovery must be explicit and only after the cause is investigated.

## Independence boundary

This module is a software monitor on the same MCU. It is not a safety-certified
watchdog or independent alarm controller. A second output pin does not provide
independence from MCU reset, firmware lockup, clock failure, shared power loss,
or shared wiring faults. Product hardware must define the required independent
power, control, feedback, transducer, and failure-detection architecture.

## Zephyr GPIO adapter

Use `mdp_alarm_supervisor_gpio_init()` with a Devicetree-derived
`gpio_dt_spec` for the fallback output and, where available, a second spec for
physical healthy feedback. Configure the feedback polarity in Devicetree so a
logical `1` means the fallback output circuit reports healthy. When feedback is
omitted, the adapter cannot detect open-circuit transducer failures; the
supervisor still monitors heartbeat and primary output service errors.
