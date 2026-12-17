#include "mdp/mdp_product_runtime.h"
#include "mdp/mdp_config.h"
#include "mdp_product_manifests.inc"
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
K_MUTEX_DEFINE(product_lock);
static struct mdp_module_capability capabilities[MDP_PRODUCT_MAX_CAPABILITIES];
static size_t capability_count;
static uint32_t published_age_ms[MDP_PRODUCT_MAX_CAPABILITIES];
static int64_t published_ms[MDP_PRODUCT_MAX_CAPABILITIES];
static char board_name[48];
static struct mdp_product_hardware hardware;
static const struct mdp_product_manifest *selected;
static const struct mdp_product_pipeline *pipeline;
static bool active_session;
static bool ready;
#if defined(MDP_TEST_PRODUCTS)
static const struct mdp_product_manifest *fixtures[2];
static size_t fixture_count;
int mdp_product_test_add_manifest(const struct mdp_product_manifest *m) {
  if (!m || fixture_count == 2U)
    return -EINVAL;
  fixtures[fixture_count++] = m;
  return 0;
}
#endif
size_t mdp_product_manifest_count(void) {
  return sizeof(product_manifests) / sizeof(product_manifests[0]);
}
const struct mdp_product_manifest *mdp_product_manifest_at(size_t i) {
  return i < mdp_product_manifest_count() ? &product_manifests[i] : NULL;
}
const struct mdp_product_manifest *mdp_product_manifest_find(const char *id) {
  if (!id)
    return NULL;
  for (size_t i = 0; i < mdp_product_manifest_count(); i++)
    if (!strcmp(id, product_manifests[i].id))
      return &product_manifests[i];
#if defined(MDP_TEST_PRODUCTS)
  for (size_t i = 0; i < fixture_count; i++)
    if (!strcmp(id, fixtures[i]->id))
      return fixtures[i];
#endif
  return NULL;
}
int mdp_product_resolve(const struct mdp_product_manifest *m,
                        const struct mdp_product_hardware *h,
                        struct mdp_product_resolution *r) {
  if (!m || !h || !r || (!m->requirements && m->requirement_count) ||
      (!h->capabilities && h->count) || m->requirement_count > 32U ||
      h->count > MDP_PRODUCT_MAX_CAPABILITIES)
    return -EINVAL;
  memset(r, 0, sizeof(*r));
  if (m->schema != MDP_PRODUCT_CONTRACT_SCHEMA || !m->specifications_complete ||
      !m->profile || !m->pipeline_id)
    r->blocks |= MDP_PRODUCT_BLOCK_SPECIFICATIONS;
  if (!m->board_id || !h->board_id || strcmp(m->board_id, h->board_id))
    r->blocks |= MDP_PRODUCT_BLOCK_BOARD;
  if (!h->resource_budget_verified ||
      m->minimum_ram_bytes > h->available_ram_bytes)
    r->blocks |= MDP_PRODUCT_BLOCK_RESOURCES;
  if (m->profile && ((m->profile->requires_audible_alarm ||
                      m->profile->requires_visual_alarm) &&
                     !h->alarm_outputs_ready))
    r->blocks |= MDP_PRODUCT_BLOCK_HEALTH;
  if (m->profile && m->profile->requires_hardware_watchdog &&
      !h->watchdog_ready)
    r->blocks |= MDP_PRODUCT_BLOCK_HEALTH;
#if defined(CONFIG_MDP_REQUIRE_PRODUCTION_SECURITY)
  if (!m->profile || !m->profile->evidence_pack_id)
    r->blocks |= MDP_PRODUCT_BLOCK_RELEASE_EVIDENCE;
#endif
  if (m->independent_protection_required && !h->independent_protection_ready)
    r->blocks |= MDP_PRODUCT_BLOCK_PROTECTION;
  for (size_t i = 0; i < m->requirement_count; i++) {
    const struct mdp_capability_requirement *q = &m->requirements[i];
    bool found = false, role_found = false, calibration_bad = false;
    if (!q->role || !q->unit || !q->driver_id || !q->maximum_age_ms ||
        !q->channels) {
      r->blocks |= MDP_PRODUCT_BLOCK_SPECIFICATIONS;
      continue;
    }
    for (size_t j = 0; j < h->count; j++) {
      const struct mdp_module_capability *c = &h->capabilities[j];
      if (strcmp(c->role, q->role))
        continue;
      role_found = true;
      if (!c->recognized || !c->driver_ready || c->simulated ||
          strcmp(c->unit, q->unit) || strcmp(c->driver_id, q->driver_id) ||
          c->channels < q->channels || c->rate_hz < q->minimum_rate_hz ||
          c->age_ms > q->maximum_age_ms)
        continue;
      if (q->calibration_required && !c->calibration_valid) {
        calibration_bad = true;
        continue;
      }
      found = true;
      break;
    }
    if (found)
      r->matched_count++;
    else {
      r->missing_count++;
      r->blocks |= role_found ? MDP_PRODUCT_BLOCK_DATA_CONTRACT
                              : MDP_PRODUCT_BLOCK_MISSING;
      if (calibration_bad)
        r->blocks |= MDP_PRODUCT_BLOCK_CALIBRATION;
    }
  }
  return r->blocks ? -EAGAIN : 0;
}
static void refresh_ages(void) {
  int64_t now = k_uptime_get();
  for (size_t i = 0; i < capability_count; i++) {
    uint64_t elapsed =
        now >= published_ms[i] ? (uint64_t)(now - published_ms[i]) : UINT32_MAX;
    uint64_t age = elapsed + published_age_ms[i];
    capabilities[i].age_ms = age > UINT32_MAX ? UINT32_MAX : (uint32_t)age;
  }
}
static void quiesce(void) {
  ready = false;
  if (pipeline && pipeline->abort)
    pipeline->abort();
}
int mdp_product_bind_hardware(const char *id, uint32_t ram, bool measured,
                              bool protection) {
  if (!id || !id[0] || strlen(id) >= sizeof(board_name))
    return -EINVAL;
  k_mutex_lock(&product_lock, K_FOREVER);
  if (active_session) {
    k_mutex_unlock(&product_lock);
    return -EBUSY;
  }
  strcpy(board_name, id);
  hardware.board_id = board_name;
  hardware.available_ram_bytes = ram;
  hardware.resource_budget_verified = measured;
  hardware.independent_protection_ready = protection;
  quiesce();
  k_mutex_unlock(&product_lock);
  return 0;
}
int mdp_product_set_runtime_health(bool alarms, bool watchdog) {
  k_mutex_lock(&product_lock, K_FOREVER);
  hardware.alarm_outputs_ready = alarms;
  hardware.watchdog_ready = watchdog;
  if (ready && selected) {
    struct mdp_product_resolution check;
    if (mdp_product_resolve(selected, &hardware, &check))
      quiesce();
  }
  k_mutex_unlock(&product_lock);
  return 0;
}
int mdp_product_publish_capability(const struct mdp_module_capability *c) {
  if (!c || !memchr(c->instance, 0, sizeof(c->instance)) || !c->instance[0] ||
      !memchr(c->role, 0, sizeof(c->role)) || !c->role[0] ||
      !memchr(c->unit, 0, sizeof(c->unit)) ||
      !memchr(c->driver_id, 0, sizeof(c->driver_id)))
    return -EINVAL;
  k_mutex_lock(&product_lock, K_FOREVER);
  size_t i;
  for (i = 0; i < capability_count; i++)
    if (!strcmp(capabilities[i].instance, c->instance))
      break;
  if (i == capability_count) {
    if (i == MDP_PRODUCT_MAX_CAPABILITIES) {
      k_mutex_unlock(&product_lock);
      return -ENOSPC;
    }
    capability_count++;
  }
  capabilities[i] = *c;
  published_ms[i] = k_uptime_get();
  published_age_ms[i] = c->age_ms;
  refresh_ages();
  hardware.capabilities = capabilities;
  hardware.count = capability_count;
  if (ready && selected) {
    struct mdp_product_resolution r;
    if (mdp_product_resolve(selected, &hardware, &r))
      quiesce();
  }
  k_mutex_unlock(&product_lock);
  return 0;
}
int mdp_product_remove_capability(const char *instance) {
  if (!instance)
    return -EINVAL;
  k_mutex_lock(&product_lock, K_FOREVER);
  for (size_t i = 0; i < capability_count; i++)
    if (!strcmp(capabilities[i].instance, instance)) {
      for (size_t j = i; j + 1 < capability_count; j++) {
        capabilities[j] = capabilities[j + 1];
        published_ms[j] = published_ms[j + 1];
        published_age_ms[j] = published_age_ms[j + 1];
      }
      capability_count--;
      hardware.count = capability_count;
      quiesce();
      k_mutex_unlock(&product_lock);
      return 0;
    }
  k_mutex_unlock(&product_lock);
  return -ENOENT;
}
int mdp_product_register_pipeline(const struct mdp_product_pipeline *p) {
  if (!p || !p->prepare || !p->commit || !p->abort)
    return -EINVAL;
  k_mutex_lock(&product_lock, K_FOREVER);
  if (active_session || pipeline) {
    k_mutex_unlock(&product_lock);
    return -EBUSY;
  }
  pipeline = p;
  k_mutex_unlock(&product_lock);
  return 0;
}
int mdp_product_preview(const char *id, struct mdp_product_resolution *r) {
  const struct mdp_product_manifest *m = mdp_product_manifest_find(id);
  if (!m || !r)
    return -EINVAL;
  k_mutex_lock(&product_lock, K_FOREVER);
  refresh_ages();
  int rc = mdp_product_resolve(m, &hardware, r);
  if (!pipeline) {
    r->blocks |= MDP_PRODUCT_BLOCK_PIPELINE;
    rc = -EAGAIN;
  }
  k_mutex_unlock(&product_lock);
  return rc;
}
static void select_manifest(const struct mdp_product_manifest *m) {
  selected = m;
}

