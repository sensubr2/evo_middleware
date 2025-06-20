/*******************************************************************************
 *            Copyright (c) 2019       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_book.h
 *  \brief LPS Booking & Data Retrieval.
 *
 *  Interfaces to Booking and data retrieval from catalog
 *
 *  \author
 *
 */

#ifndef _LPSAPI_BOOK_H_
#define _LPSAPI_BOOK_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
/* This should be removed after moving data retriver to MW service */
#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
#include "pcdbif_rmd.h"
#ifdef ENABLE_EMD_SUPPORT
#include "systemstring.h"
#include <nds/xstd.h>
#include "systemtime.h"
#include "dp_mdm.h"
#endif
#endif

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define SYNOPSIS_MAX_SIZE   (255)
#define DOWNLOAD_ID_MAX_SIZE (64)
/* CQ00890490 -In convertJavaUnicodeToDVB() we make a call to the corresponding api based on the charset,
* in which the length is not considered for DVB string with DVB prefix byte(1 byte)  & NULL termination(2 byte for unicode and 1 byte for others).
* So the caller should allocate 3 extra bytes.
*/
#define PREFIX_AND_TER_LEN (3)
#define MAX_CONTENT_URL_LEN XCATALOG_MAX_CONTENT_SRC_URL_LEN
#define LPS_MAX_MEDIA_OBJECTS_SIZE    (2)

/* VERN3-T-009-Conditional Access API.doc,
cancelled: flag that informs if the IPPV was cancelled. If equal to 1, the IPPV was cancelled. */
#define IPPV_EVENT_PURCHASE_CANCELED (1)

/* Macro to check whether subscription mask is set in the history filter or not. */
#define IS_SUBCRIPTION_ENTITLEMENT(x) (((x & CA_ENTITLEMENT_SUBSCRIPTION) == CA_ENTITLEMENT_SUBSCRIPTION) ? TRUE : FALSE)

/* Macro to check whether asset is subscribed and authorized or not */
#define IS_SUBCRIPTION_ENTITLEMENT_AUTHORISED(x) ((IS_SUBCRIPTION_ENTITLEMENT(x->entitlement_type)\
                                                && ((x->entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK) \
                                                == CA_EVENT_STATUS_AUTHORISED_MASK)) ? TRUE : FALSE)

/* Macro to check whether asset is PPV or not */
#define IS_IPPV_ENTITLEMENT(x) (((x & CA_ENTITLEMENT_PPV) == CA_ENTITLEMENT_PPV) ? TRUE : FALSE)

/* NOTE:eventually this will be in the API (core should provide) */
/* content flag interpretations */
#define CONTENT_BIT_MULTI_LANGUAGE                  (0x01)
#define CONTENT_BIT_MULTI_EVENT_PPV_FLAG            (0x02)
#define CONTENT_BIT_FECM_EXISTS_FLAG                (0x04)
#define CONTENT_BIT_PPV_FLAG                        (0x08)

#define CONTENT_SI_FLAG_DATA                        (0xF0)
#define CONTENT_SI_CONTENT_DATA                     (0x0F)

/*Below constsants define the History Info type in NVRAM*/
#define PPV_HISTORY_CONTENT_TYPE_VOD    0x01
#define PPV_HISTORY_CONTENT_TYPE_PDL    0x02
#define PPV_HISTORY_CONTENT_TYPE_PPV    0x04
#define PPV_HISTORY_CONTENT_TYPE_GROUP  0x08
#define PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN         0x10
#define PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN   0x20
#define PPV_HISTORY_CONTENT_TYPE_GROUP_ISU   0x40


/* Added for transcode */
#define ILLEGAL_PROFILE_ID              (0X00) /* Invalid profile id*/

#define LPS_LANGUAGE_COUNT              (10)
#define LPS_LANGUAGE_CODE_SIZE          (4)

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
typedef enum _XTV_EVENT_STORAGE_LOCATION
{
    INTERNAL_DISK = 1,
    EXTERNAL_DISK = 2
}XTV_EVENT_STORAGE_LOCATION;

typedef enum _XTV_REMINDER_NOTIFY_TYPE
{
    XTV_REMINDER_NOTIFY_TYPE_UNKNOWN         = 0,
    XTV_REMINDER_NOTIFY_TYPE_REMIND          = 1,
    XTV_REMINDER_NOTIFY_TYPE_TUNE            = 2
} XTV_REMINDER_NOTIFY_TYPE;

typedef enum _XTV_EVENT_BOOKING_COMMIT_OPTION
{
    XTV_EVENT_BOOKING_COMMIT_OPTION_NONE                    = 0,
    XTV_EVENT_BOOKING_COMMIT_OPTION_CHECK_ALL_CONFLICT      = 1,
    XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT     = 2,
    XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_TUNER_CONFLICT   = 3,
    XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_DISK_CONFLICT    = 4,
    XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING         = 5
} XTV_EVENT_BOOKING_COMMIT_OPTION;

typedef enum _XTV_BOOKING_STATUS
{
    XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED             = -32,
    XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT            = -33,
    XTV_BOOKING_STATUS_CHANGE_STRATEGY                  = -34,
    XTV_BOOKING_STATUS_RESUME_RECORDING                 = -35,
    XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT = -36,
    XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE        = -37,
    XTV_BOOKING_STATUS_EXCEEDS_BOOKMARK_LIMIT           = -38,
    XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED                = -39,
    XTV_BOOKING_STATUS_CARD_NOT_INSERTED                = -40,
    XTV_BOOKING_STATUS_CARD_NOT_PAIRED                  = -41,
    XTV_BOOKING_STATUS_CSER_BOOKED                      = -42,
    XTV_BOOKING_STATUS_EVENT_EXPIRED                    = -43,
    XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT       = -44,
    XTV_BOOKING_STATUS_NONE                             = 0
} XTV_BOOKING_STATUS;

typedef enum _GUARD_TIME_MASK
{
    GUARD_TIME_MASK_NONE,
    START_GUARD_TIME_MASK,
    END_GUARD_TIME_MASK
}GUARD_TIME_MASK;

typedef enum _XTV_DISK_RECORD_INFO
{
    XTV_DISK_RECORD_INFO_ESTIMATED_SIZE     = 0,
    XTV_DISK_RECORD_INFO_ACUTAL_SIZE        = 1,
    XTV_DISK_RECORD_INFO_PARTION_TYPE       = 2,
    XTV_DISK_RECORD_INFO_STORE_TYPE         = 3,
    XTV_DISK_RECORD_INFO_SET_PARTION_TYPE   = 4,
    XTV_DISK_RECORD_INFO_SET_STORE_TYPE     = 5,
    XTV_DISK_RECORD_INFO_ARCHIVED           = 6
} XTV_DISK_RECORD_INFO;

typedef enum _XTV_DATA_RETRIEVER_PROPS_STATUS
{
    XTV_RMD_PROPS_NONE      = 0x0,
    XTV_RMD_PROPS_REQUESTED = 0x1,
    XTV_RMD_PROPS_UPDATED   = 0x2,
    XTV_RMD_PROPS_ALL   = 0xF,
    XTV_GRP_PROPS_NONE      = 0x00,
    XTV_GRP_PROPS_REQUESTED = 0x10,
    XTV_GRP_PROPS_UPDATED   = 0x20,
    XTV_GRP_PROPS_ALL   = 0xF0
} XTV_DATA_RETRIEVER_PROPS_STATUS;

/* View report reason codes */
typedef enum _HEP_VIEW_REPORT_STATUS
{
    HEP_VIEW_REPORT_STATUS_INVALID = -1,
    HEP_VIEW_REPORT_STATUS_NOT_REPORTED = 0,
    HEP_VIEW_REPORT_STATUS_REPORTED,
    HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED,
    HEP_VIEW_REPORT_STATUS_SEND_ERROR,
    HEP_VIEW_REPORT_STATUS_DATA_FETCH_ERROR,
    HEP_VIEW_REPORT_STATUS_COMMUNICATION_ERROR,
    HEP_VIEW_REPORT_STATUS_INVALID_PACKET,
    HEP_VIEW_REPORT_STATUS_REGISTRATION_ERROR,
    HEP_VIEW_REPORT_STATUS_DOMAIN_NOT_AUTHORIZED,
    HEP_VIEW_REPORT_STATUS_SYSTEM_BUSY,
    HEP_VIEW_REPORT_STATUS_TIMEOUT,
    HEP_VIEW_REPORT_STATUS_CONTENT_ALREADY_EXPIRED,
    HEP_VIEW_REPORT_STATUS_UNKNOWN_ERROR
} HEP_VIEW_REPORT_STATUS;

/* Whenever this is modified please update PURCHASE_TYPE also */
typedef enum _LPS_PURCHASE_TYPE
{
    LPS_PURCHASE_TYPE_DOMAIN = 0,
    LPS_PURCHASE_TYPE_DEVICE = 1
} LPS_PURCHASE_TYPE;

