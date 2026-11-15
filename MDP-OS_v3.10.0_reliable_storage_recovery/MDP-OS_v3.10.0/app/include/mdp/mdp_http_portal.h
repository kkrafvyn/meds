#ifndef MDP_HTTP_PORTAL_H_
#define MDP_HTTP_PORTAL_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Captive portal + JSON APIs on SoftAP (and STA when up). */
int mdp_http_portal_start(void);
int mdp_http_portal_stop(void);
bool mdp_http_portal_is_running(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_HTTP_PORTAL_H_ */
