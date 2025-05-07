
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "httpresponseprocessor_int.h"
#include "http_sgw.h"
#include "httpresponseprocessor.h"
#include "httprequest.h"
#include "httpsm.h"
#include "http_resp_internal.h"

#include "http_sgw.h"

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif


extern STATUS NDS_Authenticate(UBYTE nonce[35],UBYTE username[35],UBYTE response[35]);
INLINE void NotifyDownloadProgressToActualClient_Default(HTTP_SESSION * psession);
INLINE void NotifyDownloadCompleteToActualClient_Default(HTTP_SESSION * psession);
STATUS UpdateHttpDiagnosticInfo(HTTP_SESSION* HttpSession, HTT_RESULT result);
extern STATUS ReRequestMemory (MEMORY_OBJECT *new_memory_obj,ULONG ExtraSize);

PF_CHUNK_STATE gpf_chunk_handler_list[(int)TRAILER_HEADERS + 1] =
{
    HandleStateNoTransferEncoding, 
    HandleStateChunkSize, 
    HandleStateChunkData, 
    HandleStateChunkCrLf, 
    HandleStateChunkTrailor
};

//dont do any thing until client ask for it
INLINE void NotifyDownloadProgressToActualClient_Default(HTTP_SESSION * psession)
{
    return;
}
INLINE void NotifyDownloadCompleteToActualClient_Default(HTTP_SESSION * psession)
{
    return;
}

INLINE  void InitPayloadToDefault(OFS_PL_HTTP_RESULT *payload_to_send)
{
    payload_to_send->hdr_tag = NULL;
    payload_to_send->hdr_size = 0;
}

INLINE void discardContinueHeaderLength(HTTP_SESSION *HttpSession)
{
    HttpSession->parsed_response.http_continue_hdr_length = 0;
}

INLINE void initpayloadHeaderSize(HTTP_SESSION *HttpSession, OFS_PL_HTTP_RESULT *payload_to_send)
{
    payload_to_send->hdr_size = (ULONG)(HttpSession->header_buff_obj.curr_indx_to_buffer 
            - HttpSession->parsed_response.http_continue_hdr_length);
}

INLINE ULONG GetPayloadHeaderSize(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response)
{
    return (ULONG)(header_buff_obj->curr_indx_to_buffer - parsed_response->http_continue_hdr_length);
}

STATUS AllocateMemoryAndCopyHeader(HTTP_SESSION *HttpSession, MEMORY_OBJECT *memory_to_copy_data)
{

    HEADER_BUFFER_OBJECT *header_buff_obj = &HttpSession->header_buff_obj;
    HTTP_RESPONSE_HEADER *parsed_response = &HttpSession->parsed_response;
    ULONG bytes_to_copy = (ULONG)GetPayloadHeaderSize(header_buff_obj, parsed_response);

    memory_to_copy_data->size = bytes_to_copy;
    if(OK == RequestMemory(memory_to_copy_data))
    {
        memcpy(memory_to_copy_data->ptr,
                ((char *)header_buff_obj->hdr_mem_obj.ptr
                 + parsed_response->http_continue_hdr_length),
                bytes_to_copy);
        return OK;
    }

    return NOT_OK;
}

 void CopyHeaderToOfsPayload(HTTP_SESSION *HttpSession, OFS_PL_HTTP_RESULT *payload_to_send)
{
    MEMORY_OBJECT mem_obj;
    MEMORY_OBJECT *memory_to_copy_data = &mem_obj;

    InitPayloadToDefault(payload_to_send);

    //allocate memory and copy header
    if(OK== AllocateMemoryAndCopyHeader(HttpSession, memory_to_copy_data))
    {
        initpayloadHeaderSize(HttpSession, payload_to_send);
        payload_to_send->hdr_tag = memory_to_copy_data->tag;
        discardContinueHeaderLength(HttpSession);
        CMIMemoryUnlock(memory_to_copy_data->tag);
    }

    /* This is only used for posting EV_OFS_OBJ_HEADER_ACQUIRED once. */
    HttpSession->acq_params.http_response_hdr_req = FALSE;
}
INLINE BOOLEAN IsHeaderCopyRequiredAndPossible(HTTP_SESSION *HttpSession, HTT_RESULT result_code)
{
    return ((TRUE == HttpSession->acq_params.http_response_hdr_req) &&
        (HttpSession->header_buff_obj.curr_indx_to_buffer > 0) &&
        (result_code != HTT_NO_INTERNAL_RESOURCE)? TRUE : FALSE);
}

INLINE BOOLEAN ResourceIsNotRedirectedOrMoved(HTT_RESULT result_code)
{
    return ((result_code != HTT_NEW_RESOURCE_CREATED) &&
        (result_code != HTT_RESOURCE_MOVED) &&
        (result_code != HTT_RESOURCE_REDIRECTED)? TRUE : FALSE);
}
INLINE HTTP_RESPONSE_HEADER* GetSession_parsed_response(HTTP_SESSION *HttpSession)
{
    return &HttpSession->parsed_response;
}

static BOOLEAN IsRedirectedUrlNotNullInthisSocketSession(HTTP_SESSION *HttpSession)
{
    HTTP_RESPONSE_HEADER* session_parsed_response = GetSession_parsed_response(HttpSession);
    //Is Redirected URL Null in this parsed response
    return IsRedirectedUrlNotNullInThisParsedResponse(session_parsed_response);
}

static void FreeNewURLMemoryFromSocketSession(HTTP_SESSION *HttpSession)
{
    HTTP_RESPONSE_HEADER* session_parsed_response = GetSession_parsed_response(HttpSession);
    FreeNewURLMemoryFromResponseHeader(session_parsed_response);
}
INLINE BOOLEAN IsHttpSecureUsed(HTTP_SESSION *HttpSession)
{
    return (HttpSession->http_socket_object.IsSecureSocket);
}

INLINE ULONG GetContentSizeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    return session_parsed_response->content.size;
}

INLINE HTTP_TIME_STAMP GetLastModifiedFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    return session_parsed_response->content.time_stamp;
}
INLINE void* GetObjectTypeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    return session_parsed_response->content_type.tag;
}
INLINE void* GetNewUrlFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    return session_parsed_response->new_url.tag;
}

