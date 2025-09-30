/*******************************************************************************
 *            Copyright (c) 2020       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file vwsc_oauth.c
 *  \brief OAUTH2 based authentication implementation.
 *
 * 1. VWSC_OAUTH_IsAccessTokenValid() called to check OAuth token availability
 *      and validity.
 * 2. VWSC_OAUTH_GetAccessToken()/VWSC_OAUTH_ACCESS_TOKEN_HEADER to get the
 *      OAuth acces token.
 * 3. VWSC_OAUTH_IsAccessTokenRenewalInProgress() called to check if token renewal
 *      in progress. If token renewal is in progress then consequent ctap queries
 *      shall be failed with VWSC_OAUTH_IsAccessTokenRenewalInProgress on
 *      VWSC_Pass_Through_REST_Request()
 * 4. VWSC_OAUTH_DeviceAssertion() will be called to trigger access token on
 *      VWSC_SG_EVENT_UNAUTHORISE/SG_Handle_401_Response.
 *      * This covers initial bootup flow.
 *      * Token expiry flow.
 * 5. OAUTH_HTTP_API_HeaderCallback() handling on this module covers only the
 *      usecase when VWSC_OAUTH_IsAccessTokenValid() proper/valid on this module
 *      and VWSC_SG_EVENT_UNAUTHORISE triggered and no chCookie available.
 *
 *      WWW-Authenticate: Bearer realm="ivp", error="invalid_token"
 *
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>
#include <time.h>
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "device.h"
#include "xtv1_037.h"
#include "x37_common.h"
#include "xtvtypes.h"

/* CMCF includes */
#include "systemtime.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "systemutil_json.h"

/* Safec includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* API Includes */
#include "api_ffs.h"
#include "apisvm.h"
#include "memcfg.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"

/* Module Includes */
#include "vwsc_common.h"
#include "vwsc_util.h"
#include "vwsc_uhe_api.h"
#include "vwsc_api_rest.h"
#include "vwsc_sessionguard.h"
#include "vws_mem.h"
#include <http_libcurl.h>
#include "vws_ref_error.h"
#include "vws_platform.h"
#include "vwsc_oauth.h"

#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif /* ALIGN_WITH_OVP */

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

/* OAUTH specific debug */
#ifdef IVP_VWS_OAUTH_DEBUG_WITH_PRINTF
#undef VWSC_DIAG_LOG_INFO
#undef VWSC_DIAG_LOG_WARN
#undef VWSC_DIAG_LOG_ERROR
#undef VWSC_DIAG_LOG_MIL
#define VWSC_DIAG_LOG_INFO(msg)     do { printf ("[VWSC]: :: %s:%s():%d INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_WARN(msg)     do { printf ("[VWSC]: :: %s:%s():%d WRN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_ERROR(msg)    do { printf ("[VWSC]: :: %s:%s():%d ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_MIL(msg)      do { printf ("[VWSC]: :: %s:%s():%d MIL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#endif /* IVP_VWS_OAUTH_DEBUG_WITH_PRINTF */

/*******************************************************************************
 *                            Macro includes                                   *
 ******************************************************************************/
#define VWSC_OAUTH_MAX_ACCESS_TOKEN_SIZE        (2 * 1024)

/* OAUTH APIs */
#define VWSC_OAUTH_API_DEVICE_ASSERTION         "/oauth2/device_assertion"
#define VWSC_OAUTH_API_REGISTER                 "/oauth2/register"
#define VWSC_OAUTH_API_TOKEN                    "/oauth2/token"

/* query string */
#define VWSC_OAUTH_CLIENT_ASSERTION_TYPE        "client_assertion_type=urn:ietf:params:oauth:client-assertion-type:synamedia:vg-drm"
#define VWSC_OAUTH_GRANT_TYPE_CLIENT_CREDENTIAL "grant_type=client_credentials"
#define VWSC_OAUTH_QUERY_STRING_ACCESS_TOKEN    VWSC_OAUTH_GRANT_TYPE_CLIENT_CREDENTIAL"&client_id=%s&"VWSC_OAUTH_CLIENT_ASSERTION_TYPE"&client_assertion=%s"

#define VWSC_OAUTH_HTTP_METHOD_POST             "POST"

#define VWSC_OAUTH_STB_SOFTWARE_ID_LENGTH       (32)
#define VWSC_OAUTH_REGISTER_INFO_LENGTH         (64)
#define VWSC_OAUTH_REGISTER_INFO_JSON           "{\"software_id\": \"%s\"}" /* json */

/* Http header */
#define VWSC_HTTP_CONTENT_TYPE_URL_ENCODED      "Content-Type: application/x-www-form-urlencoded"
#define VWSC_HTTP_CONTENT_TYPE_JSON             "Content-Type: application/json"
#define VWSC_HTTP_ACCEPT_HEADER                 "Accept: */*"

/* Maximum HTTP response chunk nodes */
#define HTTP_RESPONSE_CHUNK_MAX_NODES           (10)

#define HTTP_HEADER_APPEND(LIST_HNDL, HEADER)   LIST_HNDL = HTTP_API_SlistAppend(LIST_HNDL, (const char *)HEADER);

/* OAuth request types */
typedef enum _OAUTH_REQ_TYPE
{
    OAUTH_REQ_TYPE_NONE,
    OAUTH_REQ_TYPE_DEVICE_ASSERTION,
    OAUTH_REQ_TYPE_DEVICE_ASSERTION_AUTHORIZATION,
    OAUTH_REQ_TYPE_REGISTER,
    OAUTH_REQ_TYPE_ACCESS_TOKEN
} OAUTH_REQ_TYPE;

/* structure to hold http options, HTTP_API_Option_t */
typedef struct _HTTP_OPTION_VALUES
{
    HTTP_API_Option_t   http_option;
    void                *option_value;
} HTTP_OPTION_VALUES;

/* {{{ HTTP response specific data */
typedef struct _HTTP_RESPONSE_CHUNK
{
    ULONG   buffer_size;                /* HTTP Response buffer size */
    UBYTE   *response_buffer;           /* HTTP Response buffer of the chunk */
} HTTP_RESPONSE_CHUNK;

/* HTTP response Payload */
typedef struct _HTTP_RESPONSE_PAYLOAD
{
    HTTP_API_Handle_t   *http_session_handle;
    HTTP_RESPONSE_CHUNK response_chunk;
    void                *user_data;
} HTTP_RESPONSE_PAYLOAD;

/* HTTP download notify Payload */
typedef struct _HTTP_ASYNC_NOTIFY_PAYLOAD
{
    HTTP_API_Handle_t       *session_handle;
    void                    *user_data;
    HTTP_API_ASYNC_Event_t  download_status;
    SYSTEM_STATUS           http_status;
} HTTP_ASYNC_NOTIFY_PAYLOAD;
/*}}}*/

typedef struct _OAUTH_REQUEST_INFO
{
    OAUTH_REQ_TYPE          req_type;
    VWSC_Conn_params_t      *conn_param;
    VWSC_Connection_t       *conn_ctap_request;  /* connection to resume the ctap request */
    UBYTE                   *client_assertion;
    SYSTEMUTIL_DLIST_List_t http_response_list;
    ULONG                   http_response_total_size;
} OAUTH_REQUEST_INFO;

/*******************************************************************************
 *                            Local static members                             *
 ******************************************************************************/
/* Access token */
VWSC_STATIC ULONG f_oauth_access_token_validity;
VWSC_STATIC char f_oauth_access_token[VWSC_OAUTH_MAX_ACCESS_TOKEN_SIZE];

/* Access token renewal state */
VWSC_STATIC bool f_oauth_is_token_renewal_progress;

/* Default values read from config */
VWSC_STATIC char f_stb_software_id[VWSC_OAUTH_STB_SOFTWARE_ID_LENGTH];
VWSC_STATIC bool f_sg_authorization_via_oauth;
VWSC_STATIC bool f_oauth_token_exchange;
VWSC_STATIC ULONG f_oauth_access_token_validity_offset;

/* Time debug for OAuth queries in ticks */
#ifdef IVP_VWS_OAUTH_DEBUG_WITH_PRINTF
VWSC_STATIC ULONG f_request_start_time = 0;

