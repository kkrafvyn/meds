#ifndef MDP_AI_PROVENANCE_H_
#define MDP_AI_PROVENANCE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S05 AI-016 / AI-017 — model provenance metadata + regression hook. */

struct mdp_ai_provenance {
    const char *model_id;
    const char *model_version;
    const char *dataset_id;
    const char *train_digest_hex;
    uint32_t schema_version;
};

int mdp_ai_provenance_reset(void);
int mdp_ai_provenance_set(const struct mdp_ai_provenance *prov);
int mdp_ai_provenance_get(struct mdp_ai_provenance *out);
bool mdp_ai_provenance_compatible(uint32_t expected_schema);

/* Returns 0 if observed metric within tolerance of baseline. */
int mdp_ai_regression_check(float baseline, float observed, float abs_tol);

#ifdef __cplusplus
}
#endif

#endif /* MDP_AI_PROVENANCE_H_ */
