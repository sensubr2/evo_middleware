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
*  File Name           : vwss_sp_pps.c
*  Author              : vamsi krishna U
*  Originated          : 29-Oct-2013
*
*  Description         : This file provides the interfaces required by the
*                           clients to interact with the service provider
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

/* VWSS includes */
#include "vws_json.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_util.h"
#include "vwss_common.h"

#include "vwss_sp.h"
#include "vwss_sp_pps.h"
#include "vwss_sp_util.h"
#ifdef ENABLE_SYNC_AND_GO
#include "vwss_transcoder.h"
#endif
/* Inter module includes */
#include "apippm.h"
#include "ppm_helper.h"
#include "content_util.h"
#include "xtvcontrol.h"

#include "dpp_event_api.h"
#ifdef ENABLE_RCE_SUPPORT
#include "dp_api.h"
#include "dpa_json.h"
#include "ceb_api.h"
#endif

/* Max PPM Booking params */
#define MAX_BOOKING_PARAMS              (15)
#define MAX_ADD_BOOKMARK_PARAMS          (4)
#define MAX_DELETE_BOOKMARK_PARAMS       (2)
#define MAX_CANCELLATION_PARAMS          (4)
#define ADD_TRANSCODE_BOOK_PARAMS        (5)

/*PPS Catalog Management Control Types*/
#define PPS_CONTROL_TYPE_STOP           "stop"
#define PPS_CONTROL_TYPE_PAUSE          "pause"
#define PPS_CONTROL_TYPE_CONTINUE       "continue"

#define PPS_REQ_ELEM_PDL                "contentId"             /* Identifier for PDL booking           */
#define PPS_REQ_ELEM_TBR                "dvbChannel"            /* Identifier for TBR booking           */
#define PPS_REQ_ELEM_CHNL               "channel"               /* Channel object for TBR booking       */

#ifdef ENABLE_RCE_SUPPORT
#define ADD_BOOKMARK_REQUEST_PATH_STRING     "?/bookmarks"
#endif

#ifndef NELEMENTS
#define NELEMENTS(array)                ((sizeof(array)/sizeof(array[0])))
#endif

#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)
#define SECS_2MILLISECS(s)              ((s) * 1000U)


/***************Static functions*****************************/
static SYSTEM_STATUS ExecuteRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/* @brief : Post HTTP response */
static void PPSHttpResponse(    VWSS_SP_REQUEST_PARAMS         *sp_req_params,
                                uint16_t                        http_status_code,
                                char                           *respBuffer,
                                char                           *additionalHeader);

/* brief : PPM response listener */
static PPM_API_STATUS PPMExecuteResponseListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