INLINE BOOLEAN IsRedirectedUrlNotNullInThisParsedResponse(HTTP_RESPONSE_HEADER *session_parsed_response)
{
    HTTP_REDIRECTED_URL * redirected_url = &session_parsed_response->new_url;
    return (BOOLEAN)(redirected_url->tag != NULL);
}



static void FillSendPayloadWithCurrentSessionResponseBody(HTTP_SESSION *HttpSession, OFS_PL_HTTP_RESULT *payload_to_send)
{
    HTTP_RESPONSE_HEADER *session_parsed_response = &HttpSession->parsed_response;

    payload_to_send->object_size        = GetContentSizeFromResponseHeader(session_parsed_response);
    payload_to_send->last_modified      = GetLastModifiedFromResponseHeader(session_parsed_response);
    payload_to_send->object_type_tag    = GetObjectTypeFromResponseHeader(session_parsed_response);
    payload_to_send->new_url            = GetNewUrlFromResponseHeader(session_parsed_response);
}

static void HandleResultPostingFailure(OFS_PL_HTTP_RESULT *payload_to_send)
{
    if(payload_to_send->hdr_tag != NULL)
    {
        (void)CMIMemoryRelease(&(payload_to_send->hdr_tag));
    }
}

 void PreparePayloadForSendingResult(HTTP_SESSION *HttpSession,
        HTT_RESULT result_code,
        OFS_PL_HTTP_RESULT *payload_to_send)
{

    payload_to_send->cache_lifetime = CalculateCacheLifeTime(&(HttpSession->parsed_response.cache_control_info));

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "PreparePayloadForSendingResult",
                "Cache Lifetime = [%lu]",payload_to_send->cache_lifetime));

    payload_to_send->hdr_tag = NULL;
    payload_to_send->hdr_size = 0;

    if (IsHeaderCopyRequiredAndPossible(HttpSession, result_code))
        CopyHeaderToOfsPayload(HttpSession, payload_to_send);

    //I think this part of the redirected url handling should be part of caller
    if((IsRedirectedUrlNotNullInthisSocketSession(HttpSession)) &&
            ResourceIsNotRedirectedOrMoved(result_code))
    {        
        FreeNewURLMemoryFromSocketSession(HttpSession);
    }
    else
    {
        FillSendPayloadWithCurrentSessionResponseBody(HttpSession, payload_to_send);
    }

    payload_to_send->object_tag = HttpSession->obj_tag;
    payload_to_send->http_result = result_code;
    payload_to_send->security_scheme = IsHttpSecureUsed(HttpSession);


}


void SendResult(HTTP_SESSION* HttpSession, HTT_RESULT result_code)
{
    OFS_PL_HTTP_RESULT payload_to_send_to_ofs;

    UpdateHttpDiagnosticInfo(HttpSession,result_code);
    PreparePayloadForSendingResult(HttpSession, result_code, &payload_to_send_to_ofs);
    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendResult",
                "Posting to Ofs Result code =  [%d]",
                result_code));

    if(OK != PostToOfsTask(&payload_to_send_to_ofs,sizeof(OFS_PL_HTTP_RESULT),OFS_EV_HTTP_RESULT))
    {
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "SendResult","PostToOfsTask FAILED!"));
        HandleResultPostingFailure(&payload_to_send_to_ofs);
    }
}

HTT_RESULT ConvertHttpStatusCodeToHttResult(HTTP_SESSION *HttpSession, ULONG status_code)
{
    HTT_RESULT result = HTT_UNSPECIFIED_ERROR;
    HEADER_BUFFER_OBJECT *hdr_buffer = &(HttpSession->header_buff_obj);
    HTTP_RESPONSE_HEADER *parsed_response = &(HttpSession->parsed_response);

    switch (status_code)
    {
        case 100: 
            /* continue response - only used by IIS and Personal
               Web Server, simply start response parsing again */
            /* in error case no need to post the header acquired event in send result */
            hdr_buffer->curr_indx_to_buffer = 0;
            result = HTT_SERVER_ERROR;
            break;

        case 206:
        case 200:    
            if ((parsed_response->content.IsContentLengthPresent) &&
                    (parsed_response->content.size == 0))
            {
                result = HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD; 
            }
            else
            {
                result = HTT_RESPONSE_RECVD_WITH_PAYLOAD;
            }
            break;

        case 201:
            /* created URL is in HttpSession->object.mvObj_newURL_tag */
            result = HTT_NEW_RESOURCE_CREATED;
            break;
        case 202:
            result = HTT_ACCEPTED_FOR_PROCESSING;
            break;
        case 204:
            result = HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD;
            break;

        case 301:   
        case 302:   
        case 307:    
            if (parsed_response->new_url.tag != NULL)
                /* new url for moved object */
                result = HTT_RESOURCE_MOVED;
            else
                result = HTT_CONTENT_GONE;
            break;
        case 303:
            /* redirected URL is in HttpSession->object.mvObj_newURL_tag */
            result = HTT_RESOURCE_REDIRECTED;
            break;
        case 304:
            result = HTT_RESOURCE_NOT_MODIFIED;
            break;

        case 400:    /* bad request */
            result = HTT_BAD_REQUEST;
            break;
        case 401:    /* Secured Gateway */
            result = HTT_UNAUTHORISED_ACCESS;
            break;
        case 403:    /* forbidden */
            result = HTT_ACCESS_FORBIDDEN;
            break;
        case 404:    /* not found */
            result = HTT_CONTENT_NOT_FOUND;
            break;
        case 410:    /* gone */
            result = HTT_CONTENT_GONE;
            break;
        case 416:    /* Requested range is not supported */
            result = HTT_REQUESTED_RANGE_NOT_SUPPORTED;
            break;


        case 500:    /* internal server error */
        case 502:    /* bad gateway */
        case 503:    /* service unavailable */
        case 504:    /* gateway timeout */
            result = HTT_SERVER_ERROR;
            break;

        default:
            result = HTT_UNSPECIFIED_ERROR;
            break;
    }
    return result;
}

 void PrintResponseHeader(HEADER_BUFFER_OBJECT *header_buff_obj)
{
    BYTE *p_response_header;

    p_response_header = (BYTE *) PseudoMalloc(header_buff_obj->hdr_mem_obj.size);

    if (NULL != p_response_header)
    {
        snprintf((char *) p_response_header, header_buff_obj->hdr_mem_obj.size, "%s", 
                (char *)header_buff_obj->hdr_mem_obj.ptr);

        #ifdef CORE_HTTPC_DBG                
        printf("\n Response = \n[%s]\n",p_response_header);
        #endif
        
        PseudoFree(p_response_header);
    }
}

