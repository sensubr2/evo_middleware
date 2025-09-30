/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF API
*  Task/Module Name    : Service Provider pdl booking
*  File Name           : vwss_sp_ref_lib_vod_booking.c
*  Author              : Swami Kanta
*  Originated          : 01 Aug 2018
*
*  Description         : This file handles the VOD download.
*
******************************************************************************/

/* standard library includes */
#include <stdlib.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_json.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "content_util.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_app_srv.h"
#include "systemutil_thread.h"
#include "threadpool_api.h"

#include "vwsc_common.h"
#include "vws_ref_error.h"

#include "device.h"
#include "xtv1_037.h"
#include "appbase.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apicaprv.h"

#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "vws_platform.h"
#include "vws_mem.h"
#include "apippm.h"
#include "ppm_helper.h"
#include "lpsapi_common.h"
#include "xtvtypes.h"
#include "dpp_pvr_api.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "vws_context.h"
#include "memcfg.h"
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"
#include "vwss_sp_ref_lib.h"
#include "dpa_json_ref.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_vod_booking.h"

#include "apigui.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiofs.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "apisienq.h"
#include "service_common.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "nwm.h"

#include "x37_common.h"

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
#include "vwss_sp_ref_vod_cmdc.h"
#endif

#define E(w,x,y,z) {w,x,y,z}
#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)

#define VWSS_SP_TEXT_VOD_INPUT_FETCH_METADATA_FAILED                            "Vod Fetch Metadata Failed"
#define VWSS_SP_TEXT_VOD_INPUT_ADD_CTAP_BOOKING_FAILED                            "Vod Ctap Booking Failed"
#define VWSS_SP_TEXT_VOD_INPUT_ADD_LOCAL_BOOKING_FAILED                            "Vod Local Booking Failed"
#define VWSS_SP_TEXT_VOD_INPUT_DELETE_CTAP_BOOKING_FAILED                            "Vod Delete Ctap Booking Failed"
#define VWSS_SP_TEXT_VOD_INPUT_DELETE_LOCAL_BOOKING_FAILED                            "Vod Delete Local Booking Failed"

#define CTAP_DOWNLOAD_STATUS             "status"
#define CTAP_DOWNLOAD_STATUS_DOWNLOADING "downloading"
#define CTAP_DOWNLOAD_STATUS_PAUSED      "paused"
#define CTAP_DOWNLOAD_STATUS_COMPLETED   "completed"
#define CTAP_DOWNLOAD_STATUS_FAILED      "failed"
#define CTAP_DOWNLOAD_STATUS_PENDING     "inQueue"

#define DOWNLOAD_PROGRESS_DOWNLOAD_STATE "downloadState"
#define DOWNLOAD_PROGRESS_DOWNLOAD_PERCENTAGE "downloadProgress"


#define CTAP_BOOKING_PREFIX "ctap/r1.3.0/devices/me/downloads"
#define INSTANCE_ID_FORMAT "instanceId="
#define CTAP_BOOKING_POSTFIX "vod"
#define VOD_MAX_URL_LENGTH (256)
#define VOD_MAX_PAYLOAD_LEN (1024)
#define MAX_VOD_SESSIONS (5)
#define INVALID_SESSION_HANDLE NULL
#define SESSION_HANDLE void*

typedef enum VWSS_SP_VOD_SESSION_STATE_
{
    VWSS_SP_VOD_SESSION_STATE_NONE,
    VWSS_SP_VOD_SESSION_STATE_FETCHING_METADATA,
    VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,
    VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,
    VWSS_SP_VOD_SESSION_STATE_OPERATION_DONE,
    VWSS_SP_VOD_SESSION_STATE_HANDLING_TLC_MODE,
    VWSS_SP_VOD_SESSION_STATE_ERROR,
    VWSS_SP_VOD_SESSION_STATE_LAST
}VWSS_SP_VOD_SESSION_STATE;

typedef enum VWSS_SP_VOD_SESSION_INPUT_
{
    VWSS_SP_VOD_SESSION_INPUT_NONE,
    VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA,
    VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA_FAILED,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_COMPLETED,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_TLC_MODE,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED,
    VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_FAILED,
    VWSS_SP_VOD_SESSION_INPUT_RESET_STATE,
    VWSS_SP_VOD_SESSION_INPUT_LAST
}VWSS_SP_VOD_SESSION_INPUT;

typedef enum VWSS_SP_VOD_ERROR_
{
    VWSS_SP_VOD_ERROR_NONE,
    VWSS_SP_VOD_ERROR_FETCH_METADATA_FAILED,
    VWSS_SP_VOD_ERROR_ADD_CTAP_BOOKING_FAILED,
    VWSS_SP_VOD_ERROR_ADD_LOCAL_BOOKING_FAILED,
    VWSS_SP_VOD_ERROR_DELETE_CTAP_BOOKING_FAILED,
    VWSS_SP_VOD_ERROR_DELETE_LOCAL_BOOKING_FAILED,
    VWSS_SP_VOD_ERROR_PAUSE_FAILED,
    VWSS_SP_VOD_ERROR_PAUSE_CTAP_STATUS_UPDATE_FAILED,
    VWSS_SP_VOD_ERROR_RESUME_FAILED,
    VWSS_SP_VOD_ERROR_RESUME_CTAP_UPDATE_STATUS_FAILED,
    VWSS_SP_VOD_ERROR_LAST
}VWSS_SP_VOD_ERROR;

typedef enum VWSS_SP_VOD_HTTP_REQ_TYPE_
{
    VWSS_SP_VOD_HTTP_REQ_TYPE_NONE,
    VWSS_SP_VOD_HTTP_REQ_TYPE_POST_AGG_BOOKING,
    VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS,
    VWSS_SP_VOD_HTTP_REQ_TYPE_POST_DELETE_BOOKING,
    VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_PAUSE_DOWNLOAD,
    VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_RESUME_DOWNLOAD,
    VWSS_SP_VOD_HTTP_REQ_TYPE_LAST
}VWSS_SP_VOD_HTTP_REQ_TYPE;

typedef enum VWSS_SP_VOD_REQUEST_STATUS_
{
    VWSS_SP_VOD_REQUEST_STATUS_OK,
    VWSS_SP_VOD_REQUEST_STATUS_FETCH_METADATA_FAILED,
    VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED,
    VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED,
    VWSS_SP_VOD_REQUEST_STATUS_LAST
}VWSS_SP_VOD_REQUEST_STATUS;

typedef SYSTEM_STATUS (*VWSS_SP_VOD_ACTION) (SESSION_HANDLE session_handle);

typedef struct VWSS_SP_VOD_ENTRY_ {
    VWSS_SP_VOD_SESSION_STATE    internal_state;
    VWSS_SP_VOD_SESSION_INPUT    input;
    VWSS_SP_VOD_SESSION_STATE    internal_new_state;
    VWSS_SP_VOD_ACTION   action;
} VWSS_SP_VOD_ENTRY;

typedef struct VWSS_SP_VOD_SM_ {
    VWSS_SP_VOD_ENTRY       *entry;
    uint16_t  no_of_entry;
} VWSS_SP_VOD_SM;

typedef struct VWSS_SP_VOD_DWNLD_STATUS_DATA_
{
    PPM_API_SESSION_NOTIFICATION_REASON reason;
    PPM_API_SESSION_EXTRA_DATA data;
}VWSS_SP_VOD_DWNLD_STATUS_DATA;

typedef struct VWSS_SP_VOD_HTTP_REQ_RESP_DATA_
{
    void *payload;
    uint8_t *http_response_buffer;
    HTTP_API_Slist_t *header_list;
    VWSS_SP_VOD_HTTP_REQ_TYPE req_type;
    uint32_t http_response_buffer_len;
}VWSS_SP_VOD_HTTP_REQ_RESP_DATA;

typedef struct VWSS_SP_VOD_SESSION_REQ_RESP_DATA_
{
    void *user_data;
    VWSS_API_restfulResponseCallback callback_fn;
    SP_REF_PPM_RESPONSE *ppm_resp; /* To hold ppm responce in case local operation fails*/
    VWSS_SP_VOD_REQ_TYPE req_type;
    VWSS_SP_VOD_REQUEST_STATUS status;
    PPM_HELPER_PARAMS ppm_helper_params;
    uint8_t content_identifier[VWS_TEMP_STRING_LENGTH_128B];
    uint8_t download_id[VWS_TEMP_STRING_LENGTH_64B];
    VWSS_SP_VOD_DWNLD_STATUS_DATA dwnld_status_data;
}VWSS_SP_VOD_SESSION_REQ_RESP_DATA;

typedef struct VWSS_SP_VOD_SESSION_DATA_ {
    bool is_allocated;
    VWSS_SP_VOD_SESSION_STATE session_state;
    VWSS_SP_VOD_HTTP_REQ_RESP_DATA http_data;
    VWSS_SP_VOD_SESSION_REQ_RESP_DATA req_data;
} VWSS_SP_VOD_SESSION_DATA;

/* Payload for HTTP async response. */
typedef struct VWSS_SP_VOD_HTTP_ASYNC_RESP_
{
    SESSION_HANDLE session_handle;
    HTTP_API_Handle_t *http_session_hdl;   /* Session handle of HTTP. */
    HTTP_API_ASYNC_Event_t event;               /* Async event type of HTTP response. */
}VWSS_SP_VOD_HTTP_ASYNC_RESP;

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
typedef struct VOD_CMDC_METADATA_
{
    SESSION_HANDLE session_handle;
    VWSS_SP_VOD_CMDC_METADATA vod_metadata;
    SYSTEM_STATUS status;
}VOD_CMDC_METADATA;
#endif

typedef struct VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA_
{
    uint32_t download_status;
    uint32_t download_percentage;
}VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA;

typedef struct VWSS_SP_VOD_PPM_CB_PARAMS_ {
    SESSION_HANDLE session_handle;
    REF_LIB_RESP_CLBK_PARAMS *ref_lib_cb_params;
}VWSS_SP_VOD_PPM_CB_PARAMS;

typedef struct VWSS_SP_VOD_SM_THREAD_INPUT_ {
    SESSION_HANDLE session_handle;
    VWSS_SP_VOD_SESSION_INPUT input;
}VWSS_SP_VOD_SM_THREAD_INPUT;

