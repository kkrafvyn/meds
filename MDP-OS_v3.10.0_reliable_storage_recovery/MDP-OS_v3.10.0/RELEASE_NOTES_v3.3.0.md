# MDP-OS v3.3.0 — MAX30102 PPG FIFO streaming foundation

## Implemented
- Added a bounded MAX30102 FIFO drain backend for the P01 profile.
- Reads FIFO write/read pointers and overflow counter and drains a bounded number of RED/IR frames per call.
- Preserves full 18-bit RED and IR samples using a documented four-word uint16_t frame encoding.
- Publishes completed blocks into the existing MDP acquisition stream ownership manager.
- Adds an explicit stream-buffer cancel operation so failed peripheral reads can release a FILLING slot without publishing invalid samples.
- Tracks FIFO overflow, dropped frames and I2C errors.
- Uses fixed static scratch buffers and no dynamic allocation.
- Adds explicit thread-context polling and timestamp-estimation documentation.

## Boundaries
- Polling backend only; no IRQ/watermark or DMA integration.
- Timestamp is estimated from a post-read host timestamp and configured sample rate, not captured per sample in hardware.
- One active MAX30102 stream instance is supported because scratch storage is static.
- The upstream Zephyr sensor driver and this backend must not perform concurrent FIFO reads.
- No SpO2/heart-rate algorithm, clinical calibration, target build, physical test or regulatory validation is claimed.

## Verification
- Source-level checks and archive integrity checks only. A Zephyr SDK build and physical sensor validation remain required.

See `docs/acquisition/MAX30102_PPG_FIFO_STREAMING.md`.
