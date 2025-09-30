/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of VWSC RESTful(HTTP) API to UHE
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | Y. CHEN  | 21/02/2013  | CQ ??????:  Implementation of VWSC to UHE API            |
 +----------+-------------+---------------------------------------------------------+

 PUBLIC FUNCTIONS :
 =================


 INTERNAL FUNCTIONS :
 ==================

*/

/*########################## INCLUDE ######################*/

#include <string.h>
#include <time.h>
#include "vwsc_common.h"
#include "vwsc_util.h"
#include "vwsc_uhe_api.h"
#include "vwsc_api_rest.h"
#include "vwsc_connection.h"
#include "vws_platform.h"
#include "systemstring.h"
#include "vwsc_householdData.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <string.h>
#include <http_libcurl.h>

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef SESSION_GUARD_ENABLED
#include "vwsc_sessionguard.h"
#include <openssl/ssl.h>
#include "vws_mem.h"
#include "vws_ref_error.h"
#include "vwsc_oauth.h"
#endif

#ifdef CSDS_SUPPORT_ENABLED
#include "csdsc.h"
#endif /* CSDS_SUPPORT_ENABLED */

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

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
#define VWSC_DIAG_LOG_INFO(msg)     do { printf ("[VWSC]: :: %s:%s():%d INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_WARN(msg)     do { printf ("[VWSC]: :: %s:%s():%d WRN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_ERROR(msg)    do { printf ("[VWSC]: :: %s:%s():%d ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#endif /* IVP_VWS_OAUTH_DEBUG_WITH_PRINTF */


/*########################## TYPES ########################*/

/* Security Schemes for authentication */
typedef enum
{
    SECURITY_SCHEME_UNDEF,
    SECURITY_SCHEME_DRM,
    SECURITY_SCHEME_SRP,
    SECURITY_SCHEME_LAST
} security_scheme_t;


typedef struct
{
    char                *securitySchemeString;
    security_scheme_t       securityScheme;
} securitySchemeStruct;

typedef struct
{
  size_t position;
  size_t length;
  char *payload;
} put_payloadStruct;

#define INCR_FAILED_REQUEST_COUNTER(is_cloud_req) \
    if (is_cloud_req != true)                     \
    {                                             \
        f_dctap_request_failure_cnt++;            \
    }
#define RESET_FAILED_REQUEST_COUNTER(is_cloud_req) \
    if (is_cloud_req != true)                      \
    {                                              \
        f_dctap_request_failure_cnt = 0;           \
    }

#define HTTP_UNAUTHORISED401_STATUS_CODE 401

#define     NUM_OF_SECURITY_SCHEME              (((size_t)SECURITY_SCHEME_LAST - (size_t)1))

#ifdef ALIGN_WITH_OVP
#define LOCAL_HOST_URL_PREFIX "http://localhost:"
#define LOCAL_HOST_URL_PREFIX_LENGTH 20
#endif /* ALIGN_WITH_OVP */

VWSC_STATIC securitySchemeStruct g_securitySchemeTable[NUM_OF_SECURITY_SCHEME] =
{
    {
        "DRM_SCHEME",
        (security_scheme_t)SECURITY_SCHEME_DRM
    },
    {
        "HTTP_DIGEST_SRP_SCHEME",
        (security_scheme_t)SECURITY_SCHEME_SRP
    }
};


static char *f_header_100_continue[1] =
{
    "Expect: 100-continue"
};

#define COOKIE_DEFAULT_NAME "Cookie"
#define COOKIE_NAME_LENGTH 6

#define CTAP_OAUTH_URL_PREFIX           (const char *)"/oauth2"
#define CTAP_OAUTH_URL_PREFIX_LENGTH    7

#define VWSC_TIMEZONE_INFO_LENGTH         (64u)

VWSC_STATIC char g_redirect_url[VWSC_MAX_URL_BUFFER_SIZE];

#ifdef SESSION_GUARD_ENABLED

extern SYSTEMITC_API_QUEUE g_vwsc_sg_queue_handle;

extern SYSTEMUTIL_THR_Mutex_t g_vwsc_sg_mutex;

VWSC_SG_Connection_t g_vwsc_sg_connection;

VWSC_STATIC uint32_t f_isSslInitialized = 0U;

#define FLOW_CXT_BUF_SIZE 80

#define OVP_CCPM_PLUGIN_ERROR_STRING "Failed to find files of required plugin version:"

#define OVP_CTAP_INIT_STRING "ctap/init"

#define OVP_CONNECTED_EVENT_STRING "clientState=%7B%22appMode%22:%22connected%22%7D"

#define MAX_RESPONSE_STRING_SIZE 100

#define OVP_CTAP_CLIENT_EVENT_STR "/device_type/stb/action/clientEvent/report"
#define OVP_CTAP_CLIENT_EVENT_STR_LENGTH 42

#define OVP_CTAP_VWS_FLAGS_STR "vwsFlags=noModeSwitch"
#define OVP_CTAP_VWS_FLAGS_STR_LENGTH 21

#define OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE "vwsFlags=addOauthTokenInUri&"
#define OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE_LENGTH 28

#define OVP_CTAP_CRASH_EVENT_STR "clientCode=CrashEvent"
#define OVP_CTAP_CRASH_EVENT_STR_LENGTH 21

#define MILLISECONDS_IN_SECOND (1000U)
#define MILLISECONDS_STR_LEN 4



/* Is_WhitelistURL will be used to find out the URL which can be handled by NWM */
VWSC_STATIC bool Is_whitelistURL(char * URL);
VWSC_STATIC void Get_FlowContextHeader(const char * flow_cxt);
VWSC_STATIC void UpdateConnParamCtapInitError(VWSC_Conn_params_t *conn_param,char *buffer,size_t buffer_size);
VWSC_STATIC bool Is_CTAPBootStrapRequest(VWSC_Conn_params_t *conn_param);
VWSC_STATIC bool Is_ResponseForLatestRequest(VWSC_Conn_params_t *conn_param);
VWSC_STATIC void StringTruncate(char *source_str, const char *str_to_be_truncated, size_t len_of_str_to_be_truncated);

#endif

/*########################## MACROS #######################*/

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

VWSC_STATIC security_scheme_t g_SecurityScheme = SECURITY_SCHEME_UNDEF;

VWSC_STATIC char f_time_zone[VWSC_TIMEZONE_INFO_LENGTH + 1] = { 0 };

VWSC_STATIC USHORT f_dctap_request_failure_cnt = 0;

/*#################### INTERNAL FUNCTIONS ##################*/

VWSC_STATIC bool Is_whitelistURL(char * URL){

    VWSC_DIAG_LOG_FN_ENTRY(("Is_whitelistURL"));
    bool flag = false;
#ifdef SESSION_GUARD_ENABLED
    char *sub_string = NULL;/*required for strstr_s*/
    errno_t safec_status = EOK;
    errno_t vws_flag_status = EOK;
    uint32_t i = 0;

    if(URL == NULL)
       return false;

    for (i=0U; i<VWSC_GET_NUMBER_OF_WHITELIST_URL() && i<MAX_WHITELIST_URL; i++)
      {
           if (EINVAL == (safec_status = strstr_s((char *) URL,
                                                   VWSC_MAX_URL_BUFFER_SIZE,
                                                   VWSC_GET_WHITELIST_URLS(i).whitelist_url,
                                                   strnlen_s(VWSC_GET_WHITELIST_URLS(i).whitelist_url, VWS_MAX_URI_LEN),
                                                   (char **)&sub_string)))
            {
                VWSC_DIAG_LOG_WARN(("strstr_s failed [%d]", safec_status));
            }
            else if(EOK == safec_status)
            {
                VWSC_DIAG_LOG_INFO(("URL %s is in the Whitelist URLs",VWSC_GET_WHITELIST_URLS(i).whitelist_url));
                /* In the list of the whitelisted URL's, clientEvent reported to CTAP shall not be considered as
                  whitelist and treated as background request */
                safec_status = strstr_s((char *) URL,
                                   VWSC_MAX_URL_BUFFER_SIZE,
                                   OVP_CTAP_CLIENT_EVENT_STR,
                                   OVP_CTAP_CLIENT_EVENT_STR_LENGTH,
                                   (char **)&sub_string);

                vws_flag_status = strstr_s((char *) URL,
                                   VWSC_MAX_URL_BUFFER_SIZE,
                                   OVP_CTAP_VWS_FLAGS_STR,
                                   OVP_CTAP_VWS_FLAGS_STR_LENGTH,
                                   (char **)&sub_string);

                if ((EOK == safec_status) || (EOK == vws_flag_status))
                {
                    VWSC_DIAG_LOG_INFO(("clientEvent request reported to CTAP is not considered as whitelisted URL"));
#if defined(ENABLE_CMAF_LOGS)
                    syslog(LOG_INFO, "skip noModeSwitch url[%s]",URL);
#endif /* ENABLE_CMAF_LOGS */
                }
                else
                {
                    flag = true;
                }
                break;
            }
      }
#endif
    return flag;
}


static size_t VWSCPutPayloadReadCallback(char *buffer, size_t size, size_t nitems, void *instream);

/*
*Use this callback only for Character buffer.
*
*This function can write N bytes of data to 'buffer' at-a-time from the 'instream'. If size of
* 'instream' > N, this function will be called multiple times until
* all the data is copied to 'buffer'.
*
* N = size*nitems
*/
static size_t VWSCPutPayloadReadCallback(char *buffer, size_t size, size_t nitems, void *instream)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSCPutPayloadReadCallback"));

    put_payloadStruct *stream = (put_payloadStruct *)instream;
    size_t len = 0;

    VWSC_DIAG_LOG_INFO(("buffer %p, instream %p, size %d, nitems %d\n",buffer,instream,size,nitems));

    if(stream && (stream->length > 0) && (stream->position < stream->length))
    {
        len = (stream->length - stream->position) > (size*nitems) ? (size*nitems) : (stream->length - stream->position);

        VWSC_DIAG_LOG_INFO(("before copy pos %d, len %d\n",stream->position,len));

        memcpy_s((void *)buffer, (size*nitems),(const void *)(stream->payload+stream->position), len);
        stream->position = len + stream->position;

        /*
        *Could not find a way to retrieve data pointer set for option HTTP_API_OPT_READDATA.
        *The read function 'VWSCPutPayloadReadCallback' is not called after the data
        *buffer is read completely, so this is the ideal place to free the put payload data pointer.
        */
        if(stream->position == stream->length)
        {
            VWSC_DIAG_LOG_INFO(("freeing put payload pointer.\n"));
            VWS_free(stream);
        }
    }

    return len;
}

/** @brief Match the security scheme to security type */
VWSC_STATIC security_scheme_t VWSC_HTTP_API_Get_Security_Scheme(const char *server_string)
{
    security_scheme_t    sec_scheme    = SECURITY_SCHEME_UNDEF;
    uint32_t             ui_counter     = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_Get_Security_Scheme"));

    for(ui_counter = 0U; ui_counter < (uint32_t)NUM_OF_SECURITY_SCHEME; ++ui_counter)
    {
        if(strstr(server_string, g_securitySchemeTable[ui_counter].securitySchemeString))
        {
            sec_scheme = g_securitySchemeTable[ui_counter].securityScheme;
            VWSC_DIAG_LOG_INFO(("Security Scheme is %s", g_securitySchemeTable[ui_counter].securitySchemeString));
            break;
        }
    }

    return sec_scheme;
}

/**
 * @brief HTTP API header callback
 *
 * @param[in] buffer - buffer contain HTTP header received from server
 * @param[in] size   - item size
 * @param[in] nitems - number of items
 * @param[in] outstream - user data, connection to HTTP client
 */
