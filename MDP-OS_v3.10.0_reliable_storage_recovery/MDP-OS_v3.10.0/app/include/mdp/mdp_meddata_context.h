#ifndef MDP_MEDDATA_CONTEXT_H_
#define MDP_MEDDATA_CONTEXT_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S04 MEDDATA-002 — patient/encounter context interface (docs-first stub). */

struct mdp_meddata_context {
    uint32_t patient_ref_id;
    uint32_t encounter_id;
    const char *site_id;
    int32_t timezone_offset_minutes;
};

int mdp_meddata_context_set(const struct mdp_meddata_context *ctx);
int mdp_meddata_context_get(struct mdp_meddata_context *out);
void mdp_meddata_reset_for_test(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_MEDDATA_CONTEXT_H_ */
