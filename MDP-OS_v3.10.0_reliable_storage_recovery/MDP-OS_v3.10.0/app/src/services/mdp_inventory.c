#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_inventory.h"
#include "mdp/mdp_pinmux.h"
#include "mdp/mdp_profile.h"
#include "mdp/mdp_sensor.h"
#include "mdp/mdp_sensor_discovery.h"
#include "mdp/mdp_wifi_ap.h"

static struct mdp_inventory_entry entries[MDP_INVENTORY_MAX_ENTRIES];
static size_t entry_count;
static struct mdp_gpio_inventory_entry gpio_entries[CONFIG_MDP_PINMUX_MAX_PINS];
static size_t gpio_count;
static struct k_mutex inv_lock;
static bool ready;
static int32_t last_gpio_level[CONFIG_MDP_PINMUX_MAX_PINS];
static uint32_t gpio_change_ms[CONFIG_MDP_PINMUX_MAX_PINS];

static enum mdp_inventory_state map_sensor_state(enum mdp_sensor_detect_state state)
{
    switch (state) {
    case MDP_SENSOR_DETECT_PRESENT_READY:
        return MDP_INVENTORY_PRESENT_READY;
    case MDP_SENSOR_DETECT_PRESENT_UNCONFIGURED:
        return MDP_INVENTORY_PRESENT_UNCONFIGURED;
    case MDP_SENSOR_DETECT_PRESENT_DRIVER_FAULT:
        return MDP_INVENTORY_PRESENT_FAULT;
    case MDP_SENSOR_DETECT_NOT_RESPONDING:
        return MDP_INVENTORY_NOT_RESPONDING;
    case MDP_SENSOR_DETECT_IDENTITY_MISMATCH:
    case MDP_SENSOR_DETECT_BUS_UNAVAILABLE:
        return MDP_INVENTORY_PRESENT_FAULT;
    default:
        return MDP_INVENTORY_UNKNOWN;
    }
}

static bool sensor_required(enum mdp_sensor_id id)
{
    size_t count = 0U;
    const struct mdp_sensor_requirement *req = mdp_profile_sensor_requirements(&count);

    if (req == NULL) {
        return false;
    }
    for (size_t i = 0U; i < count; ++i) {
        if (req[i].id == id && req[i].required) {
            return true;
        }
    }
    return false;
}

static const char *gpio_role_name(const struct mdp_pin_descriptor *pin,
                                  const struct mdp_pin_claim *claim,
                                  bool *reserved, bool *conflict)
{
    *reserved = false;
    *conflict = false;
    if ((pin->restrictions & MDP_PIN_RESTRICT_HARD_RESERVED) != 0U ||
        (pin->restrictions & MDP_PIN_RESTRICT_USB) != 0U) {
        *reserved = true;
        return "reserved";
    }
    if ((pin->restrictions & MDP_PIN_RESTRICT_STRAPPING) != 0U) {
        *reserved = true;
        return "strap";
    }
    if (claim != NULL) {
        switch (claim->function) {
        case MDP_PIN_FUNCTION_GPIO_INPUT:
            return "input";
        case MDP_PIN_FUNCTION_GPIO_OUTPUT:
            return "output";
        case MDP_PIN_FUNCTION_GPIO_INTERRUPT:
            return "irq";
        case MDP_PIN_FUNCTION_HW_I2C:
        case MDP_PIN_FUNCTION_HW_SPI:
        case MDP_PIN_FUNCTION_HW_UART:
        case MDP_PIN_FUNCTION_I2S:
        case MDP_PIN_FUNCTION_QSPI:
        case MDP_PIN_FUNCTION_USB:
            *conflict = true;
            return "bus";
        default:
            return mdp_pin_function_name(claim->function);
        }
    }
    if ((pin->capabilities & MDP_PIN_CAP_GPIO_INPUT) != 0U) {
        return "input";
    }
    if ((pin->capabilities & MDP_PIN_CAP_GPIO_OUTPUT) != 0U) {
        return "output";
    }
    *reserved = true;
    return "reserved";
}

