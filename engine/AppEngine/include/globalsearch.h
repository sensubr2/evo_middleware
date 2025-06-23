/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  globalsearch.h                                      *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for Global Search Module.                *
*                      :                                                       *
******************************************************************************/
#ifndef _GLOBAL_SEARCH_H_
#define _GLOBAL_SEARCH_H_

#include "appbase.h"
#include "gs_common.h"

/* Source Masks. */
#define SEARCH_SOURCE_ALL                  (0xfffffff)

/* Maximum length configurations */
#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#if MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH > (5 *1024)
#err_server_request_URL_length_should_not_exceed_5k_please
#endif
#define EPGE_MAX_THUMBNAIL_URL_LEN         (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define EPGE_MAX_THUMBNAIL_URL_LEN         (1032) /* Based on OFS configuration ie url + tag lengths */
#endif

/* Constant to indicate the maximum filter criteria’s to be used for single Multi Search request */
#ifdef MW_SERVICES_GLOBAL_SEARCH_MAX_FILTER_CRITERIA
#define GLOBAL_SEARCH_MAX_FILTER_CRITERIA              (MW_SERVICES_GLOBAL_SEARCH_MAX_FILTER_CRITERIA)
#else
#define GLOBAL_SEARCH_MAX_FILTER_CRITERIA              (4U)
#endif /* MW_SERVICES_GLOBAL_SEARCH_MAX_FILTER_CRITERIA */

#define EPGE_MAX_COLLAPSE_ID_LEN           (512)
#define DP_MAX_CHANNEL_NAME_LEN     256
#define DP_MAX_AUTOCOMPLETE_STR_LEN (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)

#define INVALID_PANEL_ID                        (-1)
#define INVALID_RECOMMENDATION_TYPE             (0)

/* Search operations. */
typedef enum _GS_SEARCH_OPERATION
{
    SEARCH_OPERATION_START         = 0,
    SEARCH_OPERATION_STOP,
    SEARCH_OPERATION_DESTROY,
    SEARCH_OPERATION_LIST_RETRIEVE,
    SEARCH_OPERATION_LIST_EXPAND,
    AUTOCOMPLETE_OPERATION_CREATE,
    AUTOCOMPLETE_OPERATION_START,
    AUTOCOMPLETE_OPERATION_STOP,
    AUTOCOMPLETE_OPERATION_DESTROY
} GS_SEARCH_OPERATION;

/* Mapped to Java Interface */
typedef enum _SEARCH_STATUS
{
    SEARCH_INITIATED = 0,
    SEARCH_STATUS_IN_PROGRESS,
    SEARCH_COMPLETED,
    SEARCH_INTERRUPTED,
    SEARCH_TIMEDOUT,
    SEARCH_TIMEDOUT_STOP_FAILED,
    SEARCH_FAILED,
    SEARCH_STOP_SUCCESS,
    SEARCH_STOP_FAILED,
    SEARCH_DISPOSE_SUCCESS,
    SEARCH_DISPOSE_FAILED,
    SEARCH_RETRIEVAL_SUCCESS,
    SEARCH_RETRIEVAL_FAILED,
    SEARCH_RETRIEVAL_INSUFFICIENT_RESULTS,
    SEARCH_EXPAND_RESULT_SUCCESS,
    SEARCH_EXPAND_RESULT_FAILED,
    SEARCH_TIMEOUT_RESULTS_AVAILABLE
} SEARCH_STATUS;

typedef enum _SEARCH_ERROR_SOURCE
{
    SEARCH_ERROR_SOURCE_UNDEF = -1,
    SEARCH_ERROR_SOURCE_CMDC,
    SEARCH_ERROR_SOURCE_TWC,
    SEARCH_ERROR_SOURCE_PROMOTION_ENGINE,
    SEARCH_ERROR_SOURCE_RECOMMENDATION_ENGINE,
    SEARCH_ERROR_SOURCE_TRAXIS_WEB,
    SEARCH_ERROR_SOURCE_HEP,
    SEARCH_ERROR_SOURCE_UPM
}SEARCH_ERROR_SOURCE;

/* Mapped to Java Interface */
typedef enum _SEARCH_ERROR_ID
{
    SEARCH_ERROR_ID_UNDEF = -1,
    SEARCH_ERROR_ID_GENERAL,
    SEARCH_ERROR_ID_BAD_REQUEST,
    SEARCH_ERROR_ID_DATA_COMMS_ERROR,
    SEARCH_ERROR_ID_DATA_UNAVAILABLE,
    SEARCH_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR,
    SEARCH_ERROR_ID_OFFER_EXPIRED,
    SEARCH_ERROR_ID_OFFER_ALREADY_RESERVED,
    SEARCH_ERROR_ID_OFFER_ALREADY_ENTITLED,
    SEARCH_ERROR_ID_CMDC_SERVER_BUSY,
    SEARCH_ERROR_ID_DOMAIN_NOT_AUTHORIZED,
    SEARCH_ERROR_ID_REGISTER_ERROR
}SEARCH_ERROR_ID;

