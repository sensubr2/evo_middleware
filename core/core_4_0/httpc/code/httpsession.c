
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"

#include "http_session_internal.h"
#include "httpresponseprocessor.h"
#include "httpresponseprocessor_export.h"
#include "httpresponseprocessor_int.h"
#include "http_dns.h"
#include "httpcint.h"
#include "httpsm.h"
#include "process_data.h"
#include "socket_selection.h"

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif


HTTP_SESSION f_session_list[MAX_HTTP_SESSIONS];

typedef BOOLEAN (*PF_HANDLE_READING_DATA_TO_MEM)(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);
BOOLEAN HandleReadObjectLengthKnown(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);
BOOLEAN HandleReadReadingObject(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern BOOLEAN IsCoexistenceEnabled(void);
extern BOOLEAN IsBindPreferenceSet(NW_DEV_TYPE * http_int_pref);
#endif

PF_HANDLE_READING_DATA_TO_MEM gpf_ReadObjectToClientMemory[IDLE] =
{
    NULL,                           /* DISCONNECTED */
    NULL,                           /* SENDING_REQUEST */
    NULL,                           /* AWAITING_RESPONSE */
    HandleReadObjectLengthKnown,    /* OBJECT_LENGTH_KNOWN */
    HandleReadReadingObject,        /* READING_OBJECT */
    HandleReadReadingObject,        /* READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY*/
    HandleReadReadingObject,        /* READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY */
    HandleReadReadingObject,        /* OBJECT_LENGTH_ACQUIRED */
};

HTTP_SESSION * IterateThroughSocketSessionsTo(PSESSIONSTRATEGY strategy, void * strategy_args)
{
    UBYTE i;
    STRATEGY_RET_STATUS retval;

    for (i = 0; i < MAX_HTTP_SESSIONS; i++)
    {
        retval = (*strategy)(&f_session_list[i], strategy_args);

        if(retval == BREAK_WITH_SUCCESS )
            return &f_session_list[i];

        if(retval == BREAK_WITH_FAILURE)
            return NULL;
    }

    return NULL;
}


void CloseCurrentSession(HTTP_SESSION *HttpSession)
{
    HTTP_HEADER         *RequestHeader  = &(HttpSession->Request.RequestHeader);

    HttpSession->http_socket_object.close_sock_pending = TRUE;
    HttpSession->http_socket_object.persistent_conn_used = FALSE;

    if(HttpSession->Request.URL_tag != NULL)
    {
        (void)CMIMemoryRelease(&HttpSession->Request.URL_tag);
         HttpSession->Request.URL_tag = NULL;
    }

    HttpHeader_Free(RequestHeader);

    TidySocketConnection(HttpSession);

}

void CloseCurrentSessionAndDispatchNext(HTTP_SESSION *HttpSession)
{
    /* close the read session*/
    CloseCurrentSession(HttpSession);
    (void)DispatchNextHttpRequest(TRUE,IsHttpSecureUsed(HttpSession));
}

INLINE void CloseSessionWithoutClosingSocketAndDispatchNextRequest(HTTP_SESSION *HttpSession)
{
    HttpSession->http_socket_object.persistent_conn_used = TRUE;
    TidySocketConnection(HttpSession);
    (void)DispatchNextHttpRequest(TRUE,IsHttpSecureUsed(HttpSession));
}

STRATEGY_RET_STATUS MatchAbortObjectIdFromOfsPayload(HTTP_SESSION * current_session, void *strategy_args)
{
    HTTP_PL_ABORT_OBJECT *ofs_object = (HTTP_PL_ABORT_OBJECT *)strategy_args;
    STRATEGY_RET_STATUS ret_status = CONTINUE;
    if((ofs_object->object_tag == current_session->obj_tag )&& (current_session->state != DISCONNECTED))
    {
        if ((current_session->state != IDLE))
            ret_status = BREAK_WITH_SUCCESS;
    }

    return ret_status;
}

void ActionAbortObject(HTTP_PL_ABORT_OBJECT *payload)
{
    HTTP_SESSION *HttpSession;
    BOOLEAN  security_scheme = FALSE;

    HttpSession = IterateThroughSocketSessionsTo((PSESSIONSTRATEGY) MatchAbortObjectIdFromOfsPayload, (void *)payload);

    if (HttpSession != NULL)
    {
        //TODO optimize this switch statement
        switch (HttpSession->state)
        {
            case AWAITING_RESPONSE:
            case SENDING_REQUEST:
            case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
                SendResult(HttpSession, HTT_REQ_ABORTED_BY_CLIENT);
                CloseCurrentSessionAndDispatchNext(HttpSession);
                break;

            case READING_OBJECT:
            case OBJECT_LENGTH_KNOWN:
            case OBJECT_LENGTH_ACQUIRED:
            case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
                SendReadObjResponse(HttpSession, READ_ABORTED_BY_CLIENT);
                CloseCurrentSessionAndDispatchNext(HttpSession);
                break;

            default:
                break;

        }

    }
    else
    {   /*remove the entry from the dns pending queue as the request
          has not been serviced as yet if the request was serviced the
          p_Session would have been created for the oject tag*/

          
        (void)GetHttpSecurityScheme(payload->object_tag,&security_scheme);

        RemoveDNSSessionRequest(payload->object_tag);

        DispatchNextHttpRequest(TRUE, security_scheme); /*CQ2371831*/

    }
}
STRATEGY_RET_STATUS IsPsessionObjectIdMatchWithPayloadObjectId(HTTP_SESSION *HttpSession, HTTP_PL_READ_OBJECT *payload)
{
    STRATEGY_RET_STATUS ret_status = CONTINUE;

    /*Is valid match found*/
    if ((HttpSession->obj_tag == payload->object_tag) &&
            ((HttpSession->state == OBJECT_LENGTH_KNOWN) ||(HttpSession->state == OBJECT_LENGTH_ACQUIRED)))
    {
        ret_status = BREAK_WITH_SUCCESS;
    }
    else if ((HttpSession->obj_tag == payload->object_tag) &&
            ((HttpSession->state == OBJECT_LENGTH_KNOWN) ||
             (HttpSession->state == READING_OBJECT) ||
             (HttpSession->state == READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY)))
    {
        ret_status = BREAK_WITH_SUCCESS;
    }

    return ret_status;
}



ULONG GetObject_file_total_size(HTTP_SESSION *HttpSession, HTTP_PL_READ_OBJECT *payload)
{
    return (ULONG)min(HttpSession->parsed_response.content.size, payload->object_size);
    //return HttpSession->parsed_response.content.size;
}

INLINE void CopyFewLeftOutDataToOFSObjectArea(HEADER_BUFFER_OBJECT *headr_buff_obj,
        RESPONSE_BUFFER_OBJECT *resp_buff_obj,
        ULONG left_out_data_length)
{
    MEMORY_OBJECT *hdr_mem_obj = &(headr_buff_obj->hdr_mem_obj);

    memcpy(resp_buff_obj->client_buffer,
            ((char*)(hdr_mem_obj->ptr) + headr_buff_obj->curr_indx_to_buffer),
            (size_t) left_out_data_length);
    resp_buff_obj->total_bytes_already_read = left_out_data_length;
}


INLINE HTTP_READ_STATUS GetReadStatusForCurrentSession(HTTP_SESSION *HttpSession)
{
    HEADER_RESPONSE_HANDLER  *current_session_response_handler = &HttpSession->response_handler;
    return current_session_response_handler->read_completion_status_value(HttpSession);
}
void HandleCompleteDataDownloadedWithHeader(HTTP_SESSION *HttpSession, ULONG object_file_total_size)
{
    RESPONSE_BUFFER_OBJECT *resp_buff_obj = &(HttpSession->resp_buff_obj);
    HTTP_READ_STATUS read_status = READ_FAILED;
    HEADER_BUFFER_OBJECT *hdr_buff_obj =&(HttpSession->header_buff_obj);
    MEMORY_OBJECT *hdr_mem_obj = &(hdr_buff_obj->hdr_mem_obj);

    memcpy (resp_buff_obj->client_buffer,
            ((char*)(hdr_mem_obj->ptr) + hdr_buff_obj->curr_indx_to_buffer),
            (size_t)object_file_total_size);

    resp_buff_obj->total_bytes_already_read = object_file_total_size;
    read_status = GetReadStatusForCurrentSession(HttpSession);
    SendReadObjResponse(HttpSession, read_status);
    CloseSessionWithoutClosingSocketAndDispatchNextRequest(HttpSession);
}

INLINE BOOLEAN IsEntireFileDownloadedWithHeader(ULONG left_out_data_length, ULONG object_file_total_size)
{
    return (BOOLEAN)(left_out_data_length >= object_file_total_size);
}

void HandleFewBytesReadWIthHeader(HTTP_SESSION *HttpSession,
        ULONG left_out_data_length,
        ULONG object_file_total_size)
{
    RESPONSE_BUFFER_OBJECT  *resp_buff_obj   = &(HttpSession->resp_buff_obj);
    HEADER_BUFFER_OBJECT    *header_buff_obj = &(HttpSession->header_buff_obj);
    MEMORY_OBJECT           *hdr_mem_obj     = &(header_buff_obj->hdr_mem_obj);

    if (left_out_data_length != 0)
    {
        /* some of the data has been captured in the session buffer */
        /* copy it to the OFS object area */
        CopyFewLeftOutDataToOFSObjectArea(header_buff_obj, resp_buff_obj, left_out_data_length);
    }

    /* we no longer need the session parsing buffer */
    ReleaseMemory (hdr_mem_obj);

    hdr_mem_obj->tag = NULL;

    resp_buff_obj->curr_indx_to_buffer  = left_out_data_length;
    hdr_mem_obj->size                   = object_file_total_size;
    HttpSession->state                  = READING_OBJECT;


}

INLINE void InitIalizeSocketSessionBufferWithPayloadBufferSize(RESPONSE_BUFFER_OBJECT *resp_buff_obj, HTTP_PL_READ_OBJECT *payload)
{
    resp_buff_obj->client_buffer        = payload->ptr_object;
    resp_buff_obj->client_buffer_size   = payload->object_size;
}

INLINE ULONG GetTotalBytesReadMinusHeaderLength(HEADER_BUFFER_OBJECT *hdr_buff_obj)
{
    MEMORY_OBJECT  *memory_obj = &(hdr_buff_obj->hdr_mem_obj);

    return (ULONG)(memory_obj->size - hdr_buff_obj->curr_indx_to_buffer);
}

void CopyRemainingDataAndMoveState(HTTP_SESSION *HttpSession,  HTTP_PL_READ_OBJECT *payload)
{
    ULONG left_out_data_length = 0;
    ULONG object_file_total_size = 0;
    RESPONSE_BUFFER_OBJECT *resp_buff_obj = &(HttpSession->resp_buff_obj);
    HEADER_BUFFER_OBJECT *hdr_buff_obj = &(HttpSession->header_buff_obj);

    /*Todo For time being need to add cmi memory lock here*/
    object_file_total_size = GetObject_file_total_size(HttpSession,payload);
    left_out_data_length = GetTotalBytesReadMinusHeaderLength(hdr_buff_obj);

    InitIalizeSocketSessionBufferWithPayloadBufferSize(resp_buff_obj, payload);

    if (IsEntireFileDownloadedWithHeader(left_out_data_length, object_file_total_size))
        HandleCompleteDataDownloadedWithHeader(HttpSession, object_file_total_size);
    else
        HandleFewBytesReadWIthHeader(HttpSession, left_out_data_length, object_file_total_size);
}

INLINE HEADER_RESPONSE_HANDLER * GetResponseHandlerFromSocketSession(HTTP_SESSION *HttpSession)
{
    return &HttpSession->response_handler;
}

void ReadingObjectData(char *buff_ptr, HTTP_SESSION *HttpSession)
{
    HEADER_RESPONSE_HANDLER     * response_handler;
    RESPONSE_BUFFER_OBJECT      *resp_buff_obj = &(HttpSession->resp_buff_obj);
    HEADER_BUFFER_OBJECT        *hdr_buff_obj = &(HttpSession->header_buff_obj);
    MEMORY_OBJECT               *memory_object = &(hdr_buff_obj->hdr_mem_obj);
    ULONG                       left_out_data_length = 0;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadingObjectData",
                "Function called"));

    resp_buff_obj->client_buffer = (UBYTE *)buff_ptr;
    response_handler = GetResponseHandlerFromSocketSession(HttpSession);

    resp_buff_obj->curr_indx_to_buffer = 0;

    if (OBJECT_LENGTH_KNOWN == HttpSession->state)
    {

        /* there may be some data already in the session buffer */
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadingObjectData",
                    "memory_object->size[%d],resp_indx[%d],buff_size[%d]",
                    memory_object->size,
                    hdr_buff_obj->curr_indx_to_buffer,
                    resp_buff_obj->client_buffer_size));


        left_out_data_length = (memory_object->size - hdr_buff_obj->curr_indx_to_buffer);


        if((left_out_data_length > 0) && (resp_buff_obj->client_buffer_size >= left_out_data_length))
        {
            memcpy (buff_ptr,
                    ((char*)memory_object->ptr + hdr_buff_obj->curr_indx_to_buffer),
                    (size_t)left_out_data_length);

            resp_buff_obj->curr_indx_to_buffer += left_out_data_length;
            hdr_buff_obj->curr_indx_to_buffer += left_out_data_length;
        }
        else if((left_out_data_length > 0) && (resp_buff_obj->client_buffer_size < left_out_data_length))
        {
            memcpy (buff_ptr,
                    ((char*)memory_object->ptr + hdr_buff_obj->curr_indx_to_buffer),
                    (size_t)resp_buff_obj->client_buffer_size);

            resp_buff_obj->curr_indx_to_buffer += resp_buff_obj->client_buffer_size;
            hdr_buff_obj->curr_indx_to_buffer += resp_buff_obj->client_buffer_size;
        }

        resp_buff_obj->total_bytes_already_read += resp_buff_obj->curr_indx_to_buffer;



        /* save the OFS object pointer in the HttpSession buffer_ptr */
        /* the data will be read directly into here from the socket */

        resp_buff_obj->client_buffer = (UBYTE *)buff_ptr;

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadingObjectData",
                    "notify_cb[%d],indx_to_buff[%d],content.size[%d] ",
                    HttpSession->acq_params.notify_cb,
                    resp_buff_obj->curr_indx_to_buffer,
                    HttpSession->parsed_response.content.size));

        if(resp_buff_obj->total_bytes_already_read >= HttpSession->parsed_response.content.size)
        {
            /* Data completely read - So, complete READ */
            SendReadObjResponse(HttpSession, READ_COMPLETED);
        }

        if((HttpSession->acq_params.notify_cb != NULL) &&
                ((resp_buff_obj->curr_indx_to_buffer >= resp_buff_obj->client_buffer_size) ||
                 (resp_buff_obj->total_bytes_already_read >= HttpSession->parsed_response.content.size)))
        {
            if(resp_buff_obj->total_bytes_already_read >= HttpSession->parsed_response.content.size)
            {
                response_handler->notify_download_complete_to_actual_client(HttpSession);
            }
            else
            {
                response_handler->notify_download_progress_to_actual_client(HttpSession);
            }

            resp_buff_obj->client_buffer        = NULL;
            resp_buff_obj->curr_indx_to_buffer  = 0;

        }

        if(resp_buff_obj->total_bytes_already_read >= HttpSession->parsed_response.content.size)
        {
            CloseSessionWithoutClosingSocketAndDispatchNextRequest(HttpSession);
            ReleaseMemory (memory_object);
        }
        else
        {
            if (hdr_buff_obj->curr_indx_to_buffer >= memory_object->size)
            {
                ReleaseMemory (memory_object);
                HttpSession->state = READING_OBJECT;
            }
        }
    }

}


