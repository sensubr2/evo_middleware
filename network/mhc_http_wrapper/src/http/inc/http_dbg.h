/*
 * Copyright (c) NDS Limited 2006
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/*
** Component	   : HTTP
** Interface	   : http_dbg.h
** Creation		   : 11 Jan 2007
** Author  		   : Jerome DUBOST
** Description  : Exported functions for debug management
*/


#ifndef _HTTP_DBG_
#define _HTTP_DBG_

#if defined (DEBUG) && !defined (HTTP_TEST)
#include <assert.h>
#endif

#if defined (DEBUG) || defined (RELEASE_DBG)
#ifdef _USE_DIAG
#include <diag_log.h>
#include <diag_config.h>

DIAG_LOG_uiSegmentId_t newDiagSegment(const char * name);

extern DIAG_LOG_uiSegmentId_t httpDiagHandlerId;
extern DIAG_LOG_uiSegmentId_t libcurlDiagHandlerId;
extern DIAG_LOG_uiSegmentId_t schedulerDiagHandlerId;
#endif /* _USE_DIAG */
#endif /* defined (DEBUG) || defined (RELEASE_DBG) */


/********************/
/* Debugging macros */
/********************/
/* Wrapper part */
#if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG))
#define DBG_PRINT_I(MESSAGE)    DIAG_LOG_INFO(httpDiagHandlerId, MESSAGE)
#define DBG_PRINT_W(MESSAGE)    DIAG_LOG_WARN(httpDiagHandlerId, MESSAGE)
#define DBG_PRINT_E(MESSAGE)    DIAG_LOG_ERROR(httpDiagHandlerId, MESSAGE)
#define DBG_PRINT_F(MESSAGE)    DIAG_LOG_FATAL(httpDiagHandlerId, MESSAGE)
#define DBG_PRINT_EV(MESSAGE)   DIAG_LOG_EVENT(httpDiagHandlerId,MESSAGE)

#define DBG_DECLARE(MESSAGE)        DIAG_DECLARE_FUNCTION(MESSAGE)
#define DBG_ENTER(MESSAGE)          DIAG_DECLARE_FUNCTION(MESSAGE); DIAG_LOG_FN_ENTRY(httpDiagHandlerId)
#define DBG_RETURN(MESSAGE, ret)    do { DIAG_LOG_RETURN(httpDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(httpDiagHandlerId, ret); return(ret); } while (0)
#define DBG_VOID_RETURN(MESSAGE)    do { DIAG_LOG_RETURN(httpDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(httpDiagHandlerId, 0); return; } while (0)
#define DBG_PRINT_PARAMS(MESSAGE)   DIAG_LOG_PARAMS(httpDiagHandlerId, MESSAGE);



#else                           /* !_USE_DIAG || (!defined (DEBUG) && !defined (RELEASE_DBG))*/

#if !defined (DEBUG) && !defined (RELEASE_DBG) /* RELEASE */
#define DBG_PRINT_I(MESSAGE)
#define DBG_PRINT_W(MESSAGE)
#define DBG_PRINT_E(MESSAGE)
#define DBG_PRINT_F(MESSAGE)
#define DBG_PRINT_EV(MESSAGE)
#else /* !RELEASE*/
#define DBG_PRINT_I(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_W(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_E(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_F(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_EV(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#endif

#define DBG_DECLARE(MESSAGE)        do {  } while (0)
#ifdef _DEBUG_LOG_FCT
#define DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#else                           /* !_DEBUG_LOG_FCT */
#define DBG_ENTER(MESSAGE)          do {  } while (0)
#define DBG_RETURN(MESSAGE, ret)    do { return(ret); } while (0)
#define DBG_VOID_RETURN(MESSAGE)    do { return; } while (0)
#endif                          /* _DEBUG_LOG_FCT */

#ifdef _DEBUG_LOG_PARAMS
#define DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)
#else
#define DBG_PRINT_PARAMS(MESSAGE)   do { } while (0)
#endif                          /* _DEBUG_LOG_PARAMS */

#endif                          /* if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG)) */

/* Libcurl part */
#if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG))
#define CURL_DBG_PRINT_I(MESSAGE)    DIAG_LOG_INFO(libcurlDiagHandlerId, MESSAGE)
#define CURL_DBG_PRINT_W(MESSAGE)    DIAG_LOG_WARN(libcurlDiagHandlerId, MESSAGE)
#define CURL_DBG_PRINT_E(MESSAGE)    DIAG_LOG_ERROR(libcurlDiagHandlerId, MESSAGE)
#define CURL_DBG_PRINT_F(MESSAGE)    DIAG_LOG_FATAL(libcurlDiagHandlerId, MESSAGE)
#define CURL_DBG_PRINT_EV(MESSAGE)   DIAG_LOG_EVENT(libcurlDiagHandlerId,MESSAGE)