extern SYSTEM_STATUS DestroyPPMRequestParams(
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                        count);
/*static functions*/
static SYSTEM_STATUS HandleInputFetchMetadata(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputFetchMetadataFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputResetState(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputCTAPOperation(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputLocalOperation(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputLocalOperationCompleted(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputCTAPOperationFailed(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputLocalOperationFailed(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleInputTLCMode(SESSION_HANDLE session_handle);
static SYSTEM_STATUS FormPPMApiString(PPM_API_STRING **ppm_string, uint8_t *input_string, ULONG str_len);
static SYSTEM_STATUS HandleVODInput(VWSS_SP_VOD_SM_THREAD_INPUT *vod_input);
static SYSTEM_STATUS GetIndexOfParamType(PPM_API_PARAMETER_TYPE type,
                        const PPM_HELPER_PARAMS *ppm_helper_params, uint32_t *indx);
static void SendSMInput(VWSS_SP_VOD_SESSION_INPUT input, SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleStateTransition(void *data);
static SYSTEM_STATUS SendHttpRequest(char* path,
                                            VWSS_SP_VOD_HTTP_REQ_TYPE req_type,
                                            SYSTEMUTIL_JSON_Item payload,
                                            SESSION_HANDLE session_handle);
static void HttpAsyncNotificationCBForVODBooking( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData );
static size_t HttpWriteCBForVODBooking(char *buffer, size_t size, size_t nmemb, void *userdata);
static size_t HttpHeaderCBForVODBooking(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void HttpAsyncResponseHandler( void *resp);
static size_t HttpDataReadCallbackForVODBooking(char *buffer, size_t size, size_t n_items, void *in_stream);
static SYSTEM_STATUS SendVODResponse(SESSION_HANDLE session_handle);
static SYSTEM_STATUS FormVODErrorJsonResponse(VWS_JSON_Context_t *json_resp, VWSS_SP_VOD_ERROR status);
static SYSTEMUTIL_JSON_Item CreateDownloadStatusPayload(const char* status_string, const char* error_reason);
static const char* GetErrorReason(uint32_t error_code);
static SYSTEM_STATUS DeleteCTAPBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS CreateSession(SESSION_HANDLE *session_handle);
static void DestroySession(SESSION_HANDLE session_handle);
static PPM_API_STATUS PPMExecuteListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);
static SYSTEM_STATUS ExtractContentIDToSessionData(SESSION_HANDLE session_handle);
static SYSTEM_STATUS ParseCTAPBookingResponse(uint8_t *http_response_buffer, SESSION_HANDLE session_handle);
static void FreeSessionHttpData(SESSION_HANDLE session_handle);
static SYSTEM_STATUS SetCTAPDwnldStatus(SESSION_HANDLE session_handle,
                                                                const char* ctap_status,
                                                                VWSS_SP_VOD_HTTP_REQ_TYPE http_req_type);
static void SendPPMErrorResponse(SP_REF_PPM_RESPONSE *ppm_resp);
static void SendSMInputOnHttpResponse(SESSION_HANDLE session_handle, SYSTEM_STATUS req_status);
#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
static SYSTEM_STATUS GetDwnldPrgrsInfoPDL(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwld_prgrs_info);
#else
static SYSTEM_STATUS GetDwnldPrgrsInfoABR(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwld_prgrs_info);
#endif
static SYSTEM_STATUS GetDwldPrgrsInfo(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwnld_prgrs_info);
static SYSTEM_STATUS FillDwldPrgrsInfo(uint8_t* download_id, uint8_t* user_tag, VWS_JSON_Context_t *json);
static SYSTEM_STATUS GetDwldStatusString(uint32_t download_status, uint8_t *status_string);
#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
static void CMDCMetadataCallback(SYSTEM_STATUS ret_status,const VWSS_SP_VOD_CMDC_METADATA *const vod_metadata,void* user_data);
static SYSTEM_STATUS CMDCMetadataResponseHandler(void *vod_cmdc_metadata);
#endif
static SYSTEM_STATUS UpdateContentIdentifier(const uint8_t* src_str, uint32_t src_str_len, SESSION_HANDLE session_handle);

static SYSTEM_STATUS AddItemToDeleteTable(uint8_t * download_id);

static VWSS_SP_VOD_ENTRY f_vwss_sp_vod_entries[] =
{

    E(VWSS_SP_VOD_SESSION_STATE_NONE,                                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA,                            /* input */
        VWSS_SP_VOD_SESSION_STATE_FETCHING_METADATA,                         /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputFetchMetadata ),             /* action */

    E(VWSS_SP_VOD_SESSION_STATE_FETCHING_METADATA,                         /* state */
        VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA_FAILED,                     /* input */
        VWSS_SP_VOD_SESSION_STATE_ERROR,                                     /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputFetchMetadataFailure ),                   /* action */

    E(  VWSS_SP_VOD_SESSION_STATE_FETCHING_METADATA,                         /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION,                          /* input */
        VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputCTAPOperation ),              /* action */

    E(VWSS_SP_VOD_SESSION_STATE_NONE,                                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION,                          /* input */
        VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputCTAPOperation ),                /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,                       /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED,                   /* input */
        VWSS_SP_VOD_SESSION_STATE_ERROR,                                     /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputCTAPOperationFailed ),                   /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,                       /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION,                         /* input */
        VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,                      /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputLocalOperation ),              /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_COMPLETED,               /* input */
        VWSS_SP_VOD_SESSION_STATE_OPERATION_DONE,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputLocalOperationCompleted ),          /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_FAILED,                  /* input */
        VWSS_SP_VOD_SESSION_STATE_ERROR,                                     /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputLocalOperationFailed ),        /* action */

    E(VWSS_SP_VOD_SESSION_STATE_OPERATION_DONE,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_RESET_STATE,               /* input */
        VWSS_SP_VOD_SESSION_STATE_NONE,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputResetState ),          /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_RESET_STATE,               /* input */
        VWSS_SP_VOD_SESSION_STATE_NONE,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputResetState ),          /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_RESET_STATE,               /* input */
        VWSS_SP_VOD_SESSION_STATE_NONE,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputResetState ),          /* action */

    E(VWSS_SP_VOD_SESSION_STATE_ERROR,                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_RESET_STATE,               /* input */
        VWSS_SP_VOD_SESSION_STATE_NONE,                       /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputResetState ),          /* action */

    E(VWSS_SP_VOD_SESSION_STATE_NONE,                                      /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_TLC_MODE,                            /* input */
        VWSS_SP_VOD_SESSION_STATE_HANDLING_TLC_MODE,                         /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputTLCMode ),             /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_TLC_MODE,                       /* state */
       VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION,                         /* input */
       VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION,                      /* new state */
       (VWSS_SP_VOD_ACTION)HandleInputLocalOperation ),              /* action */

    E(VWSS_SP_VOD_SESSION_STATE_HANDLING_TLC_MODE,                       /* state */
        VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED,                   /* input */
        VWSS_SP_VOD_SESSION_STATE_ERROR,                                     /* new state */
        (VWSS_SP_VOD_ACTION)HandleInputCTAPOperationFailed ),                   /* action */
};

static VWSS_SP_VOD_SESSION_DATA f_vwss_sp_vod_session_data[MAX_VOD_SESSIONS];
static SYSTEMUTIL_CTX_Context f_vwss_sp_vod_sysutil_ctx;
static SYSTEMUTIL_THR_Mutex_t f_vwss_sp_vod_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

static VWSS_SP_VOD_SM f_vwss_sp_vod_obj = {0};

/*********************************************************************************************************************
                                                        PUBLIC APIs
**********************************************************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_VOD_Init(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (VWS_STATUS_OK != VWS_ctxGet(&f_vwss_sp_vod_sysutil_ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet failed."));
    }
    else
#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
    if(VWSS_API_STATUS_OK != (ret_status = VWSS_SP_REF_VOD_CMDCInit()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_CMDCInit failed:: ret_status[%x]", ret_status));
    }
    else
#endif
    {
        f_vwss_sp_vod_obj.entry = f_vwss_sp_vod_entries;
        f_vwss_sp_vod_obj.no_of_entry = sizeof(f_vwss_sp_vod_entries) / sizeof(VWSS_SP_VOD_ENTRY);
        ret_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS VWSS_SP_REF_VOD_Term(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    /*As of now this APIs is not getting called.
       Have to make sure that no http request in progress before destroying ctx*/
    VWS_ctxRelease();

    return ret_status;
}

SYSTEM_STATUS VWSS_SP_REF_VOD_ProcessDownloadProgress
        (SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t num_of_obj = 0;
    uint8_t obj_index = 0;

    VWSS_LOG_FN_ENTRY();

    if( ctx != NULL )
    {
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for VOD failed.."));
        }
        else
        {
            num_of_obj = ctx->payload_params.dwnldprgrs_params.num_obj;
            VWSS_LOG_INFO(("VWSS_SP_REF_VOD_ProcessDownloadProgress count - [%d]",num_of_obj));
            for( obj_index = 0; obj_index < num_of_obj ; obj_index++ )
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for VOD failed"));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD failed"));
                    break;
                }
                else if(!SYSTEM_STATUS_IS_OK(status = FillDwldPrgrsInfo((uint8_t *)ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_index].download_id,
                            (uint8_t *)ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_index].user_tag,
                                &ctx->json_resp)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_ProcessDownloadProgress Fill Download Progress Information for VOD failed"));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for VOD failed"));
                    break;
                }
                else
                {
                    VWSS_LOG_INFO(("VWS_JSON Object added"));
                }
            }
            if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
            {
                VWSS_LOG_INFO(("VWS_JSON_EndArray for VOD Passed.."));
            }
            else
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for VOD failed"));
            }
            VWSS_LOG_INFO(("VWSS_SP_REF_VOD_ProcessDownloadProgress Json returning - [%s]",ctx->json_resp.buffer));
        }
        VWSS_SAFE_FREE(ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj);
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_REF_VOD_GetDBProp(DB_PROP *query_param, DB_PROP *output_param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    EMD_PLANNER_PROP            pvr_property_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_REQUEST content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result       = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;

    VWSS_LOG_FN_ENTRY();

    if( ( query_param != NULL ) && ( output_param != NULL ) )
    {
        memset_s(&(output_param->val), sizeof(output_param->val), 0U, sizeof(output_param->val));

        ppvr_property.pvr_property_id = query_param->key_property;
        switch(query_param->key_property)
        {
            case EMD_PLANNER_PROP_PROGRAMID:
                ppvr_property.property_value.integer_value = query_param->val.int_value;
                break;
            case EMD_PLANNER_PROP_DOWNLOAD_ID:
                ppvr_property.property_value.char_value.char_value = query_param->val.char_value;
                ppvr_property.property_value.char_value.length = strnlen_s((char *)query_param->val.char_value, VWS_TEMP_STRING_LENGTH_64B);
                break;
            default:
                VWSS_LOG_INFO(("VWSS_SP_REF_VOD_GetDBProp Invalid Input Property"));
                break;
        }

        pvr_property_id = output_param->key_property;
        content_request.content_req_prop.num_props = 1U;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id;
        content_request.num_of_req_results = 1U;
        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &ppvr_property;

        /* Initialize the result properties */
        switch(output_param->key_property)
        {
            case EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE:
            case EMD_PLANNER_PROP_PROGRAMID:
            case EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS:
            case EMD_PLANNER_PROP_DURATION:
            case EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT:
                ppvr_result_prop.integer_value = (unsigned long *)&output_param->val.int_value;
                content_result.content_res_props = &ppvr_result_prop;
                if(DBP_GetContent(&content_request, &content_result) == DP_API_STATUS_OK)
                {
                    VWSS_LOG_INFO(("VWSS_SP_REF_VOD_GetDBProp DBP_GetContent [Property - [%d]][Value - [%d]]",output_param->key_property,(output_param->val.int_value)));
                    status = VWSS_API_STATUS_OK;
                }
                break;
            case EMD_PLANNER_PROP_DOWNLOAD_ID:
                ppvr_result_prop.char_value.char_value = output_param->val.char_value;
                ppvr_result_prop.char_value.length  = VWS_TEMP_STRING_LENGTH_64B;
                content_result.content_res_props = &ppvr_result_prop;
                if(DBP_GetContent(&content_request, &content_result) == DP_API_STATUS_OK)
                {
                    VWSS_LOG_INFO(("VWSS_SP_REF_VOD_GetDBProp DBP_GetContent [Download Id - [%s]]",output_param->val.char_value));
                    status = VWSS_API_STATUS_OK;
                }
                break;
            default:
                VWSS_LOG_INFO(("VWSS_SP_REF_VOD_GetDBProp Invalid Output Property"));
                break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_REF_VOD_ExecuteRequest(REF_LIB_VOD_REQ *request, void *user_data, VWSS_API_restfulResponseCallback response_callback)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    VWSS_SP_VOD_PPM_CB_PARAMS *cb_params = NULL;
    VWSS_SP_VOD_SESSION_INPUT sm_input = VWSS_SP_VOD_SESSION_INPUT_NONE;
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWSS_SP_REF_VOD_ExecuteRequest"));

    if(request == NULL)
    {
        VWSS_LOG_ERROR(("Invalid Argument"));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(CreateSession(&session_handle) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("No session available"));
        DestroyPPMRequestParams(request->ppm_helper_params.ppm_params,
                                request->ppm_helper_params.count);
        request->ppm_helper_params.ppm_params = NULL;
    }
    else if((cb_params = VWS_calloc(1, sizeof(VWSS_SP_VOD_PPM_CB_PARAMS))) == NULL)
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for clbk_params"));
    }
    else
    {
        session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

        session_data->req_data.user_data = user_data;
        session_data->req_data.callback_fn = response_callback;
        session_data->req_data.req_type = request->req_type;
        session_data->req_data.ppm_helper_params = request->ppm_helper_params;

        /* override callback function and params*/
        cb_params->session_handle = session_handle;
        cb_params->ref_lib_cb_params = request->ppm_helper_params.tag;
        session_data->req_data.ppm_helper_params.tag = cb_params;
        session_data->req_data.ppm_helper_params.response_clbk = PPMExecuteListener;

        if((ExtractContentIDToSessionData(session_handle) != VWSS_API_STATUS_OK) &&
            (request->req_type != VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING))
        {
            /* DELETE request is valid without PPM params passed */
            VWSS_LOG_ERROR(("ExtractContentIDToSessionData Failed"));
        }
#ifdef ALIGN_WITH_OVP
        else if(!VWS_NWM_IsConnected(FALSE))
        {
            VWSS_LOG_WARN(("No Network.. handle TLC mode"));
            sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_TLC_MODE;
            ret_status = VWSS_API_STATUS_OK;
        }
#endif /*#ifdef ALIGN_WITH_OVP*/
        else
        {
            switch(request->req_type)
            {
                case VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING:
#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
                    /* CA PDL */
                    sm_input = VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA;
#else
                    /* Abr Vod Download */
                    sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION;
#endif
                    ret_status = VWSS_API_STATUS_OK;
                    break;

                case VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING:
                case VWSS_SP_VOD_REQ_TYPE_PAUSE:
                case VWSS_SP_VOD_REQ_TYPE_RESUME:
                    if(!ERR_IS_OK(strncpy_s((char *)session_data->req_data.download_id,
                                                VWS_TEMP_STRING_LENGTH_64B,
                                                (const char *)request->download_id,
                                                strnlen_s((const char *)request->download_id,VWS_TEMP_STRING_LENGTH_64B))))
                    {
                        VWSS_LOG_ERROR(("Copying dwnldID Failed"));
                    }
                    else
                    {
                        VWSS_LOG_INFO(("dwnldID[%s]", session_data->req_data.download_id));
                        sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION;
                        ret_status = VWSS_API_STATUS_OK;
                    }
                    break;

                default:
                    VWSS_LOG_ERROR(("Invalid Request [%d]", request->req_type));
                    break;
            }
        }
    }

    if(ret_status == VWSS_API_STATUS_OK)
    {
        SendSMInput(sm_input, session_handle);
    }
    else
    {
        VWSS_LOG_ERROR(("Execute request Failed"));
        VWSS_SAFE_FREE(cb_params);
        DestroySession(session_handle);
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

void VWSS_SP_REF_VOD_UpdateDownloadStatus(PPM_API_NOTIFICATION_PAYLOAD *payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    size_t content_id_len = 0;
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(!payload)
        {
            VWSS_LOG_ERROR(("Invalid payload"));
            break;
        }

        if((payload->type != PPM_API_NOTIFICATION_TYPE_SESSION_STATUS)||
            (payload->payload.session_payload.session_type != PPM_API_SESSION_TYPE_DOWNLOAD))
        {
            VWSS_LOG_INFO(("Not a SESSION_STATUS notification for DOWNLOAD"));
            break;
        }

        if(!payload->payload.session_payload.content_identifier)
        {
            VWSS_LOG_ERROR(("Invalid content identifier "));
            break;
        }

        if((content_id_len= strnlen_s((const char *)payload->payload.session_payload.content_identifier,
                                                              MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)) == 0)
        {
            VWSS_LOG_ERROR(("Content identifier length is zero...!!"));
            break;
        }

        if((status =CreateSession(&session_handle)) != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("No session available"));
            break;
        }

        session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
        session_data->req_data.req_type = VWSS_SP_VOD_REQ_TYPE_UPDATE_DOWNLOAD_STATUS;

        if (!ERR_IS_OK(strncpy_s((char *)session_data->req_data.content_identifier, VWS_TEMP_STRING_LENGTH_128B,
                      (const char *)payload->payload.session_payload.content_identifier,
                      content_id_len)))
        {
            VWSS_LOG_ERROR(("Copying content_identifier[%s] failed", payload->payload.session_payload.content_identifier));
            break;
        }

        session_data->req_data.dwnld_status_data.reason = payload->payload.session_payload.reason;
        session_data->req_data.dwnld_status_data.data = payload->payload.session_payload.data;

        status = VWSS_API_STATUS_OK;
    }while(FALSE);

    if(status == VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION, session_handle);
    }
    else
    {
        DestroySession(session_handle);
        VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_UpdateDownloadStatus Failed"));
    }
    return;
}

