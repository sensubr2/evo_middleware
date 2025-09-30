/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of VWSC RESTful functions
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | Y. CHEN  | 21/02/2013  | CQ ??????:  Implementation of VWSC RESTful functions     |
 +----------+-------------+---------------------------------------------------------+

 PUBLIC FUNCTIONS :
 =================


 INTERNAL FUNCTIONS :
 ==================

*/

/*########################## INCLUDE ######################*/

#include <sys/types.h>

#include "type.h"
#ifdef ALIGN_WITH_OVP
#include "device.h"
#include "xtv1_037.h"
#endif /*ALIGN_WITH_OVP*/
#include "ucos.h"
#include "hditype.h"
#include "apitype.h"
#include "netutils.h"

#include "vwsc_common.h"
#include "vwsc_util.h"
#include "vwsc_api_rest.h"
#include "vwsc_uhe_api.h"
#include "vwsc_connection.h"
#include "vws_platform.h"
#include "vws_mem.h"
#include "vws_ref_error.h"


#ifdef ALIGN_WITH_OVP
#include "nwm.h"

#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "cloud_sync.h"
#include "istorage.h"
#endif /*ALIGN_WITH_OVP*/

/*This two headers are file lighttpd, will need to abstract for platform other than Fusion/Evolution*/
#include "buffer.h"
#include "keyvalue.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#include <sys/socket.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>

/*########################## TYPES ########################*/

typedef struct VWSC_HTTPSERVER_API
{
    HTTPSERVER_API_PBag_t http_pbag;
    HTTPSERVER_API_PBag_t https_pbag;
} VWSC_HTTPSERVER_API_t;

typedef struct _VWS_REQUEST_TIMING_INFO
{
    uint32_t                    req_id;
    HTTPSERVER_API_Connection_t http_conn;
    VWSC_Connection_t           *vwsc_conn;
    ULONG                       time_in;
    ULONG                       time_out;
} VWS_REQUEST_TIMING_INFO;

/*########################## MACROS #######################*/
#define VWSC_HTTPSERVER_CLOUD_REF_PREFIX "ctap/r1.3.0"
#define VWSC_HTTPSERVER_CLOUD_REF_PREFIX_LEN (11)
#ifdef ALIGN_WITH_OVP
/* Blocked channel force sync to be done on these screen navigations. Temporary solution for release.
    Will be removed once device settings is available.*/
#define VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_1 "/kv3guide?"
#define VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_1_LEN (10)
#define VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_2 "/channelPage?"
#define VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_2_LEN (13)
#define VWSC_HTTPSERVER_CTAP_ABOUT_PREFIX "/ctap/about"
#define VWSC_HTTPSERVER_CTAP_ABOUT_PREFIX_LEN (11)
#endif /*ALIGN_WITH_OVP*/
#define VWSC_HTTPSERVER_HEADER_CONTROL_PROXY "ControlProxy"
#define VWSC_HTTPSERVER_HEADER_CONTROL_PROXY_LEN (12)

/* Timing information for query processing */
#define MAX_CONN_TIME_INFO  20

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

/* array of httpserver pbags */
VWSC_STATIC VWSC_HTTPSERVER_API_t *f_vwsc_httpserver_apis = NULL;
VWSC_STATIC uint32_t httpserver_apis_count = 0U;
VWSC_STATIC VWS_REQUEST_TIMING_INFO f_conn_time_info[MAX_CONN_TIME_INFO] = {0};
VWSC_STATIC bool f_notify_vws_event_status = false;
VWSC_STATIC VWSCEventStatusHandler f_vws_event_status_handler = NULL;

/*#################### INTERNAL FUNCTIONS ##################*/
static SYSTEM_STATUS VWSC_HTTPSERVER_GetDstIPFromRequestURI(const char* uri, char* dstip, uint32_t dstIpBufSize);
static SYSTEM_STATUS VWSC_HTTPSERVER_GetUri(HTTPSERVER_API_Connection_t conn, char* uri, uint32_t uri_len, const char* query, uint32_t query_len);
static BOOLEAN VWSC_IsBoxInConnectedState(BOOLEAN is_cloud_ref_api);
#ifdef ALIGN_WITH_OVP
static void VWSC_GetDestinationUtil(int32_t *destination, const char *path, const char *query);
#else
static void VWSC_GetDestinationUtil(int32_t *destination, const char *path);
#endif /*ALIGN_WITH_OVP*/

static void updateRequestReceived(HTTPSERVER_API_Connection_t connection, VWSC_Connection_t *conn, char *uri, char *method);
static void updateResponseSent(HTTPSERVER_API_Connection_t connection, uint32_t http_code);

VWSC_STATIC SYSTEM_STATUS VWSC_Process_Restful_Request(VWSC_Connection_t *conn,
                                                       const char *clntAddr,
                                                       const char *method,
                                                       const char *path,
                                                       size_t path_len,
                                                       const char *query,
                                                       size_t query_len,
                                                       const char *payload,
                                                       size_t payload_len,
                                                       int32_t destination,
                                                       int32_t alternate_dest,
                                                       BOOLEAN is_connectivity_check_req,
                                                       char* ip_addr_buf,
                                                       char* uri,
                                                       uint32_t uri_len,
                                                       VWS_HTTP_Content_Type_e accept_type,
                                                       VWS_HTTP_Content_Type_e content_type);




/** @brief Process event from HTTP server
 *
 *  @param[in] connection - HTTP connection
 *  @param[in] cb_status - callback status, (reason for callback)
 *  @param[in] user_data - not used
 */
VWSC_STATIC void VWSC_HTTPSERVER_Callback(HTTPSERVER_API_Connection_t connection,
                             HTTPSERVER_API_CB_STATUS_t cb_status,
                             HTTPSERVER_API_UserData_t user_data)
{
    VWSC_Msg_Data_t msgData;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_Callback"));

    VWSC_DIAG_LOG_INFO(("VWSC_HTTPSERVER_Callback(%u, %p)", cb_status, connection));

#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "VWSC_HTTPSERVER_Callback(%u, %p)", cb_status, connection);
#endif /* ENABLE_CMAF_LOGS */

    switch (cb_status)
    {
        case HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED:
            VWSC_DIAG_LOG_INFO(("VWSC_HTTPSERVER_Callback-HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED"));
            msgData.httpserver_connection = connection;
            SYSTEMITC_API_PostEvent(&VWSC_GET_MSG_QUEUE(),
                                    VWSC_HTTPSERVER_REQUEST_RECEIVED_EVENT, /* Event Type*/
                                    &msgData, /* Payload */
                                    sizeof(msgData) ); /* Payload Size */
            break;

        case HTTPSERVER_API_CB_STATUS_RESPONSE_SENT:
            VWSC_DIAG_LOG_INFO(("VWSC_HTTPSERVER_Callback-HTTPSERVER_API_CB_STATUS_RESPONSE_SENT"));
            msgData.httpserver_connection = connection;
            SYSTEMITC_API_PostEvent(&VWSC_GET_MSG_QUEUE(),
                                    VWSC_HTTPSERVER_RESPONSE_SENT_EVENT, /* Event Type*/
                                    &msgData, /* Payload */
                                    sizeof(msgData) ); /* Payload Size */
            break;

        case HTTPSERVER_API_CB_STATUS_ERROR:
            VWSC_DIAG_LOG_WARN(("VWSC_HTTPSERVER_Callback-HTTPSERVER_API_CB_STATUS_ERROR"));
            break;

        default:
            VWSC_DIAG_LOG_WARN(("VWSC_HTTPSERVER_Callback-default"));
            break;
    }
}

/** @brief register and return HTTP Server PBAG */
VWSC_STATIC HTTPSERVER_API_PBag_t VWSC_HTTPSERVER_PBAG_Register(const char *ipaddr,
                                                                const char *uri,
                                                                uint16_t portnum,
                                                                char *alias,
                                                                char *path_to_alias,
                                                                bool isSsl,
                                                                const char *realm,
                                                                const char *user,
                                                                const char *passwd)
{
    SYSTEM_STATUS status;
    HTTPSERVER_API_PBag_t pbag;
    char * user_data = "userdata";

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_PBAG_Register"));

    VWSC_DIAG_LOG_INFO(("VWSC_HTTPSERVER_PBAG_Register(ipaddr=\"%s\", uri=\"%s\", portnum=%u, isSsl=%u, realm=%s, user=%s, passwd=%s",
                        ipaddr, uri, portnum, isSsl, realm, user, passwd));

    // Create pbag.
    status = HTTPSERVER_API_PBAG_Create(&pbag);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create Error"));
        return HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    }

    /* Fill pbag. */
    if (uri)
    {
        status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag, VWSC_HTTPSERVER_Callback);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb Error"));
            goto fail_cleanup;
        }

        status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, (HTTPSERVER_API_UserData_t)user_data);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data Error"));
            goto fail_cleanup;
        }

        status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag, (char*)uri);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri Error"));
            goto fail_cleanup;
        }
    }
    else if (alias && path_to_alias)
    {
        status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag, alias);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Alias Error"));
            goto fail_cleanup;
        }

        status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag, path_to_alias);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Path_to_Alias Error"));
            goto fail_cleanup;
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("VWSC_HTTPSERVER_PBAG_Register - Invalid Arguments"));
        goto fail_cleanup;
    }

    status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, (char*)ipaddr);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr Error"));
        goto fail_cleanup;
    }

    status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, portnum);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port Error"));
        goto fail_cleanup;
    }

    if (isSsl)
    {
        status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag, isSsl);
        if (HTTPSERVER_API_STATUS_OK != status)
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl Error"));
            goto fail_cleanup;
        }

        if (realm && realm[0])
        {
            status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag, (char*)realm);
            if (HTTPSERVER_API_STATUS_OK != status)
            {
                VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm Error"));
                goto fail_cleanup;
            }
        }

        if (user && user[0])
        {
            status = HTTPSERVER_API_PBAG_SetParam_User(pbag, (char*)user);
            if (HTTPSERVER_API_STATUS_OK != status)
            {
                VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User Error"));
                goto fail_cleanup;
            }
        }

        if (passwd && passwd[0])
        {
            status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag, (char*)passwd);
            if (HTTPSERVER_API_STATUS_OK != status)
            {
                VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd Error"));
                goto fail_cleanup;
            }
        }
    }

    /* Register pbag */
    status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB Error"));
        goto fail_cleanup;
    }

    VWSC_DIAG_LOG_FN_EXIT((status));

    return pbag;

