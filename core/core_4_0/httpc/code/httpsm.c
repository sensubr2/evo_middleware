/*****************************************************************************
*  Copyright (c) 2002 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    httpc
*  File Name           :    httpsm.c
*  Author              :    R.Mckee
*  Creation Date       :    20/11/2002
*
*  Description         :    Performs the actions of the socket session state
*                           machine during an HTTP transaction.
*                           Functions within this module are called in
*                           the context of the HTTPC Task.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.7  $$Author:   SudiptoR  $$Date:   Jan 22 2007 18:55:08  $
*
******************************************************************************/

#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "httpsm.h"
#include "http_sgw.h"
#include "http_resp_internal.h"
#include "rtc.h"
#include "ofs_communicator.h"
#include "httpresponseprocessor.h"
#include "process_data.h"
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif

BOOLEAN IsSocketTimedOutAtIdleState(HTTP_SESSION *HttpSession);


BOOLEAN f_poll_timer_running = FALSE;
extern ADDR_OBJECT * GetAddressFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object);

extern STATUS ProcessHttpResponse(HTTP_SESSION *HttpSession);
STATUS ReRequestMemory (MEMORY_OBJECT *new_memory_obj,ULONG ExtraSize);


#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/* ULive01731433 : [MHCore] : Porting to Main : ULive01473739 : Making use of active return path for AMS.*/
STATUS CloseHttpAllClientSockets(void);
extern STATUS CloseAllClientsSockets(void);
#endif

INLINE void InitMemoryObjectToDefault (MEMORY_OBJECT *mem_obj)
{
    mem_obj->ptr         = NULL;
    mem_obj->lock_status   = FALSE;
    mem_obj->size        = 0;
    mem_obj->tag         = NULL;
}

INLINE void InitCacheControlInfo(CACHE_CONTROL_VALUE *cache_control_info)
{
    cache_control_info->http_resp_cache_maxage     = INVALID_TIMESTAMP_VALUE;
    cache_control_info->http_resp_date             = INVALID_TIMESTAMP_VALUE;
    cache_control_info->http_resp_expires          = INVALID_TIMESTAMP_VALUE;
}

INLINE void InitAuthDetails(HTTP_AUTHENTICATION *auth_details)
{
    auth_details->auth_buff = NULL;
    auth_details->buff_len  = 0;
    memset(&(auth_details->attr),0x0,sizeof(auth_details->attr));
}

INLINE void InitContentDetails(HTTP_CONTENT *content)
{
    content->IsContentLengthPresent = FALSE;
    content->IsCacheble             = TRUE;    //By default we will cache
    content->transfer_state         = NO_TRANSFER_ENCODING;
    content->time_stamp             = 0;
    content->size                   = 0;
}

INLINE void InitKeepAliveDetails(HTTP_KEEP_ALIVE *keep_alive)
{
    keep_alive->alive_status = FALSE;
    keep_alive->alive_time   = 0;
}

INLINE void InitVersionInfo(HTTP_VERSION *version)
{
    version->major = 0;
    version->minor = 0;
}


INLINE void InitCookie(COOKIE_OBJECT *cookie)
{
    InitMemoryObjectToDefault(cookie);
}
INLINE void InitNewLocationURL(HTTP_REDIRECTED_URL *new_url)
{
    InitMemoryObjectToDefault(new_url);
}
INLINE void InitContentType(HTTP_CONTENT_TYPE *content_type)
{
    InitMemoryObjectToDefault(content_type);
}


void InitResponseHeaderToDefault (HTTP_RESPONSE_HEADER *resp_hdr)
{
    InitVersionInfo(&(resp_hdr->version));
    InitAuthDetails(&(resp_hdr->auth_details));
    InitContentDetails(&(resp_hdr->content));
    InitCacheControlInfo(&(resp_hdr->cache_control_info));
    InitCookie(&(resp_hdr->cookie));
    InitNewLocationURL(&(resp_hdr->new_url));
    InitContentType(&(resp_hdr->content_type));

    /* Initialise max_requests to infinite value */
    resp_hdr->max_requests = 0xFFFFFFFF;

    resp_hdr->http_continue_hdr_length   = 0;
    resp_hdr->continue_cnt               = 0;
    resp_hdr->status_code  = 0;
}

INLINE void InitResponseBufferObj(RESPONSE_BUFFER_OBJECT *resp_buff_obj)
{
    resp_buff_obj->client_buffer            = NULL;
    resp_buff_obj->client_buffer_size       = 0;
    resp_buff_obj->curr_indx_to_buffer      = 0;
    resp_buff_obj->total_bytes_already_read = 0;
}
INLINE void InitHeaderBufferObj(HEADER_BUFFER_OBJECT *header_buff_obj)
{
    InitMemoryObjectToDefault(&(header_buff_obj->hdr_mem_obj));
    header_buff_obj->curr_indx_to_buffer = 0;
}

STRATEGY_RET_STATUS InitHttpSessionToDefault(HTTP_SESSION * HttpSession, void *strategy_args)
{

    memset(HttpSession,0x0,sizeof(HTTP_SESSION));

    HttpSession->state                                      = DISCONNECTED;
    HttpSession->http_socket_object.persistent_conn_used    = FALSE;

    InitResponseHeaderToDefault(&(HttpSession->parsed_response));
    InitResponseHandlerToDefault(&(HttpSession->response_handler));
    InitResponseBufferObj(&(HttpSession->resp_buff_obj));
    InitHeaderBufferObj(&(HttpSession->header_buff_obj));
    return CONTINUE;
}


void InitHttpSessions(void)
{
    IterateThroughSocketSessionsTo((PSESSIONSTRATEGY)InitHttpSessionToDefault, NULL);
    f_poll_timer_running = FALSE;
}

/******************************************************************************
 *
 *  Function Name : CloseSockAndTryRemainingAddresses
 *
 *  Description   : Closes the current socket and tries to connect to next IP in the list
 *                : connection error codes.
 *  Input Params  : HttpSession
 *
 *  Output Params : none
 *  Returns       : OK - If connect succeeds
 *                  ERROR if connect failed.
*                   MAX_DNS_ADDR_REC_REACHED_ERROR - If max servers reached
* CQ978339
 ******************************************************************************/
STATUS CloseSockAndTryRemainingAddresses(HTTP_SESSION *HttpSession)
{
    STATUS status = NOT_OK;
    HTTP_SOCKET_OBJECT *http_socket_object = &(HttpSession->http_socket_object);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    NW_DEV_TYPE http_int_pref[MAX_NUM_COEXISTING_INTERFACES] = {INVALID_DEV};
#endif

    DestroyHttpSocket(http_socket_object);
    ResetIdleTimer(HttpSession);

    http_socket_object->current_address_index++;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    http_int_pref[0] = http_socket_object->socket_obj.sock_bound_to_interface;
    status = ConnectAddressesFromCurrentIndx(HttpSession,http_int_pref);
#else
    status = ConnectAddressesFromCurrentIndx(HttpSession);
#endif
    return status;

}