VWSC_STATIC size_t VWSC_HTTP_API_HeaderCallback(char *buffer, size_t size, size_t nitems, void *outstream)
{
    SYSTEM_STATUS status;
    VWSC_Connection_t *conn = (VWSC_Connection_t*)outstream;
    size_t header_len = 0;
    char *header_val = NULL;
    long httpCode=0;
    bool is_retry_allowed=false;

#ifdef SESSION_GUARD_ENABLED
    VWSC_Conn_params_t *conn_param = VWSC_SG_Find_ConnParam(conn);
    int str_status=0;
#endif

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_HeaderCallback"));
    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_HeaderCallback, conn=%p, size=%u, nitems=%u", conn->httpHandle, size, nitems));

    VWSC_DIAG_LOG_INFO(("header line - %s", buffer));
    HTTP_API_GetInfo((HTTP_API_Handle_t *)conn->httpHandle, HTTP_API_INFO_RESPONSE_CODE, &httpCode);

#ifdef SESSION_GUARD_ENABLED
    is_retry_allowed =VWSC_UHE_IsRetryAllowed(httpCode,conn_param,HTTP_API_ASYNC_EVENT_UNDEF, NULL);
    VWSC_DIAG_LOG_INFO(("is_retry_allowed - %d", is_retry_allowed));
#endif


    /*If retry Allowed then client shouldn't update about the response */
    if(!is_retry_allowed)
    {
#ifdef SESSION_GUARD_ENABLED
        VWSC_DIAG_LOG_INFO((" VWSC_HTTP_API_HeaderCallback  conn_param %p \n",conn_param));
        VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
        if(conn_param)
        {
            /* To encounter safec lib error for the size issue*/
            if(nitems > MAX_UNAUTHORISED_HEADER_SIZE+1)
            {
                if(((httpCode == HTTP_UNAUTHORISED401_STATUS_CODE)&&(!conn_param->resent_authRequest) &&
                    strncmp_s(buffer, nitems,UNAUTHORISED_HEADER,MAX_UNAUTHORISED_HEADER_SIZE,&str_status) == EOK))
                {
                    conn_param->need_to_authorise= true;
#if defined(ENABLE_CMAF_LOGS)
                    syslog(LOG_INFO, "VWSC_HTTP_API_HeaderCallback, conn=%p, HTTP_UNAUTHORISED401_STATUS_CODE need_to_authorise= true",conn);
#endif /* ENABLE_CMAF_LOGS */
                }
            }
            /*Parse Headers */
            VWSC_SG_ParseHeader(buffer,conn_param,nitems);

        }
        else
        {
             VWSC_DIAG_LOG_ERROR(("Not Able to Find the connection param "));
        }

        VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

#endif
       /* Only one try need to check */
       /* If http code is 302 which means it is an redirect url , hence stopping retrying */
        if ((conn && conn->http_conn ) && (httpCode != HTTP_UNAUTHORISED401_STATUS_CODE)
#ifdef SESSION_GUARD_ENABLED
           /* In case of redirect URL both 302 and 303 to be supported */
           && (!(httpCode == HTTP_STATUS_CODE_302 || httpCode == HTTP_STATUS_CODE_303))
#endif
           )
        {
            if (conn->sock_fd <= 0)
            {
                status = HTTPSERVER_API_Get_Socket(conn->http_conn, &conn->sock_fd);
                fcntl(conn->sock_fd, F_SETFL, O_RDWR); /* remove O_NONBLOCK flag */
            }

            VWSC_DIAG_LOG_INFO(("sockfd = %d", conn->sock_fd));

            if (strncasecmp(buffer, "Transfer-Encoding: chunked", strlen("Transfer-Encoding: chunked")) == 0)
            {
                conn->chunked = true;
            }

        // Checking for "Simple" or "Preflight" condition whereby Access-Control-Allow-Origin header is needed.
        // Look for end-header which is a blank line and slip in the Access-Control header before it.
            if((size*nitems) < 3)/*in case of empty*/
            {
                if ((buffer[0] == '\r') && (buffer[1] == '\n'))
                {
                    // Checking for "Origin" header.
                    status = HTTPSERVER_API_GetHeaderValue(conn->http_conn, "Origin", &header_val, &header_len);
                    if(status == HTTPSERVER_API_STATUS_OK)
                    {
                        //TODO: Compare header value against valid domains. Consider making domains.cfg file(?)...
                        // ok. Need to insert Access-Control header and include blank line.
                        char addheader[256];
                        int size_addheader = 0;

                        my_snprintf(addheader, sizeof(addheader), size_addheader, "Access-Control-Allow-Origin: *\r\n");
                        VWSC_DIAG_LOG_INFO(("Adding 'Access-Control-Allow-Origin: *', Origin provided: %s", header_val));

                        send(conn->sock_fd, addheader, size_addheader, 0);
                    }
                    else
                    {
                        if(status != HTTPSERVER_API_STATUS_ITEM_NOT_FOUND)
                        {
                           VWSC_DIAG_LOG_WARN(("HTTPSERVER_API_GetHeaderValue fault: 'Access-Control-Allow-Origin', status 0x%08x", status));
                        }
                    }

                }
            }


            send(conn->sock_fd, buffer, size*nitems, 0);
            conn->header_count += size*nitems;
        }
        else
        {
            VWSC_DIAG_LOG_WARN(("connection %p not valid", conn));
        }
   }
    return size * nitems;
}


/*!
 * @brief
 *  Callback called by the component as soon as there is data received that needs to be saved.
 * The callback function will be passed as much data as possible in all invokes, but the client
 * cannot possibly make any assumptions. It may be one byte, it may be thousands.
 * The maximum amount of data that can be passed to the write callback is defined by the define HTTP_API_MAX_WRITE_SIZE.
 * @param[in]  buffer     Contains data received that needs to be saved
 * @param[in]  size       Size of an item
 * @param[in]  nitems     Number of items
 * @param[in]  outstream  This argument is set with the #HTTP_API_OPT_WRITEDATA option.
 * @return     number     The number of bytes actually taken care of.
 * If that amount differs from the amount passed to your function, it'll signal
 * an error to the library and it will abort the transfer and return HTTP_API_WRITE_ERROR.
 * @see
 *  #HTTP_API_OPT_WRITEFUNCTION, #HTTP_API_OPT_WRITEDATA, HTTP_API_Setopt()
 */
VWSC_STATIC size_t VWSC_HTTP_API_WriteCallback(char *buffer, size_t size, size_t nitems, void *outstream)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_WriteCallback"));
    VWSC_Connection_t *conn = (VWSC_Connection_t*)outstream;
    bool is_retry_allowed=false;

#ifdef SESSION_GUARD_ENABLED
    long httpCode=0;
    VWSC_Conn_params_t *conn_param = VWSC_SG_Find_ConnParam(conn);

    uint32_t buffer_size=size*nitems;

    HTTP_API_GetInfo((HTTP_API_Handle_t *)conn->httpHandle, HTTP_API_INFO_RESPONSE_CODE, &httpCode);

    /*if it is http code 500 and ctap/int reuqest need to check for the CCPM errors */
    if(httpCode == HTTP_STATUS_CODE_500 )
    {
        if( true == Is_CTAPBootStrapRequest(conn_param) )
        {
            UpdateConnParamCtapInitError(conn_param,buffer,buffer_size);
            VWSC_DIAG_LOG_INFO(("Path %s    ctap_init_request is true", conn_param->vwsc_req_params.path));
        }
    }
    is_retry_allowed =VWSC_UHE_IsRetryAllowed(httpCode,conn_param,HTTP_API_ASYNC_EVENT_UNDEF, NULL);
    VWSC_DIAG_LOG_INFO(("is_retry_allowed - %d", is_retry_allowed));

    VWSC_DIAG_LOG_INFO((" VWSC_HTTP_API_WriteCallback conn_handle %p,conn_param %p \n",conn,conn_param));

/* If Session Gaurd enabled and need to authorise, no need to send the response to clients*/
    if(conn_param)
    {
            /* In case of redirect URL both 302 and 303 to be supported */
        if((conn_param->need_to_authorise && (httpCode==HTTP_UNAUTHORISED401_STATUS_CODE))
            || (httpCode == HTTP_STATUS_CODE_302) || (httpCode == HTTP_STATUS_CODE_303))
        {
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "VWSC_HTTP_API_WriteCallback, conn=%p, HTTP_UNAUTHORISED401_STATUS_CODE Session Gaurd enabled and need to authorise, no need to send the response to clients",conn);
#endif /* ENABLE_CMAF_LOGS */
           return  size * nitems;
        }
    }

#endif
    /*If retry Allowed then client shouldn't update about the response */
    if(!is_retry_allowed)
    {
        if (conn && conn->http_conn)
        {
            if (conn->resp_count == 0)
            {
                if (!conn->chunked)
                {
                    double content_length;
                    HTTP_API_GetInfo(conn->httpHandle, HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD, &content_length);
                    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_WriteCallback, content_length=%.0f", content_length));
                    conn->content_length = (int)content_length;
                }
            }

            if (conn->sock_fd <= 0)
            {
                HTTPSERVER_API_Get_Socket(conn->http_conn, &conn->sock_fd);
                fcntl(conn->sock_fd, F_SETFL, O_RDWR); /* remove O_NONBLOCK flag */
            }

#ifdef SESSION_GUARD_ENABLED
            if (conn->header_count == 0)
            {
                /* If HTTP headers response was not written during VWSC_HTTP_API_HeaderCallback for some reason like ccpm plugin not found, then write default http headers
                  so that client wont resend the same http request again. */
                VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_WriteCallback update Header Response httpCode:%d header_count:%d resp_count:%d", httpCode, conn->header_count, conn->resp_count));
                VWSC_Send_Restful_Response_Multipart(outstream, (uint32_t)httpCode, 0, NULL, false, NULL, NULL, 0);
            }
#endif /* SESSION_GUARD_ENABLED */

            if (conn->chunked)
            {
                char chunk_header[20];
                snprintf(chunk_header, sizeof(chunk_header), "%x\r\n", size*nitems);
                send(conn->sock_fd, chunk_header, strlen(chunk_header), 0);
            }

            send(conn->sock_fd, buffer, size*nitems, 0);

            if (conn->chunked)
            {
                send(conn->sock_fd, "\r\n", 2, 0);
            }

            conn->resp_count += size*nitems;
        }
        else
        {
            VWSC_DIAG_LOG_WARN(("connection %p not found", conn));
        }
    }
    return size * nitems;
}


/*!
 * @brief
 *  HTTP notification callback for asynchronous events
 *
 *
 * @param[in] sessionHandle handle of the request which is concerned by the event.
 * @param[in] event         Asynchronous event which is notified.
 *            HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED      - The downloading process finished successfully (http status can be something like 404
 *            HTTP_API_ASYNC_EVENT_ERROR                   - The downloading process encountered an error
 *            HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED       - The downloading process was canceled by the API client and no internal errors occured
 *            HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT         - The downloading queue was reset by the API client.
 * @param[in] status        Return status.
 * @param[in] userData      User data given by the user given during the call to HTTP_API_ASYNC_Perform().
 *
 * @see  HTTP_API_ASYNC_Perform()
 *
 * @warning
 *  This callback blocks all HTTP tranfers in the queue so it must return inmediatly.
 */
VWSC_STATIC void VWSC_HTTP_API_ASYNC_Callback(HTTP_API_Handle_t *sessionHandle,
                                              HTTP_API_ASYNC_Event_t event,
                                              SYSTEM_STATUS status,
                                              void *userData)
{
    VWSC_Connection_t *conn = (VWSC_Connection_t*)userData;
    bool is_retry_allowed=false;
    bool requested_waiting_room_check = false;

#ifdef SESSION_GUARD_ENABLED
    SYSTEM_STATUS       ret_system_status = SYSTEMITC_NOT_OK;
    VWSC_Conn_params_t *conn_param = VWSC_SG_Find_ConnParam(conn);
    bool is_auth_flag =false;
    VWSC_SG_Payload_Retry_t sg_retry_payload = {0};
    bool is_cloud_request = true;
    uint16_t ovp_ccpm_errors = conn_param->ovp_ccpm_errors;
    char *plugin_verion = conn_param->plugin_version;
    char *p_redirecturl=NULL;
    char *internal =NULL;
    VWSC_SG_Payload_Unauthorized_t  unauthorized_payload = {0};
    bool reset_conn_param = false;
    uint16_t ext_be_auth_errors = conn_param->ext_be_auth_errors;
#endif
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_ASYNC_Callback"));
    long httpCode = 0U;

#ifdef ALIGN_WITH_OVP
    char *url = NULL;
    char *sub_string = NULL;/*required for strstr_s*/
    errno_t safec_status = EOK;
#endif /*ALIGN_WITH_OVP*/

    HTTP_API_GetInfo((HTTP_API_Handle_t *)conn->httpHandle, HTTP_API_INFO_RESPONSE_CODE, &httpCode);

    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback, conn=%p, event=%u, status=0x%08x, userData=%p,httpCode=%d",
                        conn->httpHandle, event, status, userData,httpCode));

    if(NULL != conn->http_header_handle)
    {
        HTTP_API_SlistFreeAll(conn->http_header_handle);
        conn->http_header_handle = NULL;
    }

#ifdef ALIGN_WITH_OVP
    HTTP_API_GetInfo((HTTP_API_Handle_t *)conn->httpHandle, HTTP_API_INFO_EFFECTIVE_URL, &url);
    if(url != NULL)
    {
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "VWSC_HTTP_API_ASYNC_Callback, conn=%p, event=%u, status=0x%08x, userData=%p,httpCode=%d, URL=%s",conn, event, status, userData, httpCode, url);
#endif /* ENABLE_CMAF_LOGS */

        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback, URL=%s",url));
        if (EINVAL == (safec_status = strstr_s((char *)url,
                                               VWSC_MAX_URL_BUFFER_SIZE,
                                               LOCAL_HOST_URL_PREFIX,
                                               strnlen_s(LOCAL_HOST_URL_PREFIX, LOCAL_HOST_URL_PREFIX_LENGTH),
                                               (char **)&sub_string)))
        {
            VWSC_DIAG_LOG_INFO(("strstr_s failed [%d]", safec_status));
        }
        else if(EOK == safec_status)
        {
            is_cloud_request = false;
        }
        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback, is_cloud_request=%d",is_cloud_request));
    }