/** @brief SEARCH_FAILURE_RESPONSE structure. */
typedef struct SEARCH_FAILURE_RESPONSE_
{
    SEARCH_STATUS search_status;    /* < @brief search status */
    SEARCH_ERROR_SOURCE search_error_source;    /* < @brief search error source */
    SEARCH_ERROR_ID search_error_id;    /* < @brief search error id */
    SYSTEMSTRING_Handle search_error_description;    /* < @brief search error descriptions */
} SEARCH_FAILURE_RESPONSE;
/*! @} */


/* Enumeration for retrieval directions. */
typedef enum _RETRIEVAL_DIRECTION
{
    FIRST_PAGE = 0,
    NEXT_PAGE,
    PREVIOUS_PAGE,
    JUMP_LOCATOR_PAGE
} RETRIEVAL_DIRECTION;

/* These constants reflect Error codes used in Engine Global Search module. */
typedef enum _GS_STATUS
{
    GS_STATUS_OK = 0,
    GS_STATUS_NOT_OK,
    GS_STATUS_INVALID_PARAM,
    GS_STATUS_OUT_OF_MEMORY,
    GS_STATUS_OUT_OF_RESOURCE,
    GS_STATUS_ILLEGAL_OPERATION,
    GS_STATUS_FAILED,
    GS_STATUS_NOT_SUPPORTED,
    GS_STATUS_NUM_OF_SESSIONS_EXCEEDED,
    GS_STATUS_LIST_RETRIEVAL_IN_PROGRESS = 16
} GS_STATUS;

/* Typedef for search status notification handler. */
typedef STATUS (*NotifySearchStatusHandler)(SEARCH_STATUS status, ULONG search_handle, SEARCH_TYPE search_type);

/* These Autocomplete Search Modes are mapped with GSA's enumerations */
typedef enum _AUTOCOMPLETE_SEARCH_MODE
{
    AUTOCOMPLETE_SEARCH_MODE_UNDEF,
    AUTOCOMPLETE_SEARCH_MODE_QUICK,
    AUTOCOMPLETE_SEARCH_MODE_COMPLETE
}AUTOCOMPLETE_SEARCH_MODE;

/* Java GlobalSearch Result elements type are mapped with these enumerations */
typedef enum _GS_RESULT_ELEMENT_TYPE
{
    GS_RESULT_ELEMENT_TYPE_INDIVIDUAL	= 0x01,
    GS_RESULT_ELEMENT_TYPE_GROUP		= 0x02,
    GS_RESULT_ELEMENT_TYPE_GRID_ITEM	= 0x04
}GS_RESULT_ELEMENT_TYPE;

/* Java GlobalSearch Result element Grid item type are mapped with these enumerations */
typedef enum _RESULT_ELEMENT_GRID_ITEM_TYPE
{
    RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE = 0x1
}RESULT_ELEMENT_GRID_ITEM_TYPE;

/* Enum defining different result item types that can come when searching inside a
DLNA server  */
typedef enum _GS_DLNA_RESULT_ITEM_TYPE
{
    GS_DLNA_RESULT_ITEM_TYPE_UNDEF,                  /* 0 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO,                  /* 1 */
    GS_DLNA_RESULT_ITEM_TYPE_IMAGE,                  /* 2 */
    GS_DLNA_RESULT_ITEM_TYPE_VIDEO,                  /* 3 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_ALBUM,            /* 4 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_ARTIST,           /* 5 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_GENRE,            /* 6*/
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_EXT,              /* 2 */
    GS_DLNA_RESULT_ITEM_TYPE_MUSIC_TRACK,            /* 3 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_BROADCAST,        /* 4 */
    GS_DLNA_RESULT_ITEM_TYPE_AUDIO_BOOK,             /* 5 */
    GS_DLNA_RESULT_ITEM_TYPE_IMAGE_EXT,              /* 7*/
    GS_DLNA_RESULT_ITEM_TYPE_PHOTO,                  /* 8*/
    GS_DLNA_RESULT_ITEM_TYPE_VIDEO_EXT,              /* 10 */
    GS_DLNA_RESULT_ITEM_TYPE_MOVIE,                  /* 11 */
    GS_DLNA_RESULT_ITEM_TYPE_VIDEO_BROADCAST,        /* 12 */
    GS_DLNA_RESULT_ITEM_TYPE_MUSIC_VIDEO_CLIP,       /* 13 */
    GS_DLNA_RESULT_ITEM_TYPE_PLAYLIST_ITEM,          /* 14 */
    GS_DLNA_RESULT_ITEM_TYPE_TEXT_ITEM,              /* 15 */
    GS_DLNA_RESULT_ITEM_TYPE_CONTAINER,              /* 16 */
    GS_DLNA_RESULT_ITEM_TYPE_PERSON,                 /* 17 */
    GS_DLNA_RESULT_ITEM_TYPE_MUSIC_ARTIST,           /* 19 */
    GS_DLNA_RESULT_ITEM_TYPE_PLAYLIST_CONTAINER,     /* 20 */
    GS_DLNA_RESULT_ITEM_TYPE_ALBUM,                  /* 21 */
    GS_DLNA_RESULT_ITEM_TYPE_PHOTO_ALBUM,            /* 22 */
    GS_DLNA_RESULT_ITEM_TYPE_MUSIC_ALBUM,            /* 24 */
    GS_DLNA_RESULT_ITEM_TYPE_GENRE,                  /* 25 */
    GS_DLNA_RESULT_ITEM_TYPE_MUSIC_GENRE,            /* 26 */
    GS_DLNA_RESULT_ITEM_TYPE_MOVIE_GENRE,            /* 27 */
    GS_DLNA_RESULT_ITEM_TYPE_STORAGE_SYSTEM,         /* 29 */
    GS_DLNA_RESULT_ITEM_TYPE_STORAGE_VOLUME,         /* 30 */
    GS_DLNA_RESULT_ITEM_TYPE_STORAGE_FOLDER,         /* 31 */
    GS_DLNA_RESULT_ITEM_TYPE_LAST_VALUE              /* 32 */
}GS_DLNA_RESULT_ITEM_TYPE;

