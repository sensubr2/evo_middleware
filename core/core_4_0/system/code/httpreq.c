/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Generic
*  Task/Module Name    : SYSTEM
*  File Name           : httpreq.c
*  Author              : Madhusudhan N/Felix J
*  Originated          :
*
*  Description         : A helper module that is a wrapper over OFS
*                        that provides HTTP GET. It takes of setting up the
*                        return path, other specific necessary OFS interactions
*                        before HTTP can be accomplished. Please note that this
*                        is not a substitute for OFS. In fact, FLM could also
*                        serve the same purpose, but involves another task etc.
*                        which makes it more complex.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifdef CORE_CONFIG_HTTP_HEARTBEAT
/* ANSI includes */
#include <string.h> /* for memcpy */

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intramodule includes */
#include "httpreq.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "execreq.h"
#include "ofs.h"

#define HTTP_REQ_INVALID_OBJECT_TAG (0xFFFFFFFF) /* All OFS object tags begin with 0xF5 */

typedef struct _http_requestor_session
{
    BOOLEAN in_use; /* BOOLEAN to denote whether this entry is in USE or not */
    OBJ_TAG object_tag;/* Used to store OFS object tag*/
    HTTP_REQUESTOR_SENDREQUEST_CB callback; /* Stores the client callback function */
    HTTP_REQ_HEADER_FIELD *response_headers_to_get; /* pointer to hold the HTTP headers that are requested */
    UBYTE num_of_header_fields_to_get; /* No. of HTTP headers requested */
    ULONG req_handle; /* Request Handle to identify the Request */
}HTTP_REQUESTOR_SESSION;

/*Payload for opening the Comm Link  */
typedef struct _http_requestor_open_comm_link_payload
{
    IP_IF_TYPE if_type;
}HTTP_REQUESTOR_OPEN_COMM_LINK_PAYLOAD;

/* payload for handling EV_OFS_OBJECT_ACQUIRED */
typedef struct _http_requestor_object_acquired_exec_payload
{
    OBJ_TAG object_tag;
    ULONG object_size;
    UBYTE *obj_ptr;
}HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD;

/* payload for handling EV_OFS_OBJECT_NOT_ACQUIRED */
typedef struct _http_requestor_object_not_acquired_exec_payload
{
    OBJ_TAG object_tag;
}HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD;

/* HTTP requestor state */
typedef enum http_requestor_state
{
    HTTP_REQ_STATE_NOT_INITIALIZED, /* Has not yet been initialized */
    HTTP_REQ_STATE_INITIALIZATION_IN_PROGRESS, /* Initialization is in progress */
    HTTP_REQ_STATE_INITIALIZED, /* Has been initialized */
    HTTP_REQ_STATE_FAILED_TO_INIT /* Failed to Initialise */
}HTTP_REQUESTOR_STATE;

/* max no. of HTTP requests supported in Parallel */
static HTTP_REQUESTOR_SESSION f_req_sessions[MAX_NUM_CONCURRENT_HTTP_SEND_REQUESTS];

/* Stores the HTTP requestor initialization state */
static HTTP_REQUESTOR_STATE f_http_reqstr_state = HTTP_REQ_STATE_NOT_INITIALIZED;

typedef struct _http_requestor_client_info
{
    HTTP_REQUESTOR_INIT_CB client_init_cb;
    IP_IF_TYPE if_type;
}HTTP_REQUESTOR_CLIENT_INFO;

static ULONG f_req_handle_generator = 0;

/* Single client - For multiple clients, a structure would be required */
static HTTP_REQUESTOR_CLIENT_INFO f_client_information = {0};

/* Static Functions declaration */
static STATUS ConfigureCommunicationLink(IP_IF_TYPE if_type, OFSFNCLBK callback);/* Refer CR 898856, ULive01271374 */
static void HttpRequestorOfsCallback(ULONG event, void *payload, UBYTE payload_size);
static void InitializeHttpRequestorDataStructures(BOOLEAN all, HTTP_REQUESTOR_SESSION *req_session_to_init);
static HTTP_REQUESTOR_SESSION *GetFreeHttpRequestorSession(void);
static STATUS FreeHttpRequestorSession(HTTP_REQUESTOR_SESSION *req_session);
static STATUS HttpRequestorOfsObjectAcquired(void *func_params);
static STATUS HttpRequestorOfsObjectNotAcquired(void *func_params);
static STATUS EvOfsCommLinkStatusExecContextCB(void *func_params);
static void ReleaseMemoryAllocated(HTTP_REQUESTOR_SESSION *session);


