#include <errno.h>
#include <stdint.h>
#include <string.h>
#include "mdp/mdp_acquisition_stream.h"

static void stream_lock(struct mdp_acq_stream *s)
{
    if (s->hooks.lock != NULL) s->hooks.lock(s->hooks.context);
}
static void stream_unlock(struct mdp_acq_stream *s)
{
    if (s->hooks.unlock != NULL) s->hooks.unlock(s->hooks.context);
}
static void sat_inc(uint32_t *v)
{
    if (*v != UINT32_MAX) ++(*v);
}

int mdp_acq_stream_init(struct mdp_acq_stream *s, void *b0, void *b1,
                        size_t capacity, size_t alignment,
                        const struct mdp_acq_stream_hooks *hooks,
                        const struct mdp_acq_stream_backend *backend)
{
    uintptr_t a0, a1;
    if (s == NULL || b0 == NULL || b1 == NULL || hooks == NULL || backend == NULL ||
        backend->start == NULL || backend->stop == NULL || hooks->lock == NULL ||
        hooks->unlock == NULL || capacity == 0U ||
        capacity > MDP_ACQ_STREAM_MAX_CAPACITY || alignment == 0U ||
        (alignment & (alignment - 1U)) != 0U) return -EINVAL;
    a0 = (uintptr_t)b0; a1 = (uintptr_t)b1;
    if ((a0 & (alignment - 1U)) != 0U || (a1 & (alignment - 1U)) != 0U || b0 == b1)
        return -EINVAL;
    memset(s, 0, sizeof(*s));
    s->hooks = *hooks; s->backend = *backend; s->required_alignment = alignment;
    s->slots[0].memory = b0; s->slots[1].memory = b1;
    s->slots[0].capacity_samples = capacity; s->slots[1].capacity_samples = capacity;
    s->slots[0].state = MDP_ACQ_STREAM_FREE; s->slots[1].state = MDP_ACQ_STREAM_FREE;
    s->initialized = true;
    return 0;
}

int mdp_acq_stream_start(struct mdp_acq_stream *s)
{
    int rc;
    if (s == NULL || !s->initialized) return -EINVAL;
    stream_lock(s);
    if (s->running || s->stopping) { stream_unlock(s); return -EALREADY; }
    s->running = true;
    stream_unlock(s);
    rc = s->backend.start(s->backend.context, s);
    if (rc != 0) {
        stream_lock(s);
        s->running = false;
        for (size_t i = 0U; i < MDP_ACQ_STREAM_BUFFER_COUNT; ++i)
            s->slots[i].state = MDP_ACQ_STREAM_FREE;
        stream_unlock(s);
    }
    return rc;
}

int mdp_acq_stream_stop(struct mdp_acq_stream *s)
{
    int rc;
    if (s == NULL || !s->initialized) return -EINVAL;
    stream_lock(s);
    if (!s->running && !s->stopping) { stream_unlock(s); return 0; }
    if (s->stopping) { stream_unlock(s); return -EBUSY; }
    s->stopping = true;
    stream_unlock(s);
    rc = s->backend.stop(s->backend.context);
    if (rc != 0) {
        stream_lock(s); s->stopping = false; stream_unlock(s); return rc;
    }
    stream_lock(s);
    s->running = false; s->stopping = false;
    s->sequence_valid = false; s->pending_flags = 0U;
    for (size_t i = 0U; i < MDP_ACQ_STREAM_BUFFER_COUNT; ++i) {
        s->slots[i].state = MDP_ACQ_STREAM_FREE;
        memset(&s->slots[i].block, 0, sizeof(s->slots[i].block));
    }
    stream_unlock(s);
    return 0;
}

int mdp_acq_stream_claim_dma(struct mdp_acq_stream *s, uint8_t *index,
                             void **buffer, size_t *capacity)
{
    if (s == NULL || index == NULL || buffer == NULL || capacity == NULL || !s->initialized)
        return -EINVAL;
    stream_lock(s);
    if (!s->running || s->stopping) { stream_unlock(s); return -EPIPE; }
    for (uint8_t i = 0U; i < MDP_ACQ_STREAM_BUFFER_COUNT; ++i) {
        if (s->slots[i].state == MDP_ACQ_STREAM_FREE) {
            s->slots[i].state = MDP_ACQ_STREAM_FILLING;
            *index = i; *buffer = s->slots[i].memory;
            *capacity = s->slots[i].capacity_samples;
            stream_unlock(s); return 0;
        }
    }
    sat_inc(&s->stats.overruns); sat_inc(&s->stats.dropped_blocks);
    s->pending_flags |= MDP_ACQ_STREAM_BLOCK_OVERRUN;
    stream_unlock(s);
    return -ENOBUFS;
}

