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
 * File :        ma_db_diag.h
 * Description : MA DB diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without referring to the handles explicitly.
 */

#ifndef MA_DB_DIAG_H_INCLUDED
#define MA_DB_DIAG_H_INCLUDED

#include "diag_log.h"

extern DIAG_LOG_uiSegmentId_t g_ma_db_seg_id;

#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#if (defined(__GNUC__) && (__GNUC__ >= 2)) || defined(__FUNCTION__)
/* __FUNCTION__ was common prior to C99. In particular some of the
 * older Microsoft and gcc compilers support it. */
#define __func__ __FUNCTION__
#else
#define __func__ "NULL_MADB_FN"
#endif /* __FUNCTION__ not available */
#endif /* C99 not available */


#ifdef WIN32
#define MA_DB_LOG_INFO(msg) printf("%s %d> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MA_DB_LOG_WARN(msg) printf("%s %d> <WRN> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MA_DB_LOG_ERROR(msg) printf("%s %d> <ERR> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MA_DB_LOG_FATAL(msg) printf("%s %d> <FTL> ",__FILE__,__LINE__); printf msg; printf("\n");

#define MA_DB_LOG_EVENT(msg) printf("%s %d> <EVT> ",__FILE__,__LINE__); printf msg; printf("\n");
#define MA_DB_LOG_PARAMS(msg)
#define MA_DB_LOG_RETURN(msg) printf("%s %d> <RETURN> ",__FILE__,__LINE__); printf msg; printf("\n");

#define MA_DB_DECLARE_FN()

#define MA_DB_FN_ENTRY() printf("%s ENTRY\n", __FUNCTION__);

#define MA_DB_FN_EXIT(status) printf("%s EXIT status[0x%X]\n",__FUNCTION__,status);

#else
#define MA_DB_LOG_INFO(msg) DIAG_LOG_INFO(g_ma_db_seg_id, msg)
#define MA_DB_LOG_WARN(msg) DIAG_LOG_WARN(g_ma_db_seg_id, msg)
#define MA_DB_LOG_ERROR(msg) DIAG_LOG_ERROR(g_ma_db_seg_id, msg)
#define MA_DB_LOG_FATAL(msg) DIAG_LOG_FATAL(g_ma_db_seg_id, msg)

#define MA_DB_LOG_EVENT(msg) DIAG_LOG_EVENT(g_ma_db_seg_id, msg)
#define MA_DB_LOG_PARAMS(msg) DIAG_LOG_PARAMS(g_ma_db_seg_id, msg)
#define MA_DB_LOG_RETURN(msg) DIAG_LOG_RETURN(g_ma_db_seg_id, msg)

#define MA_DB_DECLARE_FN() DIAG_DECLARE_FUNCTION(__func__)

#define MA_DB_FN_ENTRY()                      \
    DIAG_DECLARE_FUNCTION(__func__);            \
    DIAG_LOG_FN_ENTRY(g_ma_db_seg_id)

#define MA_DB_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_ma_db_seg_id, (status))

#endif

#ifdef MA_DB_ENABLE_SQL_QUERY_PRINTS
#define MA_DB_LOG_SQL_STRING(msg) printf msg; printf("\n");
#else
#define MA_DB_LOG_SQL_STRING(msg)
#endif

#endif