/* Whenever this is modified please update PURCHASE_ACTION_TYPE also */
typedef enum _LPS_PURCHASE_ACTION_TYPE
{
    LPS_PURCHASE_ACTION_TYPE_INVALID       = 0,
    LPS_PURCHASE_ACTION_TYPE_VIEW_ONLY     = 1,
    LPS_PURCHASE_ACTION_TYPE_VIEW_AND_TAPE = 2,
    LPS_PURCHASE_ACTION_TYPE_PPV           = 3,
    LPS_PURCHASE_ACTION_TYPE_HEADEND       = 4,
    LPS_PURCHASE_WHEN_PPC_NOTIFY    = 5,
    LPS_PURCHASE_WHEN_EMM_RETRY     = 6,
    LPS_PURCHASE_WHEN_EPG_REQUEST   = 7
} LPS_PURCHASE_ACTION_TYPE;


/* client event property for parse preference */
typedef enum _LPS_EVENT_PROP_PARSE_PREFERENCE
{
    LPS_EVENT_PROP_PARSE_TITLE = 0x0,
    LPS_EVENT_PROP_PARSE_SYNOPSIS
}LPS_EVENT_PROP_PARSE_PREFERENCE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/* Event view report info. */
typedef struct _XTV_EVENT_REPORTED_VIEWED_INFO
{
    HEP_VIEW_REPORT_STATUS report_status;
    XPROGRAM_ID prog_id;
    XULONG offer_id;
    XULONG padding_bytes; /* As per XTV's requirement. */
} XTV_EVENT_REPORTED_VIEWED_INFO;

typedef struct _EXTENDED_EVENT_DESCRIPTION
{
    UBYTE* descr;
    USHORT len;
}EXTENDED_EVENT_DESCRIPTION;

/* Holds media object info */
typedef struct LPS_MEDIA_DATA
{
    UBYTE *media_uri;
} LPS_MEDIA_DATA;

/* Holds list of media objects */
typedef struct LPS_MEDIA_INFO
{
    UBYTE num_of_media_objects;
    LPS_MEDIA_DATA media_data[LPS_MAX_MEDIA_OBJECTS_SIZE];
} LPS_MEDIA_INFO;

/* Holds the same list as PPM_API_IBSI_EVENT_INFO */
typedef struct _DVB_EVENT_IBSI_BOOKING_INFO_
{
    ULONG start_date_time;
    ULONG duration;
    ULONG event_id;
    ULONG event_rating;
    ULONG genre;
    ULONG sub_genre;
    ULONG flags;
    ULONG epg_info_bits;
    ULONG content_id;
    ULONG content_id_expiry_date;
    ULONG group_type;
    ULONG group_id;
    ULONG group_id_expiry_date;

    UBYTE event_name[EPGE_NV_MAX_EVENT_NAME_SIZE];
    USHORT event_name_length;

    UBYTE event_description[SYNOPSIS_MAX_SIZE];
    USHORT event_description_length;

    UBYTE *event_oppv;
    ULONG event_oppv_length;

    UBYTE *event_project_specific_info;
    ULONG event_project_specific_info_length;

} DVB_EVENT_IBSI_BOOKING_INFO;

/*!
 *  @brief - LPS_BOOKABLE_EVENT_INFO defined based on AppEngine's SCHEDULE_EVENT
 *
 *  \warning This enum needs to be updated whenever changes happen in AppEngine's
 *           SCHEDULE_EVENT
 */
typedef union _LPS_BOOKABLE_EVENT_INFO
{
    GRID_EVENT_INFO evt_grid;
    GENRE_SCH_GRID_EVENT evt_grid_item;
    NVOD_GENRE_REF_EVENT    nvod_evt_grid_item;
    NVOD_TIME_SHIFT_EVENT   nvod_ts_grid_item;
    DVB_EVENT_IBSI_BOOKING_INFO ibsi_event_info;
} LPS_BOOKABLE_EVENT_INFO;

/* PDL Changes */
typedef struct _IP_EVENT
{
    UBYTE event_content;
    UBYTE event_rating;
    UBYTE event_content_type;
    UBYTE event_category;
    UBYTE ip_event_type;
    BOOLEAN is_series;
    USHORT asset_id_len;
    USHORT fecm_len;
    XULONG group_program_id;
    XULONG event_duration;
    ULONG event_estimated_size;
    ULONG event_expected_size;
    ULONG series_id;
    UBYTE event_synopsis[SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN];
    UBYTE event_name[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
    UBYTE offer_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
    UBYTE oecm_url[EPGE_MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN];
    UBYTE url[MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN];
    UBYTE asset_id[EPGE_MAX_ASSET_ID_LENGTH + 1];
    UBYTE fecm[EPGE_MAX_FECM_LENGTH + 1];
    UBYTE epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH+1];
    UBYTE ext_event_info[EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN+PREFIX_AND_TER_LEN];
    USHORT asset_resolution_type;
    XULONG catchup_evt_start_time;
    LOCATOR evt_loc;
    LOCATOR parent_loc;
    ULONG event_classification_id;
    LPS_MEDIA_INFO media_info;
    UBYTE download_id[DOWNLOAD_ID_MAX_SIZE];
 } IP_EVENT;

typedef struct _XTV_BOOKABLE_EVENT
{
    LOCATOR                     event_loc           ;
    DVB_SERVICE_INFO            service_info        ;
    EXTENDED_DVB_SERVICE_INFO   ext_service_info    ;
    LPS_BOOKABLE_EVENT_INFO event_info;
    /* Below structure is used if "FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM"
       defined and used to pass media info(poster info) to store in DB(EMD) */
    LPS_MEDIA_INFO media_info;
} XTV_BOOKABLE_EVENT;

typedef struct _MANUAL_RECORD_BOOKING_OPTION
{
    XULONG  manual_record_start_time                ;
    XULONG  manual_record_duration                  ;
    XULONG  manual_record_end_time                  ;
    XUSHORT manual_record_frequency                 ;
    XUSHORT number_of_recordings_on_disk            ;
    XUCHAR  manual_record_select_days;
    XUCHAR  manual_record_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN];
} MANUAL_RECORD_BOOKING_OPTION;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*
Some of the differences between TBR and PRIME TIME BOOKING
     1. Tuner is reserved for PRIME TIME Bookings
     2. TBR is a single record entry.Only one record file. In PRIME the recordings are still based on events , also mutiple record files
*/
typedef struct _CSE_RECORD_BOOKING_OPTION
{
    XULONG  start_time ; /* start time of PRIME TIME ,Time in TimeStamp ( Time in sec from JAN1st1970) */
    XULONG  duration ;  /* Duration in seconds ex:6 hrs = 6*60*60 , events will be recorded for 6 hrs from start time   */
    XULONG  start_guard_duration ; /* Grace period for the events that start just before the start time in seconds */
    XULONG  end_guard_duration ; /* Grace period for the events that end after Prime Time Window in seconds */
} CSE_RECORD_BOOKING_OPTION;

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

/* Whenever this is modified please update PURCHASE_AUXILIARY_DATA also */
typedef struct _LPS_PURCHASE_AUXILIARY_DATA
{
    ULONG   offer_id;
    ULONG   entity_type;    /* PPV or PDL or package or IAPP*/
    LPS_PURCHASE_TYPE          purchase_type;  /* device or domain */
    LPS_PURCHASE_ACTION_TYPE   action_type;    /*Regular purchase or Head End Purchase */
    UBYTE  product_name[EPGE_NV_MAX_EVENT_NAME_SIZE];  /*productName in hep metadata*/
    UBYTE  product_price[EPGE_MAX_PRICE_STRING_LENGTH];  /*productPrice in hep metadata*/
    ULONG   payment_type;  /*paymentType in hep purchase payment info*/
} LPS_PURCHASE_AUXILIARY_DATA;

/*!
 *  @brief - LPS_BOOKING_PURCHASE_INFO defined based on AppEngine's PURCHASE_INFO
 *
 *  \warning This enum needs to be updated whenever changes happen in AppEngine's
 *           PURCHASE_INFO
 */
typedef struct _LPS_BOOKING_PURCHASE_INFO
{
    TAG purchase_slot_number;
    CA_IPPV_ACCOUNT_SLOT_DATA purchase_id_data;
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID purchase_id_extra_data;
    UBYTE    price_array[EPGE_MAX_PRICE_STRING_LENGTH];
    UBYTE    ex_purchase_data[EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE];
    PPV_TYPE ppv_type;
    UBYTE    entitlement_type;
    UBYTE    entitlement_status;
    ULONG    rental_duration;
    LOCATOR  xtv_event_locator;
    LOCATOR  dvb_event_locator;
    ULONG    final_expiration_date;
    UBYTE    nvram_slot_number;
    LPS_PURCHASE_AUXILIARY_DATA ppv_aux_data;
} LPS_BOOKING_PURCHASE_INFO;

