/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Log for Native Packer
*  File Name            : pkn_log.h
*  Author               : D. G. Patel
*  Originated           : 13-Dec-2013
*
*  Description          : Provides loggin functionality for native packer.
*
*******************************************************************************/
#ifndef _PKN_LOG_H_
#define _PKN_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define PKN_COMP_NAME           ("DP_PKN")

extern DIAG_LOG_uiSegmentId_t   g_pkn_logging_id;

#ifndef PKN_DEBUG_LEVEL
#define PKN_DEBUG_LEVEL     (0)
#endif

#if (PKN_DEBUG_LEVEL > 0) || defined(PKN_FUNCTION_PROFILING)
#ifdef PKN_FUNCTION_PROFILING

    #define PKN_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t PKN_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t PKN_FP_Exit_Time = 0;

#else /* !PKN_FUNCTION_PROFILING */

#define PKN_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* PKN_FUNCTION_PROFILING */
#else
#define PKN_DECLARE_FUNCTION(function)
#endif

#if PKN_DEBUG_LEVEL >= 11
#define PKN_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_pkn_logging_id, message)
#else
#define PKN_LOG_PARAMS(message)
#endif

#if PKN_DEBUG_LEVEL >= 10
#define PKN_LOG(message) \
           DIAG_LOG_RETURN(g_pkn_logging_id, message)
#else
#define PKN_LOG(message)
#endif

#if PKN_DEBUG_LEVEL >= 9
#define PKN_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_pkn_logging_id)
#else
#define PKN_LOG_FN_ENTRY()
#endif

#if (PKN_DEBUG_LEVEL >= 8) || defined(PKN_FUNCTION_PROFILING)
#ifdef PKN_FUNCTION_PROFILING

    #define PKN_LOG_FN_EXIT(status) \
                PKN_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                PKN_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    PKN_FP_Exit_Time - PKN_FP_Entry_Time, PKN_FP_Entry_Time, PKN_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_pkn_logging_id, status)

#else

#define PKN_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_pkn_logging_id, status)

#endif
#else
#define PKN_LOG_FN_EXIT(status)
#endif

#if PKN_DEBUG_LEVEL >= 7
#define PKN_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_pkn_logging_id, message)

#else
#define PKN_LOG_EVENT(message)
#endif

#if PKN_DEBUG_LEVEL >= 6
#define PKN_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_pkn_logging_id, message)
#else
#define PKN_LOG_INFO3(message)
#endif

#if PKN_DEBUG_LEVEL >= 5
#define PKN_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_pkn_logging_id, message)
#else
#define PKN_LOG_INFO2(message)
#endif

#if PKN_DEBUG_LEVEL >= 4
#define PKN_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_pkn_logging_id, message)
#else
#define PKN_LOG_INFO1(message)
#endif

#if PKN_DEBUG_LEVEL >= 3
#define PKN_LOG_WARN(message) \
            DIAG_LOG_WARN(g_pkn_logging_id, message)
#define PKN_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pkn_logging_id, message)
#else
#define PKN_LOG_WARN(message)
#endif

#if PKN_DEBUG_LEVEL >= 2
#define PKN_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_pkn_logging_id, message)
#define PKN_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pkn_logging_id, message)
#else
#define PKN_LOG_ERROR(message)
#define PKN_LOG_MIL(message)
#endif

#if PKN_DEBUG_LEVEL >= 1
#define PKN_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_pkn_logging_id, message)
#else
#define PKN_LOG_FATAL(message)
#endif

#endif /* _PKN_LOG_H_ */