#define VWSC_OAUTH_UPDATE_REQUEST_START_TIME    f_request_start_time = OSTimeGet();
#define VWSC_OAUTH_PRINT_TIME_TO_ACQUIRE_TOKEN  \
            VWSC_DIAG_LOG_MIL(("OAUTH: Time [%lu ticks] to acquire new access_token", (OSTimeGet() - f_request_start_time))); f_request_start_time = 0;
#else
#define VWSC_OAUTH_UPDATE_REQUEST_START_TIME
#define VWSC_OAUTH_PRINT_TIME_TO_ACQUIRE_TOKEN
#endif /* IVP_VWS_OAUTH_DEBUG_WITH_PRINTF */

/* extern variables */
extern SYSTEMITC_API_QUEUE g_vwsc_sg_queue_handle;
extern VWSC_SG_Connection_t g_vwsc_sg_connection;
extern SYSTEMUTIL_THR_Mutex_t g_vwsc_sg_mutex;

/*******************************************************************************
 *                            Local static method prototypes                   *
 ******************************************************************************/
VWSC_STATIC void OAUTH_ReadDefaultConfig(void);

VWSC_STATIC size_t OAUTH_HTTP_API_HeaderCallback(char *buffer, size_t size, size_t nitems, void *user_data);
VWSC_STATIC size_t OAUTH_HTTP_API_WriteCallback(char *buffer, size_t size, size_t nitems, void *user_data);
VWSC_STATIC void OAUTH_HTTP_API_AsyncCallback(HTTP_API_Handle_t       *session_handle,
                                              HTTP_API_ASYNC_Event_t  event,
                                              SYSTEM_STATUS           status,
                                              void                    *user_data);

VWSC_STATIC SYSTEM_STATUS OAUTH_RegisterClient(OAUTH_REQUEST_INFO *req_info);
VWSC_STATIC SYSTEM_STATUS OAUTH_HandleRequestToken(OAUTH_REQUEST_INFO *req_info);

VWSC_STATIC void OAUTH_PerformNextRequest(ULONG http_code, OAUTH_REQUEST_INFO *req_info);

VWSC_STATIC STATUS OAUTH_GetClientId(UBYTE *client_id);
VWSC_STATIC STATUS OAUTH_PutClientId(UBYTE *client_id);
VWSC_STATIC STATUS OAUTH_InitAccessToken(void);
VWSC_STATIC STATUS OAUTH_PutAccessToken(UBYTE *access_token, ULONG expires_in);

VWSC_STATIC SYSTEM_STATUS OAUTH_AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t http_resp_list,
                                                        ULONG                   total_resp_size,
                                                        UBYTE                   **response_buffer);
VWSC_STATIC SYSTEM_STATUS OAUTH_FreeHttpResponseBuffer(HTTP_RESPONSE_PAYLOAD  *http_resp_payload);
VWSC_STATIC SYSTEM_STATUS OAUTH_ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list);
VWSC_STATIC SYSTEM_STATUS OAUTH_DecodeOAuthResponse(OAUTH_REQ_TYPE req_type,
                                        UBYTE *response_json,
                                        UBYTE **client_assertion);

VWSC_STATIC SYSTEM_STATUS OAUTH_PostRetryEvent(ULONG http_code, VWSC_Conn_params_t *conn_param);

VWSC_STATIC OAUTH_REQUEST_INFO *OAUTH_CreateRequestInfo(VWSC_Connection_t *conn);
VWSC_STATIC void OAUTH_FreeRequestInfo(OAUTH_REQUEST_INFO *req_info);
VWSC_STATIC void OAUTH_FreeResponseInfo(VWSC_Connection_t   *vwsc_conn,
                                        OAUTH_REQUEST_INFO  *req_info);

VWSC_STATIC void OAUTH_ProcessErrorResponse(OAUTH_REQUEST_INFO *req_info,
                                ULONG http_code, HTTP_API_ASYNC_Event_t event);

/*******************************************************************************
 *                            Exposed APIs                                     *
 ******************************************************************************/
SYSTEM_STATUS VWSC_OAUTH_Init(void)
{
    SYSTEM_STATUS sys_status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_OAUTH_Init"));

    OAUTH_ReadDefaultConfig();

    f_oauth_is_token_renewal_progress = false;

    f_oauth_access_token_validity = 0;
    memset_s(f_oauth_access_token, sizeof(f_oauth_access_token), 0, sizeof(f_oauth_access_token));

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}

bool VWSC_OAUTH_IsSGauthorizationViaOAUTH(void)
{
    return f_sg_authorization_via_oauth;
}

bool VWSC_OAUTH_IsAuthorizationForTokenExchangeSupported(void)
{
    return f_oauth_token_exchange;
}

bool VWSC_OAUTH_IsAccessTokenValid(void)
{
    bool                is_token_valid = false;
    SYSTEMTIME_TIMEDATE current_time = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_OAUTH_IsAccessTokenValid"));

    /* Read from NVRAM */
    if (f_oauth_access_token_validity == 0)
    {
        OAUTH_InitAccessToken();
    }

    if (f_oauth_access_token[0] != 0)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMTIME_GetTime(&current_time)))
        {
            if ((f_oauth_access_token_validity != 0) &&
                ((f_oauth_access_token_validity - f_oauth_access_token_validity_offset) > current_time))
            {
                is_token_valid = true;
            }
        }
        else
        {
            /* if the token expired then token will be renewed on 401, VWSC_SG_EVENT_UNAUTHORISE flow */
            VWSC_DIAG_LOG_WARN(("system time unavailable. The same token will be used. SG will decide the validity."));
            is_token_valid = true;
        }
    }

    VWSC_DIAG_LOG_INFO(("is_token_valid[%d] current_time[%lu] f_oauth_access_token_validity[%lu]",
        is_token_valid, current_time, f_oauth_access_token_validity));

    VWSC_DIAG_LOG_FN_EXIT(VWS_STATUS_OK);
    return is_token_valid;
}

bool VWSC_OAUTH_IsAccessTokenRenewalInProgress(void)
{
    return f_oauth_is_token_renewal_progress;
}

/* Valid based on VWSC_OAUTH_IsAccessTokenValid() */
char *VWSC_OAUTH_GetAccessToken(void)
{
    return f_oauth_access_token;
}

