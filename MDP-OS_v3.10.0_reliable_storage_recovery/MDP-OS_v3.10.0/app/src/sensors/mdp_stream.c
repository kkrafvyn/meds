#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

#include "mdp/mdp_stream.h"

LOG_MODULE_REGISTER(mdp_stream, LOG_LEVEL_INF);

K_MSGQ_DEFINE(mdp_stream_queue,
              sizeof(struct mdp_stream_frame),
              MDP_STREAM_QUEUE_DEPTH,
              4);

static atomic_t dropped_frames;

int mdp_stream_init(void)
{
    atomic_clear(&dropped_frames);
    LOG_INF("Waveform stream queue initialized: depth=%u, samples/frame=%u",
            MDP_STREAM_QUEUE_DEPTH, MDP_STREAM_MAX_SAMPLES);
    return 0;
}

int mdp_stream_publish(const struct mdp_stream_frame *frame, k_timeout_t timeout)
{
    int rc;

    if (frame == NULL || frame->sensor_id <= MDP_SENSOR_ID_NONE ||
        frame->sensor_id >= MDP_SENSOR_ID_MAX ||
        frame->channel <= MDP_SENSOR_CHAN_NONE ||
        frame->channel >= MDP_SENSOR_CHAN_MAX ||
        frame->unit == MDP_UNIT_UNKNOWN || frame->sample_rate_hz == 0U ||
        (int)frame->quality < (int)MDP_QUALITY_UNKNOWN ||
        (int)frame->quality > (int)MDP_QUALITY_SIMULATED ||
        frame->sample_count == 0U || frame->sample_count > MDP_STREAM_MAX_SAMPLES ||
        frame->sample_interval_us == 0U) {
        return -EINVAL;
    }

    /* ISR callers must use K_NO_WAIT; blocking is only valid from thread context. */
    rc = k_msgq_put(&mdp_stream_queue, frame, timeout);
    if (rc != 0) {
        atomic_inc(&dropped_frames);
    }
    return rc;
}

int mdp_stream_receive(struct mdp_stream_frame *frame, k_timeout_t timeout)
{
    if (frame == NULL) {
        return -EINVAL;
    }
    return k_msgq_get(&mdp_stream_queue, frame, timeout);
}

uint32_t mdp_stream_dropped_frames(void)
{
    return (uint32_t)atomic_get(&dropped_frames);
}
