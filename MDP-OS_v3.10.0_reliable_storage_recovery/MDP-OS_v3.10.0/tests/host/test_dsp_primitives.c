#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>

#include "mdp/mdp_dsp.h"

static bool near_float(float left, float right, float tolerance)
{
    return fabsf(left - right) <= tolerance;
}

static void test_biquad(void)
{
    struct mdp_dsp_biquad filter;
    const struct mdp_dsp_biquad_coefficients identity = {
        .b0 = 1.0f, .b1 = 0.0f, .b2 = 0.0f, .a1 = 0.0f, .a2 = 0.0f
    };
    const struct mdp_dsp_biquad_coefficients average_two = {
        .b0 = 0.5f, .b1 = 0.5f, .b2 = 0.0f, .a1 = 0.0f, .a2 = 0.0f
    };
    const struct mdp_dsp_biquad_coefficients unstable = {
        .b0 = 1.0f, .b1 = 0.0f, .b2 = 0.0f, .a1 = 0.0f, .a2 = 1.1f
    };

    assert(mdp_dsp_biquad_init(&filter, &identity) == 0);
    assert(near_float(mdp_dsp_biquad_process(&filter, 12.5f), 12.5f, 0.0001f));
    assert(mdp_dsp_biquad_init(&filter, &average_two) == 0);
    assert(near_float(mdp_dsp_biquad_process(&filter, 2.0f), 1.0f, 0.0001f));
    assert(near_float(mdp_dsp_biquad_process(&filter, 4.0f), 3.0f, 0.0001f));
    mdp_dsp_biquad_reset(&filter);
    assert(near_float(mdp_dsp_biquad_process(&filter, 4.0f), 2.0f, 0.0001f));
    assert(mdp_dsp_biquad_init(&filter, &unstable) == -ERANGE);
    assert(mdp_dsp_biquad_init(NULL, &identity) == -EINVAL);
}

static void test_dc_tracker(void)
{
    struct mdp_dsp_dc_tracker tracker;
    float dc;
    float ac;

    assert(mdp_dsp_dc_tracker_init(&tracker, 0.1f) == 0);
    assert(mdp_dsp_dc_tracker_process(&tracker, 1000.0f, &dc, &ac) == 0);
    assert(near_float(dc, 1000.0f, 0.0001f));
    assert(near_float(ac, 0.0f, 0.0001f));
    assert(mdp_dsp_dc_tracker_process(&tracker, 1100.0f, &dc, &ac) == 0);
    assert(near_float(dc, 1010.0f, 0.0001f));
    assert(near_float(ac, 90.0f, 0.0001f));
    assert(mdp_dsp_dc_tracker_init(&tracker, 0.0f) == -EINVAL);
}

static void feed_peak_cycle(struct mdp_dsp_peak_detector *detector,
                            uint64_t start_us,
                            uint64_t peak_us,
                            bool should_detect)
{
    const float values[] = { 0.0f, 2.0f, 6.0f, 10.0f, 6.0f, 2.0f, 0.0f };
    struct mdp_dsp_peak_event event;
    bool got_peak = false;

    for (size_t i = 0U; i < sizeof(values) / sizeof(values[0]); ++i) {
        assert(mdp_dsp_peak_detector_process(detector, values[i],
                                             start_us + (uint64_t)i * 10000ULL,
                                             &event) == 0);
        if (event.detected) {
            got_peak = true;
            assert(event.timestamp_us == peak_us);
            assert(near_float(event.amplitude, 10.0f, 0.0001f));
        }
    }
    assert(got_peak == should_detect);
}

static void test_peak_detector(void)
{
    struct mdp_dsp_peak_detector detector;
    struct mdp_dsp_peak_event event;

    assert(mdp_dsp_peak_detector_init(&detector, 5.0f, 100000ULL) == 0);
    feed_peak_cycle(&detector, 0U, 30000ULL, true);
    feed_peak_cycle(&detector, 70000ULL, 100000ULL, false); /* inside refractory period */
    feed_peak_cycle(&detector, 140000ULL, 170000ULL, true);
    assert(mdp_dsp_peak_detector_process(&detector, 1.0f, 210000ULL, &event) == 0);
    assert(mdp_dsp_peak_detector_process(&detector, 1.0f, 210000ULL, &event) == -ERANGE);
}

static void test_window_stats(void)
{
    const int32_t samples[] = { 1, -2, 3, 4 };
    struct mdp_dsp_window_stats stats;

    assert(mdp_dsp_window_stats_compute(samples, 4U, &stats) == 0);
    assert(stats.minimum == -2);
    assert(stats.maximum == 4);
    assert(stats.count == 4U);
    assert(fabs(stats.mean - 1.5) < 0.000001);
    assert(mdp_dsp_window_stats_compute(samples, 0U, &stats) == -EINVAL);
    assert(mdp_dsp_window_stats_compute(NULL, 4U, &stats) == -EINVAL);
}

int main(void)
{
    test_biquad();
    test_dc_tracker();
    test_peak_detector();
    test_window_stats();
    puts("MDP-OS DSP primitive host tests: PASS");
    return 0;
}