fail_cleanup:

    VWSC_DIAG_LOG_ERROR(("VWSC_HTTPSERVER_Init Fail"));

    HTTPSERVER_API_PBAG_Destroy(pbag);
    return HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
}


/** @brief register HTTP Server Alias */
SYSTEM_STATUS VWSC_API_Register_HTTP_Server_Alias(const char *url_path, const char *physical_path)
{
    uint32_t i;
    SYSTEM_STATUS status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_API_Register_HTTP_Server_Alias"));

    VWSC_DIAG_LOG_INFO(("VWSC_API_Register_HTTP_Server_Alias(url_path=\"%s\", physical_path=\"%s\")", url_path, physical_path));
    for (i=0;i<httpserver_apis_count;i++)
    {
        if (f_vwsc_httpserver_apis[i].http_pbag == HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
        {
            break;
        }
    }

    if (i< httpserver_apis_count)
    {
        f_vwsc_httpserver_apis[i].http_pbag = VWSC_HTTPSERVER_PBAG_Register(VWSC_GET_HTTPSERVER_IPADDR(), NULL,
                                                                            VWSC_GET_HTTPSERVER_PORTNUM(),
                                                                            (char *)url_path, (char *)physical_path,
                                                                            false, NULL, NULL, NULL);
        if (f_vwsc_httpserver_apis[i].http_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
        {
            status = VWS_STATUS_OK;
        }
    }
    else
    {
        VWSC_DIAG_LOG_WARN(("VWSC_API_Register_HTTP_Server_Alias - no more http alias"));
    }

    return status;

}

VWSC_STATIC bool isHostInCacheBlockList(const char *host)
{
    uint32_t i;

    VWSC_DIAG_LOG_FN_ENTRY(("isHostInCacheBlockList"));

    for (i=0U; i<VWSC_GET_BLOCK_LIST_NUM() && i<CACHE_BLOCK_LIST_MAX; i++)
    {
        if (strncmp(host, VWSC_GET_BLOCK_LIST_Array(i).host, VWS_MAX_REST_HOST_LENGTH) == 0U)
        {
            return true;
        }
    }

    return false;
}


/** @brief Callback function to send RESTful response via HTTP server
 *
 *  @param[in] userData - connection to HTTPServer
 *  @param[in] httpCode - HTTP status code
 *  @param[in] respSize - total size of response, 0 if unknown
 *  @param[in] contentType - MIME content type, for json, should be "application/json"
 *  @param[in] completed - true if this is last fragment (or the only fragment)
 *  @param[in] additionalHeader - additional header to be sent back in response
 *  @param[in] respBuffer - response buffer or uri in case of redirect
 *  @param[in] respBufferSize - response buffer size or uri size in case of redirect
 *  @param[in] redirectToUHE - whether the request should be redirected to the cloud
 *
 *Note: in case of redirect respBuffer used to pass uri and respBufferLength to pass uri length
 */

void VWSC_Handle_Platform_Response(void *userData,
                                   uint32_t httpCode,
                                   int32_t respSize,
                                   const char* contentType,
                                   bool completed,
                                   const char *additionalHeader,
                                   const char *respBuffer,
                                   uint32_t respBufferSize,
                                   bool redirectToUHE)
{
    SYSTEM_STATUS       status = VWS_STATUS_OK;
    VWSC_Connection_t   *conn = (VWSC_Connection_t*)userData;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Handle_Platform_Response"));
    VWSC_DIAG_LOG_INFO(("send response buffer %p, size=%u", respBuffer, respBufferSize));

    if (redirectToUHE)
    {
        if ((respBuffer) && (respBufferSize > 0))
        {
            VWSC_Msg_Data_t msgData = {0};
            char dstIp[VWS_MAX_REST_HOST_LENGTH];
            memset(dstIp, 0, VWS_MAX_REST_HOST_LENGTH);
            if (respBufferSize < VWS_MAX_URI_LEN)
            {
                status = VWSC_HTTPSERVER_GetDstIPFromRequestURI(respBuffer, dstIp, VWS_MAX_REST_HOST_LENGTH);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_ERROR(("Error retrieving dstIp from uri: %d", respBuffer));
                    status = VWS_STATUS_ERROR;
                }
                else if (isHostInCacheBlockList((const char *)dstIp))
                {
                    VWSC_DIAG_LOG_INFO(("Request with local dstIp will not be redirected: %s", dstIp));
                    status = VWS_STATUS_CONTENT_NOT_FOUND;
                }
                else
                {
                    status = HTTPSERVER_API_GetMethod(conn->http_conn, msgData.redirectData.method, VWSC_MAX_METHOD_LEN);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_ERROR(("failed to get method from connection"));
                }
                memset(msgData.redirectData.uri, 0, VWS_MAX_URI_LEN);
                    if(respBufferSize < sizeof(msgData.redirectData.uri))
                    {
                strncpy(msgData.redirectData.uri, respBuffer, respBufferSize);
                msgData.redirectData.uriLength = respBufferSize;
                msgData.httpserver_connection = conn->http_conn;
                VWSC_DIAG_LOG_INFO(("Redirect response, uri: %s, uri length: %d", respBuffer, respBufferSize));
                SYSTEMITC_API_PostEvent(&VWSC_GET_MSG_QUEUE(),
                VWSC_HTTPSERVER_REDIRECT_REQUEST_EVENT, /* Event Type*/
                &msgData, /* Payload */
                sizeof(msgData) ); /* Payload Size */
                    }
                    else
                    {
                        VWSC_DIAG_LOG_ERROR(("Too long respBufferSize(%d), max(%d)", respBufferSize, sizeof(msgData.redirectData.uri) - 1 ));
                        status = VWS_STATUS_ERROR;
                    }
                }
            }/*end correct resp buffer size*/
            else
            {
                VWSC_DIAG_LOG_ERROR(("Redirect data, wrong data size: %d", respBufferSize));
                status = VWS_STATUS_ERROR;
            }
        }/*end respBuffer not NULL*/
        else
        {
            VWSC_DIAG_LOG_ERROR(("Redirect data invalid params: %d", respBufferSize));
            status = VWS_STATUS_ERROR;
        }

    }/*end need redirect*/
    else
    {
        VWSC_DIAG_LOG_INFO(("Request handled, sending response (size = %d)", respBufferSize));
        VWSC_DIAG_LOG_INFO(("<RESP> VWSC_Handle_Platform_Response: Request handled, sending response (size = %d) "
                "vwsc_conn:%p http_conn:%p", respBufferSize, conn, conn->http_conn));
        VWSC_Send_Restful_Response_Multipart(userData, httpCode, respSize, contentType, completed, additionalHeader, respBuffer, respBufferSize);
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (status == VWS_STATUS_CONTENT_NOT_FOUND)
        {
            VWSC_DIAG_LOG_INFO(("<RESP> VWSC_Handle_Platform_Response: content not found"));
            VWSC_Send_Restful_Response_Multipart(userData, VWS_HTTP_Status_NotFound, 0, NULL, true, NULL, NULL, 0);
        }
        else
        {
            VWSC_DIAG_LOG_MIL(("<RESP> Failed to process,status:0x%X", status));
            VWSC_Send_Restful_Response_Multipart(userData, VWS_HTTP_Status_InternalServerError, 0, NULL, true, NULL, NULL, 0);
        }
    }
}