typedef struct _XTV_EVENT_BOOKING_OPTION
{
    XUSHORT event_type                              ;
    XUSHORT event_booking_type                      ;
    XULONG  event_booking_priority                  ;
    XULONG  event_final_expiray_date                ;
    XULONG  event_expiray_date                      ;
    XULONG  event_booking_time                      ;
    XLONG   event_utc_booking_offset                ;
    XUSHORT event_disk_store_type                   ;
    XUSHORT event_disk_partition_type               ;
    XUSHORT copy_property                           ;
    LPS_BOOKING_PURCHASE_INFO event_ppv_data        ;
    XBOOL progressive_playback          ;
    MANUAL_RECORD_BOOKING_OPTION manual_record_option       ;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	CSE_RECORD_BOOKING_OPTION cse_record_option      ;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

    /*XULONG  event_start_extension                   ;
    XULONG  event_end_extension                     ;*/
    XBOOL auto_delete;
    XUSHORT folder_id;
    XULONG  offer_type;
    XUSHORT target_type;
} XTV_EVENT_BOOKING_OPTION;

typedef struct _XTV_EVENT_RECORD_TIME_INFO
{
    XULONG          prop_type;
    XULONG          xtv_event_record_start_time         ;
    XULONG          xtv_event_record_duration           ;
    /* TODO_Ramaraj : We need to support event extension time */
} XTV_EVENT_RECORD_TIME_INFO;

typedef struct _XTV_EVENT_DISK_INFO
{
    XULONG          prop_type;
    XULONG          xtv_event_disk_recorded_size        ;
    XULONG          xtv_event_disk_estimated_size       ;
    XULONG          xtv_event_disk_partition_type       ;
    XULONG          xtv_event_disk_store_type           ;
    XULONG          xtv_event_disk_archived_status      ;
} XTV_EVENT_DISK_INFO;

typedef struct
    _XTV_EVENT_STATUS_INFO
    {
        XULONG          prop_type;
        XULONG          xtv_event_status                    ;
        XULONG          xtv_event_record_status             ;
        XULONG          xtv_event_record_status_reason      ;
        XULONG          xtv_event_remind_status             ;
        XULONG          xtv_event_viewed_status             ;
        XULONG          xtv_event_booking_type              ;
        XULONG          xtv_event_last_played_position      ;
        XBOOL           xtv_event_program_to_copy           ;
        XBOOL           xtv_event_program_copied            ;
        XBOOL           xtv_event_fully_viewed              ;
    } XTV_EVENT_STATUS_INFO;

/* PDL Changes */
typedef struct
    _PDL_EVENT_INFO
    {
        UBYTE   content_type;
        UBYTE   url[MAX_CONTENT_URL_LEN + 1];
        XBOOL   progressive_playback_option;
        XULONG  event_catchup_starttime;
    }PDL_EVENT_INFO;
/* PDL Changes - END */

/* This is duplication from dataretriver. This should be removed after
   moving data retriver to MW service */
#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
typedef struct _LPS_DR_REQUEST_PARAMS
{
    ULONG catalog_id;
    BOOLEAN request_parent_info;
} LPS_DR_REQUEST_PARAMS;

#ifndef LPS_MAX_MEDIA_LIST_SIZE
#define LPS_MAX_MEDIA_LIST_SIZE         (4)
#endif /* LPS_MAX_MEDIA_LIST_SIZE */

typedef struct _LPS_DR_MEDIA_INFO_LIST
{
    UBYTE num_medias;
    PCDB_RMD_MEDIA_DATA media_info[LPS_MAX_MEDIA_LIST_SIZE];
} LPS_DR_MEDIA_INFO_LIST;

/*PCDB structures and EVODB structures will be removed from DR_TERTIARY_METADATA
 *and will be made as members of different  structures.
 *Void pointer to be added as a new member to DR_TERTIARY_METADATA and the same pointer
 *will act as reference to members of newly defined structures.
 *
 *This task will be taken up by OSN team in upcoming sprints */
typedef struct _LPS_DR_TERTIARY_METADATA
{
    ULONG episode_number;
    ULONG season_number;
    ULONG audio_format;
    ULONG aspect_ratio;
    ULONG year_of_release;
    USHORT star_rating;
    UBYTE country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN];
    UBYTE marketing_message[PCDB_RMD_MARKET_MSG_MAX_LEN];
    LPS_DR_MEDIA_INFO_LIST media_list;
    PCDB_RMD_AUDIO_LANGUAGE_LIST audio_lang_list;
    PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_lang_list;
    PCDB_RMD_EVENT_CRITIC_LIST critics_list;
    PCDB_RMD_AWARD_LIST award_info_list;
    PCDB_RMD_KEYWORD_TAG keyword_tag_list;
    PCDB_RMD_CREDIT credit_list;
#ifdef ENABLE_EMD_SUPPORT
    UBYTE dp_marketing_message[DP_RMD_MARKET_MSG_MAX_LEN];
    DP_RMD_MEDIA_LIST dp_media_list;
    DP_RMD_AUDIO_LANG_LIST dp_audio_lang_list;
    DP_RMD_SUBTITLE_LANG_LIST dp_subtitle_lang_list;
    DP_RMD_CRITIC_REVIEWS dp_critics_list;
    DP_RMD_CREDIT_LIST dp_credit_list;
#endif /*ENABLE_EMD_SUPPORT*/
 } LPS_DR_TERTIARY_METADATA;
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
#define LPS_MAX_EVENT_NAME_SIZE       (61)

typedef struct _LPS_DR_GROUP_INFO
{
    ULONG   group_type;
    ULONG   series_id;
    UBYTE   group_id[EPGE_MAX_LOCATOR_URI_LENGTH];
    UBYTE    group_title[LPS_MAX_EVENT_NAME_SIZE];
    UBYTE   parent_group_id[EPGE_MAX_LOCATOR_URI_LENGTH];
}LPS_DR_GROUP_INFO;

#endif /* FEATURE_GROUP_PROP_IN_HDD */

typedef struct _LPS_TRANSCODE_EVENT_PROPERTY_
{
    ULONG source_id; /* signup-id in case of series transcode booking, program id in case of single event transcode booking */
    ULONG profile_id;
    ULONG series_id; /* used in case of series transcode booking */
    UBYTE audio_lang[LPS_LANGUAGE_COUNT][LPS_LANGUAGE_CODE_SIZE];
    UBYTE subt_lang[LPS_LANGUAGE_COUNT][LPS_LANGUAGE_CODE_SIZE]; /* should determine the array size still */
    /*If required,add more transcode property here */
}LPS_TRANSCODE_EVENT_PROPERTY;

typedef struct _LPS_TRANSCODE_BOOKING_OPTIONS_
{
    LPS_TRANSCODE_EVENT_PROPERTY transcode_event_property;
    XTV_BOOKING_TYPE xtv_book_type; /* To specify whether single event transcode booking or series transcode booking */
    XTV_SERIES_TRANSCODE_BOOK_OPTION option; /* To specify booking option in case of series transcode booking */
}LPS_TRANSCODE_BOOKING_OPTIONS;

typedef struct _CONTENT_OFFSET_INFO
{
    USHORT offset_type;
    ULONG  offset_value;/* time offset in msec */
} CONTENT_OFFSET_INFO;

typedef struct _CONTENT_OFFSET_INFO_LIST
{
    USHORT num_of_offsets;
    CONTENT_OFFSET_INFO *offset_info;
} CONTENT_OFFSET_INFO_LIST;

/* delimiter and event property parse preference struct to be hold client defined values */
typedef struct _LPS_EVENT_PROP_PARSE_CONFIG
{
    UBYTE *delimiter;
    LPS_EVENT_PROP_PARSE_PREFERENCE event_prop_type;
}LPS_EVENT_PROP_PARSE_CONFIG;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
/*! \brief Adds the event in Xcatalog temporarily.
 *        User has to call 'LPS_API_CommitBookedEvent' to make the entry
 *         permanently. Also if the booking type is SERIES user has to call the API
 *         LPS_API_XSeriesBookSeries
 *
 * \param : booking_state
 * \param : xtv_booking_option
 * \param : xtv_bookable_event
 * \param : xtv_booked_event_loc
 * \param : old_booking_type
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_BookEvent(_in_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
        _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
        _out_ LOCATOR *xtv_booked_event_loc,
        _out_ XTV_BOOKING_STATUS *booking_state,
        _out_ XTV_BOOKING_TYPE *old_booking_type);

/*! \brief Adds the IP event in Xcatalog
 *
 * \param : bookable_event
 * \param : booked_xtv_event_loc
 * \param : booking_option
 * \param : booking_state
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_BookIPEvent(_in_ IP_EVENT *bookable_event,
                            _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                            _out_ LOCATOR *booked_xtv_event_loc,
                            _out_ XTV_BOOKING_STATUS* booking_state);

#ifdef FEATURE_SYNC_AND_GO
/*! \brief Adds the Transcode event in Xcatalog
 *
 * \param : xtv_event_src_loc
 * \param : transcode_profile_id
 * \param : xtv_transcode_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_BookTranscodeEvent(_in_  LOCATOR *xtv_event_src_loc,
            _in_  XULONG transcode_profile_id,
            _out_ LOCATOR *xtv_transcode_event_loc);

/*! \brief Adds the Series/Event Transcode in EvoDb/Xcatalog with ex info
 *
 * \param : booking_options in param specifying transcode booking property,
            booking type and signup action
 * \param : xtv_transcode_event out param specifying transcode event/series ID
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_BookTranscodeEx(
                        _in_ LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                        _out_ ULONG *xtv_transcode_event);

/*! \brief Adds the delete the transcode event from Xcatalog
 *
 * \param : event_locator
 * \param : cancel_option
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_DeleteTranscodeEvent(_in_ LOCATOR *event_locator,
            _out_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option,
            _in_ ULONG transcode_id);

/*! \brief To get the current state of the transcode event from the catalog
 *
 * \param[IN] : event_locator
 * \param[IN] : TRANSCODE_STATE or TRANSFER_STATE
 * \param[OUT] : sideload_state
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetSideloadState(_in_ LOCATOR *event_locator,
            _in_ UBYTE type, _out_ USHORT *sideload_state);

/*! \brief To get the transcoded event locators
 *
 * \param[IN] : event_locator
 * \param[OUT] : no_of_locators
 * \param[OUT] : locators
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetTranscodedLocators(_in_ LOCATOR *source_event_locator,
    _out_ USHORT *no_of_locators, _out_ LOCATOR *transcoded_event_locator);

/*! \brief Get the Transcode Event property from catalog
 *
 * \param : event_locator
 * \param : transcode_property_info
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetTranscodeEventProperty(_in_ LOCATOR *event_locator,
            _out_ LPS_TRANSCODE_EVENT_PROPERTY *transcode_property);

/*! \brief Get the Transcode Event booking status from the catalog
 *
 * \param : event_locator
 * \param : transcode_booking_status
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventTranscodeBookingStatus(_in_ LOCATOR* xtv_event_loc,
                                         _out_ XTRANSCODE_BOOKING_STATUS* transcode_booking_status);
#endif /*  FEATURE_SYNC_AND_GO */

