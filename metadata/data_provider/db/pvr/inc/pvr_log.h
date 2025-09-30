/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvr_log.h
*  Author               :
*  Originated           :
*
*  Description          : pvr Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for service component.
*
******************************************************************************/
#ifndef _PVR_LOG_H_
#define _PVR_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define PVR_COMP_NAME           ("DP_PVR")

extern DIAG_LOG_uiSegmentId_t   g_pvr_logging_id;

#ifndef PVR_DEBUG_LEVEL
#define PVR_DEBUG_LEVEL     (0)
#endif
#if (PVR_DEBUG_LEVEL > 0) || defined(PVR_FUNCTION_PROFILING)
#ifdef PVR_FUNCTION_PROFILING

    #define PVR_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t PVR_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t PVR_FP_Exit_Time = 0;

#else /* !PVR_FUNCTION_PROFILING */

#define PVR_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* PVR_FUNCTION_PROFILING */
#else
#define PVR_DECLARE_FUNCTION(function)
#endif

#if PVR_DEBUG_LEVEL >= 11
#define PVR_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_pvr_logging_id, message)
#else
#define PVR_LOG_PARAMS(message)
#endif

#if PVR_DEBUG_LEVEL >= 10
#define PVR_LOG(message) \
           DIAG_LOG_RETURN(g_pvr_logging_id, message)
#else
#define PVR_LOG(message)
#endif

#if PVR_DEBUG_LEVEL >= 9
#define PVR_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_pvr_logging_id)
#else
#define PVR_LOG_FN_ENTRY()
#endif

#if (PVR_DEBUG_LEVEL >= 8) || defined(PVR_FUNCTION_PROFILING)
#ifdef PVR_FUNCTION_PROFILING

    #define PVR_LOG_FN_EXIT(status) \
                PVR_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                PVR_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    PVR_FP_Exit_Time - PVR_FP_Entry_Time, PVR_FP_Entry_Time, PVR_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_pvr_logging_id, status)

#else

#define PVR_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_pvr_logging_id, status)

#endif
#else
#define PVR_LOG_FN_EXIT(status)
#endif

#if PVR_DEBUG_LEVEL >= 7
#define PVR_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_pvr_logging_id, message)

#else
#define PVR_LOG_EVENT(message)
#endif

#if PVR_DEBUG_LEVEL >= 6
#define PVR_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_pvr_logging_id, message)
#else
#define PVR_LOG_INFO3(message)
#endif

#if PVR_DEBUG_LEVEL >= 5
#define PVR_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_pvr_logging_id, message)
#else
#define PVR_LOG_INFO2(message)
#endif

#if PVR_DEBUG_LEVEL >= 4
#define PVR_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_pvr_logging_id, message)
#else
#define PVR_LOG_INFO1(message)
#endif

#if PVR_DEBUG_LEVEL >= 3
#define PVR_LOG_WARN(message) \
            DIAG_LOG_WARN(g_pvr_logging_id, message)
#define PVR_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pvr_logging_id, message)
#else
#define PVR_LOG_WARN(message)
#endif

#if PVR_DEBUG_LEVEL >= 2
#define PVR_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_pvr_logging_id, message)
#define PVR_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pvr_logging_id, message)
#else
#define PVR_LOG_ERROR(message)
#define PVR_LOG_MIL(message)
#endif

#if PVR_DEBUG_LEVEL >= 1
#define PVR_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_pvr_logging_id, message)
#else
#define PVR_LOG_FATAL(message)
#endif

#ifdef IVP_DP_PVR_DEBUG_WITH_PRINTF
#define PVR_LOG_INFO3(msg)         	do { printf ("[DP_PVR]:: %s:%s():%d: INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_INFO2(msg)         	do { printf ("[DP_PVR]:: %s:%s():%d: INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_INFO1(msg)         	do { printf ("[DP_PVR]:: %s:%s():%d: INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_ERROR(msg)         	do { printf ("[DP_PVR]:: %s:%s():%d: WARN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_FATAL(msg)        	do { printf ("[DP_PVR]:: %s:%s():%d: ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_WARN(msg)        	do { printf ("[DP_PVR]:: %s:%s():%d: FATAL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define PVR_LOG_PARAMS(msg)        	do { printf ("[DP_PVR]:: %s:%s():%d: ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#ifdef IVP_DP_PVR_DEBUG_ENTEXIT
#endif
#endif

#endif /* _PVR_LOG_H_ */
