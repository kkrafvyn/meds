#include <errno.h>
#include <limits.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_waveform_view.h"

struct waveform_ring {
    int32_t samples[MDP_WAVEFORM_VIEW_POINTS];
    size_t head;
    size_t count;
    enum mdp_unit unit;
    enum mdp_quality quality;
    uint32_t sample_rate_hz;
    uint64_t first_sample_timestamp_us;
    uint32_t sequence;
    uint32_t sequence_gap_count;
    bool sequence_initialized;
    bool history_wrapped;
    uint64_t last_sample_timestamp_us;
    uint32_t sample_period_us;
};

static struct waveform_ring rings[MDP_WAVEFORM_CHANNEL_COUNT];
static struct mdp_waveform_calibration calibrations[MDP_WAVEFORM_CHANNEL_COUNT];
static struct k_spinlock waveform_lock;
static void set_pixel(uint16_t *canvas, uint16_t pitch, int x, int y, uint16_t color);
static void draw_line(uint16_t *canvas, uint16_t pitch, int x0, int y0,
                      int x1, int y1, uint16_t color);

int mdp_waveform_view_init(void)
{
    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    memset(rings, 0, sizeof(rings));
    memset(calibrations, 0, sizeof(calibrations));
    k_spin_unlock(&waveform_lock, key);
    return 0;
}

int mdp_waveform_view_push(enum mdp_waveform_channel channel,
                           const int32_t *samples, size_t sample_count,
                           uint32_t sample_rate_hz, enum mdp_unit unit,
                           enum mdp_quality quality,
                           uint64_t first_sample_timestamp_us,
                           uint32_t sequence)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT ||
        samples == NULL || sample_count == 0U || sample_rate_hz == 0U ||
        sample_rate_hz > 1000000U ||
        sample_count > MDP_WAVEFORM_VIEW_POINTS || unit == MDP_UNIT_UNKNOWN ||
        quality < MDP_QUALITY_UNKNOWN || quality > MDP_QUALITY_SIMULATED) {
        return -EINVAL;
    }

    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    struct waveform_ring *ring = &rings[channel];
    if (ring->sequence_initialized && sequence != (ring->sequence + 1U)) {
        ++ring->sequence_gap_count;
    }
    const uint32_t incoming_period_us = 1000000U / sample_rate_hz;
    const bool timebase_changed = ring->count != 0U &&
                                  ring->sample_rate_hz != sample_rate_hz;
    if (timebase_changed) {
        /* A rate change starts a new display history so mixed timebases are
         * never presented as one uniformly sampled trace. */
        ring->head = 0U;
        ring->count = 0U;
        ring->history_wrapped = false;
        ring->first_sample_timestamp_us = first_sample_timestamp_us;
    }
    const size_t free_slots = MDP_WAVEFORM_VIEW_POINTS - ring->count;
    const size_t overwritten = sample_count > free_slots ? sample_count - free_slots : 0U;
    if (overwritten > 0U) {
        ring->history_wrapped = true;
        if (overwritten >= ring->count) {
            ring->first_sample_timestamp_us = first_sample_timestamp_us +
                ((uint64_t)(overwritten - ring->count) * incoming_period_us);
        } else if (ring->sample_period_us != 0U) {
            ring->first_sample_timestamp_us +=
                (uint64_t)overwritten * ring->sample_period_us;
        }
    } else if (ring->count == 0U) {
        ring->first_sample_timestamp_us = first_sample_timestamp_us;
    }
    for (size_t i = 0; i < sample_count; ++i) {
        ring->samples[ring->head] = samples[i];
        ring->head = (ring->head + 1U) % MDP_WAVEFORM_VIEW_POINTS;
        if (ring->count < MDP_WAVEFORM_VIEW_POINTS) {
            ++ring->count;
        }
    }
    ring->unit = unit;
    ring->quality = quality;
    ring->sample_rate_hz = sample_rate_hz;
    ring->last_sample_timestamp_us = first_sample_timestamp_us +
        (((uint64_t)(sample_count - 1U) * 1000000ULL) / sample_rate_hz);
    ring->sample_period_us = incoming_period_us;
    ring->sequence = sequence;
    ring->sequence_initialized = true;
    k_spin_unlock(&waveform_lock, key);
    return 0;
}

