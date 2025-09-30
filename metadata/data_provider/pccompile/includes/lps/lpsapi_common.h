/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_common.h
 *  \brief LPS common definations used across modules and the components
 *         (AppEngine, PPM)which are interested to access LPS.
 *
 *  Interfaces to Booking and data retrieval from catalog
 *
 *  \author
 */

#ifndef _LPSAPI_COMMON_H_
#define _LPSAPI_COMMON_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define ILLEGAL_XSIGNUP_ID             (0)
/*! \note: Used in AppEngine's signup & book */
#define MAX_SERIES_EVENT_NAME          (65)
/*! \note: Used in AppEngine's series, signup & book */
#define ILLEGAL_SERIES_ID              (0)
#define INVALID_PROGRAM_ID              0xFFFFFFFF
/*! \note: Used in AppEngine's offer & in LPS */
#define MAX_SIZE_MULTI_OFFER_METADATA  (255)

/*! Maximum number of biss words stored in catalog for an XTV event
 * \note: Used is AppEngine's biss.c & lps_xctlgser.c */
#define MAX_CATALOG_BISS_CONFIG_LENGTH   (EPGE_MAX_BISS_WORD_IN_CATALOG * EPGE_NV_MAX_BISS_WORD_LENGTH)

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
typedef enum
    _XTV_EVENT_CANCEL_OPTION
    {
        XTV_EVENT_CANCEL_OPTION_NONE                            = 0,
        XTV_EVENT_CANCEL_OPTION_DELETE                          = 1,
        XTV_EVENT_CANCEL_OPTION_HISTORY                         = 2,
        XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER          = 3,
        XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT      = 4,
        XTV_EVENT_CANCEL_OPTION_CONFLICT_HISTORY                = 5,
        XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE                 = 6,
        XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE              = 7,
        XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED = 8
    } XTV_EVENT_CANCEL_OPTION;

typedef enum _XTV_CONFLICT_TYPE
{
    XTV_CONFLICT_TYPE_NONE                  = 0,
    XTV_CONFLICT_TUNER_IMMEDIATE            = 1,
    XTV_CONFLICT_TUNER_PREDICTED            = 2,
    XTV_CONFLICT_DISK_IMMEDIATE             = 3,
    XTV_CONFLICT_DISK_PREDICTED             = 4,
    XTV_CONFLICT_STARTTIME_REMIDERS         = 5,
    XTV_CONFLICT_DISK_SAVE                  = 6
}XTV_CONFLICT_TYPE;

typedef enum
    _XTV_COLLECTION_TYPE
    {
        XTV_COLLECTION_TYPE_NONE                                    = -1,
        XTV_COLLECTION_TYPE_SERIES                                  = 0,
        XTV_COLLECTION_TYPE_XPUSH                                   = 1,
        XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE                = 2,
        XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE    = 3
    }XTV_COLLECTION_TYPE;

typedef enum
    _XTV_EVENT_RECORD_STATUS_MASK
    {
        XTV_EVENT_RECORD_STATUS_MASK_UNKNOWN             = 0,
        XTV_EVENT_RECORD_STATUS_MASK_RECORD              = 0x01,
        XTV_EVENT_RECORD_STATUS_MASK_RECORDING           = 0x02,
        XTV_EVENT_RECORD_STATUS_MASK_PARTIAL_RECORDED    = 0x04,
        XTV_EVENT_RECORD_STATUS_MASK_FAILED              = 0x08,
        XTV_EVENT_RECORD_STATUS_MASK_RECORDED            = 0x10,
        XTV_EVENT_RECORD_STATUS_MASK_PARTIAL_RECORDING   = 0x20,
        XTV_EVENT_RECORD_STATUS_MASK_RB_RECORDING        = 0x40,
        XTV_EVENT_RECORD_STATUS_MASK_RB_PARTIAL_RECORDING = 0x80
    } XTV_EVENT_RECORD_STATUS_MASK;

typedef enum
    _XTV_EVENT_RECORD_STATUS
    {
        XTV_EVENT_RECORD_STATUS_UNKNOWN             = 0,
        XTV_EVENT_RECORD_STATUS_RECORD              = 1,
        XTV_EVENT_RECORD_STATUS_RECORDING           = 2,
        XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED    = 3,
        XTV_EVENT_RECORD_STATUS_FAILED              = 4,
        XTV_EVENT_RECORD_STATUS_RECORDED            = 5,
        XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING   = 6,
        XTV_EVENT_RB_RECORDING                      = 7,
        XTV_EVENT_RB_PARTIAL_RECORDING              = 8
    } XTV_EVENT_RECORD_STATUS;

