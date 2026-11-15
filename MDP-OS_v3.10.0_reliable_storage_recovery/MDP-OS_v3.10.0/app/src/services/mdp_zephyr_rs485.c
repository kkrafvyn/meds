#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include "mdp/mdp_zephyr_rs485.h"

static int rs485_start(void *context)
{
    struct mdp_zephyr_rs485_context *ctx = context;
    if (ctx == NULL || !device_is_ready(ctx->uart) || !gpio_is_ready_dt(&ctx->driver_enable)) return -ENODEV;
    int rc = gpio_pin_configure_dt(&ctx->driver_enable, GPIO_OUTPUT_INACTIVE);
    if (rc == 0) ctx->running = true;
    return rc;
}
static int rs485_stop(void *context)
{
    struct mdp_zephyr_rs485_context *ctx = context;
    if (ctx == NULL || !ctx->running) return -EALREADY;
    int rc = gpio_pin_set_dt(&ctx->driver_enable, 0);
    if (rc == 0) ctx->running = false;
    return rc;
}
static int rs485_send(void *context, const struct mdp_comm_frame *frame)
{
    struct mdp_zephyr_rs485_context *ctx = context;
    struct uart_config cfg;
    if (ctx == NULL || frame == NULL || !ctx->running ||
        (frame->data == NULL && frame->length != 0U)) return -EINVAL;
    if (frame->length > CONFIG_MDP_COMM_MAX_FRAME_SIZE) return -EMSGSIZE;
    int rc = uart_config_get(ctx->uart, &cfg);
    if (rc != 0 || cfg.baudrate == 0U) return (rc != 0) ? rc : -EINVAL;
    rc = gpio_pin_set_dt(&ctx->driver_enable, 1);
    if (rc != 0) return rc;
    if (ctx->pre_tx_delay_us != 0U) k_busy_wait(ctx->pre_tx_delay_us);
    for (size_t i = 0U; i < frame->length; ++i) uart_poll_out(ctx->uart, frame->data[i]);
    /* uart_poll_out waits for FIFO availability, not necessarily final stop-bit
     * completion. Hold DE for a calculated character drain time before release. */
    uint64_t drain_us = ((uint64_t)frame->length * 12ULL * 1000000ULL + cfg.baudrate - 1U) / cfg.baudrate;
    if (drain_us > 0U) k_busy_wait((uint32_t)MIN(drain_us, UINT32_MAX));
    if (ctx->post_tx_delay_us != 0U) k_busy_wait(ctx->post_tx_delay_us);
    int de_rc = gpio_pin_set_dt(&ctx->driver_enable, 0);
    return de_rc;
}
static int rs485_status(void *context, struct mdp_comm_link_status *status)
{
    struct mdp_zephyr_rs485_context *ctx = context;
    if (ctx == NULL || status == NULL || !device_is_ready(ctx->uart)) return -ENODEV;
    /* RS-485 has no carrier/peer-detection mechanism in this adapter. */
    status->connected = false;
    return 0;
}
static const struct mdp_comm_link_ops rs485_ops = {
    .start = rs485_start, .stop = rs485_stop, .send = rs485_send, .status_get = rs485_status
};
int mdp_zephyr_rs485_register(struct mdp_zephyr_rs485_context *ctx,
                              const struct device *uart,
                              const struct gpio_dt_spec *de,
                              uint32_t pre_delay, uint32_t post_delay,
                              const char *name, uint8_t *link_id)
{
    if (ctx == NULL || uart == NULL || de == NULL || name == NULL ||
        !device_is_ready(uart) || !gpio_is_ready_dt(de)) return -ENODEV;
    memset(ctx, 0, sizeof(*ctx));
    ctx->uart = uart; ctx->driver_enable = *de;
    ctx->pre_tx_delay_us = pre_delay; ctx->post_tx_delay_us = post_delay;
    struct mdp_comm_link link = {
        .name = name, .type = MDP_COMM_LINK_RS485, .capabilities = 0U,
        .max_frame_size = CONFIG_MDP_COMM_MAX_FRAME_SIZE,
        .ops = &rs485_ops, .context = ctx
    };
    return mdp_comm_register_link(&link, link_id);
}
