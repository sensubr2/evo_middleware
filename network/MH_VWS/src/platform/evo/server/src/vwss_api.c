/*
   Copyright(c) 2021  : Synamedia Limited

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Synamedia and may not be used except in accordance with the terms
   of the licence that you have entered into with Synamedia.
   Use of this material without an express licence from Synamedia
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.

Scope: Implementation of Videoscape Web Service Server API
======

History
========

+----------+-------------+---------------------------------------------------------+
|  Author  |   Date      |  Comments                                               |
+----------+-------------+---------------------------------------------------------+
| Y. CHEN  | 14/02/2013  | CQ xxxxxx : Creation                                    |
+----------+-------------+---------------------------------------------------------+

*/

/*########################## INCLUDE ######################*/
#include <string.h>
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>
#include "ctype.h"

#include "systemutil_json.h"

#include "vwss_api.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#ifdef EVO_STACK
#include <stdint.h>
#include "systemtime.h"
#endif
#include "vwss_req_types.h"
#include "vwss_itc_types.h"
#include "vwss_thr_server.h"
#include "vwss_common.h"
#include "vws_mem.h"
#include "ctype.h"
#include "vws_json.h"
#include "vws_init_helper.h"
#include "vws_context.h"

#include "systemutil_json.h"
#include "vwss_conv.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_peripherals.h"

#include "vws_common.h"
#include "vwss_server.h"
#include "vws_util.h"

#ifdef DPA_OLD
#include "dpa_private.h"
#include "dpa.h"
#endif
#include "dpa_json.h"
#include "vwss_sp.h"
#include "vwss_sp_jspa.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#ifdef  ENABLE_REF_API_SUPPORT
#include "vws_ref_error.h"
#endif

/*########################## TYPES ########################*/

/*########################## MACROS #######################*/

#define VWS_HTTP_MAX_PATH_LENGTH                (256)

#define VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH   100
#define VWSS_RESTFUL_MAX_PARAMETER_VALUE_LENGTH  100

#define VWSS_GET_SERVICE_REQUEST_CMD_PREFIX "/cmdc/services"
#define VWSS_GET_SCHEDULE_REQUEST_CMD_PREFIX "/cmdc/services/schedule/"
#define VWSS_GET_CONTENT_REQUEST_CMD_PREFIX "/cmdc/content"
#define VWSS_UPM_CMD_PREFIX                     "/upm"
#define VWSS_UPM_CONFIG_CMD_PREFIX                     "/upm/configuration"
#define VWSS_REF_CONFIG_CMD_PREFIX                     "/configuration"
#define VWSS_PPS_COMMAND_PREFIX                 "/pps/households"
#define VWSS_PPS_FETCH_PVR_INFO                 "/catalog/pvr"
#define VWSS_RECOMMEND_COMMAND_PREFIX        "/cmdc/recommend/"
#define VWSS_HEP_CMD_PREFIX                   "/hep"
#define VWSS_FAVORITECHANNELSURL     "favoriteChannelsUrl"
#define VWSS_FAVORITECHANNELS        "favoriteChannels"
#define VWSS_LOCKEDCHANNELS          "lockedChannels"
#define VWSS_WISHLISTS               "namedReplayList"
#define VWSS_APPLICATIONS            "/agg/library/applications"
#define VWSS_CCS_COMMAND_PREFIX      "/ccs/devices"
#define VWSS_TMS_COMMAND_PREFIX      "/tms"
#define VWSS_CMAF_COMMAND_PREFIX     "/cmaf/services"
#define VWSS_CMAF_1_0_COMMAND_PREFIX  "/cmaf"
#define VWSS_DEVICES_COMMAND_PREFIX             "/devices"
#define VWSS_DEVICES_COMMAND_PREFIX_LEN         (8)

#ifdef  ENABLE_REF_API_SUPPORT
#define VWSS_REF_LIB_COMMAND_PREFIX                 "/agg/library/"
#define VWSS_REF_LIB_COMMAND_PREFIX_LEN             (13)
#define VWSS_REF_DEVICES_COMMAND_PREFIX             "/devices"
#define VWSS_REF_DEVICES_COMMAND_PREFIX_LEN         (8)
#define VWSS_REF_HOUSEHOLD_COMMAND_PREFIX           "/household"
#define VWSS_REF_HOUSEHOLD_COMMAND_PREFIX_LEN       (10)
#define VWSS_REF_CHANNELS_CMD_PREFIX                "/channels"
#define VWSS_REF_CHANNELS_CMD_PREFIX_LEN            (9)
#define VWSS_REF_USER_PROFILES_COMMAND_PREFIX       "/userProfiles"
#define VWSS_REF_USER_PROFILES_COMMAND_PREFIX_LEN   (13)
#define VWS_REF_CONTENT_INSTANCES                   "/contentInstances"
#define VWS_REF_CONTENT_INSTANCES_LEN               (17)
#define VWSS_REF_CONTENT_COMMAND_PREFIX              "/agg/content"
#define VWSS_REF_CONTENT_COMMAND_PREFIX_LEN          (12)
#define VWSS_REF_TEST_COMMAND_PREFIX                 "/test"
#define VWSS_REF_TEST_COMMAND_PREFIX_LEN             (5)
#define VWSS_REF_MIDDLEWARE_COMMAND_PREFIX           "/middleware"
#define VWSS_REF_MIDDLEWARE_COMMAND_PREFIX_LEN       (11)
#define VWSS_REF_CATEGORIES_COMMAND_PREFIX           "/categories"
#define VWSS_REF_CATEGORIES_COMMAND_PREFIX_LEN       (11)


#ifdef ENABLE_VWSS_ADS_SUPPORT
#define VWSS_REF_ADS_COMMAND_PREFIX              "/adZones"
#define VWSS_REF_ADS_COMMAND_PREFIX_LEN          (8)
#endif /*ENABLE_VWSS_ADS_SUPPORT*/

#ifdef ENABLE_INFINITE_UX_SUPPORT
#define VWSS_REF_MHC_BOOK_INFO_COMMAND_PREFIX          "/mhc/bookingInfo"
#define VWSS_REF_MHC_BOOK_INFO_COMMAND_PREFIX_LEN      (16)

#define VWSS_REF_MW_BOOKING_INFO_LIST_ENDPOINT_PREFIX          "/middleware/bookingsInfoList"
#define VWSS_REF_MW_BOOKING_INFO_LIST_ENDPOINT_PREFIX_LEN      (28)

#define VWSS_REF_MW_CHANNELS_ENDPOINT_PREFIX          "/middleware/channels"
#define VWSS_REF_MW_CHANNELS_ENDPOINT_PREFIX_LEN      (20)

#define VWSS_REF_MW_EVENT_INFO_ENDPOINT_PREFIX          "/middleware/eventInfo"
#define VWSS_REF_MW_EVENT_INFO_ENDPOINT_PREFIX_LEN      (21)

#define VWSS_REF_MW_CONNECTED_LOCKED_ENDPOINT_PREFIX          "/middleware/connectedLockedChannels"
#define VWSS_REF_MW_CONNECTED_LOCKED_ENDPOINT_PREFIX_LEN      (35)

