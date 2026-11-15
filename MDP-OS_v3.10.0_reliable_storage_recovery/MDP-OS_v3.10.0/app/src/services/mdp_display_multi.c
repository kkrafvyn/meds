#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_display.h"

LOG_MODULE_REGISTER(mdp_display_multi, LOG_LEVEL_INF);

#if defined(CONFIG_MDP_DISPLAY)
#include <zephyr/drivers/display.h>

#ifndef CONFIG_MDP_DISPLAY_MAX_INSTANCES
#define CONFIG_MDP_DISPLAY_MAX_INSTANCES 4
#endif

struct mdp_display_entry {
    bool used;
    char id[MDP_DISPLAY_ID_MAX];
    const struct device *device;
    struct mdp_display_info info;
    bool backend_registered;
    struct mdp_display_render_backend backend;
    void *backend_user_data;
};

static struct mdp_display_entry entries[CONFIG_MDP_DISPLAY_MAX_INSTANCES];
static char route_ids[MDP_DISPLAY_ROUTE_COUNT][MDP_DISPLAY_ID_MAX];
K_MUTEX_DEFINE(registry_lock);

static int find_entry_locked(const char *id)
{
    for (size_t i = 0; i < ARRAY_SIZE(entries); ++i) {
        if (entries[i].used && strcmp(entries[i].id, id) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int validate_region(const struct mdp_display_entry *entry,
                           const struct mdp_display_region *region,
                           const void *pixels)
{
    if (entry == NULL || region == NULL || pixels == NULL ||
        region->width == 0U || region->height == 0U ||
        region->pitch_pixels < region->width) {
        return -EINVAL;
    }
    if (((uint32_t)region->x + region->width) > entry->info.width ||
        ((uint32_t)region->y + region->height) > entry->info.height) {
        return -ERANGE;
    }
    const uint32_t bpp = DISPLAY_BITS_PER_PIXEL(entry->info.current_pixel_format);
    if (bpp == 0U) {
        return -ENOTSUP;
    }
    const size_t row_bytes = (((size_t)region->pitch_pixels * bpp) + 7U) / 8U;
    if (row_bytes == 0U || region->height > SIZE_MAX / row_bytes ||
        region->buffer_size < row_bytes * region->height ||
        region->buffer_size > UINT32_MAX) {
        return -EMSGSIZE;
    }
    return 0;
}

int mdp_display_register_device(const char *id, const struct device *device,
                                bool make_primary)
{
    if (id == NULL || device == NULL || id[0] == '\0' ||
        strlen(id) >= MDP_DISPLAY_ID_MAX) {
        return -EINVAL;
    }
    if (!device_is_ready(device)) {
        return -ENODEV;
    }

    struct display_capabilities caps;
    memset(&caps, 0, sizeof(caps));
    display_get_capabilities(device, &caps);
    if (caps.x_resolution == 0U || caps.y_resolution == 0U) {
        return -EINVAL;
    }

    k_mutex_lock(&registry_lock, K_FOREVER);
    int index = find_entry_locked(id);
    if (index >= 0) {
        if (entries[index].device != device) {
            k_mutex_unlock(&registry_lock);
            return -EEXIST;
        }
        if (make_primary) {
            for (size_t r = 0; r < MDP_DISPLAY_ROUTE_COUNT; ++r) {
                (void)snprintk(route_ids[r], sizeof(route_ids[r]), "%s", id);
            }
        }
        k_mutex_unlock(&registry_lock);
        return 0;
    }

    for (size_t i = 0; i < ARRAY_SIZE(entries); ++i) {
        if (!entries[i].used) {
            index = (int)i;
            break;
        }
    }
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOMEM;
    }

    struct mdp_display_entry *entry = &entries[index];
    memset(entry, 0, sizeof(*entry));
    entry->used = true;
    memcpy(entry->id, id, strlen(id) + 1U);
    entry->device = device;
    entry->info.width = caps.x_resolution;
    entry->info.height = caps.y_resolution;
    entry->info.supported_pixel_formats = caps.supported_pixel_formats;
    entry->info.screen_info = caps.screen_info;
    entry->info.e_paper = (caps.screen_info & SCREEN_INFO_EPD) != 0U;
    entry->info.current_pixel_format = caps.current_pixel_format;
    entry->info.orientation = caps.current_orientation;
    entry->info.ready = true;

    if (make_primary || route_ids[MDP_DISPLAY_ROUTE_STATUS][0] == '\0') {
        for (size_t r = 0; r < MDP_DISPLAY_ROUTE_COUNT; ++r) {
            (void)snprintk(route_ids[r], sizeof(route_ids[r]), "%s", id);
        }
    }

    k_mutex_unlock(&registry_lock);
    LOG_INF("Registered display '%s' (%ux%u)", id,
            (unsigned int)caps.x_resolution, (unsigned int)caps.y_resolution);
    return 0;
}

int mdp_display_unregister_device(const char *id)
{
    if (id == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    memset(&entries[index], 0, sizeof(entries[index]));
    for (size_t r = 0; r < MDP_DISPLAY_ROUTE_COUNT; ++r) {
        if (strcmp(route_ids[r], id) == 0) {
            route_ids[r][0] = '\0';
        }
    }
    k_mutex_unlock(&registry_lock);
    return 0;
}

size_t mdp_display_count(void)
{
    size_t count = 0U;
    k_mutex_lock(&registry_lock, K_FOREVER);
    for (size_t i = 0; i < ARRAY_SIZE(entries); ++i) {
        if (entries[i].used) {
            ++count;
        }
    }
    k_mutex_unlock(&registry_lock);
    return count;
}

int mdp_display_id_at(size_t index, char *id, size_t id_size)
{
    if (id == NULL || id_size == 0U) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    size_t seen = 0U;
    int rc = -ENOENT;
    for (size_t i = 0; i < ARRAY_SIZE(entries); ++i) {
        if (!entries[i].used) {
            continue;
        }
        if (seen++ == index) {
            const size_t len = strlen(entries[i].id);
            if (len + 1U > id_size) {
                rc = -ENOSPC;
            } else {
                memcpy(id, entries[i].id, len + 1U);
                rc = 0;
            }
            break;
        }
    }
    k_mutex_unlock(&registry_lock);
    return rc;
}

int mdp_display_get_info_by_id(const char *id, struct mdp_display_info *info)
{
    if (id == NULL || info == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    *info = entries[index].info;
    k_mutex_unlock(&registry_lock);
    return info->ready ? 0 : -ENODEV;
}

int mdp_display_select_route(enum mdp_display_route route, const char *id)
{
    if (id == NULL || route < 0 || route >= MDP_DISPLAY_ROUTE_COUNT) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    if (find_entry_locked(id) < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    (void)snprintk(route_ids[route], sizeof(route_ids[route]), "%s", id);
    k_mutex_unlock(&registry_lock);
    return 0;
}

int mdp_display_get_route(enum mdp_display_route route, char *id, size_t id_size)
{
    if (id == NULL || id_size == 0U || route < 0 || route >= MDP_DISPLAY_ROUTE_COUNT) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const char *source = route_ids[route];
    if (source[0] == '\0') {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    const size_t len = strlen(source);
    if (len + 1U > id_size) {
        k_mutex_unlock(&registry_lock);
        return -ENOSPC;
    }
    memcpy(id, source, len + 1U);
    k_mutex_unlock(&registry_lock);
    return 0;
}

int mdp_display_blanking_by_id(const char *id, bool blank)
{
    if (id == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    const struct device *dev = (index >= 0) ? entries[index].device : NULL;
    k_mutex_unlock(&registry_lock);
    if (dev == NULL) {
        return -ENOENT;
    }
    return blank ? display_blanking_on(dev) : display_blanking_off(dev);
}

int mdp_display_set_brightness_by_id(const char *id, uint8_t brightness)
{
    if (id == NULL || brightness > 100U) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    const struct device *dev = (index >= 0) ? entries[index].device : NULL;
    k_mutex_unlock(&registry_lock);
    return dev == NULL ? -ENOENT : display_set_brightness(dev, brightness);
}

int mdp_display_set_hardware_power_state_by_id(const char *id, bool sleep)
{
    if (id == NULL || id[0] == '\0') return -EINVAL;
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    const struct device *device = entries[index].device;
    const struct mdp_display_render_backend backend = entries[index].backend;
    const bool registered = entries[index].backend_registered;
    void *user_data = entries[index].backend_user_data;
    k_mutex_unlock(&registry_lock);
    if (!registered || backend.set_power_state == NULL) return -ENOTSUP;
    return backend.set_power_state(device, sleep, user_data);
}

int mdp_display_write_to(const char *id, const struct mdp_display_region *region,
                         const void *pixels)
{
    if (id == NULL || region == NULL || pixels == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    struct mdp_display_entry snapshot = entries[index];
    k_mutex_unlock(&registry_lock);

    int rc = validate_region(&snapshot, region, pixels);
    if (rc != 0) {
        return rc;
    }
    if (snapshot.backend_registered && snapshot.backend.write_region != NULL) {
        const size_t alignment = snapshot.backend.buffer_alignment;
        if (alignment > 1U && (((uintptr_t)pixels & (alignment - 1U)) != 0U)) {
            return -EINVAL;
        }
        const uint32_t bpp = DISPLAY_BITS_PER_PIXEL(snapshot.info.current_pixel_format);
        const size_t pitch_bytes = (((size_t)region->pitch_pixels * bpp) + 7U) / 8U;
        if (snapshot.backend.pitch_alignment_bytes > 1U &&
            (pitch_bytes % snapshot.backend.pitch_alignment_bytes) != 0U) {
            return -EINVAL;
        }
        if ((snapshot.backend.flags & MDP_DISPLAY_BACKEND_CACHE_MAINTENANCE) != 0U &&
            snapshot.backend.cache_clean == NULL) {
            return -EFAULT;
        }
        if (snapshot.backend.cache_clean != NULL) {
            snapshot.backend.cache_clean(pixels, region->buffer_size,
                                         snapshot.backend_user_data);
        }
        rc = snapshot.backend.write_region(snapshot.device, region, pixels,
                                            snapshot.backend_user_data);
        if (rc != -ENOTSUP) {
            return rc;
        }
    }

    const uint32_t bpp = DISPLAY_BITS_PER_PIXEL(snapshot.info.current_pixel_format);
    struct display_buffer_descriptor desc = {
        .buf_size = (uint32_t)region->buffer_size,
        .width = region->width,
        .height = region->height,
        .pitch = region->pitch_pixels,
        .frame_incomplete = region->frame_incomplete,
    };
    ARG_UNUSED(bpp);
    return display_write(snapshot.device, region->x, region->y, &desc, pixels);
}

int mdp_display_write_route(enum mdp_display_route route,
                            const struct mdp_display_region *region,
                            const void *pixels)
{
    char id[MDP_DISPLAY_ID_MAX];
    int rc = mdp_display_get_route(route, id, sizeof(id));
    return rc == 0 ? mdp_display_write_to(id, region, pixels) : rc;
}

int mdp_display_write_all(const struct mdp_display_region *region,
                          const void *pixels, size_t *success_count)
{
    if (region == NULL || pixels == NULL || success_count == NULL) return -EINVAL;
    *success_count = 0U;
    char ids[CONFIG_MDP_DISPLAY_MAX_INSTANCES][MDP_DISPLAY_ID_MAX];
    size_t count = 0U;
    k_mutex_lock(&registry_lock, K_FOREVER);
    for (size_t i = 0; i < ARRAY_SIZE(entries); ++i) {
        if (entries[i].used && count < ARRAY_SIZE(ids)) {
            memcpy(ids[count], entries[i].id, sizeof(ids[count]));
            ++count;
        }
    }
    k_mutex_unlock(&registry_lock);
    int first_error = -ENODEV;
    for (size_t i = 0; i < count; ++i) {
        int rc = mdp_display_write_to(ids[i], region, pixels);
        if (rc == 0) {
            ++(*success_count);
            first_error = 0;
        } else if (first_error == -ENODEV) {
            first_error = rc;
        }
    }
    return *success_count > 0U ? 0 : first_error;
}

int mdp_display_present_alarm_route(bool active, uint8_t priority,
                                    uint32_t alarm_code, const char *title,
                                    const char *detail)
{
    char id[MDP_DISPLAY_ID_MAX];
    int rc = mdp_display_get_route(MDP_DISPLAY_ROUTE_ALARM, id, sizeof(id));
    if (rc != 0) return rc;

    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    const struct device *device = entries[index].device;
    const struct mdp_display_render_backend backend = entries[index].backend;
    const bool registered = entries[index].backend_registered;
    void *user_data = entries[index].backend_user_data;
    k_mutex_unlock(&registry_lock);

    if (!registered || backend.present_alarm == NULL) return -ENOTSUP;
    return backend.present_alarm(device, active, priority, alarm_code,
                                 title != NULL ? title : "",
                                 detail != NULL ? detail : "", user_data);
}

int mdp_display_render_backend_register(
    const char *id, const struct mdp_display_render_backend *backend,
    void *user_data)
{
    if (id == NULL || backend == NULL ||
        (backend->write_region == NULL && backend->present_alarm == NULL &&
         backend->set_power_state == NULL)) {
        return -EINVAL;
    }
    if ((backend->buffer_alignment != 0U &&
         ((backend->buffer_alignment & (backend->buffer_alignment - 1U)) != 0U)) ||
        (backend->pitch_alignment_bytes != 0U &&
         ((backend->pitch_alignment_bytes & (backend->pitch_alignment_bytes - 1U)) != 0U)) ||
        ((backend->flags & MDP_DISPLAY_BACKEND_CACHE_MAINTENANCE) != 0U &&
         backend->cache_clean == NULL) ||
        ((backend->flags & MDP_DISPLAY_BACKEND_DMA) != 0U &&
         (backend->write_region == NULL || backend->buffer_alignment == 0U)) ||
        ((backend->flags & MDP_DISPLAY_BACKEND_ACCELERATED) != 0U &&
         backend->write_region == NULL)) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    entries[index].backend = *backend;
    entries[index].backend_registered = true;
    entries[index].backend_user_data = user_data;
    k_mutex_unlock(&registry_lock);
    return 0;
}

int mdp_display_render_backend_flags(const char *id, uint32_t *flags)
{
    if (id == NULL || flags == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&registry_lock, K_FOREVER);
    const int index = find_entry_locked(id);
    if (index < 0) {
        k_mutex_unlock(&registry_lock);
        return -ENOENT;
    }
    *flags = entries[index].backend_registered ? entries[index].backend.flags : 0U;
    k_mutex_unlock(&registry_lock);
    return 0;
}

#else
int mdp_display_register_device(const char *id, const struct device *device, bool make_primary)
{ ARG_UNUSED(id); ARG_UNUSED(device); ARG_UNUSED(make_primary); return -ENOTSUP; }
int mdp_display_unregister_device(const char *id) { ARG_UNUSED(id); return -ENOTSUP; }
size_t mdp_display_count(void) { return 0U; }
int mdp_display_id_at(size_t index, char *id, size_t id_size)
{ ARG_UNUSED(index); ARG_UNUSED(id); ARG_UNUSED(id_size); return -ENOTSUP; }
int mdp_display_get_info_by_id(const char *id, struct mdp_display_info *info)
{ ARG_UNUSED(id); ARG_UNUSED(info); return -ENOTSUP; }
int mdp_display_select_route(enum mdp_display_route route, const char *id)
{ ARG_UNUSED(route); ARG_UNUSED(id); return -ENOTSUP; }
int mdp_display_get_route(enum mdp_display_route route, char *id, size_t id_size)
{ ARG_UNUSED(route); ARG_UNUSED(id); ARG_UNUSED(id_size); return -ENOTSUP; }
int mdp_display_blanking_by_id(const char *id, bool blank)
{ ARG_UNUSED(id); ARG_UNUSED(blank); return -ENOTSUP; }
int mdp_display_set_brightness_by_id(const char *id, uint8_t brightness)
{ ARG_UNUSED(id); ARG_UNUSED(brightness); return -ENOTSUP; }
int mdp_display_set_hardware_power_state_by_id(const char *id, bool sleep)
{ ARG_UNUSED(id); ARG_UNUSED(sleep); return -ENOTSUP; }
int mdp_display_write_to(const char *id, const struct mdp_display_region *region, const void *pixels)
{ ARG_UNUSED(id); ARG_UNUSED(region); ARG_UNUSED(pixels); return -ENOTSUP; }
int mdp_display_write_route(enum mdp_display_route route, const struct mdp_display_region *region, const void *pixels)
{ ARG_UNUSED(route); ARG_UNUSED(region); ARG_UNUSED(pixels); return -ENOTSUP; }
int mdp_display_write_all(const struct mdp_display_region *region, const void *pixels, size_t *success_count)
{ ARG_UNUSED(region); ARG_UNUSED(pixels); ARG_UNUSED(success_count); return -ENOTSUP; }
int mdp_display_present_alarm_route(bool active, uint8_t priority, uint32_t alarm_code, const char *title, const char *detail)
{ ARG_UNUSED(active); ARG_UNUSED(priority); ARG_UNUSED(alarm_code); ARG_UNUSED(title); ARG_UNUSED(detail); return -ENOTSUP; }
int mdp_display_render_backend_register(const char *id, const struct mdp_display_render_backend *backend, void *user_data)
{ ARG_UNUSED(id); ARG_UNUSED(backend); ARG_UNUSED(user_data); return -ENOTSUP; }
int mdp_display_render_backend_flags(const char *id, uint32_t *flags)
{ ARG_UNUSED(id); ARG_UNUSED(flags); return -ENOTSUP; }
#endif