/*! \brief Makes the ReviewBuffer event to permanent recording event
 *
 * \param : booking_state
 * \param : rb_event_loc
 * \param : service_info
 * \param : xtv_booked_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_BookReviewBufferEvent(_in_ LOCATOR *rb_event_loc,_in_ DVB_SERVICE_INFO *service_info,
        _out_ LOCATOR *xtv_booked_event_loc,_out_ XTV_BOOKING_STATUS *booking_state);

/*! \brief Makes the temporary entry in Xcatalog to permanent
 *
 * \param : booked_xtv_event_loc
 * \param : booking_commit_option
 * \param : is_commit_done
 * \param : xtv_booking_type
 * \param : xtv_booking_strategy
 * \param : original_booking_type
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_CommitBookedEvent(
            _in_ XTV_BOOKING_TYPE xtv_booking_type,
            _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
            _in_ LOCATOR *booked_xtv_event_loc,
            _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
            _out_ XBOOL *is_commit_done,
            _in_ XTV_BOOKING_TYPE original_booking_type);

/*! \brief stops the recording/removes the event from Xcatalog basedon the cancel
 *        option
 *
 * \param : xtv_event_loc
 * \param : xtv_event_cancel_option
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_CancelXTVEvent(_in_ LOCATOR *xtv_event_loc,
        _in_ XTV_EVENT_CANCEL_OPTION xtv_event_cancel_option);

/*! \brief Gets the Event name from broadcast event name. For recurrence events
 * the event name is sent in this following format
 * <Language prefix>0x8C<series name><b>0x8D<chapter number>0x8E<episode name>
 * event name will be extracted from broadcast event name if input
 * parameter is_parsing_required is true, otherwise broadcast event
 * name will be returned.
 *
 * \param : evt_name
 * \param : is_parsing_required
 * \param : size
 * \param : xtv_evt_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_GetXTVEventName(_in_ LOCATOR *xtv_evt_loc,
                                _in_ XBOOL  is_parsing_required,
                                _out_ UBYTE *evt_name,
                                _in_out_ USHORT *size);

/*! \brief Function to extract the parsed event name from the
 * broadcast event name.Parsing will be done based on
 * the delimiter present in the broadcast eventname
 *
 * \param : evt_name
 * \param : parsed_event_name
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_GetParsedXTVEventName(_in_ UBYTE *evt_name,
                                  _out_ UBYTE *parsed_event_name);

/*! \brief Gets the Episode name from event name. For recurrence events
 * the event name is sent in this format
 * <Language prefix>0x8C<series name><b>0x8D<chapter number>0x8E<episode name>
 *
 * \param : chapter_number
 * \param : size
 * \param : xtv_evt_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventChapterNumber(_in_ LOCATOR *xtv_evt_loc,
    _out_ UBYTE *chapter_number, _in_out_ USHORT *size);

/*! \brief To get the event description from xcatalog for the given xtv locator
 *
 * \param : evt_desc
 * \param : size
 * \param : xtv_evt_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_GetXTVEventDescription(_in_ LOCATOR *xtv_evt_loc,
 _out_ UBYTE *evt_desc, _in_out_ USHORT *size);

/*! \brief To get the schedule event (SI) information from xcatalog for the given
 * xtv locator
 *
 * \param : event_locator
 * \param : evt_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventSchedulerEventInfo(_in_ LOCATOR *event_locator,
     _out_ LPS_BOOKABLE_EVENT_INFO *evt_info);

/*! \brief To get the corresponding dvb event locator from xcatalog for the given
 * xtv locator
 *
 * \param : event_locator
 * \param : scheduler_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,
 _out_ LOCATOR *scheduler_locator);

/*! \brief To get the service name from xcatalog for the given
 * xtv locator
 *
 * \param : event_locator
 * \param : evt_service_name
 * \param : size
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventServiceName(_in_ LOCATOR *event_locator,
     _out_ UBYTE *evt_service_name, _in_out_ USHORT *size);

/*! \brief Fetches the recording start time and duration from the xcatalog
 *
 * \param : event_locator
 * \param : record_time_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventRecordTimeInfo(_in_ LOCATOR *event_locator,
     _out_ XTV_EVENT_RECORD_TIME_INFO *record_time_info);

/*! \brief To get the event booking info which was set during booking time of
 * that event
 *
 * \param : booking_option_info
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventBookingInfo(_in_ LOCATOR *event_locator,
     _out_ XTV_EVENT_BOOKING_OPTION *booking_option_info);

/*! \brief To get the disk size occupied by downloaded events
 * from xcatalog
 *
 * \param : total_downloaded_disk_size
 *
 * \retVal : XSTATUS
 */

XSTATUS
 LPS_API_GetXTVDownloadedEventDiskSize(_out_ XULONG *total_downloaded_disk_size);

/*! \brief To get the disk information(recorded size, estimated size, storage type)
 * from xcatalog
 *
 * \param : disk_size_info
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */

XSTATUS
 LPS_API_GetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
     _out_ XTV_EVENT_DISK_INFO *disk_size_info);

/*! \brief To set the disk information(recorded size, estimated size, storage type)
 * to the booked event in xcatalog
 *
 * \param : disk_info
 * \param : disk_record_info_code
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */

XSTATUS
 LPS_API_SetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
      _in_ XTV_EVENT_DISK_INFO *disk_info,
      _in_ XTV_DISK_RECORD_INFO disk_record_info_code);

/*! \brief Sets the copy flag for an XTV event booked for record
 *
 * \param : copy_property
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
  LPS_API_SetXTVEventCopyInfo(_in_ LOCATOR *event_locator,
       _in_ XBOOL copy_property);

/*! \brief Retrieves the value of prop E_XCATALOG_PROP_PLAYING
 *
 * \param : event_locator
 * \param : playback_status
 *
 * \retVal : XSTATUS
 */
XSTATUS
  LPS_API_GetPlaybackStatus (_in_ LOCATOR *event_locator,
     _out_ BOOLEAN  *playback_status);

