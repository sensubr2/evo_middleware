/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : EMD
*  Task/Module Name     : event_log
*  File Name            : event_log.h
*  Author               : D.G. Patel
*  Originated           : 04-Dec-2013
*
*  Description          : Event Log Header file.
*
******************************************************************************/
#ifndef _EVENT_LOG_H_
#define _EVENT_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define DBE_COMP_NAME           ("DBE_EVENT")

extern DIAG_LOG_uiSegmentId_t   g_dbe_logging_id;

#ifndef DBE_DEBUG_LEVEL
#define DBE_DEBUG_LEVEL     (0)
#endif

#if (DBE_DEBUG_LEVEL > 0) || defined(DBE_FUNCTION_PROFILING)
#ifdef DBE_FUNCTION_PROFILING

    #define DBE_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t DBE_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t DBE_FP_Exit_Time = 0;

#else /* !DBE_FUNCTION_PROFILING */

#define DBE_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* DBE_FUNCTION_PROFILING */
#else
#define DBE_DECLARE_FUNCTION(function)
#endif

#if DBE_DEBUG_LEVEL >= 11
#define DBE_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_dbe_logging_id, message)
#else
#define DBE_LOG_PARAMS(message)
#endif

#if DBE_DEBUG_LEVEL >= 10
#define DBE_LOG(message) \
           DIAG_LOG_RETURN(g_dbe_logging_id, message)
#else
#define DBE_LOG(message)
#endif

#if DBE_DEBUG_LEVEL >= 9
#define DBE_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_dbe_logging_id)
#else
#define DBE_LOG_FN_ENTRY()
#endif

#if (DBE_DEBUG_LEVEL >= 8) || defined(DBE_FUNCTION_PROFILING)
#ifdef DBE_FUNCTION_PROFILING

    #define DBE_LOG_FN_EXIT(status) \
                DBE_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                DBE_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    DBE_FP_Exit_Time - DBE_FP_Entry_Time, DBE_FP_Entry_Time, DBE_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_dbe_logging_id, status)

#else

#define DBE_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_dbe_logging_id, status)

#endif
#else
#define DBE_LOG_FN_EXIT(status)
#endif

#if DBE_DEBUG_LEVEL >= 7
#define DBE_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_dbe_logging_id, message)

#else
#define DBE_LOG_EVENT(message)
#endif

#if DBE_DEBUG_LEVEL >= 6
#define DBE_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_dbe_logging_id, message)
#else
#define DBE_LOG_INFO3(message)
#endif

#if DBE_DEBUG_LEVEL >= 5
#define DBE_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_dbe_logging_id, message)
#else
#define DBE_LOG_INFO2(message)
#endif

#if DBE_DEBUG_LEVEL >= 4
#define DBE_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_dbe_logging_id, message)
#else
#define DBE_LOG_INFO1(message)
#endif

#if DBE_DEBUG_LEVEL >= 3
#define DBE_LOG_WARN(message) \
            DIAG_LOG_WARN(g_dbe_logging_id, message)
#define DBE_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbe_logging_id, message)
#else
#define DBE_LOG_WARN(message)
#endif

#if DBE_DEBUG_LEVEL >= 2
#define DBE_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_dbe_logging_id, message)
#define DBE_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbe_logging_id, message)
#else
#define DBE_LOG_ERROR(message)
#define DBE_LOG_MIL(message)
#endif

#if DBE_DEBUG_LEVEL >= 1
#define DBE_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_dbe_logging_id, message)
#else
#define DBE_LOG_FATAL(message)
#endif

#endif /* _EVENT_LOG_H_ */