int mdp_product_restore_selection(const char *id) {
  const struct mdp_product_manifest *m = mdp_product_manifest_find(id);
  if (!m)
    return -ENOENT;
  k_mutex_lock(&product_lock, K_FOREVER);
  if (active_session) {
    k_mutex_unlock(&product_lock);
    return -EBUSY;
  }
  quiesce();
  select_manifest(m);
  k_mutex_unlock(&product_lock);
  return 0;
}
int mdp_product_activate(const char *id, bool authorized) {
  if (!authorized)
    return -EACCES;
  const struct mdp_product_manifest *m = mdp_product_manifest_find(id);
  if (!m)
    return -ENOENT;
  k_mutex_lock(&product_lock, K_FOREVER);
  if (active_session) {
    k_mutex_unlock(&product_lock);
    return -EBUSY;
  }
  refresh_ages();
  struct mdp_product_resolution resolution;
  int rc = mdp_product_resolve(m, &hardware, &resolution);
  if (rc || !pipeline) {
    k_mutex_unlock(&product_lock);
    return rc ? rc : -ENOTSUP;
  }
  struct mdp_runtime_config cfg;
  rc = mdp_config_get(&cfg);
  if (rc) {
    k_mutex_unlock(&product_lock);
    return rc;
  }
  ready = false;
  rc = pipeline->prepare(m);
  if (rc) {
    pipeline->abort();
    k_mutex_unlock(&product_lock);
    return rc;
  }
  memset(cfg.selected_product_id, 0, sizeof(cfg.selected_product_id));
  strncpy(cfg.selected_product_id, m->id, sizeof(cfg.selected_product_id) - 1U);
  cfg.work_role = (uint32_t)m->use_class;
  rc = mdp_config_update(&cfg, NULL);
  if (rc) {
    pipeline->abort();
    k_mutex_unlock(&product_lock);
    return rc;
  }
  rc = pipeline->commit(m);
  if (rc) {
    pipeline->abort();
    ready = false;
    if (mdp_config_rollback() != 0)
      select_manifest(m);
    k_mutex_unlock(&product_lock);
    return rc;
  }
  select_manifest(m);
  ready = true;
  k_mutex_unlock(&product_lock);
  return 0;
}
const struct mdp_device_profile *mdp_product_selected_profile(void) {
  k_mutex_lock(&product_lock, K_FOREVER);
  const struct mdp_device_profile *p = selected ? selected->profile : NULL;
  k_mutex_unlock(&product_lock);
  return p;
}
const struct mdp_product_manifest *mdp_product_selected_manifest(void) {
  k_mutex_lock(&product_lock, K_FOREVER);
  const struct mdp_product_manifest *m = selected;
  k_mutex_unlock(&product_lock);
  return m;
}
const struct mdp_sensor_requirement *
mdp_product_selected_requirements(size_t *count) {
  k_mutex_lock(&product_lock, K_FOREVER);
  if (count)
    *count = selected ? selected->requirement_count : 0;
  const struct mdp_sensor_requirement *r =
      selected ? selected->legacy_requirements : NULL;
  k_mutex_unlock(&product_lock);
  return r;
}
bool mdp_product_engineering_ready(void) {
  k_mutex_lock(&product_lock, K_FOREVER);
  refresh_ages();
  if (ready && selected) {
    struct mdp_product_resolution check;
    if (mdp_product_resolve(selected, &hardware, &check))
      quiesce();
  }
  bool r = ready;
  k_mutex_unlock(&product_lock);
  return r;
}
int mdp_product_set_session_active(bool active) {
  k_mutex_lock(&product_lock, K_FOREVER);
  if (active && !ready) {
    k_mutex_unlock(&product_lock);
    return -EACCES;
  }
  active_session = active;
  k_mutex_unlock(&product_lock);
  return 0;
}
void mdp_product_runtime_reset(void) {
  k_mutex_lock(&product_lock, K_FOREVER);
  quiesce();
  selected = NULL;
  pipeline = NULL;
  active_session = false;
  capability_count = 0;
  memset(&hardware, 0, sizeof(hardware));
#if defined(MDP_TEST_PRODUCTS)
  fixture_count = 0;
#endif
  k_mutex_unlock(&product_lock);
}
