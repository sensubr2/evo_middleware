/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF LIB
*  Task/Module Name    : SP
*  File Name           :vwss_sp_ref_lib.h
*  Author              : Maudhuri Gautam
*  Originated          : 01-July-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF LIB module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_H__
#define __VWSS_SP_REF_H__

/*!
 *  @ingroup VWSS REF service provider constants
 *  @{
 */

#define MAX_NO_OF_PPM_PARAMETERS        (30)
#define MAX_HTTP_RESP_ADD_HEADER_LEN    (256)
#define PATH_KEYWORD_LENGTH             (32)
#define TIME_FORMAT_LENGTH              (32)
#define DVB_OR_CONTENT_REF_LENGTH       (32)
#define RECURRENCE_LENGTH               (32)
#define MAX_ERROR_ID_LENGTH             (128)
#define MAX_ERROR_TEXT_LENGTH           (256)

#ifndef NELEMENTS
#define NELEMENTS(array)                ((sizeof(array)/sizeof(array[0])))
#endif

#define REF_PROG_ID_DEC_PATH                        "programid://%lu"
#define REF_REQ_PATH_AGG_LIBRARY                    "/agg/library"
#define REF_REQ_PATH_AGG_LIBRARY_PLANNER            "/agg/library/planner"
#define REF_REQ_PATH_AGG_LIBRARY_RESOLVE_CONFLICT   "/agg/library/resolveConflict"

#define REF_FIELD_BOOKING_TYPE                      "bookingType"
#define REF_FIELD_CONFLICT_DETECT_OPTION            "conflictDetectOption"
#define REF_FIELD_MANUAL_RECORDING_INFO             "manualRecordingInfo"
#define REF_FIELD_STARTDATETIME                     "startDateTime"
#define REF_FIELD_ENDDATETIME                       "endDateTime"
#define REF_FIELD_CHANNEL_ID                        "channelId"
#define REF_FIELD_RECURRANCE                        "recurrance"

#define REF_FIELD_PARENTAL_RATING                   "parentalRating"
#define REF_FIELD_DURATION                          "duration"
#define REF_FIELD_SYNOPSIS                          "synopsis"
#define REF_FIELD_TITLE                             "title"
#define REF_FIELD_GENRE                             "genre"
#define REF_FIELD_THUMBNAIL_URI                     "thumbnailUri"
#define REF_FIELD_MEDIA                             "media"
#define REF_FIELD_URI                               "uri"
#define REF_FIELD_PRODUCTION_YEAR                   "productionYear"
#define REF_FIELD_ACTORS                            "actors"
#define REF_FIELD_DIRECTORS                         "directors"
#define REF_FIELD_START_TIME                        "startTime"

#define TBR_FREQUENCY_TYPE_SINGLE                   "single"
#define TBR_FREQUENCY_TYPE_DAILY                    "day"
#define TBR_FREQUENCY_TYPE_WEEKLY                   "week"
#define TBR_FREQUENCY_TYPE_WEEKEND                  "weekend"
#define TBR_FREQUENCY_TYPE_WEEKDAY                  "weekday"

#define REF_FIELD_TRANSCODING_INFO                  "transcodeProfileId"
#define REF_FIELD_TRANSCODING_BOOKING_ID            "bookingId"
#define REF_FIELD_TRANSCOE_QUEUE_POSITION           "queuePosition"
#define REF_FIELD_AUDIO_LANGUAGES_INFO              "audioLanguages"
#define REF_FIELD_SUBTITLE_LANGUAGES_INFO           "subtitleLanguages"
#define REF_FIELD_TARGETDEVICES                     "targetDevices"
#define REF_FIELD_CONFLICTS                         "conflicts"

#define REF_FIELD_BOOKING_TYPE_MANUAL               "manual"
#define REF_FIELD_BOOKING_TYPE_EVENT                "event"
#define REF_FIELD_BOOKING_TYPE_SEASON               "season"
#define REF_FIELD_BOOKING_TYPE_SHOW                 "show"
#define REF_FIELD_BOOKING_TYPE_VOD                  "vod"
#define REF_FIELD_KEEP                              "keep"
#define REF_FIELD_UPDATE_BOOKING_PROP               "bookingProperties"
#define REF_FIELD_VOD_DOWNLOAD                      "vodBooking"
#define REF_FIELD_BOOKINGS                          "bookings"
#define REF_FIELD_OPERATION                         "operation"
#define REF_FIELD_ID                                "id"
#define REF_FIELD_REMINDERSTATE                     "reminderState"
#define REF_FIELD_REMINDERSTATE_ACCEPT              "accept"