/*!
 *  @brief - Added for SYNC AND GO feature
 *
 */
typedef enum
    _XTV_EVENT_TRANSCODE_STATUS
    {
        XTV_EVENT_TRANSCODE_STATUS_ILLEGAL                  = 0,
        XTV_EVENT_TRANSCODE_STATUS_TRANSCODE                = 1,
        XTV_EVENT_TRANSCODE_STATUS_TRANSCODING              = 2,
        XTV_EVENT_TRANSCODE_STATUS_TRANSCODED               = 3,
        XTV_EVENT_TRANSCODE_STATUS_PARTIAL_TRANSCODING      = 4,
        XTV_EVENT_TRANSCODE_STATUS_PARTIAL_TRANSCODED       = 5,
        XTV_EVENT_TRANSCODE_STATUS_FAILED                   = 7,
        XTV_EVENT_TRANSCODE_STATUS_LAST
    } XTV_EVENT_TRANSCODE_STATUS;

/*!
 *  @brief - XTV_TRANSCODE_EVENT_DELETE_OPTION defined for transcode cancel option
 *
 */
typedef enum _XTV_TRANSCODE_EVENT_DELETE_OPTION
    {
        XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE                            = 0,
        XTV_TRANSCODE_EVENT_DELETE_OPTION_HISTORY                         = 1,
        XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE              = 2,
        XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED = 3
    } XTV_TRANSCODE_EVENT_DELETE_OPTION;

typedef enum
    _XTV_PRIVATE_DATA_ITEM_ID
    {
        XTV_BISS_CONFIG             = 0,
        XTV_EPG_INFO_BIT            = 1,
        XTV_EPG_PURCHASE_FAIL_INFO  = 2

    }XTV_PRIVATE_DATA_ITEM_ID;

typedef enum
    _EVENT_CONTENT_TYPE
    {
        CONTENT_TYPE_NONE               = 0,
        CONTENT_TYPE_MOVIE              = 1,
        CONTENT_TYPE_TRAILERS           = 2,
        CONTENT_TYPE_MARKETING_VIDEO    = 3,
        CONTENT_TYPE_HELP_VIDEO         = 4
    } EVENT_CONTENT_TYPE;

/*!
 * \note: Before PSCLite Refactoring booking_flags was kept as XTV_BOOKING_TYPE_UNKNOWN (0)
 * only in case of VOD events. For all other cases it was one of XTV_BOOKING_TYPE_SCHEDULE_REMIND
 * or XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND. Hence XTV_BOOKING_TYPE_UNKNOWN was renamed
 * to XTV_BOOKING_TYPE_LEGACY_VOD for identifying previously booked VOD events.
 * XTV_BOOKING_TYPE_UNKNOWN was defined as 0xFFFF
*/
typedef enum
    _XTV_BOOKING_TYPE
    {
     XTV_BOOKING_TYPE_LEGACY_VOD                    = 0,
        XTV_BOOKING_TYPE_SCHEDULE_RECORD            = 1,
        XTV_BOOKING_TYPE_MANUAL_RECORD              = 2,
        XTV_BOOKING_TYPE_SCHEDULE_REMIND            = 3,
        XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND  = 4,
        XTV_BOOKING_TYPE_LIVE                       = 5,
        XTV_BOOKING_TYPE_SERIES                     = 6,
        XTV_BOOKING_TYPE_XPUSH                      = 7,
        /* PDL Changes */
        XTV_BOOKING_TYPE_CONTENT_DOWNLOAD           = 8,
        /* PDL Changes - END */
        XTV_BOOK_FOR_HISTORY            = 9,
        XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD            = 10,
        XTV_BOOKING_TYPE_VOD            = 11,
        XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND         = 12,
        XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD = 13,
        XTV_BOOKING_TYPE_UNKNOWN  =0xFFFE
    } XTV_BOOKING_TYPE;