#endif /*ALIGN_WITH_OVP*/

#ifdef SESSION_GUARD_ENABLED

    if(is_cloud_request)
    {
#ifdef ALIGN_WITH_OVP
        is_retry_allowed =VWSC_UHE_IsRetryAllowed(httpCode, conn_param, event, url);
#else
        is_retry_allowed =VWSC_UHE_IsRetryAllowed(httpCode, conn_param, event, NULL);
#endif
    }
    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback, is_retry_allowed=%d",is_retry_allowed));
    VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)

    if(is_retry_allowed)
    {
        /*Need to post Event to SG_Task to retry */
        /* Need to post to VWS_SG thread for authentication */
        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback  Posting to VWS_SG queue for Retry conn  %p \n",conn));
        memset(&sg_retry_payload,0,sizeof(VWSC_SG_Payload_Retry_t));
        sg_retry_payload.conn_param = conn_param;
        HTTP_API_SessionDestroy(conn->httpHandle);
        conn->httpHandle = NULL;
        ret_system_status = SYSTEMITC_API_PostEvent(
                     &g_vwsc_sg_queue_handle,VWSG_SG_EVENT_RETRY_REQUEST,(void*) &sg_retry_payload,sizeof(VWSC_SG_Payload_Retry_t));

        if (SYSTEMITC_OK != ret_system_status)
        {
            VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d",
                                ret_system_status));
        }

    }
#ifdef ALIGN_WITH_OVP
    else if ( (conn_param->waiting_room_status == VWS_WAITING_ROOM_CHECK_NEEDED ) ||
        (conn_param->waiting_room_status == VWS_WAITING_ROOM_BKGD_CHECK_NEEDED ) )
    {
        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback  Posting to NWM task for waiting room status conn  %p conn_param %p \n",conn, conn_param));
        NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD nwm_payload;
        nwm_payload.user_data = (void*)userData;
        nwm_payload.http_code = (uint32_t) httpCode;
        nwm_payload.url_path = conn_param->vwsc_req_params.path;

        if (conn_param->waiting_room_status == VWS_WAITING_ROOM_BKGD_CHECK_NEEDED)
        {
            nwm_payload.bkgd_wrm_check = TRUE;
        }
        else
        {
            nwm_payload.bkgd_wrm_check = FALSE;
        }

        HTTP_API_SessionDestroy(conn->httpHandle);
        conn->httpHandle = NULL;
        ret_system_status = PostEventToVWSNWMThread(VWS_NWM_EVENT_SEND_WAITING_ROOM_HTTP_REQUEST, (void*)&nwm_payload, sizeof(NWM_SEND_WAITING_ROOM_HTTP_REQUEST_PAYLOAD));
        if (SYSTEMITC_OK != ret_system_status)
        {
            VWSC_DIAG_LOG_ERROR(("VWSD post to NWM task failed return status %d",
                                ret_system_status));
        }
        /*set true to avoid sending the response now itself, need to wait till waitingRomm/status response */
        requested_waiting_room_check = true;

    }
#endif
    /* In case of redirect URL both 302 and 303 to be supported */
    else if (httpCode == HTTP_STATUS_CODE_302 || httpCode == HTTP_STATUS_CODE_303)
    {
        HTTP_API_GetInfo((HTTP_API_Handle_t *)conn->httpHandle, HTTP_API_INFO_CURLINFO_REDIRECT_URL, &p_redirecturl);
        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback Redirection URL=%s\n", p_redirecturl));

        if(p_redirecturl == NULL)
        {
            VWSC_DIAG_LOG_ERROR(("VWSC_HTTP_API_ASYNC_Callback Redirection NULL URL=%s\n", p_redirecturl));
        }
        else
        {
            memset_s(g_redirect_url,(sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE), 0, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE));
            strcpy_s (conn_param->vwsc_req_params.method, VWSC_MAX_METHOD_LEN, "GET");

            /* Strip redirect url to set the path in the request
             * Sample:- https://sg-sg-sg-vpcnarmada.vsscloud.in:9443/wsb/rebuildSession?redirect_uri=https%3A%2F%2Fsg-sg-sg-vpcnarmada.vsscloud.in%3A9443%2Fctap%2Finit
             * In future might need different function to extarct the Redirect URL in generic way,if system use different format of Redirect URL.
             * As if now only above mention sample in comment is availabe . Which is thrown from CTAP */
            internal = p_redirecturl;
            /* move ptr till https */
            internal = strchr(internal,':')+1;
            /* move again till servername */
            internal = strchr(internal,':')+1;
            /*move till '/' which gives actaul path  */
            internal = strchr(internal,'/');

            VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback Redirection After stripping, Path being set is =%s\n", internal));

            strncpy_s(g_redirect_url,(sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE), internal, strnlen(internal,VWSC_MAX_URL_BUFFER_SIZE));
            conn_param->vwsc_req_params.path = g_redirect_url;

            /* Remove old Query parameters */
            conn_param->vwsc_req_params.query = NULL;
            sg_retry_payload.conn_param = conn_param;
            HTTP_API_SessionDestroy(conn->httpHandle);
            conn->httpHandle = NULL;

            ret_system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,VWSG_SG_EVENT_REDIRECT_REQUEST,(void*) &sg_retry_payload,sizeof(VWSC_SG_Payload_Retry_t));

            if (SYSTEMITC_OK != ret_system_status)
            {
                VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d",ret_system_status));
            }
        }
    }
    else if(httpCode == HTTP_UNAUTHORISED401_STATUS_CODE && !(conn_param->resent_authRequest))
    {
        /*Case here it's not resent request */
        g_vwsc_sg_connection.un_auth_conn = conn;
        is_auth_flag = true;
        VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback  is_auth_flag %d\n",is_auth_flag));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "VWSC_HTTP_API_ASYNC_Callback, conn=%p, HTTP_UNAUTHORISED401_STATUS_CODE Case here it's not resent request",conn);
#endif /* ENABLE_CMAF_LOGS */

    }
    else
    {
        /* Moved calling of VWSC_SG_Release_ConnParam to the end of this function,
           because need to retain the conn->vwsc_req_params.path info in
           VWS_NWM_HandleHTTPResponseStatus() call to pass in NWM. */
        reset_conn_param = true;
    }
    if(conn->httpHandle != NULL)
    {
        HTTP_API_SessionDestroy(conn->httpHandle);
        conn->httpHandle =NULL;
    }

    VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)


    /*For Resent Auth request still we are getting unautorised, no need to authorise again.Need to deliver same mesage to the clients */
    if(is_auth_flag && conn_param)
    {
        if( conn_param->need_to_authorise && !(conn_param->resent_authRequest))
        {
             /* Need to post to VWS_SG thread for authentication */
             VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_ASYNC_Callback  Posting to VWS_SG queue conn  %p \n",conn));
             unauthorized_payload.conn = conn;
             unauthorized_payload.is_oauth_request = (EOK == strstr_s(url, VWSC_MAX_URL_BUFFER_SIZE,
                    CTAP_OAUTH_URL_PREFIX, CTAP_OAUTH_URL_PREFIX_LENGTH, &sub_string)) ? true : false;
             ret_system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
                    VWSC_SG_EVENT_UNAUTHORISE,&unauthorized_payload,sizeof(unauthorized_payload));

             if (SYSTEMITC_OK != ret_system_status)
             {
                 VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d",
                                     ret_system_status));
             }
        }

    }
    /* In case of redirect URL both 302 and 303 to be supported */
    else if (!(httpCode == HTTP_STATUS_CODE_302 || httpCode == HTTP_STATUS_CODE_303))
#endif
        {
            /* send the response only when no retry pending & no waiting room check pending */
            if(!is_retry_allowed && !requested_waiting_room_check)
            {
#ifdef ALIGN_WITH_OVP
                /*If it's a cloud request and having httpcode Then check if there is http error.
                In case of error only on whitelisted APIs its should go through  NWM module
                This is to avoid string comparision on every successful cloud request */
                if((is_cloud_request) && (httpCode) && Is_whitelistURL(url) && Is_ResponseForLatestRequest(conn_param))
                {
                    VWSC_DIAG_LOG_INFO(("VWS_NWM_HandleHTTPResponseStatus  httpCode %d ,ovp_ccpm_errors  %d ,ext_be_auth_errors  %d \n",httpCode,conn_param->ovp_ccpm_errors, conn_param->ext_be_auth_errors));

                    VWS_NWM_HandleHTTPResponseStatus(httpCode,ovp_ccpm_errors,plugin_verion, conn_param->vwsc_req_params.path, ext_be_auth_errors );
                    if(plugin_verion)
                    {
                        VWS_free(plugin_verion);
                        plugin_verion=NULL;
                    }
                }
#endif /* ALIGN_WITH_OVP */

                switch (event)
                {
                    case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                        // close client connection
#ifdef SESSION_GUARD_ENABLED
                        if(httpCode == HTTP_STATUS_CODE_200)
                        {
#ifdef ALIGN_WITH_OVP
                            RESET_FAILED_REQUEST_COUNTER(is_cloud_request);
#endif
                            VWSC_DIAG_LOG_INFO(("<RESP> VWSC_HTTP_API_ASYNC_Callback event:%d, success, ", event,
                                    "vwsc_conn:%p http_conn:%p", conn, conn->http_conn));
                            VWSC_Send_Restful_Response_Multipart(userData, (uint32_t)httpCode, 0, NULL, true, NULL, NULL, 0);
                        }
                        else
#endif
                        {
#ifdef ALIGN_WITH_OVP
                            INCR_FAILED_REQUEST_COUNTER(is_cloud_request);
#endif

                            VWSC_DIAG_LOG_MIL(("<RESP> event:%d app_httpCode:501 "
                                "httpCode:%d vwscc:%p httpc:%p", event, httpCode, conn, conn->http_conn));
                            VWSC_Send_Restful_Response_Multipart(userData, 501, 0, NULL, true, NULL, NULL, 0);
                        }
                        break;
                    case HTTP_API_ASYNC_EVENT_ERROR:
                    case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
                    case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
                    default:
#ifdef ALIGN_WITH_OVP
                        /* This is error case, so should go to disconnected state */
                        if(is_cloud_request  && Is_whitelistURL(url) && Is_ResponseForLatestRequest(conn_param)
                            && (event != HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED))
                        {
                            /* VWS_NWM_IsHttpServerError() check is inside VWS_NWM_HandleHTTPResponseStatus() */
                             VWS_NWM_HandleHTTPResponseStatus(VWS_HTTP_Status_RequestTimeout,OVP_CCPM_ERROR_NONE,NULL, conn_param->vwsc_req_params.path,EXT_BE_AUTH_ERROR_NONE);
                        }
                        /* Incrementing counter when the DCTAP request times out/failed to connect */
                        INCR_FAILED_REQUEST_COUNTER(is_cloud_request);
#endif
                        if (conn->header_count > 0)
                        {
                            VWSC_DIAG_LOG_MIL(("<RESP> event:%d app_httpCode:501 httpCode:%d "
                                    "vwscc:%p httpc:%p status:0x%X is_cloud_request:%d", event, httpCode,
                                    conn, conn->http_conn, status, is_cloud_request));
                            // close client connection
                            VWSC_Send_Restful_Response_Multipart(userData, 501, 0, NULL, true, NULL, NULL, 0);

                            VWSC_DIAG_LOG_ERROR(("HTTP connection to UHE aborted, event=%u, status = 0x%08x", event, status));
#if defined(ENABLE_CMAF_LOGS)
                            syslog(LOG_INFO, "VWSC_HTTP_API_ASYNC_Callback, conn=%p, HTTP connection to UHE aborted, event=%u, status = 0x%08x is_cloud_request %d", conn, event, status, is_cloud_request);
#endif /* ENABLE_CMAF_LOGS */
                        }
                        else
                        {
                            char http_error[100];
                            snprintf(http_error, sizeof(http_error), "Fail to connect to UHE, event=%u, status=0x%08x", event, status);

                            VWSC_DIAG_LOG_MIL(("<RESP> event:%d app_httpCode:408 httpCode:%d "
                                    "vwscc:%p httpc:%p status:0x%X is_cloud_request:%d", event, httpCode,
                                    conn, conn->http_conn, status, is_cloud_request));
                            VWSC_Send_Restful_Response_Multipart(userData, VWS_HTTP_Status_RequestTimeout,
                                                                 strlen(http_error), "text/plain; charset=utf-8", true, NULL, http_error, strlen(http_error));
                            VWSC_DIAG_LOG_ERROR(("VWSC_HTTP_API_ASYNC_Callback: %s", http_error));
#if defined(ENABLE_CMAF_LOGS)
                            syslog(LOG_INFO, "VWSC_HTTP_API_ASYNC_Callback, conn=%p, Timeout. http_error: %s", conn, http_error);
#endif /* ENABLE_CMAF_LOGS */
                        }
                        break;
                }
            }
        }