#define REF_MANAGE_BOOKINGS_OP_DELETE               "delete"


#define RESOLVE_CONFLICT_TYPE_BOOKING               "booking"
#define RESOLVE_CONFLICT_TYPE_RECORDING             "recording"
#define REF_FIELD_CONFLICT_INFO                     "conflictInfo"
#define REF_FIELD_CONFLICT_TYPE                     "confType"
#define REF_FIELD_BOOKING_STRATEGY                  "bookingStrategy"
#define RESOLVE_CONFLICT_BOOKING_STRATEGY_REMINDER  "reminder"
#define RESOLVE_CONFLICT_BOOKING_STRATEGY_REMINDER_LENGTH  (8)

#define RESOLVE_CONFLICT_TYPE_BOOKING_LENGTH        (7)
#define RESOLVE_CONFLICT_TYPE_RECORDING_LENGTH      (9)

#define CONFLICT_DETECT_OPTION_NONE                "none"
#define CONFLICT_DETECT_OPTION_MANUAL              "manual"
#define CONFLICT_DETECT_OPTION_AUTOMATIC           "automatic"
#define CONFLICT_DETECT_OPTION_GUARANTEED          "guaranteed"
#define CONFLICT_DETECT_OPTION_REBOOK              "rebook"

#define QUERY_PARAM_CONFLICT_RESPONSE_TYPE         "conflictResponseType"
#define CONFLICT_RESPONSE_TYPE_CONTENT             "content"
#define CONFLICT_RESPONSE_TYPE_BOOKINGS            "bookings"

#define DELETE_SEASON_OPTION                        "deleteSeasonOption=%s"
#define DELETE_SEASON_OPTION_LENGTH                 (19)
#define DELETE_SEASON_OPTION_SEASON                 "season"
#define DELETE_SEASON_OPTION_SEASON_LENGTH          (6)
#define DELETE_SEASON_OPTION_BOOKINGS               "seasonBookings"
#define MAX_SEASON_DELETE_OPTION_LENGTH             (32)
#define DELETE_REMINDER_REQUEST_PATH                "/agg/library/reminders/%s"
#define DELETE_AGG_LIB_REMINDER_REQUEST_PATH_STRING_LENGTH  (24)
#define DELETE_RECORD_RETAIN_BOOKINGS_FILTER        "deleteRecordings"
#define DELETE_SEASON_TRANSCODE_OPTION              "deleteTranscodeSeasonOption"
#define DELETE_EPISODE_SUPPRESSION_FLAG             "suppressionFlag=true"
#define DELETE_EPISODE_SUPPRESSION_FLAG_LENGTH      (20) /* length of 'suppressionFlag=true' */
#define UPDATE_REMINDER_REQUEST_PATH                "/agg/library/reminders/%s"
#define UPDATE_AGG_LIB_REMINDER_REQUEST_PATH_STRING_LENGTH  (24)

#define REF_LANGUAGE_COUNT      (10)