/*******************************************************************************
 *
 *  Function Name : InitializeHttpRequestorDataStructures
 *  Description   : Single function which initializes all the data structure(s)
 *                  or a single data struct depending upon the flags passed.
 *
 *  Parameters    : Input : all - Set this to TRUE to intialize all data structures
 *                        : index - If all = FALSE, then the data structure specified
 *                                  by req_session_to_init is initialized.
 *                  Output : HTTP_REQUESTOR_SESSION *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static void InitializeHttpRequestorDataStructures(BOOLEAN all, HTTP_REQUESTOR_SESSION *req_session_to_init)
{
    UBYTE indx = 0;

    if((FALSE == all) && (NULL != req_session_to_init))
    {
        ReleaseMemoryAllocated(req_session_to_init);
        req_session_to_init->in_use = FALSE;
        req_session_to_init->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;
        req_session_to_init->callback = NULL;
        req_session_to_init->num_of_header_fields_to_get = 0;
    }
    else
    {
        for(indx=0; indx<MAX_NUM_CONCURRENT_HTTP_SEND_REQUESTS; indx++)
        {
            f_req_sessions[indx].in_use = FALSE;
            f_req_sessions[indx].callback = NULL;
            f_req_sessions[indx].object_tag = HTTP_REQ_INVALID_OBJECT_TAG;
            f_req_sessions[indx].num_of_header_fields_to_get = 0;
            f_req_sessions[indx].response_headers_to_get = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetFreeHttpRequestorSession
 *  Description   : Acquires a free HTTP Requestor session data struct.
 *
 *  Parameters    : Input : void
 *                  Output : HTTP_REQUESTOR_SESSION *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static HTTP_REQUESTOR_SESSION *GetFreeHttpRequestorSession(void)
{
    UBYTE i = 0;
    HTTP_REQUESTOR_SESSION *session = NULL;

    for(; i < MAX_NUM_CONCURRENT_HTTP_SEND_REQUESTS; i++)
    {
        if(FALSE == f_req_sessions[i].in_use)
        {
            f_req_sessions[i].in_use = TRUE;
            session = &f_req_sessions[i];
            break;
        }
    }

    return session;
}

/*******************************************************************************
 *
 *  Function Name : FreeHttpRequestorSession
 *  Description   : Free HTTP requestor session data struct.
 *
 *  Parameters    : Input : HTTP_REQUESTOR_SESSION *req_session
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS FreeHttpRequestorSession(HTTP_REQUESTOR_SESSION *req_session)
{
    STATUS status = NOT_OK;

    if(req_session != NULL)
    {
        if(TRUE == req_session->in_use)
        {
            /* Close the OFS object if it was not closed before */
            if(HTTP_REQ_INVALID_OBJECT_TAG !=  req_session->object_tag)
            {
                OFSClose(req_session->object_tag);
            }
            InitializeHttpRequestorDataStructures(FALSE, req_session);
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : MapHttpRequestorHandleByObjectTag
 *  Description   : Map object tag to HTTP_REQUESTOR_SESSION.
 *
 *  Parameters    : Input : OBJ_TAG tag - OFS object tag
 *                  Output : HTTP_REQUESTOR_SESSION *req_session
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static HTTP_REQUESTOR_SESSION *MapHttpRequestorHandleByObjectTag(OBJ_TAG tag)
{
    UBYTE i = 0;
    HTTP_REQUESTOR_SESSION *session = NULL;

    if(tag != HTTP_REQ_INVALID_OBJECT_TAG)
    {
        for(; i < MAX_NUM_CONCURRENT_HTTP_SEND_REQUESTS; i++)
        {
            if(TRUE == f_req_sessions[i].in_use)
            {
                if(tag == f_req_sessions[i].object_tag)
                {
                    session = &f_req_sessions[i];
                    break;
                }
            }
        }
    }

    return session;
}
/*******************************************************************************
 *
 *  Function Name : ReleaseMemoryAllocated
 *  Description   : Releases the memory allocated for http requestor session
 *
 *  Parameters    : HTTP_REQUESTOR_SESSION *session - pointer to the HTTP -requestor session object
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void ReleaseMemoryAllocated(HTTP_REQUESTOR_SESSION *session)
{
    UBYTE indx = 0;
    if(session)
    {
        if(NULL != session->response_headers_to_get)
        {
            /* Loop through the response_headers_to_get pointer and release
               all the memory that has been allocated */
            for(;indx<session->num_of_header_fields_to_get;indx++)
            {
                /* release memory allocated for storing the entry */
                if(NULL != session->response_headers_to_get[indx].entry)
                {
                    APIPseudoFree((void *)session->response_headers_to_get[indx].entry);
                    session->response_headers_to_get[indx].entry = NULL;
                    session->response_headers_to_get[indx].entry_length = 0;
                }
                /* release memory allocated for storing the value_length  */
                if(NULL != session->response_headers_to_get[indx].value_length)
                {
                    APIPseudoFree((void *)session->response_headers_to_get[indx].value_length);
                    session->response_headers_to_get[indx].value_length = NULL;
                    session->response_headers_to_get[indx].value_length = 0;
                }
                /* release memory allocated for storing the value  */
                if(NULL != session->response_headers_to_get[indx].value)
                {
                    APIPseudoFree((void *)session->response_headers_to_get[indx].value);
                    session->response_headers_to_get->value = NULL;
                }
            }
            /* Finally release the memory allocated for response_headers_to_get */
            APIPseudoFree((void *)session->response_headers_to_get);
            session->response_headers_to_get = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ConfigureCommunicationLink
 *  Description   : Configures the return path through OFS
 *
 *  Parameters    : Input : if_type - Interface type to be configured
 *                  Input : callback - Callback to be registered with OFS
 *
 *  Changes       :
 *  Returns       : STATUS_ASYNCHRONOUS : successfully configured
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigureCommunicationLink(IP_IF_TYPE if_type, OFSFNCLBK callback)
{
    STATUS status = NOT_OK;

    /* ULive01271374: Replacing OFSConfigReturnPath calls in HTTP_Requestor module with 
           OfsRegisterClient and OfsRegisterNetworkCallback */
    do
    {
         /* Firstly, register with the OFS for HTTP usage */  
        if(OK != OfsRegisterClient(callback))/* Refer CR 898856 */
        {
            f_http_reqstr_state = HTTP_REQ_STATE_FAILED_TO_INIT;
            
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ConfigureCommunicationLink",
                                "WARNING !!! OfsRegisterClient Failed!! "));
            break;       
        }
        
        /* Secondly, register the callback with the OFS for network connectivity.
                 Both the availability and the unavailability of the network will be notified 
                 with this callback */
        if(OK != OfsRegisterNetworkCallback(if_type, callback))
        {
            f_http_reqstr_state = HTTP_REQ_STATE_FAILED_TO_INIT;
            
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ConfigureCommunicationLink",
                                "WARNING !!! OfsRegisterNetworkCallback Failed!! "));
            break;
        }

        /* If both the above registrations are successful, update the status */
        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ConfigureCommunicationLink",
                            "INFORMATION !!! Opening communication link "));
                        
        status = STATUS_ASYNCHRONOUS;        
    } while(0);
    
    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigureCommunicationLink",
                        "Exits with status = %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EvOfsCommLinkStatusExecContextCB
 *  Description   : Handles the event EV_OFS_COMM_LINK_STATUS with status OK from OFS and
 *                  notifies the client of the same
 *
 *  Parameters    : Input : void *func_params - Pointer to the structure HTTP_REQUESTOR_OPEN_COMM_LINK_PAYLOAD
 *
 *  Changes       :
 *  Returns       : STATUS_ASYNCHRONOUS : successfully registered the request with OFS
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS EvOfsCommLinkStatusExecContextCB(void *func_params)
{
    HTTP_REQUESTOR_PL_INIT_STATUS *pl_status = (HTTP_REQUESTOR_PL_INIT_STATUS *)func_params;

    /* notify the client about the HTTP requestor initilisation status */
    if(f_client_information.client_init_cb)
    {
        f_client_information.client_init_cb(HTTP_REQUESTOR_EV_INIT_STATUS, pl_status, sizeof(HTTP_REQUESTOR_PL_INIT_STATUS));
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : HttpRequestorOfsCallback
 *  Description   : HTTP requestor Callback registered with OFS
 *
 *  Parameters    : Input : event -OFS event
 *
 *  Changes       :
 *  Returns       : OK : successfully closed the connection
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static void HttpRequestorOfsCallback(ULONG event, void *payload, UBYTE payload_size)
{

    HTTP_REQUESTOR_SESSION *session = NULL;

    payload_size = payload_size;/* To avoid compiler warnings */

    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "HttpRequestorOfsCallback",
                        "INFORMATION !!! OFS Event = %d ", event));

    switch(event)
    {
        case EV_OFS_COMM_LINK_STATUS:
        {
            PL_OFS_COMM_LINK_STATUS *pl_comm_link_status = (PL_OFS_COMM_LINK_STATUS *)payload;
            HTTP_REQUESTOR_PL_INIT_STATUS pl_status = {HTTP_REQ_INIT_STATUS_NOT_OK};

            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpRequestorOfsCallback",
                                "INFORMATION !!! EV_OFS_COMM_LINK_STATUS - Status = %d", pl_comm_link_status->conx_state));

            if(NULL != pl_comm_link_status)
            {
                /* Check the Modem status and notify the client about the same */
                if(MODEM_IS_CONNECTED == pl_comm_link_status->conx_state)
                {
                    /* Init Complete. */
                    f_http_reqstr_state = HTTP_REQ_STATE_INITIALIZED;
                    pl_status.status = HTTP_REQ_INIT_STATUS_OK_LINK_UP;
                }
                else if(MODEM_NOT_CONNECTED == pl_comm_link_status->conx_state)
                {
                   /* If the return path is connected, Client is ready to send any request. Till then, client has to wait */
                    f_http_reqstr_state = HTTP_REQ_STATE_FAILED_TO_INIT;
                    pl_status.status = HTTP_REQ_INIT_STATUS_OK_LINK_DOWN;
                }
                else if(MODEM_ERROR == pl_comm_link_status->conx_state)
                {
                    f_http_reqstr_state = HTTP_REQ_STATE_FAILED_TO_INIT;
                    pl_status.status = HTTP_REQ_INIT_STATUS_NOT_OK;
                }

                /* DO a context switch to give callbacks in UTIL task context */
                if(OK != EXECCONTEXT_Request(UTIL_TASK,
                                             UTIL_EV_QUEUE,
                                             EvOfsCommLinkStatusExecContextCB,
                                             &pl_status,
                                             sizeof(HTTP_REQUESTOR_PL_INIT_STATUS)))
                {
                    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "HttpRequestorOfsCallback",
                                        "EXECCONTEXT_Request failed for function EvOfsCommLinkStatusExecContextCB() !!!!!"));

                }
            }
        }
        break;

        case EV_OFS_REQUEST_ACK_NO_REPLY:
        {
            HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD exec_payload;

            if(NULL != payload)
            {
                /* We have received the HTTP response with no body so notify the client about the same */
                exec_payload.object_tag = ((PL_OFS_REQUEST_ACK_NO_REPLY *)payload)->object_tag;
                exec_payload.object_size = 0;
                exec_payload.obj_ptr = NULL;

                HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "HttpRequestorOfsCallback",
                                    "INFORMATION !!! EV_OFS_REQUEST_ACK_NO_REPLY ObjTag = 0x%X", exec_payload.object_tag));

                if(OK != EXECCONTEXT_Request(UTIL_TASK,
                                             UTIL_EV_QUEUE,
                                             HttpRequestorOfsObjectAcquired,
                                             &exec_payload,
                                             sizeof(HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD)))
                {

                    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "HttpRequestorOfsCallback",
                                        "EXECCONTEXT_Request failed for function EvOfsCommLinkStatusExecContextCB() !!!!!"));

                    /* If context switch fails for some reason OFS object should be closed
                       we close the OFS object and release the HTTP requestor session */

                    session = MapHttpRequestorHandleByObjectTag(((PL_OFS_REQUEST_ACK_NO_REPLY *)payload)->object_tag);
                    if(NULL != session)
                    {
                        (void)FreeHttpRequestorSession(session);
                    }
                }
            }
        }
        break;

        case EV_OFS_OBJECT_ACQUIRED:
        {
            HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD exec_payload;

            /* Object has been successfully acquired handle the same */
            if(NULL != payload)
            {
                exec_payload.object_tag = ((PL_OFS_OBJECT_ACQUIRED *)payload)->object_tag;
                exec_payload.object_size = ((PL_OFS_OBJECT_ACQUIRED *)payload)->object_size;
                exec_payload.obj_ptr = ((PL_OFS_OBJECT_ACQUIRED *)payload)->obj_ptr;

                HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "HttpRequestorOfsCallback",
                                    "INFORMATION !!! EV_OFS_OBJECT_ACQUIRED ObjTag = 0x%X", exec_payload.object_tag));

                /* Do a context switch to handle the response in UTIL task context */
                if(OK != EXECCONTEXT_Request(UTIL_TASK,
                                             UTIL_EV_QUEUE,
                                             HttpRequestorOfsObjectAcquired,
                                             &exec_payload,
                                             sizeof(HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD)))
                {
                        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "HttpRequestorOfsCallback",
                                            "EXECCONTEXT_Request failed for function HttpRequestorOfsObjectAcquired() !!!"));

                       /* If context switch fails for some reason OFS object should be closed
                          we close the OFS object and release the HTTP requestor session */
                           session = MapHttpRequestorHandleByObjectTag(((PL_OFS_OBJECT_ACQUIRED *)payload)->object_tag);
                           if(NULL != session)
                           {
                               (void)FreeHttpRequestorSession(session);
                           }
                }
            }
        }
        break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
       {
            HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD exec_payload;

            /* Object acquisition failed handle the same */
            if(NULL != payload)
            {
                exec_payload.object_tag = ((PL_OFS_OBJECT_NOT_ACQUIRED *)payload)->object_tag;

                HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "HttpRequestorOfsCallback",
                                   "INFORMATION !!! EV_OFS_OBJECT_NOT_ACQUIRED ObjTag = 0x%X", exec_payload.object_tag));

                /* Do a context switch to handle the response in UTIL task context */
                if(OK != EXECCONTEXT_Request(UTIL_TASK,
                                            UTIL_EV_QUEUE,
                                            HttpRequestorOfsObjectNotAcquired,
                                            &exec_payload,
                                            sizeof(HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD)))
                {
                    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "HttpRequestorOfsCallback",
                                        "EXECCONTEXT_Request failed for function HttpRequestorOfsObjectNotAcquired() !!!"));

                   /* If context switch fails for some reason OFS object should be closed
                      we close the OFS object and release the HTTP requestor session */
                      session = MapHttpRequestorHandleByObjectTag(((PL_OFS_OBJECT_NOT_ACQUIRED *)payload)->object_tag);
                      if(NULL != session)
                      {
                          (void)FreeHttpRequestorSession(session);
                      }
                }
            }
        }
        break;

        default:
            break;
    }
}

