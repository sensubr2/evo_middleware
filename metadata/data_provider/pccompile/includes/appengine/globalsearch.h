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
*                      :                                                      *
******************************************************************************/
#ifndef _GLOBAL_SEARCH_H_
#define _GLOBAL_SEARCH_H_
#include "appbase.h"
#include "gs_common.h"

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

/* Source Masks. */
#define SEARCH_SOURCE_ALL                  (0xfffffff)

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
#define EVENT_STATUS_PARTIAL_DOWNLOADED_MASK      (0x00010000)
#define EVENT_STATUS_PARTIAL_DOWNLOADING_MASK     (0x00020000)
#define EVENT_STATUS_BOOKED_FOR_REMINDER_MASK     (0x00040000)
#define EVENT_STATUS_REMINDED_MASK                (0x00080000)
#define EVENT_STATUS_FAILED_REMINDER_MASK         (0x00100000)

/* classification type masks: Corresponding defines present in ContentFilterConstants.java*/
#define CLASSIFICATION_TYPE_REGULAR_MASK          (0x0001)
#define CLASSIFICATION_TYPE_TRAILER_MASK          (0x0002)
#define CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK  (0x0004)
#define CLASSIFICATION_TYPE_HELP_VIDEO_MASK       (0x0008)

/* Max number of origin filters. This value is mapped to the number of sources
   supported at present. If a new source is added, then this value shall be increased. */
#define MAX_NUMBER_CONTENT_ORIGIN_FILTERS       (8)

#define GS_MAX_URI_LENGTH (256)

/*Macro to find the Mask value of Global Search filter. */
#define  FILTER_MASK(hi,lo) \
    ((((unsigned long long int)hi) << 32) | lo)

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

/* Enumeration for retrieval directions. */
typedef enum _RETRIEVAL_DIRECTION
{
    FIRST_PAGE = 0,
    NEXT_PAGE,
    PREVIOUS_PAGE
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

/* Structure for the Autocomplete configurations. */
typedef struct _AUTOCOMPLETE_CONFIGURATION
{
    AUTOCOMPLETE_SEARCH_MODE auto_search_mode;
}AUTOCOMPLETE_CONFIGURATION;

/* Auto complete result structure. */
typedef struct _AUTOCOMPLETE_RESULT
{
    SYSTEMSTRING_Handle auto_completed_string;
    ULONG result_attributes;
    ULONG sources;
    ULONG num_of_instances;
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
    BOOLEAN        is_viewed;
    BOOLEAN        is_resident;
} RECORDED_RESULT_ELEM;

/* Structure for on demand result element. */
typedef struct _ON_DEMAND_RESULT_ELEM
{
    SYSTEMSTRING_Handle   title;
    SYSTEMSTRING_Handle    thumbnail_url;
    SYSTEMSTRING_Handle    episode_title;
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
    SYSTEMSTRING_Handle   title;
    SYSTEMSTRING_Handle    thumbnail_url;
    SYSTEMSTRING_Handle    channel_name;
    SYSTEMLOCATOR_Handle   parent_group_id;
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
    UBYTE          epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          info_bit_length;
    ULONG          group_type;
    ULONG          lock_status;
} GROUP_CONTENT_RESULT_ELEM;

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
    } result_elem;
    LOCATOR locator;
} SEARCH_RESULT_ELEM;

typedef struct _DP_BROADCAST_RESULT_ELEM
{
    UBYTE           title[EPGE_NV_MAX_EVENT_NAME_SIZE];
    UBYTE           evt_desc[SYNOPSIS_MAX_SIZE];
    UBYTE          *thumbnail_url;
    ULONG          start_time;
    ULONG          result_attrib;
    ULONG          duration;
    ULONG          price;
    ULONG          series_id;
    ULONG          year_of_release;
    ULONG          exhibition_time;
    USHORT        star_rating;
    UBYTE           epg_info_bits;
    UBYTE           main_genre;
    UBYTE           sub_genre;
    UBYTE           content_bits;
    UBYTE           parental_rating;
    UBYTE           evt_catchup_flag;
} DP_BROADCAST_RESULT_ELEM;

/* Structure for the search result Item. */
typedef struct _DP_SEARCH_RESULT_ELEM
{
    COLLAPSED_RESULT_INFO collapsed_info;
    ULONG  relevency_score;
    CONTENT_SOURCE_TYPE  result_source_type;
    BOOLEAN is_collapsed;

    union
    {
        DP_BROADCAST_RESULT_ELEM broadcast_result_info;
        RECORDED_RESULT_ELEM recorded_result_info;
        ON_DEMAND_RESULT_ELEM on_demand_result_info;
        GROUP_CONTENT_RESULT_ELEM group_content_result_info;
#ifdef FEATURE_MEDIA_EXTENDER
        NAV_OBJECT dlna_result_info;
#endif
    } result_elem;
    LOCATOR locator;
} DP_SEARCH_RESULT_ELEM;

/* Search History Info structure. */
typedef NVRAM_SEARCH_HISTORY SEARCH_HISTORY_INFO;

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
GS_STATUS ENGAPIGlobalSearchGetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array);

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
GS_STATUS ENGAPIGlobalSearchGetAutoCompleteResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size);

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

/*****************************************************************************
*
* Function Name :   ENGAPIGlobalSearchGetGridItemContentList
* Description   :   API to get grid item contenet list for input service.
*
* Parameters    :   _in_ ULONG session_handle
*					_in_ LOCATOR *serv_loc
*					_in_out_ DP_SEARCH_RESULT_ELEM *result_array
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*
*****************************************************************************/
GS_STATUS ENGAPIGlobalSearchGetGridItemContentList(_in_ ULONG session_handle,
    _in_ LOCATOR *serv_loc, _in_out_ DP_SEARCH_RESULT_ELEM *result_array, _out_ USHORT *list_size);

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
* Function Name :   DP_EventHandler
* Description   :   Handler DP Self-posted notifications
*
* Parameters    :   _in_ uint32_t event,
*                          _in_ void* payload,
*                           _in_ uint32_t payload_length
*
* Returns       :   void
*
*****************************************************************************/
void DP_EventHandler(_in_ uint32_t event, _in_ void* payload, _in_ uint32_t payload_length);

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

#endif /* FEATURE_GLOBAL_SEARCH */