/******************************************************************************
 *
 *  Function Name : PollTimerExpiredEx
 *
 *  Description   : All the session are processed in the descending order of
 *                  their download priority at each poll time interval.Is invoked
 *                  from HttpcTask when poll timer expires.
 *
 *  Input Params  : none
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
void ProcessSocketsOnTimerExpiry(void)
{

    HTTP_DOWNLOAD_PRIORITY current_priority;
    UBYTE session_entry = 0;
    HTTP_SESSION *HttpSession = NULL;
    HANDLE_STATUS ret_status = NOT_HANDLED;

    BOOLEAN read_small_chunks = FALSE;

    f_poll_timer_running = FALSE;

    for (session_entry = 0; session_entry < MAX_HTTP_SESSIONS; session_entry++)
    {
        HttpSession = &f_session_list[session_entry];

        switch (HttpSession->state)
        {
            case SENDING_REQUEST:
            case AWAITING_RESPONSE:
            case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
            case IDLE:
                IncrementIdleTimer(HttpSession);
                break;

            case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
            case READING_OBJECT:
                if(NULL != HttpSession->resp_buff_obj.client_buffer)
                    IncrementIdleTimer(HttpSession);
                break;

            default:
                break;
        }

        if (IsIdleTimerValid(HttpSession))
        {
            IsNetworkDownOrAquisitionTimedOut(HttpSession);
        }

    }

/*  when ever there is any high priority data, first read the same.
    dont process the lower priority downloads

    if we are not able to proceed with high priority, then we should
    read lesser value in lower priority.
     */

    for(current_priority = HTTP_PRIORITY_HIGH;
        current_priority >= HTTP_PRIORITY_LOW;
        current_priority--)
    {
        ret_status = ProcessPriorityData(current_priority,read_small_chunks);

        if(HANDLED == ret_status)
            break;

        if(HANDLING_DIFFERED == ret_status)
            read_small_chunks = TRUE;

        if(HTTP_PRIORITY_LOW == current_priority)
            break;
    }

    /* check for requesting timer again */
    if (TRUE == IsPollTimerRequired())
    {
        RequestPollTimer();
    }

}
BOOLEAN IsActiveSocketSession(HTTP_SESSION *HttpSession)
{
    switch (HttpSession->state)
    {
        case IDLE:
        case SENDING_REQUEST:
        case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
        case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
        case AWAITING_RESPONSE:
        case READING_OBJECT:
        case OBJECT_LENGTH_KNOWN:
            return TRUE;
        default:
            return FALSE;

    }

}
STRATEGY_RET_STATUS IsPolltimerRequiredStrategy(HTTP_SESSION * HttpSession, void *strategy_args)
{
    BOOLEAN *ret_val = (BOOLEAN *)strategy_args;
    STRATEGY_RET_STATUS ret_status = CONTINUE;

    *ret_val = FALSE;
    if(IsActiveSocketSession(HttpSession))
    {
        *ret_val = TRUE;
        ret_status = BREAK_WITH_SUCCESS;
    }

    return ret_status;
}

BOOLEAN IsPollTimerRequired(void)
{
    BOOLEAN request_poll_timer = FALSE;
    (void)IterateThroughSocketSessionsTo((PSESSIONSTRATEGY)IsPolltimerRequiredStrategy, (void *)&request_poll_timer);
    return request_poll_timer;
}

void GetDateAsTimeStamp(CACHE_CONTROL_VALUE *cache_control_info)
{
    NDS_TIME    nds_time;

    if(cache_control_info->http_resp_date == INVALID_TIMESTAMP_VALUE)
    {
        if (GetUtcNdsCurrentTime(&nds_time) == OK)  /* time n/a if never tuned to a TS */
        {
            cache_control_info->http_resp_date = ConvertNdsTimeToTimeStamp(&nds_time);
        }
    }

}

INLINE BOOLEAN IsMaxAgeFieldValid(CACHE_CONTROL_VALUE *cache_control_info)
{
    return ((cache_control_info->http_resp_cache_maxage != INVALID_TIMESTAMP_VALUE)?
            TRUE : FALSE);
}

INLINE BOOLEAN IsExpireFieldValid(CACHE_CONTROL_VALUE *cache_control_info)
{
    return ((cache_control_info->http_resp_expires != INVALID_TIMESTAMP_VALUE)?
            TRUE : FALSE);
}



/******************************************************************************
 *
 *  Function Name : CalculateCacheLifetime
 *  Description   : Calculate Time to cache http object from expires,
 *                  date and cache-control(max-age) directive
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession          HTTP_SESSION pointer
 *  Output Params : time_to_cache   time to cahce the http object
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
HTTP_TIME_STAMP CalculateCacheLifeTime(CACHE_CONTROL_VALUE *cache_control_info)
{
    HTTP_TIME_STAMP     cache_lifetime = 0;   /*dnt change this value */

    /* if max-age is valid it will be taken as cache_lifetime
       else if both Expires and max-age are valid, max-age will be taken as cache_lifetime
       else if Expires is only valid then expires will be taken as cache_lifetime */


    if(IsMaxAgeFieldValid(cache_control_info))
    {
        GetDateAsTimeStamp(cache_control_info);
        cache_lifetime = cache_control_info->http_resp_date + cache_control_info->http_resp_cache_maxage;
    }
    else if(IsExpireFieldValid(cache_control_info))
    {
        cache_lifetime = cache_control_info->http_resp_expires;
    }


    return cache_lifetime;
}

/* This is a catastrophic failure.
   Send an event to ourselves to close all sockets and
   drop the PSTN modem line if we are using one */

void HandleTimerSettingFailure(void)
{
    f_poll_timer_running = FALSE;
    OSQEasyPost(NULL,0,HTT_EV_QUEUE,HTT_TASK,HTT_TASK,HTTP_EV_CLOSE_COMM_LINK);

    HTTPC_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "RequestPollTimer",
                "ERROR - TimerSetTimerEx() FAILURE!!!"));
}
/******************************************************************************
 *
 *  Function Name : RequestPollTimer
 *  Description   : Sets the poll timer running if not running already.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RequestPollTimer(void)
{
  ULONG timerId = 0;

  if (f_poll_timer_running == FALSE)
  {
      f_poll_timer_running = TRUE;
        if (TimerSetTimerEx(&timerId, RTC_TIMER_TICKS, HTT_EV_QUEUE, HTT_TASK, HTT_TASK, HTTP_EV_POLL_TIMER) != OK)
            HandleTimerSettingFailure();
  }
}
/******************************************************************************
 *
 *  Function Name : PrintAddressEntries
 *
 *  Description   : Prints the IP address and port details stored in the session object
 *                :
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
/* CQ 875334 */
void PrintAddressEntries(HTTP_SESSION *HttpSession)