#ifdef SESSION_GUARD_ENABLED
    if(reset_conn_param)
    {
        VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
        if(conn_param)
        {
            VWSC_SG_Release_ConnParam(conn_param);
        }
        VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)
    }
#endif /*SESSION_GUARD_ENABLED*/

}

VWSC_STATIC void StringTruncate(char *source_str, const char *str_to_be_truncated, size_t len_of_str_to_be_truncated)
{
    char *sub_string = NULL;
    size_t start_pos_of_str_to_be_truncated = 0;
    size_t len_of_src_str = 0;

    VWSC_DIAG_LOG_INFO(("source_str:%s", source_str));
    VWSC_DIAG_LOG_INFO(("len_of_str_to_be_truncated:%d", len_of_str_to_be_truncated));
    VWSC_DIAG_LOG_INFO(("str_to_be_truncated:%s", str_to_be_truncated));

    if(EOK == strstr_s((char *)source_str, VWSC_MAX_URL_BUFFER_SIZE, str_to_be_truncated,
                                        len_of_str_to_be_truncated, (char **)&sub_string))
    {
        VWSC_DIAG_LOG_INFO(("sub_string:%s", sub_string));
        start_pos_of_str_to_be_truncated = sub_string - source_str;
        len_of_src_str = strnlen_s(source_str, VWSC_MAX_URL_BUFFER_SIZE);

        VWSC_DIAG_LOG_INFO(("len_of_src_str:%d len_of_str_to_be_truncated:%d start_pos_of_str_to_be_truncated:%d",
                             len_of_src_str, len_of_str_to_be_truncated, start_pos_of_str_to_be_truncated));
        memmove_s(source_str + start_pos_of_str_to_be_truncated,/* pointer to the memory that will be replaced by src*/
                  /*maximum length of the resulting dest, in bytes*/
                  (len_of_src_str - start_pos_of_str_to_be_truncated),
                  /*pointer to the memory that will be copied to dest*/
                  source_str + start_pos_of_str_to_be_truncated + len_of_str_to_be_truncated,
                  /* number bytes of src that can be copied*/
                  len_of_src_str - (start_pos_of_str_to_be_truncated + len_of_str_to_be_truncated) + 1);
        VWSC_DIAG_LOG_INFO(("returning source_str=%s", source_str));
    }
}


/*#################### PUBLIC FUNCTIONS ##################*/

/** @brief Initialize HTTP libeary */
SYSTEM_STATUS VWSC_HTTP_Init(void)
{
    SYSTEM_STATUS system_status;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_Init"));

    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_Init"));

    /* Initialize the libeary */
    if (!SYSTEM_STATUS_IS_OK(HTTP_API_Init()))
    {
        VWSC_DIAG_LOG_ERROR(("VWSC_HTTP_Init error"));
        return VWS_STATUS_ERROR;
    }

    //Init the asynchrounous API.
    if (!SYSTEM_STATUS_IS_OK(system_status = HTTP_API_ASYNC_Init()))
    {
        VWSC_DIAG_LOG_ERROR(("HTTP_API_ASYNC_Init error 0x%08x", system_status));
        return VWS_STATUS_ERROR;
    }

    // Create the queue hdl that will be used for download.
    VWSC_GET_HTTP_QUEUE_HANDLE() = HTTP_API_ASYNC_CreateQueue(VWSC_GET_HTTP_ASYNC_THREAD_PRIORITY(), NULL);
    if (NULL == VWSC_GET_HTTP_QUEUE_HANDLE())
    {
        VWSC_DIAG_LOG_ERROR(("Fail to create HTTP ASYNC Queue"));
        return VWS_STATUS_ERROR;
    }

#ifdef SESSION_GUARD_ENABLED
    //Init the SSL API.
    if (f_isSslInitialized == 0U)
    {
        if (!SYSTEM_STATUS_IS_OK(system_status = SSL_API_Init()))
        {
            VWSC_DIAG_LOG_ERROR(("SSL_API_Init error 0x%08x", system_status));

            /* NOTE:: If SSL_API_Init() fails then
               VWSC_HTTP_Init needs to return VWS_STATUS_ERROR or
               VWSC_HTTP_Init should not bother about any return
               value of SSL_API_Init() call whether it's success or failure ???

               Need to confirm this from Ramanan.
             */
            return VWS_STATUS_ERROR;
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("SSL_API_Init Succesful.."));
            f_isSslInitialized = 1U;
        }
    }
#endif /* SESSION_GUARD_ENABLED */

    /* g_securityScheme is used to identify the security scheme(in communication) */
    g_SecurityScheme = (uint8_t)VWSC_HTTP_API_Get_Security_Scheme(VWSC_GET_SGW_SECURITY_SCHEME());

    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_Init Done"));

    return VWS_STATUS_OK;
}


/** @brief Terminate HTTP library */
SYSTEM_STATUS VWSC_HTTP_Term(void)
{
    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_Term"));

    VWSC_DIAG_LOG_INFO(("VWSC_HTTP_Term"));

#ifdef SESSION_GUARD_ENABLED
    //Terminate the SSL API.
    if (f_isSslInitialized)
    {
        SSL_API_Term();
        f_isSslInitialized = 0U;
    }
#endif //SESSION_GUARD_ENABLED

    HTTP_API_ASYNC_DestroyQueue(VWSC_GET_HTTP_QUEUE_HANDLE());

    HTTP_API_ASYNC_Term();

    HTTP_API_Term();

    return VWS_STATUS_OK;
}


/** @brief pass through RESTful request to CMDC server */
SYSTEM_STATUS VWSC_Pass_Through_REST_Request(VWSC_Connection_t *conn,
                                             const char* method,
                                             const char* path,
                                             const char* query,
                                             const char *payload,
                                             size_t payload_len,
                                             int32_t destination,
                                             const char* urlbuf,
                                             uint32_t url_len)
{
    SYSTEM_STATUS   status = SYSTEMITC_NOT_OK;
    SYSTEM_STATUS   err_status = VWS_STATUS_OK;
    VWSC_SERVER_t   *server = NULL;
    uint32_t        header_index = 0U;
    uint32_t        offset = 0U;
    uint32_t        request_timeout=0U;
    char            ctap_hostname[85] = {0};
    char            *url ; // As per http standard max url length is 4KB. 4KB allocation is stack is not advisible.
    char            header_entry[VWSC_MAX_HTTP_HEADER_BUFFER_SIZE] = {0};
    int32_t         result = ERROR;
    char            *large_header=NULL;
    char            *buff_large_header=NULL;
    bool            split_required_forcookie=true;
    put_payloadStruct  *put_payload = NULL;
#ifdef SESSION_GUARD_ENABLED
    VWSC_Conn_params_t *conn_param =NULL;
    char flow_cxt_header[FLOW_CXT_BUF_SIZE];
    SYSTEM_STATUS       ret_system_status = SYSTEMITC_NOT_OK;
    VWSC_SG_Payload_Unauthorized_t  unauthorized_payload = {0};
#endif /* SESSION_GUARD_ENABLED */
#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS               csds_status = CSDSC_STATUS_ERROR;
    CSDS_SERVICE_DETAILS        *sgw_details = NULL;
    const char *val = getenv("ENABLE_CSDS");
#endif /* CSDS_SUPPORT_ENABLED */
    char http_error[HTTP_API_ERROR_SIZE] = "*no error*";
    char *sub_string = NULL;/*required for strstr_s*/

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Pass_Through_REST_Request"));

    VWSC_DIAG_LOG_INFO(("VWSC_Pass_Through_REST_Request: conn =%x",conn));
    url = VWS_alloc((sizeof(char)*VWSC_MAX_URL_BUFFER_SIZE));
    if(NULL != url)
    {
    #ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(url,(sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE), 0, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE));
    #else
        memset(url,0, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE));
    #endif
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("NULL == url "));
        return VWS_STATUS_MEM_ALLOC_FAILED;
    }

    if (strcmp(method, "PUT")==0 && payload && payload_len > 0)
    {
        put_payload = VWS_alloc((sizeof(put_payloadStruct)));
        if(!put_payload)
        {
            VWSC_DIAG_LOG_WARN(("VWS_alloc failed for put_payload"));
            VWS_free(url);
            url = NULL;
            return VWS_STATUS_MEM_ALLOC_FAILED;
        }
    }

    switch (destination)
    {
        case VWSC_REST_API_DESTINATION_UHE_CMDC:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CMDC);
            break;
        case VWSC_REST_API_DESTINATION_UHE_PPS:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PPS);
            break;
        case VWSC_REST_API_DESTINATION_UHE_UPM:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_UPM);
            break;
        case VWSC_REST_API_DESTINATION_UHE_HEP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_HEP);
            break;
        case VWSC_REST_API_DESTINATION_UHE_CTAP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CTAP);
            sprintf(ctap_hostname, "localhost:%d", VWSC_GET_HTTPSERVER_PORTNUM());
            break;
        case VWSC_REST_API_DESTINATION_UHE_DCTAP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_DCTAP);
            sprintf(ctap_hostname, "localhost:%d", VWSC_GET_HTTPSERVER_PORTNUM());
            break;
        case VWSC_REST_API_DESTINATION_UHE_SGW:
            /* add custom headers */
            status = VWSC_HOUSEHOLD_DATA_GetCustomHeaders(conn);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                VWSC_DIAG_LOG_WARN(("Failed to get SGW custom headers "));
                err_status = VWS_STATUS_ERROR;
                goto vwsc_pass_through_rest_req_cleanup;
            }
            break;
        case VWSC_REST_API_DESTINATION_UHE_BCCM:
            break;
        case VWSC_REST_API_DESTINATION_GATEWAY:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);
            break;
        case VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_VGEMULTIDRM);
            break;
        case VWSC_REST_API_DESTINATION_PROVISIONING:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PROVISIONING);
            break;
        case VWSC_REST_API_DESTINATION_UHE_PC_CTAP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PC_CTAP);
            break;
        case VWSC_REST_API_DESTINATION_UHE_CSDS:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CSDS);
            break;
        default:
            VWSC_DIAG_LOG_WARN(("unknown destination"));
            err_status = VWS_STATUS_ERROR;
            goto vwsc_pass_through_rest_req_cleanup;
    }

#ifdef SESSION_GUARD_ENABLED
    conn_param = VWSC_SG_Find_ConnParam(conn); /* if found It's is already cached request */
    if(!conn_param)
    {
        conn_param= VWSC_SG_Get_FreeConnParam();
        /*Starting a new request, reset the waiting room status */
        if(conn_param)
        {
            conn_param->waiting_room_status = VWS_WAITING_ROOM_NOT_REQUESTED;
        }

    }
    conn_param->conn = conn;
    VWSC_DIAG_LOG_INFO((" Updating the conn_param  with conn_handle %p \n", conn_param->conn));
    if(conn_param)
    {
        conn_param->ovp_ccpm_errors = OVP_CCPM_ERROR_NONE;

        conn_param->ext_be_auth_errors = EXT_BE_AUTH_ERROR_NONE;

        /* If session gaurd enabled need to cache the request params so that will be used for re request */
        if (((VWSC_REST_API_DESTINATION_UHE_CTAP == destination )||(VWSC_REST_API_DESTINATION_UHE_PC_CTAP == destination))
            && !(conn_param->need_to_authorise))
        {
            /* Cache the request paraams in case if need to re request*/
            VWSC_SG_Cache_Request_Params(conn_param,destination,method,path,payload,payload_len,query,urlbuf,url_len);
            conn_param->resent_authRequest = false; /* It's not resend request*/
        }
    }

#endif
    /* if using DRM strategy, redirect all UHE server requests to SGW server (not including BCCM) */
    if ( (destination != VWSC_REST_API_DESTINATION_UHE_BCCM) &&
            (SECURITY_SCHEME_DRM == g_SecurityScheme))
    {
        destination = VWSC_REST_API_DESTINATION_UHE_SGW;
    }

    if (destination == VWSC_REST_API_DESTINATION_UHE_SGW)
    {
        if (VWSC_GET_SGWSERVER_PORTNUM() == 0)
        {
            err_status = VWS_STATUS_PROVISIONING_DATA_NOT_READY;
            goto vwsc_pass_through_rest_req_cleanup;
        }
        snprintf(url, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE), "http://%s:%d%s%s%s", VWSC_GET_SGWSERVER_IPADDR(),
                                                         VWSC_GET_SGWSERVER_PORTNUM(),
                                                         path,
                                                         query ? "?" : "",
                                                         query ? query : "");

        VWSC_DIAG_LOG_INFO(("HTTP_API_OPT_SECURITY_MODE : SECURITY_SCHEME_DRM & url [%s]", url));
    }
    else if (destination == VWSC_REST_API_DESTINATION_UHE_BCCM)
    {
    #ifdef ENABLE_SAFEC_LIB_SUPPORT
        strncpy_s(url,(sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE), urlbuf, url_len);
    #else
        strncpy(url, urlbuf, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE));
    #endif
    }