/******************************************************************************
 *
 *  Function Name : ObjectLengthAcquired
 *
 *  Description   : Copies the previously acquired data from the buffer chain
 *                  to the buffer space allocated by OFS.
 *                :
 *  Input Params  : p_session   SOCKET_SESSION pointer
 *                : payload     HTTP_PL_READ_OBJECT pointer
 *
 *  Output Params : none
 *  Returns       : void
 ******************************************************************************/
static void ObjectLengthAcquired(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload)
{

  ULONG  transfer_bytes;
  char *dest_buff;

  /* get buffer address - allocated by OFS */
  dest_buff =(char*)payload->ptr_object;

  /* ensure we copy no more than the space allocated */
  transfer_bytes = min(HttpSession->parsed_response.content.size,payload->object_size);


  /* Safety First: ignore the data if there seems to be too much! */
  if (transfer_bytes > 0)
  {
    /* copy the rest of http response */
    (void)memcpy(dest_buff, HttpSession->resp_buff_obj.client_buffer, transfer_bytes);
  }
  
  if (transfer_bytes == HttpSession->parsed_response.content.size)
  {
    SendReadObjResponse(HttpSession, READ_COMPLETED);
  }
  else
  {
    SendReadObjResponse(HttpSession, READ_FAILED);
    HttpSession->http_socket_object.close_sock_pending = TRUE;
  }

  ReleaseMemory(&HttpSession->resp_buff_obj.http_internal_memory);
  
  HttpSession->http_socket_object.persistent_conn_used = FALSE;
  TidySocketConnection(HttpSession);
  (void)DispatchNextHttpRequest(TRUE,IsHttpSecureUsed(HttpSession));
}