{
    ULONG iterator = 0;

    for(; iterator < MAX_HTTP_DNS_ADDRESSES_SUPPORTED; iterator++)
    {
        HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "PrintAddressEntries","IP address[%d] = %s , port = %d ",
                    iterator,
                    HttpSession->http_socket_object.address[iterator].ip_addr,
                    HttpSession->http_socket_object.address[iterator].port));
    }
}

INLINE BOOLEAN IsSocketClosurePending(HTTP_SOCKET_OBJECT * http_socket_object)
{
    return http_socket_object->close_sock_pending;
}
void ResetHttpSocketObject(HTTP_SOCKET_OBJECT * http_socket_object)
{
    SOCKET_OBJECT *socket_obj = &(http_socket_object->socket_obj);

    ResetSocketIdleTimer(http_socket_object);
    memset(&socket_obj->address, 0, sizeof(socket_obj->address));
    http_socket_object->max_number_of_addresses = 0;
    http_socket_object->current_address_index = 0;

}


/******************************************************************************
 *
 *  Function Name : ReleaseSessionMemory
 *
 *  Description   : Releases any currently allocated memory back to the pool.
 *                :
 *  Input Params  : p_session   SOCKET_SESSION pointer
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
static void ReleaseSessionMemory(HTTP_SESSION *HttpSession)
{
  IfUrlIsStillInCacheDiscardIt(HttpSession);
  if (FALSE == HttpSession->http_socket_object.persistent_conn_used)
  {
      FreePostDataTag(HttpSession);
  }

  InitResponseHeaderToDefault(&(HttpSession->parsed_response));
  InitResponseHandlerToDefault(&(HttpSession->response_handler));
  InitResponseBufferObj(&(HttpSession->resp_buff_obj));

  if(HttpSession->header_buff_obj.hdr_mem_obj.tag != NULL)
    ReleaseMemory(&(HttpSession->header_buff_obj.hdr_mem_obj));

  InitHeaderBufferObj(&(HttpSession->header_buff_obj));

}


/******************************************************************************
 *
 *  Function Name : TidySocketConnection
 *  Description   : Release any memory currently allocated and clear the idle
 *                  timeout.
 *                  Relinquish socket if close socket is pending, otherwise
 *                  set session state to IDLE.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession     HTTP_SESSION pointer
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void TidySocketConnection(HTTP_SESSION *HttpSession)
{
    HTTP_SOCKET_OBJECT * http_socket_object = &(HttpSession->http_socket_object);
    ReleaseSessionMemory(HttpSession); /* ensure any memory is released back to the pool */

    ResetHttpSocketObject(http_socket_object);

    /* Resetting the keep alive details */
    if (FALSE == HttpSession->http_socket_object.persistent_conn_used)
    {
        InitKeepAliveDetails(&(HttpSession->parsed_response.keep_alive));
    }

    if (IsSocketClosurePending(http_socket_object))
    {
        HttpSession->state = DISCONNECTED;
        DestroyHttpSocket(http_socket_object);
    }
    else
    {
        HttpSession->state = IDLE;
    }
}

/******************************************************************************
 *
 *  Function Name : NotifyAbortedRequest
 *  Description   : Post the result of an HTTP operation back to the OFS
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : obj_tag         object tag associated with the session
 *                  security_scheme security scheme of HTTP
 *                  result_code     The result of the operation
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 * CQ 975685 : Box reboots while stop key is pressed during fast forward.
 ******************************************************************************/
void NotifyAbortedRequest(OBJ_TAG obj_tag, BOOLEAN security_scheme)
{
  OFS_PL_HTTP_RESULT payload = {0,};
    HTT_RESULT result_code =HTT_REQ_ABORTED_BY_CLIENT;
  HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "NotifyAbortedRequest",
             "result_code = %d",
             result_code));

  payload.object_tag        = obj_tag;
  payload.http_result       = result_code;
  payload.security_scheme   = security_scheme;

  if(OK != PostToOfsTask(&payload,sizeof(OFS_PL_HTTP_RESULT),OFS_EV_HTTP_RESULT))
  {
    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
               "NotifyAbortedRequest",
               "OSQEasyPost Failed for event OFS_EV_HTTP_RESULT."));

  }
}


ADDR_OBJECT * GetAddressFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object)
{
    return &(http_socket_object->address[http_socket_object->current_address_index]);
}

INLINE void CopyCurrentAddressToSocketObject(SOCKET_OBJECT *socket_obj,
        HTTP_SOCKET_OBJECT *http_socket_object)
{
    memcpy(&(socket_obj->address),
            (const void *)GetAddressFromCurrentIndex(http_socket_object),
            sizeof(ADDR_OBJECT));
}
INLINE void ConnectAddressesFromCurrentIndx_DestroySocketObjectAndMoveAhead(HTTP_SOCKET_OBJECT *http_socket_object)
{
    DestroyHttpSocket(http_socket_object);
    http_socket_object->current_address_index++;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
INLINE STATUS CopyAddressAndConnectSocketFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object, SOCKET_OBJECT *socket_obj, NW_DEV_TYPE *http_int_pref)
#else
INLINE STATUS CopyAddressAndConnectSocketFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object, SOCKET_OBJECT *socket_obj)
#endif
{
    CopyCurrentAddressToSocketObject(socket_obj, http_socket_object);
    
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    if(OK == CreateHttpSocket(http_socket_object, http_int_pref))
#else
    if(OK == CreateHttpSocket(http_socket_object))
#endif        
        return ConnectHttpSocket(http_socket_object);

    return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : ConnectAddressesFromCurrentIndx
 *  Description   : Tries to connect to all the IP address in a loop from the current index
 *                  till max addresses are reached.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession    HTTP_SESSION pointer
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/ERROR/MAX_DNS_ADDR_REC_REACHED_ERROR
 *  CQ978339
 ******************************************************************************/
 #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
 STATUS ConnectAddressesFromCurrentIndx(HTTP_SESSION *HttpSession, NW_DEV_TYPE *http_int_pref)
 #else
STATUS ConnectAddressesFromCurrentIndx(HTTP_SESSION *HttpSession)
#endif
{

    STATUS          ret_status      = MAX_DNS_ADDR_REC_REACHED_ERROR;
    HTTP_SOCKET_OBJECT *http_socket_object = &HttpSession->http_socket_object;
    SOCKET_OBJECT   *socket_obj = &(HttpSession->http_socket_object.socket_obj);

    while(http_socket_object->current_address_index
            < http_socket_object->max_number_of_addresses)
    {
 #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
        ret_status = CopyAddressAndConnectSocketFromCurrentIndex(http_socket_object, socket_obj, http_int_pref);
 #else
        ret_status = CopyAddressAndConnectSocketFromCurrentIndex(http_socket_object, socket_obj);
 #endif

        if(ret_status == OK) return ret_status;

        ConnectAddressesFromCurrentIndx_DestroySocketObjectAndMoveAhead(http_socket_object);
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : SendReadObjResponse
 *  Description   : Post the result of an HTTP read operation back to the OFS
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession    HTTP_SESSION pointer
 *                  rpt_status   The report status of the read operation
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void SendReadObjResponse(HTTP_SESSION *HttpSession,
                                HTTP_READ_STATUS rpt_status)
{
  OFS_PL_HTTP_READ_STATUS rd_status_payload;


  HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "SendReadObjResponse",
             "status = %d",
              rpt_status));

  rd_status_payload.rpt_status = rpt_status;
    rd_status_payload.object_tag              = HttpSession->obj_tag;
    rd_status_payload.object_size             = (ULONG)HttpSession->parsed_response.content.size;
    rd_status_payload.ptr_object              = (UBYTE *)HttpSession->resp_buff_obj.client_buffer;
    rd_status_payload.security_scheme         = IsHttpSecureUsed(HttpSession);
    rd_status_payload.http_resp_status_code   = HttpSession->parsed_response.status_code;

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SendReadObjResponse",
                "HttpSession->parsed_response_status = [%d] \
                rd_status_payload.object_size = [%d],\
                rd_status_payload.ptr_object = [%p]",
                HttpSession->parsed_response.status_code,
                rd_status_payload.object_size,
                rd_status_payload.ptr_object));

    PostToOfsTask(&rd_status_payload, sizeof (OFS_PL_HTTP_READ_STATUS), OFS_EV_HTTP_READ_STATUS);

}

