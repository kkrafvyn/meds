#include <errno.h>
#include <string.h>

#include <zephyr/drivers/i2c.h>

#include "mdp/mdp_max30102_stream.h"

#define MAX30102_REG_FIFO_WR_PTR 0x04U
#define MAX30102_REG_OVF_COUNTER 0x05U
#define MAX30102_REG_FIFO_RD_PTR 0x06U
#define MAX30102_REG_FIFO_DATA 0x07U
#define MAX30102_REG_MODE_CONFIG 0x09U
#define MAX30102_FIFO_RESET_MASK 0x1FU
#define MAX30102_FIFO_SAMPLE_BYTES 6U

static uint8_t fifo_bytes[MDP_MAX30102_MAX_DRAIN_FRAMES * MAX30102_FIFO_SAMPLE_BYTES];
static uint16_t encoded_words[MDP_MAX30102_MAX_DRAIN_FRAMES * MDP_MAX30102_WORDS_PER_FRAME];

static int read_reg(struct mdp_max30102_stream *ctx, uint8_t reg, uint8_t *value)
{
    return i2c_burst_read(ctx->config.i2c_device, ctx->config.i2c_address,
                          reg, value, 1U);
}

static int write_reg(struct mdp_max30102_stream *ctx, uint8_t reg, uint8_t value)
{
    uint8_t data[2] = { reg, value };
    return i2c_write(ctx->config.i2c_device, data, sizeof(data),
                     ctx->config.i2c_address);
}

static int reset_fifo(struct mdp_max30102_stream *ctx)
{
    int rc = write_reg(ctx, MAX30102_REG_FIFO_WR_PTR, 0U);
    if (rc == 0) rc = write_reg(ctx, MAX30102_REG_OVF_COUNTER, 0U);
    if (rc == 0) rc = write_reg(ctx, MAX30102_REG_FIFO_RD_PTR, 0U);
    return rc;
}

static int backend_start(void *context, struct mdp_acq_stream *stream)
{
    struct mdp_max30102_stream *ctx = context;
    int rc;
    if (ctx == NULL || stream == NULL || !ctx->initialized) return -EINVAL;
    rc = reset_fifo(ctx);
    if (rc != 0) { ++ctx->i2c_errors; return rc; }
    ctx->stream = stream;
    ctx->next_sequence = 0U;
    ctx->running = true;
    return 0;
}

static int backend_stop(void *context)
{
    struct mdp_max30102_stream *ctx = context;
    if (ctx == NULL || !ctx->initialized) return -EINVAL;
    ctx->running = false;
    ctx->stream = NULL;
    return 0;
}

static int backend_recover(void *context)
{
    struct mdp_max30102_stream *ctx = context;
    if (ctx == NULL || !ctx->initialized) return -EINVAL;
    return reset_fifo(ctx);
}

int mdp_max30102_stream_init(struct mdp_max30102_stream *ctx,
                             const struct mdp_max30102_stream_config *config)
{
    if (ctx == NULL || config == NULL || config->i2c_device == NULL ||
        config->i2c_address > 0x7FU || config->sample_rate_hz == 0U ||
        config->max_frames_per_drain == 0U ||
        config->max_frames_per_drain > MDP_MAX30102_MAX_DRAIN_FRAMES ||
        config->timestamp_now_us == NULL) return -EINVAL;
    if (!device_is_ready(config->i2c_device)) return -ENODEV;
    memset(ctx, 0, sizeof(*ctx));
    ctx->config = *config;
    ctx->initialized = true;
    return 0;
}

int mdp_max30102_stream_get_backend(struct mdp_max30102_stream *ctx,
                                    struct mdp_acq_stream_backend *backend)
{
    if (ctx == NULL || backend == NULL || !ctx->initialized) return -EINVAL;
    backend->start = backend_start;
    backend->stop = backend_stop;
    backend->recover = backend_recover;
    backend->context = ctx;
    return 0;
}

