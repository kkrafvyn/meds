#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_config.h"
#include "mdp/mdp_profile.h"

#define MDP_CONFIG_DIAGNOSTICS_MIN_MS 250U
#define MDP_CONFIG_DIAGNOSTICS_MAX_MS 60000U
#define MDP_CONFIG_STORAGE_FLUSH_MIN_MS 100U
#define MDP_CONFIG_STORAGE_FLUSH_MAX_MS 60000U

static struct k_mutex config_lock;
static bool config_initialized;
static struct mdp_runtime_config active_config;
static struct mdp_runtime_config previous_config;
static bool previous_config_valid;
static const struct mdp_config_backend *config_backend;
static struct mdp_config_status config_status;

static int validate_config(const struct mdp_runtime_config *candidate)
{
    if (candidate == NULL || candidate->schema_version != MDP_CONFIG_SCHEMA_VERSION) {
        return -EINVAL;
    }

    if (candidate->diagnostics_period_ms < MDP_CONFIG_DIAGNOSTICS_MIN_MS ||
        candidate->diagnostics_period_ms > MDP_CONFIG_DIAGNOSTICS_MAX_MS ||
        candidate->storage_flush_period_ms < MDP_CONFIG_STORAGE_FLUSH_MIN_MS ||
        candidate->storage_flush_period_ms > MDP_CONFIG_STORAGE_FLUSH_MAX_MS) {
        return -ERANGE;
    }

    if (memchr(candidate->selected_product_id, '\0', sizeof(candidate->selected_product_id)) == NULL) return -EINVAL;

    /* work_role maps to mdp_intended_use_class; keep within known enum span. */
    if (candidate->work_role > (uint32_t)MDP_USE_CLASS_HOSPITAL_INFRA) {
        return -ERANGE;
    }

    return 0;
}

int mdp_config_register_backend(const struct mdp_config_backend *backend)
{
    if (backend == NULL || backend->ops == NULL || backend->ops->load == NULL ||
        backend->ops->save_atomic == NULL) {
        return -EINVAL;
    }
    if (config_initialized || config_backend != NULL) {
        return -EBUSY;
    }
    config_backend = backend;
    return 0;
}

static void config_load_defaults(struct mdp_runtime_config *config)
{
    memset(config, 0, sizeof(*config));
    config->schema_version = MDP_CONFIG_SCHEMA_VERSION;
    config->revision = 1U;
    config->diagnostics_period_ms = 5000U;
    config->storage_flush_period_ms = 1000U;
    config->work_role = 0U; /* MDP_USE_CLASS_ENGINEERING until UI configures */
    config->selected_product_id[0] = '\0';
}