/* Start of the Access token acquire flow */
SYSTEM_STATUS VWSC_OAUTH_DeviceAssertion(VWSC_Connection_t *conn, void *req_info)
{
    SYSTEM_STATUS       status = VWS_STATUS_ERROR;
    VWSC_Connection_t   *vws_conn = NULL;
    OAUTH_REQUEST_INFO  *oauth_req_info = (OAUTH_REQUEST_INFO *)req_info;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_OAUTH_DeviceAssertion"));

    /* Create Request Info for the first time */
    if (NULL == oauth_req_info)
    {
        oauth_req_info = OAUTH_CreateRequestInfo(conn);
        if (NULL == oauth_req_info)
        {
            VWSC_DIAG_LOG_ERROR(("Failed to OAUTH_CreateRequestInfo"));
            VWSC_DIAG_LOG_FN_EXIT(status);
            return status;
        }
    }

    vws_conn = oauth_req_info->conn_param->conn;

    /* Request /oauth2/device_assertion */
    VWSC_DIAG_LOG_INFO(("req_type[%d] conn_ctap_request[%p]",
        oauth_req_info->req_type, oauth_req_info->conn_ctap_request));

    /* Append headers */
    HTTP_HEADER_APPEND(vws_conn->http_header_handle, VWSC_HTTP_CONTENT_TYPE_URL_ENCODED);
    HTTP_HEADER_APPEND(vws_conn->http_header_handle, VWSC_HTTP_ACCEPT_HEADER);

    VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
    if (NULL != g_vwsc_sg_connection.auth_header)
    {
        oauth_req_info->req_type = OAUTH_REQ_TYPE_DEVICE_ASSERTION_AUTHORIZATION;
        oauth_req_info->conn_param->need_to_authorise = true;
        oauth_req_info->conn_param->resent_authRequest = true;
    }
    else
    {
        oauth_req_info->req_type = OAUTH_REQ_TYPE_DEVICE_ASSERTION;
    }
    VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

    vws_conn->user_data = (void *)oauth_req_info;
    vws_conn->httpHeaderCb = OAUTH_HTTP_API_HeaderCallback;
    vws_conn->httpWriteCb = OAUTH_HTTP_API_WriteCallback;
    vws_conn->httpAsyncCb = OAUTH_HTTP_API_AsyncCallback;

    VWSC_DIAG_LOG_MIL(("Triggering "VWSC_OAUTH_API_DEVICE_ASSERTION" req_type %d", oauth_req_info->req_type));

    status = VWSC_Pass_Through_REST_Request(vws_conn,
                            VWSC_OAUTH_HTTP_METHOD_POST,
                            VWSC_OAUTH_API_DEVICE_ASSERTION,
                            VWSC_OAUTH_CLIENT_ASSERTION_TYPE,
                            NULL,
                            0,
                            VWSC_REST_API_DESTINATION_UHE_CTAP,
                            NULL,
                            0);

    if ((!SYSTEM_STATUS_IS_OK(status)) || (NULL == vws_conn->httpHandle))
    {
        VWSC_DIAG_LOG_ERROR(("Failed to process VWSC_Pass_Through_REST_Request, status[%d]", status));
        OAUTH_ProcessErrorResponse(oauth_req_info, VWS_HTTP_Status_None, HTTP_API_ASYNC_EVENT_ERROR);
    }

    VWSC_DIAG_LOG_INFO(("status:0x%X", status));
    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* VWSG_SG_EVENT_OAUTH_HTTP_WRITE_CB */
SYSTEM_STATUS VWSC_OAUTH_HandleHttpWriteCb(void *payload, UBYTE payload_size)
{
    SYSTEM_STATUS               system_status = VWS_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t http_resp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_RESPONSE_PAYLOAD       *http_resp_payload = (HTTP_RESPONSE_PAYLOAD *)payload;
    HTTP_RESPONSE_PAYLOAD       *http_node_payload = NULL;
    OAUTH_REQUEST_INFO          *req_info = NULL;

    VWSC_DIAG_LOG_FN_ENTRY("VWSC_OAUTH_HandleHttpWriteCb");
    VWSC_DIAG_LOG_INFO(("http_resp_payload[%p] payload_size: %d", http_resp_payload, payload_size));

    if ((NULL == http_resp_payload) || (0 == payload_size) || (NULL == http_resp_payload->http_session_handle))
    {
        VWSC_DIAG_LOG_FN_EXIT(VWS_STATUS_INVALID_PARAMETER);
        return VWS_STATUS_INVALID_PARAMETER;
    }

    VWSC_DIAG_LOG_INFO(("http_session_handle [0x%X]", http_resp_payload->http_session_handle));

    req_info = (OAUTH_REQUEST_INFO *)http_resp_payload->user_data;

    http_node_payload = (HTTP_RESPONSE_PAYLOAD *)VWS_alloc(payload_size);
    if (NULL != http_node_payload)
    {
        /* Copy the input node payload to local, then add it to list */
        memcpy_s(http_node_payload, sizeof(HTTP_RESPONSE_PAYLOAD), http_resp_payload, payload_size);

        if (SYSTEM_STATUS_IS_OK(system_status = SYSTEMUTIL_DLIST_NodeCreate(
                    &http_resp_node, VWSC_GET_SYSTEMUTIL_CONTEXT(), http_node_payload)))
        {
            VWSC_DIAG_LOG_INFO(("http_resp_node[0x%x] node_data[0x%x]", http_resp_node, http_node_payload));

            if (SYSTEM_STATUS_IS_OK(system_status = SYSTEMUTIL_DLIST_Append(
                        req_info->http_response_list, http_resp_node)))
            {
                system_status = VWS_STATUS_OK;
                req_info->http_response_total_size += http_node_payload->response_chunk.buffer_size;

                VWSC_DIAG_LOG_INFO(("total_size[0x%x] buffer_size[0x%x]",
                    req_info->http_response_total_size, http_node_payload->response_chunk.buffer_size));
            }
            else
            {
                VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append Failed !!! system_status[0x%X]", system_status));
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate Failed !!! system_status[0x%X]", system_status));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Memory allocation failed !!!"));
        VWS_free(http_resp_payload->response_chunk.response_buffer);  /* Free the response buffer */
        http_resp_payload->response_chunk.response_buffer = NULL;
    }

    /* Reset all the memories allocated */
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("Failure in System Utils !!! system_status : 0x%x", system_status));

        if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != http_resp_node)
        {
            SYSTEMUTIL_DLIST_NodeDestroy(http_resp_node);
        }
        if(NULL != http_node_payload)
        {
            OAUTH_FreeHttpResponseBuffer(http_node_payload);
        }
        system_status = VWS_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

VWSC_STATIC SYSTEM_STATUS OAUTH_PostRetryEvent(ULONG http_code, VWSC_Conn_params_t *conn_param)
{
    SYSTEM_STATUS           status = VWS_STATUS_ERROR;
    VWSC_SG_Payload_Retry_t sg_retry_payload = {0};

    sg_retry_payload.conn_param = conn_param;
    if (conn_param->conn != NULL && conn_param->conn->httpHandle != NULL)
    {
        HTTP_API_SessionDestroy(conn_param->conn->httpHandle);
        conn_param->conn->httpHandle = NULL;
    }

    VWSC_DIAG_LOG_INFO(("Posting to VWS_SG queue for Retry conn %p no_of_tries[%d]", conn_param, conn_param->no_of_tries));

    status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
        VWSG_SG_EVENT_RETRY_REQUEST,(void*) &sg_retry_payload,sizeof(VWSC_SG_Payload_Retry_t));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSC_DIAG_LOG_ERROR(("Post to VWS_SG queue for Retry failed, status[%d]",
                            status));
    }
    return status;
}

/* VWSG_SG_EVENT_OAUTH_HTTP_ASYNC_CB */
SYSTEM_STATUS VWSC_OAUTH_HandleHttpAsyncCb(void *payload_buffer, UBYTE payload_size)
{
    SYSTEM_STATUS               status = VWS_STATUS_ERROR;
    HTTP_ASYNC_NOTIFY_PAYLOAD   *http_notify_payload = (HTTP_ASYNC_NOTIFY_PAYLOAD *)payload_buffer;
    UBYTE                       *response_body_buffer = NULL;
    VWSC_Connection_t           *vwsc_conn = NULL;
    OAUTH_REQUEST_INFO          *req_info = NULL;
    ULONG                       http_code = 0;
    bool                        is_retry_allowed = false;

    VWSC_DIAG_LOG_FN_ENTRY("VWSC_OAUTH_HandleHttpAsyncCb");
    VWSC_DIAG_LOG_INFO(("http_notify_payload[%p] payload_size:%d", http_notify_payload, payload_size));

    if ((NULL == http_notify_payload) || (0 == payload_size) || (NULL == http_notify_payload->session_handle))
    {
        VWSC_DIAG_LOG_FN_EXIT(VWS_STATUS_INVALID_PARAMETER);
        return VWS_STATUS_INVALID_PARAMETER;
    }

    vwsc_conn = (VWSC_Connection_t *)http_notify_payload->user_data;
    req_info = (OAUTH_REQUEST_INFO *)vwsc_conn->user_data;

    HTTP_API_GetInfo(http_notify_payload->session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);

    VWSC_DIAG_LOG_INFO(("req_type[%d] http_code[%d] session_handle[0x%x] http_status[%d] download_status[%d] req_type[%d]",
                req_info->req_type, http_code, http_notify_payload->session_handle,
                http_notify_payload->http_status, http_notify_payload->download_status, req_info->req_type));

#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "VWSC_OAUTH_HandleHttpAsyncCb, conn=%p, event=%u, status=0x%08x, httpCode=%d req_type=%d",
        vwsc_conn, http_notify_payload->download_status, http_notify_payload->http_status, http_code, req_info->req_type);
