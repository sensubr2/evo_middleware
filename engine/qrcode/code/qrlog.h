/*****************************************************************************
*  Copyright (c) 2014  : Cisco
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : QRCode
*  Task/Module Name     : QR Diag
*  File Name            : QRlog.h
*  Author               : sajashok
*  Originated           : 31/01/2018
*
*  Description          : QR Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for QR component.
*
******************************************************************************/
#ifndef __INC_QR_DIAG__
#define __INC_QR_DIAG__

#ifdef __cplusplus
extern "C" {
#endif

/*!< \brief Macro to get file name */
#define QR_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define QR_LINE_NUMBER __LINE__

#define QR_FUNC_NAME __func__


/*!< \brief Internal macro to increase readability. */
#define QR_INFO(params)                   QR_INFO_HDR(params)

/**
 * \brief Following trace levels are used by QR.
 *
 */
#define QR_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define QR_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define QR_TRACE_INFO_FATAL(id)       QR_INFO(id), DIAG_TRACE_FATAL
#define QR_TRACE_INFO_ERROR(id)       QR_INFO(id), DIAG_TRACE_ERROR
#define QR_TRACE_INFO_WARN(id)        QR_INFO(id), DIAG_TRACE_WARN
#define QR_TRACE_INFO_INFO(id)        QR_INFO(id), DIAG_TRACE_INFO


/*!< \brief Log for function entry with param values. */
#if QR_DEBUG_LEVEL >= 9
#define QR_LOG_PARAMS(message) \
          printf("[PARAM %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER);  printf message; printf("\n")
#else
#define QR_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if QR_DEBUG_LEVEL >= 8
#define QR_LOG_RETURN(message) \
          printf("[RETURN %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER); printf message; printf("\n")
#else
#define QR_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if QR_DEBUG_LEVEL >= 7
#define QR_LOG_FN_ENTRY(message) \
          printf("[FN_ENTRY %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER);  printf message; printf("\n")
#else
#define QR_LOG_FN_ENTRY(message)
#endif

/*!< \brief Logs for function exit */
#if QR_DEBUG_LEVEL >= 6
#define QR_LOG_FN_EXIT(message) \
          printf("[FN_EXIT %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER);  printf message; printf("\n")
#else
#define QR_LOG_FN_EXIT(message)
#endif

/*!< \brief  Logs for reporting an event. */
#if QR_DEBUG_LEVEL >= 5
#define QR_LOG_EVENT(message)  \
           printf("[EVENT %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER); printf message; printf("\n")

#else
#define QR_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if QR_DEBUG_LEVEL >= 4
#define QR_LOG_INFO(message) \
    printf("[INFO %s-%s-%d] ",QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER); printf message; printf("\n")
#else
#define QR_LOG_INFO(message)
#endif

/*!< \brief  Log for warning case. */
#if QR_DEBUG_LEVEL >= 3
#define QR_LOG_WARN(message) \
           printf("[WARN %s-%s-%d] "QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER); printf message; printf("\n")

#else
#define QR_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if QR_DEBUG_LEVEL >= 2
#define QR_LOG_ERROR(message) \
          printf("[ERR %s-%s-%d] "QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER); printf message; printf("\n")

#else
#define QR_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if QR_DEBUG_LEVEL >= 1
#define QR_LOG_FATAL(message) \
         printf("[FATAL %s-%s-%d] "QR_FILE_NAME,QR_FUNC_NAME,QR_LINE_NUMBER);  printf message; printf("\n")

#else
#define QR_LOG_FATAL(message)
#endif

#ifdef __cplusplus
}
#endif

#endif      /* __INC_QR_DIAG__ */

