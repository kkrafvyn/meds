#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_pinmux.h"

struct pin_entry {
    struct mdp_pin_descriptor descriptor;
};

struct route_entry {
    struct mdp_pin_route_descriptor descriptor;
};

struct claim_entry {
    bool used;
    uint16_t pin_number;
    enum mdp_pin_function function;
    uint32_t flags;
    char owner[MDP_PIN_OWNER_MAX];
    char signal[MDP_PIN_SIGNAL_MAX];
};

static struct pin_entry pins[CONFIG_MDP_PINMUX_MAX_PINS];
static struct claim_entry claims[CONFIG_MDP_PINMUX_MAX_CLAIMS];
#ifndef CONFIG_MDP_PINMUX_MAX_ROUTES
#define CONFIG_MDP_PINMUX_MAX_ROUTES 128U
#endif
static struct route_entry routes[CONFIG_MDP_PINMUX_MAX_ROUTES];
static uint32_t enforced_route_functions;
static size_t pins_used;
static size_t claims_used;
static struct k_mutex pinmux_lock;
static bool pinmux_initialized;

static void set_issue(enum mdp_pin_validation_issue *issue,
                      enum mdp_pin_validation_issue value)
{
    if (issue != NULL) {
        *issue = value;
    }
}

static uint32_t function_required_capabilities(enum mdp_pin_function function)
{
    switch (function) {
    case MDP_PIN_FUNCTION_GPIO_INPUT:
        return MDP_PIN_CAP_GPIO_INPUT;
    case MDP_PIN_FUNCTION_GPIO_OUTPUT:
    case MDP_PIN_FUNCTION_RESET_ENABLE:
    case MDP_PIN_FUNCTION_CHIP_SELECT:
    case MDP_PIN_FUNCTION_RS485_DIRECTION:
        return MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_GPIO_INTERRUPT:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_INTERRUPT;
    case MDP_PIN_FUNCTION_WAKE_INPUT:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_WAKE;
    case MDP_PIN_FUNCTION_ADC:
        return MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG;
    case MDP_PIN_FUNCTION_DAC:
        return MDP_PIN_CAP_DAC | MDP_PIN_CAP_ANALOG;
    case MDP_PIN_FUNCTION_PWM:
        return MDP_PIN_CAP_PWM | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_HW_I2C:
        return MDP_PIN_CAP_I2C | MDP_PIN_CAP_GPIO_INPUT |
               MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_OPEN_DRAIN;
    case MDP_PIN_FUNCTION_SW_I2C:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT |
               MDP_PIN_CAP_OPEN_DRAIN;
    case MDP_PIN_FUNCTION_HW_SPI:
    case MDP_PIN_FUNCTION_RADIO_SPI:
        return MDP_PIN_CAP_SPI | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_SW_SPI_EXPERIMENTAL:
    case MDP_PIN_FUNCTION_GPIO_TIMING_EXPERIMENTAL:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_HW_UART:
    case MDP_PIN_FUNCTION_RADIO_UART:
        return MDP_PIN_CAP_UART | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_SW_UART_EXPERIMENTAL:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_I2S:
        return MDP_PIN_CAP_I2S | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_CAN:
        return MDP_PIN_CAP_CAN | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_ONEWIRE_GPIO:
        return MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT |
               MDP_PIN_CAP_OPEN_DRAIN;
    case MDP_PIN_FUNCTION_SDIO:
        return MDP_PIN_CAP_SDIO | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_HW_I3C:
        return MDP_PIN_CAP_I3C | MDP_PIN_CAP_GPIO_INPUT |
               MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_OPEN_DRAIN;
    case MDP_PIN_FUNCTION_PDM:
        return MDP_PIN_CAP_PDM | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_QSPI:
        return MDP_PIN_CAP_QSPI | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_PIO:
        return MDP_PIN_CAP_PIO | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_ETHERNET:
        return MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    case MDP_PIN_FUNCTION_USB:
        return MDP_PIN_CAP_USB | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT;
    default:
        return UINT32_MAX;
    }
}

static bool function_needs_external_pullup(enum mdp_pin_function function)
{
    return function == MDP_PIN_FUNCTION_HW_I2C ||
           function == MDP_PIN_FUNCTION_HW_I3C ||
           function == MDP_PIN_FUNCTION_SW_I2C ||
           function == MDP_PIN_FUNCTION_ONEWIRE_GPIO;
}

static bool function_is_experimental(enum mdp_pin_function function)
{
    return function == MDP_PIN_FUNCTION_SW_SPI_EXPERIMENTAL ||
           function == MDP_PIN_FUNCTION_SW_UART_EXPERIMENTAL ||
           function == MDP_PIN_FUNCTION_GPIO_TIMING_EXPERIMENTAL;
}