int mdp_acq_stream_cancel_dma(struct mdp_acq_stream *s, uint8_t index)
{
    if (s == NULL || !s->initialized || index >= MDP_ACQ_STREAM_BUFFER_COUNT)
        return -EINVAL;
    stream_lock(s);
    if (s->slots[index].state != MDP_ACQ_STREAM_FILLING) {
        sat_inc(&s->stats.invalid_transitions);
        stream_unlock(s);
        return -EPROTO;
    }
    s->slots[index].state = MDP_ACQ_STREAM_FREE;
    memset(&s->slots[index].block, 0, sizeof(s->slots[index].block));
    stream_unlock(s);
    return 0;
}

int mdp_acq_stream_dma_complete(struct mdp_acq_stream *s, uint8_t index,
                                size_t count, uint32_t sequence,
                                uint64_t timestamp, uint32_t flags)
{
    struct mdp_acq_stream_slot *slot;
    if (s == NULL || !s->initialized || index >= MDP_ACQ_STREAM_BUFFER_COUNT || count == 0U)
        return -EINVAL;
    stream_lock(s);
    slot = &s->slots[index];
    if ((!s->running && !s->stopping) || slot->state != MDP_ACQ_STREAM_FILLING || count > slot->capacity_samples) {
        sat_inc(&s->stats.invalid_transitions);
        stream_unlock(s); return -EPROTO;
    }
    flags |= s->pending_flags;
    s->pending_flags = 0U;
    if (count < slot->capacity_samples) flags |= MDP_ACQ_STREAM_BLOCK_PARTIAL;
    if (s->sequence_valid && sequence != s->expected_sequence) {
        flags |= MDP_ACQ_STREAM_BLOCK_SEQUENCE_GAP;
        sat_inc(&s->stats.sequence_gaps);
    }
    s->expected_sequence = sequence + 1U; s->sequence_valid = true;
    slot->block.buffer_index = index; slot->block.sequence = sequence;
    slot->block.sample_count = count; slot->block.first_sample_timestamp_us = timestamp;
    slot->block.flags = flags;
    if (s->hooks.cache_invalidate != NULL)
        s->hooks.cache_invalidate(s->hooks.context, slot->memory, count * sizeof(uint16_t));
    slot->state = MDP_ACQ_STREAM_READY;
    sat_inc(&s->stats.completed_blocks);
    stream_unlock(s);
    if (s->hooks.notify_ready_from_isr != NULL)
        s->hooks.notify_ready_from_isr(s->hooks.context);
    return 0;
}

int mdp_acq_stream_acquire_ready(struct mdp_acq_stream *s,
                                 struct mdp_acq_stream_block *block,
                                 const void **samples)
{
    if (s == NULL || block == NULL || samples == NULL || !s->initialized) return -EINVAL;
    stream_lock(s);
    {
        int selected = -1;
        for (uint8_t i = 0U; i < MDP_ACQ_STREAM_BUFFER_COUNT; ++i) {
            if (s->slots[i].state == MDP_ACQ_STREAM_READY &&
                (selected < 0 || s->slots[i].block.first_sample_timestamp_us <
                                  s->slots[(uint8_t)selected].block.first_sample_timestamp_us))
                selected = (int)i;
        }
        if (selected >= 0) {
            uint8_t i = (uint8_t)selected;
            s->slots[i].state = MDP_ACQ_STREAM_PROCESSING;
            *block = s->slots[i].block; *samples = s->slots[i].memory;
            stream_unlock(s); return 0;
        }
    }
    stream_unlock(s); return -EAGAIN;
}

int mdp_acq_stream_release(struct mdp_acq_stream *s, uint8_t index)
{
    if (s == NULL || !s->initialized || index >= MDP_ACQ_STREAM_BUFFER_COUNT) return -EINVAL;
    stream_lock(s);
    if (s->slots[index].state != MDP_ACQ_STREAM_PROCESSING) {
        sat_inc(&s->stats.invalid_transitions); stream_unlock(s); return -EPROTO;
    }
    s->slots[index].state = MDP_ACQ_STREAM_FREE;
    memset(&s->slots[index].block, 0, sizeof(s->slots[index].block));
    stream_unlock(s); return 0;
}

int mdp_acq_stream_recover(struct mdp_acq_stream *s)
{
    int rc;
    if (s == NULL || !s->initialized || s->backend.recover == NULL) return -ENOTSUP;
    rc = mdp_acq_stream_stop(s);
    if (rc != 0) return rc;
    rc = s->backend.recover(s->backend.context);
    if (rc != 0) return rc;
    return mdp_acq_stream_start(s);
}

void mdp_acq_stream_get_stats(struct mdp_acq_stream *s, struct mdp_acq_stream_stats *stats)
{
    if (s == NULL || stats == NULL || !s->initialized) return;
    stream_lock(s); *stats = s->stats; stream_unlock(s);
}
