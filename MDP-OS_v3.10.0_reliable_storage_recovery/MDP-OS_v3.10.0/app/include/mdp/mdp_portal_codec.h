#ifndef MDP_PORTAL_CODEC_H_
#define MDP_PORTAL_CODEC_H_
#include <stddef.h>
#include <stdbool.h>
struct mdp_portal_request { char method[8]; char path[96]; char bearer[65]; const char *body; size_t body_length; };
struct mdp_portal_wifi_form { char ssid[33]; char password[65]; bool open_network; };
/* Returns -EAGAIN until headers arrive. Rejects unsupported framing. */
int mdp_portal_frame_size(const char *data, size_t used, size_t capacity, size_t *expected);
int mdp_portal_request_decode(const char *data, size_t used, struct mdp_portal_request *request);
int mdp_portal_wifi_decode(const char *json, size_t length, struct mdp_portal_wifi_form *form);
int mdp_portal_product_decode(const char *json, size_t length, char id[32]);
struct mdp_json_writer { char *data; size_t capacity; size_t used; int error; };
void mdp_json_put(struct mdp_json_writer *w, const char *text);
void mdp_json_string(struct mdp_json_writer *w, const char *text);
#endif
