#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "mdp/mdp_event.h"
#include "mdp/mdp_sensor.h"

int mdp_event_publish(enum mdp_event_type type, int32_t detail, k_timeout_t timeout)
{ (void)type; (void)detail; (void)timeout; return 0; }
static int init_sensor(struct mdp_sensor_device *sensor) { (void)sensor; return 0; }
static int read_sensor(struct mdp_sensor_device *sensor, enum mdp_sensor_channel channel,
                       struct mdp_sensor_sample *sample)
{
    if (channel != MDP_SENSOR_CHAN_RAW_RED) return -ENOTSUP;
    sample->unit = MDP_UNIT_COUNT;
    sample->quality = MDP_QUALITY_VALID;
    sample->value = (int64_t)(uintptr_t)sensor->driver_data;
    return 0;
}
static int start_sensor(struct mdp_sensor_device *sensor, enum mdp_sensor_channel channel, uint32_t rate)
{ (void)sensor; return channel == MDP_SENSOR_CHAN_RAW_RED && rate == 100U ? 0 : -EINVAL; }
static int stop_sensor(struct mdp_sensor_device *sensor, enum mdp_sensor_channel channel)
{ (void)sensor; return channel == MDP_SENSOR_CHAN_RAW_RED ? 0 : -EINVAL; }
static const struct mdp_sensor_ops ops = { .init = init_sensor, .read = read_sensor,
    .start_stream = start_sensor, .stop_stream = stop_sensor };
int main(void)
{
    struct mdp_sensor_device a = { .id=MDP_SENSOR_ID_MAX30102, .instance_id="ppg-left",
        .name="left PPG", .channel_mask=MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED),
        .ops=&ops, .driver_data=(void *)(uintptr_t)111 };
    struct mdp_sensor_device b = { .id=MDP_SENSOR_ID_MAX30102, .instance_id="ppg-right",
        .name="right PPG", .channel_mask=MDP_SENSOR_CHANNEL_BIT(MDP_SENSOR_CHAN_RAW_RED),
        .ops=&ops, .driver_data=(void *)(uintptr_t)222 };
    struct mdp_sensor_sample sample;
    struct mdp_sensor_status status;
    assert(mdp_sensor_manager_init() == 0);
    assert(mdp_sensor_register(&a) == 0);
    assert(mdp_sensor_register(&b) == 0);
    assert(mdp_sensor_count() == 2U);
    assert(mdp_sensor_initialize_all() == 0);
    assert(mdp_sensor_read_instance("ppg-left", MDP_SENSOR_CHAN_RAW_RED, &sample, K_NO_WAIT) == 0);
    assert(sample.value == 111);
    assert(mdp_sensor_read_instance("ppg-right", MDP_SENSOR_CHAN_RAW_RED, &sample, K_NO_WAIT) == 0);
    assert(sample.value == 222);
    assert(mdp_sensor_get_status_by_instance("ppg-right", &status) == 0);
    assert(status.successful_reads == 1U);
    assert(mdp_sensor_start_stream_instance("ppg-right", MDP_SENSOR_CHAN_RAW_RED, 100U, K_NO_WAIT) == 0);
    assert(mdp_sensor_stop_stream_instance("ppg-right", MDP_SENSOR_CHAN_RAW_RED, K_NO_WAIT) == 0);
    assert(mdp_sensor_read_instance("missing", MDP_SENSOR_CHAN_RAW_RED, &sample, K_NO_WAIT) == -ENODEV);
    puts("MDP-OS multi-instance sensor host test: PASS");
    return 0;
}
