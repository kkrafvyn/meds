#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include "mdp/mdp_production_trace.h"

static struct mdp_production_trace stored;
static bool has_trace;

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length)
{
    for (size_t i = 0U; i < length; ++i) {
        crc ^= bytes[i];
        for (unsigned int bit = 0U; bit < 8U; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return crc;
}

uint32_t mdp_production_trace_crc32(const struct mdp_production_trace *trace)
{
    uint32_t crc = 0xFFFFFFFFU;
    if (trace == NULL) {
        return 0U;
    }
    crc = crc32_update(crc, trace->device_uid, sizeof(trace->device_uid));
    crc = crc32_update(crc, (const uint8_t *)trace->fw_version, sizeof(trace->fw_version));
    crc = crc32_update(crc, (const uint8_t *)trace->board_rev, sizeof(trace->board_rev));
    crc = crc32_update(crc, (const uint8_t *)trace->station_id, sizeof(trace->station_id));
    crc = crc32_update(crc, (const uint8_t *)trace->operator_id, sizeof(trace->operator_id));
    crc = crc32_update(crc, (const uint8_t *)&trace->calibration_id, sizeof(trace->calibration_id));
    return ~crc;
}

int mdp_production_trace_set(const struct mdp_production_trace *trace)
{
    if (trace == NULL) {
        return -EINVAL;
    }
    stored = *trace;
    stored.crc32 = mdp_production_trace_crc32(&stored);
    has_trace = true;
    return 0;
}

int mdp_production_trace_get(struct mdp_production_trace *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!has_trace) {
        return -ENOENT;
    }
    if (mdp_production_trace_crc32(&stored) != stored.crc32) {
        return -EBADMSG;
    }
    *out = stored;
    return 0;
}
