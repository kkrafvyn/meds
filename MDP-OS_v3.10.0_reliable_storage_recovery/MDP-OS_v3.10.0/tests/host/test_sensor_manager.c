#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_event.h"
#include "mdp/mdp_sensor.h"

static int fake_init(struct mdp_sensor_device *sensor)
{
    (void)sensor;
    return 0;
}

static int fake_read(struct mdp_sensor_device *sensor,
                     enum mdp_sensor_channel channel,
                     struct mdp_sensor_sample *sample)
{
    (void)sensor;
    if (channel == MDP_SENSOR_CHAN_RAW_RED) {
        sample->unit = MDP_UNIT_COUNT;
        sample->quality = MDP_QUALITY_ACCEPTABLE;
        sample->value = 1234;
        sample->decimal_exponent = 0;
        return 0;
    }
    return -EIO;
}

static int fake_self_test(struct mdp_sensor_device *sensor)
{
    (void)sensor;
    return 0;
}

static int fake_start_stream(struct mdp_sensor_device *sensor,
                             enum mdp_sensor_channel channel,
                             uint32_t sample_rate_hz)
{
    (void)sensor;
    return ((channel == MDP_SENSOR_CHAN_RAW_RED && sample_rate_hz == 100U) ||
            (channel == MDP_SENSOR_CHAN_ECG_RAW && sample_rate_hz == 500U)) ? 0 : -EINVAL;
}

static int fake_stop_stream(struct mdp_sensor_device *sensor,
                            enum mdp_sensor_channel channel)
{
    (void)sensor;
    return (channel == MDP_SENSOR_CHAN_RAW_RED ||
            channel == MDP_SENSOR_CHAN_ECG_RAW) ? 0 : -EINVAL;
}

static const struct mdp_sensor_ops fake_ops = {
    .init = fake_init,
    .read = fake_read,
    .self_test = fake_self_test,
    .start_stream = fake_start_stream,
    .stop_stream = fake_stop_stream
};

static const struct mdp_sensor_ops stream_only_ops = {
    .init = fake_init,
    .read = NULL,
    .self_test = fake_self_test,
    .start_stream = fake_start_stream,
    .stop_stream = fake_stop_stream
};

int mdp_event_publish(enum mdp_event_type type, int32_t detail, k_timeout_t timeout)
{
    (void)type;
    (void)detail;
    (void)timeout;
    return 0;
}

int main(void)
{
    struct mdp_sensor_device sensor = {
        .id = MDP_SENSOR_ID_MAX30102,
        .name = "fake MAX30102",
        .channel_mask = MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED) |
                        MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_IR),
        .required_by_profile = true,
        .ops = &fake_ops
    };
    struct mdp_sensor_device stream_only_sensor = {
        .id = MDP_SENSOR_ID_AD8232,
        .name = "fake AD8232 stream provider",
        .channel_mask = MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_ECG_RAW),
        .required_by_profile = true,
        .ops = &stream_only_ops
    };
    struct mdp_sensor_sample sample;
    struct mdp_sensor_status status;
    const struct mdp_sensor_requirement requirements[] = {
        { .id = MDP_SENSOR_ID_MAX30102, .name = "PPG", .required = true, .requires_streaming = true },
        { .id = MDP_SENSOR_ID_AD8232, .name = "ECG", .required = true, .requires_streaming = true },
        { .id = MDP_SENSOR_ID_ADXL355, .name = "respiration", .required = true, .requires_streaming = true },
        { .id = MDP_SENSOR_ID_BMP390, .name = "pressure", .required = false, .requires_streaming = false }
    };
    const struct mdp_sensor_requirement ready_requirements[] = {
        { .id = MDP_SENSOR_ID_MAX30102, .name = "PPG", .required = true, .requires_streaming = true },
        { .id = MDP_SENSOR_ID_AD8232, .name = "ECG", .required = true, .requires_streaming = true }
    };

    assert(mdp_sensor_register(&sensor) == -EACCES);
    assert(mdp_sensor_manager_init() == 0);
    assert(mdp_sensor_register(&sensor) == 0);
    assert(mdp_sensor_register(&sensor) == -EEXIST);
    assert(mdp_sensor_register(&stream_only_sensor) == 0);
    assert(mdp_sensor_count() == 2U);
    assert(mdp_sensor_initialize_all() == 0);

    assert(mdp_sensor_read(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_RED,
                           &sample, K_NO_WAIT) == 0);
    assert(sample.sensor_id == MDP_SENSOR_ID_MAX30102);
    assert(sample.channel == MDP_SENSOR_CHAN_RAW_RED);
    assert(sample.value == 1234);
    assert(sample.sequence == 1U);

    assert(mdp_sensor_read(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_IR,
                           &sample, K_NO_WAIT) == -EIO);
    assert(mdp_sensor_read(MDP_SENSOR_ID_AD8232, MDP_SENSOR_CHAN_ECG_RAW,
                           &sample, K_NO_WAIT) == -ENOTSUP);
    assert(mdp_sensor_get_status(MDP_SENSOR_ID_MAX30102, &status) == 0);
    assert(status.successful_reads == 1U);
    assert(status.failed_reads == 1U);
    assert(status.state == MDP_SENSOR_STATE_DEGRADED);
    assert(mdp_sensor_check_requirements(requirements, 4U) == -ENODEV);
    assert(mdp_sensor_check_requirements(ready_requirements, 2U) == -ENODEV);
    assert(mdp_sensor_self_test(MDP_SENSOR_ID_MAX30102, K_NO_WAIT) == 0);
    assert(mdp_sensor_check_requirements(ready_requirements, 2U) == 0);
    assert(mdp_sensor_start_stream(MDP_SENSOR_ID_AD8232, MDP_SENSOR_CHAN_ECG_RAW,
                                   500U, K_NO_WAIT) == 0);
    assert(mdp_sensor_stop_stream(MDP_SENSOR_ID_AD8232, MDP_SENSOR_CHAN_ECG_RAW,
                                  K_NO_WAIT) == 0);
    assert(mdp_sensor_start_stream(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_RED,
                                   100U, K_NO_WAIT) == 0);
    assert(mdp_sensor_start_stream(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_RED,
                                   100U, K_NO_WAIT) == -EALREADY);
    assert(mdp_sensor_get_status(MDP_SENSOR_ID_MAX30102, &status) == 0);
    assert((status.active_stream_mask & MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED)) != 0U);
    assert(mdp_sensor_stop_stream(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_RED,
                                  K_NO_WAIT) == 0);
    assert(mdp_sensor_stop_stream(MDP_SENSOR_ID_MAX30102, MDP_SENSOR_CHAN_RAW_RED,
                                  K_NO_WAIT) == -EALREADY);

    puts("MDP-OS sensor-manager host tests: PASS");
    return 0;
}
