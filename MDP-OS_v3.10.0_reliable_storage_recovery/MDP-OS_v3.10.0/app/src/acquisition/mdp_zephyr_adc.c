#include <errno.h>
#include <limits.h>
#include <string.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/sys/util.h>

#include "mdp/mdp_zephyr_adc.h"

int mdp_zephyr_adc_init(struct mdp_zephyr_adc_context *context,
                        const struct mdp_zephyr_adc_config *config)
{
    int rc;

    if (context == NULL || config == NULL || config->device == NULL ||
        config->resolution == 0U || config->resolution > 16U ||
        config->channel_cfg.channel_id != config->channel_id) {
        return -EINVAL;
    }

    memset(context, 0, sizeof(*context));
    if (!device_is_ready(config->device)) {
        return -ENODEV;
    }

    rc = adc_channel_setup(config->device, &config->channel_cfg);
    if (rc != 0) {
        return rc;
    }

    context->config = *config;
    context->initialized = true;
    return 0;
}

int mdp_zephyr_adc_read_block(struct mdp_zephyr_adc_context *context,
                              struct mdp_zephyr_adc_block *block)
{
    struct adc_sequence sequence;
    struct adc_sequence_options options;
    int rc;

    if (context == NULL || block == NULL || !context->initialized ||
        block->samples == NULL || block->capacity == 0U ||
        block->capacity > ((size_t)UINT16_MAX + 1U)) {
        return -EINVAL;
    }

    block->count = 0U;
    memset(&sequence, 0, sizeof(sequence));
    memset(&options, 0, sizeof(options));
    options.extra_samplings = (uint16_t)(block->capacity - 1U);
    sequence.options = &options;
    sequence.channels = BIT(context->config.channel_id);
    sequence.buffer = block->samples;
    sequence.buffer_size = block->capacity * sizeof(block->samples[0]);
    sequence.resolution = context->config.resolution;

    /* Zephyr ADC drivers own the conversion timing. This API does not claim
     * deterministic high-rate ECG/PPG sampling or DMA operation. */
    rc = adc_read(context->config.device, &sequence);
    if (rc != 0) {
        return rc;
    }

    block->count = block->capacity;
    return 0;
}
