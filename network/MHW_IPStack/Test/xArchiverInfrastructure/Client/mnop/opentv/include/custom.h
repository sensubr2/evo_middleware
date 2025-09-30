#ifndef __CUSTOM_H__
#define __CUSTOM_H__

#ifndef __mips__
    #define __mips__
    #if !defined(__inline)
        #define inline __inline
    #endif
    #if !defined(__BIG_ENDIAN__)
        #define __BIG_ENDIAN__ 
    #endif
    #if !defined(__LONG_INT__)
        #define __LONG_INT__
    #endif
    #if !defined(__LONG_ALIGN__)
        #define __LONG_ALIGN__
    #endif
    #if !defined(__FLAT__)
        #define __FLAT__
    #endif
#endif /* __mips__ */

#include <stddef.h>

typedef unsigned long	opentv_pid_t;
typedef unsigned long	semaphore_id_t;
typedef unsigned long	kernel_state;
 

#endif /* __CUSTOM_H__ */

