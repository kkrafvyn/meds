#ifndef MDP_PINMUX_H_
#define MDP_PINMUX_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_PINMUX_MAX_PINS
#define CONFIG_MDP_PINMUX_MAX_PINS 64U
#endif
#ifndef CONFIG_MDP_PINMUX_MAX_CLAIMS
#define CONFIG_MDP_PINMUX_MAX_CLAIMS 64U
#endif

#define MDP_PIN_NAME_MAX 24U
#define MDP_PIN_OWNER_MAX 32U
#define MDP_PIN_SIGNAL_MAX 16U
#define MDP_PIN_CONTROLLER_MAX 24U
#define MDP_PIN_ROUTE_MAX 128U

/* Stable port/pad encoding for MCU families with port-based pin names. */
#define MDP_PIN_ID(port_index, pin_index) \
    ((uint16_t)((((uint16_t)(port_index)) << 8) | ((uint16_t)(pin_index) & 0xFFU)))

/* Capabilities are board/SoC facts supplied by a board pin provider. */
enum mdp_pin_capability {
    MDP_PIN_CAP_GPIO_INPUT  = (1UL << 0),
    MDP_PIN_CAP_GPIO_OUTPUT = (1UL << 1),
    MDP_PIN_CAP_OPEN_DRAIN  = (1UL << 2),
    MDP_PIN_CAP_INTERRUPT   = (1UL << 3),
    MDP_PIN_CAP_WAKE        = (1UL << 4),
    MDP_PIN_CAP_ADC         = (1UL << 5),
    MDP_PIN_CAP_DAC         = (1UL << 6),
    MDP_PIN_CAP_PWM         = (1UL << 7),
    MDP_PIN_CAP_I2C         = (1UL << 8),
    MDP_PIN_CAP_SPI         = (1UL << 9),
    MDP_PIN_CAP_UART        = (1UL << 10),
    MDP_PIN_CAP_I2S         = (1UL << 11),
    MDP_PIN_CAP_CAN         = (1UL << 12),
    MDP_PIN_CAP_SDIO        = (1UL << 13),
    MDP_PIN_CAP_ANALOG      = (1UL << 14),
    MDP_PIN_CAP_RTC         = (1UL << 15),
    MDP_PIN_CAP_I3C         = (1UL << 16),
    MDP_PIN_CAP_PDM         = (1UL << 17),
    MDP_PIN_CAP_PIO         = (1UL << 18),
    MDP_PIN_CAP_QSPI        = (1UL << 19),
    MDP_PIN_CAP_ETHERNET    = (1UL << 20),
    MDP_PIN_CAP_USB         = (1UL << 21)
};

/* Restrictions may be acknowledged only when the hardware resource is not
 * permanently reserved (for example, flash/PSRAM signal pins). */
enum mdp_pin_restriction {
    MDP_PIN_RESTRICT_STRAPPING       = (1UL << 0),
    MDP_PIN_RESTRICT_DEBUG           = (1UL << 1),
    MDP_PIN_RESTRICT_CONSOLE         = (1UL << 2),
    MDP_PIN_RESTRICT_USB             = (1UL << 3),
    MDP_PIN_RESTRICT_VARIANT_DEPENDENT = (1UL << 4),
    MDP_PIN_RESTRICT_NOT_EXPOSED     = (1UL << 5),
    MDP_PIN_RESTRICT_HARD_RESERVED   = (1UL << 30)
};

enum mdp_pin_function {
    MDP_PIN_FUNCTION_GPIO_INPUT = 0,
    MDP_PIN_FUNCTION_GPIO_OUTPUT,
    MDP_PIN_FUNCTION_GPIO_INTERRUPT,
    MDP_PIN_FUNCTION_WAKE_INPUT,
    MDP_PIN_FUNCTION_ADC,
    MDP_PIN_FUNCTION_DAC,
    MDP_PIN_FUNCTION_PWM,
    MDP_PIN_FUNCTION_HW_I2C,
    MDP_PIN_FUNCTION_SW_I2C,
    MDP_PIN_FUNCTION_HW_SPI,
    MDP_PIN_FUNCTION_SW_SPI_EXPERIMENTAL,
    MDP_PIN_FUNCTION_HW_UART,
    MDP_PIN_FUNCTION_SW_UART_EXPERIMENTAL,
    MDP_PIN_FUNCTION_I2S,
    MDP_PIN_FUNCTION_CAN,
    MDP_PIN_FUNCTION_ONEWIRE_GPIO,
    MDP_PIN_FUNCTION_RESET_ENABLE,
    MDP_PIN_FUNCTION_CHIP_SELECT,
    MDP_PIN_FUNCTION_RADIO_UART,
    MDP_PIN_FUNCTION_RADIO_SPI,
    MDP_PIN_FUNCTION_SDIO,
    MDP_PIN_FUNCTION_RS485_DIRECTION,
    MDP_PIN_FUNCTION_GPIO_TIMING_EXPERIMENTAL,
    MDP_PIN_FUNCTION_HW_I3C,
    MDP_PIN_FUNCTION_PDM,
    MDP_PIN_FUNCTION_QSPI,
    MDP_PIN_FUNCTION_PIO,
    MDP_PIN_FUNCTION_ETHERNET,
    MDP_PIN_FUNCTION_USB
};

