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

/*===========================================================================*\
	PANORAMA CMCF OS api.
\*===========================================================================*/

#ifndef DIAG_LOG_H
#define DIAG_LOG_H

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <stdint.h>
#include <string.h>
#include "MhwDbug.h"

#define DIAG_LOG_STATUS_SUCCESS (0)
typedef uint32_t DIAG_LOG_uiSegmentId_t;
#define DIAG_LOG_INVALID_SEGMENTID (0x00BEDEADUL)

#define DIAG_CMN_TRACE_ERROR 0
#define DIAG_CMN_TRACE_EVENT 0
#define DIAG_CMN_TRACE_FATAL 0
#define DIAG_CMN_TRACE_FN_ENTRY 0
#define DIAG_CMN_TRACE_FN_EXIT 0
#define DIAG_CMN_TRACE_INFO 0
#define DIAG_CMN_TRACE_PARAMS 0
#define DIAG_CMN_TRACE_RETURN 0
#define DIAG_CMN_TRACE_WARN 0

#define DIAG_LOG_FN_ENTRY(p)	(void)0
#define DIAG_LOG_FN_EXIT(p, st) (void)0
#define DIAG_LOG_PARAMS(p, msg)	(void)0
#define DIAG_LOG_Init()	0
#define DIAG_LOG_Term() 0
#define DIAG_LOG_SetTraceSettings(a1, a2) 0
#define DIAG_LOG_UnregisterTraceSegment(p) 0

#ifdef DIAG_DEBUG

extern char* diag_timestamp_str(void);
extern int diag_timestamp_strl;
uint32_t DIAG_LOG_RegisterTraceSegment(const char *name, uint32_t nameLen, void *ptr, DIAG_LOG_uiSegmentId_t *id);

#define PRINTF mhap_printf

#define DIAG_INTERNAL(seg, keyword, msg) if(seg){ PRINTF ("[PAN ^%.*s][%s][%s:%d:%s] ", diag_timestamp_strl, diag_timestamp_str(), keyword, __FILE__, __LINE__, __FUNCTION__); PRINTF msg ; PRINTF  ("\n");}(void)0
//#define DIAG_INTERNAL(seg, keyword, msg) if(seg){printf("[PAN][%s][%s:%d:%s] ", keyword, __FILE__, __LINE__, __func); printf msg ; printf("\n");}(void)0
//#define DIAG_INTERNAL(seg, keyword, msg) if(seg){DBUG_PRINT(keyword, msg);}(void)0

//#define DIAG_DECLARE_FUNCTION(f)	DBUG_ENTER(f)
#define DIAG_DECLARE_FUNCTION(f)	(void)0//const char * __func = f
#define DIAG_LOG_INFO(p, msg)		DIAG_INTERNAL(1, "PAN_INFO", msg) 
#define DIAG_LOG_WARN(p, msg)		DIAG_INTERNAL(1, "PAN_WARN", msg) 
#define DIAG_LOG_ERROR(p, msg)		DIAG_INTERNAL(1, "PAN_ERR", msg) 
#define DIAG_LOG_FATAL(p, msg)		DIAG_INTERNAL(1, "PAN_FATAL", msg) 
#define DIAG_LOG_RETURN(p, msg)		DIAG_INTERNAL(1, "PAN_RETURN", msg) 
#define DIAG_LOG_ASSERT(p, expression)  if(!(expression)){ DIAG_LOG_FATAL(p, ("expression: " #expression " evaluated to false"));}(void)0

#else /* ifdef DIAG_DEBUG ... */

#define DIAG_LOG_RegisterTraceSegment(name, p2, p3, id) 0

#define DIAG_DECLARE_FUNCTION(f)	(void)0
#define DIAG_LOG_INFO(p, msg)		(void)0
#define DIAG_LOG_WARN(p, msg)		(void)0
#define DIAG_LOG_ERROR(p, msg)		(void)0
#define DIAG_LOG_FATAL(p, msg)		(void)0
#define DIAG_LOG_RETURN(p, msg)		(void)0
#define DIAG_LOG_ASSERT(p, expression)  (void)0

#endif /* ifdef DIAG_DEBUG ... else ... */
#endif /* ifndef DIAG_LOG_H */
