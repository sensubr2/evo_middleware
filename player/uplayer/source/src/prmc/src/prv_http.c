/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV(Policy and Resource Manager- Client)
*  File Name                : prv_http.c
*  Author                     : Amit Katyal
*  Originated        :
*
*  Description       : This file contains the implementation of the http request and response handling
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/


#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "diag_log.h"
#include "http_api_async.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "memman_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_json.h"
#include "systemconfig.h"
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#else
#include "mdrm_api.h"
#endif
#include "prv_task.h"
#include "prv_init.h"
#include "prv_http.h"

#define ASCII_HEX_BYTE_SIZE (2)
#define PRV_HTTP_RESPONSE_CHUNK_MAX_NODES           (10)
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_CFG_FILE_GENERIC_CONFIG                 ("PRMC_GENERIC_CONFIG")
#define PRV_CFG_FILE_SECURITY_MODE                  ("PRV_SECURITY_MODE")
#else
#define PRV_CFG_FILE_GENERIC_CONFIG                 ("PRV_GENERIC_CONFIG")
#define PRV_CFG_FILE_SECURITY_MODE                  ("PRV_SECURITY_MODE")
#endif

typedef enum _prv_http_status_code
{
    PRV_HTTP_STATUS_TIMEOUT = 0,
    PRV_HTTP_STATUS_OK = 200,
    PRV_HTTP_STATUS_BAD_REQUEST = 400,
    PRV_HTTP_STATUS_UNAUTHORIZED = 401,
    PRV_HTTP_STATUS_FORBIDDEN = 403,
    PRV_HTTP_STATUS_NOT_FOUND = 404,
    PRV_HTTP_STATUS_METHOD_NOT_ALLOWED = 405,
    PRV_HTTP_STATUS_NOT_ACCEPTABLE = 406,
    PRV_HTTP_STATUS_SERVER_TIMEOUT = 408,
    PRV_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE = 415,
    PRV_HTTP_STATUS_INTERAL_SERVER_ERROR = 500,
    PRV_HTTP_STATUS_SERVER_BUSY = 503
} PRV_HTTP_STATUS_CODE;



/* HTTP header types */
typedef enum _http_header_type
{
    HTTP_HEADER_CONTENT_TYPE,        /* HTTP header type for "Content-Type" header. */
    HTTP_HEADER_SOURCE_ID,
    HTTP_HEADER_PRAGMA,
    HTTP_HEADER_SESSION_ID,
    HTTP_HEADER_SOURCE_TYPE,
    HTTP_HEADER_INVALID,             /* Invalid HTTP header type. */
    HTTP_HEADER_MAX = HTTP_HEADER_INVALID /* Maximum value of HTTP header types. */
}HTTP_HEADER_TYPE;

typedef struct _http_option_values
{
    HTTP_API_Option_t http_option;
    void *option_value;
} HTTP_OPTION_VALUES;

typedef struct _prv_http_download_notif_payload
{
    void *userData; /* http session handle */
    HTTP_API_ASYNC_Event_t download_status;
    SYSTEM_STATUS          status;
} PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD;

/*extern variables */
extern SYSTEMUTIL_DLIST_List_t g_prv_request_list;
extern SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;
/*static variables */
static HTTP_API_ASYNC_Handle_t *g_prv_http_async_queue_hdl = NULL;
static HTTP_API_SECURITY_MODE_t g_prv_security_mode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
/*static methods */

static PRV_STATUS  FreeHttpResponseBuffer(PRV_HTTP_RESPONSE_PAYLOAD *http_resp_payload);
static PRV_STATUS  HandleResponse(PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD *http_notif_payload, PRV_REQUEST_NODE *req_resp_node_data);

static void   PRV_HandleHttpResponse(void *payload);
static void   PRV_HandleDownloadComplete(void *payload);
static PRV_HTTP_REQUEST_METHOD GetHttpRequestMethod(PRV_REQUEST_NODE *req_resp_node);
static size_t PRV_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static size_t PRV_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static void PRV_HttpAsyncNotificationCB( HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_Event_t event,
                                                  SYSTEM_STATUS status, void *userData);

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
static PRV_STATUS  DecodeCreateSessionProperty(PRMC_API_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object,
                                                       uint32_t http_code, PRMC_API_REQ_RESP_PARAM *params);
static PRV_STATUS  DecodeCreateSessionResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                          uint32_t http_code, PRMC_API_RESPONSE  *client_response);
static PRMC_API_STATUS MapHttpResponseCodeToApiStatus(uint32_t http_code);

#else

typedef struct _prv_ssl_config_
{
    char ssl_ca_info[PRV_HTTPS_SSL_CA_INFO_LENGTH + 1U];
    char ssl_cipher_list[PRV_HTTPS_SSL_CIPHER_LIST_LENGTH + 1U];
}PRV_SSL_CONFIG;

static PRV_STATUS DecodeServiceCertificateResponse( PRV_REQUEST_NODE *req_resp_node_data,
                                                                        unsigned char *body_buffer,
                                                                        uint32_t http_code,
                                                                        MDRM_API_RESPONSE *client_response);

static PRV_STATUS DecodeLicenseRequestResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                         uint32_t http_code,
                                                         MDRM_API_RESPONSE *client_response);

static PRV_STATUS DecodeProvisionRequestResponse( PRV_REQUEST_NODE *req_resp_node_data,
                                                         char *body_buffer,
                                                         uint32_t http_code,
                                                         MDRM_API_RESPONSE  *client_response);

PRV_STATUS DecodeLicenseResponseProperty(MDRM_API_REQ_RESP_PARAM_TYPE property_type,
                                                        SYSTEMUTIL_JSON_Item json_object,
                                                        uint32_t http_code, MDRM_API_REQ_RESP_PARAM  *params);

PRV_STATUS PRV_CONFIG_GetSSLCaInfo(char **p_ssl_ca_info);
PRV_STATUS PRV_CONFIG_GetSSLCipherList(char **p_ssl_cipher_list);


static void CreateHeaderList(void);
static PRV_STATUS PerformPostRequest(PRV_REQUEST_NODE *req_resp_node);
static PRV_STATUS PerformGetRequest(PRV_REQUEST_NODE *req_resp_node);
static PRV_STATUS PerformPutRequest(PRV_REQUEST_NODE *req_resp_node);

static HTTP_API_Slist_t *f_licenseRequest_http_header_list[5] = {NULL};

static HTTP_API_Slist_t *f_provisionRequest_http_header_list[1] = {NULL};

#define JSON_RESPONSE_FORMAT_STR            "json"

static char *f_licenseRequest_http_headers[5] =
{
    "Content-Type:application/json",
    "Source-ID:cpe",
    "Pragma:action=refresh",
    "Session-ID:1",
    "Source-Type:cpe"
};

static char *f_provisionRequest_http_headers[1] =
{
    "Content-Length: 0"
};

PRV_SSL_CONFIG g_prv_ssl_config;

