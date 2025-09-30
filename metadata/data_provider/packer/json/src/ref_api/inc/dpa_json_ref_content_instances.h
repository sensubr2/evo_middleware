/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_content_instances.h
*  Author              : IB-REFusers
*
*  Description         :
*
******************************************************************************/
#ifndef _DPA_JSON_REF_CONTENTINSTANCES_H_
#define _DPA_JSON_REF_CONTENTINSTANCES_H_

/******************************************************************************
#                             Defines                                         #
******************************************************************************/

#define REF_MAX_TEMP_STR_LENGTH                    (256)
#define DPA_REF_MAX_URI_LEN                        (256)

/* Content Instance Values */
#define REF_JSON_VALUE_CONTENTINSTANCE             "contentInstance"
#define REF_JSON_VALUE_CONTENT                     "content"
#define REF_JSON_VALUE_SOURCE                      "ltv"
#define REF_JSON_VALUE_STANDALONE                  "standalone"
#define REF_JSON_VALUE_EPISODE                     "episode"
#define REF_JSON_VALUE_BOOKING                     "booking"
#define REF_JSON_VALUE_MANUAL                      "manual"
#define REF_JSON_VALUE_EVENT                       "event"
#define REF_JSON_VALUE_SEASON                      "season"
#define REF_JSON_VALUE_PVR                         "pvr"
#define REF_JSON_VALUE_VOD                         "vod"
#define REF_JSON_VALUE_NOT_STARTED                 "notStarted"
#define REF_JSON_VALUE_IN_PROGRESS                 "inProgress"
#define REF_JSON_VALUE_ENDED                       "ended"
#define REF_JSON_VALUE_FAILED                      "failed"
#define REF_JSON_VALUE_EMPTY                       "empty"
#define REF_JSON_VALUE_PARTIAL                     "partial"
#define REF_JSON_VALUE_COMPLETE                    "complete"
#define REF_JSON_VALUE_CATCHUP_AVAILABLE           "catchUpAvailable"
#define REF_JSON_VALUE_OPPV_AVAILABLE              "oppv"
#define REF_JSON_VALUE_IPPV_AVAILABLE              "ippv"
#define REF_JSON_VALUE_STREAMABLE                  "streamable"
#define REF_JSON_VALUE_SIDELOADABLE                "sideloadable"


/* Content Instance Fields */
#define REF_JSON_FLD_SYNOPSIS                      "synopsis"
#define REF_JSON_FLD_ID                            "id"
#define REF_JSON_FLD_RESOURCE                      "resource"
#define REF_JSON_FLD_SOURCE                        "source"
#define REF_JSON_FLD_CONTENT                       "content"
#define REF_JSON_FLD_DURATION                      "duration"
#define REF_JSON_FLD_TITLE                         "title"
#define REF_JSON_FLD_STARTDATETIME                 "startDateTime"
#define REF_JSON_FLD_EPISODENUMBER                 "episodeNumber"
#define REF_JSON_FLD_SEASONID                      "seasonId"
#define REF_JSON_FLD_GENRES                        "genres"
#define REF_JSON_FLD_SHORT                         "short"
#define REF_JSON_FLD_PARENTALRATING                "parentalRating"
#define REF_JSON_FLD_CONTENTTYPE                   "contentType"
#define REF_JSON_FLD_PLANNER_EVENT                 "plannerEvent"
#define REF_JSON_FLD_EVENT_BOOKING                 "eventBooking"
#define REF_JSON_FLD_EXP_DATE_TIME                 "expirationDateTime"
#define REF_JSON_FLD_LAST_PLAY_POS                 "lastPlayPosition"
#define REF_JSON_FLD_EPISODE_TITLE                 "episodeTitle"
#define REF_JSON_FLD_SEASON_NUM                    "seasonNumber"
#define REF_JSON_FLD_SHOW_ID                       "showId"
#define REF_JSON_FLD_PRODUCTION_YEAR               "productionYear"
#define REF_JSON_FLD_STAR_RATING                   "starRating"
#define REF_JSON_FLD_AUD_LANG                      "audioLanguages"
#define REF_JSON_FLD_AUD_FORMAT                    "audioFormat"
#define REF_JSON_FLD_VIDEO_FORMAT                  "videoFormat"
#define REF_JSON_FLD_SUBTITLE_LANG                 "subtitleLanguages"
#define REF_JSON_FLD_CREDITS                       "credits"
#define REF_JSON_FLD_SYNOPSIS_SHORT                "short"
#define REF_JSON_FLD_SYNOPSIS_LONG                 "long"
#define REF_JSON_FLD_IS_ENTITLED                   "isEntitled"
#define REF_JSON_FLD_IS_ADULT                      "isAdult"
#define REF_JSON_FLD_IS_EROTIC                     "isErotic"
#define REF_JSON_FLD_TRAILER                       "trailer"
#define REF_JSON_FLD_PURCHASES                     "purchases"
#define REF_JSON_FLD_LINKS_PAGE                    "page"
#define REF_JSON_FLD_CONTENT_FLAGS                 "contentFlags"
#define REF_JSON_FLD_CONTENT_FLAG                  "contentFlag"
#define REF_JSON_FLD_VALUE                         "value"
#define REF_JSON_FLD_MEDIA_TYPE                    "type"
#define REF_JSON_FLD_MIME_TYPE                     "mimeType"
#define REF_JSON_FLD_MEDIA_URL                     "url"
#define REF_JSON_FLD_GENRE_NAME                    "name"
#define REF_JSON_FLD_LOCATOR_START                 "start"
#define REF_JSON_FLD_LOCATOR_END                   "end"
#define REF_JSON_FLD_BOOKING_TYPE                  "bookingType"
#define REF_JSON_FLD_CREATED                       "created"
#define REF_JSON_FLD_CNT_INST_ID                   "contentInstanceId"
#define REF_JSON_FLD_TARGET_DEVICES                "targetDevices"
#define REF_JSON_FLD_REC_STATE                     "recordingState"
#define REF_JSON_FLD_REC_CNT_STATE                 "recordingContentState"
#define REF_JSON_FLD_REC_STOP_REASON               "recordStopReason"
#define REF_JSON_FLD_LAST_MODIFIED                 "lastModified"
#define REF_JSON_FLD_CHANNEL                       "channel"
#define REF_JSON_FLD_CHANNEL_NAME                  "name"
#define REF_JSON_FLD_CHANNEL_NUMBER                "logicalChannelNumber"
#define REF_JSON_FLD_CHANNEL_TYPE                  "channelType"
#define REF_JSON_FLD_CHANNEL_ID                    "channelId"
#define REF_JSON_FLD_IS_VIEWED                      "isViewed"
#define REF_JSON_FLD_IS_LOCKED                      "isLocked"
#define REF_JSON_FLD_IS_KEEP                        "isKeep"
#define REF_JSON_FLD_IS_FAVORITE                    "isFavorite"
#define REF_JSON_FLD_CREDIT_NAME                    "name"
#define REF_JSON_FLD_CREDIT_TYPE                    "type"
#define REF_JSON_FLD_MEDIA_INFO                     "media"
#define REF_JSON_FLD_MANUAL_RECORDING_INFO          "manualRecordingInfo"
#define REF_JSON_FLD_ENDDATETIME                    "endDateTime"