void VWSC_Process_Redirect_Request(HTTPSERVER_API_Connection_t httpConnection, char* method, char* uri, uint32_t uriLength)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWSC_Connection_t *conn = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Process_Redirect_Request"));

    status = VWSC_Find_Connection(&conn, httpConnection);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = VWSC_Pass_Through_REST_Request(conn, method, NULL, NULL, NULL, 0, VWSC_REST_API_DESTINATION_UHE_BCCM, uri, uriLength);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSC_DIAG_LOG_ERROR(("Redirect failed! uri: %s, length: %d", uri, uriLength));
            status = VWS_STATUS_ERROR;
        }

    }/*end successfully found connection*/
    else
    {
       VWSC_DIAG_LOG_ERROR(("Failed to locate connection"));
       status = VWS_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSC_DIAG_LOG_MIL(("<RESP> Failed to process,status:0x%X", status));
        VWSC_Send_Restful_Response_Multipart((void*)conn, VWS_HTTP_Status_InternalServerError, 0, NULL, true, NULL, NULL, 0);
    }
}

/** @brief Callback function to send RESTful response via HTTP server
 *
 *  @param[in] userData - connection to HTTPServer
 *  @param[in] httpCode - HTTP status code
 *  @param[in] respSize - total size of response, 0 if unknown
 *  @param[in] contentType - MIME content type, for json, should be "application/json"
 *  @param[in] completed - true if this is last fragment (or the only fragment)
 *  @param[in] additionalHeader - additional header to be sent back in response
 *  @param[in] respBuffer - response buffer
 *  @param[in] respBufferSize - response buffer size
 */
void VWSC_Send_Restful_Response_Multipart(void *userData,
                                          uint32_t httpCode,
                                          int32_t respSize,
                                          const char* contentType,
                                          bool completed,
                                          const char *additionalHeader,
                                          const char *respBuffer,
                                          uint32_t respBufferSize)
{
    SYSTEM_STATUS status;
    size_t header_len=0;
    char *header_val=NULL;
    VWSC_Connection_t *conn = (VWSC_Connection_t*)userData;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Send_Restful_Response_Multipart"));
    VWSC_DIAG_LOG_INFO(("send response buffer %p, size=%u", respBuffer, respBufferSize));

    if (conn && conn->http_conn)
    {
        if (conn->resp_count == 0 && conn->header_count == 0)
        {
            char header[2048];
            int offset = 0;

            my_snprintf(header, sizeof(header), offset, "HTTP/1.1 %u %s\r\n", httpCode, get_http_status_name(httpCode));

            if (respSize > 0 || completed)
            {
                my_snprintf(header, sizeof(header), offset, "Content-Length: %d\r\n", respSize);
            }
            else
            {
                my_snprintf(header, sizeof(header), offset, "Transfer-Encoding: chunked\r\n", respSize);
                conn->chunked = true;
            }

            if (contentType)
            {
                my_snprintf(header, sizeof(header), offset, "Content-Type: %s\r\n", contentType);
            }
            // TODO
            // offset += snprintf(header+offset, sizeof(header) - offset, "Date: Mon, 26 Sep 2011 16:01:43 GMT\r\n");
            my_snprintf(header, sizeof(header), offset, "Server: vws/1.0\r\n");
            my_snprintf(header, sizeof(header), offset, "Cache-Control: no-store\r\n");

            // Check to add "Access-Control-Allow-Origin, for both "Simple" and "Preflight" requests.
            status = HTTPSERVER_API_GetHeaderValue(conn->http_conn, "Origin", &header_val, &header_len);
            if(status == HTTPSERVER_API_STATUS_OK)
            {
                //TODO: Compare header value against valid domains. Consider making domains.cfg file(?)...
                my_snprintf(header, sizeof(header), offset, "Access-Control-Allow-Origin: *\r\n");
                VWSC_DIAG_LOG_INFO(("Adding Access-Control-Allow-Origin: *, value: %s", header_val));
            }
            else
            {
                if(status != HTTPSERVER_API_STATUS_ITEM_NOT_FOUND)
                {
                    VWSC_DIAG_LOG_WARN(("HTTPSERVER_API_GetHeaderValue fault: 'Access-Control-Allow-Origin', status 0x%08x", status));
                }
            }

            if (completed)
            {
                /* As per HTTP/1.1, A server that does not support persistent connections MUST send the
                   "close" connection option in last fragment (or the only fragment) of the response */
                my_snprintf(header, sizeof(header), offset, "%s", "Connection: close\r\n");
            }

            if (additionalHeader)
            {
                my_snprintf(header, sizeof(header), offset, "%s", additionalHeader);
            }

            my_snprintf(header, sizeof(header), offset, "\r\n");

            if (offset > sizeof(header))
            {
                VWSC_DIAG_LOG_WARN(("header truncated to %u bytes", sizeof(header)));
                offset = sizeof(header);
            }

            if (conn->sock_fd <= 0)
            {
                HTTPSERVER_API_Get_Socket(conn->http_conn, &conn->sock_fd);
                fcntl(conn->sock_fd, F_SETFL, O_RDWR); /* remove O_NONBLOCK flag */
            }

            send(conn->sock_fd, header, offset, 0);
            conn->header_count+=offset;
        }

        if (respBuffer && respBufferSize)
        {
            if (conn->chunked)
            {
                char chunk_header[20];
                snprintf(chunk_header, sizeof(chunk_header), "%x\r\n", respBufferSize);
                send(conn->sock_fd, chunk_header, strlen(chunk_header), 0);
            }
            send(conn->sock_fd, respBuffer, respBufferSize, 0);
            if (conn->chunked)
            {
                send(conn->sock_fd, "\r\n", 2, 0);
            }
            conn->resp_count += respBufferSize;
        }
        if (completed)
        {
            if (conn->chunked)
            {
                send(conn->sock_fd, "0\r\n\r\n", 5, 0);
            }
            fcntl(conn->sock_fd, F_SETFL, O_NONBLOCK);
            updateResponseSent(conn->http_conn, httpCode);
            HTTPSERVER_API_Close_Socket(conn->http_conn);
            memset(conn, 0, sizeof(VWSC_Connection_t));
            VWSC_DIAG_LOG_INFO(("send complete"));
        }
    }
}


/*#################### PUBLIC FUNCTIONS ##################*/

/** @brief Initialize HTTP server to accept REST requests */
SYSTEM_STATUS VWSC_HTTPSERVER_Init(void)
{
    SYSTEM_STATUS status;
    uint32_t i;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_Init"));

    /* Initialise the library */
    status = HTTPSERVER_API_Init();
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_Init ERROR"));
        return VWS_STATUS_ERROR;
    }

    /* allocate pbags array */
    /*  increase number of apis by 1 to have an additional entries for alias api */
    httpserver_apis_count = VWSC_GET_NUM_API_PATHS() + 1;
    f_vwsc_httpserver_apis = (VWSC_HTTPSERVER_API_t*)VWSC_Util_Alloc(sizeof(VWSC_HTTPSERVER_API_t)*httpserver_apis_count);
    VWSC_DIAG_LOG_INFO(("number of allocated http apis %d ", httpserver_apis_count));

    for (i=0;i<VWSC_GET_NUM_API_PATHS();i++)
    {
        char host[VWS_MAX_REST_HOST_LENGTH+1];
        uint32_t port = 0;

        if (!VWSC_GET_API_PATHS_Array()[i].uri_path) continue;

        if (strcmp(VWSC_GET_API_PATHS_Array()[i].host, "\0"))
        {
            strncpy(host, VWSC_GET_API_PATHS_Array()[i].host, VWS_MAX_REST_HOST_LENGTH);
            VWSC_DIAG_LOG_INFO(("Taking a host %s defined for this path: %s", host, VWSC_GET_API_PATHS_Array()[i].uri_path));
        }
        else
        {
            strncpy(host, VWSC_GET_HTTPSERVER_IPADDR(), VWS_MAX_REST_HOST_LENGTH);
            VWSC_DIAG_LOG_INFO(("Taking GW IP for host %s defined for this path: %s", host, VWSC_GET_API_PATHS_Array()[i].uri_path));
        }

        if (VWSC_GET_API_PATHS_Array()[i].port != 0)
        {
            port = VWSC_GET_API_PATHS_Array()[i].port;
            VWSC_DIAG_LOG_INFO(("Taking port %d defined for this path: %s", port, VWSC_GET_API_PATHS_Array()[i].uri_path));
        }
        else
        {
            port = VWSC_GET_HTTPSERVER_PORTNUM();
            VWSC_DIAG_LOG_INFO(("Taking GW IP for port %d defined for this path: %s", port, VWSC_GET_API_PATHS_Array()[i].uri_path));
        }

        VWSC_DIAG_LOG_INFO(("##httpserver uri %s, port %d ", host, port));
        f_vwsc_httpserver_apis[i].http_pbag = VWSC_HTTPSERVER_PBAG_Register(host,
                                                                            VWSC_GET_API_PATHS_Array()[i].uri_path,
                                                                            port,
                                                                            NULL, NULL, false, NULL, NULL, NULL);
        if (!VWSC_GET_HTTPS_SERVER_ENABLE()) continue;

        f_vwsc_httpserver_apis[i].https_pbag= VWSC_HTTPSERVER_PBAG_Register(host,
                                                                            VWSC_GET_API_PATHS_Array()[i].uri_path,
                                                                            port,
                                                                            NULL, NULL, true,
                                                                            VWSC_GET_HTTPS_SERVER_REALM(),
                                                                            VWSC_GET_HTTPS_SERVER_USER(),
                                                                            VWSC_GET_HTTPS_SERVER_PASSWD());
    }


    VWSC_DIAG_LOG_FN_EXIT((status));

    return VWS_STATUS_OK;
}


