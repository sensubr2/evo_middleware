/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __INC_HNSM_LOG__
#define __INC_HNSM_LOG__

#include <stdio.h>


 /*!< \brief Macro to get file name */
#define HNSM_FILE_NAME __FILE__

 /*!< \brief Macro to get line number */
#define HNSM_LINE_NUMBER __LINE__

/*lint -e553*/

/*!< \brief Function name declarations only if debug is enabled */
#define HNSM_DEBUG_LEVEL 7
#if HNSM_DEBUG_LEVEL > 0
#define HNSM_FUNCTION_NAME                             hnsm_function_name
#define HNSM_DECLARE_FUNCTION(function)        char *hnsm_function_name = function; hnsm_function_name = hnsm_function_name
#else
#define HNSM_FUNCTION_NAME
#define HNSM_DECLARE_FUNCTION(function)
#endif

#if 0
#ifndef HNSM_LOG_TRACE
#define HNSM_LOG_TRACE(__X__)                           CORE_DBG(__X__)
#endif
#endif

/*! \brief Internal macros to increase readability. */
#define HNSM_TRACE_ENTRY                                (1)
#define HNSM_TRACE_EXIT                                   (2)
#define HNSM_TRACE_INFO                             HNSM_FILE_NAME, HNSM_LINE_NUMBER,HNSM_FUNCTION_NAME
#define HNSM_TRACE_INFO_FATAL                      CORE_SEVERITY_FATAL,HNSM_TRACE_INFO
#define HNSM_TRACE_INFO_CRITICAL                   CORE_SEVERITY_CRITICAL,HNSM_TRACE_INFO
#define HNSM_TRACE_INFO_WARN                       CORE_SEVERITY_WARNING,HNSM_TRACE_INFO
#define HNSM_TRACE_INFO_ERROR                      CORE_SEVERITY_CAUTION,HNSM_TRACE_INFO
#define HNSM_TRACE_INFO_INFO                       CORE_SEVERITY_NONE, HNSM_TRACE_INFO

/*!< \brief Log for function entry with param values. */
#if HNSM_DEBUG_LEVEL >= 11
#define HNSM_LOG_FN_ENTRY()  HNSM_LOG_TRACE((CORE_SEVERITY_ENTRY,HNSM_TRACE_INFO, "ENTRY"))
#else
#define HNSM_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit with return status. */
#if HNSM_DEBUG_LEVEL >= 10
#define HNSM_LOG_FN_EXIT() HNSM_LOG_TRACE((CORE_SEVERITY_EXIT,HNSM_TRACE_INFO, "EXIT"))
#else
#define HNSM_LOG_FN_EXIT()
#endif

#if HNSM_DEBUG_LEVEL >= 9
#define HNSM_LOG_TASK_INFO(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_TASK_INFO(message)
#endif

#if HNSM_DEBUG_LEVEL >= 8
#define HNSM_LOG_XML(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_XML(message)
#endif

/*!< \brief Log for function entry with param values. */
#if HNSM_DEBUG_LEVEL >= 7
#define HNSM_LOG_PARAMS(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if HNSM_DEBUG_LEVEL >= 6
#define HNSM_LOG_RETURN(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_RETURN(message)
#endif

/*!< \brief  Logs for reporting an event. */
#if HNSM_DEBUG_LEVEL >= 5
#define HNSM_LOG_EVENT(message)  HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if HNSM_DEBUG_LEVEL >= 4
#define HNSM_LOG_INFO(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_INFO(message)
#endif

/*!< \brief  Log for warning case. */
#if HNSM_DEBUG_LEVEL >= 3
#define HNSM_LOG_WARN(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if HNSM_DEBUG_LEVEL >= 2
#define HNSM_LOG_ERROR(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if HNSM_DEBUG_LEVEL >= 1
#define HNSM_LOG_FATAL(message) HNSM_LOG_TRACE(message)
#else
#define HNSM_LOG_FATAL(message)
#endif

#endif      /* __INC_HNSM_LOG__ */