static SYSTEM_STATUS StartJSONParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                PPM_API_PARAMETER              *ppm_params,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseEventStartTimeChannelDetails(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseCheckConflicts(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParsePVR(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseLock(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseKeep(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseRecurrence(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseStartTime(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseContentId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseContentInstanceDelivery(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseContentMetadata(
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param);

static SYSTEM_STATUS ParseEvent(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseDVBChannel(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseTitle(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseLastPosition(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ParseTranscodeProfile(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseAudioLang(const UBYTE *param_value,
                                    USHORT param_value_len,
                                    UBYTE **audio_lang,
                                    uint32_t *string_len,
                                    UBYTE *delimiter);
#endif

static SYSTEM_STATUS ParseMetadata(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS StartBookingMetaDataParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                PPM_API_PARAMETER              *ppm_params,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseMDEvemtInfo(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

static SYSTEM_STATUS ParseMedia(
                            VWSS_SP_REQUEST_PARAMS          *requesst_params,
                            SYSTEMUTIL_JSON_Item             root,
                            PPM_API_PARAMETER               *ppm_param,
                            uint32_t                        *param_count);

/* @brief : Destroy PPM params */
static SYSTEM_STATUS DestroyPPMRequestParams(
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                        count);

/* @brief : Get index of request in f_request_path_map table */
static SYSTEM_STATUS GetRequestMapIndex(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                uint32_t                       *map_index);

/* @brief : Parse JSON payload, and form PPM request params */
static SYSTEM_STATUS MapJSONPayloadParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index);

/* @brief : Parse PPS Management query and form PPM request params */
static SYSTEM_STATUS MapPPSCancellationParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index);

static SYSTEM_STATUS MapPPSGetParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index);

#ifdef ENABLE_RCE_SUPPORT

/* @brief Parse the position field for add-bookmark operation. */
static SYSTEM_STATUS ParsePosition (
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

/* @brief: Process Delete Bookmark Req */
static SYSTEM_STATUS ProcessDeleteBookmarkReq (VWSS_SP_REQUEST_PARAMS         *request_params,
                                               PPM_API_PARAMETER             **p_ppm_params,
                                               uint32_t                       *num_params,
                                               uint32_t                        map_index);

/* @brief: Parse Json Payload and form PPM Bookmark-Add request */
static SYSTEM_STATUS MapJsonPayloadAddBookmarkParams (VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index);

/* @brief : Destroy PPM params */
static SYSTEM_STATUS DestroyBookmarkRequestParam(
                                PPM_API_BOOKMARK_OPERATION_INFO           *p_bookmark_info);
#endif /* ENABLE_RCE_SUPPORT */

static SYSTEM_STATUS MapJsonPayloadUpdateParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index);

static void AddErrorMsgToJsonResp(UBYTE *code,UBYTE *error_msg, char *json_resp);

static SYSTEM_STATUS FillDefaultPDLBookingParams(PPM_API_PARAMETER *ppm_params,
                                                 uint32_t *count);

static SYSTEM_STATUS FillTranscodeBookingParams(
                            VWSS_SP_REQUEST_PARAMS *request_params,
                            uint32_t map_index,
                            PPM_API_PARAMETER *ppm_params,
                            uint32_t *count);

static SYSTEM_STATUS FormPPMApiString(PPM_API_STRING **ppm_string, UBYTE *input_string);

static SYSTEM_STATUS ParseQueryString(VWSS_SP_REQUEST_PARAMS      *request_params,
                                      PPM_API_PARAMETER           *ppm_params,
                                      uint32_t                    *num_params,
                                      uint32_t                    map_index);

typedef SYSTEM_STATUS (* vwss_request_path_parse_t)(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                       map_index);

/* Adding request params for payload parsing because intreperation of payload members may vary with query */
typedef SYSTEM_STATUS (* vwss_json_payload_parse_t)(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count);

typedef struct {
    char                               *path_str;               /* pps request path excluding "/pps/households/<num>/"  */
    char                               *method;                 /* HTTP request, POST/ PUT/ DELETE                      */
    PPM_API_REQUEST_OPERATION_TYPE      operation_type;         /* PPM operation type ADD / UPDATE / CANCEL             */
    SP_PPM_REQUEST_TYPE                 request_type;           /* Internal request type                                */
    vwss_request_path_parse_t           process_path;           /* Request param map function                           */
} VWSS_SP_REQUEST_PATH_MAP;

typedef struct {
    char                               *key;                    /* JSON param key               */
    vwss_json_payload_parse_t           set_payload_values;     /* JSON param map function      */
} VWSS_SP_JSON_PAYLOAD_MAP;

static const VWSS_SP_JSON_PAYLOAD_MAP f_json_payload_map[] = {
    { "dvbEvent",                   ParseEvent},
    { "scheduleInstanceId",         ParseEvent},
    { "eventStartTime",             ParseEventStartTimeChannelDetails}, /* Parsing eventStartTime and eventChannel both are handled in this function*/
    { "checkConflicts",             ParseCheckConflicts},
    { "pvr",                        ParsePVR},
    { "keep",                       ParseKeep},        /* keep and lock both are equivalent for evolution */
    { "lock",                       ParseLock},
    { "recurrence",                 ParseRecurrence},
    { "startTime",                  ParseStartTime},
    { "endTime",                    NULL},
    { "contentId",                  ParseContentId},    /* Required for PDL booking*/
    { "contentInstanceDelivery",    ParseContentInstanceDelivery}, /* Required for PDL booking which contains mandatory param download uri*/
    { "channel",                    NULL},              /* Required for TBR, handle in future iterations */
    { "dvbChannel",                 ParseDVBChannel},     /* Required for TBR, handle in future iterations */
    { "title",                      ParseTitle},
    { "priority",                   NULL},              /* Required for TBR, handle in future iterations */
    { "lastPosition",               ParseLastPosition},  /* Parse last viewed position */
#ifdef ENABLE_RCE_SUPPORT
    /*{ "uri",                        NULL},               Optional parameter for Bookmark request; will be parsed along with "position" */
    /*{ "annotation",                 NULL},               Optional parameter for Bookmark request; will be parsed along with "position" */
    { "position",                   ParsePosition},     /* Mandatory parameter for Bookmark request */
#endif
#ifdef ENABLE_SYNC_AND_GO
    { "transcodeProfile",           ParseTranscodeProfile}, /*Parsing of transcodeprofile string handled in this function*/
#endif
    { "metadata",                   ParseMetadata}
/*
     <! NOT SUPPORTED IN "E V O L U T I O N" !>
    "startGuardTime"
    "endGuardTime"
    "autoDeleteDays"
    "recordingsToKeep"
    "linkEpisodeType"
    "linkChannelType"
    "user"
*/
};

static const VWSS_SP_JSON_PAYLOAD_MAP f_json_metadata_map[] = {
    { "eventInfo",                  ParseMDEvemtInfo}
};

/* Request path map table to map request path to a PPM opeartion and parse it's params */
static VWSS_SP_REQUEST_PATH_MAP f_request_path_map[] = {
/*HTTP_REQ_POST - Method Type- START*/
    /* record booking */
    {ADD_BOOKING_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_ADD,     SP_PPM_REQ_TYPE_BOOKING, MapJSONPayloadParams},
    /* reminder booking */
    {ADD_REMINDER_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_ADD,     SP_PPM_REQ_TYPE_REMINDER, MapJSONPayloadParams},
    /* Transcode booking */
    {ADD_TRANSCODE_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_ADD, SP_PPM_REQ_TYPE_TRANSCODE_BOOKING, MapJSONPayloadParams},
    /* cancellation */
    {CANCEL_BOOKING_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_CANCEL,  SP_PPM_REQ_TYPE_CTLG_MANAGEMENT, MapPPSCancellationParams},
    {UPDATE_RECURRENCE_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_UPDATE, SP_PPM_REQ_TYPE_POST_RECURRENCE, MapJsonPayloadUpdateParams},
#ifdef ENABLE_RCE_SUPPORT
    {ADD_BOOKMARK_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_UPDATE, SP_PPM_REQ_TYPE_ADD_BOOKMARK, MapJsonPayloadAddBookmarkParams},
#endif
/*HTTP_REQ_POST - Method Type - END*/

/*HTTP_REQ_PUT- Method Type - START*/
    /* cancel series, change to record - do we support this in evolotion ? */
    /* TODO: Add the below two path strings as defines */
    {"catalog/?/recurrence/keep",
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS, NULL},
    {"catalog/?/recurrence/lock",
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS, NULL},
    /* update keep property */
    {UPDATE_KEEP_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_UPDATE,  SP_PPM_REQ_TYPE_CTLG_KEEP, MapJsonPayloadUpdateParams},
    /* update keep property */
    {UPDATE_LOCK_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_UPDATE,  SP_PPM_REQ_TYPE_CTLG_LOCK, MapJsonPayloadUpdateParams},
    /* update last viewed position */
    {UPDATE_LASTVIEWED_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_UPDATE,  SP_PPM_REQ_TYPE_CTLG_VWD_LASTPOSITION, MapJsonPayloadUpdateParams},
    {UPDATE_LASTPLAY_REQUEST_PATH_STRING,
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_UPDATE,  SP_PPM_REQ_TYPE_CTLG_VWD_LASTPLAY, NULL},
    {UPDATE_TRANSCODE_QUEUE_POS_PATH_STRING,
        HTTP_REQ_PUT,       PPM_API_REQUEST_OPERATION_TYPE_UPDATE,  SP_PPM_REQ_TYPE_UPDATE_QUEUE_POSITION, MapJsonPayloadUpdateParams},
/*HTTP_REQ_PUT- Method Type - END*/

/*HTTP_REQ_DELETE - Method Type - START*/
    /* retain series, cancel recordings - do we support this in evolotion ? */
    {DELETE_RECURRENCE_RECORDINGS_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS, MapPPSCancellationParams},
    /* cancel series retain recordings */
    {DELETE_RECURRENCE_BOOKINGS_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS, MapPPSCancellationParams},
    {DELETE_RECURRENCE_EPISODES_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_RECURRENCE_EPISODES, MapPPSCancellationParams},
    {DELETE_INDIVIDUAL_TRANSCODE_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,      PPM_API_REQUEST_OPERATION_TYPE_CANCEL,     SP_PPM_REQ_TYPE_DELETE_TRANSCODE_ITEM, MapPPSCancellationParams},
    {DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,      PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM, MapPPSCancellationParams},
    {UPDATE_RECURRENCE_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_UPDATE, SP_PPM_REQ_TYPE_DELETE_RECURRENCE, MapJsonPayloadUpdateParams},
#ifdef ENABLE_RCE_SUPPORT
        {DELETE_BOOKMARK_REQUEST_PATH_STRING,
            HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_UPDATE, SP_PPM_REQ_TYPE_REMOVE_BOOKMARK, ProcessDeleteBookmarkReq},
#endif
    {DELETE_CATALOG_REQUEST_PATH_STRING,
        HTTP_REQ_DELETE,    PPM_API_REQUEST_OPERATION_TYPE_CANCEL, SP_PPM_REQ_TYPE_DELETE, MapPPSCancellationParams},
    {PPS_REQ_PVRS_INFO,
        HTTP_REQ_GET,       PPM_API_REQUEST_OPERATION_TYPE_FETCH, SP_PPM_REQ_TYPE_GET_ALL_PVR_DISK_INFO, MapPPSGetParams},
    {PPS_REQ_PVR_INFO_WITH_DEVICE_ID,
        HTTP_REQ_GET,       PPM_API_REQUEST_OPERATION_TYPE_FETCH, SP_PPM_REQ_TYPE_GET_DISK_INFO, MapPPSGetParams},
    {ADD_PDL_BOOKING_REQUEST_PATH_STRING,
        HTTP_REQ_POST,      PPM_API_REQUEST_OPERATION_TYPE_ADD,     SP_PPM_REQ_TYPE_PDL_BOOKING, MapJSONPayloadParams},

/*HTTP_REQ_DELETE - Method Type - END*/

/*
    These will not be supported for "E V O L U T I O N"
    {"catalog//startGuardTime",},
    {"catalog//endGuardTime",},
    {"catalog//autoDeleteDays",},
    {"catalog//recurrence/startGuardTime",},
    {"catalog//recurrence/endGuardTime",},
    {"catalog//recurrence/autoDeleteDays",},
*/
};

/******************************************************************************
 *  Function Name : VWSS_SP_PPS_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_PPS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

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

    if (!SYSTEM_STATUS_IS_OK(status = ExecuteRequest(request_params)))
    {
        char *resp_text = "";       /* Response text cannot be null, it will lead to crash */

        VWSS_LOG_FATAL(("ExecuteRequest Failed. status[%d]\n", status));

        PPSHttpResponse(request_params, VWSS_SP_HTTP_CODE_500, resp_text, NULL);
        request_params = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseDVBChannel(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint8_t *content_identifier = NULL;

    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)src_str))
    {
        VWSS_LOG_ERROR(("dvbChannel value not passed"));
    }
    else
    {
        content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (content_identifier == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
            return VWSS_API_STATUS_ERROR;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetServiceContentIdentifer((const uint8_t *)src_str,
                                       content_identifier))
        {
            VWSS_LOG_ERROR(("Failed to GetServiceContentIdentifer"));
            parse_status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            ppm_param->params.content_identifier = content_identifier;
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            (*param_count)++;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseEvent(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint8_t *content_identifier = NULL;

    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)src_str))
    {
        VWSS_LOG_ERROR(("dvbEvent/scheduleInstanceId value not passed"));
    }
    else
    {
        content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (content_identifier == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
            return VWSS_API_STATUS_ERROR;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetEventContentIdentifer((const uint8_t *)src_str,
                                       content_identifier))
        {
            VWSS_LOG_ERROR(("Failed to GetEventContentIdentifer"));
            parse_status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            ppm_param->params.content_identifier = content_identifier;
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            (*param_count)++;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseEventStartTimeChannelDetails(
                            VWSS_SP_REQUEST_PARAMS         *request_params,
                            SYSTEMUTIL_JSON_Item            root,
                            char                           *key,
                            PPM_API_PARAMETER              *ppm_param,
                            uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char start_time_str[MAX_STRING_LENG] = {0};
    char event_channel_str[MAX_STRING_LENG] = {0};
    LOCATOR locator = {0};
    uint32_t start_date_time = 0;
    USHORT event_id = 0;
    uint8_t dvb_uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint8_t *content_identifier = NULL;

    VWSS_LOG_FN_ENTRY();

    do {
        /* 01. Read eventStartTime */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                     (const char *)key,
                                     (void *)start_time_str))
        {
            VWSS_LOG_ERROR(("eventStartTime param not found"));
            break;
        }

        /* 02. Read Event Channel */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                     "eventChannel",
                                     (void *)event_channel_str))
        {
            VWSS_LOG_ERROR(("Mandatory PARAM \"eventChannel\" is not passed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        start_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)start_time_str);
        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        if ( VWSS_API_STATUS_OK != VWSS_UTIL_GetLocatorFromDVBUrl((UBYTE *)event_channel_str, &locator))
        {
            VWSS_LOG_ERROR(("Unable to get service locator from dvb uri"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(DPPEvent_API_GetEventIDFromStartTimeServRef(locator.loc.srv_ref, start_date_time, &event_id)))
        {
            VWSS_LOG_ERROR(("DPPEvent_API_GetEventIDFromStartTimeServRef: Failed to get eventID"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        snprintf((char *)dvb_uri, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, "%s%c%hx",
                              event_channel_str, DVB_SEPARATOR, event_id);

        content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (NULL == content_identifier)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for Content Identifier bytes = [%d]",
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetEventContentIdentifer((const uint8_t *)dvb_uri,
                                       content_identifier))
        {
            VWSS_LOG_ERROR(("Failed to GetEventContentIdentifer"));
            parse_status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            ppm_param->params.content_identifier = content_identifier;
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            (*param_count)++;
        }

    } while (false);

    VWSS_LOG_INFO(("parse status = [%d]", parse_status));

    return parse_status;
}

static SYSTEM_STATUS ParseCheckConflicts(
                                    VWSS_SP_REQUEST_PARAMS         *request_params,
                                    SYSTEMUTIL_JSON_Item            root,
                                    char                           *key,
                                    PPM_API_PARAMETER              *ppm_param,
                                    uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char conflict[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)conflict))
    {
        VWSS_LOG_INFO(("conflict = [%s]", conflict));

        ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;

        if (!strncmp(conflict, "NONE", strlen("NONE")))
        {
            ppm_param->params.ignore_conflict = true;
            (*param_count)++;
        }
        else if (!strncmp(conflict, "MANUAL", strlen("MANUAL")))
        {
            ppm_param->params.ignore_conflict = false;
            (*param_count)++;
        }
        else if ( (!strncmp(conflict, "AUTOMATIC", strlen("AUTOMATIC"))) ||
                    (!strncmp(conflict, "AUTOMATIC/GUARANTEED", strlen("AUTOMATIC/GUARANTEED"))) ||
                    (!strncmp(conflict, "AUTOMATIC/REBOOK", strlen("AUTOMATIC/REBOOK"))) )
        {
            VWSS_LOG_ERROR(("conflict flag[%s] not supported !!!!", conflict));
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_START;
            parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid conflict flag [%s] value !!!!", conflict));
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_START;
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("checkConflict param not found !!!!!"));
    }

    return parse_status;
}

static SYSTEM_STATUS ParsePVR(
                            VWSS_SP_REQUEST_PARAMS         *request_params,
                            SYSTEMUTIL_JSON_Item            root,
                            char                           *key,
                            PPM_API_PARAMETER              *ppm_param,
                            uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char target[MAX_STRING_LENG] = {0};
    uint32_t length = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)target))
    {
        length = strlen(target);
        if (length > 0)
        {
            if (NULL !=
                (ppm_param->params.target.pString = VWSS_UTIL_Clone(target, length)))
            {
                ppm_param->params.target.string_len = length;
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_TARGET;
                (*param_count)++;
            }
        }
    }
    else
    {
        VWSS_LOG_INFO(("pvr param not found !!!!!"));
    }

    return parse_status;
}

static SYSTEM_STATUS ParseLock(
                            VWSS_SP_REQUEST_PARAMS         *request_params,
                            SYSTEMUTIL_JSON_Item            root,
                            char                           *key,
                            PPM_API_PARAMETER              *ppm_param,
                            uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint8_t lock_status = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)&lock_status))
    {
        ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
        ppm_param->params.lock = lock_status;
        (*param_count)++;
    }
    else
    {
        VWSS_LOG_INFO(("lock param not found !!!!!"));
    }

    return parse_status;
}

static SYSTEM_STATUS ParseKeep(
                            VWSS_SP_REQUEST_PARAMS         *request_params,
                            SYSTEMUTIL_JSON_Item            root,
                            char                           *key,
                            PPM_API_PARAMETER              *ppm_param,
                            uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint8_t keep_status = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)&keep_status))
    {
        ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
        ppm_param->params.keep = keep_status;
        (*param_count)++;
    }
    else
    {
        VWSS_LOG_INFO(("lock param not found !!!!!"));
    }

    return parse_status;
}


static SYSTEM_STATUS ParseRecurrence(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char recurrence[MAX_STRING_LENG] = {0};
    bool is_booking_query = FALSE;

    VWSS_LOG_FN_ENTRY();

    /* To verify, its new booking query or recurrence update query */
    if( strstr((const char *)request_params->path, "bookings") != NULL )
    {
        is_booking_query = TRUE;
    }

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)recurrence))
    {
        if (!strncmp("NONE", recurrence, strlen("NONE")))
        {
            /* Update -> Multi to Single Recording will come under Cancel or Delete Recording */
            /* Booking  -> Single Recording */
            if(is_booking_query)
            {
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                ppm_param->params.update_type = PPM_API_BOOKING_RECURRENCE_SINGLE;
                (*param_count)++;
            }
        }
        else if ((!strncmp("SERIES", recurrence, strlen("SERIES")))
                  || (!strncmp("DAILY", recurrence, strlen("DAILY")))
                  || (!strncmp("WEEKLY", recurrence, strlen("WEEKLY")))
                  || (!strncmp("WEEKDAY", recurrence, strlen("WEEKDAY")))
                  || (!strncmp("WEEKEND", recurrence, strlen("WEEKEND")))
                )
        {
            /* Payload RECURRENCE: In case of Booking Query, its considered as New Booking,
                    otherwise it will be considered as Recurrence Update Query */
            /* Booking  -> Multi Recording */
            if(is_booking_query)
            {
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
                ppm_param->params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            }
            /* Update  -> Single to Multi Recording */
            else
            {
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
                ppm_param->params.update_type = PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES;
            }
            (*param_count)++;
        }
        else
        {
            /* Following recurrence types will be taken up in future iterations */
            /* SHOW */
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_START;
            parse_status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        VWSS_LOG_INFO(("recurrance param not found !!!!!"));
    }

    return parse_status;
}

static SYSTEM_STATUS ParseStartTime(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    PPM_API_TBR_INFO *tbr_info = NULL;
    char recurrence[MAX_STRING_LENG] = {0};
    char start_time_str[MAX_STRING_LENG] = {0};
    char end_time_str[MAX_STRING_LENG] = {0};
    uint32_t end_time_utc = 0;
    uint32_t max_recorded_events = 0;
    PPM_API_TBR_FREQUENCY_TYPE tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;

    VWSS_LOG_FN_ENTRY();

    do {
        /* 01. Read startTime */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                     (const char *)key,
                                                     (void *)start_time_str))
        {
            VWSS_LOG_INFO(("No startTime param !!!!"));
            break;
        }

        /* 02. Read endTime */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                                     "endTime",
                                                     (void *)end_time_str))
        {
            VWSS_LOG_ERROR(("Mandatory PARAM \"endTime\" is not passed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        /* 03. Read recurrence */
        if (VWSS_API_STATUS_OK !=
            VWSS_UTIL_GetItemValueFromJSON(root, "recurrence", (void *)recurrence))
        {
            VWSS_LOG_WARN(("Optional PARAM \"recurrence\" is not passed, considering NONE"));
        }
        else
        {
            if (!strncmp(recurrence, "DAILY", strlen("DAILY")))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
            }
            else if (!strncmp(recurrence, "WEEKLY", strlen("WEEKLY")))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKLY;
            }
            else if (!strncmp(recurrence, "WEEKDAY", strlen("WEEKDAY")))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY;
            }
            else if (!strncmp(recurrence, "WEEKEND", strlen("WEEKEND")))
            {
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKEND;
            }
            else
            {
                /* Recurrence NONE is considered (Once Manual Record) */
                tbr_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;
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

        /* 05. Form TBR param */
        if (NULL == (tbr_info = VWS_calloc(1, sizeof(PPM_API_TBR_INFO))))
        {
            /* Memory allocation failed */
            VWSS_LOG_ERROR(("Memory alloaction failed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        tbr_info->start_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)start_time_str);
        end_time_utc = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)end_time_str);
        tbr_info->duration = SECS_2MILLISECS(end_time_utc - tbr_info->start_date_time);
        tbr_info->max_recorded_events = max_recorded_events;
        tbr_info->time_freq_info.time_frequency_type = tbr_frequency_type;

        ppm_param->params.tbr_info = tbr_info;
        ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
        (*param_count)++;
    } while (false);

    VWSS_LOG_INFO(("parse status = [%d]", parse_status));

    return parse_status;
}

static SYSTEM_STATUS ParseContentId(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    UBYTE  content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN+1] = {0};
    UBYTE  instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN+1] = {0};
    uint8_t *content_identifier = NULL;
    void *content_data = NULL;
    CU_CONTENT_REFERENCE content_ref = {0};
    char src_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)src_str))
    {
        VWSS_LOG_ERROR(("dvbEvent/scheduleInstanceId value not passed"));
    }
    else
    {
        content_identifier = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (content_identifier == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content_identifier"));
            return VWSS_API_STATUS_ERROR;
        }

        /*Mandated the width specifier in sscanf to avoid buffer overflow : To Avoid klockwork warning*/
        sscanf((const char *)src_str,
            "%"GET_STRING_FROM_INTEGER(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)"[^~]~%"GET_STRING_FROM_INTEGER(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)"s",
            content_id,instance_id);

        content_ref.content_id = content_id;
        content_ref.content_instance_id = content_id;
        content_data = &content_ref;

        if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                        CU_CONTENT_TYPE_VOD, content_data, content_identifier,
                        EPGE_MAX_LOCATOR_URI_LENGTH))
        {
            ppm_param->params.content_identifier = content_identifier;
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            (*param_count)++;
        }
        else
        {
            parse_status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("error in framing content identifier"));
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseContentInstanceDelivery(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    UBYTE temp_char[MAX_PAYLOAD_INFO_LEN] = {0};
    PPM_API_STRING *uri_string = NULL;
    PPM_API_STRING *keyfileUrl_string = NULL;
    PPM_API_STRING *assetID_string = NULL;
    uint32_t filesize = 0;
    SYSTEMUTIL_JSON_Item sub_root = NULL;
    PPM_API_STRING *fecm_string = NULL;

    VWSS_LOG_FN_ENTRY();

    if(NULL == (sub_root = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for JSON Item"));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    /*This function can be enhanced to retrieve instanceId,deliveryType,physicalContentId,drmToken,drmFree as per requirement*/
    do
    {
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)sub_root))
        {
            if( strstr((const char *)request_params->path, ADD_PDL_BOOKING_REQUEST_PATH_STRING) != NULL )
            {
                parse_status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Mandatory param ContentInstanceDelivery value not passed in PDL case"));
            }
            else
            {
                VWSS_LOG_INFO(("ContentInstanceDelivery value not passed"));
            }
            break;
        }

        if(NULL == (ppm_param->params.ip_event_info = VWS_calloc(1, sizeof(PPM_API_IP_EVENT_INFO))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for ip_event_info"));
            break;
        }

        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                 (const char *)JSON_FIELD_URI,
                                 (void *)temp_char))
        {
            if (VWSS_API_STATUS_OK == (parse_status = FormPPMApiString(&uri_string, temp_char)))
            {
                ppm_param->params.ip_event_info->url = uri_string;
                VWSS_LOG_INFO((" url Added Success %s",ppm_param->params.ip_event_info->url->pString));
            }
            else
            {
                VWSS_LOG_ERROR(("FormPPMApiString for uri Failed"));
                break;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Mandatory param uri value not passed"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        memset(temp_char,0,sizeof(temp_char));
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                 (const char *)JSON_FIELD_KEY_FILE_URL,
                                 (void *)temp_char))
        {
            if (VWSS_API_STATUS_OK == (parse_status = FormPPMApiString(&keyfileUrl_string, temp_char)))
            {
                ppm_param->params.ip_event_info->oecm_url = keyfileUrl_string;
                VWSS_LOG_INFO((" fecm Added Success %s",ppm_param->params.ip_event_info->oecm_url->pString));
            }
            else
            {
                VWSS_LOG_ERROR(("FormPPMApiString for oecm_url Failed"));
                break;
            }
        }

        memset(temp_char,0,sizeof(temp_char));
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                 (const char *)JSON_FIELD_ASSET_ID,
                                 (void *)temp_char))
        {
            if (VWSS_API_STATUS_OK == (parse_status = FormPPMApiString(&assetID_string, temp_char)))
            {
                ppm_param->params.ip_event_info->asset_id = assetID_string;
                VWSS_LOG_INFO((" assetID Added Success %s",ppm_param->params.ip_event_info->asset_id->pString));
            }
            else
            {
                VWSS_LOG_ERROR(("FormPPMApiString for assetID Failed"));
                break;
            }
        }


        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                 (const char *)JSON_FIELD_FILE_SIZE,
                                 (void *)&filesize))
        {
            ppm_param->params.ip_event_info->event_expected_size = filesize;
            VWSS_LOG_INFO(("filesize : %d",ppm_param->params.ip_event_info->event_expected_size));
        }

        if (VWSS_API_STATUS_OK != (parse_status = ParseContentMetadata(root, "content", ppm_param)))
        {
            parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;;
            VWSS_LOG_ERROR(("FormPPMApiString for uri Failed"));
            break;
        }

        /* LPS looks for this param to enable the field EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID to true.
        Downloading happens only if the field EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID is set as true.
        As like JAVA EPG flow, if fecm is not found, blank string is sent.So following the same logic here.
        TODO : Need to be enhanced further if fecm has to be parsed*/
        if (VWSS_API_STATUS_OK != (parse_status = FormPPMApiString(&fecm_string, (UBYTE *)" ")))
        {
            VWSS_LOG_ERROR(("FormPPMApiString for fecm_string Failed"));
            break;
        }

        ppm_param->params.ip_event_info->fecm= fecm_string;
        VWSS_LOG_INFO((" fecm_string Added Success %s",ppm_param->params.ip_event_info->fecm->pString));

        ppm_param->item_indx = 0;
        ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION;
        (*param_count)++;

    }while(FALSE);

    if (VWSS_API_STATUS_OK != parse_status)
    {
        if(ppm_param->params.ip_event_info)
        {
            if (ppm_param->params.ip_event_info->event_synopsis)
            {
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->event_synopsis->pString);
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->event_synopsis);
            }
            if (ppm_param->params.ip_event_info->event_name)
            {
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->event_name->pString);
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->event_name);
            }
            if (ppm_param->params.ip_event_info->url)
            {
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->url->pString);
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->url);
            }
            if (ppm_param->params.ip_event_info->oecm_url)
            {
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->oecm_url->pString);
                VWSS_SAFE_FREE(ppm_param->params.ip_event_info->oecm_url);
            }
            VWSS_SAFE_FREE(ppm_param->params.ip_event_info);
        }
    }
    VWSS_SAFE_FREE(sub_root);

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseContentMetadata(
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item sub_root = NULL;
    UBYTE temp_char[MAX_PAYLOAD_INFO_LEN] = {0};
    uint32_t event_duration = 0;
    PPM_API_STRING *title_string = NULL;
    PPM_API_STRING *synopsis_string = NULL;

    VWSS_LOG_FN_ENTRY();
    if(NULL == (sub_root = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS Alloc failed for JSON Item"));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)sub_root))
    {
        VWSS_SAFE_FREE(sub_root);
        VWSS_LOG_INFO(("Metadata value not passed"));
        return VWSS_API_STATUS_OK;
    }

    /*This function can be enhanced to retrieve some more metadata content */
    do
    {
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                     (const char *)JSON_FIELD_TITLE,
                                     (void *)temp_char))
        {
            if (VWSS_API_STATUS_OK == (status = FormPPMApiString(&title_string, temp_char)))
            {
                ppm_param->params.ip_event_info->event_name = title_string;
                VWSS_LOG_INFO((" Title_string Added Success %s",ppm_param->params.ip_event_info->event_name->pString));
            }
            else
            {
                VWSS_LOG_ERROR(("FormPPMApiString for event_name Failed"));
                break;
            }
        }
        memset(temp_char,0,sizeof(temp_char));
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                     (const char *)JSON_FIELD_SYNOPSIS,
                                     (void *)temp_char))
        {
            if (VWSS_API_STATUS_OK == (status = FormPPMApiString(&synopsis_string, temp_char)))
            {
                ppm_param->params.ip_event_info->event_synopsis = synopsis_string;
                VWSS_LOG_INFO((" synopsis_string Added Success %s",ppm_param->params.ip_event_info->event_synopsis->pString));
            }
            else
            {
                VWSS_LOG_ERROR(("FormPPMApiString for event_name Failed"));
                break;
            }
        }
        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)sub_root,
                                     (const char *)JSON_FIELD_DURATION,
                                     (void *)&event_duration))
        {
            ppm_param->params.ip_event_info->event_duration = event_duration;
            VWSS_LOG_INFO((" event_duration Added Success %d",event_duration));
        }
    }while(FALSE);

    VWSS_SAFE_FREE(sub_root);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseTitle(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char title[MAX_STRING_LENG] = {0};
    uint32_t length = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)title))
    {
       length = strlen(title);
        if (length > 0)
        {
            if (NULL !=
                (ppm_param->params.collection_title.pString = VWSS_UTIL_Clone(title, length)))
            {
                ppm_param->params.collection_title.string_len = length;
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_COLLECTION_TITLE;
                (*param_count)++;
            }
        }
    }
    else
    {
        VWSS_LOG_INFO(("title param not found !!!!!"));
    }

    return parse_status;
}

