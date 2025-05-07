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
*  Project Name         : BinXML
*  Task/Module Name     : BinXML
*  File Name            : binxml_log.h
*  Author               : LokeshB
*  Originated           : 26/08/10
*
*  Description          : BinXML Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for BINXML component.
*
******************************************************************************/
#ifndef __INC_BINXML_DIAG__
#define __INC_BINXML_DIAG__

#include "diag_log.h"

extern uint32_t g_binxml_logging_id;

#define BINXML_LOG_ID    g_binxml_logging_id
/*!< \brief Macro to get file name */
#define BINXML_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define BINXML_LINE_NUMBER __LINE__

#ifndef BINXML_DEBUG_LEVEL
#define BINXML_DEBUG_LEVEL    (0)
#endif

/*!< \brief Function name declarations only if debug is enabled */
#if BINXML_DEBUG_LEVEL > 0
#define BINXML_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define BINXML_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define BINXML_INFO(id)                   id,BINXML_FILE_NAME, \
                                        BINXML_FUNCTION_NAME, BINXML_LINE_NUMBER

/**
 * \brief Following trace levels are used by BINXML.
 *
 */

#define BINXML_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define BINXML_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define BINXML_TRACE_INFO_FATAL(id)       BINXML_INFO(id), DIAG_TRACE_FATAL
#define BINXML_TRACE_INFO_ERROR(id)       BINXML_INFO(id), DIAG_TRACE_ERROR
#define BINXML_TRACE_INFO_WARN(id)        BINXML_INFO(id), DIAG_TRACE_WARN
#define BINXML_TRACE_INFO_INFO(id)        BINXML_INFO(id), DIAG_TRACE_INFO
#define BINXML_TRACE_INFO_EVENT(id)       BINXML_INFO(id), DIAG_TRACE_EVENT
#define BINXML_TRACE_INFO_RETURN(id)      BINXML_INFO(id), DIAG_TRACE_RETURN
#define BINXML_TRACE_INFO_PARAMS(id)      BINXML_INFO(id), DIAG_TRACE_PARAMS

/*!< \brief Log for function entry with param values. */
#if BINXML_DEBUG_LEVEL >= 11
#define BINXML_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(BINXML_LOG_ID, message)
#else
#define BINXML_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if BINXML_DEBUG_LEVEL >= 10
#define BINXML_LOG_RETURN(message) \
           DIAG_LOG_RETURN(BINXML_LOG_ID, message)
#else
#define BINXML_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if BINXML_DEBUG_LEVEL >= 9
#define BINXML_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(BINXML_LOG_ID)
#else
#define BINXML_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if BINXML_DEBUG_LEVEL >= 8
#define BINXML_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(BINXML_LOG_ID, status)
#else
#define BINXML_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if BINXML_DEBUG_LEVEL >= 7
#define BINXML_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(BINXML_LOG_ID, message)

#else
#define BINXML_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if BINXML_DEBUG_LEVEL >= 6
#define BINXML_LOG_INFO3(message) \
            DIAG_LOG_INFO(BINXML_LOG_ID, message)
#else
#define BINXML_LOG_INFO3(message)
#endif

/*!< \brief  Normal Log messages. */
#if BINXML_DEBUG_LEVEL >= 5
#define BINXML_LOG_INFO2(message) \
            DIAG_LOG_INFO(BINXML_LOG_ID, message)
#else
#define BINXML_LOG_INFO2(message)
#endif

/*!< \brief  Normal Log messages. */
#if BINXML_DEBUG_LEVEL >= 4
#define BINXML_LOG_INFO1(message) \
            DIAG_LOG_INFO(BINXML_LOG_ID, message)
#else
#define BINXML_LOG_INFO1(message)
#endif

/*!< \brief  Log for warning case. */
#if BINXML_DEBUG_LEVEL >= 3
#define BINXML_LOG_WARN(message) \
            DIAG_LOG_WARN(BINXML_LOG_ID, message)

#else
#define BINXML_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if BINXML_DEBUG_LEVEL >= 2
#define BINXML_LOG_ERROR(message) \
           DIAG_LOG_ERROR(BINXML_LOG_ID, message)

#else
#define BINXML_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if BINXML_DEBUG_LEVEL >= 1
#define BINXML_LOG_FATAL(message) \
           DIAG_LOG_FATAL(BINXML_LOG_ID, message)

#else
#define BINXML_LOG_FATAL(message)
#endif

#endif      /* __INC_BINXML_DIAG__ */

