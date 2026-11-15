#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_meddata_context.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_meddata_observation.h"

#ifndef MDP_MEDDATA_OUTBOX_CAP
#define MDP_MEDDATA_OUTBOX_CAP 16U
#endif

static struct mdp_meddata_context g_ctx;
static bool g_ctx_set;
static uint32_t g_obs_seq = 1U;
static bool g_export_allowed = true;
static struct mdp_meddata_observation g_outbox[MDP_MEDDATA_OUTBOX_CAP];
static uint32_t g_outbox_head;
static uint32_t g_outbox_tail;
static uint32_t g_outbox_count;

int mdp_meddata_context_set(const struct mdp_meddata_context *ctx)
{
    if (ctx == NULL) {
        return -EINVAL;
    }
    g_ctx = *ctx;
    g_ctx_set = true;
    return 0;
}

int mdp_meddata_context_get(struct mdp_meddata_context *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!g_ctx_set) {
        return -ENODATA;
    }
    *out = g_ctx;
    return 0;
}

int mdp_meddata_observation_from_measurement(const struct mdp_measurement *m,
                                             const char *code_system,
                                             const char *code,
                                             struct mdp_meddata_observation *out)
{
    if (m == NULL || out == NULL) {
        return -EINVAL;
    }
    if (mdp_measurement_validate(m) != 0) {
        return -EBADMSG;
    }
    memset(out, 0, sizeof(*out));
    out->measurement = *m;
    out->observation_seq = g_obs_seq++;
    out->encounter_id = g_ctx_set ? g_ctx.encounter_id : 0U;
    out->code_system = code_system;
    out->code = code;
    return 0;
}

static int encode_audit_csv(const struct mdp_meddata_export_request *req,
                            uint8_t *out, size_t out_cap, size_t *out_len)
{
    size_t used = 0U;
    int n;

    if (out_cap < 32U) {
        return -ENOSPC;
    }
    n = snprintf((char *)out, out_cap, "seq,param,value,quality,encounter\n");
    if (n < 0 || (size_t)n >= out_cap) {
        return -ENOSPC;
    }
    used = (size_t)n;

    for (size_t i = 0U; i < req->observation_count; ++i) {
        const struct mdp_meddata_observation *o = &req->observations[i];
        n = snprintf((char *)out + used, out_cap - used, "%u,%d,%.6f,%d,%u\n",
                     (unsigned)o->observation_seq, (int)o->measurement.parameter,
                     (double)o->measurement.value, (int)o->measurement.quality,
                     (unsigned)o->encounter_id);
        if (n < 0 || (size_t)n >= out_cap - used) {
            return -ENOSPC;
        }
        used += (size_t)n;
    }
    *out_len = used;
    return 0;
}

static int encode_fhir_json_minimal(const struct mdp_meddata_export_request *req,
                                    uint8_t *out, size_t out_cap, size_t *out_len)
{
    /* Minimal Observation bundle stub for harness tests — not a full FHIR stack. */
    size_t used = 0U;
    int n;

    n = snprintf((char *)out, out_cap, "{\"resourceType\":\"Bundle\",\"entry\":[");
    if (n < 0 || (size_t)n >= out_cap) {
        return -ENOSPC;
    }
    used = (size_t)n;

    for (size_t i = 0U; i < req->observation_count; ++i) {
        const struct mdp_meddata_observation *o = &req->observations[i];
        const char *code = (o->code != NULL) ? o->code : "unknown";
        n = snprintf((char *)out + used, out_cap - used,
                     "%s{\"resource\":{\"resourceType\":\"Observation\",\"id\":\"%u\","
                     "\"code\":{\"coding\":[{\"code\":\"%s\"}]},"
                     "\"valueQuantity\":{\"value\":%.6f}}}",
                     (i == 0U) ? "" : ",", (unsigned)o->observation_seq, code,
                     (double)o->measurement.value);
        if (n < 0 || (size_t)n >= out_cap - used) {
            return -ENOSPC;
        }
        used += (size_t)n;
    }
    n = snprintf((char *)out + used, out_cap - used, "]}");
    if (n < 0 || (size_t)n >= out_cap - used) {
        return -ENOSPC;
    }
    used += (size_t)n;
    *out_len = used;
    return 0;
}

