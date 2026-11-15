#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/sys/printk.h>

#include "mdp/mdp_pinmux.h"

static int add_pin(uint16_t number, const char *name, uint32_t capabilities,
                   uint32_t restrictions)
{
    const struct mdp_pin_descriptor descriptor = {
        .pin_number = number,
        .name = name,
        .capabilities = capabilities,
        .restrictions = restrictions,
    };
    return mdp_pinmux_register_pin(&descriptor);
}

static int add_route(uint16_t pin, enum mdp_pin_function function,
                     const char *controller, const char *signal)
{
    const struct mdp_pin_route_descriptor route = {
        .pin_number = pin,
        .function = function,
        .controller = controller,
        .signal = signal,
    };
    return mdp_pinmux_register_route(&route);
}

#if defined(MDP_PIN_PROFILE_ESP32S3)
/* SoC-level ESP32-S3 GPIO matrix baseline. Header exposure and module
 * restrictions must still be checked against the exact DevKit/module. */
static int register_esp32s3_pins(void)
{
    static const uint8_t valid_gpio[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48
    };
    const uint32_t common_caps = MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT |
        MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM |
        MDP_PIN_CAP_I2C | MDP_PIN_CAP_SPI | MDP_PIN_CAP_UART | MDP_PIN_CAP_I2S |
        MDP_PIN_CAP_CAN;
    static char names[45][MDP_PIN_NAME_MAX];

    for (size_t i = 0U; i < (sizeof(valid_gpio) / sizeof(valid_gpio[0])); ++i) {
        const uint8_t gpio = valid_gpio[i];
        uint32_t caps = common_caps;
        uint32_t restrictions = 0U;
        if (gpio <= 21U) caps |= MDP_PIN_CAP_RTC | MDP_PIN_CAP_WAKE;
        if (gpio >= 1U && gpio <= 20U) caps |= MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG;
        if (gpio == 0U || gpio == 3U || gpio == 45U || gpio == 46U)
            restrictions |= MDP_PIN_RESTRICT_STRAPPING;
        if (gpio == 19U || gpio == 20U) restrictions |= MDP_PIN_RESTRICT_USB;
        if (gpio >= 39U && gpio <= 42U) restrictions |= MDP_PIN_RESTRICT_DEBUG;
        if (gpio == 43U || gpio == 44U) restrictions |= MDP_PIN_RESTRICT_CONSOLE;
        if (gpio >= 26U && gpio <= 32U) restrictions |= MDP_PIN_RESTRICT_HARD_RESERVED;
        else if (gpio >= 33U && gpio <= 37U) restrictions |= MDP_PIN_RESTRICT_VARIANT_DEPENDENT;
        (void)snprintk(names[i], sizeof(names[i]), "GPIO%u", gpio);
        const int rc = add_pin(gpio, names[i], caps, restrictions);
        if (rc != 0) return rc;
    }
    return 0;
}
#endif

#if defined(MDP_PIN_PROFILE_NRF52840DK)
/* nRF52840 DK GPIO baseline. GPIO0 reserved ranges are taken from the
 * upstream board DTS; the board's line names additionally identify buttons,
 * LEDs, console UART and Arduino-header signals. */
static int register_nrf52840dk_pins(void)
{
    static char names[48][MDP_PIN_NAME_MAX];
    const uint32_t common = MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT |
        MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_WAKE |
        MDP_PIN_CAP_PWM | MDP_PIN_CAP_I2C | MDP_PIN_CAP_SPI | MDP_PIN_CAP_UART |
        MDP_PIN_CAP_I2S | MDP_PIN_CAP_PDM;

    for (uint8_t port = 0U; port < 2U; ++port) {
        const uint8_t max_pin = (port == 0U) ? 32U : 16U;
        for (uint8_t pin = 0U; pin < max_pin; ++pin) {
            uint32_t caps = common;
            uint32_t restrictions = 0U;
            if (port == 0U && (pin == 2U || pin == 3U || pin == 4U || pin == 5U ||
                               (pin >= 28U && pin <= 31U))) {
                caps |= MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG;
            }
            if (port == 0U && (pin <= 1U || (pin >= 17U && pin <= 23U))) {
                restrictions |= MDP_PIN_RESTRICT_HARD_RESERVED;
            }
            if (port == 0U && pin >= 5U && pin <= 8U) {
                restrictions |= MDP_PIN_RESTRICT_CONSOLE;
            }
            if (port == 0U && ((pin >= 11U && pin <= 16U) || pin == 24U || pin == 25U)) {
                restrictions |= MDP_PIN_RESTRICT_VARIANT_DEPENDENT;
            }
            if (port == 0U && (pin == 9U || pin == 10U)) {
                restrictions |= MDP_PIN_RESTRICT_VARIANT_DEPENDENT;
            }
            (void)snprintk(names[(port * 32U) + pin], MDP_PIN_NAME_MAX,
                           "P%u.%02u", port, pin);
            const uint16_t id = MDP_PIN_ID(port, pin);
            const int rc = add_pin(id, names[(port * 32U) + pin], caps, restrictions);
            if (rc != 0) return rc;
        }
    }
    return 0;
}
#endif

