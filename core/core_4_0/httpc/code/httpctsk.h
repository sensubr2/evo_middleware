/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    httpc
*  File Name           :    httpctsk.h
*  Author              :    R.Mckee
*  Originated          :
*
*  Description         :    The HTTP Client Task header file
*                      :
******************************************************************************
*
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   MCKEER  $$Date:   Mar 10 2003 14:14:58  $
*
******************************************************************************/

#ifndef HTTP_TASK_HEADER_INC
#define HTTP_TASK_HEADER_INC

#include "http_header.h"
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "httpcrequestpayload.h"
#include "DnsMediator.h"
#include "http_defines.h"
#include "socket_selection.h"






/***********************************
 Constants
************************************/

#ifndef MAX_HTTP_SESSIONS
#define MAX_HTTP_SESSIONS       32 /* maximum number of concurrent requests */
#endif

/* There can be 8 concurrent http clients */
/* Each cleint can open 4 concurrent http objects as MAX_SOCKET_SESSIONS = 4 */

#define MAX_NUM_CONCURRENT_HTTP_CLIENTS   (MAX_NUM_CONCURRENT_OFS_SESSIONS)

#define min(a,b) (((a) < (b)) ? (a) : (b))

/* Additional STATUS values to the global OK (0), NOT_OK (1) and ERROR (0xFFFF) */
#define MEMORY_ERROR                     2
#define HTTPC_SOCKET_ERROR               3
#define SERVER_ABORT_ERROR               6
#define MAX_DNS_ADDR_REC_REACHED_ERROR   7

#define HTTP_HEADER_SIZE     (512)  /* nominal size for an HTTP header */

/* server types */
#define PROXY                 1
#define NON_PROXY             0

/* http port */
#define TCP_HTTP_PORT         80    /* default port for HTTP on TCP listing */

/* https port */
#define TCP_HTTPS_PORT        443   /* port nominated for HTTPS */

/* text line ending characters */
#define SPACE                 0x20
#define CARRIAGE_RETURN       0x0D
#define HORIZONTAL_TAB        0x09
#define LINE_FEED             0x0A
#define SEMI_COLON            0x3B  
#define INVALID_TIMESTAMP_VALUE  (0xFFFFFFFF)


/***********************************
 Enum definitions
************************************/


/* Operational state of a HTTP_SESSION */
typedef enum session_state
{
  DISCONNECTED = 0,
  SENDING_REQUEST,
  AWAITING_RESPONSE,
  OBJECT_LENGTH_KNOWN,
  READING_OBJECT,
  READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY, /* (CQ893505) Data needs to be read to HTTP int memory */
  READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY, /* Data needs to be read to client provided memory */
  OBJECT_LENGTH_ACQUIRED,
  IDLE
}SESSION_STATE;

/* Operational state of an object transfer */

/* http message headers */
typedef enum _http_hdr
{
  GET_REQ_LINE = 0,
  HEAD_REQ_LINE,
  POST_REQ_LINE,
  HDR_NO_CACHE,
  HDR_ACCEPT_ALL,
  HDR_ACCEPT_HTML,
  HDR_HOST,
  HDR_DATE_CONDITIONAL,
  HDR_USER_AGENT,
  HDR_CONTENT_TYPE,
  HDR_CONTENT_LENGTH,
  HDR_CONNECTION,
  HDR_RANGE,
#ifdef HTTP_SGW_USED
  HDR_AUTHORIZATION,
  HDR_COOKIE,
#endif /* HTTP_SGW_USED */
  EMPTY_LINE,
  HDR_END
}HTTP_HDR;

/* f_pendlist_head queues */
enum HTTP_QUEUE_TYPE {
  HTTP_REQUEST_Q,
  HTTPS_REQUEST_Q,
  NUM_HTTP_QUEUES
};

/* CQ 982743 - HTTP prioritization required for Streaming and Background data*/
typedef enum tag_processed__
{
    NOT_HANDLED = 0,
    HANDLED =1,
    HANDLING_DIFFERED =2
}HANDLE_STATUS;


#ifndef __HAVE_HTTP_TIME_STAMP
#define __HAVE_HTTP_TIME_STAMP
typedef ULONG HTTP_TIME_STAMP;
#endif /*__HAVE_HTTP_TIME_STAMP*/


/* token text string */
typedef struct _http_std_token
{
  HTTP_HDR tokenType;
  char *tokenText;
}HTTP_STD_TOKEN;

struct tag_response_handler__;
typedef struct tag_response_handler__ HEADER_RESPONSE_HANDLER;

