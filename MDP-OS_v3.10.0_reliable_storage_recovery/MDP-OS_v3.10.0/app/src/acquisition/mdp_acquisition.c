#include <errno.h>
#include <limits.h>
#include <string.h>
#include "mdp/mdp_acquisition.h"
static int32_t clamp_i64(int64_t v){ if(v>INT32_MAX)return INT32_MAX; if(v<INT32_MIN)return INT32_MIN; return (int32_t)v; }
int mdp_acquisition_init(struct mdp_acquisition_context *c,const struct mdp_calibration_record *r,enum mdp_unit u,int32_t lo,int32_t hi)
{ if(!c||u==MDP_UNIT_UNKNOWN||lo>=hi)return -EINVAL; memset(c,0,sizeof(*c)); c->output_unit=u;c->physical_min=lo;c->physical_max=hi; if(r){ if(r->schema_version!=MDP_CALIBRATION_SCHEMA_VERSION||r->crc32!=mdp_calibration_crc32(r)||r->scale_denominator==0U||r->raw_min>=r->raw_max)return -EBADMSG; c->calibration=*r;c->calibration_valid=true; } return 0; }
void mdp_acquisition_reset_sequence(struct mdp_acquisition_context *c){ if(c){c->last_sequence=0U;c->sequence_valid=false;} }
int mdp_acquisition_process(struct mdp_acquisition_context *c,const struct mdp_acquisition_input *in,struct mdp_acquisition_output *out)
{
    int64_t v; if(!c||!in||!out)return -EINVAL; memset(out,0,sizeof(*out)); out->sequence=in->sequence;out->timestamp_us=in->timestamp_us;out->unit=c->output_unit;out->quality=MDP_QUALITY_INVALID;
    if(in->timestamp_us==0U||in->sequence==0U)return -EINVAL;
    if(c->sequence_valid && in->sequence!=(c->last_sequence+1U)){out->flags|=MDP_ACQ_FLAG_GAP;}
    c->last_sequence=in->sequence;c->sequence_valid=true;
    if(in->lead_off){out->flags|=MDP_ACQ_FLAG_LEAD_OFF;out->quality=MDP_QUALITY_INVALID;return 0;}
    if(in->saturated){out->flags|=MDP_ACQ_FLAG_SATURATED;out->quality=MDP_QUALITY_INVALID;return 0;}
    if(!c->calibration_valid){out->flags|=MDP_ACQ_FLAG_UNCALIBRATED;out->quality=MDP_QUALITY_INVALID;return 0;}
    if(in->raw<c->calibration.raw_min||in->raw>c->calibration.raw_max){out->flags|=MDP_ACQ_FLAG_OUT_OF_RANGE;return 0;}
    v=((int64_t)in->raw*c->calibration.scale_numerator)/(int64_t)c->calibration.scale_denominator;
    v+=c->calibration.offset;out->physical=clamp_i64(v);
    if(v<c->physical_min||v>c->physical_max){out->flags|=MDP_ACQ_FLAG_OUT_OF_RANGE;out->quality=MDP_QUALITY_POOR;return 0;}
    out->quality=(out->flags&MDP_ACQ_FLAG_GAP)?MDP_QUALITY_POOR:MDP_QUALITY_VALID;return 0;
}
