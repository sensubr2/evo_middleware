/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF API
*  Task/Module Name    : Service Provider linear booking
*  File Name           : vwss_sp_ref_lib_linear_booking.c
*  Author              : Anusha K
*  Originated          : 11 Nov 2018
*
*  Description         : This file handles the linear event booking for hybrid planner feature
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
#include "systemutil_thread.h"
#include "threadpool_api.h"

#include "vwsc_common.h"
#include "vws_ref_error.h"
#include "device.h"

#include "xtv1_037.h"
#include "xtvtypes.h"

#include "appbase.h"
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
#include "vws_context.h"
#include "memcfg.h"
#include "streamstate.h"
#include "remoteaction.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "vws_context.h"
#include "vwss_sp_ref_lib.h"
#include "vwss_sp_ref_linear_booking.h"
#include "cloudsync.h"
#include "linear_booking_lps.h"
#include "nwm.h"

#define E(w,x,y,z) {w,x,y,z}
#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)

#define MAX_URL_LENGTH (256)
#define MAX_PAYLOAD_LEN (1024)
#define MAX_LINEAR_BOOKING_SESSIONS (1)
#define INVALID_SESSION_HANDLE NULL
#define SESSION_HANDLE void*

static char* f_general_headers[] = {
    "Content-Type:application/json",
    "Accept:application/json",
    "Expect:"
};


#define APPEND_HEADER(newlist, list, header) {\
                            newlist = HTTP_API_SlistAppend(list,header);\
                            if(newlist != NULL) { list = newlist; }\
                            else { HTTP_API_SlistFreeAll(list); }\
                        }


#define IS_BOOKING_REQUEST(req) (req == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES) || \
                                (req == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE) || \
                                (req == SP_PPM_REF_REQ_TYPE_BOOKING)


#define IS_DELETE_REQUEST(req) (req == SP_PPM_REF_REQ_TYPE_DELETE)|| \
                                 (req == SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS)

#define HTTP_ERROR_ID_LPS_SYNC_ERROR                                    "LPS_SYNC_ERROR"
#define HTTP_ERROR_ID_LPS_UNREACHABLE_ERROR                             "LPS_UNREACHABLE"

#ifndef MAX_LPS_SYNC_RETRY_ATTEMPTS
/*This defines the number of retries to be done if some sync failure happens*/
#define MAX_LPS_SYNC_RETRY_ATTEMPTS 0
#endif


typedef enum _VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_
{
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_NONE,
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_OK,
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_RECOVERABLE,
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_FAILED,
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_LAST
}VWSS_SP_LINEAR_BOOKING_SYNC_STATUS;




typedef enum VWSS_SP_LINEAR_BOOKING_SESSION_STATE_
{
    VWSS_SP_LINEAR_BOOKING_STATE_NONE,
    VWSS_SP_LINEAR_BOOKING_STATE_ADDING_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,
    /*used for delete state machine*/
    VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,
    /*used for stop state machine*/
    VWSS_SP_LINEAR_BOOKING_STATE_STOPPING_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING,
    /*used for all*/
    VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,
    VWSS_SP_LINEAR_BOOKING_STATE_ERROR,
    VWSS_SP_LINEAR_BOOKING_STATE_DONE,
    VWSS_SP_VOD_STATE_LAST
}VWSS_SP_LINEAR_BOOKING_SESSION_STATE;

typedef enum VWSS_SP_LINEAR_BOOKING_SESSION_INPUT_
{
    VWSS_SP_LINEAR_BOOKING_INPUT_NONE,
    VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_COMPLETED,
    VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_COMPLETED,
    VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_LOCAL_BOOKING,
    /*used for delete state machine*/
    VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED,
    VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_COMPLETED,
    VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_DELETE_LOCAL_BOOKING,
    /*used for stop state machine*/
    VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING,
    VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_COMPLETED,
    VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_FAILED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_COMPLETED,
    /*used for all*/
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_REQUIRED,
    VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_NOT_REQUIRED,
    VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,
    VWSS_SP_LINEAR_BOOKING_INPUT_LAST
}VWSS_SP_LINEAR_BOOKING_SESSION_INPUT;

typedef enum VWSS_SP_LINEAR_BOOKING_ERROR_
{
    VWSS_SP_LINEAR_BOOKING_ERROR_NONE,
    /*TODO: linear booking error codes to be added here*/
    VWSS_SP_LINEAR_BOOKING_ERROR_LAST
}VWSS_SP_LINEAR_BOOKING_ERROR;

typedef enum VWSS_SP_LINEAR_HTTP_REQ_TYPE_
{
    VWSS_SP_LINEAR_HTTP_REQ_TYPE_NONE,
    VWSS_SP_LINEAR_HTTP_REQ_TYPE_ADD_LPS_BOOKING,
    VWSS_SP_LINEAR_HTTP_REQ_TYPE_STOP_LPS_BOOKING,
    VWSS_SP_LINEAR_HTTP_REQ_TYPE_DELETE_LPS_BOOKING,
    VWSS_SP_LINEAR_HTTP_REQ_TYPE_LAST
}VWSS_SP_LINEAR_HTTP_REQ_TYPE;



typedef SYSTEM_STATUS (*VWSS_SP_LINEAR_BOOKING_ACTION) (SESSION_HANDLE session_handle);

typedef struct VWSS_SP_LINEAR_BOOKING_ENTRY_ {
    VWSS_SP_LINEAR_BOOKING_SESSION_STATE    internal_state;
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT    input;
    VWSS_SP_LINEAR_BOOKING_SESSION_STATE    internal_new_state;
    VWSS_SP_LINEAR_BOOKING_ACTION   action;
} VWSS_SP_LINEAR_BOOKING_ENTRY;

typedef struct VWSS_SP_LINEAR_BOOKING_SM_ {
    VWSS_SP_LINEAR_BOOKING_ENTRY       *entry;
    uint16_t  no_of_entry;
} VWSS_SP_LINEAR_BOOKING_SM;

typedef struct VWSS_SP_LINEAR_HTTP_REQ_RESP_DATA_
{
    void *payload_ptr;
    void *payload_data;
    uint8_t *http_response_buffer;
    VWSS_SP_LINEAR_HTTP_REQ_TYPE req_type;
    HTTP_API_Slist_t *req_header_list;
    uint32_t http_response_buffer_len;
}VWSS_SP_LINEAR_HTTP_REQ_RESP_DATA;

typedef struct VWSS_SP_HTTP_PAYLOAD_
{
    char *payload;
    uint32_t data_left;
}VWSS_SP_HTTP_PAYLOAD;

typedef struct _VWSS_SP_LINEAR_BOOKING_ERROR_DATA
{
    ULONG http_code;
    char* err_id;
    char * err_message[1];
}VWSS_SP_LINEAR_BOOKING_ERROR_DATA;

typedef struct VWSS_SP_LINEAR_BOOKING_SESSION_REQ_RESP_DATA_
{
    void *user_data;
    VWSS_API_restfulResponseCallback callback_fn;
    PPM_API_STATUS ppm_api_status;
    SP_REF_PPM_RESPONSE *ppm_resp; /* To hold ppm responce in case local operation fails*/
    SP_PPM_REF_REQUEST_TYPE req_type;
    PPM_HELPER_PARAMS ppm_helper_params;
    uint8_t request_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; //request identifier: for booking event ref, for other actions ped:pvr
    uint8_t destination_content_id[VWS_TEMP_STRING_LENGTH_64B]; //destination identifier: PED:PVR:
}VWSS_SP_LINEAR_BOOKING_SESSION_REQ_RESP_DATA;

typedef struct _VWSS_SP_LINEAR_BOOKING_IDENTIFIER
{
    ULONG program_id;
    ULONG series_id;
    ULONG signup_id;
}VWSS_SP_LINEAR_BOOKING_IDENTIFIER;

typedef enum VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS
{
    VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_OK =0,
    VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_FAILED =1
}VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS;


typedef struct VWSS_SP_LINEAR_BOOKING_SESSION_DATA_ {
    bool is_allocated;
    uint8_t attempts_left;
    VWSS_SP_LINEAR_BOOKING_SESSION_STATE session_state;
    ULONG sync_http_status_code;
    VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS operation_status;
    VWSS_SP_LINEAR_HTTP_REQ_RESP_DATA http_data;
    VWSS_SP_LINEAR_BOOKING_SESSION_REQ_RESP_DATA req_data;
    VWSS_SP_LINEAR_BOOKING_IDENTIFIER identifier;
    PPM_API_CANCELLATION_TYPE cancellation_type;
} VWSS_SP_LINEAR_BOOKING_SESSION_DATA;


/* Payload for HTTP async response. */
typedef struct VWSS_SP_LINEAR_HTTP_ASYNC_RESP_
{
    SESSION_HANDLE session_handle;
    HTTP_API_Handle_t *http_session_hdl;   /* Session handle of HTTP. */
    HTTP_API_ASYNC_Event_t event;               /* Async event type of HTTP response. */
}VWSS_SP_LINEAR_HTTP_ASYNC_RESP;

typedef struct VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS_ {
    SESSION_HANDLE session_handle;
    REF_LIB_RESP_CLBK_PARAMS *ref_lib_cb_params;
}VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS;


typedef struct VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS_ {
    SESSION_HANDLE session_handle;
    PPM_API_PARAMETER *ppm_params;
}VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS;


typedef struct VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT_ {
    SESSION_HANDLE session_handle;
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT input;
}VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT;

typedef struct VWSS_SP_SERIES_CANCEL_DETAILS_
{
    uint8_t show_id[DP_PVR_PLANNER_SHOW_ID_LEN];
    PPM_API_CANCELLATION_TYPE cancellation_type;
    LINEAR_BOOKING_STATE event_state;
    /* delete_recurrence - true --> Delete signup entry
       delete_recurrence - false --> Dont Delete signup entry */
    bool delete_recurrence;

    /* |---| |---| |---| |---| |---| |---| |---|
        E1     E2   E3    E4    E5     E6   E7

        All Episode from E1 to E7 are belongs to single series.
        Now, User booked E1 & E2 episode as single booking and
        User booked series recording from E3

       delete_belongs_recurrence - true --> Delete only E3 & E4 & E5 & E6 & E7
                                            ( used booked single recording will not be deleted )
       delete_belongs_recurrence - false --> Delete all the Episode belongs to show id E1 & E2 &E3 & E4 & E5 & E6 & E7
                                            ( including single booking even thoug that is not booked as series
                                             i.e user booked single Episodes as well as series Episodes will be deleted )
       */

    bool delete_belongs_recurrence;
    bool shadow_state;
}VWSS_SP_SERIES_CANCEL_DETAILS;


