/*
 * Copyright (c) NDS Limited Now part of Cisco: 2013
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
 * File :        aggregator_debug.h
 * Description : MG diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without referring to the handles explicitly.
 */

#ifndef _AGGREGATOR_DEBUG_H
#define _AGGREGATOR_DEBUG_H

#include "system_common.h"
#include "diag_log.h"
#include "magtype.h"

#ifdef __cplusplus
extern "C" {
#endif

extern DIAG_LOG_uiSegmentId_t g_aggr_seg_id;

#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#if (defined(__GNUC__) && (__GNUC__ >= 2)) || defined(__FUNCTION__)
/* __FUNCTION__ was common prior to C99. In particular some of the
 * older Microsoft and gcc compilers support it. */
#define __func__ __FUNCTION__
#else
#define __func__ "NULL_AGGR_FN"
#endif /* __FUNCTION__ not available */
#endif /* C99 not available */


#ifdef _WIN32
#define MAG_LOG_INFO(msg) printf("%s %d> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MAG_LOG_WARN(msg) printf("%s %d> <WRN> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MAG_LOG_ERROR(msg) printf("%s %d> <ERR> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MAG_LOG_FATAL(msg) printf("%s %d> <FTL> ",__FILE__,__LINE__); printf msg; printf("\n");

#define MAG_LOG_EVENT(msg) printf("%s %d> <EVT> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MAG_LOG_PARAMS(msg)
#define MAG_LOG_RETURN(msg) printf("%s %d> <RETURN> ",__FILE__,__LINE__); printf msg; printf("\n");

#define MAG_DECLARE_FN()

#define MAG_FN_ENTRY()

#define MAG_FN_EXIT(status)

#else

#define MAG_LOG_INFO(msg) DIAG_LOG_INFO(g_aggr_seg_id, msg)
#define MAG_LOG_WARN(msg) DIAG_LOG_WARN(g_aggr_seg_id, msg)
#define MAG_LOG_ERROR(msg) DIAG_LOG_ERROR(g_aggr_seg_id, msg)
#define MAG_LOG_FATAL(msg) DIAG_LOG_FATAL(g_aggr_seg_id, msg)

#define MAG_LOG_EVENT(msg) DIAG_LOG_EVENT(g_aggr_seg_id, msg)
#define MAG_LOG_PARAMS(msg) DIAG_LOG_PARAMS(g_aggr_seg_id, msg)
#define MAG_LOG_RETURN(msg) DIAG_LOG_RETURN(g_aggr_seg_id, msg)

#define MAG_DECLARE_FN() DIAG_DECLARE_FUNCTION((char *)__func__)

#define MAG_FN_ENTRY()                      \
    DIAG_DECLARE_FUNCTION(__func__);            \
    DIAG_LOG_FN_ENTRY(g_aggr_seg_id)

#define MAG_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_aggr_seg_id, (status))

#endif

MAG_STATUS Mag_Diag_Init(void);
MAG_STATUS Mag_Diag_Term(void);

#ifdef __cplusplus
};
#endif

#endif