/** @brief Terminate HTTP server that handles REST requests */
SYSTEM_STATUS VWSC_HTTPSERVER_Term(void)
{
    uint32_t i;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_Term"));

    VWSC_DIAG_LOG_INFO(("VWSC_HTTPSERVER_Term"));

    for (i=0;i<httpserver_apis_count;i++)
    {
        if (f_vwsc_httpserver_apis[i].http_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
        {
            (void)HTTPSERVER_API_Unregister_Uri_CB(f_vwsc_httpserver_apis[i].http_pbag);

            (void)HTTPSERVER_API_PBAG_Destroy(f_vwsc_httpserver_apis[i].http_pbag);

            f_vwsc_httpserver_apis[i].http_pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
        }
        if (f_vwsc_httpserver_apis[i].https_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
        {
            (void)HTTPSERVER_API_Unregister_Uri_CB(f_vwsc_httpserver_apis[i].https_pbag);

            (void)HTTPSERVER_API_PBAG_Destroy(f_vwsc_httpserver_apis[i].https_pbag);

            f_vwsc_httpserver_apis[i].https_pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
        }
    }

    VWSC_Util_Free(f_vwsc_httpserver_apis);
    f_vwsc_httpserver_apis = NULL;
    (void)HTTPSERVER_API_Term();

    return VWS_STATUS_OK;
}

/** @brief Process /cmdc/services
 *
 *  @param clntConn  -   connection from lighttpd
 *  @param clntAddr  -   client address
 *  @param method    -   HTTP method
 *  @param path      -   HTTP URI path
 *  @param path_len  -   length of path
 *  @param query     -   HTTP URI query string
 *  @param query_len -   length of query string
 *  @param destination - VWSC_REST_API_DESTINATION_UHE_CMDC: forward to UHE/CMDC simulator
 *                       VWSC_REST_API_DESTINATION_UHE_PPS:  forward to UHE/PPS simulator
 *                       VWSC_REST_API_DESTINATION_UHE_UPM:  forward to UHE/UPM
 *                       VWSC_REST_API_DESTINATION_UHE_HEP:  forward to UHE/UPM
 *                       VWSC_REST_API_DESTINATION_PLATFORM: proxy to fusion platform service
 *
 *  @retVal VWS_STATUS_OK - processed successfully
 *  @retVal other - failure
 */
VWSC_STATIC SYSTEM_STATUS VWSC_Process_Restful_Request(VWSC_Connection_t *conn,
                                                       const char *clntAddr,
                                                       const char *method,
                                                       const char *path,
                                                       size_t path_len,
                                                       const char *query,
                                                       size_t query_len,
                                                       const char *payload,
                                                       size_t payload_len,
                                                       int32_t destination,
                                                       int32_t alternate_dest,
                                                       BOOLEAN is_connectivity_check_req,
                                                       char* ip_addr_buf,
                                                       char* uri,
                                                       uint32_t uri_len,
                                                       VWS_HTTP_Content_Type_e accept_type,
                                                       VWS_HTTP_Content_Type_e content_type)
{
    SYSTEM_STATUS status    = VWS_STATUS_ERROR;
    BOOLEAN is_connected     = FALSE;
    BOOLEAN in_wrm     = FALSE; /* used to identify if system in waitingroom state or not, irrespective of mode (foreground/background) */
    BOOLEAN in_bkgd_wrm     = FALSE; /* used to identify if system is in background waiting room state or not */
    BOOLEAN is_ctap_about     = FALSE; /* used to identify ctap/about request or not */
    BOOLEAN is_white_list_url     = FALSE; /*used to identify UX API request or not */
    int32_t route_to_dest    = VWSC_REST_API_DESTINATION_INVALID;
    char *sub_string = NULL;
    errno_t safec_status = EOK;
    BOOLEAN is_cloud_ref_api = FALSE;
#ifdef ALIGN_WITH_OVP
    BOOLEAN is_force_sync_required = TRUE;
#endif /*ALIGN_WITH_OVP*/

#ifdef ALIGN_WITH_OVP
    VWS_NWM_GetWRMState(&in_wrm, &in_bkgd_wrm);

    if (in_wrm == TRUE)
    {
        if (EOK == (safec_status = strstr_s((char *)path,
                                               VWSC_MAX_REST_PATH_LENGTH-1,
                                               VWSC_HTTPSERVER_CTAP_ABOUT_PREFIX,
                                               VWSC_HTTPSERVER_CTAP_ABOUT_PREFIX_LEN,
                                               (char **)&sub_string)))
        {
            is_ctap_about = TRUE;
        }
        else
        {
            VWSC_DIAG_LOG_WARN(("strstr_s failed [%d]", safec_status));
        }
#ifdef SESSION_GUARD_ENABLED
        is_white_list_url = VWSC_UHE_IsWhitelistURL(uri);
#endif
    }
#endif

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Process_Restful_Request"));

#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "VWSC_Process_Restful_Request():: conn=%p, destination: %u, alternate_dest: %u, is_connectivity_check_req: %d",conn,destination,alternate_dest,is_connectivity_check_req);
    syslog(LOG_INFO, "VWSC_Process_Restful_Request()::in_wrm:%d in_bkgd_wrm:%d is_ctap_about:%d is_white_list_url:%d uri:%s", in_wrm, in_bkgd_wrm, is_ctap_about, is_white_list_url, uri);
#endif /* ENABLE_CMAF_LOGS */

    if ((destination == VWSC_REST_API_DESTINATION_UHE_CMDC) ||
        (destination == VWSC_REST_API_DESTINATION_UHE_PPS)  ||
        (destination == VWSC_REST_API_DESTINATION_UHE_UPM)  ||
        (destination == VWSC_REST_API_DESTINATION_UHE_HEP)  ||
        (destination == VWSC_REST_API_DESTINATION_UHE_SGW)  ||
        (destination == VWSC_REST_API_DESTINATION_UHE_CTAP) ||
        (destination == VWSC_REST_API_DESTINATION_UHE_DCTAP)||
        (destination == VWSC_REST_API_DESTINATION_GATEWAY) ||
        (destination == VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM)||
        (destination == VWSC_REST_API_DESTINATION_PROVISIONING) ||
        (destination == VWSC_REST_API_DESTINATION_UHE_PC_CTAP) ||
        (destination == VWSC_REST_API_DESTINATION_UHE_CSDS))
    {
        /* isConnectivityCheckReq flag is TRUE */
        conn->req_destination_type = VWS_REQ_DESTINATION_TYPE_UHE;
        if(TRUE == is_connectivity_check_req)
        {
            /*Cloud ref api requests should be allowed during sync transition phase.*/
            if (EINVAL == (safec_status = strstr_s((char *)path,
                                                   VWSC_MAX_REST_PATH_LENGTH-1,
                                                   VWSC_HTTPSERVER_CLOUD_REF_PREFIX,
                                                   VWSC_HTTPSERVER_CLOUD_REF_PREFIX_LEN,
                                                   (char **)&sub_string)))
            {
                VWSC_DIAG_LOG_WARN(("strstr_s failed [%d]", safec_status));
            }
            else if(EOK == safec_status)
            {
                is_cloud_ref_api = TRUE;
            }

            is_connected = VWSC_IsBoxInConnectedState(is_cloud_ref_api);
            if ( VWSC_REST_API_DESTINATION_UHE_DCTAP == alternate_dest )
            {
                /*In case of Alternate Destination with DCTAP Need to validate path and FTI Setup */
#ifdef ALIGN_WITH_OVP
                VWSC_GetDestinationUtil(&route_to_dest, path, query);
#else
                VWSC_GetDestinationUtil(&route_to_dest, path);
#endif /*ALIGN_WITH_OVP*/
                /*If the box is in connected mode above function returns VWSC_REST_API_DESTINATION_UHE_CTAP as destination
                  But now since we have ctap running on PC also,destination will be picked according to config */
                if((destination == VWSC_REST_API_DESTINATION_UHE_PC_CTAP) && (route_to_dest == VWSC_REST_API_DESTINATION_UHE_CTAP))
                {
                    route_to_dest = destination;
                }
            }
            else if (TRUE == is_connected)
            {
                route_to_dest = destination;
            }
            else
            {
                route_to_dest = alternate_dest;
            }

#ifdef ALIGN_WITH_OVP
            /* Handle Blocked sync on navigating to Guide and Channel Page*/
            if((TRUE == is_connected) && CLIENT_GetForceSyncConfig())
            {
                /* Look for Guide*/
                if (EOK == (safec_status = strstr_s((char *)uri,
                                                       VWSC_MAX_URL_BUFFER_SIZE,
                                                       VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_1,
                                                       VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_1_LEN,
                                                       (char **)&sub_string)))
                {
                    VWSC_DIAG_LOG_INFO(("Guide transition detected. Forcs sync needed."));
                }
                else if (EOK == (safec_status = strstr_s((char *)uri,
                                                           VWSC_MAX_URL_BUFFER_SIZE,
                                                           VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_2,
                                                           VWSC_BLOCKED_SYNC_ON_SCREEN_TRANSTION_2_LEN,
                                                           (char **)&sub_string)))
                {
                    VWSC_DIAG_LOG_INFO(("Channel Page transition detected. Forcs sync needed."));
                }
                else
                {
                    VWSC_DIAG_LOG_INFO(("Its not a Guide/ChannelPage transition. Forcs sync not needed."));
                    is_force_sync_required = FALSE;
                }

                if(TRUE == is_force_sync_required)
                {
                    VWSC_DIAG_LOG_INFO(("Guide/ChannelPage transition detected. Calling Forcs sync now."));
                    CloudSync_Perform_ForcedSync();
                }

            }

            if (in_bkgd_wrm == TRUE && route_to_dest == alternate_dest &&
                is_white_list_url == TRUE && ENGAPIStorageIsSetupDone() == TRUE)
            {
                /* while in background waiting room, first UX API request needs to be failed and show WRM OSD to user */
                status = VWS_STATUS_SERVER_UNAVAILABLE;
                VWSC_DIAG_LOG_WARN(("VWSC_Process_Restful_Request return error = 0x%08x", status));
#if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: In BKGDWRM mode, failing the first UX API request");
#endif
                PostEventToVWSNWMThread(VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS, NULL,0);
                VWS_NWM_UpdateDisconnectURL(path);

            }
            else
#endif /*ALIGN_WITH_OVP*/
            if ((TRUE == is_connected) || ( FALSE == is_connected && VWSC_REST_API_DESTINATION_UHE_DCTAP == alternate_dest ))
            {
                /* on non availablity of network and if alternate_dest is dCTAP */
#if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: method: [%s]",method);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path  : [%s]",path);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path_len  : [%u]",path_len);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query : [%s]",query);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query_len  : [%u]",query_len);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld : [%s]",payload);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld_len : [%u]",payload_len);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: route_to_dest: %u",route_to_dest);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: in_wrm   : %u",in_wrm);
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: in_bkgd_wrm   : %u",in_bkgd_wrm);
#endif /* ENABLE_CMAF_LOGS */

                status = VWSC_Pass_Through_REST_Request(conn,
                                    method, path, query, payload,
                                    payload_len, route_to_dest, NULL, 0);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_WARN(("VWSC_Pass_Through_REST_Request return error = 0x%08x", status));
                }
            }
            else
            {
                status = VWS_STATUS_SERVER_UNAVAILABLE;
                VWSC_DIAG_LOG_WARN(("VWSC_Process_Restful_Request system NOT in connected mode return error = 0x%08x", status));
#if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: system NOT in connected mode, failing the cloud request");
#endif
            }
        }
        /* If connection state check is not required then directly get the data from server */
        else
        {
#if defined(ENABLE_CMAF_LOGS)
            is_connected = VWSC_IsBoxInConnectedState(FALSE);

            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: method: [%s]",method);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path  : [%s]",path);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path_len  : [%u]",path_len);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query : [%s]",query);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query_len  : [%u]",query_len);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld : [%s]",payload);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld_len : [%u]",payload_len);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: dest  : %u",destination);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: is_connected  : %u",is_connected);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: in_wrm   : %u",in_wrm);
            syslog(LOG_INFO, "VWSC_Process_Restful_Request():: in_bkgd_wrm   : %u",in_bkgd_wrm);