#endif

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
/*Forward the request to the PRM server via http wrapper */
static PRV_STATUS SendHttpRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_HTTP_REQUEST_METHOD request_method = PRV_HTTP_REQUEST_METHOD_INVALID;
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS system_status = HTTP_API_E_OK;
    uint32_t header_count = 0;

    HTTP_OPTION_VALUES generic_options[] =
    {
        {HTTP_API_OPT_URL,            req_resp_node->request_uri},
        {HTTP_API_OPT_HTTP_VERSION,   (void *)HTTP_API_VERSION_1_1 },
        {HTTP_API_OPT_TIMEOUT,        NULL },
        {HTTP_API_OPT_WRITEFUNCTION,  PRV_HttpWriteCB },
        {HTTP_API_OPT_WRITEDATA,      (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_HEADERFUNCTION, PRV_HttpHeaderCB},
        {HTTP_API_OPT_WRITEHEADER,    (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_SECURITY_MODE,  (void *)(g_prv_security_mode)}
    };
    HTTP_OPTION_VALUES post_options[] =
    {
        {HTTP_API_OPT_POST, (void *)1},
        {HTTP_API_OPT_POSTFIELDSIZE,(void *)(strlen(req_resp_node->json_request_body))},
        {HTTP_API_OPT_POSTFIELDS, req_resp_node->json_request_body}
    };

    PRV_FN_ENTRY(__FUNCTION__);
    request_method   = GetHttpRequestMethod(req_resp_node);
    for(header_count = 0; (header_count < sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
    {
        system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                          generic_options[header_count].http_option,
                                          generic_options[header_count].option_value );
    }
    
    if(request_method == PRV_HTTP_REQUEST_METHOD_POST)
    {
        for(header_count = 0; (header_count < sizeof(post_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
        {
            system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                              post_options[header_count].http_option,
                                              post_options[header_count].option_value );
        }
    }

    if( system_status == HTTP_API_E_OK )
    {
        system_status = HTTP_API_ASYNC_Perform( g_prv_http_async_queue_hdl, req_resp_node->http_session_handle,
                                                PRV_HttpAsyncNotificationCB,
                                                (void *)(req_resp_node->http_session_handle) );
        if(system_status == HTTP_API_E_OK)
        {
            prv_status = PRV_STATUS_OK;
        }
        else
        {
            PRV_DBG_INFO(("Perform Request Failed::error_status[0x%x]", system_status));
        }
    }
    else
    {
        PRV_DBG_INFO(("Headers Setting Failed"));
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

static PRMC_API_STATUS MapHttpResponseCodeToApiStatus(uint32_t http_code)
{
    PRMC_API_STATUS prv_api_status = PRMC_API_STATUS_NOT_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    switch(http_code)
    {
        case PRV_HTTP_STATUS_OK:
            prv_api_status = PRMC_API_STATUS_OK;
        break;
        case PRV_HTTP_STATUS_INTERAL_SERVER_ERROR:
            prv_api_status = PRMC_API_STATUS_INTERNAL_SERVER_ERROR;
        break;
        case PRV_HTTP_STATUS_TIMEOUT:
             prv_api_status = PRMC_API_STATUS_REQUEST_TIMEOUT;
            break;
        default:
            PRV_DBG_INFO(("http code %d", http_code));
        break;
    }
    PRV_DBG_INFO(("prv_api_status [%d]", prv_api_status));
    return(prv_api_status);
}
/* Decode CreateSession response properties  */
static PRV_STATUS DecodeCreateSessionProperty(PRMC_API_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object,
                                                      uint32_t http_code, PRMC_API_REQ_RESP_PARAM *params)
{
    PRV_STATUS  prv_status = PRV_STATUS_NOT_OK;
    uint32_t string_length = 0;
    char *string = NULL;
    char *string_end = NULL;
    char *op_string = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("property_type[0x%d]", property_type));
    if(http_code == 200U)
    {
        /*Get streaming session json object */
        json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "streamingSession");
    }
    else
    {
        /*Get error response json object */
        json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "errorResponse"); 
    }
    PRV_DBG_INFO(("streamingSession Item [0x%x]", json_object));
    if(json_object == NULL )
    {
        PRV_DBG_INFO(("Streaming session/error response JSON object not available"));
        return(prv_status);
    }
    params->param_type = property_type;
    switch(property_type)
    {
        case PRMC_API_PARAM_TYPE_I_ERROR_CODE:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "errorCode");
            if(json_object != NULL)
            {
                params->param.error_code = PRV_MALLOC(sizeof(uint32_t));
                if (params->param.error_code != NULL)
                {
                    *params->param.error_code = (uint32_t)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
                     prv_status = PRV_STATUS_OK;
                    PRV_DBG_INFO(("Decoded Property Error code [0x%x]", *params->param.error_code));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_ERROR_TEXT:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "errorText");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if(string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.error_text = PRV_MALLOC(string_length+1);
                    PRV_DBG_INFO(("Decoded Property Erro Text ptr [0x%x] [%s]", op_string, string));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_SESSION_ID:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "smSessionId");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if(string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.session_id = PRV_MALLOC(string_length+1);
                    PRV_DBG_INFO(("Decoded Property Session Id ptr [0x%x] [%s]", op_string, string));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_PLAYBACK_URL:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"playbackURL");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if(string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.playback_url = PRV_MALLOC(string_length+1);
                    PRV_DBG_INFO(("Decoded Property Playback URL ptr [0x%x] [%s]", op_string, string));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_I_KEEP_ALIVE_RATE:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"keepAliveRate");
            if(json_object != NULL)
            {
                params->param.keepalive_rate = PRV_MALLOC(sizeof(uint32_t));
                if(params->param.keepalive_rate != NULL)
                {
                   *params->param.keepalive_rate = (uint32_t)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
                    prv_status = PRV_STATUS_OK;
                    PRV_DBG_INFO(("Decoded Property Keep Alive ptr [0x%x] [%d]", params->param.keepalive_rate, *params->param.keepalive_rate));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_DRM_TOKEN:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"CPBlob");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                string = strstr(string, "AuthToken=");
                if(string != NULL)
                {
                    string+= strlen("AuthToken=");
                    string_length = strlen(string);
                    op_string = params->param.drm_token = PRV_MALLOC(string_length+1);
                    PRV_DBG_INFO(("Decoded Property DRM Token ptr [0x%x] [%s]", op_string, string));
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_ASSET_ID:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"CPBlob");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                string = strstr(string, "AssetId=");
                if(string != NULL)
                {
                    string+= strlen("AssetId=");
                    string_end = strstr(string, "&");
                    if(string_end != NULL)
                    {
                        string_length = string_end - string;
                        op_string = params->param.asset_id= PRV_MALLOC(string_length+1);
                        PRV_DBG_INFO(("Decoded Property Asset Id ptr [0x%x]", op_string));
                    }
                }
            }
        break;
        case PRMC_API_PARAM_TYPE_S_CONTENT_TYPE:
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"CPBlob");
            if(json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                string = strstr(string, "ContentType=");
                if(string != NULL)
                {
                    string+= strlen("ContentType=");
                    string_end = strstr(string, "&");
                    if(string_end != NULL)
                    {
                        string_length = string_end - string;
                        op_string = params->param.content_type = PRV_MALLOC(string_length + 1);
                        PRV_DBG_INFO(("Decoded Property Content Type ptr [0x%x] ", op_string));
                    }
                }
            }
        break;
        default:
        break;
    }
    if((string != NULL) && (op_string != NULL) &&
       (string_length > 0))
    {
        PRV_DBG_INFO(("String Property"));
        op_string[string_length] = '\0';
        memcpy(op_string, string, string_length);
        PRV_DBG_INFO(("Decoded Property %s", op_string));
        prv_status = PRV_STATUS_OK;
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Decoder CreateSession response */
static PRV_STATUS DecodeCreateSessionResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                         uint32_t http_code, PRMC_API_RESPONSE  *client_response)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    PRV_STATUS property_decode_status = PRV_STATUS_OK;
    PRMC_API_REQ_RESP_PARAM *param_ptr = NULL;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    uint32_t number_of_properties = 0;
    uint32_t count = 0;

    PRMC_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
        PRMC_API_PARAM_TYPE_S_SESSION_ID,
        PRMC_API_PARAM_TYPE_S_PLAYBACK_URL,
        PRMC_API_PARAM_TYPE_S_DRM_TOKEN,
        PRMC_API_PARAM_TYPE_S_ASSET_ID,
        PRMC_API_PARAM_TYPE_S_CONTENT_TYPE,
        PRMC_API_PARAM_TYPE_I_KEEP_ALIVE_RATE
    };
    PRMC_API_REQ_RESP_PARAM_TYPE error_resp_prop_list[] =
    {
        PRMC_API_PARAM_TYPE_S_ERROR_TEXT,
        PRMC_API_PARAM_TYPE_I_ERROR_CODE
    };

    PRV_FN_ENTRY(__FUNCTION__);
    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type   = req_resp_node_data->request_type;
    client_response->user_tag       = req_resp_node_data->user_tag;
    client_response->status         = MapHttpResponseCodeToApiStatus(http_code);

    if(body_buffer == NULL)
    {
        return (prv_status);
    }
    client_response->response.create_session_response = PRV_MALLOC(sizeof(PRMC_API_CREATE_SESSION_PARAMS));
    if(client_response->response.create_session_response != NULL)
    {
        PRV_DBG_INFO(("create_session_response [0x%x]", client_response->response.create_session_response));
        client_response->response.create_session_response->number_of_params = 0;
        if(http_code == 200U)
        {
            number_of_properties = sizeof(valid_resp_param_list)/sizeof(PRMC_API_REQ_RESP_PARAM_TYPE);
            client_response->response.create_session_response->params =
                    PRV_MALLOC(sizeof(PRMC_API_REQ_RESP_PARAM)*number_of_properties);
        }
        else
        {
           number_of_properties = sizeof(error_resp_prop_list)/sizeof(PRMC_API_REQ_RESP_PARAM_TYPE);
            client_response->response.create_session_response->params =
                    PRV_MALLOC(sizeof(PRMC_API_REQ_RESP_PARAM)*number_of_properties);
        }
        if(client_response->response.create_session_response->params != NULL)
        {
            PRV_DBG_INFO(("create_session_response->params [0x%x]", client_response->response.create_session_response->params));
            param_ptr = client_response->response.create_session_response->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            /* Get JSON object from response buffer */
            json_object = SYSTEMUTIL_JSON_Parse((const char*)body_buffer, g_prv_sysutil_context);
            PRV_DBG_INFO(("json_object[0x%x] number_of_properties[%d]", json_object, number_of_properties));
            for(;((count < number_of_properties) && (json_object != NULL)); count++)
            {
                if(http_code == 200U)
                {
                    property_decode_status = DecodeCreateSessionProperty(valid_resp_param_list[count], json_object, http_code, param_ptr);
                }
                else
                {
                    property_decode_status = DecodeCreateSessionProperty(error_resp_prop_list[count], json_object, http_code, param_ptr);
                }
                if(property_decode_status == PRV_STATUS_OK)
                {
                    client_response->response.create_session_response->number_of_params++;
                    param_ptr++;
                }
            }
            if(json_object != NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(json_object);
                json_object = NULL;
            }
        }
        else
        {
            client_response->status = PRMC_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = PRMC_API_STATUS_MEMORY_NOT_AVAILABLE;
    }
    return(prv_status);
}

/* Free the memory allocated for the client response */
static PRV_STATUS FreeClientResponseMemory(PRV_REQUEST_NODE *req_resp_node_data, 
PRMC_API_RESPONSE *client_response)
{
    PRMC_API_REQ_RESP_PARAM *param_ptr = NULL;
    uint32_t count = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    switch(req_resp_node_data->request_type)
    {
        /* Free memory specific to each request type */
        case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
        break;
        case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
        break;
        case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
        break;
        case PRMC_API_REQUEST_TYPE_GET_SESSION:
        break;
        case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
        break;
        default:
        break;
    }
    /* Free common memory allocated for the response parameters for each request type */
    if(client_response->response.create_session_response != NULL)
    {
        param_ptr = client_response->response.create_session_response->params;
        if(param_ptr != NULL)
        {
            for(; count < client_response->response.create_session_response->number_of_params; count++, param_ptr++)
            {
                PRV_DBG_INFO(("memory to be freed[%x]", param_ptr->param.session_id));
                PRV_FREE(param_ptr->param.session_id); /* As it is union, We can free the memory using any variable */
            }
            PRV_DBG_INFO(("memory to be freed[%x]", client_response->response.create_session_response->params));
            PRV_FREE(client_response->response.create_session_response->params);
        }
        PRV_DBG_INFO(("memory to be freed[%x]", client_response->response.create_session_response));
        PRV_FREE(client_response->response.create_session_response);
        client_response->response.create_session_response = NULL;
    }
    return(PRV_STATUS_OK);
}

#else

static PRV_STATUS PerformPostRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS system_status = HTTP_API_E_OK;
    uint32_t header_count = 0;
    char* ssl_cainfo;
    char *ssl_cipher_list  = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_CONFIG_GetSSLCaInfo(&ssl_cainfo);
    PRV_CONFIG_GetSSLCipherList(&ssl_cipher_list);
    HTTP_OPTION_VALUES generic_options[] =
    {
        {HTTP_API_OPT_URL,            req_resp_node->request_uri},
        {HTTP_API_OPT_HTTP_VERSION,   (void *)HTTP_API_VERSION_1_0 },
        {HTTP_API_OPT_TIMEOUT,        NULL },
        {HTTP_API_OPT_WRITEFUNCTION,  PRV_HttpWriteCB },
        {HTTP_API_OPT_WRITEDATA,      (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_HEADERFUNCTION, PRV_HttpHeaderCB},
        {HTTP_API_OPT_WRITEHEADER,    (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_SECURITY_MODE,  (void *)(g_prv_security_mode)}
    };
    HTTP_OPTION_VALUES secure_options[] =
    {
      {HTTP_API_OPT_SSLVERSION,     (void *)HTTP_API_SSLVERSION_TLSv1_2},
      {HTTP_API_OPT_CAINFO,         (void *)ssl_cainfo},
      {HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list},
      {HTTP_API_OPT_SSL_VERIFYHOST, 0},
      {HTTP_API_OPT_SSL_VERIFYPEER, 0}
    };
    for(header_count = 0; (header_count < sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
    {
        system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                          generic_options[header_count].http_option,
                                          generic_options[header_count].option_value );
    }
    if((NULL != strstr(req_resp_node->request_uri,"https")) || (NULL != strstr(req_resp_node->request_uri,"HTTPS")))
    {
        PRV_DBG_INFO(("Setting secure options ca info is %s \n",ssl_cainfo));
        for(header_count = 0; (header_count < sizeof(secure_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
        {
            system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                              secure_options[header_count].http_option,
                                              secure_options[header_count].option_value );
        }
    }
    system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle, HTTP_API_OPT_POST, 1);
    if (req_resp_node->json_request_body == NULL)
    {
        system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle,HTTP_API_OPT_POSTFIELDSIZE, 0);
    }
    else
    {
        system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle,HTTP_API_OPT_POSTFIELDSIZE, (void *)strlen(req_resp_node->json_request_body));
        system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle,HTTP_API_OPT_POSTFIELDS, (void *)req_resp_node->json_request_body);
    }
    if (req_resp_node->http_headers_list!= NULL)
    {
        system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle,HTTP_API_OPT_HTTPHEADER,req_resp_node->http_headers_list);
        PRV_DBG_INFO(("HTTP_API_OPT_HTTPHEADER [%d] \n",system_status));
    }
    if( system_status == HTTP_API_E_OK )
    {
        system_status = HTTP_API_ASYNC_Perform( g_prv_http_async_queue_hdl, req_resp_node->http_session_handle,
                                                PRV_HttpAsyncNotificationCB,
                                                (void *)(req_resp_node->http_session_handle) );
        if(system_status == HTTP_API_E_OK)
        {
            prv_status = PRV_STATUS_OK;
        }
        else
        {
            PRV_DBG_INFO(("Perform Request Failed::error_status[0x%x]", system_status));
        }
    }
    else
    {
        PRV_DBG_INFO(("HTTP_API_Setopt Failed"));
    }

    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

static PRV_STATUS PerformGetRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS system_status = HTTP_API_E_OK;
    uint32_t header_count = 0;
    char* ssl_cainfo;
    char *ssl_cipher_list  = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_CONFIG_GetSSLCaInfo(&ssl_cainfo);
    PRV_CONFIG_GetSSLCipherList(&ssl_cipher_list);
    HTTP_OPTION_VALUES generic_options[] =
    {
        {HTTP_API_OPT_URL,            req_resp_node->request_uri},
        {HTTP_API_OPT_HTTP_VERSION,   (void *)HTTP_API_VERSION_1_0 },
        {HTTP_API_OPT_TIMEOUT,        NULL },
        {HTTP_API_OPT_WRITEFUNCTION,  PRV_HttpWriteCB },
        {HTTP_API_OPT_WRITEDATA,      (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_HEADERFUNCTION, PRV_HttpHeaderCB},
        {HTTP_API_OPT_WRITEHEADER,    (void *)(req_resp_node->http_session_handle) },
        {HTTP_API_OPT_SECURITY_MODE,  (void *)(g_prv_security_mode)}
    };

    HTTP_OPTION_VALUES secure_options[] =
    {
          {HTTP_API_OPT_SSLVERSION,     (void *)HTTP_API_SSLVERSION_TLSv1_2},
          {HTTP_API_OPT_CAINFO,         (void *)ssl_cainfo},
          {HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list},
          {HTTP_API_OPT_SSL_VERIFYHOST, 0},
          {HTTP_API_OPT_SSL_VERIFYPEER, 0}
    };
    for(header_count = 0; (header_count < sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
    {
        system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                          generic_options[header_count].http_option,
                                          generic_options[header_count].option_value );
    }

    if((NULL != strstr(req_resp_node->request_uri,"https")) || (NULL != strstr(req_resp_node->request_uri,"HTTPS")))
    {
        PRV_DBG_INFO(("Setting secure options ca info is %s \n",ssl_cainfo));
        for(header_count = 0; (header_count < sizeof(secure_options)/sizeof(HTTP_OPTION_VALUES)); header_count++)
        {
            system_status |= HTTP_API_Setopt( req_resp_node->http_session_handle,
                                              secure_options[header_count].http_option,
                                              secure_options[header_count].option_value );
        }
    }

    if (req_resp_node->http_headers_list != NULL)
    {
        system_status |= HTTP_API_Setopt(req_resp_node->http_session_handle,HTTP_API_OPT_HTTPHEADER,req_resp_node->http_headers_list);
        PRV_DBG_INFO(("HTTP_API_OPT_HTTPHEADER [%d] \n",system_status));
    }

    if( system_status == HTTP_API_E_OK )
    {
        system_status = HTTP_API_ASYNC_Perform( g_prv_http_async_queue_hdl, req_resp_node->http_session_handle,
                                                PRV_HttpAsyncNotificationCB,
                                                (void *)(req_resp_node->http_session_handle) );
        if(system_status == HTTP_API_E_OK)
        {
            prv_status = PRV_STATUS_OK;
        }
        else
        {
            PRV_DBG_INFO(("Perform Request Failed::error_status[0x%x]", system_status));
        }
    }
    else
    {
        PRV_DBG_INFO(("HTTP_API_Setopt Failed"));
    }

    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

/*Stub put request*/
static PRV_STATUS PerformPutRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS system_status = HTTP_API_E_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}


/*Forward the request to the PRM server via http wrapper */
static PRV_STATUS SendHttpRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO((" Request method %d",req_resp_node->request_method));
    if(req_resp_node->request_method == PRV_HTTP_REQUEST_METHOD_GET)
    {
        return PerformGetRequest(req_resp_node);
    }
    else if(req_resp_node->request_method == PRV_HTTP_REQUEST_METHOD_POST)
    {
        return PerformPostRequest(req_resp_node);
    }
    else if(req_resp_node->request_method == PRV_HTTP_REQUEST_METHOD_PUT)
    {
        return PerformPutRequest(req_resp_node);
    }
    else
    {
        PRV_DBG_ERROR(("SendHttpRequest Invalid request"));
    }
    PRV_FN_EXIT(prv_status);
    return prv_status;

}

/* Free the memory allocated for the client response */
PRV_STATUS FreeClientResponseMemory(MDRM_API_RESPONSE *client_response)
{
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    uint32_t count = 0;

    PRV_FN_ENTRY(__FUNCTION__);

    /* Free common memory allocated for the response parameters for each request type */
    if(client_response->response.license_response != NULL)
    {
        param_ptr = client_response->response.license_response->params;
        if(param_ptr != NULL)
        {
            for(; count < client_response->response.license_response->number_of_params; count++, param_ptr++)
            {
                PRV_DBG_INFO(("memory to be freed[%x]", param_ptr->param.authorizationToken));
                PRV_FREE(param_ptr->param.authorizationToken); /* As it is union, We can free the memory using any variable */
            }
            PRV_DBG_INFO(("memory to be freed[%x]", client_response->response.license_response->params));
            PRV_FREE(client_response->response.license_response->params);
        }
        PRV_DBG_INFO(("memory to be freed[%x]", client_response->response.license_response));
        PRV_FREE(client_response->response.license_response);
        client_response->response.license_response = NULL;
    }
    return(PRV_STATUS_OK);
}

static PRV_STATUS DecodeServiceCertificateResponse( PRV_REQUEST_NODE *req_resp_node_data,
                                                                        unsigned char *body_buffer,
                                                                        uint32_t http_code,
                                                                        MDRM_API_RESPONSE *client_response)
{
    PRV_STATUS prmc_status = PRV_STATUS_OK;
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    uint32_t number_of_properties = 0;
    uint32_t count = 0;
    uint32_t index = 0;
    MDRM_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
        MDRM_API_PARAM_TYPE_S_SERVICE_CERTIFICATE
    };

    PRV_FN_ENTRY(__FUNCTION__);

    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type = req_resp_node_data->request_type;
    client_response->user_tag = req_resp_node_data->user_tag;
    client_response->status = MapHttpResponseCodeToApiStatus(http_code);

    if((body_buffer == NULL) || (http_code != PRV_HTTP_STATUS_OK))
    {
        PRV_DBG_INFO((" service_certificate_response body NULL http _code %d",http_code));
        return (prmc_status);
    }
    client_response->response.service_certificate_params = PRV_MALLOC((uint32_t)(sizeof(MDRM_API_SERIVCE_CERTIFICATE_PARAMS)));
    if(client_response->response.service_certificate_params != NULL)
    {
        number_of_properties = sizeof(valid_resp_param_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
        client_response->response.service_certificate_params->params = PRV_MALLOC((uint32_t)(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties));
        if(client_response->response.service_certificate_params->params != NULL)
        {
            param_ptr = client_response->response.service_certificate_params->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            /* Get JSON object from response buffer */
            PRV_DBG_INFO(("req_resp_node_data->response_body_total_size = %d",req_resp_node_data->response_body_total_size));
            param_ptr->param.serviceCertificateData= PRV_MALLOC((uint32_t)((req_resp_node_data->response_body_total_size)*ASCII_HEX_BYTE_SIZE));
            if(param_ptr->param.serviceCertificateData != NULL)
            {
                client_response->response.service_certificate_params->number_of_params = 1;
                memset(param_ptr->param.serviceCertificateData,0,((req_resp_node_data->response_body_total_size)*ASCII_HEX_BYTE_SIZE));
                for(count=0,index=0;count<(req_resp_node_data->response_body_total_size);count++,index+=ASCII_HEX_BYTE_SIZE)
                {
                    sprintf((char*)((param_ptr->param.serviceCertificateData)+index),"%02X",abs(body_buffer[count]));
                }
                param_ptr->payload_length = ((req_resp_node_data->response_body_total_size)*ASCII_HEX_BYTE_SIZE);
                PRV_DBG_INFO((" param_ptr->payload_length [%d] param_ptr->param.serviceCertificateData [%s]",param_ptr->payload_length, param_ptr->param.serviceCertificateData));
            }
            else
            {
                client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
            }
        }
        else
        {
            client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }

    return(prmc_status);
}
static PRV_STATUS DecodeKeyDownloadResponse( PRV_REQUEST_NODE *req_resp_node_data,
                                                         char *body_buffer,
                                                         uint32_t http_code,
                                                         MDRM_API_RESPONSE  *client_response)
{
    PRV_STATUS prmc_status = PRV_STATUS_OK;
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    uint32_t number_of_properties = 0;

    MDRM_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
        MDRM_API_PARAM_TYPE_S_DOWNLOADED_KEY
    };

    PRV_FN_ENTRY(__FUNCTION__);
    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type = req_resp_node_data->request_type;
    client_response->user_tag = req_resp_node_data->user_tag;
    client_response->status = MapHttpResponseCodeToApiStatus(http_code);

    if((body_buffer == NULL) || (http_code != PRV_HTTP_STATUS_OK))
    {
        return (prmc_status);
    }
    client_response->response.key_download_params= PRV_MALLOC(sizeof(MDRM_API_KEY_DOWNLOAD_PARAMS));
    if(client_response->response.key_download_params!= NULL)
    {
        memset(client_response->response.key_download_params,0,(sizeof(MDRM_API_KEY_DOWNLOAD_PARAMS)));
        PRV_DBG_INFO(("keyDownload_response [0x%x]", client_response->response.key_download_params));
        client_response->response.key_download_params->number_of_params = 0;
        PRV_DBG_INFO(("http_code [%d]", http_code));
        number_of_properties = sizeof(valid_resp_param_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
        client_response->response.key_download_params->params = PRV_MALLOC(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        if(client_response->response.key_download_params->params != NULL)
        {
            memset(client_response->response.key_download_params->params,0,(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties));
            PRV_DBG_INFO(("keyDownload_response->params [0x%x]", client_response->response.key_download_params->params));
            param_ptr = client_response->response.key_download_params->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            PRV_DBG_INFO(("req_resp_node_data->response_body_total_size = %d",req_resp_node_data->response_body_total_size));
            param_ptr->param.keyResponse = PRV_MALLOC(req_resp_node_data->response_body_total_size + 1);
            if(param_ptr->param.keyResponse != NULL)
            {
                memset(param_ptr->param.keyResponse,0,(req_resp_node_data->response_body_total_size+1));
                memcpy(param_ptr->param.keyResponse,body_buffer,req_resp_node_data->response_body_total_size);
                param_ptr->payload_length = req_resp_node_data->response_body_total_size;
                PRV_DBG_INFO(("param_ptr->param.keyResponse[%s] ,param_ptr->payload_length [%d]", param_ptr->param.keyResponse,param_ptr->payload_length));
                client_response->response.key_download_params->number_of_params = 1;
            }
            else
            {
                client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
            }
        }
        else
        {
            client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }
    return(prmc_status);
}

static PRV_STATUS DecodeProvisionRequestResponse( PRV_REQUEST_NODE *req_resp_node_data,
                                                         char *body_buffer,
                                                         uint32_t http_code,
                                                         MDRM_API_RESPONSE  *client_response)
{
    PRV_STATUS prmc_status = PRV_STATUS_OK;
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    uint32_t number_of_properties = 0;

    MDRM_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
        MDRM_API_PARAM_TYPE_S_PROVISIONING_CERT
    };

    PRV_FN_ENTRY(__FUNCTION__);
    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type = req_resp_node_data->request_type;
    client_response->user_tag = req_resp_node_data->user_tag;
    client_response->status = MapHttpResponseCodeToApiStatus(http_code);

    if((body_buffer == NULL) || (http_code != PRV_HTTP_STATUS_OK))
    {
        return (prmc_status);
    }
    client_response->response.provisionin_params= PRV_MALLOC(sizeof(MDRM_API_PROVISIONING_PARAMS));
    if(client_response->response.provisionin_params!= NULL)
    {
        memset(client_response->response.provisionin_params,0,(sizeof(MDRM_API_PROVISIONING_PARAMS)));
        PRV_DBG_INFO(("provision_response [0x%x]", client_response->response.provisionin_params));
        client_response->response.provisionin_params->number_of_params = 0;
        PRV_DBG_INFO(("http_code [%d]", http_code));
        number_of_properties = sizeof(valid_resp_param_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
        client_response->response.provisionin_params->params = PRV_MALLOC(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        if(client_response->response.provisionin_params->params != NULL)
        {
            memset(client_response->response.provisionin_params->params,0,(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties));
            PRV_DBG_INFO(("provision_response->params [0x%x]", client_response->response.provisionin_params->params));
            param_ptr = client_response->response.provisionin_params->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            PRV_DBG_INFO(("req_resp_node_data->response_body_total_size = %d",req_resp_node_data->response_body_total_size));
            param_ptr->param.provisionResponseData = PRV_MALLOC(req_resp_node_data->response_body_total_size + 1);
            if(param_ptr->param.provisionResponseData != NULL)
            {
                memset(param_ptr->param.provisionResponseData,0,(req_resp_node_data->response_body_total_size+1));
                strncpy(param_ptr->param.provisionResponseData,body_buffer,req_resp_node_data->response_body_total_size);
                param_ptr->payload_length = req_resp_node_data->response_body_total_size;
                PRV_DBG_INFO(("param_ptr->param.provisionResponseData[%s] ,param_ptr->payload_length [%d]", param_ptr->param.provisionResponseData,param_ptr->payload_length));
                client_response->response.provisionin_params->number_of_params = 1;
            }
            else
            {
                client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
            }
        }
        else
        {
            client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }
    return(prmc_status);
}

PRV_STATUS DecodeLicenseResponseProperty(MDRM_API_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object,
                                                      uint32_t http_code, MDRM_API_REQ_RESP_PARAM *params)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    uint32_t string_length = 0;
    char *string = NULL;
    char *string_end = NULL;
    char *op_string = NULL;
    SYSTEMUTIL_JSON_Item_Type json_object_type;
    uint32_t arr_size = 0;
    uint16_t arr_idx = 0;
    SYSTEMUTIL_JSON_Item array_obj = NULL;

    PRV_FN_ENTRY(__FUNCTION__);

    PRV_DBG_INFO(("property_type[0x%d]", property_type));
    params->param_type = property_type;

    switch(property_type)
    {
        case MDRM_API_PARAM_TYPE_S_ERROR_TEXT:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_ERROR_TEXT \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "errorReason");
            if (json_object != NULL)
            {
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if (string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.error_text= PRV_MALLOC(string_length+1);
                }
            }
            break;
        case MDRM_API_PARAM_TYPE_S_LICENSE_DATA:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_LICENSE_DATA \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "licenseData");
            if (json_object != NULL)
            {
                json_object_type = SYSTEMUTIL_JSON_Item_GetType(json_object);
                arr_size = SYSTEMUTIL_JSON_Array_GetSize(json_object);
                for(arr_idx = 0; arr_idx < arr_size; arr_idx++)
                {
                    if (NULL == (array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_object, arr_idx)))
                    {
                        PRV_DBG_INFO(("!!!!!!SYSTEMUTIL_JSON_Array_GetItem() returns NULL object!!!!!!!"));
                        continue;
                    }
                    string = (char *)SYSTEMUTIL_JSON_Item_GetString(array_obj);
                    if (string != NULL)
                    {
                        string_length = strlen(string);
                        op_string = params->param.licenseData= PRV_MALLOC(string_length+1);
                    }
                }
            }
            break;
        case MDRM_API_PARAM_TYPE_S_IDENTITY_COOKIE:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_IDENTITY_COOKIE \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "identityCookie");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if (string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.identityCookie= PRV_MALLOC(string_length+1);
                }
            }
            break;

        case MDRM_API_PARAM_TYPE_S_ID_COOKIE_EXPIRATION:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_ID_COOKIE_EXPIRATION \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "idCookieExpiration");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if (string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.idCookieExpiration= PRV_MALLOC(string_length+1);
                }
            }
            break;

        case MDRM_API_PARAM_TYPE_S_DOMAIN_ID:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_DOMAIN_ID \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "domainID");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                 string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                 if (string != NULL)
                 {
                     string_length = strlen(string);
                     op_string = params->param.domainID= PRV_MALLOC(string_length+1);
                 }
            }
            break;
        case MDRM_API_PARAM_TYPE_S_DEVICE_ID:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_DEVICE_ID \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"deviceID");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                 if (string != NULL)
                 {
                     string_length = strlen(string);
                     op_string = params->param.deviceID = PRV_MALLOC(string_length + 1);
                 }
            }
            break;

        case MDRM_API_PARAM_TYPE_S_HOUSEHOLD_REF:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_HOUSEHOLD_REF \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"householdRef");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if (string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.householdRef= PRV_MALLOC(string_length + 1);
                }
            }
            break;

        case MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY:
            PRV_DBG_INFO(("MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY \n"));
            json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"keysHorizon");
            if (json_object != NULL)
            {
                json_object_type =SYSTEMUTIL_JSON_Item_GetType(json_object);
                string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_object);
                if (string != NULL)
                {
                    string_length = strlen(string);
                    op_string = params->param.licenseExpiry= PRV_MALLOC(string_length + 1);
                }
            }
            else
            {
                PRV_DBG_INFO(("keysHorizon not present in the license response...!! "));
            }
            break;

        default:
            break;
    }

    if ((string != NULL) && (op_string != NULL) &&
        (string_length > 0))
    {
        op_string[string_length] = '\0';
        memcpy(op_string, string, string_length);
        PRV_DBG_INFO(("Decoded Property %s", op_string));
        prv_status = PRV_STATUS_OK;
    }

    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