#ifdef CSDS_SUPPORT_ENABLED
    else if (destination == VWSC_REST_API_DESTINATION_UHE_CTAP)
    {
        if ((val != NULL) && (0 == strcmp(val, "1")))
        {
            sgw_details = VWS_alloc(sizeof(CSDS_SERVICE_DETAILS));
            if(NULL != sgw_details)
            {
                sgw_details->service_url[CSDS_MAX_URL_LENGTH] = 0;
                sgw_details->url_size = CSDS_MAX_URL_LENGTH;
                csds_status = CSDSC_Get_Url(CSDSC_SERVICE_TYPE_SESSION_GUARD,sgw_details);
            }
        }
        if(CSDSC_STATUS_OK == csds_status)
        {
            offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s", sgw_details->service_url);
            request_timeout = sgw_details->request_timeout;
        }
        else if(server != NULL)
        {
            offset += snprintf(url+offset,(sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s://%s", server->scheme, server->name);

            if (server->portnum)
            {
                offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, ":%u", server->portnum);
            }
        }

        offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s%s", server->prefix, path);

        if (query && offset < (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE))
        {
            offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "?%s", query);
        }
        if(NULL != sgw_details)
        {
            VWS_free(sgw_details);
        }
        VWSC_DIAG_LOG_INFO(("VWSC_Pass_Through_REST_Request: method=%s url=%s \n", method, url));
    }
#endif /* CSDS_SUPPORT_ENABLED */
    else if(server != NULL)
    {
        offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s://%s", server->scheme, server->name);

        if (server->portnum)
        {
           offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, ":%u", server->portnum);
        }

        offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s%s", server->prefix, path);

        if (query && (strnlen_s((const char*)query, VWSC_MAX_URL_BUFFER_SIZE)) && offset < (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE))
        {
           offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "?%s", query);
        }
    } /*end security scheme is not DRM*/

#ifdef SESSION_GUARD_ENABLED
    /* Adding retry number for the failed ux queries, only if no_of_tries > 0.
        retry string prototype is, if(query is present in the url), then "&retry=num",
               else "?retry=num". */
    if ((conn_param->no_of_tries > 0) && (offset < (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)) &&
        (Is_whitelistURL(url)))
    {
        offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%cretry=%u",
                                          strchr(url,'?')? '&':'?', conn_param->no_of_tries);
    }

    if(query && (EOK ==  strstr_s((char *)query, VWSC_MAX_URL_BUFFER_SIZE, OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE,
                                        OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE_LENGTH, (char **)&sub_string)))
    {
        if (VWSC_OAUTH_IsAuthorizationForTokenExchangeSupported())
        {
            if(VWSC_OAUTH_IsAccessTokenValid())
            {
                offset += snprintf(url+offset, (sizeof(char) * VWSC_MAX_URL_BUFFER_SIZE)-offset, "%s%s",
                                    "&subject_token=", VWSC_OAUTH_GetAccessToken());
                VWSC_DIAG_LOG_INFO(("Added subject_token to URL, After apppending URL:%s", url));

                //Remove the vwsFlags from query params
                StringTruncate(url, OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE, OVP_CTAP_VWS_FLAG_FOR_TOKEN_EXCHANGE_LENGTH);
                /* URL ex after truncation: https://sg.narmada.ivpdth.in:9443/oauth2/token?
                 * subject_token_type=urn:ietf:params:oauth:token-type:access_token
                 * &grant_type=urn:ietf:params:oauth:grant-type:token-exchange&scope=urn:synamedia:vcs:mt_saas&subject_token={token}
                 */
                VWSC_DIAG_LOG_INFO(("After truncating query from url:%s", url));
            }
            else if (VWSC_OAUTH_IsAccessTokenRenewalInProgress())
            {
                VWSC_DIAG_LOG_MIL(("<RESP> app_httpCode:503 OAUTH tokenrenewal inprogress "
                                   "vwscc:%p httpc:%p", conn, conn->http_conn));

                /* OAUTH Access token request in progress */
                VWSC_Send_Restful_Response_Multipart(conn, VWS_HTTP_Status_ServiceUnavailable,
                                             strnlen_s((const char *)http_error, HTTP_API_ERROR_SIZE),
                                             "text/plain; charset=utf-8",
                                             true, NULL, http_error, strnlen_s((const char *)http_error, HTTP_API_ERROR_SIZE));

                VWSC_DIAG_LOG_ERROR(("OAuth Access token renewal is in progress. So try after sometime"));
                goto vwsc_pass_through_rest_req_cleanup;
            }
            else
            {
                VWSC_DIAG_LOG_INFO(("OAUTH access token is invalid"));
                err_status = VWS_STATUS_OK;

                /* Need to post to VWS_SG thread for re-authentication */
                 VWSC_DIAG_LOG_INFO(("Posting to VWS_SG queue conn %p for OAUTH token renewal",conn));
                 unauthorized_payload.conn = conn;
                 unauthorized_payload.is_oauth_request = true;
                 ret_system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
                        VWSC_SG_EVENT_UNAUTHORISE,&unauthorized_payload,sizeof(unauthorized_payload));

                 if (SYSTEMITC_OK != ret_system_status)
                 {
                     VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d",
                                         ret_system_status));
                 }

                goto vwsc_pass_through_rest_req_cleanup;
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("Returning error as OAUTH token exchange not supported"));
            err_status = VWS_STATUS_FORBIDDEN;
            goto vwsc_pass_through_rest_req_cleanup;
        }
    }
#endif

    VWSC_DIAG_LOG_INFO(("VWSC_Pass_Through_REST_Request: method=%s url=%s", method, url));
    /* Create HTTP session */
    conn->httpHandle = HTTP_API_SessionCreate();
    VWSC_DIAG_LOG_INFO(("VWSC_Pass_Through_REST_Request: handle =%p",conn->httpHandle));

    if (NULL == conn->httpHandle)
    {
        VWSC_DIAG_LOG_ERROR(("HTTP_API_SessionCreate error"));
        err_status = VWS_STATUS_ERROR;
        goto vwsc_pass_through_rest_req_cleanup;
    }
    /*
     * LibCurl internally stores the Cookies information and appends
     * them when subsequent request is queried. To avoid this behaviour
     * only for CTAP request this option will be disabled in LibCurl
     * using the below setopt call. This is must for getting the
     * CTAP response properly and also this should be taken care during
     * migration of VWS to the latest version.
     */
    if (VWSC_REST_API_DESTINATION_UHE_CTAP == destination || VWSC_REST_API_DESTINATION_UHE_DCTAP == destination
        || VWSC_REST_API_DESTINATION_UHE_PC_CTAP == destination)
    {
        curl_easy_setopt((CURL *)conn->httpHandle, CURLOPT_SHARE, NULL);
    }

#if defined(ALIGN_WITH_OVP)
    if ((VWSC_REST_API_DESTINATION_UHE_CTAP == destination)||(VWSC_REST_API_DESTINATION_UHE_PC_CTAP == destination))
    {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_LOW_SPEED_TIME, VWS_CURL_TRANSFER_INACTIVE_TIMEOUT);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSC_DIAG_LOG_WARN(("- Set option HTTP_API_OPT_LOW_SPEED_TIME FAILURE: error  0x%x", status));
        }

        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_LOW_SPEED_LIMIT, VWS_CURL_TRANSFER_INACTIVE_SPEED);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSC_DIAG_LOG_WARN(("- Set option HTTP_API_OPT_LOW_SPEED_LIMIT FAILURE: error  0x%x", status));
        }
    }