int mdp_config_init(void)
{
    k_mutex_init(&config_lock);
    k_mutex_lock(&config_lock, K_FOREVER);
    config_load_defaults(&active_config);
    previous_config_valid = false;
    config_status.recovery_state = MDP_CONFIG_RECOVERY_DEFAULTS;
    config_status.recovery_error = 0;
    config_status.active_revision = active_config.revision;

    if (config_backend != NULL) {
        struct mdp_runtime_config persisted;
        memset(&persisted, 0, sizeof(persisted));
        int rc = config_backend->ops->load(config_backend->context, &persisted);
        int validation_rc = (rc == 0) ? validate_config(&persisted) : rc;
        if (rc == 0 && persisted.schema_version > 0U &&
            persisted.schema_version < MDP_CONFIG_SCHEMA_VERSION) {
            /* Forward-migrate older schemas. */
            if (persisted.schema_version < 3U) {
                persisted.work_role = 0U; /* work_role added in v3 */
            }
            if (persisted.schema_version < 4U) {
                memset(persisted.selected_product_id, 0, sizeof(persisted.selected_product_id));
            }
            persisted.schema_version = MDP_CONFIG_SCHEMA_VERSION;
            if (persisted.revision == UINT32_MAX) {
                k_mutex_unlock(&config_lock);
                return -EOVERFLOW;
            }
            persisted.revision++;
            rc = validate_config(&persisted);
            if (rc == 0) {
                rc = config_backend->ops->save_atomic(config_backend->context, &persisted);
            }
            if (rc == 0) {
                active_config = persisted;
                config_status.recovery_state = MDP_CONFIG_RECOVERY_MIGRATED;
            } else {
                /* Migrate failed: restore defaults rather than failing boot. */
                config_status.recovery_error = rc;
                config_status.recovery_state = MDP_CONFIG_RECOVERY_DEFAULTS_RESTORED;
                rc = config_backend->ops->save_atomic(config_backend->context, &active_config);
                if (rc != 0) {
                    k_mutex_unlock(&config_lock);
                    return rc;
                }
            }
        } else if (rc == 0 && persisted.schema_version > MDP_CONFIG_SCHEMA_VERSION) {
            k_mutex_unlock(&config_lock);
            return -EPROTONOSUPPORT;
        } else if (rc == 0 && validation_rc == 0) {
            active_config = persisted;
            config_status.recovery_state = MDP_CONFIG_RECOVERY_LOADED;
        } else if (rc == -ENOENT) {
            /* First boot: defaults remain active and no flash write is needed. */
        } else if (rc == 0 || rc == -EBADMSG || rc == -EINVAL || rc == -ERANGE) {
            config_status.recovery_error = (rc == 0) ? validation_rc : rc;
            config_status.recovery_state = MDP_CONFIG_RECOVERY_DEFAULTS_RESTORED;
            rc = config_backend->ops->save_atomic(config_backend->context, &active_config);
            if (rc != 0) {
                k_mutex_unlock(&config_lock);
                return rc;
            }
        } else {
            k_mutex_unlock(&config_lock);
            return rc;
        }
    }
    config_status.active_revision = active_config.revision;
    config_initialized = true;
    k_mutex_unlock(&config_lock);
    return 0;
}

int mdp_config_get(struct mdp_runtime_config *config)
{
    if (config == NULL) {
        return -EINVAL;
    }
    if (!config_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&config_lock, K_FOREVER);
    memcpy(config, &active_config, sizeof(*config));
    k_mutex_unlock(&config_lock);
    return 0;
}

int mdp_config_get_status(struct mdp_config_status *status)
{
    if (status == NULL) return -EINVAL;
    if (!config_initialized) return -EACCES;
    k_mutex_lock(&config_lock, K_FOREVER);
    config_status.active_revision = active_config.revision;
    *status = config_status;
    k_mutex_unlock(&config_lock);
    return 0;
}

int mdp_config_update(const struct mdp_runtime_config *candidate,
                      struct mdp_runtime_config *applied)
{
    int rc = validate_config(candidate);

    if (rc != 0) {
        return rc;
    }
    if (!config_initialized) {
        return -EACCES;
    }

    k_mutex_lock(&config_lock, K_FOREVER);
    if (active_config.revision == UINT32_MAX) {
        k_mutex_unlock(&config_lock);
        return -EOVERFLOW;
    }
    struct mdp_runtime_config next = *candidate;
    next.revision = active_config.revision + 1U;
    if (config_backend != NULL) {
        rc = config_backend->ops->save_atomic(config_backend->context, &next);
        if (rc != 0) {
            k_mutex_unlock(&config_lock);
            return rc;
        }
    }
    previous_config = active_config;
    previous_config_valid = true;
    active_config = next;
    config_status.active_revision = active_config.revision;
    if (applied != NULL) {
        memcpy(applied, &active_config, sizeof(*applied));
    }
    k_mutex_unlock(&config_lock);
    return 0;
}

int mdp_config_rollback(void)
{
    int rc = 0;
    if (!config_initialized) return -EACCES;
    k_mutex_lock(&config_lock, K_FOREVER);
    if (!previous_config_valid) {
        k_mutex_unlock(&config_lock);
        return -ENOENT;
    }
    struct mdp_runtime_config rollback = previous_config;
    if (active_config.revision == UINT32_MAX) {
        k_mutex_unlock(&config_lock);
        return -EOVERFLOW;
    }
    rollback.revision = active_config.revision + 1U;
    if (config_backend != NULL) {
        rc = config_backend->ops->save_atomic(config_backend->context, &rollback);
        if (rc != 0) {
            k_mutex_unlock(&config_lock);
            return rc;
        }
    }
    previous_config = active_config;
    active_config = rollback;
    config_status.active_revision = active_config.revision;
    k_mutex_unlock(&config_lock);
    return 0;
}
