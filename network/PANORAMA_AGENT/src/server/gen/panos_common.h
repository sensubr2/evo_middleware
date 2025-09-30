/*
	Copyright (c) NDS Limited 2011

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/* PANOS Common Profiling
   Both this File and matching 'c' file are profiled using the following macros:
   - PAN_CC_OS_SEM_STDLIB - semaphore implementation over c-stdlib
   - PAN_CC_OS_TIME_SYSTEMTIME - using systemtime component, e.g. SYSTEMTIME_GetTime
   - PAN_CC_OS_TIME_GETTIME_POSIX - using POSIX <time.h>, e.g. clock_gettime
   - PAN_CC_OS_MEM_MEMMAN - use MEMMAN for memory management
   - PAN_CC_OS_MEM_STDLIB - use <stdlib.h> for memory management, e.g. 'malloc'
   - PAN_CC_OS_LOG_DIAG - using DIAG for logging
*/

#ifndef __PANOS_COMMON_H__
#define __PANOS_COMMON_H__

#ifdef PAN_CC_OS_LOG_DIAG
#include "diag_log.h"
#endif

#include <semaphore.h>

#ifdef PAN_CC_OS_SEM_STDLIB
#include "memman_api.h"
SYSTEM_STATUS PANOS_GetPrivatePool(MEMMAN_API_MemoryPoolHandle** Pool);
#endif

#ifdef PAN_CC_OS_LOG_DIAG
/* - PANOS_LOG_ implementation */
/* -- segment handle */
typedef DIAG_LOG_uiSegmentId_t PANOS_LOG_segHandle_t;
extern PANOS_LOG_segHandle_t seg_pan;
/* -- segmented log */
#define __PANOS_SEG_FATAL(seg3, args3...) DIAG_LOG_FATAL((seg3), (args3))
#define __PANOS_SEG_ERROR(seg3, args3...) DIAG_LOG_ERROR((seg3), (args3))
#define __PANOS_SEG_WARN(seg3, args3...) DIAG_LOG_WARN((seg3), (args3))
#define __PANOS_SEG_INFO(seg3, args3...) DIAG_LOG_INFO((seg3), (args3))
#define __PANOS_SEG_FN_ENTRY(seg3) DIAG_LOG_FN_ENTRY((seg3))
#define __PANOS_SEG_FN_EXIT(seg3, status3) DIAG_LOG_FN_EXIT((seg3), (status3))
#define __PANOS_SEG_API_ENTRY(seg3) DIAG_LOG_API_ENTRY((seg3))
#define __PANOS_SEG_API_EXIT(seg3, status3) DIAG_LOG_API_EXIT((seg3), (status3))
#define __PANOS_SEG_CB_ENTRY(seg3) DIAG_LOG_CB_ENTRY((seg3))
#define __PANOS_SEG_CB_EXIT(seg3, status3) DIAG_LOG_CB_EXIT((seg3), (status3))
#define __PANOS_SEG_PARAMS(seg3, args3...) DIAG_LOG_PARAMS((seg3), (args3))
#define __PANOS_SEG_RETURN(seg3, args3...) DIAG_LOG_RETURN((seg3), (args3))
/* -- other log functions implementation */
#define __PANOS_LOG_ASSERT(exp) DIAG_LOG_ASSERT(seg_pan, (exp))
#define __PANOS_DECLARE_FUNCTION(fname) DIAG_DECLARE_FUNCTION((fname))
#define __PANOS_SEG_Register(segmentName, seg) DIAG_LOG_RegisterTraceSegment((const char*) (segmentName), (uint32_t)(strlen((char *)(segmentName))), NULL, (seg))
#define __PANOS_SEG_Unregister(seg) (void)DIAG_LOG_UnregisterTraceSegment((seg))
#define __PANOS_LOG_Init() DIAG_LOG_Init()
#define __PANOS_LOG_Term() DIAG_LOG_Term()

#endif /* PAN_CC_OS_LOG_DIAG */

/* Semaphore storage class needs to be defined due to current modeling in panos.h.
   TBD modify it to opaque type that doesn't need to be reflected by the header. 
   e.g. typedef void* PANOS_SEM_t
 */

struct PANOS_SEM_t_tag {
	sem_t *pSem;
	char sem_name[20];
};

#endif /* __PANOS_COMMON_H__ */
