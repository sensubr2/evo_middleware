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
*  Project Name         : MHSI
*  Task/Module Name     : MHSI
*  File Name            : mhsi_log.h
*  Author               : Sairam G
*  Originated           : 15/06/10
*
*  Description          : MHSI Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for MHSI component.
*
******************************************************************************/
#ifndef __INC_MHSI_DIAG__
#define __INC_MHSI_DIAG__

extern uint32_t g_mhsi_cc_logging_id;
extern uint32_t g_mhsi_qc_logging_id;

#define MHSI_LOG_ID    g_mhsi_cc_logging_id

#define MHSI_QC_LOG_ID g_mhsi_qc_logging_id

/*!< \brief Macro to get file name */
#define MHSI_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
#define MHSI_LINE_NUMBER __LINE__

#ifndef MHSI_DEBUG_LEVEL
#define MHSI_DEBUG_LEVEL    (0)
#endif

#ifndef MHSI_QC_DEBUG_LEVEL
#define MHSI_QC_DEBUG_LEVEL    (0)
#endif

/*!< \brief Function name declarations only if debug is enabled */
#if MHSI_DEBUG_LEVEL > 0
#define MHSI_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define MHSI_DECLARE_FUNCTION(function)
#endif

/*!< \brief Internal macro to increase readability. */
#define MHSI_INFO(id)                   (id),MHSI_FILE_NAME, \
                                        MHSI_FUNCTION_NAME, MHSI_LINE_NUMBER

/**
 * \brief Following trace levels are used by MHSI.
 *
 */

#define MHSI_TRACE_FN_ENTRY             (DIAG_TRACE_FN_ENTRY)
#define MHSI_TRACE_FN_EXIT              (DIAG_TRACE_FN_EXIT)
#define MHSI_TRACE_INFO_FATAL(id)       MHSI_INFO(id), DIAG_TRACE_FATAL
#define MHSI_TRACE_INFO_ERROR(id)       MHSI_INFO(id), DIAG_TRACE_ERROR
#define MHSI_TRACE_INFO_WARN(id)        MHSI_INFO(id), DIAG_TRACE_WARN
#define MHSI_TRACE_INFO_INFO(id)        MHSI_INFO(id), DIAG_TRACE_INFO
#define MHSI_TRACE_INFO_EVENT(id)       MHSI_INFO(id), DIAG_TRACE_EVENT
#define MHSI_TRACE_INFO_RETURN(id)      MHSI_INFO(id), DIAG_TRACE_RETURN
#define MHSI_TRACE_INFO_PARAMS(id)      MHSI_INFO(id), DIAG_TRACE_PARAMS

