#ifndef MDP_ACQUISITION_STREAM_H_
#define MDP_ACQUISITION_STREAM_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_ACQ_STREAM_BUFFER_COUNT 2U
#define MDP_ACQ_STREAM_MAX_CAPACITY 65536U

enum mdp_acq_stream_buffer_state {
    MDP_ACQ_STREAM_FREE = 0,
    MDP_ACQ_STREAM_FILLING,
    MDP_ACQ_STREAM_READY,
    MDP_ACQ_STREAM_PROCESSING
};

enum mdp_acq_stream_block_flag {
    MDP_ACQ_STREAM_BLOCK_NONE = 0U,
    MDP_ACQ_STREAM_BLOCK_SEQUENCE_GAP = 1U << 0,
    MDP_ACQ_STREAM_BLOCK_OVERRUN = 1U << 1,
    MDP_ACQ_STREAM_BLOCK_PARTIAL = 1U << 2
};

struct mdp_acq_stream_block {
    uint8_t buffer_index;
    uint32_t sequence;
    size_t sample_count;
    uint64_t first_sample_timestamp_us;
    uint32_t flags;
};

/* Buffers are arrays of uint16_t samples. All lock/unlock and notification hooks used from an ISR must be ISR-safe.
 * cache_invalidate runs after DMA completion and before a block is published.
 * Alignment is a caller/backend contract; the API validates the supplied
 * address against required_alignment but cannot configure MPU/cache regions. */
struct mdp_acq_stream_hooks {
    void (*lock)(void *context);
    void (*unlock)(void *context);
    void (*cache_invalidate)(void *context, void *address, size_t length);
    void (*notify_ready_from_isr)(void *context);
    void *context;
};

/* Backend operations execute in thread context. A backend must implement real
 * peripheral/DMA ownership and timing; these callbacks are not DMA themselves. */
struct mdp_acq_stream;

struct mdp_acq_stream_backend {
    int (*start)(void *context, struct mdp_acq_stream *stream);
    int (*stop)(void *context);
    int (*recover)(void *context);
    void *context;
};

struct mdp_acq_stream_slot {
    void *memory;
    size_t capacity_samples;
    enum mdp_acq_stream_buffer_state state;
    struct mdp_acq_stream_block block;
};

struct mdp_acq_stream_stats {
    uint32_t completed_blocks;
    uint32_t dropped_blocks;
    uint32_t sequence_gaps;
    uint32_t overruns;
    uint32_t invalid_transitions;
};

struct mdp_acq_stream {
    struct mdp_acq_stream_slot slots[MDP_ACQ_STREAM_BUFFER_COUNT];
    struct mdp_acq_stream_hooks hooks;
    struct mdp_acq_stream_backend backend;
    struct mdp_acq_stream_stats stats;
    size_t required_alignment;
    uint32_t expected_sequence;
    uint32_t pending_flags;
    bool sequence_valid;
    bool initialized;
    bool running;
    bool stopping;
};

int mdp_acq_stream_init(struct mdp_acq_stream *stream,
                        void *buffer0, void *buffer1, size_t capacity_samples,
                        size_t required_alignment,
                        const struct mdp_acq_stream_hooks *hooks,
                        const struct mdp_acq_stream_backend *backend);
int mdp_acq_stream_start(struct mdp_acq_stream *stream);
int mdp_acq_stream_stop(struct mdp_acq_stream *stream);
/* Claim a FREE slot for peripheral/DMA writes. May be called from an ISR only
 * when the supplied lock implementation is ISR-safe. */
int mdp_acq_stream_claim_dma(struct mdp_acq_stream *stream, uint8_t *buffer_index,
                             void **buffer, size_t *capacity_samples);
/* Call only after the peripheral confirms DMA completion for this slot. */
int mdp_acq_stream_cancel_dma(struct mdp_acq_stream *stream, uint8_t buffer_index);
int mdp_acq_stream_dma_complete(struct mdp_acq_stream *stream, uint8_t buffer_index,
                                size_t sample_count, uint32_t sequence,
                                uint64_t first_sample_timestamp_us, uint32_t flags);
int mdp_acq_stream_acquire_ready(struct mdp_acq_stream *stream,
                                 struct mdp_acq_stream_block *block,
                                 const void **samples);
int mdp_acq_stream_release(struct mdp_acq_stream *stream, uint8_t buffer_index);
int mdp_acq_stream_recover(struct mdp_acq_stream *stream);
void mdp_acq_stream_get_stats(struct mdp_acq_stream *stream,
                              struct mdp_acq_stream_stats *stats);

#ifdef __cplusplus
}
#endif
#endif