#endif /* ENABLE_CMAF_LOGS */

            if ((in_wrm == FALSE) || (destination == VWSC_REST_API_DESTINATION_UHE_DCTAP) ||
                (is_ctap_about == TRUE))
            {
                status = VWSC_Pass_Through_REST_Request(conn,
                                        method, path, query, payload,
                                        payload_len, destination, NULL, 0);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSC_DIAG_LOG_WARN(("VWSC_Pass_Through_REST_Request return error = 0x%08x", status));
                }
            }
            else
            {
                status = VWS_STATUS_SERVER_UNAVAILABLE;
                VWSC_DIAG_LOG_WARN(("VWSC_Process_Restful_Request system in waiting room mode, failing the cloud request, error = 0x%08x", status));
#if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "VWSC_Process_Restful_Request():: system in waiting room mode, failing the cloud request");
#endif
            }
        }
    }
    else
    {
        VWSC_DIAG_LOG_INFO(("VWSC_Process_Restful_Request: vws_ip=%s", ip_addr_buf));

#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: ip    : [%s]",ip_addr_buf);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: port  : [%u]",VWSC_GET_HTTPSERVER_PORTNUM());
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: method: [%s]",method);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path  : [%s]",path);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: path_len  : [%u]",path_len);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query : [%s]",query);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: query_len  : [%u]",query_len);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld : [%s]",payload);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: payld_len : [%u]",payload_len);
        syslog(LOG_INFO, "VWSC_Process_Restful_Request():: uri   : [%s]",uri);
#endif /* ENABLE_CMAF_LOGS */

        conn->req_destination_type = VWS_REQ_DESTINATION_TYPE_PLATFORM;
        status = VWSS_API_processRestfulRequestAsync(ip_addr_buf, VWSC_GET_HTTPSERVER_PORTNUM(),
                                                     method, path, path_len, query, query_len, payload, payload_len, uri, uri_len,
                                                     VWSC_Handle_Platform_Response, conn, accept_type, content_type);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSC_DIAG_LOG_WARN(("VWSS_API_processRestfulRequestAsync return error = 0x%08x", status));
        }
    }

    return status;
}


/** @brief Process HTTP Request
 *
 *  @param[in] connection - HTTP connection
 *
 */
