/* custom.h */
#ifndef __CUSTOM_H__
#define __CUSTOM_H__

#ifndef __st20__
#define __st20__
#define __LITTLE_ENDIAN__
#define __LONG_INT__
#define __LONG_ALIGN__
#define __FLAT__
/* \XRPC_OFF */
#define inline __inline
/* \XRPC_ON */
#endif /* __st20__ */

#define OTV_RETURN_OK                 0
#define OTV_RETURN_ERROR             -1

typedef unsigned long kernel_state;
typedef void          *opentv_pid_t;
typedef void          *semaphore_id_t;

typedef struct
{
   void *start_address;
   void *end_address;
} protSegment_s;

extern protSegment_s ProtSegments[];

/* \XRPC_OFF */
#define memprot(address) \
  {                                                             \
    register void *start_seg0 = ProtSegments[0].start_address;  \
    register void *end_seg0   = ProtSegments[0].end_address;    \
                                                                \
    if (!((address >= start_seg0) && (address < end_seg0)))     \
        ((memprot)((voidF)(address)));                          \
  } 
/* \XRPC_ON */

/* PACE_DRIVERS is not defined for OpenTV */
#ifndef PACE_DRIVERS 
/* The following translations force OpenTV to call the library functions
   directly rather than via the Kernel API */
#pragma ST_translate(semaphore_wait,   "semaphore_wait%os")
#pragma ST_translate(semaphore_signal, "semaphore_signal%os")
#pragma ST_translate(o_memmove, "memmove")
#pragma ST_translate(o_memcmp,  "memcmp")
#pragma ST_translate(o_memchr,  "memchr")

extern kernel_state critical_start(void);
extern void critical_stop(kernel_state state);
#endif 

#endif /* __CUSTOM_H__ */

