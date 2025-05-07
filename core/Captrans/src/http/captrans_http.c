/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdint.h>
#include <fcntl.h>
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_api.h"
#include "scm_streaming.h"
#include "httpserver_api.h"
#include "httpserver_types.h"
#include "captrans_utils.h"
#include "captrans_config.h"
#include "captrans_http.h"
#include "captrans_connection.h"

static CAPTRANS_CONNECTION_ConnectionRequest f_CAPTRANS_HTTP_connStartCB;
static CAPTRANS_CONNECTION_ConnectionClosed f_CAPTRANS_HTTP_connEndCB;
static SYSTEMITC_API_QUEUE f_CAPTRANS_HTTP_eventQueue;
static SYSTEMUTIL_THR_Thread_t f_CAPTRANS_HTTP_eventThreadId;

static HTTPSERVER_API_PBag_t f_CAPTRANS_HTTP_pbag;
static HTTPSERVER_API_PBag_t f_CAPTRANS_HTTP_transfer_pbag;

static char *f_CAPTRANS_HTTP_ip = "0.0.0.0";

const char  f_CAPTRANS_HTTP_initialResponse[] =
           "HTTP/1.1 200 OK\r\n"
           "Content-Type: %s; charset=UTF-8\r\n"
           "Transfer-Encoding: chunked\r\n"
           "\r\n";

const char f_CAPTRANS_HTTP_termResponse[] = "0\r\n\r\n";

static void HTTP_RequestReceivedHandler(HTTPSERVER_API_Connection_t conn);
static SYSTEM_STATUS HTTP_FreeJob(CAPTRANS_HTTP_JobData *data);
static int HTTP_Write(int fd, const uint8_t *buf, uint32_t len);
static SYSTEM_STATUS HTTP_ValidateURIAndGetURIParams(HTTPSERVER_API_Connection_t conn, uint32_t *play_session_id, char *dest_ip);
void HTTP_DestroyJobNode(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t lnode, void *context);
void HTTP_FreeAllJobs(void);

/**  @brief Callback that HTTPSERVER will call when there is a status change.
  */
static void HTTP_URICallback(HTTPSERVER_API_Connection_t conn,
                                     HTTPSERVER_API_CB_STATUS_t cb_status,
                                     HTTPSERVER_API_UserData_t user_data)
{
    CAPTRANS_HTTP_MSG_PAYLOAD l_msg_payload;
    uint32_t event_id = CAPTRANS_HTTP_EVT_UNDEF;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_HTTP_MSG_PAYLOAD);
#else
    uint32_t l_size = sizeof(CAPTRANS_HTTP_MSG_PAYLOAD);
#endif
    DIAG_DECLARE_FUNCTION("HTTP_URICallback");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(user_data);

    DIAG_LOG_PARAMS(CAPTRANS_LogID, ("conn 0x%x, cb_status 0x%x", conn, cb_status));

    l_msg_payload.conn_handle = conn;
    l_msg_payload.status = cb_status;

    switch (cb_status)
    {
        case HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED:
            event_id = CAPTRANS_HTTP_EVT_REQUEST_RECEIVED;
            break;
        case HTTPSERVER_API_CB_STATUS_RESPONSE_SENT:
            event_id = CAPTRANS_HTTP_EVT_UNDEF;
            /* We should not get this status. */
            break;
        case HTTPSERVER_API_CB_STATUS_ERROR:
            event_id = CAPTRANS_HTTP_EVT_UNDEF;
            /* We should not get this status. */
            break;
        default:
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid http server status %d.", cb_status));
            break;
    }

    if (CAPTRANS_HTTP_EVT_UNDEF != event_id)
    {
#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_OK != SYSTEMITC_API_PostEvent(&f_CAPTRANS_HTTP_eventQueue,
                                                    (uintptr_t)event_id,
                                                    &l_msg_payload,
                                                    l_size))
