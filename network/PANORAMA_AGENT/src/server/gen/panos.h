/*
 Copyright (c) NDS Limited 2009

 P R O P R I E T A R Y  & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
*/

/*
 *     PANOS_MEM_ (dynamic mem related functionality)
 *     PANOS_LOG_ (debug related functionality)
 *     PANOS_THR_ (threads related functionality)
 *     PANOS_SEM_ (semaphores related functionality)
 *     PANOS_TIME_
 *     PANOS_RND_
 *     PANOS_STR_
 */

#ifndef PANOS_H
#define PANOS_H
#include <time.h>
#include <stdint.h>

#include "panos_common.h"
#include "system_common.h"

#ifdef PAN_CC_MW_win
#include "win_panos.h"
#endif
typedef struct PANOS_SEM_t_tag PANOS_SEM_t;
/*     PANOS_TIME_*/
time_t PANOS_TIME_GetTime(void);
void PANOS_TIME_GetMonotonic(struct timespec *pTimeObject);
void PANOS_TIME_GetRTC(struct timespec *pTimeObject);
/*     PANOS_SEM_ (semaphores related functionality) */
int PANOS_SEM_Create(PANOS_SEM_t *semObject, const char *sem_name, unsigned int count);
int PANOS_SEM_Destroy(PANOS_SEM_t *semObject);
int PANOS_SEM_Wait(PANOS_SEM_t *semObject);
int PANOS_SEM_TimedWait(PANOS_SEM_t *semObject, uint32_t ms);
int PANOS_SEM_Post(PANOS_SEM_t *semObject);
int PANOS_SEM_Getvalue(PANOS_SEM_t *semObject, int *pCount);
int PANOS_SEM_TryWait(PANOS_SEM_t *semObject);


/* The PANOS_MEM_ARG_* macros below are active upon PAN_CC_MEM_DBG and empty if undef,
the following macro expands to the given value or to empty based on this flag. As result
the set of macros can be defined once */
#ifdef PAN_CC_MEM_DBG
#define PANOS_MEM_ARG_TEST(...) __VA_ARGS__
#else
#define PANOS_MEM_ARG_TEST(...) 
#endif

/* When expanded, following macros serve as extra debug parameters */
#define PANOS_MEM_ARG_D PANOS_MEM_ARG_TEST(, const char* fileName, int line)
#define PANOS_MEM_ARG_P PANOS_MEM_ARG_TEST(, fileName, line)
#define PANOS_MEM_ARG_V PANOS_MEM_ARG_TEST(, __FILE__, __LINE__)

/* PANOS_STR_ */
#define PANOS_StrDup(s) _PANOS_StrDup((s) PANOS_MEM_ARG_V)
char* _PANOS_StrDup(const char* s PANOS_MEM_ARG_D);

/* Functions implemented by MW/proj */
void* _PANOS_Alloc_imp(uint32_t size PANOS_MEM_ARG_D);
void* _PANOS_Realloc_imp(void* ptr, uint32_t size PANOS_MEM_ARG_D);
void* _PANOS_CAlloc_imp(uint32_t nb, uint32_t size PANOS_MEM_ARG_D);
SYSTEM_STATUS _PANOS_Free_imp(void *ptr);
SYSTEM_STATUS _PANOS_MEM_Init(void);
void _PANOS_MEM_Term(void);


/* PANOS Memory private functions */
void* _PANOS_Alloc(uint32_t size PANOS_MEM_ARG_D);
void* _PANOS_Realloc(void* ptr, uint32_t size PANOS_MEM_ARG_D);
void* _PANOS_CAlloc(uint32_t nb, uint32_t size PANOS_MEM_ARG_D);

/* MACROS for general usage - most users should use these macros */
#define PANOS_Alloc(size) _PANOS_Alloc((size) PANOS_MEM_ARG_V)
#define PANOS_Realloc(ptr, size)  _PANOS_Realloc((ptr), (size) PANOS_MEM_ARG_V)
#define PANOS_CAlloc(nb, size) _PANOS_CAlloc((nb), (size) PANOS_MEM_ARG_V)

SYSTEM_STATUS PANOS_Free(void* ptr);
#define PANOS_ZFree(ptr)   PANOS_Free((ptr)); (ptr)=NULL
#define PANOS_VFree(ptr)   (void)PANOS_Free((ptr))
#define PANOS_VZFree(ptr)   (void)PANOS_ZFree((ptr))

/*        PANOS_MEM_ - External functions (for passing alloc/free functions as arguments) */

/*        PANOS_MEM_ - functions, using posix API */
void* PANOS_AllocFuncPosix(size_t size);
void* PANOS_ReallocFuncPosix(void* ptr, size_t size);
void PANOS_FreeFuncPosix(void* ptr);

/*     PANOS_LOG_ (debug/diag related functionality) */
/*        PANOS_LOG_ - External macros - Defenition / comments */

