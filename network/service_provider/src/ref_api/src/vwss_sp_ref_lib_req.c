/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider for PPM
*  Task/Module Name    : SP
*  File Name           : vwss_sp_ref_lib_req.c
*  Author              : Maudhuri Gautam
*  Originated          : 01-July-2016
*
*  Description         : This file provides the Ref library interfaces required by the
*                           clients to interact with the service provider for request
*
******************************************************************************/

/* standard library includes */
#include "time.h"
#include "sqlite3.h"
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "stdlib.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_event_property.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Inter module includes */
#include "apippm.h"
#include "ppm_helper.h"
#include "content_util.h"
#include "xtvcontrol.h"
#include "dp_api.h"
#include "dpp_event_api.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* App engine */
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"
/* VWSS includes */
#include "vws_json.h"
#include "vws_ref_error.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_util.h"
#include "vwss_common.h"

#include "vwss_sp.h"
#include "vwss_sp_ref_lib.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#ifdef ENABLE_SYNC_AND_GO
#include "vwss_transcoder.h"
#endif
#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "dpa_json_util.h"
#include "dpa_json_ref_common.h"
#ifdef FEATURE_VOD_DLD_SUPPORT
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_vod_booking.h"
#endif
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
#include "vwss_sp_ref_linear_booking.h"
#endif


/* Max PPM Booking params */
#define MAX_BOOKING_PARAMS               (15)
#define MAX_CANCELLATION_PARAMS          (4)
#define MAX_BOOKING_TYPE_STR_LEN         (16)
#define MAX_REMINDER_STATE_STR_LEN       (16)
#define ADD_TRANSCODE_BOOK_PARAMS        (3)
#define MAX_TBR_FREQUENCY_TYPE_LEN       (8)

#define MANAGE_API_CANCELLATION_PARAMS_COUNT    (2)

/*! @brief  MJD corresponding to 01/JAN/1970.  */
#define SP_MJD_01JAN1970                                              (40587U)

/*! @brief  Seconds equivalent of 24 hours. */
#define SP_SECONDS_PER_DAY                                            (86400U)

#define MAX_INSTANCE_ID_LENGTH          (128)

/*! @brief  Macro to convert MJD and time to epoch time. */
#ifdef ENABLE_LP64_SUPPORT
#define SP_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + ((uintptr_t)((mjd) - SP_MJD_01JAN1970) * SP_SECONDS_PER_DAY))
#else
#define SP_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + (((mjd) - SP_MJD_01JAN1970) * SP_SECONDS_PER_DAY))
#endif


#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)
#define SECS_2MILLISECS(s)              ((s) * 1000U)

#define BITS_IN_BYTE                    (8)