static STATUS HandleHttpErrorsInStatusLine(HTTP_SESSION *HttpSession,
        HEADER_RESPONSE_HANDLER* pResponse_handler,
        HTT_RESULT result)
{


    //Handle Http Errors in Status line
    if (HTT_UNAUTHORISED_ACCESS == result)
        return pResponse_handler->unauthorized_response_handler(HttpSession, result);

    if((HTT_RESOURCE_REDIRECTED == result || HTT_RESOURCE_MOVED == result))
        return pResponse_handler->http_redirection_handler(HttpSession, result);

    if (IsHttpErrorResponseHandlingPossible(HttpSession))
        return pResponse_handler->http_400_to_600_response_handler(HttpSession,result);

    /* wait for HTTP_EV_READ_OBJ before moving any captured data */
    SendResultAndDispatchNextRequest(HttpSession, result);

    return OK;
}

 STATUS HandleChunkedData(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    STATUS status = OK;
    MEMORY_OBJECT *internal_memory = &HttpSession->resp_buff_obj.http_internal_memory;   
    InitializeChunkedDataHandler(HttpSession);

    /* content length in response header */
    AddDefaultResponseHandlerToResponseHandler(&HttpSession->response_handler);
    
    if(FALSE == HttpSession->acq_params.client_provides_memory)
    {
        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "HandleChunkedData in http internal memory", "CHUNKED"));

        HttpSession->state = READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY;
        internal_memory->size = INTERNAL_MEMORY_FOR_CHUNK_DATA_HEADER_ACQUSITION;

        RequestMemory(internal_memory);
        HttpSession->resp_buff_obj.client_buffer      = HttpSession->resp_buff_obj.http_internal_memory.ptr;
        HttpSession->resp_buff_obj.client_buffer_size = HttpSession->resp_buff_obj.http_internal_memory.size;
        HandleFullMemAllotedAquisition(HttpSession);
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                   "HandleChunkedData","HttpSession = [%p],state[%d]",
                   HttpSession,HttpSession->state));
     }
     else
     {
        HttpSession->state = READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY;
        /* wait for HTTP_EV_READ_OBJ before moving any captured data */
        SendResult(HttpSession, result);
     }
     return status;
}

 STATUS HandleLinearData(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    /* content length in response header */
    AddDefaultResponseHandlerToResponseHandler(&HttpSession->response_handler);
    HttpSession->state = OBJECT_LENGTH_KNOWN;
    /* wait for HTTP_EV_READ_OBJ before moving any captured data */
    SendResult(HttpSession, result);

    return OK;
}

STATUS HandleNoTransferEncodingData(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    InitializeNoChunkedDataHandler(HttpSession);

    AddDefaultResponseHandlerToResponseHandler(&HttpSession->response_handler);

    HttpSession->state = READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY;

    /* wait for HTTP_EV_READ_OBJ before moving any captured data */
    SendResult(HttpSession, result);
    return OK;
}

static STATUS HandleValidResponse(HTTP_SESSION *HttpSession, HTT_RESULT result)
{

    FreePostDataTag(HttpSession);
    /*if url is still in cache, discard it */
    //IfUrlIsStillInCacheDiscardIt(HttpSession);

    if (IsItLinearData(HttpSession))
        return HandleLinearData(HttpSession, result);
        
    else if(IsItNoTransferEncodedData(HttpSession))
        return HandleNoTransferEncodingData(HttpSession, result);
        
    else
        return HandleChunkedData(HttpSession, result);
}

 STATUS ProcessHttpResult(HTTP_SESSION *HttpSession, HTT_RESULT result)
{

    PrintResponseHeader(&HttpSession->header_buff_obj);

    if ((result != HTT_RESPONSE_RECVD_WITH_PAYLOAD) || IsMethod_HEAD(&(HttpSession->Request)))
        return HandleHttpErrorsInStatusLine(HttpSession,&HttpSession->response_handler,result);

    return HandleValidResponse(HttpSession, result);
}

STATUS ProcessHttpResponse(HTTP_SESSION *HttpSession)
{
    STATUS status = OK;
    HTT_RESULT result  = HTT_NO_INTERNAL_RESOURCE;
    READSTATUS rd_status;
    HTTP_RESPONSE_HEADER *response_hdr = &(HttpSession->parsed_response);
    HEADER_BUFFER_OBJECT *buffer = &(HttpSession->header_buff_obj);
    response_hdr->cookie.tag = NULL;

BEGIN_RESPONSE:     

    rd_status = PARSE_Http_Response(buffer, response_hdr);

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "PARSE_Http_Response",
                "rd_status = [%d]",rd_status));

    if (rd_status == READ_FAILURE)
    {
        status = BUFFER_EXHAUSTED; 
        HttpSession->header_buff_obj.curr_indx_to_buffer = 0;
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "ProcHTTPResponse",
                    "ERROR - ReadEntityHeaders() returns rd_status = READ_FAILURE"));
    }
    else
    {
        if(response_hdr->cookie.tag != NULL)
        {
            HTTUpdateCookieDatabase(HttpSession->acq_params.notify_cb,
                    (ADDR_OBJECT *)GetAddressFromCurrentIndex(&(HttpSession->http_socket_object)),
                    response_hdr->cookie.tag);
        }
        if(IsHttpSecureUsed(HttpSession))            
            HttpSession->parsed_response.content.time_stamp = 0;    

        if (rd_status == NO_MEMORY)
        {
            result = HTT_NO_INTERNAL_RESOURCE;
        }
        else
        {
            if((response_hdr->status_code == 100) &&
                    (response_hdr->continue_cnt < HTTP_MAX_100_CONTINUE_RESP_COUNT) )
            {
                response_hdr->continue_cnt++;
                response_hdr->http_continue_hdr_length = buffer->curr_indx_to_buffer;
                goto BEGIN_RESPONSE;
            }
            result = ConvertHttpStatusCodeToHttResult (HttpSession, response_hdr->status_code);
        }
        status = ProcessHttpResult(HttpSession, result);
    }

    return (status);
}