static PRV_STATUS DecodeLicenseRequestResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                         uint32_t http_code, 
                                                         MDRM_API_RESPONSE  *client_response)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    PRV_STATUS property_decode_status = PRV_STATUS_OK;
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    uint32_t number_of_properties = 0;
    uint32_t count = 0;

    MDRM_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
        MDRM_API_PARAM_TYPE_S_LICENSE_DATA,
        MDRM_API_PARAM_TYPE_S_IDENTITY_COOKIE,
        MDRM_API_PARAM_TYPE_S_ID_COOKIE_EXPIRATION,
        MDRM_API_PARAM_TYPE_S_DOMAIN_ID,
        MDRM_API_PARAM_TYPE_S_DEVICE_ID,
        MDRM_API_PARAM_TYPE_S_HOUSEHOLD_REF,
        MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY
    };

    MDRM_API_REQ_RESP_PARAM_TYPE error_resp_prop_list[] =
    {
        MDRM_API_PARAM_TYPE_S_ERROR_TEXT
    };

    PRV_FN_ENTRY(__FUNCTION__);

    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type = req_resp_node_data->request_type;
    client_response->user_tag = req_resp_node_data->user_tag;
    client_response->status = MapHttpResponseCodeToApiStatus(http_code);

    if (body_buffer == NULL)
    {
        return (prv_status);
    }
    else
    {
        /* Get JSON object from response buffer */
        json_object = SYSTEMUTIL_JSON_Parse((const char*)body_buffer, g_prv_sysutil_context);
        if (json_object == NULL)
        {
           PRV_DBG_INFO(("json_object is NULL. Returning."));
           return (prv_status);
        }
    }

    client_response->response.license_response= PRV_MALLOC(sizeof(MDRM_API_LICENSE_PARAMS));
    if (client_response->response.license_response!= NULL)
    {
        memset(client_response->response.license_response,0,(sizeof(MDRM_API_LICENSE_PARAMS)));
        PRV_DBG_INFO(("license_response [0x%x]", client_response->response.license_response));

        if (http_code == 200U)
        {
            number_of_properties = sizeof(valid_resp_param_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
            client_response->response.license_response->params =
                PRV_MALLOC(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        }
        else
        {
            number_of_properties = sizeof(error_resp_prop_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
            client_response->response.license_response->params =
                PRV_MALLOC(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        }

        if (client_response->response.license_response->params != NULL)
        {
            client_response->response.license_response->number_of_params = number_of_properties;
            memset(client_response->response.license_response->params,0,(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties));
            PRV_DBG_INFO(("license_response->params [0x%x]", client_response->response.license_response->params));
            param_ptr = client_response->response.license_response->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            PRV_DBG_INFO(("json_object[0x%x] number_of_properties[%d]", json_object, number_of_properties));
            for (; count < number_of_properties; count++)
            {
                if (http_code == 200U)
                {
                    property_decode_status = DecodeLicenseResponseProperty(valid_resp_param_list[count], json_object, http_code, param_ptr);
                }
                else
                {
                    property_decode_status = DecodeLicenseResponseProperty(error_resp_prop_list[count], json_object, http_code, param_ptr);
                    /* In case, if the licence response does not have the "errorReason" property , there will be no error text
                     * in such cases, free the response memory and send only the http_code to client
                     */
                    if(property_decode_status != PRV_STATUS_OK)
                    {
                        prv_status = FreeClientResponseMemory(client_response);
                        break;
                    }
                }

                if (property_decode_status == PRV_STATUS_OK)
                {
                    param_ptr++;
                }
            }

            if (json_object != NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(json_object);
                json_object = NULL;
            }
        }
        else
        {
            client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }

    return (prv_status);
}
MDRM_API_STATUS MapHttpResponseCodeToApiStatus(uint32_t http_code)
{
    MDRM_API_STATUS prv_api_status = MDRM_API_STATUS_NOT_OK;

    PRV_FN_ENTRY(__FUNCTION__);

    switch(http_code)
    {
        case PRV_HTTP_STATUS_OK:
            prv_api_status = MDRM_API_STATUS_OK;
        break;

        case PRV_HTTP_STATUS_BAD_REQUEST:
            prv_api_status = MDRM_API_STATUS_BAD_REQUEST;
        break;

        case PRV_HTTP_STATUS_UNAUTHORIZED:
            prv_api_status = MDRM_API_STATUS_UNAUTHORIZED;
        break;

        case PRV_HTTP_STATUS_FORBIDDEN:
            prv_api_status = MDRM_API_STATUS_FORBIDDEN;
        break;

        case PRV_HTTP_STATUS_NOT_FOUND:
            prv_api_status = MDRM_API_STATUS_NOT_FOUND;
        break;

        case PRV_HTTP_STATUS_METHOD_NOT_ALLOWED:
            prv_api_status = MDRM_API_STATUS_METHOD_NOT_ALLOWED;
        break;

        case PRV_HTTP_STATUS_NOT_ACCEPTABLE:
            prv_api_status = MDRM_API_STATUS_NOT_ACCEPTABLE;
        break;

        case PRV_HTTP_STATUS_SERVER_TIMEOUT:
            prv_api_status = MDRM_API_STATUS_SERVER_TIMEOUT;
        break;

        case PRV_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE:
            prv_api_status = MDRM_API_STATUS_UNSUPPORTED_MEDIA_TYPE;
        break;

        case PRV_HTTP_STATUS_SERVER_BUSY:
            prv_api_status = MDRM_API_STATUS_SERVER_BUSY;
        break;

        case PRV_HTTP_STATUS_INTERAL_SERVER_ERROR:
            prv_api_status = MDRM_API_STATUS_INTERNAL_SERVER_ERROR;
        break;

        case PRV_HTTP_STATUS_TIMEOUT:
             prv_api_status = MDRM_API_STATUS_REQUEST_TIMEOUT;
        break;

        default:
            PRV_DBG_INFO(("http code %d", http_code));
        break;
    }

    PRV_DBG_INFO(("prv_api_status [%d]", prv_api_status));
    return(prv_api_status);
}

static void CreateHeaderList(void)
{
    HTTP_HEADER_TYPE header[] = {
                                 HTTP_HEADER_CONTENT_TYPE,
                                 HTTP_HEADER_SOURCE_ID,
                                 HTTP_HEADER_PRAGMA,
                                 HTTP_HEADER_SESSION_ID,
                                 HTTP_HEADER_SOURCE_TYPE,
                                 HTTP_HEADER_INVALID};
    char **http_headers = NULL;
    uint8_t header_idx = 0;

    http_headers = f_licenseRequest_http_headers;
    header_idx = 0;

    while (header[header_idx] != HTTP_HEADER_INVALID)
    {
        if (NULL != http_headers[header[header_idx]])
        {
            f_licenseRequest_http_header_list[0] = HTTP_API_SlistAppend(f_licenseRequest_http_header_list[0],
                                                         http_headers[header[header_idx]]);
        }
        header_idx ++;
    }
    http_headers = f_provisionRequest_http_headers;
    if (NULL != http_headers[0])
    {
        f_provisionRequest_http_header_list[0] = HTTP_API_SlistAppend(f_provisionRequest_http_header_list[0], http_headers[0]);
    }
}
#endif


/* Query http request method type */
PRV_STATUS PRV_GetHttpRequestMethod(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS status = PRV_STATUS_NOT_OK;
    PRV_FN_ENTRY(__FUNCTION__);
    req_resp_node->request_method = GetHttpRequestMethod(req_resp_node);
    if(req_resp_node->request_method != PRV_HTTP_REQUEST_METHOD_INVALID)
    {
        status =PRV_STATUS_OK;
    }
    PRV_DBG_INFO(("PRV_GetHttpRequestMethod  http method %d",req_resp_node->request_method));
    PRV_FN_EXIT(status);
    return(status);
}

/* Query Http headers for given request type */

PRV_STATUS PRV_GetHttpRequestHeaders(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS status = PRV_STATUS_OK;
    PRV_DBG_INFO(("PRV_GetHttpRequestHeaders %d", req_resp_node->request_type));
    if(req_resp_node->request_type == MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST)
    {
        req_resp_node->http_headers_list = f_provisionRequest_http_header_list[0];
    }
    else if(req_resp_node->request_type == MDRM_API_REQUEST_TYPE_LICENSE_REQUEST)
    {
        req_resp_node->http_headers_list = f_licenseRequest_http_header_list[0];
    }
    else
    {
        PRV_DBG_INFO(("PRV_GetHttpRequestHeaders No header for this request type"));
        req_resp_node->http_headers_list=NULL;
    }
    PRV_FN_EXIT(status);
    return(status);
}



/*Create request URI */

PRV_STATUS PRV_CreateRequestURI(PRV_REQUEST_PARAMETERS *request_params, char* request_uri)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    char root_uri[MAX_ROOT_REQUEST_URI_LENGTH] = {0};
    uint32_t uri_length = 0;
    char *str = NULL;
#ifndef ENABLE_ABR_SESSION_MANAGEMENT
    char str2[MAX_REQUEST_URI_LENGTH];
#endif
    PRV_FN_ENTRY(__FUNCTION__);
    switch(request_params->request_type)
    {
    #ifdef ENABLE_ABR_SESSION_MANAGEMENT
        case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
        case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
        case PRMC_API_REQUEST_TYPE_GET_SESSION:
        case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
            str = "/streamingSession";
        break;
        case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
            str = "/streamingSession/keepAlive";
        break;
    #else
        case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
            str = "/vgemultidrm/v1/widevine/license";
            break;
        case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:
            uri_length = snprintf(str2, MAX_REQUEST_URI_LENGTH,"%s%s", "/certificateprovisioning/v1/devicecertificates/create?key=AIzaSyB-5OLKTx2iU5mko18DfdwK5611JIjbUhE&signedRequest=",request_params->request.provisionin_params->params->param.provisioningRequestData);
            str = str2;
            break;
        case MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE:
            str = "/vgemultidrm/v1/widevine/getservicecertificate";
            break;
        case MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD:
            /*Nothing needs to be done here. Complete URI is provided as input*/
            prv_status = PRV_STATUS_OK;
            break;
    #endif
        default:
            prv_status = PRV_STATUS_NOT_OK;
        break;
    }

    if(prv_status == PRV_STATUS_OK)
    {
        if(request_params->request_type != MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD)
        {
            PRV_GetRootRequestURI(root_uri);
            PRV_DBG_INFO(("root_uri [%s ] \n",root_uri));
            uri_length = snprintf(request_uri, MAX_REQUEST_URI_LENGTH,"%s%s", root_uri, str);
            PRV_DBG_INFO(("request_uri [%s ] \n",request_uri));
        }
        else
        {
            uri_length = sprintf(request_uri, "%s", request_params->request.keyDownload_params->params->param.keyUri);
        }

        if(uri_length >= MAX_REQUEST_URI_LENGTH)
        {
            prv_status = PRV_STATUS_NOT_OK;
        }
        else
        {
            PRV_DBG_INFO(("request_uri [%s]", request_uri));
        }
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Query http request method type */
static PRV_HTTP_REQUEST_METHOD GetHttpRequestMethod(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_HTTP_REQUEST_METHOD request_method = PRV_HTTP_REQUEST_METHOD_INVALID;

    PRV_FN_ENTRY(__FUNCTION__);
    switch(req_resp_node->request_type)
    {
       #ifdef ENABLE_ABR_SESSION_MANAGEMENT
        case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
        case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
            request_method = PRV_HTTP_REQUEST_METHOD_POST;
        break;
        case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
            request_method = PRV_HTTP_REQUEST_METHOD_PUT;
        break;
        case PRMC_API_REQUEST_TYPE_GET_SESSION:
            request_method = PRV_HTTP_REQUEST_METHOD_GET;
        break;
        case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
            request_method = PRV_HTTP_REQUEST_METHOD_DELETE;
        break;
       #else
        case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
        case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:
            request_method = PRV_HTTP_REQUEST_METHOD_POST;
            break;
        case MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE:
        case MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD:
            request_method = PRV_HTTP_REQUEST_METHOD_GET;
            break;
        #endif
        default:
        break;
    }
    PRV_FN_EXIT(request_method);
    return(request_method);
}

/* Locate  request node based on http session handle */
static int32_t MatchForHttpSessionHandle(const void *data, const void *key)
{
    int32_t ret_val = 1;
    PRV_REQUEST_NODE *req_resp_node = (PRV_REQUEST_NODE *)data;

    PRV_FN_ENTRY(__FUNCTION__);
    if(req_resp_node != NULL)
    {
        if(req_resp_node->http_session_handle == (HTTP_API_Handle_t*)key)
        {
            PRV_DBG_INFO(("Match Found"));
            ret_val = 0;
        }
    }
    PRV_FN_EXIT(ret_val);
    return(ret_val);
}

/* Locate  request node based on request handle */
static int32_t MatchForRequestHandle(const void *data, const void *key)
{
    int32_t ret_val = 1;
    PRV_REQUEST_NODE *req_resp_node = (PRV_REQUEST_NODE *)data;
    
    PRV_FN_ENTRY(__FUNCTION__);
    if(req_resp_node != NULL)
    {
        if(req_resp_node->request_handle == (PRV_REQUEST_HANDLE)key)
        {
            PRV_DBG_INFO(("Match Found"));
            ret_val = 0;
        }
    }
    PRV_FN_EXIT(ret_val);
    return(ret_val);
}

/* Locate  request node based on request handle or http session handle */
PRV_STATUS PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE search_type, const void* key, SYSTEMUTIL_DLIST_ListNode_t *node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    
    PRV_FN_ENTRY(__FUNCTION__);
    if(search_type == PRV_NODE_SEARCH_TYPE_HTTP_SESSION_HANDLE)
    {
        *node = SYSTEMUTIL_DLIST_Find(g_prv_request_list, key, MatchForHttpSessionHandle);
    }
    else if(search_type == PRV_NODE_SEARCH_TYPE_CLIENT_REQ_HANDLE)
    {
        *node = SYSTEMUTIL_DLIST_Find(g_prv_request_list, key, MatchForRequestHandle);
    }
    else
    {
        PRV_DBG_INFO(("Invalid Search Criteria"));
    }

    if(*node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        prv_status = PRV_STATUS_OK;
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Reset http response header and body list  */
PRV_STATUS PRV_ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list)
{
    SYSTEM_STATUS system_status;
    PRV_STATUS prv_status = PRV_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_HTTP_RESPONSE_PAYLOAD *node_data = NULL;
    uint32_t num_of_nodes = 0;
    uint32_t node_idx = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    if(http_resp_list != NULL)
    {
        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if(!SYSTEM_STATUS_IS_OK(system_status) && (num_of_nodes == 0))
        {
            prv_status  = PRV_STATUS_NOT_OK;
            PRV_DBG_INFO(("SYSTEMUTIL_DLIST_Count: Failed"));
        }
        else if(num_of_nodes > 0)
        {
            PRV_DBG_INFO(("num_of_nodes: [%d]", num_of_nodes));
            for(;((node_idx < num_of_nodes) &&
                  (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(http_resp_list, &current_node))); node_idx++)
            {
                if(current_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) 
                {
                    continue;
                }
                node_data = (PRV_HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
                PRV_DBG_INFO(("current_node 0x%x: node_data 0x%x:", current_node, node_data));
                if(node_data != NULL)
                {
                    FreeHttpResponseBuffer(node_data);
                    node_data = NULL;
                }
                /* destroy the node */
                (void)SYSTEMUTIL_DLIST_NodeDestroy(current_node);
                current_node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }
        /* Destroy the list */
        SYSTEMUTIL_DLIST_Destroy(http_resp_list);
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Free the memory allocated to store http response header and body */
static PRV_STATUS FreeHttpResponseBuffer(PRV_HTTP_RESPONSE_PAYLOAD *http_resp_payload)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    if(http_resp_payload != NULL)
    {
        if(http_resp_payload->response_chunk.response_buffer != NULL)
        {
            PRV_FREE(http_resp_payload->response_chunk.response_buffer);
            http_resp_payload->response_chunk.response_buffer = NULL;
        }
        PRV_FREE(http_resp_payload);
        http_resp_payload = NULL;
    }
    else
    {
        PRV_DBG_INFO(("http_resp_payload IS NULL "));
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Add node to the http response list (header or body) */
static PRV_STATUS AddHttpResponseNodeToList(PRV_REQUEST_NODE *req_resp_node, PRV_HTTP_RESPONSE_PAYLOAD *http_resp_payload)
{
    SYSTEM_STATUS system_status;
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_List_t response_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t http_resp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    uint32_t *total_size = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    if(http_resp_payload->response_data_type == PRV_HTTP_RESPONSE_DATA_TYPE_BODY)
    {
        response_list = req_resp_node->response_body_chunkList;
        total_size    = &(req_resp_node->response_body_total_size);
    }
    else if(http_resp_payload->response_data_type == PRV_HTTP_RESPONSE_DATA_TYPE_HEADER)
    {
        response_list = req_resp_node->response_header_chunkList;
        total_size    = &(req_resp_node->response_header_total_size);
    }

    if(response_list != NULL)
    {
        system_status = SYSTEMUTIL_DLIST_NodeCreate(&http_resp_node, g_prv_sysutil_context, http_resp_payload);
        PRV_DBG_INFO(("http_resp_node = [0x%x] node_data[0x%x]", http_resp_node, http_resp_payload));
        if(SYSTEM_STATUS_IS_OK(system_status))
        {
            system_status = SYSTEMUTIL_DLIST_Append(response_list, http_resp_node);
            if(SYSTEM_STATUS_IS_OK(system_status))
            {
               *total_size+= http_resp_payload->response_chunk.buffer_size;
                prv_status  = PRV_STATUS_OK;
                PRV_DBG_INFO(("total_size = [0x%x] buffer_size[0x%x]", *total_size, http_resp_payload->response_chunk.buffer_size));
            }
        }
    }
    if(prv_status != PRV_STATUS_OK)
    {
        if(http_resp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_DLIST_NodeDestroy(http_resp_node);
        }
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Handle http header or body response */
static void PRV_HandleHttpResponse(void *payload)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_REQUEST_NODE *req_resp_node = NULL;
    PRV_HTTP_RESPONSE_PAYLOAD *http_resp_payload = (PRV_HTTP_RESPONSE_PAYLOAD *)payload;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("http_session_handle [0x%X] response_data_type [%d]", http_resp_payload->http_session_handle,
                    http_resp_payload->response_data_type));
    if((http_resp_payload != NULL) && (http_resp_payload->http_session_handle != NULL))
    {
        prv_status = PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE_HTTP_SESSION_HANDLE,
                                             (const void*)http_resp_payload->http_session_handle, &node);
        if(prv_status == PRV_STATUS_OK)
        {
            req_resp_node = SYSTEMUTIL_DLIST_NodeGet(node);
            PRV_DBG_INFO(("node found [0x%X] node_data = [0x%x]", node, req_resp_node));
            if((req_resp_node != NULL) && (PRV_GetRequestState(req_resp_node) != PRV_REQUEST_STATE_DESTROYED))
            {
                prv_status = AddHttpResponseNodeToList(req_resp_node, http_resp_payload);
            }
            else
            {
                prv_status = PRV_STATUS_NOT_OK;
            }
        }
        else
        {
            PRV_DBG_INFO(("node not found for search handle [0x%X]", http_resp_payload->http_session_handle));
        }
    }

    if(prv_status != PRV_STATUS_OK)
    {
        FreeHttpResponseBuffer(http_resp_payload);
    }
}

/* Handle http body callback  */
static size_t PRV_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    PRV_HTTP_RESPONSE_PAYLOAD *http_resp_payload = NULL;
    PL_PRV_TASK_MSG msg;

    PRV_FN_ENTRY(__FUNCTION__);
    number_of_bytes = size * nitems;
    if((buffer != NULL) && (number_of_bytes > 0))
    {
        PRV_DBG_INFO(("http_session_handle=[0x%x] response_body = %s", outstream, buffer));
        http_resp_payload = PRV_MALLOC(sizeof(PRV_HTTP_RESPONSE_PAYLOAD));
        if(http_resp_payload != NULL)
        {
            http_resp_payload->response_chunk.response_buffer = PRV_MALLOC(number_of_bytes);
            if(http_resp_payload->response_chunk.response_buffer != NULL )
            {
                http_resp_payload->response_data_type         = PRV_HTTP_RESPONSE_DATA_TYPE_BODY;
                http_resp_payload->http_session_handle        = (HTTP_API_Handle_t*)outstream;
                http_resp_payload->response_chunk.buffer_size = number_of_bytes;
                memcpy(http_resp_payload->response_chunk.response_buffer, buffer, number_of_bytes);
                /* post an event */
                msg.event        = (uint32_t)PRV_HandleHttpResponse;
                msg.payload      = (void*)(&http_resp_payload);
                msg.payload_size = sizeof(http_resp_payload);
                prv_status      = PRV_PostEvent(&msg);
                if( prv_status != PRV_STATUS_OK )
                {
                    PRV_DBG_INFO(("PRV_PostEvent:: Failed "));
                }
            }
        }
        else
        {
            PRV_DBG_INFO(("Memory Allocation Failed "));
        }
    }
    
    if(prv_status != PRV_STATUS_OK)
    {
        PRV_DBG_INFO(("PRV_HttpWriteCB::Failed"));
        FreeHttpResponseBuffer(http_resp_payload);
        number_of_bytes = 0;
    }
    PRV_FN_EXIT(number_of_bytes);
    return(number_of_bytes);
}

/* Handle http header callback  */
static size_t PRV_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    number_of_bytes = size * nitems;
    if((buffer != NULL) && (number_of_bytes > 0))
    {
        PRV_DBG_INFO(("http_session_handle=[0x%x] header = %s", outstream, buffer));
    }
    PRV_FN_EXIT(number_of_bytes);
    return(number_of_bytes);
}

/* Aggreate all the response chunks into single buffer for response parsing  */
static PRV_STATUS AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t http_resp_list, uint32_t total_resp_size, char **response_buffer)
{
    SYSTEM_STATUS system_status;
    SYSTEMUTIL_DLIST_Count_t num_of_nodes;
    PRV_STATUS   prv_status = PRV_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_HTTP_RESPONSE_PAYLOAD *node_data = NULL;
    uint32_t node_idx = 0;
    uint32_t offset = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("http_resp_list=[0x%x] total_resp_size = %d", http_resp_list, total_resp_size));
    do
    {
        if(total_resp_size == 0)
        {
            PRV_DBG_INFO(("total_resp_size: %d", total_resp_size));
            break;
        }
        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if(!SYSTEM_STATUS_IS_OK(system_status) && (num_of_nodes == 0))
        {
            PRV_DBG_INFO(("SYSTEMUTIL_DLIST_Count: Failed"));
            break;
        }
        PRV_DBG_INFO(("num_of_nodes: %d", num_of_nodes));
       *response_buffer = (char *)PRV_MALLOC(total_resp_size + 1);
        if(*response_buffer == NULL)
        {
            PRV_DBG_INFO(("Aggregate response buffer allocation failed"));
            prv_status = PRV_STATUS_NOT_OK;
            break;
        }
        PRV_DBG_INFO(("Aggregate response buffer allocated, Pointer: 0x%x",*response_buffer));
        current_node = SYSTEMUTIL_DLIST_First(http_resp_list);
        for(; (node_idx < num_of_nodes) && (current_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE); node_idx++)
        {
            node_data = (PRV_HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
            PRV_DBG_INFO(("current_node 0x%x: node_data 0x%x:",current_node, node_data));
            if(node_data != NULL)
            {
                PRV_DBG_INFO(("Copied chunk %d to buffer. Write offset: %u",node_idx, offset));
                memcpy(&((*response_buffer)[offset]), node_data->response_chunk.response_buffer, node_data->response_chunk.buffer_size);
                offset += node_data->response_chunk.buffer_size;
                node_data = NULL;
            }
            current_node = SYSTEMUTIL_DLIST_Next(http_resp_list, current_node);
        }

        if (offset != total_resp_size)
        {
            prv_status = PRV_STATUS_NOT_OK;
            PRV_DBG_INFO(("Entire response is not copied to response buffer"));
            PRV_FREE(*response_buffer);
            *response_buffer = NULL;
        }
        else
        {
            prv_status = PRV_STATUS_OK;
            (*response_buffer)[offset] = 0;
            PRV_DBG_INFO(("Entire response is copied to response buffer"));
            PRV_DBG_INFO(("[%s]", *response_buffer));
        }
    }while(FALSE);
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}
/* Decode CreateSession response properties  */

/* Map response code to API status */


/* Decode the  response buffer if valid and notify the client about the request status */
PRV_STATUS PRV_DecodeResponseAndNotifyToClient(PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer, 
                                                             char *header_buffer, uint32_t http_code)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    #ifdef ENABLE_ABR_SESSION_MANAGEMENT
    PRMC_API_RESPONSE client_response = {0};
    #else
    MDRM_API_RESPONSE client_response = {0};
    #endif
    PRV_FN_ENTRY(__FUNCTION__);
    switch(req_resp_node_data->request_type)
    {
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
        case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
            prv_status = DecodeCreateSessionResponse(req_resp_node_data, body_buffer, http_code, &client_response);
            break;
        case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
        case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
        case PRMC_API_REQUEST_TYPE_GET_SESSION:
        case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
            break;
#else
        case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
            if(req_resp_node_data->content_source == MRDRM_API_DRM_CONTENT_SOURCE_THIRD_PARTY)
            {
                 prv_status = DecodeThirdPartyLicenseRequestResponse(req_resp_node_data, body_buffer, http_code, &client_response);
            }
            else
            {
                 prv_status = DecodeLicenseRequestResponse(req_resp_node_data, body_buffer, http_code, &client_response);
            }
            prv_status = PRV_STATUS_OK;
            break;
         case MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST:
            prv_status = DecodeProvisionRequestResponse(req_resp_node_data,body_buffer, http_code, &client_response);
            prv_status = PRV_STATUS_OK;
            break;
         case MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE:
            prv_status = DecodeServiceCertificateResponse(req_resp_node_data,(unsigned char *)body_buffer, http_code, &client_response);
            prv_status = PRV_STATUS_OK;
            break;
         case MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD:
            prv_status = DecodeKeyDownloadResponse(req_resp_node_data, body_buffer, http_code, &client_response);
            prv_status = PRV_STATUS_OK;
            break;
#endif
        default:
            break;
    }

    /* Change the state to response processed */
    prv_status = PRV_HandleStateTransition(req_resp_node_data, PRV_REQUEST_STATE_RESPONSE_PROCESSED);

    if (prv_status == PRV_STATUS_OK)
    {
        PRV_DBG_INFO(("Invoking client callback "));
         /* notify to the client and release the allocated memory */
        req_resp_node_data->response_callback(&client_response);
        prv_status = FreeClientResponseMemory(&client_response);
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Handle http response */
static PRV_STATUS HandleResponse(PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD *http_notif_payload, PRV_REQUEST_NODE *req_resp_node_data)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    char *response_body_buffer = NULL;
    char *response_http_buffer = NULL;
    uint32_t http_code = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    if(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == http_notif_payload->download_status)
    {
        PRV_DBG_INFO(("Download_succeeded"));
        prv_status  = AggregateResponseBuffer( req_resp_node_data->response_body_chunkList,
                           req_resp_node_data->response_body_total_size, &response_body_buffer);
        prv_status |= AggregateResponseBuffer(req_resp_node_data->response_header_chunkList,
                           req_resp_node_data->response_header_total_size, &response_http_buffer);
        PRV_DBG_INFO(("AggregateResponseBuffer status[%d]", prv_status));
        if(prv_status == PRV_STATUS_OK)
        {
            HTTP_API_GetInfo(req_resp_node_data->http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
            PRV_DBG_INFO(("http_code[%d]", http_code));
            prv_status = PRV_DecodeResponseAndNotifyToClient(req_resp_node_data, response_body_buffer, response_http_buffer, http_code);
            if(response_body_buffer != NULL)
            {
               PRV_FREE(response_body_buffer);
               response_body_buffer = NULL;
            }
            if(response_http_buffer != NULL)
            {
                PRV_FREE(response_http_buffer);
                response_http_buffer = NULL;
            }
        }
    }
    else if(HTTP_API_ASYNC_EVENT_ERROR == http_notif_payload->download_status)
    {
        prv_status = PRV_DecodeResponseAndNotifyToClient(req_resp_node_data, NULL, NULL, http_code);
        PRV_DBG_INFO(("Download_error"));
    }
    else
    {
        PRV_DBG_INFO(("download status [%d]", http_notif_payload->download_status));
        prv_status = PRV_HandleStateTransition(req_resp_node_data, PRV_REQUEST_STATE_RESPONSE_PROCESSED);
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/* Handle Download complete event */
static void PRV_HandleDownloadComplete(void *payload)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PRV_REQUEST_NODE *req_resp_node_data = NULL;
    HTTP_API_Handle_t *http_session_handle = NULL;
    PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD *http_notif_payload = (PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD *)payload;
    uint32_t header_index=0;

    PRV_FN_ENTRY(__FUNCTION__);
    if(http_notif_payload != NULL)
    {
        http_session_handle = (HTTP_API_Handle_t *)http_notif_payload->userData;
        PRV_DBG_INFO(("http_session_handle=[0x%x] download_status = %d", (HTTP_API_Handle_t *)http_notif_payload->userData,
                        http_notif_payload->download_status));
    }
    if(http_session_handle != NULL)
    {
        prv_status = PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE_HTTP_SESSION_HANDLE,
                                             (const void*)http_session_handle, &node);
        if(prv_status == PRV_STATUS_OK)
        {
            req_resp_node_data = SYSTEMUTIL_DLIST_NodeGet(node);
            if((req_resp_node_data != NULL) && (PRV_GetRequestState(req_resp_node_data) != PRV_REQUEST_STATE_DESTROYED))
            {
                PRV_DBG_INFO(("node found [0x%X] node_data = [0x%x] request_state[%d]", node, req_resp_node_data,
                                PRV_GetRequestState(req_resp_node_data)));
                prv_status = PRV_HandleStateTransition(req_resp_node_data, PRV_REQUEST_STATE_RESPONSE_RECVD);
                if(prv_status == PRV_STATUS_OK)
                {
                    prv_status  = HandleResponse(http_notif_payload, req_resp_node_data);
                    PRV_DBG_INFO(("prv_status [%d]", prv_status));
                }
                else
                {
                    PRV_DBG_INFO(("state transisition failed current_state = [%d]", PRV_GetRequestState(req_resp_node_data)));
                }
                /* reset the http session handle inside request node, as this http session handle is destroyed */
                req_resp_node_data->http_session_handle = NULL;

                if(req_resp_node_data->json_request_body != NULL)
                {
                    PRV_FREE(req_resp_node_data->json_request_body);

                    req_resp_node_data->json_request_body = NULL;
                }
                if(req_resp_node_data->no_of_headers !=0)
                {
                    for(header_index = 0;header_index < req_resp_node_data->no_of_headers;++header_index)
                    {
                        if(req_resp_node_data->header_list[header_index].http_header !=NULL)
                        {
                            PRV_FREE(req_resp_node_data->header_list[header_index].http_header);
                            req_resp_node_data->header_list[header_index].http_header = NULL;
                        }
                    }
                    if(req_resp_node_data->header_list !=NULL)
                    {
                        PRV_FREE(req_resp_node_data->header_list);
                        req_resp_node_data->header_list = NULL;
                    }
                }

                /* Reset http response body chunk list */
                prv_status = PRV_ResetHttpResponseList(req_resp_node_data->response_body_chunkList);
                req_resp_node_data->response_body_chunkList = NULL;
                /* Reset http response header chunk list */
                prv_status |= PRV_ResetHttpResponseList(req_resp_node_data->response_header_chunkList);
                req_resp_node_data->response_header_chunkList = NULL;

                PRV_FREE(req_resp_node_data);
                req_resp_node_data = NULL;
            }
            else
            {
                if(req_resp_node_data == NULL)
                {
                    PRV_DBG_INFO(("node data is null"));
                }
                else
                {
                    PRV_DBG_INFO(("request_state = [%d]", PRV_GetRequestState(req_resp_node_data)));
                }
            }
        }
        /* Destory http session */
        HTTP_API_SessionDestroy(http_session_handle);
    }
    if(payload != NULL)
    {
        PRV_FREE(payload);
    }
}

/* Handle Download complete callback */
static void PRV_HttpAsyncNotificationCB( HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_Event_t event,
                                                  SYSTEM_STATUS status, void *userData )
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD *http_notif_payload = NULL;
    PL_PRV_TASK_MSG msg;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("http_session_handle=[0x%x] event = %d", userData, event));
    http_notif_payload = PRV_MALLOC(sizeof(PRV_HTTP_DOWNLOAD_NOTIF_PAYLOAD));
    if(http_notif_payload != NULL)
    {
        http_notif_payload->userData = userData;
        http_notif_payload->download_status = event;
        http_notif_payload->status = status;
        /* post an event */
        PRV_DBG_INFO(("posting PRMC_HandleDownloadComplete"));
        msg.event        = (uint32_t)PRV_HandleDownloadComplete;
        msg.payload      = (void*)(&http_notif_payload);
        msg.payload_size = sizeof(http_notif_payload);
        prv_status      = PRV_PostEvent(&msg);
        if(prv_status != PRV_STATUS_OK)
        {
            PRV_DBG_INFO(("PRV_PostEvent:: Failed "));
        }
    }
    else
    {
        PRV_DBG_INFO(("Memory Allocation Failed "));
    }

    if(prv_status != PRV_STATUS_OK)
    {
        if(http_notif_payload != NULL)
        {
            PRV_FREE(http_notif_payload);
            http_notif_payload = NULL;
        }
    }
}

/*Create http header and http response body dlist */
static PRV_STATUS CreateHttpHeaderAndDataChunkList(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS   prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    sys_status  = SYSTEMUTIL_DLIST_Create(&(req_resp_node->response_header_chunkList),
                                           g_prv_sysutil_context, PRV_HTTP_RESPONSE_CHUNK_MAX_NODES);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        PRV_DBG_INFO(("Created response_header_chunkList"));
        sys_status = SYSTEMUTIL_DLIST_Create(&(req_resp_node->response_body_chunkList),
                                               g_prv_sysutil_context, PRV_HTTP_RESPONSE_CHUNK_MAX_NODES);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            PRV_DBG_INFO(("Created response_body_chunkList"));
            prv_status = PRV_STATUS_OK;
        }
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}


/*perform http request */
PRV_STATUS PRV_PerformHttpRequest(PRV_REQUEST_NODE *req_resp_node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    prv_status = CreateHttpHeaderAndDataChunkList(req_resp_node);
    if(prv_status == PRV_STATUS_OK)
    {
        req_resp_node->http_session_handle = HTTP_API_SessionCreate();
        if(req_resp_node->http_session_handle != NULL)
        {
            prv_status  = SendHttpRequest(req_resp_node);
            if(prv_status != PRV_STATUS_OK)
            {
                PRV_DBG_INFO(("SendHttpRequest Failed"));
            }
        }
        else
        {
            prv_status = PRV_STATUS_NOT_OK;
            PRV_DBG_INFO(("HTTP_API_SessionCreate Failed"));
        }
    }
    else
    {
        
        PRV_DBG_INFO(("CreateHttpHeaderAndDataChunkList Failed"));
    }
    
    if(prv_status != PRV_STATUS_OK)
    {
        /* Reset http response header chunk list */
        (void)PRV_ResetHttpResponseList(req_resp_node->response_header_chunkList);
        req_resp_node->response_header_chunkList = NULL;
        /* Reset http response body chunk list */
        (void)PRV_ResetHttpResponseList(req_resp_node->response_body_chunkList);
        req_resp_node->response_body_chunkList = NULL;
        /* Destory Http session, If valid */
        if(req_resp_node->http_session_handle != NULL)
        {
            HTTP_API_SessionDestroy(req_resp_node->http_session_handle);
            req_resp_node->http_session_handle = NULL;
        }
   }
   PRV_FN_EXIT(prv_status);
   return(prv_status);
}

/******************************************************************************
 *  Function Name : PRV_ReadSSLConfig
 *
 *  \brief        : Read SSL configuration for use with HTTPS requests
 *
 *  \param[in]    : None
 *
 *  \return       :  PRV_STATUS_OK/ PRV_STATUS_NOT_OK.
 *
 *****************************************************************************/
PRV_STATUS PRV_ReadSSLConfig(void)
{
    SYSTEM_STATUS       stat = PRV_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle;
    char               *configFileSectionName = PRV_SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION;
    uint32_t            str_param_len = 0;
    char                str_param_value[PRV_HTTPS_SSL_CIPHER_LIST_LENGTH] = "";

    /*Store default values here in case config reading fails*/
    memset((void*)(g_prv_ssl_config.ssl_ca_info), '\0', sizeof(g_prv_ssl_config.ssl_ca_info));
    strncpy(g_prv_ssl_config.ssl_ca_info,"/NDS/ssl/cert.pem", PRV_HTTPS_SSL_CA_INFO_LENGTH);
    memset((void*)(g_prv_ssl_config.ssl_cipher_list), '\0', sizeof(g_prv_ssl_config.ssl_cipher_list));
    strncpy(g_prv_ssl_config.ssl_cipher_list,"AES128-SHA:ECDHE-RSA-AES128-GCM-SHA256:ECDHE-RSA-AES256-GCM-SHA384", PRV_HTTPS_SSL_CIPHER_LIST_LENGTH);

    stat =  SYSTEMCONFIG_OpenFile(PRV_SYSTEMCOMMON_CONFIG_FILENAME, &fileHandle);

    if(SYSTEM_STATUS_IS_OK(stat))
    {

        /* Read http-ssl parameters */
        str_param_len=PRV_HTTPS_SSL_CA_INFO_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            PRV_SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY,
                                            &str_param_len,
                                            str_param_value);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            strncpy(g_prv_ssl_config.ssl_ca_info,str_param_value,PRV_HTTPS_SSL_CA_INFO_LENGTH);
        }

        str_param_len=PRV_HTTPS_SSL_CIPHER_LIST_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            PRV_SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY,
                                            &str_param_len,
                                            str_param_value);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            strncpy(g_prv_ssl_config.ssl_cipher_list,str_param_value,PRV_HTTPS_SSL_CIPHER_LIST_LENGTH);
        }
    }
    return PRV_STATUS_OK;
}