#endif /* ENABLE_CMAF_LOGS */

    is_retry_allowed = VWSC_UHE_IsRetryAllowed(http_code, req_info->conn_param,HTTP_API_ASYNC_EVENT_UNDEF, NULL);

    /* Add OAuth specific retry */
    if (is_retry_allowed)
    {
        switch (http_code)
        {
            case HTTP_STATUS_CODE_400: /* Don't retry for Invalid request */
                is_retry_allowed = false;
                VWSC_DIAG_LOG_INFO(("No need to retry for Invalid request"));
                break;

            default:
                break;
        }
    }

    if (is_retry_allowed)
    {
        status = OAUTH_PostRetryEvent(http_code, req_info->conn_param);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            OAUTH_ProcessErrorResponse(req_info, http_code, http_notify_payload->download_status);
        }
    }
    else
    {
        switch (http_notify_payload->download_status)
        {
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            {
                VWSC_DIAG_LOG_INFO(("Download_succeeded, http_code[%d]", http_code));
                if (HTTP_STATUS_CODE_200 == http_code)
                {
                    status  = OAUTH_AggregateResponseBuffer(req_info->http_response_list,
                                        req_info->http_response_total_size, &response_body_buffer);
                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        status = OAUTH_DecodeOAuthResponse(req_info->req_type,
                                            response_body_buffer, &req_info->client_assertion);
                    }

                    /* Free the aggregate response body chunk */
                    if (NULL != response_body_buffer)
                    {
                       VWS_free(response_body_buffer);
                       response_body_buffer = NULL;
                    }
                }
            }
            break;

            case HTTP_API_ASYNC_EVENT_ERROR:
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
            default:
            {
                VWSC_DIAG_LOG_ERROR(("Fail to connect to OAUTH, event=%u, status=0x%08x",
                                        http_notify_payload->download_status, http_code));
            }
            break;
        }

        OAUTH_FreeResponseInfo(vwsc_conn, req_info);

        OAUTH_PerformNextRequest(http_code, req_info);
    }
    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *                            Internal APIs                                    *
 ******************************************************************************/
VWSC_STATIC void OAUTH_ReadDefaultConfig(void)
{
    SYSTEM_STATUS       system_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            software_id_len = VWSC_OAUTH_STB_SOFTWARE_ID_LENGTH;

    /* Open the file */
    system_status = SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_PATHNAME, &config_handle);
    if (SYSTEM_STATUS_IS_OK(system_status))
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                        "vwsc_oauth_configuration",
                                                        "sg_authorization_via_oauth",
                                                        &f_sg_authorization_via_oauth))
        {
            f_sg_authorization_via_oauth = false;
            VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg, default to %u",
                                "f_sg_authorization_via_oauth", f_sg_authorization_via_oauth));
        }
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                        "vwsc_oauth_configuration",
                                                        "access_token_validity_offset",
                                                        &f_oauth_access_token_validity_offset))
        {
            /* This offset is used to adjust the n/w delay. Shall be 3 to 10 secs range */
            f_oauth_access_token_validity_offset = 5; /* In Secs, Currently SG uses 10800 secs as MAX/default */
            VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                                "access_token_validity_offset", f_oauth_access_token_validity_offset));
        }
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                        "vwsc_oauth_configuration",
                                                        "stb_software_id",
                                                        &software_id_len,
                                                        f_stb_software_id))
        {
            memset_s(f_stb_software_id, VWSC_OAUTH_STB_SOFTWARE_ID_LENGTH, 0, VWSC_OAUTH_STB_SOFTWARE_ID_LENGTH);
            VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg", "stb_software_id"));
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                        "vwsc_oauth_configuration",
                                                        "oauth_token_exchange",
                                                        &f_oauth_token_exchange))
        {
            /* OAuth token exchange is supported by default when sg_authorization_via_oauth supported */
            if (f_sg_authorization_via_oauth)
            {
                f_oauth_token_exchange = true;
            }
            else
            {
                f_oauth_token_exchange = false;
            }
            VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg, default to %u",
                                "f_oauth_token_exchange", f_oauth_token_exchange));
        }

        VWSC_DIAG_LOG_INFO(("CONFIG values: f_sg_authorization_via_oauth: %u "
                "f_oauth_access_token_validity_offset: %u f_oauth_token_exchange: %u f_stb_software_id: %s",
                f_sg_authorization_via_oauth, f_oauth_access_token_validity_offset, f_oauth_token_exchange, f_stb_software_id));

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            VWSC_DIAG_LOG_ERROR(("Failed to close vws.cfg file"));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("ERROR in opening file vws.cfg"));
    }
}

VWSC_STATIC size_t OAUTH_HTTP_API_HeaderCallback(char *buffer, size_t size, size_t nitems, void *user_data)
{
    VWSC_Connection_t   *conn = (VWSC_Connection_t *)user_data;
    OAUTH_REQUEST_INFO  *req_info = NULL;
    long                http_code = 0;
    int                 str_status = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("OAUTH_HTTP_API_HeaderCallback"));

    HTTP_API_GetInfo(conn->httpHandle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
    VWSC_DIAG_LOG_INFO(("http_handle=%p http_code: %lu size=%u, nitems=%u",
        conn->httpHandle, http_code, size, nitems));

    req_info = (OAUTH_REQUEST_INFO *)conn->user_data;

    if ((http_code == HTTP_STATUS_CODE_401) && (NULL != req_info->conn_param))
    {
        if (nitems > MAX_UNAUTHORISED_HEADER_SIZE + 1)
        {
            if (!req_info->conn_param->resent_authRequest &&
                (strncmp_s(buffer, nitems, UNAUTHORISED_HEADER, MAX_UNAUTHORISED_HEADER_SIZE, &str_status) == EOK))
            {
                req_info->conn_param->need_to_authorise = true;
#if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "OAUTH_HTTP_API_HeaderCallback, conn=%p, HTTP_STATUS_CODE_401 need_to_authorise= true",conn);
#endif /* ENABLE_CMAF_LOGS */
            }
        }
        VWSC_SG_ParseHeader(buffer, req_info->conn_param, nitems);
    }
    return size * nitems;
}

VWSC_STATIC size_t OAUTH_HTTP_API_WriteCallback(char *buffer, size_t size, size_t nitems, void *user_data)
{
    SYSTEM_STATUS           status = VWS_STATUS_ERROR;
    VWSC_Connection_t       *conn = (VWSC_Connection_t *)user_data;
    OAUTH_REQUEST_INFO      *req_info = NULL;
    size_t                  number_of_bytes = size * nitems;
    HTTP_RESPONSE_PAYLOAD   http_resp_payload = {0};
    long                    http_code = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_WriteCallback"));

    HTTP_API_GetInfo(conn->httpHandle, HTTP_API_INFO_RESPONSE_CODE, &http_code);

    req_info = (OAUTH_REQUEST_INFO *)conn->user_data;

    VWSC_DIAG_LOG_INFO(("number_of_bytes[%d] http_code[%d] req_type[%d]", number_of_bytes, http_code, req_info->req_type));
    if ((http_code == HTTP_STATUS_CODE_401) && (NULL != req_info->conn_param) && req_info->conn_param->need_to_authorise)
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "OAUTH_HTTP_API_WriteCallback, conn=%p, HTTP_STATUS_CODE_401 "
            "Session Guard enabled and need to authorise, no need to send the response to clients", conn);
#endif /* ENABLE_CMAF_LOGS */
        VWSC_DIAG_LOG_FN_EXIT(VWS_STATUS_OK);
        return  size * nitems;
    }

    if ((NULL != buffer) && (number_of_bytes > 0))
    {
        http_resp_payload.response_chunk.response_buffer = VWS_alloc(number_of_bytes);
        if (NULL != http_resp_payload.response_chunk.response_buffer)
        {
            http_resp_payload.user_data = conn->user_data;
            http_resp_payload.http_session_handle = conn->httpHandle;
            http_resp_payload.response_chunk.buffer_size = number_of_bytes;
            memcpy_s(http_resp_payload.response_chunk.response_buffer, number_of_bytes, buffer, number_of_bytes);

            /* post an event */
            status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
                    VWSG_SG_EVENT_OAUTH_HTTP_WRITE_CB,(void*)(&http_resp_payload),sizeof(HTTP_RESPONSE_PAYLOAD));

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                VWS_free(http_resp_payload.response_chunk.response_buffer);
                http_resp_payload.response_chunk.response_buffer = NULL;
                VWSC_DIAG_LOG_ERROR(("VWSG_SG_EVENT_OAUTH_HTTP_WRITE_CB Post failed"));
            }
        }
    }
    return number_of_bytes;
}