#endif /*ALIGN_WITH_OVP*/
    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSC_DIAG_LOG_WARN(("- Set option HTTP_API_OPT_HTTP_VERSION FAILURE: error  0x%x", status));
    }

    if ( (SECURITY_SCHEME_DRM == g_SecurityScheme) &&
            (destination == VWSC_REST_API_DESTINATION_UHE_SGW))
    {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_DRM_SCHEME);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_SECURITY_MODE : SECURITY_SCHEME_DRM failed 0x%x", status));
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("Security scheme DRM succesfully set"));
        }
    }

    // Set the url you want to request
    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_URL, url);
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-URL %s error 0x%08x", url, status));
    }

    //Set the write callback that will be called each time a buffer of the wanted data has been retrieved.
    //The data in the buffer provided by this callback are valid till the callback returns.
    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_WRITEFUNCTION,
                (conn->httpWriteCb ? conn->httpWriteCb : VWSC_HTTP_API_WriteCallback));
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-WriteCallback error 0x%08x", status));
    }

    // Give some user data you may want to have when the write cb is called.
    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_WRITEDATA, conn);
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-WriteData error 0x%08x", status));
    }

    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_HEADERFUNCTION,
                (conn->httpHeaderCb ? conn->httpHeaderCb : VWSC_HTTP_API_HeaderCallback));
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HeaderCallback error 0x%08x", status));
    }

    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_WRITEHEADER, conn);
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-WriteHeader error 0x%08x", status));
    }

    if (server != NULL)
    {

        /* Fixing timeout Value Server is Giving very Less value*/
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_CONNECTTIMEOUT,server->connect_timeout);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-ConnectTimeout %u error 0x%08x", request_timeout, status));
        }

        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_TIMEOUT, server->transfer_timeout);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Timeout %u error 0x%08x", server->transfer_timeout, status));
        }

        if (server->userinfo[0])
        {
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_USERPWD, server->userinfo);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_USERPWD to %s error 0x%08x", server->userinfo, status));
            }
        }

        if (!strcmp(server->scheme, "https"))
        {
            VWSC_DIAG_LOG_INFO(("It's https Scheme \n"));
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_SSLVERSION, server->min_tls_version);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSLVERSION error 0x%08x", status));
            }

           status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_CAINFO, "/NDS/config/SGRoot_Cert.pem");
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_CAINFO error 0x%08x", status));
            }
            /* To verify the server name against certificate */
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_SSL_VERIFYHOST, server->verify_host);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYHOST error 0x%08x", status));
            }

            /* To verify the peer identity */
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_SSL_VERIFYPEER, server->verify_peer);
            // Check that status is ok
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYPEER error 0x%08x", status));
            }
            if(destination == VWSC_REST_API_DESTINATION_PROVISIONING)
            {
                status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_SSL_CIPHER_LIST,"AES128-SHA");
            }
        }
    }

    if (strcmp(method, "HEAD")==0)
    {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_NOBODY, 1);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Head error 0x%08x", status));
        }
    }
    else if (strcmp(method, "GET")==0)
    {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_HTTPGET, 1);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Get error 0x%08x", status));
        }
    }
    else if (strcmp(method, "POST")==0)
    {
        if(destination == VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM)
        {
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_POST, 0);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_POST error 0x%08x", status));
            }

            status =HTTP_API_SlistAppend(conn->http_header_handle, f_header_100_continue[0]);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Setting Header Continue error 0x%08x", status));
            }
        }
        else
        {
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_POST, 1);
        }
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Post error 0x%08x", status));
        }

        if (payload)
        {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_POSTFIELDS, payload);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-PostFields %p error 0x%08x", payload, status));
        }

        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_POSTFIELDSIZE, payload_len);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-PostFieldSize %p error 0x%08x", payload_len, status));
        }
    }
        else
        {
            VWSC_DIAG_LOG_WARN(("POST method called with invalid payload, length: %d", payload_len));
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_POSTFIELDSIZE, payload_len);
        }
    }
    else if (strcmp(method, "DELETE")==0)
    {
        status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_DELETE, 1);
        if (HTTP_API_E_OK != status) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Delete error 0x%08x", status));
        }
    }
    else if (strcmp(method, "PUT")==0)
    {
        VWSC_DIAG_LOG_INFO(("Adding PUT headers"));
        if(destination == VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM)
        {
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_UPLOAD, 0);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_UPLOAD error 0x%08x", status));
            }

            status =HTTP_API_SlistAppend(conn->http_header_handle, f_header_100_continue[0]);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Setting Header Continue error 0x%08x", status));
            }

        }
        else
        {
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_UPLOAD, 1);
        }
        if (HTTP_API_E_OK != status)
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Put error 0x%08x", status));
        }

        if (payload && payload_len > 0)
        {
            put_payload->position = 0;
            put_payload->length = payload_len;
            put_payload->payload = (char *)payload;

            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_READDATA, put_payload);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-readdata %p error 0x%08x", put_payload, status));
            }

            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_INFILESIZE, payload_len);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-infilesize %p error 0x%08x", payload_len, status));
            }
            status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_READFUNCTION, VWSCPutPayloadReadCallback);
            if (HTTP_API_E_OK != status) // Check that status is ok
            {
                VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-readfunction error 0x%08x", status));
            }
        }
    }

    memset_s(conn->http_error,(sizeof(char) * (HTTP_API_ERROR_SIZE)), 0, (sizeof(char) * (HTTP_API_ERROR_SIZE)));
    status = HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_ERRORBUFFER, conn->http_error);
    if (HTTP_API_E_OK != status) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_ERRORBUFFER error 0x%08x", status));
    }

    for (header_index = 0; header_index < conn->request_header_count; header_index++)
    {
        if ( (destination == VWSC_REST_API_DESTINATION_UHE_SGW) ||
              (destination == VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM) ||
              (strcmp(conn->header_name[header_index], "Host") &&
              strcmp(conn->header_name[header_index], "Source-ID") &&
              strcmp(conn->header_name[header_index], "Source-Type")))
        {

            if(split_required_forcookie && (ERR_IS_OK(strncmp_s((const char*)conn->header_name[header_index],
                conn->header_name_len[header_index], (const char*)COOKIE_DEFAULT_NAME,COOKIE_NAME_LENGTH,&result))) && (!result))
            {
                result=ERROR;
                split_required_forcookie =false; /*Reset the flag once we have got cookie header */
                if((strnlen_s(conn->header_value[header_index],VWSC_MAX_HTTP_HEADER_BUFFER_SIZE)) >  VWSC_MAX_HTTP_HEADER_BUFFER_SIZE-(COOKIE_NAME_LENGTH + 4))
                {
                    /* Split required for the cookie */
                    /*Double the Allocation for the Header which is 8K  */
                    buff_large_header =  VWS_alloc(sizeof(char)*(VWSC_MAX_HTTP_HEADER_BUFFER_SIZE *2));

                    if(NULL != buff_large_header)
                    {
                        memset_s(buff_large_header,(sizeof(char) * (VWSC_MAX_HTTP_HEADER_BUFFER_SIZE *2)), 0, (sizeof(char) * (VWSC_MAX_HTTP_HEADER_BUFFER_SIZE *2)));
                    }
                    else
                    {
                        VWSC_DIAG_LOG_ERROR(("NULL == buff_large_header "));
                        return VWS_STATUS_MEM_ALLOC_FAILED;
                    }
                    strncpy_s(buff_large_header,(sizeof(char) * (VWSC_MAX_HTTP_HEADER_BUFFER_SIZE * 2)), conn->header_value[header_index],conn->header_value_len[header_index]);
                    VWSC_DIAG_LOG_INFO(("Large Header from QT [%s]: [%s]", conn->header_name[header_index], conn->header_value[header_index]));
                    /*Search in reverse order to split and make new cookie header */
                    large_header = strrchr(buff_large_header,';');
                    /*Break the large header */
                    *large_header = '\0';

                    /*Add the first part of the header */
                    snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "%s: %s", conn->header_name[header_index],buff_large_header);
                    VWSC_DIAG_LOG_INFO(("Adding Header[%d]: [%s]", header_index, header_entry));
                    conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
                    large_header = large_header+2;

                    /*Second Part of the header */
                    snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "%s: %s", conn->header_name[header_index],large_header);
                    VWSC_DIAG_LOG_INFO(("Adding Header[%d]: [%s]", header_index, header_entry));
                    conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);

                    /*Free The Allocted Buffer */
                    if(NULL != buff_large_header)
                    {
                        VWS_free(buff_large_header);
                        buff_large_header = NULL;
                    }

                }
                else
                {
                    snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "%s: %s", conn->header_name[header_index], conn->header_value[header_index]);
                    VWSC_DIAG_LOG_INFO(("Adding Header[%d]: [%s]", header_index, header_entry));
                    conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
                }
            }
            else
            {
                snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "%s: %s", conn->header_name[header_index], conn->header_value[header_index]);
                conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
                VWSC_DIAG_LOG_INFO(("Adding Header[%d]: [%s]", header_index, header_entry));
            }
        }
    }

    if ( (destination != VWSC_REST_API_DESTINATION_UHE_SGW) &&
         (destination != VWSC_REST_API_DESTINATION_UHE_BCCM) &&
         (destination != VWSC_REST_API_DESTINATION_UHE_CTAP) &&
         (destination != VWSC_REST_API_DESTINATION_PROVISIONING) &&
         (destination != VWSC_REST_API_DESTINATION_UHE_PC_CTAP) &&
         (server != NULL) )
    {
        snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "Host: %s",
                destination == VWSC_REST_API_DESTINATION_UHE_CMDC      ? "cmdc"        :
                destination == VWSC_REST_API_DESTINATION_UHE_PPS       ? "pps"         :
                destination == VWSC_REST_API_DESTINATION_UHE_UPM       ? "upm"         :
                destination == VWSC_REST_API_DESTINATION_UHE_HEP       ? "hep"         :
                destination == VWSC_REST_API_DESTINATION_UHE_CTAP      ? ctap_hostname :
                destination == VWSC_REST_API_DESTINATION_UHE_DCTAP     ? ctap_hostname : server->name);
        conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
        VWSC_DIAG_LOG_INFO(("Adding Host Header: [%s]", header_entry));

        conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, "Source-Type: VWS");

        snprintf(header_entry,VWSC_MAX_HTTP_HEADER_BUFFER_SIZE, "Source-ID: %s",
                VWSC_API_Ctxt.sourceId[0] ? VWSC_API_Ctxt.sourceId : "Unknown");
        conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
        VWSC_DIAG_LOG_INFO(("Adding Host Header: [%s]", header_entry));
    }

    /*
     * set stb timezone in header for ctap or dctap so that ctap will have the correct timezone
     */

    if ( ((destination == VWSC_REST_API_DESTINATION_UHE_DCTAP) || (destination == VWSC_REST_API_DESTINATION_UHE_CTAP)
        ||(VWSC_REST_API_DESTINATION_UHE_PC_CTAP == destination)) && (server != NULL) )
    {
        snprintf(header_entry, VWSC_MAX_HTTP_HEADER_BUFFER_SIZE,
            "timezone: %s", (f_time_zone[0] != '\0') ? f_time_zone : server->timezone);
        conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
        VWSC_DIAG_LOG_INFO(("Adding timezone Header: [%s]", header_entry));
    }

    if(destination == VWSC_REST_API_DESTINATION_UHE_DCTAP)
    {
        VWSC_DIAG_LOG_MIL(("[DCTAP] <REQ> nwmcs:%u vwscc:%p httpc:%p %s",
                           VWS_NWM_GetConnectionState(),conn,conn->http_conn,url));
    }

#ifdef SESSION_GUARD_ENABLED
    if((destination == VWSC_REST_API_DESTINATION_UHE_CTAP)||(VWSC_REST_API_DESTINATION_UHE_PC_CTAP == destination))
    {
       Get_FlowContextHeader(flow_cxt_header);
       VWSC_DIAG_LOG_INFO(("Adding  FLOW_CONTEXT header  [%s]",flow_cxt_header));
       conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, flow_cxt_header);

       VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
       conn_param->no_of_tries++; /*Increase the Tries*/
       VWSC_DIAG_LOG_INFO(("Trying the request [%s] for %d",path,conn_param->no_of_tries));

       if (conn_param->no_of_tries == 1 && Is_whitelistURL(url))
       {
           VWSC_DIAG_LOG_INFO(("VWSC_Pass_Through_REST_Request updating latest_cloud_conn_param=%p ", conn_param));
           g_vwsc_sg_connection.latest_cloud_conn_param = conn_param;
       }


       VWSC_DIAG_LOG_MIL(("[CTAP] <REQ> nwmcs:%u tries:%u vwscc:%p httpc:%p %s",
                           VWS_NWM_GetConnectionState(),conn_param->no_of_tries,conn, conn->http_conn,url));

       if(conn_param->need_to_authorise)
       {
             /*Adding Auth Header   */
             VWSC_DIAG_LOG_INFO(("Adding Auth Header [%s]", g_vwsc_sg_connection.auth_header));
             conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, g_vwsc_sg_connection.auth_header);
             VWSC_SG_ResetCookie();
             conn_param->need_to_authorise = false;
             conn_param->resent_authRequest = true; /*This is resent request */
       }
       else
       {
           if (VWSC_OAUTH_IsSGauthorizationViaOAUTH())
           {
               /* Get and pass OAuth access token in header for all CTAP request except /oauth2 request */
               if (EOK != strstr_s(path, VWSC_MAX_URL_BUFFER_SIZE, CTAP_OAUTH_URL_PREFIX, CTAP_OAUTH_URL_PREFIX_LENGTH, &sub_string))
               {
                   if (VWSC_OAUTH_IsAccessTokenValid())
                   {
                       /* Pass OAuth access token */
                       VWSC_OAUTH_ACCESS_TOKEN_HEADER(header_entry, VWSC_MAX_HTTP_HEADER_BUFFER_SIZE);

                       conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle, header_entry);
                       VWSC_DIAG_LOG_INFO(("Adding OAuth Bearer Header:[%s]", header_entry));
                   }
                   else if (VWSC_OAUTH_IsAccessTokenRenewalInProgress())
                   {
                       /* release the acquired mutex */
                       VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

                       VWSC_DIAG_LOG_MIL(("<RESP> app_httpCode:503 OAUTH token renewal "
                            "inprogress, vwscc:%p httpc:%p", conn, conn->http_conn));

                       /* OAUTH Access token request in progress */
                       VWSC_Send_Restful_Response_Multipart(conn, VWS_HTTP_Status_ServiceUnavailable,
                                                    strlen(http_error),
                                                    "text/plain; charset=utf-8",
                                                    true, NULL, http_error, strlen(http_error));

                       VWSC_DIAG_LOG_ERROR(("OAuth Access token renewal is in progress. So try after sometime"));
                       goto vwsc_pass_through_rest_req_cleanup;
                   }
                   else
                   {
                       /* Expected is VWSC_SG_EVENT_UNAUTHORISE when Access token header not passed.
                        * On VWSC_SG_EVENT_UNAUTHORISE, the API VWSC_OAUTH_DeviceAssertion() will be
                        * triggered to start the access token acquiring process.
                        */
                       VWSC_DIAG_LOG_INFO(("OAuth Access token not available. Expected 401 (VWSC_SG_EVENT_UNAUTHORISE)"));
                   }
               }
           }
           else /* sg cookie based approach */
           {
               /* For Every request need to send the cookie :SgSession=*/
               if(strlen(g_vwsc_sg_connection.sg_cookieinfo.sg_cookie) > 0)
               {
                   VWSC_DIAG_LOG_INFO(("Setting Cookie [%s]",g_vwsc_sg_connection.sg_cookieinfo.sg_cookie));
                   conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle,g_vwsc_sg_connection.sg_cookieinfo.sg_cookie);
                   conn_param->resent_authRequest = false; /*This is not resent auth request*/
               }
           }
       }

       if((strnlen_s(g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie,VWSC_MAX_CH_COOKIE_SIZE) > 0) && \
          (FALSE == VWSC_SG_IsCmtyCookieExpired()))
       {
            VWSC_DIAG_LOG_INFO(("Setting Cookie [%s]",g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie));
            conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle,g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie);
       }

       if((strnlen_s(g_vwsc_sg_connection.sg_cookieinfo.wsb_cookie,VWSC_MAX_SG_COOKIE_SIZE)) > 0)
       {
            VWSC_DIAG_LOG_INFO(("Setting Cookie [%s]",g_vwsc_sg_connection.sg_cookieinfo.wsb_cookie));
            conn->http_header_handle = HTTP_API_SlistAppend(conn->http_header_handle,g_vwsc_sg_connection.sg_cookieinfo.wsb_cookie);
       }
       VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)
    }
#endif

    if (conn->http_header_handle)
    {
        if (HTTP_API_Setopt(conn->httpHandle, HTTP_API_OPT_HTTPHEADER, conn->http_header_handle) != HTTP_API_E_OK)
        {
            VWSC_DIAG_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("Headers succesfully set"));
        }
    }

    VWSC_DIAG_LOG_INFO(("Calling async perform"));

    // Perform transfer.
    status = HTTP_API_ASYNC_Perform(VWSC_GET_HTTP_QUEUE_HANDLE(),
                                    conn->httpHandle,
                                    (conn->httpAsyncCb ? conn->httpAsyncCb : VWSC_HTTP_API_ASYNC_Callback),
                                    conn);

    VWSC_DIAG_LOG_INFO(("async perform done, status = 0x%08x", status));