/* Structure for the Autocomplete configurations. */
typedef struct _AUTOCOMPLETE_CONFIGURATION
{
    AUTOCOMPLETE_SEARCH_MODE auto_search_mode;
}AUTOCOMPLETE_CONFIGURATION;


#ifndef ENABLE_EMD_SUPPORT

/* Auto complete result structure. */
typedef struct _AUTOCOMPLETE_RESULT
{
    SYSTEMSTRING_Handle auto_completed_string;
    ULONG result_attributes;
    ULONG sources;
    ULONG num_of_instances;
    ULONG search_field;
} AUTOCOMPLETE_RESULT;

/* Structure for Collapsed Result Info. */
typedef struct _COLLAPSED_RESULT_INFO
{
    SYSTEMSTRING_Handle   collapsed_id;
    SYSTEMSTRING_Handle   collapsed_title;
} COLLAPSED_RESULT_INFO;

/* Srtucture for the Broadcast result element. */
typedef struct _BROADCAST_RESULT_ELEM
{
    SYSTEMSTRING_Handle   title;
    SYSTEMSTRING_Handle   thumbnail_url;
    ULONG          start_time;
    ULONG          result_attrib;
    ULONG          duration;
    ULONG          price;
    ULONG          series_id;
    ULONG          year_of_release;
    ULONG          exhibition_time;
    USHORT         star_rating;
    UBYTE          epg_info_bits;
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
} BROADCAST_RESULT_ELEM;

/* Structure for recorded or downloaded result element. */
typedef struct _RECORDED_RESULT_ELEM
{
    SYSTEMSTRING_Handle   title;
    SYSTEMSTRING_Handle    thumbnail_url;
    SYSTEMSTRING_Handle   channel_name;
    SYSTEMLOCATOR_Handle channel_locator;
    LOCATOR        parent_locator;
    ULONG          recorded_time;
    ULONG          result_attrib;
    ULONG          series_id;
    ULONG          duration;
    ULONG          price;
    ULONG          year_of_release;
    ULONG          disk_estimated_size;
    ULONG          sch_start_time;
    ULONG          sch_duration;
    ULONG          expiration_date_time;
    ULONG          exhibition_time;
    ULONG          episode_num;
    ULONG          season_num;
    USHORT         star_rating;
    USHORT         channel_number;
    XSTREAM_DEFINITION_TYPE         event_resolution_type;
    XTV_BOOKING_TYPE                booking_type;
    GSA_SERVICE_TYPE                service_type;
    GSA_CONTENT_CLASSIFICATION_TYPE content_classification_type;
    GSA_DVR_CONTENT_STATUS          content_status;
    union
    {
        GSA_DVR_REMINDER_STATUS remind_status;
        XTV_EVENT_RECORD_STATUS record_status;
        GSA_PDL_DOWNLOAD_STATUS download_status;
    }event_status;
    UBYTE          epg_info_bits;
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          offer_type;
    BOOLEAN        is_viewed;
    BOOLEAN        is_resident;
} RECORDED_RESULT_ELEM;