VWSC_STATIC void OAUTH_HTTP_API_AsyncCallback(HTTP_API_Handle_t       *session_handle,
                                              HTTP_API_ASYNC_Event_t  event,
                                              SYSTEM_STATUS           http_status,
                                              void                    *user_data)
{
    SYSTEM_STATUS               system_status = VWS_STATUS_ERROR;
    HTTP_ASYNC_NOTIFY_PAYLOAD   http_notify_payload = {0};

    VWSC_DIAG_LOG_FN_ENTRY("OAUTH_HTTP_API_AsyncCallback");
    VWSC_DIAG_LOG_INFO(("session_handle[0x%x] event[%d]", session_handle, event));

    http_notify_payload.session_handle = session_handle;
    http_notify_payload.user_data = user_data;
    http_notify_payload.download_status = event;
    http_notify_payload.http_status = http_status;

    /* post an event */
    system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
            VWSG_SG_EVENT_OAUTH_HTTP_ASYNC_CB, (void *)&http_notify_payload, sizeof(HTTP_ASYNC_NOTIFY_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("VWSG_SG_EVENT_OAUTH_HTTP_ASYNC_CB :: Failed "));
    }
    VWSC_DIAG_LOG_FN_EXIT(system_status);
}

VWSC_STATIC SYSTEM_STATUS OAUTH_RegisterClient(OAUTH_REQUEST_INFO *req_info)
{
    SYSTEM_STATUS       status = VWS_STATUS_ERROR;
    UBYTE               client_id[EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE + 1] = {0};
    UBYTE               *auth_header = NULL;
    VWSC_Connection_t   *vws_conn = NULL;
    UBYTE               register_info[VWSC_OAUTH_REGISTER_INFO_LENGTH] = {0};

    if ((OK == OAUTH_GetClientId(client_id)) && (client_id[0] != 0))
    {
        VWSC_DIAG_LOG_INFO(("client_id[%s] already available", client_id));

        OAUTH_HandleRequestToken(req_info);
        return VWS_STATUS_OK;
    }

    /* Request /oauth2/register */
    auth_header = (UBYTE *)VWS_alloc(strlen((char *)VWSC_AUTHORIZATION_BEARER) +
                                strlen((char *)req_info->client_assertion) + 1);
    if (NULL != auth_header)
    {
        snprintf((char *)auth_header,
            (strlen((char *)VWSC_AUTHORIZATION_BEARER) + strlen((char *)req_info->client_assertion) + 1),
            VWSC_AUTHORIZATION_BEARER"%s", req_info->client_assertion);

        snprintf((char *)register_info, VWSC_OAUTH_REGISTER_INFO_LENGTH,
                VWSC_OAUTH_REGISTER_INFO_JSON, f_stb_software_id);

        vws_conn = req_info->conn_param->conn;

        /* Append headers */
        HTTP_HEADER_APPEND(vws_conn->http_header_handle, VWSC_HTTP_CONTENT_TYPE_JSON);
        HTTP_HEADER_APPEND(vws_conn->http_header_handle, auth_header);

        req_info->req_type = OAUTH_REQ_TYPE_REGISTER;
        vws_conn->user_data = (void *)req_info;

        vws_conn->httpHeaderCb = OAUTH_HTTP_API_HeaderCallback;
        vws_conn->httpWriteCb = OAUTH_HTTP_API_WriteCallback;
        vws_conn->httpAsyncCb = OAUTH_HTTP_API_AsyncCallback;

        VWSC_DIAG_LOG_INFO(("Triggering "VWSC_OAUTH_API_REGISTER" req_type %d with %s",
                req_info->req_type, register_info));

        status = VWSC_Pass_Through_REST_Request(vws_conn,
                                VWSC_OAUTH_HTTP_METHOD_POST,
                                VWSC_OAUTH_API_REGISTER,
                                NULL,
                                (char *)register_info,
                                strnlen_s((char *)register_info, VWSC_OAUTH_REGISTER_INFO_LENGTH),
                                VWSC_REST_API_DESTINATION_UHE_CTAP,
                                NULL,
                                0);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSC_DIAG_LOG_ERROR(("Failed to process VWSC_Pass_Through_REST_Request, status[%d]", status));
            OAUTH_ProcessErrorResponse(req_info, VWS_HTTP_Status_None, HTTP_API_ASYNC_EVENT_ERROR);
        }

        VWS_free(auth_header);
        auth_header = NULL;
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Failed to allocate memory for auth_header"));
    }

    VWSC_DIAG_LOG_INFO(("status:0x%X", status));
    return status;
}

VWSC_STATIC SYSTEM_STATUS OAUTH_HandleRequestToken(OAUTH_REQUEST_INFO *req_info)
{
    SYSTEM_STATUS       status = VWS_STATUS_ERROR;
    UBYTE               client_id[EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE + 1] = {0};
    char                *query_string = NULL;
    VWSC_Connection_t   *vws_conn = NULL;

    /* Request /oauth2/token */
    vws_conn = req_info->conn_param->conn;
    if (OK == OAUTH_GetClientId(client_id))
    {
        query_string = (char *)VWS_alloc(VWSC_MAX_URL_BUFFER_SIZE);
        if (NULL != query_string)
        {
            snprintf((char *)query_string, VWSC_MAX_URL_BUFFER_SIZE,
                VWSC_OAUTH_QUERY_STRING_ACCESS_TOKEN, client_id, req_info->client_assertion);

            /* Append headers */
            vws_conn->http_header_handle = HTTP_API_SlistAppend(vws_conn->http_header_handle,
                                            (const char *)VWSC_HTTP_CONTENT_TYPE_URL_ENCODED);

            req_info->req_type = OAUTH_REQ_TYPE_ACCESS_TOKEN;
            vws_conn->user_data = (void *)req_info;

            vws_conn->httpHeaderCb = OAUTH_HTTP_API_HeaderCallback;
            vws_conn->httpWriteCb = OAUTH_HTTP_API_WriteCallback;
            vws_conn->httpAsyncCb = OAUTH_HTTP_API_AsyncCallback;

            VWSC_DIAG_LOG_INFO(("Triggering "VWSC_OAUTH_API_TOKEN" req_type %d with %s",
                    req_info->req_type, query_string));

            status = VWSC_Pass_Through_REST_Request(vws_conn,
                                    VWSC_OAUTH_HTTP_METHOD_POST,
                                    VWSC_OAUTH_API_TOKEN,
                                    query_string,
                                    NULL,
                                    0,
                                    VWSC_REST_API_DESTINATION_UHE_CTAP,
                                    NULL,
                                    0);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                VWSC_DIAG_LOG_ERROR(("Failed to process VWSC_Pass_Through_REST_Request, status[%d]", status));
                OAUTH_ProcessErrorResponse(req_info, VWS_HTTP_Status_None, HTTP_API_ASYNC_EVENT_ERROR);
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("Failed to allocate memory for query_string"));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Failed to get client_id from NVRAM"));
    }

    if(NULL != query_string)
    {
        VWS_free(query_string); /* Free allocated memory for query_string buffer */
        query_string = NULL;
    }

    VWSC_DIAG_LOG_INFO(("status:0x%X", status));
    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

VWSC_STATIC OAUTH_REQUEST_INFO *OAUTH_CreateRequestInfo(VWSC_Connection_t *conn)
{
    SYSTEM_STATUS       status = VWS_STATUS_ERROR;
    OAUTH_REQUEST_INFO  *req_info = NULL;

    req_info = (OAUTH_REQUEST_INFO *)VWS_alloc(sizeof(OAUTH_REQUEST_INFO));
    if (NULL != req_info)
    {
        memset_s(req_info, sizeof(OAUTH_REQUEST_INFO), 0, sizeof(OAUTH_REQUEST_INFO));

        /* Get available connection param from g_vwsc_sg_connection.conn_param */
        req_info->conn_param = VWSC_SG_Get_FreeConnParam();
        if (NULL != req_info->conn_param)
        {
            /*
             * Allocate for VWSC_Connection_t instead of taking from f_vwsc_connections
             * because we won't have proper http_conn to use f_vwsc_connections
             */
            req_info->conn_param->conn = (VWSC_Connection_t *)VWS_alloc(sizeof(VWSC_Connection_t));
        }
    }

    if ((NULL != req_info) && (NULL != req_info->conn_param->conn))
    {
        memset_s(req_info->conn_param->conn, sizeof(VWSC_Connection_t), 0, sizeof(VWSC_Connection_t));

        VWSC_OAUTH_UPDATE_REQUEST_START_TIME;

        req_info->conn_ctap_request = conn;
        req_info->req_type = OAUTH_REQ_TYPE_DEVICE_ASSERTION;
        req_info->client_assertion = NULL;
        req_info->http_response_total_size = 0;

        status = SYSTEMUTIL_DLIST_Create(&req_info->http_response_list,
                                VWSC_GET_SYSTEMUTIL_CONTEXT(), HTTP_RESPONSE_CHUNK_MAX_NODES);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            f_oauth_is_token_renewal_progress = true;
            status = VWS_STATUS_OK;
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("http_response_list creation failed error: 0x%x", status));
        }
    }

    if (VWS_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("Failed to get VWS connection"));
        if (NULL != req_info)
        {
            VWS_free(req_info);
            req_info = NULL;
        }
    }
    VWSC_DIAG_LOG_INFO(("req_info[%p]", req_info));
    return req_info;
}