typedef enum
    _XTV_EVENT_XFILTER_TYPE
    {
        XTV_EVENT_XFILTER_TYPE_NONE                             = 0,
        XTV_EVENT_XFILTER_TYPE_SHOWN                            = 1,
        XTV_EVENT_XFILTER_TYPE_HIDDEN                           = 2,
        XTV_EVENT_XFILTER_TYPE_RECORDED                         = 3,
        XTV_EVENT_XFILTER_TYPE_RECORDING                        = 4,
        XTV_EVENT_XFILTER_TYPE_FAILED_BOOKING                   = 5,
        XTV_EVENT_XFILTER_TYPE_RECORD                           = 6,
        XTV_EVENT_XFILTER_TYPE_BOOKED                           = 7,
        XTV_EVENT_XFILTER_TYPE_REMIND                           = 8,
        XTV_EVENT_XFILTER_TYPE_REGULAR                          = 9,
        XTV_EVENT_XFILTER_TYPE_VIEWED                           = 10,
        XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER                    = 11,
        XTV_EVENT_XFILTER_TYPE_BOOKED_FROM_REVIEW_BUFFER        = 12,
        XTV_EVENT_XFILTER_TYPE_IPPV                             = 13,
        XTV_EVENT_XFILTER_TYPE_COPY                             = 14,
        XTV_EVENT_XFILTER_TYPE_HISTORY                          = 15,
        XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_VIEWED           = 16,
        XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_NON_VIEWED       = 17,
        XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_ALL              = 18,
        XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL                  = 19,
        XTV_EVENT_XFILTER_TYPE_KEEP                             = 20,
        XTV_EVENT_XFILTER_TYPE_NOT_VIEWED                       = 21,
        XTV_EVENT_XFILTER_TYPE_BOOKED_FOR_RECORD                = 22,
        XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL            = 23,
        XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD             = 24,
        XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED               = 25,
        XTV_EVENT_XFILTER_TYPE_XPUSH                            = 26,
        XTV_EVENT_XFILTER_TYPE_RECORD_MANUAL_RECORD_ONCE        = 27,
        XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL                = 28,
        /* Latish - PDL Booking impl */
        XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD                 = 29,
        XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_ALL             = 30,
        XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_NOT_VIEWED      = 31,
        XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_BOOKED          = 32,

        XTV_EVENT_XFILTER_TYPE_XPUSH_ALL                        = 33,
        XTV_EVENT_XFILTER_TYPE_XPUSH_VIEWED                     = 34,
        XTV_EVENT_XFILTER_TYPE_XPUSH_NOT_VIEWED                 = 35,

        /* PDL Booking impl */
        XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_REGULAR_EVENTS  = 36,
        XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED      = 37,
        XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED = 38,
        /* These two filters (39 & 40) is not exposed to JEPG, so in future if new filter added then
        in java (XTVFilterType) it should be started from the value 41 */
        XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS = 39,
        XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS = 40,
        XTV_EVENT_XFILTER_TYPE_RECORDED_AND_DOWNLOADED_VIEWED = 41,
        XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_FILE1 = 42,

        /* Used only in IsValidPlaybackEvent(), not exposed to EPG */
        XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_BODY_AND_GUARD_TIME = 43,
        XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR = 44,
        XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED = 45,
        XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED = 46,

        /* Filter in all Events currently recording and scheduler triggered to start but not yet recording */
        XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING = 47
    } XTV_EVENT_XFILTER_TYPE ;

/*! \brief - LPS_CONFIG_PARAMS used for configuration updates
 *  1. current decoder locator & context info for LTC cases & booking of current
 *     event without cardless support
 *  2. Card status for doing precheck before booking in case of ccard less support
 *  3. RB Xconnec for getting the Record duration if RB converted to recording
 *  4. TDT table load staus is precheck to create reminder list
 */
typedef enum _LPS_CONFIG_PARAMS
{
    LPS_CONFIG_PARAM_CURRENT_DECODER_INFO,
    LPS_CONFIG_PARAM_VIDEOGUARD_CARD_ERR_STATUS,
    LPS_CONFIG_PARAM_RB_XCONNECTION,
    LPS_CONFIG_PARAM_PRIMARY_CONTEXT_ID,
    LPS_CONFIG_PARAM_CONTEXT_ID_LIST,
    LPS_CONFIG_PARAM_IS_TDT_ACQUIRED
}LPS_CONFIG_PARAMS;