/*This enum defines mask for various fields of request params*/
typedef enum
{
    REF_LIB_REQ_CONTENT_IDENTIFIER_MASK                     = 0x00000001,
    REF_LIB_REQ_TARGET_TYPE_MASK                            = 0x00000002,
    REF_LIB_REQ_IGNORE_CONFLICT_MASK                        = 0x00000004,
    REF_LIB_REQ_BOOKING_TYPE_MASK                           = 0x00000008,
    REF_LIB_REQ_TRANSCODE_PROFILE_ID_MASK                   = 0x000000016,
    REF_LIB_REQ_TBR_INFO_MASK                               = 0x000000032,
    REF_LIB_REQ_BOOKING_UPDATE_TYPE_MASK                    = 0x00000080,
    REF_LIB_REQ_SAVE_FROM_RB_OPTION_MASK                    = 0x00004000,

    /* TODO - Below mask has to be enabled when required in future */
    /*REF_LIB_REQ_BOOKING_RECURRENCE_MASK                   = 0x00000010,
    REF_LIB_REQ_BOOKING_STRATEGY_MASK                       = 0x00000010
    REF_LIB_REQ_BOOKING_PRIORITY_MASK                       = 0x00000040,
    REF_LIB_REQ_CANCELLATION_TYPE_MASK                      = 0x00000100,
    REF_LIB_REQ_TBR_INFO_MASK                               = 0x00000200,
    REF_LIB_REQ_LOCK_OPTION_MASK                            = 0x00000400,
    REF_LIB_REQ_KEEP_OPTION_MASK                            = 0x00000800,
    REF_LIB_REQ_COPY_FLAG_MASK                              = 0x00001000,
    REF_LIB_REQ_AUTO_DELETE_OPTION_MASK                     = 0x00002000,
    REF_LIB_REQ_SAVE_FROM_RB_OPTION_MASK                    = 0x00004000,
    REF_LIB_REQ_TARGET_MASK                                 = 0x00080000,
    REF_LIB_REQ_VIEWED_STATUS_MASK                          = 0x00010000,
    REF_LIB_REQ_LAST_VIEWED_POSITION_MASK                   = 0x00020000,
    REF_LIB_REQ_GROUP_ID_MASK                               = 0x00040000,
    REF_LIB_REQ_FINAL_EXPIRY_DATE_MASK                      = 0x00080000,
    REF_LIB_REQ_PROGRESSIVE_PLAYBACK_OPTION_MASK            = 0x00100000,
    REF_LIB_REQ_SESSION_CONFIGURATION_MASK                  = 0x00200000,
    REF_LIB_REQ_SESSION_CONTROL_DATA_MASK                   = 0x00400000,
    REF_LIB_REQ_IP_EVENT_INFORMATION_MASK                   = 0x00800000,
    REF_LIB_REQ_PURCHASE_INFO_MASK                          = 0x01000000,
    REF_LIB_REQ_DVB_EVENT_INFORMATION_MASK                  = 0x02000000,
    REF_LIB_REQ_FOLDER_ID_MASK                              = 0x04000000,
    REF_LIB_REQ_SERVICE_INFORMATION_MASK                    = 0x08000000,
    REF_LIB_REQ_AUTOTUNE_OPTION_MASK                        = 0x10000000,
    REF_LIB_REQ_COLLECTION_TITLE_MASK                       = 0x20000000,
    REF_LIB_REQ_COLLECTION_MAX_EVENTS_MASK                  = 0x40000000,
    REF_LIB_REQ_PURCHASE_AUXILIARY_DATA_MASK                = 0x80000000,

    REF_LIB_REQ_LINK_EPISODE_TYPE_MASK                      = 0x00000000,
    REF_LIB_REQ_LINK_CHANNEL_TYPE_MASK                      = 0x00000000,

    REF_LIB_REQ_START_GUARD_TIME_MASK                       = 0x00000000,
    REF_LIB_REQ_END_GUARD_TIME_MASK                         = 0x00000000,
    REF_LIB_REQ_USER_PROFILE_ID_MASK                        = 0x00000000,
    REF_LIB_REQ_BOOKMARK_INFO_MASK                          = 0x00000000,
    REF_LIB_REQ_REMINDER_ACCEPTED_MASK                      = 0x00000000,
    REF_LIB_REQ_FETCH_MASK                                  = 0x00000000,
    REF_LIB_REQ_DISK_PARTITION_MASK                         = 0x00000000,
    REF_LIB_REQ_TRANSCODE_ID_MASK                           = 0x00000000,
    REF_LIB_REQ_QUEUE_POS_CHANGE_MASK                       = 0x00000000,
    REF_LIB_REQ_MEDIA_INFO_MASK                             = 0x00000000*/
} REF_LIB_REQ_MASK;