static SYSTEM_STATUS ParseLastPosition(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint8_t last_position[MAX_STRING_LENG] = {0};
    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)last_position))
    {
        if (strlen((char*)last_position) > 0)
        {
            ppm_param->params.last_viewed_position = VWSS_UTIL_GetStringUTCTimeInEpochTime(last_position);
            ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION;
            (*param_count)++;
        }
        else
        {
            VWSS_LOG_ERROR(("lastPosition param value empty !!!!!"));
            parse_status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        VWSS_LOG_INFO(("lastPosition param not found !!!!!"));
    }

    return parse_status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ParseTranscodeProfile(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    PPM_API_SESSION_CONFIG *session_config = NULL;
    UBYTE profile_str[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    ULONG profile_id = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)profile_str))
    {
        if (strlen((char *)profile_str))
        {
           if(VWSS_API_STATUS_OK != (status =
                VWSS_TRANSCODE_GetProfileIdFromProfileName(profile_str,&profile_id)))
            {
                VWSS_LOG_ERROR(("VWS_TRANSCODE_ParseInputProfileString failed "));
            }
            else if (NULL == (session_config = VWS_calloc(1, sizeof(PPM_API_SESSION_CONFIG))))
            {
                VWSS_LOG_ERROR(("VWS_calloc failed in allocating memory for session_config"));
                status = VWSS_API_STATUS_ERROR;
            }
            else
            {
                session_config->session_type = PPM_API_SESSION_TYPE_TRANSCODE;
                session_config->cfg.transcode.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;
                session_config->cfg.transcode.start_type = PPM_API_SESSION_START_TYPE_SCHEDULED;
                session_config->cfg.transcode.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM;
                session_config->cfg.transcode.profile_id = profile_id;

                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION;
                ppm_param->params.session_config = session_config;
                (*param_count)++;
            }
        }
    }
    else
    {
        VWSS_LOG_INFO(("transcodeProfile param not found !!!!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAudioLang(const UBYTE *param_value,
                                    USHORT param_value_len,
                                    UBYTE **audio_lang,
                                    uint32_t *string_len,
                                    UBYTE *delimiter)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char audio_string[PPS_LANGUAGE_COUNT*(LANG_CODE_STR_LEN+1)] = {0};
    UBYTE *local_param_value = (UBYTE *)param_value,
           count = 0,
           audio_string_len = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* Copy 3 characters of language code and check its validness */
        if((sscanf((const char *)local_param_value,"%3s", &audio_string[count*(LANG_CODE_STR_LEN+1)]) < 0) ||
           (FALSE == VWS_UTIL_IsValidLanguageCode(&audio_string[count*(LANG_CODE_STR_LEN+1)])))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Add null character after language code */
        audio_string[(count*(LANG_CODE_STR_LEN+1))+3] = '\0';

        /* Find the delimiter ',' occured address */
        local_param_value = (UBYTE *) strstr((const char *)local_param_value, (const char *)delimiter);

        ++count;

        /* Break loop once audio languages parsing done or maximum language count reached */
        if((NULL == local_param_value) || ((local_param_value - param_value) >= param_value_len) || (count>=PPS_LANGUAGE_COUNT))
        {
            break;
        }

        ++local_param_value;

    }while (TRUE);

    audio_string_len = count * (LANG_CODE_STR_LEN+1);

    if(VWSS_API_STATUS_OK == status)
    {
        if(0 < audio_string_len)
        {
            *audio_lang = VWSS_UTIL_Clone(audio_string, audio_string_len);

            if (NULL != *audio_lang)
            {
                *string_len = audio_string_len;
            }
            else
            {
                status = VWSS_API_STATUS_ERROR;
            }
        }
        else
        {
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}
#endif /* ENABLE_SYNC_AND_GO */

static SYSTEM_STATUS ParseMetadata(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEMUTIL_JSON_Item metadata_root = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(NULL == (metadata_root = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for JSON Item"));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(root,
                                 (const char *)key,
                                 (void *)metadata_root))
    {
        status = StartBookingMetaDataParse(request_params, metadata_root, ppm_param, param_count);
    }
    else
    {
        VWSS_LOG_INFO(("Metadata param not passed"));
    }

    VWSS_SAFE_FREE(metadata_root);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS StartBookingMetaDataParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                PPM_API_PARAMETER              *ppm_params,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t idx = 0;
    uint32_t l_count = 0;

    VWSS_LOG_FN_ENTRY();

    root = root; /* To Avoid compiler warnings */
    for (idx = 0; idx < NELEMENTS(f_json_metadata_map); idx++)
    {

        /* param provided as part of JSON payload */
        if (NULL != f_json_metadata_map[idx].set_payload_values)
        {
            status =
                f_json_metadata_map[idx].set_payload_values(request_params, root, f_json_metadata_map[idx].key,
                                                           &ppm_params[l_count], &l_count);
        }

        if (VWSS_API_STATUS_OK != status)
        {
            VWSS_LOG_ERROR(("Error during parsing key = [%s]",
                            f_json_metadata_map[idx].key));
            break;
        }
    }

    *param_count += l_count;
    VWSS_LOG_INFO(("parse status = [%d], param count = [%d]", status, l_count));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseMedia(
                            VWSS_SP_REQUEST_PARAMS          *requesst_params,
                            SYSTEMUTIL_JSON_Item             root,
                            PPM_API_PARAMETER               *ppm_param,
                            uint32_t                        *param_count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    PPM_API_STRING *uri_string = NULL;
    UBYTE uri[VWS_MAX_MEDIA_URI_LENGTH] = {0};
    uint32_t arr_size = 0;
    uint16_t idx = 0;

    VWSS_LOG_FN_ENTRY();

    root = root;

    (ppm_param+*param_count)->params.media_info = (PPM_API_MEDIA_INFO *)VWS_alloc(sizeof(PPM_API_MEDIA_INFO));

    arr_size = SYSTEMUTIL_JSON_Array_GetSize(*(SYSTEMUTIL_JSON_Item *)root);
    for(idx; idx < arr_size; idx++)
    {
        if (!(json_item = SYSTEMUTIL_JSON_Array_GetItem( *(SYSTEMUTIL_JSON_Item *)root, idx)))
        {
            VWSS_LOG_ERROR(("JSON ITEM INDEX[%hu] NOT FOUND.. ", idx));
        }
        else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_item,
                                (const char *)PPS_REQ_PAYLOAD_URI, (void *)uri))
        {
            VWSS_LOG_ERROR(("PARAM \"uri\" is not passed"));
        }
        else if (VWSS_API_STATUS_OK != (status = FormPPMApiString(&uri_string, uri)))
        {
            VWSS_LOG_ERROR(("FormPPMApiString Failed for media uri"));
        }
        else
        {
            (ppm_param+*param_count)->params.media_info->media_data[0].media_uri = uri_string;
            VWSS_LOG_INFO((" URI added to PPM :: %s", uri_string->pString));

            /* PPM is supporting only 1 media now, so breaking loop after appending 1st element*/
            break;
        }
    }

    if (status != VWSS_API_STATUS_OK)
    {
        VWSS_SAFE_FREE((ppm_param+*param_count)->params.media_info);
    }
    else
    {
        (ppm_param+*param_count)->item_indx = 0;
        (ppm_param+*param_count)->parameter_type = PPM_API_PARAMETER_TYPE_MEDIA_INFO;
        (ppm_param+*param_count)->params.media_info->num_of_media_objects = 1; /* ppm supports only one */
        (*param_count)++;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseMDEvemtInfo(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEMUTIL_JSON_Item eventInfo_root = NULL;
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item media_root = NULL;
    PPM_API_STRING *ppm_string = NULL;
    uint32_t start_date_time = 0;
    UBYTE event_name [VWS_MAX_EVENT_TITLE_LENGTH] = {0};
    UBYTE short_synopsis [VWS_MAX_SHORT_SYNOPSIS_LENGTH] = {0};
    uint32_t duration = 0;

    VWSS_LOG_FN_ENTRY();

    if(NULL == (eventInfo_root = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for JSON Item"));
        return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    do{
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)root,
                                     (const char *)key,
                                     (void *)eventInfo_root))
        {
            VWSS_LOG_ERROR(("ROOT PARAM [%s] not found in json", key));
            break;
        }

        /* parse event name*/
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)eventInfo_root,
                                     (const char *)"eName",
                                     (void *)event_name))
        {
           VWSS_LOG_ERROR(("PARAM \"eName\" is not passed"));
           break;
        }

        /* parse event start time*/
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)eventInfo_root,
                                     (const char *)"eStartTime",
                                     (void *)&start_date_time))
        {
            VWSS_LOG_ERROR(("PARAM \"eStartTime\" is not passed"));
            break;
        }

        /*parse event suration */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)eventInfo_root,
                                     (const char *)"eDuration",
                                     (void *)&duration))
        {
            VWSS_LOG_ERROR(("PARAM \"eDuration\" is not passed"));
            break;
        }

        /* parse synopsis and don't break if not passed */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)eventInfo_root,
                                     (const char *)"shortSynopsis",
                                     (void *)short_synopsis))
        {
           VWSS_LOG_ERROR(("PARAM \"shortSynopsis\" is not passed"));
        }

        if (!(media_root = VWS_calloc(1, sizeof(SYSTEMUTIL_JSON_Item))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for media_root Item"));
        }
        else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(*(SYSTEMUTIL_JSON_Item *)eventInfo_root,
                                            (const char *)PPS_REQ_PAYLOAD_MEDIA,
                                            (void *)media_root))
        {
           VWSS_LOG_ERROR(("PARAM \"media\" is not passed"));
           VWSS_SAFE_FREE(media_root);
        }
        else if (media_root && (VWSS_API_STATUS_OK !=
                            ParseMedia(request_params, media_root, ppm_param, param_count)))
        {
            VWSS_LOG_ERROR(("media_root is empty or failed to parse media"));
            VWSS_SAFE_FREE(media_root);
        }

        if(NULL == ((ppm_param+*param_count)->params.dvb_event_info = VWS_calloc(1, sizeof(PPM_API_DVB_EVENT_INFO))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for ip_event_info"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (VWSS_API_STATUS_OK == (parse_status = FormPPMApiString(&ppm_string, event_name)))
        {
            (ppm_param+*param_count)->params.dvb_event_info->event_name = ppm_string;
            VWSS_LOG_INFO((" event_name added %s",(ppm_param+*param_count)->params.dvb_event_info->event_name->pString));
        }
        else
        {
            VWSS_LOG_ERROR(("FormPPMApiString Failed for event_name"));
            parse_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ('\0' != short_synopsis[0])
        {
                if (VWSS_API_STATUS_OK == (parse_status = FormPPMApiString(&ppm_string, short_synopsis)))
                {
                    (ppm_param+*param_count)->params.dvb_event_info->ext_event_desc = ppm_string;
                    VWSS_LOG_INFO(("synopsis added %s",(ppm_param+*param_count)->params.dvb_event_info->ext_event_desc->pString));
                }
                else
                {
                    VWSS_LOG_ERROR(("FormPPMApiString Failed for short synopsis"));
                    parse_status = VWSS_API_STATUS_ERROR;
                    break;
                }
        }

        (ppm_param+*param_count)->params.dvb_event_info->event_start_time = start_date_time;
        (ppm_param+*param_count)->params.dvb_event_info->event_duration = duration;

        (ppm_param+*param_count)->parameter_type = PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION;
        (*param_count)++;
    }while (false);

    if((ppm_param+*param_count)->parameter_type != PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION)
    {
        if((ppm_param+*param_count)->params.dvb_event_info)
        {
            if((ppm_param+*param_count)->params.dvb_event_info->event_name)
            {
                VWSS_SAFE_FREE((ppm_param+*param_count)->params.dvb_event_info->event_name->pString);
                VWS_free((ppm_param+*param_count)->params.dvb_event_info->event_name);
            }
            if((ppm_param+*param_count)->params.dvb_event_info->ext_event_desc)
            {
                VWSS_SAFE_FREE((ppm_param+*param_count)->params.dvb_event_info->ext_event_desc->pString);
                VWS_free((ppm_param+*param_count)->params.dvb_event_info->ext_event_desc);
            }
            VWS_free((ppm_param+*param_count)->params.dvb_event_info);
        }
    }

    VWSS_SAFE_FREE(eventInfo_root);
    VWSS_SAFE_FREE(media_root);

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;

}

/* This function copies normal input string to PPM API string format*/
static SYSTEM_STATUS FormPPMApiString(PPM_API_STRING **ppm_string, UBYTE *input_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(NULL != (*ppm_string = VWS_calloc(1, sizeof(PPM_API_STRING))))
    {
        if(NULL != ((*ppm_string)->pString = VWS_calloc(1, strlen((const char *)input_string) + 1)))
        {
            strncpy((char *)(*ppm_string)->pString, (const char *)input_string, strlen((const char *)input_string) + 1);
            (*ppm_string)->string_len = strlen((const char *)(*ppm_string)->pString);
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_SAFE_FREE(*ppm_string);
            VWSS_LOG_ERROR(("VWS_calloc failed for pString"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for output_string"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS StartJSONParse(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                PPM_API_PARAMETER              *ppm_params,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;
    uint32_t l_count = 0;

    VWSS_LOG_FN_ENTRY();

    root = root; /* To Avoid compiler warnings */

    for (idx = 0; idx < NELEMENTS(f_json_payload_map); idx++)
    {

        /* param provided as part of JSON payload */
        if (NULL != f_json_payload_map[idx].set_payload_values)
        {
            status =
                f_json_payload_map[idx].set_payload_values(request_params, root, f_json_payload_map[idx].key,
                                                           &ppm_params[l_count], &l_count);
        }

        if (VWSS_API_STATUS_OK != status)
        {
            VWSS_LOG_ERROR(("Error during parsing key = [%s]",
                            f_json_payload_map[idx].key));
            break;
        }

        if (l_count >= *param_count)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("More params in JSON payload"));
            break;
        }
    }

    *param_count = l_count;
    VWSS_LOG_INFO(("parse status = [%d], param count = [%d]", status, l_count));

    return status;
}

/* @brief : Parse JSON payload, and form PPM request params */
static SYSTEM_STATUS MapJSONPayloadParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    uint32_t count = 0, max_count = MAX_BOOKING_PARAMS;
    PPM_API_PARAMETER *ppm_params = NULL;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    PPM_API_BOOKING_STRATEGY booking_strategy = PPM_API_BOOKING_STRATEGY_START;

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
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* 03. Parse Json */

        if (NULL != json_root)
        {
            count = max_count;
            status = StartJSONParse(request_params, json_root, ppm_params, &count);

            if (VWSS_API_STATUS_OK != status)
            {
                VWSS_LOG_ERROR(("JSON param parse failed"));
                break;
            }
        }

        if(map_index >= NELEMENTS(f_request_path_map))
        {
            VWSS_LOG_ERROR(("No proper map_index request params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* 04. Identify booking type */
        if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_BOOKING)
        {
            booking_type = PPM_API_BOOKING_TYPE_RECORD;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_REMINDER)
        {
            booking_type = PPM_API_BOOKING_TYPE_REMIND;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_PDL_BOOKING)
        {
            booking_type = PPM_API_BOOKING_TYPE_DOWNLOAD;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_TRANSCODE_BOOKING)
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
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
            ppm_params[count].params.booking_type = booking_type;
            count++;
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Not enough memory for booking type"));
            break;
        }

        /* 05. Identify booking strategy */
        if (NULL != json_root)
        {
            if (SYSTEMUTIL_JSON_Object_GetItem(json_root, PPS_REQ_ELEM_TBR)
                 || SYSTEMUTIL_JSON_Object_GetItem(json_root, PPS_REQ_ELEM_CHNL))
            {
                /* In case of TBR booking either "channel" or "dvbChannel" will be
                   provided */
                booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;
            }
                /* transcode booking type not added in sync_and_go ifdef,
                            booking_type it self wont set if feature is disabled */
            else if (SYSTEMUTIL_JSON_Object_GetItem(json_root, PPS_REQ_ELEM_PDL))
            {
                booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
            }
            else
            {
                booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            }
        }

        if (booking_type == PPM_API_BOOKING_TYPE_TRANSCODE)
        {
            booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
        }

        if (count < max_count)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
            ppm_params[count].params.booking_strategy = booking_strategy;
            count++;
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Not enough memory for booking strategy"));
            break;
        }

        if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_PDL_BOOKING)
        {
            if (VWSS_API_STATUS_OK != (status = FillDefaultPDLBookingParams(ppm_params, &count)))
            {
                VWSS_LOG_ERROR(("FillDefaultPDLBookingParams Failed!!!"));
                break;
            }
        }
        else if (f_request_path_map[map_index].request_type ==
                                SP_PPM_REQ_TYPE_TRANSCODE_BOOKING)
        {
            if (VWSS_API_STATUS_OK != (status = FillTranscodeBookingParams(
                                            request_params, map_index,
                                            ppm_params, &count)))
            {
                VWSS_LOG_ERROR(("FillTranscodeBookingParams Failed!!!"));
                break;
            }
        }

        /* 05. Update return params */
        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;
    } while (false);

    /* In case if param mapping fails destroy params */
    if (VWSS_API_STATUS_OK != status)
    {
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    return status;
}

static SYSTEM_STATUS FillTranscodeBookingParams(
                            VWSS_SP_REQUEST_PARAMS *request_params,
                            uint32_t map_index,
                            PPM_API_PARAMETER *ppm_params,
                            uint32_t *count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
#ifdef ENABLE_SYNC_AND_GO
    UBYTE *content_id = NULL;
    ULONG max_count = MAX_BOOKING_PARAMS;

    VWSS_LOG_FN_ENTRY();

    /* ADD_TRANSCODE_BOOK_PARAMS macro is dependent on below ppm params assignments */
    if ((*count + ADD_TRANSCODE_BOOK_PARAMS) >= max_count)
    {
        VWSS_LOG_ERROR(("Not enough parameters allocated."));
    }
    else if (NULL == (content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        VWSS_LOG_ERROR(("VWS_alloc failed in allocating memory for content_id"));
    }
    else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
        (uint8_t*)f_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,content_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetTokenUsingIndicator Failed!!!"));
    }
    else
    {
        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        (ppm_params+*count)->params.content_identifier = content_id;
        (*count)++;

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_COPY_FLAG;
        (ppm_params+*count)->params.copy_flag = FALSE;
        (*count)++;

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        (ppm_params+*count)->params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        (*count)++;

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
        (ppm_params+*count)->params.ignore_conflict = TRUE;
        (*count)++;

        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
#endif
    return status;

}

static SYSTEM_STATUS FillDefaultPDLBookingParams(PPM_API_PARAMETER *ppm_params, uint32_t *count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t max_count = MAX_BOOKING_PARAMS;
    PPM_API_SESSION_CONFIG *session_config = NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (*count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_COPY_FLAG;
        (ppm_params+*count)->params.copy_flag = FALSE;
        (*count)++;

        if (*count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION;
        (ppm_params+*count)->params.progressive_playback_option = TRUE;
        (*count)++;

        if (*count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        (ppm_params+*count)->params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        (*count)++;

        if (*count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            break;
        }

        if (NULL == (session_config = VWS_calloc(1, sizeof(PPM_API_SESSION_CONFIG))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed in allocating memory for session_config"));
            break;
        }

        session_config->session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
        session_config->cfg.download.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;
        session_config->cfg.download.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM;
        session_config->cfg.download.start_type = PPM_API_SESSION_START_TYPE_IMMEDIATE;

        (ppm_params+*count)->item_indx = 0;
        (ppm_params+*count)->parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION;
        (ppm_params+*count)->params.session_config = session_config;
        (*count)++;

        status = VWSS_API_STATUS_OK;

    }while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* @brief : Parse PPS Query params and create PPM request params for PPS Operation type PPM_API_REQUEST_OPERATION_TYPE_CANCEL*/
static SYSTEM_STATUS MapPPSCancellationParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t count = 0;
    PPM_API_PARAMETER *ppm_params = NULL;
    uint8_t *content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    VWSS_LOG_FN_ENTRY();

    do{

        ppm_params = (PPM_API_PARAMETER *)VWS_alloc(MAX_CANCELLATION_PARAMS * sizeof(PPM_API_PARAMETER));

        if ((content_id == NULL) || (NULL == ppm_params))
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if(map_index >= NELEMENTS(f_request_path_map))
        {
            VWSS_LOG_ERROR(("No proper map_index request params"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (f_request_path_map[map_index].operation_type != PPM_API_REQUEST_OPERATION_TYPE_CANCEL)
        {
            VWSS_LOG_ERROR(("Only works for request type PPM_API_REQUEST_OPERATION_TYPE_CANCEL"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_CTLG_MANAGEMENT)
        {
            /*Populating the PPM params for cancellation type*/
            if (!strncmp((const char*)request_params->payload, PPS_CONTROL_TYPE_STOP, strlen(PPS_CONTROL_TYPE_STOP)))
            {
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
                ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_STOP_ITEM;
                count++;
             }
             else
             {
                 status = VWSS_API_STATUS_INVALID_PARAMETER;
                 VWSS_LOG_ERROR(("Not Implemented"));
                 break;
             }
        }
        else if(f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE)
        {
            if (!strncmp(f_request_path_map[map_index].method, HTTP_REQ_DELETE,strlen(HTTP_REQ_DELETE)))
            {
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
                ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;
                count++;
            }
             else
             {
                 status = VWSS_API_STATUS_INVALID_PARAMETER;
                 VWSS_LOG_ERROR(("Not Implemented"));
                 break;
             }
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS;
            count++;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_RECURRENCE_EPISODES)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES;
            count++;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE;
            count++;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM;
            count++;
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_TRANSCODE_ITEM)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
            ppm_params[count].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_ITEM;
            count++;

            status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path, (uint8_t*)f_request_path_map[map_index].path_str, PPS_PROFILE_INDICATOR_CHAR, content_id);
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Not Implemented"));
            break;
        }

        if ( f_request_path_map[map_index].request_type != SP_PPM_REQ_TYPE_DELETE_TRANSCODE_ITEM )
        {
             status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path, (uint8_t*)f_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,content_id);
        }

        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to extract content-id"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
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
    if (VWSS_API_STATUS_OK != status)
    {
        VWSS_SAFE_FREE(content_id);
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_LOG_INFO(("PPM params population status = [%d]",status));

    return status;
}

static SYSTEM_STATUS MapPPSGetParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index)

{
    PPM_API_PARAMETER *ppm_params = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t count = 0;
    uint32_t max_count = MAX_BOOKING_PARAMS;
    uint8_t device_id[PATH_KEYWORD_LENGTH] = {0};
    uint8_t dest_device_id[PATH_KEYWORD_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* Alocate memory for PPM params */
        ppm_params = VWS_calloc(max_count, sizeof(PPM_API_PARAMETER));

        if (NULL == ppm_params)
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Identify Get request type */
        if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_GET_DISK_INFO)
        {
            /* Given path is /catalog/pvr/?
               Extract device id from path catalog/pvr/deviceid.
               Currently even if the device id is given other than default,
               information of local disk is fetched and given.This has to be corrected in
               future to give device id information of passed device id for other than default.*/
            status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                    (uint8_t*)f_request_path_map[map_index].path_str,PPS_CI_INDICATOR_CHAR,device_id);

            if ((status != VWSS_API_STATUS_OK) && !(strlen((const char*)device_id)))
            {
                VWSS_LOG_ERROR(("VWSS_UTIL_GetTokenUsingIndicator failed"));
                break;
            }
            else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetValidDeviceID((UBYTE *)device_id, (UBYTE *)dest_device_id )))
            {
                /* Currently device id validated with numbers */
                /* TODO : code support for other device id's*/
                VWSS_LOG_ERROR(("VWSS_UTIL_GetValidDeviceID failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                ppm_params[count].item_indx = 0;
                ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_DISK_PARTITION;
                ppm_params[count].params.disk_partition_type = USER_PARTITION;
                count++;
            }
        }
        else if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_GET_ALL_PVR_DISK_INFO)
        {
            /* Given path is /catalog/pvrs */
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Not Implemented"));
            break;
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Not Implemented"));
            break;
        }

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        ppm_params[count].params.target_type= PPM_API_TARGET_TYPE_LOCAL_PVR;
        count++;

        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;
    } while (false);

    if (VWSS_API_STATUS_OK != status)
    {
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    VWSS_LOG_FN_EXIT( status);
    return status;
}

#ifdef ENABLE_RCE_SUPPORT

/* @brief Parse the position and other fields ("uri" and "annotation") for add-bookmark operation. */
static SYSTEM_STATUS ParsePosition (
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                SYSTEMUTIL_JSON_Item            root,
                                char                           *key,
                                PPM_API_PARAMETER              *ppm_param,
                                uint32_t                       *param_count)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item sub_item = NULL;
    PPM_API_ADD_BOOKMARK_INFO *p_add_bookmark_info = NULL;
    char uri[MAX_STRING_LENG] = {0};
    char annotation[MAX_STRING_LENG] = {0};
    uint32_t position = 0;
    uint32_t uri_len = 0;
    uint32_t annotation_len = 0;

    VWSS_LOG_FN_ENTRY();

    do {
        /*Read position value*/
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                     (const char *)key,
                                     (void *)&position))
        {
            VWSS_LOG_INFO(("No position param found!!!!"));
            break;
        }

        /* Extract uri field if set. */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                     "uri",
                                     (void *)uri))
        {
            VWSS_LOG_INFO(("No uri param found!!!!"));
        }
        else
        {
            uri_len = strlen(uri);
        }

        /* Extract annotation field if set. */
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(root,
                                     "annotation",
                                     (void *)annotation))
        {
            VWSS_LOG_INFO(("No annotation param found!!!!"));
        }
        else
        {
            annotation_len = strlen(annotation);
        }

        /* Set Bookmark-Info PPM Parameter */
        ppm_param->params.bookmark_info = VWS_calloc(1, sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
        if (ppm_param->params.bookmark_info != NULL)
        {
            p_add_bookmark_info = VWS_calloc(1, sizeof(PPM_API_ADD_BOOKMARK_INFO));
            if (p_add_bookmark_info != NULL)
            {
                ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
                ppm_param->params.bookmark_info->operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
                ppm_param->params.bookmark_info->operation_param.add_bookmark = p_add_bookmark_info;

                /* Set Add-Bookmark structure */
                p_add_bookmark_info->position = position;
                parse_status = VWSS_API_STATUS_OK;

                if ((uri != NULL) && (uri_len > 0))
                {
                    p_add_bookmark_info->snapshot_uri.pString = VWSS_UTIL_Clone(uri, uri_len);
                    if (p_add_bookmark_info->snapshot_uri.pString != NULL)
                    {
                        p_add_bookmark_info->snapshot_uri.string_len = uri_len;
                        parse_status = VWSS_API_STATUS_OK;
                    }
                    else
                    {
                        parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }

                if ((parse_status == VWSS_API_STATUS_OK) && (annotation != NULL) && (annotation_len > 0))
                {
                    p_add_bookmark_info->annotation.pString = VWSS_UTIL_Clone(annotation, annotation_len);
                    if (p_add_bookmark_info->annotation.pString != NULL)
                    {
                        p_add_bookmark_info->annotation.string_len = annotation_len;
                        parse_status = VWSS_API_STATUS_OK;
                    }
                    else
                    {
                        parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }

                if (parse_status != VWSS_API_STATUS_OK)
                {
                    (void)DestroyBookmarkRequestParam(ppm_param->params.bookmark_info);
                    ppm_param->params.bookmark_info = NULL;
                }
                else
                {
                    (*param_count)++;
                }
            }
            else
            {
                parse_status = VWSS_API_STATUS_ERROR;
                VWS_free(ppm_param->params.bookmark_info);
                ppm_param->params.bookmark_info = NULL;
                VWSS_LOG_ERROR(("failed allocate memory for PPM_API_ADD_BOOKMARK_INFO"));
            }
        }
        else
        {
            parse_status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("failed allocate memory for PPM_API_BOOKMARK_OPERATION_INFO"));
        }
    }while(false);

    return parse_status;
}

/* @brief: Process Delete Bookmark Req */
static SYSTEM_STATUS ProcessDeleteBookmarkReq (VWSS_SP_REQUEST_PARAMS         *request_params,
                                               PPM_API_PARAMETER             **p_ppm_params,
                                               uint32_t                       *num_params,
                                               uint32_t                        map_index)
{
    PPM_API_PARAMETER *ppm_params = NULL;
    PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info;
    PPM_API_REMOVE_BOOKMARK_INFO *p_remove_bookmark_info = NULL;
    uint8_t *content_id = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t count = 0, max_count = MAX_DELETE_BOOKMARK_PARAMS;

    VWSS_DECLARE_FN();
    do
    {
        /* Alocate memory for PPM params */
        ppm_params = VWS_calloc(max_count, sizeof(PPM_API_PARAMETER));

        if (NULL == ppm_params)
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Delete Bookmark request */
        p_bookmark_info = VWS_calloc(1, sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
        if (p_bookmark_info == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for PPM_API_BOOKMARK_OPERATION_INFO"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Delete Bookmark Request */
        p_remove_bookmark_info = VWS_calloc(1, sizeof(PPM_API_REMOVE_BOOKMARK_INFO));
        if (p_remove_bookmark_info == NULL)
        {
            VWSS_LOG_ERROR(("VWSS_SYS_alloc failed for PPM_API_REMOVE_BOOKMARK_INFO"));
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        p_remove_bookmark_info->bookmark_identifier.pString = VWS_calloc(1, CEB_MAX_BOOKMARK_ID_LEN);

        if (p_remove_bookmark_info->bookmark_identifier.pString == NULL)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("VWS_calloc failed for bookmark id"));
            break;
        }

        p_remove_bookmark_info->bookmark_identifier.string_len = CEB_MAX_BOOKMARK_ID_LEN;
        status = DPA_JSON_ExtractUri(DPA_JSON_URI_TYPE_PPS_BOOKMARK, request_params->path,
                                     p_remove_bookmark_info->bookmark_identifier.pString,
                                     (UBYTE*)&p_remove_bookmark_info->bookmark_identifier.string_len);

        if (status != DP_API_STATUS_OK)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Failed to extract bookmark id from path: %s", request_params->path));
            break;
        }

        VWSS_LOG_INFO(("Bookmark ID extracted: %s", p_remove_bookmark_info->bookmark_identifier.pString));

        /* Update PPM params if there is memory available */
        if (count < max_count)
        {
            p_bookmark_info->operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE;
            p_bookmark_info->operation_param.remove_bookmark = p_remove_bookmark_info;

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
            ppm_params[count].params.bookmark_info = p_bookmark_info;
            count++;

            /* Reset Temp variables */
            p_remove_bookmark_info = NULL;
            p_bookmark_info = NULL;
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Not enough memory"));
            break;
        }

        content_id = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (content_id == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content id"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Parse and set Content-id from path */
        status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                            (uint8_t*)f_request_path_map[map_index].path_str,
                            PPS_CI_INDICATOR_CHAR, content_id);
        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to extract content-id"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Update PPM params if there is memory available */
        if (count < max_count)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            ppm_params[count].params.content_identifier = content_id;
            count++;

            /* Reset Temp variables */
            content_id = NULL;
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Not enough memory"));
            break;
        }

        status = VWSS_API_STATUS_OK;
        *num_params = count;
        *p_ppm_params = ppm_params;

    } while(0);

    if (status != VWSS_API_STATUS_OK)
    {
        VWSS_SAFE_FREE(content_id);

        if (p_remove_bookmark_info != NULL)
        {
            VWSS_SAFE_FREE(p_remove_bookmark_info->bookmark_identifier.pString);
            VWSS_SAFE_FREE(p_remove_bookmark_info);
            VWS_free(p_bookmark_info);
            p_bookmark_info = NULL;
        }

        /* In case if param mapping fails destroy params */
        if (ppm_params != NULL)
        {
            DestroyPPMRequestParams(ppm_params, count);
            ppm_params = NULL;
        }
    }

    return status ;

}