/*extern functions */
extern SYSTEM_STATUS DestroyPPMRequestParams(
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                        count);
/*static functions */
static SYSTEM_STATUS HandleAddLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleAddLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleLocalBookingSuccessInDisconnectedMode(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleBookingSuccess(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleResetState(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleLinearBookingInput(void *data);
static void SendSMInput(VWSS_SP_LINEAR_BOOKING_SESSION_INPUT input, SESSION_HANDLE session_handle);
static VWSS_SP_LINEAR_BOOKING_SESSION_INPUT CreateSMInput(
                                            PPM_API_REQUEST_STATUS ppm_status,
                                            VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data);

static SYSTEM_STATUS SendHttpRequest(char* path,
                                            VWSS_SP_LINEAR_HTTP_REQ_TYPE req_type,
                                            SYSTEMUTIL_JSON_Item payload,
                                            SESSION_HANDLE session_handle);

static SYSTEM_STATUS FormHTTPHeaders(SYSTEMUTIL_JSON_Item payload,
                                        VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data,
                                        HTTP_OPTION_VALUES* headers,
                                        HTTP_API_Slist_t **header_list,
                                        uint8_t* nb_headers);
static void HttpAsyncNotificationCBForLinearBooking( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData );
static void HttpAsyncResponseHandler( void *resp);
static size_t HttpDataReadCallbackForLinearBooking(char *buffer, size_t size, size_t n_items, void *in_stream);

static size_t HttpWriteCBForLinearBooking(char *buffer, size_t size, size_t nmemb, void *userdata);
static size_t HttpHeaderCBForLinearBooking(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void SendSMInputOnHttpResponse(SESSION_HANDLE session_handle, VWSS_SP_LINEAR_BOOKING_SYNC_STATUS sync_status);

static void SendErrorResponse(SESSION_HANDLE session_handle, VWSS_SP_LINEAR_BOOKING_ERROR_DATA* error_data);

static SYSTEM_STATUS CreateSession(SESSION_HANDLE *session_handle);
static void DestroySession(SESSION_HANDLE session_handle);

static void FreeSessionHttpData(SESSION_HANDLE session_handle);

static PPM_API_STATUS PPMExecuteListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

static void SendPPMErrorResponse(SP_REF_PPM_RESPONSE *ppm_resp);
static SYSTEM_STATUS HandleDeleteLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncDeleteLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleDeleteLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncDeleteLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleDeleteLocalBookingSuccess(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleDeleteLocalBookingInDisconnectedMode(SESSION_HANDLE session_handle);
static SYSTEM_STATUS DeleteLocalBooking(SESSION_HANDLE session_handle);

static SYSTEM_STATUS HandleStopLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncStopLocalBooking(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleStopLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleSyncStopLocalBookingFailure(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleStopLocalBookingSuccess(SESSION_HANDLE session_handle);
static SYSTEM_STATUS DeleteBooking(SESSION_HANDLE session_handle);
static void MarkSyncFlagsForDeletion(SESSION_HANDLE session_handle);
static SYSTEM_STATUS HandleCheckSyncRequisites(SESSION_HANDLE session_handle);
static SYSTEM_STATUS GetProgramID(uint8_t* content_id, ULONG *program_id);
static SYSTEM_STATUS GetRequestContentIdentifier(PPM_HELPER_PARAMS *ppm_helper_params, uint8_t* content_identifier);
static SYSTEM_STATUS GetCancelBookingType(SESSION_HANDLE session_handle, PPM_API_CANCELLATION_TYPE *cancellation_type);
static SYSTEMUTIL_JSON_Item CreateCancelSeriesPayload(VWSS_SP_SERIES_CANCEL_DETAILS *cancel_series_info, SYSTEMUTIL_CTX_Context ctx);
static SYSTEM_STATUS GetShowIDFromProgramID(ULONG program_id, uint8_t *show_id);
static SYSTEM_STATUS CreateEventStatePayload(
                                    VWSS_SP_SERIES_CANCEL_DETAILS *cancel_series_info,
                                    SYSTEMUTIL_CTX_Context ctx,
                                    SYSTEMUTIL_JSON_Item payload,
                                    SYSTEMUTIL_JSON_Item     ObjectItem);
static void GetBookingIdentifier(uint8_t* content_id, VWSS_SP_LINEAR_BOOKING_IDENTIFIER* identifier);
SYSTEM_STATUS ParseLPSErrorResponse(
                                        uint8_t *http_response_buffer,
                                        VWSS_SP_LINEAR_BOOKING_ERROR_DATA* error_data,
                                        SYSTEMUTIL_JSON_Item* json_item);
static SYSTEM_STATUS UpdateContentIdentifier(SESSION_HANDLE session_handle, ULONG program_id);

static VWSS_SP_LINEAR_BOOKING_ENTRY f_vwss_sp_linear_booking_entries[] =
{

    E(  VWSS_SP_LINEAR_BOOKING_STATE_NONE,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ADDING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleAddLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_ADDING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleCheckSyncRequisites),

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_NOT_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DONE,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleLocalBookingSuccessInDisconnectedMode ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_ADDING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleAddLocalBookingFailure ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)DeleteBooking),                /* action */


    E(  VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncLocalBookingFailure),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncLocalBookingFailure),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DONE,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleBookingSuccess),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_LOCAL_BOOKING,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncLocalBooking ),                /* action */


    E(  VWSS_SP_LINEAR_BOOKING_STATE_DONE,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_ERROR,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */
};

static VWSS_SP_LINEAR_BOOKING_ENTRY f_vwss_sp_linear_booking_delete_entries[] =
{

    E(  VWSS_SP_LINEAR_BOOKING_STATE_NONE,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleCheckSyncRequisites),

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncDeleteLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_NOT_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleDeleteLocalBookingInDisconnectedMode ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncDeleteLocalBookingFailure ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleDeleteLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_DELETE_LOCAL_BOOKING,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncDeleteLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleDeleteLocalBookingFailure ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DONE,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleDeleteLocalBookingSuccess ),

    E(  VWSS_SP_LINEAR_BOOKING_STATE_DONE,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_ERROR,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */
};


static VWSS_SP_LINEAR_BOOKING_ENTRY f_vwss_sp_linear_booking_stop_entries[] =
{

    E(  VWSS_SP_LINEAR_BOOKING_STATE_NONE,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_STOPPING_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleStopLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_STOPPING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleCheckSyncRequisites),

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncStopLocalBooking ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_CHECKING_SYNC_REQUISITES,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_NOT_REQUIRED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DONE,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleStopLocalBookingSuccess ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_STOPPING_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleStopLocalBookingFailure ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_FAILED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_ERROR,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleSyncStopLocalBookingFailure ),                /* action */


    E(  VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING,                            /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_COMPLETED,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_DONE,            /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleStopLocalBookingSuccess ),                /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_DONE,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */

    E(  VWSS_SP_LINEAR_BOOKING_STATE_ERROR,                      /* state */
        VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE,               /* input */
        VWSS_SP_LINEAR_BOOKING_STATE_NONE,                       /* new state */
        (VWSS_SP_LINEAR_BOOKING_ACTION)HandleResetState ),          /* action */
};




static VWSS_SP_LINEAR_BOOKING_SESSION_DATA f_vwss_sp_linear_booking_session_data[MAX_LINEAR_BOOKING_SESSIONS];

static SYSTEMUTIL_CTX_Context f_vwss_sp_linear_booking_sysutil_ctx;

static VWSS_SP_LINEAR_BOOKING_SM f_vwss_sp_linear_booking_obj = {0};
static VWSS_SP_LINEAR_BOOKING_SM f_vwss_sp_linear_booking_stop_obj = {0};
static VWSS_SP_LINEAR_BOOKING_SM f_vwss_sp_linear_booking_delete_obj = {0};

/*********************************************************************************************************************
                                                        PUBLIC APIs
**********************************************************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_LINEAR_BookingInit(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (VWS_STATUS_OK == VWS_ctxGet(&f_vwss_sp_linear_booking_sysutil_ctx))
    {
        f_vwss_sp_linear_booking_obj.entry = f_vwss_sp_linear_booking_entries;
        f_vwss_sp_linear_booking_obj.no_of_entry = sizeof(f_vwss_sp_linear_booking_entries) / sizeof(VWSS_SP_LINEAR_BOOKING_ENTRY);

        f_vwss_sp_linear_booking_delete_obj.entry = f_vwss_sp_linear_booking_delete_entries;
        f_vwss_sp_linear_booking_delete_obj.no_of_entry = sizeof(f_vwss_sp_linear_booking_delete_entries) / sizeof(VWSS_SP_LINEAR_BOOKING_ENTRY);

        f_vwss_sp_linear_booking_stop_obj.entry = f_vwss_sp_linear_booking_stop_entries;
        f_vwss_sp_linear_booking_stop_obj.no_of_entry = sizeof(f_vwss_sp_linear_booking_stop_entries) / sizeof(VWSS_SP_LINEAR_BOOKING_ENTRY);

        ret_status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_ctxGet failed."));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS VWSS_SP_REF_LINEAR_BookingTerm(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    VWS_ctxRelease();

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS VWSS_SP_REF_Linear_ExecuteRequest(REF_LIB_LINEAR_BOOKING_REQ *request, void *user_data, VWSS_API_restfulResponseCallback response_callback)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS *cb_params = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = NULL;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWSS_SP_REF_Linear_ExecuteRequest"));

    if(request == NULL)
    {
        VWSS_LOG_ERROR(("Invalid Argument"));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(CreateSession(&session_handle) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("No session available"));
    }
    else if((cb_params = VWS_calloc(1, sizeof(VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS))) == NULL)
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for clbk_params"));
        ret_status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
    }
    else
    {
        session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
        session_data->req_data.user_data = user_data;
        session_data->req_data.callback_fn = response_callback;
        session_data->req_data.req_type = request->req_type;
        session_data->req_data.ppm_helper_params = request->ppm_param_list;
        session_data->cancellation_type = PPM_API_CANCELLATION_TYPE_START;

        /* fill the content identifier into session which is used for booking.*/
        GetRequestContentIdentifier(&(request->ppm_param_list),session_data->req_data.request_content_id);

        GetBookingIdentifier(session_data->req_data.request_content_id, &session_data->identifier);

        VWSS_LOG_INFO(("FGSYNCMLS New request received request->req_type[%d], identifier[%s]", request->req_type, session_data->req_data.request_content_id));

        /* override callback function and params*/
        cb_params->session_handle = session_handle;
        cb_params->ref_lib_cb_params = request->ppm_param_list.tag;
        session_data->req_data.ppm_helper_params.tag = cb_params;
        session_data->req_data.ppm_helper_params.response_clbk = PPMExecuteListener;

        switch(request->req_type)
        {
            case SP_PPM_REF_REQ_TYPE_BOOKING:
            case SP_PPM_REF_REQ_TYPE_POST_RECURRENCE:
            case SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES:
                sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING;
                ret_status = VWSS_API_STATUS_OK;
                break;

            case SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT:
                sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING;
                ret_status = VWSS_API_STATUS_OK;
                break;

            case SP_PPM_REF_REQ_TYPE_DELETE:
            case SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS:
                sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING;
                ret_status = VWSS_API_STATUS_OK;
                break;

            default:
                VWSS_LOG_ERROR(("Invalid Request [%d]", request->req_type));
                break;
        }
    }

    if(ret_status == VWSS_API_STATUS_OK)
    {
        SendSMInput(sm_input, session_handle);
    }
    else
    {
        VWSS_LOG_ERROR(("Execute request Failed"));
        DestroyPPMRequestParams(request->ppm_param_list.ppm_params,
                                request->ppm_param_list.count);
        request->ppm_param_list.ppm_params = NULL;
        VWSS_SAFE_FREE(cb_params);
        DestroySession(session_handle);
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS CreateSession(SESSION_HANDLE* session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t indx = 0U;

    VWSS_DECLARE_FN();

    while(indx < MAX_LINEAR_BOOKING_SESSIONS)
    {
        if(f_vwss_sp_linear_booking_session_data[indx].is_allocated == false)
        {
            f_vwss_sp_linear_booking_session_data[indx].is_allocated = true;
            /*by default for syncing to cloud, there has to be one attempt; Any further retries to be mentioned by the
            MAX_LPS_SYNC_RETRY_ATTEMPTS define*/
            f_vwss_sp_linear_booking_session_data[indx].attempts_left =  MAX_LPS_SYNC_RETRY_ATTEMPTS + 1;

            *session_handle = &f_vwss_sp_linear_booking_session_data[indx];

            status = VWSS_API_STATUS_OK;

            break;
        }
        indx++;
    }
    VWSS_LOG_INFO(("Session created. Handle[%p] index[%d]", *session_handle, indx));

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static void GetBookingIdentifier(uint8_t* content_id, VWSS_SP_LINEAR_BOOKING_IDENTIFIER* identifier)
{
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;

    if(( OK == CU_GetContentType((UBYTE *)content_id, &content_type))
        && (content_type == CU_CONTENT_TYPE_GROUP))
    {
        if(OK== CU_GetContentReference((UBYTE*)content_id, CU_GET_REF_TYPE_SIGNUP_ID,
                                                            (void *)&identifier->signup_id,
                                                            sizeof(identifier->signup_id)))
        {
            VWSS_LOG_INFO(("GetBookingIdentifier: group type signupid formed:[%d]", identifier->signup_id));
        }
    }
    else if(( OK == CU_GetContentType((UBYTE *)content_id, &content_type))
        && (content_type == CU_CONTENT_TYPE_PVR))
    {
        if(OK== CU_GetContentReference((UBYTE*)content_id, CU_GET_REF_TYPE_PROGRAM_ID,
                                                            (void *)&identifier->program_id,
                                                            sizeof(identifier->program_id)))
        {
            VWSS_LOG_INFO(("GetBookingIdentifier: PVR type program ID formed:[%d]", identifier->program_id));
        }
    }
    /*required for the peice of code where to check if the booking already exists*/
    else if (( OK == CU_GetContentType((UBYTE *)content_id, &content_type)) &&
        (content_type == CU_CONTENT_TYPE_LINEAR))
    {
        GetProgramID(content_id, &identifier->program_id);
    }
}

static void DestroySession(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("DestroySession"));

    if((session_data != NULL) && (session_data->is_allocated))
    {
        if (NULL != session_data->req_data.ppm_helper_params.ppm_params)
        {
            DestroyPPMRequestParams(session_data->req_data.ppm_helper_params.ppm_params,
                                session_data->req_data.ppm_helper_params.count);

            session_data->req_data.ppm_helper_params.ppm_params = NULL;
        }

        FreeSessionHttpData(session_handle);

        memset_s(session_data, sizeof(VWSS_SP_LINEAR_BOOKING_SESSION_DATA), 0, sizeof(VWSS_SP_LINEAR_BOOKING_SESSION_DATA));
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid handle [%x]", session_handle));
    }

    return;
}


static void SendErrorResponse(SESSION_HANDLE session_handle, VWSS_SP_LINEAR_BOOKING_ERROR_DATA* error_data)
{
    VWS_JSON_Context_t json_resp = {0};
    VWS_REF_ERROR_INFO err_info = {0};

    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
    {
        VWSS_LOG_ERROR(("SendErrorResponse VWS_JSON_Context_Init failed"));

        VWS_JSON_SendHttpResponse(session_data->req_data.callback_fn, session_data->req_data.user_data,
            HTTP_STATUS_CODE_500, HTTP_500_ERROR_JSON_RESP, NULL);
    }
    else
    {
        VWSS_LOG_MIL(("Sending error.Req[%d] Status[%d], error_data->err_id[%s]",session_data->req_data.req_type, error_data->http_code, error_data->err_id));

        VWS_JSON_Set_Http_Status(&json_resp, error_data->http_code);

        err_info.err_id = error_data->err_id;

        if(error_data->err_message[0] != NULL)
        {
            err_info.err_msg_len = (unsigned short)1;
            err_info.err_msg = (char **)&error_data->err_message;
        }

        /*error is sent as par tof this response*/
        VWS_Format_REF_Error_To_JSON(&json_resp, &err_info);

        json_resp.respCb = session_data->req_data.callback_fn;
        json_resp.userData = session_data->req_data.user_data;

        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Term Failed "));

            VWS_JSON_SendHttpResponse(session_data->req_data.callback_fn, session_data->req_data.user_data,
                HTTP_STATUS_CODE_500, HTTP_500_ERROR_JSON_RESP, NULL);
        }
    }
}


static void SendPPMErrorResponse(SP_REF_PPM_RESPONSE *ppm_resp)
{
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle = 0;
#endif /* THREAD_POOL_ENABLE */

    if(ppm_resp != NULL)
    {
                /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob((THREADPOOL_API_POOLHANDLE)VWSS_SP_GetThreadPoolHandle(),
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





/* brief : PPM response listener for delete operation on the added booking */
static PPM_API_STATUS PPMExecuteDeleteListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = NULL;
    VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS* ppm_cb_params = NULL;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_MIL(("PPM Execute Delete Response Listener with STATUS[%d]", status));

    if(NULL == user_tag)
    {
        VWSS_LOG_ERROR(("user_tag for ppm callback is invalid"));

        /*If usertag itself is not available then we don't have even client callback. So not sending any response*/
        if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
        {
           VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
        }
    }
    else
    {
        ppm_cb_params = (VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS *)user_tag;

        VWS_free(ppm_cb_params->ppm_params);

        session_data = ppm_cb_params->session_handle;

        sm_input = CreateSMInput(status, session_data);

        SendSMInput(sm_input, session_data);
    }

    if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
    {
       VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
    }

    return (PPM_API_STATUS_OK);
}



/* brief : PPM response listener */
static PPM_API_STATUS PPMExecuteListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    SP_REF_PPM_RESPONSE *ppm_resp = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;
    VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS *linear_cb_params = (VWSS_SP_LINEAR_BOOKING_PPM_CB_PARAMS *)user_tag;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = NULL;
    LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO bgupdate_control_info = {0};

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_MIL(("PPM Execute Response Listener with STATUS[%d]", status));

    if(NULL == user_tag)
    {
        VWSS_LOG_ERROR(("user_tag for ppm callback is invalid"));
        /*If usertag itself is not available then we don't have even client callback. So not sending any response*/
        if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
        {
           VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
        }
        return (PPM_API_STATUS_NOT_OK);
    }
    session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)linear_cb_params->session_handle;
    ppm_resp = (SP_REF_PPM_RESPONSE *)VWS_calloc(1, sizeof(SP_REF_PPM_RESPONSE));
    if(ppm_resp == NULL)
    {
        VWSS_LOG_ERROR(("Error VWS_alloc failed"));
        if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
        {
           VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
        }
        return (PPM_API_STATUS_NOT_OK);
    }

    ppm_resp->resp_clbk_prms = linear_cb_params->ref_lib_cb_params;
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

                strcpy_s((char*)session_data->req_data.destination_content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                    (char *)extra_info->info.dest_identifier);

                GetBookingIdentifier(extra_info->info.dest_identifier, &session_data->identifier);

                VWSS_LOG_INFO(("extra_info->info.dest_identifier[%s ]session_data->identifier value progid[%d], signupid[%d]",extra_info->info.dest_identifier,  session_data->identifier.program_id, session_data->identifier.signup_id));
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
    /* We will wait for cloud booking to return and then send ppm response in both local booking success or failure case*/
    session_data->req_data.ppm_resp = ppm_resp;

    if(IS_DELETE_REQUEST(session_data->req_data.req_type))
    {
        /*if the request had been on the group*/
        if((session_data->cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS) ||
            (session_data->cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES))
        {
            /*turn on background update for this series*/
            bgupdate_control_info.id_type = LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID;
            bgupdate_control_info.id_value = session_data->identifier.series_id;
            bgupdate_control_info.control = LINEAR_BOOKING_BGUPDATE_CONTROL_ON;

            (void)LINEAR_BOOKING_ControlBackgroundUpdate(&bgupdate_control_info);
        }
    }

    sm_input = CreateSMInput(status, session_data);

    if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
    {
       VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
    }

    SendSMInput(sm_input, linear_cb_params->session_handle);
    VWSS_SAFE_FREE(linear_cb_params);

    return (PPM_API_STATUS_OK);
}

static VWSS_SP_LINEAR_BOOKING_SESSION_INPUT CreateSMInput(PPM_API_REQUEST_STATUS ppm_status, VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;

    if(IS_BOOKING_REQUEST(session_data->req_data.req_type))
    {
        if(session_data->session_state == VWSS_SP_LINEAR_BOOKING_STATE_DELETING_LOCAL_BOOKING)
        {
            if(ppm_status != PPM_API_REQUEST_STATUS_OK)
            {
                MarkSyncFlagsForDeletion(session_data);
            }
            /* In case of error, do the corrective action and send the responce.*/
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED;
        }
        else
        {
        if(ppm_status == PPM_API_REQUEST_STATUS_OK)
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_COMPLETED;
        }
        else
        {
            /* In case of error, do the corrective action and send the responce.*/
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_FAILED;
        }
    }
    }
    else if(session_data->req_data.req_type == SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT)
    {
        if(ppm_status == PPM_API_REQUEST_STATUS_OK)
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_COMPLETED;
        }
        else
        {
            /* In case of error, do the corrective action and send the responce.*/
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_FAILED;
        }
    }
    else if((session_data->req_data.req_type == SP_PPM_REF_REQ_TYPE_DELETE) ||
            (session_data->req_data.req_type == SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS))
    {
        if(ppm_status == PPM_API_REQUEST_STATUS_OK)
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED;
        }
        else
        {
            /* In case of error, do the corrective action and send the responce.*/
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED;
        }
    }
    else
    {
        sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;
    }

    return sm_input;
}

