/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name   : prfagent.h
  Author        : Amatzia Tov
  Date          : 8/12/2005
  Version       : 5.0
 *****************************************************************************/

#ifndef __PRFAGENT_H_
#define __PRFAGENT_H_

/*****************************************************************************\
 
  Define here one of the following according to relevant platform:
  
  PRFA_GENESIS / PRFA_SKY / PRFA_IENGINE / PRFA_WINDOWS
  
  PRFA_XTV / PRFA_LINUX / PRFA_KERNEL_DRIVER / PRFA_DIRECT 
 
 \*****************************************************************************/
 
#define PRFA_LINUX
//CQ695297
//@author:Vasanthi
//Description: Enable PRINTF to get the logs using printf

//Enable Xdebug to get the logs using Xdebug
//#define Xdebug

//Enable CoreDebug to get the logs using Coredebug
//#define Coredebug

//NOTE: for 1: Thread priority,serial and buffer  enable PRINTF define
//	    for 2: Coredebug,Xdebug,SOCKET and USB do not enable PRINTF define
#define PRINTF


//CQ984909
//@author:Vasanthi
//@description: Define the mode of writing logs in serail mode
/*---------------------------------------------------------------------------*\
Define the mode of writing using serial logs based on the log frequency
\*---------------------------------------------------------------------------*/

//#define SERIAL
//Set the value as zero if you need to get logs for all the functions in continuos mode
//else set it to any other value based on the user need
//#define LOGFREQUENCY 0

/*---------------------------------------------------------------------------*/
//CQ984904
//@author:Vasanthi
//@description: Define the USB mode for writing logs
/*---------------------------------------------------------------------------*\
Define the USB mode of writing logs
\*---------------------------------------------------------------------------*/

//#define USB
//#define LOGFREQUENCY 2

/*---------------------------------------------------------------------------*/
//CQ 984954
//@author:Vasanthi
//@description: Using Thread_priority for storing the logs in memory of the below
//mentioned trace length
/*---------------------------------------------------------------------------*\
Define the mode of writing logs using Thread Priority
\*---------------------------------------------------------------------------*/
#define THREAD_PRIORITY
#define PRFA_TRACE_LENGTH              500000
/*---------------------------------------------------------------------------*\


/*---------------------------------------------------------------------------*/
//CQ 984954
//@author:Vasanthi
//@description: Define the buffer length for loading logs to buffer.
//mentioned trace length
/*---------------------------------------------------------------------------*\
Define the mode of writing logs using Buffer
\*---------------------------------------------------------------------------*/
//#define BUFFER
//#define PRFA_TRACE_LENGTH              10000


/*---------------------------------------------------------------------------*/
//CQ 984890
//@author:Vasanthi
//@description: Define the Socket mode for writing logs
//Define the mode of writing logs using Socket


//#define SOCKET
//#define INETAddress "10.201.124.81"
//#define PORT 54321
//#define LOGFREQUENCY 0

/*****************************************************************************\
  Define here:
  ------------
  
  PRFA_PROFILER                    For code profiling.
  
  or
  --

  PRFA_DEBUGGER                    For PRFA debug database mode.

\******************************************************************************/

#define PRFA_PROFILER

/******************************************************************************\
 Layer definitions
\******************************************************************************/

#if defined (PRFA_GENESIS) || defined (PRFA_SKY) || defined (PRFA_IENGINE)

#define PRFA_OCODE

#else 

#define PRFA_NATIVE

#endif /* PRFA_GENESIS */

#if defined (PRFA_OCODE) && defined (PRFA_PROFILER)

#define PRFA_GLUE

#endif /* PRFA_OCODE */

/******************************************************************************\
 PROFILER_LOG macro definitions
\******************************************************************************/

#ifdef PRFA_TRACER

#define PROFILER_LOG            Send_log

#elif defined (PRFA_DEBUGGER)

#define PROFILER_LOG            Debugger_log

#endif    /* PRFA_TRACER */

/******************************************************************************\
 Glue definitions
\******************************************************************************/

#ifdef PRFA_GLUE

#ifndef PROFILER_LOG

#define PROFILER_LOG            O_ndsProfilerLog

#endif /* PROFILER_LOG */

#ifndef H_A_NAT_PRFA
#define H_A_NAT_PRFA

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

#define tab_prfa_number        15

#define OPENTV_F(r,f,a) f##_token,

enum {
OPENTV_F(RET_1, O_ndsGetTicks, ARG_LIST  )
OPENTV_F(RET_1, O_ndsGetTicksPerSec, ARG_LIST  )
OPENTV_F(RET_0, O_ndsProfilerInit, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerSet, ARG_LIST  ARG_POINTER ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerLog, ARG_LIST  ARG_DONT_CARE)
};

#undef OPENTV_F

#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, tab_prfa_number, f##_token)

OPENTV_F(RET_1, O_ndsGetTicks, ARG_LIST  )
OPENTV_F(RET_1, O_ndsGetTicksPerSec, ARG_LIST  )
OPENTV_F(RET_0, O_ndsProfilerInit, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerSet, ARG_LIST  ARG_POINTER ARG_DONT_CARE)
OPENTV_F(RET_0, O_ndsProfilerLog, ARG_LIST  ARG_DONT_CARE)

#undef OPENTV_F

#endif /* PROTOMAK */

#ifndef H_O_NAT_PRFA
#define H_O_NAT_PRFA

extern int O_ndsGetTicks(void);

extern int O_ndsGetTicksPerSec(void);

extern void O_ndsProfilerInit(int overhead, int base, int priority);

extern void O_ndsProfilerSet(unsigned int buf, int buf_length);

extern void O_ndsProfilerLog(int func_id);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* H_O_NAT_PRFA */

#endif /* H_A_NAT_PRFA */

/******************************************************************************\
 End of glue definitions
\******************************************************************************/

#else

#ifndef PROFILER_LOG

#define PROFILER_LOG            Profiler_log

#endif /* PROFILER_LOG */

#endif /* PRFA_GLUE */

/******************************************************************************\
  Public interface
\******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

void PRFA_Init(void);

void PRFA_Start(void);

void PRFA_Stop(void);

void Profiler_log(int func_id);

void Debugger_log(int func_id);

void Send_log(int func_id);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __PRFAGENT_H_ */