/* @brief: Parse Json Payload and form PPM Bookmark-Add request */
static SYSTEM_STATUS MapJsonPayloadAddBookmarkParams (VWSS_SP_REQUEST_PARAMS         *request_params,
                                                   PPM_API_PARAMETER             **p_ppm_params,
                                                   uint32_t                       *num_params,
                                                   uint32_t                        map_index)
{
    PPM_API_PARAMETER *ppm_params = NULL;
    uint8_t *content_id = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    uint32_t count = 0, max_count = MAX_ADD_BOOKMARK_PARAMS;

    VWSS_DECLARE_FN();
    do
    {
        /* 02. Alocate memory for PPM params */
        ppm_params = VWS_calloc(max_count, sizeof(PPM_API_PARAMETER));

        if (NULL == ppm_params)
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Add Bookmark Request. Extract payload parameters */
        /* Parse payload buffer to JSON */
        json_root =
            VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)request_params->payload);

        if (NULL == json_root)
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed"));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        count = max_count;
        status = StartJSONParse(request_params,json_root, ppm_params, &count);
        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("failed to extract add bookmark payload parameters or mandatory parameter(s) not set."));
            break;
        }

        if (count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        content_id = VWS_calloc(1, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (content_id == NULL)
        {
            VWSS_LOG_ERROR(("Failed to allocate memory for content id"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Parse and set Content-id from path */
        status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                            (uint8_t*)f_request_path_map[map_index].path_str,
                            PPS_CI_INDICATOR_CHAR, content_id);
        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to extract content-id"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (count < max_count)
        {
            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            ppm_params[count].params.content_identifier = content_id;
            count++;

            content_id = NULL;
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Not enough memory"));
            break;
        }

        status = VWSS_API_STATUS_OK;
        *num_params = count;
        *p_ppm_params = ppm_params;

    } while(0);

    if (status != VWSS_API_STATUS_OK)
    {
        VWSS_SAFE_FREE(content_id);

        if (ppm_params != NULL)
        {
            DestroyPPMRequestParams(ppm_params, count);
            ppm_params = NULL;
        }
    }

    if (json_root != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        json_root = NULL;
    }

    if (sysutil_ctx != NULL)
    {
        VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        sysutil_ctx = NULL;
    }

    return status ;
}

/* @brief : Destroy PPM params */
static SYSTEM_STATUS DestroyBookmarkRequestParam(
                                PPM_API_BOOKMARK_OPERATION_INFO           *p_bookmark_info)
{
    PPM_API_ADD_BOOKMARK_INFO *p_add_bookmark_info = NULL;
    PPM_API_REMOVE_BOOKMARK_INFO *p_rem_bookmark_info = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();
    if (p_bookmark_info != NULL)
    {
        if (p_bookmark_info->operation_type == PPM_API_BOOKMARK_OPERATION_TYPE_ADD)
        {
            p_add_bookmark_info = p_bookmark_info->operation_param.add_bookmark;
            if (p_add_bookmark_info != NULL)
            {
                VWSS_SAFE_FREE(p_add_bookmark_info->annotation.pString);
                VWSS_SAFE_FREE(p_add_bookmark_info->snapshot_uri.pString);
                VWSS_SAFE_FREE(p_add_bookmark_info);
            }
        }
        else if (p_bookmark_info->operation_type == PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE)
        {
            p_rem_bookmark_info = p_bookmark_info->operation_param.remove_bookmark;
            if (p_rem_bookmark_info != NULL)
            {
                VWSS_SAFE_FREE(p_rem_bookmark_info->bookmark_identifier.pString);
                VWSS_SAFE_FREE(p_rem_bookmark_info);
            }
        }
        else
        {
            VWSS_LOG_INFO(("Invalid Bookmark operation"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        VWSS_SAFE_FREE(p_bookmark_info);
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

#endif /* ENABLE_RCE_SUPPORT */

/*Update Operation JSON params mapping */
static SYSTEM_STATUS MapJsonPayloadUpdateParams(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                PPM_API_PARAMETER             **p_ppm_params,
                                uint32_t                       *num_params,
                                uint32_t                        map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t *content_id = NULL;
    uint32_t count = 0, max_count = MAX_BOOKING_PARAMS;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    PPM_API_PARAMETER *ppm_params = NULL;
    uint8_t trans_queue_pos[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    do {
        /* 01. Parse payload buffer to JSON */
        json_root =
            VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)request_params->payload);

        if ((NULL == json_root) &&
            (f_request_path_map[map_index].request_type != SP_PPM_REQ_TYPE_UPDATE_QUEUE_POSITION))
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed"));
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        /* 02. Alocate memory for PPM params */
        ppm_params = VWS_calloc(max_count, sizeof(PPM_API_PARAMETER));

        if (NULL == ppm_params)
        {
            VWSS_LOG_ERROR(("Memory allocation failed for ppm params"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* 03. Parse Json */
        if (NULL != json_root)
        {
            count = max_count;
            status = StartJSONParse(request_params, json_root, ppm_params, &count);

            VWSS_LOG_INFO(("parse status = [%d], param count = [%d]", status, count));

            if (VWSS_API_STATUS_OK != status)
            {
                VWSS_LOG_ERROR(("JSON param parse failed"));
                break;
            }
        }

        if (count < max_count)
        {
            content_id = VWS_alloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (content_id == NULL)
            {
                VWSS_LOG_ERROR(("Failed to allocate memory for content id"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }

            if(f_request_path_map[map_index].request_type
                != SP_PPM_REQ_TYPE_UPDATE_QUEUE_POSITION)
            {
                status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                    (uint8_t*)f_request_path_map[map_index].path_str,
                                    PPS_CI_INDICATOR_CHAR,content_id);
                if (status != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed to extract content-id"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                /* Sending Transcode Item Id as Content Id */
                status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                    (uint8_t*)f_request_path_map[map_index].path_str,
                                    PPS_PROFILE_INDICATOR_CHAR,content_id);
                if (status != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed to extract Transcode Item-id"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
            ppm_params[count].params.content_identifier = content_id;
            count++;
        }

        if (count >= max_count)
        {
            VWSS_LOG_ERROR(("Not enough parameters allocated."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        ppm_params[count].item_indx = 0;
        ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
        ppm_params[count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        count++;

        /* Adding appropriate params for PPM request type */
        if (f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_DELETE_RECURRENCE)
        {
            if (count >= max_count)
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("Not enough memory"));
                break;
            }

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
            ppm_params[count].params.update_type = PPM_API_BOOKING_UPDATE_TYPE_SERIES_TO_RECORD;
            count++;
        }
        else if(f_request_path_map[map_index].request_type
            == SP_PPM_REQ_TYPE_UPDATE_QUEUE_POSITION)
        {
            status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path,
                                (uint8_t*)f_request_path_map[map_index].path_str,
                                PPS_TRANS_QUEUE_POS_INDICATOR_CHAR, trans_queue_pos);
            if (status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("Failed to extract Transcode Item-id"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            ppm_params[count].item_indx = 0;
            ppm_params[count].parameter_type = PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE;
            ppm_params[count].params.queue_pos = atoi((char *)trans_queue_pos);
            count++;
        }

        /* 05. Update return params */
        *num_params = count;
        *p_ppm_params = ppm_params;
        status = VWSS_API_STATUS_OK;

    } while(false);

    /* In case if param mapping fails destroy params */
    if (VWSS_API_STATUS_OK != status)
    {
        VWSS_SAFE_FREE(content_id);
        DestroyPPMRequestParams(ppm_params, count);
        ppm_params = NULL;
    }

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* @brief : Get index of request in f_request_path_map table */
static SYSTEM_STATUS GetRequestMapIndex(
                                VWSS_SP_REQUEST_PARAMS         *request_params,
                                uint32_t                       *map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;
    uint8_t content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    for (idx = 0; idx < NELEMENTS(f_request_path_map); idx++)
    {
        if (!strncmp(f_request_path_map[idx].method, (char *)request_params->method,
                     strlen(f_request_path_map[idx].method)))
        {
            /* VWSS_UTIL_GetTokenUsingIndicator returns ok only in case there is a match between request params and reference string.*/
            /*content_id is not used right now. Can be used later to be stored in the context structure.*/
            status = VWSS_UTIL_GetTokenUsingIndicator(request_params->path, (uint8_t*)f_request_path_map[idx].path_str,PPS_CI_INDICATOR_CHAR,content_id);
            if(status == VWSS_API_STATUS_OK)
            {
               *map_index = idx;
                break;
            }
        }
    }

    VWSS_LOG_INFO(("Request path map index = [%u], status = [%d]",
                    *map_index, status));
    return (status);
}

static SYSTEM_STATUS ExecuteRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t map_index = 0;
    PPM_API_PARAMETER *ppm_param = NULL;                /* ppm params */
    uint32_t count = 0;                                 /* ppm_parm count */
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_HELPER_PARAMS ppm_helper_params = { 0 };
    int param_index = 0;
    bool is_content_identifier_found = FALSE;

    VWSS_LOG_FN_ENTRY();

    ppm_helper_params.client_handle = (PPM_API_CLIENT_HANDLE) GetPPMClientHandle();

    /* 01. Check if VWS is registered with PPM to execute request */
    if (PPM_API_INVALID_HANDLE == ppm_helper_params.client_handle)
    {
        VWSS_LOG_INFO(("VWS not registered with PPM, cannot execute request"));
    }
    /* 02. Get request map index */
    else if (VWSS_API_STATUS_OK != GetRequestMapIndex(request_params, &map_index))
    {
        VWSS_LOG_INFO(("Unable to identify pps request"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        /* TODO: Validate Query Payload for mandatory fields before parsing */
        /* 03. Get request params */
        if ((map_index < NELEMENTS(f_request_path_map)) && (NULL != f_request_path_map[map_index].process_path))
        {
            status =
                f_request_path_map[map_index].process_path(request_params,
                                                           &ppm_param, &count,map_index);
        }
        else
        {
            /* This request is not yet implemented */
            VWSS_LOG_INFO(("Request not implemented [%s]", request_params->path));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }

        if(status == VWSS_API_STATUS_OK)
        {
            status = ParseQueryString(request_params, ppm_param, &count, map_index);
            VWSS_LOG_INFO(("Query parse statue [%d]", status));
        }

        /* 03. Execute PPM request */
        if (status == VWSS_API_STATUS_OK)
        {
            /* content identifier information is not passed for fetch type of operation.
                So check is not mandated for fetch type of operation*/
            if (f_request_path_map[map_index].operation_type != PPM_API_REQUEST_OPERATION_TYPE_FETCH)
            {
                /* Check if mandatory PPM param content_identifier is filled */
                for ( ; param_index < count; param_index++)
                {
                    if (ppm_param[param_index].parameter_type == PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER)
                    {
                        is_content_identifier_found = TRUE;
                        break;
                    }
                }

                if ( !is_content_identifier_found )
                {
                    VWSS_LOG_ERROR(("Mandatory param content_identifier is missing"));
                    status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                }
            }

            if (status == VWSS_API_STATUS_OK)
            {
                ppm_helper_params.operation_type =
                        f_request_path_map[map_index].operation_type;
                ppm_helper_params.ppm_params = ppm_param;
                ppm_helper_params.count = count;
                ppm_helper_params.response_clbk = PPMExecuteResponseListener;
                ppm_helper_params.tag = request_params;

                if (PPM_API_STATUS_OK !=
                    PPM_HELPER_Execute(&ppm_helper_params, &request_handle))
                {
                    status = VWSS_API_STATUS_ERROR;
                }
                else
                {
                    VWSS_LOG_INFO(("PPM_HELPER_Execute success!!"));
                }
            }

            VWSS_LOG_INFO(("New VWSS request_handle = [%u], status = [%d]",
                           request_handle, status));
        }
    }

    if (NULL != ppm_param)
    {
        DestroyPPMRequestParams(ppm_param, count);
        ppm_param = NULL;
    }

    return status;
}

/* @brief : Destroy PPM params */
static SYSTEM_STATUS DestroyPPMRequestParams(PPM_API_PARAMETER *ppm_param, uint32_t count)
{
    uint32_t idx = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    if ((NULL == ppm_param) || !count )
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
         case PPM_API_PARAMETER_TYPE_TBR_INFO:
            VWSS_SAFE_FREE(ppm_param[idx].params.tbr_info);
            break;
         case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
            VWSS_SAFE_FREE(ppm_param[idx].params.collection_title.pString);
            ppm_param[idx].params.collection_title.string_len = 0;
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
            VWSS_SAFE_FREE(ppm_param[idx].params.ip_event_info);
            break;
        case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
            VWSS_SAFE_FREE(ppm_param[idx].params.session_config);
            break;

         /* future iteration */
         /*
         case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
         case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
         case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
         case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
            break;
         */
        case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
            VWSS_SAFE_FREE(ppm_param[idx].params.dvb_event_info->event_name->pString);
            VWSS_SAFE_FREE(ppm_param[idx].params.dvb_event_info->event_name);
            if (NULL != ppm_param[idx].params.dvb_event_info->ext_event_desc)
            {
                VWSS_SAFE_FREE(ppm_param[idx].params.dvb_event_info->ext_event_desc->pString);
                VWSS_SAFE_FREE(ppm_param[idx].params.dvb_event_info->ext_event_desc);
            }
            VWSS_SAFE_FREE(ppm_param[idx].params.dvb_event_info);
            break;
#ifdef ENABLE_RCE_SUPPORT
         case PPM_API_PARAMETER_TYPE_BOOKMARK_INFO:
            if (ppm_param[idx].params.bookmark_info != NULL)
            {
                (void)DestroyBookmarkRequestParam(ppm_param[idx].params.bookmark_info);
            }
            break;
#endif /* ENABLE_RCE_SUPPORT */
         case PPM_API_PARAMETER_TYPE_MEDIA_INFO:
            VWSS_SAFE_FREE(ppm_param[idx].params.media_info->media_data[0].media_uri->pString);
            VWSS_SAFE_FREE(ppm_param[idx].params.media_info->media_data[0].media_uri);
            VWSS_SAFE_FREE(ppm_param[idx].params.media_info);
            break;
         case PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES:
            VWSS_SAFE_FREE(ppm_param[idx].params.lang_codes.pString);
            break;
         default:
            break;
        }
    }

    VWS_free(ppm_param);

    VWSS_LOG_INFO(("DestroyPPMRequestParams -- Exit"));

    return status;
}

/* brief : PPM response listener */
static PPM_API_STATUS PPMExecuteResponseListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    VWSS_SP_REQUEST_PARAMS *params = (VWSS_SP_REQUEST_PARAMS *)user_tag;
    char additionalHeader[MAX_HTTP_RESP_ADD_HEADER_LEN] = {0};
    char json_resp[MAX_HTTP_RESP_PAYLOAD_LEN] = {0};
    uint32_t map_index = 0;
    int http_status_code = 0;
#ifdef ENABLE_RCE_SUPPORT
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    int additional_header_len = MAX_HTTP_RESP_ADD_HEADER_LEN;
#endif
    uint8_t device_id[PATH_KEYWORD_LENGTH] = {0};
    uint32_t offset = 0;


    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("PPM Execute Response Listener with STATUS[%d]", status));

    /*
    WARNING : Doing vwss functionality in PPM context is not correct.
    TODO    : Posting self post from here to do vwss functioanlity.......
    */

    sys_status = GetRequestMapIndex(params, &map_index);

    do
    {
        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to obtain request type"));
            AddErrorMsgToJsonResp((UBYTE *)JSON_ERR_CODE_500,(UBYTE *)"500 Internal Server Error",json_resp);
            http_status_code = VWSS_SP_HTTP_CODE_500;
            break;
        }

        if(map_index >= NELEMENTS(f_request_path_map))
        {
            VWSS_LOG_ERROR(("No proper map_index request params"));
            AddErrorMsgToJsonResp((UBYTE *)JSON_ERR_CODE_500,(UBYTE *)"500 Internal Server Error",json_resp);
            http_status_code = VWSS_SP_HTTP_CODE_500;
            break;
        }

        if( (status == PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT) ||
            (status == PPM_API_REQUEST_STATUS_DISK_SPACE_CONFLICT_DETECTED) ||
            (status == PPM_API_REQUEST_STATUS_TUNER_CONFLICT_DETECTED) ||
            (status == PPM_API_REQUEST_STATUS_PVR_CONFLICTS) )
        {
            VWSS_LOG_ERROR(("Booking failed due to conflict !!!! status [%d]", status));
            AddErrorMsgToJsonResp((UBYTE *)JSON_FORBIDDEN_CODE_403,(UBYTE *)"403 Forbidden Error",json_resp);
            http_status_code = VWSS_SP_HTTP_CODE_403;
            break;
        }

        if (status != PPM_API_REQUEST_STATUS_OK)
        {
            VWSS_LOG_ERROR(("PPM Operation failed"));
            AddErrorMsgToJsonResp((UBYTE *)JSON_ERR_CODE_500,(UBYTE *)"500 Internal Server Error",json_resp);
            http_status_code = VWSS_SP_HTTP_CODE_500;
            break;
        }

        /* Add operation */
        if (f_request_path_map[map_index].operation_type == PPM_API_REQUEST_OPERATION_TYPE_ADD)
        {
            if ((extra_info != NULL)
                && (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == extra_info->type)
                && (NULL != extra_info->info.dest_identifier))
            {
                sprintf((char *)additionalHeader, "Location: %s\r\nAccess-Control-Expose-Headers: Location\r\n",
                         extra_info->info.dest_identifier);
            }
            http_status_code = VWSS_SP_HTTP_CODE_201;
        }

        /* Update Operation */
        if (f_request_path_map[map_index].operation_type == PPM_API_REQUEST_OPERATION_TYPE_UPDATE)
        {
#ifdef ENABLE_RCE_SUPPORT
            /* Check wether Add-Bookmark Update Request */
            if ((!strncmp(f_request_path_map[map_index].path_str,(char*)ADD_BOOKMARK_REQUEST_PATH_STRING, strlen((char*)ADD_BOOKMARK_REQUEST_PATH_STRING))) &&
                (!strncmp((char *)params->method, HTTP_REQ_POST, strlen(HTTP_REQ_POST))))
            {
                if ((extra_info != NULL) &&
                    (extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER) &&
                    (extra_info->info.dest_identifier))
                {
                    VWSS_LOG_INFO(("PPM Bookmark Id generated: %s\n", extra_info->info.dest_identifier));

                    VWSS_UTIL_GetTokenUsingIndicator(params->path,
                                        (uint8_t*)f_request_path_map[map_index].path_str,
                                        PPS_CI_INDICATOR_CHAR, content_identifier);
                    http_status_code = VWSS_SP_HTTP_CODE_201;
                    sprintf(additionalHeader, "Location: ");

                    /* Frame Bookmark URI */
                    (void) DPA_JSON_FrameUri(DPA_JSON_URI_TYPE_PPS_BOOKMARK, content_identifier,
                                             extra_info->info.dest_identifier,
                                             (UBYTE*)(additionalHeader + strlen(additionalHeader)), (USHORT*)&additional_header_len);
                    strcat(additionalHeader,"\r\n");
                }
                else
                {
                    VWSS_LOG_ERROR(("Bookmark identifier not set in PPM response."));
                    AddErrorMsgToJsonResp((UBYTE *)JSON_ERR_CODE_500,(UBYTE *)"500 Internal Server Error",json_resp);
                    http_status_code = VWSS_SP_HTTP_CODE_500;
                }
            }
            else
#endif /* ENABLE_RCE_SUPPORT */
            {
                /* Non Add-Bookmark Update request. */
                http_status_code = VWSS_SP_HTTP_CODE_200;
            }
            break;
        }

        /* Cancel operation */
        if (f_request_path_map[map_index].operation_type == PPM_API_REQUEST_OPERATION_TYPE_CANCEL)
        {
            http_status_code = VWSS_SP_HTTP_CODE_200;
            break;
        }

        /* Fetch Operation*/
        if (f_request_path_map[map_index].operation_type == PPM_API_REQUEST_OPERATION_TYPE_FETCH)
        {
            if (extra_info == NULL)
            {
                VWSS_LOG_ERROR(("Failed in getting disk details"));
                AddErrorMsgToJsonResp((UBYTE *)JSON_ERR_CODE_500,(UBYTE *)"500 Internal Server Error",json_resp);
                http_status_code = VWSS_SP_HTTP_CODE_500;
            }
            else if (extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS)
            {
                VWSS_UTIL_GetTokenUsingIndicator(params->path,(uint8_t *)PPS_REQ_PVR_INFO_WITH_DEVICE_ID,PPS_CI_INDICATOR_CHAR,device_id);
                VWSS_LOG_INFO(("device_id: %s", (char *)device_id));

                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            "{\""JSON_FIELD_URI"\": \"%s\"", params->path);
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_PPS_DEVICE_ID"\": \"%s\"", device_id);
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_FREE_DISK_SPACE"\": %lld", extra_info->info.disk_details.free_duration);
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_TOTAL_DISK_SPACE"\": %lld", extra_info->info.disk_details.total_duration);
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_BOOKED_DISK_SPACE"\": %lld", extra_info->info.disk_details.booked_duration);

                /* Below fields are populated with dummy values.
                    TODO : Has to be filled with proper values*/

                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_PPS_REQUIRE_SYNC"\": %s", "false");
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_PPS_IS_SYNC"\": %s", "true");
                offset += snprintf((char*)(json_resp+offset), (MAX_HTTP_RESP_PAYLOAD_LEN- offset),
                            ",\""JSON_FIELD_PPS_LAST_SYNC"\":\"%s\"}", "2015-08-17T12:00:00Z");
                http_status_code = VWSS_SP_HTTP_CODE_200;
            }
            break;
        }

    }while (0);

    VWSS_LOG_INFO(("VWSS request_handle [%u] Response : resp_text = [%s], additionalHeader = [%s]",
                   request_handle, json_resp, additionalHeader));

    if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
    {
        VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
    }

    PPSHttpResponse(params, http_status_code, json_resp, additionalHeader);

    return (PPM_API_STATUS_OK);
}

/* @brief : Post HTTP response */
static void PPSHttpResponse(    VWSS_SP_REQUEST_PARAMS         *sp_req_params,
                                uint16_t                        http_status_code,
                                char                           *respBuffer,
                                char                           *additionalHeader)
{
    VWSS_SP_REQUEST_PARAMS *params = (VWSS_SP_REQUEST_PARAMS *)sp_req_params;

    params->response_callback(params->user_data, http_status_code, strlen(respBuffer),
                              VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, additionalHeader,
                              respBuffer, (strlen(respBuffer)), false);
}

static void AddErrorMsgToJsonResp(UBYTE *code,UBYTE *error_msg, char *json_resp)
{
    uint32_t offset = 0;

    if (json_resp && code && error_msg)
    {
        offset += snprintf((char*)(json_resp+offset), MAX_HTTP_RESP_PAYLOAD_LEN,
                                    "{\""JSON_ERROR_FIELD_CODE"\": \"%s\"", code);

        offset += snprintf((char*)(json_resp+offset), MAX_HTTP_RESP_PAYLOAD_LEN,
                                    ",\""JSON_ERROR_FIELD_MESSAGE"\": \"%s\"}",error_msg);
    }
}

/* TODO : Do not Delete ! Followig code is future referece */
#if 0
void GetContentLocatorFromSRC(uint8_t *src_str, LOCATOR *loc )
{
    /* dvbEvent(dvb://onid.tsid.sid;eid) */
    if ((!strncmp(src_str, DVB_PREFIX, strlen(DVB_PREFIX))) &&
        (strchr(src_str, SEPERATOR_SEMICOLON)))
    {
        DVB_EVENT_REF event_ref = {0};

        sscanf(src_str, "dvb://%hu.%hu.%hu;%hu", &(event_ref.original_network_id),
                                                 &(event_ref.transport_stream_id),
                                                 &(event_ref.service_id),
                                                 &(event_ref.event_id));

        loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        loc->loc.evt_ref.event_id = event_ref.event_id;
        loc->loc.evt_ref.service_id = event_ref.service_id;
        loc->loc.evt_ref.transport_stream_id = event_ref.transport_stream_id;
        loc->loc.evt_ref.original_network_id = event_ref.original_network_id;
    }
    else if (strncmp(src_str, DVB_PREFIX, strlen(DVB_PREFIX)) == 0)
    {   /* ServRef(dvb://onid.tsid.sid) */
        SERVICE_REF serv_ref = {0};

        sscanf(src_str, "dvb://%hu.%hu.%hu", &(serv_ref.original_network_id),
                                             &(serv_ref.transport_stream_id),
                                             &(serv_ref.service_id));

        loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        loc->loc.srv_ref.service_id = serv_ref.service_id;
        loc->loc.srv_ref.transport_stream_id = serv_ref.transport_stream_id;
        loc->loc.srv_ref.original_network_id = serv_ref.original_network_id;
    }
    else
    {
        /* do nothing */
    }
}

static SYSTEM_STATUS SetLastViewedPositionParam(uint8_t *last_position_time,
                                                PPM_API_PARAMETER *params,
                                                uint8_t *no_of_param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_INFO(("SetLastViewedPositionParam"));
    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION;
    params[*no_of_param].params.last_viewed_position =
            VWSS_UTIL_GetStringUTCTimeInEpochTime(last_position_time);
    (*no_of_param)++;

    return status;
}

static SYSTEM_STATUS SetTBRInfoParam(SYSTEMUTIL_JSON_Item json_item,
                                     uint8_t *dvb_or_content_ref,
                                     PPM_API_TBR_INFO *tbr_info,
                                     uint8_t *service_name,
                                     PPM_API_STRING *title,
                                     PPM_API_PARAMETER *params,
                                     uint8_t *no_of_param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint8_t recurrence[RECURRENCE_LENGTH] = {0};
    uint8_t start_time[TIME_FORMAT_LENGTH] = {0};
    uint8_t end_time[TIME_FORMAT_LENGTH] = {0};

    VWSS_LOG_INFO(("SetTBRInfoParam"));

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
                                            json_item, "startTime", &start_time))
    {
        VWSS_LOG_ERROR(("startTime not passed..."));
    }

    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
                                            json_item, "endTime", &end_time))
    {
        VWSS_LOG_ERROR(("endTime not passed..."));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
                                            json_item, "title", &service_name))
    {
        GetServiceNameFromDB(dvb_or_content_ref, service_name);
    }

    if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(
                                            json_item, "recurrence", &recurrence))
    {
        if (!strcmp(recurrence, "DAILY"))
        {
            tbr_info->time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
        }
        else if (!strcmp(recurrence, "WEEKLY"))
        {
            tbr_info->time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKLY;
        }
        else if (!strcmp(recurrence, "WEEKDAYS") || !strcmp(recurrence, "WEEKDAY")) //In PPS docs both are specified
        {
            tbr_info->time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY;
        }
        else if (!strcmp(recurrence, "WEEKENDS") || !strcmp(recurrence, "WEEKEND")) //In PPS docs both are specified
        {
            tbr_info->time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_WEEKEND;
        }
        else
        {
            tbr_info->time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_START;
        }
    }
    tbr_info->start_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime(start_time);
    tbr_info->expiry_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime(end_time);
    tbr_info->duration = tbr_info->expiry_date_time - tbr_info->start_date_time;
    title->pString = service_name;
    title->string_len = strlen(service_name);
    tbr_info->title = title;

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[*no_of_param].params.tbr_info = (PPM_API_TBR_INFO *)tbr_info;
    (*no_of_param)++;

    return status;
}

