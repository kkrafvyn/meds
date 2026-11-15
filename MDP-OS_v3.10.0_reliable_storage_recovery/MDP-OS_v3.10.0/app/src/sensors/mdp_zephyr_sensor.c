#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#include "mdp/mdp_sensor.h"
#include "mdp/mdp_zephyr_sensor.h"

static const struct mdp_zephyr_sensor_channel_map *find_channel_map(
    const struct mdp_zephyr_sensor_context *context,
    enum mdp_sensor_channel channel)
{
    for (size_t i = 0U; i < context->channel_map_count; ++i) {
        if (context->channel_map[i].mdp_channel == channel) {
            return &context->channel_map[i];
        }
    }
    return NULL;
}

static int mdp_zephyr_sensor_init(struct mdp_sensor_device *sensor)
{
    const struct mdp_zephyr_sensor_context *context;

    if (sensor == NULL || sensor->driver_data == NULL) {
        return -EINVAL;
    }

    context = (const struct mdp_zephyr_sensor_context *)sensor->driver_data;
    if (context->zephyr_device == NULL || context->channel_map == NULL ||
        context->channel_map_count == 0U) {
        return -EINVAL;
    }

    return device_is_ready(context->zephyr_device) ? 0 : -ENODEV;
}

static int mdp_zephyr_sensor_read(struct mdp_sensor_device *sensor,
                                  enum mdp_sensor_channel channel,
                                  struct mdp_sensor_sample *sample)
{
    const struct mdp_zephyr_sensor_context *context;
    const struct mdp_zephyr_sensor_channel_map *map;
    struct sensor_value value;
    int rc;

    if (sensor == NULL || sample == NULL || sensor->driver_data == NULL) {
        return -EINVAL;
    }

    context = (const struct mdp_zephyr_sensor_context *)sensor->driver_data;
    map = find_channel_map(context, channel);
    if (map == NULL) {
        return -ENOTSUP;
    }

    /* Both calls are blocking and must be invoked from a thread, never an ISR. */
    rc = sensor_sample_fetch_chan(context->zephyr_device, map->zephyr_channel);
    if (rc != 0) {
        return rc;
    }

    rc = sensor_channel_get(context->zephyr_device, map->zephyr_channel, &value);
    if (rc != 0) {
        return rc;
    }

    sample->unit = map->unit;
    sample->value = (((int64_t)value.val1 * 1000000LL) + (int64_t)value.val2) *
                    (int64_t)((map->value_multiplier == 0) ? 1 : map->value_multiplier);
    sample->decimal_exponent = -6;
    /* A raw sensor read is not automatically a quality-checked vital sign. */
    sample->quality = MDP_QUALITY_UNKNOWN;
    sample->flags = 0U;
    return 0;
}

static int mdp_zephyr_sensor_self_test(struct mdp_sensor_device *sensor)
{
    const struct mdp_zephyr_sensor_context *context;

    if (sensor == NULL || sensor->driver_data == NULL) {
        return -EINVAL;
    }

    context = (const struct mdp_zephyr_sensor_context *)sensor->driver_data;
    return device_is_ready(context->zephyr_device) ? 0 : -ENODEV;
}

const struct mdp_sensor_ops mdp_zephyr_sensor_ops = {
    .init = mdp_zephyr_sensor_init,
    .read = mdp_zephyr_sensor_read,
    .self_test = mdp_zephyr_sensor_self_test,
    .start_stream = NULL,
    .stop_stream = NULL
};
