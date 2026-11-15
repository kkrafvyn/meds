#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "mdp/mdp_calibration.h"
static const struct mdp_calibration_backend *backend;
static uint32_t crc_update(uint32_t crc, const uint8_t *p, size_t n)
{ for (size_t i=0;i<n;i++){ crc^=p[i]; for(unsigned b=0;b<8;b++){uint32_t m=(uint32_t)-(int32_t)(crc&1U); crc=(crc>>1)^(0xEDB88320U&m);} } return crc; }
uint32_t mdp_calibration_crc32(const struct mdp_calibration_record *r)
{
    uint32_t c=0xFFFFFFFFU; if(!r) return 0U;
    c=crc_update(c,(const uint8_t *)&r->schema_version,sizeof(r->schema_version));
    c=crc_update(c,(const uint8_t *)r->instance_id,sizeof(r->instance_id));
    c=crc_update(c,(const uint8_t *)&r->revision,sizeof(r->revision));
    c=crc_update(c,(const uint8_t *)&r->scale_numerator,sizeof(r->scale_numerator));
    c=crc_update(c,(const uint8_t *)&r->scale_denominator,sizeof(r->scale_denominator));
    c=crc_update(c,(const uint8_t *)&r->offset,sizeof(r->offset));
    c=crc_update(c,(const uint8_t *)&r->raw_min,sizeof(r->raw_min));
    c=crc_update(c,(const uint8_t *)&r->raw_max,sizeof(r->raw_max)); return ~c;
}
static int valid(const struct mdp_calibration_record *r)
{
    if(!r || r->schema_version!=MDP_CALIBRATION_SCHEMA_VERSION ||
       memchr(r->instance_id,'\0',sizeof(r->instance_id))==NULL || r->instance_id[0]=='\0' ||
       r->revision==0U || r->scale_denominator==0U || r->raw_min>=r->raw_max ||
       r->crc32!=mdp_calibration_crc32(r)) return -EBADMSG;
    return 0;
}
int mdp_calibration_register_backend(const struct mdp_calibration_backend *b)
{ if(!b||!b->ops||!b->ops->load||!b->ops->store_atomic) return -EINVAL; if(backend) return -EALREADY; backend=b; return 0; }
int mdp_calibration_load(const char *id, struct mdp_calibration_record *r)
{ int rc; if(!id||!r||id[0]=='\0') return -EINVAL; if(!backend) return -ENODEV; memset(r,0,sizeof(*r)); rc=backend->ops->load(backend->context,id,r); if(rc) return rc; rc=valid(r); if(rc) memset(r,0,sizeof(*r)); else if(strcmp(id,r->instance_id)!=0){memset(r,0,sizeof(*r)); return -EKEYREJECTED;} return rc; }
int mdp_calibration_commit(const struct mdp_calibration_record *r)
{ struct mdp_calibration_record copy; if(!backend) return -ENODEV; if(!r) return -EINVAL; copy=*r; copy.crc32=mdp_calibration_crc32(&copy); if(valid(&copy)) return -EINVAL; return backend->ops->store_atomic(backend->context,&copy); }
