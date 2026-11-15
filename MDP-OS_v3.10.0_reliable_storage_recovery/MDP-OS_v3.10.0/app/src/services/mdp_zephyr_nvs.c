#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "mdp/mdp_zephyr_nvs.h"
#include "mdp/mdp_calibration.h"

#if defined(CONFIG_MDP_NVS_BACKEND)
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/fs/nvs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/crc.h>
#include <zephyr/sys/util.h>

#if !DT_NODE_EXISTS(DT_NODELABEL(storage_partition))
#error "CONFIG_MDP_NVS_BACKEND requires a fixed partition node labelled storage_partition"
#endif

#define MDP_NVS_CONFIG_SLOT_A 0x3000U
#define MDP_NVS_CONFIG_SLOT_B 0x3001U
#define MDP_NVS_CALIBRATION_BASE 0x3100U
#define MDP_NVS_CALIBRATION_INSTANCES 16U
#define MDP_NVS_RECORD_BASE   0x1000U
#define MDP_NVS_RECORD_NEXT   0x0FFFU
#define MDP_NVS_OUTBOX_BASE   0x2000U
#define MDP_NVS_OUTBOX_NEXT   0x2FFFU
#define MDP_NVS_OUTBOX_COUNT  CONFIG_MDP_NET_OUTBOX_DEPTH
#define MDP_NVS_RECORD_COUNT  0x0FFFU

static struct nvs_fs nvs;
static const struct flash_area *storage_area;
static bool ready;
K_MUTEX_DEFINE(nvs_lock);

static int nvs_read_safe(uint16_t id, void *data, size_t length)
{
    k_mutex_lock(&nvs_lock, K_FOREVER);
    int rc = nvs_read(&nvs, id, data, length);
    k_mutex_unlock(&nvs_lock);
    return rc;
}
static int nvs_write_safe(uint16_t id, const void *data, size_t length)
{
    k_mutex_lock(&nvs_lock, K_FOREVER);
    int rc = nvs_write(&nvs, id, data, length);
    k_mutex_unlock(&nvs_lock);
    return rc;
}
static int nvs_delete_safe(uint16_t id)
{
    k_mutex_lock(&nvs_lock, K_FOREVER);
    int rc = nvs_delete(&nvs, id);
    k_mutex_unlock(&nvs_lock);
    return rc;
}

struct config_envelope {
    uint32_t magic;
    uint32_t revision;
    struct mdp_runtime_config config;
    uint32_t crc;
};

/* Legacy layouts prior to selected_product_id (schema v4). */
struct mdp_runtime_config_v3 {
    uint32_t schema_version;
    uint32_t revision;
    uint32_t diagnostics_period_ms;
    uint32_t storage_flush_period_ms;
    uint32_t work_role;
};

struct config_envelope_v3 {
    uint32_t magic;
    uint32_t revision;
    struct mdp_runtime_config_v3 config;
    uint32_t crc;
};

struct mdp_runtime_config_v2 {
    uint32_t schema_version;
    uint32_t revision;
    uint32_t diagnostics_period_ms;
    uint32_t storage_flush_period_ms;
};

struct config_envelope_v2 {
    uint32_t magic;
    uint32_t revision;
    struct mdp_runtime_config_v2 config;
    uint32_t crc;
};

#define CONFIG_ENVELOPE_MAGIC 0x4D445043UL

static uint32_t config_crc(const struct config_envelope *env)
{
    return crc32_ieee((const uint8_t *)env, offsetof(struct config_envelope, crc));
}

static uint32_t config_crc_v3(const struct config_envelope_v3 *env)
{
    return crc32_ieee((const uint8_t *)env, offsetof(struct config_envelope_v3, crc));
}

static uint32_t config_crc_v2(const struct config_envelope_v2 *env)
{
    return crc32_ieee((const uint8_t *)env, offsetof(struct config_envelope_v2, crc));
}

