/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  File Name:           nskmdbg.h
=  Author:              Michael Burns
=  Creation Date:       1 Nov 2009
=
=  Description:         This file implements the routines for formatted output of debug 
=                       information with the option of a time stamp.           
=
============================================================================*/

#ifndef H_NSKMMDBG
#define H_NSKMMDBG

/******************************/
/* Debug information switches */
/******************************/

/* The following macro is the master switch for all debug output. Usually it will be defined by 
   the build environment. It must be defined to enable output of any debug information */
#if 0
#ifndef DEBUG_OUTPUT_ON
#define DEBUG_OUTPUT_ON
#endif
#endif

/* The following macro is the master switch for NSKM debug output. It must be defined to enable 
   output of any NSKM debug information */
#if 0
#ifndef NSKM_DEBUG_OUTPUT_ON
#define NSKM_DEBUG_OUTPUT_ON
#endif
#endif

/* Use the macros defined in the following section to selectively enable/disable NSKM debug 
   information */
#ifdef DEBUG_OUTPUT_ON
#ifdef NSKM_DEBUG_OUTPUT_ON

/* Use this macro to enable tracing of API usage */
#if 1
#define NSKM_DEBUG_API_TRACE
#endif

/* Use this macro to enable tracing of low-level driver usage */
#if 1
#define NSKM_DEBUG_LDI_TRACE
#endif

/* Use this macro to enable logging of the duration of command execution in the low-level driver */
#if 0
#define NSKM_LDI_EXEC_LOGGING
#endif

/* Use this macro to enable logging of the duration of command execution according to the NSKM API */
#if 1
#define NSKM_EXEC_LOGGING
#endif

/* Use this macro to enable logging of the duration of NSK2 access */
#if 1
#define NSKM_ACCESS_LOGGING
#endif

/* Use this macro to enable time stamping of each debug output line */
#if 0
#define DEBUG_TIME_STAMP_ENABLED
#endif

#endif /* NSKM_DEBUG_OUTPUT_ON */
#endif /* DEBUG_OUTPUT_ON */

/*******************************************/
/* Debug output routines invoked as macros */
/*******************************************/

#ifdef NSKM_DEBUG_OUTPUT_ON
#define NSKM_DEBUG_PRINTF(X) NSKM_DebugPrintf X
#define NSKM_DEBUG_PRINT_ARRAY(X) NSKM_DebugPrintArray X
#define STATIC_ASSERT(cond, msg) \
   typedef char msg[(cond)?1:-1]
#else
#define NSKM_DEBUG_PRINTF(X)
#define NSKM_DEBUG_PRINT_ARRAY(X)
#define NDEBUG /* so that assert macro is ignored */
#define STATIC_ASSERT(cond, msg)
#endif

#ifdef NSKM_DEBUG_API_TRACE
#define NSKM_DEBUG_API_TRACE_PRINTF(X) NSKM_DebugPrintf X
#define NSKM_DEBUG_API_TRACE_PRINT_ARRAY(X) NSKM_DebugPrintArray X
#else
#define NSKM_DEBUG_API_TRACE_PRINTF(X)
#define NSKM_DEBUG_API_TRACE_PRINT_ARRAY(X)
#endif

#ifdef NSKM_DEBUG_LDI_TRACE
#define NSKM_DEBUG_LDI_TRACE_PRINTF(X) NSKM_DebugPrintf X
#define NSKM_DEBUG_LDI_TRACE_PRINT_ARRAY(X) NSKM_DebugPrintArray X
#else
#define NSKM_DEBUG_LDI_TRACE_PRINTF(X)
#define NSKM_DEBUG_LDI_TRACE_PRINT_ARRAY(X)
#endif

/**********************************************/
/* Abstract types for execution log and entry */
/**********************************************/

typedef struct NSKM_EXEC_LOG_ENTRY_T  
{
   unsigned long ticks;
   unsigned int cmd;
   unsigned int status;
} NSKM_EXEC_LOG_ENTRY_T;

typedef struct NSKM_EXEC_LOG_T
{
   NSKM_EXEC_LOG_ENTRY_T current;
   NSKM_EXEC_LOG_ENTRY_T min;
   NSKM_EXEC_LOG_ENTRY_T max;
   char const *name;
} NSKM_EXEC_LOG_T;

/*******************************************/
/* Abstract types for access log and entry */
/*******************************************/

typedef struct NSKM_ACCESS_LOG_ENTRY_T 
{
   unsigned long ticks;
   unsigned long handle;
   unsigned long access_cnt;
   unsigned long retry_cnt;
   unsigned int priority;
} NSKM_ACCESS_LOG_ENTRY_T;

typedef struct NSKM_ACCESS_LOG_T
{
   NSKM_ACCESS_LOG_ENTRY_T current;
   NSKM_ACCESS_LOG_ENTRY_T min;
   NSKM_ACCESS_LOG_ENTRY_T max;
   unsigned long retry_cnt;
   char const *name;
} NSKM_ACCESS_LOG_T;

/***********************/
/* Function Prototypes */
/***********************/

void NSKM_DebugPrintf (const char *__format, ...);
void NSKM_DebugPrintArray (const char *message, const unsigned char *array, unsigned long  array_length);

/* Routines for logging execution time */
void NSKM_InitExecLog (NSKM_EXEC_LOG_T *exec_log, char const name[]);
void NSKM_RecordExecStart (NSKM_EXEC_LOG_ENTRY_T *entry, unsigned int cmd);
void NSKM_UpdateExecLog (NSKM_EXEC_LOG_T *exec_log, NSKM_EXEC_LOG_ENTRY_T *new_entry, unsigned int status);
void NSKM_PrintExecLog (NSKM_EXEC_LOG_T const *exec_log);

/* Routines for logging NSK2 access time */
void NSKM_InitAccessLog (NSKM_ACCESS_LOG_T *access_log, char const name[]);
void NSKM_RecordAccessStart (unsigned long handle, 
                             unsigned int priority,
                             unsigned long access_cnt,
                             unsigned long retry_cnt);
void NSKM_UpdateAccessLog (NSKM_ACCESS_LOG_T *access_log, 
                           unsigned long handle,
                           unsigned long access_cnt,
                           unsigned long retry_cnt);
void NSKM_PrintAccessLog (NSKM_ACCESS_LOG_T const *access_log);

#endif /* #ifndef H_NSKMDBG */
