/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : dpa_json_pps.h
*  Author              : muralim
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef DPA_JSON_PPS_H_
#define DPA_JSON_PPS_H_


/******************************************************************************
###############################################################################
#                             Defines                              #
###############################################################################
******************************************************************************/
#define JSON_PVR_FIELD_MAX_LENGTH   (64)
#define MAX_INSTANCE_ID_LENGTH      (32)

#define SET_BIT_FOR_DPA(var,pos)  ((var) |= (1 << (pos - 1)))

#define GET_VALUE_FROM_BIT_POS(pos)     (1 << pos-1)

#define CHECK_BIT(var,pos) ((var) & (1<<(pos - 1)))

#define GET_BITS_VALUE(var, pos, noofbits) ((var >> pos) & (~(1<<noofbits)))

#define CHECK_PPS_TYPE(var, typeMask) ((var & typeMask) == typeMask)

/* For other catalog Item queries, add with OR condition */
#define IS_PPS_ITEM_QUERY(ppsType) (CHECK_BIT(ppsType, DPA_REQUEST_TYPE_PPS_CATALOG_ITEM_VIEWED))

#define FACET_NONE    0
#define FACET 1
#define FACET_GENRE "genre"

#define FACETS_IDENTIFIER "facets"
#ifdef ENABLE_REF_API_SUPPORT
    #define CONTENT_BODY_IDENTIFIER "content"
#endif
#define BODY_IDENTIFIER "body"

/* ENABLE_RCE_SUPPORT*/
#define PPS_ROOT_PATH                       "/pps/households"
#define PPS_BOOKMARKS                       "bookmarks"
#define DEFAULT_HOUSEHOLD_ID                    (123)
#define DEFAULT_DEVICE_ID                       (123)

#define JSON_FIELD_MEDIA                        "media"
#define JSON_FIELD_CLASSIFICATION               "classification"
#define JSON_FIELD_MIME_TYPE                    "mimeType"
#define JSON_FIELD_ADULT_TYPE                   "adult"
#define JSON_FIELD_MEDIA_RES_HEIGHT             "height"
#define JSON_FIELD_MEDIA_RES_WIDTH              "width"
#define JSON_FIELD_MEDIA_CLASSIFICATION_VALUE   "media-classification"
#define JSON_FIELD_BOOKMARK_URI                 "uri"
#define JSON_FIELD_BOOKMARK_CONTENT_ID          "contentId"
#define JSON_FIELD_BOOKMARK_TYPE                "bookmarkType"
#define JSON_FIELD_BOOKMARK_POSITION            "position"
#define JSON_FIELD_BOOKMARK_MEDIA_URI           "uri"
#define JSON_FIELD_BOOKMARK_ANNOTATION          "annotation"
#define JSON_FIELD_BOOKMARK_PVR                 "pvr"
/* ENABLE_RCE_SUPPORT */

/* JSON Basic Items */
#define JSON_FIELD_PVR_URI                   "uri"
#define JSON_FIELD_PVR_CREATED               "created"
#define JSON_FIELD_PVR_LAST_MODIFIED         "lastModified"
#define JSON_FIELD_PVR_TYPE                  "type"

#define JSON_FIELD_PVR_STATE                 "state"
#define JSON_FIELD_PVR_BOOKING_STATE         "bookingstate"
#define JSON_FIELD_PVR_REMINDER_STATE        "reminderstate"

