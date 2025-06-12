#ifndef _MDRM_API_H_
#define _MDRM_API_H_

#include "apiplay.h"

#ifndef ENABLE_ABR_SESSION_MANAGEMENT
#define MDRM_API_INVALID_REQUEST_HANDLE (0)

/* In case of Provisioning error response, the error code from MDRM will be in the form of "error:http_code"
 * and hence the MAX_ERROR_STR_LEN is defined to be 12 where the max of http_code will be 65535 for internal errors
 */
#define MAX_ERROR_STR_LEN   (12)

typedef uint32_t MDRM_API_REQUEST_HANDLE;
typedef uintptr_t MDRM_API_USER_TAG;

typedef enum _mdrm_api_status
{
    MDRM_API_STATUS_OK,
    MDRM_API_STATUS_NOT_OK,
    MDRM_API_STATUS_INVALID_PARAMETER,
    MDRM_API_STATUS_UNINTIALIZED,
    MDRM_API_STATUS_SERVER_CONFIG_NOT_AVAILABLE,
    MDRM_API_STATUS_MEMORY_NOT_AVAILABLE,
    MDRM_API_STATUS_BAD_REQUEST,
    MDRM_API_STATUS_UNAUTHORIZED,
    MDRM_API_STATUS_FORBIDDEN,
    MDRM_API_STATUS_NOT_FOUND,
    MDRM_API_STATUS_METHOD_NOT_ALLOWED,
    MDRM_API_STATUS_NOT_ACCEPTABLE,
    MDRM_API_STATUS_SERVER_TIMEOUT,
    MDRM_API_STATUS_UNSUPPORTED_MEDIA_TYPE,
    MDRM_API_STATUS_SERVER_BUSY,
    MDRM_API_STATUS_REQUEST_TIMEOUT,
    MDRM_API_STATUS_INTERNAL_SERVER_ERROR
} MDRM_API_STATUS;

typedef enum _MDRM_API_HTTP_STATUS
{
    MDRM_HTTP_STATUS_TIMEOUT = 0,
    MDRM_HTTP_STATUS_OK = 200,
    MDRM_HTTP_STATUS_BAD_REQUEST = 400,
    MDRM_HTTP_STATUS_UNAUTHORIZED = 401,
    MDRM_HTTP_STATUS_FORBIDDEN = 403,
    MDRM_HTTP_STATUS_NOT_FOUND = 404,
    MDRM_HTTP_STATUS_METHOD_NOT_ALLOWED = 405,
    MDRM_HTTP_STATUS_NOT_ACCEPTABLE = 406,
    MDRM_HTTP_STATUS_SERVER_TIMEOUT = 408,
    MDRM_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE = 415,
    MDRM_HTTP_STATUS_INTERAL_SERVER_ERROR = 500,
    MDRM_HTTP_CODE_SERVER_BUSY = 503,
    MDRM_HTTP_CODE_UNKNOWN_ERROR = 65534,
    MDRM_HTTP_CODE_INTERNAL_ERROR = 65535
} MDRM_API_HTTP_STATUS;

typedef enum _mdrm_api_content_type
{
    MDRM_API_CONTENT_TYPE_START,
    MDRM_API_CONTENT_TYPE_VOD,
    MDRM_API_CONTENT_TYPE_LINEAR,
    MDRM_API_CONTENT_TYPE_CDVR,
    MDRM_API_CONTENT_TYPE_END,
} MDRM_API_CONTENT_TYPE;

typedef enum _mdrm_api_content_id_type
{
    MDRM_API_CONTENT_ID_TYPE_START,
    MDRM_API_CONTENT_ID_TYPE_URL,
    MDRM_API_CONTENT_ID_TYPE_CONTENT_ID,
    MDRM_API_CONTENT_ID_TYPE_RECORDING_ID,
    MDRM_API_CONTENT_ID_TYPE_OFFER_ID,
    MDRM_API_CONTENT_ID_TYPE_ADI_1_1,
    MDRM_API_CONTENT_ID_TYPE_END,
} MDRM_API_CONTENT_ID_TYPE;