int mdp_max30102_stream_drain(struct mdp_max30102_stream *ctx)
{
    uint8_t wr = 0U, rd = 0U, ovf = 0U, frames, buffer_index;
    void *destination = NULL;
    size_t capacity = 0U, words;
    uint64_t now, first_timestamp;
    uint32_t flags = 0U;
    int rc;

    if (ctx == NULL || !ctx->initialized || !ctx->running || ctx->stream == NULL)
        return -EPIPE;

    rc = read_reg(ctx, MAX30102_REG_FIFO_WR_PTR, &wr);
    if (rc == 0) rc = read_reg(ctx, MAX30102_REG_FIFO_RD_PTR, &rd);
    if (rc == 0) rc = read_reg(ctx, MAX30102_REG_OVF_COUNTER, &ovf);
    if (rc != 0) { ++ctx->i2c_errors; return rc; }

    wr &= MAX30102_FIFO_RESET_MASK;
    rd &= MAX30102_FIFO_RESET_MASK;
    ovf &= MAX30102_FIFO_RESET_MASK;
    if (ovf != 0U) {
        ctx->fifo_overflows += ovf;
        ctx->dropped_frames += ovf;
        flags |= MDP_MAX30102_BLOCK_OVERRUN | MDP_ACQ_STREAM_BLOCK_OVERRUN;
    }
    frames = (uint8_t)((wr - rd) & MAX30102_FIFO_RESET_MASK);
    if (frames == 0U) return -EAGAIN;
    if (frames > ctx->config.max_frames_per_drain)
        frames = ctx->config.max_frames_per_drain;

    rc = mdp_acq_stream_claim_dma(ctx->stream, &buffer_index,
                                  &destination, &capacity);
    if (rc != 0) {
        ctx->dropped_frames += frames;
        return rc;
    }
    words = (size_t)frames * MDP_MAX30102_WORDS_PER_FRAME;
    if (words > capacity) {
        (void)mdp_acq_stream_release(ctx->stream, buffer_index);
        return -ENOSPC;
    }

    rc = i2c_burst_read(ctx->config.i2c_device, ctx->config.i2c_address,
                        MAX30102_REG_FIFO_DATA, fifo_bytes,
                        (size_t)frames * MAX30102_FIFO_SAMPLE_BYTES);
    if (rc != 0) {
        ++ctx->i2c_errors;
        /* Release the slot without publishing uninitialized or partial data. */
        (void)mdp_acq_stream_cancel_dma(ctx->stream, buffer_index);
        return rc;
    }

    for (uint8_t i = 0U; i < frames; ++i) {
        const uint8_t *raw = &fifo_bytes[(size_t)i * MAX30102_FIFO_SAMPLE_BYTES];
        uint32_t red = (((uint32_t)raw[0] << 16) |
                        ((uint32_t)raw[1] << 8) | raw[2]) & 0x3FFFFU;
        uint32_t ir = (((uint32_t)raw[3] << 16) |
                       ((uint32_t)raw[4] << 8) | raw[5]) & 0x3FFFFU;
        encoded_words[(size_t)i * 4U] = (uint16_t)(red & 0xFFFFU);
        encoded_words[(size_t)i * 4U + 1U] = (uint16_t)(red >> 16);
        encoded_words[(size_t)i * 4U + 2U] = (uint16_t)(ir & 0xFFFFU);
        encoded_words[(size_t)i * 4U + 3U] = (uint16_t)(ir >> 16);
    }
    memcpy(destination, encoded_words, words * sizeof(uint16_t));
    now = ctx->config.timestamp_now_us(ctx->config.timestamp_context);
    first_timestamp = now - (((uint64_t)(frames - 1U) * 1000000ULL) /
                             ctx->config.sample_rate_hz);
    rc = mdp_acq_stream_dma_complete(ctx->stream, buffer_index, words,
                                      ctx->next_sequence++, first_timestamp, flags);
    if (rc != 0) {
        (void)mdp_acq_stream_release(ctx->stream, buffer_index);
        return rc;
    }
    return (int)frames;
}

void mdp_max30102_stream_get_stats(const struct mdp_max30102_stream *ctx,
                                   uint32_t *overflows, uint32_t *dropped,
                                   uint32_t *i2c_errors)
{
    if (ctx == NULL || !ctx->initialized) return;
    if (overflows != NULL) *overflows = ctx->fifo_overflows;
    if (dropped != NULL) *dropped = ctx->dropped_frames;
    if (i2c_errors != NULL) *i2c_errors = ctx->i2c_errors;
}
