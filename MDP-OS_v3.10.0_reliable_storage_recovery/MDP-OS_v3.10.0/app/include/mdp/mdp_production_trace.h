#ifndef MDP_PRODUCTION_TRACE_H_
#define MDP_PRODUCTION_TRACE_H_

#include <stdint.h>

#include "mdp/mdp_device_identity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_TRACE_BOARD_REV_MAX 16U
#define MDP_TRACE_STATION_MAX 24U
#define MDP_TRACE_OPERATOR_MAX 24U
#define MDP_TRACE_FW_VERSION_MAX 16U

struct mdp_production_trace {
    uint8_t device_uid[MDP_DEVICE_UID_BYTES];
    char fw_version[MDP_TRACE_FW_VERSION_MAX];
    char board_rev[MDP_TRACE_BOARD_REV_MAX];
    char station_id[MDP_TRACE_STATION_MAX];
    char operator_id[MDP_TRACE_OPERATOR_MAX];
    uint32_t calibration_id;
    uint32_t crc32;
};

int mdp_production_trace_set(const struct mdp_production_trace *trace);
int mdp_production_trace_get(struct mdp_production_trace *out);
uint32_t mdp_production_trace_crc32(const struct mdp_production_trace *trace);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PRODUCTION_TRACE_H_ */