static SYSTEM_STATUS GetBookingStrategyFromBookingFlags(int32_t booking_flags,
                                    PPM_API_BOOKING_STRATEGY *booking_strategy)
{
    VWSS_LOG_INFO(("GetBookingStrategyFromBookingFlags"));
    if ((booking_flags >> 1) & 1)
    {
        *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
    }
    else
    {
        *booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetContentIdentifierParamFromREF(uint8_t *dvb_or_content_ref,
                                                      uint8_t *content_identifier,
                                                      PPM_API_PARAMETER *params,
                                                      uint8_t *no_of_param)
{
    VWSS_UTIL_GetContentIdentifer(dvb_or_content_ref, content_identifier);
    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[*no_of_param].params.content_identifier = content_identifier;
    VWSS_LOG_INFO(("SetContentIdentifierParamFromREF [%s]",
                   params[*no_of_param].params.content_identifier));
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetContentIdentifierParam(uint8_t *content_identifier,
                                               PPM_API_PARAMETER *params,
                                               uint8_t *no_of_param)
{
    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[*no_of_param].params.content_identifier = content_identifier;
    VWSS_LOG_INFO(("SetContentIdentifierParam:[%s][%s]",
                   params[*no_of_param].params.content_identifier, content_identifier));
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetBookingRecurrenceParam(uint8_t *recurrence,
                                        PPM_API_PARAMETER *params,
                                        uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetBookingRecurrenceParam[%s]", recurrence));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    if (!strcmp(recurrence, "SERIES"))
    {
       params[*no_of_param].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
    }
    else if (!strcmp(recurrence, "SHOW"))
    {
       params[*no_of_param].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
    }
    else //if (!strcmp(recurrence, "NONE")) //default is none if application wont pass any thing...
    {
       params[*no_of_param].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
    }
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetPvrParam(PPM_API_TARGET_TYPE target_type,
                                 PPM_API_PARAMETER *params,
                                 uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetPvrParam[%d]", target_type));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[*no_of_param].params.target_type = target_type;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetBookingTypeParam(PPM_API_BOOKING_TYPE book_type,
                                         PPM_API_PARAMETER *params,
                                         uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetBookingTypeParam[%d]", book_type));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[*no_of_param].params.booking_type = book_type;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetLockParam(bool lock_flag,
                                  PPM_API_PARAMETER *params,
                                  uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetLockParam[%d]", lock_flag));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[*no_of_param].params.keep = lock_flag;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetKeepParam(bool keep_flag,
                                  PPM_API_PARAMETER *params,
                                  uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetKeepParam[%d]", keep_flag));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[*no_of_param].params.keep = keep_flag;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}
static SYSTEM_STATUS SetAutoTuneParam(bool auto_tune,
                                  PPM_API_PARAMETER *params,
                                  uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetAutoTuneParam[%d]", auto_tune));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[*no_of_param].params.is_autotune = auto_tune;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS SetBookingCancellationType(PPM_API_CANCELLATION_TYPE cancel_type,
                                                PPM_API_PARAMETER *params,
                                                uint8_t *no_of_param)
{
    VWSS_LOG_INFO(("SetBookingCancellationType[%d]", cancel_type));

    params[*no_of_param].item_indx = 0;
    params[*no_of_param].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[*no_of_param].params.booking_type = cancel_type;
    (*no_of_param)++;

    return VWSS_API_STATUS_OK;
}

Code for Catalog management.............
move to next sprint...

static SYSTEM_STATUS SetCatalogLastPlay(PPM_API_REQUEST_HANDLE  request_handle,
                                        SP_PPM_PARAMS *path_params,
                                        VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS cu_status = ERROR;
    uint16_t no_of_params = 0;
    PPM_API_PARAMETER params[MAX_NO_OF_PPM_PARAMETERS];
    uint8_t last_play_time[TIME_FORMAT_LENGTH] = {0};

    VWSS_LOG_INFO(("SetCatalogLastPlay -- Entry\n"));
    if (path_params->content_identifier == NULL ||
            request_params->payload == NULL || request_params->payload_length < 1)
    {
        VWSS_LOG_INFO(("Invalid Params.."));
        return VWSS_API_STATUS_ERROR;
    }

    strncpy(last_play_time, request_params->payload, request_params->payload_length);
    params[no_of_params].item_indx = 0;
    params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[no_of_params].params.content_identifier = path_params->content_identifier;
    VWSS_LOG_INFO(("CATALOG LASTPOSITION CONTENTIDENTIFIER:[%s][%s] STATUS[%d]\n\n",
        params[no_of_params].params.content_identifier, path_params->content_identifier, cu_status));
    no_of_params++;

    VWSS_LOG_INFO(("No of parameters Set[%d]\n", no_of_params));
    if (PPM_API_STATUS_OK != PPM_API_SetParameters(request_handle, no_of_params, &params))
    {
        VWSS_LOG_ERROR(("Setting of catalog last Play failed "));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("SetCatalogLastPlay -- EXIT status[%d]\n", status));
    return status;
}

static SYSTEM_STATUS SetListsParams(PPM_API_REQUEST_HANDLE  request_handle,
                                        SP_PPM_PARAMS *path_params,
                                        VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint8_t dvb_or_content_ref[DVB_OR_CONTENT_REF_LENGTH];
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint16_t no_of_params = 0;
    PPM_API_PARAMETER params[MAX_NO_OF_PPM_PARAMETERS];
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_post_payload = NULL;

    VWSS_LOG_INFO(("SetListsParams -- Entry"));
    if (NULL == (json_post_payload = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                                        request_params->payload)))
    {
        VWSS_LOG_WARN(("VWSS_UTIL_InitSystemUtilJson Failed..."));
    }
    else if((VWSS_API_STATUS_OK !=
            GetJSONValue(json_post_payload, "scheduleInstanceId",
                SYSTEMUTIL_JSON_ITEM_TYPE_STRING, dvb_or_content_ref))
            && (VWSS_API_STATUS_OK != GetJSONValue(json_post_payload, "dvbEvent",
                SYSTEMUTIL_JSON_ITEM_TYPE_STRING, dvb_or_content_ref)))
    {
        VWSS_LOG_ERROR(("GetJSONValue Failed for scheduleInstanceId/dvbEvent"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        params[no_of_params].item_indx = 0;
        params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        GetContentIdentifer(&dvb_or_content_ref, &content_identifier);
        params[no_of_params].params.content_identifier = &content_identifier;
        VWSS_LOG_INFO(("CONTENTIDENTIFIER:[%s][%s]\n\n",
            params[no_of_params].params.content_identifier, content_identifier));
        no_of_params++;

        params[no_of_params].item_indx = 0;
        params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
        params[no_of_params].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
        no_of_params++;

        VWSS_LOG_INFO(("No of parameters Set[%d]\n", no_of_params));
        if (PPM_API_STATUS_OK != PPM_API_SetParameters(request_handle, no_of_params, &params))
        {
            VWSS_LOG_ERROR(("Setting of reminder failed "));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
    VWSS_LOG_INFO(("SetListsParams -- Exit status[%d]", status));
    return status;
}

static SYSTEM_STATUS SetCatalogManagementParameters(PPM_API_REQUEST_HANDLE  request_handle,
                                              SP_PPM_PARAMS *path_params,
                                              VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS cu_status = ERROR;
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint16_t no_of_params = 0;
    PPM_API_PARAMETER params[MAX_NO_OF_PPM_PARAMETERS];
    PPM_API_SESSION_CONTROL_DATA session_data = {0};

    VWSS_LOG_INFO(("SetCatalogManagentParameters -- Entry\n"));
    if (path_params->catalog_id < 0 || request_params->payload == NULL
        || request_params->payload_length < 1 ||
        (strncmp(request_params->payload, "stop", request_params->payload_length)
        && strncmp(request_params->payload, "pause", request_params->payload_length)
        && strncmp(request_params->payload, "continue", request_params->payload_length)))
    {
        VWSS_LOG_INFO(("Invalid Params.."));
        return VWSS_API_STATUS_ERROR;
    }

    cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS,
                                           CU_CONTENT_TYPE_PVR,
                                           path_params->catalog_id,
                                           &content_identifier,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    params[no_of_params].item_indx = 0;
    params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[no_of_params].params.content_identifier = &content_identifier;
    VWSS_LOG_INFO(("CATALOG MANAGEMENT CONTENTIDENTIFIER:[%s][%s] STATUS[%d]\n\n",
        params[no_of_params].params.content_identifier, content_identifier, cu_status));
    no_of_params++;

    //TODO: Identify the request type booking/Pdl,downloading
    if (!strncmp(request_params->payload, STOP, request_params->payload_length))
    {
        params[no_of_params].item_indx = 0;
        params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
        params[no_of_params].params.cancellation_type = PPM_API_CANCELLATION_TYPE_STOP_ITEM;
        no_of_params++;
    }
    else if (1)
    {
        if (!strncmp(request_params->payload, STOP, request_params->payload_length))
        {
            session_data.operation_type = PPM_API_SESSION_CONTROL_TYPE_STOP;
            session_data.data.stop_option = PPM_API_SESSION_STOP_OPTION_NORMAL;
        }
        else if (!strncmp(request_params->payload, PAUSE, request_params->payload_length))
        {
            session_data.operation_type = PPM_API_SESSION_CONTROL_TYPE_PAUSE;
            session_data.data.pause_option = PPM_API_SESSION_PAUSE_OPTION_STOPPED_BY_USER;
        }
        else if (!strncmp(request_params->payload, CONTINUE, request_params->payload_length))
        {
            session_data.operation_type = PPM_API_SESSION_CONTROL_TYPE_START;
            session_data.data.start_option = PPM_API_SESSION_START_OPTION_START_NOW;
        }
        params[no_of_params].item_indx = 0;
        params[no_of_params].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        params[no_of_params].params.data = &session_data;
        no_of_params++;
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid item type."));
    }

    VWSS_LOG_INFO(("No of parameters Set[%d]\n", no_of_params));
    if (PPM_API_STATUS_OK != PPM_API_SetParameters(request_handle, no_of_params, &params))
    {
        VWSS_LOG_ERROR(("Setting of catalog Managent failed "));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("SetCatalogManagentParameters -- Exit STATUS[%d]\n", status));
    return status;
}
#endif

/*****************************************************************************
 *  Function Name :  ParseQueryString
 *****************************************************************************/
 /*!
 *  \brief parse filter information from input url
 *
 *  \param[IN] request_params: input in the form of url
 *
 *  \param[OUT] ppm_params: struct to fill information from request_params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ParseQueryString(VWSS_SP_REQUEST_PARAMS      *request_params,
                                      PPM_API_PARAMETER           *ppm_params,
                                      uint32_t                    *num_params,
                                      uint32_t                    map_index)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT param_name_len  = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;

    VWSS_LOG_FN_ENTRY();

    if((NULL != request_params->query) && ((request_params->query_length-1) > 0) && (map_index < NELEMENTS(f_request_path_map)))
    {
        do
        {
            VWS_UTIL_ParseRestfulQueryString(request_params->query,
                                                    request_params->query_length,
                                                    &query_offset,
                                                    &param_name,
                                                    &param_name_len,
                                                    &param_value,
                                                    &param_value_len);

            if(param_value && param_value_len)
            {
#ifdef ENABLE_SYNC_AND_GO
                /* parameter - audioLanguages */
                if(IS_PARAM_PRESENT((char *)param_name,PPS_REQ_QUERY_AUDIO_LANGUAGES,param_name_len))
                {
                    if((f_request_path_map[map_index].request_type == SP_PPM_REQ_TYPE_TRANSCODE_BOOKING) &&
                       (*num_params < MAX_BOOKING_PARAMS))
                    {
                        status = ParseAudioLang(param_value, param_value_len,
                                                &ppm_params[*num_params].params.lang_codes.pString,
                                                &ppm_params[*num_params].params.lang_codes.string_len,
                                                (UBYTE *)",");

                        if(VWSS_API_STATUS_OK == status)
                        {
                            ppm_params[*num_params].item_indx = 0;
                            ppm_params[*num_params].parameter_type = PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES;
                            (*num_params)++;
                        }
                        else
                        {
                            break;
                        }
                    }
                }
                else
#endif /* ENABLE_SYNC_AND_GO */
                {
                    /*Unsupported param - try to run query in degraded mode ignoring this param*/
                    VWSS_LOG_INFO(("Unsupported parameter with values len=%d, name=\"%s\"",
                        param_name_len, param_name));
                }
            }
            else
            {
                /*Unsupported param - try to run query in degraded mode ignoring this param*/
                VWSS_LOG_INFO(("Unsupported parameter with values len=%d, name=\"%s\"",
                    param_name_len, param_name));
            }
       }while (query_offset+1 < request_params->query_length);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