void IfUrlIsStillInCacheDiscardIt(HTTP_SESSION *HttpSession)
{
    if (NULL != HttpSession->Request.URL_tag)
    {
        (void)CMIMemoryRelease(&HttpSession->Request.URL_tag);
        HttpSession->Request.URL_tag = NULL;
    }
}

 STATUS HTTP_UnAuthorized_Handler_default(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    SendResultAndDispatchNextRequest(HttpSession, result);
    return OK;
}

 STATUS HTTP_Redirection_Handler_default(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    SendResultAndDispatchNextRequest(HttpSession, result);
    return OK;
}

BOOLEAN IsAuthenticationTypeDigest(HTTP_RESPONSE_HEADER *parsed_response)
{
    return ((!strcasecmp((char *)parsed_response->auth_details.attr.auth_type, 
            NDS_DIGEST_AUTHENTICATION))? TRUE : FALSE);
}

STATUS HttpAuthenticate(HTTP_RESPONSE_HEADER *parsed_response)
{

    HTTP_AUTH_ATTR *Authentication_attr = &parsed_response->auth_details.attr;

    return NDS_Authenticate(Authentication_attr->nonce,
            Authentication_attr->username,
            Authentication_attr->response);
}

STATUS HandleHttpUnAuthorizedAccess(HTTP_SESSION* HttpSession)
{

    STATUS status = OK;  

    if(IsAuthenticationTypeDigest(&HttpSession->parsed_response))
    {
        /* get username and response from verifer based upon nonce */
        status = HttpAuthenticate(&HttpSession->parsed_response);
    }  

    status = FormAndSendUnAuthorizedAccessRequest(HttpSession); 

    return status;
}

STATUS HTTP_UnAuthorized_Handler_withSGW(HTTP_SESSION *HttpSession, HTT_RESULT result)
{

    HttpSession->response_handler.unauthorized_response_handler = HTTP_UnAuthorized_Handler_default;
    if(OK == HandleHttpUnAuthorizedAccess(HttpSession)) return OK;
    else
        return HTTP_UnAuthorized_Handler_default(HttpSession, result);

}

BOOLEAN IsRedirectionPossible(HTTP_SESSION *HttpSession)
{
    if(HttpSession->acq_params.redirection_prop.num_redirects > 0)
    {
        HttpSession->acq_params.redirection_prop.num_redirects --;
        return TRUE;
    }
    else
        return FALSE;
}
static STATUS HandleRedirectionDoRedirection(HTTP_SESSION *HttpSession,HTT_RESULT result)
{
    STATUS status = OK;    

    MEMORY_TAG NewRequestTag    = NULL, 
           TempURLTag       = NULL;

    if(!IsRedirectionPossible(HttpSession))
        return HTTP_Redirection_Handler_default(HttpSession, result);


    TempURLTag                   = HttpSession->Request.URL_tag;
    HttpSession->Request.URL_tag = HttpSession->parsed_response.new_url.tag;

    NewRequestTag = (MEMORY_TAG)CopySessionDetailsForRetry(HttpSession);
    
    HttpSession->Request.URL_tag = TempURLTag;

    if(NULL != NewRequestTag )
    {
        HttpSession->http_socket_object.close_sock_pending = TRUE;
        HttpSession->http_socket_object.persistent_conn_used = FALSE;
        TidySocketConnection(HttpSession);
        HttpRequestRetry(NewRequestTag);
    }
    else
    {
        status = MEMORY_ERROR;
        SessionFailed(HttpSession,status);
    }

    return status;
}

void FreePostDataTag(HTTP_SESSION *HttpSession)
{
    if (NULL != HttpSession->Request.postData_tag)
    {
        (void)CMIMemoryRelease(&HttpSession->Request.postData_tag);
        HttpSession->Request.postData_tag = NULL;
    }
}

 HTTP_READ_STATUS GetReadCompletionStatus_default(HTTP_SESSION* psession)
{
    return READ_COMPLETED;
}

void AddDefaultResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER* response_handler)
{
    response_handler->read_completion_status_value = GetReadCompletionStatus_default;
}

void SendResultAndDispatchNextRequest(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    SendResult(HttpSession, result);
    CloseSessionAndDispatchNext(HttpSession, TRUE,IsHttpSecureUsed(HttpSession));
}


static STATUS PrepareforReadAndNotify(HTTP_SESSION *HttpSession, HTT_RESULT result)
{
    /* content length in response header */
    HttpSession->state = OBJECT_LENGTH_KNOWN;
    SendResult(HttpSession, result);

    return OK;
}
 STATUS HTTP400To600ResponseHandler_handleErrorResponseReceived(HTTP_SESSION  * psession, HTT_RESULT result)
{
    return PrepareforReadAndNotify(psession, result);
}

 STATUS HTTP400To600ResponseHandler_handlerDefault(HTTP_SESSION  * psession, HTT_RESULT result)
{
    SendResultAndDispatchNextRequest(psession, result);
    return OK;
}
INLINE BOOLEAN IsHttpErrorResponseHandlingPossible(HTTP_SESSION *HttpSession)
{
    ULONG size = HttpSession->parsed_response.content.size;
    ULONG status_code = HttpSession->parsed_response.status_code;

    return ((size > 0) && TRUE == HttpSession->acq_params.http_error_resp_required &&
        ((HTTP_RESP_STATUS_400 <= status_code) &&
         (HTTP_RESP_STATUS_600 > status_code))? TRUE : FALSE);
}
INLINE BOOLEAN IsItLinearData(HTTP_SESSION *HttpSession)
{
    HTTP_RESPONSE_HEADER *hdr = &(HttpSession->parsed_response);

    return ((hdr->content.size != 0)? TRUE : FALSE);
}

INLINE BOOLEAN IsItNoTransferEncodedData(HTTP_SESSION *HttpSession)
{
    HTTP_RESPONSE_HEADER *hdr = &(HttpSession->parsed_response); 
    return ((hdr->content.transfer_state == NO_TRANSFER_ENCODING)? TRUE : FALSE);
}
void printdatainhex(char *data, ULONG size)
{
#if 0
    printf("\n [%d] \n[", size);
    while(0 != size--)
    {
        printf("%02X:: ", *data);
        data++;
        if(!(size % 100))
            printf("\nSIZE [%d]\n", size);
    }
    printf("]\n\n");
#endif
}
void InitializeNoChunkedDataHandler(HTTP_SESSION *HttpSession)
{
    HttpSession->parsed_response.content.transfer_state = NO_TRANSFER_ENCODING;
}


