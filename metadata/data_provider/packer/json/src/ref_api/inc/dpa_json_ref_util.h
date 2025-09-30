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
*  File Name           : dpa_json_ref_util.h
*  Author              : IB-REFugees team
*
*  Description         :
*
******************************************************************************/


#ifndef DPA_JSON_REF_UTIL_H_
#define DPA_JSON_REF_UTIL_H_

#define DECIMAL_BASE                (10)

#define MAX_TEMP_STR_LENGTH         (128)
#define MAX_ERROR_ID_LENGTH         (128)
#define MAX_ERROR_TEXT_LENGTH       (256)
#define MAX_EITPF_EVENTS            (2)

#define JSON_REF_KEYWORD_PARENTAL_RATING    "parentalRating"
#define JSON_REF_KEYWORD_NAME               "name"
#define JSON_REF_KEYWORD_VALUE              "value"
#define JSON_REF_KEYWORD_GENRES             "genres"
#define JSON_REF_KEYWORD_TARGETDEVICES              "targetDevices"

#define JSON_REF_KEYWORD_CONTENT_FLAGS             "contentFlags"
#define JSON_REF_KEYWORD_CONTENT_FLAG               "contentFlag"

/* Content Flags */
#define JSON_REF_KEYWORD_CONTENT_FLAG_CATCHUP                "catchUpAvailable"
#define JSON_REF_KEYWORD_CONTENT_FLAG_RESTART                "restartAvailable"
#define JSON_REF_KEYWORD_CONTENT_FLAG_CDVR_RECORD            "cdvrRecordable"
#define JSON_REF_KEYWORD_CONTENT_FLAG_OPPV                   "oppv"

/* Addition for Channel Schema*/
#define JSON_REF_FLD_CHANNELS                       "channels"
#define JSON_REF_FLD_CHANNEL                        "channel"
#define JSON_REF_FLD_ID                             "id"
#define JSON_REF_FLD_CHANNEL_NAME                   "name"
#define JSON_REF_FLD_CHANNEL_NUMBER                 "logicalChannelNumber"
#define JSON_REF_FLD_VIDEO_FORMAT                   "videoFormat"
#define JSON_REF_FLD_CHANNEL_TYPE                   "channelType"
#define JSON_REF_FLD_GENRES                         "genres"
#define JSON_REF_FLD_GENRE_NAME                     "name"
#define JSON_REF_FLD_PLAYABLE                       "isPlayable"
#define JSON_REF_FLD_BLOCKED                        "isLocked"
#define JSON_REF_FLD_FAVORITE                       "isFavorite"
#define JSON_REF_FLD_MEDIA                          "media"
#define JSON_REF_FLD_CHANNEL_ID                    "channelId"
#define JSON_REF_FLD_CATEGORIES                    "categories"


/* CRID Prefix for Series and Push Content */
#define DP_CRID_SERIES_START                "CRID:///SERIES/"
#define DP_CRID_XPUSH_START                 "CRID:///PUSH/"

/*escape sequence charecter for qsearch*/
#define DP_QSEARCH_ESCAPE_SEQUENCE                 "\\"

#define REF_EXTRACT_EVENT_URI(params) \
                        (unsigned int)(params&0xFFFFL),\
                        (unsigned int)((params>>16)&0xFFFFL),\
                        (unsigned int)((params>>32)&0xFFFFL),\
                        (unsigned int)((params>>48)&0xFFFFL)

#define REF_EXTRACT_CHANNEL_URI(params) \
                        (unsigned int)(params&0xFFFFL),\
                        (unsigned int)((params>>16)&0xFFFFL),\
                        (unsigned int)((params>>32)&0xFFFFL)

#define REF_TRANSCODE_ID_OFFSET             (0xC0000000)

#define MJD_01JAN1970       (40587)
#define MJD_TO_EPOCH(value) ((value - MJD_01JAN1970) * SECONDS_PER_DAY)

typedef struct _REF_PLANNER_CONTENT_FLAGS_
{
    BOOLEAN is_catchup;
    BOOLEAN is_oppv;
    BOOLEAN is_ippv;
    BOOLEAN is_streamable;
    BOOLEAN is_sideloadable;
}REF_PLANNER_CONTENT_FLAGS;

