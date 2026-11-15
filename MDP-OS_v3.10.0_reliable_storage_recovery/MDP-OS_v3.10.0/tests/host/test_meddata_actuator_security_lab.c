#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_actuator_guard.h"
#include "mdp/mdp_board_security.h"
#include "mdp/mdp_meddata_context.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_meddata_observation.h"
#include "mdp/mdp_security.h"
#include "mdp/mdp_storage.h"

#define MEM_CAP 8U
struct mem_store {
    struct mdp_storage_record records[MEM_CAP];
    size_t count;
    bool interrupt_next_append;
};

static struct mem_store store;

static int mem_init(void *ctx, uint32_t *next)
{
    struct mem_store *s = ctx;
    if (s == NULL || next == NULL) {
        return -EINVAL;
    }
    *next = (s->count == 0U) ? 1U : s->records[s->count - 1U].sequence + 1U;
    return 0;
}

static int mem_append(void *ctx, const struct mdp_storage_record *rec)
{
    struct mem_store *s = ctx;
    if (s == NULL || rec == NULL) {
        return -EINVAL;
    }
    if (s->interrupt_next_append) {
        s->interrupt_next_append = false;
        return -EIO;
    }
    if (s->count >= MEM_CAP) {
        return -ENOSPC;
    }
    s->records[s->count++] = *rec;
    return 0;
}

static int mem_read(void *ctx, uint32_t seq, struct mdp_storage_record *rec)
{
    struct mem_store *s = ctx;
    if (s == NULL || rec == NULL) {
        return -EINVAL;
    }
    for (size_t i = 0U; i < s->count; ++i) {
        if (s->records[i].sequence == seq) {
            *rec = s->records[i];
            return 0;
        }
    }
    return -ENOENT;
}

static int mem_flush(void *ctx)
{
    return (ctx == NULL) ? -EINVAL : 0;
}

static const struct mdp_storage_ops mem_ops = {
    .init = mem_init, .append = mem_append, .read = mem_read, .flush = mem_flush
};
static const struct mdp_storage_backend mem_be = { .ops = &mem_ops, .context = &store };

static void test_meddata(void)
{
    struct mdp_meddata_context ctx = {
        .patient_ref_id = 42U,
        .encounter_id = 7U,
        .site_id = "lab-a",
        .timezone_offset_minutes = 0
    };
    struct mdp_measurement m = {
        .parameter = MDP_PARAM_HEART_RATE,
        .quality = MDP_QUALITY_VALID,
        .value = 72.0f,
        .unit = "bpm",
        .source = "host_test",
        .timestamp_uptime_ms = 1000U,
        .sequence = 1U
    };
    struct mdp_meddata_observation obs;
    struct mdp_meddata_context got;
    uint8_t buf[512];
    size_t len = 0U;
    struct mdp_meddata_export_request req;

    mdp_meddata_reset_for_test();
    assert(mdp_meddata_context_get(&got) == -ENODATA);
    assert(mdp_meddata_context_set(&ctx) == 0);
    assert(mdp_meddata_context_get(&got) == 0);
    assert(got.encounter_id == 7U);

    assert(mdp_meddata_observation_from_measurement(&m, "LOINC", "8867-4", &obs) == 0);
    assert(obs.observation_seq == 1U);
    assert(obs.encounter_id == 7U);

    req.format = MDP_MEDDATA_EXPORT_AUDIT_CSV;
    req.observations = &obs;
    req.observation_count = 1U;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == 0);
    assert(len > 0U);
    assert(strstr((char *)buf, "seq,param") != NULL);

    req.format = MDP_MEDDATA_EXPORT_FHIR_JSON;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == 0);
    assert(strstr((char *)buf, "Observation") != NULL);

    req.format = MDP_MEDDATA_EXPORT_HL7;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == 0);
    assert(strstr((char *)buf, "ORU^R01") != NULL);

    req.format = MDP_MEDDATA_EXPORT_DICOM;
    assert(mdp_meddata_export_encode(&req, buf, sizeof(buf), &len) == -ENOTSUP);
}

static void test_actuator_guard(void)
{
    struct mdp_actuator_command cmd = {
        .id = MDP_ACTUATOR_THERAPY_OUTPUT,
        .commanded_value = 10,
        .max_abs_value = 20U,
        .requires_feedback = true
    };
    struct mdp_actuator_feedback fb = {
        .id = MDP_ACTUATOR_THERAPY_OUTPUT,
        .measured_value = 10,
        .feedback_valid = true
    };

    assert(mdp_actuator_guard_reset() == 0);
    assert(mdp_actuator_guard_validate(&cmd) == 0);
    assert(mdp_actuator_guard_verify_feedback(&cmd, &fb) == 0);

    cmd.commanded_value = 100;
    assert(mdp_actuator_guard_validate(&cmd) == -ERANGE);
    assert(mdp_actuator_guard_therapy_blocked());

    assert(mdp_actuator_guard_reset() == 0);
    cmd.commanded_value = 10;
    assert(mdp_actuator_guard_validate(&cmd) == 0);
    fb.feedback_valid = false;
    assert(mdp_actuator_guard_verify_feedback(&cmd, &fb) == -EIO);
    assert(mdp_actuator_guard_therapy_blocked());
}

static void test_esp32s3_security_lab_evidence(void)
{
    struct mdp_security_evidence ev;

    assert(mdp_board_security_esp32s3_install_hooks() == 0);
    /* Before lab fill: all false (ADR-0002). */
    assert(mdp_board_security_collect(&ev) == 0);
    assert(!ev.secure_boot_active);
    assert(!ev.debug_interface_locked);

    mdp_board_security_esp32s3_set_lab_evidence(true, true, true, true, true, true, true);
    assert(mdp_board_security_collect(&ev) == 0);
    assert(ev.secure_boot_active);
    assert(ev.flash_encryption_active);
    assert(ev.debug_interface_locked);
    assert(ev.signed_update_enforced);
    assert(ev.rollback_protection_enforced);
    assert(ev.trusted_rng_ready);
    assert(ev.secure_credential_store_ready);
}

static void test_storage_powercut_proxy(void)
{
    const uint8_t payload[] = { 1, 2, 3 };
    uint32_t seq = 0U;
    struct mdp_storage_diagnostics diag;

    memset(&store, 0, sizeof(store));
    assert(mdp_storage_register_backend(&mem_be) == 0 ||
           mdp_storage_register_backend(&mem_be) == -EALREADY);
    assert(mdp_storage_init() == 0);

    assert(mdp_storage_append(9U, 1U, payload, sizeof(payload), &seq) == 0);
    store.interrupt_next_append = true;
    assert(mdp_storage_append(9U, 2U, payload, sizeof(payload), &seq) == -EIO);
    assert(mdp_storage_get_diagnostics(&diag) == 0);
    assert(diag.write_errors >= 1U);
    /* Simulated reboot/recovery: re-init; prior good records remain isolatable. */
    assert(mdp_storage_init() == 0);
    assert(mdp_storage_append(9U, 3U, payload, sizeof(payload), &seq) == 0);
}

int main(void)
{
    test_meddata();
    test_actuator_guard();
    test_esp32s3_security_lab_evidence();
    test_storage_powercut_proxy();
    puts("meddata_actuator_security_lab: PASS");
    return 0;
}
