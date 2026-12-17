#include <stdio.h>
#include "mdp/mdp_sensor_fusion.h"
int main(void) {
    struct mdp_measurement m[2] = {
      {.parameter=MDP_PARAM_BODY_TEMPERATURE,.quality=MDP_QUALITY_VALID,.value=37,.unit="Cel",.source="one",.timestamp_uptime_ms=1000,.sequence=1},
      {.parameter=MDP_PARAM_BODY_TEMPERATURE,.quality=MDP_QUALITY_VALID,.value=98.6f,.unit="[degF]",.source="two",.timestamp_uptime_ms=1000,.sequence=1}};
    struct mdp_fusion_input in={.measurements=m,.count=2}; struct mdp_fusion_result out;
    int rc=mdp_sensor_fusion_run(&in,&out);
    printf("mixed_units: rc=%d value=%.2f unit=%s valid=%d (expected reject or convert)\n",rc,out.fused.value,out.fused.unit,out.valid);
    m[0].quality=MDP_QUALITY_SIMULATED;in.count=1;
    rc=mdp_sensor_fusion_run(&in,&out);
    printf("synthetic_input: rc=%d output_quality=%d acceptable_quality=%d valid=%d (synthetic provenance lost)\n",rc,out.fused.quality,MDP_QUALITY_ACCEPTABLE,out.valid);
    return 0;
}
