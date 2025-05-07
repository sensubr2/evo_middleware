/*******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file gs_common.h
 *  \brief Global Search Module header.
 *
 *  Common Global search(globalsearch.h) Defines are
 *  included here .
 *  \author Satish Ambati
 *
 */

#ifndef _GS_COMMON_H_
#define _GS_COMMON_H_

/* DVB string with DVB prefix byte(1 byte)  & NULL termination(2 byte for unicode and 1 byte for others).
* So the caller should allocate 3 extra bytes.
*/
#define PREFIX_AND_TERMINATION_LEN (3)

#define GS_MAX_URI_LENGTH (256)

#define MAX_DEFAULT_GLOBAL_SEARCH_RESULTS	(0x7FFFFFF)

/*Max length of Device ID */
#define MAX_DEVICE_ID_LENGTH (12)

/* Macros for Search Fields. */
#define SEARCH_FIELD_ALL                   (0xfffffff)
#define SEARCH_FIELD_TITLE                 (0x00000001)
#define SEARCH_FIELD_DESCRIPTION           (0x00000002)
#define SEARCH_FIELD_PERSON_FAMILY_NAME    (0x00000004)
#define SEARCH_FIELD_PERSON_GIVEN_NAME     (0x00000008)
#define SEARCH_FIELD_PERSON_TITLE          (0x00000010)
#define SEARCH_FIELD_CHARACTER_CREDIT      (0x00000020)
#define SEARCH_FIELD_ORGANISATION_CREDIT   (0x00000040)
#define SEARCH_FIELD_KEYWORDS              (0x00000080)
#define SEARCH_FIELD_ARTIST_NAME           (0x00000100)
#define SEARCH_FIELD_ALBUM_NAME            (0x00000200)