#ifdef SESSION_GUARD_ENABLED
    /* Auth request Sent to sessiong gaurd, need to do clean up  */
    VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
    if(g_vwsc_sg_connection.un_auth_conn)
    {
        conn_param->need_to_authorise = false; /*Need to reset the variable once resent*/
        if(g_vwsc_sg_connection.auth_header)
        {
            VWS_free(g_vwsc_sg_connection.auth_header); /* Free allocated memory for Auth Header */
            g_vwsc_sg_connection.auth_header = NULL;
        }
        g_vwsc_sg_connection.un_auth_conn= NULL; /*Reset the un authorised connection */
    }
    VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)
#endif
    switch (status)
    {
        case HTTP_API_E_INTERNAL_ERROR:
        case HTTP_API_E_OUT_OF_MEMORY:
            // internal server error
            if(strnlen_s(conn->http_error, HTTP_API_ERROR_SIZE) > 0)
            {
                strncpy_s(http_error,(sizeof(char) * HTTP_API_ERROR_SIZE), conn->http_error, strnlen_s(conn->http_error,HTTP_API_ERROR_SIZE));
            }
            HTTP_API_SessionDestroy(conn->httpHandle);
            conn->httpHandle = NULL;

            VWSC_DIAG_LOG_MIL(("<RESP> app_httpCode:500 status:0x%X vwscc:%p httpc:%p",
                        status, conn, conn->http_conn));

            VWSC_Send_Restful_Response_Multipart(conn, VWS_HTTP_Status_InternalServerError,
                                                 strlen(http_error),
                                                 "text/plain; charset=utf-8",
                                                 true, NULL, http_error, strlen(http_error));
            break;
        case HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS:
            // too much concurrent requests
            if(strnlen_s(conn->http_error, HTTP_API_ERROR_SIZE) > 0)
            {
                strncpy_s(http_error,(sizeof(char) * HTTP_API_ERROR_SIZE), conn->http_error, strnlen_s(conn->http_error,HTTP_API_ERROR_SIZE));
            }
            HTTP_API_SessionDestroy(conn->httpHandle);
            conn->httpHandle = NULL;

            VWSC_DIAG_LOG_MIL(("<RESP> app_httpCode:503 status:0x%X vwscc:%p httpc:%p",
                    status, conn, conn->http_conn));
            VWSC_Send_Restful_Response_Multipart(conn, VWS_HTTP_Status_ServiceUnavailable,
                                                 strlen(http_error),
                                                 "text/plain; charset=utf-8",
                                                 true, NULL, http_error, strlen(http_error));
            break;
        case HTTP_API_E_OK:
        default:
            break;
    }

vwsc_pass_through_rest_req_cleanup:
    if(NULL != url)
    {
        VWS_free(url); /* Free allocated memory for url buffer */
        url = NULL;
    }
    if(put_payload && HTTP_API_E_OK != status)
    {/*PUT request failed, data read function will not be called, hence freeing put payload.*/
        VWS_free(put_payload);
        put_payload = NULL;
    }

    return err_status;
}

#ifdef SESSION_GUARD_ENABLED

VWSC_STATIC void Get_FlowContextHeader(const char * flow_cxt)
{

    time_t rawtime;
    struct tm * timeinfo;
    time (&rawtime);
    timeinfo = localtime (&rawtime);
    ULONG millisecs = 0;
    ULONG ucos_millisec = OSTimeGetInMilliSecs();
    size_t len = strftime(flow_cxt,FLOW_CXT_BUF_SIZE,"FLOW_CONTEXT: %d.%m.%Y_%T.",timeinfo);

    millisecs = ucos_millisec/MILLISECONDS_IN_SECOND == 0 ? ucos_millisec:(ucos_millisec % MILLISECONDS_IN_SECOND);
    snprintf(flow_cxt + len, FLOW_CXT_BUF_SIZE-len, "%03d_", millisecs);
    len = len + MILLISECONDS_STR_LEN;
    snprintf(flow_cxt +len, FLOW_CXT_BUF_SIZE-len, "%d", rand());


#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "Get_FlowContextHeader, flow_cxt =%s",flow_cxt);
#endif

    return;
}

bool VWSC_UHE_IsRetryAllowed(int httpcode,VWSC_Conn_params_t *conn_param, HTTP_API_ASYNC_Event_t event, char * url)
{
    bool is_retry_allowed = false;
    bool is_white_list_url = false;
    bool is_latest_request = false;
    bool is_bkgd_request = false;
    VWSC_SERVER_t   *server = NULL;
    char *sub_string = NULL;/*required for strstr_s*/
    errno_t safec_status = EOK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_HTTP_API_ASYNC_Callback"));

    if(!conn_param)
    {
        return is_retry_allowed;
    }

    VWSC_DIAG_LOG_INFO(("httpcode %d  no_of_tries%d  destination %d", httpcode,conn_param->no_of_tries,conn_param->vwsc_req_params.destination ));
    switch (conn_param->vwsc_req_params.destination)
    {
        case VWSC_REST_API_DESTINATION_UHE_CTAP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CTAP);
            break;
        case VWSC_REST_API_DESTINATION_UHE_PC_CTAP:
            server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PC_CTAP);
            break;
        default:
            break;
    }

    if ((NULL == server) || (conn_param->no_of_tries >= server->no_of_tries))
    {
        /* Any destination other than CTAP/PC_CTAP should not go for retry or retry limit is reached - so returning here only */
        VWSC_DIAG_LOG_INFO(("returning is_retry_allowed FALSE - destination %d", conn_param->vwsc_req_params.destination));
        return is_retry_allowed;
    }

    /* https://wiki.cisco.com/pages/viewpage.action?pageId=134087981 */
    switch(httpcode)
    {
        case HTTP_STATUS_CODE_100:
        case HTTP_STATUS_CODE_200:
        /* This HTTP_STATUS_CODE_201/202 error is handled currently only for Hybrid planner.
         * We have to enable this error code for all, once complete testing is done */
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
        case HTTP_STATUS_CODE_201:
        case HTTP_STATUS_CODE_202:
#endif /* ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD */
        case HTTP_STATUS_CODE_204:
            if(event == HTTP_API_ASYNC_EVENT_ERROR && httpcode == HTTP_STATUS_CODE_200)
            {
                is_retry_allowed = true;
                VWSC_DIAG_LOG_INFO(("Failure Case partial data, request failed httpcode %d ", httpcode));
            }
            else
            {
                is_retry_allowed = false;
                VWSC_DIAG_LOG_INFO(("Success Case NO NEED to Try httpcode %d ", httpcode));
            }
            break;
        /* In case of redirect URL both 302 and 303 to be supported */
        case HTTP_STATUS_CODE_302:
        case HTTP_STATUS_CODE_303:
            is_retry_allowed = false;
            VWSC_DIAG_LOG_INFO(("Redirect Case NO NEED to Try httpcode %d ", httpcode));
            break;
        /*It's Unauthorise case where It will be handled differently in SG */
        case HTTP_STATUS_CODE_401:
        /*It's FORBIDDEN usecase where retry is not required */
        case HTTP_STATUS_CODE_403:
        /*HTTP-404 is a valid response, where retry is not required */
        case HTTP_STATUS_CODE_404:
            is_retry_allowed = false;
            VWSC_DIAG_LOG_INFO(("It's HTTP Unauthorised/Forbidden/Not Found \
                                 Special Case %d for url[%s]", httpcode, url));
            break;
        case HTTP_STATUS_CODE_500:
            VWSC_DIAG_LOG_INFO(("On HTTP_STATUS_CODE_500 ovp_ccpm_errors:%d , ext_be_auth_errors:%d", conn_param->ovp_ccpm_errors , conn_param->ext_be_auth_errors));
            /* It's HTTP ERROR Internal Sever error - If OVP CCPM errors, no need to retry */
            if(conn_param->ovp_ccpm_errors != OVP_CCPM_ERROR_NONE)
            {
                is_retry_allowed = false;
                VWSC_DIAG_LOG_INFO(("It's OVP_CCPM_ERROR or EXT_BE_AUTH_SERVER_ERROR case no need to retry %d ", httpcode));
            }
            else
            {
                is_retry_allowed = true;
            }

            /* Retry not required for crashEvent reporting */
            if (url != NULL )
            {
                safec_status = strstr_s((char *) url,
                                   VWSC_MAX_URL_BUFFER_SIZE,
                                   OVP_CTAP_CRASH_EVENT_STR,
                                   OVP_CTAP_CRASH_EVENT_STR_LENGTH,
                                   (char **)&sub_string);
                if (EOK == safec_status)
                {
                    is_retry_allowed = false;
                    VWSC_DIAG_LOG_INFO(("It's crashEvent reporting case, no need to retry %d ", httpcode));
                }
            }

            break;
        case HTTP_STATUS_TIME_OUT_0:
            /*Retry during timeout 408 or 0 which enhances the switching behavior */
            if (HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED == event)
            {
                is_retry_allowed = false;
                VWSC_DIAG_LOG_INFO(("Request cancelled by client. no need to retry.... httpCode 0\n"));
                break;
            }
            else
            {
                /* when server is heavily loaded, client requests timeout with
                   httpCode 0, check waitingroom status */
                   VWSC_DIAG_LOG_INFO(("handling httpCode 0 as similar to 408 case"));
            }
            /* fall through without break */
        case HTTP_STATUS_CODE_503:
        case HTTP_STATUS_CODE_429:
        case HTTP_STATUS_CODE_408:

            is_retry_allowed = false;

            if (url != NULL )
            {
                is_white_list_url = Is_whitelistURL(url);

                if (!is_white_list_url)
                {
                    is_bkgd_request = true;
                }
                is_latest_request = Is_ResponseForLatestRequest(conn_param);
            }

            VWSC_DIAG_LOG_INFO(("whitelist url %d latest_request %d is_bkgd_request %d URL:%s ",
                is_white_list_url, is_latest_request, is_bkgd_request, url));

            if ( is_white_list_url && is_latest_request &&
                 conn_param->waiting_room_status == VWS_WAITING_ROOM_NOT_REQUESTED )
            {
                VWSC_DIAG_LOG_INFO(("Request for waiting room check"));
                conn_param->waiting_room_status = VWS_WAITING_ROOM_CHECK_NEEDED;
            }
            else if ( is_white_list_url && !is_latest_request )
            {
                VWSC_DIAG_LOG_INFO(("Not Allowing retry or waiting room check, if its not a latest request "));
            }
            else if ( is_bkgd_request &&
                 conn_param->waiting_room_status == VWS_WAITING_ROOM_NOT_REQUESTED )
            {
                VWSC_DIAG_LOG_INFO(("Request for BKGDWRM check"));
                conn_param->waiting_room_status = VWS_WAITING_ROOM_BKGD_CHECK_NEEDED;
            }
            else
            {
                VWSC_DIAG_LOG_INFO(("Allowing retry of request"));
                is_retry_allowed = true;
            }
            break;

        default:
            /* For All the remaining HTTP codes we retrying once*/
            {
                is_retry_allowed = true;
            }
        break;
    }

    VWSC_DIAG_LOG_INFO(("httpcode %d  is_retry_allowed %d  destination %d", httpcode,is_retry_allowed,conn_param->vwsc_req_params.destination ));
    return is_retry_allowed;

}

