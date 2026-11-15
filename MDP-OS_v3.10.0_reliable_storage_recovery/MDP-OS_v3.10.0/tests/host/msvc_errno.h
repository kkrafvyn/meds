#ifndef MDP_HOST_MSVC_ERRNO_H_
#define MDP_HOST_MSVC_ERRNO_H_

#include <errno.h>

#ifndef EHOSTDOWN
#define EHOSTDOWN 64
#endif
#ifndef EKEYREJECTED
#define EKEYREJECTED 129
#endif
#ifndef EBADMSG
#define EBADMSG 104
#endif
#ifndef ENOTSUP
#define ENOTSUP 129
#endif
#ifndef EALREADY
#define EALREADY 103
#endif
#ifndef ENOMSG
#define ENOMSG 42
#endif

#endif /* MDP_HOST_MSVC_ERRNO_H_ */