typedef enum _mdrm_api_request_resp_param_type
{
    MDRM_API_PARAM_TYPE_START,
    MDRM_API_PARAM_TYPE_S_CONTENT_ID,
    MDRM_API_PARAM_TYPE_S_ERROR_TEXT,
    MDRM_API_PARAM_TYPE_I_CONTENT_TYPE,
    MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN,
    MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE,
    MDRM_API_PARAM_TYPE_S_LICENSE_DATA,
    MDRM_API_PARAM_TYPE_S_LICENSE_EXPIRY,
    MDRM_API_PARAM_TYPE_S_IDENTITY_COOKIE,
    MDRM_API_PARAM_TYPE_S_ID_COOKIE_EXPIRATION,
    MDRM_API_PARAM_TYPE_S_DOMAIN_ID,
    MDRM_API_PARAM_TYPE_S_DEVICE_ID,
    MDRM_API_PARAM_TYPE_S_HOUSEHOLD_REF,
    MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA,
    MDRM_API_PARAM_TYPE_S_PROVISIONING_KIND,
    MDRM_API_PARAM_TYPE_S_PROVISIONING_CERT,
    MDRM_API_PARAM_TYPE_S_SERVICE_CERTIFICATE,
    MDRM_API_PARAM_TYPE_S_KEY_DOWNLOAD,
    MDRM_API_PARAM_TYPE_S_DOWNLOADED_KEY,
    MDRM_API_PARAM_TYPE_END
} MDRM_API_REQ_RESP_PARAM_TYPE;


typedef struct _mdrm_api_request_resp_params
{
    MDRM_API_REQ_RESP_PARAM_TYPE param_type;
    uint32_t payload_length;
    union param
    {
        char *error_text;
        char *content_id;
        char *authorizationToken;
        char *licenseChallenge;
        char *licenseData;
        char *licenseExpiry;
        char *identityCookie;
        char *idCookieExpiration;
        char *domainID;
        char *deviceID;
        char *householdRef;
        char *provisioningRequestData;
        char *provisionDataType;
        char *provisionCertData;
        char *provisionResponseData;
        uint32_t License_content_type;
        char *serviceCertificateData;
        char *keyUri;
        char *keyResponse;
    } param;
} MDRM_API_REQ_RESP_PARAM;


typedef struct _mdrm_api_license_params
{
    uint32_t number_of_params;
    MDRM_API_REQ_RESP_PARAM *params;
} MDRM_API_LICENSE_PARAMS;

typedef struct _mdrm_api_provisioning_params
{
    uint32_t number_of_params;
    MDRM_API_REQ_RESP_PARAM *params;
} MDRM_API_PROVISIONING_PARAMS;

typedef struct _mdrm_api_key_download_params_
{
    uint32_t number_of_params;
    MDRM_API_REQ_RESP_PARAM *params;
}MDRM_API_KEY_DOWNLOAD_PARAMS;

typedef struct _mdrm_api_servicecertificate_params
{
    uint32_t number_of_params;
    MDRM_API_REQ_RESP_PARAM *params;
} MDRM_API_SERIVCE_CERTIFICATE_PARAMS;

typedef enum _mdrm_api_request_type
{
    MDRM_API_REQUEST_TYPE_START,
    MDRM_API_REQUEST_TYPE_LICENSE_REQUEST,
    MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST,
    MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE,
    MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD,
    MDRM_API_REQUEST_TYPE_END
} MDRM_API_REQUEST_TYPE;

typedef enum _mdrm_api_config_param_type
{
    MDRM_API_CONFIG_PARAM_TYPE_START,
    MDRM_API_CONFIG_PARAM_TYPE_SERVER_URL,
    MDRM_API_CONFIG_PARAM_TYPE_ADD_INFO,
    MDRM_API_CONFIG_PARAM_TYPE_HH_ID,
    MDRM_API_CONFIG_PARAM_TYPE_NUMBER_OF_RETRY,
    MDRM_API_CONFIG_PARAM_TYPE_TIME_OUT,
    MDRM_API_CONFIG_PARAM_TYPE_LAST
} MDRM_API_CONFIG_PARAM_TYPE;
typedef enum _mrdrm_api_drm_content_source_type
{
    MRDRM_API_DRM_SOURCE_SYNAMEDIA = 0,
    MRDRM_API_DRM_CONTENT_SOURCE_THIRD_PARTY = 1,
}MRDRM_API_DRM_CONTENT_SOURCE_TYPE;

