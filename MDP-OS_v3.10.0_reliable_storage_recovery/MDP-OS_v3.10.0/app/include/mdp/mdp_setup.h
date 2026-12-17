#ifndef MDP_SETUP_H_
#define MDP_SETUP_H_
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
struct mdp_setup_secrets { char ap_password[33]; char bearer[65]; };
typedef int (*mdp_setup_entropy_t)(uint8_t *out, size_t size);
int mdp_setup_register_entropy(mdp_setup_entropy_t entropy);
/* Local UI/service code only; never called by a network request. */
int mdp_setup_open(bool local_authorized, uint32_t duration_s);
void mdp_setup_close(void);
bool mdp_setup_active(void);
int mdp_setup_get_local_secrets(struct mdp_setup_secrets *out);
bool mdp_setup_authorize(const char *bearer);
/* Starts/stops the protected AP/portal to match the bounded local session. */
int mdp_setup_runtime_poll(void);
#endif