void ReadObjectToOFSMemory(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload)
{

    if (ABANDON_READ == payload->action_status)
    {
        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ReadObjectToOFSMemory", "ABANDON READ!"));
        CloseCurrentSessionAndDispatchNext(HttpSession);
        return;

    }

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ReadObjectToOFSMemory",
                "object_size = %d",
                payload->object_size));

    if (HttpSession->state == OBJECT_LENGTH_KNOWN)
    {
        /* data has still to be read from the socket */
        CopyRemainingDataAndMoveState(HttpSession, payload);
    }
    else
    {
        ObjectLengthAcquired(HttpSession, payload);
    }

    if (HttpSession->state != DISCONNECTED)
    {
        RequestPollTimer();
    }


}

BOOLEAN HandleReadObjectLengthKnown(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload)
{
    if (IsHttpErrorResponseHandlingPossible(HttpSession))
        CopyRemainingDataAndMoveState(HttpSession, payload);
    else
        ReadingObjectData((char *)payload->ptr_object, HttpSession);

    return TRUE;
}

BOOLEAN HandleReadReadingObject(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload)
{
    RESPONSE_BUFFER_OBJECT *resp_buff_obj=NULL;
    resp_buff_obj = &(HttpSession->resp_buff_obj);

    resp_buff_obj->client_buffer = payload->ptr_object;
    resp_buff_obj->client_buffer_size= payload->object_size;
    resp_buff_obj->curr_indx_to_buffer = 0;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleReadReadingObject",
                "client_buffer = [%d] client_buffer_size = [%d]",
                HttpSession->resp_buff_obj.client_buffer,
                resp_buff_obj->client_buffer_size));
    return TRUE;
}

