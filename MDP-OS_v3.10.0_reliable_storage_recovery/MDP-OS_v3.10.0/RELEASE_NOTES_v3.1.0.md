# MDP-OS v3.1.0 — Streaming acquisition and DMA foundations

## Implemented
- Added a fixed-memory, two-buffer acquisition stream manager for `uint16_t` sample blocks.
- Added explicit `FREE -> FILLING -> READY -> PROCESSING -> FREE` ownership transitions.
- Added a backend contract for real peripheral/DMA start, stop and optional recovery operations.
- Added ISR-callable DMA completion and buffer-claim paths, with caller-supplied IRQ-safe lock/unlock hooks and an ISR-safe ready notification hook.
- Added per-block sequence number, first-sample timestamp, sample count and quality flags.
- Added sequence-gap detection, partial-block marking, overrun/drop counters and invalid-transition accounting.
- Added optional post-DMA cache invalidation and caller-specified buffer alignment validation.
- Kept memory caller-owned and statically allocated; the stream manager performs no heap allocation.

## Important boundaries
- This is a portable streaming ownership/handoff framework, not a DMA driver or hardware-trigger implementation.
- A backend must connect a real MCU peripheral/DMA engine, provide correct interrupt and timing behavior, and obey the buffer ownership contract.
- Buffers are `uint16_t` sample arrays. The caller/backend remains responsible for DMA-accessible memory placement, cache-line sizing, MPU/cache policy and any stronger alignment required by a specific SoC.
- Lock/unlock hooks are mandatory and must be safe in every context in which claim/completion APIs are called. The ready notification hook must also be ISR-safe.
- No ECG/PPG front-end driver, calibrated sampling-rate guarantee, Zephyr board build, physical DMA test, clinical validation or regulatory qualification is claimed by this release.

## Verification
- Source-level compiler checks and a host-side state-machine smoke test were run for this release.
- Archive integrity was checked after packaging.
- Full Zephyr builds, cross-board builds, stress/fault-injection tests and physical hardware qualification remain in the final verification phase.