#if defined(MDP_PIN_PROFILE_RPI_PICO)
/* Raspberry Pi Pico board profile. GPIO23/24/25/29 are included but marked
 * as board-attached/internal resources; GP26..28 are the exposed ADC inputs. */
static int register_rpi_pico_pins(void)
{
    static char names[30][MDP_PIN_NAME_MAX];
    const uint32_t common = MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT |
        MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM |
        MDP_PIN_CAP_PIO | MDP_PIN_CAP_I2C | MDP_PIN_CAP_SPI | MDP_PIN_CAP_UART;
    for (uint8_t pin = 0U; pin < 30U; ++pin) {
        uint32_t caps = common;
        uint32_t restrictions = 0U;
        if (pin >= 26U && pin <= 28U) caps |= MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG;
        if (pin == 23U || pin == 24U || pin == 29U)
            restrictions |= MDP_PIN_RESTRICT_NOT_EXPOSED;
        if (pin == 25U) restrictions |= MDP_PIN_RESTRICT_VARIANT_DEPENDENT;
        (void)snprintk(names[pin], sizeof(names[pin]), "GP%u", pin);
        const int rc = add_pin(pin, names[pin], caps, restrictions);
        if (rc != 0) return rc;
    }

    /* Zephyr Raspberry Pi Pico documented default peripheral route set.
     * Alternate RP2040 mux routes can be added by a board-specific manifest. */
    int rc;
#define ADD_ROUTE(pin, fn, ctl, sig) do { rc = add_route((pin), (fn), (ctl), (sig)); if (rc != 0) return rc; } while (0)
    ADD_ROUTE(0U, MDP_PIN_FUNCTION_HW_UART, "uart0", "TX");
    ADD_ROUTE(1U, MDP_PIN_FUNCTION_HW_UART, "uart0", "RX");
    ADD_ROUTE(4U, MDP_PIN_FUNCTION_HW_I2C, "i2c0", "SDA");
    ADD_ROUTE(5U, MDP_PIN_FUNCTION_HW_I2C, "i2c0", "SCL");
    ADD_ROUTE(6U, MDP_PIN_FUNCTION_HW_I2C, "i2c1", "SDA");
    ADD_ROUTE(7U, MDP_PIN_FUNCTION_HW_I2C, "i2c1", "SCL");
    ADD_ROUTE(16U, MDP_PIN_FUNCTION_HW_SPI, "spi0", "MISO");
    ADD_ROUTE(17U, MDP_PIN_FUNCTION_HW_SPI, "spi0", "CS");
    ADD_ROUTE(18U, MDP_PIN_FUNCTION_HW_SPI, "spi0", "SCK");
    ADD_ROUTE(19U, MDP_PIN_FUNCTION_HW_SPI, "spi0", "MOSI");
#undef ADD_ROUTE
    return 0;
}
#endif

#if defined(MDP_PIN_PROFILE_NUCLEO_F446RE)
/* Only the NUCLEO-F446RE board's documented default header/peripheral routes
 * are declared here. This is intentionally not a full STM32F446 package AF map. */