void ReadObjectToClientMemory(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload)
{
    RESPONSE_BUFFER_OBJECT *resp_buff_obj=NULL;
    resp_buff_obj = &(HttpSession->resp_buff_obj);

    if (payload->ptr_object!= NULL && gpf_ReadObjectToClientMemory[HttpSession->state])
    {
        resp_buff_obj->client_buffer_size = payload->object_size;
        gpf_ReadObjectToClientMemory[HttpSession->state](HttpSession, payload);
    }
}


/******************************************************************************
 *
 *  Function Name : ActionHttpReadObj
 *  Description   : store acquired object data into memory address specified.
 *                  The status of the read, number of bytes read may be
 *                  reported to the OFS task if all of the data has already
 *                  been acquired.
 *                  At the end of a read, socket is relinguished if connection
 *                  has been closed, followed by dispatching any pending request
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload Contains object reference and memory location
 *                  for the acquired data
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpReadObj(HTTP_PL_READ_OBJECT *payload)
{
    HTTP_SESSION *HttpSession;

    HttpSession = IterateThroughSocketSessionsTo((PSESSIONSTRATEGY) IsPsessionObjectIdMatchWithPayloadObjectId, (void *)payload);

    if (HttpSession != NULL)
        HttpSession->acq_params.ReadObjectToMemory(HttpSession,payload);

}

//think addr_object and copy count should go as a single data structure.
INLINE void InitCurrentSessionHttpObjectWithRequiredParameter(SOCKET_TYPE socket_type,
        ADDR_OBJECT *local_addr,
        UBYTE copy_count,
        BOOLEAN http_is_streamingdata,
        HTTP_SOCKET_OBJECT *current_session_http_object)
{
    current_session_http_object->socket_idle_timer          = 0;
    current_session_http_object->socket_obj.sec_sock_ref    = 0;
    current_session_http_object->socket_obj.socket_number   = BAD_SOCKET;
    current_session_http_object->socket_obj.socket_type     = socket_type;
    current_session_http_object->http_is_streaming_data     = http_is_streamingdata;

    memset(current_session_http_object->address, 0,
            sizeof(current_session_http_object->address));

    CopyAddressFromSourceToDestination(local_addr,
            current_session_http_object->address,
            copy_count);

    current_session_http_object->max_number_of_addresses = copy_count;
    current_session_http_object->current_address_index = 0;
}

void CopyAddressFromSourceToDestination(ADDR_OBJECT *source_addr,
        ADDR_OBJECT* destination_addr,
        UBYTE number_of_address_to_copy)
{
    UBYTE iterator;

    for(iterator = 0; iterator < number_of_address_to_copy; iterator++)
    {
        memcpy(&(destination_addr[iterator]), &(source_addr[iterator]) , sizeof(ADDR_OBJECT));
    }
}

INLINE HTTP_SOCKET_OBJECT* GetCurrentSessionHttpObject(HTTP_SESSION *HttpSession)
{
    return &(HttpSession->http_socket_object);
}

void InitializeSocketSessionData(HTTP_SESSION *HttpSession,
                                        ADDR_OBJECT *addr,
                                        UBYTE copy_count,
                                        SOCKET_TYPE socket_type,
                                        BOOLEAN security_used,
                                        BOOLEAN http_is_streamingdata)
{
    (void)memset(&HttpSession->parsed_response.cache_control_info,0,sizeof(CACHE_CONTROL_VALUE));

    if (security_used == TRUE)
        HttpSession->http_socket_object.IsSecureSocket = TRUE;

    //Init current session http object with Requred Parameters
    InitCurrentSessionHttpObjectWithRequiredParameter(socket_type,
            addr,
            copy_count,
            http_is_streamingdata,
            GetCurrentSessionHttpObject(HttpSession));
}

STRATEGY_RET_STATUS FindOldestIdleSocketEntry_stragegy(HTTP_SESSION *current_session,
        void *strategy_pload)
{
    OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD* old_idle_strategy_pload = (OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD*)strategy_pload;

    if(current_session->state== IDLE)
    {
        if((old_idle_strategy_pload->oldest_idle_session == NULL) ||
                (old_idle_strategy_pload->older_idle_timer_val < current_session->http_socket_object.socket_idle_timer))
        {
            old_idle_strategy_pload->oldest_idle_session = current_session;
            old_idle_strategy_pload->older_idle_timer_val = current_session->http_socket_object.socket_idle_timer;
        }
    }

    return CONTINUE;
}

HTTP_SESSION * FindOldestIdleSocket(void)
{
    OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD old_idle_strategy_pload;

    old_idle_strategy_pload.older_idle_timer_val = 0;
    old_idle_strategy_pload.oldest_idle_session = NULL;

    IterateThroughSocketSessionsTo(FindOldestIdleSocketEntry_stragegy,(void*)&old_idle_strategy_pload);

    return old_idle_strategy_pload.oldest_idle_session;
}

HTTP_SESSION * CreateDisconnectedEntryFromOldestIdle(void)
{
    HTTP_SESSION *ret_socket_session = FindOldestIdleSocket();

    if(ret_socket_session != NULL)
        CloseCurrentSession(ret_socket_session);

    return ret_socket_session;
}

 STRATEGY_RET_STATUS FindDisconnectedSocketEntry_stragegy(HTTP_SESSION *current_session,
        void *strategy_pload)
{
    if(current_session->state == DISCONNECTED)
        return BREAK_WITH_SUCCESS;

    return CONTINUE;
}

INLINE HTTP_SESSION * FindFirstDisconnectedEntry(void)
{
    return IterateThroughSocketSessionsTo(FindDisconnectedSocketEntry_stragegy,NULL);
}

INLINE BOOLEAN IsSocketIdleAndSecure(HTTP_SESSION *HttpSession)
{
    return (BOOLEAN)(IsHttpSecureUsed(HttpSession) && (HttpSession->state == IDLE));
}

STRATEGY_RET_STATUS FindFirstIdleSecureSocket_strategy(HTTP_SESSION *HttpSession, void *payload)
{
    if(IsSocketIdleAndSecure(HttpSession))
        return BREAK_WITH_SUCCESS;

    return CONTINUE;
}

INLINE HTTP_SESSION *FindFirstIdleSecureSocket(void)
{
    return IterateThroughSocketSessionsTo(FindFirstIdleSecureSocket_strategy,NULL);
}

BOOLEAN GetMatchingAddressIndex(PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload, ADDR_OBJECT *peer_addr,SOCKET_OBJECT *socket_obj)
{
    UBYTE indx = 0;
    for(indx = 0; indx < addresses_to_match_pload->number_of_address; indx ++)
    {
        if (socket_obj->IsBothAddressesSame(peer_addr,&addresses_to_match_pload->addresses_to_match[indx]))
        {
            addresses_to_match_pload->match_index = indx;
            memcpy(&addresses_to_match_pload->peer_address,peer_addr,sizeof(ADDR_OBJECT));
            return TRUE;
        }

    }
    return FALSE;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
INLINE BOOLEAN CanWeReUseSession(SOCKET_OBJECT *socket_obj, HTTP_SESSION *temp_session, NW_DEV_TYPE nw_pref_setting)
#else
INLINE BOOLEAN CanWeReUseSession(SOCKET_OBJECT *socket_obj, HTTP_SESSION *temp_session)
#endif
{

    return (BOOLEAN)((FALSE == socket_obj->IsSocketClosedByPeer(socket_obj))
            &&(temp_session->parsed_response.max_requests > 0)
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
            && ((nw_pref_setting == INVALID_DEV)
                    ||( nw_pref_setting == socket_obj->sock_bound_to_interface))
#endif
                );
}

INLINE BOOLEAN SocketSessionIsIdleAndNotSecure(HTTP_SESSION *HttpSession)
{
    return ((HttpSession->state == IDLE && !(IsHttpSecureUsed(HttpSession)))? TRUE : FALSE);
}

STRATEGY_RET_STATUS FindFirstIdleNonSecureSocket_strategy(HTTP_SESSION *HttpSession, void *strategy_args)
{
    SOCKET_OBJECT *current_session_socket_object = &HttpSession->http_socket_object.socket_obj;
    PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload = (PERSITENT_CONN_STRATEGY_PLOAD *)strategy_args;
    ADDR_OBJECT peer_addr;

    if (SocketSessionIsIdleAndNotSecure(HttpSession))
    {
        if(current_session_socket_object->GetPeerAddress(current_session_socket_object,&peer_addr) == 0)
        {
            addresses_to_match_pload->match_index = INVALID_MATCHING_INDEX;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
            if(CanWeReUseSession(current_session_socket_object, HttpSession, addresses_to_match_pload->nw_pref_setting))
#else
            if(CanWeReUseSession(current_session_socket_object, HttpSession))
#endif                
            {
                if( TRUE == GetMatchingAddressIndex(addresses_to_match_pload, &peer_addr,current_session_socket_object))
                    return BREAK_WITH_SUCCESS;

            }
        }
    }

    return CONTINUE;
}

void InitialisePersistenConnectionStrategy(ADDR_OBJECT *addresses_to_match, UBYTE number_of_address, PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload)
{
    addresses_to_match_pload->addresses_to_match    = addresses_to_match;
    addresses_to_match_pload->match_index           = INVALID_MATCHING_INDEX;
    addresses_to_match_pload->number_of_address     = number_of_address;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    addresses_to_match_pload->nw_pref_setting = INVALID_DEV;
#endif
}

 void CopyAddressToLocalAdressWithPeerAddressInFirstPlace(ADDR_OBJECT *addr, ADDR_OBJECT *local_addr,
        ADDR_OBJECT *peer_addr, UBYTE copy_count, UBYTE first_address_index)
{
    ADDR_OBJECT *temp_address_object = &addr[first_address_index];
    ADDR_OBJECT *temp_local_address_object = &local_addr[0];
    UBYTE iterator_to_copy;
    UBYTE position_to_copy;

    CopyPeerAddressToLocalAddress(peer_addr, temp_local_address_object);

    temp_local_address_object++;
    position_to_copy = 1;
    for(iterator_to_copy = 0; iterator_to_copy < copy_count; iterator_to_copy++)
    {
        if (IsPeerAddressAlreadyNotCopied(peer_addr, temp_address_object))
        {
            IfPossibleCopyToLocalAddressAndPort(temp_address_object, temp_local_address_object, position_to_copy);
            position_to_copy++;
            temp_local_address_object++;
        }
        temp_address_object++;
    }
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS InitializeAndConnectSocketSession(ADDR_OBJECT *addr,
        BOOLEAN security_used,
        BOOLEAN http_is_streamingdata,
        SOCKET_TYPE socket_type,
        UBYTE copy_count,
        HTTP_SESSION *temp_socket_session,
        NW_DEV_TYPE *http_int_pref)
#else        
STATUS InitializeAndConnectSocketSession(ADDR_OBJECT *addr,
        BOOLEAN security_used,
        BOOLEAN http_is_streamingdata,
        SOCKET_TYPE socket_type,
        UBYTE copy_count,
        HTTP_SESSION *temp_socket_session)
#endif        
{

    InitializeSocketSessionData(temp_socket_session, addr, copy_count,socket_type,security_used, http_is_streamingdata);

    PrintAddressEntries(temp_socket_session);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    return ConnectAddressesFromCurrentIndx((temp_socket_session),http_int_pref);
#else
    return ConnectAddressesFromCurrentIndx((temp_socket_session));
#endif

}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
HTTP_SESSION *FindMatchingSocketSession(ADDR_OBJECT *addr,
        UBYTE addr_count,
        BOOLEAN security_used,
        NW_DEV_TYPE *http_int_pref)
#else
HTTP_SESSION *FindMatchingSocketSession(ADDR_OBJECT *addr,
        UBYTE addr_count,
        BOOLEAN security_used)
#endif        
{
    if(security_used == TRUE)
        return FindFirstIdleSecureSocket();
    
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    return FindSocketSessionWithExistingConnectionAndLoadAddress(addr,addr_count, http_int_pref);
#else
    return FindSocketSessionWithExistingConnectionAndLoadAddress(addr,addr_count);
#endif
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
HTTP_SESSION * FindSocketSessionWithExistingConnectionAndLoadAddress(
               ADDR_OBJECT *addresses_to_match,
               UBYTE number_of_address,
               NW_DEV_TYPE *http_int_pref)
#else               
HTTP_SESSION * FindSocketSessionWithExistingConnectionAndLoadAddress(
               ADDR_OBJECT *addresses_to_match,
               UBYTE number_of_address)
#endif               
{
    ADDR_OBJECT                     local_addr[MAX_HTTP_DNS_ADDRESSES_SUPPORTED];
    HTTP_SESSION                    *ret_socket_session = NULL;
    PERSITENT_CONN_STRATEGY_PLOAD   strategy_pload;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    USHORT indx =0;
#endif

    InitialisePersistenConnectionStrategy(addresses_to_match, number_of_address, &strategy_pload);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    /* 1) If nw_pref_setting is set with INVALID_DEV, socket selection (via. CanWeReuseSocket) will not consider it.
              This will happen if co-existence is not enabled or the pref is not set by the http request.
         2) If the Http request sets the preferences, then the first pref will be considered if the IP is acquired on it.
              If a reusable socket cannot be found on the preference, then a new socket will be created.*/
    if ((IsCoexistenceEnabled() == TRUE) && (IsBindPreferenceSet(http_int_pref) == TRUE))
    {
        strategy_pload.nw_pref_setting =  http_int_pref[0]; /* If the traffic is bound and restricted to one of the interfaces without fall-back option, then always bind to that preffered interface. ( The second interface is set as INVALID_DEV ) */
        for (indx =0 ; indx < MAX_NUM_COEXISTING_INTERFACES ; indx ++)
        {
            if ((http_int_pref[indx] != INVALID_DEV) && (IsIpAddressAcquiredForInterface(http_int_pref[indx]) == TRUE))
            {
                strategy_pload.nw_pref_setting = http_int_pref[indx];

                break;
            }
        }
    }
