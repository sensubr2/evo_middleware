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

#ifndef __WIN_PANOS_H__
#define __WIN_PANOS_H__

#include <stdlib.h>
#include <stdarg.h>
#include <sys/time.h>
#include "diag_log.h"

struct tm {
	int tm_sec;
	int tm_min;
	int tm_hour;
	int tm_mday;
	int tm_mon;
	int tm_year;
	int tm_wday;
	int tm_yday;
	int tm_isdst;
};

/* - PANOS_LOG_ implementation */
/* -- segment handle */
typedef DIAG_LOG_uiSegmentId_t PANOS_LOG_segHandle_t;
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

#define strncasecmp(x, y, z) _stricmp(x,y)
size_t strnlen(const char *s, size_t maxlen);

int stricmp(const char *, const char *);
#define strcasecmp stricmp

#define va_copy(dst, src) (dst)=(src)
void unsetenv(const char * var);

struct tm *gmtime_r(const time_t *timep, struct tm *result);

#endif /* #define __WIN_PANOS_H__ */
