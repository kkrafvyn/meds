#ifndef MDP_MEDDATA_OBSERVATION_H_
#define MDP_MEDDATA_OBSERVATION_H_

#include <stdint.h>

#include "mdp/mdp_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/* S04 MEDDATA-003 — device observation record contract (docs-first stub). */

struct mdp_meddata_observation {
    struct mdp_measurement measurement;
    uint32_t observation_seq;
    uint32_t encounter_id;
    const char *code_system;
    const char *code;
};

int mdp_meddata_observation_from_measurement(const struct mdp_measurement *m,
                                             const char *code_system,
                                             const char *code,
                                             struct mdp_meddata_observation *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_MEDDATA_OBSERVATION_H_ */