/*===========================================================================*/
PRV_STATUS PRV_CONFIG_GetSSLCaInfo(char **p_ssl_ca_info)
{
    PRV_STATUS stat = PRV_STATUS_NOT_OK;

    *p_ssl_ca_info = g_prv_ssl_config.ssl_ca_info;

    stat = PRV_STATUS_OK;
    return stat;
}

/*===========================================================================*/
PRV_STATUS PRV_CONFIG_GetSSLCipherList(char **p_ssl_cipher_list)
{
    PRV_STATUS stat = PRV_STATUS_NOT_OK;

    *p_ssl_cipher_list = g_prv_ssl_config.ssl_cipher_list;

    stat = PRV_STATUS_OK;
    return stat;
}



/* Read config params */
PRV_STATUS PRV_ReadConfigParams(void)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    SYSTEM_STATUS cfg_file_status;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;

    PRV_FN_ENTRY(__FUNCTION__);
    /* Open configuration file */
    cfg_file_status = SYSTEMCONFIG_OpenFile(PRV_CONFIG_FILE, &cfg_handle);
    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        cfg_file_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, PRV_CFG_FILE_GENERIC_CONFIG, PRV_CFG_FILE_SECURITY_MODE,
                                                       (uint32_t *)&g_prv_security_mode);
        if(SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            PRV_DBG_INFO(("secutiry mode: %d", g_prv_security_mode));
        }
        else
        {
            PRV_DBG_INFO(("Secutiry mode is not defined in the configuration file"));
            g_prv_security_mode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
        }
        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        PRV_DBG_INFO(("Config file open failed"));
    }

    PRV_ReadSSLConfig();

    PRV_FN_EXIT(prv_status);
    return (prv_status);
}