/* Structure for on demand result element. */
typedef struct _ON_DEMAND_RESULT_ELEM
{
    SYSTEMSTRING_Handle         title;
    SYSTEMSTRING_Handle         thumbnail_url;
    SYSTEMSTRING_Handle         episode_title;
    SYSTEMSTRING_Handle         currency_symbol;
    SYSTEMSTRING_Handle         cmdc_content_locator_string;
    SYSTEMSTRING_Handle         long_synopsis;
    GSA_CLASSIFICATION_KEY_LIST classification_keys;
    GSA_ASSET_MEDIA_URL_INFO_LIST media_list;
    LOCATOR        parent_locator;
    ULONG          result_attrib;
    ULONG          start_time;
    ULONG          end_time;
    ULONG          duration;
    ULONG          year_of_release;
    ULONG          exhibition_time;
    ULONG          price;
    ULONG          episode_num;
    ULONG          season_num;
    USHORT         star_rating;
    USHORT         rank;
    UBYTE          epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          group_type;
    UBYTE          info_bit_length;
} ON_DEMAND_RESULT_ELEM;

/* Structure for group content result element. */
typedef struct _GROUP_CONTENT_RESULT_ELEM
{
    SYSTEMSTRING_Handle         title;
    SYSTEMSTRING_Handle         thumbnail_url;
    SYSTEMSTRING_Handle         channel_name;
    SYSTEMSTRING_Handle         currency_symbol;
    SYSTEMLOCATOR_Handle        parent_group_id;
    SYSTEMLOCATOR_Handle        channel_locator;
    SYSTEMSTRING_Handle         cmdc_content_locator_string;
    SYSTEMSTRING_Handle         sort_name;
    GSA_CLASSIFICATION_KEY_LIST classification_keys;
    GSA_ASSET_MEDIA_URL_INFO_LIST media_list;
    GSA_EXTENDED_DESCRIPTION_LIST ext_desc_info;
    ULONG          result_attrib;
    ULONG          series_id;
    ULONG          season_num;
    ULONG          nb_members;
    ULONG          year_of_release;
    ULONG          recorded_duration; /*this is duration of last recorded episode*/
    ULONG          channel_number;
    ULONG          exhibition_time;
    ULONG          price;
    USHORT         star_rating;
    USHORT         rank;
    UBYTE          epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          info_bit_length;
    ULONG          group_type;
    ULONG          lock_status;
} GROUP_CONTENT_RESULT_ELEM;

/* Result Elements of HEP History */
#ifdef FEATURE_GSA_PURCHASE_HISTORY
typedef struct _PURCHASE_HISTORY_RESULT_ELEM
{
    SYSTEMSTRING_Handle price;
    SYSTEMSTRING_Handle content_name;
    ULONG purchase_date;
    ULONG expiry_date;
}PURCHASE_HISTORY_RESULT_ELEM;
#endif

/* Structure for the search result Item. */
typedef struct _SEARCH_RESULT_ELEM
{
    COLLAPSED_RESULT_INFO collapsed_info;
    ULONG  relevency_score;
    CONTENT_SOURCE_TYPE  result_source_type;
    BOOLEAN is_collapsed;

    union
    {
        BROADCAST_RESULT_ELEM broadcast_result_info;
        RECORDED_RESULT_ELEM recorded_result_info;
        ON_DEMAND_RESULT_ELEM on_demand_result_info;
        GROUP_CONTENT_RESULT_ELEM group_content_result_info;
#ifdef FEATURE_MEDIA_EXTENDER
        NAV_OBJECT dlna_result_info;
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
        PURCHASE_HISTORY_RESULT_ELEM purchase_history_result_info;
#endif
    } result_elem;
    LOCATOR locator;
} SEARCH_RESULT_ELEM;

#else

/* Data Provider based Auto complete result structure. */
typedef struct _DP_AUTOCOMPLETE_RESULT
{
    UBYTE          auto_completed_string[DP_MAX_AUTOCOMPLETE_STR_LEN];
    ULONG          result_attributes;
    ULONG          sources;
    ULONG          num_of_instances;
    ULONG          search_field;
} DP_AUTOCOMPLETE_RESULT;

/* Structure for Collapsed Result Info. */
typedef struct _DP_COLLAPSED_RESULT_INFO
{
    UBYTE           collapsed_id[EPGE_MAX_COLLAPSE_ID_LEN];
    UBYTE           *collapsed_title; /* This field is not currently updated from lower layers */
} DP_COLLAPSED_RESULT_INFO;

typedef struct _DP_BROADCAST_RESULT_ELEM
{
    UBYTE          title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE          evt_desc[SYNOPSIS_MAX_SIZE];
    UBYTE          thumbnail_url[EPGE_MAX_THUMBNAIL_URL_LEN];
    ULONG          start_time;
    ULONG          result_attrib;
    ULONG          duration;
    ULONG          price;
    ULONG          series_id;
    ULONG          year_of_release;
    ULONG          exhibition_time;
    USHORT         star_rating;
    UBYTE          epg_info_bits;
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          evt_catchup_flag;
    ULONG          program_id_linked_to_dvbevent;
} DP_BROADCAST_RESULT_ELEM;