#define CURL_DBG_DECLARE(MESSAGE)        DIAG_DECLARE_FUNCTION(MESSAGE)
#define CURL_DBG_ENTER(MESSAGE)          DIAG_DECLARE_FUNCTION(MESSAGE); DIAG_LOG_FN_ENTRY(libcurlDiagHandlerId)
#define CURL_DBG_RETURN(MESSAGE, ret)    do { DIAG_LOG_RETURN(libcurlDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(libcurlDiagHandlerId, ret); return(ret); } while (0)
#define CURL_DBG_VOID_RETURN(MESSAGE)    do { DIAG_LOG_RETURN(libcurlDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(libcurlDiagHandlerId, 0); return; } while (0)
#define CURL_DBG_PRINT_PARAMS(MESSAGE)   DIAG_LOG_PARAMS(libcurlDiagHandlerId, MESSAGE);



#else                           /* !_USE_DIAG || (!defined (DEBUG) && !defined (RELEASE_DBG))*/

#if !defined (DEBUG) && !defined (RELEASE_DBG) /* RELEASE */
#define CURL_DBG_PRINT_I(MESSAGE)
#define CURL_DBG_PRINT_W(MESSAGE)
#define CURL_DBG_PRINT_E(MESSAGE)
#define CURL_DBG_PRINT_F(MESSAGE)
#define CURL_DBG_PRINT_EV(MESSAGE)
#else /* !RELEASE*/
#define CURL_DBG_PRINT_I(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_W(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_E(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_F(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_EV(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#endif

#define CURL_DBG_DECLARE(MESSAGE)        do {  } while (0)
#ifdef _DEBUG_LOG_FCT
#define CURL_DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define CURL_DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#else                           /* !_DEBUG_LOG_FCT */
#define CURL_DBG_ENTER(MESSAGE)          do {  } while (0)
#define CURL_DBG_RETURN(MESSAGE, ret)    do { return(ret); } while (0)
#define CURL_DBG_VOID_RETURN(MESSAGE)    do { return; } while (0)
#endif                          /* _DEBUG_LOG_FCT */

#ifdef _DEBUG_LOG_PARAMS
#define CURL_DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)
#else
#define CURL_DBG_PRINT_PARAMS(MESSAGE)   do { } while (0)
#endif                          /* _DEBUG_LOG_PARAMS */

#endif                          /* if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG)) */

/* scheduler part */
#if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG))
#define SCHEDULER_DBG_PRINT_I(MESSAGE)    DIAG_LOG_INFO(schedulerDiagHandlerId, MESSAGE)
#define SCHEDULER_DBG_PRINT_W(MESSAGE)    DIAG_LOG_WARN(schedulerDiagHandlerId, MESSAGE)
#define SCHEDULER_DBG_PRINT_E(MESSAGE)    DIAG_LOG_ERROR(schedulerDiagHandlerId, MESSAGE)
#define SCHEDULER_DBG_PRINT_F(MESSAGE)    DIAG_LOG_FATAL(schedulerDiagHandlerId, MESSAGE)
#define SCHEDULER_DBG_PRINT_EV(MESSAGE)   DIAG_LOG_EVENT(schedulerDiagHandlerId,MESSAGE)

#define SCHEDULER_DBG_DECLARE(MESSAGE)        DIAG_DECLARE_FUNCTION(MESSAGE)
#define SCHEDULER_DBG_ENTER(MESSAGE)          DIAG_DECLARE_FUNCTION(MESSAGE); DIAG_LOG_FN_ENTRY(schedulerDiagHandlerId)
#define SCHEDULER_DBG_RETURN(MESSAGE, ret)    do { DIAG_LOG_RETURN(schedulerDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(schedulerDiagHandlerId, ret); return(ret); } while (0)
#define SCHEDULER_DBG_VOID_RETURN(MESSAGE)    do { DIAG_LOG_RETURN(schedulerDiagHandlerId, MESSAGE); DIAG_LOG_FN_EXIT(schedulerDiagHandlerId, 0); return; } while (0)
#define SCHEDULER_DBG_PRINT_PARAMS(MESSAGE)   DIAG_LOG_PARAMS(schedulerDiagHandlerId, MESSAGE);