static bool config_decode_slot(const uint8_t *raw, int nbytes, uint32_t *out_rev,
                               struct mdp_runtime_config *out)
{
    if (raw == NULL || out == NULL || out_rev == NULL || nbytes <= 0) {
        return false;
    }

    memset(out, 0, sizeof(*out));

    if (nbytes == (int)sizeof(struct config_envelope)) {
        const struct config_envelope *env = (const struct config_envelope *)raw;
        if (env->magic != CONFIG_ENVELOPE_MAGIC || env->crc != config_crc(env)) {
            return false;
        }
        *out = env->config;
        *out_rev = env->revision;
        return true;
    }

    if (nbytes == (int)sizeof(struct config_envelope_v3)) {
        const struct config_envelope_v3 *env = (const struct config_envelope_v3 *)raw;
        if (env->magic != CONFIG_ENVELOPE_MAGIC || env->crc != config_crc_v3(env)) {
            return false;
        }
        out->schema_version = env->config.schema_version;
        out->revision = env->config.revision;
        out->diagnostics_period_ms = env->config.diagnostics_period_ms;
        out->storage_flush_period_ms = env->config.storage_flush_period_ms;
        out->work_role = env->config.work_role;
        out->selected_product_id[0] = '\0';
        *out_rev = env->revision;
        return true;
    }

    if (nbytes == (int)sizeof(struct config_envelope_v2)) {
        const struct config_envelope_v2 *env = (const struct config_envelope_v2 *)raw;
        if (env->magic != CONFIG_ENVELOPE_MAGIC || env->crc != config_crc_v2(env)) {
            return false;
        }
        out->schema_version = env->config.schema_version;
        out->revision = env->config.revision;
        out->diagnostics_period_ms = env->config.diagnostics_period_ms;
        out->storage_flush_period_ms = env->config.storage_flush_period_ms;
        out->work_role = 0U;
        out->selected_product_id[0] = '\0';
        *out_rev = env->revision;
        return true;
    }

    return false;
}

int mdp_zephyr_nvs_init(void)
{
    struct flash_pages_info page;
    int rc;
    k_mutex_lock(&nvs_lock, K_FOREVER);
    if (ready) { k_mutex_unlock(&nvs_lock); return 0; }
    rc = flash_area_open(FIXED_PARTITION_ID(storage_partition), &storage_area);
    if (rc != 0) { k_mutex_unlock(&nvs_lock); return rc; }
    if (!device_is_ready(storage_area->fa_dev)) { k_mutex_unlock(&nvs_lock); return -ENODEV; }
    rc = flash_get_page_info_by_offs(storage_area->fa_dev, storage_area->fa_off, &page);
    if (rc != 0) { k_mutex_unlock(&nvs_lock); return rc; }
    if (page.size == 0U || storage_area->fa_size < (2U * page.size) ||
        (storage_area->fa_size % page.size) != 0U) { k_mutex_unlock(&nvs_lock); return -EINVAL; }
    memset(&nvs, 0, sizeof(nvs));
    nvs.flash_device = storage_area->fa_dev;
    nvs.offset = storage_area->fa_off;
    nvs.sector_size = page.size;
    nvs.sector_count = storage_area->fa_size / page.size;
    rc = nvs_mount(&nvs);
    if (rc == 0) ready = true;
    k_mutex_unlock(&nvs_lock);
    return rc;
}
bool mdp_zephyr_nvs_is_ready(void) { return ready; }

static uint16_t record_id(uint32_t sequence)
{
    return (uint16_t)(MDP_NVS_RECORD_BASE + ((sequence - 1U) % MDP_NVS_RECORD_COUNT));
}

static bool storage_record_valid(const struct mdp_storage_record *record,
                                 uint32_t expected_sequence)
{
    return record->schema_version == MDP_STORAGE_RECORD_SCHEMA_VERSION &&
           record->sequence == expected_sequence &&
           record->payload_length <= CONFIG_MDP_STORAGE_MAX_PAYLOAD &&
           record->crc32 == mdp_storage_record_crc32(record);
}