/* Structure for recorded or downloaded result element. */
typedef struct _DP_RECORDED_RESULT_ELEM
{
    UBYTE       title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE       thumbnail_url[EPGE_MAX_THUMBNAIL_URL_LEN];
    UBYTE       channel_name[DP_MAX_CHANNEL_NAME_LEN];
    UBYTE          offer_type;
    SERVICE_REF channel_locator;
    LOCATOR     parent_locator;
    ULONG       recorded_time;
    ULONG       result_attrib;
    ULONG       series_id;
    ULONG       duration;
    ULONG       price;
    ULONG       year_of_release;
    ULONG       disk_estimated_size;
    ULONG       sch_start_time;
    ULONG       sch_duration;
    ULONG       expiration_date_time;
    ULONG       exhibition_time;
    ULONG       booking_priority;
    ULONG       booking_time;
    ULONG       star_rating;
    ULONG       channel_number;
    XSTREAM_DEFINITION_TYPE         event_resolution_type;
    XTV_BOOKING_TYPE                booking_type;
    GSA_SERVICE_TYPE                service_type;
    GSA_CONTENT_CLASSIFICATION_TYPE content_classification_type;
    GSA_DVR_CONTENT_STATUS          content_status;
    GSA_DVR_REMINDER_STATUS remind_status;
    XTV_EVENT_RECORD_STATUS record_status;
    GSA_PDL_DOWNLOAD_STATUS download_status;
    ULONG          epg_info_bits;
    ULONG          main_genre;
    ULONG          sub_genre;
    ULONG          content_bits;
    ULONG          parental_rating;
    BOOLEAN        is_viewed;
    BOOLEAN        is_resident;
    BOOLEAN        is_download_event;
    ULONG          result_justification;
    ULONG          suspended_reason_code;
    BOOLEAN is_manual_record;
    BOOLEAN is_auto_tune;
    BOOLEAN is_failed;
    XRECORD_BOOKING_STATUS record_booking_status;
    XEVENT_STATUS xtv_event_status;
    ULONG          record_reason_code;
} DP_RECORDED_RESULT_ELEM;

/* Structure for on demand result element. */
typedef struct _DP_ON_DEMAND_RESULT_ELEM
{
    UBYTE          *title;
    UBYTE          thumbnail_url[EPGE_MAX_THUMBNAIL_URL_LEN];
    UBYTE          *episode_title;
    UBYTE          epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    LOCATOR        parent_locator;
    ULONG          result_attrib;
    ULONG          start_time;
    ULONG          end_time;
    ULONG          duration;
    ULONG          year_of_release;
    ULONG          exhibition_time;
    USHORT         price;
    USHORT         star_rating;
    USHORT         rank;
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          group_type;
    UBYTE          info_bit_length;
} DP_ON_DEMAND_RESULT_ELEM;

/* Structure for group content result element. */
typedef struct _DP_GROUP_CONTENT_RESULT_ELEM
{
    UBYTE          title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE          thumbnail_url[EPGE_MAX_THUMBNAIL_URL_LEN];
    UBYTE          channel_name[DP_MAX_CHANNEL_NAME_LEN];
    UBYTE          epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    UBYTE          *parent_group_id;
    ULONG          result_attrib;
    ULONG          series_id;
    ULONG          season_num;
    ULONG          nb_members;
    ULONG          year_of_release;
    ULONG          recorded_duration; /*this is duration of last recorded episode*/
    ULONG          channel_number;
    ULONG          exhibition_time;
    USHORT         price;
    USHORT         star_rating;
    USHORT         rank;
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          info_bit_length;
    ULONG          group_type;
    ULONG          lock_status;
} DP_GROUP_CONTENT_RESULT_ELEM;

#ifdef FEATURE_GSA_PURCHASE_HISTORY
typedef struct _DP_PURCHASE_HISTORY_RESULT_ELEM
{
    UBYTE price[EPGE_MAX_PRICE_STRING_LENGTH+1];
    UBYTE content_name[EPGE_NV_MAX_EVENT_NAME_SIZE+1];
    ULONG purchase_date;
    ULONG expiry_date;
} DP_PURCHASE_HISTORY_RESULT_ELEM;
#endif


/* Structure for the search result Item. */
typedef struct _DP_SEARCH_RESULT_ELEM
{
    DP_COLLAPSED_RESULT_INFO collapsed_info;
    ULONG  relevency_score;
    CONTENT_SOURCE_TYPE  result_source_type;
    BOOLEAN is_collapsed;

    union
    {
        DP_BROADCAST_RESULT_ELEM broadcast_result_info;
        DP_RECORDED_RESULT_ELEM recorded_result_info;
        DP_ON_DEMAND_RESULT_ELEM on_demand_result_info;
        DP_GROUP_CONTENT_RESULT_ELEM group_content_result_info;
#ifdef FEATURE_MEDIA_EXTENDER
        NAV_OBJECT dlna_result_info;
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
        DP_PURCHASE_HISTORY_RESULT_ELEM purchase_history_result_info;
#endif
    } result_elem;
    LOCATOR locator;
} DP_SEARCH_RESULT_ELEM;

#endif