#endif

    ret_socket_session = IterateThroughSocketSessionsTo(FindFirstIdleNonSecureSocket_strategy,(void*)&strategy_pload);
    if(ret_socket_session != NULL && number_of_address)
    {
        CopyAddressToLocalAdressWithPeerAddressInFirstPlace(strategy_pload.addresses_to_match,
                                                            local_addr,
                                                            &strategy_pload.peer_address,
                                                            strategy_pload.number_of_address,
                                                            strategy_pload.match_index);

        number_of_address = min(MAX_HTTP_DNS_ADDRESSES_SUPPORTED, number_of_address);

        memcpy(addresses_to_match,local_addr,sizeof(ADDR_OBJECT)*number_of_address);

    }

    return ret_socket_session;
}

INLINE BOOLEAN IsPeerAddressAlreadyNotCopied(ADDR_OBJECT *peer_addr, ADDR_OBJECT *temp_address_object)
{
    return (BOOLEAN)((0 != strcmp(peer_addr->ip_addr,temp_address_object->ip_addr)) ||
            (peer_addr->port != temp_address_object->port));
}

void InitialiseHttpSocketObjectForReuse(HTTP_SOCKET_OBJECT *current_session_socket_object,
                                                SOCKET_TYPE socket_type,
                                                ADDR_OBJECT *local_addr,
                                                UBYTE addr_count)
{
    //Initialise the Http socket object For Reuse
    memset(current_session_socket_object->address, 0,
            sizeof(current_session_socket_object->address));

    addr_count = min(MAX_HTTP_DNS_ADDRESSES_SUPPORTED, addr_count);

    /* Copying all addresses to HttpSession */
    memcpy(current_session_socket_object->address, local_addr,
            ((sizeof(ADDR_OBJECT)) * addr_count));


    current_session_socket_object->max_number_of_addresses  = addr_count;
    current_session_socket_object->current_address_index    = 0;

    ResetSocketIdleTimer(current_session_socket_object);

    current_session_socket_object->socket_obj.socket_type = socket_type;
}

