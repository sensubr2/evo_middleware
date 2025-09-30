#ifndef _VWS_SESSSONGUARD_H_
#define _VWS_SESSSONGUARD_H_

/*
  Copyright (c) Cisco Systems, Inc. 2012

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.


*/

#include "systemutil_thread.h"

#define VWSC_SG_LOCK_MUTEX(x)                                \
if( SYSTEMUTIL_THR_MutexLock(x) != SYSTEMUTIL_STATUS_OK ) \
{                                                         \
    VWSC_DIAG_LOG_ERROR(("Mutex Lock Failed"));                 \
}

#define VWSC_SG_UNLOCK_MUTEX(x)                                \
if( SYSTEMUTIL_THR_MutexUnlock(x) != SYSTEMUTIL_STATUS_OK ) \
{                                                           \
    VWSC_DIAG_LOG_ERROR(("Mutex Unlock Failed"));                 \
}


#define UNAUTHORISED_HEADER "HTTP/1.1 401 Unauthorized"
#define WWWAUTHENTICATE_HEADER "WWW-Authenticate:"
#define SETCOOKIE_HEADER "Set-Cookie: SgSession="
#define WSBCOOKIE_HEADER "Set-Cookie: WsbSession="
/* Sample Data: Set-Cookie: cmty=%7B%22community%22%3A%22SYNAMEDIA%22%2C%22hhHash%22%3A60%7D; Path=/; HttpOnly; SameSite=None; Secure; Expires=Thu, 27-May-21 04:54:08 GMT; Max-Age=2592000 */
#define CMTYCOOKIE_HEADER "Set-Cookie: cmty="

#define MAX_UNAUTHORISED_HEADER_SIZE 25
#define MAX_WWWAUTHENTICATE_HEADER_SIZE 17
#define MAX_SETCOOKIE_HEADER_SIZE 32

typedef enum
{
    VWSC_SG_EVENT_UNAUTHORISE               = 0U,
    VWSG_SG_EVENT_RETURN_PATH               = 1U,
    VWSG_SG_EVENT_HTTP_RESPONSE_WRITE_CB    = 2U,
    VWSG_SG_EVENT_HTTP_NOTIFY_CB            = 3U,
    VWSG_SG_EVENT_CSDS_RETRY_EVENT          = 4U,
    VWSG_SG_EVENT_RETRY_REQUEST             = 5U,
    VWSG_SG_EVENT_REDIRECT_REQUEST          = 6U,

    VWSG_SG_EVENT_OAUTH_HTTP_WRITE_CB       = 7U,
    VWSG_SG_EVENT_OAUTH_HTTP_ASYNC_CB       = 8U,
    VWSG_SG_EVENT_CSDS_REGISTER_CB          = 9U
} VWSC_SG_EVENTS;


SYSTEM_STATUS VWSC_SG_Init(void);

void VWSC_SG_ParseHeader(char *buffer,VWSC_Conn_params_t *conn_param,size_t size);
VWSC_Conn_params_t * VWSC_SG_Get_FreeConnParam(void);
VWSC_Conn_params_t * VWSC_SG_Find_ConnParam(VWSC_Connection_t *conn);
SYSTEM_STATUS VWSC_SG_Release_ConnParam(VWSC_Conn_params_t *conn_param);

void VWSC_SG_Cache_Request_Params(VWSC_Conn_params_t *conn_param,
                                                   int32_t destination,const char* method,
                                                   const char* path,const char *payload,
                                                   size_t payload_len,const char* query,
                                                   const char *url_buf,uint32_t url_len);
void VWSC_SG_ResetCookie(void);
BOOLEAN VWSC_SG_IsCmtyCookieExpired(void);
SYSTEM_STATUS VWSC_UHE_GetCmtyCookie(char *cmty_cookie);
#endif