void UpdateHttpObject( HTTP_SESSION *HttpSession,HTT_RESULT HttpError)
{
    switch(HttpError)
    {
        case HTT_IP_NETWORK_DOWN:
        case HTT_SOCKET_CONNECTION_ERROR:
        {
            if(HttpSession != NULL)
            {
                HttpSession->http_socket_object.close_sock_pending = TRUE;
            }
            break;
        }
        case HTT_NO_INTERNAL_RESOURCE:
        default:
        {
            break;
        }
    }

    if(HttpSession != NULL)
    {
        HttpSession->http_socket_object.persistent_conn_used = FALSE;
        TidySocketConnection(HttpSession);
    }
}

INLINE HTT_RESULT SessionFailed_GetResult(STATUS status)
{
    return status == MEMORY_ERROR ? HTT_NO_INTERNAL_RESOURCE : HTT_DATA_CORRUPTION;
}
/******************************************************************************
 *
 *  Function Name : SessionFailed
 *
 *  Description   : Determines failure reason for OFS response.
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *                  status      STATUS error
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
void SessionFailed(HTTP_SESSION *HttpSession, STATUS status)
{
    HTT_RESULT result;
    HTTP_SOCKET_OBJECT *http_socket_obj = &(HttpSession->http_socket_object);


    if (status == HTTPC_SOCKET_ERROR)
    {
        result = ProcessHttpSocketError(http_socket_obj);
        UpdateHttpObject(HttpSession,result);
    }
    else
    {
        result = SessionFailed_GetResult(status);
        CloseCurrentSession(HttpSession);
    }

    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
               "SessionFailed",
               "ERROR - socket %d, object = 0x%X, result = %d, status = %d",
                  http_socket_obj->socket_obj.socket_number,
                  HttpSession->obj_tag,
               result,
               status));

    SendResult(HttpSession, result);
    (void)DispatchNextHttpRequest(TRUE,IsHttpSecureUsed(HttpSession));
}


STATUS RecvHeader (HEADER_BUFFER_OBJECT *hdr_buff_obj, SOCKET_OBJECT *socket_obj)
{
    STATUS  status = OK;
    LONG rx_bytes = 0 ;
    MEMORY_OBJECT recv_mem_object;
    MEMORY_OBJECT *hdr_mem_obj = &(hdr_buff_obj->hdr_mem_obj);

    recv_mem_object.size = HTTP_HEADER_SIZE;
    recv_mem_object.ptr  = (char *)hdr_mem_obj->ptr + hdr_buff_obj->curr_indx_to_buffer;
    recv_mem_object.tag  = hdr_mem_obj->tag;

    memset ((char*)recv_mem_object.ptr, 0, recv_mem_object.size);

    socket_obj->RecvData(socket_obj, &recv_mem_object,(LONG*) &rx_bytes);


    if (rx_bytes < 0)
    {
        status = HTTPC_SOCKET_ERROR;

        HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "RecvHeader",
                    "ERROR - RecvSocket()failed for socket %d   STATUS [%d]",
                    socket_obj->socket_number, status ));
    }
    else if(rx_bytes == 0)
    {
        /* if the server abruplty closes the connection then receive returns zero hence we should close the connection.
            if persistent connection was being used on this socket then a retry is done for the same request */
            status = SERVER_ABORT_ERROR;
    }

    else
    {
        hdr_mem_obj->size -= (HTTP_HEADER_SIZE -rx_bytes);
        hdr_buff_obj->curr_indx_to_buffer = 0;
    }

    return status;

}