uint8_t VWSS_SP_REF_VOD_IsDowloadEvent(uint8_t *content_id, uint8_t* is_pvr_format )
{
    ULONG  prg_id = DBP_INVALID_PROGRAM_ID;
    uint8_t is_download_event = false;
    CU_CONTENT_TYPE  content_type = CU_CONTENT_TYPE_INVALID;
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};

    VWSS_LOG_FN_ENTRY();

    /*Content id is passed as download ID from VOD Action Menu*/
    if(content_id == NULL || is_pvr_format == NULL)
    {
        VWSS_LOG_INFO(("Content ID or is_pvr_format is NULL"));
    }
    else if ( OK != CU_GetContentType((UBYTE *)content_id,&content_type))
    {
        /* download ID is passed. So download event*/
        is_download_event = true;
        *is_pvr_format = false;
        status = VWSS_API_STATUS_OK;

        VWSS_LOG_INFO(("status[%d],is_download_event[%d]", status, is_download_event));
    }
    else
    {
        if ((OK != CU_GetContentReference((UBYTE*)content_id,
                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                (void *)&prg_id,
                                                sizeof(prg_id)))||(prg_id == DBP_INVALID_PROGRAM_ID))
        {
            VWSS_LOG_INFO(("CU_GetContentReference failed to get prog_id"));
        }
        else
        {

            /*  Get Download Id from Program Id  */
            query_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
            query_par.val.int_value = prg_id;
            output_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;

            if(((status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)||(output_par.val.char_value[0] == 0))
            {
                VWSS_LOG_INFO(("DOWNLOAD_ID not present."));
            }
            else
            {
                is_download_event = true;
            }
            *is_pvr_format = true;
        }
    }
    VWSS_LOG_INFO(("is_pvr_format[%d],is_download_event[%d]", *is_pvr_format, is_download_event));

    VWSS_LOG_FN_EXIT(status);

    return is_download_event;
}

/*********************************************************************************************************************
                                                        Private APIs
**********************************************************************************************************************/

static SYSTEM_STATUS CreateSession(SESSION_HANDLE* session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t indx = 0U;

    VWSS_DECLARE_FN();

    (void)SYSTEMUTIL_THR_MutexLock(&f_vwss_sp_vod_mutex);
    while(indx <MAX_VOD_SESSIONS)
    {
        if(f_vwss_sp_vod_session_data[indx].is_allocated == false)
        {
            f_vwss_sp_vod_session_data[indx].is_allocated = true;
            *session_handle = &f_vwss_sp_vod_session_data[indx];
            status = VWSS_API_STATUS_OK;
            break;
        }
        indx++;
    }
    VWSS_LOG_INFO(("Session created. Handle[%ld] index[%d]", *session_handle, indx));
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_vwss_sp_vod_mutex);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void DestroySession(SESSION_HANDLE session_handle)
{
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("DestroySession[%ld]",session_handle));

    if((session_data != NULL) && (session_data->is_allocated))
    {
        if (NULL != session_data->req_data.ppm_helper_params.ppm_params)
        {
            DestroyPPMRequestParams(session_data->req_data.ppm_helper_params.ppm_params,
                                session_data->req_data.ppm_helper_params.count);
            session_data->req_data.ppm_helper_params.ppm_params = NULL;
        }

        FreeSessionHttpData(session_handle);

        (void)SYSTEMUTIL_THR_MutexLock(&f_vwss_sp_vod_mutex);
        memset_s(session_data, sizeof(VWSS_SP_VOD_SESSION_DATA), 0, sizeof(VWSS_SP_VOD_SESSION_DATA));
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_vwss_sp_vod_mutex);
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid handle [%x]", session_handle));
    }

    return;
}


static SYSTEM_STATUS FillDwldPrgrsInfo(uint8_t* download_id, uint8_t* user_tag, VWS_JSON_Context_t *json)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA downld_prgrs_data = {0};
    uint8_t download_status[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();

    status = GetDwldPrgrsInfo(download_id, &downld_prgrs_data);

    if(status == VWSS_API_STATUS_OK)
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetDwldStatusString(downld_prgrs_data.download_status, download_status)))
        {
            VWSS_LOG_ERROR(("FillDwldPrgrsInfo  GetDwldStatusString failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json,
        MW_REQUEST_API_DOWNLOAD_PROGRESS_ID,
        (const char*) download_id)))
        {
            VWSS_LOG_ERROR(("FillDwldPrgrsInfo  VWS_Format_String_Property_To_JSON failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json,
        MW_REQUEST_API_DOWNLOAD_PROGRESS_USERTAG,
        (const char*) user_tag)))
        {
            VWSS_LOG_ERROR(("FillDwldPrgrsInfo  VWS_Format_String_Property_To_JSON failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json,
        DOWNLOAD_PROGRESS_DOWNLOAD_STATE,
        (const char*)download_status)))
        {
            VWSS_LOG_ERROR(("FillDwldPrgrsInfo  VWS_Format_String_Property_To_JSON failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json,
        DOWNLOAD_PROGRESS_DOWNLOAD_PERCENTAGE,
        (int32_t) downld_prgrs_data.download_percentage)))
        {
            VWSS_LOG_ERROR(("FillDwldPrgrsInfo  VWS_Format_Uint32_Property_To_JSON failed"));
        }
        else
        {
            VWSS_LOG_INFO(("FillDwldPrgrsInfo Json Fields adding Passed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetDwldStatusString(uint32_t download_status, uint8_t *status_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(download_status)
    {
        case DBP_BOOKING_STATUS_IN_PROGRESS:
        case DBP_BOOKING_STATUS_STARTING:
            if (!ERR_IS_OK(strncpy_s((char *)status_string, VWS_TEMP_STRING_LENGTH_64B,
                                  CTAP_DOWNLOAD_STATUS_DOWNLOADING,
                                  strnlen_s(CTAP_DOWNLOAD_STATUS_DOWNLOADING,VWS_TEMP_STRING_LENGTH_64B))))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Copying to status_string[%d] failed", download_status));
            }
            break;
        case DBP_BOOKING_STATUS_SUSPENDED:
            if (!ERR_IS_OK(strncpy_s((char *)status_string, VWS_TEMP_STRING_LENGTH_64B,
                                  CTAP_DOWNLOAD_STATUS_PAUSED,
                                  strnlen_s(CTAP_DOWNLOAD_STATUS_PAUSED,VWS_TEMP_STRING_LENGTH_64B))))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Copying to status_string[%d] failed", download_status));
            }
            break;
        case DBP_BOOKING_STATUS_ENDED:
            if (!ERR_IS_OK(strncpy_s((char *)status_string, VWS_TEMP_STRING_LENGTH_64B,
                                  CTAP_DOWNLOAD_STATUS_COMPLETED,
                                  strnlen_s(CTAP_DOWNLOAD_STATUS_COMPLETED,VWS_TEMP_STRING_LENGTH_64B))))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Copying to status_string[%d] failed", download_status));
            }
            break;
        case DBP_BOOKING_STATUS_BOOKED:
            if (!ERR_IS_OK(strncpy_s((char *)status_string, VWS_TEMP_STRING_LENGTH_64B,
                                  CTAP_DOWNLOAD_STATUS_PENDING,
                                  strnlen_s(CTAP_DOWNLOAD_STATUS_PENDING,VWS_TEMP_STRING_LENGTH_64B))))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Copying to status_string[%d] failed", download_status));
            }
            break;
        default:
            VWSS_LOG_ERROR(("Invalid Download Status"));
            break;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetDwldPrgrsInfo(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwnld_prgrs_info)
{
    SYSTEM_STATUS ret_status;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("GetDwldPrgrsInfo downloadId - [%s]",download_id));

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
    ret_status = GetDwnldPrgrsInfoPDL(download_id, dwnld_prgrs_info);
