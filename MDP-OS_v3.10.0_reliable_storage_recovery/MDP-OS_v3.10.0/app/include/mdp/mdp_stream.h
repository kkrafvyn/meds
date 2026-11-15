#ifndef MDP_STREAM_H_
#define MDP_STREAM_H_

#include <stddef.h>
#include <stdint.h>
#include <zephyr/kernel.h>

#include "mdp/mdp_measurement.h"
#include "mdp/mdp_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Waveform frames are fixed-size to avoid heap allocation in acquisition paths. */
#ifndef CONFIG_MDP_STREAM_MAX_SAMPLES
#define CONFIG_MDP_STREAM_MAX_SAMPLES 32
#endif
#ifndef CONFIG_MDP_STREAM_QUEUE_DEPTH
#define CONFIG_MDP_STREAM_QUEUE_DEPTH 8
#endif
#define MDP_STREAM_MAX_SAMPLES ((unsigned int)CONFIG_MDP_STREAM_MAX_SAMPLES)
#define MDP_STREAM_QUEUE_DEPTH ((unsigned int)CONFIG_MDP_STREAM_QUEUE_DEPTH)

struct mdp_stream_frame {
    enum mdp_sensor_id sensor_id;
    enum mdp_sensor_channel channel;
    enum mdp_unit unit;
    enum mdp_quality quality;
    uint32_t sample_rate_hz;
    uint16_t sample_count;
    uint32_t sequence;
    uint64_t first_sample_timestamp_us;
    uint32_t sample_interval_us;
    uint32_t flags;
    int32_t samples[MDP_STREAM_MAX_SAMPLES];
};

int mdp_stream_init(void);
int mdp_stream_publish(const struct mdp_stream_frame *frame, k_timeout_t timeout);
int mdp_stream_receive(struct mdp_stream_frame *frame, k_timeout_t timeout);
uint32_t mdp_stream_dropped_frames(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_STREAM_H_ */