/*! \brief card error status enums duplicated from AppEngine's Videoguard module
 *  which should be removed if LPS can able to get the card status directly from CASM
 *  and this limitation is captured
 *
 *  \warning This enum needs to be updated whenever changes happen in AppEngine's
 *           VIDEOGUARD_CARD_ERR_STATE
 */
typedef enum _LPS_CARD_ERR_STATE
{
    LPS_CARD_ERR_STATE_NONE = 0,
    LPS_CARD_ERR_STATE_NOT_INSERTED = -1,
    LPS_CARD_ERR_STATE_NOT_PAIRED = -2,
    LPS_CARD_ERR_STATE_XTV_NOT_SUPPORTED = -3
}LPS_CARD_ERR_STATE;

/*!
 *  @brief - LPS_STREAM_TYPE defined based on AppEngine's STREAM_TYPE
 *          this duplication will be avoided when LPS adopts to unified planner.
 *          This enum used in case of LTC.
 *
 *  \warning This enum needs to be updated whenever changes happen in AppEngine's
 *           STREAM_TYPE
 */
typedef enum _LPS_STREAM_TYPE
{
    LPS_STREAM_TYPE_NONE                    = 0x000,
    LPS_STREAM_TYPE_LIVE                    = 0x001,
    LPS_STREAM_TYPE_RECORD                  = 0x002,
    LPS_STREAM_TYPE_PLAYBACK                = 0x004,
    LPS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK   = 0x008,
    LPS_STREAM_TYPE_REVIEWBUFFER            = 0x010,
    LPS_STREAM_TYPE_HTTP_PLAYBACK           = 0x020,
    LPS_STREAM_TYPE_ALL                     = 0x040
} LPS_STREAM_TYPE;

/*******************************************************************************
 *                            Typedef structures                             *
 ***************************************************************************** */
/*! \brief Structure that holds data about the context info maintained in AppEngine */
typedef struct _LPS_CONFIG_CURRENT_CONTEXT_INFO
{
    LOCATOR decoder_locator;
    CONTEXT_ID context_id;
    LPS_STREAM_TYPE stream_type;
}LPS_CONFIG_CURRENT_CONTEXT_INFO;

/*! \brief Structure that holds data about the context id list maintained in AppEngine */
typedef struct _LPS_CONFIG_CONTEXT_ID_LIST
{
    CONTEXT_ID *list_ptr;
    USHORT num_of_contexts;
} LPS_CONFIG_CONTEXT_ID_LIST;

 /*! \note Used in LPS's book, manrec, xctlgser */
typedef struct
     _XTV_PROGRAM_EVENT_LOCATOR
     {
         XLOCATOR_EVENT  xtv_event_locator   ;
         XTIME           xtv_event_start_time;
         XDURATION       xtv_event_duration  ;
     } XTV_PROGRAM_EVENT_LOCATOR;

/*! \brief Structure to define xtv event list to be returned from LPS */
typedef struct _XTV_EVENT_LIST
{
    XPROGRAM_ID     *xtv_event_id_list       ;
    XUSHORT         xtv_event_id_list_size   ;
} XTV_EVENT_LIST;

/*! \brief Structure to define xtv event list to be returned from LPS
 *  \note used in book & signup of LPS and AppEngine's series, xtveim module
 */
typedef struct
    _XTV_COLLECTION_INFO
    {
        XULONG signup_id;
        XULONG max_recorded_series_events;
        XULONG expiration_date;
        XULONG start_extension;
        XULONG end_extension;
        XUCHAR disk_storing_type;
        XTV_COLLECTION_TYPE collection_type;
        XUSHORT number_of_push_recordings;
        XUSHORT max_parental_rating;
    }XTV_COLLECTION_INFO;

/*******************************************************************************
 *                          API Prototypes                                     *
 ***************************************************************************** */
/*! \brief To set the state values from AppEngine to LPS, which will be required
 *  in LPS for booking and conflict scenarios
 *
 * \param[in] lps_config_param - enum to findout category of set value from AppEngine
 * \param[in] *value - actual set value from AppEngine by reference
 *
 * \retVal : STATUS return ERROR only in case uninterested config param set with LPS
 */
STATUS LPS_API_SetConfigParams(LPS_CONFIG_PARAMS lps_config_param, void *value);
#endif /* _LPSAPI_COMMON_H_ */

