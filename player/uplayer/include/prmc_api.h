#ifndef _PRMC_API_H_
#define _PRMC_API_H_
#ifdef ENABLE_ABR_SESSION_MANAGEMENT

#define PRMC_API_INVALID_REQUEST_HANDLE (0)

typedef uint32_t PRMC_API_REQUEST_HANDLE;
typedef uint32_t PRMC_API_USER_TAG;

typedef enum _prmc_api_status
{
    PRMC_API_STATUS_OK,
    PRMC_API_STATUS_NOT_OK,
    PRMC_API_STATUS_INVALID_PARAMETER,
    PRMC_API_STATUS_UNINTIALIZED,
    PRMC_API_STATUS_SERVER_CONFIG_NOT_AVAILABLE,
    PRMC_API_STATUS_MEMORY_NOT_AVAILABLE,
    PRMC_API_STATUS_REQUEST_TIMEOUT,
    PRMC_API_STATUS_INTERNAL_SERVER_ERROR
} PRMC_API_STATUS;

typedef enum _prmc_api_content_type
{
    PRMC_API_CONTENT_TYPE_START,
    PRMC_API_CONTENT_TYPE_VOD,
    PRMC_API_CONTENT_TYPE_LINEAR,
    PRMC_API_CONTENT_TYPE_CDVR,
    PRMC_API_CONTENT_TYPE_END,
} PRMC_API_CONTENT_TYPE;

typedef enum _prmc_api_content_id_type
{
    PRMC_API_CONTENT_ID_TYPE_START,
    PRMC_API_CONTENT_ID_TYPE_URL,
    PRMC_API_CONTENT_ID_TYPE_CONTENT_ID,
    PRMC_API_CONTENT_ID_TYPE_RECORDING_ID,
    PRMC_API_CONTENT_ID_TYPE_OFFER_ID,
    PRMC_API_CONTENT_ID_TYPE_ADI_1_1,
    PRMC_API_CONTENT_ID_TYPE_END,
} PRMC_API_CONTENT_ID_TYPE;

typedef enum _prmc_api_request_param_type
{
    PRMC_API_PARAM_TYPE_START,
    PRMC_API_PARAM_TYPE_S_OFFER_ID,
    PRMC_API_PARAM_TYPE_S_CATALOGUE_ID,
    PRMC_API_PARAM_TYPE_B_IS_DRM_FREE,
    PRMC_API_PARAM_TYPE_S_DEVICE_ID,
    PRMC_API_PARAM_TYPE_S_DEVICE_ID_TYPE,
    PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE,
    PRMC_API_PARAM_TYPE_S_CONTENT_ID,
    PRMC_API_PARAM_TYPE_B_SESSION_TYPE,     /* Managed or Unmanaged */
    PRMC_API_PARAM_TYPE_S_DRM_TOKEN,
    PRMC_API_PARAM_TYPE_S_ASSET_ID,
    PRMC_API_PARAM_TYPE_S_CONTENT_TYPE,
    PRMC_API_PARAM_TYPE_S_PLAYBACK_URL,
    PRMC_API_PARAM_TYPE_S_SESSION_ID,
    PRMC_API_PARAM_TYPE_I_KEEP_ALIVE_RATE,
    PRMC_API_PARAM_TYPE_S_ERROR_TEXT,
    PRMC_API_PARAM_TYPE_I_ERROR_CODE,
    PRMC_API_PARAM_TYPE_END
} PRMC_API_REQ_RESP_PARAM_TYPE;

typedef struct _prmc_api_request_params
{
    PRMC_API_REQ_RESP_PARAM_TYPE param_type;
    union param
    {
        bool     *is_drm_free;
        bool     *is_managed_session;
        char     *catalogue_id;
        char     *offer_id;
        uint32_t *error_code;
        char     *error_text;
        char     *content_type;
        char     *asset_id;
        char     *content_id_type;
        char     *content_id;
        char     *device_id;
        char     *device_id_type;
        char     *session_id;
        char     *drm_token;
        char     *playback_url;
        uint32_t *keepalive_rate;
    } param;
} PRMC_API_REQ_RESP_PARAM;

typedef struct _prmc_api_create_session_params
{
    uint32_t number_of_params;
    PRMC_API_REQ_RESP_PARAM *params;
} PRMC_API_CREATE_SESSION_PARAMS;

typedef struct _prmc_api_release_session_params
{
  /* To be implemented later */
} PRMC_API_RELEASE_SESSION_PARAMS;

typedef struct _prmc_api_keep_alive_params
{
  /* To be implemented later */
} PRMC_API_KEEP_ALIVE_PARAMS;

typedef struct _prmc_api_get_session_params
{
  /* To be implemented later */
} PRMC_API_GET_SESSION_PARAMS;

typedef struct _prmc_api_modify_session_params
{
  /* To be implemented later */
} PRMC_API_MODIFY_SESSION_PARAMS;

/* To be decided whether PRMC shall return the JSON response to the client or PRMC shall parse the JSON response and return the status */
typedef struct _prmc_api_create_session_response
{
    char    *session_id;
    char    *drm_token;      /* need to check, how to extract drm_token from the response */
    char    *playback_url;
    uint32_t keepalive_rate; /* applicable for managed client */
} PRMC_API_CREATE_SESSION_RESPONSE;