/* Search History Info structure. */
typedef NVRAM_SEARCH_HISTORY SEARCH_HISTORY_INFO;

/* Filter Types for HEP History */
typedef enum _PURCHASE_HISTORY_FILTER_TYPE
{
    PURCHASE_HIST_FILTER_TYPE_DEVICE_ID = 0,
    PURCHASE_HIST_FILTER_TYPE_START_DATE = 1
}PURCHASE_HISTORY_FILTER_TYPE;

/** @brief Structure used to set Multi-search request. */
typedef struct GLOBAL_SEARCH_FILTER_LIST_
{
    GLOBAL_SEARCH_FILTER filter[GLOBAL_SEARCH_MAX_FILTER_CRITERIA];     /*!< @brief Filter Criteria to be applied */
    uint32_t           num_filter_criterion;                            /*!< @brief Number of filter criteria Set */
}GLOBAL_SEARCH_FILTER_LIST;


typedef struct GLOBAL_SEARCH_HANDLE_LIST_
{
    uint32_t        session_handle[GLOBAL_SEARCH_MAX_FILTER_CRITERIA];     /*!< @brief Filter Criteria to be applied */
    uint32_t        num_handles;                            /*!< @brief Number of filter criteria Set */
}GLOBAL_SEARCH_HANDLE_LIST;


