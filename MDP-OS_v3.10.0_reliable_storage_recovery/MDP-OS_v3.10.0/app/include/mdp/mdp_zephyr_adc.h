#ifndef MDP_ZEPHYR_ADC_H_
#define MDP_ZEPHYR_ADC_H_

#include <stddef.h>
#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Synchronous Zephyr ADC block reader. Call from a thread, never an ISR.
 * This is a raw-code transport: scaling, calibration, sampling cadence,
 * anti-alias filtering and medical interpretation belong to higher layers.
 */
struct mdp_zephyr_adc_config {
    const struct device *device;
    struct adc_channel_cfg channel_cfg;
    uint8_t channel_id;
    uint8_t resolution;
};

struct mdp_zephyr_adc_context {
    struct mdp_zephyr_adc_config config;
    bool initialized;
};

struct mdp_zephyr_adc_block {
    uint16_t *samples;
    size_t capacity;
    size_t count;
};

int mdp_zephyr_adc_init(struct mdp_zephyr_adc_context *context,
                        const struct mdp_zephyr_adc_config *config);
int mdp_zephyr_adc_read_block(struct mdp_zephyr_adc_context *context,
                              struct mdp_zephyr_adc_block *block);

#ifdef __cplusplus
}
#endif
#endif /* MDP_ZEPHYR_ADC_H_ */