static int find_pin_index(uint16_t pin_number)
{
    for (size_t i = 0U; i < pins_used; ++i) {
        if (pins[i].descriptor.pin_number == pin_number) {
            return (int)i;
        }
    }
    return -1;
}

int mdp_pinmux_init(void)
{
    k_mutex_init(&pinmux_lock);
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    memset(pins, 0, sizeof(pins));
    memset(claims, 0, sizeof(claims));
    memset(routes, 0, sizeof(routes));
    enforced_route_functions = 0U;
    pins_used = 0U;
    claims_used = 0U;
    pinmux_initialized = true;
    k_mutex_unlock(&pinmux_lock);
    return 0;
}

int mdp_pinmux_register_pin(const struct mdp_pin_descriptor *descriptor)
{
    if (descriptor == NULL || descriptor->name == NULL ||
        descriptor->name[0] == '\0' || descriptor->capabilities == 0U) {
        return -EINVAL;
    }
    if (!pinmux_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&pinmux_lock, K_FOREVER);
    if (pins_used >= CONFIG_MDP_PINMUX_MAX_PINS) {
        k_mutex_unlock(&pinmux_lock);
        return -ENOSPC;
    }
    if (find_pin_index(descriptor->pin_number) >= 0) {
        k_mutex_unlock(&pinmux_lock);
        return -EEXIST;
    }
    pins[pins_used++].descriptor = *descriptor;
    k_mutex_unlock(&pinmux_lock);
    return 0;
}

int mdp_pinmux_register_route(const struct mdp_pin_route_descriptor *route)
{
    if (route == NULL || route->controller == NULL || route->controller[0] == '\0' ||
        route->signal == NULL || route->signal[0] == '\0' ||
        strlen(route->controller) >= MDP_PIN_CONTROLLER_MAX ||
        strlen(route->signal) >= MDP_PIN_SIGNAL_MAX ||
        (unsigned int)route->function >= 32U) {
        return -EINVAL;
    }
    if (!pinmux_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&pinmux_lock, K_FOREVER);
    if (find_pin_index(route->pin_number) < 0) {
        k_mutex_unlock(&pinmux_lock);
        return -ENOENT;
    }
    size_t free_slot = CONFIG_MDP_PINMUX_MAX_ROUTES;
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_ROUTES; ++i) {
        const struct mdp_pin_route_descriptor *existing = &routes[i].descriptor;
        if (existing->controller == NULL) {
            if (free_slot == CONFIG_MDP_PINMUX_MAX_ROUTES) {
                free_slot = i;
            }
            continue;
        }
        if (existing->pin_number == route->pin_number &&
            existing->function == route->function &&
            strcmp(existing->signal, route->signal) == 0 &&
            strcmp(existing->controller, route->controller) == 0) {
            k_mutex_unlock(&pinmux_lock);
            return -EEXIST;
        }
    }
    if (free_slot == CONFIG_MDP_PINMUX_MAX_ROUTES) {
        k_mutex_unlock(&pinmux_lock);
        return -ENOSPC;
    }
    routes[free_slot].descriptor = *route;
    enforced_route_functions |= (1UL << (unsigned int)route->function);
    k_mutex_unlock(&pinmux_lock);
    return 0;
}

size_t mdp_pinmux_route_count(void)
{
    size_t count = 0U;
    if (!pinmux_initialized) {
        return 0U;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_ROUTES; ++i) {
        if (routes[i].descriptor.controller != NULL) {
            count++;
        }
    }
    k_mutex_unlock(&pinmux_lock);
    return count;
}

static bool route_is_valid_locked(const struct mdp_pin_claim *claim)
{
    if ((enforced_route_functions & (1UL << (unsigned int)claim->function)) == 0U) {
        return true;
    }
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_ROUTES; ++i) {
        const struct mdp_pin_route_descriptor *route = &routes[i].descriptor;
        if (route->controller == NULL || route->pin_number != claim->pin_number ||
            route->function != claim->function || strcmp(route->signal, claim->signal) != 0) {
            continue;
        }
        if (claim->controller == NULL || claim->controller[0] == '\0' ||
            strcmp(route->controller, claim->controller) == 0) {
            return true;
        }
    }
    return false;
}

static int validate_claim_locked(const struct mdp_pin_claim *claim,
                                 enum mdp_pin_validation_issue *issue)
{
    const struct mdp_pin_descriptor *pin;
    uint32_t required;
    int index;

    if (claim == NULL || claim->owner == NULL || claim->owner[0] == '\0' ||
        claim->signal == NULL || claim->signal[0] == '\0') {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -EINVAL;
    }
    if (strlen(claim->owner) >= MDP_PIN_OWNER_MAX ||
        strlen(claim->signal) >= MDP_PIN_SIGNAL_MAX) {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -ENAMETOOLONG;
    }