typedef SYSTEM_STATUS (* vwss_request_path_parse_t)(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                       map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

typedef SYSTEM_STATUS (* vwss_multi_request_parse_t)(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_MULTI_REQUEST_PARAMS              **p_ppm_params,
                                uint32_t                       *num_requests,
                                uint32_t                       map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

typedef struct {
                PPM_API_PARAMETER              *ppm_param;
                uint32_t                       *param_count;
                ULONG                           *request_params_mask;
                uint32_t                        map_index;
                PPM_API_MULTI_REQUEST_PARAMS    *ppm_multi_req_params;
                uint32_t                       *request_count;
}REF_LIB_PPM_PARAMS_LIST;

/* Adding request params for payload parsing because intreperation of payload members may vary with query */
typedef SYSTEM_STATUS (* vwss_json_payload_parse_t)(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_params_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

typedef struct {
    char                               *path_str;               /* REF request path excluding "/pps/households/<num>/"  */
    char                               *method;                 /* HTTP request, POST/ PUT/ DELETE                      */
    PPM_API_REQUEST_OPERATION_TYPE      operation_type;         /* PPM operation type ADD / UPDATE / CANCEL             */
    SP_PPM_REF_REQUEST_TYPE             request_type;           /* Internal request type                                */
    vwss_request_path_parse_t           process_path;           /* Request param map function                           */
    vwss_multi_request_parse_t          process_multi_request;  /* Request param map function                           */
} VWSS_SP_REQUEST_PATH_MAP;

/***************Static functions*****************************/
static SYSTEM_STATUS ExecuteRequest(VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ParseCheckConflicts(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseManualRecordingInfo(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseContentInstanceId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ParseTranscodeProfile(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseBookingId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS FillTranscodeBookingParams(
                                 VWSS_SP_REQUEST_PARAMS      *request_params,
                                 REF_LIB_PPM_PARAMS_LIST        *ppm_param_list);

static SYSTEM_STATUS ParseAudioSubtitleLanguages(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ValidateBookingType(
                                SYSTEMUTIL_JSON_Item root);

static SYSTEM_STATUS ParseLanguagesCodes(SYSTEMUTIL_JSON_Item   root,
                                         char                   *key,
                                         char                   *language,
                                         uint32_t               *lang_length);
#endif

static SYSTEM_STATUS ParseKeep( VWSS_SP_REQUEST_PARAMS  *request_params,
                                SYSTEMUTIL_JSON_Item     root,
                                char                    *key,
                                REF_LIB_PPM_PARAMS_LIST *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE *booking_req_type);

static SYSTEM_STATUS ParseUpdateBookingProperties( VWSS_SP_REQUEST_PARAMS  *request_params,
                                SYSTEMUTIL_JSON_Item     root,
                                char                    *key,
                                REF_LIB_PPM_PARAMS_LIST *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE *booking_req_type);


static SYSTEM_STATUS ParseBookingType(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseTargetDevices(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

#ifdef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS ParseVODDownload(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);
#endif

static SYSTEM_STATUS ParseBookings(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseOperation(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS ParseManageBookingsType(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS StartJSONParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

SYSTEM_STATUS DestroyPPMRequestParamsEx(PPM_API_MULTI_REQUEST_PARAMS *p_ppm_params, uint32_t count);
/* @brief : Destroy PPM params */
SYSTEM_STATUS DestroyPPMRequestParams(
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                        count);

static BOOLEAN ValidateMadatoryParams(SP_PPM_REF_REQUEST_TYPE operation_type, REF_LIB_PPM_PARAMS_LIST *ppm_params_list);

static SYSTEM_STATUS IsItemAvailableInPlanner(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type);

static SYSTEM_STATUS IsItemAvailableInReminder(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type);


#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS IsItemAvailableInSignUp(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type);

static SYSTEM_STATUS ParseSeriesTranscodeDeleteOption(
                        VWSS_SP_REQUEST_PARAMS   *request_params,
                        PPM_API_CANCELLATION_TYPE *cancellation_type);

static SYSTEM_STATUS HandleSeriesTranscodeDeleteRequest(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    uint32_t map_index,
                                    PPM_API_PARAMETER *ppm_params,
                                    uint8_t *content_id,
                                    uint32_t *count);
#endif

/* @brief : Parse JSON payload, and form PPM request params */
static SYSTEM_STATUS MapREFJSONPayloadParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

/* @brief : Parse REF Management query and form PPM request params */
static SYSTEM_STATUS MapREFCancellationParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

static SYSTEM_STATUS MapREFManageBookingsParams(
                                VWSS_SP_REQUEST_PARAMS          *request_params,
                                PPM_API_MULTI_REQUEST_PARAMS    **p_ppm_params,
                                uint32_t                        *num_requests,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE         *ref_req_type);

static SYSTEM_STATUS MapREFPauseResumeParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

/* @brief : Parse REF update query and form PPM request params */
static SYSTEM_STATUS MapREFUpdateRequestParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type);

/* @brief : Get index of request in f_ref_request_path_map table */
static SYSTEM_STATUS GetRequestMapIndex(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                uint32_t                       *map_index);

/* @brief : Checks if request method is supported by ref lib module or not */
static BOOLEAN CheckMethodSupported(UBYTE * request_method);

/* @brief : Parse query params */
static SYSTEM_STATUS ParseQueryParams(
                                VWSS_SP_REQUEST_PARAMS *request_params,
                                REF_LIB_RESP_CLBK_PARAMS *clbk_params);

/* @brief : Return conflict response type */
static SYSTEM_STATUS GetConflictResponseType(
                                const uint8_t *response_type, uint16_t length,
                                SP_REF_CONFLICT_RESPONSE_TYPE *conflict_response_type);

/* @brief : Return the content identifier from PPM param */
static uint8_t *GetcontentIdentifier(uint32_t count, PPM_API_PARAMETER *p_ppm_params);

/* @brief : Return the TBR info from PPM param */
static PPM_API_TBR_INFO *GetTBRInfo(uint32_t count, PPM_API_PARAMETER *p_ppm_params);


/* @brief : Return cancellation type for PPM param */
static SYSTEM_STATUS ParseDeleteOption(
                                VWSS_SP_REQUEST_PARAMS *request_params,
                                PPM_API_CANCELLATION_TYPE *cancellation_type);

#ifndef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS GetBookingTypeAndContentInstanceID(
                                VWSS_SP_REQUEST_PARAMS *request_params,
                                SP_PPM_REF_REQUEST_TYPE *req_booking_type,
                                UBYTE *content_instance_id);

static SYSTEM_STATUS CheckAndExecutePDLRequest(
                        VWSS_SP_REQUEST_PARAMS *request_params,
                        SP_PPM_REF_REQUEST_TYPE request_type);
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS MapRequestType(SP_PPM_REF_REQUEST_TYPE ref_req_type,
                                                VWSS_SP_VOD_REQ_TYPE *vod_req_type);

static SYSTEM_STATUS IsVodRequest(SP_PPM_REF_REQUEST_TYPE req_type, VWSS_SP_REQUEST_PARAMS *request_params, uint8_t *is_pvr_format);
#endif

static SYSTEM_STATUS IsBookingTypeManual(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS IsBookingTypeVodDownload(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS ParseReminderState(VWSS_SP_REQUEST_PARAMS *request_params, uint32_t map_index);
static SYSTEM_STATUS ValidatReminderState(SYSTEMUTIL_JSON_Item root);

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD

/*below function determines if the request is to be routed to linear booking plugin
TODO: the function will be removed once all the pvr functionality is implemented for hybrid planner*/
static BOOLEAN IsRequestForHybridPlanner(SP_PPM_REF_REQUEST_TYPE  booking_req_type, VWSS_SP_REQUEST_PARAMS *request_params);
static UBYTE GetUserBookingType(VWSS_SP_REQUEST_PARAMS *request_params);
static uint32_t IsLinearEvent(VWSS_SP_REQUEST_PARAMS* request_params);

#endif

static BOOLEAN IsEventExpired(DPA_JSON_REF_PLANNER_INFO *planner_info);

typedef struct {
    char                               *key;                    /* JSON param key               */
    vwss_json_payload_parse_t           set_payload_values;     /* JSON param map function      */
} VWSS_SP_JSON_PAYLOAD_MAP;

static const VWSS_SP_JSON_PAYLOAD_MAP f_json_payload_map[] = {
    { REF_FIELD_CONTENT_INSTANCE_ID,            ParseContentInstanceId},
    { REF_FIELD_CONFLICT_DETECT_OPTION,         ParseCheckConflicts},
    { REF_FIELD_BOOKING_TYPE,                   ParseBookingType},
    { REF_FIELD_TARGETDEVICES,                  ParseTargetDevices},
#ifdef ENABLE_SYNC_AND_GO
    { REF_FIELD_TRANSCODING_INFO,               ParseTranscodeProfile}, /*Parsing of transcodeprofile string handled in this function*/
    { REF_FIELD_TRANSCODING_BOOKING_ID,         ParseBookingId}, /*Parsing of bookingId string handled in this function*/
    { REF_FIELD_AUDIO_LANGUAGES_INFO,           ParseAudioSubtitleLanguages},
    { REF_FIELD_SUBTITLE_LANGUAGES_INFO,        ParseAudioSubtitleLanguages},
#endif
    { REF_FIELD_MANUAL_RECORDING_INFO,          ParseManualRecordingInfo},
    { REF_FIELD_UPDATE_BOOKING_PROP,            ParseUpdateBookingProperties},
#ifdef FEATURE_VOD_DLD_SUPPORT
    { REF_FIELD_VOD_DOWNLOAD,                   ParseVODDownload},
#endif
    { REF_FIELD_OPERATION,                      ParseOperation},
    { REF_FIELD_BOOKINGS,                       ParseBookings}
};


static const VWSS_SP_JSON_PAYLOAD_MAP f_booking_prop_update_json_payload_map[] = {
    { REF_FIELD_KEEP,                           ParseKeep}
};

static const VWSS_SP_JSON_PAYLOAD_MAP f_manage_bookings_json_payload_map[] = {
    { REF_FIELD_BOOKING_TYPE,                   ParseManageBookingsType},
    { REF_FIELD_ID,                             ParseId},
};

/* Request path map table to map request path to a PPM opeartion and parse it's params */
/* WARNING: Below array items should be insync with REF_MAP_REQUEST_WITH_METHOD_AND_PATH_INDEX */
VWSS_SP_REQUEST_PATH_MAP f_ref_request_path_map[] = {
/*HTTP_REQ_POST - Method Type- START*/
    /* record booking */
    {ADD_BOOKING_REQUEST_PATH_STRING,
        HTTP_REQ_POST,
            PPM_API_REQUEST_OPERATION_TYPE_ADD,
                SP_PPM_REF_REQ_TYPE_BOOKING,
                    MapREFJSONPayloadParams},
    /* Transcode booking */
    {ADD_AGG_LIB_TRANSCODEBOOKINGS_REQUEST_PATH_STRING,
        HTTP_REQ_POST,
            PPM_API_REQUEST_OPERATION_TYPE_ADD,
                SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING,
                    MapREFJSONPayloadParams},
 /* reminder booking */
    {ADD_REMINDER_REQUEST_PATH_STRING,
        HTTP_REQ_POST,
            PPM_API_REQUEST_OPERATION_TYPE_ADD,
                SP_PPM_REF_REQ_TYPE_REMINDER,
                    MapREFJSONPayloadParams},
/*HTTP_REQ_POST - Method Type - END*/
/*HTTP_REQ_PUT - Method Type - START*/
    {DELETE_RECORDINGS_RETAIN_SEASON_BOOKINGS,
        HTTP_REQ_PUT,
            PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS,
                    MapREFUpdateRequestParams},
    {UPDATE_AGG_LIB_TRANSCODE_QUEUE_POS_PATH_STRING,
        HTTP_REQ_PUT,
            PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                SP_PPM_REF_REQ_TYPE_UPDATE_QUEUE_POSITION,
                    MapREFUpdateRequestParams},
    {UPDATE_AGG_LIB_REMINDER_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,
            PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER,
                    MapREFUpdateRequestParams},
/*HTTP_REQ_PUT - Method Type - END*/
/*HTTP_REQ_DELETE - Method Type - START*/
    {DELETE_AGG_LIB_STOP_RECORD_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,
            PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT,
                    MapREFCancellationParams},
    {DELETE_AGG_LIB_STOP_PDL_DOWNLOAD_INPROGRESS_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,
            PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT,
                    MapREFCancellationParams},
    {DELETE_AGG_LIB_REMINDER_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,
            PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                SP_PPM_REF_REQ_TYPE_DELETE_REMINDER,
                    MapREFCancellationParams},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    /* Make sure DELETE_AGG_LIB_SERIES_TRANSCODE_REQUEST_PATH_STRING request is
                before DELETE_AGG_LIB_INDIVIDUAL_TRANSCODE_REQUEST_PATH_STRING */
        {DELETE_AGG_LIB_SERIES_TRANSCODE_REQUEST_PATH_STRING,
            HTTP_REQ_DELETE,
                PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                    SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_DELETE,
                        MapREFCancellationParams},
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    {DELETE_AGG_LIB_INDIVIDUAL_TRANSCODE_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,
            PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                SP_PPM_REF_REQ_TYPE_DELETE_TRANSCODE_ITEM,
                    MapREFCancellationParams},

    {PAUSE_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,
            PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                SP_PPM_REF_REQ_TYPE_PAUSE,
                    MapREFPauseResumeParams},

    {RESUME_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,
            PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                SP_PPM_REF_REQ_TYPE_RESUME,
                MapREFPauseResumeParams},

/* Make sure UPDATE_AGG_LIB_BOOKINGS_PROPERTIES_REQUEST_PATH_STRING should be
   just above DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING, this is due to the
   limitation of util function VWSS_UTIL_GetTokenUsingIndicator which requires refactoring */
    {UPDATE_AGG_LIB_BOOKINGS_PROPERTIES_REQUEST_PATH_STRING,
            HTTP_REQ_PUT,
                PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                    SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES,
                        MapREFUpdateRequestParams},
/* Make sure DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING request is at the last */
    {DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,
            PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                SP_PPM_REF_REQ_TYPE_DELETE,
                    MapREFCancellationParams},
/*HTTP_REQ_DELETE - Method Type - END*/
/* Make sure POST_AGG_LIB__MANAGE_BOOKINGS_REQUEST_PATH_STRING request is at the last */
    {POST_AGG_LIB_MANAGE_BOOKINGS_REQUEST_PATH_STRING,
        HTTP_REQ_POST,
            PPM_API_REQUEST_OPERATION_TYPE_START,/*Operation is dependent on the input payload  */
                SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS,
                    NULL,
                        MapREFManageBookingsParams}
/*HTTP_REQ_POST - Method Type - END*/

};

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Booking_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {};

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("DP request_params is NULL"));
        return status;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]\n  \
                 PayloadLength[%d]Payload[%s]",
                 request_params->path_length, request_params->path,
                 request_params->payload_length, request_params->payload));

    if (!CheckMethodSupported(request_params->method))
    {
        VWSS_LOG_ERROR(("Request method is not supported"));
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ExecuteRequest(request_params)))
    {
        VWSS_LOG_FATAL(("ExecuteRequest Failed. status[%d]\n", status));
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_REF_Booking_ProcessRequest VWS_JSON_Context_Init failed"));
            VWS_JSON_SendHttpResponse(&(request_params->response_callback), request_params->user_data,
                HTTP_STATUS_CODE_500, HTTP_500_ERROR_JSON_RESP, NULL);
        }
        else
        {
            /* Initialise the response */
            json_resp.respCb   = request_params->response_callback;
            json_resp.userData = request_params->user_data;


            VWS_UTIL_FormRefErrorJson(&json_resp, status);

            if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
            {
                VWSS_LOG_ERROR(("VWSS_SP_REF_Booking_ProcessRequest.VWS_JSON_Context_Term Failed "));
                status = VWSS_API_STATUS_ERROR;
            }
        }
    }
    request_params = NULL;
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseKeep( VWSS_SP_REQUEST_PARAMS  *request_params,
                                SYSTEMUTIL_JSON_Item     root,
                                char                    *key,
                                REF_LIB_PPM_PARAMS_LIST *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    uint8_t keep_status = 0;
    uint32_t count = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == (parse_status = VWSS_UTIL_GetItemValueFromJSON(root, (const char *)key, (void *)&keep_status)))
    {
        count = *(ppm_param_list->param_count);
        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
        (ppm_param_list->ppm_param + count)->params.keep = keep_status;
        (ppm_param_list->ppm_param + count)->item_indx = 0;
        (*(ppm_param_list->param_count))++;
    }
    else
    {
        VWSS_LOG_INFO(("keep param not found !!!!!"));
    }
    return parse_status;
}


static SYSTEM_STATUS ParseUpdateBookingProperties( VWSS_SP_REQUEST_PARAMS  *request_params,
                                                   SYSTEMUTIL_JSON_Item     root,
                                                   char                    *key,
                                                   REF_LIB_PPM_PARAMS_LIST *ppm_param_list,
                                                   SP_PPM_REF_REQUEST_TYPE *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    uint32_t array_size = 0;
    uint32_t p_index = 0;
    uint32_t index = 0;

    VWSS_LOG_FN_ENTRY();

    if (SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES != *booking_req_type)
    {
        return parse_status;
    }

    if (VWSS_API_STATUS_OK != (parse_status = VWSS_UTIL_GetItemValueFromJSON(root,
                                                (const char *)key, (void *)&json_item)))
    {
        VWSS_LOG_INFO(("Booking property param not found !!!!!"));
        goto Exit;
    }

    if (!(array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item)))
    {
        VWSS_LOG_INFO(("Booking properties array size is zero !!!!!"));
        goto Exit;
    }

    for (p_index = 0; p_index < array_size; p_index++)
    {
        json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, p_index);
        if (NULL != json_array_item)
        {
            for (index = 0; index < (sizeof(f_booking_prop_update_json_payload_map)/sizeof(VWSS_SP_JSON_PAYLOAD_MAP)); index++)
            {
                if (NULL != f_booking_prop_update_json_payload_map[index].set_payload_values)
                {
                    parse_status = f_booking_prop_update_json_payload_map[index].set_payload_values(request_params,
                         json_array_item, f_booking_prop_update_json_payload_map[index].key, ppm_param_list, booking_req_type);

                    if (VWSS_API_STATUS_OK == parse_status)
                        break;
                }
            }
        }
    }

    Exit:
    return parse_status;
}



static SYSTEM_STATUS ParseBookingType(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[MAX_BOOKING_TYPE_STR_LEN] = {0};
    uint32_t count = 0 ;
    int str_operation_ret_status = EOK;
    BOOLEAN is_future_event = FALSE;

    VWSS_LOG_FN_ENTRY();
    if ((SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES == *booking_req_type) ||
            (SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS == *booking_req_type))
    {
        VWSS_LOG_INFO(("For update booking properties Booking Type is not mandatory"));
        return parse_status;
    }

    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_ADD;

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)src_str))
    {
        VWSS_LOG_ERROR(("bookingType field not passed"));
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else
    {
        *booking_req_type = f_ref_request_path_map[ppm_param_list->map_index].request_type;

        /* Identify booking strategy */
        if(ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_EVENT, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            /* Check for expired or current event reminder booking */
            if (f_ref_request_path_map[ppm_param_list->map_index].request_type == SP_PPM_REF_REQ_TYPE_REMINDER)
            {
                if (DP_API_STATUS_OK ==
                    (DPPEvent_API_IsFutureEvent((ppm_param_list->ppm_param + count)->params.content_identifier, &is_future_event)))
                {
                    if (!is_future_event)
                    {
                        VWSS_LOG_INFO(("Event start time is current or expired"));
                        parse_status = VWSS_API_STATUS_FORBIDDEN;
                    }
                }
                else
                {
                    parse_status = VWSS_API_STATUS_DP_ERROR;
                    VWSS_LOG_ERROR(("DPPEvent_API_IsFutureEvent failed!!"));
                }
            }
            if ((parse_status == VWSS_API_STATUS_OK) &&
                (f_ref_request_path_map[ppm_param_list->map_index].request_type == SP_PPM_REF_REQ_TYPE_REMINDER))
            {
                if (DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentDVRSystemMode())
                {
                    parse_status = IsItemAvailableInReminder(request_params, root, booking_req_type);
                }
                else
                {
                    parse_status = IsItemAvailableInPlanner(request_params, root, booking_req_type);
                }
            }
            else if ((parse_status == VWSS_API_STATUS_OK)
                && f_ref_request_path_map[ppm_param_list->map_index].request_type != SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
            {
                parse_status = IsItemAvailableInPlanner( request_params, root, booking_req_type);
            }

            if (parse_status == VWSS_API_STATUS_OK)
            {
                count = *(ppm_param_list->param_count);
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                if(*booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD)
                {
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_SERIES_TO_RECORD;
                    (*(ppm_param_list->param_count))++;
                }
                else if(*booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD)
                {
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD;
                    (*(ppm_param_list->param_count))++;
                }
                else if(*booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND)
                {
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND;
                    (*(ppm_param_list->param_count))++;
                }
                else if(*booking_req_type == SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB)
                {
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_RB_TO_RECORD;
                    (*(ppm_param_list->param_count))++;
                }
                else
                {
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;

                    if (f_ref_request_path_map[ppm_param_list->map_index].request_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING )
                    {
                        (ppm_param_list->ppm_param + count)->params.booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
                    }
                    else
                    {
                        (ppm_param_list->ppm_param + count)->params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
                    }
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN,
            (const char *)REF_FIELD_BOOKING_TYPE_SEASON, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            if(f_ref_request_path_map[ppm_param_list->map_index].request_type
                == SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
            {
                *booking_req_type = SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING;
                parse_status = IsItemAvailableInSignUp(request_params, root, booking_req_type);
            }
            else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            {
                *booking_req_type = SP_PPM_REF_REQ_TYPE_POST_RECURRENCE;
                parse_status = IsItemAvailableInPlanner(request_params, root, booking_req_type);
            }

            if (parse_status == VWSS_API_STATUS_OK)
            {
                if ((*booking_req_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE)
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                    || (*booking_req_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
                    )
                {
                    /* Fill the recurrence PPM parameter for the season booking */
                    count = *(ppm_param_list->param_count);
                    (ppm_param_list->ppm_param + count)->item_indx = 0;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                    (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
                    (*(ppm_param_list->param_count))++;

                    count = *(ppm_param_list->param_count);
                    (ppm_param_list->ppm_param + count)->item_indx = 0;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
                    (ppm_param_list->ppm_param + count)->params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
                }
                else if(*booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES)
                {
                    count = *(ppm_param_list->param_count);
                    (ppm_param_list->ppm_param + count)->item_indx = 0;
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES;
                    (*(ppm_param_list->param_count))++;
                }
                else /* Merge episode to series */
                {
                    f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
                    count = *(ppm_param_list->param_count);
                    (ppm_param_list->ppm_param + count)->item_indx = 0;
                    (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                    (ppm_param_list->ppm_param + count)->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES;
                    (*(ppm_param_list->param_count))++;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_VOD, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            count = *(ppm_param_list->param_count);
            (ppm_param_list->ppm_param + count)->item_indx = 0;
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
            (ppm_param_list->ppm_param + count)->params.booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
        }
        else if(ERR_IS_OK(strcmp_s((char *)src_str,(rsize_t) MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_MANUAL, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            *booking_req_type=SP_PPM_REF_REQ_TYPE_TBR_BOOKING;
            count = *(ppm_param_list->param_count);
            (ppm_param_list->ppm_param + count)->item_indx = 0;
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
            (ppm_param_list->ppm_param + count)->params.booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;
        }
        else
        {
            VWSS_LOG_ERROR(("bookingType field not supported"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        if( parse_status == VWSS_API_STATUS_OK &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND &&
            *booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES)
        {
            *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_BOOKING_TYPE_MASK;
            (*(ppm_param_list->param_count))++;
        }
      /* New ccondition is added for the save from RB to acheive chop and save during RB playback.*/
        else if( parse_status == VWSS_API_STATUS_OK &&
            *booking_req_type == SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB)
        {
            *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_BOOKING_UPDATE_TYPE_MASK;
            VWSS_LOG_INFO(("REF_LIB_REQ_SAVE_FROM_RB_OPTION_MASK "));
        }
        else if(parse_status == VWSS_API_STATUS_OK)
        {
            *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_BOOKING_UPDATE_TYPE_MASK;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseContentInstanceId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    UBYTE src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint8_t *content_identifier = NULL;
    uint32_t count = 0;

    VWSS_LOG_FN_ENTRY();

    if ((SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES == *booking_req_type) ||
            (SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS == *booking_req_type))
    {
        VWSS_LOG_INFO(("For update booking properties Content Instance id is not mandatory"));
        return parse_status;
    }

    /*For TBR content instance id is not mandatory , so check if bookingtype is manual and skip */
    if(SYSTEM_STATUS_IS_OK(IsBookingTypeManual(request_params)))
    {
        VWSS_LOG_INFO(("For manual booking (TBR) content instance id is not mandatory"));
        return parse_status;
    }

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)src_str))
    {
        VWSS_LOG_ERROR(("contentInstanceId value not passed"));
        /* For transcode booking, contentInstanceId is not mandatory */
        if (f_ref_request_path_map[ppm_param_list->map_index].request_type != SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
        {
            parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        }
    }
    else
    {
        content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (content_identifier == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
            return VWSS_API_STATUS_MEM_ALLOC_FAILED;
        }

        if(SYSTEM_STATUS_IS_OK(IsBookingTypeVodDownload(request_params)))
        {
            strncpy((char*)content_identifier, (const char*)src_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
        else
        {
            if (VWSS_API_STATUS_OK != VWSS_UTIL_GetEventContentIdentifer((const uint8_t *)src_str, content_identifier))
            {
                VWSS_LOG_ERROR(("Failed to GetEventContentIdentifer"));
                parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }

         if(parse_status == VWSS_API_STATUS_OK)
         {
            count = *(ppm_param_list->param_count);
            VWSS_LOG_INFO(("ContentIdentifer [%s][%d]", content_identifier,count));
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            (ppm_param_list->ppm_param + count)->params.content_identifier = content_identifier;
            *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_CONTENT_IDENTIFIER_MASK;
            (*(ppm_param_list->param_count))++;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseCheckConflicts(
                                    VWSS_SP_REQUEST_PARAMS         *request_params,
                                    SYSTEMUTIL_JSON_Item            root,
                                    char                           *key,
                                    REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                    SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char conflict[MAX_STRING_LENG] = {0};
    uint32_t count = 0;
    int str_operation_ret_status = EOK;
    VWSS_LOG_FN_ENTRY();


    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)conflict))
    {
        VWSS_LOG_INFO(("conflict = [%s]", conflict));
        count = *(ppm_param_list->param_count);
        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;

        if ((ERR_IS_OK(strcmp_s(CONFLICT_DETECT_OPTION_MANUAL, VWS_TEMP_STRING_LENGTH_32B,
               (char *)conflict, &str_operation_ret_status)) && (!str_operation_ret_status))
            || (ERR_IS_OK(strcmp_s(CONFLICT_DETECT_OPTION_AUTOMATIC, VWS_TEMP_STRING_LENGTH_32B,
               (char *)conflict, &str_operation_ret_status)) && (!str_operation_ret_status))
            || (ERR_IS_OK(strcmp_s(CONFLICT_DETECT_OPTION_GUARANTEED, VWS_TEMP_STRING_LENGTH_32B,
               (char *)conflict, &str_operation_ret_status)) && (!str_operation_ret_status))
            || (ERR_IS_OK(strcmp_s(CONFLICT_DETECT_OPTION_REBOOK, VWS_TEMP_STRING_LENGTH_32B,
               (char *)conflict, &str_operation_ret_status)) && (!str_operation_ret_status)))
        {
            (ppm_param_list->ppm_param + count)->params.ignore_conflict = false;
            (*(ppm_param_list->param_count))++;
        }
        else
        {
            (ppm_param_list->ppm_param + count)->params.ignore_conflict = true;
            (*(ppm_param_list->param_count))++;
        }
    }
    else
    {
        VWSS_LOG_INFO(("checkConflict param not found !!!!!"));
    }
    return parse_status;
}

static SYSTEM_STATUS FillDefaultPDLBookingParams(REF_LIB_PPM_PARAMS_LIST *ppm_param_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PPM_API_SESSION_CONFIG *session_config = NULL;
    uint32_t count = 0U;

    VWSS_LOG_FN_ENTRY();

    do
    {
        count = *(ppm_param_list->param_count);
        if (count >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        (ppm_param_list->ppm_param+count)->item_indx = 0;
        (ppm_param_list->ppm_param+count)->parameter_type = PPM_API_PARAMETER_TYPE_COPY_FLAG;
        (ppm_param_list->ppm_param+count)->params.copy_flag = FALSE;
        (*(ppm_param_list->param_count))++;

        count = *(ppm_param_list->param_count);
        if (count >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }
        (ppm_param_list->ppm_param+count)->item_indx = 0;
        (ppm_param_list->ppm_param+count)->parameter_type = PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION;
        (ppm_param_list->ppm_param+count)->params.progressive_playback_option = FALSE;
        (*(ppm_param_list->param_count))++;

        count = *(ppm_param_list->param_count);
        if (count >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        /* Note: If this function can fail after allocating memory, handle freeing the memory */
        if (NULL == (session_config = VWS_calloc(1, sizeof(PPM_API_SESSION_CONFIG))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed in allocating memory for session_config"));
            break;
        }

        session_config->session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
        session_config->cfg.download.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;
        session_config->cfg.download.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM;
        session_config->cfg.download.start_type = PPM_API_SESSION_START_TYPE_IMMEDIATE;

        (ppm_param_list->ppm_param+count)->item_indx = 0;
        (ppm_param_list->ppm_param+count)->parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION;
        (ppm_param_list->ppm_param+count)->params.session_config = session_config;
        (*(ppm_param_list->param_count))++;

        status = VWSS_API_STATUS_OK;

    }while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* This function copies normal input string to PPM API string format*/
static SYSTEM_STATUS FormPPMApiString(PPM_API_STRING **ppm_string, UBYTE *input_string, uint32_t max_str_len)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    size_t size = strnlen_s((const char *)input_string, max_str_len);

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
        else
        {
            VWSS_SAFE_FREE(*ppm_string);
            *ppm_string = NULL;
            VWSS_LOG_ERROR(("VWS_calloc failed for pString"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for output_string"));
        status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS ParseMedia(SYSTEMUTIL_JSON_Item media_obj, UBYTE *media_uri)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    uint32_t arr_size = 0;
    uint16_t idx = 0;

    VWSS_LOG_FN_ENTRY();

    arr_size = SYSTEMUTIL_JSON_Array_GetSize(media_obj);

    for (; idx < arr_size; idx++)
    {
        if (!(json_item = SYSTEMUTIL_JSON_Array_GetItem( media_obj, idx)))
        {
            VWSS_LOG_ERROR(("JSON ITEM INDEX[%hu] NOT FOUND.. ", idx));
        }
        else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_item,
                                (const char *)REF_FIELD_URI, (void *)media_uri))
        {
            VWSS_LOG_ERROR(("PARAM \"uri\" is not passed"));
        }
        else
        {
            VWSS_LOG_INFO((" Media URI [%s]", media_uri));
            status = VWSS_API_STATUS_OK;
            /* PPM is supporting only 1 media now, so breaking loop after appending 1st element*/
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS ParseVODDownload(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint32_t count = *(ppm_param_list->param_count);
    ULONG event_rating = 0U;
    ULONG event_duration = 0U;
    UBYTE synopsis[VWS_TEMP_STRING_LENGTH_256B] = {0U};
    UBYTE title[VWS_TEMP_STRING_LENGTH_256B] = {0U};
    UBYTE media[VWS_TEMP_STRING_LENGTH_2048B] = {0U};
    PPM_API_IP_EVENT_INFO *ip_event_info = NULL;
    SYSTEMUTIL_JSON_Item vod_item = NULL;
    SYSTEMUTIL_JSON_Item parental_rating_obj = NULL;
    SYSTEMUTIL_JSON_Item synopsis_obj = NULL;
    SYSTEMUTIL_JSON_Item media_obj = NULL;

    VWSS_LOG_FN_ENTRY();


    do {

        if (count >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(IsBookingTypeVodDownload(request_params)))
        {
            VWSS_LOG_INFO(("VOD properties are mandatory for VOD booking only "));
            break;
        }
        else if (!(vod_item = SYSTEMUTIL_JSON_Object_GetItem(root, (const char*) key)))
        {
            VWSS_LOG_ERROR(("couldn't find \"%s\"", key));
            break;
        }
        else if (NULL == (ip_event_info = VWS_calloc(1, sizeof(PPM_API_IP_EVENT_INFO))))
        {
            /* Memory allocation failed */
            VWSS_LOG_ERROR(("Memory alloaction failed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else
        {
            VWSS_LOG_INFO(("Memory allocated for ip_event_info "));
        }

        /* 01. Read parentalRating */
        if (!(parental_rating_obj = SYSTEMUTIL_JSON_Object_GetItem(vod_item, REF_FIELD_PARENTAL_RATING)))
        {
            VWSS_LOG_ERROR(("couldn't find \" %s\" objeact", REF_FIELD_PARENTAL_RATING));
        }
        else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(parental_rating_obj,
                                                     "value",
                                                     &event_rating))
        {
            VWSS_LOG_INFO((" \"parentalRating\" is not passed!"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else
        {
            VWSS_LOG_INFO((" parentalRating [%d]", event_rating));
        }

        /* 02. Read duration */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(vod_item,
                                                     REF_FIELD_DURATION,
                                                     &event_duration))
        {
            VWSS_LOG_INFO((" \"duration\" is not passed!"));
        }
        else
        {
            VWSS_LOG_INFO((" Duration [%d]", event_duration));
        }

        /* 03. Read synopsis */
        if (!(synopsis_obj = SYSTEMUTIL_JSON_Object_GetItem(vod_item, REF_FIELD_SYNOPSIS)))
        {
            VWSS_LOG_ERROR(("couldn't find \"%s\" object", REF_FIELD_SYNOPSIS));
        }
        else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(synopsis_obj,
                                                     "short",
                                                     (char *)synopsis,
                                                     VWS_TEMP_STRING_LENGTH_256B))
        {
            VWSS_LOG_INFO(("\"synopsis\" is not passed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else
        {
            VWSS_LOG_INFO((" Synopsis [%s]", synopsis));
        }

        /* 04. Read title */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(vod_item,
                                                     REF_FIELD_TITLE,
                                                     (char *)title,
                                                     VWS_TEMP_STRING_LENGTH_256B))
        {
            VWSS_LOG_INFO(("\"title\" is not passed"));
        }
        else
        {
            VWSS_LOG_INFO((" title [%s]", title));
        }

        if (VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->event_name, title, VWS_TEMP_STRING_LENGTH_256B))
        {
            VWSS_LOG_ERROR(("FormPPMApiString() failed for title string[%s] ", title));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else if (VWSS_API_STATUS_OK != FormPPMApiString(&ip_event_info->event_synopsis, synopsis, VWS_TEMP_STRING_LENGTH_256B))
        {
            VWSS_LOG_ERROR(("FormPPMApiString() failed for synopsis string[%s]", synopsis));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else
        {
            ip_event_info->event_rating = event_rating;
            ip_event_info->event_duration = event_duration;

#ifdef FEATURE_VOD_DOWNLOAD_USING_CMDC
            ip_event_info->ip_event_type = PPM_API_IP_EVENT_TYPE_CA_PDL;
#else
            ip_event_info->ip_event_type = PPM_API_IP_EVENT_TYPE_ABR_VOD;
#endif

            (ppm_param_list->ppm_param + count)->params.ip_event_info = ip_event_info;
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION;
            (ppm_param_list->ppm_param + count)->item_indx = 0;
            (*(ppm_param_list->param_count))++;
        }

        /* 05. Read media details - Not mandatory parameter */
        if ((count = *(ppm_param_list->param_count)) >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else if  ((media_obj = SYSTEMUTIL_JSON_Object_GetItem(vod_item, REF_FIELD_MEDIA)) == NULL)
        {
            VWSS_LOG_ERROR(("\"media\" is not passed"));
        }
        else if (VWSS_API_STATUS_OK != ParseMedia(media_obj, &media[0]))
        {
            VWSS_LOG_ERROR(("\"media parsing \" failed"));
        }
        else if ((ppm_param_list->ppm_param[count].params.media_info = (VWS_calloc(1, sizeof(PPM_API_MEDIA_INFO)))) == NULL)
        {
            VWSS_LOG_ERROR(("Memory allocation for  media_info failed..!!"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else if (VWSS_API_STATUS_OK != FormPPMApiString(&ppm_param_list->ppm_param[count].params.media_info->media_data[0].media_uri,
                          &media[0], VWS_TEMP_STRING_LENGTH_2048B))
        {
            VWSS_LOG_ERROR(("PPM string creation for media_uril failed...!! "));
            VWS_free(ppm_param_list->ppm_param[count].params.media_info);
            ppm_param_list->ppm_param[count].params.media_info = NULL;
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else
        {
            /* Add media URI to PPM param list */
            ppm_param_list->ppm_param[count].parameter_type = PPM_API_PARAMETER_TYPE_MEDIA_INFO;
            ppm_param_list->ppm_param[count].params.media_info->num_of_media_objects = 1; /* PPM only supports one media URI */
            (*(ppm_param_list->param_count))++;
        }

        if ((count = *(ppm_param_list->param_count)) >= MAX_BOOKING_PARAMS)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        (ppm_param_list->ppm_param + count)->params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_TARGET_TYPE_MASK;
        (*(ppm_param_list->param_count))++;


        parse_status = FillDefaultPDLBookingParams(ppm_param_list);

    }while (false);

    VWSS_LOG_INFO(("parse status = [%d]", parse_status));

    return parse_status;
}
#endif /* FEATURE_VOD_DLD_SUPPORT end*/
static SYSTEM_STATUS ParseBookings(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    PPM_API_MULTI_REQUEST_PARAMS    *ppm_multi_req_params = NULL;
    PPM_API_PARAMETER *ppm_params = NULL;
    REF_LIB_PPM_PARAMS_LIST *ref_params_list = NULL;
    uint32_t array_size = 0;
    uint32_t bookings_index = 0;
    uint32_t key_index = 0;
    uint32_t params_count = 0;
    uint32_t request_count = 0;

    if (SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS != *booking_req_type)
    {
        VWSS_LOG_INFO(("Parse bookings not rquired for other than Manage bookings request !"));
        parse_status = VWSS_API_STATUS_OK;
    }
    else if (VWSS_API_STATUS_OK != (parse_status = VWSS_UTIL_GetItemValueFromJSON(root,
                                                (const char *)key, (void *)&json_item)))
    {
        VWSS_LOG_INFO(("Mandatory PARAM \"bookings\" is missing!"));
        parse_status=VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else    if (!(array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item)))
    {
        VWSS_LOG_INFO(("booking ids array size is zero !!!!!"));
        parse_status=VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (NULL == (ppm_multi_req_params =
            VWS_calloc (sizeof(PPM_API_MULTI_REQUEST_PARAMS), array_size)))
    {
        VWSS_LOG_ERROR(("Memory allocation failed for parsing Manage bookings request"));
    }
    else if (NULL == (ref_params_list = (REF_LIB_PPM_PARAMS_LIST*)
            VWS_calloc ((size_t)1u, sizeof(REF_LIB_PPM_PARAMS_LIST))))
    {
        VWSS_LOG_ERROR(("Memory allocation failed for ref param list"));
    }
    else
    {
        VWSS_LOG_INFO(("booking ids array size [%d] ==",array_size));
        for (bookings_index = 0; bookings_index < array_size; bookings_index++)
        {
            json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, bookings_index);
            if (NULL != json_array_item)
            {
                params_count = 0;
                if (NULL == (ppm_params = VWS_calloc(MANAGE_API_CANCELLATION_PARAMS_COUNT,sizeof(PPM_API_PARAMETER))))
                {
                    VWSS_LOG_ERROR(("Memory allocation failed while parsing booking ids"));
                    parse_status = VWSS_API_STATUS_ERROR;
                    break;
                }

                ref_params_list->ppm_param = ppm_params;
                ref_params_list->param_count = &params_count;
                ref_params_list->map_index = ppm_param_list->map_index;
                VWSS_LOG_INFO(("===request_count=====[%d]\n",*(ppm_param_list->request_count)));
                ref_params_list->request_count = &request_count;
                for (key_index = 0; key_index < (sizeof(f_manage_bookings_json_payload_map)/sizeof(VWSS_SP_JSON_PAYLOAD_MAP)); key_index++)
                {
                    if (NULL != f_manage_bookings_json_payload_map[key_index].set_payload_values)
                    {
                        parse_status = f_manage_bookings_json_payload_map[key_index].set_payload_values(request_params,
                             json_array_item, f_manage_bookings_json_payload_map[key_index].key, ref_params_list, booking_req_type);

                        if (VWSS_API_STATUS_OK != parse_status)
                        {
                            VWSS_LOG_ERROR(("Parsing items failed for manage bookings request key:[%s]",
                                                            f_manage_bookings_json_payload_map[key_index].key));
                            break;
                        }
                    }
                }
                VWSS_LOG_INFO(("===params_count=====[%d]\n",params_count));
                ppm_multi_req_params[bookings_index].ppm_params = ppm_params;
                ppm_multi_req_params[bookings_index].count = params_count;
                request_count++;
                VWSS_LOG_INFO(("===request_count after increment=====[%d]\n",request_count));
            }
            else
            {
                VWSS_LOG_ERROR(("Getting json item failed"));
                parse_status = VWSS_API_STATUS_ERROR;
                break;
            }
        }

        *(ppm_param_list->request_count) = request_count;
        VWSS_LOG_INFO(("In parse bookings Parsed items count [%d]\n", *(ppm_param_list->request_count)));
        ppm_param_list->ppm_multi_req_params = ppm_multi_req_params;
    }

    if (VWSS_API_STATUS_OK != parse_status)
    {
        if(NULL != ppm_param_list->ppm_multi_req_params )
        {
            DestroyPPMRequestParamsEx(ppm_param_list->ppm_multi_req_params, request_count);
        }
    }

    VWSS_SAFE_FREE(ref_params_list);

    return parse_status;
}

static SYSTEM_STATUS ParseOperation(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;
    char operation[MAX_STRING_LENG] = {0};

    if (SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS != *booking_req_type)
    {
        VWSS_LOG_INFO(("Parse OPERATION not rquired for other than Manage bookings request !"));
        return VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != (parse_status = VWSS_UTIL_GetItemValueFromJSON(root,
                                                 (const char *)key,
                                                 (void *)operation)))
    {
        VWSS_LOG_INFO(("Mandatory PARAM \"operation\" is missing!"));
        parse_status=VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (ERR_IS_OK(strcmp_s((char *)operation,(rsize_t) MAX_STRING_LENG,
                        (const char *)REF_MANAGE_BOOKINGS_OP_DELETE, &str_operation_ret_status))
                        && (!str_operation_ret_status))
    {
        f_ref_request_path_map[ppm_param_list->map_index].operation_type = PPM_API_REQUEST_OPERATION_TYPE_CANCEL;
        VWSS_LOG_INFO(("Got operation type DELETE for manag bookings!"));
    }
    else
    {
        parse_status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    }

    return parse_status;
}

static SYSTEM_STATUS ParseId(   VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    PPM_API_PARAMETER *ppm_params = ppm_param_list->ppm_param;
    uint8_t instance_id[MAX_INSTANCE_ID_LENGTH] = {0};
    uint8_t *content_id = NULL;
    uint32_t count = 0;
    CU_GROUP_CONTENT_REF content_ref = {0};
    unsigned long series_id = 0;
    CU_CONTENT_SOURCE origin_type = CU_CONTENT_SOURCE_INVALID;
    STATUS status = ERROR;

    VWSS_LOG_FN_ENTRY();


    if ((VWSS_API_STATUS_OK != (parse_status = VWSS_UTIL_GetStringValueFromJSON(root, (const char *)key,
                                (char *)instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)) &&
                            (NULL != content_id)))
    {
        VWSS_LOG_ERROR(("Could n't get booking id from JSON "));
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (NULL == (content_id = VWS_calloc ((rsize_t)1,(rsize_t) MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        VWSS_LOG_ERROR(("Memory allocation Failed "));
    }
    else
    {

        memset_s(content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        /* Bulk deletion is based on program_id now. Tried with dvb event ref where we found duplicate event ref
         * which can happen on circular event_id generation.Keeping the dvb event ref as id for other than
         * the delete operation which can be further used for bulk booking */
        if(f_ref_request_path_map[ppm_param_list->map_index].operation_type != PPM_API_REQUEST_OPERATION_TYPE_CANCEL)
        {
            VWSS_UTIL_GetEventContentIdentifer((const uint8_t *)instance_id, (uint8_t *)content_id);
        }
        else
        {
            strncpy((char*)content_id, (const char*)instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
        count = *(ppm_param_list->param_count);
        VWSS_LOG_INFO(("parsed instance id ====[%s] idx[%d] and content_id[%s] count:%u \n",
            instance_id, count, content_id, count));

        status = CU_GetContentSource(content_id, &origin_type);

        VWSS_LOG_INFO(("parseId CU_GetContentSource count:%u status:%u\n", count, status));

        if( (count < MANAGE_API_CANCELLATION_PARAMS_COUNT) && (count > 0) && (status!= OK))
        {
#ifdef ALIGN_WITH_OVP
            /* for IVP projects series deletion should delete explicit episodes also */
            if(ppm_params[count - 1].params.cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES)
#else
            if(ppm_params[count - 1].params.cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE)
#endif
            {
                series_id = atoi(content_id);

                VWSS_LOG_INFO(("parsed int series id series_id:%u \n", series_id));

                /* This is the handling for bulk delete series feature. in IVP, during bulk delete series deletion,
                 * dCTAP gives list of series id not in terms of content identifier format(GCL). Whereas, PPM require
                 * content identifier format which should be having (GCL:seriesid://57805~~~).
                 * So, for bulk delete series feature, Middleware is forming content identifier with series id only when
                 * failed to get content source and then informing PPM to delete series
                 */
                content_ref.series_id = &series_id;
                CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                            CU_CONTENT_TYPE_GROUP, &content_ref,
                                            content_id,
                                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                VWSS_LOG_INFO(("series_id:%u content_id:%s \n", series_id, content_id));
            }
        }

        ppm_params[count].item_indx = *(ppm_param_list->request_count);
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[count].params.content_identifier = content_id;
        (*ppm_param_list->param_count)++;
    }

    return parse_status;
}

static SYSTEM_STATUS ParseManageBookingsType(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    PPM_API_PARAMETER *ppm_params = ppm_param_list->ppm_param;
    char booking_type[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;

    if (VWSS_API_STATUS_OK != (parse_status = VWSS_UTIL_GetItemValueFromJSON(root,
                                                 (const char *)key,
                                                 (void *)booking_type)))
    {
        VWSS_LOG_ERROR(("Could n't get booking type from JSON "));
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (ERR_IS_OK(strcmp_s((char *)booking_type,
        (rsize_t) MAX_STRING_LENG, (const char *)REF_FIELD_BOOKING_TYPE_EVENT,
        &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        ppm_params[*(ppm_param_list->param_count)].item_indx = *(ppm_param_list->request_count);
        ppm_params[*(ppm_param_list->param_count)].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
        ppm_params[*(ppm_param_list->param_count)].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;
        (*ppm_param_list->param_count)++;

        VWSS_LOG_INFO(("Request to delete Single Item [%d]\n", ppm_param_list->param_count));
    }
    else if (ERR_IS_OK(strcmp_s((char *)booking_type,
        (rsize_t) MAX_STRING_LENG, (const char *)REF_FIELD_BOOKING_TYPE_SHOW,
        &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        ppm_params[*(ppm_param_list->param_count)].item_indx = *(ppm_param_list->request_count);
        ppm_params[*(ppm_param_list->param_count)].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
#ifdef ALIGN_WITH_OVP
        /* for IVP projects series deletion should delete explicit episodes also */
        ppm_params[*(ppm_param_list->param_count)].params.cancellation_type
            = PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES;
#else
        ppm_params[*(ppm_param_list->param_count)].params.cancellation_type
            = PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE;
#endif
        (*ppm_param_list->param_count)++;
        VWSS_LOG_INFO(("Request to delete Series "));
    }
    else
    {
        VWSS_LOG_ERROR(("Could n't get booking type from JSON "));
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    return parse_status;
}

static SYSTEM_STATUS ParseManualRecordingInfo(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    PPM_API_TBR_INFO *tbr_info = NULL;
    char recurrence[MAX_STRING_LENG] = {0};
    char start_time_str[MAX_STRING_LENG] = {0};
    char end_time_str[MAX_STRING_LENG] = {0};
    uint32_t end_time_utc = 0;
    uint32_t max_recorded_events = 0;
    PPM_API_TBR_FREQUENCY_TYPE tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;
    uint32_t count = 0;
    int str_operation_ret_status = EOK;
    char channel_id[MAX_STRING_LENG] = {0};
    uint8_t *content_id = NULL;
    VWSS_LOG_FN_ENTRY();

    do {
        /* proceed parsing manual booking payload if request type is for TBR booking only */
        if (SP_PPM_REF_REQ_TYPE_TBR_BOOKING != *booking_req_type )
        {
            VWSS_LOG_INFO(("Request type is not TBR booking so not parsing manual recording (TBR) payload"));
            break;
        }

        /* 01. Read startTime */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                     REF_FIELD_STARTDATETIME,
                                                     (void *)start_time_str))
        {
            VWSS_LOG_INFO(("Mandatory PARAM \"startTime\" is not passed!"));
            parse_status=VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        count = *(ppm_param_list->param_count);

        /* 02. Read endTime */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                     REF_FIELD_ENDDATETIME,
                                                     (void *)end_time_str))
        {
            VWSS_LOG_ERROR(("Mandatory PARAM \"endTime\" is not passed"));
            parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }


        /* 03. Read recurrence */
        if (VWSS_API_STATUS_OK !=
            VWSS_UTIL_GetItemValueFromJSON(root, REF_FIELD_RECURRANCE, (void *)recurrence))
        {
            VWSS_LOG_WARN(("Optional PARAM \"recurrence\" is not passed, considering single"));
            tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;
            (ppm_param_list->ppm_param + count)->item_indx = 0;
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
            (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            (*(ppm_param_list->param_count))++;
        }
        else
        {
            count = *(ppm_param_list->param_count);
            /* recurrence once */
            if(ERR_IS_OK(strcmp_s((char *)recurrence,(rsize_t) MAX_TBR_FREQUENCY_TYPE_LEN, (const char *)TBR_FREQUENCY_TYPE_SINGLE, &str_operation_ret_status))  && (!str_operation_ret_status))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
                (*(ppm_param_list->param_count))++;
            }
            /* recurrence daily */
            else if(ERR_IS_OK(strcmp_s((char *)recurrence,(rsize_t) MAX_TBR_FREQUENCY_TYPE_LEN, (const char *)TBR_FREQUENCY_TYPE_DAILY, &str_operation_ret_status))  && (!str_operation_ret_status))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
                *booking_req_type = SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE;
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
                (*(ppm_param_list->param_count))++;
            }
            /* recurrence weekly */
            else if (ERR_IS_OK(strcmp_s((char *)recurrence,(rsize_t) MAX_TBR_FREQUENCY_TYPE_LEN,(const char *)TBR_FREQUENCY_TYPE_WEEKLY, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKLY;
                *booking_req_type = SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE;
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
                (*(ppm_param_list->param_count))++;
            }
            /* recurrence weekdays->mon to fri */
            else if (ERR_IS_OK(strcmp_s(recurrence,(rsize_t) MAX_TBR_FREQUENCY_TYPE_LEN,(const char *)TBR_FREQUENCY_TYPE_WEEKDAY, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY;
                *booking_req_type = SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE;
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
                (*(ppm_param_list->param_count))++;
            }
            /* recurrence weekend */
            else if (ERR_IS_OK(strcmp_s(recurrence,(rsize_t) MAX_TBR_FREQUENCY_TYPE_LEN,(const char *)TBR_FREQUENCY_TYPE_WEEKEND, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKEND;
                *booking_req_type = SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE;
                (ppm_param_list->ppm_param + count)->item_indx = 0;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                (ppm_param_list->ppm_param + count)->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
                (*(ppm_param_list->param_count))++;
            }
            else
            {
                VWSS_LOG_WARN(("Optional PARAM \"recurrence\" is not valid"));
                parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }

        /* 04. Read recordingsToKeep */
        if (VWSS_API_STATUS_OK !=
            VWSS_UTIL_GetItemValueFromJSON(root, "recordingsToKeep",
                                             (void *)&max_recorded_events))
        {
            VWSS_LOG_WARN(("Optional PARAM \"recordingsToKeep\" is not passed"));
        }
        else
        {
            VWSS_LOG_INFO(("max_recorded_events = [%d]", max_recorded_events));
        }

        /*05. Read Channel Id*/
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                            REF_FIELD_CHANNEL_ID, (void *)channel_id))
        {
            VWSS_LOG_ERROR(("Mandatory PARAM \"channelId\" is not passed"));
            parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else
        {
            /*Get the content id from the locator..Needed to avoid PPM parameter mandatory check failure .*/
            content_id = VWS_calloc ((rsize_t)1,(rsize_t) MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (content_id == NULL)
            {
                VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
                return VWSS_API_STATUS_MEM_ALLOC_FAILED;
            }
            if (VWSS_API_STATUS_OK != VWSS_UTIL_GetServiceContentIdentifer((const uint8_t *)channel_id, content_id))
            {
                VWSS_LOG_ERROR(("Failed to GetServiceContentIdentifer"));
                parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_SAFE_FREE(content_id);
                break;
            }
            else
            {
                count = *(ppm_param_list->param_count);
                (ppm_param_list->ppm_param + count)->params.content_identifier = content_id;
                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
                *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_CONTENT_IDENTIFIER_MASK;
                (*(ppm_param_list->param_count))++;
            }
        }

        /* 06. Form TBR param */
        if (NULL == (tbr_info = VWS_calloc(1, sizeof(PPM_API_TBR_INFO))))
        {
            /* Memory allocation failed */
            VWSS_LOG_ERROR(("Memory alloaction failed"));
            parse_status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        /* get start date time in Epoch */
        tbr_info->start_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)start_time_str);
        end_time_utc = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)end_time_str);
        VWSS_LOG_INFO(("end_time_utc= %lu ",end_time_utc));

        /* Check if end date time is less than start Date Time */
        if (end_time_utc < tbr_info->start_date_time )
        {
            VWSS_LOG_ERROR(("Invalid endDatetime  passed"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_SAFE_FREE(tbr_info);
            break;
        }
        /* Check if start_date_time and end_date_time are equal */
        tbr_info->duration = SECS_2MILLISECS(end_time_utc - tbr_info->start_date_time);
        if(tbr_info->duration == 0)
        {
            VWSS_LOG_ERROR(("Same startDatetime and endDatetime  passed"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_SAFE_FREE(tbr_info);
            break;
        }
        tbr_info->max_recorded_events = max_recorded_events;
        tbr_info->time_freq_info.time_frequency_type = tbr_frequency_type;
        count = *(ppm_param_list->param_count);
        (ppm_param_list->ppm_param + count)->params.tbr_info = tbr_info;
        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
        *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_TBR_INFO_MASK;
        (*(ppm_param_list->param_count))++;

    } while (false);

    VWSS_LOG_INFO(("parse status = [%d]", parse_status));

    return parse_status;
}

static SYSTEM_STATUS ParseTargetDevices(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    uint32_t arr_size = 0;
    uint16_t idx = 0;
    SYSTEMUTIL_JSON_Item target_devices_node = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    const char *str=NULL;
    uint32_t count = 0;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH]={0};
    SYSTEM_STATUS device_status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;
    VWSS_LOG_FN_ENTRY();

    if(ppm_param_list != NULL)
    {

        if (!(target_devices_node = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
        {
            /* Not mandatory param from spec. So by default PPM will set target type to LOCAL PVR */
            VWSS_LOG_ERROR(("VWS_calloc failed for target_devices_node Item"));
        }
        else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                            (const char *)key,
                                            (void *)target_devices_node))
        {
           /* Not mandatory param from spec. So by default PPM will set target type to LOCAL PVR */
           VWSS_LOG_ERROR(("PARAM \"target_devices\" is not passed"));
        }
        else if(0 == (arr_size = SYSTEMUTIL_JSON_Array_GetSize(*(SYSTEMUTIL_JSON_Item *)target_devices_node)))
        {
            /* Not mandatory param from spec. So by default PPM will set target type to LOCAL PVR */
            VWSS_LOG_ERROR(("Array is Empty"));
        }
        else
        {
            count = *(ppm_param_list->param_count);
            for(idx = 0; idx < arr_size; idx++)
            {
                if (!(json_item = SYSTEMUTIL_JSON_Array_GetItem( *(SYSTEMUTIL_JSON_Item *)target_devices_node, idx)))
                {
                    VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem() FAILED!!!!!!!!!!!"));
                }
                else if((get_type = SYSTEMUTIL_JSON_Item_GetType(json_item)) == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
                {
                    str = SYSTEMUTIL_JSON_Item_GetString(json_item);
                    if(NULL != str)
                    {
                        device_status = VWSS_UTIL_GetDeviceId((UBYTE *)(device_id));

                        if(VWSS_API_STATUS_OK == device_status)
                        {
                            if(ERR_IS_OK(strcmp_s((char *)str, CA_STB_MAX_DATA_LENGTH, (char *)device_id, &str_operation_ret_status)) && (str_operation_ret_status == 0))
                            {
                                (ppm_param_list->ppm_param + count)->params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
                                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
                                *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_TARGET_TYPE_MASK;
                                (*(ppm_param_list->param_count))++;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    VWSS_SAFE_FREE(target_devices_node);
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ParseTranscodeProfile(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    PPM_API_SESSION_CONFIG *session_config = NULL;
    UBYTE profile_str[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    ULONG profile_id = 0;
    uint32_t count = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)profile_str))
    {
        if (strnlen_s((char *)profile_str, VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
        {
           if(VWSS_API_STATUS_OK != (status =
                VWSS_TRANSCODE_GetProfileIdFromProfileName(profile_str,&profile_id)))
            {
                VWSS_LOG_ERROR(("VWS_TRANSCODE_ParseInputProfileString failed "));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else if (NULL == (session_config = VWS_calloc(1, sizeof(PPM_API_SESSION_CONFIG))))
            {
                VWSS_LOG_ERROR(("VWS_calloc failed in allocating memory for session_config"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                session_config->session_type = PPM_API_SESSION_TYPE_TRANSCODE;
                session_config->cfg.transcode.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;
                session_config->cfg.transcode.start_type = PPM_API_SESSION_START_TYPE_SCHEDULED;
                session_config->cfg.transcode.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM;
                session_config->cfg.transcode.profile_id = profile_id;

                count = *(ppm_param_list->param_count);

                (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION;
                (ppm_param_list->ppm_param + count)->params.session_config = session_config;
                *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_TRANSCODE_PROFILE_ID_MASK;
                (*(ppm_param_list->param_count))++;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid profile value passed"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

    }
    else
    {
        VWSS_LOG_INFO(("transcodeProfile param not found !!!!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBookingId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    UBYTE *content_identifier = NULL;
    uint32_t count = 0;

    VWSS_LOG_FN_ENTRY();
    content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if (content_identifier == NULL)
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
        return VWSS_API_STATUS_ERROR;
    }

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key, (void *)content_identifier))
    {
        if (strnlen_s((char *)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            count = *(ppm_param_list->param_count);
            (ppm_param_list->ppm_param + count)->params.content_identifier = content_identifier;
            (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            *(ppm_param_list->request_params_mask) |= REF_LIB_REQ_CONTENT_IDENTIFIER_MASK;
            (*(ppm_param_list->param_count))++;
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid BookingId passed"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("BookingId value not passed"));
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseAudioSubtitleLanguages(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint32_t count = 0;
    char target[REF_LANGUAGE_COUNT*(LANG_CODE_STR_LEN+1)] = {0};
    uint32_t length = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO (("ParseAudioSubtitleLanguages: Field parsed is %s",key));

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)&json_item))
    {
        parse_status = ParseLanguagesCodes(root, key, target, &length);

        if (VWSS_API_STATUS_OK == parse_status)
        {
            if ((NULL != ppm_param_list) &&
                (NULL != ppm_param_list->ppm_param))
            {
                count = *(ppm_param_list->param_count);

                if (NULL != ((ppm_param_list->ppm_param + count)->params.lang_codes.pString =
                                    VWSS_UTIL_Clone(target, length)))
                {
                    if (ERR_IS_OK(strncmp_s((const char*)key, MAX_STRING_LENG, REF_FIELD_AUDIO_LANGUAGES_INFO,
                        strnlen_s(REF_FIELD_AUDIO_LANGUAGES_INFO, VWS_TEMP_STRING_LENGTH_32B), &str_operation_ret_status)) &&
                        (!str_operation_ret_status))
                    {
                        VWSS_LOG_INFO (("ParseAudioSubtitleLanguages: PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES"));
                        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES;
                    }
                    else if (ERR_IS_OK(strncmp_s((const char*)key, MAX_STRING_LENG, REF_FIELD_SUBTITLE_LANGUAGES_INFO,
                        strnlen_s(REF_FIELD_SUBTITLE_LANGUAGES_INFO, VWS_TEMP_STRING_LENGTH_32B), &str_operation_ret_status)) &&
                        (!str_operation_ret_status))
                    {
                        VWSS_LOG_INFO (("ParseAudioSubtitleLanguages: PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES"));
                        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES;
                    }
                    (ppm_param_list->ppm_param + count)->params.lang_codes.string_len = length;
                    (*(ppm_param_list->param_count))++;
                }
                else
                {
                    parse_status = VWSS_API_STATUS_ERROR;
                }
            }
            else
            {
                parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
    }
    else
    {
        if(*booking_req_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
        {
            parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        }
        VWSS_LOG_INFO(("audio or subtitle Languages param not found !!!!!"));
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS FillTranscodeBookingParams(
                                 VWSS_SP_REQUEST_PARAMS *request_params,
                                 REF_LIB_PPM_PARAMS_LIST        *ppm_param_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t count = *(ppm_param_list->param_count);

    VWSS_LOG_FN_ENTRY();

    /* ADD_TRANSCODE_BOOK_PARAMS macro is dependent on below ppm params assignments */
    if ((count + ADD_TRANSCODE_BOOK_PARAMS) >= MAX_BOOKING_PARAMS)
    {
        VWSS_LOG_ERROR(("Not enough parameters allocated."));
    }
    else
    {
        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_COPY_FLAG;
        (ppm_param_list->ppm_param + count)->params.copy_flag = FALSE;
        count++;

        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        (ppm_param_list->ppm_param + count)->params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        count++;

        (ppm_param_list->ppm_param + count)->parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
        (ppm_param_list->ppm_param + count)->params.ignore_conflict = TRUE;
        count++;

        *(ppm_param_list->param_count) = count;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ValidateBookingType(SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE src_str[MAX_BOOKING_TYPE_STR_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG prg_id = DBP_INVALID_PROGRAM_ID;
    STATUS cu_status = ERROR;
    int str_operation_ret_status = EOK;
    DPA_JSON_REF_PLANNER_INFO planner_info = {0};
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    BOOLEAN is_bit_set = FALSE;
    VWSS_LOG_FN_ENTRY();

    do
    {
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                            (const char *)REF_FIELD_BOOKING_TYPE,
                                                            (void *)src_str))
        {
            VWSS_LOG_ERROR(("bookingType field not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                            (const char *)REF_FIELD_TRANSCODING_BOOKING_ID,
                                                            (void *)content_identifier))
        {
            VWSS_LOG_ERROR(("bookingId field not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        if (( OK == CU_GetContentType((UBYTE *)content_identifier, &content_type))
            && (content_type == CU_CONTENT_TYPE_GROUP))
        {
            if((ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN,
                (const char *)REF_FIELD_BOOKING_TYPE_SEASON,
                &str_operation_ret_status))) &&(!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("ValidateBookingType Success of booking type \
                    Season for Series Transcode "));
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("BookingType [%s] not supported for Series Transcode ",
                    src_str));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else if (content_type == CU_CONTENT_TYPE_PVR)
        {
            cu_status = CU_GetContentReference((UBYTE*)content_identifier,
                                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                                (void *)&prg_id,
                                                                sizeof(prg_id));
            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ", cu_status));
                /*not a valid content id*/
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }

            planner_info.prg_id = prg_id;
            planner_info.is_show_item = TRUE;
            planner_info.is_not_deleted = TRUE;
            if(!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info)))
            {
                VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }

            if (!planner_info.content_available)
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            /* Ability to control sync and go support (selective sync and go) based on bit set in epg info bits value
            as per bit postion check set in project config.If bit is set throwing 403 error to clients.*/

            if(EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
            {
                is_bit_set = (planner_info.epg_info_bits[SELECTIVE_SYNC_AND_GO_BIT_SET_TO_CHECK / BITS_IN_BYTE] &
                                 (0x01 << (SELECTIVE_SYNC_AND_GO_BIT_SET_TO_CHECK % BITS_IN_BYTE)))?TRUE:FALSE;

                if(is_bit_set == TRUE)
                {
                    status = VWSS_API_STATUS_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER;
                    break;
                }
            }

            if (planner_info.is_download)
            {
                if(ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_VOD,
                    &str_operation_ret_status)) && str_operation_ret_status)
                {
                    VWSS_LOG_ERROR(("ValidateBookingType Failed because booking type passed other than vod"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                  if(ERR_IS_OK(strcmp_s((char *)src_str, MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_EVENT,
                    &str_operation_ret_status)) && str_operation_ret_status)
                {
                    VWSS_LOG_ERROR(("ValidateBookingType Failed because booking type passed other than event"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
        }
    } while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseLanguagesCodes(SYSTEMUTIL_JSON_Item   root,
                                         char                   *key,
                                         char                   *language,
                                         uint32_t               *lang_length)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    char target[REF_LANGUAGE_COUNT*(LANG_CODE_STR_LEN+1)] = {0};
    char *json_string = NULL;
    uint32_t length = 0;
    uint32_t index = 0;
    uint32_t array_size = 0;

    VWSS_LOG_FN_ENTRY();

    parse_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(root,
                                     (const char *)key,
                                     (void *)&json_item,SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY);

    if (parse_status == VWSS_API_STATUS_OK)
    {
        if (0 < (array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item)))
        {
            for(index = 0; (index < array_size) && (index < REF_LANGUAGE_COUNT); index++)
            {
                json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, index);

                if ((NULL != json_array_item) &&
                    (NULL != (json_string = (char *) SYSTEMUTIL_JSON_Item_GetString(json_array_item))) &&
                    (TRUE == VWS_UTIL_IsValidLanguageCode(json_string)))
                {
                    if (ERR_IS_OK(strncpy_s(&target[index*(LANG_CODE_STR_LEN+1)], LANG_CODE_STR_LEN + 1, json_string, LANG_CODE_STR_LEN)))
                    {
                        VWSS_LOG_INFO(("Language code[%s][%d]", &target[index*(LANG_CODE_STR_LEN+1)], index));
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Language code strncpy_s error !!!"));
                        parse_status = VWSS_API_STATUS_ARRAY_OUT_OF_BOUNDS;
                        break;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("%d %p %s", __LINE__, json_array_item, json_string));
                    parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            if (VWSS_API_STATUS_OK == parse_status)
            {
                length = index*(LANG_CODE_STR_LEN+1);

                if (ERR_IS_OK(memcpy_s(language, REF_LANGUAGE_COUNT*(LANG_CODE_STR_LEN+1), target, length)))
                {
                    *lang_length = length;
                }
                else
                {
                    VWSS_LOG_ERROR(("Language code memcpy_s error !!!"));
                    parse_status = VWSS_API_STATUS_ARRAY_OUT_OF_BOUNDS;
                }
            }
        }
        else
        {
            VWSS_LOG_INFO(("Empty array"));
        }
    }
    else
    {
        VWSS_LOG_INFO(("%s param not found !!!!!", key));
    }

    VWSS_LOG_INFO((" Not madatory target[%s][%d][%d][%d]", target,array_size,index,length));
    VWSS_LOG_FN_EXIT(parse_status);

    return parse_status;
}
#endif /* ENABLE_SYNC_AND_GO */

static SYSTEM_STATUS StartJSONParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                REF_LIB_PPM_PARAMS_LIST        *ppm_param_list,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;
    uint32_t max_count = MAX_BOOKING_PARAMS;

    VWSS_LOG_FN_ENTRY();

    root = root; /* To Avoid compiler warnings */

    for (idx = 0; idx < NELEMENTS(f_json_payload_map); idx++)
    {

        /* param provided as part of JSON payload */
        if (NULL != f_json_payload_map[idx].set_payload_values)
        {
            status =
                f_json_payload_map[idx].set_payload_values(request_params, root, f_json_payload_map[idx].key,
                                                           ppm_param_list, booking_req_type);
        }

        if (VWSS_API_STATUS_OK != status)
        {
            VWSS_LOG_ERROR(("Error during parsing key = [%s]",
                            f_json_payload_map[idx].key));
            break;
        }

        if (*(ppm_param_list->param_count) >= max_count)
        {
            status = VWSS_API_STATUS_EXCEEDED_COUNT;
            VWSS_LOG_ERROR(("More params in JSON payload"));
            break;
        }
    }

    VWSS_LOG_INFO(("parse status = [%d], param count = [%d]", status, *(ppm_param_list->param_count)));
    return status;
}

static BOOLEAN ValidateMadatoryParams(SP_PPM_REF_REQUEST_TYPE operation_type, REF_LIB_PPM_PARAMS_LIST *ppm_params_list)
{
     BOOLEAN mandatory_params = FALSE;

     VWSS_LOG_FN_ENTRY();

    switch(operation_type)
    {
        case SP_PPM_REF_REQ_TYPE_BOOKING:
        case SP_PPM_REF_REQ_TYPE_REMINDER:
            if((((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)) == REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)
                    && ((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_BOOKING_TYPE_MASK)) == REF_LIB_REQ_BOOKING_TYPE_MASK))
                || (((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_BOOKING_TYPE_MASK)) == REF_LIB_REQ_BOOKING_TYPE_MASK)
                    && ((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_TBR_INFO_MASK)) == REF_LIB_REQ_TBR_INFO_MASK)))
            {
                mandatory_params = TRUE;
            }
        break;

        case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
        /* content identifier information is not passed for fetch type of operation.*/
        break;

        case SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING:
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        case SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING:
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            if(((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)) == REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)
                    && ((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_TRANSCODE_PROFILE_ID_MASK)) == REF_LIB_REQ_TRANSCODE_PROFILE_ID_MASK))
            {
                mandatory_params = TRUE;
            }
        break;
        case SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES:
        case SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD:
        case SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD:
        case SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND:
        case SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES:
            if((((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)) == REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)
                    && ((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_BOOKING_UPDATE_TYPE_MASK)) == REF_LIB_REQ_BOOKING_UPDATE_TYPE_MASK)))
            {
                mandatory_params = TRUE;
            }
        break;
        /*TODO : Update, Delete and all other operation types need to be handled here*/

        default:
        /* Content identifier is mandatory for all operation types except PPM_API_REQUEST_OPERATION_TYPE_FETCH*/
        if((*(ppm_params_list->request_params_mask) & (REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)) == REF_LIB_REQ_CONTENT_IDENTIFIER_MASK)
            {
                mandatory_params = TRUE;
            }
        break;
    }
     return mandatory_params;
}


/* @brief : Parse JSON payload, and form PPM request params */
static SYSTEM_STATUS MapREFJSONPayloadParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    uint32_t count = 0, max_count = MAX_BOOKING_PARAMS;
    PPM_API_PARAMETER *ppm_params = NULL;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    REF_LIB_PPM_PARAMS_LIST *ppm_param_list = NULL;
    ULONG                   request_params_mask = 0x0;

    VWSS_LOG_FN_ENTRY();

    do {
        /* 01. Parse payload buffer to JSON */
        json_root =
            VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)request_params->payload);

        /*payload should not be NULL for request type other than
                transcode booking
               */
        if (NULL == json_root)
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        /* 02. Alocate memory for PPM params */
        ppm_params = VWS_calloc(max_count, sizeof(PPM_API_PARAMETER));

        if (NULL == ppm_params)
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        ppm_param_list = (REF_LIB_PPM_PARAMS_LIST*) VWS_calloc((size_t)1u, sizeof(REF_LIB_PPM_PARAMS_LIST));
        if (NULL == ppm_param_list)
        {
            VWSS_LOG_ERROR((" VWS_alloc failed "));
            status = VWSS_API_STATUS_ERROR;
            break;
        }


        /* 03. Parse Json */

        ppm_param_list->ppm_param = ppm_params;
        ppm_param_list->param_count = &count;
        ppm_param_list->request_params_mask = &request_params_mask;
        ppm_param_list->map_index = map_index;
        status = StartJSONParse(request_params, json_root, ppm_param_list, booking_req_type);
        count = *(ppm_param_list->param_count);

        if (VWSS_API_STATUS_OK != status)
        {
            VWSS_LOG_ERROR(("JSON param parse failed"));
            break;
        }

#ifdef ENABLE_SYNC_AND_GO
        if (f_ref_request_path_map[map_index].request_type ==
                                SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
        {
            if(VWSS_API_STATUS_OK != (status = ValidateBookingType(json_root)))
            {
                VWSS_LOG_ERROR(("ValidateBookingType Failed!!!"));
                break;
            }
            if (VWSS_API_STATUS_OK != (status = FillTranscodeBookingParams(
                                            request_params, ppm_param_list)))
            {
                VWSS_LOG_ERROR(("FillTranscodeBookingParams Failed!!!"));
                break;
            }
        }
        count = *(ppm_param_list.param_count);
#endif
        if(map_index >= NELEMENTS(f_ref_request_path_map))
        {
            VWSS_LOG_ERROR(("No proper map_index request params"));
            status = VWSS_API_STATUS_EXCEEDED_COUNT;
            break;
        }

        /* 04. Identify booking type */
        if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_BOOKING)
        {
            if(SYSTEM_STATUS_IS_OK(IsBookingTypeVodDownload(request_params)))
            {
                VWSS_LOG_INFO(("Booking type: PPM_API_BOOKING_TYPE_DOWNLOAD [%d]", PPM_API_BOOKING_TYPE_DOWNLOAD));
                booking_type = PPM_API_BOOKING_TYPE_DOWNLOAD;
            }
            else
            {
                booking_type = PPM_API_BOOKING_TYPE_RECORD;
            }
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_REMINDER)
        {
            booking_type = PPM_API_BOOKING_TYPE_REMIND;
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
        {
            booking_type = PPM_API_BOOKING_TYPE_TRANSCODE;
        }
        else
        {
            /* consider content download in future iterations */
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Unable to identify booking type"));
            break;
        }

        if (count < max_count)
        {
            if ((*booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES)&&
                (*booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD) &&
                (*booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD)&&
                (*booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND)&&
                (*booking_req_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES)&&
                (*booking_req_type != SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB))
            {
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
                ppm_params[count].params.booking_type = booking_type;
                count++;
            }
        }
        else
        {
            status = VWSS_API_STATUS_EXCEEDED_COUNT;
            VWSS_LOG_ERROR(("Not enough memory for booking type"));
            break;
        }

        /* Validating whether mandatory params are present in the request */
        if (!(ValidateMadatoryParams(*booking_req_type, ppm_param_list)))
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Mandatory Request Params missing in the Payload"));
            break;
        }

        /* 05. Update return params */
        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;

    } while (false);

    /* In case if param mapping fails, destroy the params */
    if (VWSS_API_STATUS_OK != status)
    {
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_SAFE_FREE(ppm_param_list);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS IsItemAvailableInPlanner(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type)
{
    char content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    DPA_JSON_REF_PLANNER_INFO planner_info = {}; /* {0} will NOT initialize all the members */
    DPA_JSON_REF_SIGNUP_INFO signup_info  = {}; /* {0} will NOT initialize all the members */
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT onid = 0;
    USHORT tsid = 0;
    USHORT sid = 0;
    USHORT eid = 0;
    USHORT num_of_fields = 0;
    UBYTE extra_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    ULONG ansi_time = 0;
    BOOLEAN is_event_expired = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != (status=VWSS_UTIL_GetStringValueFromJSON(
            json_root, (const char *)REF_FIELD_CONTENT_INSTANCE_ID,
            (void *)content_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        VWSS_LOG_ERROR(("contentInstanceId value not passed"));
        return status;
    }

    num_of_fields = sscanf((char *)content_instance_id, CONTENT_INSTANCES_DVB_HEX_PATH,
                                            &onid, &tsid, &sid, &eid, extra_str);

    if(MAX_NUM_OF_DVB_QUADRUPLICATE_FIELDS != num_of_fields)
    {
        /* if content instance id is not in the format dvb://%hx.%hx.%hx;%hx
        ex: programid://XXXX, returning OK to continue booking
        Already exists scenario is handled from PPM */

        VWSS_LOG_ERROR(("content_instance id is not in proper format : \
                            num_of_fields :[%d], extra_str(can be empty):[%s]",
                            num_of_fields,extra_str));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        sprintf((char *)content_instance_id,
            CONTENT_INSTANCES_DVB_DEC_PATH, onid, tsid, sid, eid);

        planner_info.instance_id = (UBYTE *)content_instance_id;

        if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
        {
            VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
            status = VWSS_API_STATUS_DP_ERROR;
        }
        else if(*booking_req_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE)
        {
            is_event_expired = IsEventExpired(&planner_info);
            if(planner_info.content_available && planner_info.is_show_item == TRUE)
            {
               /* This item has been booked as a reminder */
               if (planner_info.strategy_remind)
               {
                   *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES;
                   status = VWSS_API_STATUS_OK;
               }
               /* This item is already a part of series */
               else if (planner_info.signup_handle)
               {
                   signup_info.signup_handle = planner_info.signup_handle;
                   status = DPA_JSON_REF_Signup_GetInfoForValidation(&signup_info);
                   if ((SYSTEM_STATUS_IS_OK(status)) && signup_info.content_available &&
                      (planner_info.booking_status == DBP_BOOKING_STATUS_ENDED) &&
                      (is_event_expired == false))
                   {
                       /* Check whether 'partially recorded current event' can be merged to Series */
                        status = VWSS_API_STATUS_OK;
                   }
                   else if ((SYSTEM_STATUS_IS_OK(status)) && signup_info.content_available)
                   {
                       status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
                   }
                   else
                   {
                       if(TRUE == is_event_expired)
                       {
                          *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES;
                       }
                       status = VWSS_API_STATUS_OK;
                   }
               }
               else if((planner_info.booking_status == DBP_BOOKING_STATUS_ENDED) && (FALSE == is_event_expired))
               {
                    /* Event is available in planner with cancelled state */
                    status = VWSS_API_STATUS_OK;
               }
               else /* Merge record to season */
               {
                    *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES;
                    status = VWSS_API_STATUS_OK;
               }
            }
            else  /* New season booking */
            {
               status = VWSS_API_STATUS_OK;
            }
        }
        else if(planner_info.content_available)
        {
            /* If the content is available from the planner DB then only we need to proceed further for the
            booking. Then we need to check whether that event is allowed to show in EPG or not.
            NOTE: For RB recordings show_Item parameter will be as FALSE, untill we did initate recording
            of particular event as manually*/
            if(planner_info.is_show_item)
            {
                /* Show_item property wil be true only if the event is not belongs to review buffer recording,
                If that event is belongs to Rb then we need to check whether the event expires or not */
                if(planner_info.is_rb_event)
                {
                    /*If the event is belongs to the RB recording then we should confirm that if that event
		    expires we move on to SAVE_FROM_RB(SFRB),else we can proceed as like normal event booking*/
                    if(TRUE == IsEventExpired(&planner_info))
                    {
                        *booking_req_type = SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB;
                        VWSS_LOG_INFO(("Event Expired  %d  RB %d is_show_item %d", planner_info.content_available, planner_info.is_rb_event,planner_info.is_show_item));
                    }
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    /* series upgrade and downgrade are not properly handled in PPM so for stopped recording
                    to re-initiate calling PPM with add booking */
                    if ((planner_info.signup_handle) && (*booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING)
                    && (planner_info.booking_status == DBP_BOOKING_STATUS_ENDED))
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                    else if ((planner_info.signup_handle) && (*booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING))
                    {
                        *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD;
                        status = VWSS_API_STATUS_OK;
                    }
                    else if ((planner_info.strategy_remind) && (*booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING))
                    {
                        *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD;
                        status = VWSS_API_STATUS_OK;
                    }
                    else if ((planner_info.strategy_remind == 0) && (planner_info.booking_status == DBP_BOOKING_STATUS_BOOKED) && (*booking_req_type == SP_PPM_REF_REQ_TYPE_REMINDER))
                    {
                        *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND;
                        status = VWSS_API_STATUS_OK;
                    }
                    else
                    {
                        ENGAPIAppBaseGetCurrentUTCTimeAsLong(&ansi_time);
                        if ((planner_info.is_failed == TRUE) &&
                        ((planner_info.evt_start_time + planner_info.evt_duration) > ansi_time))
                        {
                            /*MRN-18052018 - If there is any failed record for the CURRENT
                            event, then we should proceed for the record resume*/
                            VWSS_LOG_INFO(("failed record for current event, booking will proceed"));
                            status = VWSS_API_STATUS_OK;
                        }
                        else if ((*booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING) &&
                        (planner_info.booking_status == DBP_BOOKING_STATUS_ENDED) &&
                        (planner_info.is_failed == FALSE) &&
                        ((planner_info.evt_start_time + planner_info.evt_duration) > ansi_time))
                        {
                            status = VWSS_API_STATUS_OK;
                        }
                        else
                        {
                            status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
                        }
                    }
                }
            }
            else
            {
                /*Show_item property is FALSE, Hence user is trying to record the event which was already
                recording for RB*/
                if(planner_info.is_rb_event)
                {
                    if(TRUE == IsEventExpired(&planner_info))
                    {
                        *booking_req_type = SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB;
                        VWSS_LOG_INFO(("Event Expired, contentAvail %d  RB %d is_show_item %d", planner_info.content_available, planner_info.is_rb_event,planner_info.is_show_item));
                    }
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        else
        {
            /*Resource does not exist in db. So returning OK to continue booking */
            status = VWSS_API_STATUS_OK;
        }
    }

    return status;
}

static SYSTEM_STATUS IsItemAvailableInReminder(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type)
{
    UBYTE content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    DPA_JSON_REF_PLANNER_INFO planner_info = {{0}}; /* {0} will NOT initialize all the members */
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT onid = 0;
    USHORT tsid = 0;
    USHORT sid = 0;
    USHORT eid = 0;
    USHORT num_of_fields = 0;
    UBYTE extra_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != (VWSS_UTIL_GetStringValueFromJSON(
            json_root, (const char *)REF_FIELD_CONTENT_INSTANCE_ID,
            (void *)content_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        VWSS_LOG_ERROR(("contentInstanceId value not passed"));
        VWSS_LOG_FN_EXIT(status);
        return status;
    }

    num_of_fields = sscanf((char *)content_instance_id, CONTENT_INSTANCES_DVB_HEX_PATH,
                                            &onid, &tsid, &sid, &eid, extra_str);

    if(MAX_NUM_OF_DVB_QUADRUPLICATE_FIELDS != num_of_fields)
    {
        /* if content instance id is not in the format dvb://%hx.%hx.%hx;%hx
        ex: programid://XXXX, returning OK to continue booking
        Already exists scenario is handled from PPM */

        VWSS_LOG_ERROR(("content_instance id is not in proper format : \
                            num_of_fields :[%d], extra_str(can be empty):[%s]",
                            num_of_fields,extra_str));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        sprintf((char *)content_instance_id,
            CONTENT_INSTANCES_DVB_DEC_PATH, onid, tsid, sid, eid);

        planner_info.instance_id = (UBYTE *)content_instance_id;
        planner_info.is_show_item = TRUE;

        VWSS_LOG_INFO(("content_instance_id:%s",content_instance_id));
        if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Reminder_GetInfoForValidation(&planner_info))))
        {
            VWSS_LOG_ERROR(("DPA_JSON_REF_Reminder_GetInfoForValidation Failed"));
        }
        else if(planner_info.content_available)
        {
            VWSS_LOG_INFO(("Return VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS"));
            status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
        }
        else
        {
            VWSS_LOG_INFO(("Return VWSS_API_STATUS_OK"));
            /*Resource does not exist in db. So returning OK to continue booking */
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static BOOLEAN IsEventExpired(DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    NDS_TIME nds_time = {0};
    ULONG utc_time = 0;
    BOOLEAN is_expired = FALSE;

    APIGetUtcNdsCurrentTime(&nds_time);

    utc_time = SP_CONVERT_TO_EPOCH(nds_time.mjd, nds_time.mutc);

    if ( (planner_info->evt_start_time + (planner_info->evt_duration / 1000)) < utc_time)
    {
      is_expired = TRUE;
    }
    else
    {
      is_expired = FALSE;
    }

    return is_expired;
}

static SYSTEM_STATUS ValidatReminderState(SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE src_str[MAX_BOOKING_TYPE_STR_LEN] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                            (const char *)REF_FIELD_REMINDERSTATE,
                                                            (void *)src_str))
        {
            VWSS_LOG_ERROR(("ReminderState field not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        if((ERR_IS_OK(strcmp_s((char *)src_str, MAX_REMINDER_STATE_STR_LEN,
            (const char *)REF_FIELD_REMINDERSTATE_ACCEPT,
            &str_operation_ret_status))) &&(!str_operation_ret_status))
        {
            VWSS_LOG_INFO(("Reminder State validation success"));
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("ReminderState [%s] not supported", src_str));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    } while(FALSE);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS MapRequestType(SP_PPM_REF_REQUEST_TYPE ref_req_type, VWSS_SP_VOD_REQ_TYPE *vod_req_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    *vod_req_type = VWSS_SP_VOD_REQ_TYPE_NONE;

    switch(ref_req_type)
    {
        case SP_PPM_REF_REQ_TYPE_BOOKING:
            *vod_req_type = VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING;
            break;

        case SP_PPM_REF_REQ_TYPE_DELETE:
            *vod_req_type = VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING;
            break;

        case SP_PPM_REF_REQ_TYPE_PAUSE:
            *vod_req_type = VWSS_SP_VOD_REQ_TYPE_PAUSE;
            break;

        case SP_PPM_REF_REQ_TYPE_RESUME:
            *vod_req_type = VWSS_SP_VOD_REQ_TYPE_RESUME;
            break;

        default:
            VWSS_LOG_ERROR(("No mapping available for [%d]", ref_req_type));
            status = VWSS_API_STATUS_ERROR;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS IsVodRequest(SP_PPM_REF_REQUEST_TYPE req_type, VWSS_SP_REQUEST_PARAMS *request_params, uint8_t *is_pvr_format)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    uint8_t  *content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    char  *temp_content_id = VWS_alloc(request_params->path_length);
    USHORT  encoded_content_id_length = 0U;

    VWSS_LOG_FN_ENTRY();

    *is_pvr_format = false;
    do
    {
        if((content_id == NULL) || (temp_content_id == NULL))
        {
            VWSS_LOG_ERROR((" VWS_alloc failed "));
            break;
        }
        if (req_type == SP_PPM_REF_REQ_TYPE_BOOKING)
        {
            if(SYSTEM_STATUS_IS_OK(IsBookingTypeVodDownload(request_params)))
            {
                status = VWSS_API_STATUS_OK;
            }
            break;
        }
        /* Only for Delete,Pause & Resume we need to check for vod download event or not
         * based on the download id passed or from the planner */
        if(req_type == SP_PPM_REF_REQ_TYPE_DELETE)
        {
          if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                                  (uint8_t*)DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING,
                                                                  PPS_CI_INDICATOR_CHAR,
                                                                  (uint8_t*)temp_content_id)))
          {
            VWSS_LOG_ERROR((" VWSS_UTIL_GetTokenUsingIndicator failed "));
            break;
          }
        }
        else if(req_type == SP_PPM_REF_REQ_TYPE_PAUSE)
        {
          if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                                  (uint8_t*)PAUSE_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING,
                                                                  PPS_CI_INDICATOR_CHAR,
                                                                  (uint8_t*)temp_content_id)))
          {
            VWSS_LOG_ERROR((" VWSS_UTIL_GetTokenUsingIndicator failed "));
            break;
          }
        }
        else if(req_type == SP_PPM_REF_REQ_TYPE_RESUME)
        {
          if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                                  (uint8_t*)RESUME_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING,
                                                                  PPS_CI_INDICATOR_CHAR,
                                                                  (uint8_t*)temp_content_id)))
          {
            VWSS_LOG_ERROR((" VWSS_UTIL_GetTokenUsingIndicator failed "));
            break;
          }
        }
        else
        {
            VWSS_LOG_INFO((" Req_type[%d] not handled for VOD", req_type));
            break;
        }

        if (!ERR_IS_OK(strncpy_s((char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)temp_content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR((" strncpy_s failed "));
            break;
        }

        encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

        if (TRUE == VWSS_SP_REF_VOD_IsDowloadEvent(content_id, is_pvr_format))
        {
            status = VWSS_API_STATUS_OK;
        }
    } while (false);

    VWSS_SAFE_FREE(temp_content_id);
    VWSS_SAFE_FREE(content_id);

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif
/* @brief : Parse REF Management query and form PPM request params */
static SYSTEM_STATUS MapREFManageBookingsParams(
                                VWSS_SP_REQUEST_PARAMS          *request_params,
                                PPM_API_MULTI_REQUEST_PARAMS    **p_ppm_params,
                                uint32_t                        *num_requests,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE         *ref_req_type)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context      sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item        json_root = NULL;
    REF_LIB_PPM_PARAMS_LIST     *ppm_param_list = NULL;
    uint32_t                    count = 0;
    uint32_t                    request_count = 0;

    VWSS_LOG_FN_ENTRY();

    do {
        /* 01. Parse payload buffer to JSON */
        json_root =
            VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)request_params->payload);

        /*payload should not be NULL for request type other than
                transcode booking
               */
        if (NULL == json_root)
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        ppm_param_list = (REF_LIB_PPM_PARAMS_LIST*) VWS_calloc((size_t)1u, sizeof(REF_LIB_PPM_PARAMS_LIST));
        if (NULL == ppm_param_list)
        {
            VWSS_LOG_ERROR((" VWS_alloc failed "));
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        /* 03. Parse Json */
        ppm_param_list->map_index = map_index;
        ppm_param_list->param_count = &count;
        ppm_param_list->request_count = &request_count;
        *ref_req_type = f_ref_request_path_map[map_index].request_type;
        status = StartJSONParse(request_params, json_root, ppm_param_list, ref_req_type);
        *p_ppm_params = ppm_param_list->ppm_multi_req_params;
        *num_requests = request_count;
    } while (false);

    /* In case if param mapping fails, destroy the params */
    if (VWSS_API_STATUS_OK != status)
    {
        if (NULL != p_ppm_params)
        {
            DestroyPPMRequestParamsEx(p_ppm_params, request_count);
        }
    }

    VWSS_SAFE_FREE(ppm_param_list);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* @brief : Parse REF Query params and create PPM request params for REF Operation type PPM_API_REQUEST_OPERATION_TYPE_CANCEL*/
static SYSTEM_STATUS MapREFCancellationParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS                   status = VWSS_API_STATUS_ERROR;
    uint32_t                        count = 0;
    PPM_API_PARAMETER               *ppm_params = NULL;
    uint8_t                         *content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    int                             scan_result = 0;
    USHORT                          encoded_content_id_length = 0;
    int                             str_operation_ret_status = EOK;
    PPM_API_CANCELLATION_TYPE       cancellation_type = PPM_API_CANCELLATION_TYPE_START;
    char                            *temp_content_id = VWS_alloc(request_params->path_length);
    char                            *delete_option = NULL;
    char                            *suppress_flag = NULL;
    CU_CONTENT_TYPE                 content_type = CU_CONTENT_TYPE_INVALID;
    errno_t                         safec_status = EOK;
    DPA_JSON_REF_PLANNER_REC_STATE  rec_state = {0};
    STATUS                          cu_status = ERROR;
    ULONG                           prg_id = DBP_INVALID_PROGRAM_ID;
    DPA_JSON_REF_PLANNER_INFO       planner_info = {0};
#ifdef FEATURE_VOD_DLD_SUPPORT
    uint8_t is_pvr_format = false;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};
#endif /* #ifdef FEATURE_VOD_DLD_SUPPORT*/


    VWSS_LOG_FN_ENTRY();

    do{

        ppm_params = (PPM_API_PARAMETER *)VWS_alloc(MAX_CANCELLATION_PARAMS * sizeof(PPM_API_PARAMETER));

        *booking_req_type = f_ref_request_path_map[map_index].request_type;

        if ((content_id == NULL) || (NULL == ppm_params) || (temp_content_id == NULL))
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            VWSS_SAFE_FREE(temp_content_id);
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        if(map_index >= NELEMENTS(f_ref_request_path_map))
        {
            VWSS_LOG_ERROR(("No proper map_index request params"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((f_ref_request_path_map[map_index].operation_type != PPM_API_REQUEST_OPERATION_TYPE_CANCEL) &&
            (f_ref_request_path_map[map_index].operation_type != PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL))
        {
            VWSS_LOG_ERROR(("Only works for request type PPM_API_REQUEST_OPERATION_TYPE_CANCEL or PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if(f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_DELETE)
        {
            if ((strnlen_s(f_ref_request_path_map[map_index].method, MAX_METHOD_LEN) == strnlen_s((char *)HTTP_REQ_DELETE, VWS_TEMP_STRING_LENGTH_32B)) &&
                (ERR_IS_OK(strncmp_s(f_ref_request_path_map[map_index].method, MAX_METHOD_LEN , HTTP_REQ_DELETE, strnlen_s((char *)HTTP_REQ_DELETE, VWS_TEMP_STRING_LENGTH_32B ), &str_operation_ret_status)) &&
                (!str_operation_ret_status)))
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                            (uint8_t*)f_ref_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,
                                                            (uint8_t*)temp_content_id)))
                {
                    break;
                }

                /*validate {bookingId}/season length*/
                if ((MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN + DELETE_SEASON_OPTION_SEASON_LENGTH) < strnlen_s(temp_content_id, request_params->path_length))
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }

                safec_status = strstr_s(temp_content_id, (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN + DELETE_SEASON_OPTION_SEASON_LENGTH),
                          (const char *)DELETE_SEASON_OPTION_SEASON, DELETE_SEASON_OPTION_SEASON_LENGTH, &delete_option);

                if (safec_status == EINVAL)
                {
                    status = VWSS_API_STATUS_SAFEC_ERROR;
                    break;
                }

                if (safec_status == EOK && delete_option)   /*request for season deletion*/
                {
                    if (ERR_IS_OK(strcmp_s(delete_option, DELETE_SEASON_OPTION_SEASON_LENGTH, DELETE_SEASON_OPTION_SEASON, &str_operation_ret_status)))
                    {
                        if (!str_operation_ret_status)
                        {
                            if (!SYSTEM_STATUS_IS_OK(status = ParseDeleteOption(request_params, &cancellation_type)))
                            {
                                break;
                            }
                        }
                        else
                        {
                            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                            break;
                        }
                    }
                    else
                    {
                        status = VWSS_API_STATUS_SYS_API_FAILED;
                        break;
                    }
                    *(--delete_option) = '\0';

                }
                else if (safec_status == ESRCH) /*request for episode deletion*/
                {
                    if ( request_params->query_length &&
                        ERR_IS_OK(strstr_s(request_params->query, request_params->query_length,
                            DELETE_EPISODE_SUPPRESSION_FLAG, DELETE_EPISODE_SUPPRESSION_FLAG_LENGTH, &suppress_flag)) && suppress_flag)
                    {
                        cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION;
                    }
                    else if (request_params->query_length || (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN < strnlen_s(temp_content_id, request_params->path_length)))
                    {
                        /*request for episode deletion should not have delete option*/
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                    else
                    {
                        cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;
                    }
                }

                if (!ERR_IS_OK(strncpy_s((char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)temp_content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
                {
                    status = VWSS_API_STATUS_SYS_API_FAILED;
                    break;
                }

                encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

                if(cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_ITEM)
                {
                    /* AVOID REMINDER DELETION - if contentid belongs to reminder then return 404*/
#ifdef FEATURE_VOD_DLD_SUPPORT
                    if(SYSTEM_STATUS_IS_OK(IsVodRequest(SP_PPM_REF_REQ_TYPE_DELETE, request_params, &is_pvr_format)))
                    {
                        if( is_pvr_format == false)
                        {
                            if(!ERR_IS_OK(strncpy_s((char *)query_par.val.char_value, VWS_TEMP_STRING_LENGTH_128B,
                                              (const char *)content_id,
                                              strnlen_s((const char *)content_id,VWS_TEMP_STRING_LENGTH_128B))))
                            {
                                VWSS_LOG_ERROR(("strncpy_s failed"));
                                break;
                            }
                            else
                            {
                                /*  Get Program Id from Download Id  */
                                query_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;
                                output_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
                                if((VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par) == VWSS_API_STATUS_OK) &&
                                                        (output_par.val.int_value != DBP_INVALID_PROGRAM_ID))
                                {
                                    memset_s(content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                                    CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                                         CU_CONTENT_TYPE_PVR, &(output_par.val.int_value),
                                                         content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                                    status = VWSS_API_STATUS_OK;
                                    VWSS_LOG_INFO(("content_id:[%s] progID[%ld]", content_id, output_par.val.int_value));
                                }
                                else
                                {
                                    status = VWSS_API_STATUS_OK;
                                    VWSS_LOG_WARN(("VWSS_SP_REF_VOD_GetDBProp program id failed. Booking present only in cloud"));
                                    /* No PPM params required. Free the momory*/
                                    VWSS_SAFE_FREE(content_id);
                                    DestroyPPMRequestParams(ppm_params, count);
                                    ppm_params = NULL;
                                    break;

                                }
                            }

                        }
                    }
#endif
                    if ((OK != CU_GetContentReference((UBYTE*)content_id,
                                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                                    (void *)&prg_id,
                                                    sizeof(prg_id)))||(prg_id == DBP_INVALID_PROGRAM_ID))
                    {
                        VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                        /*not a valid content id*/
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                    planner_info.prg_id = prg_id;
                    planner_info.is_not_deleted = TRUE;
                    planner_info.is_show_item = TRUE;
                    if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                    {
                        VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                        status= VWSS_API_STATUS_DP_ERROR;
                        break;
                    }

                    if(!planner_info.content_available)
                    {
                        VWSS_LOG_INFO(("\n VWSS_API_STATUS_CONTENT_NOT_FOUND\n"));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                    else if(planner_info.strategy_remind)
                    {
                        VWSS_LOG_INFO(("\n DELETION NOT ALLOWED\n"));
                        status = VWSS_API_STATUS_FORBIDDEN;
                        break;
                    }
                }

                /*if signupid is used to delete episod return 404*/
                if ( OK == CU_GetContentType((UBYTE *)content_id,&content_type))
                {
                    if ((content_type == CU_CONTENT_TYPE_GROUP) && (cancellation_type == PPM_API_CANCELLATION_TYPE_DELETE_ITEM))
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                }
                else
                {
                    /*not a valid content id*/
                    status = VWSS_CU_ERROR_MAP(cu_status);
                    break;
                }

                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
                ppm_params[count].params.cancellation_type = cancellation_type;
                count++;

            }
            else
            {
                status = VWSS_API_STATUS_NOT_IMPLEMENTED;
                VWSS_LOG_ERROR(("Not Implemented"));
                break;
            }
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_DELETE_REMINDER)
        {

            VWSS_LOG_INFO(("f_ref_request_path_map[map_index].request_type = SP_PPM_REF_REQ_TYPE_DELETE_REMINDER\n"));
            if ((request_params->query_length) || \
               ( (DELETE_AGG_LIB_REMINDER_REQUEST_PATH_STRING_LENGTH + MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) < \
                strnlen_s((const char *)request_params->path, request_params->path_length)))
            {
                /*if request for reminder deletion have query (or)
                provided content identifier length is invalid*/
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }

            scan_result = sscanf((char *)(request_params->path), DELETE_REMINDER_REQUEST_PATH, content_id);

            if (scan_result != 1)
            {
                status = VWSS_API_STATUS_URI_UNAVAILABLE;
                VWSS_LOG_ERROR(("Unable to read content id [%s]",content_id));
                break;
            }
            else
            {
                /* AVOID RECORDED, RECORDINGS DELETION - if contentid doesn't belongs to reminder then return 404*/
                encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

                if (OK != CU_GetContentReference((UBYTE*)content_id,
                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                (void *)&prg_id,
                                                sizeof(prg_id)))
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                    /*not a valid content id*/
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                planner_info.prg_id = prg_id;

                if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentDVRSystemMode()) &&
                    (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Reminder_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Reminder_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                else if ((DVR_SYSTEM_MODE_PVR == DBP_GetCurrentDVRSystemMode()) &&
                    (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }

                if(!planner_info.content_available)
                {
                    VWSS_LOG_INFO(("\n VWSS_API_STATUS_CONTENT_NOT_FOUND\n"));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                else if(!planner_info.strategy_remind)
                {
                    VWSS_LOG_INFO(("\n DELETION NOT ALLOWED\n"));
                    status = VWSS_API_STATUS_FORBIDDEN;
                    break;
                }

                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
                ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;
                count++;
                status = VWSS_API_STATUS_OK;
            }
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_DELETE_TRANSCODE_ITEM)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_ITEM;
            count++;

            scan_result = sscanf((char *)(request_params->path), "/agg/library/transcodebookings/%s",content_id);
            if (scan_result != 1)
            {
                 status = VWSS_API_STATUS_URI_UNAVAILABLE;
                 VWSS_LOG_ERROR(("Unable to read transcode identifier [%s]",content_id));
                 break;
            }
            else
            {
                encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);
                status = VWSS_API_STATUS_OK;
            }
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                            (uint8_t*)f_ref_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,
                                                            content_id)))
            {
                    break;
            }

            encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

            cu_status = CU_GetContentReference((UBYTE*)content_id,
                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                (void *)&prg_id,
                                                sizeof(prg_id));
            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                /*not a valid content id*/
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            if (ERR_IS_OK(strcmp_s(f_ref_request_path_map[map_index].path_str,
                                   strnlen_s(DELETE_AGG_LIB_STOP_RECORD_REQUEST_PATH_STRING, MAX_BASE_REQUEST_PATH_LEN),
                                   DELETE_AGG_LIB_STOP_RECORD_REQUEST_PATH_STRING, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                /*request for stopping ongoing recording*/
                rec_state.prg_id = prg_id;
                if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetRecordState(&rec_state)))
                {
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }

                if ((rec_state.booking_status != DBP_BOOKING_STATUS_STARTING) &&
                    (rec_state.booking_status != DBP_BOOKING_STATUS_IN_PROGRESS) &&
                    (rec_state.booking_status != DBP_BOOKING_STATUS_ENDING))
                {
                    status = VWSS_API_STATUS_FORBIDDEN;
                    break;
                }
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
                ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_STOP_ITEM;
                count++;
            }
            else if (ERR_IS_OK(strcmp_s(f_ref_request_path_map[map_index].path_str,
                                   strnlen_s(DELETE_AGG_LIB_STOP_PDL_DOWNLOAD_INPROGRESS_REQUEST_PATH_STRING, MAX_BASE_REQUEST_PATH_LEN),
                                   DELETE_AGG_LIB_STOP_PDL_DOWNLOAD_INPROGRESS_REQUEST_PATH_STRING, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                planner_info.prg_id = prg_id;
                if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                if (!planner_info.content_available)
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                if (!planner_info.is_download ||
                    ((planner_info.booking_status != DBP_BOOKING_STATUS_STARTING) &&
                     (planner_info.booking_status != DBP_BOOKING_STATUS_IN_PROGRESS)&&
                     (planner_info.booking_status != DBP_BOOKING_STATUS_ENDING)))
                {
                    status = VWSS_API_STATUS_FORBIDDEN;
                    break;
                }
                ppm_params[count].item_indx = 0;
                ppm_params[count].params.session_control = (PPM_API_SESSION_CONTROL_DATA *)VWS_alloc(sizeof(PPM_API_SESSION_CONTROL_DATA));
                ppm_params[count].params.session_control->operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
                ppm_params[count].params.session_control->data.suspend_reason = PPM_API_SESSION_SUSPEND_REASON_STOPPED_BY_USER;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
                count++;
            }
            else
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (f_ref_request_path_map[map_index].request_type ==
            SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_DELETE)
        {
            status = HandleSeriesTranscodeDeleteRequest(request_params, map_index,
                                ppm_params, content_id, &count);
            if (status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("Failed HandleSeriesTranscodeDeleteRequest status[0x%x]",status));
                break;
            }
        }
#endif
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Not Implemented"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("Failed to extract content-id"));
            break;
        }

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[count].params.content_identifier = content_id;
        count++;
        content_id = NULL;

        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;
    } while (false);

    VWSS_SAFE_FREE(temp_content_id);

    /* In case if param mapping fails, destroy the params */
    if (VWSS_API_STATUS_OK != status)
    {
        VWSS_SAFE_FREE(content_id);
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_LOG_INFO(("PPM params population status = [%d]",status));

    return status;
}

static SYSTEM_STATUS MapREFPauseResumeParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    SYSTEM_STATUS                   status = VWSS_API_STATUS_ERROR;
    uint32_t                        count = 0U;
    PPM_API_PARAMETER               *ppm_params = NULL;
    uint8_t                         *content_id =NULL;
    USHORT                          encoded_content_id_length = 0U;
    DPA_JSON_REF_PLANNER_REC_STATE  rec_state = {0};
    STATUS                          cu_status = ERROR;
    ULONG                           prg_id = DBP_INVALID_PROGRAM_ID;
#ifdef FEATURE_VOD_DLD_SUPPORT
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};
#endif /* #ifdef FEATURE_VOD_DLD_SUPPORT*/

    VWSS_LOG_FN_ENTRY();

    do{

        if (f_ref_request_path_map[map_index].request_type != SP_PPM_REF_REQ_TYPE_PAUSE &&
            f_ref_request_path_map[map_index].request_type != SP_PPM_REF_REQ_TYPE_RESUME)
        {
            VWSS_LOG_ERROR(("Request neither PAUSE nor RESUME [%d]", f_ref_request_path_map[map_index].request_type));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        content_id = (uint8_t *)VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        ppm_params = (PPM_API_PARAMETER *)VWS_alloc(MAX_CANCELLATION_PARAMS * sizeof(PPM_API_PARAMETER));

        if ((content_id == NULL) || (NULL == ppm_params))
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params or content id is failed"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                        (uint8_t*)f_ref_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,
                                                        content_id)))
        {
            break;
        }

        /*what we will be geting is download ID. convert it to content ID */

        encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

#ifdef FEATURE_VOD_DLD_SUPPORT
        if(!ERR_IS_OK(strncpy_s((char *)query_par.val.char_value, VWS_TEMP_STRING_LENGTH_128B,
                          (const char *)content_id,
                          strnlen_s((const char *)content_id,VWS_TEMP_STRING_LENGTH_128B))))
        {
            VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_GetContentIdFromDownloadId strncpy_s failed"));
            break;
        }
        else
        {
            /*  Get Program Id from Download Id  */
            query_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;
            output_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
            if(VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par) == VWSS_API_STATUS_OK)
            {
                memset_s(content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                     CU_CONTENT_TYPE_PVR, &(output_par.val.int_value),
                                     content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("content_id:[%s] progID[%ld]", content_id, output_par.val.int_value));
            }
            else
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_GetDBProp program id failed"));
                break;
            }
        }
#endif

        cu_status = CU_GetContentReference((UBYTE*)content_id,
                                            CU_GET_REF_TYPE_PROGRAM_ID,
                                            (void *)&prg_id,
                                            sizeof(prg_id));
        if ((OK != cu_status)||(prg_id == DBP_INVALID_PROGRAM_ID))
        {
            VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
            /*not a valid content id*/
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        rec_state.prg_id = prg_id;
        if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetRecordState(&rec_state)))
        {
            status= VWSS_API_STATUS_DP_ERROR;
            break;
        }

        if (rec_state.booking_status == DBP_BOOKING_STATUS_ENDED)
        {
            status = VWSS_API_STATUS_BOOKING_ERROR;
            break;
        }

        if((ppm_params[count].params.session_control = (PPM_API_SESSION_CONTROL_DATA *)VWS_alloc(sizeof(PPM_API_SESSION_CONTROL_DATA))) == NULL)
        {
            VWSS_LOG_ERROR(("VWS_alloc failed"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;

        if(f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_PAUSE)
        {
            ppm_params[count].params.session_control->operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
            ppm_params[count].params.session_control->data.suspend_reason = PPM_API_SESSION_SUSPEND_REASON_STOPPED_BY_USER;

            *booking_req_type = SP_PPM_REF_REQ_TYPE_PAUSE;
        }
        else
        {
            ppm_params[count].params.session_control->operation_type = PPM_API_SESSION_CONTROL_TYPE_START;
            ppm_params[count].params.session_control->data.start_option = PPM_API_SESSION_START_OPTION_START_NOW;

            *booking_req_type = SP_PPM_REF_REQ_TYPE_RESUME;
        }
        count++;

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        ppm_params[count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        count++;

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[count].params.content_identifier = content_id;
        count++;
        content_id = NULL;

        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;
    } while (false);

    /* In case if param mapping fails, destroy the params */
    if ((status != VWSS_API_STATUS_INVALID_PARAMETER)&&(!SYSTEM_STATUS_IS_OK(status)))
    {
        VWSS_SAFE_FREE(content_id);
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_LOG_INFO(("PPM params population status = [%d]",status));

    return status;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS IsItemAvailableInSignUp(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    SYSTEMUTIL_JSON_Item json_root,
                                    SP_PPM_REF_REQUEST_TYPE *booking_req_type)
{
    char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    DPA_JSON_REF_SIGNUP_INFO signup_info= {}; /* {0} will NOT initialize all the members */
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS cu_status = ERROR;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (VWSS_API_STATUS_OK != (VWSS_UTIL_GetStringValueFromJSON(
                json_root, (const char *)REF_FIELD_TRANSCODING_BOOKING_ID,
                (void *)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
        {
            VWSS_LOG_ERROR(("REF_FIELD_TRANSCODING_BOOKING_ID value not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        if (( OK != CU_GetContentType((UBYTE *)content_identifier, &content_type))
            || (content_type != CU_CONTENT_TYPE_GROUP))
        {
            VWSS_LOG_ERROR(("Failed as CONTENT_TYPE is not GROUP"));
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        cu_status = CU_GetContentReference((UBYTE*)content_identifier,
                                CU_GET_REF_TYPE_SERIES_ID,
                                (void *)&signup_info.series_id,
                                sizeof(signup_info.series_id));
        if (OK != cu_status)
        {
            VWSS_LOG_ERROR(("Failed to get series_id status : %x ", cu_status));
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        cu_status = CU_GetContentReference((UBYTE*)content_identifier,
                                CU_GET_REF_TYPE_SIGNUP_ID,
                               (void *)&signup_info.signup_handle,
                               sizeof(signup_info.signup_handle));
        if (OK != cu_status)
        {
            VWSS_LOG_ERROR(("Failed to get signup_id status : %x ", cu_status));
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        if(SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_Signup_GetInfoForValidation(&signup_info)))
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("DPA_JSON_REF_Signup_GetInfoForValidation successn status : %x ", status));
            if(!signup_info.content_available)
            {
                /*Signup does not exist in db. So returning NOT OK to avoid series transcode booking */
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
        }
    } while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseSeriesTranscodeDeleteOption(
                        VWSS_SP_REQUEST_PARAMS   *request_params,
                        PPM_API_CANCELLATION_TYPE *cancellation_type)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    int safec_ret_status = EOK;

    VWSS_DECLARE_FN();

    do
    {
        VWS_UTIL_ParseRestfulQueryString(request_params->query,
                                            request_params->query_length,
                                            &query_offset,
                                            &param_name, &param_name_len,
                                            &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                            "value_len=%u, value=\"%s\"",
                                            param_name_len,
                                            param_name,
                                            param_value_len,
                                            param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (REF_IS_PARAM_PRESENT(param_name, DELETE_SEASON_TRANSCODE_OPTION,
                param_name_len, safec_ret_status))
            {
                if (REF_IS_PARAM_PRESENT(param_value, DELETE_SEASON_OPTION_SEASON,
                    param_value_len, safec_ret_status))
                {
                    *cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES;
                }
                else if (REF_IS_PARAM_PRESENT(param_value, DELETE_SEASON_OPTION_BOOKINGS,
                    param_value_len, safec_ret_status))
                {
                    *cancellation_type =
                        PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES_RETAIN_ALL_TRANSCODED;
                }
            }
        }

        if(*cancellation_type == PPM_API_CANCELLATION_TYPE_START)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid parameter Query = %s ",request_params->query));
            break;
        }
    }while (query_offset + 1 < request_params->query_length);

    VWSS_LOG_INFO(("cancellation type 0x%x status 0x%x", *cancellation_type, status));
    return status;
}

static SYSTEM_STATUS HandleSeriesTranscodeDeleteRequest(
                                        VWSS_SP_REQUEST_PARAMS *request_params,
                                        uint32_t map_index,
                                        PPM_API_PARAMETER *ppm_params,
                                        uint8_t *content_id,
                                        uint32_t *count)
{
    DPA_JSON_REF_SIGNUP_INFO signup_info= {0};
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    ULONG prg_id = DBP_INVALID_PROGRAM_ID;
    USHORT encoded_content_id_length = 0;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    PPM_API_CANCELLATION_TYPE cancellation_type = PPM_API_CANCELLATION_TYPE_START;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(VWSS_API_STATUS_OK !=
            VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                (uint8_t*)f_ref_request_path_map[map_index].path_str,
                    PPS_CI_INDICATOR_CHAR, content_id))
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_GetTokenUsingIndicator failed for path [%s] ",
                request_params->path));
            break;
        }

        encoded_content_id_length = strnlen_s((const char *)content_id,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

        if ( OK != CU_GetContentType((UBYTE *)content_id,&content_type))
        {
            VWSS_LOG_ERROR(("CU_GetContentType Failed"));
            break;
        }

        /* if content type GROUP used for Series Transcode Deletion */
        if (content_type == CU_CONTENT_TYPE_GROUP)
        {
            if (OK != CU_GetContentReference((UBYTE*)content_id,
                                    CU_GET_REF_TYPE_SERIES_ID,
                                    (void *)&signup_info.series_id,
                                    sizeof(signup_info.series_id)))
            {
                VWSS_LOG_ERROR(("Failed to get series_id "));
                break;
            }

            if(SYSTEM_STATUS_IS_OK(
                DPA_JSON_REF_Signup_GetInfoForValidation(&signup_info)))
            {
                VWSS_LOG_INFO(("DPA_JSON_REF_Signup_GetInfoForValidation success "));
                if(!signup_info.content_available)
                {
                    /*Signup does not exist in db. So returning NOT OK to avoid series transcode delete */
                    ret_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    VWSS_LOG_ERROR(("SignupGetInfoForValidation Data not found status[0x%x]",ret_status));
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("DPA_JSON_REF_Signup_GetInfoForValidation failed "));
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        /* if content type PVR used for Series Transcode Deletion */
        else if (content_type == CU_CONTENT_TYPE_PVR)
        {
            if(OK != CU_GetContentReference((UBYTE*)content_id,
                                CU_GET_REF_TYPE_PROGRAM_ID,
                                (void *)&prg_id,
                                sizeof(prg_id)))
            {
                VWSS_LOG_ERROR(("Failed to get transcode id "));
                break;
            }
        }

        if (request_params->query && (request_params->query_length > 1))
        {
            if (!SYSTEM_STATUS_IS_OK(ret_status = ParseSeriesTranscodeDeleteOption(
                        request_params, &cancellation_type)))
            {
                VWSS_LOG_ERROR(("ParseSeriesTranscodeDeleteOption failed status[0x%x] ",ret_status));
                break;
            }
        }
        else
        {
            cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES;
            ret_status = VWSS_API_STATUS_OK;
        }

        ppm_params[*count].item_indx = 0;
        ppm_params[*count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
        ppm_params[*count].params.cancellation_type = cancellation_type;
        ++(*count);
    } while(FALSE);

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT end*/

/* @brief : Get index of request in f_ref_request_path_map table */
static SYSTEM_STATUS GetRequestMapIndex(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                uint32_t                       *map_index)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    uint32_t idx = 0;
    uint8_t content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    /*As default value of map_index is 0, which is valid index so setting
    map_index is some dummy value,it would be reverted later */
    *map_index = 0xFF;

    for (idx = 0; idx < NELEMENTS(f_ref_request_path_map); idx++)
    {
        memset_s ((void*)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            0, (size_t)MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if(VWSS_API_STATUS_OK ==
            VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                (uint8_t*)f_ref_request_path_map[idx].path_str,
                    PPS_CI_INDICATOR_CHAR, content_id))
        {
            VWSS_LOG_INFO(("PATH matched found for index[%d],need to find method[%d] \n",
                idx, request_params->method_code));

            switch(idx)
            {
                case REF_MAP_POST_BOOKINGS:
                case REF_MAP_POST_TRANSCODE_BOOKINGS:
                case REF_MAP_POST_REMINDER_BOOKINGS:
                    if(request_params->method_code == HTTP_POST)
                    {
                       *map_index = idx;
                    }
                    break;
                case REF_MAP_PUT_RETAIN_SEASON_DELETE_RECORDING:
                    if(request_params->method_code == HTTP_PUT)
                    {
                       *map_index = idx;
                    }
                    else if(request_params->method_code == HTTP_DELETE)
                    {
                       *map_index = REF_MAP_DELETE_BOOKINGS;
                    }
                    break;
                case REF_MAP_PUT_UPDATE_PROPERTIES_BOOKINGS:
                    if(request_params->method_code == HTTP_PUT)
                    {
                        *map_index = idx;
                    }
                    else if(request_params->method_code == HTTP_DELETE)
                    {
                       *map_index = REF_MAP_DELETE_BOOKINGS;
                    }
                    break;
                case REF_MAP_PUT_TRANSCODE_QUEUE_POSITION:
                    if(request_params->method_code == HTTP_PUT)
                    {
                        *map_index = idx;
                    }
                    break;
                case REF_MAP_DELETE_STOP_RECORDINGS:
                case REF_MAP_DELETE_TRANSCODE_BOOKINGS:
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                case REF_MAP_DELETE_SERIES_TRANSCODE_BOOKINGS:
#endif
                    if(request_params->method_code == HTTP_DELETE)
                    {
                       *map_index = idx;
                    }
                    break;
                case REF_MAP_DELETE_STOP_DOWNLOADING:
                    if(request_params->method_code == HTTP_DELETE)
                    {
                       *map_index = idx;
                    }
                    else if(request_params->method_code == HTTP_PUT)
                    {
                       *map_index = REF_MAP_PUT_PAUSE_DOWNLOAD;
                    }
                    break;
                case REF_MAP_DELETE_BOOKINGS:
                    if(request_params->method_code == HTTP_DELETE
                        || request_params->method_code == HTTP_PUT)
                    {
                        *map_index = idx;
                    }
                    break;
                case REF_MAP_PUT_RESUME_DOWNLOAD:
                    if(request_params->method_code == HTTP_PUT)
                    {
                        *map_index = idx;
                    }
                    break;
                case REF_MAP_MANAGE_BOOKINGS:
                    if (request_params->method_code == HTTP_POST)
                    {
                        *map_index = idx;
                    }
                    break;
                case REF_MAP_PUT_REMINDER_ACCEPT:
                    if (request_params->method_code == HTTP_PUT)
                    {
                        *map_index = idx;
                    }
                    else if(request_params->method_code == HTTP_DELETE)
                    {
                       *map_index = REF_MAP_DELETE_REMINDER_BOOKINGS;
                    }
                    break;
                default:
                    ret_status = VWSS_API_STATUS_ARRAY_OUT_OF_BOUNDS;
                    VWSS_LOG_ERROR(("GetRequestMapIndex: Out of index in Mapping "));
                    break;
            }

            if(*map_index == 0xFF)
            {
                /* Resetting map_index with its default value */
                *map_index = 0;
                ret_status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
            }
            else
            {
                VWSS_LOG_INFO(("PATH matched found for index[%d], method[%d], path[%s] \n",
                    idx, request_params->method_code, request_params->path));
                ret_status = VWSS_API_STATUS_OK;
            }
            break;
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

static uint8_t *GetcontentIdentifier(uint32_t count, PPM_API_PARAMETER *p_ppm_params)
{
    uint32_t index = 0;
    uint8_t *content_id = NULL;

    for(index = 0; index < count; index++)
    {
        if(p_ppm_params[index].parameter_type == PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER)
        {
            content_id = (uint8_t *)VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (NULL != content_id)
            {
                if (ERR_IS_NOTOK(strcpy_s((char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                    (const char *)p_ppm_params[index].params.content_identifier)))
                {
                    VWSS_SAFE_FREE(content_id);
                }

            }
            break;
        }
    }
    return content_id;
}

static SYSTEM_STATUS ExecuteRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t map_index = 0;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER *ppm_param = NULL;                /* ppm params */
    uint32_t count = 0;                                 /* ppm_parm count */
    PPM_API_MULTI_REQUEST_PARAMS *ppm_multi_req_params = NULL;
    uint32_t request_count = 0;                                 /* multi req count */
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_HELPER_PARAMS ppm_helper_params = { 0 };
    REF_LIB_RESP_CLBK_PARAMS *clbk_params = NULL;
    VWSS_SP_REQUEST_PARAMS *sp_request_params = NULL;
    size_t sp_request_params_length = 0;
    SP_PPM_REF_REQUEST_TYPE  booking_req_type = SP_PPM_REF_REQ_TYPE_INVALID;
#ifdef FEATURE_VOD_DLD_SUPPORT
    REF_LIB_VOD_REQ vod_request_params = {0};
    uint8_t is_pvr_format = false;
    uint8_t content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG prg_id = DBP_INVALID_PROGRAM_ID;
    DB_PROP query_par = {0};
    DB_PROP output_par = {0};
#endif
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    REF_LIB_LINEAR_BOOKING_REQ linear_request_params = {0};
#endif


    VWSS_LOG_FN_ENTRY();


    /* Get request map index */
    if (VWSS_API_STATUS_OK != (status = GetRequestMapIndex(request_params, &map_index)))
    {
        VWSS_LOG_INFO(("Unable to identify REF request"));
        return status;
    }

     if ((DVR_SYSTEM_MODE_PVR != DBP_GetCurrentDVRSystemMode()) &&
            !((f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_REMINDER) ||
             (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_DELETE_REMINDER) ||
             (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER) ))
    {
        VWSS_LOG_ERROR(("Box not in PVR mode"));
        status = VWSS_API_STATUS_NOT_IN_PVR_MODE;
        return status;
    }
    /* Checking if the request is for PDL booking. If true then PDL Execute query is through legacy flow.
    If false then proceed further and fill PPM params and make PPM Execute request*/
#ifndef FEATURE_VOD_DLD_SUPPORT
    status = CheckAndExecutePDLRequest(request_params, f_ref_request_path_map[map_index].request_type);
    if(VWSS_API_STATUS_SERVICE_UNAVAILABLE != status)
    {
        VWSS_LOG_INFO(("PDL Request was executed through legacy. Hence not proceeding to make PPM request"));
        return status;
    }
#endif

    ppm_helper_params.client_handle = (PPM_API_CLIENT_HANDLE) GetPPMClientHandle();

    /* Check if VWS is registered with PPM to execute request */
    if (PPM_API_INVALID_HANDLE == ppm_helper_params.client_handle)
    {
        VWSS_LOG_INFO(("VWS not registered with PPM, cannot execute request"));
        status = VWSS_API_STATUS_CLIENT_NOT_REGISTERED;
    }
    else
    {
        /* TODO: Validate Query Payload for mandatory fields before parsing */
        /* 03. Get request params */
        if (map_index < NELEMENTS(f_ref_request_path_map))
        {
            if (NULL != f_ref_request_path_map[map_index].process_path)
            {
                status =
                    f_ref_request_path_map[map_index].process_path(request_params,
                                                               &ppm_param, &count,map_index, &booking_req_type);
            }
            else if ((SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS == f_ref_request_path_map[map_index].request_type) &&
                (NULL != f_ref_request_path_map[map_index].process_multi_request))
            {
                VWSS_LOG_INFO(("Entering inside for procesing Multi request-----"));
                status =
                    f_ref_request_path_map[map_index].process_multi_request(request_params,
                                                               &ppm_multi_req_params, &request_count,map_index, &booking_req_type);
            }
            else
            {
                /* This request is not yet implemented */
                VWSS_LOG_INFO(("Request not implemented [%s]", request_params->path));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            /* This request is not yet implemented */
            VWSS_LOG_INFO(("Request not implemented [%s]", request_params->path));
            status = VWSS_API_STATUS_NOT_IMPLEMENTED;
        }

        VWSS_LOG_INFO(("booking_req_type:%u operation type:%u request_type:%u",
                                    booking_req_type,
                                    f_ref_request_path_map[map_index].operation_type,
                                    f_ref_request_path_map[map_index].request_type));

        /* Preparing to call PPM_HELPER_Execute */
        sp_request_params_length = sizeof(VWSS_SP_REQUEST_PARAMS);
        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("process_path failed status [0x%x]", status));
        }
        else if((clbk_params = VWS_calloc(1, sizeof(REF_LIB_RESP_CLBK_PARAMS))) == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for clbk_params"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
        }
        else if((sp_request_params = VWS_alloc(sp_request_params_length)) == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for sp_request_params"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
        }
        else if(ERR_IS_NOTOK(memcpy_s(sp_request_params, sp_request_params_length, request_params, sp_request_params_length)))
        {
            VWSS_LOG_ERROR(("sp_request_params memcpy_s error !!!"));
            status = VWSS_API_STATUS_SYS_API_FAILED;
        }
        else if (VWSS_API_STATUS_OK != (status = ParseQueryParams(request_params, clbk_params)))
        {
            VWSS_LOG_ERROR(("ParseQueryParams failed status [0x%x]", status));
        }
        else
        {
            /* Store the request parameters to be used later in response formation */
            clbk_params->request_params = sp_request_params;
            clbk_params->operation_type = f_ref_request_path_map[map_index].operation_type;
            if(booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_TBR_BOOKING ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE||
                booking_req_type == SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE||
                booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_PAUSE ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_RESUME ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_REMINDER ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES ||
                booking_req_type == SP_PPM_REF_REQ_TYPE_DELETE
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                || booking_req_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            )
            {
                 clbk_params->content_identifier = GetcontentIdentifier(count, ppm_param);
                 clbk_params->request_type = booking_req_type;

                 VWSS_LOG_INFO((" booking type content_identifier:%s",clbk_params->content_identifier));
            }
            else
            {
                 clbk_params->request_type = f_ref_request_path_map[map_index].request_type;
            }

            /* Store TBR info which is needed while getting conflict items if PPM throws booking conflict */
            if (booking_req_type == SP_PPM_REF_REQ_TYPE_TBR_BOOKING)
            {
                clbk_params->tbr_info=GetTBRInfo(count, ppm_param);
            }
            ppm_helper_params.operation_type = f_ref_request_path_map[map_index].operation_type;
            ppm_helper_params.ppm_params = ppm_param;
            ppm_helper_params.count = count;
            ppm_helper_params.response_clbk = VWSS_SP_REF_PPMExecuteRespListener;
            ppm_helper_params.tag = clbk_params;
            ppm_helper_params.multi_request_params = ppm_multi_req_params;
            ppm_helper_params.request_count = request_count;

#ifdef FEATURE_VOD_DLD_SUPPORT
            if(SYSTEM_STATUS_IS_OK(IsVodRequest(booking_req_type,request_params, &is_pvr_format)))
            {
                (void)MapRequestType(booking_req_type, &vod_request_params.req_type);
                vod_request_params.ppm_helper_params = ppm_helper_params;

                if(booking_req_type != SP_PPM_REF_REQ_TYPE_BOOKING)
                {
                    if(is_pvr_format == true)
                    {
                        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                                (uint8_t*)f_ref_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,
                                                                (uint8_t*)content_id)))
                        {
                            VWSS_LOG_ERROR(("Unable to extract ContentID from [%s]", request_params->path));
                            status = VWSS_API_STATUS_ERROR;
                        }
                        else if ((OK != CU_GetContentReference((uint8_t*)content_id,
                                            CU_GET_REF_TYPE_PROGRAM_ID,
                                            (void *)&prg_id,
                                            sizeof(prg_id)))||(prg_id == DBP_INVALID_PROGRAM_ID))
                        {
                            VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id "));
                            status = VWSS_API_STATUS_ERROR;
                        }
                        else
                        {
                            /*  Get Download Id from Program Id  */
                            query_par.key_property = EMD_PLANNER_PROP_PROGRAMID;
                            query_par.val.int_value = prg_id;
                            output_par.key_property = EMD_PLANNER_PROP_DOWNLOAD_ID;

                            if(((status = VWSS_SP_REF_VOD_GetDBProp(&query_par, &output_par)) != VWSS_API_STATUS_OK)||(output_par.val.char_value[0] == 0))
                            {
                                VWSS_LOG_ERROR(("ExtractDownloadIDToSessionData VWSS_SP_REF_VOD_GetDBProp failed to get download id"));
                                status = VWSS_API_STATUS_ERROR;
                            }
                            else if(!ERR_IS_OK(strncpy_s((char *)vod_request_params.download_id, VWS_TEMP_STRING_LENGTH_64B,
                                              (const char *)output_par.val.char_value,
                                              strnlen_s((const char *)output_par.val.char_value,VWS_TEMP_STRING_LENGTH_64B))))
                            {
                                VWSS_LOG_ERROR(("strncpy_s failed for download_id"));
                                status = VWSS_API_STATUS_ERROR;
                            }
                        }
                    }
                    else
                    {
                        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                                    (uint8_t*)f_ref_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,
                                                                    (uint8_t*)vod_request_params.download_id)))
                        {
                            VWSS_LOG_ERROR(("Unable to extract dwnldId from [%s]", request_params->path));
                            status = VWSS_API_STATUS_ERROR;
                        }
                    }
                }

                if(VWSS_SP_REF_VOD_ExecuteRequest(&vod_request_params,
                                                                    clbk_params->request_params->user_data,
                                                                    clbk_params->request_params->response_callback) != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_ExecuteRequest failed for req[%d]", booking_req_type));
                    status = VWSS_API_STATUS_ERROR;
                }
                else
                {
                    VWSS_LOG_INFO(("VWSS_SP_REF_VOD_ExecuteRequest success for req[%d]!!" ,booking_req_type));
                    status = VWSS_API_STATUS_OK;
                }
            }
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
            /*TODO: the function will be removed once all the pvr functionality is implemented for hybrid planner*/
            else if(IsRequestForHybridPlanner(booking_req_type, request_params))
            {
                linear_request_params.ppm_param_list = ppm_helper_params;
                linear_request_params.req_type = booking_req_type;

                strcpy_s((char*)linear_request_params.booking_type ,VWS_TEMP_STRING_LENGTH_16B, REF_FIELD_BOOKING_TYPE_EVENT);

                VWSS_SP_REF_Linear_ExecuteRequest(&linear_request_params,
                                            clbk_params->request_params->user_data,
                                            clbk_params->request_params->response_callback);
            }
#endif
            else
#endif
            {
                if((ppm_status = PPM_HELPER_Execute(&ppm_helper_params, &request_handle)) != PPM_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("PPM_HELPER_Execute failed ppm_status[%d]", ppm_status));
                    status = VWSS_API_STATUS_ERROR;
                }
                else
                {
                    VWSS_LOG_INFO(("PPM_HELPER_Execute success!!"));
                    status = VWSS_API_STATUS_OK;
                }
            }
        }

#ifdef FEATURE_VOD_DLD_SUPPORT
         if((!SYSTEM_STATUS_IS_OK(IsVodRequest(booking_req_type, request_params, &is_pvr_format)))
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
             && (!(IsRequestForHybridPlanner(booking_req_type, request_params))
             )
#endif
             )
#endif
        {
            if(NULL != ppm_multi_req_params)
            {
                DestroyPPMRequestParamsEx(ppm_multi_req_params,request_count);
            }
            if (NULL != ppm_param)
            {
                DestroyPPMRequestParams(ppm_param, count);
                ppm_param = NULL;
            }
        }

        if(VWSS_API_STATUS_OK != status)
        {
            VWSS_SAFE_FREE(sp_request_params);
            VWSS_SAFE_FREE(clbk_params);
        }
    }
    return status;
}

static PPM_API_TBR_INFO *GetTBRInfo(uint32_t count, PPM_API_PARAMETER *p_ppm_params)
{
    uint32_t index = 0;
    PPM_API_TBR_INFO *tbr_info=NULL;
    VWSS_LOG_FN_ENTRY();
    for(index = 0; index < count; index++)
    {
        if(p_ppm_params[index].parameter_type == PPM_API_PARAMETER_TYPE_TBR_INFO)
        {
            if (NULL == (tbr_info = VWS_calloc((rsize_t)1,sizeof(PPM_API_TBR_INFO))))
            {
                /* Memory allocation failed */
                VWSS_LOG_ERROR(("Memory alloaction failed"));
                break;
            }
            else
            {
                tbr_info->start_date_time=p_ppm_params[index].params.tbr_info->start_date_time;
                tbr_info->duration=p_ppm_params[index].params.tbr_info->duration;
            }
        }
    }
    return tbr_info;
}

/* @brief : Destroy PPM params */
SYSTEM_STATUS DestroyPPMRequestParams(PPM_API_PARAMETER *ppm_param, uint32_t count)
{
    uint32_t idx = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("DestroyPPMRequestParams"));

    if ((NULL == ppm_param))
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        return status;
    }

    for (idx = 0; idx < count; idx++)
    {
        switch (ppm_param[idx].parameter_type)
        {
            case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
                VWSS_SAFE_FREE(ppm_param[idx].params.content_identifier);
                break;
            case PPM_API_PARAMETER_TYPE_TARGET:
                VWSS_SAFE_FREE(ppm_param[idx].params.target.pString);
                ppm_param[idx].params.target.string_len = 0;
                break;
            case PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES:
            case PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES:
                VWSS_SAFE_FREE(ppm_param[idx].params.lang_codes.pString);
                ppm_param[idx].params.lang_codes.string_len = 0;
                break;
            case PPM_API_PARAMETER_TYPE_TBR_INFO:
                VWSS_SAFE_FREE(ppm_param[idx].params.tbr_info);
                break;
            case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
                VWSS_SAFE_FREE(ppm_param[idx].params.session_config);
                break;
            case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
                VWSS_SAFE_FREE(ppm_param[idx].params.session_control);
                break;
            case PPM_API_PARAMETER_TYPE_MEDIA_INFO:
                VWSS_SAFE_FREE(ppm_param[idx].params.media_info->media_data[0].media_uri->pString);
                VWSS_SAFE_FREE(ppm_param[idx].params.media_info->media_data[0].media_uri);
                VWSS_SAFE_FREE(ppm_param[idx].params.media_info);
                break;
            case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
                if (ppm_param[idx].params.ip_event_info->event_synopsis)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->event_synopsis->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->event_synopsis);
                }
                if (ppm_param[idx].params.ip_event_info->event_name)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->event_name->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->event_name);
                }
                if (ppm_param[idx].params.ip_event_info->url)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->url->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->url);
                }
                if (ppm_param[idx].params.ip_event_info->oecm_url)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->oecm_url->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->oecm_url);
                }
                if (ppm_param[idx].params.ip_event_info->fecm)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->fecm->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->fecm);
                }
                if (ppm_param[idx].params.ip_event_info->asset_id)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->asset_id->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->asset_id);
                }
                if (ppm_param[idx].params.ip_event_info->epg_info_data)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->epg_info_data->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->epg_info_data);
                }
                if (ppm_param[idx].params.ip_event_info->ext_event_info)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->ext_event_info->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->ext_event_info);
                }
                if (ppm_param[idx].params.ip_event_info->download_id)
                {
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->download_id->pString);
                    VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info->download_id);
                }
                VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info);
                break;

            default:
            break;
        }
    }

    VWS_free(ppm_param);

    return status;
}
SYSTEM_STATUS DestroyPPMRequestParamsEx(PPM_API_MULTI_REQUEST_PARAMS *p_ppm_params, uint32_t count)
{
    USHORT indx = 0;

    for (indx = 0; indx < count; indx++)
    {
        if (NULL != (p_ppm_params + indx)) {
            DestroyPPMRequestParams(p_ppm_params[indx].ppm_params,
                p_ppm_params->count);
        }
    }

    VWSS_SAFE_FREE(p_ppm_params);
    p_ppm_params = NULL;
    return VWSS_API_STATUS_OK;
}

/* @brief : Checks if request method is supported by ref lib module or not */
static BOOLEAN CheckMethodSupported(UBYTE * request_method)
{
    BOOLEAN is_supported = FALSE;
    SHORT idx = 0;
    int indicator = 0;

    VWSS_LOG_FN_ENTRY();

    for(idx = 0; idx < NELEMENTS(f_ref_request_path_map); idx++)
    {
        if(EOK == strcmp_s((const char *)f_ref_request_path_map[idx].method,
            MAX_METHOD_LEN , (const char *)request_method, &indicator))
        {
            if (indicator == 0)
            {
                is_supported = TRUE;
                break;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("strcmp_s failed!!"));
        }
    }
    return is_supported;
}

static SYSTEM_STATUS ParseDeleteOption(VWSS_SP_REQUEST_PARAMS *request_params, PPM_API_CANCELLATION_TYPE *cancellation_type)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    char            delete_option[MAX_SEASON_DELETE_OPTION_LENGTH] = {0};
    int             indicator = 0;

    VWSS_DECLARE_FN();

    do
    {
        /*Prevent multiple delete option*/
        if ( request_params->query_length > (DELETE_SEASON_OPTION_LENGTH + MAX_SEASON_DELETE_OPTION_LENGTH))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        /*Parse quary*/
        if (request_params->query_length)
        {
            sscanf((char *)(request_params->query), DELETE_SEASON_OPTION, delete_option);

            if (EOK == strcmp_s(delete_option, MAX_SEASON_DELETE_OPTION_LENGTH, DELETE_SEASON_OPTION_SEASON, &indicator))
            {
                if (indicator == 0)
                {
                    *cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES;
                    break;
                }

            }

            if (EOK == strcmp_s(delete_option, MAX_SEASON_DELETE_OPTION_LENGTH, DELETE_SEASON_OPTION_BOOKINGS, &indicator))
            {
                if (indicator == 0)
                {
                    *cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS;
                    break;
                }
            }

            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;

        }
        else
        {
            /*default delete option*/
            *cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES;
        }

    }while(0);

    VWSS_LOG_INFO(("cancellation type 0x%x status 0x%x", *cancellation_type, status));
    return status;
}
#ifndef FEATURE_VOD_DLD_SUPPORT
static SYSTEM_STATUS GetBookingTypeAndContentInstanceID(
                                VWSS_SP_REQUEST_PARAMS *request_params,
                                SP_PPM_REF_REQUEST_TYPE *req_booking_type,
                                UBYTE *content_instance_id)
{
    UBYTE booking_type[VWS_TEMP_STRING_LENGTH_32B] = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    int safe_ret_val = 0;

    VWSS_LOG_FN_ENTRY();

    if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                   (const char *)request_params->payload)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed. Empty Payload."));
    }
    else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetStringValueFromJSON(
            json_root, (const char *)REF_FIELD_CONTENT_INSTANCE_ID,
            (void *)content_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        VWSS_LOG_ERROR(("contentInstanceId value not passed"));
    }
    else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetStringValueFromJSON(
                            json_root, (const char *)REF_FIELD_BOOKING_TYPE,
                            (void *)booking_type, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("booking type value not passed"));
    }
    else if (ERR_IS_OK(strcmp_s(REF_FIELD_BOOKING_TYPE_VOD,
                        VWS_TEMP_STRING_LENGTH_32B, (const char*)booking_type,
                        &safe_ret_val)) && (!safe_ret_val))
    {
        *req_booking_type = SP_PPM_REF_REQ_TYPE_PDL;
    }
    else
    {
        /* to avoid compiler warning */
    }

    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CheckAndExecutePDLRequest(
                        VWSS_SP_REQUEST_PARAMS *request_params,
                        SP_PPM_REF_REQUEST_TYPE request_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;

    UBYTE content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SP_PPM_REF_REQUEST_TYPE req_booking_type = SP_PPM_REF_REQ_TYPE_INVALID;

    VWSS_LOG_FN_ENTRY();

    /* Proceed further only if request type is Booking */
    if(SP_PPM_REF_REQ_TYPE_BOOKING == request_type)
    {
        if(SYSTEM_STATUS_IS_OK(status =IsBookingTypeManual(request_params)))
        {
            /* If booking type is MANUAL then return with service unavailable status*/
            status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
        }
        else if (status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
        {
            VWSS_LOG_ERROR(("Error while getting booking type "));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetBookingTypeAndContentInstanceID(
                request_params, &req_booking_type, content_instance_id)))
            {
                VWSS_LOG_ERROR(("Error while getting booking type and content instance id: STATUS[0x%x]", status));
            }
            /* If booking type is not PDL then return with service unavailable status. Ex: Standalone event recording*/
            else if((status == VWSS_API_STATUS_OK) && (req_booking_type != SP_PPM_REF_REQ_TYPE_PDL))
            {
                status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
            }
            else if ((req_booking_type == SP_PPM_REF_REQ_TYPE_PDL) && (status = VWSS_SP_REF_ExecutePDLRequest(request_params, content_instance_id)))
            {
                VWSS_LOG_ERROR(("Error from VWSS_SP_REF_ExecutePDLRequest : STATUS[0x%x]", status));
            }
        }
    }

    return status;

}
#endif /* FEATURE_VOD_DLD_SUPPORT end*/

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
static BOOLEAN IsRequestForHybridPlanner(SP_PPM_REF_REQUEST_TYPE  booking_req_type, VWSS_SP_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_hybrid_planner_req = FALSE;
    UBYTE user_booking_type = SP_PPM_REF_REQ_TYPE_INVALID;

    if((booking_req_type == SP_PPM_REF_REQ_TYPE_BOOKING) || (booking_req_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE)||
       (booking_req_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES))
    {
        user_booking_type = GetUserBookingType(request_params);

        if((user_booking_type == SP_PPM_REF_REQ_TYPE_BOOKING) ||
            (user_booking_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE))
        {
            is_hybrid_planner_req = TRUE;
        }
    }
    else if(booking_req_type == SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT)
    {
        is_hybrid_planner_req = TRUE;
    }
    else if((booking_req_type == SP_PPM_REF_REQ_TYPE_DELETE) && IsLinearEvent(request_params))
    {
        is_hybrid_planner_req = TRUE;
    }

    else if(booking_req_type == SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS)
    {
        is_hybrid_planner_req = TRUE;
    }

    VWSS_LOG_INFO(("is_hybrid_planner_req value;%u", is_hybrid_planner_req));

    return is_hybrid_planner_req;
}


/* @brief : extract program id from contentID which is provided in the query param in the delete req on path /agg/library/bookings */
static void ExtractProgramIDFromRequestPath(VWSS_SP_REQUEST_PARAMS* request_params, ULONG*  prg_id)
{
    char  content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {'\0'};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                                              (uint8_t*)DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING,
                                                              PPS_CI_INDICATOR_CHAR,
                                                              (uint8_t*)content_id)))
    {
        VWSS_LOG_ERROR((" VWSS_UTIL_GetTokenUsingIndicator failed "));
    }
    else if (OK != CU_GetContentReference((UBYTE*)content_id,
                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                    (void *)prg_id,
                                    sizeof(*prg_id)))
    {
        VWSS_LOG_INFO(("CU_GetContentReference failed to get prog_id"));
    }
    else
    {
        VWSS_LOG_INFO(("Extracted prog_id from URL:[%d]", *prg_id));
    }
}

/* @brief : find if the content which belongs to the input content id is a vod event or linear event */
static uint32_t IsLinearEvent(VWSS_SP_REQUEST_PARAMS* request_params)
{
    ULONG  prg_id = DBP_INVALID_PROGRAM_ID;
    EMD_PLANNER_PROP            req_property_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_REQUEST content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result       = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    unsigned long is_download_event = 0;

    VWSS_LOG_FN_ENTRY();

    ExtractProgramIDFromRequestPath(request_params, &prg_id);

    /*querying on program id*/
    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = prg_id;

    ppvr_result_prop.integer_value = &is_download_event;

    req_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
    content_request.content_req_prop.num_props = 1U;
    content_request.content_req_prop.prop_id_list = (ULONG *)&req_property_id;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    content_result.content_res_props = &ppvr_result_prop;

    if(DBP_GetContent(&content_request, &content_result) == DP_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("IsLinearEvent DBP_GetContent EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT[Value - [%d]]", is_download_event));
    }

    return !is_download_event;
}


/* @brief : bookingType is provided in the payload fo booking request; bookingtype = "event" means linear booking
             bookingtype = "season" means season booking*/
static UBYTE GetUserBookingType(VWSS_SP_REQUEST_PARAMS *request_params)
{
    UBYTE booking_type[VWS_TEMP_STRING_LENGTH_32B] = {0};
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    int str_operation_ret_status = EOK;
    UBYTE user_booking_type = SP_PPM_REF_REQ_TYPE_INVALID;

    VWSS_DECLARE_FN();

    if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                              (const char *)request_params->payload)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed. Empty Payload."));
    }
    else if (VWSS_API_STATUS_OK != (VWSS_UTIL_GetStringValueFromJSON(
                                       json_root, (const char *)REF_FIELD_BOOKING_TYPE,
                                       (void *)booking_type,(rsize_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("booking type value not passed"));
    }
    else if(ERR_IS_OK(strcmp_s((const char*)booking_type,(rsize_t) MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_EVENT, &str_operation_ret_status))
            && !(str_operation_ret_status))
    {
        user_booking_type = SP_PPM_REF_REQ_TYPE_BOOKING;
        VWSS_LOG_INFO(("IsBookingTypeLinear: booking type is linear event "));
    }
    else if(ERR_IS_OK(strcmp_s((const char*)booking_type,(rsize_t) MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_SEASON, &str_operation_ret_status))
            && !(str_operation_ret_status))
    {
        user_booking_type = SP_PPM_REF_REQ_TYPE_POST_RECURRENCE;
        VWSS_LOG_INFO(("IsBookingTypeLinear: booking type is season "));
    }
    else
    {
        VWSS_LOG_ERROR(("IsBookingTypeLinear failed because booking type passed other than event"));
    }

    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);

    return user_booking_type;
}

#endif /*ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD end */

static SYSTEM_STATUS IsBookingTypeVodDownload(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    UBYTE booking_type[VWS_TEMP_STRING_LENGTH_32B] = {0};
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                              (const char *)request_params->payload)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed. Empty Payload."));
    }
    else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetStringValueFromJSON(
                                       json_root, (const char *)REF_FIELD_BOOKING_TYPE,
                                       (void *)booking_type,(rsize_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("booking type value not passed"));
    }
    else if(ERR_IS_OK(strcmp_s((const char*)booking_type,(rsize_t) MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_VOD, &str_operation_ret_status))
            && !(str_operation_ret_status))
    {
        VWSS_LOG_INFO(("IsBookingTypeVodDownload: booking type is VOD "));
    }
    else
    {
        VWSS_LOG_ERROR(("IsBookingTypeVodDownload failed because booking type passed other than vod"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

     /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    return status;
}


static SYSTEM_STATUS IsBookingTypeManual(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    UBYTE booking_type[VWS_TEMP_STRING_LENGTH_32B] = {0};
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                              (const char *)request_params->payload)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed. Empty Payload."));
    }
    else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetStringValueFromJSON(
                                       json_root, (const char *)REF_FIELD_BOOKING_TYPE,
                                       (void *)booking_type,(rsize_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("booking type value not passed"));
    }
    else if(ERR_IS_OK(strcmp_s((const char*)booking_type,(rsize_t) MAX_BOOKING_TYPE_STR_LEN, (const char *)REF_FIELD_BOOKING_TYPE_MANUAL, &str_operation_ret_status))
            && !(str_operation_ret_status))
    {
        VWSS_LOG_INFO(("IsBookingTypeManual: booking type is Manual for TBR bookings "));
    }
    else
    {
        VWSS_LOG_ERROR(("IsBookingTypeManual failed because booking type passed other than manual"));
        status = VWSS_API_STATUS_BOOKING_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);

     /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    return status;
}


static SYSTEM_STATUS ParseQueryParams(VWSS_SP_REQUEST_PARAMS *request_params,
    REF_LIB_RESP_CLBK_PARAMS *clbk_params)
{
    uint16_t query_offset = 0U;
    uint16_t param_name_len  = 0U;
    uint16_t param_value_len = 0U;
    const uint8_t *param_name = NULL;
    const uint8_t *param_value = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int indicator = 0;

    if (NULL != request_params->query && 0 != request_params->query_length)
    {
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query, request_params->query_length,
                &query_offset, &param_name, &param_name_len, &param_value, &param_value_len);

            if ((!param_name) || (!param_name_len) || (!param_value) || (!param_value_len))
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            if (REF_IS_PARAM_PRESENT(param_name, QUERY_PARAM_CONFLICT_RESPONSE_TYPE,
                                                                param_name_len, indicator))
            {
                status = GetConflictResponseType(param_value,
                                                 param_value_len, &clbk_params->conflict_response_type);
            }

        } while ((query_offset + 1) < request_params->query_length);
    }
    return status;
}

static SYSTEM_STATUS GetConflictResponseType(
                                            const uint8_t *response_type, uint16_t length,
                                            SP_REF_CONFLICT_RESPONSE_TYPE *conflict_response_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int indicator = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {

        if(REF_IS_PARAM_PRESENT(response_type,
            (const char *)CONFLICT_RESPONSE_TYPE_CONTENT, length, indicator))
        {
            *conflict_response_type = SP_REF_CONFLICT_RESPONSE_TYPE_CONTENT;
            break;
        }
        else if(REF_IS_PARAM_PRESENT(response_type,
            (const char *)CONFLICT_RESPONSE_TYPE_BOOKINGS, length, indicator))
        {
            *conflict_response_type = SP_REF_CONFLICT_RESPONSE_TYPE_BOOKINGS;
            break;
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    } while (0);

    VWSS_LOG_INFO(("conflict response type  = [%d]",*conflict_response_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapREFUpdateRequestParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index,
                                SP_PPM_REF_REQUEST_TYPE        *booking_req_type)
{
    DPA_JSON_REF_PLANNER_INFO planner_info = {0};
    UBYTE                     temp_bool_value[VWS_TEMP_STRING_LENGTH_8B] = {0};
    CU_CONTENT_TYPE           content_type = CU_CONTENT_TYPE_INVALID;
    uint32_t                  count = 0;
    int                       str_operation_ret_status = EOK;
    STATUS                    cu_status = ERROR;
    SYSTEM_STATUS             status = VWSS_API_STATUS_ERROR;
    PPM_API_PARAMETER        *ppm_params = NULL;
    uint8_t                  *content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    USHORT                    encoded_content_id_length = 0;
    SYSTEMUTIL_CTX_Context    sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item      json_root = NULL;
#ifdef ENABLE_SYNC_AND_GO
    uint32_t                  queue_pos = 0;
#endif
    ULONG                     request_params_mask = 0x0;
    REF_LIB_PPM_PARAMS_LIST   ppm_param_list = {0};
    int                       scan_result = 0;
    ULONG                     prg_id = DBP_INVALID_PROGRAM_ID;

    VWSS_LOG_FN_ENTRY();

    do
    {
        ppm_params = (PPM_API_PARAMETER *)VWS_alloc(MAX_CANCELLATION_PARAMS * sizeof(PPM_API_PARAMETER));

        if ((content_id == NULL) || (NULL == ppm_params))
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator(
            request_params->path, (uint8_t*)f_ref_request_path_map[map_index].path_str,
            PPS_CI_INDICATOR_CHAR, content_id)))
        {
            VWSS_LOG_ERROR(("BAD CI for the request "));
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        if (f_ref_request_path_map[map_index].request_type
                                == SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS)
        {
            encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
            *booking_req_type = SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS;
#endif /* ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD */

            if ( OK != CU_GetContentType((UBYTE *)content_id,&content_type))
            {
                VWSS_LOG_ERROR(("CU_GetContentType Failed"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            /* if content type is not group, verify if Content id belongs to season */
            else if (content_type != CU_CONTENT_TYPE_GROUP)
            {
                if (OK != (cu_status = CU_GetContentReference((UBYTE*)content_id,
                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                    (void *)&planner_info.prg_id,
                                    sizeof(planner_info.prg_id))))
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                    /*not a valid content id*/
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                else if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                else if (!planner_info.content_available)
                {
                    VWSS_LOG_INFO(("PrgId doesnt exist in planner db "));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
#ifdef ALIGN_WITH_OVP
                /* for IVP projects series deletion should delete explicit episodes also so validating series id */
                else if (!planner_info.series_id)
#else
                /* for EVO projects series deletion should not delete explicit episodes, so validating signup handle */
                else if (!planner_info.signup_handle)
#endif
                {
                    VWSS_LOG_INFO(("PrgId belongs to standalone event "));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
            }

            /* Parse query params */
            if(!(request_params->query && request_params->query_length > 1))
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_LOG_ERROR(("query item is expected "));
                break;
            }
            else if( 1 != (sscanf((char *)request_params->query,
                    DELETE_RECORD_RETAIN_BOOKINGS_FILTER"=%s",(char *)&temp_bool_value)))
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_LOG_ERROR(("query item deleteRecordings is expected "));
                break;
            }
            else if(ERR_IS_OK(strcmp_s(REF_BOOL_VALUE_FALSE, VWS_TEMP_STRING_LENGTH_8B,
                (const char *)temp_bool_value,
                &str_operation_ret_status)) && !str_operation_ret_status)
            {
                /* no action required */
                status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
                VWSS_LOG_INFO(("No action required for delete recordings FALSE "));
                break;
            }
            else if(ERR_IS_OK(strcmp_s(REF_BOOL_VALUE_TRUE, VWS_TEMP_STRING_LENGTH_8B,
                (const char *)temp_bool_value,
                &str_operation_ret_status)) && !str_operation_ret_status)
            {
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
#ifdef ALIGN_WITH_OVP
                /* for IVP projects series deletion should delete explicit episodes also */
                ppm_params[count].params.cancellation_type
                    = PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES;
#else
                ppm_params[count].params.cancellation_type
                    = PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE;
#endif
                count++;
            }
            else
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_LOG_ERROR(("deleteRecordings value[%s] is wrong ",temp_bool_value));
                break;
            }
        }
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES)
        {
            *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES;
            encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);

            if ( OK != CU_GetContentType((UBYTE *)content_id,&content_type))
            {
                VWSS_LOG_ERROR(("CU_GetContentType Failed"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            /* if content type is not group, verify if Content id belongs to season */
            else if (content_type != CU_CONTENT_TYPE_GROUP)
            {
                if (OK != (cu_status = CU_GetContentReference((UBYTE*)content_id,
                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                    (void *)&planner_info.prg_id,
                                    sizeof(planner_info.prg_id))))
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                    /*not a valid content id*/
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                else if((!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                else if (!planner_info.content_available)
                {
                    VWSS_LOG_INFO(("PrgId doesnt exist in planner db "));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
            }

            json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                   (const char *)request_params->payload);

            /*Booking properties to update is mandatory in payload*/
            if (NULL == json_root)
            {
                VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }

            /* 03. Parse Json */
            ppm_param_list.ppm_param = ppm_params;
            ppm_param_list.param_count = &count;
            ppm_param_list.request_params_mask = &request_params_mask;
            ppm_param_list.map_index = map_index;
            status = StartJSONParse(request_params, json_root, &ppm_param_list, booking_req_type);
            count = *(ppm_param_list.param_count);

            /* Destroy JSON items */
            SYSTEMUTIL_JSON_Item_Delete(json_root);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }

#ifdef ENABLE_SYNC_AND_GO
        else if (f_ref_request_path_map[map_index].request_type
                                == SP_PPM_REF_REQ_TYPE_UPDATE_QUEUE_POSITION)
        {
            /* 01. Parse payload buffer to JSON */
            json_root =
                VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                   (const char *)request_params->payload);

            /*queuePosition is mandatory in payload*/
            if (NULL == json_root)
            {
                VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }

            if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetItemValueFromJSON(
                    json_root, (const char *)REF_FIELD_TRANSCOE_QUEUE_POSITION,
                    (void *)&queue_pos)))
            {
                VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Error in reading queuePosition from payload.."));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
            ppm_params[count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
            count++;

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE;
            ppm_params[count].params.queue_pos = queue_pos;
            count++;

            /* Destroy JSON items */
            SYSTEMUTIL_JSON_Item_Delete(json_root);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }
#endif
        else if (f_ref_request_path_map[map_index].request_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER)
        {
            *booking_req_type = SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER;
            VWSS_LOG_INFO(("f_ref_request_path_map[map_index].request_type = SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER\n"));
            if ((request_params->query_length) || \
                   ( (UPDATE_AGG_LIB_REMINDER_REQUEST_PATH_STRING_LENGTH + MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) < \
                    strnlen_s((const char *)request_params->path, request_params->path_length)))
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            scan_result = sscanf((char *)(request_params->path), UPDATE_REMINDER_REQUEST_PATH, content_id);
            if (scan_result != 1)
            {
                status = VWSS_API_STATUS_URI_UNAVAILABLE;
                VWSS_LOG_ERROR(("Unable to read content id [%s]",content_id));
                break;
            }
            else
            {
                encoded_content_id_length = strnlen_s((const char *)content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                VWSS_UTIL_UnescapeString((UBYTE *)content_id, &encoded_content_id_length);
                if (OK != CU_GetContentReference((UBYTE*)content_id,
                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                (void *)&prg_id,
                                                sizeof(prg_id)))
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                planner_info.prg_id = prg_id;
                if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentDVRSystemMode()) &&
                    (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Reminder_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Reminder_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                else if ((DVR_SYSTEM_MODE_PVR == DBP_GetCurrentDVRSystemMode()) &&
                    (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfoForValidation(&planner_info))))
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfoForValidation Failed"));
                    status= VWSS_API_STATUS_DP_ERROR;
                    break;
                }
                if(!planner_info.content_available)
                {
                    VWSS_LOG_INFO(("VWSS_API_STATUS_CONTENT_NOT_FOUND\n"));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
                status = ParseReminderState(request_params, map_index);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSS_LOG_ERROR(("ParseReminderState Failed status[0xx%X]\n", status));
                    break;
                }
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED;
                ppm_params[count].params.is_reminder_accepted = TRUE;
                count++;
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
                ppm_params[count].params.is_autotune = TRUE;
                count++;
                status = VWSS_API_STATUS_OK;
            }
        }
        else
        {
            status = VWSS_API_STATUS_NOT_IMPLEMENTED;
            VWSS_LOG_ERROR(("May be some new requests, not Implemented yet"));
            break;
        }

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[count].params.content_identifier = content_id;
        count++;
        content_id = NULL;

        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;
    } while (false);

    /* In case if param mapping fails, destroy the params */
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_SAFE_FREE(content_id);
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_LOG_INFO(("PPM params population status = [%d]",status));
    return status;
}

/* @brief : Parse JSON payload, and form PPM request params */
static SYSTEM_STATUS ParseReminderState(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                uint32_t                        map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    PPM_API_PARAMETER *ppm_params = NULL;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* 01. Parse payload buffer to JSON */
        json_root =
            VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)request_params->payload);
        if (NULL == json_root)
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Payload is empty.."));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (f_ref_request_path_map[map_index].request_type ==
                                SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER)
        {
            if(VWSS_API_STATUS_OK != (status = ValidatReminderState(json_root)))
            {
                VWSS_LOG_ERROR(("ValidatReminderState Failed!!!"));
                break;
            }
        }

        status = VWSS_API_STATUS_OK;
    } while (false);

    /* Destroy JSON items */
    if (NULL != json_root)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
    }

    if (sysutil_ctx != NULL)
    {
        VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    }
    VWSS_LOG_INFO(("Parsing Reminder status = [%d]", status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}
