#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#include "mdp/mdp_event.h"
#include "mdp/mdp_sensor.h"
#include "mdp/mdp_sensor_discovery.h"

struct device test_dt_device = { .ready = true };
struct device test_dt_device_i2c1 = { .ready = true };
int test_sensor_fetch_result;
int test_sensor_get_result;
struct sensor_value test_sensor_value = { .val1 = 12345, .val2 = 0 };
static struct mdp_sensor_i2c_probe registered_probes[CONFIG_MDP_SENSOR_MAX_PROBES];
static size_t registered_probe_count;

int mdp_sensor_discovery_init(void)
{
    registered_probe_count = 0U;
    return 0;
}

int mdp_sensor_discovery_register_i2c_probe(
    const struct mdp_sensor_i2c_probe *probe)
{
    assert(registered_probe_count < CONFIG_MDP_SENSOR_MAX_PROBES);
    registered_probes[registered_probe_count++] = *probe;
    return 0;
}

int mdp_event_publish(enum mdp_event_type type, int32_t detail, k_timeout_t timeout)
{
    (void)type;
    (void)detail;
    (void)timeout;
    return 0;
}

int mdp_board_sensors_register(void);

int main(void)
{
    struct mdp_sensor_sample sample;
    struct mdp_sensor_status status;
    const struct mdp_sensor_requirement streaming_requirement = {
        .id = MDP_SENSOR_ID_MAX30102,
        .name = "MAX30102 PPG stream",
        .required = true,
        .requires_streaming = true
    };

    assert(mdp_sensor_discovery_init() == 0);
    assert(mdp_sensor_manager_init() == 0);
    assert(mdp_board_sensors_register() == 0);
    assert(registered_probe_count == 20U);
    {
        size_t i2c0_count = 0U;
        size_t i2c1_count = 0U;
        for (size_t i = 0U; i < registered_probe_count; ++i) {
            if (registered_probes[i].i2c_controller == &test_dt_device) {
                ++i2c0_count;
            } else if (registered_probes[i].i2c_controller ==
                       &test_dt_device_i2c1) {
                ++i2c1_count;
            }
        }
        assert(i2c0_count == 10U);
        assert(i2c1_count == 10U);
    }
    assert(mdp_sensor_count() == 1U);
    assert(mdp_sensor_initialize_all() == 0);
    assert(mdp_sensor_get_status(MDP_SENSOR_ID_MAX30102, &status) == 0);
    assert(status.state == MDP_SENSOR_STATE_READY);

    assert(mdp_sensor_read(MDP_SENSOR_ID_MAX30102,
                           MDP_SENSOR_CHAN_RAW_RED,
                           &sample,
                           K_NO_WAIT) == 0);
    assert(sample.sensor_id == MDP_SENSOR_ID_MAX30102);
    assert(sample.channel == MDP_SENSOR_CHAN_RAW_RED);
    assert(sample.unit == MDP_UNIT_COUNT);
    assert(sample.value == 12345000000LL);
    assert(sample.quality == MDP_QUALITY_UNKNOWN);

    assert(mdp_sensor_read(MDP_SENSOR_ID_MAX30102,
                           MDP_SENSOR_CHAN_RAW_IR,
                           &sample,
                           K_NO_WAIT) == 0);
    assert(sample.channel == MDP_SENSOR_CHAN_RAW_IR);

    /* Scalar fetch/get support must not be mistaken for stream support. */
    assert(mdp_sensor_check_requirements(&streaming_requirement, 1U) == -ENODEV);

    test_sensor_fetch_result = -EIO;
    assert(mdp_sensor_read(MDP_SENSOR_ID_MAX30102,
                           MDP_SENSOR_CHAN_RAW_RED,
                           &sample,
                           K_NO_WAIT) == -EIO);
    assert(mdp_sensor_get_status(MDP_SENSOR_ID_MAX30102, &status) == 0);
    assert(status.state == MDP_SENSOR_STATE_DEGRADED);

    puts("MDP-OS MAX30102 registration host tests: PASS");
    return 0;
}