#else
        if (SYSTEMITC_OK != SYSTEMITC_API_PostEvent(&f_CAPTRANS_HTTP_eventQueue,
                                                    event_id,
                                                    &l_msg_payload,
                                                    l_size))
#endif
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to post to queue"));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/**  @brief Thread routine which handles message in http module.
  */
static void *HTTP_EventProcessThread(void * argv)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t l_event_id;
    size_t l_payload_size;
#else
    uint32_t l_event_id;
    uint32_t l_payload_size;
#endif
    CAPTRANS_HTTP_MSG_PAYLOAD l_payload;
    SYSTEMITC_API_QUEUE *l_queue_id = (SYSTEMITC_API_QUEUE *)argv;
    bool l_exit_loop = false;

    DIAG_DECLARE_FUNCTION("HTTP_EventProcessThread");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    while (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(l_queue_id, SYSTEMITC_API_PEND_FOREVER)))
    {
        l_payload_size = sizeof(CAPTRANS_HTTP_MSG_PAYLOAD);
        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(l_queue_id, &l_event_id, &l_payload, &l_payload_size)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Error reading from queue"));
            l_exit_loop = true;
        }
        else
        {
            switch (l_event_id)
            {
                case CAPTRANS_HTTP_EVT_REQUEST_RECEIVED:
                    DIAG_LOG_INFO( CAPTRANS_LogID, ("Event received: CAPTRANS_HTTP_EVT_REQUEST_RECEIVED"));
                    HTTP_RequestReceivedHandler(l_payload.conn_handle);
                    break;

                case CAPTRANS_HTTP_EVT_TERMINATE:
                    DIAG_LOG_INFO( CAPTRANS_LogID, ("Event received: CAPTRANS_HTTP_EVT_TERMINATE"));
                    l_exit_loop = true;
                    break;
                default:
                    DIAG_LOG_WARN( CAPTRANS_LogID, ("Unhandled event: %d.", l_event_id));
                    break;
            }
        }

        if(true == l_exit_loop)
        {
            break;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, NULL);
    return NULL;
}

/* EVO_PORT START */
static SYSTEM_STATUS HTTP_ValidateURIAndGetURIParams(HTTPSERVER_API_Connection_t conn, uint32_t *play_session_id, char *dest_ip)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    char *char_ptr = NULL;
    char *uri_path = NULL;
    size_t uri_path_len;
    char *url_query_params = NULL;
    size_t url_query_params_len;

    DIAG_DECLARE_FUNCTION("HTTP_ValidateURIAndGetURIParams");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = HTTPSERVER_API_GetPath(conn, &uri_path, &uri_path_len);
    status |=  HTTPSERVER_API_GetQuery(conn, &url_query_params, &url_query_params_len);

    /* URL Validation ( Expected URI for LiveStrm:" http://<stb-ip>:<port_num>:trans_caption/ttml/CHAN:ac.1.c8?playsessionID=1 ")*/
    if (SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("HTTPSERVER_API_GetPath returns URI %s, HTTPSERVER_API_GetQuery returns %s ", uri_path, url_query_params));
        char_ptr =  (char *)strstr((char *)url_query_params, CAPTRANS_PLAY_SESSION_ID);
        if (char_ptr != NULL)
        {
            sscanf(&char_ptr[CAPTRANS_PLAY_SESSION_ID_VALUE_INDEX],"%d", play_session_id);

            if (play_session_id != CAPTRANS_PLAY_SESSION_HANDLE_ILLEGAL)
            {
                 /* Reset the char ptr and Check for mime type in the URL */
                char_ptr = NULL;
                char_ptr = (char *)strstr((char *)uri_path, CAPTRANS_MIME_TYPE_TTML);
                if (char_ptr != NULL)
                {
                     status = CAPTRANS_STATUS_OK;
                     DIAG_LOG_INFO(CAPTRANS_LogID, (" Subtitle URL is valid with playsession ID %d",*play_session_id));
                }
                else
                {
                     status = CAPTRANS_STATUS_NOT_OK;
                     DIAG_LOG_WARN(CAPTRANS_LogID, ("  Subtitle Encoding Type is not TTML "));
                }
            }
        }
        else
        {
            status = CAPTRANS_STATUS_NOT_OK;
            DIAG_LOG_WARN(CAPTRANS_LogID, ("  Play Session Handle is not present in URL "));
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
               status = HTTPSERVER_API_GetDestIpAddr(conn, dest_ip, (size_t)CAPTRANS_HTTP_MAX_IP_LEN);
        }
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("URL Validation Failed "));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}
/* EVO_PORT END */

