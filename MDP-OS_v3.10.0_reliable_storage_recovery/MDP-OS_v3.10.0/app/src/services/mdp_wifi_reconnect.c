#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/kernel.h>
#include "mdp/mdp_wifi_reconnect.h"

#if defined(CONFIG_MDP_WIFI_RECONNECT)
#ifndef CONFIG_MDP_WIFI_RECONNECT_INITIAL_S
#define CONFIG_MDP_WIFI_RECONNECT_INITIAL_S 2
#endif
#ifndef CONFIG_MDP_WIFI_RECONNECT_MAX_S
#define CONFIG_MDP_WIFI_RECONNECT_MAX_S 300
#endif

static struct k_work_delayable reconnect_work;
static struct k_mutex reconnect_lock;
static mdp_wifi_credentials_provider_t credential_provider;
static void *provider_context;
static bool initialized;
static bool running;
static uint32_t attempts;
static uint32_t next_delay_s = CONFIG_MDP_WIFI_RECONNECT_INITIAL_S;

static void wipe_credentials(volatile uint8_t *p, size_t n)
{
    while (n-- > 0U) {
        *p++ = 0U;
    }
}

static void reconnect_handler(struct k_work *work)
{
    struct mdp_wifi_credentials credentials;
    struct mdp_wifi_config config;
    struct mdp_wifi_status status;
    mdp_wifi_credentials_provider_t provider;
    void *context;
    bool active;
    int rc;
    ARG_UNUSED(work);

    k_mutex_lock(&reconnect_lock, K_FOREVER);
    active = running;
    provider = credential_provider;
    context = provider_context;
    k_mutex_unlock(&reconnect_lock);
    if (!active || provider == NULL) {
        return;
    }

    memset(&status, 0, sizeof(status));
    rc = mdp_wifi_status_get(&status);
    if (rc == 0 && status.connected) {
        k_mutex_lock(&reconnect_lock, K_FOREVER);
        next_delay_s = CONFIG_MDP_WIFI_RECONNECT_INITIAL_S;
        k_mutex_unlock(&reconnect_lock);
        (void)k_work_reschedule(&reconnect_work,
            K_SECONDS(CONFIG_MDP_WIFI_RECONNECT_INITIAL_S));
        return;
    }

    memset(&credentials, 0, sizeof(credentials));
    rc = provider(context, &credentials);
    if (rc == 0) {
        config.ssid = credentials.ssid;
        config.password = (credentials.security == MDP_WIFI_SECURITY_OPEN) ? NULL : credentials.password;
        config.security = credentials.security;
        config.connect_timeout_s = 30U;
        rc = mdp_wifi_connect(&config);
    }
    wipe_credentials((volatile uint8_t *)&credentials, sizeof(credentials));

    k_mutex_lock(&reconnect_lock, K_FOREVER);
    attempts++;
    if (rc == 0) {
        next_delay_s = CONFIG_MDP_WIFI_RECONNECT_INITIAL_S;
    } else if (next_delay_s < CONFIG_MDP_WIFI_RECONNECT_MAX_S) {
        uint32_t doubled = next_delay_s * 2U;
        next_delay_s = (doubled > CONFIG_MDP_WIFI_RECONNECT_MAX_S) ?
                       CONFIG_MDP_WIFI_RECONNECT_MAX_S : doubled;
    }
    active = running;
    uint32_t delay = next_delay_s;
    k_mutex_unlock(&reconnect_lock);
    if (active) {
        /* A successful request is asynchronous: allow the driver's configured
         * connect timeout to complete before retrying, avoiding duplicate
         * association requests while the interface is still connecting. */
        (void)k_work_reschedule(&reconnect_work,
            K_SECONDS((rc == 0) ? 30U : delay));
    }
}

int mdp_wifi_reconnect_init(mdp_wifi_credentials_provider_t provider, void *context)
{
    if (provider == NULL) {
        return -EINVAL;
    }
    if (initialized) {
        return -EALREADY;
    }
    k_mutex_init(&reconnect_lock);
    k_work_init_delayable(&reconnect_work, reconnect_handler);
    credential_provider = provider;
    provider_context = context;
    initialized = true;
    return 0;
}

int mdp_wifi_reconnect_start(void)
{
    if (!initialized) {
        return -ENODEV;
    }
    k_mutex_lock(&reconnect_lock, K_FOREVER);
    if (running) {
        k_mutex_unlock(&reconnect_lock);
        return -EALREADY;
    }
    running = true;
    next_delay_s = CONFIG_MDP_WIFI_RECONNECT_INITIAL_S;
    k_mutex_unlock(&reconnect_lock);
    return k_work_schedule(&reconnect_work, K_NO_WAIT) < 0 ? -EIO : 0;
}

int mdp_wifi_reconnect_stop(void)
{
    if (!initialized) {
        return -ENODEV;
    }
    k_mutex_lock(&reconnect_lock, K_FOREVER);
    running = false;
    k_mutex_unlock(&reconnect_lock);
    (void)k_work_cancel_delayable(&reconnect_work);
    return 0;
}

bool mdp_wifi_reconnect_is_running(void)
{
    bool value;
    if (!initialized) return false;
    k_mutex_lock(&reconnect_lock, K_FOREVER);
    value = running;
    k_mutex_unlock(&reconnect_lock);
    return value;
}

uint32_t mdp_wifi_reconnect_attempts(void)
{
    uint32_t value;
    if (!initialized) return 0U;
    k_mutex_lock(&reconnect_lock, K_FOREVER);
    value = attempts;
    k_mutex_unlock(&reconnect_lock);
    return value;
}
#else
int mdp_wifi_reconnect_init(mdp_wifi_credentials_provider_t provider, void *context)
{ (void)provider; (void)context; return -ENOTSUP; }
int mdp_wifi_reconnect_start(void) { return -ENOTSUP; }
int mdp_wifi_reconnect_stop(void) { return -ENOTSUP; }
bool mdp_wifi_reconnect_is_running(void) { return false; }
uint32_t mdp_wifi_reconnect_attempts(void) { return 0U; }
#endif