static int storage_read_sequence(uint32_t sequence, struct mdp_storage_record *record)
{
    int rc = nvs_read_safe(record_id(sequence), record, sizeof(*record));
    if (rc == (int)sizeof(*record))
        return storage_record_valid(record, sequence) ? 0 : -EBADMSG;
    if (rc == -ENOENT) return -ENOENT;
    return (rc < 0) ? rc : -EBADMSG;
}

static int storage_init(void *context, uint32_t *next_sequence)
{
    ARG_UNUSED(context);
    if (next_sequence == NULL) return -EINVAL;
    int rc = mdp_zephyr_nvs_init();
    if (rc != 0) return rc;

    uint32_t persisted_next = 1U;
    rc = nvs_read_safe(MDP_NVS_RECORD_NEXT, &persisted_next, sizeof(persisted_next));
    if (rc == (int)sizeof(persisted_next) && persisted_next != 0U) {
        /* The record is committed before the sequence checkpoint. Reconcile
         * records committed immediately before a power loss but not yet
         * reflected in the checkpoint. Stop at the first gap or invalid slot. */
        uint32_t candidate = persisted_next;
        for (uint32_t scanned = 0U; scanned < MDP_NVS_RECORD_COUNT; ++scanned) {
            struct mdp_storage_record record;
            if (storage_read_sequence(candidate, &record) != 0) break;
            if (candidate == UINT32_MAX) return -EOVERFLOW;
            candidate++;
        }
        *next_sequence = candidate;
        return 0;
    }
    if (rc != -ENOENT && rc != 0 && rc != -EBADMSG) return rc;

    /* Missing/corrupt checkpoint: reconstruct from valid ring entries. A bad
     * historical record is isolated and skipped; it does not poison the log. */
    uint32_t highest = 0U;
    for (uint32_t slot = 0U; slot < MDP_NVS_RECORD_COUNT; ++slot) {
        struct mdp_storage_record record;
        int read_rc = nvs_read_safe((uint16_t)(MDP_NVS_RECORD_BASE + slot),
                                    &record, sizeof(record));
        if (read_rc != (int)sizeof(record)) continue;
        if (record.schema_version != MDP_STORAGE_RECORD_SCHEMA_VERSION ||
            record.sequence == 0U ||
            record.payload_length > CONFIG_MDP_STORAGE_MAX_PAYLOAD ||
            record.crc32 != mdp_storage_record_crc32(&record)) continue;
        if (record.sequence > highest) highest = record.sequence;
    }
    if (highest == UINT32_MAX) return -EOVERFLOW;
    *next_sequence = highest + 1U;
    if (*next_sequence == 0U) *next_sequence = 1U;
    return 0;
}

static int storage_append(void *context, const struct mdp_storage_record *record)
{
    ARG_UNUSED(context);
    if (!ready || record == NULL) return -EINVAL;
    uint32_t next = record->sequence + 1U;
    if (next == 0U) return -EOVERFLOW;
    /* Commit payload first. If power fails before the checkpoint write,
     * storage_init() discovers this valid record and advances the sequence. */
    int rc = nvs_write_safe(record_id(record->sequence), record, sizeof(*record));
    if (rc < 0) return rc;
    rc = nvs_write_safe(MDP_NVS_RECORD_NEXT, &next, sizeof(next));
    return (rc < 0) ? rc : 0;
}

static int storage_read(void *context, uint32_t sequence, struct mdp_storage_record *record)
{
    ARG_UNUSED(context);
    if (!ready || record == NULL || sequence == 0U) return -EINVAL;
    int rc = nvs_read_safe( record_id(sequence), record, sizeof(*record));
    if (rc == (int)sizeof(*record) && record->sequence != sequence) return -ENOENT;
    return (rc < 0) ? rc : ((rc == (int)sizeof(*record)) ? 0 : -EBADMSG);
}

