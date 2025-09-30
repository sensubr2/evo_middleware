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
*  Task/Module Name     : dp_log
*  File Name            : dp_log.h
*  Author               : Gururaj Kheni
*  Originated           : 21-May-2014
*
*  Description          : Data Provider Log Header file.
*
******************************************************************************/
#ifndef _DP_LOG_H_
#define _DP_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define DP_COMP_NAME           ("DP_API")

extern DIAG_LOG_uiSegmentId_t   g_dp_logging_id;

#ifndef DP_DEBUG_LEVEL
#define DP_DEBUG_LEVEL     (0)
#endif

#if (DP_DEBUG_LEVEL > 0) || defined(DP_FUNCTION_PROFILING)
#ifdef DP_FUNCTION_PROFILING

    #define DP_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t DP_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t DP_FP_Exit_Time = 0;

#else /* !DP_FUNCTION_PROFILING */

#define DP_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* DP_FUNCTION_PROFILING */
#else
#define DP_DECLARE_FUNCTION(function)
#endif

#if DP_DEBUG_LEVEL >= 11
#define DP_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_dp_logging_id, message)
#else
#define DP_LOG_PARAMS(message)
#endif

#if DP_DEBUG_LEVEL >= 10
#define DP_LOG(message) \
           DIAG_LOG_RETURN(g_dp_logging_id, message)
#else
#define DP_LOG(message)
#endif

#if DP_DEBUG_LEVEL >= 9
#define DP_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_dp_logging_id)
#else
#define DP_LOG_FN_ENTRY()
#endif

#if (DP_DEBUG_LEVEL >= 8) || defined(DP_FUNCTION_PROFILING)
#ifdef DP_FUNCTION_PROFILING

    #define DP_LOG_FN_EXIT(status) \
                DP_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                DP_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    DP_FP_Exit_Time - DP_FP_Entry_Time, DP_FP_Entry_Time, DP_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_dp_logging_id, status)

#else

#define DP_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_dp_logging_id, status)

#endif
#else
#define DP_LOG_FN_EXIT(status)
#endif

#if DP_DEBUG_LEVEL >= 7
#define DP_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_dp_logging_id, message)

#else
#define DP_LOG_EVENT(message)
#endif

#if DP_DEBUG_LEVEL >= 6
#define DP_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_dp_logging_id, message)
#else
#define DP_LOG_INFO3(message)
#endif

#if DP_DEBUG_LEVEL >= 5
#define DP_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_dp_logging_id, message)
#else
#define DP_LOG_INFO2(message)
#endif

#if DP_DEBUG_LEVEL >= 4
#define DP_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_dp_logging_id, message)
#else
#define DP_LOG_INFO1(message)
#endif

#if DP_DEBUG_LEVEL >= 3
#define DP_LOG_WARN(message) \
            DIAG_LOG_WARN(g_dp_logging_id, message)
#define DP_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dp_logging_id, message)
#else
#define DP_LOG_WARN(message)
#endif

#if DP_DEBUG_LEVEL >= 2
#define DP_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_dp_logging_id, message)
#define DP_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dp_logging_id, message)
#else
#define DP_LOG_ERROR(message)
#define DP_LOG_MIL(message)
#endif

#if DP_DEBUG_LEVEL >= 1
#define DP_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_dp_logging_id, message)
#else
#define DP_LOG_FATAL(message)
#endif

#endif /* _DP_LOG_H_ */