typedef struct _prmc_api_release_session_response
{
  /* To be implemented later */
} PRMC_API_RELEASE_SESSION_RESPONSE;

typedef struct _prmc_api_modify_session_response
{
  /* To be implemented later */
} PRMC_API_MODIFY_SESSION_RESPONSE;

typedef struct _prmc_api_get_session_response
{
  /* To be implemented later */
} PRMC_API_GET_SESSION_RESPONSE;

typedef struct _prmc_api_keep_alive_session_response
{
  /* To be implemented later */
} PRMC_API_KEEP_ALIVE_RESPONSE;

typedef enum _prmc_api_request_type
{
    PRMC_API_REQUEST_TYPE_START,
    PRMC_API_REQUEST_TYPE_CREATE_SESSION,
    PRMC_API_REQUEST_TYPE_KEEP_ALIVE,
    PRMC_API_REQUEST_TYPE_MODIFY_SESSION,
    PRMC_API_REQUEST_TYPE_GET_SESSION,
    PRMC_API_REQUEST_TYPE_RELEASE_SESSION,
    PRMC_API_REQUEST_TYPE_END,
} PRMC_API_REQUEST_TYPE;

typedef enum _prmc_api_config_param_type
{
    PRMC_API_CONFIG_PARAM_TYPE_START,
    PRMC_API_CONFIG_PARAM_TYPE_SERVER_URL,
    PRMC_API_CONFIG_PARAM_TYPE_ADD_INFO,
    PRMC_API_CONFIG_PARAM_TYPE_HH_ID,
    PRMC_API_CONFIG_PARAM_TYPE_NUMBER_OF_RETRY,
    PRMC_API_CONFIG_PARAM_TYPE_TIME_OUT,
    PRMC_API_CONFIG_PARAM_TYPE_LAST
} PRMC_API_CONFIG_PARAM_TYPE;

typedef struct _prmc_api_config_params
{
  PRMC_API_CONFIG_PARAM_TYPE config_type;
  union params
  {
      char      *server_url;
      char      *additional_info;
      char       *hh_id;
      uint32_t   no_of_retry;
      uint32_t   time_out;
  } params;
} PRMC_API_CONFIG_PARAMS;

typedef struct _prmc_api_config_info
{
    uint32_t num_of_configs;
    PRMC_API_CONFIG_PARAMS *config_params;
} PRMC_API_CONFIG_INFO;

typedef struct _prmc_api_request_parameters
{
    PRMC_API_REQUEST_TYPE request_type;
    union request
    {
        PRMC_API_CREATE_SESSION_PARAMS  *create_session_params;
        PRMC_API_RELEASE_SESSION_PARAMS *release_session_params;
        PRMC_API_KEEP_ALIVE_PARAMS      *keep_alive_params;
        PRMC_API_GET_SESSION_PARAMS     *get_session_params;
        PRMC_API_MODIFY_SESSION_PARAMS  *modify_session_params;
    } request;
} PRMC_API_REQUEST_PARAMETERS;

typedef struct _prmc_api_response
{
    PRMC_API_STATUS         status;
    PRMC_API_REQUEST_HANDLE request_handle;
    PRMC_API_USER_TAG       user_tag;
    PRMC_API_REQUEST_TYPE   request_type;
    union response
    {
        PRMC_API_CREATE_SESSION_PARAMS    *create_session_response;
        PRMC_API_RELEASE_SESSION_RESPONSE *release_session_response;
        PRMC_API_KEEP_ALIVE_RESPONSE      *keep_alive_response;
        PRMC_API_GET_SESSION_RESPONSE     *get_session_response;
        PRMC_API_MODIFY_SESSION_RESPONSE  *modify_session_respnse;
    } response;
} PRMC_API_RESPONSE;

typedef PRMC_API_STATUS (*PRMC_API_RESPONSE_CALLBACK) (PRMC_API_RESPONSE *response);

/* Public Interfaces */
/* Set the configurations in the PRMC client context */
/* Setting of parameters shall be protected under mutex because we will be reading the same inside perform request in the caller context to verify 
   whether server configuration is set or not with PRMC */
PRMC_API_STATUS PRMC_API_SetConfigInfo(PRMC_API_CONFIG_INFO *config_info);

/* Initialize PRMC, if not initialized otherwise increment the intilization count */
PRMC_API_STATUS PRMC_API_Init(void);

/* Generate request handle, create request URI, create JSON request body in caller context and send the request in PRMC task context */
PRMC_API_STATUS PRMC_API_PerformRequest( PRMC_API_REQUEST_PARAMETERS *request_params,  PRMC_API_USER_TAG user_tag,
                                         PRMC_API_RESPONSE_CALLBACK response_callback, PRMC_API_REQUEST_HANDLE *request_handle );
/* Destory the specified request */
/* If the request is in response parsing state, then PRMC will invoke the response callback and will destroy the request later */
PRMC_API_STATUS PRMC_API_DestroyRequest(PRMC_API_REQUEST_HANDLE request_handle);

/* De-Initialize PRMC, if initialization count is 0 */
PRMC_API_STATUS PRMC_API_Terminate(void);
#endif
#endif /* _PRMC_API_H_ */