/****************************************************************************
*
*  Function Name:  ReRequestMemory
*  Description   :    increses the new_memory_obj size by ExtraSize.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS ReRequestMemory (MEMORY_OBJECT *new_memory_obj,ULONG ExtraSize)
{
    STATUS status = NOT_OK;
    MEMORY_OBJECT old_memory_obj;

    if (new_memory_obj->tag == NULL)
    {

        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReRequestMemory",
                    "new_memory_obj->tag[%p]",new_memory_obj->tag));

    }
    else
    {
        (void)CopyMemoryObject (&old_memory_obj,new_memory_obj);

        new_memory_obj->size = (old_memory_obj.size + ExtraSize);


        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReRequestMemory",
                    "ExtraSize [%d],Reallocating mem size[%d], old mem size[%d]",
                    ExtraSize,new_memory_obj->size,old_memory_obj.size));

        status = RequestMemory (new_memory_obj);

        if (status == OK)
        {

            memset (new_memory_obj->ptr, 0, new_memory_obj->size);

            memcpy (new_memory_obj->ptr,
                    (char *)old_memory_obj.ptr,(size_t)old_memory_obj.size);

            (void)ReleaseMemory (&old_memory_obj);
        }

    }

    return status;

}


STATUS GetMemoryForResponseHeader (HEADER_BUFFER_OBJECT *buff_obj)
{
    STATUS status = NOT_OK;
    MEMORY_OBJECT *new_memory_obj = &(buff_obj->hdr_mem_obj);
    MEMORY_OBJECT old_memory_obj;

    if (new_memory_obj->tag == NULL)
    {
        buff_obj->curr_indx_to_buffer = 0;
        new_memory_obj->size = HTTP_HEADER_SIZE;
        status = RequestMemory (new_memory_obj);
        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetMemoryForResponseHeader",
                    "allocating mem size[%d],buff_index[%d]",
                    new_memory_obj->size,buff_obj->curr_indx_to_buffer));

    }
    else
    {
        (void)CopyMemoryObject (&old_memory_obj,new_memory_obj);

        new_memory_obj->size = (old_memory_obj.size + HTTP_HEADER_SIZE - buff_obj->curr_indx_to_buffer);


        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetMemoryForResponseHeader",
                    "Reallocating mem size[%d], old mem size[%d], buff_index[%d]",
                    new_memory_obj->size,
                    old_memory_obj.size,buff_obj->curr_indx_to_buffer));

        status = RequestMemory (new_memory_obj);

        if (status == OK)
        {

            memset (new_memory_obj->ptr, 0, new_memory_obj->size);

            memcpy (new_memory_obj->ptr,
                    (char *)old_memory_obj.ptr + buff_obj->curr_indx_to_buffer,
                    (size_t)old_memory_obj.size - buff_obj->curr_indx_to_buffer);

            buff_obj->curr_indx_to_buffer = old_memory_obj.size - buff_obj->curr_indx_to_buffer;

            (void)ReleaseMemory (&old_memory_obj);
        }

    }

    return status;

}


STATUS ReadResponseHeader (HEADER_BUFFER_OBJECT *hdr_buff_obj, SOCKET_OBJECT *socket_obj)
{

    STATUS  status = MEMORY_ERROR;

    status = GetMemoryForResponseHeader(hdr_buff_obj);

    if (status == OK)
        return RecvHeader(hdr_buff_obj,socket_obj);

    return status;
}

void CopySocketDetailsForRetry(HTTP_REQUEST *http_req,HTTP_SOCKET_OBJECT *http_socket_object)
{
    http_req->security_scheme                    = http_socket_object->IsSecureSocket;
    http_req->xtra_params.http_download_priority = http_socket_object->download_priority;
    http_req->xtra_params.http_is_streaming_data = http_socket_object->http_is_streaming_data;
}

void CopyAcquisitionParamForRetry(HTTP_EXTRA_PARAMS *xtra_params,HTTP_ACQUISITION_PARAMS *acq_params)
{
    xtra_params->http_response_hdr_req             = acq_params->http_response_hdr_req;
    xtra_params->http_client_proprietary_hdr_size  = acq_params->http_client_proprietary_hdr_size;
    xtra_params->http_client_proprietary_hdr_tag   = acq_params->http_client_proprietary_hdr_tag;
    xtra_params->client_provides_memory            = acq_params->client_provides_memory;
    xtra_params->http_std_or_full_hdr_size         = acq_params->http_std_or_full_hdr_size;
    xtra_params->http_std_or_full_hdr_tag          = acq_params->http_std_or_full_hdr_tag;
    xtra_params->header_type_bitmask               = acq_params->header_type_bitmask;
    xtra_params->validation_obj                    = acq_params->validation_object;
    xtra_params->http_error_resp_required          = acq_params->http_error_resp_required;
    xtra_params->obj_acquisition_timeout           = CONVERT_TIMERTICKS_TO_TIMEOUT(acq_params->obj_acquisition_timeout);

    if(acq_params->redirection_prop.num_redirects > HTTP_MAX_REDIRECTS )
        xtra_params->redirection_prop.num_redirects = HTTP_MAX_REDIRECTS;
    else
        xtra_params->redirection_prop = acq_params->redirection_prop;

}
void CopySessionToNewRequest(HTTP_REQUEST *http_req,HTTP_SESSION *HttpSession)
{
    UBYTE   *url                = NULL;
    UBYTE   *relative_url       = NULL;
    http_req->object_tag        = HttpSession->obj_tag;
    http_req->client_id         = HttpSession->acq_params.notify_cb;
    http_req->last_modified     = HttpSession->Request.last_modified;
    http_req->req_type          = HttpSession->Request.Method;
    http_req->incData_tag       = HttpSession->Request.postData_tag;
    http_req->incData_size      = HttpSession->Request.postData_size;


    if (HttpSession->Request.URL_tag && (CMIMemoryLock(HttpSession->Request.URL_tag, (void**)&url) == OK))
    {
        if (CMIMemoryRequest(&http_req->relativeuUli_tag, 0, strlen((char*)url) + 1) == OK)
        {
            if (CMIMemoryLock(http_req->relativeuUli_tag, (void**)&relative_url) == OK)
            {
                (void)strcpy((char*)relative_url, (char*)url);  /* copy name details */
                CMIMemoryUnlock(http_req->relativeuUli_tag);
            }
        }
        CMIMemoryUnlock(HttpSession->Request.URL_tag);
    }
    CopySocketDetailsForRetry(http_req,&(HttpSession->http_socket_object));
    CopyAcquisitionParamForRetry(&(http_req->xtra_params),&(HttpSession->acq_params));
}

/******************************************************************************
 *
 *  Function Name : CopySessionDetailsForRetry
 *
 *  Description   : Creates backup of session details required to do a retry
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *
 *  Output Params : none
 *  Returns       : TAG to the back up data
 ******************************************************************************/
MEMORY_TAG CopySessionDetailsForRetry(HTTP_SESSION *HttpSession)
{
    HTTP_REQUEST *http_req;
    MEMORY_TAG memory_tag = NULL;

    if(NULL != HttpSession)
    {
        if(CMIMemoryRequest(&memory_tag, NO_DISCARD, sizeof(HTTP_REQUEST)) == OK)
        {
            if(CMIMemoryLock(memory_tag, (void **)&http_req) == OK)
            {
                CopySessionToNewRequest(http_req,HttpSession);
                CMIMemoryUnlock(memory_tag);
            }
            else
            {
                CMIMemoryRelease(&memory_tag);
            }
        }
    }

    return memory_tag;
}
INLINE void HandleServerAbortError_closeCurrentSessionSocket(HTTP_SESSION *HttpSession)
{
    HttpSession->http_socket_object.close_sock_pending = TRUE;
    HttpSession->http_socket_object.persistent_conn_used = FALSE;
    TidySocketConnection(HttpSession);
}
INLINE void closeCurrentSessionAndRequestRetry(HTTP_SESSION *HttpSession, MEMORY_TAG memory_tag)
{
    HandleServerAbortError_closeCurrentSessionSocket(HttpSession);
    HttpRequestRetry(memory_tag);
}
void HandleServerAbortError_RetryPersistentConnectionSocket(HTTP_SESSION *HttpSession)
{
    MEMORY_TAG memory_tag = NULL;
    memory_tag = CopySessionDetailsForRetry(HttpSession);

    if(NULL != memory_tag )
        closeCurrentSessionAndRequestRetry(HttpSession, memory_tag);
    else
        SessionFailed(HttpSession,MEMORY_ERROR);
}
void HandleServerAbortError(HTTP_SESSION *HttpSession)
{
    if (HttpSession->http_socket_object.persistent_conn_used)
        HandleServerAbortError_RetryPersistentConnectionSocket(HttpSession);
    else
        SessionFailed(HttpSession,HTTPC_SOCKET_ERROR);
}