static void SendSMInput(VWSS_SP_LINEAR_BOOKING_SESSION_INPUT input, SESSION_HANDLE session_handle)
{
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle = 0;
#endif /* THREAD_POOL_ENABLE */
    VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT *sm_thread_input = NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO((" Input [%d]", input));

    if((sm_thread_input = VWS_calloc(1, sizeof(VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT))) == NULL)
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for sm_thread_input"));
    }
    else
    {
        sm_thread_input->session_handle = session_handle;
        sm_thread_input->input = input;

#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob((THREADPOOL_API_POOLHANDLE)VWSS_SP_GetThreadPoolHandle(),
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)HandleLinearBookingInput,
                                       (void *)sm_thread_input,
                                       NULL,
                                       &job_handle);
#else
        HandleLinearBookingInput(sm_thread_input);
#endif /* THREAD_POOL_ENABLE */
    }
}
static SYSTEM_STATUS HandleLinearBookingInput(void *data)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    uint16_t client_arr_index = 0U;
    VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT *linear_booking_input = (VWSS_SP_LINEAR_BOOKING_SM_THREAD_INPUT*)data;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)linear_booking_input->session_handle;
    VWSS_SP_LINEAR_BOOKING_SM* sm = NULL;

    VWSS_DECLARE_FN();

    if(IS_BOOKING_REQUEST(session_data->req_data.req_type))
    {
        sm = &f_vwss_sp_linear_booking_obj;
    }
    else if(IS_DELETE_REQUEST(session_data->req_data.req_type))
    {
        sm = &f_vwss_sp_linear_booking_delete_obj;
    }
    else if (session_data->req_data.req_type == SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT)
    {
        sm = &f_vwss_sp_linear_booking_stop_obj;
    }
    else
    {
        VWSS_LOG_FATAL(("Request type not appropriate [%d]", session_data->req_data.req_type));
    }

    VWSS_LOG_MIL(("Req [%d] session state[%d]",session_data->req_data.req_type, session_data->session_state));

    if(sm)
    {
        for (client_arr_index = 0U; client_arr_index < sm->no_of_entry; client_arr_index++)
        {

            if((sm->entry[client_arr_index].internal_state == session_data->session_state) &&
                (sm->entry[client_arr_index].input == linear_booking_input->input))
            {
                VWSS_LOG_MIL(("linear_booking_entry.input[%d] linear_booking_entry.session state[%d]", sm->entry[client_arr_index].input, sm->entry[client_arr_index].internal_state));

                session_data->session_state = sm->entry[client_arr_index].internal_new_state;

                VWSS_LOG_INFO(("State set to [%d]", session_data->session_state));

                ret_status = sm->entry[client_arr_index].action(linear_booking_input->session_handle);

                if(ret_status == VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_INFO(("Action handler is successful"));
                    break;
                }
                else
                {
                    VWSS_LOG_ERROR(("Action failed:session_state[%d], new_state[%d],Input[%d] ",
                                   session_data->session_state,
                                           sm->entry[client_arr_index].internal_new_state, linear_booking_input->input));
                }
            }
        }

        if((client_arr_index == sm->no_of_entry) && (ret_status == VWSS_API_STATUS_ERROR))
        {
            VWSS_LOG_ERROR(("No Handling for :session_state[%d],Input[%d] ",
                            session_data->session_state,linear_booking_input->input));
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS HandleStopLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};


    VWSS_DECLARE_FN();

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleStopLocalBooking "));

     sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
     sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);

    /*TODO: create an entry in deleted DB for the entry to be deleted*/

    if((ppm_status = PPM_HELPER_Execute(&session_data->req_data.ppm_helper_params, &request_handle)) == PPM_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("PPM_HELPER_Execute Success!!"));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("PPM_HELPER_Execute Failed with ppm_status[%d]", ppm_status));
    }

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_STOP_LOCAL_BOOKING_FAILED, session_handle);
    }

    return VWSS_API_STATUS_OK;
}