void InitializeChunkedDataHandler(HTTP_SESSION *HttpSession)
{
    HttpSession->parsed_response.content.transfer_state = CHUNK_SIZE;
}

STATUS HandleReadResponseHeader(HTTP_SESSION *HttpSession)
{
    SOCKET_OBJECT *socket_obj           = &(HttpSession->http_socket_object.socket_obj);
    HEADER_BUFFER_OBJECT *hdr_buff_obj  = &(HttpSession->header_buff_obj);

    return ReadResponseHeader (hdr_buff_obj,socket_obj);

}
char *GetCurrentHdrMemoryPosition(MEMORY_OBJECT *hdr_mem_obj, ULONG    current_index)
{
    return ((char *)hdr_mem_obj->ptr) + current_index;
}

ULONG GetHdrMemoryRemBuffSize(MEMORY_OBJECT *hdr_mem_obj, ULONG    current_index)
{
    return hdr_mem_obj->size - current_index;
}

STATUS ParseCRLF(char *curr_position, ULONG *buf_size)
{
    while(*buf_size)
    {
        (*buf_size)--;
        if((*curr_position == '\n') && (*(curr_position -1) == '\r'))
        {
            HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ParseCRLF return OK",
                        "buf_size = [%d]",*buf_size));
            return OK;
        }
        curr_position++;
    }
    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ParseCRLF buf_exhausted",
                "buf_size = [%d]",*buf_size));

    return BUFFER_EXHAUSTED;
}


STATUS GetChunkSize(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response)
{
    UBYTE    ch;
    STATUS    status = BUFFER_EXHAUSTED;
    ULONG    current_index = header_buff_obj->curr_indx_to_buffer;
    ULONG    buf_size = GetHdrMemoryRemBuffSize(&header_buff_obj->hdr_mem_obj, current_index);
    ULONG    chunk_size = 0, current_index_old = buf_size;
    char        *curr_position = GetCurrentHdrMemoryPosition(&header_buff_obj->hdr_mem_obj, current_index);

    STATUS    read_status = NOT_OK;
    printdatainhex(curr_position, buf_size);
    while (buf_size)
    {
        if(isxdigit((int)(*curr_position)))
        {
            ch = (UBYTE)tolower((int)(*curr_position));
            chunk_size = (ULONG)(chunk_size * 16 + ch - ((ch <= '9') ? '0' : ('a' - 10)));
            read_status = OK;
        }
        else
        {
            if (OK != read_status )
                return ERROR;

            status = ParseCRLF(curr_position, &buf_size);
            if(status == OK)
            {
                header_buff_obj->curr_indx_to_buffer += (current_index_old - buf_size);
                parsed_response->content.size = chunk_size;
            }

            break;
        }
        curr_position++;
        buf_size--;
    }

    return status;
}

STATUS CopyChunkDataFromParsingBuffer(HEADER_BUFFER_OBJECT *header_buff_obj, 
        RESPONSE_BUFFER_OBJECT *resp_buff_obj, ULONG *remaining_chunk_size)
{
    MEMORY_OBJECT *hdr_mem_obj = &header_buff_obj->hdr_mem_obj;
    ULONG remaining_client_buf = resp_buff_obj->client_buffer_size - resp_buff_obj->curr_indx_to_buffer;
    ULONG remaining_parsing_buf = GetHdrMemoryRemBuffSize(hdr_mem_obj, header_buff_obj->curr_indx_to_buffer);
    ULONG buf_size = min(remaining_client_buf, remaining_parsing_buf);
    ULONG copy_size = min(*remaining_chunk_size, buf_size);

    if (copy_size)
    {
        memcpy(resp_buff_obj->client_buffer + resp_buff_obj->curr_indx_to_buffer,
                (char *)hdr_mem_obj->ptr + header_buff_obj->curr_indx_to_buffer,
                copy_size);

        header_buff_obj->curr_indx_to_buffer += copy_size;
        resp_buff_obj->curr_indx_to_buffer += copy_size;
        resp_buff_obj->total_bytes_already_read += copy_size;
        *remaining_chunk_size -= copy_size;
    }

    if (header_buff_obj->curr_indx_to_buffer == hdr_mem_obj->size)
    {
        header_buff_obj->curr_indx_to_buffer = 0;
        ReleaseMemory(hdr_mem_obj);
    }
    
    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "CopyChunkDataFromParsingBuffer",
                "Current_hdr_indx [%d] Current_rsp_index [%d] total_bytes_read [%d],*remaining_chunk_size[%d]",          
                header_buff_obj->curr_indx_to_buffer,
                resp_buff_obj->curr_indx_to_buffer,
                resp_buff_obj->total_bytes_already_read,*remaining_chunk_size));

    return OK;
}
STATUS ReceiveChunkDataFromSocketForNoTransferEncoding(HTTP_SESSION *HttpSession)
{

    STATUS          status = NOT_OK;
    MEMORY_OBJECT   recv_mem_obj;    

    RESPONSE_BUFFER_OBJECT *resp_buff_obj = &HttpSession->resp_buff_obj;
    SOCKET_OBJECT *sock_obj = &HttpSession->http_socket_object.socket_obj;
    
    LONG recv_size = ((LONG)resp_buff_obj->client_buffer_size-(LONG)resp_buff_obj->curr_indx_to_buffer);

    recv_mem_obj.size = recv_size;

    recv_mem_obj.ptr = resp_buff_obj->client_buffer + resp_buff_obj->curr_indx_to_buffer;
    recv_mem_obj.tag = recv_mem_obj.ptr;
    status = sock_obj->RecvData(sock_obj, &recv_mem_obj, &recv_size);

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "ReceiveChunkDataFromSocketForNoTransferEncoding ",
                "recv_size = [%d] status = [%d]",recv_size,status));

    if((status == OK) && (recv_size > 0))
    {
        resp_buff_obj->curr_indx_to_buffer += recv_size;
        resp_buff_obj->total_bytes_already_read += recv_size;

        if(resp_buff_obj->curr_indx_to_buffer >= resp_buff_obj->client_buffer_size)
        {
            HandleBufferReceptionComplete(HttpSession);
        }
        return BUFFER_EXHAUSTED;
    }

    if(recv_size == 0)
    {
        HandleFileReceptionComplete(HttpSession);
        ReleaseMemory(&HttpSession->header_buff_obj.hdr_mem_obj);
        return BUFFER_EXHAUSTED;
    }

    if(recv_size < 0)
        status = NOT_OK;

    return status;
}