/* Global Search filter masks. */
#define  FILTER_MASK_NONE                         (0x00000000)
#define  FILTER_MASK_SEARCH_STRING                (0x00000001)
#define  FILTER_MASK_CRITERIA_FLAGS               (0x00000002)
#define  FILTER_MASK_SEARCH_FIELD                 (0x00000004)
#define  FILTER_MASK_MAIN_CATEGORY                (0x00000008)
#define  FILTER_MASK_START_TIME                   (0x00000010)
#define  FILTER_MASK_END_TIME                     (0x00000020)
#define  FILTER_MASK_CONTENT_TYPE                 (0x00000040)
#define  FILTER_MASK_MAX_PARENTAL_RATING          (0x00000080)
#define  FILTER_MASK_MIN_PARENTAL_RATING          (0x00000100)
#define  FILTER_MASK_MAX_STAR_RATING              (0x00000200)
#define  FILTER_MASK_MIN_STAR_RATING              (0x00000400)
#define  FILTER_MASK_CURRENCY_CODE                (0x00000800)
#define  FILTER_MASK_CATALOGUE_ID                 (0x00001000)
#define  FILTER_MASK_CLASSIFICATION_ID            (0x00002000)
#define  FILTER_MASK_POSTER_CLASSIFICATION_ID     (0x00004000)
#define  FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID  (0x00008000)
#define  FILTER_MASK_END_RELEASE_YEAR             (0x00010000)
#define  FILTER_MASK_START_RELEASE_YEAR           (0x00020000)
#define  FILTER_MASK_AUDIO_LANG                   (0x00040000)
#define  FILTER_MASK_SUBTITLE_LANG                (0x00080000)
#define  FILTER_MASK_BROADCASTER                  (0x00100000)
#define  FILTER_MASK_COUNTRY_OF_PRODUCTION        (0x00200000)
#define  FILTER_MASK_SERVICE_LOCATOR_LIST         (0x00400000)
#define  FILTER_MASK_REGION_ID                    (0x00800000)
#define  FILTER_MASK_PROFILE_ID                   (0x01000000)
#define  FILTER_MASK_GROUP_CONTENT_LOCATOR        (0x02000000)
#define  FILTER_MASK_OFFER_ID                     (0x04000000)
#define  FILTER_MASK_SUBSCRIPTION_ENTITLEMENT_ID  (0x08000000)
#define  FILTER_MASK_SUB_CATEGORY                 (0x10000000)
#define  FILTER_MASK_DLNA_ITEM_TYPE               (0x20000000)
#define  FILTER_MASK_SEARCH_DEVICE_LIST           (0x40000000)
#define  FILTER_MASK_JUMP_STRING                  (0x80000000)
#define  FILTER_MASK_SKIP_INDEX                   (0x0100000000ULL)
#define  FILTER_MASK_CIRCULAR_MODE                (0x0200000000ULL)
#define  FILTER_MASK_AUDIO_OR_SUBTITLE_LANG       (0x0400000000ULL)
#define  FILTER_MASK_ENTITLEMENT                  (0x0800000000ULL)
#define  FILTER_MASK_DVR_FILTERS                  (0x1000000000ULL)
#define  FILTER_MASK_EXPIRY_DATE                  (0x2000000000ULL)
#define  FILTER_MASK_LOGICAL_CHANNEL_NUMBER       (0x4000000000ULL)
#define  FILTER_MASK_VIEWED_CONTENT               (0x8000000000ULL)
#define  FILTER_MASK_DISK_STORE_TYPE              (0x10000000000ULL)
#define  FILTER_MASK_CONTENT_LOCATOR_LIST         (0x20000000000ULL)
#define  FILTER_MASK_RECOMMENDATION_PARAMS        (0x40000000000ULL)
#define  FILTER_MASK_SEARCH_DIRECTION             (0x80000000000ULL)
#define  FILTER_MASK_CLASSIFICATION_KEYS          (0x100000000000ULL)
#define  FILTER_MASK_PURCHASABLE_PROPERTY         (0x200000000000ULL)
#define  FILTER_MASK_ORIGIN_FILTER_LIST           (0x400000000000ULL)
#define  FILTER_MASK_RESULT_ELEMENT_TYPE          (0x800000000000ULL)
#define  FILTER_MASK_GROUP_TYPE                   (0x1000000000000ULL)
#define  FILTER_MASK_COLLAPSED_INFO               (0x2000000000000ULL)
#define FILTER_MASK_GRID_ITEM_TYPE              (0x4000000000000ULL)
#define FILTER_MASK_PURCHASE_HISTORY_PARAMS     (0x8000000000000ULL)
#define FILTER_MASK_EPG_INFO_MASK               (0x10000000000000ULL)
#define FILTER_MASK_GRID_QUERY_DIRECTION        (0x20000000000000ULL);
#define FILTER_MASK_OFFER_TYPE                  (0x40000000000000ULL)
#define FILTER_MASK_SERVICE_FILTERS             (0x80000000000000ULL)
#define FILTER_MASK_JUMP_LOCATOR                (0x100000000000000ULL)
#define FILTER_MASK_THUMBNAIL_URL_TYPE          (0x200000000000000ULL)
#define FILTER_MASK_HAS_PARENT_GROUP            (0x400000000000000ULL)
#define FILTER_MASK_EPISODE_NUMBER              (0x800000000000000ULL)
#define FILTER_MASK_SEASON_NUMBER               (0x1000000000000000ULL)
#define FILTER_MASK_CMDC_CONTENT_LOCATOR        (0x2000000000000000ULL)
#define FILTER_MASK_ARCHIVED_CONTENT_FLAG       (0x4000000000000000ULL)





/* classification type masks: Corresponding defines present in ContentFilterConstants.java*/
#define CLASSIFICATION_TYPE_REGULAR_MASK          (0x0001)
#define CLASSIFICATION_TYPE_TRAILER_MASK          (0x0002)
#define CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK  (0x0004)
#define CLASSIFICATION_TYPE_HELP_VIDEO_MASK       (0x0008)

