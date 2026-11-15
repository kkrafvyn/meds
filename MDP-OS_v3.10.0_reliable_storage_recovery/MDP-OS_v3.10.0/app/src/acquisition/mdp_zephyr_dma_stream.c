#include <errno.h>
#include <limits.h>
#include <string.h>

#include <zephyr/drivers/dma.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/util.h>

#include "mdp/mdp_zephyr_dma_stream.h"

static void mdp_dma_callback(const struct device *dev, void *user_data,
                             uint32_t channel, int status);

static int configure_transfer(struct mdp_zephyr_dma_stream *ctx, void *destination,
                              size_t sample_count)
{
    uintptr_t destination_address = (uintptr_t)destination;
    size_t transfer_bytes = sample_count * sizeof(uint16_t);

#ifndef CONFIG_DMA_64BIT
    if (ctx->config.peripheral_address > UINT32_MAX || destination_address > UINT32_MAX) {
        return -ERANGE;
    }
#endif
    if (transfer_bytes > UINT32_MAX || transfer_bytes == 0U) {
        return -EOVERFLOW;
    }

    memset(&ctx->block, 0, sizeof(ctx->block));
    memset(&ctx->dma_config, 0, sizeof(ctx->dma_config));

#ifdef CONFIG_DMA_64BIT
    ctx->block.source_address = (uint64_t)ctx->config.peripheral_address;
    ctx->block.dest_address = (uint64_t)destination_address;
#else
    ctx->block.source_address = (uint32_t)ctx->config.peripheral_address;
    ctx->block.dest_address = (uint32_t)destination_address;
#endif
    ctx->block.block_size = (uint32_t)transfer_bytes;
    ctx->block.source_addr_adj = DMA_ADDR_ADJ_NO_CHANGE;
    ctx->block.dest_addr_adj = DMA_ADDR_ADJ_INCREMENT;

    ctx->dma_config.dma_slot = ctx->config.dma_slot;
    ctx->dma_config.channel_direction = PERIPHERAL_TO_MEMORY;
    ctx->dma_config.complete_callback_en = 1U;
    ctx->dma_config.error_callback_dis = 0U;
    ctx->dma_config.channel_priority = ctx->config.channel_priority;
    ctx->dma_config.source_data_size = sizeof(uint16_t);
    ctx->dma_config.dest_data_size = sizeof(uint16_t);
    ctx->dma_config.source_burst_length = ctx->config.burst_length_bytes;
    ctx->dma_config.dest_burst_length = ctx->config.burst_length_bytes;
    ctx->dma_config.block_count = 1U;
    ctx->dma_config.head_block = &ctx->block;
    ctx->dma_config.user_data = ctx;
    ctx->dma_config.dma_callback = mdp_dma_callback;
    return 0;
}

static void mdp_dma_callback(const struct device *dev, void *user_data,
                             uint32_t channel, int status)
{
    struct mdp_zephyr_dma_stream *ctx = user_data;
    uint64_t timestamp;
    int rc;

    ARG_UNUSED(dev);
    ARG_UNUSED(channel);
    if (ctx == NULL || !atomic_cas(&ctx->transfer_active, 1, 0)) {
        return;
    }
    if (status != DMA_STATUS_COMPLETE) {
        atomic_set(&ctx->transfer_error, status < 0 ? status : -EIO);
        return;
    }

    timestamp = ctx->config.timestamp_first_sample_us(ctx->config.peripheral_context);
    rc = mdp_acq_stream_dma_complete(ctx->stream, ctx->active_buffer_index,
                                     ctx->config.sample_count, ctx->next_sequence,
                                     timestamp, 0U);
    if (rc != 0) {
        atomic_set(&ctx->transfer_error, rc);
        return;
    }
    ++ctx->next_sequence;
}