/******************************************************************************
#                       Enumerations Section.                                 #
******************************************************************************/

/*PVR Json fields Index */
typedef enum _JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_
{
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PRGID = 0,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CONTENT_ID,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STRATEGY_REMIND,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STRATEGY_RECORD,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_START_TIME,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_LAST_PLAY_POS,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_DURATION,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_REC_DURATION,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_LINKED,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXP_DATE_TIME,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_YEAR_OF_RELEASE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STAR_RATING,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_AUDIO_LANG,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_AUDIO_TYPE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_RES_TYPE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_LANG,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CREDIT,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SYNOPSIS,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXT_INFO,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PARENTAL_RATING,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SEASON_NUM,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EPISODE_NUM,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_GENRE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_GENRE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CATCHUP,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_OPPV,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IPPV,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STREAMABLE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SIDELOADABLE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CONTENT_FLAG,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_MANUAL_RECORD,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_ISVIEWED,/* Is planner event viewed from the disk */
        /*Booking  schema fields start */
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_TYPE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_FAILED,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_RECORD_BOOKING_STATUS,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CONTENT_STATUS,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_RECORD_REASON,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_INSTANCE_ID,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_START_TIME,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_ISKEEP,
        /*Booking  schema fields end */
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NAME,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NUMBER,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SERVICE_TYPE,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_MEDIA_INFO,
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SERIES_ID,

    /* Add new json index above this line */
    JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_LAST

}JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX;

/*****************************************************************************
* Function Name : DPA_JSON_REF_PlannerContInstInfoClbk
* Description   : ContentInstance callback from Planner db
* Parameters    : void
* Returns       : int
*****************************************************************************/
int DPA_JSON_REF_PlannerContInstInfoClbk(void* pArg, int argc, char** argv, char** azColName);


/*****************************************************************************
* Function Name : DPA_JSON_REF_GetContentInstances
* Description   : Gets content instances info from db
* Parameters    : void
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetContentInstances(DPA_JSON_REQUEST_PARAMS *request_params);


/*****************************************************************************
* Function Name : DPA_JSON_REF_FillContentInstanceJSONData
* Description   : Forms content instance JSON
* Parameters    : content_instance_req_info, prepared_stmt
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_FillContentInstanceJSONData(
                            REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ContentInstanceExecSQLQuery
* Description   : Gets content instances info from db and forms JSON.
* Parameters    : content_instance_req_info, prepared_stmt
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ContentInstanceExecSQLQuery(
                            REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt);

#endif /* _DPA_JSON_REF_CONTENTINSTANCES_H_*/