static int register_nucleo_f446re_pins(void)
{
    struct nucleo_pin { uint16_t id; const char *name; uint32_t caps; uint32_t restrictions; };
    static const struct nucleo_pin board_pins[] = {
        { MDP_PIN_ID(0U, 2U), "PA2", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_UART, MDP_PIN_RESTRICT_CONSOLE },
        { MDP_PIN_ID(0U, 3U), "PA3", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_UART, MDP_PIN_RESTRICT_CONSOLE },
        { MDP_PIN_ID(1U, 6U), "PB6", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_UART, 0U },
        { MDP_PIN_ID(1U, 7U), "PB7", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_UART, 0U },
        { MDP_PIN_ID(1U, 9U), "PB9", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(1U, 8U), "PB8", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(1U, 3U), "PB3", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(1U, 10U), "PB10", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(1U, 4U), "PB4", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(0U, 8U), "PA8", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN | MDP_PIN_CAP_I2C, 0U },
        { MDP_PIN_ID(0U, 5U), "PA5", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
        { MDP_PIN_ID(2U, 13U), "PC13", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
    };
    for (size_t i = 0U; i < (sizeof(board_pins) / sizeof(board_pins[0])); ++i) {
        const int rc = add_pin(board_pins[i].id, board_pins[i].name,
                               board_pins[i].caps, board_pins[i].restrictions);
        if (rc != 0) return rc;
    }
    int rc;
#define ADD_ROUTE(port, pin, fn, ctl, sig) do { rc = add_route(MDP_PIN_ID(port, pin), (fn), (ctl), (sig)); if (rc != 0) return rc; } while (0)
    ADD_ROUTE(0U, 2U, MDP_PIN_FUNCTION_HW_UART, "usart2", "TX");
    ADD_ROUTE(0U, 3U, MDP_PIN_FUNCTION_HW_UART, "usart2", "RX");
    ADD_ROUTE(1U, 6U, MDP_PIN_FUNCTION_HW_UART, "usart1", "TX");
    ADD_ROUTE(1U, 7U, MDP_PIN_FUNCTION_HW_UART, "usart1", "RX");
    ADD_ROUTE(1U, 9U, MDP_PIN_FUNCTION_HW_I2C, "i2c1", "SDA");
    ADD_ROUTE(1U, 8U, MDP_PIN_FUNCTION_HW_I2C, "i2c1", "SCL");
    ADD_ROUTE(1U, 3U, MDP_PIN_FUNCTION_HW_I2C, "i2c2", "SDA");
    ADD_ROUTE(1U, 10U, MDP_PIN_FUNCTION_HW_I2C, "i2c2", "SCL");
    ADD_ROUTE(1U, 4U, MDP_PIN_FUNCTION_HW_I2C, "i2c3", "SDA");
    ADD_ROUTE(0U, 8U, MDP_PIN_FUNCTION_HW_I2C, "i2c3", "SCL");
#undef ADD_ROUTE
    return 0;
}
#endif


#if defined(MDP_PIN_PROFILE_FRDM_MCXN947_CPU0)
/* FRDM-MCXN947 CPU0 route profile, grounded in the Zephyr v4.5.0 board
 * pinctrl DTSI. This is a board-resource inventory; it does not program
 * pinctrl itself. Exact board/header and external-PHY conditions still apply. */
static int register_frdm_mcxn947_cpu0_pins(void)
{
    struct nxp_pin { uint16_t id; const char *name; uint32_t caps; uint32_t restrictions; };
    static const struct nxp_pin board_pins[] = {
        { MDP_PIN_ID(1U, 0U), "PIO1_0", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(1U, 1U), "PIO1_1", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(1U, 4U), "PIO1_4", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 5U), "PIO1_5", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 6U), "PIO1_6", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 7U), "PIO1_7", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 8U), "PIO1_8", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_UART | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 9U), "PIO1_9", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_UART | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 10U), "PIO1_10", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_CAN | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 11U), "PIO1_11", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_CAN | MDP_PIN_CAP_INTERRUPT, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
        { MDP_PIN_ID(1U, 13U), "PIO1_13", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 14U), "PIO1_14", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 15U), "PIO1_15", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 16U), "PIO1_16", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I3C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(1U, 17U), "PIO1_17", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I3C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(1U, 20U), "PIO1_20", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(1U, 21U), "PIO1_21", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_ETHERNET | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(2U, 2U), "PIO2_2", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_SDIO, 0U },
        { MDP_PIN_ID(2U, 3U), "PIO2_3", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_SDIO, 0U },
        { MDP_PIN_ID(2U, 4U), "PIO2_4", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM | MDP_PIN_CAP_SDIO, 0U },
        { MDP_PIN_ID(2U, 5U), "PIO2_5", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM | MDP_PIN_CAP_SDIO, 0U },
        { MDP_PIN_ID(2U, 6U), "PIO2_6", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM | MDP_PIN_CAP_SDIO, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
        { MDP_PIN_ID(2U, 7U), "PIO2_7", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_PWM | MDP_PIN_CAP_SDIO, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
        { MDP_PIN_ID(3U, 0U), "PIO3_0", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 2U), "PIO3_2", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(3U, 3U), "PIO3_3", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(3U, 6U), "PIO3_6", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 7U), "PIO3_7", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 8U), "PIO3_8", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 9U), "PIO3_9", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 10U), "PIO3_10", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 11U), "PIO3_11", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_QSPI | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 16U), "PIO3_16", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 17U), "PIO3_17", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 18U), "PIO3_18", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 19U), "PIO3_19", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 20U), "PIO3_20", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(3U, 21U), "PIO3_21", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2S | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(4U, 0U), "PIO4_0", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(4U, 1U), "PIO4_1", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_I2C | MDP_PIN_CAP_INTERRUPT | MDP_PIN_CAP_OPEN_DRAIN, 0U },
        { MDP_PIN_ID(4U, 2U), "PIO4_2", MDP_PIN_CAP_ANALOG | MDP_PIN_CAP_DAC | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_UART | MDP_PIN_CAP_INTERRUPT, MDP_PIN_RESTRICT_VARIANT_DEPENDENT },
        { MDP_PIN_ID(4U, 3U), "PIO4_3", MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_UART | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(4U, 15U), "PIO4_15", MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(4U, 19U), "PIO4_19", MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT, 0U },
        { MDP_PIN_ID(4U, 23U), "PIO4_23", MDP_PIN_CAP_ADC | MDP_PIN_CAP_ANALOG | MDP_PIN_CAP_GPIO_INPUT | MDP_PIN_CAP_GPIO_OUTPUT | MDP_PIN_CAP_INTERRUPT, 0U },
    };
    for (size_t i = 0U; i < (sizeof(board_pins) / sizeof(board_pins[0])); ++i) {
        const int rc = add_pin(board_pins[i].id, board_pins[i].name,
                               board_pins[i].caps, board_pins[i].restrictions);
        if (rc != 0) return rc;
    }
    int rc;