    index = find_pin_index(claim->pin_number);
    if (index < 0) {
        set_issue(issue, MDP_PIN_ISSUE_UNKNOWN_PIN);
        return -ENOENT;
    }
    pin = &pins[index].descriptor;
    required = function_required_capabilities(claim->function);
    if (required == UINT32_MAX) {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -EINVAL;
    }
    if ((pin->capabilities & required) != required) {
        set_issue(issue, MDP_PIN_ISSUE_MISSING_CAPABILITY);
        return -ENOTSUP;
    }
    if ((pin->restrictions & MDP_PIN_RESTRICT_HARD_RESERVED) != 0U) {
        set_issue(issue, MDP_PIN_ISSUE_RESERVED_PIN);
        return -EBUSY;
    }
    if (pin->restrictions != 0U &&
        (claim->flags & MDP_PIN_CLAIM_ACK_RESTRICTION) == 0U) {
        set_issue(issue, MDP_PIN_ISSUE_RESTRICTION_ACK_REQUIRED);
        return -EPERM;
    }
    if (function_needs_external_pullup(claim->function) &&
        (claim->flags & MDP_PIN_CLAIM_EXTERNAL_PULLUP) == 0U) {
        set_issue(issue, MDP_PIN_ISSUE_PULLUP_REQUIRED);
        return -EINVAL;
    }
    if (function_is_experimental(claim->function) &&
        (claim->flags & MDP_PIN_CLAIM_ALLOW_EXPERIMENTAL) == 0U) {
        set_issue(issue, MDP_PIN_ISSUE_EXPERIMENTAL_ACK_REQUIRED);
        return -EPERM;
    }
    if (claim->controller != NULL &&
        strlen(claim->controller) >= MDP_PIN_CONTROLLER_MAX) {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -ENAMETOOLONG;
    }
    if (!route_is_valid_locked(claim)) {
        set_issue(issue, MDP_PIN_ISSUE_ROUTE_UNAVAILABLE);
        return -ENOTSUP;
    }

    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_CLAIMS; ++i) {
        if (claims[i].used && claims[i].pin_number == claim->pin_number) {
            set_issue(issue, MDP_PIN_ISSUE_PIN_ALREADY_CLAIMED);
            return -EBUSY;
        }
    }
    set_issue(issue, MDP_PIN_ISSUE_NONE);
    return 0;
}

int mdp_pinmux_validate_claim(const struct mdp_pin_claim *claim,
                              enum mdp_pin_validation_issue *issue)
{
    int rc;

    if (!pinmux_initialized) {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -EACCES;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    rc = validate_claim_locked(claim, issue);
    k_mutex_unlock(&pinmux_lock);
    return rc;
}

int mdp_pinmux_claim_pin(const struct mdp_pin_claim *claim,
                         enum mdp_pin_validation_issue *issue)
{
    int rc;
    size_t free_slot = CONFIG_MDP_PINMUX_MAX_CLAIMS;