/*! \brief Sets the Last Playback Position
 *
 * \param : event_locator
 * \param : last_playback_position
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_SetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator,
     _in_ XULONG last_playback_position);

/*! \brief Retrieves the event status info(like recoed status, viewed status,
 * remider status, etc refer. XTV_EVENT_STATUS_INFO)
 *
 * \param : event_status_info
 * \param : xtv_evt_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventStatusInfo(_in_ LOCATOR *xtv_evt_loc,
     _out_ XTV_EVENT_STATUS_INFO *event_status_info);

/*! \brief API to get the Manual Record Frequency for event which is booked
 * as manual record
 *
 * \param : frequency
 * \param : xtv_evt_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetManualRecordFrequency(_in_ LOCATOR *xtv_evt_locator,
                                         _out_ XULONG *frequency);

/*! \brief Get the PPV info for the event
 *
 * \param : ppv_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventPpvInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *ppv_info);

/*! \brief Set the PPV info for the event
 *
 * \param : ppv_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_SetXTVEventPpvInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info);

/*! \brief Gets the event booking type
 *
 * \param : booking_type
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
     _out_ XTV_BOOKING_TYPE *booking_type);

/*! \brief Sets the event booking type
 *
 * \param : booking_type
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_SetXTVEventBookingType(_in_ LOCATOR *event_locator,
     _in_ XTV_BOOKING_TYPE booking_type);

/*! \brief Checks the event is series event
 *
 * \param : event_locator
 * \param : is_series_event
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_IsSeriesEvent(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_series_event);

/*! \brief Get the booking type of this event if booked
 * ULive00795750
 * If the eventStartTime is passed as 0, fetch it from CORE else use the passed
 * value
 * \param : booking_type
 * \param : dvb_event_locator
 * \param : eventStartTime
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_IsEventBooked(_in_ LOCATOR *dvb_event_locator, _in_ ULONG eventStartTime,
     _out_ XTV_BOOKING_TYPE *booking_type);

/*! \brief Sets the accepted state for current (reminder)booked event
 *
 * \param : booked_xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_BookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc );

/*! \brief Retrieves the PDL event info
 *
 * \param : event_locator
 * \param : pdl_event_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetPDLEventInfo(_in_ LOCATOR *event_locator, _out_ PDL_EVENT_INFO *pdl_event_info);

/*! \brief Retrieves the content status
 *
 * \param : content_status
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetXTVEventContentStatus(_in_ LOCATOR* xtv_event_loc,
    _out_ XCONTENT_STATUS*  content_status);

/*! \brief Gets the PDL event download status
 *
 * \param : downlaod_status
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_GetPDLEventDownloadStatus(_in_ LOCATOR* xtv_event_loc,
    _out_ XDOWNLOAD_BOOKING_STATUS*     downlaod_status);

/*! \brief checks the given event is download event
 *
 * \param : is_download
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_IsDownloadEvent(_in_  LOCATOR* xtv_event_loc,
    _out_ BOOLEAN* is_download);

/*! \brief Get the accepted state for current booked event
 *
 * \param : booked_xtv_event_loc
 * \param : isaccepted
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_IsBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc, _out_ ULONG *isaccepted  );

/*! \brief to get the FECM for the requested event
 *
 * \param : fecm
 * \param : length
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_QueryFecm(_in_ LOCATOR *xtv_event_locator, _out_ UBYTE* fecm ,_out_ USHORT *length);

/*! \brief Set PPV History Info IN NVRAM
 *
 * \param : catalog_id
 * \param : content_type
 * \param : event_name
 * \param : loc
 * \param : purchase_info
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetPurchaseHistoryInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *purchase_info,
    _in_ UBYTE* event_name , _in_ UBYTE content_type , _in_ LOCATOR *loc,
                                              _in_ USHORT catalog_id);

#ifdef FEATURE_BOOKMARKS
/*! \brief Adds bookmark at given offset from the start position
 *
 * \param : booking_state
 * \param : bookmark_position
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_AddBookmark(_in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position,
 _out_ XTV_BOOKING_STATUS *booking_state);

/*! \brief removes bookmark at given offset from the start
 *  position
 *
 * \param : bookmark_position
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS
 LPS_API_DeleteBookmark(_in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position);

/*! \brief moves to the previous bookmark
 *
 * \param : bookmark_position
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS - OK if success
 *                   - XINFO_ERR_SKIP_POINT if bookmark navigation fails
 */
XSTATUS
 LPS_API_MoveToPreviousBookmark(_in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_position);

/*! \brief moves to the next bookmark
 *
 * \param : bookmark_position
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS - OK if success
 *                   - XINFO_ERR_SKIP_POINT if bookmark navigation fails
 */
XSTATUS
 LPS_API_MoveToNextBookmark(_in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_position);
#endif /* FEATURE_BOOKMARKS*/

#ifdef FEATURE_EXT_EVENT_INFO
/*! \brief API to get Extended event information from the XTV catalog
 *
 * \param : evt_loc
 * \param : extended_descr
 * \param : length
 *
 * \retVal : XSTATUS - OK - If got info from XTV catalog successfully
 */
XSTATUS LPS_API_GetXTVExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *extended_descr,
        _in_out_ XUSHORT *length);
#endif /*FEATURE_EXT_EVENT_INFO*/

/*! \brief API to update the Nvram card ppv slot data on callback of smart card
 *  update EV_CA_EVENT_ACCOUNT_SLOT_UPDATE
 *
 * \param : payload
 *
 * \retVal : XSTATUS OK - If able to update Nvram successfully
 */
XSTATUS
    LPS_API_UpdateNvramPPVCardSlotData( _in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload);

/*! \brief To Modify Name of an Event
 *
 * \param : event_name
 * \param : xtv_event_loc
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_SetEventName(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING event_name);

/*! \brief Compares the given xtv event ID for equality
 *
 * Why is this Function written ?
 *        For Girgit on Fusion project, the xtv program ID will not be
 *        unique for a given xtv event Fusion middleware gives different
 *        xtv prog IDs on each request even for the same events.
 *
 *        So, for GRE, the comparison of the two xtv locators cannot be
 *        done in Java layer, as they differ.
 *
 *        This needs to done in the below layer by querying the
 *        additional properties from Fusion
 *
 * \param : is_equal
 * \param : xtv_evt_id_1
 * \param : xtv_evt_id_2
 *
 * \retVal : XSTATUS XSTATUS_OK - As there is no lower layer call,
 *                               this function, as of now, always
 *                               returns XSTATUS_OK.
 *
 *                               For GRE, it will return XSTATUS_ERROR
 *                               in case of any lower layer call failure
 */
XSTATUS
    LPS_API_IsXTVEvtIdEqual(_in_ XPROGRAM_ID xtv_evt_id_1,
                                    _in_ XPROGRAM_ID xtv_evt_id_2,
                                    _out_ BOOLEAN *is_equal );

/*! \brief so far, we were using the catalog private buffer only for
 *          BISS config. now we have a requirement to store the EPG
 *          info bit along with existing data.
 *
 * \param : catalog_data
 * \param : event_locator
 * \param : item_id
 * \param : length
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS
    LPS_API_GetXTVEventPrivateData(_in_ LOCATOR *event_locator, _in_ UBYTE item_id,
        _out_ UBYTE *catalog_data,_out_ USHORT *length );

/*! \brief Get the OPPV ID from the Catalog
 *
 * \param : length
 * \param : locator
 * \param : oppv_id
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS
    LPS_API_GetOPPVEventIdentifier(_in_ LOCATOR *locator,
                                _in_ USHORT length, _out_ UBYTE *oppv_id);

#ifdef FEATURE_IP_PDL
/*! \brief Get the IP event locator info.
 *
 * \param : event_locator
 * \param : ip_event_locator
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS
    LPS_API_GetIPEventLocator(_in_ LOCATOR *event_locator,
                                    _out_ LOCATOR *ip_event_locator);
#endif /*FEATURE_IP_PDL */

/*! \brief To get the event service type from catalog property
 *
 * \param : event_locator
 * \param : evt_service_type
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_GetEventServiceType(_in_ LOCATOR *event_locator, _out_ XUSHORT *evt_service_type);

/*! \brief To get the event service type from catalog property
 *
 * \param : dvb_service_type
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetEventDVBServiceType(_in_ LOCATOR *event_locator,
            _out_ SERVICE_TYPE *dvb_service_type);

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*! \brief Checks if the given program is compatible with the
 *  present smart card or not
 *
 * \param : event_locator
 * \param : is_ca_compatible
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_IsCACompatible(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

/*! \brief Get the [pseudo channel number from the XTV event
 *
 * \param : event_locator
 * \param : pseudo_ch
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_GetXTVEventServicePseudoChNumber(_in_ LOCATOR *event_locator,
        _out_ SERVICE_CHANNEL_NUM *pseudo_ch);

/*
 * \param : catalog_data
 * \param : item_id
 * \param : length
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventPrivateData(_in_ LOCATOR *xtv_event_locator,
    _in_ UBYTE item_id, _in_ UBYTE *catalog_data, _in_ USHORT length);

/*! \brief API to convert an event from one partition to another
 *                      partition on same disk.
 *
 * \param[in] : booking_type
 * \param[in] : from_loc
 * \param[in] : to_loc
 * \param [out]: xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_ConvertEvent(_in_ LOCATOR *from_loc, _in_ LOCATOR *to_loc,
            _in_ XULONG booking_type, _out_ LOCATOR *xtv_locator);

/*! \brief Returns catchup availability info of an event.
 *
 * \param : evt_loc
 *
 * \retVal : BOOLEAN -true is catch-up available else false
 */
BOOLEAN LPS_API_IsCatchUpAvailable(_in_ LOCATOR *evt_loc);

/*! \brief Identifies whether the content is being remotely played
 *                  by any remote device or not
 *
 * \param : xtv_loc
 *
 * \retVal : BOOLEAN -TRUE - If content is being played remotely.
 *                    FALSE - otherwise.
 */
BOOLEAN LPS_API_IsPlayingRemotely(_in_ LOCATOR *xtv_loc);

/*! \brief Returns restartability of an event.
 *
 * \param : evt_loc
 *
 * \retVal : BOOLEAN -true event is restartable else false
 */