static SYSTEM_STATUS HandleSyncStopLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t path[MAX_URL_LENGTH]={0};
    SYSTEMUTIL_JSON_Item json_payload = NULL;
    SYSTEMUTIL_JSON_Item     item = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncStopLocalBooking"));

    json_payload = SYSTEMUTIL_JSON_Item_CreateObject(f_vwss_sp_linear_booking_sysutil_ctx);

    if(json_payload != NULL)
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)"stop", f_vwss_sp_linear_booking_sysutil_ctx);
        if(item == NULL)
        {
            VWSS_LOG_ERROR(("Forming STOP action string has failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(json_payload, "action", item)))
        {
            VWSS_LOG_ERROR(("Appending Stop item to JSON payload failed"));
            SYSTEMUTIL_JSON_Item_Delete(item);
        }
        else
        {
            LINEAR_BOOKING_LPS_GetSyncPath(session_data->identifier.program_id, path, MAX_URL_LENGTH);

            status = SendHttpRequest((char*)path, VWSS_SP_LINEAR_HTTP_REQ_TYPE_STOP_LPS_BOOKING, json_payload, session_handle);

            SYSTEMUTIL_JSON_Item_Delete(json_payload);

            if(status != VWSS_API_STATUS_OK)
            {
                SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_FAILED, session_handle);
            }
        }
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleStopLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("FGSYNCMLS HandleStopLocalBookingFailure "));

    /*Dont do anything; we still want stop to be synced to PPS*/

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleSyncStopLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncStopLocalBookingFailure "));

     sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
     sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);

    LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID, session_data->identifier.program_id);

    /*we dont have to do anything; this means that LPS service has returned error; this may eventually
    lead to rcording not getting stopped on PPS which is OK*/
    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleStopLocalBookingSuccess(SESSION_HANDLE session_handle)

{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("FGSYNCMLS HandleStopLocalBookingSuccess "));

     sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
     sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);

    LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID, session_data->identifier.program_id);

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleDeleteLocalBookingSuccess(SESSION_HANDLE session_handle)
{
    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("FGSYNCMLS HandleDeleteLocalBookingSuccess "));

    /*TODO: remove entry from planner DELETED table*/

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleSyncDeleteLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};
    LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO bgupdate_control_info = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncDeleteLocalBookingFailure "));

    session_data->operation_status = VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_FAILED;

    sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
    sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    /*turn on background update for this series*/
    bgupdate_control_info.id_type = LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID;
    bgupdate_control_info.id_value = session_data->identifier.series_id;
    bgupdate_control_info.control = LINEAR_BOOKING_BGUPDATE_CONTROL_ON;

    if(session_data->identifier.signup_id != 0)
    {
        /*this needs to be changed to be based on series ID;*/
        (void)LINEAR_BOOKING_ControlBackgroundUpdate(&bgupdate_control_info);
        LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_SIGNUP_ID, session_data->identifier.signup_id);
    }

    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);
    LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID, session_data->identifier.program_id);

    /*No need to do anything; entry is already present in planner deleted table; will be taken care of by background task*/
    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleDeleteLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_LOG_INFO(("FGSYNCMLS HandleDeleteLocalBookingFailure "));

    session_data->operation_status = VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_FAILED;

    /*TODO: remove entry from planner deleted table*/

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleSyncDeleteLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t path[MAX_URL_LENGTH]={0};
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    PPM_API_CANCELLATION_TYPE cancellation_type = PPM_API_CANCELLATION_TYPE_START;
    SYSTEMUTIL_JSON_Item cancel_json_payload = NULL;
    ULONG program_id = DBP_INVALID_PROGRAM_ID;
    VWSS_SP_SERIES_CANCEL_DETAILS cancel_series_info = {0};
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};
    LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO bgupdate_control_info = {0};
    DP_PVR_PLANNER_PROPS_VALUES planner_props = {0};
    USHORT rec_status_min_value = 0;
    USHORT rec_status_max_value = 0;
    CU_CONTENT_TYPE     content_type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE   content_source = CU_CONTENT_SOURCE_INVALID;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncDeleteLocalBooking: content id[%s]\n", session_data->req_data.request_content_id));

    if(session_data->attempts_left != 0)
    {
        program_id = session_data->identifier.program_id;

        VWSS_LOG_INFO(("content_id:%s pgm_id:%u", session_data->req_data.request_content_id, program_id));

        GetCancelBookingType(session_handle, &cancellation_type);

        session_data->cancellation_type = cancellation_type;

        VWSS_LOG_INFO(("cancellation type parsed:%u", cancellation_type));

        /* this is cancel series use case . So,create payload for cancel*/
        /* PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS --> Cancel series use case
         * PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES --> Delete all Episode use case */
        if( (cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS) ||
            (cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES))
        {
            memset_s(&cancel_series_info, sizeof(VWSS_SP_SERIES_CANCEL_DETAILS), 0x00, sizeof(VWSS_SP_SERIES_CANCEL_DETAILS));

            CU_GetContentType(session_data->req_data.request_content_id, &content_type);
            CU_GetContentSource(session_data->req_data.request_content_id, &content_source);

            /* incase of cancel series /DeleteAllEpisode, content identifier does not have program id in connected mode.
             * But it has showid.So extract show id from content identifier*/
            if((CU_CONTENT_TYPE_GROUP == content_type) && (CU_CONTENT_SOURCE_SERVER == content_source) &&
                (OK == CU_GetContentReference(
                            session_data->req_data.request_content_id,
                            CU_GET_REF_TYPE_SHOW_ID,
                            cancel_series_info.show_id,
                            DP_PVR_PLANNER_SHOW_ID_LEN)))
            {
                VWSS_LOG_INFO((" Result content identifier:%s show_id:%s", session_data->req_data.request_content_id, cancel_series_info.show_id));

                if(cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS)
                {
                    /* Cancel Series usecase */
                    cancel_series_info.event_state = LINEAR_BOOKING_STATE_BOOKED;
                    cancel_series_info.delete_recurrence = true;
                    rec_status_min_value = DBP_BOOKING_STATUS_BOOKED;
                    rec_status_max_value = DBP_BOOKING_STATUS_BOOKED;
                }
                else
                {
                    /* Delete All Episode usecase */
                    cancel_series_info.event_state = LINEAR_BOOKING_STATE_RECORDING | LINEAR_BOOKING_STATE_RECORDED;
                    cancel_series_info.delete_recurrence = false;
                    rec_status_min_value = DBP_BOOKING_STATUS_STARTING;
                    rec_status_max_value = DBP_BOOKING_STATUS_ENDED;
                }

                cancel_series_info.delete_belongs_recurrence = false;
                cancel_series_info.shadow_state = true;
                cancel_series_info.cancellation_type = cancellation_type;

                cancel_json_payload = CreateCancelSeriesPayload(&cancel_series_info,f_vwss_sp_linear_booking_sysutil_ctx);

                /* incase of cancel series /DeleteAllEpisode, content identifier does not have program id.
                 * So try to get program id from planner.db by mapping with given showid if it is in planner.db */
                program_id = DBP_INVALID_PROGRAM_ID;
                DPPPVR_API_GetProgramIDFromShowID(cancel_series_info.show_id,rec_status_min_value,rec_status_max_value, &program_id);

                VWSS_LOG_INFO(("pgm_id:%u show_id:%s", program_id, cancel_series_info.show_id));
            }
            else
            {
                VWSS_LOG_ERROR(("invalid content identifier:%s content_type:%u content_source:%u",
                                                    session_data->req_data.request_content_id,content_type,content_source));
            }

            if((program_id != DBP_INVALID_PROGRAM_ID) &&
               (SYSTEM_STATUS_IS_OK(DPPPVR_API_GetPlannerInfoFromProgramID(program_id, &planner_props))))
            {
                /*copy series ID into the session*/
                session_data->identifier.series_id = planner_props.series_id;
                session_data->identifier.signup_id = planner_props.signup_hdl;

                /*set the background disabled flag only for the first time syncing;
                avoid setting on every retry*/
                if(session_data->attempts_left == MAX_LPS_SYNC_RETRY_ATTEMPTS + 1)
                {
                    /*turn off background update for this show*/
                    bgupdate_control_info.id_type = LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID;
                    bgupdate_control_info.id_value = planner_props.series_id;
                    bgupdate_control_info.extra_info.state_bitmask = cancel_series_info.event_state;
                    bgupdate_control_info.control = LINEAR_BOOKING_BGUPDATE_CONTROL_OFF;

                    (void)LINEAR_BOOKING_ControlBackgroundUpdate(&bgupdate_control_info);

                    /* During DeleteAllEpisode/Cancel Series, GCS:showid://XXX will be passed to middleware as content identifier.
                     * Middleware will extract show id from GCS content identifier and pass this show id to cloud to cancel series/deleteallepisode.
                     * But,Middleware is responsible to delete local content as well (planner.db),which will be based on program_id.
                     * So, we are updating content identifier format from GCS:showid:// to PED:PVR://. So that PPM will delete local content as well
                     */
                    UpdateContentIdentifier(session_handle,program_id);
                }
            }

            LINEAR_BOOKING_LPS_GetSyncPath(0, path, MAX_URL_LENGTH);
        }
        else
        {
            /*set the background disabled flag only for the first time syncing;
            avoid setting on every retry*/
            if(session_data->attempts_left == MAX_LPS_SYNC_RETRY_ATTEMPTS + 1)
            {
                sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
                sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

                (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(program_id, &sync_flags, 1);
            }

            LINEAR_BOOKING_LPS_GetSyncPath(session_data->identifier.program_id, path, MAX_URL_LENGTH);
        }

        session_data->attempts_left--;

        status = SendHttpRequest((char*)path, VWSS_SP_LINEAR_HTTP_REQ_TYPE_DELETE_LPS_BOOKING, cancel_json_payload, session_handle);
    }
    else
    {
        VWSS_LOG_ERROR(("Session MAX SYNC Attempts reached; will fail the sync NOW"));
    }

    if(status != VWSS_API_STATUS_OK)
    {
        /*set the sesison http status error code as internal error so that http error can be thrown to the user*/
        session_data->sync_http_status_code = HTTP_STATUS_CODE_500;

        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleDeleteLocalBooking(SESSION_HANDLE session_handle)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("HandleDeleteLocalBooking "));

    if(VWSS_API_STATUS_OK != DeleteLocalBooking(session_handle))
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS DeleteLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("DeleteLocalBooking "));

    if((ppm_status = PPM_HELPER_Execute(&session_data->req_data.ppm_helper_params, &request_handle)) == PPM_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("PPM_HELPER_Execute Success!!"));
        status = VWSS_API_STATUS_OK;

        if(session_data->identifier.signup_id != 0)
        {
            /* reset sync flag for signup as the same signup id can be reused when user books series again */
            sync_flags.bitmask = 0xFFFF;
            sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

            (void)LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit(session_data->identifier.signup_id, &sync_flags, 1);

            VWSS_LOG_INFO(("reset sync flag for signup hdl[%u]", session_data->identifier.signup_id));
        }
    }
    else
    {
        MarkSyncFlagsForDeletion(session_handle);

        VWSS_LOG_ERROR(("PPM_HELPER_Execute Failed with ppm_status[%d]", ppm_status));
    }

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED, session_handle);
    }

    return status;
}