#else
    ret_status = GetDwnldPrgrsInfoABR(download_id, dwnld_prgrs_info);
#endif

    return ret_status;
}

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
static SYSTEM_STATUS GetDwnldPrgrsInfoPDL(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwld_prgrs_info)
{
    ULONG duration = 0U;
    uint8_t download_percentage = 0;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    XSTATUS         xstatus = XSTATUS_ERROR;
    LOCATOR         xtv_event_locator = {0};
    XTV_EVENT_RECORD_TIME_INFO record_time_info = {0};
    ULONG    prg_id = DBP_INVALID_PROGRAM_ID;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("GetDwnldPrgrsInfoPDL Entry"));

    if(!ERR_IS_OK(strncpy_s((char *)query_par.val.char_value, VWS_TEMP_STRING_LENGTH_128B,
      (const char *)download_id,
      strnlen_s((const char *)download_id,VWS_TEMP_STRING_LENGTH_128B))))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_IsDowloadEvent strncpy_s failed"));
    }
    else
    {
        /*  Get Program Id from  Download Id  */
        query_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;
        output_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
        ret_status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par);
        if( (ret_status == VWSS_API_STATUS_OK) && (output_par.val.int_value != 0))
        {
            prg_id = output_par.val.int_value;
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            (xtv_event_locator.loc).xtv_prog_id = prg_id;

            if((xstatus = ENGAPIXtvEimGetXTVEventRecordTimeInfo(&xtv_event_locator,&record_time_info)) != XSTATUS_OK)
            {
                VWSS_LOG_ERROR((" GetDwnldPrgrsInfoPDL ENGAPIXtvEimGetXTVEventRecordTimeInfo Failed"));
            }
            else
            {
                memset_s(&(query_par.val), sizeof(query_par.val), 0U, sizeof(query_par.val));
                /*  Get Duration from Program Id  */
                query_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
                query_par.val.int_value = prg_id;
                output_par.key_property = EMD_PLANNER_PROP_DURATION;
                if((ret_status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("GetDwnldPrgrsInfoPDL VWSS_SP_REF_VOD_GetDBProp Duration Failed"));
                }
                else
                {
                    VWSS_LOG_INFO(("GetDwnldPrgrsInfoPDL VWSS_SP_REF_VOD_GetDBProp Duration Passed [%d]",output_par.val.int_value));
                    duration = output_par.val.int_value;
                    /*  Get Download Status from Program Id  */
                    output_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS;
                    if((ret_status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)
                    {
                        VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_GetDBProp for Download Status Failed"));
                    }
                    else
                    {
                        download_percentage = ((record_time_info.xtv_event_record_duration*100)/duration);
                        VWSS_LOG_INFO(("GetDwnldPrgrsInfoPDL  download_percentage[%d]",download_percentage));
                        dwld_prgrs_info->download_percentage = download_percentage;
                        dwld_prgrs_info->download_status = output_par.val.int_value;
                    }
                }
                VWSS_LOG_INFO(("GetDwnldPrgrsInfoPDL Values::  duration - status [%d][%d ][%d]",
                     duration,record_time_info.xtv_event_record_duration,output_par.val.int_value));
            }
        }
    }
    return ret_status;
}
#else
static SYSTEM_STATUS GetDwnldPrgrsInfoABR(uint8_t *download_id, VWSS_SP_VOD_DOWNLOAD_PROGRESS_DATA *dwld_prgrs_info)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("GetDwnldPrgrsInfoABR Entry"));

    if (!ERR_IS_OK(strncpy_s((char *)query_par.val.char_value, VWS_TEMP_STRING_LENGTH_128B,
                                  (const char *)download_id,
                                  strnlen_s((const char *)download_id,VWS_TEMP_STRING_LENGTH_128B))))
    {
        VWSS_LOG_ERROR(("Copying to char_value[%s] failed", download_id));
    }
    else
    {
        /*  Get Download Percentage from Download Id  */
        query_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;
        output_par.key_property = EMD_PLANNER_PROP_DLD_PROG_PERCENTAGE;
        if((ret_status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_GetDBProp Download Percentage Failed"));
        }
        else
        {
            dwld_prgrs_info->download_percentage = output_par.val.int_value;
            VWSS_LOG_INFO(("GetDwnldPrgrsInfoABR Values::  percentage - [%d]",dwld_prgrs_info->download_percentage));
            /*  Get Download Status from Download Id  */
            output_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS;
            if((ret_status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("GetDwnldPrgrsInfoABR VWSS_SP_REF_VOD_GetDBProp Failed"));
            }
            else
            {
                dwld_prgrs_info->download_status = output_par.val.int_value;
                VWSS_LOG_INFO(("GetDwnldPrgrsInfoABR Values::  dwnld_status - [%d]",dwld_prgrs_info->download_status));
            }
        }
    }
    return ret_status;
}
#endif

static SYSTEM_STATUS ExtractContentIDToSessionData(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    size_t content_id_len = 0;
    uint32_t indx = 0U;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();

    if (GetIndexOfParamType(PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER,
                                                &session_data->req_data.ppm_helper_params,
                                                &indx) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("Content identifier index query failed...!!"));
    }
    else if ((content_id_len= strnlen_s((const char *)session_data->req_data.ppm_helper_params.ppm_params[indx].params.content_identifier,
                                                          MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)) == 0)
    {
        VWSS_LOG_ERROR(("Content identifier length is zero...!!"));
    }
    else if (!ERR_IS_OK(strncpy_s((char *)session_data->req_data.content_identifier, VWS_TEMP_STRING_LENGTH_128B,
                  (const char *)session_data->req_data.ppm_helper_params.ppm_params[indx].params.content_identifier,
                  content_id_len)))
    {
        VWSS_LOG_ERROR(("Copying content_identifier[%s] failed", session_data->req_data.ppm_helper_params.ppm_params[indx].params.content_identifier));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void SendPPMErrorResponse(SP_REF_PPM_RESPONSE *ppm_resp)
{
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle;
#endif /* THREAD_POOL_ENABLE */

    if(ppm_resp != NULL)
    {
                /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)VWSS_SP_REF_PPMExecuteRespHandler,
                                       (void *) ppm_resp,
                                       NULL,
                                       &job_handle);
#else
        VWSS_SP_REF_PPMExecuteRespHandler((void *)ppm_resp);
#endif /* THREAD_POOL_ENABLE */
    }
}
/* brief : PPM response listener */
static PPM_API_STATUS PPMExecuteListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    SP_REF_PPM_RESPONSE *ppm_resp = NULL;
    VWSS_SP_VOD_PPM_CB_PARAMS *vod_cb_params = (VWSS_SP_VOD_PPM_CB_PARAMS *)user_tag;
    VWSS_SP_VOD_SESSION_INPUT sm_input = VWSS_SP_VOD_SESSION_INPUT_NONE;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)vod_cb_params->session_handle;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_MIL(("PPM Execute Response Listener with STATUS[%d]", status));

    if(NULL == user_tag)
    {
        /*If usertag itself is not available then we don't have even client callback. So not sending any response*/
        if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
        {
           VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
        }
        return (PPM_API_STATUS_NOT_OK);
    }

    ppm_resp = (SP_REF_PPM_RESPONSE *)VWS_calloc(1, sizeof(SP_REF_PPM_RESPONSE));
    if(ppm_resp == NULL)
    {
        VWSS_LOG_ERROR(("Error VWS_alloc failed"));
        return (PPM_API_STATUS_NOT_OK);
    }

    ppm_resp->resp_clbk_prms = vod_cb_params->ref_lib_cb_params;
    ppm_resp->status = status;

    if (extra_info != NULL)
    {
        ppm_resp->type = extra_info->type;

       if(PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == ppm_resp->type)
       {
          if(NULL != extra_info->info.dest_identifier)
          {
             ppm_resp->extra_info_item = (char *)VWS_alloc(sizeof( PPM_API_RESPONSE_EXTRA_INFO));

             if(NULL != ppm_resp->extra_info_item)
             {
                strcpy_s(ppm_resp->extra_info_item, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                    (char *)extra_info->info.dest_identifier);
             }
             else
             {
                VWSS_LOG_ERROR(("Error VWS_alloc failed"));
             }
          }
          else
          {
             VWSS_LOG_ERROR(("Error dest_identifier is NULL in PPM Response"));
          }
       }
       else if(PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK == ppm_resp->type)
        {
            if((ppm_resp->extra_info_item = (uint32_t *)VWS_alloc(sizeof(uint32_t))) != NULL)
            {
                *((uint32_t *)ppm_resp->extra_info_item) = extra_info->info.conflict_mask;
            }
            else
            {
                VWSS_LOG_ERROR(("Error VWS_alloc failed"));
            }
        }
       else if(PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS == ppm_resp->type)
       {
            if((ppm_resp->extra_info_item = (PPM_API_DISK_DETAILS *)VWS_alloc(sizeof(PPM_API_DISK_DETAILS))) != NULL)
            {
                memcpy_s(ppm_resp->extra_info_item, sizeof(PPM_API_DISK_DETAILS), &(extra_info->info.disk_details),sizeof(PPM_API_DISK_DETAILS));
            }
            else
            {
                VWSS_LOG_ERROR(("Error VWS_alloc failed"));
            }
       }
       else
       {
            VWSS_LOG_INFO(("Unhandled type [%d]", ppm_resp->type));
       }
    }
    else
    {
        VWSS_LOG_ERROR(("Error PPM_API_RESPONSE_EXTRA_INFO is NULL"));
    }

    if(status == PPM_API_REQUEST_STATUS_OK)
    {
        SendPPMErrorResponse(ppm_resp);
        sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_COMPLETED;
    }
    else
    {
        /* In case of error, do the corrective action and send the responce.*/
        session_data->req_data.ppm_resp = ppm_resp;
        sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_FAILED;
    }

    if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
    {
       VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
    }

    SendSMInput(sm_input, vod_cb_params->session_handle);
    VWSS_SAFE_FREE(vod_cb_params);

    return (PPM_API_STATUS_OK);
}

static SYSTEMUTIL_JSON_Item CreateDownloadStatusPayload(const char* status_string, const char* error_reason)
{
    SYSTEMUTIL_JSON_Item     dld_status_payload = NULL;
    SYSTEMUTIL_JSON_Item item = NULL;

    VWSS_LOG_FN_ENTRY();

    dld_status_payload = SYSTEMUTIL_JSON_Item_CreateObject(f_vwss_sp_vod_sysutil_ctx);

    if (dld_status_payload != NULL)
    {
        if (NULL == (item = SYSTEMUTIL_JSON_Item_CreateString(status_string, f_vwss_sp_vod_sysutil_ctx)))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateString for status failed"));
            SYSTEMUTIL_JSON_Item_Delete(dld_status_payload);
            dld_status_payload = NULL;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Object_AddItem(dld_status_payload, "status", item))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Object_AddItem for status failed"));
            SYSTEMUTIL_JSON_Item_Delete(dld_status_payload);
            dld_status_payload = NULL;
        }
        else if ((error_reason != NULL) && (NULL == (item = SYSTEMUTIL_JSON_Item_CreateString(error_reason, f_vwss_sp_vod_sysutil_ctx))))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateString for error reason failed"));
            SYSTEMUTIL_JSON_Item_Delete(dld_status_payload);
            dld_status_payload = NULL;
        }
        else if ((error_reason != NULL) && (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Object_AddItem(dld_status_payload, "failureReason", item)))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Object_AddItem for error_reason failed"));
            SYSTEMUTIL_JSON_Item_Delete(dld_status_payload);
            dld_status_payload = NULL;
        }
        else
        {
            VWSS_LOG_INFO(("CreateDownloadStatusPayload Passed...!!"));
        }
    }

    return (dld_status_payload);
}

