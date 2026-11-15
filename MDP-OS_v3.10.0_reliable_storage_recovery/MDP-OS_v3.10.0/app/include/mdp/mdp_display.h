#ifndef MDP_DISPLAY_H_
#define MDP_DISPLAY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct device;

#ifdef CONFIG_MDP_DISPLAY
#include <zephyr/drivers/display.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_DISPLAY_MAX_INSTANCES
#define MDP_DISPLAY_MAX_INSTANCES 4
#endif
#define MDP_DISPLAY_ID_MAX 24

enum mdp_display_route {
    MDP_DISPLAY_ROUTE_STATUS = 0,
    MDP_DISPLAY_ROUTE_WAVEFORM,
    MDP_DISPLAY_ROUTE_ALARM,
    MDP_DISPLAY_ROUTE_CONFIGURATION,
    MDP_DISPLAY_ROUTE_DEBUG,
    MDP_DISPLAY_ROUTE_COUNT
};

struct mdp_display_info {
    uint16_t width;
    uint16_t height;
    uint32_t supported_pixel_formats;
    uint32_t screen_info;
#ifdef CONFIG_MDP_DISPLAY
    enum display_pixel_format current_pixel_format;
    enum display_orientation orientation;
#endif
    bool ready;
    bool e_paper;
};

struct mdp_display_region {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t pitch_pixels;
    size_t buffer_size;
    bool frame_incomplete;
};

enum mdp_display_backend_flags {
    MDP_DISPLAY_BACKEND_ACCELERATED = (1U << 0),
    MDP_DISPLAY_BACKEND_DMA = (1U << 1),
    MDP_DISPLAY_BACKEND_CACHE_MAINTENANCE = (1U << 2),
    MDP_DISPLAY_BACKEND_DOUBLE_BUFFERED = (1U << 3)
};

/* Board-specific renderer/DMA providers register per display. write_region()
 * must not return until the display/DMA engine no longer reads the supplied
 * buffer. The ordinary Zephyr display_write() path is used when no provider is
 * registered or when the provider returns -ENOTSUP. */
struct mdp_display_render_backend {
    uint32_t flags;
    size_t buffer_alignment;
    size_t pitch_alignment_bytes;
    int (*write_region)(const struct device *display,
                        const struct mdp_display_region *region,
                        const void *pixels, void *user_data);
    void (*cache_clean)(const void *pixels, size_t length, void *user_data);
    /* Optional board renderer for dedicated display-local alarm presentation.
     * The callback must not be the sole safety alarm path. */
    int (*present_alarm)(const struct device *display, bool active,
                         uint8_t priority, uint32_t alarm_code,
                         const char *title, const char *detail,
                         void *user_data);
    /* Optional panel/controller low-power transition. `sleep=true` requests
     * panel sleep; false requests panel wake. The display driver must still
     * be responsible for controller-specific sequencing and delays. */
    int (*set_power_state)(const struct device *display, bool sleep,
                           void *user_data);
};

struct mdp_touch_state {
    int32_t x;
    int32_t y;
    bool pressed;
    uint64_t timestamp_ms;
    bool valid;
};

struct mdp_touch_calibration {
    int32_t raw_x_min;
    int32_t raw_x_max;
    int32_t raw_y_min;
    int32_t raw_y_max;
    uint16_t screen_width;
    uint16_t screen_height;
    bool swap_xy;
    bool invert_x;
    bool invert_y;
    bool enabled;
    /* Optional 3-point affine transform in signed Q16.16. Equations:
     * x = (a*raw_x + b*raw_y + c) >> 16; y = (d*raw_x + e*raw_y + f) >> 16.
     * If enabled, this transform supersedes range/swap/invert mapping. */
    bool affine_enabled;
    int32_t affine_q16[6];
};

typedef void (*mdp_touch_callback_t)(const struct mdp_touch_state *state,
                                     void *user_data);