STATUS ReceiveChunkDataFromSocket(RESPONSE_BUFFER_OBJECT *resp_buff_obj,
        SOCKET_OBJECT *sock_obj,LONG *copy_size)
{

    STATUS status = NOT_OK;
    MEMORY_OBJECT recv_mem_obj;
    LONG recv_size = *copy_size;

    recv_mem_obj.size = recv_size;

    recv_mem_obj.ptr = resp_buff_obj->client_buffer + resp_buff_obj->curr_indx_to_buffer; 
    recv_mem_obj.tag = recv_mem_obj.ptr;
    status = sock_obj->RecvData(sock_obj, &recv_mem_obj, &recv_size);

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "ReceiveChunkDataFromSocket ",
                "recv_size = [%d] status = [%d]",recv_size,status));

    if(status == OK && recv_size > 0)
    {
        resp_buff_obj->curr_indx_to_buffer += recv_size;
        resp_buff_obj->total_bytes_already_read += recv_size;
        return BUFFER_EXHAUSTED;
    }

    if(recv_size <= 0)
        status = NOT_OK;

    return status;
}

STATUS GetCrLF(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response)
{
    STATUS    status = OK;
    char      *current_pos  = (char *)GetCurrentHdrMemoryPosition(&header_buff_obj->hdr_mem_obj, header_buff_obj->curr_indx_to_buffer);
    ULONG     buffer_size   = GetHdrMemoryRemBuffSize(&header_buff_obj->hdr_mem_obj,header_buff_obj->curr_indx_to_buffer);
    ULONG     buff_old_size = buffer_size;

    status = ParseCRLF(current_pos, &buffer_size);
    if (status == OK)
    {
        header_buff_obj->curr_indx_to_buffer += (buff_old_size - buffer_size);
        parsed_response->content.transfer_state= CHUNK_SIZE;

    
        if(buffer_size <= 0)
            return BUFFER_EXHAUSTED;
    }

    return status;
}

STATUS HandleStateNoTransferEncoding(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone)
{
    STATUS                status;
    ULONG                 remaining_size = HTTP_HEADER_SIZE;

   CopyChunkDataFromParsingBuffer(&HttpSession->header_buff_obj,
                                  &HttpSession->resp_buff_obj, &remaining_size);
            
    status = ReceiveChunkDataFromSocketForNoTransferEncoding(HttpSession);
    return status;
}


STATUS HandleStateChunkSize(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone)
{
    STATUS status = BUFFER_EXHAUSTED;
    TRANSFER_STATE *tranfer_state = &HttpSession->parsed_response.content.transfer_state;
    ULONG chunk_start_index = HttpSession->header_buff_obj.curr_indx_to_buffer;

    HttpSession->parsed_response.content.size = 0;
    HttpSession->resp_buff_obj.total_bytes_already_read = 0;
    status = GetChunkSize(&HttpSession->header_buff_obj, &HttpSession->parsed_response);

#ifdef SUPPORTED_64_BIT_TYPES
    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkSize ",
                "CHUNK_SIZE = [%llu] ,STATUS = [%d]",HttpSession->parsed_response.content.size,status));
#else
    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkSize ",
                "CHUNK_SIZE = [%lu] ,STATUS = [%d]",HttpSession->parsed_response.content.size,status));
#endif

    if (status == BUFFER_EXHAUSTED)
    {
        HttpSession->header_buff_obj.curr_indx_to_buffer = chunk_start_index;
        HttpSession->parsed_response.content.size = 0;
        if(*RecvDone == FALSE)
        {
        status = HandleReadResponseHeader( HttpSession);
            *RecvDone = TRUE; 
        }
    }
    else if(status != ERROR && !HttpSession->parsed_response.content.size)
    {
        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkSize ",
                "Moving state to TRAILER_HEADERS"));
        *tranfer_state = TRAILER_HEADERS;
    }
    else
    {
        HttpSession->resp_buff_obj.total_bytes_already_read = 0;
        (*tranfer_state)++;
    }

    return status;
}


STATUS HandleStateChunkData(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone)
{
    STATUS                    status = BUFFER_EXHAUSTED;
    ULONG                     remaining_chunk_size = 0;
    LONG                      recv_size = 0;
    RESPONSE_BUFFER_OBJECT    *resp_buff_obj = &HttpSession->resp_buff_obj;
    HEADER_BUFFER_OBJECT      *header_buff_obj = &HttpSession->header_buff_obj;
    MEMORY_OBJECT             *hdr_mem_obj = &HttpSession->header_buff_obj.hdr_mem_obj;
    HTTP_SOCKET_OBJECT        *http_socket_object = &HttpSession->http_socket_object;
    ULONG                     data_in_parsing_buf = hdr_mem_obj->size - header_buff_obj->curr_indx_to_buffer;

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkData",
                "hdr_indx[%d],rsp_index[%d],total_bytes_read[%d]",                            
                header_buff_obj->curr_indx_to_buffer,
                resp_buff_obj->curr_indx_to_buffer,
                resp_buff_obj->total_bytes_already_read));

    remaining_chunk_size = HttpSession->parsed_response.content.size - resp_buff_obj->total_bytes_already_read;

    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "HandleStateChunkData",
                "remaining_chunk_size [%d],resp_buff_obj->client_buffer[%p]",remaining_chunk_size,resp_buff_obj->client_buffer));
                
    do 
    {
        if(!resp_buff_obj->client_buffer)
            break;
        HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "HandleStateChunkData",
                "data_in_parsing_buf [%d]",data_in_parsing_buf));    

        if(data_in_parsing_buf )
        {
            if(remaining_chunk_size)
            {
                status = CopyChunkDataFromParsingBuffer(header_buff_obj, 
                                                        resp_buff_obj,
                                                        &remaining_chunk_size);

                data_in_parsing_buf = hdr_mem_obj->size - header_buff_obj->curr_indx_to_buffer;

                HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "HandleStateChunkData",
                        "data_in_parsing_buf 2 [%d]",data_in_parsing_buf)); 
                if(data_in_parsing_buf)
                    status = OK;
            }

        }
        else
        {
            recv_size = min((resp_buff_obj->client_buffer_size - resp_buff_obj->curr_indx_to_buffer),remaining_chunk_size);
            HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "HandleStateChunkData",
                    "recv_size [%d]",recv_size)); 
            
            if((recv_size) && (*RecvDone == FALSE))
            {
                status = ReceiveChunkDataFromSocket(&HttpSession->resp_buff_obj, 
                                                    &http_socket_object->socket_obj,
                                                    &recv_size);
                *RecvDone = TRUE; 
            }    
            if (status == NOT_OK)
            {
                HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "HandleStateChunkData",
                            "ERROR -  failed to recv data from server"));           
               
                return status;  
            }
            
            remaining_chunk_size = HttpSession->parsed_response.content.size - resp_buff_obj->total_bytes_already_read;   
            HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "HandleStateChunkData",
                         "remaining_chunk_size [%d],resp_buff_obj->client_buffer[%p]",remaining_chunk_size,resp_buff_obj->client_buffer));
            status = BUFFER_EXHAUSTED;

        }

    }while (FALSE);

    if(!remaining_chunk_size)
    {
        (HttpSession->parsed_response.content.transfer_state)++;   
    } 
    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "HandleStateChunkData",
                            "resp_buff_obj->curr_indx_to_buffer[%d],resp_buff_obj->client_buffer_size[%d]",resp_buff_obj->curr_indx_to_buffer,resp_buff_obj->client_buffer_size));
    
    if(resp_buff_obj->curr_indx_to_buffer >= resp_buff_obj->client_buffer_size)
    {
        HandleBufferReceptionComplete(HttpSession);        
        status = BUFFER_EXHAUSTED;
    }
    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "HandleStateChunkData",
                "status [%d]",status));
    
    return status;        
}