static int storage_flush(void *context)
{
    ARG_UNUSED(context);
    return ready ? 0 : -ENODEV; /* NVS writes are committed synchronously by nvs_write(). */
}

static const struct mdp_storage_ops storage_ops = {
    .init = storage_init, .append = storage_append, .read = storage_read, .flush = storage_flush
};
static const struct mdp_storage_backend storage_backend = { .ops = &storage_ops, .context = NULL };

int mdp_zephyr_nvs_register_storage(void)
{
    int rc = mdp_zephyr_nvs_init();
    return (rc == 0) ? mdp_storage_register_backend(&storage_backend) : rc;
}

static int config_load(void *context, struct mdp_runtime_config *config)
{
    ARG_UNUSED(context);
    uint8_t buf_a[sizeof(struct config_envelope)];
    uint8_t buf_b[sizeof(struct config_envelope)];
    struct mdp_runtime_config cfg_a;
    struct mdp_runtime_config cfg_b;
    uint32_t rev_a = 0U;
    uint32_t rev_b = 0U;
    int ra;
    int rb;
    bool va;
    bool vb;

    if (!ready || config == NULL) {
        return -EINVAL;
    }

    memset(buf_a, 0, sizeof(buf_a));
    memset(buf_b, 0, sizeof(buf_b));
    ra = nvs_read_safe(MDP_NVS_CONFIG_SLOT_A, buf_a, sizeof(buf_a));
    rb = nvs_read_safe(MDP_NVS_CONFIG_SLOT_B, buf_b, sizeof(buf_b));
    va = config_decode_slot(buf_a, ra, &rev_a, &cfg_a);
    vb = config_decode_slot(buf_b, rb, &rev_b, &cfg_b);
    if (!va && !vb) {
        if ((ra != -ENOENT && ra != 0) || (rb != -ENOENT && rb != 0)) {
            return -EBADMSG;
        }
        return -ENOENT;
    }
    *config = (!vb || (va && rev_a >= rev_b)) ? cfg_a : cfg_b;
    return 0;
}

static int config_save_atomic(void *context, const struct mdp_runtime_config *config)
{
    ARG_UNUSED(context);
    struct config_envelope env;
    if (!ready || config == NULL || config->revision == 0U) return -EINVAL;
    memset(&env, 0, sizeof(env));
    env.magic = CONFIG_ENVELOPE_MAGIC;
    env.revision = config->revision;
    env.config = *config;
    env.crc = config_crc(&env);
    uint16_t id = (config->revision & 1U) ? MDP_NVS_CONFIG_SLOT_A : MDP_NVS_CONFIG_SLOT_B;
    int rc = nvs_write_safe( id, &env, sizeof(env));
    return (rc < 0) ? rc : 0;
}

static const struct mdp_config_backend_ops config_ops = {
    .load = config_load, .save_atomic = config_save_atomic
};
static const struct mdp_config_backend config_backend = { .ops = &config_ops, .context = NULL };

int mdp_zephyr_nvs_register_config(void)
{
    int rc = mdp_zephyr_nvs_init();
    return (rc == 0) ? mdp_config_register_backend(&config_backend) : rc;
}

/* Two NVS IDs per calibration instance provide a previous-good copy. The
 * record is written to its revision-selected slot; NVS publishes metadata
 * only after data is written. A torn newest write therefore leaves the
 * previous slot available. Instance slots are bounded and collision-free. */
