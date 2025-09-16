
#ifndef SOCKET_SELECTION_H
#define SOCKET_SELECTION_H

#include "SocketClass.h"

#ifdef TEST_BUILD_PC
#define INLINE  extern __inline
#define __func__ __FUNCTION__

#else
#define INLINE  inline

#endif

SOCKET_TYPE GetSocketType(ADDR_OBJECT *addr,BOOLEAN security_used);
INLINE SOCKET_TYPE GetLinuxSocketType(ADDR_OBJECT *addr);
INLINE SOCKET_TYPE GetTreckSocketType(ADDR_OBJECT *addr);
INLINE SOCKET_TYPE GetSecureSocketType(ADDR_OBJECT *addr);

#endif


