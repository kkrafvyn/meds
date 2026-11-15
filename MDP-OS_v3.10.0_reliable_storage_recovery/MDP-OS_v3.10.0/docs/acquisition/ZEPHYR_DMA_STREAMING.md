# Zephyr DMA streaming adapter

`mdp_zephyr_dma_stream` is an optional one-block-at-a-time peripheral-to-memory
adapter over Zephyr's generic DMA API. Enable it with `app/prj_dma_stream.conf`
only on a target whose DMA controller and peripheral request routing are known.

## What it does

- Configures a single peripheral-to-memory DMA block using a fixed peripheral
  register address and a caller-owned `uint16_t` destination buffer.
- Starts DMA before enabling the peripheral request source, avoiding a request
  arriving before the destination transfer is armed.
- Publishes a completed block to `mdp_acq_stream` from the DMA completion
  callback and reports DMA errors for thread-context recovery.
- Provides an explicit `arm_next()` operation so the consumer can release a
  completed slot before the next block is armed.

## What the board provider must supply

1. A ready Zephyr DMA controller and a valid channel.
2. The SoC/controller-specific `dma_slot` request selector.
3. The peripheral data-register address and transfer width supported by that
   peripheral/DMA pair.
4. `arm_peripheral()` that configures/enables the actual sampling trigger for
   exactly the requested number of samples, and `disarm_peripheral()` that
   stops it. The trigger source, timer, ADC sequencer and request routing are
   hardware-specific and are not configured by this generic adapter.
5. A timer/peripheral-captured first-sample timestamp callback. It is called
   from the DMA completion callback and therefore must be ISR-safe; it must
   return a timestamp latched for the first sample, not the callback time.
6. DMA-capable, correctly aligned buffers and cache maintenance policy. The
   MDP stream cache-invalidate hook runs before a completed block is published.

The adapter transfers 16-bit samples only. It uses a one-block DMA transfer,
not a circular or linked-list DMA mode. The application must call
`mdp_zephyr_dma_stream_arm_next()` from thread context after consuming/releasing
a block. This explicit handoff avoids assuming that every DMA controller
supports safe reconfiguration from its interrupt callback.

## Limitations

- No board-specific DMA slot, ADC trigger, timer, or pin routing is selected by
  this module. A generic DMA API device alone is not proof that a peripheral
  can issue requests to it.
- The sample-period field is descriptive metadata; this adapter does not
  generate or verify a sampling clock.
- The first-sample timestamp must be captured by the peripheral/timer provider.
  Callback-time timestamps are not a substitute.
- No DMA controller has been built, flashed or exercised on physical hardware
  as part of this source increment. No ECG/PPG accuracy, timing determinism,
  safety or clinical claim is made.
- On a DMA error, the affected slot remains owned by the stream until the
  stream is stopped/recovered; consumers must not read it as a completed block.

See Zephyr's DMA API documentation and the exact SoC DMA/peripheral reference
manual before enabling this adapter on a product target.