static SYSTEM_STATUS HandleDeleteLocalBookingInDisconnectedMode(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};
    DP_PVR_SIGNUP_PROPS_VALUES signup_info = {0};
    DP_PVR_SIGNUP_DELETE_TABLE_PROPS    signup_del_props = {0};
    DP_PVR_PLANNER_PROPS_VALUES planner_props = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("HandleDeleteLocalBookingInDisconnectedMode "));

    if( (session_data->identifier.program_id != DBP_INVALID_PROGRAM_ID ) &&
        (SYSTEM_STATUS_IS_OK(DPPPVR_API_GetPlannerInfoFromProgramID(session_data->identifier.program_id, &planner_props))))
    {
        VWSS_LOG_INFO(("signup got in TLC Mode from program_id:%u",session_data->identifier.program_id));
        session_data->identifier.signup_id = planner_props.signup_hdl;
    }

    VWSS_LOG_INFO(("Delete signup in TLC Mode signup_id:%u program_id:%u content_id:%s",
                                        session_data->identifier.signup_id,
                                        session_data->identifier.program_id,
                                        session_data->req_data.request_content_id));

    if(session_data->identifier.signup_id != 0)
    {
        if(SYSTEM_STATUS_IS_OK(DPPPVR_API_GetSignupInfoFromSignupID(session_data->identifier.signup_id, &signup_info)))
        {
            VWSS_LOG_INFO(("retrieved signup details sync flag:%u", signup_info.sync_flags));

            if(IS_SYNC_FLAG_SET(signup_info.sync_flags, LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE))
            {
                /* copy all details which is required to insert into signup DELETED table */
                signup_del_props.signup_hdl = planner_props.signup_hdl;
                signup_del_props.series_id = signup_info.series_id;
                memcpy_s(signup_del_props.show_id, DP_PVR_PLANNER_SHOW_ID_LEN, signup_info.show_id, DP_PVR_PLANNER_SHOW_ID_LEN);

                VWSS_LOG_INFO(("signup delete table insert signup hdl:%u series id:%u showid:%s",
                                                    signup_del_props.signup_hdl,
                                                    signup_del_props.series_id,
                                                    signup_del_props.show_id));

                (void)DPPPVR_API_InsertIntoDeletedTable(DP_PVR_DB_TYPE_SIGNUP, &signup_del_props);
            }
            else
            {
                VWSS_LOG_INFO(("signup hdl:%u is not present in CLOUD", session_data->identifier.signup_id));
            }
        }
    }

    if(VWSS_API_STATUS_OK != DeleteLocalBooking(session_handle))
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleAddLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_LOG_FN_ENTRY();


    /*program already exists in planner; disallow background sync for foreground flow to be completed*/
    if(session_data->identifier.program_id != 0)
    {
        sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
        sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);
    }


    VWSS_LOG_INFO(("HandleAddLocalBooking "));

    if((ppm_status = PPM_HELPER_Execute(&session_data->req_data.ppm_helper_params, &request_handle)) == PPM_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("PPM_HELPER_Execute Success!!"));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("PPM_HELPER_Execute Failed with ppm_status[%d]", ppm_status));
    }

    if(status != VWSS_API_STATUS_OK)
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_ADD_LOCAL_BOOKING_FAILED, session_handle);
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleAddLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_LOG_INFO(("FGSYNCMLS HandleAddLocalBookingFailure "));

    session_data->operation_status = VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_FAILED;

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleSyncLocalBookingFailure(SESSION_HANDLE session_handle)
{
    VWSS_DECLARE_FN();

    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncLocalBookingFailure "));

    session_data->operation_status = VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_FAILED;

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    return VWSS_API_STATUS_OK;
}

static void MarkSyncFlagsForDeletion(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_DELETE_PENDING;
    sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);
}

static SYSTEM_STATUS DeleteBooking(SESSION_HANDLE session_handle)
{
    PPM_API_PARAMETER               *ppm_params = NULL;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    PPM_HELPER_PARAMS ppm_helper_params = { 0 };
    VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS* ppm_cb_params = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("DeleteBooking"));

    ppm_params = (PPM_API_PARAMETER *)VWS_alloc(2 * sizeof(PPM_API_PARAMETER));
    ppm_cb_params = (VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS*)VWS_alloc(sizeof(VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS));

    if(ppm_params && ppm_cb_params)
    {
        memset_s(ppm_params, sizeof(2 * sizeof(PPM_API_PARAMETER)), 0x00 , sizeof(2 * sizeof(PPM_API_PARAMETER)));
        memset_s(ppm_cb_params, sizeof(VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS), 0x00, sizeof(VWSS_SP_LINEAR_BOOKING_DELETE_PPM_CB_PARAMS));

        ppm_params[0].item_indx = 0;
        ppm_params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
        ppm_params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

        ppm_params[1].item_indx = 0;
        ppm_params[1].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[1].params.content_identifier = session_data->req_data.destination_content_id;

        ppm_helper_params.client_handle = (PPM_API_CLIENT_HANDLE) GetPPMClientHandle();
        ppm_helper_params.operation_type = PPM_API_REQUEST_OPERATION_TYPE_CANCEL;
        ppm_helper_params.ppm_params = ppm_params;
        ppm_helper_params.count = 2;
        ppm_helper_params.response_clbk = PPMExecuteDeleteListener;

        ppm_cb_params->session_handle = session_handle;
        ppm_cb_params->ppm_params = ppm_params;

        ppm_helper_params.tag = ppm_cb_params;

        if((ppm_status = PPM_HELPER_Execute(&ppm_helper_params, &request_handle)) == PPM_API_STATUS_OK)
        {
            VWSS_LOG_INFO(("PPM_HELPER_Execute Success for delete!!"));
        }
        else
        {
            VWSS_LOG_ERROR(("PPM_HELPER_Execute Failure for delete: status[%d], Will proceed Anyway!!", ppm_status));

            MarkSyncFlagsForDeletion(session_handle);

            SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_DELETE_LOCAL_BOOKING_COMPLETED, session_handle);
        }
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleBookingSuccess(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("FGSYNCMLS HandleBookingSuccess"));

    /* Add Anytime Sync flag as well for planner entry and signup entry, As booking is success with LPS */
    sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED | LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE;
    sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    if(session_data->identifier.program_id != 0)
    {
        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(session_data->identifier.program_id, &sync_flags, 1);

        VWSS_LOG_INFO(("Any Time Sync flag is set for program[%u]", session_data->identifier.program_id));

        LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID, session_data->identifier.program_id);
    }

    if(session_data->identifier.signup_id != 0)
    {
        (void)LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit(session_data->identifier.signup_id, &sync_flags, 1);

        VWSS_LOG_INFO(("Any Time Sync flag is set for signup hdl[%u]", session_data->identifier.signup_id));

        LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE_SIGNUP_ID, session_data->identifier.signup_id);
    }

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleLocalBookingSuccessInDisconnectedMode(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("HandleLocalBookingSuccessInDisconnectedMode"));

    sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
    sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    /* update ASYNC pending flag only for series booking as standalone episode is taken care in cloud_sync component
     * and dont need to repeat the query for single episode booking */
    if(session_data->identifier.signup_id != 0)
    {
        VWSS_LOG_INFO(("Sync flag update request for signup_id:%u flag:0x%x",session_data->identifier.signup_id, sync_flags.bitmask));
        (void)LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit(session_data->identifier.signup_id, &sync_flags, 1);
    }

    SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE, session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}



SYSTEM_STATUS ParseLPSErrorResponse(
                                        uint8_t *http_response_buffer,
                                        VWSS_SP_LINEAR_BOOKING_ERROR_DATA* error_data,
                                        SYSTEMUTIL_JSON_Item* json_item)
{
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item item_node = NULL;
    const char *item_value = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("FGSYNCMLS ParseLPSErrorResponse error response:[%s]", http_response_buffer));

    if(NULL == (json_root = SYSTEMUTIL_JSON_Parse((const char *)http_response_buffer, f_vwss_sp_linear_booking_sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("Parsing data failed"));
    }
    else if(NULL != (item_node = SYSTEMUTIL_JSON_Object_GetItem(json_root,"errorString")))
    {
        item_value = SYSTEMUTIL_JSON_Item_GetString(item_node);

        if(NULL != item_value)
        {
            error_data->err_message[0] = item_value;
            VWSS_LOG_INFO(("ParseLPSErrorResponse: Error Response parsed err_messagr:%s", error_data->err_message[0]));
            status = VWSS_API_STATUS_OK;
        }
    }
    *json_item = json_root;

    /*cannot free the json root here since the error string pointed to is still in use*/
    return status;
}