int mdp_waveform_view_snapshot(enum mdp_waveform_channel channel,
                               int32_t *samples, size_t capacity,
                               size_t *sample_count,
                               struct mdp_waveform_metadata *metadata)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT ||
        samples == NULL || capacity == 0U || sample_count == NULL) {
        return -EINVAL;
    }
    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    const struct waveform_ring *ring = &rings[channel];
    const size_t count = MIN(ring->count, capacity);
    if (count == 0U) {
        *sample_count = 0U;
        if (metadata != NULL) {
            memset(metadata, 0, sizeof(*metadata));
        }
        k_spin_unlock(&waveform_lock, key);
        return -ENODATA;
    }

    const size_t oldest = (ring->head + MDP_WAVEFORM_VIEW_POINTS - ring->count) %
                          MDP_WAVEFORM_VIEW_POINTS;
    const size_t skip = ring->count - count;
    int32_t min_value = INT32_MAX;
    int32_t max_value = INT32_MIN;
    for (size_t i = 0; i < count; ++i) {
        const int32_t value = ring->samples[(oldest + skip + i) %
                                            MDP_WAVEFORM_VIEW_POINTS];
        samples[i] = value;
        if (value < min_value) min_value = value;
        if (value > max_value) max_value = value;
    }
    *sample_count = count;
    if (metadata != NULL) {
        metadata->unit = ring->unit;
        metadata->quality = ring->quality;
        metadata->sample_rate_hz = ring->sample_rate_hz;
        metadata->first_sample_timestamp_us = ring->first_sample_timestamp_us;
        metadata->sequence = ring->sequence;
        metadata->sample_count = count;
        metadata->minimum = min_value;
        metadata->maximum = max_value;
        metadata->last_sample_timestamp_us = ring->last_sample_timestamp_us;
        metadata->sample_period_us = ring->sample_period_us;
        metadata->sequence_gap_count = ring->sequence_gap_count;
        metadata->history_wrapped = ring->history_wrapped;
        metadata->calibrated = calibrations[channel].valid;
        metadata->engineering_unit = calibrations[channel].valid ?
            calibrations[channel].engineering_unit : MDP_UNIT_UNKNOWN;
        metadata->calibration_revision = calibrations[channel].calibration_revision;
    }
    k_spin_unlock(&waveform_lock, key);
    return 0;
}

int mdp_waveform_calibration_set(enum mdp_waveform_channel channel,
                                 const struct mdp_waveform_calibration *cal)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT || cal == NULL)
        return -EINVAL;
    if (cal->valid && (cal->gain_denominator == 0 ||
        cal->engineering_unit == MDP_UNIT_UNKNOWN ||
        cal->calibration_revision == 0U)) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    calibrations[channel] = *cal;
    k_spin_unlock(&waveform_lock, key);
    return 0;
}

int mdp_waveform_calibration_get(enum mdp_waveform_channel channel,
                                 struct mdp_waveform_calibration *cal)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT || cal == NULL)
        return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    *cal = calibrations[channel];
    k_spin_unlock(&waveform_lock, key);
    return cal->valid ? 0 : -ENODATA;
}

int mdp_waveform_view_render_calibrated_rgb565(
    enum mdp_waveform_channel channel, uint16_t *canvas, uint16_t width,
    uint16_t height, uint16_t pitch_pixels, size_t canvas_bytes,
    int32_t engineering_min, int32_t engineering_max,
    uint16_t background, uint16_t grid, uint16_t trace)
{
    struct mdp_waveform_calibration cal;
    int rc = mdp_waveform_calibration_get(channel, &cal);
    if (rc != 0) return rc;
    if (engineering_min >= engineering_max || canvas == NULL || width < 2U ||
        height < 2U || pitch_pixels < width ||
        (size_t)height > SIZE_MAX / ((size_t)pitch_pixels * sizeof(uint16_t)) ||
        canvas_bytes < (size_t)height * pitch_pixels * sizeof(uint16_t)) return -EINVAL;
    int32_t raw[MDP_WAVEFORM_VIEW_POINTS]; size_t count = 0U;
    rc = mdp_waveform_view_snapshot(channel, raw, ARRAY_SIZE(raw), &count, NULL);
    if (rc != 0) return rc;
    for (uint16_t y=0; y<height; ++y)
        for (uint16_t x=0; x<width; ++x) canvas[(size_t)y*pitch_pixels+x]=background;
    for (unsigned int d=1; d<5; ++d) {
        uint16_t gx=(uint16_t)(((uint32_t)width*d)/5U), gy=(uint16_t)(((uint32_t)height*d)/5U);
        for (uint16_t y=0; y<height; ++y) set_pixel(canvas,pitch_pixels,gx,y,grid);
        for (uint16_t x=0; x<width; ++x) set_pixel(canvas,pitch_pixels,x,gy,grid);
    }
    int px=0, py=0;
    const int64_t range=(int64_t)engineering_max-engineering_min;
    for (size_t i=0; i<count; ++i) {
        int64_t eng=((int64_t)raw[i]-cal.raw_zero)*cal.gain_numerator;
        eng=eng/cal.gain_denominator+cal.engineering_offset;
        int y;
        if (eng <= engineering_min) {
            y = (int)height - 1;
        } else if (eng >= engineering_max) {
            y = 0;
        } else {
            int64_t scaled=(eng-engineering_min)*(height-1U);
            y=(int)(height-1U)-(int)(scaled/range);
        }
        int x=count==1U ? width/2U : (int)(((uint64_t)i*(width-1U))/(count-1U));
        if (i) draw_line(canvas,pitch_pixels,px,py,x,y,trace);
        else set_pixel(canvas,pitch_pixels,x,y,trace);
        px=x; py=y;
    }
    return 0;
}