INLINE HTTP_SOCKET_OBJECT* GetCurrent_session_socket_object(HTTP_SESSION *current_session)
{
    return &current_session->http_socket_object;
}

STATUS PrepareSocketSessionForReuse(HTTP_SESSION *socket_session_to_reuse,
                                              BOOLEAN security_used,
                                              SOCKET_TYPE socket_type,
                                              ADDR_OBJECT *local_addr, UBYTE addr_count)
{
    if (security_used == TRUE)
        socket_session_to_reuse->http_socket_object.IsSecureSocket = TRUE;

    (void)memset(&socket_session_to_reuse->parsed_response.cache_control_info,0,sizeof(CACHE_CONTROL_VALUE));

    InitialiseHttpSocketObjectForReuse(GetCurrent_session_socket_object(socket_session_to_reuse), socket_type, local_addr,addr_count );

    PrintAddressEntries(socket_session_to_reuse);

    return OK;
}

HTTP_SESSION* GetDisconnectedSocketSession(void)
{
    HTTP_SESSION *disconnected_socket_session = FindFirstDisconnectedEntry();

    if(NULL == disconnected_socket_session)
        disconnected_socket_session = CreateDisconnectedEntryFromOldestIdle();

    return disconnected_socket_session;
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                   ADDR_OBJECT *addr,
                                   UBYTE addr_count,
                                   BOOLEAN security_used,
                                   BOOLEAN http_is_streamingdata,
                                   NW_DEV_TYPE *http_int_pref)