/* Event status masks: Corresponding defines present in ContentFilterConstants.java*/
#define EVENT_STATUS_BOOKED_FOR_RECORDING_MASK    (0x00000001)
#define EVENT_STATUS_STARTING_RECORDING_MASK      (0x00000002)
#define EVENT_STATUS_RECORDING_IN_PROGRESS_MASK   (0x00000004)
#define EVENT_STATUS_STOPPING_RECORDING_MASK      (0x00000008)
#define EVENT_STATUS_RECORDED_MASK                (0x00000010)
#define EVENT_STATUS_SUSPENDED_RECORDING_MASK     (0x00000020)
#define EVENT_STATUS_FAILED_RECORDING_MASK        (0x00000040)
#define EVENT_STATUS_PARTIAL_RECORDED_MASK        (0x00000080)
#define EVENT_STATUS_PARTIAL_RECORDING_MASK       (0x00000100)
#define EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK     (0x00000200)
#define EVENT_STATUS_STARTING_DOWNLOAD_MASK       (0x00000400)
#define EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK    (0x00000800)
#define EVENT_STATUS_STOPPING_DOWNLOAD_MASK       (0x00001000)
#define EVENT_STATUS_DOWNLOADED_MASK              (0x00002000)
#define EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK      (0x00004000)
#define EVENT_STATUS_FAILED_DOWNLOAD_MASK         (0x00008000)
#define EVENT_STATUS_BOOKED_FOR_REMINDER_MASK     (0x00010000)
#define EVENT_STATUS_REMINDED_MASK                (0x00020000)
#define EVENT_STATUS_FAILED_REMINDER_MASK         (0x00040000)
#define EVENT_STATUS_PARTIAL_DOWNLOADED_MASK      (0x00080000)
#define EVENT_STATUS_PARTIAL_DOWNLOADING_MASK     (0x00100000)

/*Macro to find the Mask value of Global Search filter. */
#define  FILTER_MASK(hi,lo) \
((((unsigned long long int)hi) << 32) | lo)

/* Max number of DVR filters */
#define MAX_NUMBER_DVR_FILTERS                  (11)

/* Max number of origin filters. This value is mapped to the number of sources
supported at present. If a new source is added, then this value shall be increased. */
#define MAX_NUMBER_CONTENT_ORIGIN_FILTERS       (8)

/* Enumeration to indicate the Search Type. */
typedef enum _SEARCH_TYPE
{
    SEARCH_TYPE_AUTOCOMPLETE = 0,
    SEARCH_TYPE_GLOBALSEARCH
} SEARCH_TYPE;

/* GSA Booking Types */
typedef enum _CONTENT_BOOKING_TYPE_FILTER_
{
    CONTENT_BOOKING_TYPE_EXPLICIT = 1,
    CONTENT_BOOKING_TYPE_SINGLE_TBR,
    CONTENT_BOOKING_TYPE_RECURRING_TBR,
    CONTENT_BOOKING_TYPE_PUSH,
    CONTENT_BOOKING_TYPE_DOWNLOAD,
    CONTENT_BOOKING_TYPE_REMOTE_RECORD,
    CONTENT_BOOKING_TYPE_REMOTE_DOWNLOAD,
    CONTENT_BOOKING_TYPE_REMOTE_REMINDER,
    CONTENT_BOOKING_TYPE_SERIES_LINKED,
    CONTENT_BOOKING_TYPE_REMINDER,
    CONTENT_BOOKING_TYPE_AUTOTUNE_REMINDER,
    CONTENT_BOOKING_TYPE_PRIME
}CONTENT_BOOKING_TYPE_FILTER;

typedef struct _DVR_FILTER_
{
    CONTENT_BOOKING_TYPE_FILTER booking_type;
    ULONG event_status_mask;
    ULONG classification_type_mask;
    ULONG playable_state;
    ULONG num_of_origins;
    ULONG origin[ORIGIN_TYPE_LAST_VALUE];
    /* Number of event staus masks wil be filled
       by AppEngine Client*/
    USHORT nb_event_status_masks;
}DVR_FILTER;