void VWSC_Process_HTTP_Request(HTTPSERVER_API_Connection_t connection)
{
    SYSTEM_STATUS status;
    char method[VWSC_MAX_METHOD_LEN]={0}, error_resp[1024]={0}, dstip[80]={0}, uri[VWS_MAX_URI_LEN]={0};
    char *query=NULL, *path=NULL, *payload=NULL, *header_val=NULL;
    size_t query_len=0, path_len=0, payload_len=0, header_len=0;
    uint32_t http_status;
    uint32_t header_index = 0;
    uint32_t uri_len=VWS_MAX_URI_LEN;
    VWS_HTTP_Content_Type_e    accept_type = VWS_HTTP_Content_Type_NONE;
    VWS_HTTP_Content_Type_e    content_type = VWS_HTTP_Content_Type_NONE;
    VWSC_Connection_t *conn = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Process_HTTP_Request"));

    VWSC_DIAG_LOG_INFO(("VWSC_Process_HTTP_Request %p\n", connection));

    status = VWSC_Add_Connection(&conn, connection);
    if (status != VWS_STATUS_OK)
    {
        VWSC_DIAG_LOG_WARN(("Fail to add connection %p", connection));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "VWSC_Process_HTTP_Request..Fail to add connection %p",connection);
#endif /* ENABLE_CMAF_LOGS */

        HTTPSERVER_API_SendBody(connection, NULL, 0, VWS_HTTP_Status_InternalServerError);

        return;
    }

    memset(method, 0, sizeof(method));
    memset(error_resp, 0, sizeof(error_resp));
    memset(uri, 0, sizeof(uri));

    status = HTTPSERVER_API_GetMethod(connection, method, sizeof(method));

    if (HTTPSERVER_API_STATUS_OK != status)
    {
        /* temporary, TODO */
        VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request, get method error status = %u\n", status));
        snprintf(error_resp,sizeof(error_resp), "Error processing REST API");
        http_status = VWS_HTTP_Status_InternalServerError;

        goto error;
    }

    status = HTTPSERVER_API_GetQuery(connection, &query, &query_len);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        /* temporary, TODO */
        VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request: get query error status = %u", status));
        snprintf(error_resp,sizeof(error_resp),"Error processing REST API");
        http_status = VWS_HTTP_Status_InternalServerError;

        goto error;
    }

    status = HTTPSERVER_API_GetRawPath(connection, &path, &path_len);
    if (HTTPSERVER_API_STATUS_OK != status)
    {
        /* temporary, TODO */
        VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request: get path error status = %u", status));
        snprintf(error_resp, sizeof(error_resp), "Error processing REST API");
        http_status = VWS_HTTP_Status_InternalServerError;

        goto error;
    }

    status = VWSC_HTTPSERVER_GetUri(connection, uri, uri_len, (const char *)query, query_len);
    if (uri[0] != '\0')
    {
        status = VWSC_HTTPSERVER_GetDstIPFromRequestURI((const char *)uri, dstip, sizeof(dstip));
    }

    if ((VWS_STATUS_OK != status) || (uri[0] == '\0'))
    {
        /* temporary, TODO */
        VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request, get dest ip error status = %u\n", status));

        snprintf(error_resp,sizeof(error_resp), "Error processing REST API");
        http_status = VWS_HTTP_Status_InternalServerError;

        goto error;
    }

    updateRequestReceived(connection, conn, uri, method);

    status = HTTPSERVER_API_GetPostPayload(connection, &payload, &payload_len);

    conn->request_header_count = 0;

    if (strcmp(method, "OPTIONS") != 0)
    {

        /* Get the custom headers */

        for (header_index = 0; header_index < VWSC_MAX_HTTP_HEADERS; header_index++)
        {
            if (HTTPSERVER_STATUS_OK != (status = HTTPSERVER_API_GetHeaderById(connection,
                                 header_index,
                                 &conn->header_name[header_index],
                                 &conn->header_name_len[header_index],
                                 &conn->header_value[header_index],
                                 &conn->header_value_len[header_index])))
            {
                VWSC_DIAG_LOG_INFO(("HTTPSERVER_API_GetHeaderById current count %d, returned 0x%x",header_index, status));
                break;
            }

            VWSC_DIAG_LOG_INFO(("Header[%d]: Name : [%s], Value : [%s]", header_index, conn->header_name[header_index],
                                                                         conn->header_value[header_index]));

            conn->request_header_count++;
        }
    }


    // Checking for CORS "Preflight" request.
    // Preflight replies with allowable OPTIONS and echos Access-Control-Headers:
    // Access-Control-Allow-Methods: (allow all)
    // Access-Control-Allow-Headers: (echoed)
    // Access-Control-Max-Age: Not supported by VWS (optional)
    // "Access-Control-Request-Method" is final gating header required for Preflight.
    // "OPTIONS" and "Origin" headers must also be present for Preflight.
    status = HTTPSERVER_API_GetHeaderValue(connection, "Access-Control-Request-Method", &header_val, &header_len);
    if(status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_GetHeaderValue(connection, "Origin", &header_val, &header_len);
        if((status == HTTPSERVER_API_STATUS_OK) && (strcmp(method, "OPTIONS") == 0)) // should be "OPTIONS" lighthttpd not configured.
        {
            char addheader[1024];
            int offset = 0;

            // TODO: Check "Origin" against allowed Domains inside VWSC_Send_Restful_Response_Multipart
            // since both "Simple" and "Preflight" can use the same domain check there and error out
            // need be.

            // Prep response.
            // Allowed methods taken from mod_callback, function mod_callback_check_callback
            my_snprintf(addheader, sizeof(addheader), offset, "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, HEAD, OPTIONS\r\n");

            // Prep/check for echo...
            status = HTTPSERVER_API_GetHeaderValue(connection, "Access-Control-Request-Headers", &header_val, &header_len);
            if (HTTPSERVER_API_STATUS_OK == status)
            {
                //ok, go-ahead and echo
                my_snprintf(addheader, sizeof(addheader), offset, "Access-Control-Allow-Headers: %s\r\n", header_val);

            }
            else
            {
                VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request: invalid 'Preflight' request, missing req headers: status = %u", status));
                snprintf(error_resp, sizeof(error_resp), "Error processing REST API");
                http_status = VWS_HTTP_Status_InternalServerError;

                goto error;
            }

            VWSC_DIAG_LOG_INFO(("<RESP> VWSC_Process_HTTP_Request: success, sending response, vwsc_conn:%p http_conn:%p", conn, conn->http_conn));
            VWSC_Send_Restful_Response_Multipart(conn, VWS_HTTP_Status_OK, 0, "text/plain; charset=utf-8", true, addheader, NULL, 0);
        }
        else
        {
            VWSC_DIAG_LOG_WARN(("VWSC_Process_HTTP_Request: invalid 'Preflight' request: status = %u", status));
            snprintf(error_resp, sizeof(error_resp), "Error processing REST API");
            http_status = VWS_HTTP_Status_InternalServerError;

            goto error;

        }

    }
    else
    {
        uint32_t i;
        struct sockaddr_in self_addr;
        socklen_t addrlen = sizeof(self_addr);
        char ip_addr_buf[40] = "\0";

        HTTPSERVER_API_Get_Socket(connection, &conn->sock_fd);
        fcntl(conn->sock_fd, F_SETFL, O_RDWR); /* remove O_NONBLOCK flag */

        if (getsockname(conn->sock_fd, (struct sockaddr *)&self_addr, &addrlen)<0)
        {
            VWSC_DIAG_LOG_WARN(("Fail to get ip address from socket"));
        }
        else
        {
            inet_ntop(AF_INET, &self_addr.sin_addr, ip_addr_buf, sizeof(ip_addr_buf));
        }

        status = HTTPSERVER_API_GetHeaderValue(connection, "Accept", &header_val, &header_len);
        if(status == HTTPSERVER_API_STATUS_OK)
        {
            VWSC_DIAG_LOG_INFO(("Header: Name : [Accept], Value : [%s]", header_val));
            if (strstr(header_val, "/xml") != NULL)
            {
                accept_type = VWS_HTTP_Content_Type_XML;
            }
            else
            if (strstr(header_val, "/json") != NULL)
            {
                accept_type = VWS_HTTP_Content_Type_JSON;
            }
            else
            if (strstr(header_val, "/plain") != NULL){
                accept_type = VWS_HTTP_Content_Type_PLAIN;
            }
            else
            {
                VWSC_DIAG_LOG_WARN(("Http Accept option is not supported"));
            }
        }
        VWSC_DIAG_LOG_INFO(("accept_type : %d ", accept_type));

        status = HTTPSERVER_API_GetHeaderValue(connection, "Content-Type", &header_val, &header_len);
        if(status == HTTPSERVER_API_STATUS_OK)
        {
            VWSC_DIAG_LOG_INFO(("Header: Name : [Content-Type], Value : [%s]", header_val));
            if (strstr(header_val, "/xml") != NULL)
            {
                content_type = VWS_HTTP_Content_Type_XML;
            }
            else
            if (strstr(header_val, "/json") != NULL)
            {
                content_type = VWS_HTTP_Content_Type_JSON;
            }
            else
            if (strstr(header_val, "/plain") != NULL){
                content_type = VWS_HTTP_Content_Type_PLAIN;
            }
            else
            {
                VWSC_DIAG_LOG_WARN(("Http Content-Type option is not supported"));
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue returns status: %d(0x%x)",status,status));
        }

        VWSC_DIAG_LOG_INFO(("content_type : %d ", content_type ));

        for (i = 0; i < VWSC_GET_NUM_REST_API(); i++)
        {
            VWSC_REST_API_t *rest_api = &VWSC_GET_REST_API_Array()[i];

            VWSC_DIAG_LOG_INFO(("VWSC_Process_HTTP_Request: path=%s q=%s compare to cmd=%s, query=%s, dest=%u",
                    path, (query?query:""), rest_api->command, rest_api->query, rest_api->destination));


            if (!regexec(&rest_api->regex_cmd, path, 0, NULL, 0))
            {
                // Match when there is no query filter or if there is a given query that matches query filter
                if (!rest_api->query[0] || (query && !regexec(&rest_api->regex_query, query, 0, NULL, 0)))
                {
                    VWSC_DIAG_LOG_INFO(("match"));

#if defined(ENABLE_CMAF_LOGS)
                    syslog(LOG_INFO, "VWSC_Process_HTTP_Request .. connection %p, conn=%p, match : path=%s q=%s compare to cmd=%s, query=%s, dest=%u",connection, conn, path, (query?query:""), rest_api->command, rest_api->query, rest_api->destination);
#endif /* ENABLE_CMAF_LOGS */

                    status = VWSC_Process_Restful_Request(conn, dstip, method,
                                                          path, path_len,
                                                          query, query_len,
                                                          payload, payload_len,
                                                          rest_api->destination,
                                                          rest_api->alternate_dest,
                                                          rest_api->is_connectivity_check_req,
                                                          ip_addr_buf,
                                                          uri,
                                                          strlen(uri),
                                                          accept_type,
                                                          content_type);
                    break;
                }

            }
        }
        VWSC_DIAG_LOG_INFO(("Comparing uri: dstip=%s gwIp=%s, ip_addr_buf=%s",
                                dstip, VWSC_GET_HTTPSERVER_IPADDR(), ip_addr_buf));

#ifdef TEST_STUBS
         VWSC_DIAG_LOG_INFO(("TEST ipaddrs match: dstip=%s gwIp=%s, ip_addr_buf=%s",
                                dstip, VWSC_GET_HTTPSERVER_IPADDR(), ip_addr_buf));
         if ((i == VWSC_GET_NUM_REST_API() ) && ((!strcmp(dstip, VWSC_GET_HTTPSERVER_IPADDR())) ||
                                                (!strcmp(VWSC_GET_HTTPSERVER_IPADDR(), "localhost"))))
#else
        VWSC_DIAG_LOG_INFO(("RUN ipaddrs DO NOT match: dstip=%s gwIp=%s, ip_addr_buf=%s",
                                dstip, VWSC_GET_HTTPSERVER_IPADDR(), ip_addr_buf));
        if ((i == VWSC_GET_NUM_REST_API() ) && (strcmp(dstip, VWSC_GET_HTTPSERVER_IPADDR())))
#endif
         {
            status = VWSC_Process_Restful_Request(conn, dstip, method,
                                                  path, path_len,
                                                  query, query_len,
                                                  payload, payload_len,
                                                  VWSC_REST_API_DESTINATION_PLATFORM,
                                                  VWSC_REST_API_DESTINATION_PLATFORM,
                                                  FALSE,
                                                  VWSC_GET_HTTPSERVER_IPADDR(),
                                                  uri,
                                                  strlen(uri),
                                                  accept_type,
                                                  content_type);
        }
        else if (i == VWSC_GET_NUM_REST_API() )
        {
            VWSC_DIAG_LOG_ERROR(("VWSC_Process_HTTP_Request: REST API method %s path \"%s\" query \"%s\" not implemented", method, path, query));

            snprintf(error_resp, sizeof(error_resp), "REST API method=%s, path=\"%s\" not implemented.", method, path);

            http_status = VWS_HTTP_Status_NotImplemented;

            goto error;
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /* temporary, TODO */
            snprintf(error_resp, sizeof(error_resp), "Error processing REST API method=%s, path=\"%s\", query=\"%s\".", method, path, query);

            http_status = status == VWS_STATUS_NOT_IMPLEMENTED   ? VWS_HTTP_Status_NotImplemented
                        : status == VWS_STATUS_INVALID_PARAMETER ? VWS_HTTP_Status_BadRequest
                        : status == VWS_STATUS_BAD_HTTP_METHOD   ? VWS_HTTP_Status_MethodNotAllowed
                        : status == VWS_STATUS_SERVER_UNAVAILABLE? VWS_HTTP_Status_ServiceUnavailable
                        : status == VWS_STATUS_FORBIDDEN? VWS_HTTP_Status_Forbidden
                        : VWS_HTTP_Status_InternalServerError;

            goto error;
        }
    }

    return;

error:

    VWSC_DIAG_LOG_ERROR(("VWSC_Process_HTTP_Request: error"));

    VWSC_DIAG_LOG_MIL(("<RESP> Failed to process,status:0x%X http_status:%d error_resp:%s", status, http_status, error_resp));
    VWSC_Send_Restful_Response_Multipart(conn, http_status, strlen(error_resp), "text/plain; charset=utf-8", true,
                                         NULL, error_resp, strlen(error_resp));

    VWSC_Clear_Connection(conn);


    return;
}