#define JSON_FIELD_PVR_TITLE                 "title"
#define JSON_FIELD_PVR_CONTENT_ID            "contentId"
#define JSON_FIELD_PVR_HOUSEHOLD             "household"
#define JSON_FIELD_PVR_USER                  "user"
#define JSON_FIELD_PVR_START_TIME            "startTime"
#define JSON_FIELD_PVR_DURATION              "duration"
#define JSON_FIELD_PVR_CHANNEL_ID            "channelId"
#define JSON_FIELD_PVR_SCHEDULE_INSTANCE     "scheduleInstance"
#define JSON_FIELD_PVR_BOOKING_START_TIME    "bookingStartTime"
#define JSON_FIELD_PVR_BOOKING_DURATION      "bookingDuration"
#define JSON_FIELD_PVR_SERIES_ID             "seriesId"
#define JSON_FIELD_PVR_SHOW_ID               "showId"
#define JSON_FIELD_PVR_RECURRENCE            "recurrence"
#define JSON_FIELD_PVR_IS_SYNC               "isSynchronized"
#define JSON_FIELD_PVR_KEEP                  "keep"
#define JSON_FIELD_PVR_LOCK                  "lock"
#define JSON_FIELD_PVR_BOOKING_TYPE          "bookingType"
#define JSON_FIELD_PVR_SIZE_ON_DISK          "sizeOnDisk"
#define JSON_FIELD_PVR_PLAYABLE              "playable"
#define JSON_FIELD_PVR_PARTIAL_CONTENT       "partialContent"
#define JSON_FIELD_PVR_CONTENT_PLAY_URI      "contentPlayUri"
#define JSON_FIELD_PVR_RECORDING_ID          "recordingId"
#define JSON_FIELD_PVR_UPNP_ID               "upnpId"
#define JSON_FIELD_PVR_END_AVAIALABILITY     "endAvailability"
#define JSON_FIELD_PVR_ASSET_EXPIRATION      "assetExpiration"
#define JSON_FIELD_PVR_AUTHOURIZATION_ID     "authorizationId"
#define JSON_FIELD_PVR_LIST                  "list"
#define JSON_FIELD_PVR_ERROR                 "error"
#define JSON_FIELD_PVR_LAST_PLAYED_POSITION         "lastPosition"
#define JSON_FIELD_PVR_LAST_PLAYED_TIME         "lastPlay"
#define JSON_FIELD_PVR_AUDIO_LANGUAGES       "audioLanguages"

/* JSON Dynamically Adding Items */
#define JSON_FIELD_PVR_NOTIFICATION_HANDLES  "notificationHandles"
#define JSON_FIELD_PVR_CONTENT               "content"
#define JSON_FIELD_PVR_CHANNEL               "channel"
#define JSON_FIELD_PVR                       "pvr"
#define JSON_FIELD_CONFILTS                  "conflicts"
#define JSON_FIELD_VIEWED                     "viewed"

#define JSON_FIELD_GENRE                     "genre"
#define JSON_FIELD_COUNT                     "count"
#define JSON_FIELD_CONTENT_STREAM            "contentStream"
#define JSON_FIELD_STREAM_URI                "streamUri"

#define PVR_TABLE_NAME   " PLANNER "
#define TRANSCODE_TABLE_NAME    " TRANSCODE "

/*Transcode json fields */
#define JSON_FIELD_TRANSCODE_SIZE_ON_DISK           "sizeOnDisk"
#define JSON_FIELD_TRANSCODE_TRANSCODE_ID           "transcodeId"
#define JSON_FIELD_TRANSCODE_TRANSCODE_STATE        "transcodeState"
#define JSON_FIELD_TRANSCODE_TRANSCODE_PROFILE      "transcodeProfile"
#define JSON_FIELD_TRANSCODE_PARTIAL_CONTENT        "partialContent"
#define JSON_FIELD_TRANSCODE_QUEUE_POSITION         "queuePosition"
#define JSON_FIELD_TRANSCODE_TRANSFORM_PERCENTAGE   "transformPercentage"
#define JSON_FIELD_TRANSCODE_DOWNLOAD_URI           "downloadUri"
#define JSON_FIELD_TRANSCODE_ERROR                  "Error"

#define NO_OF_BYTES_FOR_KB  (1024)
#define MAX_FACET_PARAM 10

#define STRCMP(x,y)         (strcmp((const char *)x,(const char *)y) == 0)
#define STRNCMP(x,y,n)      (strncmp((const char *)x,(const char *)y,n) == 0)

#define PPS_FIELD_LENGTH 32
#define PPS_ERROR_LENGTH 256
#define PPS_MAX_FILTER_COUNT        10
#define COLUMNS_IN_GENRE_LIST         2
#define PPS_MAX_FOLDER_NAME_LENGTH   64
#define PPS_STREAM_URI_MAX_LENGTH    256

#define JSON_ERRCODE_400_001             "400.001"
#define JSON_ERRCODE_500                 "500"