/*
PANOS_SEG_INFO (seg, format, args...)
PANOS_SEG_FN_ENTRY (seg)
PANOS_SEG_FN_EXIT (seg)
PANOS_SEG_API_ENTRY (seg)
PANOS_SEG_API_EXIT (seg)
PANOS_SEG_CB_ENTRY (seg)
PANOS_SEG_CB_EXIT (seg)
PANOS_SEG_PARAMS (seg, format, args...) // for printing in arguments
PANOS_SEG_RETURN (seg, format, args...) // for printing out arguments and return status

PANOS_LOG_xxxx (format, args...) --> PANOS_SEG_xxxx (seg_pan, format, args...)
PANOS_LOG_FATAL (format, args...)
PANOS_LOG_ERROR (format, args...)
PANOS_LOG_WARN (format, args...)

PANOS_LOG_ASSERT (exp)
PANOS_DECLARE_FUNCTION (const char* functionName)
SYSTEM_STATUS PANOS_SEG_Register (const char* segmentName, PANOS_LOG_segHandle_t *seg)
void PANOS_SEG_Unregister (PANOS_LOG_segHandle_t)

notes: all macros return void, not safe macro (don't print i++), args can be empty if needed.
*/
#define PANOS_LOG_FATAL(args...) _PANOS_SEG_FATAL(seg_pan, ##args)
#define PANOS_LOG_ERROR(args...) _PANOS_SEG_ERROR(seg_pan, ##args)
#define PANOS_LOG_WARN(args...) _PANOS_SEG_WARN(seg_pan, ##args)
#define PANOS_LOG_INFO(args...) PANOS_SEG_INFO(seg_pan, ##args)
#define PANOS_LOG_FN_ENTRY() PANOS_SEG_FN_ENTRY(seg_pan)
#define PANOS_LOG_FN_EXIT(status1) PANOS_SEG_FN_EXIT(seg_pan, (status1))
#define PANOS_LOG_API_ENTRY() PANOS_SEG_API_ENTRY(seg_pan)
#define PANOS_LOG_API_EXIT(status1) PANOS_SEG_API_EXIT(seg_pan, (status1))
#define PANOS_LOG_CB_ENTRY() PANOS_SEG_CB_ENTRY(seg_pan)
#define PANOS_LOG_CB_EXIT(status1) PANOS_SEG_CB_EXIT(seg_pan, (status1))
#define PANOS_LOG_PARAMS(args...) PANOS_SEG_PARAMS(seg_pan, ##args)
#define PANOS_LOG_RETURN(args...) PANOS_SEG_RETURN(seg_pan, ##args)

/*        PANOS_LOG_ - check debug flags. this section taken from diag_log.h */
#if ((defined(DIAG_RELEASE) || defined(__DIAG_RELEASE)) && ((defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))))
 #error --- Both DIAG_RELEASE_DBG and DIAG_RELEASE are defined
#endif
#if ((defined(DIAG_RELEASE) || defined(__DIAG_RELEASE)) && ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))))
 #error --- Both DIAG_DEBUG and DIAG_RELEASE are defined
#endif
#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG)) && ((defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))))
 #error --- Both DIAG_RELEASE_DBG and DIAG_DEBUG are defined
#endif

/*        PANOS_LOG_ - Filtering debug using debug flags. */

 #define _PANOS_SEG_FATAL(seg, args2...) __PANOS_SEG_FATAL((seg),##args2)
 #define _PANOS_SEG_ERROR(seg, args2...) __PANOS_SEG_ERROR((seg),##args2)
 #define _PANOS_SEG_WARN(seg, args2...) __PANOS_SEG_WARN((seg),##args2)
#define PANOS_SEG_INFO(seg, args2...) __PANOS_SEG_INFO((seg),##args2) 
 #define PANOS_SEG_FN_ENTRY(seg) __PANOS_SEG_FN_ENTRY((seg))
 #define PANOS_SEG_FN_EXIT(seg, status2) __PANOS_SEG_FN_EXIT((seg), (status2))
 #define PANOS_SEG_API_ENTRY(seg) __PANOS_SEG_API_ENTRY((seg))
 #define PANOS_SEG_API_EXIT(seg, status2) __PANOS_SEG_API_EXIT((seg), (status2))
 #define PANOS_SEG_CB_ENTRY(seg) __PANOS_SEG_CB_ENTRY((seg))
 #define PANOS_SEG_CB_EXIT(seg, status2) __PANOS_SEG_CB_EXIT((seg), (status2))
 #define PANOS_SEG_PARAMS(seg, args2...) __PANOS_SEG_PARAMS((seg),##args2) 
 #define PANOS_SEG_RETURN(seg, args2...) __PANOS_SEG_RETURN((seg),##args2)
 #define PANOS_DECLARE_FUNCTION(fnc) __PANOS_DECLARE_FUNCTION(fnc)
 #define PANOS_SEG_Register(segmentName,seg) __PANOS_SEG_Register((segmentName),(seg))
 #define PANOS_SEG_Unregister(seg) __PANOS_SEG_Unregister((seg))
 #define PANOS_LOG_ASSERT(exp) __PANOS_LOG_ASSERT(exp)
 #define PANOS_LOG_Init() __PANOS_LOG_Init()
 #define PANOS_LOG_Term() __PANOS_LOG_Term()

#endif /* PANOS_H */