typedef struct _DVR_FILTER_LIST_
{
    UBYTE num_of_filters;
    DVR_FILTER dvr_filters[MAX_NUMBER_DVR_FILTERS];
}DVR_FILTER_LIST;

typedef struct _RECOMMENDATION_SEARCH_FILTER
{
    LONG  panel_id;
    ULONG recs_type;
    ULONG org_type;
}RECOMMENDATION_SEARCH_FILTER;

typedef struct _CLASSIFICATION_KEYS_LIST
{
    UBYTE num_keys;
    UBYTE **keys;
}CLASSIFICATION_KEYS_LIST;

typedef struct _CONTENT_ORIGIN_FILTER
{
    ULONG source;
    ULONG num_of_origins;
    ULONG origin[ORIGIN_TYPE_LAST_VALUE];
} CONTENT_ORIGIN_FILTER;

typedef struct _CONTENT_ORIGIN_FILTER_LIST
{
    ULONG num_of_items;
    CONTENT_ORIGIN_FILTER origin_filter[MAX_NUMBER_CONTENT_ORIGIN_FILTERS];
} CONTENT_ORIGIN_FILTER_LIST;

/* Holds the device information and the folder in
which search need to be initiated */
typedef struct _SEARCH_SERVER_INFO
{
    UBYTE *server_udnurl;
    UBYTE *object_id;
} SEARCH_SERVER_INFO;

/*HEP Purchase Search Filter */
typedef struct _PURCHASE_HISTORY_SEARCH_FILTER
{
    UBYTE device_id[MAX_DEVICE_ID_LENGTH];
    ULONG start_date;
}PURCHASE_HISTORY_SEARCH_FILTER;

typedef struct _CONTENT_EPG_INFO
{
    ULONG   epg_info_mask;
    BOOLEAN negate;
} CONTENT_EPG_INFO;

typedef struct _SERVICE_FILTER
{
    ULONG   service_type_mask;
	BOOLEAN negate;
} SERVICE_FILTER;

typedef enum _GRID_QUERY_DIRECTION
{
    GRID_QUERY_DIRECTION_UNDEF, /* This will not be exposed to EPG - Used internally for handling legacy projects */
    GRID_QUERY_DIRECTION_FORWARD,
    GRID_QUERY_DIRECTION_REVERSE
} GRID_QUERY_DIRECTION;

