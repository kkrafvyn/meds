#ifndef MDP_MAX30102_STREAM_H_
#define MDP_MAX30102_STREAM_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include "mdp/mdp_acquisition_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_MAX30102_I2C_ADDR_DEFAULT 0x57U
#define MDP_MAX30102_FIFO_DEPTH 32U
#define MDP_MAX30102_WORDS_PER_FRAME 4U
#define MDP_MAX30102_MAX_DRAIN_FRAMES 32U
#define MDP_MAX30102_BLOCK_OVERRUN (1U << 8)

/*
 * Each optical frame is encoded as four uint16_t words to preserve all 18 bits:
 * RED[15:0], RED[17:16], IR[15:0], IR[17:16]. The upper-word entries use
 * only their low two bits. block.sample_count is therefore frames * 4 words.
 */
struct mdp_max30102_stream_config {
    const struct device *i2c_device;
    uint16_t i2c_address;
    uint16_t sample_rate_hz;
    uint8_t max_frames_per_drain;
    uint64_t (*timestamp_now_us)(void *context);
    void *timestamp_context;
};

struct mdp_max30102_stream {
    struct mdp_max30102_stream_config config;
    struct mdp_acq_stream *stream;
    uint32_t next_sequence;
    uint32_t fifo_overflows;
    uint32_t dropped_frames;
    uint32_t i2c_errors;
    bool initialized;
    bool running;
};

int mdp_max30102_stream_init(struct mdp_max30102_stream *context,
                             const struct mdp_max30102_stream_config *config);
int mdp_max30102_stream_get_backend(struct mdp_max30102_stream *context,
                                    struct mdp_acq_stream_backend *backend);
/* Drain up to max_frames_per_drain. Call periodically from thread context. */
int mdp_max30102_stream_drain(struct mdp_max30102_stream *context);
void mdp_max30102_stream_get_stats(const struct mdp_max30102_stream *context,
                                   uint32_t *fifo_overflows,
                                   uint32_t *dropped_frames,
                                   uint32_t *i2c_errors);

#ifdef __cplusplus
}
#endif
#endif /* MDP_MAX30102_STREAM_H_ */
