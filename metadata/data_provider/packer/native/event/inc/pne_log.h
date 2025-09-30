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
*  Task/Module Name     : event_query_log
*  File Name            : event_query_log.h
*  Author               : Sharda B
*  Originated           : 13-Dec-2013
*
*  Description          : Event Query Log Header file.
*
******************************************************************************/
#ifndef _PNE_LOG_H_
#define _PNE_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define PNE_COMP_NAME           ("DP_PNE")

extern DIAG_LOG_uiSegmentId_t   g_pne_logging_id;

#ifndef PNE_DEBUG_LEVEL
#define PNE_DEBUG_LEVEL     (11)
#endif

#if (PNE_DEBUG_LEVEL > 0) || defined(PNE_FUNCTION_PROFILING)
#ifdef PNE_FUNCTION_PROFILING

    #define PNE_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t PNE_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t PNE_FP_Exit_Time = 0;

#else /* !PNE_FUNCTION_PROFILING */

#define PNE_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* PNE_FUNCTION_PROFILING */
#else
#define PNE_DECLARE_FUNCTION(function)
#endif

#if PNE_DEBUG_LEVEL >= 11
#define PNE_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_pne_logging_id, message)
#else
#define PNE_LOG_PARAMS(message)
#endif

#if PNE_DEBUG_LEVEL >= 10
#define PNE_LOG(message) \
           DIAG_LOG_RETURN(g_pne_logging_id, message)
#else
#define PNE_LOG(message)
#endif

#if PNE_DEBUG_LEVEL >= 9
#define PNE_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_pne_logging_id)
#else
#define PNE_LOG_FN_ENTRY()
#endif

#if (PNE_DEBUG_LEVEL >= 8) || defined(PNE_FUNCTION_PROFILING)
#ifdef PNE_FUNCTION_PROFILING

    #define PNE_LOG_FN_EXIT(status) \
                PNE_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                PNE_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    PNE_FP_Exit_Time - PNE_FP_Entry_Time, PNE_FP_Entry_Time, PNE_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_pne_logging_id, status)

#else

#define PNE_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_pne_logging_id, status)

#endif
#else
#define PNE_LOG_FN_EXIT(status)
#endif

#if PNE_DEBUG_LEVEL >= 7
#define PNE_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_pne_logging_id, message)

#else
#define PNE_LOG_EVENT(message)
#endif

#if PNE_DEBUG_LEVEL >= 6
#define PNE_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_pne_logging_id, message)
#else
#define PNE_LOG_INFO3(message)
#endif

#if PNE_DEBUG_LEVEL >= 5
#define PNE_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_pne_logging_id, message)
#else
#define PNE_LOG_INFO2(message)
#endif

#if PNE_DEBUG_LEVEL >= 4
#define PNE_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_pne_logging_id, message)
#else
#define PNE_LOG_INFO1(message)
#endif

#if PNE_DEBUG_LEVEL >= 3
#define PNE_LOG_WARN(message) \
            DIAG_LOG_WARN(g_pne_logging_id, message)
#define PNE_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pne_logging_id, message)
#else
#define PNE_LOG_WARN(message)
#endif

#if PNE_DEBUG_LEVEL >= 2
#define PNE_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_pne_logging_id, message)
#define PNE_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pne_logging_id, message)
#else
#define PNE_LOG_ERROR(message)
#define PNE_LOG_MIL(message)
#endif

#if PNE_DEBUG_LEVEL >= 1
#define PNE_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_pne_logging_id, message)
#else
#define PNE_LOG_FATAL(message)
#endif

#endif /* _PNE_LOG_H_ */