/*******************************************************************************
*
*  Function Name : HttpRequestorOfsObjectAcquired
*  Description   : Handles the event EV_OFS_OBJECT_ACQUIRED from OFS and notifies
*                  the client about the same
*
*  Parameters    : Input : pointer to the payload of type HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*
******************************************************************************/

static STATUS HttpRequestorOfsObjectAcquired(void *func_params)
{
    STATUS status = NOT_OK;
    HTTP_REQUESTOR_SESSION *session = NULL;
    UBYTE i = 0;
    OFS_OBJ_PROPERTY obj_property;
    HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS status_pl = {0};
    UBYTE headers_acquired = 0;

    if(NULL != func_params)
    {
        /* get the session object corresponding to the object tag */
        session = MapHttpRequestorHandleByObjectTag(((HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD *)func_params)->object_tag);

        if(session != NULL)
        {
            /* Get all the headers as necessary */
            for(; i < session->num_of_header_fields_to_get; i++)
            {
                /* Initialize obj_property to 0*/
                memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

                /* Set the header entry which needs to be queried from OFS*/
                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = session->response_headers_to_get[i].entry;
                obj_property.property.one_header_entry.entry_length = session->response_headers_to_get[i].entry_length;

                /* Allocate memory for storing the header - value */
                session->response_headers_to_get[i].value = (UBYTE *)APIPseudoMalloc(MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH);
                if(NULL != session->response_headers_to_get[i].value)
                {
                    session->response_headers_to_get[i].value_length = (ULONG *)APIPseudoMalloc(sizeof(ULONG));

                    if(NULL != session->response_headers_to_get[i].value_length )
                    {
                        memset((void *)session->response_headers_to_get[i].value , 0, MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH);
                        obj_property.property.one_header_entry.value = session->response_headers_to_get[i].value;

                        memset((void *)session->response_headers_to_get[i].value_length , 0 ,sizeof(ULONG));
                        *(session->response_headers_to_get[i].value_length ) = MAX_COOKIE_HEADER_FIELD_VALUE_LENGTH;
                        obj_property.property.one_header_entry.value_length = session->response_headers_to_get[i].value_length;


                        /* Get the required header from OFS */
                        status = OFSGetObjectProperty(session->object_tag, &obj_property);

                        if(OK == status)
                        {
                            headers_acquired++;

                            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                "HttpRequestorOfsObjectAcquired",
                                                "Entry = %s Value = %s", obj_property.property.one_header_entry.entry, obj_property.property.one_header_entry.value));
                        }
                    }
                    else
                    {
                        /*If some Memory is already allocated will be relased in FreeHttpRequestorSession() */
                        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "HttpRequestorOfsObjectAcquired",
                                            "Error while allocating memory "));

                        break;
                    }
                }
                else
                {
                    /* If some Memory is already allocated will be relased in FreeHttpRequestorSession() */
                    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "HttpRequestorOfsObjectAcquired",
                                        "Error while allocating memory "));

                    break;
                }
            }

            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "HttpRequestorOfsObjectAcquired",
                                 "INFORMATION !!! No . Response headers obtained and passed = %d requested = %d ",
                                 headers_acquired ,session->num_of_header_fields_to_get ));

            /* If some or none of the headers required were not present in the
               response we return result-partial */
            if(headers_acquired < session->num_of_header_fields_to_get)
            {
                status_pl.status = HTTP_REQ_SEND_REQUEST_STATUS_OK_PARTIAL;
            }
            else
            {
                status_pl.status = HTTP_REQ_SEND_REQUEST_STATUS_OK;
            }

            /*Set up the payload details to be sent in the callback */
            status_pl.req_handle = session->req_handle;
            status_pl.from_response = session->response_headers_to_get;
            status_pl.num_of_header_fields_obtained = headers_acquired;
            status_pl.response = ((HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD *)func_params)->obj_ptr;
            status_pl.response_length = ((HTTP_REQUESTOR_OBJECT_ACQUIRED_EXEC_PAYLOAD *)func_params)->object_size;

            /* Give a client callback to notify the HTTP object acquisition status */
            session->callback(HTTP_REQUESTOR_EV_SENDREQUEST_STATUS, &status_pl, sizeof(HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS));

            /* Close the OFS object that was opened */
            status = OFSClose(session->object_tag);
            session->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;

            /* Free the HTTP Requestor session */
            status = FreeHttpRequestorSession(session);
        }
        else
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpRequestorOfsObjectAcquired",
                                "ERROR !!! Unable to find a mapping REQUESTOR session "));
        }
    }
    else
    {
        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "HttpRequestorOfsObjectAcquired",
                            "ERROR !!! Null input parameter "));

    }

    return status;
}
/*******************************************************************************
*
*  Function Name : HttpRequestorOfsObjectNotAcquired
*  Description   : Handles the event EV_OFS_OBJECT_NOT_ACQUIRED from OFS and notifies
*                  the client about the same
*
*  Parameters    : Input : pointer to the payload of type HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD
*
*  Changes       :
*  Returns       : OK : success
*                  NOT_OK - Failure.
*
******************************************************************************/
static STATUS HttpRequestorOfsObjectNotAcquired(void *func_params)
{
    STATUS status = NOT_OK;

    HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS status_pl = {0};
    HTTP_REQUESTOR_SESSION *session = NULL;

    if(NULL != func_params)
    {
        /* find session object corresponding to the object tag */
        session = MapHttpRequestorHandleByObjectTag(((HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD *)func_params)->object_tag);

        if(session != NULL)
        {
            status_pl.req_handle = session->req_handle;
            status_pl.status = HTTP_REQ_SEND_REQUEST_STATUS_NOT_OK;
            status_pl.from_response = NULL;
            status_pl.num_of_header_fields_obtained = 0;
            status_pl.response = NULL;
            status_pl.response_length = 0;

            /* Give a client callback to notify the HTTP object acquisition status */
            session->callback(HTTP_REQUESTOR_EV_SENDREQUEST_STATUS, &status_pl, sizeof(HTTP_REQUESTOR_PL_SEND_REQUEST_STATUS));

            /* Close the OFS object that was opened */
            status = OFSClose(((HTTP_REQUESTOR_OBJECT_NOT_ACQUIRED_EXEC_PAYLOAD *)func_params)->object_tag);
            session->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;

            /* Free the HTTP Requestor session */
            status = FreeHttpRequestorSession(session);
        }
        else
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpRequestorOfsObjectAcquired",
                                "ERROR !!! Unable to find a mapping REQUESTOR session "));
        }
    }
    else
    {
        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "HttpRequestorOfsObjectAcquired",
                            "ERROR !!! NULL input parameter passed  "));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTPREQUESTOR_Initialize
 *  Description   : Initializes the HttpRequestor by configuring the interface
 *
 *  Parameters    : Input : IP_IF_TYPE if_type : Interface to be configured.
 *                  Input : HTTP_REQUESTOR_INIT_CB callback - Client callback
 *                          to notify the initialization status.
 *
 *  Changes       :
 *  Returns       : OK - Already Initialized
 *                  NOT_OK - Faild to initialize
 *                  STATUS_ASYNCHRONOUS - Initialazion in progress.
 *
 ******************************************************************************/

