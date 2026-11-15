#ifndef MDP_CALIBRATION_H_
#define MDP_CALIBRATION_H_
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MDP_CALIBRATION_SCHEMA_VERSION 1U
#define MDP_CALIBRATION_INSTANCE_MAX 32U
struct mdp_calibration_record {
    uint32_t schema_version;
    char instance_id[MDP_CALIBRATION_INSTANCE_MAX];
    uint32_t revision;
    int32_t scale_numerator;
    uint32_t scale_denominator;
    int32_t offset;
    int32_t raw_min;
    int32_t raw_max;
    uint32_t crc32;
};
/* Provider must store atomically and return -ENOENT when no record exists. */
struct mdp_calibration_backend_ops {
    int (*load)(void *context, const char *instance_id, struct mdp_calibration_record *record);
    int (*store_atomic)(void *context, const struct mdp_calibration_record *record);
};
struct mdp_calibration_backend { const struct mdp_calibration_backend_ops *ops; void *context; };
uint32_t mdp_calibration_crc32(const struct mdp_calibration_record *record);
int mdp_calibration_register_backend(const struct mdp_calibration_backend *backend);
int mdp_calibration_load(const char *instance_id, struct mdp_calibration_record *record);
int mdp_calibration_commit(const struct mdp_calibration_record *record);
#ifdef __cplusplus
}
#endif
#endif