#else                                   
STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                   ADDR_OBJECT *addr,
                                   UBYTE addr_count,
                                   BOOLEAN security_used,
                                   BOOLEAN http_is_streamingdata)
#endif                                   
{
    int min_address_to_be_used  = min(addr_count , MAX_HTTP_DNS_ADDRESSES_SUPPORTED);
    SOCKET_TYPE socket_type     = INVALID_SOCKET_TYPE;

    socket_type = GetSocketType(addr,security_used);

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConnectSocketSession",
    "min_address_to_be_used =  [%d] socket_type[%d]",min_address_to_be_used,socket_type));

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    *HttpSession = FindMatchingSocketSession(addr,min_address_to_be_used,security_used, http_int_pref);
#else
    *HttpSession = FindMatchingSocketSession(addr,min_address_to_be_used,security_used);
#endif

    if(*HttpSession != NULL)
        return PrepareSocketSessionForReuse(*HttpSession,security_used,socket_type,addr, min_address_to_be_used);

    *HttpSession = GetDisconnectedSocketSession();

    if(NULL != *HttpSession)
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT         
        return InitializeAndConnectSocketSession(addr,
                                                 security_used,
                                                 http_is_streamingdata,
                                                 socket_type,
                                                 min_address_to_be_used,
                                                 *HttpSession,
                                                 http_int_pref);        