VWSC_STATIC void OAUTH_FreeRequestInfo(OAUTH_REQUEST_INFO *req_info)
{
    VWSC_DIAG_LOG_INFO(("Freeing request info"));

    /* Free the request info data */
    if (NULL != req_info->client_assertion)
    {
        VWS_free(req_info->client_assertion);
        req_info->client_assertion = NULL;
    }

    /* Destroy the list */
    SYSTEMUTIL_DLIST_Destroy(req_info->http_response_list);
    req_info->http_response_list = NULL;
    req_info->http_response_total_size = 0U;

    if (NULL != req_info->conn_param)
    {
        if (NULL != req_info->conn_param->conn)
        {
            VWS_free(req_info->conn_param->conn);
            req_info->conn_param->conn = NULL;
        }

        /* Reset cached conn_param */
        memset_s((void *)req_info->conn_param, sizeof(VWSC_Conn_params_t), 0, sizeof(VWSC_Conn_params_t));
    }

    VWS_free(req_info);
    req_info = NULL;

    /* Reset access token renewal status */
    f_oauth_is_token_renewal_progress = false;
}

VWSC_STATIC void OAUTH_FreeResponseInfo(VWSC_Connection_t   *vwsc_conn,
                                        OAUTH_REQUEST_INFO  *req_info)
{
    VWSC_DIAG_LOG_INFO(("Freeing response info"));

    /* reset response list */
    OAUTH_ResetHttpResponseList(req_info->http_response_list);
    req_info->http_response_total_size = 0;

    /* Free the header_list allocated */
    if (NULL != vwsc_conn->http_header_handle)
    {
        HTTP_API_SlistFreeAll(vwsc_conn->http_header_handle);
        vwsc_conn->http_header_handle = NULL;
    }

    /* Destroy http session */
    HTTP_API_SessionDestroy(vwsc_conn->httpHandle);

    /* Reset vwsc_conn */
    memset_s((void *)vwsc_conn, sizeof(VWSC_Connection_t), 0, sizeof(VWSC_Connection_t));

    /* Reset cached conn_param */
    memset_s((void *)req_info->conn_param, sizeof(VWSC_Conn_params_t), 0, sizeof(VWSC_Conn_params_t));
    req_info->conn_param->conn = vwsc_conn;
}

VWSC_STATIC void OAUTH_PerformNextRequest(ULONG http_code, OAUTH_REQUEST_INFO *req_info)
{
    SYSTEM_STATUS                   status = VWS_STATUS_ERROR;
    VWSC_Conn_params_t              *conn_param = NULL;
    VWSC_SG_Payload_Unauthorized_t  payload = {0};
    bool                            is_error = false;

    VWSC_DIAG_LOG_INFO(("http_code[%d] req_type[%d]", http_code, req_info->req_type));

    if ((HTTP_STATUS_CODE_401 == http_code) && (OAUTH_REQ_TYPE_DEVICE_ASSERTION == req_info->req_type))
    {
        VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
        g_vwsc_sg_connection.un_auth_conn = req_info->conn_param->conn;
        VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

        /* process for /oauth2/device_assertion with authorization */
        req_info->req_type = OAUTH_REQ_TYPE_DEVICE_ASSERTION_AUTHORIZATION;

        payload.conn = req_info->conn_ctap_request;
        payload.user_data = (void *)req_info;
        payload.is_oauth_request = true;

        VWSC_DIAG_LOG_MIL(("Received 401 error,posting VWSC_SG_EVENT_UNAUTHORISE"));

        /* VWSC_OAUTH_DeviceAssertion will be called on the event */
        status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
                    VWSC_SG_EVENT_UNAUTHORISE, (void *)&payload, sizeof(payload));
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            is_error = true;
            VWSC_DIAG_LOG_ERROR(("Failed to post VWSC_SG_EVENT_UNAUTHORISE"));
        }
    }
    else if (HTTP_STATUS_CODE_200 == http_code)
    {
        switch (req_info->req_type)
        {
            case OAUTH_REQ_TYPE_DEVICE_ASSERTION_AUTHORIZATION:
                status = OAUTH_RegisterClient(req_info);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_ERROR(("Failed to register client, status[%d]", status));
                    is_error = true;
                }
                break;

            case OAUTH_REQ_TYPE_REGISTER:
                status = OAUTH_HandleRequestToken(req_info);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_ERROR(("Failed to fetch access token, status[%d]", status));
                    is_error = true;
                }
                break;

            case OAUTH_REQ_TYPE_ACCESS_TOKEN:
                VWSC_DIAG_LOG_INFO(("Successfully got access token. Resuming the ctap request"));
                VWSC_OAUTH_PRINT_TIME_TO_ACQUIRE_TOKEN;

                if (req_info->conn_ctap_request != NULL)
                {
                    /* Find the connection param of actual CTAP/SG request and resume */
                    conn_param = VWSC_SG_Find_ConnParam(req_info->conn_ctap_request);
                    if (conn_param)
                    {
                        VWSC_DIAG_LOG_INFO(("Resuming SG request, conn[%p] destination[%d] method[%s] path[%s] query[%s]",
                                conn_param->conn,
                                conn_param->vwsc_req_params.destination,
                                conn_param->vwsc_req_params.method,
                                conn_param->vwsc_req_params.path,
                                conn_param->vwsc_req_params.query));

                        /* Already authorized. Resuming the actual SG request */
                        conn_param->need_to_authorise = false;
                        status = VWSC_Pass_Through_REST_Request(conn_param->conn,conn_param->vwsc_req_params.method,
                                                                conn_param->vwsc_req_params.path,conn_param->vwsc_req_params.query,
                                                                conn_param->vwsc_req_params.payload,
                                                                conn_param->vwsc_req_params.payload_len,
                                                                conn_param->vwsc_req_params.destination,
                                                                NULL, 0);
                    }
                }
                else
                {
                    VWSC_DIAG_LOG_INFO(("There is no SG request to be resumed"));
                    status = VWS_STATUS_OK;
                }
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_ERROR(("Failed to resume CTAP request, status[%d]", status));
                    is_error = true;
                }
                else
                {
#ifdef ALIGN_WITH_OVP
                    VWS_NWM_UpdateOAUTHStatus(VWSC_NWM_OAUTH_STATUS_OK);
#endif /* ALIGN_WITH_OVP */
                    /* Free the request info created */
                    OAUTH_FreeRequestInfo(req_info);
                }
                break;

            default:
                VWSC_DIAG_LOG_ERROR(("unsupported req_type[%d]", req_info->req_type));
                is_error = true;
                break;
        }
    }
    else
    {
        is_error = true;
        VWSC_DIAG_LOG_ERROR(("http_code[%d]", http_code));
    }

    if (is_error)
    {
        VWSC_DIAG_LOG_ERROR(("Failed to get access_token"));
        OAUTH_ProcessErrorResponse(req_info, http_code, HTTP_API_ASYNC_EVENT_ERROR);
    }
}

