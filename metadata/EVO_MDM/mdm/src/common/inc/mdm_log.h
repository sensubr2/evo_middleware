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
*  Project Name         : MDM
*  Task/Module Name     : MDM
*  File Name            : mdm_log.h
*  Author               : Pooja S
*  Originated           : 15/06/10
*
*  Description          : MDM Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for MDM component.
*
******************************************************************************/
#ifndef __INC_MDM_DIAG__
#define __INC_MDM_DIAG__

extern uint32_t g_mdm_logging_id;

#define MDM_LOG_ID g_mdm_logging_id

/*!< \brief Macro to get file name */
#define MDM_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define MDM_LINE_NUMBER __LINE__

#ifndef MDM_DEBUG_LEVEL
#define MDM_DEBUG_LEVEL    (9)
#endif

/*!< \brief Function name declarations only if debug is enabled */
#if MDM_DEBUG_LEVEL > 0
#define MDM_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define MDM_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define MDM_INFO(id)                   id,MDM_FILE_NAME, \
                                        MDM_FUNCTION_NAME, MDM_LINE_NUMBER

/**
 * \brief Following trace levels are used by MDM.
 *
 */
#define MDM_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define MDM_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define MDM_TRACE_INFO_FATAL(id)       MDM_INFO(id), DIAG_TRACE_FATAL
#define MDM_TRACE_INFO_ERROR(id)       MDM_INFO(id), DIAG_TRACE_ERROR
#define MDM_TRACE_INFO_WARN(id)        MDM_INFO(id), DIAG_TRACE_WARN
#define MDM_TRACE_INFO_INFO(id)        MDM_INFO(id), DIAG_TRACE_INFO


/*!< \brief Log for function entry with param values. */
#if MDM_DEBUG_LEVEL >= 9
#define MDM_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(MDM_LOG_ID, message)
#else
#define MDM_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if MDM_DEBUG_LEVEL >= 8
#define MDM_LOG_RETURN(message) \
           DIAG_LOG_RETURN(MDM_LOG_ID, message)
#else
#define MDM_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if MDM_DEBUG_LEVEL >= 7
#define MDM_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(MDM_LOG_ID)
#else
#define MDM_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if MDM_DEBUG_LEVEL >= 6
#define MDM_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(MDM_LOG_ID, status)
#else
#define MDM_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if MDM_DEBUG_LEVEL >= 5
#define MDM_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(MDM_LOG_ID, message)

#else
#define MDM_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if MDM_DEBUG_LEVEL >= 4
#define MDM_LOG_INFO1(message) \
            DIAG_LOG_INFO(MDM_LOG_ID, message)
#else
#define MDM_LOG_INFO1(message)
#endif

/*!< \brief  Log for warning case. */
#if MDM_DEBUG_LEVEL >= 3
#define MDM_LOG_WARN(message) \
            DIAG_LOG_WARN(MDM_LOG_ID, message)

#else
#define MDM_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if MDM_DEBUG_LEVEL >= 2
#define MDM_LOG_ERROR(message) \
           DIAG_LOG_ERROR(MDM_LOG_ID, message)

#else
#define MDM_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if MDM_DEBUG_LEVEL >= 1
#define MDM_LOG_FATAL(message) \
           DIAG_LOG_FATAL(MDM_LOG_ID, message)

#else
#define MDM_LOG_FATAL(message)
#endif

#endif      /* __INC_MDM_DIAG__ */