STATUS HandleStateChunkCrLf(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone)
{
    STATUS status = BUFFER_EXHAUSTED;
    HEADER_BUFFER_OBJECT      *header_buff_obj = &HttpSession->header_buff_obj;
    MEMORY_OBJECT             *hdr_mem_obj = &HttpSession->header_buff_obj.hdr_mem_obj;
    ULONG                     data_in_parsing_buf = hdr_mem_obj->size - header_buff_obj->curr_indx_to_buffer;

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkCrLf",
                "hdr_indx[%d],rsp_index[%d],total_bytes_read[%d]data_in_parsing_buf[%d]",                            
                HttpSession->header_buff_obj.curr_indx_to_buffer,
                HttpSession->resp_buff_obj.curr_indx_to_buffer,
                HttpSession->resp_buff_obj.total_bytes_already_read,data_in_parsing_buf));


   if(data_in_parsing_buf < 2) /*size of CRLF*/
   {
       if(*RecvDone == FALSE)
       {
       status = HandleReadResponseHeader( HttpSession);
            *RecvDone = TRUE;            
       
       if (status == OK)
       {        
            status = GetCrLF(&HttpSession->header_buff_obj, &HttpSession->parsed_response);
            data_in_parsing_buf = hdr_mem_obj->size - header_buff_obj->curr_indx_to_buffer;
            if((status == OK) && (data_in_parsing_buf > 0) )
                return OK;
            else
            return BUFFER_EXHAUSTED;   //BUFFER_EXHAUSTED as we have done a recv and this will ensure we go to pollimer for next recv
       }       
       }
       
   }
   else
   {    
       status = GetCrLF(&HttpSession->header_buff_obj, &HttpSession->parsed_response);     
   }  

   return status;
   
}



STATUS HandleStateChunkTrailor(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone)
{

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "HandleStateChunkTrailor",
                "hdr_indx[%d],rsp_index[%d],total_bytes_read[%d]",                            
                HttpSession->header_buff_obj.curr_indx_to_buffer,
                HttpSession->resp_buff_obj.curr_indx_to_buffer,
                HttpSession->resp_buff_obj.total_bytes_already_read));
    if(HttpSession->acq_params.client_provides_memory == FALSE)
    {
        HttpSession->state = OBJECT_LENGTH_ACQUIRED;

        HttpSession->parsed_response.content.size = HttpSession->resp_buff_obj.curr_indx_to_buffer;
        SendResult(HttpSession, HTT_RESPONSE_RECVD_WITH_PAYLOAD);
        return BREAK_NOW;
    }
    else
    {
    HandleFileReceptionComplete(HttpSession);    
    ReleaseMemory(&HttpSession->header_buff_obj.hdr_mem_obj);
    return BUFFER_EXHAUSTED;
    }
}

STATUS HandleFullMemAllotedAquisition(HTTP_SESSION *HttpSession)
{
    TRANSFER_STATE transfer_state;
    STATUS status = OK;
    BOOLEAN RecvDone = FALSE;

    while(status == OK)
    {
        transfer_state = HttpSession->parsed_response.content.transfer_state;
        status = HANDLE_CHUNK_STATE(transfer_state, HttpSession,&RecvDone);
        if(status == BUFFER_EXHAUSTED)
        {
           ReRequestMemory(&HttpSession->resp_buff_obj.http_internal_memory,INTERNAL_MEMORY_FOR_CHUNK_DATA_ACQUSITION);
           HttpSession->resp_buff_obj.client_buffer      = HttpSession->resp_buff_obj.http_internal_memory.ptr;
           HttpSession->resp_buff_obj.client_buffer_size = HttpSession->resp_buff_obj.http_internal_memory.size;
           RecvDone = FALSE;
           HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                           "HandleFullMemAllotedAquisition",
                           "BUFFER_EXHAUSTED status[%d]",                            
                           status));
        }
    }
    return status;
}

STATUS HandleChunkedMemoryAquisition(HTTP_SESSION *HttpSession)
{
    TRANSFER_STATE transfer_state;
    STATUS status = OK;
    BOOLEAN RecvDone = FALSE;

    while(status == OK)
    {
        transfer_state = HttpSession->parsed_response.content.transfer_state;
        status = HANDLE_CHUNK_STATE(transfer_state, HttpSession,&RecvDone);
    }

    return status;
}