/* Structure for Global Search filter i.e. search criteria with which search will be performed. */
typedef struct _GLOBAL_SEARCH_FILTER
{
    UBYTE search_string[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE country_of_production[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE broadcaster_name[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE region_id[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE profile_id[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE *collapsed_id;
    UBYTE content_group_id[EPGE_MAX_LOCATOR_URI_LENGTH + PREFIX_AND_TERMINATION_LEN];
    UBYTE currency_code[CURRENCY_CODE_STR_LEN];
    UBYTE start_string[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE client_id[MAX_DEVICE_ID_LENGTH];
    UBYTE *cmdc_content_locator;
    ISO639 search_language;
    ISO639 audio_language;
    ISO639 subtitle_language;
    ISO639 audio_or_subtitle_language;
    LOCATOR *locator;                           /* This field represents either 'Service Locator' or 'Content Locator' based on the 'filter_mask' */
    DVR_FILTER_LIST dvr_filter_list;
    CONTENT_ORIGIN_FILTER_LIST origin_filter_list;
    SEARCH_SERVER_INFO device_info[GSA_MAX_NUM_OF_PLUGINS];
    RECOMMENDATION_SEARCH_FILTER recs_filter;
    PURCHASE_HISTORY_SEARCH_FILTER  history_filter;
    CLASSIFICATION_KEYS_LIST classif_key_list;
    CONTENT_EPG_INFO content_epg_info;
	SERVICE_FILTER service_filter;
    ULONG nb_device;
    ULONG no_of_loc;                            /* This field represents the number of 'locator' set */
    ULONG max_events;                           /* Max results cap on the search result response */
    ULONG threshold;
    ULONG criteria_flag;                        /* Represents the GSA_SEARCH_CRITERIA_FLAGS */
    ULONG source;                               /* Represents the GSA Source masks */
    ULONG search_field;
    ULONG start_time;
    ULONG end_time;
    ULONG catalogue_id;
    ULONG classif_id;
    ULONG poster_media_classif_id;
    ULONG thumbnail_media_classif_id;
    ULONG thumbnail_url_type;
    ULONG start_year_of_release;
    ULONG end_year_of_release;
    ULONG offer_id;
    ULONG item_type_mask;
    ULONG filter_mask_lo;
    ULONG filter_mask_hi;
    ULONG search_direction;
    ULONG expiry_date;
    ULONG search_type;                          /* GSA_SEARCH_TYPE: GSA Search Type */
    ULONG group_type;
    ULONG offer_type;
    ULONG episode_number;
    ULONG season_number;
    LONG  skip_count;
    USHORT timeout;
    USHORT entitlement;
    USHORT circular_mode;
    USHORT channel_number;
    USHORT purchasable_property;
    USHORT has_parent_group;
    USHORT result_window_size;
    USHORT od_request_mask;        /* This field (bit mask) represents the services which needs out of band request from 'locator' array */
    UBYTE genre;
    UBYTE sub_genre;
    UBYTE content;
    UBYTE parental_rating_min;
    UBYTE parental_rating_max;
    UBYTE star_rating_max;
    UBYTE star_rating_min;
    UBYTE result_element_type;
    UBYTE grid_item_type;
    BOOLEAN is_collapse_enabled;
    BOOLEAN is_subscription_entitlement_enabled;
    BOOLEAN content_resident_status;
    BOOLEAN content_viewed_status;
    BOOLEAN is_clientid_enabled;
    BOOLEAN is_archived_content;
    GRID_QUERY_DIRECTION grid_query_direction;
    LOCATOR jump_locator;
} GLOBAL_SEARCH_FILTER;


/* Auto complete search filter structure. */
typedef struct _AUTOCOMPLETE_SEARCH_FILTER
{
    UBYTE country_of_production[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE broadcaster_name[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE region_id[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    UBYTE profile_id[EPGE_MAX_SEARCH_STRING_LEN + PREFIX_AND_TERMINATION_LEN];
    DVR_FILTER_LIST dvr_filter_list;
    CONTENT_ORIGIN_FILTER_LIST origin_filter_list;
    ISO639 search_language;
    ISO639 audio_language;
    ISO639 subtitle_language;
    ISO639 audio_or_subtitle_language;
    LOCATOR *locator;
    ULONG no_of_loc;
    ULONG    max_no_results;
    ULONG criteria_flag;
    ULONG    source;
    ULONG    search_field;
    ULONG start_time;
    ULONG end_time;
    ULONG catalogue_id;
    ULONG classif_id;
    ULONG poster_media_classif_id;
    ULONG thumbnail_media_classif_id;
    ULONG start_year_of_release;
    ULONG end_year_of_release;
    ULONG search_type;							/* GSA_AUTOCOMPLETE_TYPE: Auto complete search type */
    ULONG offer_type;
    USHORT timeout;
    USHORT purchasable_property;
    USHORT has_parent_group;
    UBYTE currency_code[CURRENCY_CODE_STR_LEN];
    UBYTE genre;
    UBYTE sub_genre;
    UBYTE parental_rating_min;
    UBYTE parental_rating_max;
    UBYTE star_rating_max;
    UBYTE star_rating_min;
    UBYTE result_element_type;
    BOOLEAN is_subscription_entitlement_enabled;
    BOOLEAN enable_next_char;
    ULONG filter_mask_lo;
    ULONG filter_mask_hi;
} AUTOCOMPLETE_SEARCH_FILTER;

#endif /* _GS_COMMON_H_ */