/*!< \brief Log for function entry with param values. */
#if MHSI_DEBUG_LEVEL >= 11
#define MHSI_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if MHSI_DEBUG_LEVEL >= 10
#define MHSI_LOG_RETURN(message) \
           DIAG_LOG_RETURN(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if MHSI_DEBUG_LEVEL >= 9
#define MHSI_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(MHSI_LOG_ID)
#else
#define MHSI_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if MHSI_DEBUG_LEVEL >= 8
#define MHSI_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(MHSI_LOG_ID, status)
#else
#define MHSI_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if MHSI_DEBUG_LEVEL >= 7
#define MHSI_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(MHSI_LOG_ID, message)

#else
#define MHSI_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_DEBUG_LEVEL >= 6
#define MHSI_LOG_INFO3(message) \
            DIAG_LOG_INFO(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_INFO3(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_DEBUG_LEVEL >= 5
#define MHSI_LOG_INFO2(message) \
            DIAG_LOG_INFO(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_INFO2(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_DEBUG_LEVEL >= 4
#define MHSI_LOG_INFO1(message) \
            DIAG_LOG_INFO(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_INFO1(message)
#endif

/*!< \brief  Log for warning case. */
#if MHSI_DEBUG_LEVEL >= 3
#define MHSI_LOG_WARN(message) \
            DIAG_LOG_WARN(MHSI_LOG_ID, message)
#define MHSI_LOG_MIL(message) \
           DIAG_LOG_MIL(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if MHSI_DEBUG_LEVEL >= 2
#define MHSI_LOG_ERROR(message) \
           DIAG_LOG_ERROR(MHSI_LOG_ID, message)
#else
#define MHSI_LOG_ERROR(message)
#define MHSI_LOG_MIL(message)
#endif

/*!< \brief  Log for deadly case. */
#if MHSI_DEBUG_LEVEL >= 1
#define MHSI_LOG_FATAL(message) \
           DIAG_LOG_FATAL(MHSI_LOG_ID, message)

#else
#define MHSI_LOG_FATAL(message)
#endif

/******************************************************************************/
/*              QC Debug Logs                                                 */
/******************************************************************************/
/*!< \brief Function name declarations only if debug is enabled */
#if MHSI_QC_DEBUG_LEVEL > 0
#define MHSI_QC_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define MHSI_QC_DECLARE_FUNCTION(function)
#endif

/*!< \brief Log for function entry with param values. */
#if MHSI_QC_DEBUG_LEVEL >= 11
#define MHSI_QC_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(MHSI_QC_LOG_ID, message)
#else
#define MHSI_QC_LOG_PARAMS(message)
#endif

/*!< \brief Logs for function exit with return status. */
#if MHSI_QC_DEBUG_LEVEL >= 10
#define MHSI_QC_LOG_RETURN(message) \
           DIAG_LOG_RETURN(MHSI_QC_LOG_ID, message)
#else
#define MHSI_QC_LOG_RETURN(message)
#endif

/*!< \brief Log for function entry. */
#if MHSI_QC_DEBUG_LEVEL >= 9
#define MHSI_QC_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(MHSI_QC_LOG_ID)
#else
#define MHSI_QC_LOG_FN_ENTRY()
#endif

/*!< \brief Logs for function exit */
#if MHSI_QC_DEBUG_LEVEL >= 8
#define MHSI_QC_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(MHSI_QC_LOG_ID, status)
#else
#define MHSI_QC_LOG_FN_EXIT(status)
#endif

/*!< \brief  Logs for reporting an event. */
#if MHSI_QC_DEBUG_LEVEL >= 7
#define MHSI_QC_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(MHSI_QC_LOG_ID, message)

#else
#define MHSI_QC_LOG_EVENT(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_QC_DEBUG_LEVEL >= 6
#define MHSI_QC_LOG_INFO3(message) \
            DIAG_LOG_INFO(MHSI_QC_LOG_ID, message)
#else
#define MHSI_QC_LOG_INFO3(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_QC_DEBUG_LEVEL >= 5
#define MHSI_QC_LOG_INFO2(message) \
            DIAG_LOG_INFO(MHSI_QC_LOG_ID, message)
#else
#define MHSI_QC_LOG_INFO2(message)
#endif

/*!< \brief  Normal Log messages. */
#if MHSI_QC_DEBUG_LEVEL >= 4
#define MHSI_QC_LOG_INFO1(message) \
            DIAG_LOG_INFO(MHSI_QC_LOG_ID, message)
#else
#define MHSI_QC_LOG_INFO1(message)
#endif

/*!< \brief  Log for warning case. */
#if MHSI_QC_DEBUG_LEVEL >= 3
#define MHSI_QC_LOG_WARN(message) \
            DIAG_LOG_WARN(MHSI_QC_LOG_ID, message)

#else
#define MHSI_QC_LOG_WARN(message)
#endif

/*!< \brief  Logs for vital case. */
#if MHSI_QC_DEBUG_LEVEL >= 2
#define MHSI_QC_LOG_ERROR(message) \
           DIAG_LOG_ERROR(MHSI_QC_LOG_ID, message)

#else
#define MHSI_QC_LOG_ERROR(message)
#endif

/*!< \brief  Log for deadly case. */
#if MHSI_QC_DEBUG_LEVEL >= 1
#define MHSI_QC_LOG_FATAL(message) \
           DIAG_LOG_FATAL(MHSI_QC_LOG_ID, message)

#else
#define MHSI_QC_LOG_FATAL(message)
#endif

/*!< \brief  support for CDBG tool for enhanced logging */
#ifdef _CDBG_SUPPORT_
#include "cdbg_fusion_map_logs.h"
#endif

#ifdef IVP_MHSI_DEBUG_WITH_PRINTF
#define MHSI_LOG_EVENT(message)  printf ("[MHSI]: :: %s:%s():%d: EVT: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_INFO3(message) printf ("[MHSI]: :: %s:%s():%d: INF3: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_INFO2(message) printf ("[MHSI]: :: %s:%s():%d: INF2: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_INFO1(message) printf ("[MHSI]: :: %s:%s():%d: INF1: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_WARN(message) printf ("[MHSI]: :: %s:%s():%d: WRN: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_ERROR(message) printf ("[MHSI]: :: %s:%s():%d: ERR: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_MIL(message) printf ("[MHSI]: :: %s:%s():%d: MIL: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_FATAL(message) printf ("[MHSI]: :: %s:%s():%d: FTL: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_LOG_PARAMS(message)  printf ("[MHSI]: :: %s:%s():%d: PRMS: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");

#ifdef IVP_MHSI_DEBUG_ENTEXIT
#define MHSI_LOG_FN_ENTRY() printf ("[MHSI]: :: %s:%s():%d: FN_ENT: \n",__FILE__,__FUNCTION__,__LINE__);
#define MHSI_LOG_FN_EXIT(status) printf ("[MHSI]: :: %s:%s():%d: [%d] FN_EXT: \n",__FILE__,__FUNCTION__,__LINE__, status);
#endif
#endif

#ifdef IVP_MHSI_QC_DEBUG_WITH_PRINTF
#define MHSI_QC_LOG_EVENT(message)  printf ("[MHSI_QC]: :: %s:%s():%d: EVT: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_INFO3(message) printf ("[MHSI_QC]: :: %s:%s():%d: INF3: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_INFO2(message) printf ("[MHSI_QC]: :: %s:%s():%d: INF2: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_INFO1(message) printf ("[MHSI_QC]: :: %s:%s():%d: INF1: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_WARN(message) printf ("[MHSI_QC]: :: %s:%s():%d: WRN: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_ERROR(message) printf ("[MHSI_QC]: :: %s:%s():%d: ERR: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_MIL(message) printf ("[MHSI_QC]: :: %s:%s():%d: MIL: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_FATAL(message) printf ("[MHSI_QC]: :: %s:%s():%d: FTL: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");
#define MHSI_QC_LOG_PARAMS(message)  printf ("[MHSI_QC]: :: %s:%s():%d: PRMS: ",__FILE__,__FUNCTION__,__LINE__); printf message; printf("\n");

#ifdef IVP_MHSI_QC_DEBUG_ENTEXIT
#define MHSI_QC_LOG_FN_ENTRY() printf ("[MHSI_QC]: :: %s:%s():%d: FN_ENT: \n",__FILE__,__FUNCTION__,__LINE__);
#define MHSI_QC_LOG_FN_EXIT(status) printf ("[MHSI_QC]: :: %s:%s():%d: [%d] FN_EXT: \n",__FILE__,__FUNCTION__,__LINE__, status);
#endif
#endif

#endif      /* __INC_MHSI_DIAG__ */