/** @brief Process HTTP Response Sent
 *
 *  @param[in] connection - HTTP connection
 *
 */
void VWSC_Process_HTTP_Response_Sent(HTTPSERVER_API_Connection_t connection)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Process_HTTP_Response_Sent"));

    VWSC_DIAG_LOG_INFO(("VWSC_Process_HTTP_Response_Sent %p \n", connection));
}

static SYSTEM_STATUS VWSC_HTTPSERVER_GetUri(HTTPSERVER_API_Connection_t conn, char* uri, uint32_t uri_len, const char* query, uint32_t query_len)
{
    SYSTEM_STATUS return_status = VWS_STATUS_ERROR;
    char *uriPtr;
    char httpUri[VWS_MAX_URI_LEN];
    size_t uri_len_64bit = uri_len;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_GetUri"));
    VWSC_DIAG_LOG_INFO(("Entering Get URI - query: %s, query length: %d", query, query_len));

    return_status =  HTTPSERVER_API_GetUri(conn, httpUri, &uri_len_64bit);
    uri_len = (uint32_t)uri_len_64bit;
    if ((SYSTEM_STATUS_IS_OK(return_status)) && (httpUri[0] != '\0'))
    {
        uriPtr = uri;
        strncpy(uriPtr, httpUri, strlen(httpUri));
        if ((strlen(httpUri) + query_len < VWS_MAX_URI_LEN ) && (query_len > 0))
        {
            uriPtr += strlen(httpUri);
            strncpy(uriPtr, "?", 1);
            uriPtr++;
            strncpy(uriPtr, query, query_len);
            VWSC_DIAG_LOG_INFO(("Got URI: %s, uri length: %d", uri, strlen(uri)));
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("URI too long or no query: uri length: %d, query length: %d, MAX: %d", strlen(uri), query_len, VWS_MAX_URI_LEN));
        }
    }

	VWSC_DIAG_LOG_FN_EXIT((return_status));
    return return_status;
}

static SYSTEM_STATUS VWSC_HTTPSERVER_GetDstIPFromRequestURI(const char* uri, char* dstip, uint32_t dstIpBufSize)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    char* iter = strchr(uri, ':');
    uint32_t dstIpLength = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_GetDstIPFromRequestURI"));
    memset(dstip, 0, dstIpBufSize);


    if (iter != NULL)
    {
        iter+=strlen("://");  /* set position after : */
        VWSC_DIAG_LOG_INFO(("entering Get dstIp uri %s dstIpBufSize %d, iter %s", dstip, dstIpBufSize, iter));
        char* close_bracket = NULL;
        if (*iter == '[') /*ipv6*/
        {
            close_bracket = strchr(iter, ']');
        }
        else /*ipv4*/
        {
            close_bracket = strchr(iter, ':'); /*there's port in uri*/
            if (!close_bracket)
            {
                close_bracket = strchr(iter, '/'); /*no port in uri*/
            }
        }

        if (close_bracket != NULL)
        {
            dstIpLength = close_bracket-iter;
            if (dstIpLength < dstIpBufSize)
            {
                strncpy(dstip, iter, dstIpLength);
                VWSC_DIAG_LOG_INFO(("Got destination IP %s length %d", dstip, dstIpLength));
                status = VWS_STATUS_OK;
            }
            else
            {
               VWSC_DIAG_LOG_ERROR(("ip too long, ip length :%d, ip max length : %d", dstIpLength, dstIpBufSize));
            }
         }
         else
         {
             VWSC_DIAG_LOG_ERROR(("Couldn't find closing bracket, iter: %s", iter));
         }
    }

    else
    {
        VWSC_DIAG_LOG_ERROR(("Couldn't retrieve : from uri %s", uri));
    }


    return status;
}
static BOOLEAN VWSC_IsBoxInConnectedState(BOOLEAN is_cloud_ref_api)
{
    BOOLEAN is_connected = FALSE;
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_IsBoxInConnectedState"));

#ifdef ALIGN_WITH_OVP
    is_connected = VWS_NWM_IsConnected(is_cloud_ref_api);
#else
    status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status);
    if((OK == status) &&
        ((NU_IP_EV_IPADDR_OK == ip_status) ||
         (NU_IP_EV_IPADDR_ACQUIRED == ip_status) ||
         (NU_IP_EV_IPADDR_RENEWED == ip_status) ||
         (NU_IP_EV_IPADDR_NEW_IP == ip_status) ||
         (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)))
    {
        is_connected = TRUE;
    }
#endif

    VWSC_DIAG_LOG_INFO(("VWSC_IsBoxInConnectedState is_connected [%d], is_cloud_ref_api [%d], is_connected [%d]",\
                        is_connected,is_cloud_ref_api,is_connected));
    return is_connected;
}

/*The Method checks for the ctap init request and checks for the setup done */
#ifdef ALIGN_WITH_OVP
static void VWSC_GetDestinationUtil(int32_t *destination, const char *path, const char *query)
#else
static void VWSC_GetDestinationUtil(int32_t *destination, const char *path)
#endif /*ALIGN_WITH_OVP*/
{

    regex_t  re;
    int regerr;
#ifdef ALIGN_WITH_OVP
    char *sub_string = NULL;
    errno_t safec_status = EOK;
#endif /*ALIGN_WITH_OVP*/

    regerr = regcomp(&re,"/ctap/init", REG_EXTENDED|REG_NOSUB);
    if (regerr)
    {
      char regerr_buf[1000] = "";
      regerror(regerr, (const regex_t *)"/ctap/init", (char*)regerr_buf, sizeof(regerr_buf));
      VWSC_DIAG_LOG_ERROR(("ERROR process regular expression %s, error code %u, error msg: %s",
                                          "/ctap/init", regerr, regerr_buf));
    }
    else
    {
        if(! ( regexec(&re, path, (size_t) 0, NULL, 0)))
        {
            /*it's ctap init request Check for the Setup Done*/
            if(ENGAPIStorageIsSetupDone() && VWSC_IsBoxInConnectedState(FALSE))
            {
                *destination = VWSC_REST_API_DESTINATION_UHE_CTAP;
            }
#ifdef ALIGN_WITH_OVP
            else if(VWS_NWM_CONN_STATUS_CONNECTION_POSSIBLE == VWS_NWM_GetConnectionState())
            {
                if (EOK == (safec_status = strstr_s((char *)query,  VWSC_MAX_URL_BUFFER_SIZE,
                             "appMode=connectionPossible", 26, (char **)&sub_string)))
                {
                    VWSC_DIAG_LOG_INFO(("background ctap/init request. query should go to cloud"));
                    *destination = VWSC_REST_API_DESTINATION_UHE_CTAP;
                }
            }
#endif /*ALIGN_WITH_OVP*/
            else
            {
                *destination = VWSC_REST_API_DESTINATION_UHE_DCTAP;
            }

        }
        else
        {
            if(VWSC_IsBoxInConnectedState(FALSE))
            {
                *destination = VWSC_REST_API_DESTINATION_UHE_CTAP;
            }
            else
            {
                *destination = VWSC_REST_API_DESTINATION_UHE_DCTAP;
            }

        }
    }
    regfree(&re);

    return;

}