BOOLEAN LPS_API_IsRestartable(_in_ LOCATOR *evt_loc);

/* AppEngine other modules requires below APIs */

/*! \brief Special function for CA 4 ITV to directly set the History item.
 *
 * \param : price
 * \param : slot_number
 * \param : title
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetHistoryInfo(USHORT slot_number, UBYTE *title, UBYTE *price);

/*! \brief Sets all the element of booked program with default values
 *
 *
 * \retVal : void
 */
void LPS_API_ResetAllBookedProgram(void);

/*! \brief Sets all the element of booked program History with default values
 *
 * \retVal : void
 */
void LPS_API_ResetAllBookedProgramHistory(void);

/*! \brief Returns the event content type for passed program ID
 *
 * \param : xtv_locator
 *
 * \retVal : UBYTE -content type
 */
UBYTE LPS_API_GetCurrentXTVEventContentType(_in_ LOCATOR *xtv_locator);

#ifdef FEATURE_MR_DVR_SERVER
/*! \brief Update the remote session count for the event. update session count
 *  can be +ve/ -ve, Depending upon this it session count will be incremented or
 *  decremented.
 *
 * \param : file_name
 * \param : update_count
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_UpdateRemoteSessionCount(_in_ XUCHAR *file_name, _in_ XLONG update_count);
#endif /* FEATURE_MR_DVR_SERVER */

/*! \brief Gets the xtvevent locator if that dvb event locator already in Catalog.
 *
 * \param : dvb_evt_locator
 * \param : xtv_filter_type - to find out the catalog where to search
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK     on successful updation
 *   XSTATUS_ERROR  otherwise.
 */
XSTATUS LPS_API_GetXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator);

/*! \brief Gets the event id from xtv program id.
 *
 * \param : xtv_prog_id
 * \param : event_id
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK     on successful updation
 *   XSTATUS_ERROR  otherwise.
 */
XSTATUS LPS_API_GetEventIdFromProgId(XPROGRAM_ID xtv_prog_id, USHORT *event_id);

/*! \brief Gets whether the event is locked or not.
 *
 * \param : xtv_event_locator
 *
 * \retVal : XBOOL
 *   XTRUE     if locked
 *   XFALSE    if not lockeds
 */
XBOOL LPS_API_IsEventLocked(_in_ LOCATOR *xtv_event_locator);

/* ----------------- EIM funciton converted to API ------------*/

/*! \brief Recovers the NVRAM data if any corruption
 *
 *
 * \retVal : STATUS
 */
STATUS LPS_API_RecoverNvramCardSlotPPVData(void);

/*! \brief Recovers the NVRAM data if any corruption
 *
 * \retVal : STATUS
 */
STATUS LPS_API_RecoverNvramBookedProgramHistory(void);

/*! \brief gets the RB booking info (E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT)
 *
 * \param : event_locator
 * \param : rb_bevent_booking_info
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventReviewBufferBookingInfo(_in_ LOCATOR *event_locator,
        _out_ XULONG *rb_bevent_booking_info);

/*! \brief TO create/recreate reminder list in case of BAT/ TDT updates
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgCreateReminderListToNotify(void);

/*! \brief Gets the service locator from given xtv event locator
 *
 * \param : xtv_locator
 * \param : serv_locator
 *
 * \retVal : BOOLEAN - return TRUE if service locator found else FALSE
 */
BOOLEAN LPS_API_XCtlgGetServiceLocatorFromXtvLocator(_in_ LOCATOR *xtv_locator,
    _out_ LOCATOR *serv_locator);

/*! \brief To update event view status
 *
 * \note Used only in streamstate.c
 *
 * \param : fully_viewed_status
 * \param : prog_id
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgUpdateXtvEventFullyViewedStatus(_in_ XPROGRAM_ID prog_id ,
    _in_ BOOLEAN fully_viewed_status);

/*! \brief Returns Event recording start time
 *
 * \note Used only in streamstate.c
 *
 * \param : evt_start_time
 * \param : xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVEventStartTime(LOCATOR *xtv_locator,
    _out_ XULONG *evt_start_time);

XSTATUS LPS_API_XCtlgSetFECMPushExpiryDate(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date);

/*! \brief Sets FECM Push expiry date in Xcatalog for corresponding xtv locator
 *
 * \note  Used only in videoguard.c
 *
 * \param : expiration_date
 * \param : prog_handle_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgSetXTVEventExpiryDate(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date);

/*! \brief Sets FECM expiry date in Xcatalog for Review Buffer for corresponding xtv locator
 *
 * \note  Used only in videoguard.c
 *
 * \param : expiration_date
 * \param : prog_handle_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgSetXTVEventExpiryDateForRB(_in_ LOCATOR *prog_handle_loc,
    _in_ ULONG  expiration_date);

/*! \brief Sets FECM final expiry date in Xcatalog for Review Buffer for corresponding xtv locator
 *
 * \note  Used only in videoguard.c
 *
 * \param : final_expiration_date
 * \param : xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(_in_ LOCATOR *xtv_locator,
    _in_ ULONG final_expiration_date);

/*!\brief Get if the recorded content is PPV or OPPV of the given
 *              program id in the general  catalog
 *
 * \note  Used only in videoguard.c
 *
 * \param : is_ppv
 * \param : prog_id
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgIsPPVOPPVContent(XPROGRAM_ID _in_ prog_id, _out_ XBOOL *is_ppv);

/*! \brief Returns Purchase packets
 *
 * \note  Used only in videoguard.c
 *
 * \param : prog_id
 * \param : property_data
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVPropPurchasePackets( _in_ XPROGRAM_ID prog_id,
    _out_ XDATA *property_data);

/*! \brief Returns the status of whether the event is currently recording
 *
 * \param : xtv_loc
 *
 * \retVal : BOOLEAN - TRUE if currently recording else FALSE
 */
BOOLEAN LPS_API_XCtlgIsCurrentlyRecording(_in_ LOCATOR *xtv_loc);

/*! \brief Returns the status of whether the event is current Manual recording of PT event has been stopped by user
 *
 * \param : xtv_loc
 *
 * \retVal : BOOLEAN - TRUE if currently PT recording stopped by user else FALSE
 */
BOOLEAN LPS_API_XCtlgIsCurrentlyPTRecordingStopped(_in_ LOCATOR *xtv_loc);

/*! \brief Returns the staus of recording which may have one of the value from
 *         \b XTV_EVENT_RECORD_STATUS
 *
 * \note Used only in remotesrsaction.c
 *
 * \param : xtv_locator
 * \param : record_status
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVEventRecordStatus(_in_ LOCATOR *xtv_locator,
    _out_ XTV_EVENT_RECORD_STATUS *record_status);

/*! \brief Returns the XTV event locator from IP locator
 *         \b XTV_EVENT_RECORD_STATUS
 *
 * \note Used only in remoteaction.c
 *
 * \param[in] : *ip_locator
 * \param[out] : *xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator,
    _out_ LOCATOR *xtv_locator);

/* Used only in remoteavtaction.c */
XSTATUS LPS_API_XCtlgGetXTVLocatorFromFileName(_in_ UBYTE *file_name,
    _in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc);

/* Used only in remoteavtaction.c */
XSTATUS LPS_API_XCtlgGetXTVEventFileName(_in_ LOCATOR *xtv_loc, _out_ XUCHAR *file_name,
    _in_out_ XUSHORT *length);

/*! \brief checks whether the given prog_id is PPV content or not.
 *
 * \param : is_ppv
 * \param : xtv_loc
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_IsPPVContent(_in_ LOCATOR *xtv_loc, _out_ XBOOL *is_ppv);

/*! \brief API to set event ppv type
 *
 * \note  Used only in videoguard.c
 *
 * \param : ppv_type
 * \param : XSTATUS
 *
 * \retVal : xtv_loactor
 */
XSTATUS LPS_API_XCtlgSetXTVEventPPVType(_in_ LOCATOR *xtv_loactor,
    _in_ PPV_TYPE ppv_type);