/**  @brief Handler which deals with a incoming http request.
  */
static void HTTP_RequestReceivedHandler(HTTPSERVER_API_Connection_t conn)
{
    CAPTRANS_HTTP_JobData *p_job_data = NULL;
    SYSTEMLOCATOR_Handle content_locator = SYSTEMLOCATOR_NULL_HANDLE;
    SCM_URL_PROPS uri_props;
    int socket_fd = -1;
    CAPTRANS_HTTP_Handle handle = CAPTRANS_HANDLE_INVALID;
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    char dest_ip[CAPTRANS_HTTP_MAX_IP_LEN];
    char initialResponse[CAPTRANS_HTTP_MAX_MIME_LEN + sizeof(f_CAPTRANS_HTTP_initialResponse)];
    uint32_t initialResponseLen;
    int rv = -1;
    int opts;
    uint32_t uopts;
    uint32_t play_session_id  = CAPTRANS_PLAY_SESSION_HANDLE_ILLEGAL;

    DIAG_DECLARE_FUNCTION("HTTP_RequestReceivedHandler");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = HTTP_ValidateURIAndGetURIParams(conn, &play_session_id, dest_ip);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = HTTPSERVER_API_Get_Socket(conn, &socket_fd);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_Get_socket_fd() failed."));
        }
        else
        {
            /* make socket blocking */
            opts = FCNTL(socket_fd,F_GETFL);
            if (opts < 0)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("fcntl() failed."));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                uopts = (uint32_t)opts;
                uopts = (uopts & (~(uint32_t)O_NONBLOCK));
                if (FCNTL_INT(socket_fd,F_SETFL,(int)uopts) < 0)
                {
                    status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("fcntl() failed. Couldn't set socket to blocking"));
                }

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    p_job_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_HTTP_JobData));
                    if (NULL == p_job_data)
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to allocate mmeory."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id,
                                                                        p_job_data,
                                                                        &handle)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_AddDataInList(f_captrans_jobList, (void*)p_job_data)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_UTILS_AddDataInList() failed."));
                    }
                    else
                    {
                        p_job_data->handle = handle;
                        p_job_data->http_conn_handle = conn;
                        p_job_data->socket_fd = socket_fd;
                        p_job_data->pset.content_loc = content_locator;
                        p_job_data->play_session_id = play_session_id;
                        strncpy(p_job_data->pset.destination, dest_ip, (size_t)CAPTRANS_HTTP_MAX_IP_LEN-1U);
                        strncpy((char*)uri_props.uri_type.transcode_caption.mime_type,  (char*)"application/ttml+xml",(size_t)CAPTRANS_HTTP_MAX_MIME_LEN);
                        strncpy((char*)p_job_data->pset.mime_type, (char*)"application/ttml+xml", (size_t)CAPTRANS_HTTP_MAX_MIME_LEN);

                        initialResponseLen = (uint32_t)snprintf(initialResponse, sizeof(initialResponse), f_CAPTRANS_HTTP_initialResponse, (char*)uri_props.uri_type.transcode_caption.mime_type);

                        rv = HTTP_Write(p_job_data->socket_fd, (const uint8_t*)initialResponse, initialResponseLen);
                        if (rv <= 0)
                        {
                            (void)HTTPSERVER_API_Close_Socket(p_job_data->http_conn_handle);
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("HTTP_Write() failed."));
                            status = CAPTRANS_STATUS_NOT_OK;
                        }
                        else
                        {
                            status = CAPTRANS_STATUS_OK;
                        }

                        (void)f_CAPTRANS_HTTP_connStartCB(handle, CAPTRANS_CONNECTION_TYPE_HTTP);

                        DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS HTTP job %#x created.", handle));

                    }
                }
            }
        }
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTP_ValidateURIAndGetURIParams() failed."));
    }

    /* Error handling */
    if (CAPTRANS_STATUS_OK != status)
    {
        if (content_locator)
        {
            (void)SYSTEMLOCATOR_Delete(content_locator);
        }

        if (NULL != p_job_data)
        {
            (void)CAPTRANS_FREE(p_job_data);
        }

        if (CAPTRANS_HANDLE_INVALID != handle)
        {
            (void)SYSTEMUTIL_HDL_Destroy(handle);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
}

/**  @brief Delete a node in the given list.
  */
void HTTP_DestroyJobNode(SYSTEMUTIL_DLIST_List_t list,
                         SYSTEMUTIL_DLIST_ListNode_t lnode,
                         void *context)
{
    CAPTRANS_HTTP_JobData *p_job_data = (CAPTRANS_HTTP_JobData*)SYSTEMUTIL_DLIST_NodeGet(lnode);

    CAPTRANS_ARG_COULD_BE_CONST(list);
    CAPTRANS_ARG_COULD_BE_CONST(context);

    if (NULL != p_job_data)
    {
        (void)HTTP_FreeJob(p_job_data);
        (void)SYSTEMUTIL_HDL_Destroy(p_job_data->handle);
        (void)CAPTRANS_FREE(p_job_data);
    }
}

/**  @brief Delete all jobs in http module and free all resources associated.
  */
void HTTP_FreeAllJobs(void)
{
    DIAG_DECLARE_FUNCTION("HTTP_FreeAllJobs");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
/* EVO_PORT START */
#if 0
    (void)SYSTEMUTIL_DLIST_Process(f_CAPTRANS_HTTP_jobList, NULL, HTTP_DestroyJobNode);
    (void)SYSTEMUTIL_DLIST_DestroyNodes(f_CAPTRANS_HTTP_jobList);
    (void)SYSTEMUTIL_DLIST_Destroy(f_CAPTRANS_HTTP_jobList);
    f_CAPTRANS_HTTP_jobList = NULL;
#endif
/* EVO_PORT END */
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
}

/**  @brief Delete one http job.
  */
static SYSTEM_STATUS HTTP_FreeJob(CAPTRANS_HTTP_JobData *data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    int rv = -1;

    DIAG_DECLARE_FUNCTION("HTTP_FreeJob");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (-1 != data->socket_fd)
    {
        rv = HTTP_Write(data->socket_fd, (const uint8_t*)f_CAPTRANS_HTTP_termResponse, (uint32_t)strlen(f_CAPTRANS_HTTP_termResponse));
        if (rv <= 0)
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("socket_fd fd %d in request %#x has been closed by the other end.", data->socket_fd, data->handle));
        }

        (void)HTTPSERVER_API_Close_Socket(data->http_conn_handle);
        data->socket_fd = -1;
    }

    if (SYSTEMLOCATOR_NULL_HANDLE != data->pset.content_loc)
    {
        (void)SYSTEMLOCATOR_Delete(data->pset.content_loc);
        data->pset.content_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/**  @brief Write data into file descriptor.
  */
static int HTTP_Write(int fd, const uint8_t *buf, uint32_t len)
{
    int rv = -1;
    uint32_t bytes_sent = 0U;

    DIAG_DECLARE_FUNCTION(" HTTP_Write ");

    while(bytes_sent < len)
    {
        rv = (int)WRITE(fd, &buf[bytes_sent], (size_t)len - (size_t)bytes_sent);
        if(rv <= 0)
        {
            DIAG_LOG_WARN( CAPTRANS_LogID, ("Error writing to fd %d rv %d.", fd, rv));
            break;
        }
        bytes_sent += (uint32_t)rv;
        DIAG_LOG_INFO( CAPTRANS_LogID, ("HTTP_Write: bytes_sent %d ", bytes_sent));
        if(bytes_sent < len)
        {
            DIAG_LOG_INFO( CAPTRANS_LogID, ("write to fd %d only wrote %d of %u remaining (total %u).", fd, rv, (len - bytes_sent), len));
        }
    }
    if(rv > 0)
    {
        rv = (int)bytes_sent;
    }
    return rv;
}

/**  @brief Callback to find out any matched node in a list.
  */
static int32_t HTTP_matchJobHandle(const void *data, const void *key)
{
    int32_t ret = -1;
    CAPTRANS_HTTP_JobData *p_job_data = (CAPTRANS_HTTP_JobData*)data;

    if (p_job_data->handle == *(CAPTRANS_HTTP_Handle*)key)
    {
        ret = 0;
    }

    return ret;
}

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_HTTP module. This
  *  includes the allocation of dynamic memory.
  *
  * @param[in] connection_request_func - calback function to call when a new request is recieved
  * @param[in] connection_closed_func - calback function to call when a connection closes
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Init(CAPTRANS_CONNECTION_ConnectionRequest connection_request_func,
                                 CAPTRANS_CONNECTION_ConnectionClosed connection_closed_func)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    char uri[HTTPSERVER_URI_MAX_SIZE];

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    (void)snprintf(uri, sizeof(uri), "/%s/*", captrans_transcode_caption_uri_path);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&f_CAPTRANS_HTTP_eventQueue)))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("SYSTEMITC_API_CreateEventQueue() failed."));
    }
    else if(!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ThreadCreate(&f_CAPTRANS_HTTP_eventThreadId,
                                                             "CAPTRANS_ITC_THREADENTRY",
                                                             HTTP_EventProcessThread,
                                                             (void*)&f_CAPTRANS_HTTP_eventQueue,
                                                             SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create captrans http thread"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_PBAG_Create(&f_CAPTRANS_HTTP_pbag)))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_Create() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status |= HTTPSERVER_API_PBAG_SetParam_Uri(f_CAPTRANS_HTTP_pbag, uri);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_Uri() failed."));
        }

        status |= HTTPSERVER_API_PBAG_SetParam_IpAddr(f_CAPTRANS_HTTP_pbag, f_CAPTRANS_HTTP_ip);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_IpAddr() failed."));
        }

        status |= HTTPSERVER_API_PBAG_SetParam_Port(f_CAPTRANS_HTTP_pbag, (uint16_t)captrans_transcode_caption_port_number);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_Port() failed."));
        }

        status |= HTTPSERVER_API_PBAG_SetParam_UriCb(f_CAPTRANS_HTTP_pbag, HTTP_URICallback);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_UriCb() failed."));
        }

        status |= HTTPSERVER_API_Register_Uri_CB(f_CAPTRANS_HTTP_pbag);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_Register_Uri_CB() failed."));
        }

        if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_PBAG_Create(&f_CAPTRANS_HTTP_transfer_pbag)))
        {
            DIAG_LOG_FATAL(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_Create() failed."));
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            snprintf(uri, sizeof(uri), "/%s/*", captrans_transfer_caption_uri_path);
            status |= HTTPSERVER_API_PBAG_SetParam_Uri(f_CAPTRANS_HTTP_transfer_pbag, uri);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
               DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_Uri() failed."));
            }
            status |= HTTPSERVER_API_PBAG_SetParam_IpAddr(f_CAPTRANS_HTTP_transfer_pbag, f_CAPTRANS_HTTP_ip);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
               DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_IpAddr() failed."));
            }
            status |= HTTPSERVER_API_PBAG_SetParam_Port(f_CAPTRANS_HTTP_transfer_pbag, (uint16_t)captrans_transfer_caption_port_number);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
               DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_Port() failed."));
            }
            status |= HTTPSERVER_API_PBAG_SetParam_UriCb(f_CAPTRANS_HTTP_transfer_pbag, HTTP_URICallback);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
               DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_SetParam_UriCb() failed."));
            }
            status |= HTTPSERVER_API_Register_Uri_CB(f_CAPTRANS_HTTP_transfer_pbag);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
               DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_Register_Uri_CB() failed."));
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            f_CAPTRANS_HTTP_connStartCB = connection_request_func;
            f_CAPTRANS_HTTP_connEndCB = connection_closed_func;
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_HTTP module. This
  *  includes the freeing of previously allocated dynamic memory.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    void *l_thread_exit_status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    HTTP_FreeAllJobs();

    if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_Unregister_Uri_CB(f_CAPTRANS_HTTP_pbag)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_Unregister_Uri_CB() failed (status %#x).", status));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_PBAG_Destroy(f_CAPTRANS_HTTP_pbag)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_Destroy() failed (status %#x).", status));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_Unregister_Uri_CB(f_CAPTRANS_HTTP_transfer_pbag)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_Unregister_Uri_CB() failed (status %#x).", status));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(HTTPSERVER_API_PBAG_Destroy(f_CAPTRANS_HTTP_transfer_pbag)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("HTTPSERVER_API_PBAG_Destroy() failed (status %#x).", (unsigned int)status));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_CAPTRANS_HTTP_eventQueue,
                                                     CAPTRANS_HTTP_EVT_TERMINATE,
                                                     NULL,
                                                     0U)))
    {
        DIAG_LOG_WARN( CAPTRANS_LogID, ("Unable to post to queue"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        (void)SYSTEMUTIL_THR_Join(&f_CAPTRANS_HTTP_eventThreadId ,&l_thread_exit_status);

        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&f_CAPTRANS_HTTP_eventQueue)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMITC_API_DeleteEventQueue() failed (status %#x).", status));
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;

}

SYSTEM_STATUS CAPTRANS_HTTP_SendDataEx(CAPTRANS_HTTP_Handle job_handle, uint8_t    *buffer, uint32_t size_of_buffer)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_HTTP_JobData *p_job_data = NULL;
    int rv = -1;
    int close_job = false;
    uint8_t chunk_length_buf[64U];
    uint32_t chunk_length_buf_bytes;
    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_SendDataEx");
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_LockHandle() failed."));
    }
    else
    {
        if(size_of_buffer==0)
        {
            close_job = true;
        }
        else
        {
            chunk_length_buf_bytes = (uint32_t)snprintf((char*)chunk_length_buf, sizeof(chunk_length_buf), "%X\r\n", (unsigned int)size_of_buffer);
            rv = HTTP_Write(p_job_data->socket_fd, chunk_length_buf, chunk_length_buf_bytes);
            if (rv <= 0)
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write header for fd %d.", p_job_data->socket_fd));
                close_job = true;
            }
            rv = HTTP_Write(p_job_data->socket_fd, buffer, size_of_buffer);
            if (rv <= 0)
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write data fd %d.", p_job_data->socket_fd));
                status = CAPTRANS_STATUS_NOT_OK;
                close_job = true;
            }
            rv = HTTP_Write(p_job_data->socket_fd, (const uint8_t*)"\r\n", 2U);
            if (rv <= 0)
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write trailer for fd %d.", p_job_data->socket_fd));
                close_job = true;
            }
        }
        (void)SYSTEMUTIL_HDL_UnlockHandle(job_handle);
        if (true == close_job)
        {
            status = CAPTRANS_HTTP_Close(job_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("CAPTRANS_HTTP_Close() failed."));
            }
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  Control associates a Control Job with a HTTP request.
  *
  *  @param[in] job_handle - identifies the http job
  *  @param[in] chunk_list - data to send
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
/* no locking in this interface, just in case we need to force to close this connection. */
SYSTEM_STATUS CAPTRANS_HTTP_SendData(CAPTRANS_HTTP_Handle job_handle, const CAPTRANS_UTILS_ChunkList* chunk_list)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_HTTP_JobData *p_job_data = NULL;
    int rv = -1;
    int close_job = false;
    uint8_t chunk_length_buf[64U];
    uint32_t chunk_length_buf_bytes;
    CAPTRANS_UTILS_ChunkList *current;

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_SendData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_LockHandle() failed."));
    }
    else
    {
        chunk_length_buf_bytes = (uint32_t)snprintf((char*)chunk_length_buf, sizeof(chunk_length_buf), "%X\r\n", chunk_list->chunk_length);

        DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_HTTP_SendData: chunk_length_buf_bytes %d",chunk_length_buf_bytes));
        rv = HTTP_Write(p_job_data->socket_fd, chunk_length_buf, chunk_length_buf_bytes);
        if (rv <= 0)
        {
            DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write header for fd %d.", p_job_data->socket_fd));
            close_job = true;
        }

        if(chunk_list->chunk_data == NULL)
        {
            current = chunk_list->next;
            while (NULL != current->chunk_data)
            {
                rv = HTTP_Write(p_job_data->socket_fd, current->chunk_data, current->chunk_length);
                if (rv <= 0)
                {
                    DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write chunk list block of data length %u fd %d.", current->chunk_length, p_job_data->socket_fd));
                    close_job = true;
                    break;
                }
                current = current->next;
            }
        }
        else
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_HTTP_SendData:chunk_list->chunk_data %s", chunk_list->chunk_data));
            rv = HTTP_Write(p_job_data->socket_fd, chunk_list->chunk_data, chunk_list->chunk_length);
            if (rv <= 0)
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write single block of data length %u fd %d.", chunk_list->chunk_length, p_job_data->socket_fd));
                close_job = true;
            }
        }

        rv = HTTP_Write(p_job_data->socket_fd, (const uint8_t*)"\r\n", 2U);
        if (rv <= 0)
        {
            DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to write trailer for fd %d.", p_job_data->socket_fd));
            close_job = true;
        }

        if (close_job)
        {
            DIAG_LOG_WARN( CAPTRANS_LogID, ("socket_fd fd %d in request %#x has been closed by the other end.", p_job_data->socket_fd, p_job_data->handle));
            (void)f_CAPTRANS_HTTP_connEndCB(job_handle);

            (void)HTTPSERVER_API_Close_Socket(p_job_data->http_conn_handle);
            p_job_data->socket_fd = -1;
            close_job = true;
        }

        (void)SYSTEMUTIL_HDL_UnlockHandle(job_handle);
    }

    if (true == close_job)
    {
        status = CAPTRANS_HTTP_Close(job_handle);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN( CAPTRANS_LogID, ("CAPTRANS_HTTP_Close() failed."));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Interface that returns the property set for the specified http job.
  *  It is the caller's responsibitlity to free any resource potentially used
  *  by this pset.
  *
  *  @param[in] job_handle - identifies the http job
  *  @param[out] pset      - struct containing all properties
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  a Control job terminates, or the request is removed from the pending queue.
  *
  *  @param[in] job_handle - identifies the http job
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Close(CAPTRANS_HTTP_Handle job_handle)
{
    CAPTRANS_HTTP_JobData *p_job_data = NULL;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_Close");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_LockHandle() failed."));
    }
    else
    {
        (void)HTTP_FreeJob(p_job_data);

        node = SYSTEMUTIL_DLIST_Find(f_captrans_jobList, &job_handle, HTTP_matchJobHandle);
        if (NULL == node)
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Handle %#x not found in request list.", job_handle));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Remove(f_captrans_jobList, node)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_Remove() failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(node)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_NodeDestroy() failed."));
        }
        else
        {
            (void)SYSTEMUTIL_HDL_UnlockHandle(job_handle);
            (void)CAPTRANS_FREE(p_job_data);
            (void)SYSTEMUTIL_HDL_Destroy(job_handle);
            status = CAPTRANS_STATUS_OK;
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}