STATUS HTTPREQUESTOR_Initialize(IP_IF_TYPE if_type, HTTP_REQUESTOR_INIT_CB callback)
{
    STATUS status = NOT_OK;

    do
    {

        if(HTTP_REQ_STATE_INITIALIZED == f_http_reqstr_state)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_Initalize",
                                "INFORMATION !!! Already initialized "));
            status = OK;
            break;
        }

        if(HTTP_REQ_STATE_INITIALIZATION_IN_PROGRESS == f_http_reqstr_state)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_Initalize",
                                "INFORMATION !!! Initialization already in progress "));

            status = STATUS_ASYNCHRONOUS;
            break;
        }

        /* Single client assumed */
        f_client_information.client_init_cb = callback;
        f_client_information.if_type = if_type;

        /* Initialize internal datastructures */
        InitializeHttpRequestorDataStructures(TRUE, NULL);

        /* ACS Initialization happens asynchronously */
        status = ConfigureCommunicationLink(if_type, HttpRequestorOfsCallback);

        if(STATUS_ASYNCHRONOUS == status)
        {
            f_http_reqstr_state = HTTP_REQ_STATE_INITIALIZATION_IN_PROGRESS;
        }

    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTPREQUESTOR_SendRequest
 *  Description   : Sends a Http request through OFS.
 *
 *  Parameters    : params : Structure containing below elements
 *                  Input/output : req_handle - client handle to identify the response
 *                  Input : http_url - the HTTP URL of the object to be retrived
 *                  Input : timeout_in_ms - request timeout in milliseconds.
 *                  Input : retries - no. of retries before considering as failed.
 *                                      Note : Retries are not Implemented currently
 *                  Input : to_set - Any private HTTP headers to be set in the request.
 *                  Input : num_of_header_fields_to_set - No. of headers to be set in the request.
 *                  Input/Output : to_get : Buffer containing the information of headers to be retreived
 *                                          From the response.
 *                  Input : num_of_header_fields_to_get : No of headers to be retreived
 *                                                        from the htpp response header
 *                  Input : callback : Client callback to send the response
 *  Changes       :
 *  Returns       : OK - Already Initialized
 *                  NOT_OK - Faild to initialize
 *                  STATUS_ASYNCHRONOUS - Initialazion in progress.
 *                  ERROR - failed to allocate memory
 *
 ******************************************************************************/