static int32_t sense_gpio_level(uint16_t pin_number, bool reserved)
{
    /* Read-only hardware sense is board-specific; inventory reports role and
     * reservation without driving pins. Level stays unknown (-1) until a
     * board GPIO sense provider is registered. */
    (void)pin_number;
    (void)reserved;
    return -1;
}

static void rebuild_locked(void)
{
    entry_count = 0U;
    gpio_count = 0U;

    (void)mdp_sensor_discovery_scan_i2c();
    (void)mdp_sensor_discovery_scan_registered();

    for (size_t i = 0U; i < mdp_sensor_discovery_count() &&
         entry_count < MDP_INVENTORY_MAX_ENTRIES; ++i) {
        struct mdp_sensor_detection det;
        struct mdp_inventory_entry *e;

        if (mdp_sensor_discovery_get(i, &det) != 0) {
            continue;
        }
        e = &entries[entry_count++];
        memset(e, 0, sizeof(*e));
        e->kind = MDP_INVENTORY_SENSOR;
        e->state = map_sensor_state(det.state);
        e->required = sensor_required(det.sensor_id);
        (void)snprintf(e->id, sizeof(e->id), "sensor-%u",
                       (unsigned int)det.sensor_id);
        strncpy(e->name, det.sensor_name != NULL ? det.sensor_name : "sensor",
                sizeof(e->name) - 1U);
        (void)snprintf(e->detail, sizeof(e->detail), "%s addr=0x%02x %s",
                       det.bus_name != NULL ? det.bus_name : "bus",
                       det.address,
                       mdp_sensor_detect_state_name(det.state));
        e->last_change_ms = k_uptime_get_32();
    }

    for (size_t i = 0U; i < mdp_pinmux_pin_count() &&
         gpio_count < CONFIG_MDP_PINMUX_MAX_PINS; ++i) {
        struct mdp_pin_descriptor pin;
        struct mdp_pin_claim claim;
        struct mdp_gpio_inventory_entry *g;
        bool has_claim;
        bool reserved = false;
        bool conflict = false;
        const char *role;
        int32_t level;

        if (mdp_pinmux_get_pin(i, &pin) != 0) {
            continue;
        }
        has_claim = (mdp_pinmux_find_claim(pin.pin_number, &claim) == 0);
        role = gpio_role_name(&pin, has_claim ? &claim : NULL, &reserved, &conflict);
        level = sense_gpio_level(pin.pin_number, reserved || conflict);
        if (i < CONFIG_MDP_PINMUX_MAX_PINS) {
            if (level >= 0 && level != last_gpio_level[i]) {
                last_gpio_level[i] = level;
                gpio_change_ms[i] = k_uptime_get_32();
            }
        }

        g = &gpio_entries[gpio_count++];
        memset(g, 0, sizeof(*g));
        g->pin_number = pin.pin_number;
        strncpy(g->name, pin.name != NULL ? pin.name : "gpio", sizeof(g->name) - 1U);
        strncpy(g->role, role, sizeof(g->role) - 1U);
        g->level = level;
        g->reserved = reserved;
        g->conflict = conflict;
        g->last_change_ms = (i < CONFIG_MDP_PINMUX_MAX_PINS) ? gpio_change_ms[i] : 0U;

        if (entry_count < MDP_INVENTORY_MAX_ENTRIES) {
            struct mdp_inventory_entry *e = &entries[entry_count++];
            memset(e, 0, sizeof(*e));
            e->kind = MDP_INVENTORY_GPIO;
            e->state = reserved ? MDP_INVENTORY_RESERVED :
                       (conflict ? MDP_INVENTORY_CONFLICT : MDP_INVENTORY_PRESENT_READY);
            (void)snprintf(e->id, sizeof(e->id), "gpio-%u",
                           (unsigned int)pin.pin_number);
            strncpy(e->name, g->name, sizeof(e->name) - 1U);
            (void)snprintf(e->detail, sizeof(e->detail), "role=%s level=%d",
                           role, (int)level);
            e->level = level;
            e->last_change_ms = g->last_change_ms;
        }
    }

    {
        size_t n = mdp_wifi_ap_client_count();
        for (size_t i = 0U; i < n && entry_count < MDP_INVENTORY_MAX_ENTRIES; ++i) {
            struct mdp_wifi_ap_client client;
            struct mdp_inventory_entry *e;

            if (mdp_wifi_ap_client_get(i, &client) != 0) {
                continue;
            }
            e = &entries[entry_count++];
            memset(e, 0, sizeof(*e));
            e->kind = MDP_INVENTORY_CLIENT;
            e->state = MDP_INVENTORY_CONNECTED;
            (void)snprintf(e->id, sizeof(e->id),
                           "client-%02X%02X%02X%02X%02X%02X",
                           client.mac[0], client.mac[1], client.mac[2],
                           client.mac[3], client.mac[4], client.mac[5]);
            strncpy(e->name,
                    client.hostname[0] != '\0' ? client.hostname : "softap-client",
                    sizeof(e->name) - 1U);
            (void)snprintf(e->detail, sizeof(e->detail),
                           "%02X:%02X:%02X:%02X:%02X:%02X",
                           client.mac[0], client.mac[1], client.mac[2],
                           client.mac[3], client.mac[4], client.mac[5]);
            e->last_change_ms = k_uptime_get_32();
        }
    }
}