    if (!pinmux_initialized) {
        set_issue(issue, MDP_PIN_ISSUE_INVALID_ARGUMENT);
        return -EACCES;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    rc = validate_claim_locked(claim, issue);
    if (rc == 0) {
        for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_CLAIMS; ++i) {
            if (!claims[i].used) {
                free_slot = i;
                break;
            }
        }
        if (free_slot == CONFIG_MDP_PINMUX_MAX_CLAIMS) {
            rc = -ENOSPC;
        } else {
            claims[free_slot].used = true;
            claims[free_slot].pin_number = claim->pin_number;
            claims[free_slot].function = claim->function;
            claims[free_slot].flags = claim->flags;
            (void)strncpy(claims[free_slot].owner, claim->owner,
                          sizeof(claims[free_slot].owner) - 1U);
            (void)strncpy(claims[free_slot].signal, claim->signal,
                          sizeof(claims[free_slot].signal) - 1U);
            claims_used++;
        }
    }
    k_mutex_unlock(&pinmux_lock);
    return rc;
}

int mdp_pinmux_release_pin(uint16_t pin_number, const char *owner)
{
    if (owner == NULL || owner[0] == '\0') {
        return -EINVAL;
    }
    if (!pinmux_initialized) {
        return -EACCES;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_CLAIMS; ++i) {
        if (claims[i].used && claims[i].pin_number == pin_number &&
            strcmp(claims[i].owner, owner) == 0) {
            memset(&claims[i], 0, sizeof(claims[i]));
            if (claims_used > 0U) {
                claims_used--;
            }
            k_mutex_unlock(&pinmux_lock);
            return 0;
        }
    }
    k_mutex_unlock(&pinmux_lock);
    return -ENOENT;
}

int mdp_pinmux_release_owner(const char *owner)
{
    size_t released = 0U;

    if (owner == NULL || owner[0] == '\0') {
        return -EINVAL;
    }
    if (!pinmux_initialized) {
        return -EACCES;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_CLAIMS; ++i) {
        if (claims[i].used && strcmp(claims[i].owner, owner) == 0) {
            memset(&claims[i], 0, sizeof(claims[i]));
            released++;
        }
    }
    claims_used = (released > claims_used) ? 0U : claims_used - released;
    k_mutex_unlock(&pinmux_lock);
    return (int)released;
}

size_t mdp_pinmux_pin_count(void)
{
    size_t count;
    if (!pinmux_initialized) {
        return 0U;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    count = pins_used;
    k_mutex_unlock(&pinmux_lock);
    return count;
}

size_t mdp_pinmux_claim_count(void)
{
    size_t count;
    if (!pinmux_initialized) {
        return 0U;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    count = claims_used;
    k_mutex_unlock(&pinmux_lock);
    return count;
}

int mdp_pinmux_get_pin(size_t index, struct mdp_pin_descriptor *out)
{
    if (out == NULL || !pinmux_initialized) {
        return -EINVAL;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    if (index >= pins_used) {
        k_mutex_unlock(&pinmux_lock);
        return -ENOENT;
    }
    *out = pins[index].descriptor;
    k_mutex_unlock(&pinmux_lock);
    return 0;
}

int mdp_pinmux_get_claim(size_t index, struct mdp_pin_claim *out)
{
    if (out == NULL || !pinmux_initialized) {
        return -EINVAL;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    if (index >= CONFIG_MDP_PINMUX_MAX_CLAIMS || !claims[index].used) {
        k_mutex_unlock(&pinmux_lock);
        return -ENOENT;
    }
    memset(out, 0, sizeof(*out));
    out->pin_number = claims[index].pin_number;
    out->function = claims[index].function;
    out->flags = claims[index].flags;
    out->owner = claims[index].owner;
    out->signal = claims[index].signal;
    k_mutex_unlock(&pinmux_lock);
    return 0;
}

int mdp_pinmux_find_claim(uint16_t pin_number, struct mdp_pin_claim *out)
{
    if (out == NULL || !pinmux_initialized) {
        return -EINVAL;
    }
    k_mutex_lock(&pinmux_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_PINMUX_MAX_CLAIMS; ++i) {
        if (claims[i].used && claims[i].pin_number == pin_number) {
            memset(out, 0, sizeof(*out));
            out->pin_number = claims[i].pin_number;
            out->function = claims[i].function;
            out->flags = claims[i].flags;
            out->owner = claims[i].owner;
            out->signal = claims[i].signal;
            k_mutex_unlock(&pinmux_lock);
            return 0;
        }
    }
    k_mutex_unlock(&pinmux_lock);
    return -ENOENT;
}

const char *mdp_pin_function_name(enum mdp_pin_function function)
{
    static const char *const names[] = {
        "gpio_input", "gpio_output", "gpio_interrupt", "wake_input", "adc",
        "dac", "pwm", "hardware_i2c", "software_i2c", "hardware_spi",
        "software_spi_experimental", "hardware_uart", "software_uart_experimental",
        "i2s", "can", "onewire_gpio", "reset_enable", "chip_select",
        "radio_uart", "radio_spi", "sdio", "rs485_direction",
        "gpio_timing_experimental", "hardware_i3c", "pdm", "qspi",
        "programmable_io", "ethernet_mac", "usb_signal"
    };
    if ((unsigned int)function >= (sizeof(names) / sizeof(names[0]))) {
        return "invalid";
    }
    return names[(unsigned int)function];
}

const char *mdp_pin_validation_issue_name(enum mdp_pin_validation_issue issue)
{
    switch (issue) {
    case MDP_PIN_ISSUE_UNKNOWN_PIN: return "unknown_pin";
    case MDP_PIN_ISSUE_MISSING_CAPABILITY: return "missing_capability";
    case MDP_PIN_ISSUE_RESERVED_PIN: return "reserved_pin";
    case MDP_PIN_ISSUE_RESTRICTION_ACK_REQUIRED: return "restriction_ack_required";
    case MDP_PIN_ISSUE_PULLUP_REQUIRED: return "external_pullup_required";
    case MDP_PIN_ISSUE_EXPERIMENTAL_ACK_REQUIRED: return "experimental_ack_required";
    case MDP_PIN_ISSUE_PIN_ALREADY_CLAIMED: return "pin_already_claimed";
    case MDP_PIN_ISSUE_ROUTE_UNAVAILABLE: return "route_unavailable";
    case MDP_PIN_ISSUE_INVALID_ARGUMENT: return "invalid_argument";
    case MDP_PIN_ISSUE_NONE:
    default: return "none";
    }
}