void InitializeContentContinueCount(HTTP_RESPONSE_HEADER *parsed_response)
{
    parsed_response->continue_cnt = 0;
}

STATUS ReadResponseFromSocket(HTTP_SESSION *HttpSession)
{
    STATUS status;
    SOCKET_OBJECT socket_obj = HttpSession->http_socket_object.socket_obj;
    HEADER_BUFFER_OBJECT *hdr_buff_obj = &(HttpSession->header_buff_obj);

    do{

        status = ReadResponseHeader (hdr_buff_obj, &socket_obj);

        if (status == OK)
        {
            status = ProcessHttpResponse (HttpSession);
        }

        if ((status != OK) && (status != BUFFER_EXHAUSTED) && (status != SERVER_ABORT_ERROR))
        {
                  SessionFailed(HttpSession,status);
        }

        if(status == SERVER_ABORT_ERROR)
        {
            HandleServerAbortError (HttpSession);
            break;
        }


        if (status == MEMORY_ERROR || status == HTTPC_SOCKET_ERROR)
        {
            SessionFailed(HttpSession,status);
            break;
        }

        InitializeContentContinueCount(&HttpSession->parsed_response);

    }
    while (FALSE);
    return status;
}
/****************************************************************************
 *
 *  Function Name : ActionSuspendObject
 *  Description   : suspends the download of the http object by disabling the client buffer.

 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload    OBJ_TAG identifying object to be aborted
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionSuspendObject(HTTP_PL_SUSPEND_OBJECT *payload)
{
    HTTP_SESSION *HttpSession = NULL;
    UBYTE session_entry;
    BOOLEAN match_found = FALSE;

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionSuspendObject",
                "ActionSuspendObject entry TAG = %d ",
                payload->object_tag));

    /* search for a matching object */
    session_entry = 0;

    while ((session_entry < MAX_HTTP_SESSIONS) && (match_found == FALSE))
    {
        HttpSession = &f_session_list[session_entry];

        if (payload->object_tag == HttpSession->obj_tag)
        {
            match_found = TRUE;
            break;
        }
        else
        {
            session_entry++;
        }
    }

    if ( (TRUE == match_found) &&  (HttpSession != NULL))
    {
        PL_OFS_DOWNLOAD_SUSPEND pl_download_suspended = {0};
        HTTPFNCLBK callback;

        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ActionSuspendObject",
                    "session state = %d , match_found = %d",
                    HttpSession->state,match_found));

        pl_download_suspended.status = NOT_OK;

        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSuspendObject"," callback = %d\n",
                    HttpSession->acq_params.notify_cb));

        /* Checks if client has requested for final chunk incase of socket closure by server */
        /* "EV_OFS_ACQUISITION_STOPPED" event will be posted only when last_error_Response_required
           is set by the client */
        if( ((callback = (HttpSession->acq_params.notify_cb)) != NULL)  && (HttpSession->resp_buff_obj.client_buffer != NULL))
        {
            pl_download_suspended.object_tag = HttpSession->obj_tag;
            pl_download_suspended.status = OK;
            pl_download_suspended.obj_ptr = (UBYTE *)HttpSession->resp_buff_obj.client_buffer;
            pl_download_suspended.object_size = HttpSession->resp_buff_obj.curr_indx_to_buffer;

            HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSuspendObject"," Bytes dowloaded so far  = %d\n",
                        HttpSession->resp_buff_obj.curr_indx_to_buffer));

            /*make the buffer pointer as NULL inorder to prevent further dowload*/
            HttpSession->resp_buff_obj.client_buffer = NULL;
            HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSuspendObject"," ActionSuspendObject posting EV_OFS_OBJECT_DOWNLOAD_SUSPEND \n"));
            callback(EV_OFS_OBJECT_DOWNLOAD_SUSPEND, &pl_download_suspended, sizeof(pl_download_suspended));
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "ActionSuspendObject",
                    "Object not found"));
    }

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionSuspendObject",
                "Exit"));
}

/******************************************************************************
 *
 *  Function Name : SendingRequest
 *
 *  Description   : Data is copied from the session buffer to the socket buffer
 *                  prior to being sent to the destination host.
 *                  When all the data has been copied the session state is set
 *                  to AWAITING_RESPONSE.
 *                :
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
void SendHttpData(HTTP_SESSION *HttpSession)
{
    ULONG tx_bytes;
    MEMORY_OBJECT   mem_object={0,};

    SOCKET_OBJECT *socket_obj     = &(HttpSession->http_socket_object.socket_obj);
    HTTP_HEADER   *RequestHeader  = &(HttpSession->Request.RequestHeader);


    mem_object.ptr   = RequestHeader->stream.p_start;
    mem_object.size  = RequestHeader->stream.p_current - RequestHeader->stream.p_start;

    #ifdef CORE_HTTPC_DBG
    printf("Sending Request @ Socket %d \n",socket_obj->socket_number);
    printf("Request = \n[%s]\n",(char *)mem_object.ptr);
    #endif

    socket_obj->SendData(socket_obj, &mem_object, &tx_bytes);

    if (tx_bytes <= 0)
    {
      HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "SendHttpData",
                    "ERROR -  SendSocket() failed for socket %d",
                    socket_obj->socket_number));

        SessionFailed(HttpSession,HTTPC_SOCKET_ERROR);
    }
    else
    {
        RequestHeader->stream.p_start += tx_bytes;

        if (RequestHeader->stream.p_current >= RequestHeader->stream.p_start)
        {
            HttpHeader_Free(RequestHeader);
            HttpSession->state = AWAITING_RESPONSE;

        }
    }

}

/****************************************************************************
 *
 *  Function Name : RecvSocket
 *
 *  Description   : receive data from the socket buffer
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *                  bufferPtr   start address
 *                  bufferLength
 *                  flags
 *
 *  Output Params : none
 *
 *  Changes       :
 *  Returns       : number of bytes received or -1 for ERROR
 *
 ******************************************************************************/