STATUS HTTPREQUESTOR_SendRequest(HTTP_REQUESTOR_SEND_REQ_PARAMS *params)

{
    STATUS status = NOT_OK;
    HTTP_REQUESTOR_SESSION *session = NULL;
    USHORT hdr_index = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE read_mode[2] = "r";
    UBYTE indx = 0;

    do
    {
        /* If not initialized, dont bother about anything - just return error */
        if(HTTP_REQ_STATE_NOT_INITIALIZED == f_http_reqstr_state)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! Not initialized "));

            break;
        }

        /* Parameter validation */
        if((NULL == params->http_url) ||
           (NULL == params->req_handle) ||
           (NULL == params->callback))
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! Invalid Parameters - HTTP URL or REQ_HANDLE is NULL "));
            status = ILLEGAL_PARAMETER;
            break;
        }

        /* Parameter validation */
        if(((params->num_of_header_fields_to_set) && (NULL == params->to_set)) ||
            ((params->num_of_header_fields_to_get) && (NULL == params->to_get)))
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! Invalid Parameters - HTTP URL or REQ_HANDLE is NULL "));
            status = ILLEGAL_PARAMETER;
            break;
        }

        /* Get a free HTTP Requestor session data structure to store
           information about this request */
        session = GetFreeHttpRequestorSession();

        /* If no free data structures available */
        if(NULL == session)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! Maximum number of concurrent send requests reached "));
            break;
        }

        session->callback = params->callback;
        session->num_of_header_fields_to_get = params->num_of_header_fields_to_get;

        /* Store the memory required for passing the requested response headers */
        session->response_headers_to_get = (HTTP_REQ_HEADER_FIELD *)APIPseudoMalloc(params->num_of_header_fields_to_get * sizeof(HTTP_REQ_HEADER_FIELD));

        if(NULL != session->response_headers_to_get)
        {
            for(indx = 0; indx<params->num_of_header_fields_to_get; indx++)
            {
                    session->response_headers_to_get[indx].entry = (UBYTE *)APIPseudoMalloc(params->to_get[indx].entry_length);

                    if(NULL != session->response_headers_to_get[indx].entry)
                    {
                        memcpy((void *)session->response_headers_to_get[indx].entry,
                                (void *)params->to_get[indx].entry,
                                params->to_get[indx].entry_length);

                        session->response_headers_to_get[indx].entry_length =
                                params->to_get[indx].entry_length;

                        /*CQ 793222: Initialize other session->response_headers_to_get entries to NULL
                         as the memory for these will be allocated once we get the response in function
                         HttRequestorOfsObjectAcquired() */

                        session->response_headers_to_get[indx].value = NULL;
                        session->response_headers_to_get[indx].value_length = NULL;

                    }
                    else
                    {
                        /* If some Memory is already allocated will be relased in FreeHttpRequestorSession() */
                        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "HTTPREQUESTOR_SendRequest",
                                            "ERROR !!! while allocating memory  "));
                       status = ERROR;
                       break;
                    }
            }
        }
        else
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "HTTPREQUESTOR_SendRequest",
                     "ERROR !!! while allocating memory  "));

            break;
        }

        if(ERROR == status)
        {
            break;
        }

        /* Create OFS object tag and set properties */
        status = OFSCreateObjectTag(&session->object_tag, HttpRequestorOfsCallback);

        if(status != OK)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! OFSCreateObjectTag failed Status = %d", status));

            break;
        }

        /* Set all the headers necessary one at a time */
        for(hdr_index = 0; hdr_index < params->num_of_header_fields_to_set; hdr_index++)
        {
            memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

            obj_property.type = OFS_HTTP_HEADER_ENTRY;
            obj_property.property.one_header_entry.entry = params->to_set[hdr_index].entry;
            obj_property.property.one_header_entry.entry_length = params->to_set[hdr_index].entry_length;
            obj_property.property.one_header_entry.value = params->to_set[hdr_index].value;
            obj_property.property.one_header_entry.value_length = params->to_set[hdr_index].value_length;

            status = OFSSetObjectProperty(session->object_tag, &obj_property);

            if(status != OK)
            {

                HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "HTTPREQUESTOR_SendRequest",
                                    "ERROR !!! while setting OFS_HTTP_HEADER_ENTRY Status = %d", status));
                break;
            }
        }
        /* If we fail to set the requested headers then we break */
        if(hdr_index < params->num_of_header_fields_to_set)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! while setting object properties Status = %d", status));
            break;
        }

        memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

        /* In case a header from the response is requested, specify OFS that
           it should retain the response headers, as we'll need to query after response
           arrival */

        if(params->num_of_header_fields_to_get > 0)
        {
            obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;

            status = OFSSetObjectProperty(session->object_tag, &obj_property);

            if(OK != status)
            {
                HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "HTTPREQUESTOR_SendRequest",
                                    "ERROR !!! while setting OFS_HTTP_RESPONSE_HEADER_REQUIRED Status = %d", status));
                break;
            }
        }

        /* Set the timeout for the HTTP request here */
        memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = params->timeout_in_ms;

        status = OFSSetObjectProperty(session->object_tag, &obj_property);

        if(OK != status)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! while setting OFS_OBJECT_TIMEOUT Status = %d", status));
            break;
        }

        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "HTTPREQUESTOR_SendRequest",
                            "OFSOpenObjectEx URL = %s obj_tag = %08X", params->http_url, session->object_tag));

        /* Now, open the object */
        status = OFSOpenObjectEx(params->http_url, read_mode, 0, session->object_tag, HttpRequestorOfsCallback);

        if(OK != status)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HTTPREQUESTOR_SendRequest",
                                "ERROR !!! OFSOpenObjectEx Status = %d", status));
            break;
        }

        status = STATUS_ASYNCHRONOUS;

        /* Update the req_handle for the caller */
        *(params->req_handle) = ++f_req_handle_generator;

        /* Store the req handle in sesion params for further reference */
        session->req_handle = *(params->req_handle);

    }while(0);

    /* release the session object if any of the above steps failed */
    if((STATUS_ASYNCHRONOUS != status) && (NULL != session))
    {
        (void)FreeHttpRequestorSession(session);
    }

    return status;
}

#endif /* CORE_CONFIG_HTTP_HEARTBEAT */

