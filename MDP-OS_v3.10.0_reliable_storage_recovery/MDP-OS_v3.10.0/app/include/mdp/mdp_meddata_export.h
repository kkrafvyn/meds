#ifndef MDP_MEDDATA_EXPORT_H_
#define MDP_MEDDATA_EXPORT_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mdp/mdp_meddata_observation.h"

#ifdef __cplusplus
extern "C" {
#endif

/* S04 MEDDATA-008…013 — gateway export hooks (not an embedded hospital DB). */

enum mdp_meddata_export_format {
    MDP_MEDDATA_EXPORT_NONE = 0,
    MDP_MEDDATA_EXPORT_FHIR_JSON,
    MDP_MEDDATA_EXPORT_HL7,
    MDP_MEDDATA_EXPORT_IEEE11073,
    MDP_MEDDATA_EXPORT_DICOM,
    MDP_MEDDATA_EXPORT_AUDIT_CSV
};

struct mdp_meddata_export_request {
    enum mdp_meddata_export_format format;
    const struct mdp_meddata_observation *observations;
    size_t observation_count;
};

int mdp_meddata_export_encode(const struct mdp_meddata_export_request *req,
                              uint8_t *out, size_t out_cap, size_t *out_len);

/* MEDDATA-012 offline sync outbox (device-side queue, not hospital DB). */
int mdp_meddata_outbox_reset(void);
int mdp_meddata_outbox_enqueue(const struct mdp_meddata_observation *obs);
int mdp_meddata_outbox_dequeue(struct mdp_meddata_observation *out);
uint32_t mdp_meddata_outbox_count(void);

/* MEDDATA-014 privacy controls */
int mdp_meddata_privacy_set_export_allowed(bool allowed);
bool mdp_meddata_privacy_export_allowed(void);
int mdp_meddata_privacy_clear_context(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_MEDDATA_EXPORT_H_ */