static int arm_transfer(struct mdp_zephyr_dma_stream *ctx)
{
    uint8_t index;
    void *buffer;
    size_t capacity;
    int rc;

    if (!ctx->initialized || ctx->stream == NULL) {
        return -EINVAL;
    }
    if (atomic_get(&ctx->transfer_active) != 0) {
        return -EBUSY;
    }
    if (atomic_get(&ctx->transfer_error) != 0) {
        return atomic_get(&ctx->transfer_error);
    }

    rc = mdp_acq_stream_claim_dma(ctx->stream, &index, &buffer, &capacity);
    if (rc != 0) {
        return rc;
    }
    if (ctx->config.sample_count > capacity) {
        atomic_set(&ctx->transfer_error, -ENOSPC);
        return -ENOSPC;
    }

    rc = configure_transfer(ctx, buffer, ctx->config.sample_count);
    if (rc != 0) {
        atomic_set(&ctx->transfer_error, rc);
        return rc;
    }
    ctx->active_buffer_index = index;
    atomic_set(&ctx->transfer_active, 1);
    rc = dma_config(ctx->config.dma_device, ctx->config.dma_channel, &ctx->dma_config);
    if (rc == 0) {
        rc = dma_start(ctx->config.dma_device, ctx->config.dma_channel);
    }
    if (rc == 0) {
        /* DMA is live before the peripheral is allowed to emit requests. */
        rc = ctx->config.arm_peripheral(ctx->config.peripheral_context,
                                        ctx->config.sample_count);
    }
    if (rc != 0) {
        (void)ctx->config.disarm_peripheral(ctx->config.peripheral_context);
        (void)dma_stop(ctx->config.dma_device, ctx->config.dma_channel);
        atomic_set(&ctx->transfer_active, 0);
        atomic_set(&ctx->transfer_error, rc);
    }
    return rc;
}

static int backend_start(void *context, struct mdp_acq_stream *stream)
{
    struct mdp_zephyr_dma_stream *ctx = context;
    if (ctx == NULL || stream == NULL) {
        return -EINVAL;
    }
    ctx->stream = stream;
    ctx->next_sequence = 0U;
    atomic_set(&ctx->transfer_error, 0);
    atomic_set(&ctx->transfer_active, 0);
    return arm_transfer(ctx);
}

static int backend_stop(void *context)
{
    struct mdp_zephyr_dma_stream *ctx = context;
    int peripheral_rc;
    int dma_rc;

    if (ctx == NULL || !ctx->initialized) {
        return -EINVAL;
    }
    peripheral_rc = ctx->config.disarm_peripheral(ctx->config.peripheral_context);
    dma_rc = dma_stop(ctx->config.dma_device, ctx->config.dma_channel);
    atomic_set(&ctx->transfer_active, 0);
    return peripheral_rc != 0 ? peripheral_rc : dma_rc;
}

static int backend_recover(void *context)
{
    struct mdp_zephyr_dma_stream *ctx = context;
    if (ctx == NULL || !ctx->initialized) {
        return -EINVAL;
    }
    atomic_set(&ctx->transfer_error, 0);
    atomic_set(&ctx->transfer_active, 0);
    return 0;
}

int mdp_zephyr_dma_stream_init(struct mdp_zephyr_dma_stream *ctx,
                               const struct mdp_zephyr_dma_stream_config *config)
{
    if (ctx == NULL || config == NULL || config->dma_device == NULL ||
        config->peripheral_address == 0U || config->sample_count == 0U ||
        config->sample_count > MDP_ACQ_STREAM_MAX_CAPACITY ||
        config->dma_slot > UINT8_MAX || config->channel_priority > 15U ||
        config->burst_length_bytes < sizeof(uint16_t) ||
        config->burst_length_bytes > UINT16_MAX ||
        config->arm_peripheral == NULL || config->disarm_peripheral == NULL ||
        config->timestamp_first_sample_us == NULL) {
        return -EINVAL;
    }
    if (!device_is_ready(config->dma_device)) {
        return -ENODEV;
    }
    memset(ctx, 0, sizeof(*ctx));
    ctx->config = *config;
    ctx->initialized = true;
    return 0;
}

int mdp_zephyr_dma_stream_get_backend(struct mdp_zephyr_dma_stream *ctx,
                                     struct mdp_acq_stream_backend *backend)
{
    if (ctx == NULL || backend == NULL || !ctx->initialized) {
        return -EINVAL;
    }
    backend->start = backend_start;
    backend->stop = backend_stop;
    backend->recover = backend_recover;
    backend->context = ctx;
    return 0;
}

int mdp_zephyr_dma_stream_arm_next(struct mdp_zephyr_dma_stream *ctx)
{
    if (ctx == NULL || !ctx->initialized || ctx->stream == NULL) {
        return -EINVAL;
    }
    return arm_transfer(ctx);
}

int mdp_zephyr_dma_stream_last_error(const struct mdp_zephyr_dma_stream *ctx)
{
    if (ctx == NULL || !ctx->initialized) {
        return -EINVAL;
    }
    return atomic_get(&ctx->transfer_error);
}
