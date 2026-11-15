#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#include "mdp/mdp_zephyr_sensor.h"

int test_sensor_fetch_result;
int test_sensor_get_result;
struct sensor_value test_sensor_value;

int main(void)
{
    static struct device zephyr_dev = { .ready = true };
    static const struct mdp_zephyr_sensor_channel_map map[] = {
        { .mdp_channel = MDP_SENSOR_CHAN_RAW_RED,
          .zephyr_channel = SENSOR_CHAN_RED,
          .unit = MDP_UNIT_COUNT,
          .value_multiplier = 1 },
        { .mdp_channel = MDP_SENSOR_CHAN_RAW_IR,
          .zephyr_channel = SENSOR_CHAN_IR,
          .unit = MDP_UNIT_COUNT,
          .value_multiplier = 1 }
    };
    static const struct mdp_zephyr_sensor_context context = {
        .zephyr_device = &zephyr_dev,
        .channel_map = map,
        .channel_map_count = 2U
    };
    struct mdp_sensor_device sensor = {
        .id = MDP_SENSOR_ID_MAX30102,
        .name = "test MAX30102 bridge",
        .channel_mask = MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED) |
                        MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_IR),
        .ops = &mdp_zephyr_sensor_ops,
        .driver_data = (void *)&context
    };
    struct mdp_sensor_sample sample;

    assert(mdp_zephyr_sensor_ops.init(&sensor) == 0);

    test_sensor_value.val1 = 97;
    test_sensor_value.val2 = 500000;
    assert(mdp_zephyr_sensor_ops.read(&sensor, MDP_SENSOR_CHAN_RAW_RED, &sample) == 0);
    assert(sample.value == 97500000LL);
    assert(sample.decimal_exponent == -6);
    assert(sample.unit == MDP_UNIT_COUNT);
    assert(sample.quality == MDP_QUALITY_UNKNOWN);

    assert(mdp_zephyr_sensor_ops.read(&sensor, MDP_SENSOR_CHAN_ECG_RAW, &sample) == -ENOTSUP);
    test_sensor_fetch_result = -EIO;
    assert(mdp_zephyr_sensor_ops.read(&sensor, MDP_SENSOR_CHAN_RAW_IR, &sample) == -EIO);
    test_sensor_fetch_result = 0;
    test_sensor_get_result = -EIO;
    assert(mdp_zephyr_sensor_ops.read(&sensor, MDP_SENSOR_CHAN_RAW_IR, &sample) == -EIO);

    zephyr_dev.ready = false;
    assert(mdp_zephyr_sensor_ops.init(&sensor) == -ENODEV);

    puts("MDP-OS Zephyr sensor adapter host tests: PASS");
    return 0;
}
