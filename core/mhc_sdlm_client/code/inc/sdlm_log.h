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
*  Project Name         : MHC SDLM Client
*  Task/Module Name     : MHC SDLM Client logging
*  File Name            : sdlm_log.h
*  Author               : Shiv Kedia
*  Originated           : 20/08/16
*
*  Description          : SDLM Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for SDLM component.
*
******************************************************************************/
#ifndef __INC_SDLM_DIAG__
#define __INC_SDLM_DIAG__

#include <stdio.h>
/* cmcf includes */
#include "diag_log.h"

extern uint32_t g_sdlm_cc_logging_id;

#define SDLM_LOG_ID    g_sdlm_cc_logging_id

/*!< \brief Macro to get file name */
#define SDLM_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define SDLM_LINE_NUMBER __LINE__

#ifndef SDLM_DEBUG_LEVEL
#define SDLM_DEBUG_LEVEL    (0)
#endif

//#define SDLM_DEBUG_LEVEL  9


/*!< \brief Function name declarations only if debug is enabled */
#if SDLM_DEBUG_LEVEL > 0
#define SDLM_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define SDLM_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define SDLM_INFO(id)                   (id),SDLM_FILE_NAME, \
                                        SDLM_FUNCTION_NAME, SDLM_LINE_NUMBER


#define SDLM_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define SDLM_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define SDLM_TRACE_INFO_FATAL(id)       SDLM_INFO(id), DIAG_TRACE_FATAL
#define SDLM_TRACE_INFO_ERROR(id)       SDLM_INFO(id), DIAG_TRACE_ERROR
#define SDLM_TRACE_INFO_WARN(id)        SDLM_INFO(id), DIAG_TRACE_WARN
#define SDLM_TRACE_INFO_INFO(id)        SDLM_INFO(id), DIAG_TRACE_INFO

/*!< \brief Log for function entry with param values. */
#if SDLM_DEBUG_LEVEL >= 9
#define SDLM_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(SDLM_LOG_ID, message)
#else
#define SDLM_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if SDLM_DEBUG_LEVEL >= 8
#define SDLM_LOG_RETURN(message) \
           DIAG_LOG_RETURN(SDLM_LOG_ID, message)
#else
#define SDLM_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if SDLM_DEBUG_LEVEL >= 7
#define SDLM_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(SDLM_LOG_ID)
#else
#define SDLM_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if SDLM_DEBUG_LEVEL >= 6
#define SDLM_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(SDLM_LOG_ID, status)
#else
#define SDLM_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event and memory. */
#if SDLM_DEBUG_LEVEL >= 5
#define SDLM_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(SDLM_LOG_ID, message)

#define SDLM_LOG_MEM_INFO(message)  \
            DIAG_LOG_EVENT(SDLM_LOG_ID, message)
#define SDLM_LOG_APP(message)  \
            DIAG_LOG_EVENT(SDLM_LOG_ID, message)

#else
#define SDLM_LOG_EVENT(message)
#define SDLM_LOG_MEM_INFO(message)
#define SDLM_LOG_APP(message)
#endif

/*!< \brief  Normal Log messages. */
#if SDLM_DEBUG_LEVEL >= 4
#define SDLM_LOG_INFO(message) \
            DIAG_LOG_INFO(SDLM_LOG_ID, message)
#else
#define SDLM_LOG_INFO(message)
#endif

/*!< \brief  Log for warning case. */
#if SDLM_DEBUG_LEVEL >= 3
#define SDLM_LOG_WARN(message) \
            DIAG_LOG_WARN(SDLM_LOG_ID, message)

#else
#define SDLM_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if SDLM_DEBUG_LEVEL >= 2
#define SDLM_LOG_ERROR(message) \
           DIAG_LOG_ERROR(SDLM_LOG_ID, message)

#else
#define SDLM_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if SDLM_DEBUG_LEVEL >= 1
#define SDLM_LOG_FATAL(message) \
           DIAG_LOG_FATAL(SDLM_LOG_ID, message)
#else
#define SDLM_LOG_FATAL(message)
#endif

#define SDLM_DBG_ENTER(x)
#define SDLM_DBG_EXIT(x)

#endif      /* __INC_SDLM_DIAG__ */