/* */
/* WARNING: Below enum should be insync with VWSS_SP_REQUEST_PATH_MAP f_ref_request_path_map[] */
typedef enum _REF_MAP_REQUEST_WITH_METHOD_AND_PATH_INDEX_
{
    REF_MAP_POST_BOOKINGS = 0,
    REF_MAP_POST_TRANSCODE_BOOKINGS = 1,
    REF_MAP_POST_REMINDER_BOOKINGS,

    REF_MAP_PUT_RETAIN_SEASON_DELETE_RECORDING,
    REF_MAP_PUT_TRANSCODE_QUEUE_POSITION,
    REF_MAP_PUT_REMINDER_ACCEPT,

    REF_MAP_DELETE_STOP_RECORDINGS,
    REF_MAP_DELETE_STOP_DOWNLOADING,
    REF_MAP_DELETE_REMINDER_BOOKINGS,
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    REF_MAP_DELETE_SERIES_TRANSCODE_BOOKINGS,
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    REF_MAP_DELETE_TRANSCODE_BOOKINGS,
    REF_MAP_PUT_PAUSE_DOWNLOAD,
    REF_MAP_PUT_RESUME_DOWNLOAD,
    REF_MAP_PUT_UPDATE_PROPERTIES_BOOKINGS,
    REF_MAP_DELETE_BOOKINGS,
    REF_MAP_MANAGE_BOOKINGS
} REF_MAP_REQUEST_WITH_METHOD_AND_PATH_INDEX;

#define REF_LIB_REQ_BOOKING_MANDATORY_PARAMS  (REF_LIB_REQ_CONTENT_IDENTIFIER_MASK & REF_LIB_REQ_BOOKING_TYPE_MASK)

#define LINEAR_CONTENT_INSTANCES_DVB_HEX_PATH  "LEL:DVB://%hu.%hu.%hu.%hu"


/*! @} */

/*!
 *  \brief Request type for REF service provider
 */

typedef enum _SP_PPM_REF_REQUEST_TYPE_
{
    SP_PPM_REF_REQ_TYPE_INVALID,

    SP_PPM_REF_REQ_TYPE_BOOKING,
    SP_PPM_REF_REQ_TYPE_TBR_BOOKING,  /* TBR Once */
    SP_PPM_REF_REQ_TYPE_REMINDER,
    SP_PPM_REF_REQ_TYPE_PDL,
    SP_PPM_REF_REQ_TYPE_CTLG_KEEP,
    SP_PPM_REF_REQ_TYPE_CTLG_LOCK,
    SP_PPM_REF_REQ_TYPE_CTLG_MANAGEMENT,
    SP_PPM_REF_REQ_TYPE_CTLG_VWD_LASTPOSITION,
    SP_PPM_REF_REQ_TYPE_CTLG_VWD_LASTPLAY,
    SP_PPM_REF_REQ_TYPE_ADD_LISTS,
    SP_PPM_REF_REQ_TYPE_DELETE,
    SP_PPM_REF_REQ_TYPE_DELETE_REMINDER,
    SP_PPM_REF_REQ_TYPE_POST_RECURRENCE,
    SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE,  /* TBR recurrence  */
    SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE,
    SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_EPISODES,
    SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS,
    SP_PPM_REF_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS,
/* ENABLE_RCE_SUPPORT */
    SP_PPM_REF_REQ_TYPE_ADD_BOOKMARK,
    SP_PPM_REF_REQ_TYPE_REMOVE_BOOKMARK,
/* ENABLE_RCE_SUPPORT */
    SP_PPM_REF_REQ_TYPE_GET_ALL_PVR_DISK_INFO,
    SP_PPM_REF_REQ_TYPE_GET_DISK_INFO,
    SP_PPM_REF_REQ_TYPE_PDL_BOOKING,
    SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING, /* ENABLE_SYNC_AND_GO */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING,
    SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_DELETE,
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    SP_PPM_REF_REQ_TYPE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM,
    SP_PPM_REF_REQ_TYPE_DELETE_TRANSCODE_ITEM,
    SP_PPM_REF_REQ_TYPE_UPDATE_QUEUE_POSITION, /* ENABLE_SYNC_AND_GO */
    SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES,
    SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD,
    SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES,
    SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER,
    SP_PPM_REF_REQ_TYPE_PAUSE,
    SP_PPM_REF_REQ_TYPE_RESUME,
    SP_PPM_REF_REQ_TYPE_SAVE_FROM_RB,
    SP_PPM_REF_REQ_TYPE_MANAGE_BOOKINGS,
    SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD,
    SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND,
    SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES,
    SP_PPM_REF_REQ_TYPE_LAST_VALUE
} SP_PPM_REF_REQUEST_TYPE;

