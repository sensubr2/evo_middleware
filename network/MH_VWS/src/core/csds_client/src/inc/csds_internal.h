#ifndef _CSDS_INTERNAL_API_H_
#define _CSDS_INTERNAL_API_H_

/** @brief CSDS Request Param Type */
typedef enum
{
    CSDS_JSON_PARAM_TYPE_START                          = 0U,
    CSDS_JSON_PARAM_TYPE_I_REFRESH_INTERVAL             = 1U,
    CSDS_JSON_PARAM_TYPE_S_TOKEN                        = 2U,
    CSDS_JSON_PARAM_TYPE_O_SERVICES                     = 3U,
    CSDS_JSON_PARAM_TYPE_O_XMPP                         = 4U,
    CSDS_JSON_PARAM_TYPE_O_SESSIONGUARD                 = 5U,
    CSDS_JSON_PARAM_TYPE_O_SECUREGW                     = 6U,
    CSDS_JSON_PARAM_TYPE_O_LBSECUREGW                   = 7U,
    CSDS_JSON_PARAM_TYPE_I_OFFILINE_MAX_BACKOFF_TIME    = 8U,
    CSDS_JSON_PARAM_TYPE_I_HOLD_DOWN_TIME               = 9U,
    CSDS_JSON_PARAM_TYPE_I_REQUEST_TIMEOUT              = 10U,
    CSDS_JSON_PARAM_TYPE_O_END_POINTS                   = 11U,
    CSDS_JSON_PARAM_TYPE_I_END_POINT_DC                 = 12U,
    CSDS_JSON_PARAM_TYPE_S_END_POINT_DC_IP              = 13U,
    CSDS_JSON_PARAM_TYPE_END                            = 14U
} CSDS_JSON_REQ_RESP_PARAM_TYPE;

typedef enum
{
    CSDS_IP_NOT_CONNECTED                               = 0U,
    CSDS_IP_CONNECTED                                   = 1U,
} CSDS_IP_CONNECTION_STATUS;

/* CSDS HTTP download notify Payload */
typedef struct _csds_ip_status_payload
{
    NU_INTERFACE_TYPE interface_type;
    NU_IP_STATUS new_status;
} CSDS_IP_STATUS_PAYLOAD;

/** @brief CSDS Response type */
typedef enum
{
    CSDS_HTTP_RESPONSE_DATA_TYPE_BODY       = 0U,       /* Body Response */
    CSDS_HTTP_RESPONSE_DATA_TYPE_HEADER     = 1U        /* Header Response */
} CSDS_HTTP_RESPONSE_DATA_TYPE;

/* CSDS Register callback Payload */
typedef struct _csds_register_callback_payload
{
    CSDSC_SERVICE_TYPE service_type;
    SERVICE_URL_CB cb_func; /* To get service URL data */
    SERVICE_JSON_CB_EX cb_func_ex; /*To get complete service end point data as json.string*/
    uint32_t cb_handle;
} CSDS_REGISTER_CALLBACK_PAYLOAD;

/* CSDS HTTP response chunk */
typedef struct _csds_http_response_chunk
{
    uint32_t    buffer_size;                /* HTTP Response buffer size */
    uint8_t     *response_buffer;           /* HTTP Response buffer of the chunk */
} CSDS_HTTP_RESPONSE_CHUNK;

/* CSDS HTTP response Payload */
typedef struct _csds_http_response_payload
{
    CSDS_HTTP_RESPONSE_DATA_TYPE    response_data_type;
    HTTP_API_Handle_t               *http_session_handle;
    CSDS_HTTP_RESPONSE_CHUNK        response_chunk;
} CSDS_HTTP_RESPONSE_PAYLOAD;

/* CSDS HTTP download notify Payload */
typedef struct _csds_http_download_notify_payload
{
    void                    *user_data; /* http session handle and error buffer*/
    HTTP_API_ASYNC_Event_t  download_status;
    SYSTEM_STATUS           status;
} CSDS_HTTP_DOWNLOAD_NOTIFY_PAYLOAD;

/* CSDS Endpoint URL */
typedef struct _csds_endpoint_url
{
    char *url;
    struct _csds_endpoint_url *next;
}CSDS_ENDPOINT_URL;

/* CSDS Endpoint */
typedef struct _csds_endpoint
{
    uint32_t dc_value;
    CSDS_ENDPOINT_URL *head_url;
    /* uint32_t number_of_url; */
    CSDS_ENDPOINT_URL *current_url;
    struct _csds_endpoint *next;
}CSDS_ENDPOINT;

/* CSDS Service */
typedef struct
{
    uint32_t offline_max_backoff_time;
    uint32_t holddown_time;
    uint32_t request_timeout;
    /* Maximum number of waiting room status check attempts, after max retry,
    CP Recovery query (ctap/about) shall be tried to exit waiting room */
    uint32_t max_wrm_retry_count;
    CSDS_ENDPOINT *head_endpoint;
    CSDS_ENDPOINT *current_endpoint;
    char *service_json_data; /* store complete data of a service end point as json string*/
    size_t service_json_data_size;
}CSDS_SERVICE;

/* CSDS Response */
typedef struct
{
    uint32_t refresh_interval;
    char *token;
    CSDS_SERVICE services[CSDSC_SERVICE_TYPE_MAX];
}CSDS_RESPONSE;

typedef struct _service_callback_list{
    SERVICE_URL_CB cb_func;
    SERVICE_JSON_CB_EX cb_func_ex;
    uint32_t cb_handle;
    CSDSC_SERVICE_TYPE service_type;
    BOOLEAN in_use;
    struct _service_callback_list * next;
}SERVICE_CALLBACK_LIST;

/* CSDS userdata response from http */
typedef struct
{
    HTTP_API_Handle_t *http_session_hdl;
#ifdef SESSION_GUARD_ENABLED
    HTTP_API_Slist_t *http_header_handle;
#endif
    char http_error[HTTP_API_ERROR_SIZE];
} CSDSC_Userdata_t;



#endif   /* !_CSDS_INTERNAL_API_H_ */