struct http_acquisition_params;
typedef struct http_acquisition_params HTTP_ACQUISITION_PARAMS;

struct http_session_details;
typedef struct http_session_details HTTP_SESSION;

typedef STATUS (*UNAUTHORIZED_HANDLER)(HTTP_SESSION * HttpSession, HTT_RESULT result_code);
typedef STATUS (*HTTP_4XX_TO_6XX_HANDLER)(HTTP_SESSION * HttpSession, HTT_RESULT result_code);
typedef STATUS (*REDIRECTION_HANDLER)(HTTP_SESSION *HttpSession, HTT_RESULT result_code);
typedef HTTP_READ_STATUS (*GetReadCompletionStatus)(HTTP_SESSION* HttpSession);
typedef HTTP_READ_STATUS (*GetReadStatusForReceiveZero)(HEADER_RESPONSE_HANDLER *this_response_handler);
typedef void (*NOTIFYCALLBACKFORRECEIVEZERO)(HTTP_SESSION* HttpSession);
typedef void (*NOTIFY_DOWNLOAD_PROGRESS_TO_ACTUAL_CLIENT)(HTTP_SESSION * HttpSession);
typedef void (*NOTIFY_DOWNLOAD_COMPLETE_TO_ACTUAL_CLIENT)(HTTP_SESSION * HttpSession);


struct tag_response_handler__
{
    UNAUTHORIZED_HANDLER                    unauthorized_response_handler;
    HTTP_4XX_TO_6XX_HANDLER                 http_400_to_600_response_handler;
    REDIRECTION_HANDLER                     http_redirection_handler;
    GetReadCompletionStatus                 read_completion_status_value;
    GetReadStatusForReceiveZero             read_status_for_receive_zero;
    NOTIFYCALLBACKFORRECEIVEZERO            notify_cb_for_receive_zero;
    NOTIFY_DOWNLOAD_PROGRESS_TO_ACTUAL_CLIENT notify_download_progress_to_actual_client;
    NOTIFY_DOWNLOAD_COMPLETE_TO_ACTUAL_CLIENT notify_download_complete_to_actual_client;

    HTTP_SESSION* parent_socket_session;
};

void ReadDataToClientMemory(HTTP_SESSION *HttpSession);
void ReadDataToOFSMemory(HTTP_SESSION *HttpSession);
void ReadObjectToClientMemory(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);
void ReadObjectToOFSMemory(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);


typedef void (*READ_DATA_TO_MEMORY)(HTTP_SESSION *HttpSession);
typedef void (*READ_OBJECT_TO_MEMORY)(HTTP_SESSION *HttpSession,HTTP_PL_READ_OBJECT *payload);


struct http_acquisition_params
{
    READ_DATA_TO_MEMORY     ReadDataToMemory;
    READ_OBJECT_TO_MEMORY   ReadObjectToMemory;    
    BOOLEAN                 client_provides_memory;
    HTTPFNCLBK              notify_cb;    
    BOOLEAN                 http_response_hdr_req;
    ULONG                   obj_acquisition_timeout;
    HTTP_HEADER_TYPE        header_type_bitmask;
    MEMORY_TAG              http_std_or_full_hdr_tag;
    ULONG                   http_std_or_full_hdr_size;
    MEMORY_TAG              http_client_proprietary_hdr_tag;
    ULONG                   http_client_proprietary_hdr_size;    
    OFS_HTTP_VALIDATION_MODEL validation_object;
    BOOLEAN                 http_last_chunk_required;   /* used for getting last chunk of data during an error */
    OFS_HTTP_REDIRECTION_PROPERTY redirection_prop;  /* CQ784007-Enhancement for HTTP redirection support. */
    BOOLEAN                 http_error_resp_required;       /* CQ 1000971 - HTTP error status response handling in core HTTP client */
};

typedef struct _request_details_
{
    HTTP_HEADER               RequestHeader;
    ULONG                     Method;                   /* either GET or POST or HEAD request */
    MEMORY_TAG                postData_tag;             /* NULL if no attached data */
    ULONG                     postData_size;            /* zero if no attached data */    
    MEMORY_TAG                URL_tag;                  /* Full Path i.e. FQDN+File Path */    
    HTTP_OBJECT_TIMESTAMP     last_modified;    
}HTTP_REQUEST_OBJECT;


/* Http session details */
struct http_session_details
{
    /* All socket communication stuffs goes here. In-future Add any socket related functionality here only .*/

    HTTP_SOCKET_OBJECT        http_socket_object;    

    /* Helps in formation of request. In-future Add any member for Request here only .*/

