/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Threadpool_Util
*  Task/Module Name    : DIAG Functions
*  File Name           : threadpool_log.h
*  Author              : Lokesh B
*  Originated          : 15-Apr-2015
*
*  Description         : Log Header file which maps all the debugs to CMCF
*                        traces. This avoids dependency on CMCF DIAG to enable
*                        logs
*
******************************************************************************/
#ifndef __INC_THREADPOOL_DIAG__
#define __INC_THREADPOOL_DIAG__

#include "diag_log.h"

#ifndef THREADPOOL_DEBUG_LEVEL
#define THREADPOOL_DEBUG_LEVEL    (0)
#endif

#if THREADPOOL_DEBUG_LEVEL > 0
#include <assert.h>
#else
#undef  assert
#define assert(cmd)
#endif

extern DIAG_LOG_uiSegmentId_t   g_tp_diag_segment_id;

#define THREADPOOL_LOG_ID       g_tp_diag_segment_id
#define THREADPOOL_FILE_NAME    __FILE__        /*!< \brief Macro to get file name */
#define THREADPOOL_LINE_NUMBER  __LINE__        /*!< \brief Macro to get line number */

/*!< \brief Function name declarations only if debug is enabled */
#if THREADPOOL_DEBUG_LEVEL > 0
#define THREADPOOL_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define THREADPOOL_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define THREADPOOL_INFO(id)                   (id),THREADPOOL_FILE_NAME, \
                                              THREADPOOL_FUNCTION_NAME, THREADPOOL_LINE_NUMBER

/**
 * \brief Following trace levels are used by MHSI.
 *
 */

#define THREADPOOL_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define THREADPOOL_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define THREADPOOL_TRACE_INFO_FATAL(id)       THREADPOOL_INFO(id), DIAG_TRACE_FATAL
#define THREADPOOL_TRACE_INFO_ERROR(id)       THREADPOOL_INFO(id), DIAG_TRACE_ERROR
#define THREADPOOL_TRACE_INFO_WARN(id)        THREADPOOL_INFO(id), DIAG_TRACE_WARN
#define THREADPOOL_TRACE_INFO_INFO(id)        THREADPOOL_INFO(id), DIAG_TRACE_INFO
#define THREADPOOL_TRACE_INFO_EVENT(id)       THREADPOOL_INFO(id), DIAG_TRACE_EVENT
#define THREADPOOL_TRACE_INFO_RETURN(id)      THREADPOOL_INFO(id), DIAG_TRACE_RETURN
#define THREADPOOL_TRACE_INFO_PARAMS(id)      THREADPOOL_INFO(id), DIAG_TRACE_PARAMS

/*!< \brief Log for function entry with param values. */
#if THREADPOOL_DEBUG_LEVEL >= 11
#define THREADPOOL_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if THREADPOOL_DEBUG_LEVEL >= 10
#define THREADPOOL_LOG_RETURN(message) \
           DIAG_LOG_RETURN(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if THREADPOOL_DEBUG_LEVEL >= 9
#define THREADPOOL_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(THREADPOOL_LOG_ID)
#else
#define THREADPOOL_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if THREADPOOL_DEBUG_LEVEL >= 8
#define THREADPOOL_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(THREADPOOL_LOG_ID, status)
#else
#define THREADPOOL_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if THREADPOOL_DEBUG_LEVEL >= 7
#define THREADPOOL_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(THREADPOOL_LOG_ID, message)

#else
#define THREADPOOL_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if THREADPOOL_DEBUG_LEVEL >= 6
#define THREADPOOL_LOG_INFO3(message) \
            DIAG_LOG_INFO(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_INFO3(message)
#endif

/*!< \brief  Normal Log messages. */
#if THREADPOOL_DEBUG_LEVEL >= 5
#define THREADPOOL_LOG_INFO2(message) \
            DIAG_LOG_INFO(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_INFO2(message)
#endif

/*!< \brief  Normal Log messages. */
#if THREADPOOL_DEBUG_LEVEL >= 4
#define THREADPOOL_LOG_INFO1(message) \
            DIAG_LOG_INFO(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_INFO1(message)
#endif

/*!< \brief  Log for warning case. */
#if THREADPOOL_DEBUG_LEVEL >= 3
#define THREADPOOL_LOG_WARN(message) \
            DIAG_LOG_WARN(THREADPOOL_LOG_ID, message)
#define THREADPOOL_LOG_MIL(message) \
           DIAG_LOG_MIL(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if THREADPOOL_DEBUG_LEVEL >= 2
#define THREADPOOL_LOG_ERROR(message) \
           DIAG_LOG_ERROR(THREADPOOL_LOG_ID, message)
#else
#define THREADPOOL_LOG_ERROR(message)
#define THREADPOOL_LOG_MIL(message)
#endif

/*!< \brief  Log for deadly case. */
#if THREADPOOL_DEBUG_LEVEL >= 1
#define THREADPOOL_LOG_FATAL(message) \
           DIAG_LOG_FATAL(THREADPOOL_LOG_ID, message)

#else
#define THREADPOOL_LOG_FATAL(message)
#endif

#endif /* __INC_THREADPOOL_DIAG__ */

