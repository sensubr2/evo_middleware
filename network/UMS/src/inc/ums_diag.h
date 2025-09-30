/*
 * Copyright (c) NDS Limited 2011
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
 * File :        ums_diag.h
 * Description : UMS diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without referring to the handles explicitly.
 */

#ifndef UMS_DIAG_H_INCLUDED
#define UMS_DIAG_H_INCLUDED

#include "system_common.h"
#include "diag_common.h"
#include "diag_log.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_DIAG Diagnostic wrapper
 * @ingroup UMS_COMMON
 *
 * The UMS Diagnostics wrapper hides the DIAG global segment IDs from
 * the rest of the module.
 *
 * Note: If the client and server are in the same process, they will
 * share the DIAG segment.
 */

/** @addtogroup UMS_DIAG
 * @{
 */

/** Initialise all DIAG segments */
SYSTEM_STATUS UMS_InitialiseDiagnostics(void);

/** Close all DIAG segments */
SYSTEM_STATUS UMS_UninitialiseDiagnostics(void);

/* You would need a set of macros and a global for each segment. For
 * now there shall be only one. */

/* The segment IDs need to be global because the DIAG macros have to
 * expand in the calling functions to work */
extern DIAG_LOG_uiSegmentId_t g_ums_dg_seg_id;

#ifdef UMS_DEBUG_PRINTF_SUPPORTED
//#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
//#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
//#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif

#define UMS_LOG_INFO(msg) DIAG_LOG_INFO(g_ums_dg_seg_id, msg)
#define UMS_LOG_WARN(msg) DIAG_LOG_WARN(g_ums_dg_seg_id, msg)
#define UMS_LOG_ERROR(msg) DIAG_LOG_ERROR(g_ums_dg_seg_id, msg)
#define UMS_LOG_FATAL(msg) DIAG_LOG_FATAL(g_ums_dg_seg_id, msg)

#define UMS_LOG_EVENT(msg) DIAG_LOG_EVENT(g_ums_dg_seg_id, msg)
#define UMS_LOG_PARAMS(msg) DIAG_LOG_PARAMS(g_ums_dg_seg_id, msg)
#define UMS_LOG_RETURN(msg) DIAG_LOG_RETURN(g_ums_dg_seg_id, msg)

#define UMS_ASSERT(expr) DIAG_LOG_ASSERT(g_ums_dg_seg_id, (expr))

/* To be use when extra trace is needed for debug builds */
#ifdef UMS_EXTRA_DEBUG
#define UMS_LOG_DBG(msg) DIAG_LOG_INFO(g_ums_dg_seg_id, msg)
#else
#define UMS_LOG_DBG(msg)
#endif

#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#if (defined(__GNUC__) && (__GNUC__ >= 2)) || defined(__FUNCTION__)
/* __FUNCTION__ was common prior to C99. In particular some of the
 * older Microsoft and gcc compilers support it. */
#define __func__ __FUNCTION__
#else
#define __func__ "NULL_UMS_FN"
#endif /* __FUNCTION__ not available */
#endif /* C99 not available */

/*lint -esym(40,__func__) Don't complain about C99 use of __func__ */
#define UMS_DECLARE_FN() DIAG_DECLARE_FUNCTION(__func__)
#define UMS_LOG_FN_ENTRY()                      \
    DIAG_DECLARE_FUNCTION(__func__);            \
    DIAG_LOG_FN_ENTRY(g_ums_dg_seg_id)
#define UMS_LOG_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_ums_dg_seg_id, (status))

/** @} */

/** @endcond */

#endif /* UMS_DIAG_H_INCLUDED */
