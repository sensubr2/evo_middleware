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
*  Task/Module Name     : 
*  File Name            : bookmark_pkn_log.h
*  Author               : shishirah     
*  Originated           : 26-FEB-2014
*  Description          : bookmark packer native header file.
*
******************************************************************************/
#ifndef _PNB_LOG_H_
#define _PNB_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define PNB_COMP_NAME           ("DP_PNB")

#ifndef PNB_DEBUG_LEVEL
#define PNB_DEBUG_LEVEL     (0)
#endif

extern DIAG_LOG_uiSegmentId_t   g_pnb_logging_id;

#if (PNB_DEBUG_LEVEL > 0) 
#ifdef PNB_FUNCTION_PROFILING
#define PNB_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
            uint32_t PNB_FP_Entry_Time = DP_API_GetMilliSeconds(); \
            uint32_t PNB_FP_Exit_Time = 0;
#else
#define PNB_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)
#endif
#else
#define PNB_DECLARE_FUNCTION(function)
#endif


#if (PNB_DEBUG_LEVEL >= 11)
#define PNB_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_pnb_logging_id, message)
#else
#define PNB_LOG_PARAMS(message)
#endif

#if (PNB_DEBUG_LEVEL >= 10)
#define PNB_LOG(message) \
           DIAG_LOG_RETURN(g_pnb_logging_id, message)
#else
#define PNB_LOG(message)
#endif

#if (PNB_DEBUG_LEVEL >= 9)
#define PNB_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_pnb_logging_id)
#else
#define PNB_LOG_FN_ENTRY()
#endif

#if (PNB_DEBUG_LEVEL >= 8) 
#ifdef PNB_FUNCTION_PROFILING
#define PNB_LOG_FN_EXIT(status) \
PNB_FP_Exit_Time = DP_API_GetMilliSeconds(); \
PNB_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
PNB_FP_Exit_Time - PNB_FP_Entry_Time, PNB_FP_Entry_Time, PNB_FP_Exit_Time)); \
            DIAG_LOG_FN_EXIT(g_pnb_logging_id, status)

#else
#define PNB_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_pnb_logging_id, status)
#endif
#else
#define PNB_LOG_FN_EXIT(status)
#endif

#if (PNB_DEBUG_LEVEL >= 7)
#define PNB_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_pnb_logging_id, message)

#else
#define PNB_LOG_EVENT(message)
#endif

#if (PNB_DEBUG_LEVEL >= 6)
#define PNB_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_pnb_logging_id, message)
#else
#define PNB_LOG_INFO3(message)
#endif

#if (PNB_DEBUG_LEVEL >= 5)
#define PNB_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_pnb_logging_id, message)
#else
#define PNB_LOG_INFO2(message)
#endif

#if (PNB_DEBUG_LEVEL >= 4)
#define PNB_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_pnb_logging_id, message)
#else
#define PNB_LOG_INFO1(message)
#endif

#if (PNB_DEBUG_LEVEL >= 3)
#define PNB_LOG_WARN(message) \
            DIAG_LOG_WARN(g_pnb_logging_id, message)
#define PNB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pnb_logging_id, message)
#else
#define PNB_LOG_WARN(message)
#endif

#if (PNB_DEBUG_LEVEL >= 2)
#define PNB_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_pnb_logging_id, message)
#define PNB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_pnb_logging_id, message)
#else
#define PNB_LOG_ERROR(message)
#define PNB_LOG_MIL(message)
#endif

#if (PNB_DEBUG_LEVEL >= 1)
#define PNB_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_pnb_logging_id, message)
#else
#define PNB_LOG_FATAL(message)
#endif

#endif /* _PNB_LOG_H_ */