int mdp_waveform_view_clear(enum mdp_waveform_channel channel)
{
    if (channel < 0 || channel >= MDP_WAVEFORM_CHANNEL_COUNT) {
        return -EINVAL;
    }
    k_spinlock_key_t key = k_spin_lock(&waveform_lock);
    memset(&rings[channel], 0, sizeof(rings[channel]));
    k_spin_unlock(&waveform_lock, key);
    return 0;
}

static void set_pixel(uint16_t *canvas, uint16_t pitch, int x, int y,
                      uint16_t color)
{
    if (x >= 0 && y >= 0) {
        canvas[(size_t)y * pitch + (size_t)x] = color;
    }
}

static void draw_line(uint16_t *canvas, uint16_t pitch, int x0, int y0,
                      int x1, int y1, uint16_t color)
{
    int dx = (x1 > x0) ? x1 - x0 : x0 - x1;
    int sx = (x0 < x1) ? 1 : -1;
    int dy = (y1 > y0) ? y0 - y1 : y1 - y0;
    int sy = (y0 < y1) ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        set_pixel(canvas, pitch, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        const int twice = 2 * error;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}

int mdp_waveform_view_render_rgb565(enum mdp_waveform_channel channel,
                                    uint16_t *canvas, uint16_t width,
                                    uint16_t height, uint16_t pitch_pixels,
                                    size_t canvas_bytes, int32_t min_value,
                                    int32_t max_value, uint16_t background,
                                    uint16_t grid, uint16_t trace)
{
    if (canvas == NULL || width < 2U || height < 2U ||
        pitch_pixels < width || min_value >= max_value ||
        (size_t)pitch_pixels > SIZE_MAX / sizeof(uint16_t) ||
        (size_t)height > SIZE_MAX / ((size_t)pitch_pixels * sizeof(uint16_t)) ||
        canvas_bytes < (size_t)height * pitch_pixels * sizeof(uint16_t)) {
        return -EINVAL;
    }

    int32_t samples[MDP_WAVEFORM_VIEW_POINTS];
    size_t count = 0U;
    int rc = mdp_waveform_view_snapshot(channel, samples,
                                       ARRAY_SIZE(samples), &count, NULL);
    if (rc != 0) return rc;

    for (uint16_t y = 0; y < height; ++y) {
        for (uint16_t x = 0; x < width; ++x) {
            canvas[(size_t)y * pitch_pixels + x] = background;
        }
    }
    for (unsigned int division = 1U; division < 5U; ++division) {
        const uint16_t gx = (uint16_t)(((uint32_t)width * division) / 5U);
        const uint16_t gy = (uint16_t)(((uint32_t)height * division) / 5U);
        for (uint16_t y = 0; y < height; ++y) set_pixel(canvas, pitch_pixels, gx, y, grid);
        for (uint16_t x = 0; x < width; ++x) set_pixel(canvas, pitch_pixels, x, gy, grid);
    }

    const int64_t range = (int64_t)max_value - (int64_t)min_value;
    int previous_x = 0;
    int previous_y = 0;
    for (size_t i = 0; i < count; ++i) {
        const int x = (count == 1U) ? (width / 2U) :
            (int)(((uint64_t)i * (width - 1U)) / (count - 1U));
        int64_t scaled = ((int64_t)samples[i] - min_value) * (height - 1U);
        int y = (int)(height - 1U) - (int)(scaled / range);
        if (y < 0) y = 0;
        if (y >= height) y = height - 1;
        if (i != 0U) {
            draw_line(canvas, pitch_pixels, previous_x, previous_y, x, y, trace);
        } else {
            set_pixel(canvas, pitch_pixels, x, y, trace);
        }
        previous_x = x;
        previous_y = y;
    }
    return 0;
}