/* Product/board NVM adapter for persistent, versioned calibration. The
 * adapter must provide atomic replacement or its own journal/CRC protection. */
struct mdp_touch_calibration_storage_ops {
    int (*load)(void *context, struct mdp_touch_calibration *calibration,
                uint32_t *schema_version);
    int (*save)(void *context, const struct mdp_touch_calibration *calibration,
                uint32_t schema_version);
};

/* Primary display is obtained from zephyr,display. Additional independent
 * chosen nodes may be declared as mdp-display-secondary,
 * mdp-display-tertiary, mdp-display-alarm and mdp-display-configuration.
 * Otherwise an exact board adapter registers its DEVICE_DT_GET() device. */
int mdp_display_init(void);
bool mdp_display_is_ready(void);
int mdp_display_get_info(struct mdp_display_info *info);
int mdp_display_blanking(bool blank);
int mdp_display_set_brightness(uint8_t brightness);
int mdp_display_set_contrast(uint8_t contrast);
int mdp_display_set_orientation(
#ifdef CONFIG_MDP_DISPLAY
    enum display_orientation orientation
#else
    int orientation
#endif
);
int mdp_display_set_pixel_format(
#ifdef CONFIG_MDP_DISPLAY
    enum display_pixel_format format
#else
    uint32_t format
#endif
);
int mdp_display_clear(void);
int mdp_display_write(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                      uint16_t pitch_pixels, size_t buffer_size,
                      const void *pixels, bool frame_incomplete);

/* Multi-display registry and routing. IDs are stable board/profile names such
 * as "primary", "status-lcd" or "alarm-panel". */
int mdp_display_register_device(const char *id, const struct device *device,
                                bool make_primary);
int mdp_display_unregister_device(const char *id);
size_t mdp_display_count(void);
int mdp_display_id_at(size_t index, char *id, size_t id_size);
int mdp_display_get_info_by_id(const char *id, struct mdp_display_info *info);
int mdp_display_select_route(enum mdp_display_route route, const char *id);
int mdp_display_get_route(enum mdp_display_route route, char *id, size_t id_size);
int mdp_display_blanking_by_id(const char *id, bool blank);
int mdp_display_set_brightness_by_id(const char *id, uint8_t brightness);
int mdp_display_set_hardware_power_state_by_id(const char *id, bool sleep);
int mdp_display_write_to(const char *id, const struct mdp_display_region *region,
                         const void *pixels);
int mdp_display_write_route(enum mdp_display_route route,
                            const struct mdp_display_region *region,
                            const void *pixels);
/* Fan out a frame to every registered display. Each display uses its own
 * registered backend/renderer and native dimensions; caller supplies a frame
 * valid for each target (same geometry/pixel format required). */
int mdp_display_write_all(const struct mdp_display_region *region,
                          const void *pixels, size_t *success_count);
int mdp_display_present_alarm_route(bool active, uint8_t priority,
                                    uint32_t alarm_code, const char *title,
                                    const char *detail);
int mdp_display_render_backend_register(
    const char *id, const struct mdp_display_render_backend *backend,
    void *user_data);
int mdp_display_render_backend_flags(const char *id, uint32_t *flags);

/* Calibration maps the controller's raw coordinate range to logical panel
 * coordinates. This is axis/range calibration; product-level 4/9-point affine
 * calibration can be supplied by a board input driver if needed. */
int mdp_display_touch_calibration_storage_register(
    const struct mdp_touch_calibration_storage_ops *ops, void *context);
int mdp_display_touch_calibration_set(
    const struct mdp_touch_calibration *calibration);
int mdp_display_touch_calibration_get(
    struct mdp_touch_calibration *calibration);
int mdp_display_touch_callback_set(mdp_touch_callback_t callback, void *user_data);
int mdp_display_touch_state_get(struct mdp_touch_state *state);
bool mdp_display_touch_source_is_explicit(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_DISPLAY_H_ */