/* Planner Locator related info */
typedef struct _REF_QUERY_LOCATOR_INFO_
{
    /* This value gets updated during total items query */
    ULONG total_items;
    /* Non zero value 0 < limit < REF_LIB_MAX_PLANNER_PAGE_ITEMS_COUNT */
    USHORT limit;
    /* Can be positive or negative 0 < abs(offset) < REF_LIB_MAX_PLANNER_PAGE_ITEMS_COUNT */
    SHORT offset;
    /* Positive 0  =< locator < total_items, 0 => start of the list */
    USHORT locator;
    /* limit value which is binded in SQL query */
    USHORT effective_limit;
    /* offset value which is binded in SQL query */
    USHORT effective_offset;
    /* events limit value which is MAX_EITPF_EVENTS for EitPF query */
    USHORT events_limit;

/* Is it SQL query to get the total items */
    BOOLEAN is_total_items_query;
} REF_QUERY_LOCATOR_INFO;

#ifndef NELEMENTS
#define NELEMENTS(array)   ((sizeof(array)/sizeof(array[0])))
#endif

/******************************************************************************
#                               Function prototypes.                          #
******************************************************************************/

/*****************************************************************************
* Function Name : DPA_JSON_REF_IsValidRequest()
* Description   : For input validation
* Returns       : BOOL
*****************************************************************************/
BOOLEAN DPA_JSON_REF_IsValidRequest(
                                DPA_JSON_REQUEST_PARAMS *request_params);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddPlannerContFlagsToJSON()
