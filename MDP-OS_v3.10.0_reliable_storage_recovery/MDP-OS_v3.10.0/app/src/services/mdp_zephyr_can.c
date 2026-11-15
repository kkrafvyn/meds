#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>
#include <zephyr/sys/util.h>
#include "mdp/mdp_zephyr_can.h"

static void can_rx_callback(const struct device *dev, struct can_frame *frame, void *user_data)
{
    ARG_UNUSED(dev);
    struct mdp_zephyr_can_context *ctx = user_data;
    if (ctx == NULL || frame == NULL || !ctx->registered) return;
    struct mdp_comm_frame mdp_frame = {
        .channel = (uint16_t)frame->id,
        .flags = 0U,
        .sequence = 0U,
        .data = frame->data,
        .length = frame->dlc
    };
    (void)mdp_comm_deliver_received(ctx->link_id, &mdp_frame);
}

static int can_start_link(void *context)
{
    struct mdp_zephyr_can_context *ctx = context;
    if (ctx == NULL || !device_is_ready(ctx->device)) return -ENODEV;
    int rc = can_start(ctx->device);
    if (rc != 0 && rc != -EALREADY) return rc;
    struct can_filter filter = { .flags = 0U, .id = 0U, .mask = 0U };
    ctx->rx_filter_id = can_add_rx_filter(ctx->device, can_rx_callback, ctx, &filter);
    if (ctx->rx_filter_id < 0) {
        (void)can_stop(ctx->device);
        return ctx->rx_filter_id;
    }
    return 0;
}

static int can_stop_link(void *context)
{
    struct mdp_zephyr_can_context *ctx = context;
    if (ctx == NULL || !device_is_ready(ctx->device)) return -ENODEV;
    if (ctx->rx_filter_id >= 0) {
        can_remove_rx_filter(ctx->device, ctx->rx_filter_id);
        ctx->rx_filter_id = -1;
    }
    int rc = can_stop(ctx->device);
    return (rc == -EALREADY) ? 0 : rc;
}

static int can_send_frame(void *context, const struct mdp_comm_frame *frame)
{
    struct mdp_zephyr_can_context *ctx = context;
    if (ctx == NULL || frame == NULL || !device_is_ready(ctx->device)) return -ENODEV;
    if (frame->length > CAN_MAX_DLEN || frame->channel > CAN_STD_ID_MASK ||
        (frame->data == NULL && frame->length != 0U)) return -EMSGSIZE;
    struct can_frame can_frame = { .id = frame->channel, .dlc = (uint8_t)frame->length };
    if (frame->length != 0U) memcpy(can_frame.data, frame->data, frame->length);
    return can_send(ctx->device, &can_frame, K_MSEC(100), NULL, NULL);
}

static int can_status(void *context, struct mdp_comm_link_status *status)
{
    struct mdp_zephyr_can_context *ctx = context;
    enum can_state state;
    struct can_bus_err_cnt err_cnt = { 0 };
    if (ctx == NULL || status == NULL || !device_is_ready(ctx->device)) return -ENODEV;
    int rc = can_get_state(ctx->device, &state, &err_cnt);
    if (rc != 0) return rc;
    status->connected = (state == CAN_STATE_ERROR_ACTIVE || state == CAN_STATE_ERROR_WARNING);
    status->last_error = (state == CAN_STATE_BUS_OFF) ? -ENETDOWN : 0;
    return 0;
}

static const struct mdp_comm_link_ops link_ops = {
    .start = can_start_link, .stop = can_stop_link,
    .send = can_send_frame, .status_get = can_status
};

int mdp_zephyr_can_register(struct mdp_zephyr_can_context *ctx,
                            const struct device *dev, const char *name,
                            uint8_t *link_id)
{
    if (ctx == NULL || dev == NULL || name == NULL || !device_is_ready(dev)) return -ENODEV;
    memset(ctx, 0, sizeof(*ctx));
    ctx->device = dev;
    ctx->rx_filter_id = -1;
    struct mdp_comm_link link = {
        .name = name, .type = MDP_COMM_LINK_CAN,
        .capabilities = MDP_COMM_CAP_RECEIVE,
        .max_frame_size = CAN_MAX_DLEN,
        .ops = &link_ops, .context = ctx
    };
    int rc = mdp_comm_register_link(&link, &ctx->link_id);
    if (rc == 0) {
        ctx->registered = true;
        if (link_id != NULL) *link_id = ctx->link_id;
    }
    return rc;
}
