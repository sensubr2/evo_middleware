/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vwss_diag.h
 * Description : VWSS diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without referring to the handles explicitly.
 */

#ifndef VWSS_DIAG_H_INCLUDED
#define VWSS_DIAG_H_INCLUDED

#include "system_common.h"
#include "diag_common.h"
#include "diag_log.h"
#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#endif

/** @cond PRIVATE_API */

/** @defgroup VWSS_DIAG Diagnostic wrapper
 * @ingroup VWSS_COMMON
 *
 * The VWSS Diagnostics wrapper hides the DIAG global segment IDs from
 * the rest of the module.
 *
 * Note: If the client and server are in the same process, they will
 * share the DIAG segment.
 */

/** @addtogroup VWSS_DIAG
 * @{
 */
/** Initialise all DIAG segments */
SYSTEM_STATUS VWSS_InitialiseDiagnostics(void);

/** Close all DIAG segments */
SYSTEM_STATUS VWSS_UninitialiseDiagnostics(void);

#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#if (defined(__GNUC__) && (__GNUC__ >= 2)) || defined(__FUNCTION__)
/* __FUNCTION__ was common prior to C99. In particular some of the
 * older Microsoft and gcc compilers support it. */
#define __func__ (char*)__FUNCTION__
#else
#define __func__ "NULL_VWSS_FN"
#endif /* __FUNCTION__ not available */
#endif /* C99 not available */

/* The same for all segments. */
/*lint -esym(40,__func__) Don't complain about C99 use of __func__ */
#define VWSS_DECLARE_FN() DIAG_DECLARE_FUNCTION(__func__)

/* There needs to be a set of macros and a global for each segment. */

/* The segment IDs need to be global because the DIAG macros have to
 * expand in the calling functions to work */

/* The main VWSS Diag segment. */
extern DIAG_LOG_uiSegmentId_t g_vwss_dg_seg_id;

#define VWSS_LOG_MIL(msg) DIAG_LOG_MIL(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_INFO(msg) DIAG_LOG_INFO(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_WARN(msg) DIAG_LOG_WARN(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_ERROR(msg) DIAG_LOG_ERROR(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_FATAL(msg) DIAG_LOG_FATAL(g_vwss_dg_seg_id, msg)

#define VWSS_LOG_EVENT(msg) DIAG_LOG_EVENT(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_PARAMS(msg) DIAG_LOG_PARAMS(g_vwss_dg_seg_id, msg)
#define VWSS_LOG_RETURN(msg) DIAG_LOG_RETURN(g_vwss_dg_seg_id, msg)

#define VWSS_ASSERT(expr) DIAG_LOG_ASSERT(g_vwss_dg_seg_id, (expr))

/*lint -esym(40,__func__) Don't complain about C99 use of __func__ */
#define VWSS_LOG_FN_ENTRY()                      \
    DIAG_DECLARE_FUNCTION(__func__);            \
    DIAG_LOG_FN_ENTRY(g_vwss_dg_seg_id)
#define VWSS_LOG_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_vwss_dg_seg_id, (status))

/* Diag segment for detailed work on VWSS properties and objects. */
extern DIAG_LOG_uiSegmentId_t g_vwss_prop_dg_seg_id;

#define VWSS_PLOG_MIL(msg) DIAG_LOG_MIL(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_INFO(msg) DIAG_LOG_INFO(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_WARN(msg) DIAG_LOG_WARN(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_ERROR(msg) DIAG_LOG_ERROR(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_FATAL(msg) DIAG_LOG_FATAL(g_vwss_prop_dg_seg_id, msg)

#define VWSS_PLOG_EVENT(msg) DIAG_LOG_EVENT(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_PARAMS(msg) DIAG_LOG_PARAMS(g_vwss_prop_dg_seg_id, msg)
#define VWSS_PLOG_RETURN(msg) DIAG_LOG_RETURN(g_vwss_prop_dg_seg_id, msg)

#define VWSS_PROP_ASSERT(expr) DIAG_LOG_ASSERT(g_vwss_prop_dg_seg_id, (expr))

/*lint -esym(40,__func__) Don't complain about C99 use of __func__ */
#define VWSS_PLOG_FN_ENTRY()                      \
    DIAG_DECLARE_FUNCTION(__func__);            \
    DIAG_LOG_FN_ENTRY(g_vwss_prop_dg_seg_id)
#define VWSS_PLOG_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_vwss_prop_dg_seg_id, (status))

/** @} */

#ifdef IVP_VWS_DEBUG_WITH_PRINTF
#define VWSS_LOG_MIL(msg)          do { printf ("[VWSS]: :: %s:%s():%d: MIL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_INFO(msg)         do { printf ("[VWSS]: :: %s:%s():%d: INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_WARN(msg)         do { printf ("[VWSS]: :: %s:%s():%d: WARN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_ERROR(msg)        do { printf ("[VWSS]: :: %s:%s():%d: ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_FATAL(msg)        do { printf ("[VWSS]: :: %s:%s():%d: FATAL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_EVENT(msg)        do { printf ("[VWSS]: :: %s:%s():%d: EVENT: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_PARAMS(msg)       do { printf ("[VWSS]: :: %s:%s():%d: PARAM: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_RETURN(msg)       do { printf ("[VWSS]: :: %s:%s():%d: RETURN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)

#ifdef IVP_VWS_DEBUG_ENTEXIT
#define VWSS_LOG_FN_ENTRY() DIAG_DECLARE_FUNCTION(__func__)
#define VWSS_LOG_FN_EXIT(msg)      do { printf ("[VWSS]: :: %s:%s():%d: EXIT: ",__FILE__,__FUNCTION__,__LINE__);printf(" status: 0x%x",msg); printf("\n"); } while (0)
#endif

#endif

#ifdef IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF
#define VWSS_LOG_MIL(msg)      printf ("%u [V_MIL] %s():%d ",OSTimeGet(),__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#endif /* IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF */

#if defined (ENABLE_CMAF_LOGS) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
#define syslog_msg(fmt, args...)    syslog(LOG_INFO, "%u [V_MIL] %s():%d " fmt, OSTimeGet(),__FUNCTION__,__LINE__, ## args)
#ifdef ENABLE_CLOUD_LOGGING
#define VWSC_DIAG_LOG_MIL(msg)      if(CloudloggerClient_isLoggingEnabled()) {syslog_msg msg;}
#else
#define VWSS_LOG_MIL(msg)           syslog_msg msg;
#endif /* ENABLE_CLOUD_LOGGING */
#endif /* ENABLE_CMAF_LOGS || IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG */

/** @endcond */

#endif /* VWSS_DIAG_H_INCLUDED */