    HTTP_REQUEST_OBJECT       Request;      

    /* Helps in response handling. In-future Add any new member to respective group only .*/
    HTTP_RESPONSE_HEADER      parsed_response;
    HEADER_RESPONSE_HANDLER   response_handler;
    RESPONSE_BUFFER_OBJECT    resp_buff_obj;
    HEADER_BUFFER_OBJECT      header_buff_obj;
    
    HTTP_ACQUISITION_PARAMS   acq_params;    
    OBJ_TAG                   obj_tag;                  /* object associated with the session */
    SESSION_STATE             state;                    /* operational state of the session */    
};



/* message header text string */
typedef struct _hdr_pool
{
  HTTP_HDR hdrType;
  char *hdrText;
}HDR_POOL;

/***********************************
 External function prototypes
************************************/

#ifdef DEBUG
extern void debug_error(char *string, int type, long val1, long val2);
#endif

void NotifyAbortedRequest(OBJ_TAG obj_tag, BOOLEAN security_scheme);
extern STATUS QueueHttpRequest(HTTP_REQUEST *p_NewReq, MEMORY_TAG NewReq_tag);

void postToHttpTask(void *payload, ULONG size_data, ULONG event);
STATUS postToHttpTaskWithRet(void *payload, ULONG size_data, ULONG event_to_post);
void InitHttpObject(HTTP_SESSION *HttpSession,HTTP_REQUEST *p_http_req);


/***********************************
  Local functions
************************************/
#if 0
static void InitHttpc(void);


/*CQ978339*/ /*CQ1146554*/
static STATUS ConnectHttp(NET_LOC *p_dest_host,
                          HTTP_SESSION **HttpSession,
                          BOOLEAN security_used,
                          BOOLEAN http_is_streamingdata,
                          SERVER_INFO server_info,
                          DNS_RESP *addr);
#endif

STATUS ConnectAndSendHttpRequest(DNS_RESP *dns_resp,HTTP_REQUEST *p_http_req,UBYTE *p_relativeUli);
void HttpPostResultToOFS(HTTP_REQUEST* p_http_req , HTT_RESULT result);
STATUS InitHTTPRequest(HTTP_SESSION *HttpSession,
                                   const HTTP_URL *p_url,
                                   HTTP_CONNECTION *htt_conn);


/*Function Prototypes*/
BOOLEAN IsPendingRequestToBeDispatched (void);
STATUS AddNewRequestToQueueAndDispatch (PENDING_REQ_ENTRY *p_Entry, BOOLEAN security_used);
USHORT PostHttpRequestToHttpTaskToTrigger (PENDING_REQ_ENTRY *p_Entry);

void CreateHttpRequestSem(void);
void CompareAcqPriorityAndAppendRequest (PENDING_REQ_ENTRY *p_Entry, BOOLEAN security_used);
void DecrementConcurrentHttpRequestCount (BOOLEAN security_used);
void IncrementConcurrentSecureHttpRequestCount (void);
void IncrementConcurrentNonSecureHttpRequestCount (void);
void SetRedirectionNumber(HTTP_SESSION *HttpSession,HTTP_REQUEST *p_http_req);

PENDING_REQ_ENTRY * GetNextEntryFromNonSecureHttpRequestQueue (void);
PENDING_REQ_ENTRY * GetNextEntryFromSecureHttpRequestQueue (void);
PENDING_REQ_ENTRY * GetNextEntryFromPendingRequestQueue(BOOLEAN security_used);

INLINE BOOLEAN IsMethod_GET(HTTP_REQUEST_OBJECT *Request);
INLINE BOOLEAN IsMethod_HEAD(HTTP_REQUEST_OBJECT *Request);
INLINE BOOLEAN IsMethod_POST(HTTP_REQUEST_OBJECT *Request);
INLINE void DoNotCacheIfRequestIsAQuery(HTTP_URL *URLObject,HTTP_SESSION *HttpSession);
void InitHttpcAcquisitionParams(HTTP_ACQUISITION_PARAMS   *acq_params, HTTP_REQUEST *p_http_req);
void InitRequestObject(HTTP_REQUEST_OBJECT *Request,HTTP_REQUEST *p_http_req);
void InitHttpSocketObject(HTTP_SOCKET_OBJECT *http_socket_object,HTTP_REQUEST *p_http_req);
void InitRespBufferObject(RESPONSE_BUFFER_OBJECT *resp_buff_obj);
void InitHeaderBufferObject(HEADER_BUFFER_OBJECT *header_buff_obj);


#endif /* HTTP_TASK_HEADER_INC*/