/* Initialise http resources */
PRV_STATUS PRV_InitialiseHTTP(void)
{
    SYSTEM_STATUS http_status;
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    uint32_t max_parralel_requests = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    /*Initialize HTTP for sync transfers*/
    http_status = HTTP_API_Init();
    if(http_status == HTTP_API_E_OK)
    {
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if(http_status == HTTP_API_E_OK)
        {
            /* Create queue and worker thread */
            g_prv_http_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, &max_parralel_requests);
            prv_status = (g_prv_http_async_queue_hdl != NULL) ? PRV_STATUS_OK : PRV_STATUS_NOT_OK;
            if(prv_status != PRV_STATUS_OK)
            {
                PRV_DBG_INFO(("HTTP_API_ASYNC_CreateQueue failed"));
                HTTP_API_ASYNC_Term();
                HTTP_API_Term();
            }
            #ifndef ENABLE_ABR_SESSION_MANAGEMENT
            else
            {
                CreateHeaderList();
            }
            #endif
        }
        else
        {
            HTTP_API_Term();
        }
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/* Free http resources */
PRV_STATUS PRV_TerminateHTTP(void)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS http_status;

    PRV_FN_ENTRY("PPSC_TerminateHTTP");
    http_status  = HTTP_API_ASYNC_DestroyQueue(g_prv_http_async_queue_hdl);
    http_status |= HTTP_API_ASYNC_Term();
    http_status |=HTTP_API_Term();
    if(http_status == HTTP_API_E_OK)
    {
        prv_status  = PRV_STATUS_OK;
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