static SYSTEM_STATUS HandleResetState(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    VWSS_SP_LINEAR_BOOKING_ERROR_DATA err_data = {0};
    SYSTEMUTIL_JSON_Item json_root = NULL;

    VWSS_DECLARE_FN();

    /*there has been a local PPM operation execution failure*/
    if(session_data->req_data.ppm_api_status != PPM_API_STATUS_OK)
    {
        /*let the legacy flow handle the errors*/
        VWSS_LOG_INFO(("HandleResetState: PPM execute has failed; let the legacy flow handle the error case"));
    }
    /*there has been a failure whenPPM tried doing a booking related operation*/
    else if((session_data->req_data.ppm_resp) && (session_data->req_data.ppm_resp->status != PPM_API_REQUEST_STATUS_OK))
    {
        /*let the legacy flow handle the booking error usecases*/
        VWSS_LOG_INFO(("HandleResetState: PPM Local booking ahs retruend error response; let the legacy flow handle the error case"));
    }
    else if(!IS_HTTP_REQUEST_SUCCESS(session_data->sync_http_status_code))
    {
        err_data.http_code = session_data->sync_http_status_code;
        /*If sync error has ocured on the LPS side*/
        if((session_data->http_data.http_response_buffer) &&
            (VWSS_API_STATUS_OK == ParseLPSErrorResponse(session_data->http_data.http_response_buffer, &err_data, &json_root)))
        {
            /*the error response is from LPS*/
            err_data.err_id = HTTP_ERROR_ID_LPS_SYNC_ERROR;
        }
        /*If sync error has ocured on the client side*/
        else
        {
            err_data.err_id = HTTP_ERROR_ID_LPS_UNREACHABLE_ERROR;
            err_data.err_message[0] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
        }
    }
    else if(session_data->operation_status != VWSS_SP_LINEAR_BOOKING_OPERATION_STATUS_OK)
    {
        /*form generic error response*/
        err_data.http_code = HTTP_STATUS_CODE_500;
        err_data.err_id = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
        err_data.err_message[0] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
    }

    /*send LPS HTTP sync error response only for booking and deletion usecase; stop recording should never send the sync  failure
    response*/
    if(err_data.http_code &&
            (IS_BOOKING_REQUEST(session_data->req_data.req_type) ||
            IS_DELETE_REQUEST(session_data->req_data.req_type)))
    {
        /*form error json here and send to the caller*/
        SendErrorResponse(session_handle, &err_data);

        /* free all the memory alloacted as part of error JSON tree here
           as all the required details are stored in given structure ; we cannot free
           before sending the response since the error data structure points to the string in error json*/
        if(json_root)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_root);
        }
    }
    else
    {
        /*Hook on to the legacy flow;
        send PPM error response for any kind of user action*/
        if(session_data->req_data.ppm_resp != NULL)
        {
            VWSS_LOG_INFO(("HandleResetState: Send aciton response"));

            SendPPMErrorResponse(session_data->req_data.ppm_resp);
        }
    }
    DestroySession(session_handle);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS HandleCheckSyncRequisites(SESSION_HANDLE session_handle)
{
    if(VWS_NWM_GetConnectionState( ) != VWS_NWM_CONN_STATUS_CONNECTED)
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_NOT_REQUIRED, session_handle);
    }
    else
    {
        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_SYNC_REQUIRED, session_handle);
    }
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleSyncLocalBooking(SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t path[MAX_URL_LENGTH]={0};
    SYSTEMUTIL_JSON_Item json_payload = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    ULONG program_id = 0U;
    LINEAR_BOOKING_DB_PROPS_VALUES db_props = {0};

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("FGSYNCMLS HandleSyncLocalBooking"));

    if(session_data->attempts_left != 0)
    {
        session_data->attempts_left--;

        /* incase of series booking(GCL:seriesid://29455~signupid://5~~), we wont be having program id in content identifier.
         * In this case, we can extract dvb content ref from ppm_helper_params. Using DVB REF we have to query DBP_GetContent
         * to get planner program id */
        if(session_data->identifier.program_id == 0)
        {
            if(VWSS_API_STATUS_OK == GetProgramID(session_data->req_data.request_content_id, &program_id))
            {
                VWSS_LOG_INFO(("Extracted program_id from event ref value:%d", program_id));
                session_data->identifier.program_id = program_id;
            }
            else
            {
                VWSS_LOG_ERROR(("failed to get program id GetProgramID( )"));
            }
        }
        else
        {
            program_id = session_data->identifier.program_id;
        }

        if(program_id != 0)
        {
            if(!SYSTEM_STATUS_IS_OK(LINEAR_BOOKING_FetchDatabaseEntry(program_id, &db_props)))
            {
                VWSS_LOG_ERROR(("LINEAR_BOOKING_FetchDatabaseEntry failed"));
            }
            else if(NULL != (json_payload = LINEAR_BOOKING_LPS_FormRequest(&db_props, f_vwss_sp_linear_booking_sysutil_ctx, true, true)))
            {
                LINEAR_BOOKING_LPS_GetSyncPath(program_id, path, MAX_URL_LENGTH);

                status = SendHttpRequest((char*)path, VWSS_SP_LINEAR_HTTP_REQ_TYPE_ADD_LPS_BOOKING, json_payload, session_handle);

                SYSTEMUTIL_JSON_Item_Delete(json_payload);
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Session MAX SYNC Attempts reached; will fail the sync NOW"));
    }

    if(status != VWSS_API_STATUS_OK)
    {
        /*set the sesison http status error code as internal error so that http error can be thrown to the user*/
        session_data->sync_http_status_code = HTTP_STATUS_CODE_500;

        SendSMInput(VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_FAILED, session_handle);
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}

static size_t HttpDataReadCallbackForLinearBooking(char *buffer, size_t size, size_t n_items, void *in_stream)
{
    VWSS_SP_HTTP_PAYLOAD *payload_ptr = (VWSS_SP_HTTP_PAYLOAD *)in_stream;
    size_t len = 0;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("size [%d], nitems [%d], payload_ptr->data_left [%d]", size, n_items, payload_ptr->data_left));
    if((payload_ptr) && (payload_ptr->data_left > len))
    {
        len = strnlen_s((const char *)payload_ptr->payload, (size*n_items));
        memcpy_s((void *)buffer, (size*n_items),(const void *)payload_ptr->payload, len);
        payload_ptr->data_left -= (uint32_t)len;
        payload_ptr->payload += len;
    }
    else if(payload_ptr->data_left == 0)
    {
        VWSS_LOG_INFO(("All data has been read.\n"));
    }

    return (len);
}

static SYSTEM_STATUS FormGeneralHeaders(HTTP_API_Slist_t **header_list)
{
    VWSS_DECLARE_FN();

    HTTP_API_Slist_t* tmp_header_list = NULL;
    uint8_t hdr_indx = 0;

    for(;hdr_indx < sizeof(f_general_headers)/sizeof(f_general_headers[0]); hdr_indx++)
        APPEND_HEADER(*header_list, tmp_header_list, f_general_headers[hdr_indx])


    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS FormHTTPHeaders(SYSTEMUTIL_JSON_Item payload,
                                        VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data,
                                        HTTP_OPTION_VALUES* headers,
                                        HTTP_API_Slist_t **header_list,
                                        uint8_t* nb_headers)
{
    VWSS_SP_HTTP_PAYLOAD *payload_ptr = NULL;
    uint8_t num_headers = 0U;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t content_len_Str[VWS_TEMP_STRING_LENGTH_128B] = {'\0'};

    VWSS_DECLARE_FN();

    status = FormGeneralHeaders(header_list);

    /*we have a payload to be sent to server*/
    if((status == VWSS_API_STATUS_OK) && payload)
    {
        payload_ptr = (VWSS_SP_HTTP_PAYLOAD *)VWS_calloc(1,sizeof(VWSS_SP_HTTP_PAYLOAD));

        if(payload_ptr != NULL)
        {
            if((payload_ptr->payload = SYSTEMUTIL_JSON_Print(payload, f_vwss_sp_linear_booking_sysutil_ctx)) != NULL)
            {
                payload_ptr->data_left = (uint32_t)strnlen_s((const char *)payload_ptr->payload, MAX_PAYLOAD_LEN);

                /*need to store both payload pointer as well as payload data for session to free it later*/
                session_data->http_data.payload_ptr = payload_ptr;
                session_data->http_data.payload_data = payload_ptr->payload;

                sprintf((char*)content_len_Str, "Content-Length: %d" , payload_ptr->data_left);

                VWSS_LOG_INFO(("body len %d, body : \n%s ",payload_ptr->data_left,payload_ptr->payload));

                if((*header_list = HTTP_API_SlistAppend(*header_list, (char*)content_len_Str)) == NULL)
                {
                    VWSS_LOG_ERROR(("HTTP_API_SlistAppend : Content-Length: header failed"));
                    status = VWSS_API_STATUS_ERROR;
                }
            }
            else
            {
                 VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Print failed"));
                 VWS_free(payload_ptr);
                 payload_ptr = NULL;
                 status = VWSS_API_STATUS_ERROR;
            }
        }
    }

    if(status == VWSS_API_STATUS_OK)
    {
        *(headers+num_headers) = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER, (void*)*header_list};
        num_headers++;

        if(payload_ptr)
        {
            *(headers+num_headers) = (HTTP_OPTION_VALUES){HTTP_API_OPT_READDATA, (void*)payload_ptr};
            num_headers++;
            *(headers+num_headers) = (HTTP_OPTION_VALUES){HTTP_API_OPT_INFILESIZE, (void*)(payload_ptr->data_left)};
            num_headers++;
            *(headers+num_headers) = (HTTP_OPTION_VALUES){HTTP_API_OPT_READFUNCTION, (void*)HttpDataReadCallbackForLinearBooking};
            num_headers++;
        }
    }

    *nb_headers = num_headers;
    VWSS_LOG_INFO(("Number of headers appended %d", num_headers));

    return status;
}


static SYSTEM_STATUS SendHttpRequest(char* path,
                                    VWSS_SP_LINEAR_HTTP_REQ_TYPE req_type,
                                    SYSTEMUTIL_JSON_Item payload,
                                    SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char url[MAX_URL_LENGTH] = {0};
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_REQUEST_METHOD request = HTTP_REQUEST_METHOD_POST;
    HTTP_OPTION_VALUES headers[10U] = {{0}};
    char query_params[MAX_URL_LENGTH] = {0};
    uint8_t nb_headers = 10U;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    HTTP_API_Handle_t *http_session_handle;

    VWSS_LOG_FN_ENTRY();

    switch(req_type)
    {
        case VWSS_SP_LINEAR_HTTP_REQ_TYPE_ADD_LPS_BOOKING:
        {
            request = HTTP_REQUEST_METHOD_PUT;
            status = FormHTTPHeaders(payload, session_data, headers, &header_list, &nb_headers);
        }
        break;

        case VWSS_SP_LINEAR_HTTP_REQ_TYPE_DELETE_LPS_BOOKING:
        {
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD_WITH_SHADOW
            if(session_data->cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_ITEM)
            {
                /* fill the query params only incase of single event delete */
                snprintf((char*)query_params, MAX_URL_LENGTH, "?shadow=true");
                request = HTTP_REQUEST_METHOD_DELETE;
            }
            else
            {
                /* POST should be used for cancel series */
                request = HTTP_REQUEST_METHOD_POST;
            }
#endif

            status = FormHTTPHeaders(payload, session_data, headers, &header_list, &nb_headers);
        }
        break;

        case VWSS_SP_LINEAR_HTTP_REQ_TYPE_STOP_LPS_BOOKING:
        {
            request = HTTP_REQUEST_METHOD_POST;

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD_WITH_SHADOW
            snprintf((char*)query_params, MAX_URL_LENGTH, "?shadow=true");
#endif
            status = FormHTTPHeaders(payload, session_data, headers, &header_list, &nb_headers);
        }
        break;

        default:
            VWSS_LOG_ERROR(("Unknown request [%d]", req_type));
            break;
    }

    if(status == VWSS_API_STATUS_OK)
    {
        session_data->http_data.req_header_list = header_list;
        session_data->http_data.req_type = req_type;

        snprintf((char*)url, MAX_URL_LENGTH, "http://localhost:%u/%s%s",VWSC_GET_HTTPSERVER_PORTNUM(), path, query_params);

        VWSS_LOG_INFO (("HTTPCLIENT_SendAsyncRequest URL <%s> req[%d]", url, session_data->req_data.req_type));

        if (OK != HTTPCLIENT_API_SendAsyncRequest((uint8_t *)url,
                                        HttpAsyncNotificationCBForLinearBooking,
                                        HttpWriteCBForLinearBooking,
                                        HttpHeaderCBForLinearBooking,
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

static size_t HttpWriteCBForLinearBooking(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    size_t length = 0;
    size_t realloc_size = 0U;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = NULL;

    VWSS_LOG_FN_ENTRY();

    if(userdata != NULL)
    {
        session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)userdata;

        length = (size * nmemb);

        if ((length > 0)&&(buffer != NULL))
        {
            VWSS_LOG_INFO(("HttpWriteCBForLinearBooking:%s size:%u", buffer, length));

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

            VWSS_LOG_INFO(("HttpWriteCBForLinearBooking: [MEMDBG]alloated memory [%u]", session_data->http_data.http_response_buffer));

            if (session_data->http_data.http_response_buffer != NULL)
            {
                /* Copy the chunk received newly from the 'buffer' */
                memcpy_s((session_data->http_data.http_response_buffer + session_data->http_data.http_response_buffer_len),
                    length, buffer, length);
                session_data->http_data.http_response_buffer_len += (uint32_t)length;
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

static size_t HttpHeaderCBForLinearBooking(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForLinearBooking( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    VWSS_SP_LINEAR_HTTP_ASYNC_RESP *async_response = NULL;
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle = 0;
#endif
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HttpAsyncNotificationCBForLinearBooking is called event [%d] status[%x]",
        event,status));

    async_response = (VWSS_SP_LINEAR_HTTP_ASYNC_RESP *)VWS_calloc(1, sizeof(VWSS_SP_LINEAR_HTTP_ASYNC_RESP));
    if (async_response != NULL)
    {
        async_response->http_session_hdl = session_handle;
        async_response->event = event;
        async_response->session_handle = (SESSION_HANDLE)userData;

        /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob((THREADPOOL_API_POOLHANDLE)VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)HttpAsyncResponseHandler,
                                   (void *) async_response,
                                   NULL,
                                   &job_handle);
#else
        HttpAsyncResponseHandler((void *)async_response);
#endif /* THREAD_POOL_ENABLE */
    }
    else
    {
        VWSS_LOG_ERROR(("memory allocation failed for async_response in HTTPASync Callback"));
    }

    return;
}

static void FreeSessionHttpData(SESSION_HANDLE session_handle)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    VWSS_SP_HTTP_PAYLOAD *payload_ptr = (VWSS_SP_HTTP_PAYLOAD *)session_data->http_data.payload_ptr;
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO((" FreeSessionHttpData "));

    if ((session_data) && (session_data->http_data.http_response_buffer != NULL))
    {
        VWSS_LOG_INFO(("FreeSessionHttpData: [MEMDBG]freed memory [%u]", session_data->http_data.http_response_buffer));
        VWSS_SAFE_FREE(session_data->http_data.http_response_buffer);
        session_data->http_data.http_response_buffer = NULL;
        session_data->http_data.http_response_buffer_len = 0U;
        session_data->http_data.req_type = VWSS_SP_LINEAR_HTTP_REQ_TYPE_NONE;
    }

    if ((session_data) && (session_data->http_data.req_header_list != NULL))
    {
        HTTP_API_SlistFreeAll(session_data->http_data.req_header_list);
        session_data->http_data.req_header_list = NULL;
    }

    if(payload_ptr != NULL)
    {
        VWS_free(payload_ptr);
        payload_ptr = NULL;
    }

    if(session_data->http_data.payload_data != NULL)
    {
          f_vwss_sp_linear_booking_sysutil_ctx->freeFn(session_data->http_data.payload_data);
          session_data->http_data.payload_data = NULL;
    }

    return;
}

static void HttpAsyncResponseHandler( void *resp)
{
    VWSS_SP_LINEAR_BOOKING_SYNC_STATUS sync_status = VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_NONE;
    VWSS_SP_LINEAR_HTTP_ASYNC_RESP *async_resp = (VWSS_SP_LINEAR_HTTP_ASYNC_RESP *)resp;
    ULONG http_code = 0U;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = NULL;
    SESSION_HANDLE session_handle = INVALID_SESSION_HANDLE;
    LINEAR_BOOKING_LPS_RESPONSE_INFO  lps_resp_data = {0};
    LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO bgupdate_control_info = {0};

    VWSS_DECLARE_FN();

    if(async_resp != NULL)
    {
        if(async_resp->session_handle != NULL)
        {
            HTTP_API_GetInfo(async_resp->http_session_hdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);

            session_handle = async_resp->session_handle;

            session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;

            session_data->sync_http_status_code = http_code;

            VWSS_LOG_MIL(("FGSYNCMLS HTTP event [%d] Response code[%d]", async_resp->event, http_code));

            /* ignore pps errors which comes with http status code 510 and go to success flow */
            if(IS_HTTP_REQUEST_SUCCESS(http_code))
            {
                sync_status = VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_OK;

                if((IS_BOOKING_REQUEST(session_data->req_data.req_type)) &&
                     (SYSTEM_STATUS_OK == LINEAR_BOOKING_ParseLPSBookingResponse(
                                                            session_data->http_data.http_response_buffer,
                                                            f_vwss_sp_linear_booking_sysutil_ctx,
                                                            &lps_resp_data)))
                {
                    VWSS_LOG_INFO(("successfully got show id:%s",lps_resp_data.show_id));

                    LINEAR_BOOKING_UpdateProperty(session_data->identifier.program_id, &(lps_resp_data.show_id), LINEAR_BOOKING_UPDATE_PROP_TYPE_SHOW_ID);

                    VWSS_LOG_INFO(("show id update program_id:%u signup_id:%u req_content_id:%s dest_content_id:%s",
                                                    session_data->identifier.program_id,
                                                    session_data->identifier.signup_id,
                                                    session_data->req_data.request_content_id,
                                                    session_data->req_data.destination_content_id));

                    /* check whether this episode booked for series or not. if this episode is booked for series
                     * then update show id into signup.db */
                    if(session_data->identifier.signup_id != 0)
                    {
                        DPPPVR_API_UpdateShowID(DP_PVR_DB_TYPE_SIGNUP, session_data->identifier.signup_id, lps_resp_data.show_id);
                    }
                }
            }
            else if((http_code == HTTP_STATUS_CODE_500)||(http_code == HTTP_STATUS_CODE_502)||(http_code == HTTP_STATUS_CODE_503))
            {
                VWSS_LOG_MIL(("HTTP event [%d] Retriable Response code[%d]", async_resp->event, http_code));
                sync_status = VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_RECOVERABLE;
            }
            else
            {
                VWSS_LOG_ERROR(("Http retured error: Event [%d] HttpCode[%lu]", async_resp->event, http_code));
                sync_status = VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_FAILED;
            }

            /* Destroy session created in HTTPCLIENT_API_SendAsyncRequest(). */
            if (NULL != async_resp->http_session_hdl)
            {
                HTTP_API_SessionDestroy(async_resp->http_session_hdl);
            }

            SendSMInputOnHttpResponse(session_handle, sync_status);
        }
        else
        {
            VWSS_LOG_ERROR(("session handle is invalid"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("NULL responce"));
    }

    VWSS_SAFE_FREE(async_resp);
}

static void SendSMInputOnHttpResponse(SESSION_HANDLE session_handle, VWSS_SP_LINEAR_BOOKING_SYNC_STATUS sync_status)
{
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    VWSS_SP_LINEAR_BOOKING_SESSION_INPUT sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_NONE;

    if((session_data) && (session_data->session_state == VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_LOCAL_BOOKING))
    {
        if(sync_status == VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_OK)
        {
            sm_input= VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_COMPLETED;
        }
        else if(sync_status == VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_RECOVERABLE)
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_LOCAL_BOOKING;
        }
        else
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_LOCAL_BOOKING_FAILED;
        }
    }
    else if ((session_data) && (session_data->session_state == VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_DELETE_LOCAL_BOOKING))
    {
        if(sync_status == VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_OK)
        {
            sm_input= VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_COMPLETED;
        }
        else if(sync_status == VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_RECOVERABLE)
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_RETRY_SYNCING_DELETE_LOCAL_BOOKING;
        }
        else
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_DELETE_LOCAL_BOOKING_FAILED;
        }
    }
    else if ((session_data) && (session_data->session_state == VWSS_SP_LINEAR_BOOKING_STATE_SYNCING_STOP_LOCAL_BOOKING))
    {
        if(sync_status == VWSS_SP_LINEAR_BOOKING_SYNC_STATUS_OK)
        {
            sm_input= VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_COMPLETED;
        }
        else
        {
            sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_SYNCING_STOP_LOCAL_BOOKING_FAILED;
        }
    }
    else if((session_data) && (session_data->session_state == VWSS_SP_LINEAR_BOOKING_STATE_ERROR))
    {
        sm_input = VWSS_SP_LINEAR_BOOKING_INPUT_RESET_STATE;
    }

    if(sm_input != VWSS_SP_LINEAR_BOOKING_INPUT_NONE)
    {
        SendSMInput(sm_input, session_handle);
    }
    return;
}


static SYSTEM_STATUS GetProgramID(uint8_t* content_id, ULONG *program_id)
{
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    DVB_EVENT_REF           event_ref = {0};
    ULONG pvr_property_id[1]  = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] ={INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (( OK == CU_GetContentType((UBYTE *)content_id, &content_type)) &&
        (content_type == CU_CONTENT_TYPE_LINEAR))
    {
        VWSS_LOG_INFO(("Booked event content ref:%s", content_id));

        if(OK == CU_GetContentReference(
                        content_id,
                        CU_GET_REF_TYPE_EVENT_REF,
                        (uint8_t *)&event_ref,
                        sizeof(DVB_EVENT_REF)))
        {
            VWSS_LOG_INFO(("retrieve DVB Content success ONID:0x%x,TSID:0x%x,SID:0x%x, EID:0x%x",
                event_ref.original_network_id,
                event_ref.transport_stream_id,
                event_ref.service_id,
                event_ref.event_id));

            ppvr_property.pvr_property_id = EMD_PLANNER_PROP_EVENT_REF;
            ppvr_property.property_value.priv_value.size= sizeof(DVB_EVENT_REF);
            ppvr_property.property_value.priv_value.priv_value= &event_ref;

            pvr_property_id[0] = EMD_PLANNER_PROP_PROGRAMID;
            ppvr_result_prop[0].integer_value = (unsigned long*)program_id;

            content_request.content_req_prop.num_props = 1U;
            content_request.content_req_prop.prop_id_list = (unsigned long*)pvr_property_id;
            content_request.num_of_req_results = 1U;
            content_request.filter_content.num_of_properties = 1;
            content_request.filter_content.content_property = &ppvr_property;

            content_result.content_res_props = ppvr_result_prop;

            if(!SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
            {
                VWSS_LOG_ERROR(("DBP_GetContent failed for prgmid[%lu]", *program_id));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("DBP_GetContent success .prgmid[%lu]",*program_id));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Failed to retrieve DVB Content Reference"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid content_type:%u", content_type));
    }

    VWSS_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS GetRequestContentIdentifier(PPM_HELPER_PARAMS *ppm_helper_params, uint8_t* content_identifier)
{
    PPM_API_PARAMETER *ppm_params;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t loop_index = 0;

    VWSS_DECLARE_FN();

    if( (content_identifier != NULL) && (ppm_helper_params != NULL) && (ppm_helper_params->ppm_params != NULL))
    {
        ppm_params = ppm_helper_params->ppm_params;

        VWSS_LOG_INFO(("PPM param bag count:%u",ppm_helper_params->count));

        for(loop_index=0; loop_index <ppm_helper_params->count; ++loop_index)
        {
            if(ppm_params[loop_index].parameter_type == PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER)
            {
                strcpy_s((char*)content_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                    (char *)ppm_params[loop_index].params.content_identifier);

                VWSS_LOG_INFO(("Request content identifier:%s",content_identifier));
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid params content_identifier:%p ppm_helper_params:%p ppm_params:%p",
                                    content_identifier, ppm_helper_params, ppm_helper_params->ppm_params));
    }

    VWSS_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS GetCancelBookingType(SESSION_HANDLE session_handle, PPM_API_CANCELLATION_TYPE *cancellation_type)
{
    PPM_API_PARAMETER *ppm_params = NULL;
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t loop_index = 0;
    uint32_t ppm_param_count = 0;

    VWSS_DECLARE_FN();

    ppm_params = session_data->req_data.ppm_helper_params.ppm_params;
    ppm_param_count = session_data->req_data.ppm_helper_params.count;

    if( (ppm_params != NULL) && (NULL != cancellation_type))
    {
        VWSS_LOG_INFO(("PPM param bag count:%u",ppm_param_count));

        for(loop_index=0; loop_index <ppm_param_count; ++loop_index)
        {
            if(ppm_params[loop_index].parameter_type == PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE)
            {
                *cancellation_type = ppm_params[loop_index].params.cancellation_type;
                VWSS_LOG_INFO(("cancellation_type is :%u",*cancellation_type));
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid params ppm_params:%p cancellation_type:%p ppm_param_count:%u",
                                    ppm_params, cancellation_type, ppm_param_count));
    }

    VWSS_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEMUTIL_JSON_Item CreateCancelSeriesPayload(VWSS_SP_SERIES_CANCEL_DETAILS *cancel_series_info, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     array_item = NULL;
    SYSTEMUTIL_JSON_Item     ObjectItem = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    VWSS_DECLARE_FN();

    payload = SYSTEMUTIL_JSON_Item_CreateObject(ctx);

    if(payload != NULL)
    {
        do
        {
            item = SYSTEMUTIL_JSON_Item_CreateString("delete", ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("failed to create string DELETE "));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(payload,"action",item);

            array_item  = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
            if(array_item  == NULL)
            {
                VWSS_LOG_ERROR(("failed to create Array"));
                break;
            }

            ObjectItem = SYSTEMUTIL_JSON_Item_CreateObject(ctx);
            if(ObjectItem == NULL)
            {
                VWSS_LOG_ERROR(("failed to create Object"));
                break;
            }

            item = SYSTEMUTIL_JSON_Item_CreateString((char*)cancel_series_info->show_id, ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("create string failed for Show id"));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"groupId",item);

            item = SYSTEMUTIL_JSON_Item_CreateString((char*)"SHOW",ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("create string failed for groupType"));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"groupType",item);

            if(SYSTEM_STATUS_OK != CreateEventStatePayload(cancel_series_info, ctx, payload, ObjectItem))
            {
                VWSS_LOG_ERROR(("CreateEventStatePayload failed to create"));
                break;
            }

            item = SYSTEMUTIL_JSON_Item_CreateBool(cancel_series_info->delete_recurrence, ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("create string failed for deleteRecurrence"));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"deleteRecurrence",item);


            item = SYSTEMUTIL_JSON_Item_CreateBool(cancel_series_info->delete_belongs_recurrence, ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("create string failed for belongsToRecurrence"));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"belongsToRecurrence",item);

            item = SYSTEMUTIL_JSON_Item_CreateBool(cancel_series_info->shadow_state, ctx);
            if(item == NULL)
            {
                VWSS_LOG_ERROR(("Forming LPS Shadow paramter has failed "));
                break;
            }
            SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"shadow",item);

            SYSTEMUTIL_JSON_Array_AddItem(array_item ,ObjectItem);

            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"groups",array_item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }
            return payload;
        }while(0);
    }
    else
    {
        VWSS_LOG_ERROR(("invalid param payload:%p ctx:%p", payload,ctx));
    }

    if(payload != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(payload);
    }

    return NULL;
}

