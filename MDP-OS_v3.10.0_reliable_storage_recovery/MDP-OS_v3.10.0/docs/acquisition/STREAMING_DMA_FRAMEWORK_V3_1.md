# Streaming acquisition and DMA framework (v3.1.0)

## Purpose

`mdp_acquisition_stream` supplies fixed-memory ownership and handoff for high-rate sample blocks. It is deliberately separate from `mdp_zephyr_adc`, whose current implementation performs bounded synchronous ADC reads. The stream manager does not start a peripheral, configure a timer, allocate DMA descriptors or guarantee a sample rate.

## Ownership protocol

Each of two caller-owned `uint16_t` buffers moves through:

`FREE -> FILLING -> READY -> PROCESSING -> FREE`

- The backend calls `mdp_acq_stream_claim_dma()` before programming a DMA destination.
- On confirmed peripheral completion, the backend calls `mdp_acq_stream_dma_complete()` with the buffer index, actual sample count, monotonically advancing block sequence and timestamp of the first sample.
- A worker calls `mdp_acq_stream_acquire_ready()` and processes the returned immutable block.
- The worker calls `mdp_acq_stream_release()` only after it has finished reading the buffer.
- The backend may then claim the released buffer for another DMA transfer.

Do not let DMA write to a `READY` or `PROCESSING` buffer. Do not release a buffer while a consumer still references it. A backend that cannot stop DMA before buffers are reclaimed must provide its own quiescence protocol before calling stream stop/recovery.

## Concurrency and memory contract

- `lock` and `unlock` hooks are required. They must implement a critical section suitable for every calling context, including ISR context if the backend calls claim/complete there. A thread mutex is not suitable for ISR use.
- `notify_ready_from_isr` must be an ISR-safe primitive (for example, a Zephyr ISR-safe semaphore/work notification strategy). It must not perform lengthy processing.
- Buffers are arrays of `uint16_t`; provide two distinct DMA-accessible regions. The API checks the requested power-of-two alignment but cannot prove DMA reachability or cache-line correctness.
- `cache_invalidate` is called for the completed byte range before the block becomes visible to the consumer. The backend/platform must choose alignment and cache policy compatible with its cache-line requirements; invalidate operations must not discard unrelated dirty data sharing a cache line.
- The API performs no heap allocation. The caller owns buffer lifetime for the entire stream lifetime.
- Timestamp units are microseconds and represent the first sample in the block, not ISR arrival time unless that is the best timestamp the hardware can provide.

## Error and loss behavior

- No available `FREE` buffer returns `-ENOBUFS`, increments overrun/drop counters and marks the next published block with `MDP_ACQ_STREAM_BLOCK_OVERRUN`.
- Non-contiguous block sequence numbers mark `MDP_ACQ_STREAM_BLOCK_SEQUENCE_GAP`.
- A block shorter than configured capacity is marked `MDP_ACQ_STREAM_BLOCK_PARTIAL`.
- Invalid ownership transitions return `-EPROTO` and increment the invalid-transition counter.
- Counters saturate at `UINT32_MAX`; they do not wrap silently.

## Backend responsibilities

A hardware backend must implement actual ADC/SPI/I2C sensor peripheral triggering, DMA setup/rearm, interrupt acknowledgement, error detection and stop/quiescence. It must claim a slot before handing its address to DMA and report completion only after DMA has stopped writing that slot. It must define how sequence numbers and first-sample timestamps are generated. `recover` is optional and must restore the peripheral to a known idle state before `start` is called again.

This generic layer is not evidence of hardware-triggered sampling, DMA operation, ECG/PPG acquisition, deterministic timing or medical-device performance. Those require a concrete SoC/backend, front-end selection, target build and physical measurements.
