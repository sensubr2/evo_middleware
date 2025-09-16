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

/************************************************************************
* Memory protection is ALWAYS inlined
************************************************************************/
#ifndef INLINE_MEMPROT
    #define INLINE_MEMPROT
#endif /* INLINE_MEMPROT  */

#include <stddef.h>

typedef unsigned long	opentv_pid_t;
typedef unsigned long	semaphore_id_t;
typedef unsigned long	kernel_state;

extern kernel_state critical_start(void);
extern void critical_stop(kernel_state state);

#if defined(INLINE_MEMPROT)
/************************************************************************
* Stuff required for external memory protection
* START..
************************************************************************/
typedef struct
{
    void* start_address, *end_address;
}   protSegment_s;

extern protSegment_s ProtSegments[];

#define memprot( address ) \
    if (((address) >= ProtSegments[0].start_address) && \
        ((address) < ProtSegments[0].end_address   ))   \
    {                                                   \
        /* Memory belongs to segment */                 \
        ;                                               \
    }                                                   \
    else                                                \
    {                                                   \
        ((memprot)((voidF)( address )));                \
    }
/************************************************************************
* Stuff required for external memory protection
* FINISH..
************************************************************************/
#endif /* defined(INLINE_MEMPROT) */

#endif /* __CUSTOM_H__ */