#endif /* ENABLE_INFINITE_UX_SUPPORT */

#ifdef FEATURE_PRIVATE_REF_API
#define VWSS_REF_PRIVATE_COMMAND_PREFIX             "/private"
#define VWSS_REF_PRIVATE_COMMAND_PREFIX_LEN         (8)
#endif /* FEATURE_PRIVATE_REF_API */

#define MAX_ERROR_ID_LENGTH             (128)
#define MAX_ERROR_TEXT_LENGTH           (256)
#define MAX_JSON_RESPONSE_TEXT_LEN      (512)
#endif


#define VWSS_KEYWORD_MIDDLEWARE             "middleware"
#define VWSS_KEYWORD_MIDDLEWARE_LEN         (10)
#define VWSS_KEYWORD_DIAGNOSTICS            "diagnostics"
#define VWSS_KEYWORD_DIAGNOSTICS_LEN        (11)
#define VWSS_KEYWORD_BOOKINGINFOLIST        "bookingsInfoList"
#define VWSS_KEYWORD_BOOKINGINFOLIST_LEN    (16)
#define VWSS_KEYWORD_CHANNELS               "channels"
#define VWSS_KEYWORD_CHANNELS_LEN           (8)
#define VWSS_KEYWORD_EVENT_INFO             "eventInfo"
#define VWSS_KEYWORD_EVENT_INFO_LEN         (9)
#define VWSS_KEYWORD_CONNECTED_LOCKED       "connectedLockedChannels"
#define VWSS_KEYWORD_CONNECTED_LOCKED_LEN   (23)


#define SEPERATOR_SLASH     '/'

#if defined (ENABLE_REF_API_SUPPORT) && defined (ENABLE_CMAF_2_0)

typedef struct _uri_dictionnary {
    // begin portion of the uri we are interested in
    char* uri;
    // is-ServiceProvider boolean value
    BOOLEAN isSp;
}uri_dictionnary;

static uri_dictionnary dictionnary[] = \
{ \
        {VWSS_APPLICATIONS, TRUE} \
};
#endif
#ifdef ENABLE_REF_API_SUPPORT

static BOOLEAN control_request_block = FALSE; /* this is used to block any request while processing disk format/factory reset */
#endif
/*#################### GLOBAL VARIABLES ##################*/
const char searchCriterionNameValueSeparator = '~';

/*#################### INTERNAL FUNCTIONS ##################*/
static void initialiseVwssRequest(VWSS_Request_t *vwss_request);
static SYSTEM_STATUS VWSS_Parse_Request_Parameter(VWSS_Request_t *vwss_request,
        const char *query, uint32_t queryLength);
static SYSTEM_STATUS parse_schedule_window(const char * window_parameters, double * win_start, double * win_end);

static SYSTEM_STATUS VWSS_ProcessDPRequest(DPA_JSON_REQUEST_PARAMS *vwss_request_params);
static BOOLEAN IsDataProviderReq(const char* path, uint32_t pathLength);
static BOOLEAN IsMiddlewareApiDpRequest(const char* path, uint32_t pathLength);
static SYSTEM_STATUS GetHTTPMethodCode(const char* method, VWSS_HTTP_METHOD *http_code);
#if defined (ENABLE_REF_API_SUPPORT) && defined (ENABLE_CMAF_2_0)
static BOOLEAN IsServiceProviderReq(const char* path, uint32_t pathLength);
#endif
static SYSTEM_STATUS HandleRequest(BOOLEAN isDpRequest, const char* method,
        const char* path, uint32_t pathLength,
        const char* query, uint32_t queryLength,
        const char* payload, uint32_t payloadLength,
        VWSS_API_restfulResponseCallback respCb, void *userData);

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

static regex_t f_pps_root;
static bool f_uhe_roots_initialized = false;

/*########################## PUBLIC FUNCTIONS ###################*/

/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises Videoscape Web Service Server API.
  This function must be called once only during initialisation.

  @retval VWS_STATUS_OK if the call is successful.
  @retval VWS_STATUS_ERROR if an error occurred during Videoscape Web Service
  Server API initialisation.
  */
SYSTEM_STATUS VWSS_API_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char regex_errbuf[1000];
    int regex_err;

    const char *pps_root = "^/pps/households/[^/]*/";

    VWSS_DECLARE_FN();

    regex_err = regcomp(&f_pps_root, pps_root, REG_EXTENDED);
    if (regex_err)
    {
        regerror(regex_err, &f_pps_root, regex_errbuf, sizeof(regex_errbuf));
        VWSS_LOG_ERROR(("Error compile regular expression %s, error code %u, error msg %s",
                    pps_root, regex_err, regex_errbuf));
    }

    f_uhe_roots_initialized = true;

    VWSS_SP_Init( );

    return status;
}

/* ---------------------------------------------------------------------------------- */
/** -------------------------------------------------------------------------------- **/
/**  @brief terminates Videoscape Web Service Server API
  This function must be called when terminatinf the component.

  @retval VWSS_API_STATUS_OK if the call is successful.
  @retval VWSS_API_STATUS_ERROR if an error occurred during VWS server API end phase.
  */
SYSTEM_STATUS VWSS_API_Terminate(void)
{
    SYSTEM_STATUS status      = VWSS_API_STATUS_OK;
    VWSS_DECLARE_FN();

    regfree(&f_pps_root);
    f_uhe_roots_initialized = false;

    return status;
}
#ifdef ENABLE_REF_API_SUPPORT
void VWSS_API_Enable_RequestsBlock()
{
    VWSS_DECLARE_FN();
    control_request_block = TRUE;
}
void VWSS_API_Disable_RequestsBlock()
{
    VWSS_DECLARE_FN();
    control_request_block = FALSE;
}
BOOLEAN VWSS_API_Get_State_requestsBlock()
{
    VWSS_DECLARE_FN();
    return control_request_block;
}
#endif
static SYSTEM_STATUS parse_schedule_window(const char * window_parameters, double * win_start, double * win_end)
{
    double window_start=0, window_end=0;
    char    *end_ptr;
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    window_start = strtod(window_parameters,&end_ptr);
    if(window_parameters == end_ptr)
    {
        VWSS_LOG_INFO(("invalid window start value in path %s", window_parameters));
        status = VWS_STATUS_FAILED;
    }

    if (status == VWS_STATUS_OK)
    {
        window_parameters = end_ptr + 1;
        window_end = strtod(window_parameters,&end_ptr);
        if(window_parameters == end_ptr)
        {
            VWSS_LOG_INFO(("invalid window end value in path %s", window_parameters));
            status = VWS_STATUS_FAILED;
        }
        else
        {
            *win_start = window_start;
            *win_end = window_end;
        }
    }
    return status;
}

#ifdef ENABLE_REF_API_SUPPORT

