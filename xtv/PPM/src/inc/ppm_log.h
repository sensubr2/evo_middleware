/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : PPM
*  Task/Module Name     : PPM
*  File Name            : ppm_log.h
*  Author               : Shrinivas Kamath
*  Originated           : 8/02/13
*
*  Description          : PPM Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for PPM component.
*
******************************************************************************/
#ifndef __INC_PPM_LOG__
#define __INC_PPM_LOG__

#include <stdio.h>

extern uint32_t g_ppm_diag_segId;

#define PPM_LOG_ID g_ppm_diag_segId

/*!< \brief Macro to get file name */
#define PPM_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define PPM_LINE_NUMBER __LINE__

#ifndef PPM_DEBUG_LEVEL
#define PPM_DEBUG_LEVEL    (0)
#endif

/*!< \brief Function name declarations only if debug is enabled */
#if PPM_DEBUG_LEVEL > 0
#define PPM_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define PPM_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define PPM_INFO(id)                   id,PPM_FILE_NAME, \
                                        PPM_FUNCTION_NAME, PPM_LINE_NUMBER

/**
 * \brief Following trace levels are used by PPM.
 *
 */
#define PPM_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define PPM_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define PPM_TRACE_INFO_FATAL(id)       PPM_INFO(id), DIAG_TRACE_FATAL
#define PPM_TRACE_INFO_ERROR(id)       PPM_INFO(id), DIAG_TRACE_ERROR
#define PPM_TRACE_INFO_WARN(id)        PPM_INFO(id), DIAG_TRACE_WARN
#define PPM_TRACE_INFO_INFO(id)        PPM_INFO(id), DIAG_TRACE_INFO


/*!< \brief Log for function entry with param values. */
#if PPM_DEBUG_LEVEL >= 9
#define PPM_LOG_PARAMS(message) \
            printf("== params : %s() ",DIAG_function_name); printf message; printf("\n")
            //DIAG_LOG_PARAMS(PPM_LOG_ID, message)
#else
#define PPM_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if PPM_DEBUG_LEVEL >= 8
#define PPM_LOG_RETURN(message) \
           printf("<< %s() ",DIAG_function_name); printf message; printf("\n")
           //DIAG_LOG_RETURN(PPM_LOG_ID, message)
#else
#define PPM_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if PPM_DEBUG_LEVEL >= 7
#define PPM_LOG_FN_ENTRY() \
            printf(">> %s\n", DIAG_function_name)
            //DIAG_LOG_FN_ENTRY(PPM_LOG_ID)
#else
#define PPM_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if PPM_DEBUG_LEVEL >= 6
#define PPM_LOG_FN_EXIT(status) \
            printf("<< %s() : status = %x\n", DIAG_function_name, status)
            //DIAG_LOG_FN_EXIT(PPM_LOG_ID, status)
#else
#define PPM_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if PPM_DEBUG_LEVEL >= 5
#define PPM_LOG_EVENT(message)  \
            printf("== event : %s() ",DIAG_function_name); printf message; printf("\n")
            //DIAG_LOG_EVENT(PPM_LOG_ID, message)

#else
#define PPM_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if PPM_DEBUG_LEVEL >= 4
#define PPM_LOG_INFO(message) \
            printf("== info : %s() ",DIAG_function_name); printf message; printf("\n")
            //DIAG_LOG_INFO(PPM_LOG_ID, message)
#else
#define PPM_LOG_INFO(message)
#endif

/*!< \brief  Log for warning case. */
#if PPM_DEBUG_LEVEL >= 3
#define PPM_LOG_WARN(message) \
            printf("== warn : %s() ",DIAG_function_name); printf message; printf("\n")
            //DIAG_LOG_WARN(PPM_LOG_ID, message)

#else
#define PPM_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if PPM_DEBUG_LEVEL >= 2
#define PPM_LOG_ERROR(message) \
            printf("XX err : %s() ",DIAG_function_name); printf message; printf("\n")
           //printf("err : %s() %s\n", DIAG_function_name, message)
           //DIAG_LOG_ERROR(PPM_LOG_ID, message)

#else
#define PPM_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if PPM_DEBUG_LEVEL >= 1
#define PPM_LOG_FATAL(message) \
           printf("== fatal : %s() ",DIAG_function_name); printf message; printf("\n")
           //DIAG_LOG_FATAL(PPM_LOG_ID, message)
#else
#define PPM_LOG_FATAL(message)
#endif

#define PPM_DBG_ENTER(x)
#define PPM_DBG_EXIT(x)

#endif      /* __INC_PPM_DIAG__ */