* Description   : Add Planner Content Flags to Json
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddPlannerContFlagsToJSON(
                                REF_PLANNER_CONTENT_FLAGS *planner_cont_flags ,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_InitJSONResponse()
* Description   : Initalize the JSON context for response buffer
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_InitJSONResponse(
                                VWS_JSON_Context_t *json_resp,
                                DPA_JSON_REQUEST_PARAMS *request_params);

/*****************************************************************************
* Function Name : DPA_JSON_REF_TermJSONResponse()
* Description   : Destroy the JSON context for response buffer
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_TermJSONResponse(
                                VWS_JSON_Context_t *json_resp,
                                UBYTE *sql_stmt);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ValidateLocatorLimitOffsetParams()
* Description   : Validate the count and locator passed
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ValidateLocatorLimitOffsetParams(
                                REF_QUERY_LOCATOR_INFO *locator_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordDownloadStateToJSON()
* Description   : Form josn response for recordings and downloading state
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
void DPA_JSON_REF_AddRecordDownloadStateToJSON(
                                USHORT record_booking_state,
                                const char* state_item_name,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddContentStateToJSON()
* Description   : Form josn response for Record and Download content state
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
void DPA_JSON_REF_AddContentStateToJSON(
                                USHORT record_content_state,
                                const char* content_state_item_name,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ExecutePlannerQuery()
* Description   : executes passed sql query on planner DB and calls
*                 passed callback for each recrod

* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_ExecuteQuery(
                            UBYTE *sql_stmt,
                            sqlite3_callback sqlite_clbk,
                            void *clbk_params);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_AddParentalRatingToJSON()
* Description   : add parental rating info to json

* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_AddParentalRatingToJSON(
                                uint32_t rating_value,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_AddContentFlagsToJSON()
* Description   : add contentFlags info to json

* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_AddContentFlagsToJSON(
                                uint32_t content_flags,
                                UBYTE *oppv_text,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_FormTargetDevices()
* Description   : forms target devices

* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_FormTargetDevices(
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_FormErrorJson()
* Description   : forms error json response

* Returns       : SYSTEM_STATUS
*****************************************************************************/
void DPA_JSON_REF_FormErrorJson(VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS status);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordStopReasonCode()
* Description   : Get and add the XTV record failure reason code for the given reason code

* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddRecordStopReasonCode(
                                VWS_JSON_Context_t* json_resp,
                                USHORT reason_code);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordStopReasonMessage()
* Description   : Get and add the XTV record failure reason message for the given reason code

* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddRecordStopReasonMessage(
                                VWS_JSON_Context_t* json_resp,
                                USHORT reason_code);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddEventBookingTypeToJSON()
* Description   : Add event booking type
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddEventBookingTypeToJSON(
                                USHORT booking_type,
                                VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodeErrorReasonToJSON()
* Description   : Add event booking type
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodeErrorReasonToJSON(USHORT transcode_error_reason, VWS_JSON_Context_t *json_resp);
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodeBookingStatusToJSON()
* Description   : Add transcoding booking status
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodeBookingStatusToJSON(USHORT transcode_booking_status,VWS_JSON_Context_t *json_resp);
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodingContentStateToJSON()
* Description   : Add transcode content state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodingContentStateToJSON(USHORT transcode_content_state,VWS_JSON_Context_t *json_resp);
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddReminderStateToJSON()
* Description   : Add reminder state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddReminderStateToJSON(USHORT reminder_shown, VWS_JSON_Context_t *json_resp);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddGenreToJson()
* Description   : Form Genre json list on providing genere value. Genere value can
*                 be single genere or multiple genre values separated using commas.
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_AddGenreToJson(VWS_JSON_Context_t *json_resp,UBYTE *genre_buffer);

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetVideoFormat()
* Description   : Forms video format string(sd, hd, 3d, 4k) depending on
                  servicetype/resoltion and fills out param
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetVideoFormat(USHORT service_type,
                        USHORT resolution, UBYTE *video_format);

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid()
* Description   : Retrives Group Id[SERIES / PUSH] form CRID
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid
                                (_in_ UBYTE *crid,
                                _out_ ULONG *group_id,
                                _out_ XTV_COLLECTION_TYPE *collection_type);

/*****************************************************************************
* Function Name : DPA_JSON_REF_CreateCridFromGroupId()
* Description   : Creates Crid[SERIES / PUSH] from Group Id
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_CreateCridFromGroupId
                                (_out_ UBYTE *crid,
                                _in_ ULONG group_id,
                                _in_ XTV_COLLECTION_TYPE collection_type);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddLinkDetails()
* Description   : Add the link details
*           "_links": {
                "self": {
                  "href": "/agg/content?categoryId=12345&offset=0&limit=10{&sort}",
                  "templated": true
                },
                "page": {
                    "href": "/agg/content?categoryId=12345&sort=+title{&offset,limit,locator}",
                    "templated": true
                }
            }
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_AddLinkDetails(VWS_JSON_Context_t *json_resp,
                             REF_QUERY_LOCATOR_INFO *query_locator_info,
                             DPA_JSON_REQUEST_PARAMS* url_query_params,
                             USHORT count);

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddLocatorDetails()
* Description   : Add the locator details
                    locator: {
                        start: "start of the list", => (locator + offset)
                        end: "end of the list"  => (start + count)
                    }
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_AddLocatorDetails(VWS_JSON_Context_t *json_resp,
                             REF_QUERY_LOCATOR_INFO *query_locator_info,
                             USHORT count);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding()
* Description   : attemts to convert 'input_string'(must be in utf-8) to
*                 current system language encoding.
*
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_INTERNAL_SERVER_ERROR/
*                 DP_API_STATUS_INVALID_PARAMETER/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(ISO639 *iso_lang,
                                                          UBYTE *input_string,
                                                          USHORT input_string_max_len,
                                                          UBYTE* out_string,
                                                          USHORT out_string_max_len);
#ifdef ENABLE_IBSI_SUPPORT
/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_GetServiceHandle()
* Description   : returns the service handle for the given service_ref locator
*
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NO_DATA/
*                 DP_API_STATUS_INTERNAL_SERVER_ERROR/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_GetServiceHandle(sqlite3_stmt *service_seq,
                                          SERVICE_REF serv_ref, ULONG *svc_handle);
#endif

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_ClearBindings()
* Description   : clears the bindings of the prepared statement
*
* Returns       :void
*****************************************************************************/
void DPA_JSON_REF_UTIL_ClearBindings(sqlite3_stmt *prep_stmt);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_FormFavBlckLinks()
* Description   : forms the favorite and blocked links for channel object
*
* Returns       :void
*****************************************************************************/
void DPA_JSON_REF_UTIL_FormFavBlckLinks(VWS_JSON_Context_t* json_resp,
    UBYTE *enc_dvb_url, BOOLEAN is_favorite,  BOOLEAN is_locked);

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_RemoveControlcharacters()
* Description   : API to remove control characters from string
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_RemoveControlcharacters(UBYTE *src_buf,
                                                        UBYTE *dest_buf,
                                                        USHORT dest_buf_max_len);

#endif /*DPA_JSON_REF_UTIL_H_*/
