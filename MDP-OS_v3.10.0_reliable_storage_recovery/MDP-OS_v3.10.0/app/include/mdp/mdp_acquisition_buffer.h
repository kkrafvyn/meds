#ifndef MDP_ACQUISITION_BUFFER_H_
#define MDP_ACQUISITION_BUFFER_H_
#include <stddef.h>
#include <stdint.h>
#include "mdp/mdp_acquisition.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Fixed-capacity queue for acquisition task handoff. Caller must serialize access
 * or protect calls with the platform's IRQ-safe lock. No allocation is performed. */
#define MDP_ACQ_BUFFER_MAX_CAPACITY 256U
struct mdp_acquisition_buffer {
    struct mdp_acquisition_input *storage;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t count;
    uint32_t dropped_newest;
};
int mdp_acquisition_buffer_init(struct mdp_acquisition_buffer *buffer,
                                struct mdp_acquisition_input *storage,
                                size_t capacity);
int mdp_acquisition_buffer_push(struct mdp_acquisition_buffer *buffer,
                                const struct mdp_acquisition_input *sample);
int mdp_acquisition_buffer_pop(struct mdp_acquisition_buffer *buffer,
                               struct mdp_acquisition_input *sample);
size_t mdp_acquisition_buffer_count(const struct mdp_acquisition_buffer *buffer);
void mdp_acquisition_buffer_reset(struct mdp_acquisition_buffer *buffer);
#ifdef __cplusplus
}
#endif
#endif