static SYSTEM_STATUS SendVODResponse(SESSION_HANDLE session_handle)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_ERROR vod_error = VWSS_SP_VOD_ERROR_NONE;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
    {
        VWSS_LOG_ERROR(("SendVODResponse VWS_JSON_Context_Init failed"));
        VWS_JSON_SendHttpResponse(session_data->req_data.callback_fn, session_data->req_data.user_data,
            HTTP_STATUS_CODE_500, HTTP_500_ERROR_JSON_RESP, NULL);
    }
    else
    {
        VWSS_LOG_MIL(("Sending error.Req[%d] Status[%d]",session_data->req_data.req_type, session_data->req_data.status));
        switch(session_data->req_data.req_type)
        {
            case VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING:
                if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_FETCH_METADATA_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_FETCH_METADATA_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_ADD_CTAP_BOOKING_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_ADD_LOCAL_BOOKING_FAILED;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unhandled error"));
                }
                break;

            case VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING:
                if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_DELETE_CTAP_BOOKING_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_DELETE_LOCAL_BOOKING_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_OK)
                {
                    vod_error = VWSS_SP_VOD_ERROR_NONE;
                    VWSS_LOG_INFO(("NO error"));
                }
                else
                {
                    VWSS_LOG_ERROR(("Unhandled error"));
                }
                break;

            case VWSS_SP_VOD_REQ_TYPE_PAUSE:
                if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_PAUSE_CTAP_STATUS_UPDATE_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_PAUSE_FAILED;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unhandled error"));
                }
                break;

            case VWSS_SP_VOD_REQ_TYPE_RESUME:
                if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_RESUME_CTAP_UPDATE_STATUS_FAILED;
                }
                else if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED)
                {
                    vod_error = VWSS_SP_VOD_ERROR_RESUME_FAILED;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unhandled error"));
                }
                break;

            default:
                VWSS_LOG_ERROR(("Unhandled operation [%d]", session_data->req_data.req_type));
                break;
        }
        json_resp.respCb = session_data->req_data.callback_fn;
        json_resp.userData = session_data->req_data.user_data;

        if(vod_error == VWSS_SP_VOD_ERROR_NONE)
        {
            VWS_JSON_SendHttpResponse(&(json_resp.respCb), json_resp.userData,HTTP_STATUS_CODE_200, "", NULL);
        }
        else
        {
            (void)FormVODErrorJsonResponse(&json_resp, vod_error);
        }

        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Term Failed "));
            ret_status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(vod_error);
    return ret_status;

}

static SYSTEM_STATUS FormVODErrorJsonResponse(VWS_JSON_Context_t *json_resp,
                                              VWSS_SP_VOD_ERROR status)
{
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    VWS_REF_ERROR_INFO err_info = {0};
    char * err_message[1] = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_ERROR(("status [%d]", status));

    err_info.err_msg_len = (unsigned short)1;
    err_info.err_msg = (char **)&err_message;
    if(json_resp)
    {
        switch (status)
        {
            case VWSS_SP_VOD_ERROR_FETCH_METADATA_FAILED:
                err_info.err_id = HTTP_403_ERROR_ID_METADATA_MISSING;
                err_message[0] = VWSS_SP_TEXT_VOD_INPUT_FETCH_METADATA_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_502);
            break;

            case VWSS_SP_VOD_ERROR_ADD_CTAP_BOOKING_FAILED:
                err_info.err_id = HTTP_403_ERROR_ID_SYSTEM_NOT_READY;
                err_message[0] = VWSS_SP_TEXT_VOD_INPUT_ADD_CTAP_BOOKING_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_503);
            break;

            case VWSS_SP_VOD_ERROR_ADD_LOCAL_BOOKING_FAILED:
                err_info.err_id = HTTP_403_ERROR_ID_OPERATION_NOT_SUPPORTED;
                err_message[0] = VWSS_SP_TEXT_VOD_INPUT_ADD_LOCAL_BOOKING_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_403);
            break;

            case VWSS_SP_VOD_ERROR_DELETE_CTAP_BOOKING_FAILED:
                err_info.err_id = HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND;
                err_message[0] = VWSS_SP_TEXT_VOD_INPUT_DELETE_CTAP_BOOKING_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_404);
            break;

            case VWSS_SP_VOD_ERROR_DELETE_LOCAL_BOOKING_FAILED:
                err_info.err_id = HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND;
                err_message[0] = VWSS_SP_TEXT_VOD_INPUT_DELETE_LOCAL_BOOKING_FAILED;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_404);
            break;

            default:
                err_info.err_id = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
                err_message[0] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
                VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_500);
            break;
        }

        api_status = VWS_Format_REF_Error_To_JSON(json_resp, &err_info);
    }

    VWSS_LOG_FN_EXIT(api_status);
    return api_status;
}

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
static void CMDCMetadataCallback(SYSTEM_STATUS status, const VWSS_SP_VOD_CMDC_METADATA *const vod_metadata,void* user_data)
{
    VOD_CMDC_METADATA *vod_cmdc_metadata = NULL;
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle;
#endif /* THREAD_POOL_ENABLE */

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("CMDCMetadataCallback Status[%d]", status));

    vod_cmdc_metadata = (VOD_CMDC_METADATA *)VWS_calloc( 1, sizeof(VOD_CMDC_METADATA));

    if(vod_cmdc_metadata != NULL)
    {
        vod_cmdc_metadata->session_handle = (SESSION_HANDLE)user_data;
        vod_cmdc_metadata->status = status;

        if((status == VWSS_API_STATUS_OK) &&
            (vod_metadata != NULL))
        {
            (void)memcpy_s(&vod_cmdc_metadata->vod_metadata,sizeof(VWSS_SP_VOD_CMDC_METADATA),vod_metadata,sizeof(VWSS_SP_VOD_CMDC_METADATA));
        }

#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)CMDCMetadataResponseHandler,
                                       (void *) vod_cmdc_metadata,
                                       NULL,
                                       &job_handle);
#else
        CMDCMetadataResponseHandler((void *)vod_cmdc_metadata);
#endif /* THREAD_POOL_ENABLE */
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_calloc failed "));
    }

    return;
}

static SYSTEM_STATUS CMDCMetadataResponseHandler(void *vod_cmdc_metadata)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    VOD_CMDC_METADATA *metadata = (VOD_CMDC_METADATA *)vod_cmdc_metadata;
    PPM_API_IP_EVENT_INFO *ip_event_info = NULL;
    uint32_t index = 0U;
    PPM_API_STRING *ppm_string = NULL;
    uint8_t *out = NULL;
    VWSS_SP_VOD_SM_THREAD_INPUT vod_input = {0};
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;

    VWSS_DECLARE_FN();

    if(metadata != NULL)
    {
        VWSS_LOG_INFO(("contentID[%s]", metadata->vod_metadata.content_id));
        VWSS_LOG_INFO(("assetID[%s]", metadata->vod_metadata.asset_id));
        VWSS_LOG_INFO(("assetURI[%s]", metadata->vod_metadata.asset_uri));
        VWSS_LOG_INFO(("oecmURL[%s]", metadata->vod_metadata.oecm_url));

        vod_input.session_handle = metadata->session_handle;

        if(metadata->status == VWSS_API_STATUS_OK)
        {
            session_data = (VWSS_SP_VOD_SESSION_DATA*)vod_input.session_handle;

            if(UpdateContentIdentifier((const uint8_t*)metadata->vod_metadata.content_id, VWS_TEMP_STRING_LENGTH_64B, vod_input.session_handle) != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("UpdateContentIdentifier failed "));
            }
            else if(GetIndexOfParamType(PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION,
                                                        &session_data->req_data.ppm_helper_params,
                                                        &index) == VWSS_API_STATUS_OK)
            {
                ip_event_info = session_data->req_data.ppm_helper_params.ppm_params[index].params.ip_event_info;

                if(VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->oecm_url, metadata->vod_metadata.oecm_url, VWS_TEMP_STRING_LENGTH_256B))
                {
                    VWSS_LOG_ERROR(("FormPPMApiString() failed for oecmUrl string[%s]", metadata->vod_metadata.oecm_url));
                }
                if(VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->asset_id, metadata->vod_metadata.asset_id, VWS_TEMP_STRING_LENGTH_64B))
                {
                    VWSS_LOG_ERROR(("FormPPMApiString() failed for assetID string[%s]", metadata->vod_metadata.asset_id));
                }
                if(VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->url, metadata->vod_metadata.asset_uri, VWS_TEMP_STRING_LENGTH_256B))
                {
                    VWSS_LOG_ERROR(("FormPPMApiString() failed for url string[%s]", metadata->vod_metadata.asset_uri));
                }
                else
                {
                    if(NULL != (ppm_string = VWS_calloc( 1, sizeof(PPM_API_STRING))))
                    {
                        out = (uint8_t *)VWS_calloc( 1, VWS_TEMP_STRING_LENGTH_256B);

                        if(NULL != out)
                        {
                            ppm_string->string_len = hfecm_base64_decode(out,metadata->vod_metadata.fecm_url,
                                                                                                strnlen_s((const char*)metadata->vod_metadata.fecm_url, VWS_TEMP_STRING_LENGTH_256B));
                            ppm_string->pString =out;
                            ip_event_info->fecm = ppm_string;
                            status = VWSS_API_STATUS_OK;
                        }
                        else
                        {
                            VWSS_LOG_ERROR(("Not able to allocate memory "));
                            VWSS_SAFE_FREE(ppm_string);
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Not able to allocate memory "));
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("IP_EVENT_INFORMATION is not present "));
            }
        }

        VWSS_SAFE_FREE(metadata);
    }

    if(status == VWSS_API_STATUS_OK)
    {
        vod_input.input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION;
    }
    else
    {
        vod_input.input = VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA_FAILED;
    }
    HandleVODInput(&vod_input);

    return VWSS_API_STATUS_OK;
}
#endif