static SYSTEM_STATUS CreateEventStatePayload(
                                    VWSS_SP_SERIES_CANCEL_DETAILS *cancel_series_info,
                                    SYSTEMUTIL_CTX_Context ctx,
                                    SYSTEMUTIL_JSON_Item payload,
                                    SYSTEMUTIL_JSON_Item     ObjectItem)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     Cancel_array_item = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VWSS_DECLARE_FN();

    if((NULL != cancel_series_info) && (payload != NULL))
    {
        do
        {
            if(cancel_series_info->event_state != 0)
            {
                Cancel_array_item = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
                if(Cancel_array_item == NULL)
                {
                    VWSS_LOG_ERROR(("failed to create CancelArrayItem Array Item"));
                    break;
                }

                if(cancel_series_info->event_state & LINEAR_BOOKING_STATE_RECORDED)
                {
                    item = SYSTEMUTIL_JSON_Item_CreateString("RECORDED",ctx);
                    if(item == NULL)
                    {
                        VWSS_LOG_ERROR(("create string failed for RECORDED states"));
                        break;
                    }
                    SYSTEMUTIL_JSON_Array_AddItem(Cancel_array_item, item);
                }

                if(cancel_series_info->event_state & LINEAR_BOOKING_STATE_RECORDING)
                {
                    item = SYSTEMUTIL_JSON_Item_CreateString("RECORDING",ctx);
                    if(item == NULL)
                    {
                        VWSS_LOG_ERROR(("create string failed for RECORDING states"));
                        break;
                    }
                    SYSTEMUTIL_JSON_Array_AddItem(Cancel_array_item, item);
                }

                if(cancel_series_info->event_state & LINEAR_BOOKING_STATE_BOOKED)
                {
                    item = SYSTEMUTIL_JSON_Item_CreateString("BOOKED",ctx);
                    if(item == NULL)
                    {
                        VWSS_LOG_ERROR(("create string failed for BOOKED states"));
                        break;
                    }
                    SYSTEMUTIL_JSON_Array_AddItem(Cancel_array_item, item);
                }

                SYSTEMUTIL_JSON_Object_AddItem(ObjectItem,"states",Cancel_array_item);
                status = SYSTEM_STATUS_OK;
            }

        }while(0);
    }
    else
    {
        VWSS_LOG_ERROR(("invalid param payload:%p ctx:%p cancel_series_info:%p", payload,ctx,cancel_series_info));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS UpdateContentIdentifier(SESSION_HANDLE session_handle, ULONG program_id)
{
    PPM_API_PARAMETER *ppm_params = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t loop_index = 0;
    PPM_HELPER_PARAMS ppm_helper_params = {0};
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
    VWSS_SP_LINEAR_BOOKING_SESSION_DATA *session_data = (VWSS_SP_LINEAR_BOOKING_SESSION_DATA*)session_handle;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE   content_source = CU_CONTENT_SOURCE_INVALID;

    VWSS_DECLARE_FN();

    ppm_helper_params = session_data->req_data.ppm_helper_params;

    if(ppm_helper_params.ppm_params != NULL)
    {
        ppm_params = ppm_helper_params.ppm_params;

        VWSS_LOG_INFO(("PPM param bag count:%u",ppm_helper_params.count));

        for(loop_index=0; loop_index <ppm_helper_params.count; ++loop_index)
        {
            if(ppm_params[loop_index].parameter_type == PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER)
            {
                VWSS_LOG_INFO(("Existing content identifier:%s",ppm_params[loop_index].params.content_identifier));

                CU_GetContentType(ppm_params[loop_index].params.content_identifier, &content_type);
                CU_GetContentSource(ppm_params[loop_index].params.content_identifier, &content_source);

                /* modify only if content type is group, and source belongs to cloud. Because when MW receives content identifier
                 * it will be format of GCD:showid://showidValue (example GCD:showid://S1C5D2211). This show id is require
                 * only for cloud not for local. So, for local we need to create PED:PVR:// and send it to PPM.
                 * Hence, we are creating PED:PVR:// here. so that local events also gets deleted
                 */
                if((CU_CONTENT_TYPE_GROUP == content_type) && (CU_CONTENT_SOURCE_SERVER == content_source))
                {
                    memset_s(ppm_params[loop_index].params.content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                                                    0U, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    device_content_ref.program_id = program_id;
                    device_content_ref.device_id = (char *)"me";

                    if(OK == (CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                                                         CU_CONTENT_TYPE_PVR,
                                                         &device_content_ref,
                                                         (UBYTE *)ppm_params[loop_index].params.content_identifier,
                                                         MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
                    {
                        VWSS_LOG_INFO(("Modified content identifier:%s",ppm_params[loop_index].params.content_identifier));
                        status = VWSS_API_STATUS_OK;
                    }
                    else
                    {
                        VWSS_LOG_INFO(("failed to create PED:PVR://content identifier belongs to standalone event "));
                    }
                    break;
                }
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid params session_data:%p ppm_params:%p",session_data,ppm_helper_params.ppm_params));
    }

    VWSS_LOG_FN_EXIT(status);
    return(status);
}

