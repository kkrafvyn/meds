#include "mdp/mdp_http_portal.h"
#include "mdp/mdp_setup.h"
#include "mdp/mdp_wifi_ap.h"
#include <errno.h>
int mdp_setup_runtime_poll(void) {
  static bool running;
  if (!mdp_setup_active()) {
    if (running) {
      (void)mdp_http_portal_stop();
      (void)mdp_wifi_ap_stop();
      running = false;
    }
    return 0;
  }
  if (running)
    return 0;
  int rc = mdp_wifi_ap_start();
  if (rc)
    return rc;
  rc = mdp_http_portal_start();
  if (rc) {
    (void)mdp_wifi_ap_stop();
    return rc;
  }
  running = true;
  return 0;
}