#else
        return InitializeAndConnectSocketSession(addr,
                                                 security_used,
                                                 http_is_streamingdata,
                                                 socket_type,
                                                 min_address_to_be_used,
                                                 *HttpSession);
#endif

    return NOT_OK;
}

INLINE void CopyPeerAddressToLocalAddress(ADDR_OBJECT *peer_addr, ADDR_OBJECT *temp_local_address_object)
{
    strcpy(temp_local_address_object->ip_addr,peer_addr->ip_addr);
    temp_local_address_object->port = peer_addr->port;
}

void IfPossibleCopyToLocalAddressAndPort(ADDR_OBJECT *temp_address_object, ADDR_OBJECT *temp_local_address_object, UBYTE position_to_copy)
{
    if(position_to_copy < MAX_HTTP_DNS_ADDRESSES_SUPPORTED)
    {
        CopyPeerAddressToLocalAddress(temp_address_object,temp_local_address_object);
    }
}

void CloseSessionAndNotifyClient(HTTP_SESSION *HttpSession, HTTP_PL_CLOSE_COMM_LINK *payload)
{
    /*Close session and notify client*/
    //commented disconnected as disconnected will automatically go to default case
    if (//(HttpSession->state != DISCONNECTED) &&
            (HttpSession->acq_params.notify_cb == payload->client_id))
    {

        switch (HttpSession->state)
        {
            case SENDING_REQUEST:
            case AWAITING_RESPONSE:
            case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
                SendResult(HttpSession, HTT_UNSPECIFIED_ERROR);
                CloseCurrentSessionAndDispatchNext(HttpSession);
                break;

            case READING_OBJECT:
            case OBJECT_LENGTH_KNOWN:
            case OBJECT_LENGTH_ACQUIRED:
            case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
                SendReadObjResponse(HttpSession, READ_FAILED);
                CloseCurrentSessionAndDispatchNext(HttpSession);
                break;

            case IDLE:
                CloseCurrentSession(HttpSession);
                break;

            default:
                break;

        }
    }
}