VWSC_STATIC STATUS OAUTH_GetClientId(UBYTE *client_id)
{
    STATUS              status = ERROR;
    STORAGE_OAUTH_INFO  *oauth_info = NULL;

    oauth_info = (STORAGE_OAUTH_INFO *)VWS_alloc(sizeof(STORAGE_OAUTH_INFO));
    if (NULL != oauth_info)
    {
        memset_s(oauth_info, sizeof(STORAGE_OAUTH_INFO), 0, sizeof(STORAGE_OAUTH_INFO));

        status = STORAGE_API_GetOAuthInfo(oauth_info);
        if (OK == status)
        {
            memcpy_s(client_id, EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE, oauth_info->client_id, EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE);
        }
        VWS_free(oauth_info);
        oauth_info = NULL;
    }
    return status;
}

VWSC_STATIC STATUS OAUTH_PutClientId(UBYTE *client_id)
{
    STATUS              status = ERROR;
    STORAGE_OAUTH_INFO  *oauth_info = NULL;

    oauth_info = (STORAGE_OAUTH_INFO *)VWS_alloc(sizeof(STORAGE_OAUTH_INFO));
    if (NULL != oauth_info)
    {
        memset_s(oauth_info, sizeof(STORAGE_OAUTH_INFO), 0, sizeof(STORAGE_OAUTH_INFO));

        status = STORAGE_API_GetOAuthInfo(oauth_info);
        if (OK == status)
        {
            memcpy_s(oauth_info->client_id, EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE, client_id, EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE);

            status = STORAGE_API_PutOAuthInfo(oauth_info);
            VWSC_DIAG_LOG_INFO(("Updated client_id, status[%d]", status));
        }
        VWS_free(oauth_info);
        oauth_info = NULL;
    }
    return status;
}

VWSC_STATIC STATUS OAUTH_InitAccessToken(void)
{
    STATUS              status = ERROR;
    STORAGE_OAUTH_INFO  *oauth_info = NULL;

    if (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE > 1)
    {
        oauth_info = (STORAGE_OAUTH_INFO *)VWS_alloc(sizeof(STORAGE_OAUTH_INFO));
        if (NULL != oauth_info)
        {
            memset_s(oauth_info, sizeof(STORAGE_OAUTH_INFO), 0, sizeof(STORAGE_OAUTH_INFO));

            status = STORAGE_API_GetOAuthInfo(oauth_info);
            if (OK == status)
            {
                f_oauth_access_token_validity = oauth_info->access_token_validity;
                strcpy_s(f_oauth_access_token,
                        VWSC_OAUTH_MAX_ACCESS_TOKEN_SIZE,
                        (const char *)oauth_info->access_token);
            }
            VWS_free(oauth_info);
            oauth_info = NULL;
        }
    }
    VWSC_DIAG_LOG_INFO(("status[%d] access_token_validity[%d] f_oauth_access_token[%s]",
        status, f_oauth_access_token_validity, f_oauth_access_token));
    return status;
}

VWSC_STATIC STATUS OAUTH_PutAccessToken(UBYTE *access_token, ULONG expires_in)
{
    STATUS              status = OK;
    SYSTEMTIME_TIMEDATE current_time = 0U;
    STORAGE_OAUTH_INFO  *oauth_info = NULL;
    ULONG               access_token_validity = 0;

    if (SYSTEM_STATUS_IS_OK(SYSTEMTIME_GetTime(&current_time)))
    {
        access_token_validity = current_time + expires_in;
    }

    if (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE > 1)
    {
        oauth_info = (STORAGE_OAUTH_INFO *)VWS_alloc(sizeof(STORAGE_OAUTH_INFO));
        if (NULL != oauth_info)
        {
            memset_s(oauth_info, sizeof(STORAGE_OAUTH_INFO), 0, sizeof(STORAGE_OAUTH_INFO));

            status = STORAGE_API_GetOAuthInfo(oauth_info);
            if (OK == status)
            {
                oauth_info->access_token_validity = access_token_validity;
                strcpy_s((char *)oauth_info->access_token,
                        (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE + 1),
                        (const char *)access_token);

                status = STORAGE_API_PutOAuthInfo(oauth_info);
                VWSC_DIAG_LOG_INFO(("Updated access_token, status[%d] access_token_validity[%d] current_time[%d]",
                        status, oauth_info->access_token_validity, current_time));
            }
            VWS_free(oauth_info);
            oauth_info = NULL;
        }
    }

    /* Copying Access token on local copy */
    if (OK == status)
    {
        f_oauth_access_token_validity = access_token_validity;
        strcpy_s(f_oauth_access_token, VWSC_OAUTH_MAX_ACCESS_TOKEN_SIZE, (const char *)access_token);

        VWSC_DIAG_LOG_INFO(("Updated access_token on local cache, access_token_validity[%d] current_time[%d]",
                    status, f_oauth_access_token_validity, current_time));
    }
    return status;
}

/*******************************************************************************
 *                            Local static methods implementation              *
 ******************************************************************************/
