
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "mdp/mdp_offline.h"
#include "mdp/mdp_meddata_export.h"
#include "mdp/mdp_wifi.h"
#include "mdp/mdp_wifi_ap.h"
#include "mdp/mdp_device_wifi_config.h"
int mdp_wifi_status_get(struct mdp_wifi_status*s){memset(s,0,sizeof(*s));return 0;}
int mdp_wifi_ap_status_get(struct mdp_wifi_ap_status*s){memset(s,0,sizeof(*s));return 0;}
int mdp_device_wifi_config_get_public(struct mdp_device_wifi_public*s){memset(s,0,sizeof(*s));return 0;}
int main(void){
 struct mdp_meddata_observation obs={0};
 mdp_offline_init();mdp_meddata_outbox_reset();mdp_meddata_outbox_enqueue(&obs);
 printf("before=%u ",mdp_meddata_outbox_count());
 mdp_offline_set_ward_reachable(true);
 int rc=mdp_offline_try_drain_sync();
 printf("drained=%d after=%u with no transport/ACK backend configured\n",rc,mdp_meddata_outbox_count());
 struct mdp_live_snapshot snap={0};mdp_offline_live_publish(&snap);
 struct mdp_live_snapshot out;int x=0;for(int i=0;i<90000;i++)x=mdp_offline_live_get(&out);
 struct mdp_offline_status status;mdp_offline_status_get(&status);
 printf("stale_snapshot: rc=%d captured_s=%u now_s=%u reported_age=%u cached=%d\n",x,out.captured_uptime_s,out.uptime_s,status.live_age_s,status.live_cached);
 return 0;
}