#else                           /* !_USE_DIAG || (!defined (DEBUG) && !defined (RELEASE_DBG))*/

#if !defined (DEBUG) && !defined (RELEASE_DBG) /* RELEASE */
#define SCHEDULER_DBG_PRINT_I(MESSAGE)
#define SCHEDULER_DBG_PRINT_W(MESSAGE)
#define SCHEDULER_DBG_PRINT_E(MESSAGE)
#define SCHEDULER_DBG_PRINT_F(MESSAGE)
#define SCHEDULER_DBG_PRINT_EV(MESSAGE)
#else /* !RELEASE*/
#define SCHEDULER_DBG_PRINT_I(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_W(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_E(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_F(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_EV(MESSAGE) do { printf MESSAGE; printf("\n"); } while (0)
#endif

#define SCHEDULER_DBG_DECLARE(MESSAGE)        do {  } while (0)
#ifdef _DEBUG_LOG_FCT
#define SCHEDULER_DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define SCHEDULER_DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#else                           /* !_DEBUG_LOG_FCT */
#define SCHEDULER_DBG_ENTER(MESSAGE)          do {  } while (0)
#define SCHEDULER_DBG_RETURN(MESSAGE, ret)    do { return(ret); } while (0)
#define SCHEDULER_DBG_VOID_RETURN(MESSAGE)    do { return; } while (0)
#endif                          /* _DEBUG_LOG_FCT */

#ifdef _DEBUG_LOG_PARAMS
#define SCHEDULER_DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)
#else
#define SCHEDULER_DBG_PRINT_PARAMS(MESSAGE)   do { } while (0)
#endif                          /* _DEBUG_LOG_PARAMS */

#endif                          /* if defined _USE_DIAG && (defined (DEBUG) || defined (RELEASE_DBG)) */


#if defined (DEBUG) && !defined (HTTP_TEST)
#define HTTP_ASSERT( exp )   do { if(!exp){uint32_t i=1U; i /= (1U - i);} } while (0)
#else
#define HTTP_ASSERT( exp )
#endif
#if 0
#define DBG_PRINT_I(MESSAGE) do {printf("[INFO] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_W(MESSAGE) do {printf("[WARN] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_E(MESSAGE) do {printf("[ERROR] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_F(MESSAGE) do {printf("[FATAL] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define DBG_PRINT_EV(MESSAGE) do {printf("[EVENT] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#define DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)

#define CURL_DBG_PRINT_I(MESSAGE) do {printf("[INFO] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_W(MESSAGE) do {printf("[WARN] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_E(MESSAGE) do {printf("[ERROR] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_F(MESSAGE) do {printf("[FATAL] :: %s :: %ld :: ", __FUNCTION__,__LINE__);  printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_PRINT_EV(MESSAGE) do {printf("[EVENT] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define CURL_DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define CURL_DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#define CURL_DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)

#define SCHEDULER_DBG_PRINT_I(MESSAGE) do {printf("[INFO] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_W(MESSAGE) do {printf("[WARN] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_E(MESSAGE) do {printf("[ERROR] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_F(MESSAGE) do {printf("[FATAL] :: %s :: %ld :: ", __FUNCTION__,__LINE__);  printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_PRINT_EV(MESSAGE) do {printf("[EVENT] :: %s :: %ld :: ", __FUNCTION__,__LINE__); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_ENTER(MESSAGE)          do { printf(" => "); printf MESSAGE; printf("\n"); } while (0)
#define SCHEDULER_DBG_RETURN(MESSAGE, ret)    do { printf(" <= "); printf MESSAGE; printf("\n"); return(ret); } while (0)
#define SCHEDULER_DBG_VOID_RETURN(MESSAGE)    do { printf(" <= "); printf MESSAGE; printf("\n"); return; } while (0)
#define SCHEDULER_DBG_PRINT_PARAMS(MESSAGE)   do { printf MESSAGE; printf("\n"); } while (0)
#endif
#endif                          /* _HTTP_DBG_ */

#if 0  /* if 7.15.2 for fupd and 7.21.3 for fupv */
#if defined (HTTP_ENABLE_LIBCURL_LOGS) && !defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) && !defined(HTTP_CURL_SGW)
#define NDS_HTTP_strdup NDS_HTTP_strdup_DEBUG
#endif
#else /* if 7.21.3 for fupd and fupv */
#if defined (HTTP_ENABLE_LIBCURL_LOGS)
#define NDS_HTTP_strdup NDS_HTTP_strdup_DEBUG
#endif
#endif
