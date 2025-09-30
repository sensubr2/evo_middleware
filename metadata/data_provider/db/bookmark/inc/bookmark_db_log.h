/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : EMD
*  Task/Module Name     : bookmark_log
*  File Name            : bookmark_db_log.h
*  Author               : shishira
*  Originated           : 14-Feb-2014
*
*  Description          : Bookmark Log Header file.
*
******************************************************************************/
#ifndef _BOOKMARK_LOG_H_
#define _BOOKMARK_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define DBB_COMP_NAME           ("DB_BOOKMARK")

extern DIAG_LOG_uiSegmentId_t   g_dbb_logging_id;

#ifndef DBB_DEBUG_LEVEL
#define DBB_DEBUG_LEVEL     (0)
#endif

#if (DBB_DEBUG_LEVEL > 0) || defined(DBB_FUNCTION_PROFILING)
#ifdef DBB_FUNCTION_PROFILING

    #define DBB_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t DBB_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t DBB_FP_Exit_Time = 0;

#else /* !DBB_FUNCTION_PROFILING */

#define DBB_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* DBB_FUNCTION_PROFILING */
#else
#define DBB_DECLARE_FUNCTION(function)
#endif

#if (DBB_DEBUG_LEVEL >= 11)
#define DBB_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_dbb_logging_id, message)
#else
#define DBB_LOG_PARAMS(message)
#endif

#if (DBB_DEBUG_LEVEL >= 10)
#define DBB_LOG(message) \
           DIAG_LOG_RETURN(g_dbb_logging_id, message)
#else
#define DBB_LOG(message)
#endif

#if (DBB_DEBUG_LEVEL >= 9)
#define DBB_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_dbb_logging_id)
#else
#define DBB_LOG_FN_ENTRY()
#endif

#if (DBB_DEBUG_LEVEL >= 8) || defined(DBB_FUNCTION_PROFILING)
#ifdef DBB_FUNCTION_PROFILING

    #define DBB_LOG_FN_EXIT(status) \
                DBB_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                DBB_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    DBB_FP_Exit_Time - DBB_FP_Entry_Time, DBB_FP_Entry_Time, DBB_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_dbb_logging_id, status)

#else

#define DBB_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_dbb_logging_id, status)

#endif
#else
#define DBB_LOG_FN_EXIT(status)
#endif

#if (DBB_DEBUG_LEVEL >= 7)
#define DBB_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_dbb_logging_id, message)

#else
#define DBB_LOG_EVENT(message)
#endif

#if (DBB_DEBUG_LEVEL >= 6)
#define DBB_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_dbb_logging_id, message)
#else
#define DBB_LOG_INFO3(message)
#endif

#if (DBB_DEBUG_LEVEL >= 5)
#define DBB_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_dbb_logging_id, message)
#else
#define DBB_LOG_INFO2(message)
#endif

#if DBB_DEBUG_LEVEL >= 4
#define DBB_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_dbb_logging_id, message)
#else
#define DBB_LOG_INFO1(message)
#endif

#if (DBB_DEBUG_LEVEL >= 3)
#define DBB_LOG_WARN(message) \
            DIAG_LOG_WARN(g_dbb_logging_id, message)
#define DBB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbb_logging_id, message)
#else
#define DBB_LOG_WARN(message)
#endif

#if (DBB_DEBUG_LEVEL >= 2)
#define DBB_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_dbb_logging_id, message)
#define DBB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbb_logging_id, message)
#else
#define DBB_LOG_ERROR(message)
#define DBB_LOG_MIL(message)
#endif

#if (DBB_DEBUG_LEVEL >= 1)
#define DBB_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_dbb_logging_id, message)
#else
#define DBB_LOG_FATAL(message)
#endif

#endif /* _BOOKMARK_LOG_H_ */

