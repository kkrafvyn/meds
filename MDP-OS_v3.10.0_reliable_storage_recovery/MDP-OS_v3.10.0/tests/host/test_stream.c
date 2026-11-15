#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_stream.h"

int main(void)
{
    struct mdp_stream_frame frame = {
        .sensor_id = MDP_SENSOR_ID_AD8232,
        .channel = MDP_SENSOR_CHAN_ECG_RAW,
        .unit = MDP_UNIT_MICROVOLT,
        .quality = MDP_QUALITY_UNKNOWN,
        .sample_rate_hz = 500U,
        .sample_count = 4U,
        .sequence = 7U,
        .first_sample_timestamp_us = 1000000U,
        .sample_interval_us = 2000U,
        .samples = { 10, 20, 30, 40 }
    };
    struct mdp_stream_frame received;

    assert(mdp_stream_init() == 0);
    assert(mdp_stream_publish(&frame, K_NO_WAIT) == 0);
    assert(mdp_stream_receive(&received, K_NO_WAIT) == 0);
    assert(received.sensor_id == MDP_SENSOR_ID_AD8232);
    assert(received.sample_rate_hz == 500U);
    assert(received.sample_count == 4U);
    assert(received.samples[3] == 40);

    frame.sample_count = MDP_STREAM_MAX_SAMPLES + 1U;
    assert(mdp_stream_publish(&frame, K_NO_WAIT) == -EINVAL);
    frame.sample_count = 4U;

    for (unsigned int i = 0U; i < MDP_STREAM_QUEUE_DEPTH; ++i) {
        frame.sequence = i;
        assert(mdp_stream_publish(&frame, K_NO_WAIT) == 0);
    }
    assert(mdp_stream_publish(&frame, K_NO_WAIT) != 0);
    assert(mdp_stream_dropped_frames() == 1U);

    puts("MDP-OS waveform-stream host tests: PASS");
    return 0;
}
