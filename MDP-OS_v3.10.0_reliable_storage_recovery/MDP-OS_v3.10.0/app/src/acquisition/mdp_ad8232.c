#include <errno.h>
#include <limits.h>
#include <string.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include "mdp/mdp_ad8232.h"

static int configure_lead_off(const struct gpio_dt_spec *spec)
{
    if (spec == NULL || spec->port == NULL) {
        return 0;
    }
    if (!device_is_ready(spec->port)) {
        return -ENODEV;
    }
    return gpio_pin_configure_dt(spec, GPIO_INPUT);
}

static int read_lead_off(const struct gpio_dt_spec *spec, uint32_t flag,
                         uint32_t *flags)
{
    int value;

    if (spec == NULL || spec->port == NULL) {
        return 0;
    }
    value = gpio_pin_get_dt(spec);
    if (value < 0) {
        return value;
    }
    if (value != 0) {
        *flags |= flag;
    }
    return 0;
}

int mdp_ad8232_init(struct mdp_ad8232_context *context,
                    const struct mdp_ad8232_config *config)
{
    int rc;

    if (context == NULL || config == NULL || config->adc_device == NULL ||
        config->adc_resolution == 0U || config->adc_resolution > 16U ||
        config->adc_channel.channel_id != config->adc_channel_id ||
        config->sample_interval_us == 0U) {
        return -EINVAL;
    }
    if (!device_is_ready(config->adc_device)) {
        return -ENODEV;
    }

    memset(context, 0, sizeof(*context));
    rc = adc_channel_setup(config->adc_device, &config->adc_channel);
    if (rc != 0) {
        return rc;
    }
    rc = configure_lead_off(config->lead_off_positive);
    if (rc != 0) {
        return rc;
    }
    rc = configure_lead_off(config->lead_off_negative);
    if (rc != 0) {
        return rc;
    }

    context->config = *config;
    context->initialized = true;
    return 0;
}

int mdp_ad8232_read_block(struct mdp_ad8232_context *context,
                          struct mdp_ad8232_block *block)
{
    struct adc_sequence_options options;
    struct adc_sequence sequence;
    uint64_t completed_us;
    uint32_t flags = MDP_AD8232_BLOCK_TIMESTAMP_ESTIMATED;
    uint32_t max_code;
    int rc;

    if (context == NULL || block == NULL || !context->initialized ||
        block->samples == NULL || block->capacity == 0U ||
        block->capacity > MDP_AD8232_BLOCK_MAX_SAMPLES ||
        block->capacity > ((size_t)UINT16_MAX + 1U)) {
        return -EINVAL;
    }

    block->sample_count = 0U;
    block->flags = 0U;
    memset(&options, 0, sizeof(options));
    memset(&sequence, 0, sizeof(sequence));
    options.extra_samplings = (uint16_t)(block->capacity - 1U);
    options.interval_us = context->config.sample_interval_us;
    sequence.options = &options;
    sequence.channels = BIT(context->config.adc_channel_id);
    sequence.buffer = block->samples;
    sequence.buffer_size = block->capacity * sizeof(block->samples[0]);
    sequence.resolution = context->config.adc_resolution;

    /* Zephyr's ADC driver owns the actual conversion schedule. A driver may
     * reject interval sampling or add latency; this adapter never fabricates
     * a hardware trigger or DMA guarantee. */
    rc = adc_read(context->config.adc_device, &sequence);
    if (rc != 0) {
        if (context->read_errors != UINT32_MAX) {
            ++context->read_errors;
        }
        return rc;
    }

    rc = read_lead_off(context->config.lead_off_positive,
                       MDP_AD8232_BLOCK_LEAD_OFF_POSITIVE, &flags);
    if (rc == 0) {
        rc = read_lead_off(context->config.lead_off_negative,
                           MDP_AD8232_BLOCK_LEAD_OFF_NEGATIVE, &flags);
    }
    if (rc != 0) {
        if (context->read_errors != UINT32_MAX) {
            ++context->read_errors;
        }
        return rc;
    }

    max_code = (context->config.adc_resolution == 16U)
                   ? UINT16_MAX
                   : ((1U << context->config.adc_resolution) - 1U);
    for (size_t i = 0U; i < block->capacity; ++i) {
        if (block->samples[i] == 0U || block->samples[i] >= max_code) {
            flags |= MDP_AD8232_BLOCK_ADC_RAIL;
            break;
        }
    }

    completed_us = k_cyc_to_us_floor64(k_cycle_get_64());
    block->sample_count = block->capacity;
    block->sequence = context->next_sequence++;
    block->first_sample_timestamp_us = completed_us -
        ((uint64_t)(block->capacity - 1U) * context->config.sample_interval_us);
    block->flags = flags;
    return 0;
}