static SYSTEM_STATUS GetHTTPMethodCode(const char* method, VWSS_HTTP_METHOD *http_code)
{
    SYSTEM_STATUS status      = VWSS_API_STATUS_OK;

#ifdef ENABLE_SAFEC_LIB_SUPPORT

    int ret_strcmp = 0;
    if ((strcasecmp_s((const char *)HTTP_REQ_POST, strnlen_s(HTTP_REQ_POST, VWS_TEMP_STRING_LENGTH_16B),
            method, &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *http_code = HTTP_POST;
    }
    else if ((strcasecmp_s((const char *)HTTP_REQ_PUT, strnlen_s(HTTP_REQ_PUT, VWS_TEMP_STRING_LENGTH_16B),
            method, &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *http_code = HTTP_PUT;
    }
    else if ((strcasecmp_s((const char *)HTTP_REQ_GET,strnlen_s(HTTP_REQ_GET, VWS_TEMP_STRING_LENGTH_16B),
            method, &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *http_code = HTTP_GET;
    }
    else if ((strcasecmp_s((const char *)HTTP_REQ_DELETE, strnlen_s(HTTP_REQ_DELETE, VWS_TEMP_STRING_LENGTH_16B),
            method, &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *http_code = HTTP_DELETE;
    }
    else if ((strcasecmp_s((const char *)HTTP_REQ_PATCH, strnlen_s(HTTP_REQ_PATCH, VWS_TEMP_STRING_LENGTH_16B),
            method, &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *http_code = HTTP_PATCH;
    }
    else
    {
        *http_code = HTTP_UNDEF;
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

#else

    if (strcmpi((const char *)HTTP_REQ_POST, method) == 0)
    {
        *http_code = HTTP_POST;
    }
    else if (strcmpi((const char *)HTTP_REQ_PUT, method) == 0)
    {
        *http_code = HTTP_PUT;
    }
    else if (strcmpi((const char *)HTTP_REQ_GET, method) == 0)
    {
        *http_code = HTTP_GET;
    }
    else if (strcmpi((const char *)HTTP_REQ_DELETE, method) == 0)
    {
        *http_code = HTTP_DELETE;
    }
    else if (strcmpi((const char *)HTTP_REQ_PATCH, method) == 0)
    {
        *http_code = HTTP_PATCH;
    }
    else
    {
        *http_code = HTTP_UNDEF;
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
#endif
    return status;

}
#endif

static SYSTEM_STATUS HandleRequest(BOOLEAN isDpRequest, const char* method,
        const char* path, uint32_t pathLength,
        const char* query, uint32_t queryLength,
        const char* payload, uint32_t payloadLength,
        VWSS_API_restfulResponseCallback respCb, void *userData)
{
    VWSS_SP_REQUEST_PARAMS *sp_request_params = NULL;
    DPA_JSON_REQUEST_PARAMS *dp_request_params = NULL;
    void *dp_or_sp_request = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_HTTP_METHOD http_method_code;

    VWSS_LOG_FN_ENTRY();

    if ((isDpRequest == TRUE) && NULL == (dp_request_params =
            VWS_alloc(sizeof(DPA_JSON_REQUEST_PARAMS))))
    {
        VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: DP Malloc failed.."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if ((isDpRequest == FALSE) && NULL == (sp_request_params =
            VWS_alloc(sizeof(VWSS_SP_REQUEST_PARAMS))))
    {
        VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: SP Malloc failed.."));
        status = VWSS_API_STATUS_ERROR;
    }

    if(status == VWSS_API_STATUS_OK)
    {
        dp_or_sp_request = (isDpRequest == TRUE)?
            ((void *)dp_request_params):((void*)sp_request_params);

#ifdef ENABLE_REF_API_SUPPORT
        if (VWSS_API_STATUS_OK == GetHTTPMethodCode(method, &http_method_code))
        {
            (isDpRequest) ? (dp_request_params->method_code = http_method_code):
                (sp_request_params->method_code = http_method_code);
        }
        else
        {
            VWSS_LOG_ERROR(("HTTP METHOD CODE IS INVALID"));
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
            if (!SYSTEM_STATUS_IS_OK(VWS_free(dp_or_sp_request)))
            {
                VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                    "VWS_free failed 0x%x", status));
            }
            else
            {
                dp_or_sp_request = NULL;
                dp_request_params = NULL;
                sp_request_params = NULL;
            }

            return status;
        }
#endif

        if(isDpRequest == FALSE)
        {
            strcpy((char *)sp_request_params->method, method);
            sp_request_params->path = (uint8_t *)path;
            sp_request_params->path_length = pathLength;
            sp_request_params->query = (uint8_t *)query;
            sp_request_params->query_length= queryLength;
            sp_request_params->payload = (uint8_t *)payload;
            sp_request_params->payload_length = payloadLength;
            sp_request_params->response_callback = respCb;
            sp_request_params->user_data = userData;

            status = VWSS_SP_ExecuteRequest(sp_request_params);
        }
        else
        {
            strcpy((char *)dp_request_params->method , method);
            dp_request_params->path = (uint8_t *)path;
            dp_request_params->path_length = pathLength;
            dp_request_params->query = (uint8_t *)query;
            dp_request_params->query_length= queryLength;
            dp_request_params->payload = (uint8_t *)payload;
            dp_request_params->payload_length = payloadLength;
            dp_request_params->response_callback = respCb;
            dp_request_params->user_data = userData;

            status = VWSS_ProcessDPRequest(dp_request_params);
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            if (!SYSTEM_STATUS_IS_OK(VWS_free(dp_or_sp_request)))
            {
                VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                    "VWS_free failed 0x%x", status));
            }
            else
            {
                dp_or_sp_request = NULL;
                dp_request_params = NULL;
                sp_request_params = NULL;
            }
        }

    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/** -------------------------------------------------------------------------------- **/
/** @brief Process restful request asynchronously */
SYSTEM_STATUS VWSS_API_processRestfulRequestAsync(const char* vws_ip, uint32_t vws_port,
        const char* method,
        const char* path, uint32_t pathLength,
        const char* query, uint32_t queryLength,
        const char* payload, uint32_t payloadLength,
        const char* uri, uint32_t uri_len,
        VWSS_API_restfulResponseCallback respCb, void *userData,
        VWS_HTTP_Content_Type_e accept_type,
        VWS_HTTP_Content_Type_e content_type )
{
    VWSS_SP_REQUEST_PARAMS *sp_request_params = NULL;
    DPA_JSON_REQUEST_PARAMS *dp_request_params = NULL;
    SYSTEM_STATUS status      = VWSS_API_STATUS_ERROR;
    BOOLEAN isDp = TRUE;
    VWSS_HTTP_METHOD http_method_code;
    int str_operation_ret_status  = 0;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("VWSS_API_processRestfulRequestAsync(%s, %s, %s, %s)", method, path, query, payload));


#ifdef ENABLE_REF_API_SUPPORT
    if(VWSS_API_Get_State_requestsBlock() == FALSE)
    {
#endif
#ifndef FEATURE_LEGACY_VSOAPI_SUPPORT
    if ((strcmp(method, "POST") == 0)
        || (strcmp(method, "PUT") == 0)
        || (strcmp(method, "DELETE") == 0)
        || (strcmp(method, "PATCH") == 0)
        || IS_STARTS_WITH(path, VWSS_JSPA_CMD_PREFIX))
 #else
    if (IS_STARTS_WITH(path, VWSS_JSPA_CMD_PREFIX))
 #endif
    {
#ifdef ENABLE_INFINITE_UX_SUPPORT

        if (ERR_IS_OK(strncmp_s(VWSS_REF_MIDDLEWARE_COMMAND_PREFIX,
            VWSS_REF_MIDDLEWARE_COMMAND_PREFIX_LEN, (const char*)path,
            VWSS_REF_MIDDLEWARE_COMMAND_PREFIX_LEN,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            isDp = IsMiddlewareApiDpRequest(path, pathLength);
        }
        else
#endif
        {
            isDp = FALSE;
        }

        status = HandleRequest(isDp, method, path, pathLength,
                query, queryLength, payload, payloadLength, respCb, userData);

    }
#ifdef FEATURE_LEGACY_VSOAPI_SUPPORT
   else if ((strcmp(method, "POST") == 0)|| (strcmp(method, "PUT") == 0)|| (strcmp(method, "DELETE") == 0)|| (strcmp(method, "GET") == 0))
#else
    else if (strcmp(method, "GET") == 0)
#endif
     {
        if (strncmp(path, VWSS_UPM_CMD_PREFIX,
                    strlen(VWSS_UPM_CMD_PREFIX)) == 0)
        {
             isDp = IsDataProviderReq(path, pathLength);
        }
        else if (strncmp(path, VWSS_CCS_COMMAND_PREFIX,
                   strlen(VWSS_CCS_COMMAND_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if (strncmp(path, VWSS_CMAF_COMMAND_PREFIX,
                   strlen(VWSS_CMAF_COMMAND_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if (strncmp(path, VWSS_UPM_CONFIG_CMD_PREFIX,
                   strlen(VWSS_UPM_CONFIG_CMD_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if (strncmp(path, VWSS_REF_CONFIG_CMD_PREFIX,
                   strlen(VWSS_REF_CONFIG_CMD_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if (strncmp(path, VWSS_TMS_COMMAND_PREFIX,
                   strlen(VWSS_TMS_COMMAND_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if (strncmp(path, VWSS_CMAF_1_0_COMMAND_PREFIX,
                   strlen(VWSS_CMAF_1_0_COMMAND_PREFIX)) == 0)
        {
             isDp = FALSE;
        }
        else if ((strncmp(path, VWSS_PPS_COMMAND_PREFIX,
               strlen(VWSS_PPS_COMMAND_PREFIX)) == 0) &&
               (strstr(path, VWSS_PPS_FETCH_PVR_INFO)))
        {
             isDp = FALSE;
        }

#ifdef ENABLE_REF_API_SUPPORT
        else if (ERR_IS_OK(strncmp_s(path,pathLength,VWSS_REF_DEVICES_COMMAND_PREFIX,VWSS_REF_DEVICES_COMMAND_PREFIX_LEN,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            isDp = FALSE;
        }
        else if (ERR_IS_OK(strncmp_s(path,pathLength,VWSS_SP_REQUEST_APPSRV_PATH,VWSS_SP_REQUEST_APPSRV_PATH_LEN,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            isDp = FALSE;
        }
#ifdef FEATURE_ENABLE_REF_QUERY_BASED_COMPONENT_TESTING
        else if (ERR_IS_OK(strncmp_s(path,pathLength,VWSS_REF_TEST_COMMAND_PREFIX,VWSS_REF_TEST_COMMAND_PREFIX_LEN,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            isDp = FALSE;
        }
#endif
#ifdef FEATURE_PRIVATE_REF_API
        else if (ERR_IS_OK(strncmp_s(path,pathLength,VWSS_REF_PRIVATE_COMMAND_PREFIX,VWSS_REF_PRIVATE_COMMAND_PREFIX_LEN,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            isDp = FALSE;
        }
#endif /* FEATURE_PRIVATE_REF_API */
#else
        else if (ERR_IS_OK(strncmp_s(path,pathLength,VWSS_DEVICES_COMMAND_PREFIX,VWSS_DEVICES_COMMAND_PREFIX_LEN,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            isDp = FALSE;
        }
#endif
#ifdef ENABLE_REF_API_SUPPORT
        else if (strncmp(path, VWSS_REF_HOUSEHOLD_COMMAND_PREFIX,
                strlen(VWSS_REF_HOUSEHOLD_COMMAND_PREFIX)) == 0)
        {
            isDp = FALSE;
        }
        else if (strncmp(path, VWSS_REF_USER_PROFILES_COMMAND_PREFIX,
                strlen(VWSS_REF_USER_PROFILES_COMMAND_PREFIX)) == 0)
        {
            isDp = IsDataProviderReq(path, pathLength);
        }
        else if (strncmp(path, VWSS_REF_MIDDLEWARE_COMMAND_PREFIX,
                strlen(VWSS_REF_MIDDLEWARE_COMMAND_PREFIX)) == 0)
        {
            isDp = IsMiddlewareApiDpRequest(path, pathLength);
        }
#ifdef ENABLE_CMAF_2_0
        else if (strncmp(path, VWSS_REF_LIB_COMMAND_PREFIX,
                strlen(VWSS_REF_LIB_COMMAND_PREFIX)) == 0)
        {
            isDp = ! IsServiceProviderReq(path, pathLength);
            VWSS_LOG_INFO(("VWSS_API_processRestfulRequestAsync: with isDp equals %d", isDp));
        }
#endif

#endif

        if(isDp)
        {
            if (NULL != (dp_request_params = VWS_alloc(sizeof(DPA_JSON_REQUEST_PARAMS))))
            {

#ifdef ENABLE_REF_API_SUPPORT
                if (VWSS_API_STATUS_OK == GetHTTPMethodCode(method, &http_method_code))
                {
                        dp_request_params->method_code = http_method_code;
                }
                else
                {
                        VWSS_LOG_ERROR(("HTTP METHOD CODE IS INVALID"));
                        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

                        if (!SYSTEM_STATUS_IS_OK(VWS_free(dp_request_params)))
                        {
                            VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                                "VWS_free failed 0x%x", status));
                        }
                        else
                        {
                            dp_request_params = NULL;
                        }

                        return status;
                }
#endif
                strcpy((char *)dp_request_params->method , method);
                dp_request_params->path = (uint8_t *)path;
                dp_request_params->path_length = pathLength;
                dp_request_params->query = (uint8_t *)query;
                dp_request_params->query_length= queryLength;
#ifdef FEATURE_LEGACY_VSOAPI_SUPPORT
                dp_request_params->payload = (uint8_t *)payload;
                dp_request_params->payload_length = payloadLength;
#endif
                dp_request_params->response_callback = respCb;
                dp_request_params->user_data = userData;

                status = VWSS_ProcessDPRequest(dp_request_params);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(dp_request_params)))
                    {
                        VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                            "VWS_free failed 0x%x", status));
                    }
                    else
                    {
                        dp_request_params = NULL;
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: Malloc failed.."));
            }
        }
        else
        {
            if (NULL != (sp_request_params = VWS_alloc(sizeof(VWSS_SP_REQUEST_PARAMS))))
            {

#ifdef ENABLE_REF_API_SUPPORT

                if (VWSS_API_STATUS_OK == GetHTTPMethodCode(method, &http_method_code))
                {
                    sp_request_params->method_code = http_method_code;
                }
                else
                {
                    VWSS_LOG_ERROR(("HTTP METHOD CODE IS INVALID"));
                    status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

                    if (!SYSTEM_STATUS_IS_OK(VWS_free(sp_request_params)))
                    {
                        VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                            "VWS_free failed 0x%x", status));
                    }
                    else
                    {
                        sp_request_params = NULL;
                    }

                    return status;
                }
#endif

                strcpy((char *)sp_request_params->method , method);
                sp_request_params->path = (uint8_t *)path;
                sp_request_params->path_length = pathLength;
                sp_request_params->query = (uint8_t *)query;
                sp_request_params->query_length= queryLength;
                sp_request_params->payload = (uint8_t *)payload;
                sp_request_params->payload_length = payloadLength;
                sp_request_params->response_callback = respCb;
                sp_request_params->user_data = userData;

                status = VWSS_SP_ExecuteRequest(sp_request_params);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(sp_request_params)))
                    {
                        VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: "\
                            "VWS_free failed 0x%x", status));
                    }
                    else
                    {
                        sp_request_params = NULL;
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("VWSS_API_processRestfulRequestAsync: Malloc failed.."));
            }
        }
    }
    else
    {
        VWSS_LOG_WARN(("VWSS_API_processRestfulRequestAsync: unknown method %s", method));

#ifdef ENABLE_REF_API_SUPPORT
        VWSS_API_REF_FormAndSendHttpResponse(&respCb, userData,
                VWSS_API_STATUS_METHOD_NOT_ALLOWED);
#endif
    }
#ifdef ENABLE_REF_API_SUPPORT
    }
    else
    {
        VWSS_LOG_WARN(("VWSS_API_processRestfulRequestAsync: requests blocked currently"));
        VWSS_API_REF_FormAndSendHttpResponse(&respCb, userData,
                VWSS_API_STATUS_SERVICE_UNAVAILABLE);
    }
#endif
    return status;
}

/** @brief processes the Data provider requests GET **/
static SYSTEM_STATUS VWSS_ProcessDPRequest(DPA_JSON_REQUEST_PARAMS *vwss_request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int ret_value = 0;

    VWSS_DECLARE_FN();

    if ((strcmp((const char*)vwss_request_params->path, (const char*)VWSS_GET_SERVICE_REQUEST_CMD_PREFIX) == 0) ||
        (strncmp((const char*)vwss_request_params->path, (const char*)VWSS_GET_SCHEDULE_REQUEST_CMD_PREFIX,
                              strlen(VWSS_GET_SCHEDULE_REQUEST_CMD_PREFIX)) == 0) ||
        (strncmp((const char*)vwss_request_params->path, (const char*)VWSS_GET_CONTENT_REQUEST_CMD_PREFIX,
                              strlen(VWSS_GET_CONTENT_REQUEST_CMD_PREFIX)) == 0) ||
        (strncmp((const char*)vwss_request_params->path, (const char*)VWSS_UPM_CMD_PREFIX,
                              strlen(VWSS_UPM_CMD_PREFIX)) == 0) ||
        (strncmp((const char*)vwss_request_params->path, (const char*)VWSS_PPS_COMMAND_PREFIX,
                              strlen(VWSS_PPS_COMMAND_PREFIX)) == 0) ||
        (strncmp((const char*)vwss_request_params->path, (const char*)VWSS_RECOMMEND_COMMAND_PREFIX,
                              strlen(VWSS_RECOMMEND_COMMAND_PREFIX)) == 0)
#ifdef ENABLE_REF_API_SUPPORT
        || (ERR_IS_OK(strncmp_s(VWSS_REF_LIB_COMMAND_PREFIX,
           VWS_HTTP_MAX_PATH_LENGTH, (const char *) vwss_request_params->path,
            VWSS_REF_LIB_COMMAND_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWSS_REF_CHANNELS_CMD_PREFIX,
            VWS_HTTP_MAX_PATH_LENGTH, (const char *) vwss_request_params->path,
            VWSS_REF_CHANNELS_CMD_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s( VWSS_REF_USER_PROFILES_COMMAND_PREFIX,
            VWS_HTTP_MAX_PATH_LENGTH, (const char *) vwss_request_params->path,
            VWSS_REF_USER_PROFILES_COMMAND_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWS_REF_CONTENT_INSTANCES,
            VWS_HTTP_MAX_PATH_LENGTH, (const char *) vwss_request_params->path,
            VWS_REF_CONTENT_INSTANCES_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strcmp_s(VWSS_REF_GRID_COMMAND_PREFIX, VWSS_REF_GRID_COMMAND_PREFIX_LEN,
            (const char*)vwss_request_params->path, (int *)&ret_value))
            && (!ret_value))
        || (ERR_IS_OK(strcmp_s(VWSS_REF_CONTENT_COMMAND_PREFIX, VWSS_REF_CONTENT_COMMAND_PREFIX_LEN,
            (const char *) vwss_request_params->path, (int *)&ret_value))
            && (!ret_value))
        || (ERR_IS_OK(strncmp_s( VWSS_REF_CATEGORIES_COMMAND_PREFIX,
            VWS_HTTP_MAX_PATH_LENGTH, (const char *) vwss_request_params->path,
            VWSS_REF_CATEGORIES_COMMAND_PREFIX_LEN, &ret_value)) && (!ret_value))
#ifdef ENABLE_VWSS_ADS_SUPPORT
        || (ERR_IS_OK(strncmp_s(VWSS_REF_ADS_COMMAND_PREFIX, VWSS_REF_ADS_COMMAND_PREFIX_LEN,
            (const char *) vwss_request_params->path, VWSS_REF_ADS_COMMAND_PREFIX_LEN, (int *)&ret_value))
            && (!ret_value))
#endif /*ENABLE_VWSS_ADS_SUPPORT*/
#ifdef ENABLE_INFINITE_UX_SUPPORT
        || (ERR_IS_OK(strncmp_s(VWSS_REF_MHC_BOOK_INFO_COMMAND_PREFIX,
            VWSS_REF_MHC_BOOK_INFO_COMMAND_PREFIX_LEN, (const char*)vwss_request_params->path,
            VWSS_REF_MHC_BOOK_INFO_COMMAND_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWSS_REF_MW_BOOKING_INFO_LIST_ENDPOINT_PREFIX,
            VWSS_REF_MW_BOOKING_INFO_LIST_ENDPOINT_PREFIX_LEN, (const char*)vwss_request_params->path,
            VWSS_REF_MW_BOOKING_INFO_LIST_ENDPOINT_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWSS_REF_MW_CHANNELS_ENDPOINT_PREFIX,
            VWSS_REF_MW_CHANNELS_ENDPOINT_PREFIX_LEN, (const char*)vwss_request_params->path,
            VWSS_REF_MW_CHANNELS_ENDPOINT_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWSS_REF_MW_EVENT_INFO_ENDPOINT_PREFIX,
            VWSS_REF_MW_EVENT_INFO_ENDPOINT_PREFIX_LEN, (const char*)vwss_request_params->path,
            VWSS_REF_MW_EVENT_INFO_ENDPOINT_PREFIX_LEN, &ret_value)) && (!ret_value))
        || (ERR_IS_OK(strncmp_s(VWSS_REF_MW_CONNECTED_LOCKED_ENDPOINT_PREFIX,
            VWSS_REF_MW_CONNECTED_LOCKED_ENDPOINT_PREFIX_LEN, (const char*)vwss_request_params->path,
            VWSS_REF_MW_CONNECTED_LOCKED_ENDPOINT_PREFIX_LEN, &ret_value)) && (!ret_value))
#endif /* ENABLE_INFINITE_UX_SUPPORT */
#endif /* ENABLE_REF_API_SUPPORT */
)
    {
        status = DPA_JSON_GetList(vwss_request_params);
    }
    else
    {
        VWSS_LOG_WARN(("VWSS_API_processRestfulRequestAsync: unknown path %s",
            vwss_request_params->path));

#ifdef ENABLE_REF_API_SUPPORT
        VWSS_API_REF_FormAndSendHttpResponse(&(vwss_request_params->response_callback),
                                               vwss_request_params->user_data,
                                               VWSS_API_STATUS_URI_UNAVAILABLE);
#endif
    }
    return status;
}

#if defined (ENABLE_REF_API_SUPPORT) && defined (ENABLE_CMAF_2_0)
/*Checks the given request is DataProvider req or ServiceProvider req*/
static BOOLEAN IsServiceProviderReq(const char* path, uint32_t pathLength)
{
    BOOLEAN status = FALSE;
    int i = 0;

    while( i < (sizeof(dictionnary) / sizeof(uri_dictionnary)) )
    {
         if(!strncmp(path, dictionnary[i].uri, strlen(dictionnary[i].uri)))
         {
             status = dictionnary[i].isSp;
             break;
         }
         i++;
    }
    return status;
}
#endif


static BOOLEAN IsMiddlewareApiDpRequest(const char* path, uint32_t pathLength)
{
    UBYTE keyword[VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH] = {0};
    USHORT count = 0;
    BOOLEAN dp_request = FALSE;
    int ret_status = 0;

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((uint8_t *)(path + count),
                                                SEPERATOR_SLASH, (VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH - 1), keyword);

         if (ERR_IS_OK(strncmp_s(VWSS_KEYWORD_MIDDLEWARE,
            VWSS_KEYWORD_MIDDLEWARE_LEN, (const char*)keyword,
            VWSS_KEYWORD_MIDDLEWARE_LEN, &ret_status)) && (!ret_status))
        {
            count += VWSS_UTIL_GetTokenFromPath((uint8_t *)(path + count),
                                                    SEPERATOR_SLASH, (VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH - 1), keyword);

            if (ERR_IS_OK(strncmp_s(VWSS_KEYWORD_DIAGNOSTICS,
            VWSS_KEYWORD_DIAGNOSTICS_LEN, (const char*)keyword,
            VWSS_KEYWORD_DIAGNOSTICS_LEN, &ret_status)) && (!ret_status))
            {
                dp_request = FALSE;
                break;
            }
            else if (ERR_IS_OK(strncmp_s(VWSS_KEYWORD_BOOKINGINFOLIST,
            VWSS_KEYWORD_BOOKINGINFOLIST_LEN, (const char*)keyword,
            VWSS_KEYWORD_BOOKINGINFOLIST_LEN, &ret_status)) && (!ret_status))
            {
                dp_request = TRUE;
                break;
            }
            else if (ERR_IS_OK(strcmp_s(VWSS_KEYWORD_CHANNELS, VWSS_KEYWORD_CHANNELS_LEN,
                (const char*)keyword, &ret_status)) && (!ret_status))
            {
                dp_request = TRUE;
                break;
            }
            else if (ERR_IS_OK(strcmp_s(VWSS_KEYWORD_EVENT_INFO, VWSS_KEYWORD_EVENT_INFO_LEN,
                (const char*)keyword, &ret_status)) && (!ret_status))
            {
                dp_request = TRUE;
                break;
            }
            else if (ERR_IS_OK(strcmp_s(VWSS_KEYWORD_CONNECTED_LOCKED, VWSS_KEYWORD_CONNECTED_LOCKED_LEN,
                (const char*)keyword, &ret_status)) && (!ret_status))
            {
                dp_request = TRUE;
                break;
            }
        }
        else
        {
        /* No need to parse remaining path, if its doesnt start with Middleware Endpoint */
            break;
        }
    }while(count < (pathLength - 1));

    return dp_request;
}

/*Checks the given request is DataProvider req or ServiceProvider req*/
static BOOLEAN IsDataProviderReq(const char* path, uint32_t pathLength)
{
    USHORT count = 0;
    BOOLEAN status = FALSE;
    UBYTE keyword[VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH] = {0};

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((uint8_t *)(path + count),
                                                SEPERATOR_SLASH, (VWSS_RESTFUL_MAX_PARAMETER_NAME_LENGTH - 1), keyword);
        if(!strcmp((char *)keyword, VWSS_FAVORITECHANNELSURL))
        {
            status = TRUE;
            break;
        }
        else if(!strcmp((char *)keyword, VWSS_FAVORITECHANNELS))
        {
            status = TRUE;
            break;
        }
        else if(!strcmp((char *)keyword, VWSS_LOCKEDCHANNELS))
        {
            status = TRUE;
            break;
        }
        else if(!strcmp((char *)keyword, VWSS_WISHLISTS))
        {
            status = TRUE;
            break;
        }
#ifdef ENABLE_REF_API_SUPPORT
        else if(!strcmp((char *)keyword, VWSS_FAVORITECHANNELS))
        {
            status = TRUE;
            break;
        }
#endif

    }while(count < (pathLength - 1));

    return status;
}

/** @brief Initializes vwss requests to 0 */
static void initialiseVwssRequest(VWSS_Request_t *vwss_request)
{
    memset(vwss_request, 0, sizeof(VWSS_Request_t));
}

/** @brief Parse CMDC RESTful request parameter, defined in VDSCP-API-006 VideoScape Open API
 *
 *  @param vwss_request[out]   -   create VWSS request to be processed (sent to event thread)
 *  @param query[in]           -   RESTful request query string
 *  @param queryLength[in]     -   RESTful request query string length
 */
static SYSTEM_STATUS VWSS_Parse_Request_Parameter(VWSS_Request_t *vwss_request,
        const char *query, uint32_t queryLength)
{

    uint32_t int_value = 0U;
    char    *end_ptr = NULL;

    VWSS_DECLARE_FN();

    vwss_request->sim.sort.dir = VWSS_SORT_DIR_ASC; /**< default order */

    if (query && queryLength > 0)
    {
        const char *param_name, *param_value;
        size_t param_name_len, param_value_len, query_offset;
        query_offset = 0;
        do
        {
            VWSS_Parse_Restful_Query_String(query, queryLength, &query_offset,
                    &param_name, &param_name_len,
                    &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\", value_len=%u, value=\"%s\"",
                        param_name_len, param_name, param_value_len, param_value));

            if (param_name_len == strlen("serviceList") &&
                    !strncmp(param_name, "serviceList", param_name_len) && param_value)
            {
                if (vwss_request->sim.numServiceId == 0)
                {
                    int i;
                    const char *p = param_value;

                    vwss_request->sim.numServiceId = 1;
                    for (i=0;i<param_value_len;i++)
                    {
                        if (param_value[i]==',')
                        {
                            vwss_request->sim.numServiceId++;
                        }
                    }
                    VWSS_LOG_INFO(("parse numServiceId = %u", vwss_request->sim.numServiceId));

                    vwss_request->sim.serviceIds = (VWSS_LOCATOR_URI*)VWS_alloc(sizeof(VWSS_LOCATOR_URI)*vwss_request->sim.numServiceId);
                    memset(vwss_request->sim.serviceIds, 0, sizeof(VWSS_LOCATOR_URI)*vwss_request->sim.numServiceId);

                    p = param_value;
                    uint32_t p_size = param_value_len;

                    for (i=0;i<vwss_request->sim.numServiceId;i++)
                    {
                        VWSS_Parse_URI_String_Parameter(&p, &p_size, vwss_request->sim.serviceIds[i].uri, sizeof(vwss_request->sim.serviceIds[i].uri), ',');
                        VWSS_LOG_INFO(("parse No.%d serviceId = %s", i, vwss_request->sim.serviceIds[i].uri));
                    }
                }
            }
            else if (param_name_len == strlen("locator") && !strncmp(param_name, "locator", param_name_len) && param_value)
            {
                const char *p = param_value;
                uint32_t p_size = param_value_len;
                VWSS_Parse_URI_String_Parameter(&p, &p_size, vwss_request->sim.locator.uri, sizeof(vwss_request->sim.locator.uri), 0);
                VWSS_LOG_INFO(("parse locator = %s", vwss_request->sim.locator.uri));
            }
            else if (param_name_len == strlen("skipIndex") && !strncmp(param_name, "skipIndex", param_name_len) && param_value)
            {
                int_value = strtoul(param_value, &end_ptr, 0);
                if(end_ptr == param_value )
                {
                    VWSS_LOG_WARN(("String %s does not contain a valid integer.", param_value));
                }
                else
                {
                    vwss_request->offset = int_value;
                }

                VWSS_LOG_INFO(("parse skipIndex = %u", vwss_request->offset));
            }
            else if (param_name_len == strlen("count") && !strncmp(param_name, "count", param_name_len) && param_value)
            {
                int_value = strtoul(param_value, &end_ptr, 0);
                if(end_ptr == param_value )
                {
                    VWSS_LOG_WARN(("String %s does not contain a valid integer.", param_value));
                }
                else
                {
                    vwss_request->count = int_value;
                }
                VWSS_LOG_INFO(("parse count = %u", vwss_request->count));
            }
            else if (param_name_len == strlen("sort") && !strncmp(param_name, "sort", param_name_len) && param_value)
            {
                /* VDSCP-API-006 VideoScape Open API, chapter 5.7.3 sort, + (ascending order) and � (descending order)*/
                if (strncasecmp(param_value, "%2B", strlen("%2B"))==0) /* �+� is a reserved HTTP character therefore it must be escaped as %2B */
                {
                    param_value += strlen("%2B");
                    param_value_len -= strlen("%2B");
                    vwss_request->sim.sort.dir = VWSS_SORT_DIR_ASC ;
                    VWSS_LOG_INFO(("sort with ascending order"));
                }
                else if (*param_value == '-')
                {
                    param_value++; param_value_len--;
                    /* descending order */
                    vwss_request->sim.sort.dir = VWSS_SORT_DIR_DEC;
                    VWSS_LOG_INFO(("sort with descending order"));
                }
                else
                {
                }

                if (VWS_STRING_MATCH_PREFIX(param_value, "alpha") || VWS_STRING_MATCH_PREFIX(param_value, "name"))
                {
                    vwss_request->sim.sort.type = VWSS_SORT_BY_CH_NAME;
                    VWSS_LOG_INFO(("sort by channel name"));
                }
                else if (VWS_STRING_MATCH_PREFIX(param_value, "service"))
                {
                    /* sort by DVB triplet, todo */
                    VWSS_LOG_INFO(("sort by service"));
                }
                else if (VWS_STRING_MATCH_PREFIX(param_value, "logicalChannelNumber"))
                {
                    vwss_request->sim.sort.type = VWSS_SORT_BY_CH_NUM;
                    VWSS_LOG_INFO(("sort by channel number"));
                }
                else
                {
                    VWSS_LOG_WARN(("Unsupported parameter value =\"%s\"", param_value));
                }
            }
            else if (param_name_len == strlen("direction") && !strncmp(param_name, "direction", param_name_len) && param_value)
            {
                if (strncasecmp(param_value, "backward", strlen("backward"))==0)
                {
                    /* descending the order */
                    vwss_request->sim.sort.dir =  VWSS_SORT_DIR_DEC;
                }
                else if (strncasecmp(param_value, "forward", strlen("forward"))==0)
                {
                    vwss_request->sim.sort.dir = VWSS_SORT_DIR_ASC ;
                }
                else
                {
                    VWSS_LOG_WARN(("Unsupported direction value =\"%s\"", param_value));
                }

                VWSS_LOG_INFO(("parse sort direction: %d", vwss_request->sim.sort.dir));
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"", param_name_len, param_name));
            }
        }
        while (param_name_len > 0);
    }

    return VWS_STATUS_OK;
}

/** @brief Parse Restful Query String
 *
 *  @param[in] query - query string
 *  @param[in] query_len - query string len
 *  @param[in,out] offset - offset into query string for next param to be parsed
 *  @param[out] name - param name
 *  @param[out] name_len - param name length
 *  @param[out] value - value string
 *  @param[out] value_len - value string length
 */
void VWSS_Parse_Restful_Query_String(const char *query, size_t query_len, size_t *offset,
        const char **name, size_t *name_len,
        const char **value, size_t *value_len)
{
    *name_len = 0;
    *value_len = 0;

    for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++)
    {
     /* skip & */
    }

    *name = query + (*offset);
    for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++)
    {
    }

    if (query[*offset] == '=')
    {
        (*offset)++;
        *value = query + (*offset);
        for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++)
        {
        }
    }
    else
    {
        (*offset)++;
        *value = 0;
    }
}

/** @brief parse URI string from src to dst, including parsing of percent escape sequence
 *
 *  @param src[in,out]  -    begin of source string
 *  @param srcSize[in,out] - source string size
 *  @param dst[out]        - begin of destination string
 *  @param dstSize[in]     - destination buffer size
 *  @param delimiter[in]   - delimiter, ',' for CMDC list, '\0' otherwise
 *  @retVal                - length of irl decoded string
 */
size_t VWSS_Parse_URI_String_Parameter(const char **src, uint32_t *srcSize, char *dst, uint32_t dstSize, char delimiter)
{
    uint32_t i;

    const char *p = *src;
    uint32_t size = *srcSize;

    VWSS_DECLARE_FN();

    for (i=0;i<dstSize-1;i++)
    {
        if (size==0||(*p)==delimiter)
        {
            break;
        }
        if ((*p) != '%')
        {
            dst[i] = *p++;
            size--;
        }
        else if (size >= 3)
        {
            p++;

            char c1 = *p++;
            char c2 = *p++;

            size -= 3;

            uint32_t high_nibble = c1<='9' ? c1-'0' : toupper(c1) - 'A' + 10;
            uint32_t low_nibble  = c2<='9' ? c2-'0' : toupper(c2) - 'A' + 10;

            dst[i] = high_nibble << 4 | low_nibble;
        }
        else
        {
            break;
        }
    }
    dst[i] = '\0';

    for (;(*p)!=delimiter&&size>0;p++,size--)
    {
        /* do nothing */
    }

    if ((*p)==delimiter&&size>0)
    {
        p++, size--;
    }

    VWSS_LOG_INFO(("parse URI string %s to %s, len=%u", *src, dst, i));

    *src = p;
    *srcSize = size;

    return i;
}

/** @brief parse string parameter embedded in URI path, including parsing of !! escape sequence
 *
 *  @param src[in,out] - begin of source string
 */
char *VWSS_Parse_URI_Path_String_Parameter(const char **p_src)
{
    const char *src = *p_src;
    char *param = NULL;
    uint32_t param_len = 0;
    uint32_t i, j;

    for (i = 0; src[i] && src[i] != '/'; i++)
    {
        if (src[i] != '!' || src[i+1] != '!')
        {
            param_len++;
        }
        else
        {
            i+=2;
            if (src[i] && src[i+1]) /* !! escape sequence */
            {
                i+=1;
                param_len++;
            }
        }
    }

    i = 0;

    if (param_len > 0)
    {
        param = VWS_alloc(param_len+1);
    }

    if (param)
    {
        for (i=0, j=0; src[i] && src[i] != '/' && j<param_len; i++)
        {
            if (src[i] != '!' || src[i+1] != '!')
            {
                param[j++] = src[i];
            }
            else
            {
                i+=2;
                if (src[i] && src[i+1]) /* !! escape sequence */
                {
                    param[j++] = (char)VWSS_Parse_Hexdecimal_Byte(src + i);
                    i+=1;
                }
            }
        }
        param[param_len] = '\0';
    }

    if (src[i] == '/')
    {
        i++;
    }
    *p_src = src + i;

    return param;
}

/** @brief match provided string parameter embedded in URI path
 *
 *  This function will match param_name, or param_name + '/'
 *
 *  @param src[in]        - begin of source string
 *  @param param_name[in] - parameter to match
 *
 *  @retVal #>0   - length of string matched
 *  @retVal #0    - not a match
 */
uint32_t VWSS_Match_URI_Path_String_Parameter(const char *src, const char *param_name)
{
    VWSS_DECLARE_FN();

    uint32_t param_name_len = strlen(param_name);

    VWSS_LOG_INFO(("Compare %s with %s", src, param_name));

    if (strncmp(src, param_name, param_name_len)==0)
    {
        VWSS_LOG_INFO(("match %s %u", src, param_name_len));
        if (src[param_name_len] == '/')
        {
            VWSS_LOG_INFO(("match 1"));
            return param_name_len + 1;
        }
        else if (src[param_name_len] == '\0')
        {
            VWSS_LOG_INFO(("match 2"));
            return param_name_len;
        }
        else
        {
            VWSS_LOG_INFO(("Not match "));
        }
    }
    return 0;
}

/** @brief parse a 1-byte hexdecimal value to uint8_t
 *
 *  @param src[in]  -    begin of source string
 *
 *  @retVal parsed byte
 */
uint8_t VWSS_Parse_Hexdecimal_Byte(const char *src)
{
    char c1 = src[0];
    char c2 = src[1];

    uint32_t high_nibble = c1<='9' ? c1-'0' : toupper(c1) - 'A' + 10;
    uint32_t low_nibble  = c2<='9' ? c2-'0' : toupper(c2) - 'A' + 10;

    return (uint8_t) (high_nibble << 4 | low_nibble);
}

#ifdef  ENABLE_REF_API_SUPPORT
/* @brief : Form and send HTTP response */
void VWSS_API_REF_FormAndSendHttpResponse(void *resp_cb, void *user_data,
                                            SYSTEM_STATUS  status)
{
    VWSS_API_restfulResponseCallback *response_callback = (VWSS_API_restfulResponseCallback *)resp_cb;
    UBYTE error_id[MAX_ERROR_ID_LENGTH] = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
    UBYTE error_text[MAX_ERROR_TEXT_LENGTH] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
    VWS_REF_ERROR_INFO err_info = {};
    VWS_JSON_Context_t json_resp = {};
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    uint32_t length = 0;
    char *error_msg[1]= {};

    VWSS_DECLARE_FN();

    /* Input param validation */
    if((!resp_cb) || (!user_data))
    {
        VWSS_LOG_ERROR(("VWSS_API_REF_FormAndSendHttpResponse Input validation Failed."));
        return;
    }

    if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_Context_Init(&json_resp)))
    {
       VWSS_LOG_ERROR(("VWSS_API_REF_FormAndSendHttpResponse VWS_JSON_Context_Init failed : %x ", sys_status));
       /* json_resp buffer creation is failed , cant use json_resp buffer.
                         So, directly using service params callback api to sent response*/
       length = strnlen_s ((const char *)HTTP_500_ERROR_JSON_RESP, MAX_JSON_RESPONSE_TEXT_LEN);
       (*response_callback)(user_data, HTTP_STATUS_CODE_500, length,
                          VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL,
                          HTTP_500_ERROR_JSON_RESP, (length + 1), false);
    }
    else
    {
        /* Initialise the response */
        json_resp.respCb   = *response_callback;
        json_resp.userData = user_data;

        VWSS_LOG_INFO(("STATUS [0x%x]", status));

        switch(status)
        {
            case VWSS_API_STATUS_METHOD_NOT_ALLOWED:
                VWS_JSON_Set_Http_Status(&json_resp, HTTP_STATUS_CODE_405);
                strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_405_ERROR_ID_METHOD_NOT_ALLOWED);
                strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_405_ERROR_TEXT_METHOD_NOT_ALLOWED);
                break;
            case VWSS_API_STATUS_URI_UNAVAILABLE:
                VWS_JSON_Set_Http_Status(&json_resp, HTTP_STATUS_CODE_400);
                strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_400_ERROR_ID_BAD_REQUEST);
                strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_400_ERROR_TEXT_BAD_REQUEST);
                break;
            case VWSS_API_STATUS_SERVICE_UNAVAILABLE:
                VWS_JSON_Set_Http_Status(&json_resp, HTTP_STATUS_CODE_403);
                strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_SYSTEM_NOT_READY);
                strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_SYSTEM_NOT_READY);
                break;
            default:
                VWSS_LOG_ERROR(("status not handled : 0x%x", status));
                break;
        }

        error_msg[0] = (char *)error_text;
        err_info.err_id = (char *)error_id;
        err_info.err_msg = error_msg;

        /* As of now length hard coded for 1, needs to be enhanced once spec has multiple errors */
        err_info.err_msg_len = 1;
        VWS_Format_REF_Error_To_JSON(&json_resp, &err_info);

        if(!SYSTEM_STATUS_IS_OK (sys_status = VWS_JSON_Context_Term(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Term Failed. sys_status : 0x%x", sys_status));
        }
    }

    return;
}
#endif