/*!\brief API to set Final expiration date of given xtv event locator
 *
 * \note  Used only in videoguard.c
 *
 * \param : final_expiration_date
 * \param : xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDate(_in_ LOCATOR *xtv_locator,
    _in_ ULONG final_expiration_date);

/*! \brief To delete all the events from disk which is called during format disk
 *
 * \note Used only in xtvcontrol.c
 *
 * \param : filter_data
 * \param : catalog_filter
 * \param : catalog_sort
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgDeleteAllItemsByFilterData(_in_ XULONG filter_data,
    _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort);

/*! \brief To get the approximate free disk size
 *
 * \note Used only in xtvcontrol.c
 *
 * \param[in] : xfilter_type
 * \param[in] : add_deleted
 * \param[in] : remove_booked
 * \param[out] : *disk_size
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetApproxFreeDiskSize(_in_ XLONG xfilter_type, _in_ XBOOL add_deleted,
    _in_ XBOOL remove_booked, _out_ XULONG *disk_size);

/*! \brief To Get the Estimated Disk Duration of booked programs in seconds
 *
 * \note Used only in xtvcontrol.c
 *
 * \param[out] : *disk_duration
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetApproxEstimatedDiskDuration(_out_ XLONG *disk_duration);

/*! \brief  To set Xcatalog property (playback recommanded) once enough contents
 *          are downloaded. this is required to update the Xcatalog that enough
 *          contents are being downloaded to start the playback
 *
 * \param : prog_id
 * \param : is_playback_recommended
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus( _in_ XPROGRAM_ID prog_id,
                                _in_ XBOOL is_playback_recommended);

/*! \brief  To get Xcatalog property (E_XCATALOG_PROP_TEMP) status
 *
 * \param : *xtv_event_loc
 * \param[out] : *is_temp
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVEventTempProperty(_in_ LOCATOR *xtv_event_loc,
    _out_ XBOOL *is_temp);

#ifdef FEATURE_XPUSH
/*! \brief Returns the xtv event locator from the ucrid, this API is used in case of
 *         XPUSH content delete request which internally sets the filter type as
 *         NETWORK_QUOTA.
 *
 * \param[in] : ucrid_id
 * \param[out] : *xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XCtlgGetXTVLocatorByUCrid(_in_ ULONG ucrid_id, _out_ LOCATOR *xtv_locator);

/*! \brief To delete the XPUSH entry from NETWORK_QUOTA.
 *
 *  \note This API called in sequence of XPUSH content delete, first the API
 *        'LPS_API_XCtlgGetXTVLocatorByUCrid' is called which internally sets the
 *        filter type as NETWORK_QUOTA and then this API called so it directly gets only
 *        filter catalog handle and deletes the event.
 *
 * \param : xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XpushDeleteXtvEvent(_in_ LOCATOR *xtv_locator);
#endif

/* This API defined for CD requests for Unlink booking from series, but needs to check
 * the handling inside this is fine
 */
/*! \brief This API defined for CD requests for Unlink booking from series, but needs to check
 *          the handling inside this is fine
 *
 * \param : xtv_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_UnlinkBookingFromSeries(_in_ LOCATOR *xtv_locator);

/*! \brief API gets the record start time offset[E_XCATALOG_PROP_EIT_START_OFFSET]
 *         from XCATALOG for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *record_offset
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventRecordStartTimeOffset(_in_ LOCATOR *event_locator,
        _out_ XLONG *record_offset);

/*! \brief API gets the record end time offset[E_XCATALOG_PROP_EIT_END_OFFSET]
 *         from XCATALOG for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *record_offset
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventRecordEndTimeOffset(_in_ LOCATOR *event_locator,
        _out_ XLONG *record_offset);

/*! \brief API gets the status of RB[E_XCATALOG_PROP_REVIEW_BUFFER]
 *         from XCATALOG for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *rb_event
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventReviewBufferRecordInfo(_in_ LOCATOR *event_locator,
    _out_ XBOOL *rb_event);

/*! \brief API gets the service channel number[E_XCATALOG_PROP_LOGICAL_CHANNEL]
 *         from XCATALOG for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *channel_number
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventServiceChannelNumber(_in_ LOCATOR *event_locator,
    _out_ SERVICE_CHANNEL_NUM * channel_number);

/*! \brief to get the service genre details for the requested event
 * This data is used for determining if the channel belongs in
 * blocked genre
 * \param : xtv_event_locator
 * \param : service_genre
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventServiceGenreInfo(_in_ LOCATOR *event_locator,
		_out_ DVB_SERVICE_GENRE_INFO * service_genre);

/*! \brief API gets the content Type [help/trailer/marketing video]
 *         for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *content_type
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventContentType(_in_ LOCATOR *event_locator, _out_ UBYTE *content_type);

/*! \brief API gets event duration [E_XCATALOG_PROP_DURATION] for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *duration
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventDuration(_in_ LOCATOR *event_locator,_out_ XULONG *duration);

#ifdef FEATURE_HEP_BILL_ON_VIEW

/*! \brief To update the ppv auxiliary data in catalog
 *
 * \param : ppv_info
 *          catalog_handle
 *          program_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_SetXTVEventPpvAuxilaryInfo(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info);

/*! \brief To update the ppv auxiliary data in catalog
 *
 * \param : ppv_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_SetXTVEventPpvAuxInfo(_in_ LPS_BOOKING_PURCHASE_INFO *ppv_info);

/*! \brief To get the ppv auxiliary data from catalog
 *
 * \param : ppv_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_GetXTVEventPpvAuxInfo(_in_out_ LPS_BOOKING_PURCHASE_INFO *ppv_info);

/*! \brief API gets event rating [E_XCATALOG_PROP_RATING] for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *rating
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventRating(_in_ LOCATOR *event_locator, _out_ XUCHAR *rating);

/*! \brief API find if event is HEP purchased [E_XCATALOG_PROP_HEP_PURCHASED].
 *
 * \param[in] : *event_locator
 * \param[out] : *is_hep
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventIsHep(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_hep);

/*! \brief API sets Rental expiry date for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[in] : XULONG offer_id
 * \param[in] : XULONG rental_expiry_date
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventRentalExpiryDate(_in_ LOCATOR *event_locator,_in_ XULONG offer_id,
                            _in_ XULONG rental_expiry_date);

/*! \brief API gets event view report details [E_XCATALOG_PROP_VIEWED_STATUS] for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[out] : *reported_viewed
 *
 * \retVal : XSTATUS
 */

XSTATUS LPS_API_GetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);

/*! \brief API gets event view report details [E_XCATALOG_PROP_VIEWED_STATUS] for given xtv event.
 *
 * \param[in] : *event_locator
 * \param[in] : *reported_viewed
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);
#endif /* FEATURE_HEP_BILL_ON_VIEW */

/*! \brief API sets event viewed status [E_XCATALOG_PROP_IS_FULLY_VIEWED] for given xtv event.
 *
 * \param : xtv_event_loc
 * \param : is_fully_viewed
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventFullyViewedStatus(_in_ LOCATOR *xtv_event_loc,_in_ XBOOL is_fully_viewed);

/*! \brief API sets event viewed status [E_XCATALOG_PROP_VIEWED] for given xtv event.
 *
 * \param : xtv_event_loc
 * \param : is_viewed
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventViewedStatus(_in_ LOCATOR *xtv_event_loc,_in_ XBOOL is_viewed);

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
/*! \brief  Recovers the NVRAM data if any corruption
 *
 * \retVal : STATUS
 */
STATUS LPS_API_RecoverNvramBookedProgram(void);
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
/*! \brief Returns the status whether Rich metadata updated for givn event locator
 *
 * \param[in] : *event_locator
 * \param[out] : *are_rmd_props_updated
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventRMDPropsUpdatedValue (_in_ LOCATOR *event_locator,
    _out_ XULONG *are_rmd_props_updated);

/*! \brief API sets the property of RMD updated [E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED]
 *         for given xtv event.
 *
 * \param : event_locator
 * \param : are_rmd_props_updated
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetXTVEventRMDPropsUpdatedValue (_in_ LOCATOR *event_locator,
    _in_ XULONG are_rmd_props_updated);
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK || FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
/*! \brief Gets Image data(like Posters) from disk
 *
 * \param[in] : event_locator
 * \param[out] : image_data
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetEventImageData (_in_ LOCATOR *event_locator, _out_ PCDB_RMD_MEDIA_DATA* image_data);

#ifdef ENABLE_EMD_SUPPORT

/*! \brief Sets Image data(like Posters) into disk
 *
 * \param[in] : event_locator
 * \param[in] : dp_media
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetEventImageData (_in_ LOCATOR *event_locator, _in_ DP_RMD_MEDIA *dp_media);

#else

/*! \brief Sets Image data(like Posters) into disk
 *
 * \param[in] : event_locator
 * \param[in] : data_desc
 * \param[in] : length
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetEventImageData (_in_ LOCATOR *event_locator, _in_ XUCHAR *data_desc,
    _in_ ULONG length);
#endif

/*! \brief Sets the Teritary metadata into disk.
 *         and it will avoid CMDC query at every time to get the metadata
 *
 * \param : xtv_event_locator
 * \param : tertiary_data
 *
 * \retVal : STATUS
 */
STATUS LPS_API_SetTertiaryMetadata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_TERTIARY_METADATA* tertiary_data);

/*! \brief To get the event season and episode numbers from catalog property
 *
 * \param : event_locator
 * \param : season_number
 * \param : episode_number
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetSeasonAndEpisodeNumber(_in_ LOCATOR *event_locator,
            _out_ ULONG *season_number, _out_ ULONG *episode_number);

#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
/*! \brief Sets the Group inforamtion into disk.
 *         and it will avoid CMDC query at every time to get the metadata
 *
 * \param : xtv_event_locator
 * \param : group_info
 *
 * \retVal : STATUS
 */
STATUS LPS_API_SetGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info);

/*! \brief Sets the Parent Group inforamtion into disk.
 *         and it will avoid CMDC query at every time to get the metadata
 *
 * \param : xtv_event_locator
 * \param : group_info
 *
 * \retVal : STATUS
 */
