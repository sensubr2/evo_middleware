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
*  Project Name         : EMD
*  Task/Module Name     : EMD
*  File Name            : service_log.h
*  Author               : D.G. Patel
*  Originated           : 19-Nov-2013
*
*  Description          : Service Log Header file which maps all the debugs to CMCF
*                         traces. This avoids dependency on CMCF DIAG to enable
*                         logs for service component.
*
******************************************************************************/
#ifndef _DB_LOG_H_
#define _DB_LOG_H_

#include "diag_log.h"

/* Diag component name */
#define DB_COMP_NAME           ("DP_DB")

extern DIAG_LOG_uiSegmentId_t   g_db_logging_id;

#ifndef DB_DEBUG_LEVEL
#define DB_DEBUG_LEVEL     (0)
#endif

#if DB_DEBUG_LEVEL > 0
#define DB_DECLARE_FUNCTION(function)  DIAG_DECLARE_FUNCTION(function)
#else
#define DB_DECLARE_FUNCTION(function)
#endif

#if DB_DEBUG_LEVEL >= 11
#define DB_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_db_logging_id, message)
#else
#define DB_LOG_PARAMS(message)
#endif

#if DB_DEBUG_LEVEL >= 10
#define DB_LOG(message) \
           DIAG_LOG_RETURN(g_db_logging_id, message)
#else
#define DB_LOG(message)
#endif

#if DB_DEBUG_LEVEL >= 9
#define DB_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_db_logging_id)
#else
#define DB_LOG_FN_ENTRY()
#endif

#if DB_DEBUG_LEVEL >= 8
#define DB_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_db_logging_id, status)
#else
#define DB_LOG_FN_EXIT(status)
#endif

#if DB_DEBUG_LEVEL >= 7
#define DB_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_db_logging_id, message)

#else
#define DB_LOG_EVENT(message)
#endif

#if DB_DEBUG_LEVEL >= 6
#define DB_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_db_logging_id, message)
#else
#define DB_LOG_INFO3(message)
#endif

#if DB_DEBUG_LEVEL >= 5
#define DB_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_db_logging_id, message)
#else
#define DB_LOG_INFO2(message)
#endif

#if DB_DEBUG_LEVEL >= 4
#define DB_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_db_logging_id, message)
#else
#define DB_LOG_INFO1(message)
#endif

#if DB_DEBUG_LEVEL >= 3
#define DB_LOG_WARN(message) \
            DIAG_LOG_WARN(g_db_logging_id, message)
#define DB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_db_logging_id, message)
#else
#define DB_LOG_WARN(message)
#endif

#if DB_DEBUG_LEVEL >= 2
#define DB_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_db_logging_id, message)
#define DB_LOG_MIL(message) \
           DIAG_LOG_MIL(g_db_logging_id, message)
#else
#define DB_LOG_ERROR(message)
#define DB_LOG_MIL(message)
#endif

#if DB_DEBUG_LEVEL >= 1
#define DB_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_db_logging_id, message)
#else
#define DB_LOG_FATAL(message)
#endif

#ifdef IVP_DP_DEBUG_WITH_PRINTF
#define DB_LOG_EVENT(msg)           do { printf ("[DP]:: %s:%s():%d: EVENT: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_INFO3(msg)           do { printf ("[DP]:: %s:%s():%d: INFO3: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_INFO2(msg)           do { printf ("[DP]:: %s:%s():%d: INFO2: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_INFO1(msg)           do { printf ("[DP]:: %s:%s():%d: INFO1: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_ERROR(msg)           do { printf ("[DP]:: %s:%s():%d: ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_FATAL(msg)           do { printf ("[DP]:: %s:%s():%d: FATAL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_WARN(msg)            do { printf ("[DP]:: %s:%s():%d: WARN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG(msg)                 do { printf ("[DP]:: %s:%s():%d: LOG: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define DB_LOG_PARAMS(msg)          do { printf ("[DP]:: %s:%s():%d: PARAMS: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#endif /* IVP_DP_DEBUG_WITH_PRINTF */
#endif /* _DB_LOG_H_ */