typedef struct _mdrm_api_config_params
{
  MDRM_API_CONFIG_PARAM_TYPE config_type;
  union params
  {
      char      *server_url;
      char      *additional_info;
      char       *hh_id;
      uint32_t   no_of_retry;
      uint32_t   time_out;
  } params;
} MDRM_API_CONFIG_PARAMS;

typedef struct _mdrm_api_config_info
{
    uint32_t num_of_configs;
    MDRM_API_CONFIG_PARAMS *config_params;
} MDRM_API_CONFIG_INFO;

//provider specific params
typedef struct _mrdrm_api_thrid_party_license_params
{
    UBYTE *license_challenge;
    USHORT license_challenge_len;
    char *tp_cp_blob;
    uint32_t tp_cp_blob_len;
}MDRM_API_LICENSE_THIRD_PARTY_LICENSE_PARAMS;

typedef struct _mdrm_api_request_parameters
{
    MDRM_API_REQUEST_TYPE request_type;
    MRDRM_API_DRM_CONTENT_SOURCE_TYPE content_source;
    union request
    {
        MDRM_API_LICENSE_PARAMS *license_params;
        MDRM_API_PROVISIONING_PARAMS *provisionin_params;
        MDRM_API_KEY_DOWNLOAD_PARAMS *keyDownload_params;
        MDRM_API_LICENSE_THIRD_PARTY_LICENSE_PARAMS *third_party_licence_param;
    } request;
} MDRM_API_REQUEST_PARAMETERS;

typedef struct _mdrm_api_response
{
    MDRM_API_STATUS         status;
    MDRM_API_REQUEST_HANDLE request_handle;
    MDRM_API_USER_TAG       user_tag;
    MDRM_API_REQUEST_TYPE   request_type;
    union response
    {
        MDRM_API_LICENSE_PARAMS  *license_response;
        MDRM_API_PROVISIONING_PARAMS *provisionin_params;
        MDRM_API_SERIVCE_CERTIFICATE_PARAMS *service_certificate_params;
        MDRM_API_KEY_DOWNLOAD_PARAMS *key_download_params;
    } response;
} MDRM_API_RESPONSE;

typedef MDRM_API_STATUS (*MDRM_API_RESPONSE_CALLBACK) (MDRM_API_RESPONSE *response);

/* Public Interfaces */
/* Set the configurations in the MDRM client context */
/* Setting of parameters shall be protected under mutex because we will be reading the same inside perform request in the caller context to verify 
   whether server configuration is set or not with MDRM */
MDRM_API_STATUS MDRM_API_SetConfigInfo(MDRM_API_CONFIG_INFO *config_info);

/* Initialize MDRM, if not initialized otherwise increment the intilization count */
MDRM_API_STATUS MDRM_API_Init(void);

/* Generate request handle, create request URI, create JSON request body in caller context and send the request in MDRM task context */
MDRM_API_STATUS MDRM_API_PerformRequest( MDRM_API_REQUEST_PARAMETERS *request_params,  MDRM_API_USER_TAG user_tag,
                                         MDRM_API_RESPONSE_CALLBACK response_callback, MDRM_API_REQUEST_HANDLE *request_handle );
/* Destory the specified request */
/* If the request is in response parsing state, then MDRM will invoke the response callback and will destroy the request later */
MDRM_API_STATUS MDRM_API_DestroyRequest(MDRM_API_REQUEST_HANDLE request_handle);

/* Parses the Thirty Party Play response for headers, DRM blob etc */
MDRM_API_STATUS MDRM_API_TP_ParsePlayResponse(char* tp_cp_blob, uint32_t tp_cp_blob_len,PLAYER_PARAMETER_TP_PLAY_RESPONSE *play_response);

/* convert the MDRM status to HTTP code */
MDRM_API_HTTP_STATUS MDRM_API_MapMDRMResponseCodeToHTTPCode(MDRM_API_STATUS http_code);

/* De-Initialize MDRM, if initialization count is 0 */
MDRM_API_STATUS MDRM_API_Terminate(void);
#endif
#endif /* _MDRM_API_H_ */