STATUS LPS_API_SetParentGroupInfodata(_in_ LOCATOR* xtv_event_locator,
    _in_ LPS_DR_GROUP_INFO* group_info);

#endif /* FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_MULTI_OFFER
/*! \brief Gets the event multi offer propery data from event locator
 *
 * \param[in] : event_locator
 * \param[out] : property_data
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR          otherwise.
 */
XSTATUS LPS_API_GetMultiOfferMetaData(_in_ LOCATOR *event_locator, _out_ XDATA *property_data);
#endif /* FEATURE_MULTI_OFFER */

/*! \brief To get the resolution type of the xtv event
 *
 * \param[in] : xtv_event_loc
 * \param[out] : event_content_type
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetXTVEventResolutionType(_in_ LOCATOR* xtv_event_loc,
    _out_ ULONG* event_content_type);

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
/*! \brief Gets the storage location of the event.
 *
 * \param[in] : event_locator
 * \param[out] : *location Storage location of the event
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK             on successful retrieval
 *   XSTATUS_ERROR          otherwise.
 */
XSTATUS LPS_API_GetXTVEventStorageLocation(_in_ LOCATOR event_locator,
_out_ XTV_EVENT_STORAGE_LOCATION *location);

/*! \brief Determines whether the content is available in the connected disk or not..
 *
 * \param[in] : xtv_loc
 *
 * \retVal : BOOLEAN
 *   TRUE - If  content is available in the device
 *   FALSE - otherwise.
 */
BOOLEAN LPS_API_IsContentAvailable(_in_ LOCATOR *xtv_loc);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

/*! \brief To get client bits prop value from catalog
 *
 * \param : event_locator
 * \param : client_bit_mask
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetClientBits(_in_ LOCATOR *xtv_event_loc,
    _out_ CLIENT_BIT_MASK *client_bit_mask);

/*! \brief To update client bits prop value from catalog
 *
 * \param : event_locator
 * \param : client_bit_mask
 * \param : set
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_UpdateClientBits (_in_ LOCATOR *event_locator,
    _in_ CLIENT_BIT_MASK client_bit_mask, _in_ BOOLEAN set);


/*! \brief Gets the xtvevent locator if that dvb event locator is
 *   already in Catalog through DVBEvent Reference.
 *
 * \param : dvb_evt_locator
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK     on successful updation
 *   XSTATUS_ERROR  otherwise.
*/
XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRef(_in_ LOCATOR *dvb_event_locator,
    _out_ LOCATOR *xtv_locator);

/*! \brief Gets the xtvevent locator if that dvb event locator is
 *   already in Catalog through DVBEvent Reference from the Dataprovider, where this interface is called
 *   only at the time save from RB because we need to skip the property IS_SHOW while fetching the
 *   program ID during the RB playback.
 *
 * \param : dvb_evt_locator
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 *   XSTATUS_OK     on successful updation
 *   XSTATUS_ERROR  otherwise.
*/
XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(_in_ LOCATOR *dvb_event_locator,
    _out_ LOCATOR *xtv_locator);

/*! \brief stops the recording/removes the group event from Xsignup based on the cancel
 *        option
 *
 * \param : group_event_loc
 * \param : cancel_info
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_CancelGroupEvent(_in_ LOCATOR *group_event_loc,
        _in_ XTV_CANCEL_OPTION_INFO *cancel_info);

/*! \brief Checks whether HEVC Booking is supported or not
 *        option
 *
 * \param : LOCATOR * service_locator
 * \retVal : BOOLEAN
 */
BOOLEAN LPS_API_IsHEVCBookingSupported( _in_ LOCATOR * service_locator);

#ifdef FEATURE_PPVR_SUPPORT
/***********************************************************************
 * Function: LPS_API_DPGetCacheProperty
 *
 * Description: Gives cache content basic properties from EvoDB for Numbers
 *              Refer : DBP_GetContentProperties_ResultIdxMap for catched item
 *
 * Returns:    XSTATUS
 * Parameters: pvr_prop_list - EMD_PLANNER_PROP
 **********************************************************************/
XSTATUS LPS_API_DPGetCacheProperty(_in_ ULONG prog_id,
                                   _in_ ULONG *pvr_prop_list,
                                   _out_ ULONG *int_result_list,
                                   _in_ USHORT no_of_properties);

/***********************************************************************
 * Function: LPS_API_DPGetStringProperty
 *
 * Description: Gives content string property from EvoDB
 *
 * Returns:    XSTATUS
 * Parameters: pvr_prop_list - EMD_PLANNER_PROP
 *              size - str memory size as IN and filled size as OUT
 *
 **********************************************************************/
XSTATUS LPS_API_DPGetStringProperty(_in_ ULONG prog_id,
                                    _in_ ULONG pvr_prop_list,
                                    _out_ UBYTE *str,
                                    _in_out_ USHORT *size);

/***********************************************************************
 * Function: LPS_API_DPSetXTVEventEPGProps
 *
 * Description: if EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED == FALSE then set of
 *              properties will be updated in db. Widely hits zapper reboot case
 *
 * Returns:    XSTATUS
 * Parameters: prog id
 **********************************************************************/
XSTATUS LPS_API_DPSetXTVEventEPGProps(_in_ ULONG prog_id);


/***********************************************************************
 * Function: LPS_API_DPSetNumberProperties
 *
 * Description: Set the DB properties which is of type Numbers for one record
 *
 * Returns:    XSTATUS
 * Parameters: prog_id, pvr_prop_list - array of EMD_PLANNER_PROP
 *             int_result_list - values, no_of_properties
 *
 **********************************************************************/
XSTATUS LPS_API_DPSetNumberProperties(_in_ ULONG prog_id,
                                      _in_ ULONG *pvr_prop_list,
                                      _in_ ULONG *int_result_list,
                                      _in_ USHORT no_of_properties);

#endif

/*! \brief To Modify content type an Event
 *
 * \param : event_locator
 * \param : content_type
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_UpdateEventContentType(_in_ LOCATOR *event_locator,
                                       _in_ UBYTE  content_type);

/*! \brief To Modify offer type of an Event
 *
 * \param : event_locator
 * \param : offer_type
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_UpdateEventOfferType(_in_ LOCATOR *event_locator,
                                       _in_ UBYTE  offer_type);

/*! \brief To Get Encrpytion type of an Event
 *
 * \param : event_locator
 * \param : encrytion_type
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_GetXTVEventEncryptionInfo(_in_ LOCATOR *xtv_event_loc,
    _out_ ULONG *encrytion_type);

/*! \brief To Get Price of an Event
 *
 * \param : event_locator
 * \param : price string
 * \param : length of the string
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_GetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _out_ UBYTE *price, _in_out_ USHORT *length);

/*! \brief To Set Price of an Event
 *
 * \param : event_locator
 * \param : price string
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS LPS_API_SetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING price);

#ifdef FEATURE_ENABLE_HEP_SUPPORT
/*! \brief gets the type of content[EST or not]
 *
 * \param : xtv_event_loc
 * \param : is_ESTEvent
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_GetESTEventFlag (_in_ LOCATOR *xtv_event_loc, XBOOL  *is_ESTEvent);

/*! \brief to set the estEventflag for the requested event
 *
 * \param : xtv_event_locator
 * \param : estEvent
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_SetESTEventFlag(_in_ LOCATOR* xtv_event_locator, XBOOL estEvent);

/*! \brief gets the offer id of the content
 *
 * \param : xtv_event_loc
 * \param : offer_id
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_GetOfferID (_in_ LOCATOR *xtv_event_loc, ULONG  *offer_id);
/*! \brief To Modify offer id of an Event
 *
 * \param : xtv_event_loc
 * \param : offer_id
 *
 * \retVal : XSTATUS XSTATUS_OK - On successful
 *                   XSTATUS_ERROR otherwise
 */
XSTATUS
LPS_API_SetOfferID(_in_ LOCATOR *xtv_event_loc, _in_ ULONG offer_id);

/*! \brief to set the FECM for the requested event
 *fecm data will be  used by the verifier during repurchase of the est xpush asset
 * \param : xtv_event_locator
 * \param : fecm
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_SetFecm(_in_ LOCATOR* xtv_event_locator, _in_ UBYTE * fecm, _in_ USHORT fecm_len);
#endif
/*! \brief To retrieve the start time info of an event.
 *
 * \param : event_locator
 *
 * \param : event_start_time
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_GetXTVEventStartTimeInfo(_in_ LOCATOR *event_locator,
                                               _out_ ULONG *event_start_time);
/*! \brief To book a series event for a already booked episode
 *
 * \param : bookable_event
 *
 * \retVal : XSTATUS
 */
XSTATUS
LPS_API_SeriesBookingForBookedEpisode(_in_      XTV_BOOKABLE_EVENT *bookable_event);

/*! \brief To resume a recordings which were stooped 
 *
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS
    LPS_API_ResumeRecording(_in_ LOCATOR *xtv_event_locator);

#endif /* _LPSAPI_BOOK_H_ */