/* Aggreate all the response chunks into single buffer for response parsing  */
VWSC_STATIC SYSTEM_STATUS OAUTH_AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t   http_resp_list,
                                                  ULONG                     total_resp_size,
                                                  UBYTE                     **response_buffer)
{
    SYSTEM_STATUS               system_status = VWS_STATUS_ERROR;
    SYSTEMUTIL_DLIST_Count_t    num_of_nodes = 0;
    SYSTEMUTIL_DLIST_ListNode_t current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_RESPONSE_PAYLOAD       *node_data    = NULL;
    uint32_t                    node_idx = 0;
    uint32_t                    offset = 0;

    VWSC_DIAG_LOG_FN_ENTRY("OAUTH_AggregateResponseBuffer");
    VWSC_DIAG_LOG_INFO(("http_resp_list=[0x%x] total_resp_size = %d", http_resp_list, total_resp_size));
    do
    {
        if (0 == total_resp_size)
        {
            VWSC_DIAG_LOG_ERROR(("total_resp_size: %d", total_resp_size));
            break;
        }

        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if (!SYSTEM_STATUS_IS_OK(system_status) && (0 == num_of_nodes))
        {
            VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Count: Failed"));
            break;
        }
        VWSC_DIAG_LOG_INFO(("num_of_nodes: %d", num_of_nodes));

       *response_buffer = (UBYTE *)VWS_alloc(total_resp_size + 1);
        if (NULL == *response_buffer)
        {
            VWSC_DIAG_LOG_ERROR(("Aggregate response buffer allocation failed"));
            break;
        }
        VWSC_DIAG_LOG_INFO(("Aggregate response buffer allocated, Pointer: 0x%x",*response_buffer));

        current_node = SYSTEMUTIL_DLIST_First(http_resp_list);
        for(; (node_idx < num_of_nodes) && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != current_node); node_idx++)
        {
            node_data = (HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
            VWSC_DIAG_LOG_INFO(("current_node 0x%x: node_data 0x%x:",current_node, node_data));
            if (NULL != node_data)
            {
                VWSC_DIAG_LOG_INFO(("Copied chunk %d to buffer. Write offset: %u",node_idx, offset));

                memcpy_s(&((*response_buffer)[offset]), total_resp_size + 1 - offset,
                                                node_data->response_chunk.response_buffer,
                                                node_data->response_chunk.buffer_size);
                offset += node_data->response_chunk.buffer_size;
                node_data = NULL;
            }
            current_node = SYSTEMUTIL_DLIST_Next(http_resp_list, current_node);
        }

        if (offset != total_resp_size)
        {
            VWSC_DIAG_LOG_ERROR(("Entire response is not copied to response buffer"));
            VWS_free(*response_buffer);
            *response_buffer = NULL;
        }
        else
        {
            system_status = VWS_STATUS_OK;
            (*response_buffer)[offset] = 0;
            VWSC_DIAG_LOG_INFO(("Entire response is copied to response buffer"));
            VWSC_DIAG_LOG_INFO(("[%s]", *response_buffer));
        }
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return (system_status);
}

VWSC_STATIC SYSTEM_STATUS OAUTH_DecodeOAuthResponse(OAUTH_REQ_TYPE req_type,
                                        UBYTE *response_json,
                                        UBYTE **client_assertion)
{
    SYSTEM_STATUS           system_status = VWS_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item    json_object = NULL;
    SYSTEMUTIL_JSON_Item    json_item = NULL;
    UBYTE                   *json_string = NULL;
    ULONG                   expires_in = 0;

    /* Need to parse after Async callback received */
    json_object = SYSTEMUTIL_JSON_Parse((const char*)response_json, VWSC_GET_SYSTEMUTIL_CONTEXT());
    if (NULL != json_object)
    {
        switch (req_type)
        {
            case OAUTH_REQ_TYPE_DEVICE_ASSERTION_AUTHORIZATION:
            {
                json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "client_assertion");
                json_string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_item);
                if (NULL != json_string)
                {
                    *client_assertion = VWS_alloc(strlen((char *)json_string) + 1);
                    if (NULL != *client_assertion)
                    {
                        system_status = VWS_STATUS_OK;

                        strcpy_s((char *)*client_assertion,
                            strlen((char *)json_string) + 1,
                            (char *)json_string);
                        VWSC_DIAG_LOG_INFO(("client_assertion[%s]", *client_assertion));
                    }
                }
            }
                break;

            case OAUTH_REQ_TYPE_REGISTER:
            {
                json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "client_id");
                json_string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_item);
                if (NULL != json_string)
                {
                    if (OK == OAUTH_PutClientId(json_string))
                    {
                        system_status = VWS_STATUS_OK;
                        VWSC_DIAG_LOG_INFO(("oauth_client_id[%s]", json_string));
                    }
                }
            }
                break;

            case OAUTH_REQ_TYPE_ACCESS_TOKEN:
            {
                json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "access_token");
                json_string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_item);
                if (NULL != json_string)
                {
                    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "expires_in");
                    expires_in = SYSTEMUTIL_JSON_Item_GetInt32(json_item);

                    if (OK == OAUTH_PutAccessToken(json_string, expires_in))
                    {
                        system_status = VWS_STATUS_OK;
                        VWSC_DIAG_LOG_INFO(("oauth_access_token[%s] expires_in[%d]", json_string, expires_in));
                    }
                }
            }
                break;

            default:
            {
                VWSC_DIAG_LOG_INFO(("oauth2_req_type[%d] undefined", req_type));
            }
                break;
        }
        SYSTEMUTIL_JSON_Item_Delete(json_object);
    }
    return system_status;
}

/* Reset http response header and body list  */
VWSC_STATIC SYSTEM_STATUS OAUTH_ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list)
{
    SYSTEM_STATUS               system_status = VWS_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTP_RESPONSE_PAYLOAD       *node_data    = NULL;
    SYSTEMUTIL_DLIST_Count_t    num_of_nodes = 0;
    ULONG                       node_idx = 0;

    VWSC_DIAG_LOG_FN_ENTRY("OAUTH_ResetHttpResponseList");
    if (NULL != http_resp_list)
    {
        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if (!SYSTEM_STATUS_IS_OK(system_status) && (0 == num_of_nodes))
        {
            system_status  = VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_INFO(("SYSTEMUTIL_DLIST_Count: Failed"));
        }
        else if (num_of_nodes > 0)
        {
            VWSC_DIAG_LOG_INFO(("num_of_nodes:[%d]", num_of_nodes));
            for (; ((node_idx < num_of_nodes) &&
                  (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(http_resp_list, &current_node))); node_idx++)
            {
                if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == current_node)
                {
                    continue;
                }
                node_data = (HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
                VWSC_DIAG_LOG_INFO(("current_node 0x%x: node_data 0x%x:", current_node, node_data));
                if (node_data != NULL)
                {
                    OAUTH_FreeHttpResponseBuffer(node_data);
                    node_data = NULL;
                }
                /* destroy the node */
                (void)SYSTEMUTIL_DLIST_NodeDestroy(current_node);
                current_node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }
    }
    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return(system_status);
}

/* Free the memory allocated to store http response header and body */
VWSC_STATIC SYSTEM_STATUS OAUTH_FreeHttpResponseBuffer(HTTP_RESPONSE_PAYLOAD  *http_resp_payload)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY("OAUTH_FreeHttpResponseBuffer");

    if (NULL != http_resp_payload)
    {
        if (NULL != http_resp_payload->response_chunk.response_buffer)
        {
            VWS_free(http_resp_payload->response_chunk.response_buffer);
            http_resp_payload->response_chunk.response_buffer = NULL;
        }
        VWS_free(http_resp_payload);
        http_resp_payload = NULL;
    }
    else
    {
        VWSC_DIAG_LOG_INFO(("http_resp_payload IS NULL "));
        status = VWS_STATUS_ERROR;
    }
    VWSC_DIAG_LOG_FN_EXIT(status);
    return(status);
}

VWSC_STATIC void OAUTH_ProcessErrorResponse(OAUTH_REQUEST_INFO *req_info,
                                ULONG http_code, HTTP_API_ASYNC_Event_t event)
{
    VWSC_Connection_t   *vws_conn = req_info->conn_ctap_request;
    char                http_error[HTTP_API_ERROR_SIZE];
#ifdef ALIGN_WITH_OVP
    VWSC_NWM_OAUTH_STATUS   oauth_status = VWSC_NWM_OAUTH_STATUS_OK;

    switch (http_code)
    {
        case VWS_HTTP_Status_BadRequest:
        {
            oauth_status = VWSC_NWM_OAUTH_STATUS_FAILED_INVALID_REQUEST;
        }
            break;

        case VWS_HTTP_Status_Unauthorized:
        {
            oauth_status = VWSC_NWM_OAUTH_STATUS_FAILED_UNAUTHORIZED;
        }
            break;

        case VWS_HTTP_Status_InternalServerError:
        {
            oauth_status = VWSC_NWM_OAUTH_STATUS_FAILED_SERVER_ERROR;
        }
            break;

        case VWS_HTTP_Status_ServiceUnavailable:
        {
            oauth_status = VWSC_NWM_OAUTH_STATUS_FAILED_SERVER_UNABLE_TO_PROCESS;
        }
            break;

        case VWS_HTTP_Status_None:
        default:
        {
            oauth_status = VWSC_NWM_OAUTH_STATUS_FAILED;
        }
            break;
    }
    if (VWSC_OAUTH_IsSGauthorizationViaOAUTH())
    {
        VWS_NWM_UpdateOAUTHStatus(oauth_status);
    }
#endif /* ALIGN_WITH_OVP */

#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "OAUTH_ProcessErrorResponse, vws_conn=%p, HTTP connection to UHE aborted, event=%u", vws_conn, event);
#endif /* ENABLE_CMAF_LOGS */

    if (vws_conn != NULL)
    {
        if (strnlen_s(vws_conn->http_error, HTTP_API_ERROR_SIZE) > 0)
        {
            strncpy_s(http_error, (sizeof(char) * HTTP_API_ERROR_SIZE),
                vws_conn->http_error, strnlen_s(vws_conn->http_error,HTTP_API_ERROR_SIZE));
        }
        else
        {
            snprintf(http_error, sizeof(http_error), "Fail to connect to UHE, event=%u", event);
        }

        VWSC_Send_Restful_Response_Multipart((void *)vws_conn, VWS_HTTP_Status_RequestTimeout,
                     strlen(http_error), "text/plain; charset=utf-8", true, NULL, http_error, strlen(http_error));

#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "OAUTH_ProcessErrorResponse, conn=%p, Timeout. http_error: %s", vws_conn, http_error);
#endif /* ENABLE_CMAF_LOGS */
    }

    OAUTH_FreeRequestInfo(req_info);
}