typedef enum _SP_REF_CONFLICT_RESPONSE_TYPE_
{
    SP_REF_CONFLICT_RESPONSE_TYPE_DEFAULT = 0,
    SP_REF_CONFLICT_RESPONSE_TYPE_CONTENT = 1,
    SP_REF_CONFLICT_RESPONSE_TYPE_BOOKINGS = 2
} SP_REF_CONFLICT_RESPONSE_TYPE;

typedef struct _REF_URCM_CONFLICT_INFO_
{
    uint8_t *conflicted_items; /* Conflicting item list (content identifiers) */
    USHORT no_of_items;
}REF_URCM_CONFLICT_INFO;

typedef struct _REF_LIB_RESP_CLBK_PARAMS_
{
    VWSS_SP_REQUEST_PARAMS          *request_params;
    PPM_API_TBR_INFO                *tbr_info;
    PPM_API_REQUEST_OPERATION_TYPE  operation_type;
    SP_PPM_REF_REQUEST_TYPE         request_type;
    uint8_t                         *content_identifier;
    SP_REF_CONFLICT_RESPONSE_TYPE   conflict_response_type;
}REF_LIB_RESP_CLBK_PARAMS;

typedef struct _SP_REF_PPM_REPONSE_
{
    REF_LIB_RESP_CLBK_PARAMS         *resp_clbk_prms;
    PPM_API_REQUEST_STATUS            status;
    PPM_API_RESPONSE_EXTRA_INFO_TYPE  type;
    void *extra_info_item;
    REF_URCM_CONFLICT_INFO *urcm_conflict_info;
} SP_REF_PPM_RESPONSE;

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to create/update a PPM events
 *
 *  \param[IN]      request_params - the Service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            PPM should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Booking_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

/* brief : PPM response listener */
PPM_API_STATUS VWSS_SP_REF_PPMExecuteRespListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

/* brief : PPM response handler */
SYSTEM_STATUS VWSS_SP_REF_PPMExecuteRespHandler(void *req_params);

SYSTEM_STATUS VWSS_SP_REF_ExecutePDLRequest(
                        VWSS_SP_REQUEST_PARAMS *request_params, UBYTE *cont_ins_id);
void VWSS_SP_REF_REMOTEACTIONNotifyResponse(
                             REMOTE_ACTION_RESPONSE_EVENT *response_event);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_FreeREFPPMResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to free the memory allocated for response
 *
 *  \param[IN]      ppm_resp - the Service provider PPM response strucutre
 *                      SP_REF_PPM_RESPONSE
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            Memory is allocated for SP_REF_PPM_RESPONSE
 *
 *  \post           The SP_REF_PPM_RESPONSE will be freed
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_FreeREFPPMResponse(SP_REF_PPM_RESPONSE *ppm_resp);

#ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
/******************************************************************************
 *  Function Name : VWSS_SP_REF_Conflict_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to get conflicting items from URCM
 *
 *  \param[IN]      request_params - the Service provider PPM response strucutre
 *                      SP_REF_PPM_RESPONSE
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            URCM should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Conflict_ProcessRequest(SP_REF_PPM_RESPONSE *request_params);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ResolveConflict_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to resolve conflicting items from URCM
 *
 *  \param[IN]      request_params - the Service provider PPM response strucutre
 *                      SP_REF_PPM_RESPONSE
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            URCM should be initialized.
 *
 *  \post           SUCCESS : Empty JSON with http-code[200]
 *                  FAILURE : Conflicting items as JSON with http-code[409]
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_ResolveConflict_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

#endif /* ENABLE_UNIFIED_CONFLICT_HANDLING */

#endif /* __VWSS_SP_REF_H__ */