void NotifyCallbackForReceiveZero_default(HTTP_SESSION* HttpSession)
{
    return;
}

 HTTP_READ_STATUS GetReadStatusForReceiveZero_default
    (HEADER_RESPONSE_HANDLER *this_response_handler)
{
    return READ_FAILED;
}

void InitResponseHandlerToDefault(HEADER_RESPONSE_HANDLER * response_handlers)
{ 
    response_handlers->http_400_to_600_response_handler = HTTP400To600ResponseHandler_handlerDefault;
    response_handlers->http_redirection_handler = HTTP_Redirection_Handler_default;
    response_handlers->unauthorized_response_handler = HTTP_UnAuthorized_Handler_default;
    response_handlers->read_completion_status_value = GetReadCompletionStatus_default;
    response_handlers->read_status_for_receive_zero = GetReadStatusForReceiveZero_default;
    response_handlers->notify_cb_for_receive_zero = NotifyCallbackForReceiveZero_default;
    response_handlers->notify_download_progress_to_actual_client = NotifyDownloadProgressToActualClient_Default;
    response_handlers->notify_download_complete_to_actual_client = NotifyDownloadCompleteToActualClient_Default;
}


void AddSgwProcessorToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{ 
    response_handlers->unauthorized_response_handler = HTTP_UnAuthorized_Handler_withSGW;
}
void AddRedirectionHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->http_redirection_handler = HandleRedirectionDoRedirection;
}
 HTTP_READ_STATUS GetReadCompletionStatus_ErrorResponse(HTTP_SESSION* psession)
{
    return READ_ERROR_RESPONSE_COMPLETED;
}

 HTTP_READ_STATUS GetReadStatusForReceiveZero_lastChunkRequired
    (HEADER_RESPONSE_HANDLER *this_response_handler)
{
    return READ_COMPLETED;
}

void AddLastChunkRequiredToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->read_status_for_receive_zero = GetReadStatusForReceiveZero_lastChunkRequired;
}

void AddErrorResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->read_completion_status_value = GetReadCompletionStatus_ErrorResponse;
    response_handlers->http_400_to_600_response_handler = HTTP400To600ResponseHandler_handleErrorResponseReceived;
    //Srini fix me :- this behaviour is only based on flag. what if both the flags are set??
    response_handlers->unauthorized_response_handler = HTTP400To600ResponseHandler_handleErrorResponseReceived;
}

void InitializeOfsChunkAcqPayloadUsingSocketSession(PL_OFS_CHUNK_ACQUIRED *notify_pload,
        HTTP_SESSION *HttpSession)
{


    notify_pload->object_tag = HttpSession->obj_tag;
    notify_pload->chunk_start_address = (UBYTE *)HttpSession->resp_buff_obj.client_buffer;
    notify_pload->chunk_size = HttpSession->resp_buff_obj.curr_indx_to_buffer;

    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "InitializeOfsChunkAcqPayloadUsingSocketSession",
                "notify_pload->chunk_size = [%0d]",
                notify_pload->chunk_size));   

}


INLINE HTTPFNCLBK GetCallback(HTTP_SESSION *HttpSession)
{
    return HttpSession->acq_params.notify_cb;
}

INLINE void NotifyCallbackForReceiveZeroExecute(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired)
{
    //    GetCallback(HttpSession)(EV_OFS_ACQUISITION_STOPPED, pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));
    HttpSession->acq_params.notify_cb(EV_OFS_ACQUISITION_STOPPED,pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));

}

 void NotifyCallbackForReceiveZero(HTTP_SESSION* HttpSession)
{
    PL_OFS_CHUNK_ACQUIRED pl_chunk_acquired;

    InitializeOfsChunkAcqPayloadUsingSocketSession(&pl_chunk_acquired, HttpSession);

    HttpSession->resp_buff_obj.client_buffer = NULL;
    pl_chunk_acquired.flag = OFS_FINAL_CHUNK_ARRIVED;
    NotifyCallbackForReceiveZeroExecute(HttpSession, &pl_chunk_acquired);
}

void AddReceiveZeroResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->notify_cb_for_receive_zero = NotifyCallbackForReceiveZero;
}
INLINE void NotifyActualClientAboutDownloadCompleteExecute(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired)
{  
    HTTPC_EXT_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "NotifyActualClientAboutDownloadCompleteExecute",
                "notify_cb= [%p]",
                HttpSession->acq_params.notify_cb));

    //GetCallback(HttpSession)(EV_OFS_CHUNK_ACQUIRED, pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));
    HttpSession->acq_params.notify_cb(EV_OFS_CHUNK_ACQUIRED, pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));
}

void NotifyActualClientAboutDownloadComplete(HTTP_SESSION *HttpSession)

{
    PL_OFS_CHUNK_ACQUIRED pl_chunk_acquired;

    pl_chunk_acquired.flag = OFS_FINAL_CHUNK_ARRIVED;

    InitializeOfsChunkAcqPayloadUsingSocketSession(&pl_chunk_acquired, HttpSession);
    HttpSession->resp_buff_obj.client_buffer = NULL;
    NotifyActualClientAboutDownloadCompleteExecute(HttpSession, &pl_chunk_acquired);
}




void NotifyDownloadStatusToActualClientExecuteCallback(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired)
{
    HttpSession->acq_params.notify_cb(EV_OFS_CHUNK_ACQUIRED, pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));
    //GetCallback(HttpSession)(EV_OFS_CHUNK_ACQUIRED, pl_chunk_acquired, sizeof(PL_OFS_CHUNK_ACQUIRED));
}

void NotifyDownloadStatusToActualClient(HTTP_SESSION *HttpSession)
{
    PL_OFS_CHUNK_ACQUIRED pl_chunk_acquired;

    InitializeOfsChunkAcqPayloadUsingSocketSession(&pl_chunk_acquired, HttpSession);

    HttpSession->resp_buff_obj.client_buffer = NULL;    
    pl_chunk_acquired.flag = OFS_CHUNK_ARRIVED;

    NotifyDownloadStatusToActualClientExecuteCallback(HttpSession, &pl_chunk_acquired);
}

void AddDownloadCompleteHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->notify_download_complete_to_actual_client = NotifyActualClientAboutDownloadComplete;
}

void AddDownloadStatusHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers)
{
    response_handlers->notify_download_progress_to_actual_client = NotifyDownloadStatusToActualClient;
}



