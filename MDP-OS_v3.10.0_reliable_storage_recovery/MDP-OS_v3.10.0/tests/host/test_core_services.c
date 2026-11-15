#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_config.h"
#include "mdp/mdp_health.h"
#include "mdp/mdp_storage.h"
#include "mdp/mdp_time.h"

#define MEM_RECORD_CAPACITY 4U
struct memory_store {
    struct mdp_storage_record records[MEM_RECORD_CAPACITY];
    size_t count;
    bool fail_append;
};

static struct memory_store memory_store;
static struct mdp_runtime_config persisted_config;
static bool persisted_config_present;
static bool config_save_failure;

static int test_config_load(void *context, struct mdp_runtime_config *config)
{
    (void)context;
    if (!persisted_config_present) return -ENOENT;
    *config = persisted_config;
    return 0;
}

static int test_config_save(void *context, const struct mdp_runtime_config *config)
{
    (void)context;
    if (config_save_failure) return -EIO;
    persisted_config = *config;
    persisted_config_present = true;
    return 0;
}

static const struct mdp_config_backend_ops test_config_ops = {
    .load = test_config_load, .save_atomic = test_config_save
};
static const struct mdp_config_backend test_config_backend = {
    .ops = &test_config_ops, .context = NULL
};
static size_t test_sensor_count;
static uint32_t test_dropped_frames;

size_t mdp_sensor_count(void)
{
    return test_sensor_count;
}

uint32_t mdp_stream_dropped_frames(void)
{
    return test_dropped_frames;
}

static int memory_init(void *context, uint32_t *next_sequence)
{
    struct memory_store *store = context;
    if (store == NULL || next_sequence == NULL) return -EINVAL;
    *next_sequence = (store->count == 0U) ? 1U : store->records[store->count - 1U].sequence + 1U;
    return 0;
}

static int memory_append(void *context, const struct mdp_storage_record *record)
{
    struct memory_store *store = context;
    if (store == NULL || record == NULL) return -EINVAL;
    if (store->fail_append) return -EIO;
    if (store->count >= MEM_RECORD_CAPACITY) return -ENOSPC;
    store->records[store->count++] = *record;
    return 0;
}

static int memory_read(void *context, uint32_t sequence, struct mdp_storage_record *record)
{
    struct memory_store *store = context;
    if (store == NULL || record == NULL) return -EINVAL;
    for (size_t i = 0U; i < store->count; ++i) {
        if (store->records[i].sequence == sequence) {
            *record = store->records[i];
            return 0;
        }
    }
    return -ENOENT;
}

static int memory_flush(void *context)
{
    return (context == NULL) ? -EINVAL : 0;
}

static const struct mdp_storage_ops memory_ops = {
    .init = memory_init,
    .append = memory_append,
    .read = memory_read,
    .flush = memory_flush
};

static const struct mdp_storage_backend memory_backend = {
    .ops = &memory_ops,
    .context = &memory_store
};

static void test_time_service(void)
{
    uint64_t epoch_ms = 0U;
    enum mdp_time_source source = MDP_TIME_SOURCE_NONE;
    struct mdp_time_status status;

    assert(mdp_time_init() == 0);
    assert(mdp_time_monotonic_ms() > 0U);
    assert(mdp_time_get_wall_clock(&epoch_ms, &source) == -ENODATA);
    assert(mdp_time_set_wall_clock(1700000000000ULL, MDP_TIME_SOURCE_RTC) == 0);
    assert(mdp_time_get_wall_clock(&epoch_ms, &source) == 0);
    assert(epoch_ms >= 1700000000000ULL);
    assert(source == MDP_TIME_SOURCE_RTC);
    assert(mdp_time_get_status(&status) == 0);
    assert(status.wall_clock_valid);
}