#define ADD_NXP_ROUTE(port, pin, fn, ctl, sig) do { rc = add_route(MDP_PIN_ID(port, pin), (fn), (ctl), (sig)); if (rc != 0) return rc; } while (0)
    ADD_NXP_ROUTE(1U, 8U, MDP_PIN_FUNCTION_HW_UART, "flexcomm4_lpuart4", "RX");
    ADD_NXP_ROUTE(1U, 9U, MDP_PIN_FUNCTION_HW_UART, "flexcomm4_lpuart4", "TX");
    ADD_NXP_ROUTE(4U, 3U, MDP_PIN_FUNCTION_HW_UART, "flexcomm2_lpuart2", "RX");
    ADD_NXP_ROUTE(4U, 2U, MDP_PIN_FUNCTION_HW_UART, "flexcomm2_lpuart2", "TX");
    ADD_NXP_ROUTE(4U, 0U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm2_lpi2c2", "SDA");
    ADD_NXP_ROUTE(4U, 1U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm2_lpi2c2", "SCL");
    ADD_NXP_ROUTE(1U, 0U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm3_lpi2c3", "SDA");
    ADD_NXP_ROUTE(1U, 1U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm3_lpi2c3", "SCL");
    ADD_NXP_ROUTE(3U, 2U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm7_lpi2c7", "SDA");
    ADD_NXP_ROUTE(3U, 3U, MDP_PIN_FUNCTION_HW_I2C, "flexcomm7_lpi2c7", "SCL");
    ADD_NXP_ROUTE(1U, 16U, MDP_PIN_FUNCTION_HW_I3C, "i3c1", "SDA");
    ADD_NXP_ROUTE(1U, 17U, MDP_PIN_FUNCTION_HW_I3C, "i3c1", "SCL");
    ADD_NXP_ROUTE(3U, 0U, MDP_PIN_FUNCTION_QSPI, "flexspi", "CS");
    ADD_NXP_ROUTE(3U, 7U, MDP_PIN_FUNCTION_QSPI, "flexspi", "SCK");
    ADD_NXP_ROUTE(3U, 8U, MDP_PIN_FUNCTION_QSPI, "flexspi", "IO0");
    ADD_NXP_ROUTE(3U, 9U, MDP_PIN_FUNCTION_QSPI, "flexspi", "IO1");
    ADD_NXP_ROUTE(3U, 10U, MDP_PIN_FUNCTION_QSPI, "flexspi", "IO2");
    ADD_NXP_ROUTE(3U, 11U, MDP_PIN_FUNCTION_QSPI, "flexspi", "IO3");
    ADD_NXP_ROUTE(3U, 6U, MDP_PIN_FUNCTION_QSPI, "flexspi", "DQS");
    ADD_NXP_ROUTE(3U, 16U, MDP_PIN_FUNCTION_I2S, "sai1", "BCLK");
    ADD_NXP_ROUTE(3U, 17U, MDP_PIN_FUNCTION_I2S, "sai1", "LRCLK");
    ADD_NXP_ROUTE(3U, 20U, MDP_PIN_FUNCTION_I2S, "sai1", "DOUT");
    ADD_NXP_ROUTE(3U, 18U, MDP_PIN_FUNCTION_I2S, "sai1", "RX_BCLK");
    ADD_NXP_ROUTE(3U, 19U, MDP_PIN_FUNCTION_I2S, "sai1", "RX_LRCLK");
    ADD_NXP_ROUTE(3U, 21U, MDP_PIN_FUNCTION_I2S, "sai1", "DIN");
    ADD_NXP_ROUTE(2U, 6U, MDP_PIN_FUNCTION_I2S, "sai0", "BCLK");
    ADD_NXP_ROUTE(2U, 7U, MDP_PIN_FUNCTION_I2S, "sai0", "LRCLK");
    ADD_NXP_ROUTE(2U, 2U, MDP_PIN_FUNCTION_I2S, "sai0", "DOUT");
    ADD_NXP_ROUTE(1U, 20U, MDP_PIN_FUNCTION_ETHERNET, "enet", "MDC");
    ADD_NXP_ROUTE(1U, 21U, MDP_PIN_FUNCTION_ETHERNET, "enet", "MDIO");
    ADD_NXP_ROUTE(1U, 13U, MDP_PIN_FUNCTION_ETHERNET, "enet", "RXDV");
    ADD_NXP_ROUTE(1U, 14U, MDP_PIN_FUNCTION_ETHERNET, "enet", "RXD0");
    ADD_NXP_ROUTE(1U, 15U, MDP_PIN_FUNCTION_ETHERNET, "enet", "RXD1");
    ADD_NXP_ROUTE(1U, 4U, MDP_PIN_FUNCTION_ETHERNET, "enet", "TX_CLK");
    ADD_NXP_ROUTE(1U, 5U, MDP_PIN_FUNCTION_ETHERNET, "enet", "TX_EN");
    ADD_NXP_ROUTE(1U, 6U, MDP_PIN_FUNCTION_ETHERNET, "enet", "TXD0");
    ADD_NXP_ROUTE(1U, 7U, MDP_PIN_FUNCTION_ETHERNET, "enet", "TXD1");
    ADD_NXP_ROUTE(1U, 10U, MDP_PIN_FUNCTION_CAN, "flexcan0", "CAN_TX");
    ADD_NXP_ROUTE(1U, 11U, MDP_PIN_FUNCTION_CAN, "flexcan0", "CAN_RX");
    ADD_NXP_ROUTE(2U, 4U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "CLK");
    ADD_NXP_ROUTE(2U, 5U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "CMD");
    ADD_NXP_ROUTE(2U, 3U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "D0");
    ADD_NXP_ROUTE(2U, 2U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "D1");
    ADD_NXP_ROUTE(2U, 7U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "D2");
    ADD_NXP_ROUTE(2U, 6U, MDP_PIN_FUNCTION_SDIO, "usdhc0", "D3");
    ADD_NXP_ROUTE(4U, 23U, MDP_PIN_FUNCTION_ADC, "lpadc0", "AIN");
    ADD_NXP_ROUTE(4U, 15U, MDP_PIN_FUNCTION_ADC, "lpadc0", "AIN");
    ADD_NXP_ROUTE(4U, 19U, MDP_PIN_FUNCTION_ADC, "lpadc0", "AIN");
    ADD_NXP_ROUTE(4U, 2U, MDP_PIN_FUNCTION_DAC, "dac0", "OUT");
    ADD_NXP_ROUTE(2U, 6U, MDP_PIN_FUNCTION_PWM, "flexpwm1", "PWM");
    ADD_NXP_ROUTE(2U, 7U, MDP_PIN_FUNCTION_PWM, "flexpwm1", "PWM");
    ADD_NXP_ROUTE(2U, 4U, MDP_PIN_FUNCTION_PWM, "flexpwm1", "PWM");
    ADD_NXP_ROUTE(2U, 5U, MDP_PIN_FUNCTION_PWM, "flexpwm1", "PWM");
#undef ADD_NXP_ROUTE
    return 0;
}
#endif

int mdp_pinmux_register_soc_pins(void)
{
#if defined(MDP_PIN_PROFILE_ESP32S3)
    return register_esp32s3_pins();
#elif defined(MDP_PIN_PROFILE_NRF52840DK)
    return register_nrf52840dk_pins();
#elif defined(MDP_PIN_PROFILE_RPI_PICO)
    return register_rpi_pico_pins();
#elif defined(MDP_PIN_PROFILE_NUCLEO_F446RE)
    return register_nucleo_f446re_pins();
#elif defined(MDP_PIN_PROFILE_FRDM_MCXN947_CPU0)
    return register_frdm_mcxn947_cpu0_pins();
#else
    return -ENOTSUP;
#endif
}