static int encode_hl7_oru_stub(const struct mdp_meddata_export_request *req,
                               uint8_t *out, size_t out_cap, size_t *out_len)
{
    /* Minimal ORU^R01-like stub for harness tests — not a full HL7 stack. */
    size_t used = 0U;
    int n = snprintf((char *)out, out_cap, "MSH|^~\\&|MDP-OS|DEV|||ORU^R01\r");
    if (n < 0 || (size_t)n >= out_cap) {
        return -ENOSPC;
    }
    used = (size_t)n;
    for (size_t i = 0U; i < req->observation_count; ++i) {
        const struct mdp_meddata_observation *o = &req->observations[i];
        const char *code = (o->code != NULL) ? o->code : "UNK";
        n = snprintf((char *)out + used, out_cap - used,
                     "OBX|%u|NM|%s||%.6f\r", (unsigned)(i + 1U), code,
                     (double)o->measurement.value);
        if (n < 0 || (size_t)n >= out_cap - used) {
            return -ENOSPC;
        }
        used += (size_t)n;
    }
    *out_len = used;
    return 0;
}

static int encode_ieee11073_stub(const struct mdp_meddata_export_request *req,
                                 uint8_t *out, size_t out_cap, size_t *out_len)
{
    /* Compact text stub representing a metric list for harness binding. */
    size_t used = 0U;
    int n = snprintf((char *)out, out_cap, "11073-METRIC-LIST;");
    if (n < 0 || (size_t)n >= out_cap) {
        return -ENOSPC;
    }
    used = (size_t)n;
    for (size_t i = 0U; i < req->observation_count; ++i) {
        const struct mdp_meddata_observation *o = &req->observations[i];
        n = snprintf((char *)out + used, out_cap - used, "%u=%.6f;",
                     (unsigned)o->measurement.parameter,
                     (double)o->measurement.value);
        if (n < 0 || (size_t)n >= out_cap - used) {
            return -ENOSPC;
        }
        used += (size_t)n;
    }
    *out_len = used;
    return 0;
}

int mdp_meddata_outbox_reset(void)
{
    g_outbox_head = 0U;
    g_outbox_tail = 0U;
    g_outbox_count = 0U;
    return 0;
}

int mdp_meddata_outbox_enqueue(const struct mdp_meddata_observation *obs)
{
    if (obs == NULL) {
        return -EINVAL;
    }
    if (g_outbox_count >= MDP_MEDDATA_OUTBOX_CAP) {
        return -ENOSPC;
    }
    g_outbox[g_outbox_tail] = *obs;
    g_outbox_tail = (g_outbox_tail + 1U) % MDP_MEDDATA_OUTBOX_CAP;
    g_outbox_count++;
    return 0;
}

int mdp_meddata_outbox_dequeue(struct mdp_meddata_observation *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (g_outbox_count == 0U) {
        return -ENODATA;
    }
    *out = g_outbox[g_outbox_head];
    g_outbox_head = (g_outbox_head + 1U) % MDP_MEDDATA_OUTBOX_CAP;
    g_outbox_count--;
    return 0;
}

uint32_t mdp_meddata_outbox_count(void)
{
    return g_outbox_count;
}

int mdp_meddata_privacy_set_export_allowed(bool allowed)
{
    g_export_allowed = allowed;
    return 0;
}

bool mdp_meddata_privacy_export_allowed(void)
{
    return g_export_allowed;
}

int mdp_meddata_privacy_clear_context(void)
{
    memset(&g_ctx, 0, sizeof(g_ctx));
    g_ctx_set = false;
    /* Drop queued observations that may retain encounter / patient linkage. */
    (void)mdp_meddata_outbox_reset();
    return 0;
}

int mdp_meddata_export_encode(const struct mdp_meddata_export_request *req,
                              uint8_t *out, size_t out_cap, size_t *out_len)
{
    if (req == NULL || out == NULL || out_len == NULL) {
        return -EINVAL;
    }
    if (!g_export_allowed) {
        return -EACCES;
    }
    if (req->observations == NULL && req->observation_count != 0U) {
        return -EINVAL;
    }

    switch (req->format) {
    case MDP_MEDDATA_EXPORT_AUDIT_CSV:
        return encode_audit_csv(req, out, out_cap, out_len);
    case MDP_MEDDATA_EXPORT_FHIR_JSON:
        return encode_fhir_json_minimal(req, out, out_cap, out_len);
    case MDP_MEDDATA_EXPORT_HL7:
        return encode_hl7_oru_stub(req, out, out_cap, out_len);
    case MDP_MEDDATA_EXPORT_IEEE11073:
        return encode_ieee11073_stub(req, out, out_cap, out_len);
    case MDP_MEDDATA_EXPORT_DICOM:
        return -ENOTSUP;
    case MDP_MEDDATA_EXPORT_NONE:
    default:
        return -EINVAL;
    }
}

void mdp_meddata_reset_for_test(void)
{
    memset(&g_ctx, 0, sizeof(g_ctx));
    g_ctx_set = false;
    g_obs_seq = 1U;
    g_export_allowed = true;
    (void)mdp_meddata_outbox_reset();
}