static void test_config_service(void)
{
    struct mdp_runtime_config config;
    struct mdp_runtime_config applied;
    struct mdp_config_status status;

    memset(&persisted_config, 0, sizeof(persisted_config));
    persisted_config.schema_version = MDP_CONFIG_SCHEMA_VERSION - 1U;
    persisted_config.revision = 7U;
    persisted_config.diagnostics_period_ms = 3000U;
    persisted_config.storage_flush_period_ms = 750U;
    persisted_config_present = true;
    assert(mdp_config_register_backend(&test_config_backend) == 0);
    assert(mdp_config_init() == 0);
    assert(mdp_config_get_status(&status) == 0);
    assert(status.recovery_state == MDP_CONFIG_RECOVERY_MIGRATED);
    assert(status.active_revision == 8U);
    assert(persisted_config.schema_version == MDP_CONFIG_SCHEMA_VERSION);
    assert(persisted_config.revision == 8U);
    assert(mdp_config_get(&config) == 0);
    assert(config.schema_version == MDP_CONFIG_SCHEMA_VERSION);
    assert(config.revision == 8U);
    assert(config.diagnostics_period_ms == 3000U);
    assert(config.storage_flush_period_ms == 750U);

    config.diagnostics_period_ms = 2000U;
    config.storage_flush_period_ms = 500U;
    assert(mdp_config_update(&config, &applied) == 0);
    assert(applied.revision == 9U);
    assert(applied.diagnostics_period_ms == 2000U);
    assert(persisted_config.revision == 9U);

    config.diagnostics_period_ms = 1U;
    assert(mdp_config_update(&config, NULL) == -ERANGE);
    config.diagnostics_period_ms = 2000U;
    config.schema_version = 99U;
    assert(mdp_config_update(&config, NULL) == -EINVAL);

    /* Invalid persisted values must not become active. Recover to bounded
     * defaults, persist the recovery record, and expose a diagnostic state. */
    persisted_config.schema_version = MDP_CONFIG_SCHEMA_VERSION;
    persisted_config.revision = 10U;
    persisted_config.diagnostics_period_ms = 1U;
    persisted_config.storage_flush_period_ms = 500U;
    assert(mdp_config_init() == 0);
    assert(mdp_config_get_status(&status) == 0);
    assert(status.recovery_state == MDP_CONFIG_RECOVERY_DEFAULTS_RESTORED);
    assert(status.recovery_error == -ERANGE);
    assert(mdp_config_get(&config) == 0);
    assert(config.diagnostics_period_ms == 5000U);
    assert(config.storage_flush_period_ms == 1000U);
    assert(persisted_config.diagnostics_period_ms == 5000U);
}

static void test_storage_service(void)
{
    const uint8_t payload[] = {0x10U, 0x20U, 0x30U};
    struct mdp_storage_record record;
    struct mdp_storage_diagnostics diagnostics;
    uint32_t sequence = 0U;

    memset(&memory_store, 0, sizeof(memory_store));
    assert(mdp_storage_get_state() == MDP_STORAGE_STATE_UNINITIALIZED);
    assert(mdp_storage_init() == -ENODEV);
    assert(mdp_storage_get_state() == MDP_STORAGE_STATE_UNAVAILABLE);

    assert(mdp_storage_register_backend(&memory_backend) == 0);
    assert(mdp_storage_register_backend(&memory_backend) == -EALREADY);
    assert(mdp_storage_init() == 0);
    assert(mdp_storage_get_state() == MDP_STORAGE_STATE_READY);

    assert(mdp_storage_append(1U, 1234U, payload, sizeof(payload), &sequence) == 0);
    assert(sequence == 1U);
    assert(memory_store.count == 1U);
    assert(mdp_storage_read(sequence, &record) == 0);
    assert(record.payload_length == sizeof(payload));
    assert(memcmp(record.payload, payload, sizeof(payload)) == 0);
    assert(record.crc32 == mdp_storage_record_crc32(&record));
    assert(mdp_storage_flush() == 0);

    memory_store.records[0].payload[0] ^= 0x01U;
    assert(mdp_storage_read(sequence, &record) == -EBADMSG);
    assert(mdp_storage_get_state() == MDP_STORAGE_STATE_READY);
    assert(mdp_storage_get_diagnostics(&diagnostics) == 0);
    assert(diagnostics.corrupt_records == 1U);
    assert(diagnostics.appended_records == 1U);
    assert(diagnostics.last_error == -EBADMSG);
    /* A single corrupt historical record must not disable new acquisition
     * records or healthy storage operations. */
    assert(mdp_storage_append(1U, 1235U, payload, sizeof(payload), &sequence) == 0);
    assert(sequence == 2U);
    assert(mdp_storage_flush() == 0);
}

static void test_health_snapshot(void)
{
    struct mdp_health_snapshot snapshot;

    test_sensor_count = 0U;
    test_dropped_frames = 2U;
    assert(mdp_health_set_security_ready(true) == 0);
    assert(mdp_health_set_safety_ready(true) == 0);
    assert(mdp_health_snapshot_get(&snapshot) == 0);
    assert(snapshot.wall_clock_valid);
    assert(snapshot.storage_state == MDP_STORAGE_STATE_READY);
    assert(snapshot.registered_sensors == 0U);
    assert(snapshot.dropped_stream_frames == 2U);
    assert((snapshot.flags & MDP_HEALTH_FLAG_WALL_CLOCK_UNSYNCED) == 0U);
    assert((snapshot.flags & MDP_HEALTH_FLAG_STORAGE_DEGRADED) == 0U);
    assert((snapshot.flags & MDP_HEALTH_FLAG_NO_SENSORS) != 0U);
    assert((snapshot.flags & MDP_HEALTH_FLAG_STREAM_DROPS) != 0U);
    assert((snapshot.flags & MDP_HEALTH_FLAG_SECURITY_DEGRADED) == 0U);
    assert(mdp_health_run_post() == 0);
    assert(mdp_health_post_result() == MDP_POST_PASS);
    assert(mdp_health_snapshot_get(NULL) == -EINVAL);
}

int main(void)
{
    test_time_service();
    test_config_service();
    test_storage_service();
    test_health_snapshot();
    puts("core_services: PASS");
    return 0;
}
