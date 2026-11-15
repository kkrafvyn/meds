#ifndef MDP_ZEPHYR_SENSOR_H_
#define MDP_ZEPHYR_SENSOR_H_

#include <stddef.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#include "mdp/mdp_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Adapter for sensors that implement Zephyr's standard sensor API.
 * High-rate ECG/PPG/audio acquisition should normally use a streaming driver,
 * not repeated blocking sensor_sample_fetch_chan() calls.
 */
struct mdp_zephyr_sensor_channel_map {
    enum mdp_sensor_channel mdp_channel;
    enum sensor_channel zephyr_channel;
    enum mdp_unit unit;
    /* Multiplies Zephyr fixed-point values before MDP normalization.
     * Example: Zephyr SENSOR_CHAN_PRESS is kPa; use 1000 for MDP Pa. */
    int32_t value_multiplier;
};

struct mdp_zephyr_sensor_context {
    const struct device *zephyr_device;
    const struct mdp_zephyr_sensor_channel_map *channel_map;
    size_t channel_map_count;
};

extern const struct mdp_sensor_ops mdp_zephyr_sensor_ops;

#ifdef __cplusplus
}
#endif

#endif /* MDP_ZEPHYR_SENSOR_H_ */
