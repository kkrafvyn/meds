#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#if defined(CONFIG_CSPRNG_ENABLED)
#include <zephyr/random/random.h>
#endif
#include "mdp/mdp_setup.h"
K_MUTEX_DEFINE(setup_lock);
static struct mdp_setup_secrets secrets;
static int64_t expires_ms;
static mdp_setup_entropy_t random_provider;
static void wipe(void *data, size_t n) {
  volatile uint8_t *p = data;
  while (n--)
    *p++ = 0;
}
int mdp_setup_register_entropy(mdp_setup_entropy_t provider) {
  if (!provider)
    return -EINVAL;
  k_mutex_lock(&setup_lock, K_FOREVER);
  if (expires_ms) {
    k_mutex_unlock(&setup_lock);
    return -EBUSY;
  }
  random_provider = provider;
  k_mutex_unlock(&setup_lock);
  return 0;
}
static int entropy(uint8_t *out, size_t size) {
  if (random_provider)
    return random_provider(out, size);
#if defined(CONFIG_CSPRNG_ENABLED)
  return sys_csrand_get(out, size);
#else
  (void)out;
  (void)size;
  return -ENOTSUP;
#endif
}
int mdp_setup_open(bool authorized, uint32_t seconds) {
  if (!authorized)
    return -EACCES;
  if (seconds < 30U || seconds > 600U)
    return -EINVAL;
  uint8_t bytes[48];
  static const char hex[] = "0123456789abcdef";
  k_mutex_lock(&setup_lock, K_FOREVER);
  if (expires_ms > k_uptime_get()) {
    k_mutex_unlock(&setup_lock);
    return -EBUSY;
  }
  int rc = entropy(bytes, sizeof(bytes));
  if (rc) {
    wipe(bytes, sizeof(bytes));
    k_mutex_unlock(&setup_lock);
    return rc;
  }
  for (size_t i = 0; i < 16; i++) {
    secrets.ap_password[2 * i] = hex[bytes[i] >> 4];
    secrets.ap_password[2 * i + 1] = hex[bytes[i] & 15];
  }
  secrets.ap_password[32] = '\0';
  for (size_t i = 0; i < 32; i++) {
    secrets.bearer[2 * i] = hex[bytes[i + 16] >> 4];
    secrets.bearer[2 * i + 1] = hex[bytes[i + 16] & 15];
  }
  secrets.bearer[64] = '\0';
  expires_ms = k_uptime_get() + (int64_t)seconds * 1000;
  wipe(bytes, sizeof(bytes));
  k_mutex_unlock(&setup_lock);
  return 0;
}
void mdp_setup_close(void) {
  k_mutex_lock(&setup_lock, K_FOREVER);
  expires_ms = 0;
  wipe(&secrets, sizeof(secrets));
  k_mutex_unlock(&setup_lock);
}
bool mdp_setup_active(void) {
  k_mutex_lock(&setup_lock, K_FOREVER);
  bool active = expires_ms > k_uptime_get();
  if (!active) {
    expires_ms = 0;
    wipe(&secrets, sizeof(secrets));
  }
  k_mutex_unlock(&setup_lock);
  return active;
}
int mdp_setup_get_local_secrets(struct mdp_setup_secrets *out) {
  if (!out)
    return -EINVAL;
  k_mutex_lock(&setup_lock, K_FOREVER);
  if (expires_ms <= k_uptime_get()) {
    expires_ms = 0;
    wipe(&secrets, sizeof(secrets));
    memset(out, 0, sizeof(*out));
    k_mutex_unlock(&setup_lock);
    return -EACCES;
  }
  *out = secrets;
  k_mutex_unlock(&setup_lock);
  return 0;
}
bool mdp_setup_authorize(const char *token) {
  if (!token || strlen(token) != 64 || !mdp_setup_active())
    return false;
  k_mutex_lock(&setup_lock, K_FOREVER);
  unsigned diff = 0;
  for (size_t i = 0; i < 64; i++)
    diff |= (unsigned)(unsigned char)(token[i] ^ secrets.bearer[i]);
  bool valid = diff == 0 && expires_ms > k_uptime_get();
  k_mutex_unlock(&setup_lock);
  return valid;
}
