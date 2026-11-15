#include <errno.h>
#include <string.h>
#include "mdp/mdp_acquisition_buffer.h"
int mdp_acquisition_buffer_init(struct mdp_acquisition_buffer *b,
                                struct mdp_acquisition_input *s, size_t n)
{
    if (b == NULL || s == NULL || n == 0U || n > MDP_ACQ_BUFFER_MAX_CAPACITY) return -EINVAL;
    memset(b, 0, sizeof(*b)); b->storage = s; b->capacity = n; return 0;
}
int mdp_acquisition_buffer_push(struct mdp_acquisition_buffer *b,
                                const struct mdp_acquisition_input *sample)
{
    if (b == NULL || sample == NULL || b->storage == NULL || b->capacity == 0U) return -EINVAL;
    if (b->count == b->capacity) { if (b->dropped_newest != UINT32_MAX) b->dropped_newest++; return -ENOSPC; }
    b->storage[b->head] = *sample; b->head = (b->head + 1U) % b->capacity; b->count++; return 0;
}
int mdp_acquisition_buffer_pop(struct mdp_acquisition_buffer *b,
                               struct mdp_acquisition_input *sample)
{
    if (b == NULL || sample == NULL || b->storage == NULL || b->capacity == 0U) return -EINVAL;
    if (b->count == 0U) return -EAGAIN;
    *sample = b->storage[b->tail]; b->tail = (b->tail + 1U) % b->capacity; b->count--; return 0;
}
size_t mdp_acquisition_buffer_count(const struct mdp_acquisition_buffer *b)
{ return (b == NULL) ? 0U : b->count; }
void mdp_acquisition_buffer_reset(struct mdp_acquisition_buffer *b)
{ if (b != NULL) { b->head = 0U; b->tail = 0U; b->count = 0U; b->dropped_newest = 0U; } }