struct calibration_envelope {
    uint32_t magic;
    uint32_t envelope_version;
    struct mdp_calibration_record record;
    uint32_t crc;
};
#define MDP_NVS_CALIBRATION_MAGIC 0x4D444341U
#define MDP_NVS_CALIBRATION_VERSION 1U
static uint32_t calibration_envelope_crc(const struct calibration_envelope *e)
{ return crc32_ieee((const uint8_t *)e, offsetof(struct calibration_envelope, crc)); }
static uint16_t calibration_slot_id(uint16_t slot, bool newer)
{ return (uint16_t)(MDP_NVS_CALIBRATION_BASE + ((uint16_t)slot * 2U) + (newer ? 1U : 0U)); }
static bool calibration_envelope_valid(const struct calibration_envelope *e)
{ return e->magic == MDP_NVS_CALIBRATION_MAGIC &&
         e->envelope_version == MDP_NVS_CALIBRATION_VERSION &&
         e->crc == calibration_envelope_crc(e) &&
         e->record.schema_version == MDP_CALIBRATION_SCHEMA_VERSION &&
         e->record.instance_id[0] != '\0' &&
         memchr(e->record.instance_id, '\0', sizeof(e->record.instance_id)) != NULL &&
         e->record.crc32 == mdp_calibration_crc32(&e->record); }
static int calibration_read_slot(uint16_t slot, bool newer, struct calibration_envelope *e)
{
    int rc = nvs_read_safe(calibration_slot_id(slot, newer), e, sizeof(*e));
    if (rc == -ENOENT) return -ENOENT;
    if (rc != (int)sizeof(*e) || !calibration_envelope_valid(e)) return -EBADMSG;
    return 0;
}
static int calibration_load(void *ctx, const char *instance_id,
                            struct mdp_calibration_record *record)
{
    ARG_UNUSED(ctx);
    if (!ready || instance_id == NULL || record == NULL || instance_id[0] == '\0' ||
        strlen(instance_id) >= MDP_CALIBRATION_INSTANCE_MAX) return -EINVAL;
    bool corrupt = false;
    for (uint16_t slot = 0U; slot < MDP_NVS_CALIBRATION_INSTANCES; ++slot) {
        struct calibration_envelope a, b;
        int ra = calibration_read_slot(slot, false, &a);
        int rb = calibration_read_slot(slot, true, &b);
        if (ra == -EBADMSG || rb == -EBADMSG) corrupt = true;
        bool va = (ra == 0 && strcmp(a.record.instance_id, instance_id) == 0);
        bool vb = (rb == 0 && strcmp(b.record.instance_id, instance_id) == 0);
        if (va || vb) {
            *record = (!vb || (va && a.record.revision >= b.record.revision)) ? a.record : b.record;
            return 0;
        }
    }
    return corrupt ? -EBADMSG : -ENOENT;
}
static int calibration_store_atomic(void *ctx, const struct mdp_calibration_record *record)
{
    ARG_UNUSED(ctx);
    if (!ready || record == NULL || record->instance_id[0] == '\0' ||
        strlen(record->instance_id) >= MDP_CALIBRATION_INSTANCE_MAX || record->revision == 0U)
        return -EINVAL;
    int selected = -1;
    bool corrupt = false;
    for (uint16_t slot = 0U; slot < MDP_NVS_CALIBRATION_INSTANCES; ++slot) {
        struct calibration_envelope a, b;
        int ra = calibration_read_slot(slot, false, &a);
        int rb = calibration_read_slot(slot, true, &b);
        if (ra == -EBADMSG || rb == -EBADMSG) corrupt = true;
        if ((ra == 0 && strcmp(a.record.instance_id, record->instance_id) == 0) ||
            (rb == 0 && strcmp(b.record.instance_id, record->instance_id) == 0)) {
            selected = (int)slot; break;
        }
        if (selected < 0 && ra == -ENOENT && rb == -ENOENT) selected = (int)slot;
    }
    if (selected < 0) return corrupt ? -EBADMSG : -ENOSPC;
    struct calibration_envelope env;
    memset(&env, 0, sizeof(env));
    env.magic = MDP_NVS_CALIBRATION_MAGIC;
    env.envelope_version = MDP_NVS_CALIBRATION_VERSION;
    env.record = *record;
    env.crc = calibration_envelope_crc(&env);
    int rc = nvs_write_safe(calibration_slot_id((uint16_t)selected,
                              (record->revision & 1U) != 0U), &env, sizeof(env));
    return rc < 0 ? rc : 0;
}
static const struct mdp_calibration_backend_ops calibration_ops = {
    .load = calibration_load, .store_atomic = calibration_store_atomic
};
static const struct mdp_calibration_backend calibration_backend = {
    .ops = &calibration_ops, .context = NULL
};
int mdp_zephyr_nvs_register_calibration(void)
{
    int rc = mdp_zephyr_nvs_init();
    return (rc == 0) ? mdp_calibration_register_backend(&calibration_backend) : rc;
}