enum mdp_pin_claim_flag {
    MDP_PIN_CLAIM_EXTERNAL_PULLUP = (1U << 0),
    MDP_PIN_CLAIM_ACK_RESTRICTION = (1U << 1),
    MDP_PIN_CLAIM_ALLOW_EXPERIMENTAL = (1U << 2)
};

struct mdp_pin_descriptor {
    uint16_t pin_number;
    const char *name;
    uint32_t capabilities;
    uint32_t restrictions;
};

struct mdp_pin_claim {
    uint16_t pin_number;
    enum mdp_pin_function function;
    const char *owner;
    const char *signal;
    uint32_t flags;
    /* Optional peripheral instance, e.g. i2c1, spi0, usart2. */
    const char *controller;
};

/* A route is a board/SoC-verified pad-to-peripheral-signal assignment.
 * Dynamic-routing SoCs may omit fixed routes and validate by capability. */
struct mdp_pin_route_descriptor {
    uint16_t pin_number;
    enum mdp_pin_function function;
    const char *controller;
    const char *signal;
};

/* Result details are intended for the Configurator/diagnostics bridge. */
enum mdp_pin_validation_issue {
    MDP_PIN_ISSUE_NONE = 0,
    MDP_PIN_ISSUE_UNKNOWN_PIN,
    MDP_PIN_ISSUE_MISSING_CAPABILITY,
    MDP_PIN_ISSUE_RESERVED_PIN,
    MDP_PIN_ISSUE_RESTRICTION_ACK_REQUIRED,
    MDP_PIN_ISSUE_PULLUP_REQUIRED,
    MDP_PIN_ISSUE_EXPERIMENTAL_ACK_REQUIRED,
    MDP_PIN_ISSUE_PIN_ALREADY_CLAIMED,
    MDP_PIN_ISSUE_ROUTE_UNAVAILABLE,
    MDP_PIN_ISSUE_INVALID_ARGUMENT
};

int mdp_pinmux_init(void);
/* Registers the SoC-level pin capability provider when one is implemented.
 * Board header exposure and module variants still require board-profile checks. */
int mdp_pinmux_register_soc_pins(void);
int mdp_pinmux_register_pin(const struct mdp_pin_descriptor *descriptor);
int mdp_pinmux_register_route(const struct mdp_pin_route_descriptor *route);
size_t mdp_pinmux_route_count(void);
int mdp_pinmux_validate_claim(const struct mdp_pin_claim *claim,
                              enum mdp_pin_validation_issue *issue);
int mdp_pinmux_claim_pin(const struct mdp_pin_claim *claim,
                         enum mdp_pin_validation_issue *issue);
int mdp_pinmux_release_pin(uint16_t pin_number, const char *owner);
int mdp_pinmux_release_owner(const char *owner);
size_t mdp_pinmux_pin_count(void);
size_t mdp_pinmux_claim_count(void);
/* Copy registered pin descriptor by index. Returns -ENOENT when out of range. */
int mdp_pinmux_get_pin(size_t index, struct mdp_pin_descriptor *out);
/* Copy active claim by index. Returns -ENOENT when out of range / unused. */
int mdp_pinmux_get_claim(size_t index, struct mdp_pin_claim *out);
/* Find claim for a pin number. Returns -ENOENT when unclaimed. */
int mdp_pinmux_find_claim(uint16_t pin_number, struct mdp_pin_claim *out);
const char *mdp_pin_function_name(enum mdp_pin_function function);
const char *mdp_pin_validation_issue_name(enum mdp_pin_validation_issue issue);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PINMUX_H_ */