/*Validates the CCPM Errors retured duing the ctap/init and updates corresponding erros in connection param */
VWSC_STATIC void UpdateConnParamCtapInitError(VWSC_Conn_params_t *conn_param,char *buffer,size_t buffer_size)
{
    VWSC_DIAG_LOG_FN_ENTRY(("UpdateConnParamCtapInitError"));
    SYSTEMUTIL_JSON_Item json_object = NULL;
    SYSTEMUTIL_JSON_Item error_object = NULL;
    SYSTEMUTIL_JSON_Item description_object = NULL;
    errno_t safec_status = EOK;
    uint16_t idx=0;
    uint32_t error_code = 0;
    char *resp_string = NULL;
    char *op_string = NULL;
    size_t error_string_size = strnlen_s(OVP_CCPM_PLUGIN_ERROR_STRING, VWS_MAX_URI_LEN);

    /* Debug here for printing buffer */
    json_object = SYSTEMUTIL_JSON_Parse((const char*)buffer, VWSC_GET_SYSTEMUTIL_CONTEXT());

    error_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "errorCode");

    description_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "description");

    if(description_object != NULL)
    {
        resp_string = (char *)SYSTEMUTIL_JSON_Item_GetString(description_object);
        if(resp_string != NULL)
        {
            /* Compare the string for Plugin error*/
            if (EINVAL == (safec_status = strstr_s((char *) resp_string,
                                                   strnlen_s(resp_string,MAX_RESPONSE_STRING_SIZE),
                                                   OVP_CCPM_PLUGIN_ERROR_STRING,
                                                   error_string_size,
                                                   (char **)&op_string)))
            {
                VWSC_DIAG_LOG_WARN(("strstr_s failed [%d]", safec_status));
            }
            else if(EOK == safec_status)
            {
                VWSC_DIAG_LOG_INFO(("The Rseponse is having the plugin mismatch"));
                VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
                conn_param->plugin_version = VWS_alloc(CCPM_PLUGIN_VERSION_SIZE);
                conn_param->ovp_ccpm_errors = OVP_CCPM_ERROR_PLUGIN_MISMTACH;
                if(conn_param->plugin_version != NULL)
                {
                    /* Have logic to parse read the plugin string*/
                    op_string = op_string+ error_string_size + 1;
                    for(idx=0;idx<CCPM_PLUGIN_VERSION_SIZE;idx++)
                    {
                         if(op_string[idx] != '/')
                         {
                             conn_param->plugin_version[idx] = op_string[idx];
                         }
                         else
                         {
                             conn_param->plugin_version[idx] = '\0';
                             break;
                         }
                    }
                }
                else
                {
                  VWSC_DIAG_LOG_WARN(("VWS_alloc failed for plugin_version"));
                }
                VWSC_DIAG_LOG_INFO(("Plugin not found   - %s",conn_param->plugin_version));
                VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)
            }
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("The seponse NOT having the plugin mismatch"));
        }

    }


    if(error_object != NULL )
    {
        VWSC_DIAG_LOG_INFO(("description_object[%p] error_object[%p]",description_object, error_object));

        error_code = SYSTEMUTIL_JSON_Item_GetUInt32(error_object);

        if(error_code == OVP_CCPM_ERROR_COMMUNITY_NOT_FOUND)
        {
            conn_param->ovp_ccpm_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ovp_ccpm_errors to OVP_CCPM_ERROR_COMMUNITY_NOT_FOUND"));
        }
        else if(error_code == OVP_CCPM_ERROR_DISTRIBUTION_NOT_FOUND)
        {
            conn_param->ovp_ccpm_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ovp_ccpm_errors to OVP_CCPM_ERROR_DISTRIBUTION_NOT_FOUND"));
        }
        else if(error_code == OVP_CCPM_ERROR_CCPACKAGE_NOT_FOUND)
        {
            conn_param->ovp_ccpm_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ovp_ccpm_errors to OVP_CCPM_ERROR_CCPACKAGE_NOT_FOUND"));
        }
        else if(error_code == OVP_CCPM_ERROR_CCPACKAGE_INFO_NOT_FOUND)
        {
            conn_param->ovp_ccpm_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ovp_ccpm_errors to OVP_CCPM_ERROR_CCPACKAGE_INFO_NOT_FOUND"));
        }
        else if(error_code == OVP_CCPM_ERROR_PLUGIN_MISMTACH)
        {
            conn_param->ovp_ccpm_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ovp_ccpm_errors to OVP_CCPM_ERROR_PLUGIN_MISMTACH"));
        }
        else if(error_code == EXT_BE_AUTH_SERVER_UNAVAILABLE_ERROR)
        {
            conn_param->ext_be_auth_errors = error_code;
            VWSC_DIAG_LOG_INFO(("set ext_be_auth_errors to EXT_BE_AUTH_SERVER_ERROR"));
        }

        SYSTEMUTIL_JSON_Item_Delete(error_object);
        error_object = NULL;
    }

    if(description_object != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(description_object);
        description_object = NULL;
    }

    if(json_object != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_object);
        json_object = NULL;
    }
    return;
}

VWSC_STATIC bool Is_CTAPBootStrapRequest(VWSC_Conn_params_t *conn_param)
{
    char *sub_string = NULL;/*required for strstr_s*/
    errno_t ctap_init_status = EINVAL;
    errno_t connected_status = EINVAL;
    bool boot_strap_request = false;

    VWSC_DIAG_LOG_WARN(("path:%s query:%s ",(char *) conn_param->vwsc_req_params.path,(char *) conn_param->vwsc_req_params.query));
    if (EOK == (ctap_init_status = strstr_s((char *) conn_param->vwsc_req_params.path,
                                               VWSC_MAX_URL_BUFFER_SIZE,
                                               OVP_CTAP_INIT_STRING,
                                               strnlen_s(OVP_CTAP_INIT_STRING, VWS_MAX_URI_LEN),
                                               (char **)&sub_string)))
    {
        VWSC_DIAG_LOG_INFO(("ctap_init_status strstr_s passed [%d]", ctap_init_status));
        boot_strap_request = true;
    }
    else if (EOK == (connected_status = strstr_s((char *) conn_param->vwsc_req_params.query,
                                               VWSC_MAX_URL_BUFFER_SIZE,
                                               OVP_CONNECTED_EVENT_STRING,
                                               strnlen_s(OVP_CONNECTED_EVENT_STRING, VWSC_MAX_URL_BUFFER_SIZE),
                                               (char **)&sub_string)))
    {
        VWSC_DIAG_LOG_INFO(("connected_status strstr_s passed [%d]", connected_status));
        boot_strap_request = true;
    }

    VWSC_DIAG_LOG_INFO((" ctap_init_request :%d connected_status :%d boot_strap_request: %d ",
    ctap_init_status, connected_status, boot_strap_request));

    return boot_strap_request;

}
/*
This function checks whether the received response is for the latest request sent from client.

In case of receiving response for an old request, then NWM module is not informed
about the request status & it avoids switching the system connection state (CONNECTED/DISCONNECTED)
based on OLD request status.

Returns true - in case of latest request
Returns false - in case client sent another cloud request & awaiting response
*/
VWSC_STATIC bool Is_ResponseForLatestRequest(VWSC_Conn_params_t *conn_param)
{
    bool is_latest = true;

    VWSC_DIAG_LOG_FN_ENTRY(("Is_ResponseForLatestRequest"));

#ifdef SESSION_GUARD_ENABLED
    VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)

    VWSC_DIAG_LOG_INFO(("Is_ResponseForLatestRequest got response for dest=%d with conn_param=%p global_conn=%p",
    conn_param->vwsc_req_params.destination, conn_param, g_vwsc_sg_connection.latest_cloud_conn_param));

    if(conn_param == NULL || g_vwsc_sg_connection.latest_cloud_conn_param == NULL)
    {
        VWSC_DIAG_LOG_INFO(("Is_ResponseForLatestRequest with conn_param[%p]  latest_cloud_conn_param[%p]",
            conn_param, g_vwsc_sg_connection.latest_cloud_conn_param));
    }
    else if(conn_param != g_vwsc_sg_connection.latest_cloud_conn_param)
    {
        is_latest = false;
        VWSC_DIAG_LOG_INFO(("Is_ResponseForLatestRequest got Response for old request"));
    }

    /* release the acquired mutex */
    VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)
#endif /* SESSION_GUARD_ENABLED */

    VWSC_DIAG_LOG_INFO(("Is_ResponseForLatestRequest returns with status[%d]",is_latest));
    return is_latest;

}


/*******************************************************************************
 *
 *  Function Name : VWSC_UHE_ReleaseVWSConnection
 *  Description   : Sends the http response and close the connection.
 *  Parameters    : conn
 *                  http_code - http return code
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - on success
                    VWS_STATUS_ERROR - on failure
 *
 ******************************************************************************/
SYSTEM_STATUS  VWSC_UHE_ReleaseVWSConnection(VWSC_Connection_t *conn, uint32_t http_code)
{
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;
    VWSC_Conn_params_t *conn_param = NULL;

    VWSC_DIAG_LOG_FN_ENTRY("VWSC_UHE_ReleaseVWSConnection");
    if (conn != NULL )
    {
        conn_param = VWSC_SG_Find_ConnParam(conn);
    }

    VWSC_DIAG_LOG_INFO(("Releasing the connection param %p", conn_param));
    if (conn_param != NULL)
    {
        VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
        /*Close the connection param & start the waiting room timer */
        sys_status = VWSC_SG_Release_ConnParam(conn_param);
        VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

        if (sys_status != VWS_STATUS_OK)
        {
            VWSC_DIAG_LOG_ERROR(("Failed in releasing the conn_param %p for connection %p status %d ",
                conn_param, conn, sys_status));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("conn_param null, failed to release conn_param, for connection %p", conn));
    }

    if (conn)
    {
        VWSC_DIAG_LOG_INFO(("<RESP> VWSC_UHE_ReleaseVWSConnection, http_code:%d vwsc_conn:%p http_conn:%p",
            http_code, conn, conn->http_conn));

        /* close client connection */
        VWSC_Send_Restful_Response_Multipart(conn, http_code, 0, NULL, true, NULL, NULL, 0);
        sys_status = VWS_STATUS_OK;

        VWSC_DIAG_LOG_INFO(("ReleaseVWSConnectionParam, conn=%p with httpCode %d HTTP connection to UHE aborted ", conn, http_code));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "ReleaseVWSConnectionParam, conn=%p with httpCode %d HTTP connection to UHE aborted ", conn, http_code);
#endif /* ENABLE_CMAF_LOGS */
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("processing null connection, failed"));
    }
    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_UHE_SendRetryEventToSGTask
 *  Description   : Sends retry event to SG Task, to retry the failed request,
 *                  after processing waiting room response.
 *  Parameters    : conn
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - on success
                    VWS_STATUS_ERROR - on failure
 *
 ******************************************************************************/
SYSTEM_STATUS  VWSC_UHE_SendRetryEventToSGTask(VWSC_Connection_t *conn)
{
    SYSTEM_STATUS       sys_status = VWS_STATUS_ERROR;
    VWSC_SG_Payload_Retry_t sg_retry_payload = {0};

    VWSC_Conn_params_t *conn_param = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_UHE_SendRetryEventToSGTask()"));
    if (conn != NULL )
    {
        conn_param = VWSC_SG_Find_ConnParam(conn);
    }

    /*Allow retry of the connection param */
    VWSC_DIAG_LOG_INFO(("post retry event to VWS Session Gaurd to retry request for conn_param  %p \n", conn_param));
    if (conn_param != NULL)
    {
        memset(&sg_retry_payload,0,sizeof(VWSC_SG_Payload_Retry_t));
        sg_retry_payload.conn_param = conn_param;
        sg_retry_payload.conn_param->waiting_room_status = VWS_WAITING_ROOM_CHECK_COMPLETED;

        sys_status = SYSTEMITC_API_PostEvent(
                     &g_vwsc_sg_queue_handle,VWSG_SG_EVENT_RETRY_REQUEST,(void*) &sg_retry_payload,sizeof(VWSC_SG_Payload_Retry_t));

        if (SYSTEMITC_OK != sys_status)
        {
            VWSC_DIAG_LOG_ERROR(("Retry Event post to VWS Session Gaurd failed return status %d",
                                sys_status));
        }
        else
        {
            sys_status = VWS_STATUS_OK;
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("conn_param null, failed to send retry request to SG, for connection %p", conn));
    }
    return sys_status;
}
/*******************************************************************************
 *
 *  Function Name : VWSC_UHE_IsWhitelistURL
 *  Description   : checks given url is whitelisted url or not.
 *  Parameters    : URL
 *  Changes       :
 *  Returns       : TRUE - White listed URL
                    FALSE - not white listed URL
 *
 ******************************************************************************/
bool VWSC_UHE_IsWhitelistURL(char * URL)
{
    return Is_whitelistURL(URL);
}

#endif

SYSTEM_STATUS VWSC_UHE_CancelRequest(VWSC_Connection_t *conn)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;

    if (conn && conn->httpHandle)
    {
        if (HTTP_API_E_OK == HTTP_API_ASYNC_CancelDownload(VWSC_GET_HTTP_QUEUE_HANDLE(), conn->httpHandle))
        {
            status = VWS_STATUS_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_UHE_UpdateTimeZone
 *  Description   : Update the current received timezone to ctap/dctap.
 *  Parameters    : time_zone - time zone
 *                  len - length of the timezone
 *  Returns       : VWS_STATUS_OK - on success
 *                  VWS_STATUS_ERROR - on failure
 *
 ******************************************************************************/
SYSTEM_STATUS VWSC_UHE_UpdateTimeZone(const char *time_zone, uint32_t len)
{
    SYSTEM_STATUS       sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_UHE_UpdateTimeZone"));

    if ((NULL != time_zone) && (0 != len))
    {
        VWSC_DIAG_LOG_INFO(("Got TimeZone with value = %s and len= %u", time_zone, len));
        strncpy_s(f_time_zone, VWSC_TIMEZONE_INFO_LENGTH, time_zone, len);
        sys_status = VWS_STATUS_OK;
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Invalid parameters passed to VWSC_UHE_UpdateTimeZone"));
    }
    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_UHE_GetDctapReqFailedCounter
 *  Description   : Getter to return current dctap request failed counter.
 *  Parameters    :
 *  Returns       : USHORT - returns counter
 *
 ******************************************************************************/
USHORT VWSC_UHE_GetDctapReqFailedCounter(void)
{
    return f_dctap_request_failure_cnt;
}