SYSTEM_STATUS VWSC_HTTPSERVER_GetClientIPFromConnection(void *userData, char* dstip, size_t ipaddr_size)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    HTTPSERVER_API_Connection_t http_conn;
    VWSC_Connection_t *conn;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_GetClientIPFromConnection"));

    if((userData != NULL) && (dstip != NULL))
    {
        conn = (VWSC_Connection_t*)userData;

        /*get the http connection*/
        if(VWS_STATUS_OK == VWSC_GetHTTPConnection(conn, &http_conn))
        {
            /* Read the Client's IP Address. */
            if(HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_GetDestIpAddr(
                                    http_conn,
                                    dstip,
                                    ipaddr_size))
            {
                VWSC_DIAG_LOG_ERROR(("Couldn't retrieve Client IP address from request"));
            }
            else
            {
                VWSC_DIAG_LOG_INFO(("Client IP address is[%s] from httpconnection[%d]", dstip, http_conn));

                status = VWS_STATUS_OK;
            }
        }
    }
    return status;
}

/** @brief closes http connection and aborts lib curl requests
 *  when qml/client aborts http request. qtih sends dbus notification
 *  to vws adaptor to close the connection.
 *  @param[in] request_id : unique identifier from client to identify
 *                          which request need to be closed
 *  @param[in] nwm_disconnect : Trigger NWM into disconnected mode if its true
 */
 void VWSC_HTTPSERVER_ResetConnection(const uint32_t request_id, const bool nwm_disconnect)
{
    VWSC_Msg_Data_t msg_data = {};
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_ResetConnection"));

    if (request_id > 0)
    {
        msg_data.close_connection_data.request_id = request_id;
        msg_data.close_connection_data.nwm_disconnect = nwm_disconnect;
        status = SYSTEMITC_API_PostEvent(&VWSC_GET_MSG_QUEUE(),
                    VWSC_HTTPSERVER_CLOSE_CONNECTION, /* Event Type*/
                    &msg_data, /* Payload */
                    sizeof(msg_data) ); /* Payload Size */
        VWSC_DIAG_LOG_INFO(("SYSTEMITC_API_PostEvent status:%p", status));
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("invalid input!"));
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
}

void VWSC_HTTPSERVER_CloseConnection(VWSC_CloseConnection_Data close_connection_data)
{
    USHORT idx = 0;
    USHORT header_idx = 0;
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    USHORT max_connections = VWSC_MaxConnectionSize();
    int str_cmp_result = 0;
    VWSC_Connection_t *conn = NULL;
#ifdef ALIGN_WITH_OVP
    VWSC_Conn_params_t *conn_param = NULL;
    char *failed_url = NULL;
#endif

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTPSERVER_CloseConnection"));
    VWSC_DIAG_LOG_INFO(("input close_connection_data->request_id:%lu nwm_disconnect:%d \n", close_connection_data.request_id, close_connection_data.nwm_disconnect));

    for (idx = 0; idx < max_connections; idx++)
    {
        conn = VWSC_GetHTTPConnectionAtIndex(idx);
        /* Currently handled only proxy request.
           TODO:: Aborting platform requests if required.
        */
        if (conn && conn->http_conn && (conn->req_destination_type == VWS_REQ_DESTINATION_TYPE_UHE))
        {
            for (header_idx = 0; header_idx < conn->request_header_count; header_idx++)
            {
                /* checking dbus request Id with http controlProxy header */
                if ((EOK == strncmp_s(VWSC_HTTPSERVER_HEADER_CONTROL_PROXY, VWSC_HTTPSERVER_HEADER_CONTROL_PROXY_LEN,
                    conn->header_name[header_idx], VWSC_HTTPSERVER_HEADER_CONTROL_PROXY_LEN, &str_cmp_result))
                    && (!str_cmp_result) && close_connection_data.request_id == atoi(conn->header_value[header_idx]))
                {
#ifdef ALIGN_WITH_OVP
                    if (close_connection_data.nwm_disconnect == true)
                    {
                        conn_param = VWSC_SG_Find_ConnParam(conn);
                        if (conn_param)
                        {
                            failed_url = conn_param->vwsc_req_params.path;
                        }
                        VWS_NWM_HandleHTTPResponseStatus(VWS_HTTP_Status_RequestTimeout,OVP_CCPM_ERROR_NONE,NULL, failed_url, EXT_BE_AUTH_ERROR_NONE);
                    }
#endif

                    status = VWSC_UHE_CancelRequest(conn);
                    VWSC_DIAG_LOG_MIL(("<RESP> req_id:%d status:%d httpc:%p vwscc:%p",
                        close_connection_data.request_id, status, conn->http_conn, conn));
                }
            }
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
}

void VWSC_API_RegisterEventStatus(bool vws_event_status)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_API_RegisterEventStatus"));

    f_notify_vws_event_status = vws_event_status;
}

/* TMS call this func to register with NWM to get the Notification  */
SYSTEM_STATUS VWSC_API_RegisterTMSEventStatusHandler(VWSCEventStatusHandler handler)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_API_RegisterTMSEventStatusHandler"));

    f_vws_event_status_handler = handler;

    return (SYSTEM_STATUS_OK);
}

static void updateRequestReceived(HTTPSERVER_API_Connection_t connection, VWSC_Connection_t *conn, char *uri, char *method)
{
    static uint32_t s_unique_req = 0;
    UBYTE conn_index = 0;

    /* Handle if VWS event status registered (f_notify_vws_event_status) or milestone logs enabled */
    if (f_notify_vws_event_status
#if defined (ENABLE_CMAF_LOGS) || (IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
        || TRUE
#endif /* ENABLE_CMAF_LOGS || IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF || IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG */
        )
    {
        for (; conn_index < MAX_CONN_TIME_INFO; conn_index ++)
        {
            if (NULL == f_conn_time_info[conn_index].http_conn)
            {
                f_conn_time_info[conn_index].req_id = s_unique_req;
                f_conn_time_info[conn_index].http_conn = connection;
                f_conn_time_info[conn_index].vwsc_conn = conn;
                f_conn_time_info[conn_index].time_in = OSTimeGetInMilliSecs();
                if (f_vws_event_status_handler)
                {
                    f_vws_event_status_handler(s_unique_req, uri, "sent", 0);
                }
                VWSC_DIAG_LOG_INFO(("<REQ>:IN: id:%d time_in msecs:%u http_conn:%p vwsc_conn:%p %s %s",
                        s_unique_req, f_conn_time_info[conn_index].time_in, connection, conn, method, uri));
                s_unique_req ++;
                break;
            }
        }
    }
}

static void updateResponseSent(HTTPSERVER_API_Connection_t connection, uint32_t http_code)
{
    UBYTE conn_index = 0;
#if defined (IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
    char uri[MAX_URI_LEN]={0};
    size_t uri_len = MAX_URI_LEN;
#endif

    /* Handle if VWS event status registered (f_notify_vws_event_status) or milestone logs enabled */
    if (f_notify_vws_event_status
#if defined (ENABLE_CMAF_LOGS) || (IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
        || TRUE
#endif /* ENABLE_CMAF_LOGS || IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF || IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG */
    )
    {
        for (; conn_index < MAX_CONN_TIME_INFO; conn_index ++)
        {
            if (connection == f_conn_time_info[conn_index].http_conn)
            {
                f_conn_time_info[conn_index].time_out = OSTimeGetInMilliSecs();
                if (f_vws_event_status_handler)
                {
                    f_vws_event_status_handler(f_conn_time_info[conn_index].req_id, NULL,
                                    (http_code == HTTP_STATUS_CODE_200) ? "success" : "fail", http_code);
                }
                if (HTTP_STATUS_CODE_200 == http_code)
                {
                    VWSC_DIAG_LOG_INFO(("<REQ>:OUT: id:%d time taken in msec:%d http_conn:%p vwsc_conn:%p http_code:%d", f_conn_time_info[conn_index].req_id,
                                        f_conn_time_info[conn_index].time_out - f_conn_time_info[conn_index].time_in,
                                        connection, f_conn_time_info[conn_index].vwsc_conn, http_code));
                }
                else
                {
#if defined (IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
                    HTTPSERVER_API_GetUri(connection, uri, &uri_len);
                    VWSC_DIAG_LOG_MIL(("<REQ>:OUT: id:%d tmsec:%d httpc:%p vwscc:%p http_code:%d [%s]", f_conn_time_info[conn_index].req_id,
                                       f_conn_time_info[conn_index].time_out - f_conn_time_info[conn_index].time_in,
                                       connection, f_conn_time_info[conn_index].vwsc_conn, http_code,
                                       ( uri[0] != '\0') ? uri : "uri unavailable"));

#else
                    VWSC_DIAG_LOG_ERROR(("<REQ>:OUT: id:%d time taken in msec:%d http_conn:%p vwsc_conn:%p http_code:%d", f_conn_time_info[conn_index].req_id,
                                       f_conn_time_info[conn_index].time_out - f_conn_time_info[conn_index].time_in,
                                       connection, f_conn_time_info[conn_index].vwsc_conn, http_code));
#endif
                }
                f_conn_time_info[conn_index].http_conn = NULL;
                break;
            }
        }
    }
}

