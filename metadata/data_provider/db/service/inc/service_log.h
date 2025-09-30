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
*  Task/Module Name     : EMD
*  File Name            : service_log.h
*  Author               : D.G. Patel
*  Originated           : 19-Nov-2013
*
*  Description          : Service Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for service component.
*
******************************************************************************/
#ifndef _SERVICE_LOG_H_
#define _SERVICE_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define DBS_COMP_NAME           ("DB_SERVICE")

extern DIAG_LOG_uiSegmentId_t   g_dbs_logging_id;

#ifndef DBS_DEBUG_LEVEL
#define DBS_DEBUG_LEVEL     (0)
#endif

#if (DBS_DEBUG_LEVEL > 0) || defined(DBS_FUNCTION_PROFILING)
#ifdef DBS_FUNCTION_PROFILING

    #define DBS_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t DBS_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t DBS_FP_Exit_Time = 0;

#else /* !DBS_FUNCTION_PROFILING */

#define DBS_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* DBS_FUNCTION_PROFILING */
#else
#define DBS_DECLARE_FUNCTION(function)
#endif

#if DBS_DEBUG_LEVEL >= 11
#define DBS_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_dbs_logging_id, message)
#else
#define DBS_LOG_PARAMS(message)
#endif

#if DBS_DEBUG_LEVEL >= 10
#define DBS_LOG(message) \
           DIAG_LOG_RETURN(g_dbs_logging_id, message)
#else
#define DBS_LOG(message)
#endif

#if DBS_DEBUG_LEVEL >= 9
#define DBS_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_dbs_logging_id)
#else
#define DBS_LOG_FN_ENTRY()
#endif

#if (DBS_DEBUG_LEVEL >= 8) || defined(DBS_FUNCTION_PROFILING)
#ifdef DBS_FUNCTION_PROFILING

    #define DBS_LOG_FN_EXIT(status) \
                DBS_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                DBS_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    DBS_FP_Exit_Time - DBS_FP_Entry_Time, DBS_FP_Entry_Time, DBS_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_dbs_logging_id, status)

#else

#define DBS_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_dbs_logging_id, status)

#endif
#else
#define DBS_LOG_FN_EXIT(status)
#endif

#if DBS_DEBUG_LEVEL >= 7
#define DBS_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_dbs_logging_id, message)

#else
#define DBS_LOG_EVENT(message)
#endif

#if DBS_DEBUG_LEVEL >= 6
#define DBS_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_dbs_logging_id, message)
#else
#define DBS_LOG_INFO3(message)
#endif

#if DBS_DEBUG_LEVEL >= 5
#define DBS_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_dbs_logging_id, message)
#else
#define DBS_LOG_INFO2(message)
#endif

#if DBS_DEBUG_LEVEL >= 4
#define DBS_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_dbs_logging_id, message)
#else
#define DBS_LOG_INFO1(message)
#endif

#if DBS_DEBUG_LEVEL >= 3
#define DBS_LOG_WARN(message) \
            DIAG_LOG_WARN(g_dbs_logging_id, message)
#define DBS_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbs_logging_id, message)
#else
#define DBS_LOG_WARN(message)
#endif

#if DBS_DEBUG_LEVEL >= 2
#define DBS_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_dbs_logging_id, message)
#define DBS_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbs_logging_id, message)
#else
#define DBS_LOG_ERROR(message)
#define DBS_LOG_MIL(message)
#endif

#if DBS_DEBUG_LEVEL >= 1
#define DBS_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_dbs_logging_id, message)
#else
#define DBS_LOG_FATAL(message)
#endif

#endif      /* _SERVICE_LOG_H_ */