#define VWS_PPS_CONTENT_STREAMING_URL_SCHEME "http://"

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_enums
 * @{
 */
/*!
 *  \brief  TODO : Future Use/.
            This enumerates the various request types.
 */

/*PVR Json fiels Index */
typedef enum _JSON_PPM_FIELD_INDEX_
{
    JSON_PVR_FIELD_INDEX_URI = 0,
    JSON_PVR_FIELD_INDEX_EVENT_REF,
    JSON_PVR_FIELD_INDEX_STRATEGY_REMIND,
    JSON_PVR_FIELD_INDEX_BOOKING_TYPE,
    JSON_PVR_FIELD_INDEX_PDL_EVENT,
    JSON_PVR_FIELD_INDEX_STRATEGY_RECORD,
    JSON_PVR_FIELD_INDEX_KEEP,
    JSON_PVR_FIELD_INDEX_FAILED,
    JSON_PVR_FIELD_INDEX_BOOKING_STATE,
    JSON_PVR_FIELD_INDEX_DOWNLOAD_STATE,
    JSON_PVR_FIELD_INDEX_TITLE,
    JSON_PVR_FIELD_INDEX_CONTENT_ID,
    JSON_PVR_FIELD_INDEX_INSTANCE_ID,
    JSON_PVR_FIELD_INDEX_BOOKING_START_TIME,
    JSON_PVR_FIELD_INDEX_EVT_START_TIME,
    JSON_PVR_FIELD_INDEX_REC_START_TIME,
    JSON_PVR_FIELD_INDEX_DURATION,
    JSON_PVR_FIELD_INDEX_REC_DURATION,
    JSON_PVR_FIELD_INDEX_SERIES_ID,
    JSON_PVR_FIELD_INDEX_RECORDING_ID,
    JSON_PVR_FIELD_INDEX_ASSET_EXPIRATION,
    JSON_PVR_FIELD_INDEX_LAST_PLAYED_POSITION,
    JSON_PVR_FIELD_INDEX_LAST_PLAYED_TIME,
    JSON_PVR_FIELD_INDEX_MEDIA_INFO,
    JSON_PVR_FIELD_INDEX_SIZE_ON_DISK,
    JSON_PVR_FIELD_INDEX_PARTIAL_CONTENT,
    JSON_PVR_FIELD_INDEX_FOLDER_NAME,
    JSON_PVR_FIELD_INDEX_AUDIO_LANGUAGES,

/* Add new json index above this line */
    JSON_PVR_FIELD_INDEX_LAST

}JSON_PPM_FIELD_INDEX;

/* TRANSCODE DB FIELD INDEX */
typedef enum _PPM_TRANSCODE_DB_FIELD_INDEX_
{
    DB_FIELD_INDEX_TRANSCODE_ID,
    DB_FIELD_INDEX_TRANS_ERR,
    DB_FIELD_INDEX_TRANSCODE_STATE,
    DB_FIELD_INDEX_TRANSCODE_PROFILE,
    DB_FIELD_INDEX_PARTIAL_CONTENT,
    DB_FIELD_INDEX_QUEUE_POSITION,
    DB_FIELD_INDEX_SIZE_ON_DISK,
    DB_FIELD_INDEX_TRANSFORM_PERCENTAGE,
    DB_FIELD_INDEX_DOWNLOAD_URI,
    DB_FIELD_INDEX_LAST
} PPM_TRANSCODE_DB_FIELD_INDEX;

/* PVR Series Recurrence Json fiels Index */
/* This enum is dependent on Series recurrence select fields */
typedef enum _SERIES_REC_DB_FLD_IDX_
{
    SERIES_REC_DB_FLD_IDX_SRSID = 0,
    SERIES_REC_DB_FLD_IDX_BOOKINGTYPE,

/* Add new json index above this line */
    SERIES_REC_DB_FLD_IDX_LAST
} SERIES_REC_DB_FLD_IDX;

typedef enum _DPA_REQUEST_TYPE_
{
    DPA_REQUEST_TYPE_INVALID                 = 0U, /*!< Undefined value. */
    DPA_REQUEST_TYPE_CMDC                   = 1U, /*!< Service list */
    DPA_REQUEST_TYPE_PVR                    = 2U, /*!< Catalog list */
    /* Pls don't any defines in top(it will give pbm.
     * Addit after 13(DPA_REQUEST_TYPE_PPS_LIST)).
     * if any doubts contact me(Murali M).
     */
    DPA_REQUEST_TYPE_PPS                     = 3U, /*!< household id */
    DPA_REQUEST_TYPE_PPS_CATALOG             = 4U,
    DPA_REQUEST_TYPE_PPS_BOOKING             = 5U,
    DPA_REQUEST_TYPE_PPS_PDL                 = 6U,
    DPA_REQUEST_TYPE_PPS_RECOMMENTAIONS      = 7U,
    DPA_REQUEST_TYPE_PPS_RECORDING           = 8U,
    DPA_REQUEST_TYPE_PPS_REMINDERS           = 9U,
    DPA_REQUEST_TYPE_PPS_VOD_ASSETS          = 10U,
    DPA_REQUEST_TYPE_PPS_RECURRENCE          = 11U,
    DPA_REQUEST_TYPE_PPS_COLLAPSED_INSTANCE  = 12U,
    DPA_REQUEST_TYPE_PPS_LIST                = 13U,
    DPA_REQUEST_TYPE_PPS_BOOKMARK            = 14U,
    /* ***** */
    DPA_REQUEST_TYPE_UPM                     = 15U, /*!< application id */
    DPA_REQUEST_TYPE_UPM_FAVORITES           = 16U,
    DPA_REQUEST_TYPE_UPM_LOCKED              = 17U,

    /* Add PPS_CATALOG_ITEM_ type requests here */
    DPA_REQUEST_TYPE_PPS_CATALOG_ITEM_VIEWED = 18U,
    /* Request type enum value to denote facet query*/
    DPA_REQUEST_TYPE_PPS_FACET               = 19U,
    DPA_REQUEST_TYPE_PPS_SERIES_RECURRENCE   = 20U,

    DPA_REQUEST_TYPE_PPS_PUSH                = 21U,

    DPA_REQUEST_TYPE_VALID                   = 22U,
    /* For Ref Apis */
    DPA_REQUEST_TYPE_REF_PLANNER             = 23U,
    DPA_REQUEST_TYPE_LAST_VALUE              = 24U  /*!< Last value, undefined value. */

} DPA_REQUEST_TYPE;

/* This enum should be in sync with booking_state */
typedef enum _DPA_REQUEST_STATE_
{
    DPA_REQUEST_STATE_UNDEF = 0,
    DPA_REQUEST_STATE_BOOKED,
    DPA_REQUEST_STATE_RECORDING,
    DPA_REQUEST_STATE_RECORDED,
    DPA_REQUEST_STATE_DOWNLOADING,
    DPA_REQUEST_STATE_DOWNLOADED,
    DPA_REQUEST_STATE_FAILED,
    DPA_REQUEST_STATE_DELETED,
    DPA_REQUEST_STATE_EXPIRED,
    DPA_REQUEST_STATE_ACTIVE,
    DPA_REQUEST_STATE_LASTVALUE
} DPA_PPS_REQUEST_STATE;

typedef enum _DPA_PPS_RECURRANCE_TYPES_
{
    PPS_RECURRANCE_TYPE_UNDEF = 0,

    PPS_RECURRANCE_EVENT_SERIES,
    PPS_RECURRANCE_EVENT_XPUSH,
    PPS_RECURRANCE_TIME_DAILY,
    PPS_RECURRANCE_TIME_WEEKLY,
    PPS_RECURRANCE_TIME_WEEKEND,
    PPS_RECURRANCE_TIME_WEEKDAY,

    PPS_RECURRANCE_LAST_VALUE
}DPA_PPS_RECURRANCE_TYPES;

/* ENABLE_RCE_SUPPORT */
typedef enum _DPA_PPS_DB_TYPE_
{
    DPA_PPS_DB_TYPE_UNDEF,
    DPA_PPS_DB_TYPE_PPVR,
    DPA_PPS_DB_TYPE_BOOKMARK
}DPA_PPS_DB_TYPE;
/* ENABLE_RCE_SUPPORT */


/** Sort directions.
 *
 */
typedef enum _PPS_SORT_DIRECTION_
{
    PPS_SORT_DIR_UNDEF, /**< No sort direction is defined */

    PPS_SORT_DIR_ASC,   /**< Sort in ascending order (A, B, C) */
    PPS_SORT_DIR_DEC,   /**< Sort in descending order (C, B, A) */

    PPS_SORT_DIR_LASTVALUE
}PPS_SORT_DIRECTION;

/**  Sort Types
 *
 */
typedef enum _PPS_SORT_TYPE_
{
    PPS_SORT_TYPE_UNDEF=0,

    PPS_SORT_TYPE_CONTENT,
    PPS_SORT_TYPE_FACET,

    PPS_SORT_TYPE_LASTVALUE
}PPS_SORT_TYPE;

typedef enum _PPS_EVENT_PLAY_TYPE_
{
    PPS_EVENT_PLAY_UNDEF=0,

    PPS_EVENT_PLAYED,
    PPS_EVENT_NOT_PLAYED,

    PPS_EVENT_PLAYED_LASTVALUE
}PPS_EVENT_PLAY_TYPE;

typedef struct _PPS_SORT_ORDER_
{
    UBYTE *facet_sort_type;
    UBYTE *sort_type;
    PPS_SORT_DIRECTION sort_dir;
} PPS_SORT_ORDER;

/* ENABLE_RCE_SUPPORT */
typedef struct _PPS_BOOKMARK_REQUEST_PARAMS_
{
    UBYTE type; /* it is DBB_BOOKMARK_TYPE as defined in bookmark_db.h*/
    UBYTE *bookmark_id;
}PPS_BOOKMARK_REQUEST_PARAMS;
/* ENABLE_RCE_SUPPORT */


typedef enum FACET_REQUEST_PARAM_
{
    FACET_REQUEST_GENRE,
    FACET_REQUEST_VIDEO,
    FACET_REQUEST_AUDIO
}   FACET_REQUEST_PARAM;

typedef struct _FACET_PARAMS_
{
    BOOLEAN is_valid;
    FACET_REQUEST_PARAM param;
}   FACET_PARAMS;

/* Schedule Instance Format Type */
typedef enum _PPS_SCHEDULE_INSTANCE_FORMAT_
{
    PPS_SCHEDULE_INSTANCE_FORMAT_INVALID,

    PPS_SCHEDULE_INSTANCE_FORMAT_CONTENT_INSTANCE,
    PPS_SCHEDULE_INSTANCE_FORMAT_DVB,

    PPS_SCHEDULE_INSTANCE_FORMAT_LAST
} PPS_SCHEDULE_INSTANCE_FORMAT;

/* Schedule Instance Format Type and Value */
typedef struct _PPS_SCHEDULE_INSTANCE_VALUE_
{
    PPS_SCHEDULE_INSTANCE_FORMAT sch_format;
    union
    {
        struct
        {
            UBYTE *content_id;
            UBYTE *instance_id;
        } content_instance_value;
        unsigned long long event_row_id;
    } sch_inst_val ;
} PPS_SCHEDULE_INSTANCE_VALUE;

/*transcode item states*/
typedef enum _DPA_PPS_TRANSCODE_STATE_
{
    DPA_PPS_TRANSCODE_STATE_INVALID,
    DPA_PPS_TRANSCODE_STATE_BOOKED,
    DPA_PPS_TRANSCODE_STATE_TRANSCODING,
    DPA_PPS_TRANSCODE_STATE_TRANSCODED,
    DPA_PPS_TRANSCODE_STATE_FAILED,
    DPA_PPS_TRANSCODE_STATE_SUSPENDED,
    DPA_PPS_TRANSCODE_STATE_LAST
}DPA_PPS_TRANSCODE_STATE;

/*transcode items request params*/
typedef struct _DPA_PPS_TRANSCODE_REQUEST_PARAMS_
{
    BOOLEAN include_transcode_items;
    ULONG transcode_profile;
    DPA_PPS_TRANSCODE_STATE transcode_state;
}DPA_PPS_TRANSCODE_REQUEST_PARAMS;

/*PPS Request structure which hold info of query and path params*/
typedef struct _PPS_REQUEST_PARAMS_
{
/* ENABLE_RCE_SUPPORT */
    PPS_BOOKMARK_REQUEST_PARAMS bookmark_params;
/* ENABLE_RCE_SUPPORT */
    DPA_REQUEST_TYPE pps_type;
    DPA_PPS_REQUEST_STATE pps_state;
    PPS_SORT_ORDER sort_order;
    PPS_SCHEDULE_INSTANCE_VALUE schedule_instance;
    DPA_PPS_TRANSCODE_REQUEST_PARAMS transcode_req_params;
    USHORT genre_subgenre_list[PPS_MAX_FILTER_COUNT][COLUMNS_IN_GENRE_LIST];
    USHORT series_ids[PPS_MAX_FILTER_COUNT];
    unsigned long long event_locator;
    USHORT genre_count;
    USHORT series_id_count;
    USHORT lcn_value;
    USHORT limit;
    USHORT offset;
    DPA_PPS_RECURRANCE_TYPES recurrance;
    PPS_EVENT_PLAY_TYPE is_played;
    BOOLEAN is_conflicts_present;
    FACET_PARAMS facets;
}PPS_REQUEST_PARAMS;
/*! @} */

/** VWS JSON callback Parameters */
typedef struct _PPS_JSON_RESPONSE_CB_
{
    VWS_JSON_Context_t* json_response;
    PPS_REQUEST_PARAMS *pps_req_params;
    PVRDB_SQL_HANDLE* sql_handle;
    ULONG prgId;
    USHORT count;
} PPS_JSON_RESPONSE_CB;

/******************************************************************************
 *  Function Name : DPA_JSON_GetPPSList
 *****************************************************************************/
 /*!
 *  \brief          An interface to get service and schedule list
*                    from Database.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS DPA_JSON_GetPPSList(DPA_JSON_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : DPA_JSON_ExecutePPSSQLQuery
 *****************************************************************************/
 /*!
 *  \brief          Executes the PPS SQL Query response
 *
 *  \param[IN]       json_resp, sql_stmt
 *
 *
 *  \param[OUT]         error_msg
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            .
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecutePPSSQLQuery(VWS_JSON_Context_t *json_resp,UBYTE *sql_stmt,
                                          PPS_REQUEST_PARAMS *pps_req_params, UBYTE *error_msg );

/******************************************************************************
 *  Function Name : DPA_JSON_FramePPSUri
 *****************************************************************************/
 /*!
 *  \brief          This function frames bookmark pps uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE.
 *
 *  \param[IN]      p_content_id,pointer to content id.
 *
 *  \param[IN]      p_uri ,pointer to bookmark id.
 *
 *  \param[OUT]     p_dp_uri,formed bokmark uri
 *
 *  \param[IN_OUT]  p_dp_uri_len
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_FramePPSUri (DPA_JSON_URI_TYPE uri_type, UBYTE* content_id, UBYTE *p_uri,
                                    UBYTE *p_pps_uri, USHORT *p_pps_uri_len);

/******************************************************************************
 *  Function Name : DPA_JSON_ExtractPPSUri
 *****************************************************************************/
 /*!
 *  \brief          This function extracts bookamrk id from pps uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE
 *
 *  \param[IN]      p_dp_uri,contains json uri.
 *
 *  \param[IN_OUT]  p_uri_len
 *
 *  \param[OUT]     p_uri,bookmark id
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExtractPPSUri (DPA_JSON_URI_TYPE uri_type,
                                      UBYTE *p_pps_uri,UBYTE *p_uri,UBYTE *p_uri_len);

#ifdef ENABLE_SYNC_AND_GO
/******************************************************************************
 *  Function Name : PrepareSelectQueryForTranscodeItems
 *****************************************************************************/
 /*!
 *  \brief          This function to prepare select query for transcode items - to be used within module.
 *
 *  \param[IN]      sql_stmt
 *
 *  \param[IN]      prgId
 *
 *  \return         query_count.
 *
 *
 *****************************************************************************/

USHORT PrepareSelectQueryForTranscodeItems(UBYTE *sql_stmt, ULONG prgId);
#endif

#endif /* !DPA_JSON_PPS_H_ */

