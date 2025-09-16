/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name   : stbp.h
  Author		: Amatzia Tov
  Date			: 26/01/2005
  Version	    : 3.0
 ==============================================================================
  
  Implementation Details:

  This module adds profiling capabilities to interactive applications and EPGs.

\******************************************************************************/

#ifndef __STBP_H_
#define __STBP_H_

#include "tex.h"


/******************************************************************************\
 Preprocess ID
\******************************************************************************/

#define STBP_PREPROCESS_ID	1236

/******************************************************************************\
 Structs
\******************************************************************************/

typedef struct NDS_PROFILER_ENTRY_ {
	int func_id;
	unsigned long timestamp;
	unsigned long thread_id;
} NDS_PROFILER_ENTRY;

/******************************************************************************\
 Native definitions
\******************************************************************************/

#ifdef STBP_TRACER

#define PROFILER_LOG			Send_log

#elif defined (STBP_DEBUGGER)

#define PROFILER_LOG			Debugger_log

#endif	/* STBP_TRACER */	

#if defined (TEX_GLUE)

#define STBP_GET_TICKS			O_ndsGetTicks()

#define STBP_GET_TICKS_PER_SEC	O_ndsGetTicksPerSec()

#define STBP_PROFILER_SET		O_ndsProfilerSet

#ifndef PROFILER_LOG

#define PROFILER_LOG			O_ndsProfilerLog

#endif /* PROFILER_LOG */

#define	STBP_GET_THREAD_ID		1

#ifndef H_A_NAT_STBP
#define H_A_NAT_STBP

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif

#ifndef PROTOMAK
#define zero

#define tab_stbp_number        15

#define OPENTV_F(r,f,a) f##_token,

enum {
OPENTV_F(RET_1, O_ndsGetTicks, ARG_LIST  )
OPENTV_F(RET_1, O_ndsGetTicksPerSec, ARG_LIST  )
OPENTV_F(RET_1, O_ndsProfilerSet, ARG_LIST  ARG_POINTER ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerLog, ARG_LIST  ARG_DONT_CARE)
};

#undef OPENTV_F

#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, tab_stbp_number, f##_token)

OPENTV_F(RET_1, O_ndsGetTicks, ARG_LIST  )
OPENTV_F(RET_1, O_ndsGetTicksPerSec, ARG_LIST  )
OPENTV_F(RET_1, O_ndsProfilerSet, ARG_LIST  ARG_POINTER ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerLog, ARG_LIST  ARG_DONT_CARE)

#undef OPENTV_F

#endif /* PROTOMAK */

#ifndef H_O_NAT_STBP
#define H_O_NAT_STBP

extern int O_ndsGetTicks ( void );

extern int O_ndsGetTicksPerSec ( void );

extern int O_ndsProfilerSet ( NDS_PROFILER_ENTRY *buf, int buf_length );

extern void O_ndsProfilerLog ( int func_id );

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_A_NAT_STBP */

#endif /* H_O_NAT_STBP */

#elif defined (TEX_PSC)

#define STBP_GET_TICKS			X_NDS_OS_Get_Time_In_Ticks()

#define STBP_GET_TICKS_PER_SEC	X_NDS_OS_Time_Tick_Per_Sec()

#define STBP_PROFILER_SET		profiler_set

#ifndef PROFILER_LOG

#define PROFILER_LOG			Profiler_log

#endif /* PROFILER_LOG */

#define	STBP_GET_THREAD_ID		DBPORT_CurrentTaskID()

#elif defined (TEX_LINUX)

#define STBP_GET_TICKS			X_NDS_OS_Get_Time_In_Ticks()

#define STBP_GET_TICKS_PER_SEC	X_NDS_OS_Time_Tick_Per_Sec()

#define STBP_PROFILER_SET		profiler_set

#ifndef PROFILER_LOG

#define PROFILER_LOG			Profiler_log

#endif /* PROFILER_LOG */

#define	STBP_GET_THREAD_ID		getpid()

#elif defined (TEX_KERNEL_DRIVER)

#define STBP_GET_TICKS			ms_profiler_port_get_ticks()

#define STBP_GET_TICKS_PER_SEC	ms_profiler_get_ticks_per_second()

#define STBP_PROFILER_SET		profiler_set

#ifndef PROFILER_LOG

#define PROFILER_LOG			Profiler_log

#endif /* PROFILER_LOG */

#define	STBP_GET_THREAD_ID		getpid()

#else

#define STBP_GET_TICKS			0

#define STBP_GET_TICKS_PER_SEC	0

#define STBP_PROFILER_SET		profiler_set

#ifndef PROFILER_LOG

#define PROFILER_LOG			Profiler_log

#endif /* PROFILER_LOG */

#define	STBP_GET_THREAD_ID		1

#endif

#ifdef TEX_NATIVE

#define STBP_INIT_CRITICAL_SECTION

#define STBP_ENTER_CRITICAL_SECTION		NDS_OS_Enter_Critical

#define STBP_EXIT_CRITICAL_SECTION		NDS_OS_Exit_Critical

#else

#define STBP_INIT_CRITICAL_SECTION

#define STBP_ENTER_CRITICAL_SECTION

#define STBP_EXIT_CRITICAL_SECTION

#endif

/******************************************************************************\
  Public interface
\******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef TEX_DIRECT
void XPSC_Printf(const char *msg_str, ...);
#endif

#ifdef TEX_KERNEL_DRIVER
unsigned long ms_profiler_port_get_ticks(void);

#endif

void STBP_Init(void);

void STBP_Set_trace_length(int trace_length);

void STBP_Start(void);

void STBP_Stop(void);

void STBP_Set_stack_baseline(void);

int STBP_Get_stack_size(void);

void Profiler_log(int func_id);

void Debugger_log(int func_id);

void Send_log(int func_id);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __STBP_H_ */