/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchStart
* Description   :   Function to start the Global Search operation.
* Parameters    :   GLOBAL_SEARCH_FILTER* filter - Filter criteria to search the
*                                                  results for.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - Sort criteria for sorting the results
*                   ULONG* session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is started successfully.
*                               Any other GS_STATUS type if an error occured or search start
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchStart(_in_ GLOBAL_SEARCH_FILTER* filter, _in_ GSA_SORT_CRITERIA_LIST *sort_criteria,
    _out_ ULONG* session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchStop
* Description   :   Function to stop the Global Search operation.
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS GS_STATUS_OK if search is stopped successfully.
*                               Any other GS_STATUS type if an error occured or search stop
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchStop(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchDestroy
* Description   :   Function to destroy the Global Search session.
* Parameters    :   ULONG session_handle - Search Session handle which needs to be destroyed.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is destroyed successfully.
*                               Any other GS_STATUS type if an error occured or search
*                                   search destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchDestroy(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchShutDown
* Description   :   Function to destroy all the Global Search/Auto Complete
*                   sessions on shut down.
* Parameters    :   void
*
* Returns       :   void
*
*****************************************************************************/
void ENGAPIGlobalSearchShutDown(void);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchRetrieveResults
* Description   :   Function to retrieve the search results. This function requests
*                   GSA component to retrieve one page of results, the page size is specified
*                   by application. Response from GSA is asynchronous.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG num_of_elements - Number of results required i.e. the page size.
*                   ULONG retrieval_flag - flag to indicate the retrieval direction i.e. First/Next/Previous page
*                   LONG skip_count - Count to identify those many results to be skipped.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result retrieval is successful.
*                               Any other GS_STATUS type if an error occured or retrieval
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchRetrieveResults(_in_ ULONG session_handle,
    _in_ ULONG num_of_elements, _in_ ULONG retrieval_flag,
    _in_ LONG skip_count);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchExpandResults
* Description   :   Function to expand a search result indicated by its collapsed information.
*                   This function requests GSA component to expand the collapsed result
*                   previously retrieved by ENGAPIGlobalSearchRetrieveResults() API.
*                   Response from GSA is asynchronous.
*
* Parameters    :   ULONG search_language - ISO639 Search Language used to get system String.
*                   ULONG session_handle - Search Session handle.
*                   UBYTE *collapse_id - Unique collapsed result list identifier string.
*                   ULONG source - source for which the expansion should work for.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result expansion is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   expansion failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
                                  _in_ UBYTE *collapse_id,
                                  _in_ ULONG source);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetResultCount
* Description   :   As search results are retrieved asynchronously and application
*                   is notified with the current page results which other page results
*                   retrieval is still in progress, the total result count will keep
*                   on updating untill the search is not completed or stopped. Using this
*                   function application can request for the total number of results
*                   available at any instant of time.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG* num_of_elements - pointer, where the result count will be returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result ount fetching is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetResultCount(_in_ ULONG session_handle, _out_ ULONG* num_of_elements);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetLastRetrievedStartIndex
* Description   :   Returns start index
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG* start_index - pointer, where the start index will be returned.
*
* Returns       :   GS_STATUS GS_STATUS_OK if result count fetching is successful.
*                          ERROR if input parameters are invalid or
*                                fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetLastRetrievedStartIndex(_in_ ULONG session_handle, _out_ ULONG* start_index);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetSearchListSize
* Description   :   This function will return the number of results present
*                   in the returned search list. It may or may not be same as the
*                   page size requested.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   USHORT *list_size - pointer where the list count is returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size fetching is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetSearchListSize(_in_ ULONG session_handle, _out_ USHORT *list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetResultSourceTypeArray
* Description   :   This method returns the array of result source type and collapsed
*                   information.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG *source_types - array pointer where the type will be filled.
*                   BOOLEAN *collapsed_array - array pointer where the collapsed value will be filled.
*                   ULONG list_size - List size of the input pointers.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if information is fetched successfully.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetResultSourceTypeArray(_in_ ULONG session_handle,
    _out_ CONTENT_SOURCE_TYPE *source_types, _out_ BOOLEAN *collapsed_array,
    _out_ ULONG *item_type, _in_ ULONG list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchFailureResponse
* Description   :   This method returns search failure response for the session requested
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   SEARCH_FAILURE_RESPONSE* search_failure_reason - pointer, where search failure reason returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if information is fetched successfully.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchFailureResponse(_in_ ULONG session_handle,
    _out_ SEARCH_FAILURE_RESPONSE *search_failure_response);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetSearchResultList
* Description   :   This method will return the search result list.
*                   Its upto application to manage the result list.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   SEARCH_RESULT_ELEM *result_array - pointer to array of search results.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list is fetched.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
#ifndef ENABLE_EMD_SUPPORT
GS_STATUS ENGAPIGlobalSearchGetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array);
#else
GS_STATUS ENGAPIGlobalSearchGetSearchResultList(
                        _in_ ULONG                      session_handle,
                        _in_out_ DP_SEARCH_RESULT_ELEM  *result_array
                       );
#endif

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchDestroySearchResultListCache
* Description   :   This method will destroy the search result list
*
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list destroy is done.
*                               Any other GS_STATUS type if an error occured or
*                                   destroying failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchDestroySearchResultListCache(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchAutoCompleteStart
* Description   :   Method to start the auto complete operation. This method
*                   will try to fetch the auto completed string for the user
*                   entered partial text.
*
* Parameters    :   ULONG *session_handle - session handle to the created session, if
*                                           session was not created previously.
*                   UBYTE *search_string - partial string that need to be auto completed.
*                   AUTOCOMPLETE_SEARCH_FILTER* filter - auto complete search criteria.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session start is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   start failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchAutoCompleteStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
                                     _in_ UBYTE *search_string,
                                     _in_out_ ULONG *session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchAutoCompleteStop
* Description   :   Method to stop the previously started auto complete operation.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session stop is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   stop failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchAutoCompleteStop(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchAutoCompleteDestroy
* Description   :   Method to destroy the auto complete search session.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session destroy is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchAutoCompleteDestroy(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetAutoCompleteListSize
* Description   :   Method to return the auto complete result list size.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   USHORT *list_size - pointer to the list size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetAutoCompleteListSize(_in_ ULONG session_handle, _out_ USHORT *list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetAutoCompleteResultList
* Description   :   Method to return the auto completed result list.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   AUTOCOMPLETE_RESULT *result_array - pointer where the result needs to be filled.
*                   ULONG list_size - input array size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
#ifndef ENABLE_EMD_SUPPORT
GS_STATUS ENGAPIGlobalSearchGetAutoCompleteResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size);
#else
GS_STATUS ENGAPIGlobalSearchGetAutoCompleteResultList(
                                _in_ ULONG                      session_handle,
                                _in_out_ DP_AUTOCOMPLETE_RESULT *result_array,
                                _in_ ULONG                      list_size
                               );
#endif

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetSuggestionLetters
* Description   :   Method to return the next suggestion letters string.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   SYSTEMSTRING_Handle *sys_string - pointer where the letters needs to be filled.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if fetching letters is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetSuggestionLetters(_in_ ULONG session_handle,
    _in_out_ SYSTEMSTRING_Handle *sys_string);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchDestroyAutoCompleteResultListCache
* Description   :   Method to destroy the auto completed result list cache.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchDestroyAutoCompleteResultListCache(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchRegisterSearchHandler
* Description   :   Register a Global Search handler for recieving the Global Search
*                   status events. Application will be notified of Global Search
*                   status events only if this is registered.
*
* Parameters    :   NotifySearchStatusHandler searchHandler - Global Search Handler
*
* Returns       :   void
*
*****************************************************************************/
void ENGAPIGlobalSearchRegisterSearchHandler(_in_ NotifySearchStatusHandler searchHandler);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchSaveRecentSearchQuery
* Description   :   This method will save the search parameters like searched string, content type,
*                   sources on which search was executed etc into the persistent storage.
*                   Depending upon the client macro, the storage media will be used.
*                   Thus if CLIENT_SEARCH_HISTORY_IN_NVRAM is TRUE, the searched parameters will
*                   be stored in NVRAM or else in SDRAM only.
*
* Parameters    :   GLOBAL_SEARCH_FILTER *filter - pointer to the search filter.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - pointer to the sort criteria.
* Returns       :   GS_STATUS - GS_STATUS_OK if saving history is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   saving history is unsuccessful.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchSaveRecentSearchQuery(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetHistoryListSize
* Description   :   This method will return the search history list size.
*
* Parameters    :
* Returns       :   USHORT listSize - List Size.
*
*****************************************************************************/
USHORT ENGAPIGlobalSearchGetHistoryListSize(void);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetSearchHistory
* Description   :   API to return the search history list.
*
* Parameters    :   SEARCH_HISTORY_INFO *search_history - output buffer where the
*                                                         list will be populated.
*                   USHORT list_size - List size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if list is copied successfully.
*                               Any other GS_STATUS type if an error occured or
*                                   list not copied successfully.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetSearchHistory(_in_out_ SEARCH_HISTORY_INFO *search_history,
    _in_ USHORT list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchClearSearchHistory
* Description   :   API to clear the search history explicitly based on the user
*                   user request.
*
* Parameters    :   void
* Returns       :   GS_STATUS - GS_STATUS_OK if clearing is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   clearing is failed.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchClearSearchHistory(void);

#ifdef ENABLE_EMD_SUPPORT
/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetGridItemContentList
* Description   :   API to get grid item contenet list for input service.
*
* Parameters    :   _in_ ULONG session_handle
*					_in_ USHORT serv_index
*					_in_out_ DP_SEARCH_RESULT_ELEM *result_array
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetGridItemContentList(_in_ ULONG session_handle,
    _in_ USHORT serv_index,  _in_out_ DP_SEARCH_RESULT_ELEM *result_array, _out_ USHORT *list_size);
#endif

#ifdef ENABLE_FEATURE_VOD_PHASE3
/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchStartMultiSearch
* Description   :   Function to start the Multi Search operation.
* Parameters    :   GLOBAL_SEARCH_FILTER_LIST* filter - Filter criteria to search the
*                                                  results for.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - Sort criteria for sorting the results
*                   ULONG* session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if multi search is started successfully.
*                               Any other GS_STATUS type if an error occured or search start
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchStartMultiSearch(_in_ GLOBAL_SEARCH_FILTER_LIST* filter_list,
                               _in_ GSA_SORT_CRITERIA_LIST *sort_criteria,
                                _out_ ULONG* session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchStopMultiSearch
* Description   :   Function to stop the Multi Search operation.
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS GS_STATUS_OK if multi search is stopped successfully.
*                               Any other GS_STATUS type if an error occured or search stop
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchStopMultiSearch(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchDestroyMultiSearch
* Description   :   Function to destroy the Multi Search session.
* Parameters    :   ULONG session_handle - Search Session handle which needs to be destroyed.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if multi search is destroyed successfully.
*                               Any other GS_STATUS type if an error occured or search
*                                   search destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchDestroyMultiSearch(_in_ ULONG session_handle);


/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetMultiSearchList
* Description   :   Function to get the GS Search session list.
* Parameters    :   ULONG session_handle - Search Session handle which needs to be destroyed.
*                   GLOBAL_SEARCH_HANDLE_LIST *handle_list - list of GS session handles.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if multi search is destroyed successfully.
*                               Any other GS_STATUS type if an error occured or search
*                                   search destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetMultiSearchList(_in_ ULONG session_handle,
                               _out_ GLOBAL_SEARCH_HANDLE_LIST *handle_list);

#endif

/*****************************************************************************
*
* Function Name :   GLOBALSEARCH_Handler
* Description   :   Handler EPGE Self-posted notifications in Global Search module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   GS_STATUS - GS_STATUS_OK if GSA event is notified successfully to APP.
*                               Any other GS_STATUS type if an error occured or
*                                   failure to notify APP.
*
*****************************************************************************/
GS_STATUS GLOBALSEARCH_Handler(_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   GLOBALSEARCH_InitGlobals
* Description   :   Initialize all the global vairables of the module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void GLOBALSEARCH_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   DPGLOBALSEARCH_Handler
* Description   :   handles globalsearch operationnotifications
*
* Parameters    :   _in_ ULONG event,
*                          _in_ void* payload,
*
* Returns       :    GS_STATUS - GS_STATUS_OK if event is handled successfully else error
*
*****************************************************************************/
GS_STATUS DPGLOBALSEARCH_Handler(_in_ ULONG event, _in_ void* payload);

GS_STATUS ENGAPIGlobalSearchSendGridWindowRequest(
                _in_    GRID_SI_QUERY_REQUEST_FILTER    *request_filter,
                _out_   SI_QUERY_RESPONSE               *query_resp,
                _out_   ULONG                           *request_handle,
                _out_   USHORT                          *resp_status);

GS_STATUS ENGAPIGlobalSearchGetGridWindowEvents(
                                            ULONG               request_handle,
                                            GRID_WINDOW_RESP    *grid_resp
                                           );

GS_STATUS ENGAPIGlobalSearchDestroyGridWindowRequest(ULONG  request_handle);

#endif /* FEATURE_GLOBAL_SEARCH */