struct net_entry { uint32_t magic; uint16_t schema_version; uint16_t reserved; struct mdp_net_message message; uint32_t crc; };
#define MDP_NVS_NET_MAGIC 0x4D44504EU
#define MDP_NVS_NET_SCHEMA 1U
static uint32_t net_entry_crc(const struct net_entry *e)
{ return crc32_ieee((const uint8_t *)e, offsetof(struct net_entry, crc)); }
static int net_load(void *ctx, struct mdp_net_message *messages, size_t capacity,
                    size_t *count, uint32_t *next_sequence)
{
    ARG_UNUSED(ctx);
    if (!ready || messages == NULL || count == NULL || next_sequence == NULL) return -EINVAL;
    *count = 0U; *next_sequence = 1U;
    uint32_t persisted_next = 1U;
    int meta_rc = nvs_read_safe(MDP_NVS_OUTBOX_NEXT, &persisted_next, sizeof(persisted_next));
    if (meta_rc == (int)sizeof(persisted_next) && persisted_next != 0U) *next_sequence = persisted_next;
    else if (meta_rc != -ENOENT && meta_rc != 0) return -EBADMSG;
    for (uint16_t slot = 0U; slot < MDP_NVS_OUTBOX_COUNT; ++slot) {
        struct net_entry e;
        int rc = nvs_read_safe( (uint16_t)(MDP_NVS_OUTBOX_BASE + slot), &e, sizeof(e));
        if (rc == -ENOENT) continue;
        if (rc != (int)sizeof(e) || e.magic != MDP_NVS_NET_MAGIC || e.schema_version != MDP_NVS_NET_SCHEMA || e.crc != net_entry_crc(&e)) return -EBADMSG;
        if (*count >= capacity) return -ENOSPC;
        messages[*count] = e.message;
        (*count)++;
        if (e.message.sequence >= *next_sequence) {
            if (e.message.sequence == UINT32_MAX) return -EOVERFLOW;
            *next_sequence = e.message.sequence + 1U;
        }
    }
    /* Replay in sequence order even when deleted NVS slots have been reused. */
    for (size_t i = 1U; i < *count; ++i) {
        struct mdp_net_message key = messages[i];
        size_t j = i;
        while (j > 0U && messages[j - 1U].sequence > key.sequence) {
            messages[j] = messages[j - 1U];
            --j;
        }
        messages[j] = key;
    }
    return 0;
}
static int net_save(void *ctx, const struct mdp_net_message *message)
{
    ARG_UNUSED(ctx);
    if (!ready || message == NULL || message->sequence == 0U) return -EINVAL;
    struct net_entry e;
    int free_slot = -1;
    for (uint16_t slot = 0U; slot < MDP_NVS_OUTBOX_COUNT; ++slot) {
        struct net_entry old;
        int rc = nvs_read_safe( (uint16_t)(MDP_NVS_OUTBOX_BASE + slot), &old, sizeof(old));
        if (rc == -ENOENT) { if (free_slot < 0) free_slot = slot; continue; }
        if (rc != (int)sizeof(old) || old.magic != MDP_NVS_NET_MAGIC || old.schema_version != MDP_NVS_NET_SCHEMA || old.crc != net_entry_crc(&old)) return -EBADMSG;
        if (old.message.sequence == message->sequence) { free_slot = slot; break; }
    }
    if (free_slot < 0) return -ENOSPC;
    uint32_t next = (message->sequence == UINT32_MAX) ? UINT32_MAX : message->sequence + 1U;
    int rc = nvs_write_safe(MDP_NVS_OUTBOX_NEXT, &next, sizeof(next));
    if (rc < 0) return rc;
    memset(&e, 0, sizeof(e)); e.magic = MDP_NVS_NET_MAGIC; e.schema_version = MDP_NVS_NET_SCHEMA; e.message = *message; e.crc = net_entry_crc(&e);
    rc = nvs_write_safe((uint16_t)(MDP_NVS_OUTBOX_BASE + free_slot), &e, sizeof(e));
    return (rc < 0) ? rc : 0;
}
static int net_remove(void *ctx, uint32_t sequence)
{
    ARG_UNUSED(ctx);
    if (!ready || sequence == 0U) return -EINVAL;
    for (uint16_t slot = 0U; slot < MDP_NVS_OUTBOX_COUNT; ++slot) {
        struct net_entry e;
        int rc = nvs_read_safe( (uint16_t)(MDP_NVS_OUTBOX_BASE + slot), &e, sizeof(e));
        if (rc == -ENOENT) continue;
        if (rc != (int)sizeof(e) || e.magic != MDP_NVS_NET_MAGIC || e.schema_version != MDP_NVS_NET_SCHEMA || e.crc != net_entry_crc(&e)) return -EBADMSG;
        if (e.message.sequence == sequence) return nvs_delete_safe( (uint16_t)(MDP_NVS_OUTBOX_BASE + slot));
    }
    return -ENOENT;
}
static const struct mdp_net_persistence_ops net_persist_ops = {
    .load = net_load, .save = net_save, .remove = net_remove
};
static const struct mdp_net_persistence net_persistence = {
    .ops = &net_persist_ops, .context = NULL
};
int mdp_zephyr_nvs_register_net_outbox(void)
{
    int rc = mdp_zephyr_nvs_init();
    return (rc == 0) ? mdp_net_register_persistence(&net_persistence) : rc;
}

