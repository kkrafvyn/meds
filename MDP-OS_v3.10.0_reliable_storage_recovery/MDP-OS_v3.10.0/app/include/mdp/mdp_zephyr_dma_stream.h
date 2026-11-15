#ifndef MDP_ZEPHYR_DMA_STREAM_H_
#define MDP_ZEPHYR_DMA_STREAM_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/dma.h>
#include <zephyr/sys/atomic.h>

#include "mdp/mdp_acquisition_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One-shot peripheral-to-memory DMA adapter for Zephyr's generic DMA API.
 * It transfers one bounded block per arm operation. The ADC/SPI/I2S/etc.
 * peripheral must be configured separately to generate exactly sample_count
 * requests, and the board provider must supply its hardware-specific DMA slot.
 * This adapter does not configure ADC conversion cadence or timer triggering.
 */
struct mdp_zephyr_dma_stream_config {
    const struct device *dma_device;
    uint32_t dma_channel;
    uint32_t dma_slot;             /* Controller/SoC-specific request selector. */
    uintptr_t peripheral_address; /* Fixed source register address. */
    size_t sample_count;           /* uint16_t samples per completed block. */
    uint32_t burst_length_bytes;
    uint32_t channel_priority;
    int (*arm_peripheral)(void *context, size_t sample_count);
    int (*disarm_peripheral)(void *context);
    /* Must return the peripheral/timer-captured timestamp for the first sample; ISR-safe. */
    uint64_t (*timestamp_first_sample_us)(void *context);
    void *peripheral_context;
};

struct mdp_zephyr_dma_stream {
    struct mdp_zephyr_dma_stream_config config;
    struct mdp_acq_stream *stream;
    struct dma_block_config block;
    struct dma_config dma_config;
    atomic_t transfer_active;
    atomic_t transfer_error;
    uint8_t active_buffer_index;
    uint32_t next_sequence;
    bool initialized;
};

int mdp_zephyr_dma_stream_init(struct mdp_zephyr_dma_stream *context,
                               const struct mdp_zephyr_dma_stream_config *config);
/* Returns a backend descriptor suitable for mdp_acq_stream_init(). */
int mdp_zephyr_dma_stream_get_backend(struct mdp_zephyr_dma_stream *context,
                                     struct mdp_acq_stream_backend *backend);
/* Arm the next DMA block. Call from thread context after consuming/releasing a block. */
int mdp_zephyr_dma_stream_arm_next(struct mdp_zephyr_dma_stream *context);
/* Last DMA callback error (zero means no recorded error). */
int mdp_zephyr_dma_stream_last_error(const struct mdp_zephyr_dma_stream *context);

#ifdef __cplusplus
}
#endif
#endif /* MDP_ZEPHYR_DMA_STREAM_H_ */