int mdp_inventory_init(void)
{
    k_mutex_init(&inv_lock);
    memset(last_gpio_level, 0xFF, sizeof(last_gpio_level));
    memset(gpio_change_ms, 0, sizeof(gpio_change_ms));
    ready = true;
    return mdp_inventory_rescan();
}

int mdp_inventory_rescan(void)
{
    if (!ready) {
        return -EINVAL;
    }
    k_mutex_lock(&inv_lock, K_FOREVER);
    rebuild_locked();
    k_mutex_unlock(&inv_lock);
    return 0;
}

size_t mdp_inventory_count(void)
{
    size_t n;
    k_mutex_lock(&inv_lock, K_FOREVER);
    n = entry_count;
    k_mutex_unlock(&inv_lock);
    return n;
}

int mdp_inventory_get(size_t index, struct mdp_inventory_entry *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&inv_lock, K_FOREVER);
    if (index >= entry_count) {
        k_mutex_unlock(&inv_lock);
        return -ENOENT;
    }
    *out = entries[index];
    k_mutex_unlock(&inv_lock);
    return 0;
}

size_t mdp_inventory_gpio_count(void)
{
    size_t n;
    k_mutex_lock(&inv_lock, K_FOREVER);
    n = gpio_count;
    k_mutex_unlock(&inv_lock);
    return n;
}

int mdp_inventory_gpio_get(size_t index, struct mdp_gpio_inventory_entry *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    k_mutex_lock(&inv_lock, K_FOREVER);
    if (index >= gpio_count) {
        k_mutex_unlock(&inv_lock);
        return -ENOENT;
    }
    *out = gpio_entries[index];
    k_mutex_unlock(&inv_lock);
    return 0;
}

const char *mdp_inventory_state_name(enum mdp_inventory_state state)
{
    switch (state) {
    case MDP_INVENTORY_PRESENT_READY: return "present_ready";
    case MDP_INVENTORY_PRESENT_UNCONFIGURED: return "present_unconfigured";
    case MDP_INVENTORY_PRESENT_FAULT: return "present_fault";
    case MDP_INVENTORY_NOT_RESPONDING: return "not_responding";
    case MDP_INVENTORY_DISCONNECTED: return "disconnected";
    case MDP_INVENTORY_RESERVED: return "reserved";
    case MDP_INVENTORY_CONFLICT: return "conflict";
    case MDP_INVENTORY_CONNECTED: return "connected";
    default: return "unknown";
    }
}

const char *mdp_inventory_kind_name(enum mdp_inventory_kind kind)
{
    switch (kind) {
    case MDP_INVENTORY_SENSOR: return "sensor";
    case MDP_INVENTORY_MODULE: return "module";
    case MDP_INVENTORY_GPIO: return "gpio";
    case MDP_INVENTORY_CLIENT: return "client";
    default: return "unknown";
    }
}
