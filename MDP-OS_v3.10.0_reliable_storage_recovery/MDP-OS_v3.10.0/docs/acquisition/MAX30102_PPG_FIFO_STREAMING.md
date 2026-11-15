# MAX30102 PPG FIFO streaming backend (v3.3.0)

## Implemented path

`mdp_max30102_stream` is an opt-in P01-profile backend that drains the MAX30102 FIFO in thread context and publishes RED/IR frames through `mdp_acq_stream`. It is bounded to 32 frames per call and uses static scratch storage (no heap allocation). The caller must schedule `mdp_max30102_stream_drain()` periodically from a thread.

Each frame is four `uint16_t` words: RED low 16 bits, RED high 2 bits, IR low 16 bits, IR high 2 bits. This preserves the complete 18-bit sensor values. `block.sample_count` counts 16-bit words, not optical frames; divide by four to obtain frame count.

The backend reads FIFO write/read pointers and overflow counter, reads up to the configured frame limit from FIFO_DATA, and reports overflow in block flags and cumulative counters. It does not calculate SpO2 or heart rate.

## Timing limitations

The timestamp callback is sampled after the I2C FIFO read. The backend estimates the first sample timestamp by subtracting `(frame_count - 1) / configured_sample_rate` from that host timestamp. This is a software estimate, not a hardware-captured sample timestamp. The configured sample rate must match the actual MAX30102 SpO2 configuration. Polling intervals, I2C latency and scheduler jitter can cause FIFO overflow; the overflow counter is surfaced rather than hidden.

## Integration constraints

- Use the same I2C controller and 7-bit address as the configured MAX30102 node (normally 0x57; verify the actual module).
- Initialize the sensor configuration before starting the MDP stream. The upstream Zephyr sensor driver may also access the device; application code must serialize fetches and FIFO drains and must not run concurrent reads against the same sensor.
- Provide two stream buffers with capacity of at least `4 * max_frames_per_drain` uint16_t words each.
- Provide ISR/thread-safe stream lock hooks; this backend itself is thread-context only.
- The static scratch arrays mean only one active MAX30102 stream instance is supported in this implementation.
- No interrupt pin, watermark routing, timer capture, DMA, board build or physical test is included.

## Verification boundary

This is a source-level engineering backend. A target build, I2C transaction verification, FIFO rollover test, sample-loss/jitter measurement, optical fixture validation and physiological algorithm validation remain outstanding. No clinical accuracy or regulatory claim is made.
