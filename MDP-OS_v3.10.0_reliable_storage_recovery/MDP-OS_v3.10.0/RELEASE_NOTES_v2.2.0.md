# MDP-OS v2.2.0 — display and sensor framework foundations

This release advances the display and sensor architecture without claiming physical qualification.

## Included
- Per-display renderer backend contexts remain isolated by display ID.
- Versioned touch-calibration persistence adapter API.
- Multiple physical sensor instances of the same family, with instance-specific read, status and stream control.
- Bus-agnostic read-only sensor identity probe API for board-owned SPI, I3C, UART, ADC, 1-Wire and custom adapters.
- Host regression tests for multi-instance sensor access and a generic SPI identity callback.

## Limitations
- A board must still provide actual bus transactions, identity-safe probe implementations and sensor drivers.
- No vendor-specific DMA/GPU path is qualified.
- No display-local LVGL renderer is instantiated automatically; product code must register and manage each renderer.
- Touch calibration is only persistent when a board registers an NVM adapter.
- Independent alarm hardware, high-rate ECG/PPG acquisition, cross-board builds and physical safety validation remain open.

See `docs/V2.2.0_DISPLAY_SENSOR_FOUNDATION.md` for API behavior and remaining work. This is an engineering development package, not a medical device release and not for patient use.
