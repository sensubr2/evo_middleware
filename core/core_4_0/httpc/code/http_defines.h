
#ifndef HTTP_DEFINES_H
#define HTTP_DEFINES_H


#ifdef TEST_BUILD_PC
#define INLINE  extern __inline
#define __func__ __FUNCTION__

#else
#define INLINE inline

#endif

#endif

