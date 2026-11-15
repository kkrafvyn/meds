#ifndef MDP_STORAGE_H_
#define MDP_STORAGE_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_STORAGE_MAX_PAYLOAD
#define CONFIG_MDP_STORAGE_MAX_PAYLOAD 192U
#endif

#define MDP_STORAGE_RECORD_SCHEMA_VERSION 1U

struct mdp_storage_record {
    uint32_t schema_version;
    uint32_t record_type;
    uint32_t sequence;
    uint64_t monotonic_timestamp_ms;
    uint16_t payload_length;
    uint16_t reserved;
    uint32_t crc32;
    uint8_t payload[CONFIG_MDP_STORAGE_MAX_PAYLOAD];
};

enum mdp_storage_state {
    MDP_STORAGE_STATE_UNINITIALIZED = 0,
    MDP_STORAGE_STATE_UNAVAILABLE,
    MDP_STORAGE_STATE_READY,
    MDP_STORAGE_STATE_DEGRADED
};

struct mdp_storage_ops {
    int (*init)(void *context, uint32_t *next_sequence);
    int (*append)(void *context, const struct mdp_storage_record *record);
    int (*read)(void *context, uint32_t sequence, struct mdp_storage_record *record);
    int (*flush)(void *context);
};

struct mdp_storage_diagnostics {
    uint32_t next_sequence;
    uint32_t appended_records;
    uint32_t read_errors;
    uint32_t corrupt_records;
    uint32_t write_errors;
    int last_error;
};

struct mdp_storage_backend {
    const struct mdp_storage_ops *ops;
    void *context;
};

int mdp_storage_register_backend(const struct mdp_storage_backend *backend);
int mdp_storage_init(void);
int mdp_storage_append(uint32_t record_type,
                       uint64_t monotonic_timestamp_ms,
                       const void *payload,
                       size_t payload_length,
                       uint32_t *sequence);
int mdp_storage_read(uint32_t sequence, struct mdp_storage_record *record);
int mdp_storage_flush(void);
enum mdp_storage_state mdp_storage_get_state(void);
int mdp_storage_get_diagnostics(struct mdp_storage_diagnostics *diagnostics);
uint32_t mdp_storage_record_crc32(const struct mdp_storage_record *record);

#ifdef __cplusplus
}
#endif

#endif /* MDP_STORAGE_H_ */
