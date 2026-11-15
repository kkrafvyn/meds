#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_storage.h"

static struct k_mutex storage_lock;
static bool storage_lock_initialized;
static const struct mdp_storage_backend *storage_backend;
static enum mdp_storage_state storage_state = MDP_STORAGE_STATE_UNINITIALIZED;
static uint32_t next_sequence = 1U;
static struct mdp_storage_diagnostics diagnostics = { .next_sequence = 1U };

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length)
{
    for (size_t i = 0U; i < length; ++i) {
        crc ^= bytes[i];
        for (unsigned int bit = 0U; bit < 8U; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return crc;
}

static uint32_t crc32_u16(uint32_t crc, uint16_t value)
{
    const uint8_t bytes[] = {
        (uint8_t)(value & 0xffU),
        (uint8_t)((value >> 8) & 0xffU)
    };
    return crc32_update(crc, bytes, sizeof(bytes));
}

static uint32_t crc32_u32(uint32_t crc, uint32_t value)
{
    const uint8_t bytes[] = {
        (uint8_t)(value & 0xffU),
        (uint8_t)((value >> 8) & 0xffU),
        (uint8_t)((value >> 16) & 0xffU),
        (uint8_t)((value >> 24) & 0xffU)
    };
    return crc32_update(crc, bytes, sizeof(bytes));
}

static uint32_t crc32_u64(uint32_t crc, uint64_t value)
{
    const uint8_t bytes[] = {
        (uint8_t)(value & 0xffULL),
        (uint8_t)((value >> 8) & 0xffULL),
        (uint8_t)((value >> 16) & 0xffULL),
        (uint8_t)((value >> 24) & 0xffULL),
        (uint8_t)((value >> 32) & 0xffULL),
        (uint8_t)((value >> 40) & 0xffULL),
        (uint8_t)((value >> 48) & 0xffULL),
        (uint8_t)((value >> 56) & 0xffULL)
    };
    return crc32_update(crc, bytes, sizeof(bytes));
}

uint32_t mdp_storage_record_crc32(const struct mdp_storage_record *record)
{
    uint32_t crc = 0xFFFFFFFFU;

    if (record == NULL || record->payload_length > CONFIG_MDP_STORAGE_MAX_PAYLOAD) {
        return 0U;
    }

    crc = crc32_u32(crc, record->schema_version);
    crc = crc32_u32(crc, record->record_type);
    crc = crc32_u32(crc, record->sequence);
    crc = crc32_u64(crc, record->monotonic_timestamp_ms);
    crc = crc32_u16(crc, record->payload_length);
    crc = crc32_update(crc, record->payload, record->payload_length);
    return ~crc;
}

int mdp_storage_register_backend(const struct mdp_storage_backend *backend)
{
    if (backend == NULL || backend->ops == NULL || backend->ops->init == NULL ||
        backend->ops->append == NULL || backend->ops->read == NULL ||
        backend->ops->flush == NULL) {
        return -EINVAL;
    }
    if (storage_state == MDP_STORAGE_STATE_READY ||
        storage_state == MDP_STORAGE_STATE_DEGRADED) {
        return -EBUSY;
    }
    if (storage_backend != NULL) {
        return -EALREADY;
    }

    storage_backend = backend;
    return 0;
}

int mdp_storage_init(void)
{
    int rc;
    uint32_t backend_next_sequence = 1U;

    if (!storage_lock_initialized) {
        k_mutex_init(&storage_lock);
        storage_lock_initialized = true;
    }

    k_mutex_lock(&storage_lock, K_FOREVER);
    if (storage_backend == NULL) {
        storage_state = MDP_STORAGE_STATE_UNAVAILABLE;
        k_mutex_unlock(&storage_lock);
        return -ENODEV;
    }

    rc = storage_backend->ops->init(storage_backend->context, &backend_next_sequence);
    if (rc != 0 || backend_next_sequence == 0U) {
        storage_state = MDP_STORAGE_STATE_DEGRADED;
        k_mutex_unlock(&storage_lock);
        return (rc != 0) ? rc : -EBADMSG;
    }

    next_sequence = backend_next_sequence;
    diagnostics.next_sequence = next_sequence;
    storage_state = MDP_STORAGE_STATE_READY;
    k_mutex_unlock(&storage_lock);
    return 0;
}

int mdp_storage_append(uint32_t record_type,
                       uint64_t monotonic_timestamp_ms,
                       const void *payload,
                       size_t payload_length,
                       uint32_t *sequence)
{
    struct mdp_storage_record record;
    int rc;

    if (record_type == 0U || payload_length > CONFIG_MDP_STORAGE_MAX_PAYLOAD ||
        (payload == NULL && payload_length != 0U)) {
        return -EINVAL;
    }
    if (!storage_lock_initialized) {
        return -EACCES;
    }

    memset(&record, 0, sizeof(record));
    record.schema_version = MDP_STORAGE_RECORD_SCHEMA_VERSION;
    record.record_type = record_type;
    record.monotonic_timestamp_ms = monotonic_timestamp_ms;
    record.payload_length = (uint16_t)payload_length;
    if (payload_length > 0U) {
        memcpy(record.payload, payload, payload_length);
    }

    k_mutex_lock(&storage_lock, K_FOREVER);
    if (storage_state != MDP_STORAGE_STATE_READY || storage_backend == NULL) {
        k_mutex_unlock(&storage_lock);
        return -EHOSTDOWN;
    }

    if (next_sequence == UINT32_MAX) {
        k_mutex_unlock(&storage_lock);
        return -EOVERFLOW;
    }

    record.sequence = next_sequence;
    record.crc32 = mdp_storage_record_crc32(&record);
    rc = storage_backend->ops->append(storage_backend->context, &record);
    if (rc == 0) {
        if (sequence != NULL) {
            *sequence = next_sequence;
        }
        next_sequence++;
        diagnostics.next_sequence = next_sequence;
        diagnostics.appended_records++;
        diagnostics.last_error = 0;
    } else {
        diagnostics.write_errors++;
        diagnostics.last_error = rc;
        storage_state = MDP_STORAGE_STATE_DEGRADED;
    }

    k_mutex_unlock(&storage_lock);
    return rc;
}

int mdp_storage_read(uint32_t sequence, struct mdp_storage_record *record)
{
    int rc;

    if (sequence == 0U || record == NULL) {
        return -EINVAL;
    }
    if (!storage_lock_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&storage_lock, K_FOREVER);
    if ((storage_state != MDP_STORAGE_STATE_READY &&
         storage_state != MDP_STORAGE_STATE_DEGRADED) || storage_backend == NULL) {
        k_mutex_unlock(&storage_lock);
        return -EHOSTDOWN;
    }

    rc = storage_backend->ops->read(storage_backend->context, sequence, record);
    if (rc == 0 && (record->schema_version != MDP_STORAGE_RECORD_SCHEMA_VERSION ||
                    record->sequence != sequence ||
                    record->payload_length > CONFIG_MDP_STORAGE_MAX_PAYLOAD ||
                    record->crc32 != mdp_storage_record_crc32(record))) {
        diagnostics.corrupt_records++;
        diagnostics.last_error = -EBADMSG;
        rc = -EBADMSG;
    } else if (rc != 0 && rc != -ENOENT) {
        diagnostics.read_errors++;
        diagnostics.last_error = rc;
    }
    k_mutex_unlock(&storage_lock);
    return rc;
}

int mdp_storage_flush(void)
{
    int rc;

    if (!storage_lock_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&storage_lock, K_FOREVER);
    if ((storage_state != MDP_STORAGE_STATE_READY &&
         storage_state != MDP_STORAGE_STATE_DEGRADED) || storage_backend == NULL) {
        k_mutex_unlock(&storage_lock);
        return -EHOSTDOWN;
    }
    rc = storage_backend->ops->flush(storage_backend->context);
    if (rc != 0) {
        storage_state = MDP_STORAGE_STATE_DEGRADED;
    }
    k_mutex_unlock(&storage_lock);
    return rc;
}

enum mdp_storage_state mdp_storage_get_state(void)
{
    return storage_state;
}

int mdp_storage_get_diagnostics(struct mdp_storage_diagnostics *out)
{
    if (out == NULL) return -EINVAL;
    if (storage_lock_initialized) k_mutex_lock(&storage_lock, K_FOREVER);
    *out = diagnostics;
    if (storage_lock_initialized) k_mutex_unlock(&storage_lock);
    return 0;
}