#define MDP_NVS_WIFI_CFG_ID 0x3200U

int mdp_zephyr_nvs_wifi_config_save(const void *data, size_t length)
{
    int rc;

    if (data == NULL || length == 0U) {
        return -EINVAL;
    }
    rc = mdp_zephyr_nvs_init();
    if (rc != 0) {
        return rc;
    }
    return nvs_write_safe(MDP_NVS_WIFI_CFG_ID, data, length);
}

int mdp_zephyr_nvs_wifi_config_load(void *data, size_t length)
{
    int rc;

    if (data == NULL || length == 0U) {
        return -EINVAL;
    }
    rc = mdp_zephyr_nvs_init();
    if (rc != 0) {
        return rc;
    }
    rc = nvs_read_safe(MDP_NVS_WIFI_CFG_ID, data, length);
    if (rc == (int)length) {
        return 0;
    }
    if (rc == -ENOENT) {
        return -ENOENT;
    }
    return (rc < 0) ? rc : -EBADMSG;
}
#else
int mdp_zephyr_nvs_init(void) { return -ENOTSUP; }
int mdp_zephyr_nvs_register_storage(void) { return -ENOTSUP; }
int mdp_zephyr_nvs_register_config(void) { return -ENOTSUP; }
int mdp_zephyr_nvs_register_calibration(void) { return -ENOTSUP; }
int mdp_zephyr_nvs_register_net_outbox(void) { return -ENOTSUP; }
bool mdp_zephyr_nvs_is_ready(void) { return false; }
int mdp_zephyr_nvs_wifi_config_save(const void *data, size_t length)
{
    (void)data;
    (void)length;
    return -ENOTSUP;
}
int mdp_zephyr_nvs_wifi_config_load(void *data, size_t length)
{
    (void)data;
    (void)length;
    return -ENOTSUP;
}
#endif