int RecvSocket(HTTP_SESSION *HttpSession,
        char *bufferPtr,
        int bufferLength,
        int flags)
{
#ifdef ENABLE_LP64_SUPPORT
    int32_t rx_bytes = -1;
#else
    LONG rx_bytes = -1;
#endif
    int temp_recv_buff_size = bufferLength;
    MEMORY_OBJECT  mem_object;
    SOCKET_OBJECT *socket_obj = &(HttpSession->http_socket_object.socket_obj);

    if(TRUE == HttpSession->http_socket_object.read_small_chunks)
    {
        temp_recv_buff_size = min(SMALL_RECV_SIZE, bufferLength);
    }

    mem_object.ptr = bufferPtr;
    mem_object.size = temp_recv_buff_size;

    socket_obj->RecvData(socket_obj, &mem_object, &rx_bytes);

    return (rx_bytes);
}

void CloseSessionAndDispatchNext(HTTP_SESSION *HttpSession, BOOLEAN decrement, BOOLEAN security_used)
{
    CloseCurrentSession(HttpSession);
    (void)DispatchNextHttpRequest(decrement, security_used);
}


INLINE HEADER_RESPONSE_HANDLER* GetCurrentSessionResponseHandler(HTTP_SESSION *HttpSession)
{
    HEADER_RESPONSE_HANDLER *CurrentSessionResponseHandler = &HttpSession->response_handler;
    return CurrentSessionResponseHandler;
}

BOOLEAN IsLastChunkRequired(HTTP_ACQUISITION_PARAMS *acq_params)
{
    return acq_params->http_last_chunk_required;
}
void HandelRecieveError(HTTP_SESSION *HttpSession, int rx_bytes)
{

    HTTP_READ_STATUS read_status = READ_FAILED;
    HEADER_RESPONSE_HANDLER *CurrentSessionResponseHandler;

    CurrentSessionResponseHandler = GetCurrentSessionResponseHandler(HttpSession);

    if (rx_bytes == 0 && IsLastChunkRequired(&HttpSession->acq_params))
    {
        read_status = CurrentSessionResponseHandler->read_status_for_receive_zero(CurrentSessionResponseHandler);
        CurrentSessionResponseHandler->notify_cb_for_receive_zero(HttpSession);
        read_status = READ_COMPLETED;
        HttpSession->resp_buff_obj.client_buffer = NULL;
    }
    SendReadObjResponse(HttpSession, read_status);
    CloseSessionAndDispatchNext(HttpSession, TRUE,IsHttpSecureUsed(HttpSession));
}


void UpdateNumberOfBytesReadToClientBuffer (RESPONSE_BUFFER_OBJECT *resp_buff, int rx_bytes)
{
    resp_buff->curr_indx_to_buffer += rx_bytes;
    resp_buff->total_bytes_already_read += rx_bytes;
}

void HandleFileReceptionComplete(HTTP_SESSION *HttpSession)
{
    HEADER_RESPONSE_HANDLER current_session_response_handler = HttpSession->response_handler;
    HTTP_READ_STATUS read_status = GetReadStatusForCurrentSession(HttpSession);

    SendReadObjResponse(HttpSession, read_status);

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleFileReceptionComplete",
                "notify_download_complete_to_actual_client = [%p]",
                current_session_response_handler.notify_download_complete_to_actual_client));

    current_session_response_handler.notify_download_complete_to_actual_client(HttpSession);

    CloseSessionWithoutClosingSocketAndDispatchNextRequest(HttpSession);
}
void HandleBufferReceptionComplete(HTTP_SESSION *HttpSession)
{

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "HandleBufferReceptionComplete",
                    "notify_download_progress_to_actual_client = [%p]",
                     HttpSession->response_handler.notify_download_progress_to_actual_client));
    HttpSession->response_handler.notify_download_progress_to_actual_client(HttpSession);
}
void HandleValidResponseReceived(HTTP_SESSION *HttpSession, int rx_bytes)
{

    RESPONSE_BUFFER_OBJECT *resp_buff = &(HttpSession->resp_buff_obj);

    UpdateNumberOfBytesReadToClientBuffer (resp_buff, rx_bytes);

    if(resp_buff->total_bytes_already_read >= HttpSession->parsed_response.content.size)
    {
        /*Handle file reception complete*/
        HandleFileReceptionComplete(HttpSession);
    }
    else if(HttpSession->resp_buff_obj.curr_indx_to_buffer >= resp_buff->client_buffer_size)
    {
        /*Handle buffer reception complete*/
        HandleBufferReceptionComplete(HttpSession);
    }
    else
    {

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "HandleValidResponseReceived",
                    "HttpSession->resp_buff_obj.curr_indx_to_buffer = [%d]",
                    HttpSession->resp_buff_obj.curr_indx_to_buffer));
    }
}

/******************************************************************************
 *
 *  Function Name : AcquireDataToClientMemory
 *
 *  Description   : Data is recved from the socket buffer to the client buffer.
 *                :
 *  Parameters    : HTTP_SESSION *HttpSession
 *
 *  Returns       : void
 ******************************************************************************/
/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
void AcquireDataToClientMemory(HTTP_SESSION *HttpSession)
{
    int rx_bytes = 0;
    RESPONSE_BUFFER_OBJECT *resp_buffer = &(HttpSession->resp_buff_obj);

    rx_bytes = RecvSocket(HttpSession,
            (char *)resp_buffer->client_buffer + resp_buffer->curr_indx_to_buffer,
            (int)(resp_buffer->client_buffer_size - resp_buffer->curr_indx_to_buffer),
            0);

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AcquireDataToClientMemory",
                "Recv Socket :rx_bytes =  [%d]",rx_bytes));

    if (rx_bytes <= 0 )
        HandelRecieveError(HttpSession, rx_bytes);
    else
        HandleValidResponseReceived(HttpSession, rx_bytes);
}

/******************************************************************************
 *
 *  Function Name : AcquireDataToOFSMemory
 *
 *  Description   : Data is recved from the socket buffer to OFS memory.
 *                :
 *  Parameters    :  HTTP_SESSION *HttpSession
 *
 *  Returns       : void
 ******************************************************************************/

void AcquireDataToOFSMemory(HTTP_SESSION *HttpSession)
{
    int rx_bytes;
    RESPONSE_BUFFER_OBJECT *resp_buffer = &(HttpSession->resp_buff_obj);

    /* HttpSession->buffer_ptr points to the buffer allocated by OFS */
    rx_bytes = RecvSocket(HttpSession,
            ((char*)resp_buffer->client_buffer + resp_buffer->curr_indx_to_buffer),
            (int)(HttpSession->parsed_response.content.size - resp_buffer->total_bytes_already_read),
            0);

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AcquireDataToOFSMemory",
                "Recv Socket :rx_bytes =  [%d]",rx_bytes));

    if (rx_bytes <= 0 )
        HandelRecieveError(HttpSession, rx_bytes);
    else
        HandleValidResponseReceived(HttpSession, rx_bytes);

}

