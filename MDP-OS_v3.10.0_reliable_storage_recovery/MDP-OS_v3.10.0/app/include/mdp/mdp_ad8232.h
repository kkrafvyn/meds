#ifndef MDP_AD8232_H_
#define MDP_AD8232_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_AD8232_BLOCK_MAX_SAMPLES 1024U

enum mdp_ad8232_block_flag {
    MDP_AD8232_BLOCK_NONE = 0U,
    MDP_AD8232_BLOCK_LEAD_OFF_POSITIVE = 1U << 0,
    MDP_AD8232_BLOCK_LEAD_OFF_NEGATIVE = 1U << 1,
    MDP_AD8232_BLOCK_ADC_RAIL = 1U << 2,
    MDP_AD8232_BLOCK_TIMESTAMP_ESTIMATED = 1U << 3
};

/* AD8232 is an analog ECG front-end, not a digital sensor. This adapter
 * samples its OUTPUT through a Zephyr ADC channel. Sampling cadence is
 * requested through adc_sequence_options.interval_us; the selected ADC
 * driver determines whether that interval is hardware-timed and supported.
 * This API is thread-only and does not claim DMA or clinical-grade timing.
 */
struct mdp_ad8232_config {
    const struct device *adc_device;
    struct adc_channel_cfg adc_channel;
    uint8_t adc_channel_id;
    uint8_t adc_resolution;
    uint32_t sample_interval_us;
    const struct gpio_dt_spec *lead_off_positive;
    const struct gpio_dt_spec *lead_off_negative;
};

struct mdp_ad8232_context {
    struct mdp_ad8232_config config;
    uint32_t next_sequence;
    uint32_t read_errors;
    bool initialized;
};

struct mdp_ad8232_block {
    uint16_t *samples;
    size_t capacity;
    size_t sample_count;
    uint32_t sequence;
    uint64_t first_sample_timestamp_us;
    uint32_t flags;
};

int mdp_ad8232_init(struct mdp_ad8232_context *context,
                    const struct mdp_ad8232_config *config);
/* Reads a bounded block in thread context. Caller owns the sample memory. */
int mdp_ad8232_read_block(struct mdp_ad8232_context *context,
                          struct mdp_ad8232_block *block);

#ifdef __cplusplus
}
#endif
#endif /* MDP_AD8232_H_ */
