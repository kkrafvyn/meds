# MDP-OS v3.2.0 — Zephyr DMA streaming adapter

## Implemented
- Added an optional one-block peripheral-to-memory streaming adapter using Zephyr's generic DMA controller API.
- Added a bounded 16-bit transfer configuration with fixed peripheral source address, incrementing destination buffer, controller-specific request slot, burst and priority settings.
- Arms the DMA channel before enabling the peripheral request source to avoid an early request arriving before the destination is ready.
- Publishes completed blocks through the v3.1.0 acquisition stream ownership manager from the DMA completion callback.
- Adds explicit thread-context `arm_next()` handoff, DMA error reporting, stop/disarm and recovery hooks.
- Makes the integration opt-in through `CONFIG_MDP_ZEPHYR_DMA_STREAM` and `app/prj_dma_stream.conf`.
- Documents the required board-owned DMA request routing, peripheral trigger, timer timestamp, memory alignment and cache policy.

## Important boundaries
- This is a generic Zephyr DMA API adapter, not a universal ADC driver or a selected vendor-specific DMA implementation.
- The board provider must supply the real DMA controller/channel, peripheral request slot, register address, and a peripheral trigger implementation that produces exactly the requested sample count.
- The adapter does not configure ADC conversion timing, timer triggering, analog front ends, or deterministic sampling cadence.
- It transfers 16-bit samples using one-shot blocks. It does not enable circular DMA or linked-list chaining; the application rearms in thread context after releasing a buffer.
- The first-sample timestamp callback must return a hardware/timer-captured timestamp and is invoked in DMA callback context; it must be ISR-safe.
- DMA-capable memory placement, cache-line sizing, MPU/cache policy and exact SoC-specific constraints remain board responsibilities.
- No exact board DMA backend has been built, flashed or tested on physical hardware in this release. No ECG/PPG timing, clinical accuracy, safety or regulatory claim is made.

## Verification
- Strict GCC C11 syntax check with `-Wall -Wextra -Werror` against local Zephyr API stubs passed.
- ZIP archive integrity check passed after packaging.
- This is not a Zephyr SDK build, target link, DMA peripheral test, timing benchmark or physical qualification.

See `docs/acquisition/ZEPHYR_DMA_STREAMING.md`.