static SYSTEM_STATUS UpdateContentIdentifier(const uint8_t* src_str, uint32_t src_str_len, SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    uint8_t *content_identifier = NULL;
    CU_CONTENT_REFERENCE content_ref = {0};
    void *content_data = NULL;
    uint32_t indx = 0U;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
#ifndef FEATURE_VOD_DOWNLOAD_USING_CMDC
    uint8_t *temp_str = NULL;
    uint8_t temp_content_identifier[VWS_TEMP_STRING_LENGTH_128B] = {0};
#endif

    VWSS_DECLARE_FN();

    if(GetIndexOfParamType(PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER,
                                                &session_data->req_data.ppm_helper_params,
                                                &indx) == VWSS_API_STATUS_OK)
    {
        content_identifier = session_data->req_data.ppm_helper_params.ppm_params[indx].params.content_identifier;
        if(content_identifier != NULL)
        {
            memset_s(content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0U, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
            content_ref.content_id = (unsigned char*)src_str;
            content_ref.content_instance_id = (unsigned char*)src_str;
#else
            (void)memcpy_s(&temp_content_identifier[0], VWS_TEMP_STRING_LENGTH_128B, src_str, src_str_len);
            /* split content id and content instance id */
            temp_str = (uint8_t*)strrchr((const char*)temp_content_identifier, '~');
            if (temp_str != NULL)
            {
                temp_str[0] = 0;
                content_ref.content_id = temp_content_identifier;
                temp_str++;
                content_ref.content_instance_id = &temp_str[0];
            }
            else
            {
                content_ref.content_id = (unsigned char*)src_str;
                content_ref.content_instance_id = (unsigned char*)src_str;
                VWSS_LOG_INFO(("content Id and content Instance Id are same "));
            }

            VWSS_LOG_INFO(("content_id [%s] content_instance_id [%s]", content_ref.content_id, content_ref.content_instance_id));
#endif
            content_data = &content_ref;

            if (OK == (CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                                            CU_CONTENT_TYPE_VOD, content_data, content_identifier,
                                                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
            {
                VWSS_LOG_INFO(("content_identifier[%s]", content_identifier));

                session_data->req_data.ppm_helper_params.ppm_params[indx].params.content_identifier = content_identifier;
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to GetEventContentIdentifer"));
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Content Identifier data not available "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetIndexOfParamType(PPM_API_PARAMETER_TYPE type,
                        const PPM_HELPER_PARAMS *ppm_helper_params, uint32_t *indx)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    uint32_t l_index = 0U;

    for(l_index=0U; l_index<ppm_helper_params->count; l_index++)
    {
        if(ppm_helper_params->ppm_params[l_index].parameter_type == type)
        {
            *indx = l_index;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    return status;
}

static void SendSMInput(VWSS_SP_VOD_SESSION_INPUT input, SESSION_HANDLE session_handle)
{
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle;
#endif /* THREAD_POOL_ENABLE */
    VWSS_SP_VOD_SM_THREAD_INPUT *sm_thread_input = NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO((" Input [%d]", input));

    if((sm_thread_input = VWS_calloc(1, sizeof(VWSS_SP_VOD_SM_THREAD_INPUT))) == NULL)
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for sm_thread_input"));
    }
    else
    {
        sm_thread_input->session_handle = session_handle;
        sm_thread_input->input = input;

#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)HandleStateTransition,
                                       (void *)sm_thread_input,
                                       NULL,
                                       &job_handle);
#else
        HandleStateTransition(sm_thread_input);
#endif /* THREAD_POOL_ENABLE */
    }

}

static SYSTEM_STATUS HandleStateTransition(void *data)
{
    VWSS_SP_VOD_SM_THREAD_INPUT *input = (VWSS_SP_VOD_SM_THREAD_INPUT*)data;

    if(input != NULL)
    {
        HandleVODInput(input);
    }
    VWSS_SAFE_FREE(input);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleVODInput(VWSS_SP_VOD_SM_THREAD_INPUT *vod_input)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    uint16_t client_arr_index = 0U;
    VWSS_SP_VOD_ENTRY *vod_entry = f_vwss_sp_vod_obj.entry;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)vod_input->session_handle;

    VWSS_DECLARE_FN();

    VWSS_LOG_MIL(("Req [%d] input[%d] session state[%d]",session_data->req_data.req_type, vod_input->input, session_data->session_state));

    for (client_arr_index = 0U; client_arr_index < f_vwss_sp_vod_obj.no_of_entry; client_arr_index++)
    {
        if((vod_entry[client_arr_index].internal_state == session_data->session_state) &&
            (vod_entry[client_arr_index].input == vod_input->input))
        {
            ret_status = vod_entry[client_arr_index].action(vod_input->session_handle);

            if(ret_status == VWSS_API_STATUS_OK)
            {
                session_data->session_state = vod_entry[client_arr_index].internal_new_state;
                VWSS_LOG_INFO(("State set to [%d]", session_data->session_state));
                break;
            }
            else
            {
                VWSS_LOG_ERROR(("Action failed:session_state[%d], new_state[%d],Input[%d] ",
                               session_data->session_state,
                               vod_entry->internal_new_state, vod_input->input));
            }
        }
    }

    if((client_arr_index == f_vwss_sp_vod_obj.no_of_entry) && (ret_status == VWSS_API_STATUS_ERROR))
    {
        VWSS_LOG_ERROR(("No Handling for :session_state[%d],Input[%d] ",
                            session_data->session_state,vod_input->input));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* This function copies normal input string to PPM API string format*/
static SYSTEM_STATUS FormPPMApiString(PPM_API_STRING **ppm_string, uint8_t *input_string, ULONG str_len)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    size_t size = strnlen_s((const char *)input_string, str_len);

    VWSS_LOG_FN_ENTRY();

    if(NULL != (*ppm_string = VWS_calloc(1, sizeof(PPM_API_STRING))))
    {
        if(NULL != ((*ppm_string)->pString = VWS_calloc(1, (size + 1))))
        {
            if(ERR_IS_OK(strncpy_s((char *)(*ppm_string)->pString, (size + 1), (const char *)input_string, size)))
            {
                (*ppm_string)->string_len = size;
                status = VWSS_API_STATUS_OK;
            }
        }
    }

    if(status != VWSS_API_STATUS_OK)
    {
        if(*ppm_string != NULL)
        {
            VWSS_SAFE_FREE((*ppm_string)->pString);
        }
        VWSS_SAFE_FREE(*ppm_string);
        VWSS_LOG_ERROR(("VWS_calloc failed for output_string"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddCTAPBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char path[VOD_MAX_URL_LENGTH]={0};
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("AddCTAPBooking"));

    snprintf(path, VOD_MAX_URL_LENGTH, "%s?%s%s~%s", CTAP_BOOKING_PREFIX, INSTANCE_ID_FORMAT,
                session_data->req_data.content_identifier, CTAP_BOOKING_POSTFIX);

    status = SendHttpRequest(path, VWSS_SP_VOD_HTTP_REQ_TYPE_POST_AGG_BOOKING, NULL, session_handle);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DeleteCTAPBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char path[VOD_MAX_URL_LENGTH]={0};
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("DeleteCTAPBooking"));

    if(session_data->req_data.download_id != NULL)
    {
        snprintf(path, VOD_MAX_URL_LENGTH,
                                        "%s/%s",
                                        CTAP_BOOKING_PREFIX,
                                        session_data->req_data.download_id);

        status = SendHttpRequest(path, VWSS_SP_VOD_HTTP_REQ_TYPE_POST_DELETE_BOOKING, NULL, session_handle);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static const char* GetErrorReason(uint32_t error_code)
{
    const char* error_reason = NULL;

    switch (error_code)
    {
        case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
            error_reason = "ERR_NO_DATA";
        break;

        case XSTATUS_IP_ERR_SERVER_ERROR:
            error_reason = "ERR_SERVER_ERROR";
        break;

        case XSTATUS_IP_ERR_REQUEST_TIMEOUT:
            error_reason = "ERR_CONNECTION_TIMEDOUT";
        break;

        case XSTATUS_IP_ERR_BAD_REQUEST:
            error_reason = "ERR_BAD_REQUEST";
        break;

        case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
            error_reason = "ERR_ACCESS_FORBIDDEN";
        break;

        case XSTATUS_LIC_FETCH_BAD_REQUEST:
        case XSTATUS_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE:
        case XSTATUS_LIC_FETCH_IP_ERRROR_UNSPECIFIED:
            error_reason = "ERR_LICENSE_FETCH_FAILED";
        break;

        case XSTATUS_LIC_FETCH_NOT_ENTITLED:
            error_reason = "ERR_LICENSE_FETCH_FORBIDDEN";
        break;

        case XSTATUS_LIC_FETCH_INVALID_TOKEN:
        case XSTATUS_LIC_FETCH_EXPIRED_TOKEN:
            error_reason = "ERR_LICENSE_FETCH_TOKEN_INVALID";
        break;

        case XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_SERVER_ERROR:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT:
        case XSTATUS_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED:
            error_reason = "ERR_LICENSE_FETCH_TOKEN_FAILED";
        break;

        case XSTATUS_KEY_UPDATE_CDM_ERR_TYPE_ERROR:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED:
        case XSTATUS_KEY_UPDATE_CDM_ERR_INVALID_STATE:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT:
        case XSTATUS_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND:
        case XSTATUS_KEY_UPDATE_CDM_ERR_NO_KEY:
        case XSTATUS_KEY_UPDATE_CDM_ERR_RANGE_ERR:
        case XSTATUS_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR:
            error_reason = "ERR_LICENSE_CDM_PROCESSING_ERROR";
        break;

        case XSTATUS_IP_ERR_FILE_ERROR:
        default:
            error_reason = "ERR_INTERNAL_ERROR";
        break;
    }

    return (error_reason);
}

static SYSTEM_STATUS SetCTAPDwnldStatus(SESSION_HANDLE session_handle,
                                                                const char* dwnld_status,
                                                                VWSS_SP_VOD_HTTP_REQ_TYPE http_req_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char path[VOD_MAX_URL_LENGTH]={0};
    SYSTEMUTIL_JSON_Item json_payload = NULL;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    const char *error_reason = NULL;

    VWSS_DECLARE_FN();

    if(session_data->req_data.download_id != NULL)
    {
        snprintf(path, VOD_MAX_URL_LENGTH,
                            "%s/%s/%s",
                            CTAP_BOOKING_PREFIX,
                            session_data->req_data.download_id,
                            CTAP_DOWNLOAD_STATUS);

        if (session_data->req_data.dwnld_status_data.reason == PPM_API_SESSION_STATUS_ERROR_OCCURED)
        {
            error_reason = GetErrorReason(session_data->req_data.dwnld_status_data.data.data1);
        }

        if((json_payload = CreateDownloadStatusPayload(dwnld_status, error_reason)) != NULL)
        {
            VWSS_LOG_INFO(("SetCTAPDwnldStatus : [%s] error_reason : [%s]", dwnld_status, ((error_reason != NULL) ? error_reason : " ")));
            status = SendHttpRequest(path, http_req_type, json_payload, session_handle);
            SYSTEMUTIL_JSON_Item_Delete(json_payload);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS UpdateDownloadStatus(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STATUS cu_status = ERROR;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};

    VWSS_DECLARE_FN();

    session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    do
    {
        cu_status = CU_GetContentReference(session_data->req_data.content_identifier,
                                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                                    (void *)&prog_id,
                                                    sizeof(prog_id));
        if ((OK != cu_status)||(prog_id == DBP_INVALID_PROGRAM_ID))
        {
            VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
            break;
        }

        /*  Get Download Id from Program Id  */
        query_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
        query_par.val.int_value = prog_id;
        output_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;

        if((VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par) != VWSS_API_STATUS_OK)||(output_par.val.char_value[0] == 0))
        {
            VWSS_LOG_ERROR(("UpdateDownloadStatus VWSS_SP_REF_VOD_GetDBProp failed to get download id"));
            break;
        }
        else if(!ERR_IS_OK(strncpy_s((char *)session_data->req_data.download_id, VWS_TEMP_STRING_LENGTH_64B,
                          (const char *)output_par.val.char_value,
                          strnlen_s((const char *)output_par.val.char_value,VWS_TEMP_STRING_LENGTH_64B))))
        {
            VWSS_LOG_ERROR(("UpdateDownloadStatus strncpy for download_id failed"));
            break;
        }

        switch(session_data->req_data.dwnld_status_data.reason)
        {
            case PPM_API_SESSION_STATUS_STARTED:
                status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_DOWNLOADING,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS);
                break;

            case PPM_API_SESSION_STATUS_COMPLETED:
                status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_COMPLETED,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS);
                break;

            case PPM_API_SESSION_STATUS_ERROR_OCCURED:
                status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_FAILED,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS);
                break;

            case PPM_API_SESSION_STATUS_STOPPED:
                if(session_data->req_data.dwnld_status_data.data.data1 == PPM_API_SESSION_SUSPEND_REASON_DEFERRED)
                {
                    status = SetCTAPDwnldStatus(session_handle,
                                            CTAP_DOWNLOAD_STATUS_PENDING,
                                            VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS);
                }
                else if(session_data->req_data.dwnld_status_data.data.data1 != PPM_API_SESSION_SUSPEND_REASON_STOPPED_FOR_DELETION)
                {
                    status = SetCTAPDwnldStatus(session_handle,
                                            CTAP_DOWNLOAD_STATUS_PAUSED,
                                            VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS);
                }
                else
                {
                    VWSS_LOG_INFO(("STOP is part of destroy. No need to update status"));
                }
                break;

            case PPM_API_SESSION_STATUS_WAITING_FOR_RETRY:
            case PPM_API_SESSION_STATUS_RETRY_ATTEMPT:
            case PPM_API_SESSION_STATUS_DESTROYED:
            case PPM_API_SESSION_STATUS_PROGRESS:
                break;
            default:
                VWSS_LOG_ERROR(("UpdateDownloadStatus Invalid Status to update [%d]", session_data->req_data.dwnld_status_data.reason));
                break;
        }
    }while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS HandleInputFetchMetadata(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
#endif

    VWSS_DECLARE_FN();

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
    VWSS_LOG_INFO(("Calling VWSS_SP_REF_VOD_CMDC_FetchMetadata content_identifier[%s]", session_data->req_data.content_identifier));
    status = VWSS_SP_REF_VOD_CMDC_FetchMetadata(session_data->req_data.content_identifier, CMDCMetadataCallback, (void*)session_handle);
#endif

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_FETCH_METADATA_FAILED,session_handle);
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleInputCTAPOperation(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleInputCTAPOperation "));

    switch(session_data->req_data.req_type)
    {
        case VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING:
            status = AddCTAPBooking(session_handle);
            break;

        case VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING:
            status = DeleteCTAPBooking(session_handle);
            break;

        case VWSS_SP_VOD_REQ_TYPE_PAUSE:
            status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_PAUSED,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_PAUSE_DOWNLOAD);
            break;

        case VWSS_SP_VOD_REQ_TYPE_RESUME:
            status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_DOWNLOADING,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_RESUME_DOWNLOAD);
            break;

        case VWSS_SP_VOD_REQ_TYPE_UPDATE_DOWNLOAD_STATUS:
            status = UpdateDownloadStatus(session_handle);
            break;

        default:
            VWSS_LOG_INFO(("Invalid request: [%d]", session_data->req_data.req_type));
            break;
    }

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
static SYSTEM_STATUS HandleInputLocalOperation(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleInputLocalOperation "));

    if(session_data->req_data.ppm_helper_params.ppm_params == NULL)
    {
        /* No local operation to be done*/
        VWSS_LOG_INFO(("No Local operation required"));
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_RESET_STATE, session_handle);
    }
    else
    {
        do
        {
#ifndef FEATURE_VOD_DOWNLOAD_USING_CMDC
            if (session_data->req_data.req_type == VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING)
            {
                if (UpdateContentIdentifier((const uint8_t*)&session_data->req_data.content_identifier[0], VWS_TEMP_STRING_LENGTH_128B, session_handle) != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("UpdateContentIdentifier failed "));
                    break;
                }
            }
#endif

            if ((PPM_HELPER_Execute(&session_data->req_data.ppm_helper_params, &request_handle)) == PPM_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("PPM_HELPER_Execute Success!!"));
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("PPM_HELPER_Execute Failed"));
            }
        }while(FALSE);

        if(status != VWSS_API_STATUS_OK)
        {
            SendSMInput(VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION_FAILED, session_handle);
        }
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleInputLocalOperationCompleted(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("HandleInputLocalOperationCompleted "));

    SendSMInput(VWSS_SP_VOD_SESSION_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS HandleInputFetchMetadataFailure(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleInputFetchMetadataFailure "));

    session_data->req_data.status = VWSS_SP_VOD_REQUEST_STATUS_FETCH_METADATA_FAILED;

    SendSMInput(VWSS_SP_VOD_SESSION_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS HandleInputCTAPOperationFailed(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleInputCTAPOperationFailed "));

    session_data->req_data.status = VWSS_SP_VOD_REQUEST_STATUS_CTAP_OPERATION_FAILED;

    SendSMInput(VWSS_SP_VOD_SESSION_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS HandleInputLocalOperationFailed(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleInputLocalOperationFailed "));

    session_data->req_data.status = VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED;

    /* Do the corrective ation*/
    switch(session_data->req_data.req_type)
    {
        case VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING:
            VWSS_LOG_ERROR(("Local booking Failed. Removing CTAP entry"));
            status = DeleteCTAPBooking(session_handle);
            break;

        case VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING:
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Delete local booking failed"));
            break;

        case VWSS_SP_VOD_REQ_TYPE_PAUSE:
            VWSS_LOG_ERROR(("Local Pause Failed. Reverting CTAP status to downloading"));
            status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_DOWNLOADING,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_RESUME_DOWNLOAD);
            break;

        case VWSS_SP_VOD_REQ_TYPE_RESUME:
            VWSS_LOG_ERROR(("Local Resume Failed. Reverting CTAP status to PAUSED"));
            status = SetCTAPDwnldStatus(session_handle,
                                        CTAP_DOWNLOAD_STATUS_PAUSED,
                                        VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_PAUSE_DOWNLOAD);
            break;

        default:
            VWSS_LOG_INFO(("Invalid request: [%d]", session_data->req_data.req_type));
            break;
    }

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_RESET_STATE, session_handle);
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS HandleInputResetState(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("HandleInputResetState"));

    if(session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_OK)
    {
        if((session_data->req_data.req_type == VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING) &&
            (session_data->session_state == VWSS_SP_VOD_SESSION_STATE_HANDLING_LOCAL_OPERATION))
        {
            VWSS_LOG_INFO(("Only CTAP booking deleted"));
            SendVODResponse(session_handle);
        }
    }
    else
    {
        if(session_data->req_data.req_type != VWSS_SP_VOD_REQ_TYPE_UPDATE_DOWNLOAD_STATUS)
        {
            if((session_data->req_data.status == VWSS_SP_VOD_REQUEST_STATUS_LOCAL_OPERATION_FAILED)&&
                (session_data->req_data.ppm_resp != NULL))
            {
                SendPPMErrorResponse(session_data->req_data.ppm_resp);
            }
            else
            {
                SendVODResponse(session_handle);
            }
        }
    }

    DestroySession(session_handle);

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS HandleInputTLCMode(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("HandleInputTLCMode"));

    if (session_data->req_data.req_type == VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING)
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION, session_handle);
        /* Add download event to delete table */
        if (VWSS_API_STATUS_OK != AddItemToDeleteTable(session_data->req_data.download_id))
        {
            VWSS_LOG_ERROR(("AddItemToDeleteTable dailed for download_id[%s]", session_data->req_data.download_id));
        }
    }
    else
    {
        SendSMInput(VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static size_t HttpDataReadCallbackForVODBooking(char *buffer, size_t size, size_t n_items, void *in_stream)
{
    VWSS_LOG_FN_ENTRY();

    size_t len = 0;

    len = strnlen_s((const char *)in_stream, (size*n_items));

    VWSS_LOG_INFO(("size %d, nitems %d, length %d", size, n_items, len));

    memcpy_s((void *)buffer, (size*n_items),(const void *)in_stream, len);

    VWSS_LOG_FN_EXIT(len);
    return len;
}

static SYSTEM_STATUS SendHttpRequest(char* path,
                                            VWSS_SP_VOD_HTTP_REQ_TYPE req_type,
                                            SYSTEMUTIL_JSON_Item payload,
                                            SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char url[VOD_MAX_URL_LENGTH] = {0};
    HTTP_API_Slist_t **header_list;
    uint32_t payload_size = 0U;
    HTTP_REQUEST_METHOD request = HTTP_REQUEST_METHOD_POST;
    HTTP_OPTION_VALUES headers[10U] = {{0}};
    uint8_t nb_headers = 0U;
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    HTTP_API_Handle_t *http_session_handle;

    VWSS_LOG_FN_ENTRY();

    header_list = &session_data->http_data.header_list;
    *header_list = NULL;

    switch(req_type)
    {
        case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS:
        case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_PAUSE_DOWNLOAD:
        case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_RESUME_DOWNLOAD:
        {
            request = HTTP_REQUEST_METHOD_PUT;

            if(payload != NULL)
            {
                if((session_data->http_data.payload = SYSTEMUTIL_JSON_Print(payload, f_vwss_sp_vod_sysutil_ctx)) != NULL)
                {
                    payload_size = (uint32_t)strnlen_s((const char *)session_data->http_data.payload, VOD_MAX_PAYLOAD_LEN);

                    VWSS_LOG_INFO(("body len %d, body : \n%s",payload_size,session_data->http_data.payload));

                    if((*header_list = HTTP_API_SlistAppend(*header_list,"Content-Type:application/json")) == NULL)
                    {
                        VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Content-Type to header failed"));
                    }
                    else if((*header_list = HTTP_API_SlistAppend(*header_list,"Accept:application/json")) == NULL)
                    {
                        VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Accept: application/json to header failed"));
                    }
                    else if((*header_list = HTTP_API_SlistAppend(*header_list,"Expect:")) == NULL)
                    {
                        VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Expect: header failed"));
                    }
                    else
                    {
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER,(void*)*header_list};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READDATA,(void*)session_data->http_data.payload};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_INFILESIZE,(void*)payload_size};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READFUNCTION,(void*)HttpDataReadCallbackForVODBooking};
                        status = VWSS_API_STATUS_OK;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Print failed"));
                }
            }
        }
        break;

        case VWSS_SP_VOD_HTTP_REQ_TYPE_POST_AGG_BOOKING:
        {
            request = HTTP_REQUEST_METHOD_POST;
            if((*header_list = HTTP_API_SlistAppend(*header_list,"Expect:")) == NULL)
            {
                VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Expect: header failed"));
            }
            else if((*header_list = HTTP_API_SlistAppend(*header_list,"Content-Length: 0")) == NULL)
            {
                VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Content-Length: header failed"));
            }
            else
            {
                headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER,(void*)*header_list};
                status = VWSS_API_STATUS_OK;
            }
        }
        break;

        case VWSS_SP_VOD_HTTP_REQ_TYPE_POST_DELETE_BOOKING:
        {
            request = HTTP_REQUEST_METHOD_DELETE;

            if((*header_list = HTTP_API_SlistAppend(*header_list,"Expect:")) == NULL)
            {
                VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Expect: header failed"));
            }
            else if((*header_list = HTTP_API_SlistAppend(*header_list,"Content-Length: 0")) == NULL)
            {
                VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Content-Length: header failed"));
            }
            else
            {
                headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER,(void*)*header_list};
                status = VWSS_API_STATUS_OK;
            }
        }
        break;

        default:
            VWSS_LOG_ERROR(("Unknown request [%d]", req_type));
            break;
    }

    if(status == VWSS_API_STATUS_OK)
    {
        session_data->http_data.req_type = req_type;
        snprintf((char*)url, VOD_MAX_URL_LENGTH, "http://localhost:%u/%s",VWSC_GET_HTTPSERVER_PORTNUM(),path);

        VWSS_LOG_INFO (("HTTPCLIENT_SendAsyncRequest URL <%s> req[%d]", url, session_data->req_data.req_type));
        if (OK != HTTPCLIENT_API_SendAsyncRequest((uint8_t *)url,
                                        HttpAsyncNotificationCBForVODBooking,
                                        HttpWriteCBForVODBooking,
                                        HttpHeaderCBForVODBooking,
                                        request,
                                        (ULONG)session_handle,
                                        headers,
                                        (const USHORT)nb_headers, &http_session_handle))
        {
            VWSS_LOG_ERROR(("Sending http request failed req[%s]", url));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static size_t HttpWriteCBForVODBooking(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    size_t length = 0;
    size_t realloc_size = 0U;
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;

    VWSS_LOG_FN_ENTRY();

    if(userdata != NULL)
    {
        session_data = (VWSS_SP_VOD_SESSION_DATA*)userdata;

        length = (size * nmemb);

        if ((length > 0)&&(buffer != NULL))
        {
            if (NULL != session_data->http_data.http_response_buffer)
            {
                realloc_size = session_data->http_data.http_response_buffer_len + length;
                /* Reallocating the buffer if response data comes chunk by chunk */
                session_data->http_data.http_response_buffer = (uint8_t*)VWS_realloc(session_data->http_data.http_response_buffer, realloc_size);
            }
            else
            {
                /* Considers the first chunk of http response */
                session_data->http_data.http_response_buffer = (uint8_t*)VWS_calloc(nmemb, size);
            }

            if (session_data->http_data.http_response_buffer != NULL)
            {
                /* Copy the chunk received newly from the 'buffer' */
                memcpy_s((session_data->http_data.http_response_buffer + session_data->http_data.http_response_buffer_len),
                    length, buffer, length);
                session_data->http_data.http_response_buffer_len += length;
            }
            else
            {
                length = 0;
                VWSS_LOG_ERROR(("HTTP Response buffer memory allocation failed, Alloc size:%u",length));
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Userdata NULL or invalid session handle"));
    }

    VWSS_LOG_FN_EXIT(length);
    return length;
}

static size_t HttpHeaderCBForVODBooking(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForVODBooking( HTTP_API_Handle_t *http_session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    VWSS_SP_VOD_HTTP_ASYNC_RESP *async_response = NULL;
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle;
#endif /* THREAD_POOL_ENABLE */

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HttpAsyncNotificationCBForVODBooking is called event [%d] status[%x]",event,status));

    async_response = (VWSS_SP_VOD_HTTP_ASYNC_RESP *)VWS_calloc(1, sizeof(VWSS_SP_VOD_HTTP_ASYNC_RESP));
    if (async_response != NULL)
    {
        async_response->http_session_hdl = http_session_handle;
        async_response->event = event;
        if(userData != NULL)
        {
            async_response->session_handle = (SESSION_HANDLE)userData;
        }

        /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)HttpAsyncResponseHandler,
                                   (void *) async_response,
                                   NULL,
                                   &job_handle);
#else
        HttpAsyncResponseHandler((void *)async_response);
#endif /* THREAD_POOL_ENABLE */
    }

    return;
}

static void HttpAsyncResponseHandler( void *resp)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    VWSS_SP_VOD_HTTP_ASYNC_RESP *async_resp = (VWSS_SP_VOD_HTTP_ASYNC_RESP *)resp;
    ULONG http_code = 0U;
    VWSS_SP_VOD_HTTP_REQ_TYPE http_req = VWSS_SP_VOD_HTTP_REQ_TYPE_NONE;
    SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    VWSS_SP_VOD_SESSION_DATA *session_data = NULL;

    VWSS_DECLARE_FN();

    if(async_resp != NULL)
    {
        session_handle = async_resp->session_handle;
        session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

        http_req = session_data->http_data.req_type;

        HTTP_API_GetInfo(async_resp->http_session_hdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);

        VWSS_LOG_MIL(("Req[%d] HttpReq [%d] HTTP event [%d] Response code[%d]", session_data->req_data.req_type, http_req, async_resp->event, http_code));

        switch(http_req)
        {
            case VWSS_SP_VOD_HTTP_REQ_TYPE_POST_AGG_BOOKING:
            {
                if((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == async_resp->event) &&
                                (HTTP_STATUS_CODE_201 == http_code) &&
                                (session_data->http_data.http_response_buffer != NULL))
                {
                    status = ParseCTAPBookingResponse(session_data->http_data.http_response_buffer, session_handle);
                }
                else
                {
                    VWSS_LOG_ERROR(("Http retured error: Event [%d] HttpCode[%d]", async_resp->event, http_code));
                }
            }
            break;

            case VWSS_SP_VOD_HTTP_REQ_TYPE_POST_DELETE_BOOKING:
            case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_PAUSE_DOWNLOAD:
            case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_RESUME_DOWNLOAD:
            case VWSS_SP_VOD_HTTP_REQ_TYPE_PUT_DOWNLOAD_STATUS:
                if(HTTP_STATUS_CODE_200 == http_code)
                {
                    status = VWSS_API_STATUS_OK;
                }
                break;

            default:
                VWSS_LOG_INFO(("Request [%d]", http_req));
            break;
        }

        /* Destroy session created in HTTPCLIENT_API_SendAsyncRequest(). */
        if (NULL != async_resp->http_session_hdl)
        {
            HTTP_API_SessionDestroy(async_resp->http_session_hdl);
        }
    }
    else
    {
        VWSS_LOG_ERROR(("NULL responce"));
    }

    VWSS_SAFE_FREE(async_resp);
    FreeSessionHttpData(session_handle);

    SendSMInputOnHttpResponse(session_handle, status);

    return;
}

static void SendSMInputOnHttpResponse(SESSION_HANDLE session_handle, SYSTEM_STATUS req_status)
{
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    VWSS_SP_VOD_SESSION_INPUT sm_input = VWSS_SP_VOD_SESSION_INPUT_NONE;

    if (session_data->session_state == VWSS_SP_VOD_SESSION_STATE_HANDLING_CTAP_OPERATION)
    {
        if (req_status == VWSS_API_STATUS_OK)
        {
            sm_input= VWSS_SP_VOD_SESSION_INPUT_HANDLE_LOCAL_OPERATION;
        }
        else
        {
            sm_input = VWSS_SP_VOD_SESSION_INPUT_HANDLE_CTAP_OPERATION_FAILED;
        }
    }
    else if(session_data->session_state == VWSS_SP_VOD_SESSION_STATE_ERROR)
    {
        sm_input = VWSS_SP_VOD_SESSION_INPUT_RESET_STATE;
    }

    if (sm_input != VWSS_SP_VOD_SESSION_INPUT_NONE)
    {
        SendSMInput(sm_input, session_handle);
    }

    return;
}

static SYSTEM_STATUS ParseCTAPBookingResponse(uint8_t *http_response_buffer, SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    PPM_API_IP_EVENT_INFO *ip_event_info = NULL;
    char download_id[VWS_TEMP_STRING_LENGTH_64B]= {0};
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    size_t length = 0U;
    uint32_t indx = 0U;
#ifndef FEATURE_VOD_DOWNLOAD_USING_CMDC
    SYSTEMUTIL_JSON_Item _links_obj = NULL;
    SYSTEMUTIL_JSON_Item downloadUrl_obj = NULL;
    char download_url[VWS_TEMP_STRING_LENGTH_2048B] = {0};
#endif

    VWSS_DECLARE_FN();

    json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (const char *)http_response_buffer);

    if(json_root == NULL)
    {
        VWSS_LOG_ERROR(("Parsing data failed"));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(json_root,
                                             "id",
                                             download_id,
                                             VWS_TEMP_STRING_LENGTH_64B))
    {
        VWSS_LOG_ERROR(("retrieving \"id\" failed"));
    }
    else if((length = strnlen_s((const char *)download_id, VWS_TEMP_STRING_LENGTH_64B)) == 0U)
    {
        VWSS_LOG_ERROR(("download_id in NULL"));
    }
    else if(!ERR_IS_OK(strncpy_s((char *)session_data->req_data.download_id,
                                                            VWS_TEMP_STRING_LENGTH_64B,
                                                            (const char *)download_id, length)))
    {
        VWSS_LOG_ERROR(("strncpy_s failed whole copying download_id: [%s]", download_id));
    }
    else if(GetIndexOfParamType(PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION,
                                &session_data->req_data.ppm_helper_params,
                                &indx) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("retrieving \"ppm param index for ip event information \" failed"));
    }
    else if (((ip_event_info = session_data->req_data.ppm_helper_params.ppm_params[indx].params.ip_event_info) == NULL) ||
             (VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->download_id, (uint8_t *)download_id, VWS_TEMP_STRING_LENGTH_64B)))
    {
        VWSS_LOG_ERROR(("FormPPMApiString() failed for download_id string[%s]", download_id));
    }
#ifndef FEATURE_VOD_DOWNLOAD_USING_CMDC
    else if  ((_links_obj = SYSTEMUTIL_JSON_Object_GetItem(json_root, "_links")) == NULL)
    {
        VWSS_LOG_ERROR(("\"_links\" is not passed"));
    }
    else if  ((downloadUrl_obj = SYSTEMUTIL_JSON_Object_GetItem(_links_obj, "downloadUrl")) == NULL)
    {
        VWSS_LOG_ERROR(("\"downloadUrl\" is not passed"));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(downloadUrl_obj,
                                     "href", download_url,
                                      VWS_TEMP_STRING_LENGTH_2048B))
    {
        VWSS_LOG_ERROR(("retrieving \"downloadUrl\" failed"));
    }
    else if(GetIndexOfParamType(PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION,
                                &session_data->req_data.ppm_helper_params,
                                &indx) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("retrieving \"ppm param index for ip event information \" failed"));
    }
    else if (((ip_event_info = session_data->req_data.ppm_helper_params.ppm_params[indx].params.ip_event_info) == NULL) ||
             (VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->url, (uint8_t *)&download_url[0], VWS_TEMP_STRING_LENGTH_2048B)))
    {
        VWSS_LOG_ERROR(("FormPPMApiString() failed for src URL string [%s]", &download_url[0]));
    }
#endif
    else
    {
        VWSS_LOG_INFO(("download_id: [%s]", download_id));
#ifndef FEATURE_VOD_DOWNLOAD_USING_CMDC
        VWSS_LOG_INFO(("download_url: [%s]", download_url));
#endif
        status = VWSS_API_STATUS_OK;
    }

    if(json_root != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void FreeSessionHttpData(SESSION_HANDLE session_handle)
{
    VWSS_SP_VOD_SESSION_DATA *session_data = (VWSS_SP_VOD_SESSION_DATA*)session_handle;

    if (session_data->http_data.http_response_buffer != NULL)
    {
        VWSS_SAFE_FREE(session_data->http_data.http_response_buffer);
        session_data->http_data.http_response_buffer = NULL;
        session_data->http_data.http_response_buffer_len = 0U;
    }

    if(session_data->http_data.payload != NULL)
    {
        f_vwss_sp_vod_sysutil_ctx->freeFn(session_data->http_data.payload);
        session_data->http_data.payload = NULL;
    }

    if (session_data->http_data.header_list != NULL)
    {
        HTTP_API_SlistFreeAll(session_data->http_data.header_list);
        session_data->http_data.header_list = NULL;
    }

    session_data->http_data.req_type = VWSS_SP_VOD_HTTP_REQ_TYPE_NONE;

    return;
}

static SYSTEM_STATUS AddItemToDeleteTable(uint8_t * download_id)
{
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[5] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};
    ULONG prg_id = DBP_INVALID_PROGRAM_ID;
    size_t length = 0U;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    length = strnlen_s((const char *)download_id,VWS_TEMP_STRING_LENGTH_128B);

    if (!ERR_IS_OK(strncpy_s((char *)query_par.val.char_value, VWS_TEMP_STRING_LENGTH_128B,
                              (const char *)download_id, length)))
    {
        VWSS_LOG_ERROR(("AddItemToDeleteTable strncpy_s failed"));
        return (status);
    }
    else
    {
        /*  Get Program Id from Download Id  */
        query_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;
        output_par.key_property = EMD_PLANNER_PROP_PROGRAMID;

        status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par);

        if ((status == VWSS_API_STATUS_OK) && (output_par.val.int_value != 0))
        {
            prg_id = output_par.val.int_value;
        }
        else
        {
            VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_GetDBProp failed"));
            return (status);
        }
    }

    update_content_element.content_property = &update_prop[0];

    DBP_UPDATE_CHAR_CONTENT_PROP(update_content_element.content_property, EMD_DELETED_PROP_DOWNLOAD_ID,
                                     download_id, (ULONG)length, update_content_element.num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property, EMD_DELETED_PROP_PROGRAMID,
                                    prg_id , update_content_element.num_of_properties);

    if(!SYSTEM_STATUS_IS_OK(DBP_InsertDeletedContent(&update_content_element)))
    {
        VWSS_LOG_ERROR(("DBP_InsertDeletedContent failed....!!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