INLINE BOOLEAN IsKeepAliveValid(HTTP_KEEP_ALIVE *keep_alive)
{
    return(((keep_alive->alive_status == TRUE) &&(keep_alive->alive_time != 0))?
            TRUE : FALSE);
}

USHORT GetSocketTimeOutValueAtIdleState(HTTP_SESSION *HttpSession)
{
    USHORT           timeout           = SESSION_IDLE_TIMEOUT;
    HTTP_KEEP_ALIVE  *keep_alive       = &(HttpSession->parsed_response.keep_alive);

    if(IsKeepAliveValid(keep_alive))
        timeout = (USHORT)keep_alive->alive_time;

    return timeout;

}
BOOLEAN IsSocketTimedOutAtIdleState(HTTP_SESSION *HttpSession)
{
    USHORT socket_idle_timer = HttpSession->http_socket_object.socket_idle_timer;

    return ((socket_idle_timer > GetSocketTimeOutValueAtIdleState(HttpSession))?
            TRUE : FALSE);
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
INLINE BOOLEAN IsNetworkInterfaceDown(IP_IF_TYPE  ifType)
{
    IP_IF_INFO ip_IfInfo;
    (void)IpIfaceInfo(&ip_IfInfo, ifType);
    return ((ip_IfInfo.operStatus == IP_IF_DOWN)? TRUE : FALSE);
}
#else
INLINE BOOLEAN IsNetworkInterfaceDown(void)
{
#ifdef ENABLE_IP_MPF_SUPPORT
    //TODO: Use NCM Interfaces.
    return FALSE;
#else
    IP_IF_INFO ip_IfInfo;
    (void)IpIfaceInfo(&ip_IfInfo);
    return ((ip_IfInfo.operStatus == IP_IF_DOWN)? TRUE : FALSE);
#endif
}
#endif
INLINE BOOLEAN IsSocketTimedOutAtProcessingState(HTTP_SESSION * HttpSession)
{
    HTTP_SOCKET_OBJECT  *http_socket_object  = &(HttpSession->http_socket_object);
    ULONG                acquisition_timeout = HttpSession->acq_params.obj_acquisition_timeout;
    USHORT               socket_idle_timer   = http_socket_object->socket_idle_timer;

    return (((socket_idle_timer >= SOCKET_RW_TIMEOUT) ||
                ((acquisition_timeout > 0) &&
                 (socket_idle_timer >= acquisition_timeout)))? TRUE : FALSE);
}

INLINE BOOLEAN IsConnectInProgress(HTTP_SESSION *HttpSession)
{
    HTTP_SOCKET_OBJECT   *http_socket_object  = &(HttpSession->http_socket_object);

    return http_socket_object->sock_connect_in_progress;

}

static BOOLEAN IsHttpLoObject(HTTP_SESSION *HttpSession)
{
    char *ip = NULL;
    BOOLEAN isHttpLo = FALSE;
    HTTP_SOCKET_OBJECT *http_socket_object = &(HttpSession->http_socket_object);

    ip = http_socket_object->address[http_socket_object->current_address_index].ip_addr;

    if (strcmp(ip, "127.0.0.1") == 0)
    {
       isHttpLo = TRUE;
    }

    return isHttpLo;
}

/******************************************************************************
 *
 *  Function Name : IsNetworkDownOrAquisitionTimedOut
 *
 *  Description   : Check the idle timer according to SOCKET SESSION state.
 *                  A check is also made on the IP interface status.
 *  Input Params  : HttpSession   HTTP_SESSION pointer
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
void IsNetworkDownOrAquisitionTimedOut(HTTP_SESSION *HttpSession)
{
    STATUS status = NOT_OK;
    HTTP_RESPONSE_HEADER *parsed_response     = &(HttpSession->parsed_response);
    SOCKET_OBJECT        *socket_obj          = &(HttpSession->http_socket_object.socket_obj);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    BOOLEAN IsNetworkDown = IsNetworkInterfaceDown(IP_IF_ETHERNET) && IsNetworkInterfaceDown(IP_IF_WIFI);
#else
    BOOLEAN IsNetworkDown = IsNetworkInterfaceDown();
#endif

    switch (HttpSession->state)
    {
        case IDLE:
        {
            if(IsNetworkDown || IsSocketTimedOutAtIdleState(HttpSession))
                CloseCurrentSession(HttpSession);
        }
        break;

        case SENDING_REQUEST:
        case AWAITING_RESPONSE:
        case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
        case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
        case READING_OBJECT:
        {
            if((IsNetworkDown && (!IsHttpLoObject(HttpSession))) || IsSocketTimedOutAtProcessingState(HttpSession))
            {
                if(IsNetworkDown)
                    SendResult(HttpSession, HTT_IP_NETWORK_DOWN);

                else if(IsConnectInProgress(HttpSession))
                {
                    status = CloseSockAndTryRemainingAddresses(HttpSession);

                    if(status != OK)
                        SendResult(HttpSession, HTT_SOCKET_CONNECTION_ERROR);
                    else
                        break;
                }
                else
                {
                    SendResult(HttpSession, HTT_SOCKET_CONNECTION_ERROR);

                    if(parsed_response->content.size > HttpSession->resp_buff_obj.curr_indx_to_buffer)
                        socket_obj->SetSocketLingerOption(socket_obj);
                }
                CloseCurrentSessionAndDispatchNext(HttpSession);
            }
        }
        break;

        default:
            /* should not happen */
            ResetIdleTimer(HttpSession);
            break;

    }

}

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
/* ULive01731433 : [MHCore] : Porting to Main : ULive01473739 : Making use of active return path for AMS.*/
/****************************************************************************
 *
 *  Function Name : CloseHttpAllClientSockets
 *  Description   : Http socket session closure in SENDING_REQUEST state.
 *                      As of now, even for the states AWAITING_RESPONSE, OBJECT_LENGTH_KNOWN,
 *                      READING_OBJECT, READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY and
 *                      READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY, the same function handles the
 *                      socket closure.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : return OK once the sockets are closed.
 *
 ******************************************************************************/
STATUS CloseHttpAllClientSockets()
{
    STATUS ret_status = NOT_OK;

    HTTPC_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "-> CloseHttpAllClientSockets",
               "Entry"));

    ret_status = CloseAllClientsSockets();

    HTTPC_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
               "-> CloseHttpAllClientSockets",
               "exit ret_status : %d\n",ret_status));

	return ret_status;
}
#endif


