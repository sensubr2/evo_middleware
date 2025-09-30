/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  CISCO and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
*  Project Name                 : MDM
*  Task/Module Name             : Application Programming Interface (API)
*  File Name                    : dp_mdm.h
*  Author                       :
*  Originated                   :
 *
 *******************************************************************************/

#ifndef __DP_RMD_H__
#define __DP_RMD_H__

/*!============================================================================*/
/*!==================== General Definitions and Macros ========================*/
/*!============================================================================*/

/* Maintain a macro for payload_copy which also increments offset alongwith */
#define PAYLOAD_COPY(dest, src, payload_offset, size)  \
                memcpy(dest, src, (size_t)size);        \
                payload_offset += size;
#define DP_RMD_MAX_RESPONSE_CACHE_SIZE 3
#define DP_RMD_INVALID_REQ_HANDLE (0xFFFFFFFFU)  /*!<  invalid handle */

////////////////////New Defines Start////////////////////////

// Macro For Media Start
#define DP_RMD_MEDIA_POSTER_URI_MAX_LEN             (256)
#define DP_RMD_MAX_MEDIA_POSTER                     (4)
// Macro For Media end

// Macro For Audio Language Start
#define DP_RMD_MAX_AUDIO_LANGUAGE                   (10)
#define DP_RMD_MAX_LENGTH_OF_AUDIO_LANG             (4)
// Macro For Audio Language End

// Macro For Subtitle Lang Start
#define DP_RMD_MAX_SUBTITLE_LANGUAGE                (10)
#define DP_RMD_MAX_LENGTH_OF_SUBTITLE_LANG          (4)
// Macro For Subtitle Lang End

// Macro For Keywords Tag Start
#define DP_RMD_MAX_KEY_TAGS                         (4)
#define DP_RMD_MAX_KEY_TAG_LEN                      (256)

// Macro For Awards Start
#define DP_RMD_MAX_AWARDS                           (4)
#define DP_RMD_MAX_AWARDS_LEN                       (256)

// Macro For Awards End/////

// Macro For Critics Start
#define DP_RMD_MAX_CRITIC_REVIEWS                   (4)
#define DP_RMD_MAX_CRITIC_REVIEW_LEN                (256)

// Macro For Critics End/////

// Macro For MDM Credit start/////
#define DP_RMD_MAX_CREDITS                          (10)
#define DP_RMD_PERSON_TITLE_MAX_LEN                 (64)
#define DP_RMD_PERSON_GIVEN_NAME_MAX_LEN            (64)
#define DP_RMD_PERSON_FAMILY_NAME_MAX_LEN           (64)
#define DP_RMD_PERSON_ORGANISATION_NAME_MAX_LEN     (64)
#define DP_RMD_CREDIT_BUFFER_MAX_LEN                (2688)
#define DP_RMD_MEDIA_BUFFER_MAX_LEN                (512)
// Macro For MDM Credit end/////


#define DP_RMD_MAX_EVENT_FILE_NAME                  (256)

// Macro For Content Instance End/////
#define DP_RMD_MAX_EVENT_NAME_LENGTH                (61)

#define DP_RMD_COUNTRY_RELEASE_LEN                  (64)

#define DP_RMD_MW_MAX_PURCHASE_DATA_SIZE            (300)

/* Maximum Disk Quota Name */
#define DP_RMD_MAX_DISK_QUOTA_NAME                  (10U)
#define DP_RMD_MAX_EVENT_SYNOPSIS                   (250)
#define DP_RMD_MAX_LONG_SYNOPSIS                    (1024)
#define DP_RMD_MARKET_MSG_MAX_LEN                   (1024)
#define DP_RMD_MAX_CONTENT_SRC_URL_LEN              (512)
#define DP_RMD_CHANNEL_NAME                         (61)
#define DP_RMD_OPPV_CODE_DATA_MAX_LEN               (5)
#define DP_RMD_XTV_S_ASSET_ID_LEN                   (256)

#define DP_RMD_MAX_ERROR_DESCRIPTION_COUNT          (1)
#define DP_RMD_ERROR_DESCRIPTION_LEN                (32)

#define DP_RMD_CURRENCY_SYMBOL_SIZE                 (4)
#define DP_RMD_USER_NIBBLE                          (2)

/* ObjectID Header */
#define DP_RMD_OBJECT_ID_HEADER                "XPRG:"

/* 1KB Value in Byes */
#define DP_RMD_KB_IN_BYTES                          (1024U)

#define DP_RMD_PROG_ID_LEN                          (32)

/*!
 *  @ingroup DP_RMD_status
 *  @{
 */
#define DP_RMD_MAX_STRING_LEN              (128)

#define DP_RMD_INVALID_GENRE_VALUE         (0xFFFF)

#define DP_RMD_INVALID_SUB_GENRE_VALUE     (0xFFFF)
/* INVALID values for the common properties across several objects */
#define DP_RMD_PARENTAL_RATING_INVALID                        (-1)     /*! Range (0...15): From Spec */
#define DP_RMD_BROADCAST_DATE_TIME_INVALID                    (-1)     /*! Min - 0, Max - 0X7FFFFFFF */
#define DP_RMD_SCORE_INVALID                                  (-1)     /*! Min - 0, Max - 100 */
#define DP_RMD_SERIES_ID_EXPIRY_INVALID                       (0U)     /*! Min - 1, Max - 0X7FFFFFFF */
#define DP_RMD_CONTENT_ID_EXPIRY_INVALID                      (0U)     /*! Min - 1, Max - 18446744073709551616 */

/* INVALID values for the properties in the CONTENT Object */
#define DP_RMD_CONTENT_STAR_RATING_INVALID                    (0U)     /*!<  Min - 1, Max - 5 */
#define DP_RMD_CONTENT_DURATION_INVALID                       (-1)     /*!<  Min - 0, Max - 0X7FFFFFFF */
#define DP_RMD_CONTENT_END_AVAILABILITY_INVALID               (-1)     /*!<  Min - 0, Max - 0X7FFFFFFF */
#define DP_RMD_CONTENT_EPISODE_NUMBER_INVALID                 (0U)     /*!<  Min - 1, Max - 0xFFFFFFFE  */
#define DP_RMD_CONTENT_SEASON_NUMBER_INVALID                  (0U)     /*!<  Min - 1, Max - 0xFFFFFFFE  */
#define DP_RMD_CONTENT_SERIES_ID_INVALID                      (-1)     /*!<  Min - 0, Max -0X7FFFFFFF */
#define DP_RMD_INVALID_HANDLE                                 (0xFFFFFFFFU)  /*!<  invalid handle */
#define DP_RMD_INVALID_PROPERTY_COLLECTION_HANDLE             (0xFFFFFFFFU)  /*!<  invalid handle */

/*!======================================================*/
/*  =========EVENTS--(might be common section in near furuture)==========*/
/*  ===================Thumbnail============================*/
/*  ======================================================*/
/*!
 *  @ingroup api_mdm_event
 *  @{
 */
#define DP_RMD_EVENT_BASE                           (0x0F000000U)
#define DP_RMD_EVENT_MASK                           (0xFF000000UL)

/*!
 * DP_RMD_EVENT_DATA_AVAILABLE - event on image acqusition success
 * The payload is DP_RMD_PL_DATA_ACQUIRED
 */
#define DP_RMD_EVENT_DATA_AVAILABLE                 (DP_RMD_EVENT_BASE + 0x01U)

/*!
 * DP_RMD_EVENT_DATA_FAILED - event on image acqusition failed
 * The payload is NULL
 */
#define DP_RMD_EVENT_DATA_UNAVAILABLE               (DP_RMD_EVENT_BASE + 0x02U)


///////////////////////New Define End///////////////////////

#if defined (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
#define DP_RMD_MAX_IDENTIFIER_LENGTH   (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) /*!< Max Indentifier length */
#else
#define DP_RMD_MAX_IDENTIFIER_LENGTH   (32U) /*!< Max Indentifier length */
#endif

typedef ULONG DP_RMD_UserTag;

typedef ULONG DP_RMD_Request_Handle;

typedef ULONG DP_RMD_Response_Handle;

typedef ULONG DP_RMD_Object_Handle;

typedef ULONG DP_RMD_MetadataSet_Handle;

typedef ULONG DP_RMD_PropertyCollection_Handle;

typedef ULONG DP_RMD_HANDLE;

typedef ULONG DP_RMD_EVENT;

typedef enum _DP_RMD_STATUS_
{
    DP_RMD_STATUS_OK                    = 0x0U,     /* Requested operation was successful */
    DP_RMD_STATUS_NOT_OK                = 0x1U,     /* error occurred while executing the request */
    DP_RMD_STATUS_INVALID_PARAMETER     = 0x2U,     /* parameter is not valid for the request */
    DP_RMD_STATUS_NOT_INITIALISED       = 0x3U,     /* MDM Component is not initialised */
    DP_RMD_STATUS_NOT_SUPPORTED         = 0x4U,     /* Requested feature is not supported */
    DP_RMD_STATUS_TIMEOUT               = 0x5U,     /* A timeout occurs for the request - comes in response */
    DP_RMD_STATUS_PARTIAL               = 0x6U,     /* Returned in case of partial retrieval of response */
    DP_RMD_STATUS_REQUEST_IN_PROGRESS   = 0x7U, /* Returned when a request is already in progress for the same request handle*/
    DP_RMD_STATUS_MEMORY_UNAVAILABLE    = 0x8U  /* If response retrieval fails due to memory unavailability  */
} DP_RMD_STATUS;

/*!======================================================*/
/*  ==================ENUMERATIONS =========================*/
/*  ======================================================*/

/*!
  *   Retrieval source type - for all the data retrieval
  */
typedef enum _DP_RMD_RETRIEVAL_SOURCE_
{
   DP_RMD_RETRIEVAL_SOURCE_UNDEF        = 0U, /*!<  Undefined value         */
   DP_RMD_RETRIEVAL_SOURCE_CMDC         = 1U, /*! retrieval Source CMDC     */
   DP_RMD_RETRIEVAL_SOURCE_HTTP         = 2U, /*! retrieval Source HTTP     */
   DP_RMD_RETRIEVAL_SOURCE_MRDVR        = 3U, /*! retrieval Source MRDVR    */
   DP_RMD_RETRIEVAL_SOURCE_LOCAL_PVR    = 4U, /*! retrieval Source PVR      */
   DP_RMD_RETRIEVAL_SOURCE_MHC          = 5U, /*! retrieval Source MHC      */
   DP_RMD_RETRIEVAL_SOURCE_CACHE        = 6U, /*! retrieval Source CACHE    */
   DP_RMD_RETRIEVAL_SOURCE_PPS          = 7U, /*! retrieval Source PPS      */
   DP_RMD_RETRIEVAL_SOURCE_LAST         = 32U /*!<  Last value              */
} DP_RMD_RETRIEVAL_SOURCE;


typedef enum _DP_RMD_REQUEST_STATUS_
{
   DP_RMD_REQUEST_STATUS_INITIAL            = 0U,
   DP_RMD_REQUEST_STATUS_IN_PROGRESS        = 1U,
   DP_RMD_REQUEST_STATUS_RESPONSE_NOTIFIED  = 2U,
   DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL   = 3U,
   DP_RMD_REQUEST_STATUS_MARKED_AS_DESTROY  = 4U
} DP_RMD_REQUEST_STATUS;

/*!
  *   MDM Data Types : Metadata types supported by MDM
 */
typedef enum _DP_RMD_DATA_TYPE_
{
    DP_RMD_DATA_TYPE_UNDEF         =   -1,

    DP_RMD_DATA_TYPE_BOOL          =   0U,
    DP_RMD_DATA_TYPE_INT           =   1U,
    DP_RMD_DATA_TYPE_INT_64        =   2U,
    DP_RMD_DATA_TYPE_STRING        =   3U,
    DP_RMD_DATA_TYPE_LANG          =   4U,
    DP_RMD_DATA_TYPE_TIME          =   5U,
    DP_RMD_DATA_TYPE_OBJECT        =   6U,

    DP_RMD_DATA_TYPE_LAST_VALUE    =   100
} DP_RMD_DATA_TYPE;

/*!
  *   Metadata properties : Enumerations for metadata properties that is supported from MDM
 */

typedef enum _DP_RMD_METADATA_PROPERTIES_
{
    DP_RMD_METADATA_UNDEF                           = -1, /*!<  Undefined value */

    DP_RMD_METADATA_PROPERTIES_START                = 0U, /*! Start  Range */
    DP_RMD_METADATA_BASE_CONTENT_DATA               = 1U,   /*! Basic Content Data  - DP_RMD_BASE_CONTENT_DATA */
    DP_RMD_METADATA_SYNOPSIS                        = 2U,   /*! Synopsis - String : Min length - 0, Max Length- 255*/
    DP_RMD_METADATA_SHORT_SYNOPSIS                  = 3U,   /*! Short Synopsis - String : Min length - 0, Max Length- 255*/
    DP_RMD_METADATA_LONG_SYNOPSIS                   = 4U,   /*! Long Synopsis - String : Min length - 0, Max Length- 1300 */
    DP_RMD_METADATA_MARKETING_MSG                   = 5U,   /*! Marketing Message - String : Min length - 0, Max Length- 128 */
    DP_RMD_METADATA_BROADCASTER                     = 6U,   /*! Broadcaster - String  */
    DP_RMD_METADATA_SUBTITLE_LANG_LIST              = 7U,   /*! Subtitle Language  - Array of strings */
    DP_RMD_METADATA_KEYWORDS_LIST                   = 8U,   /*! List of Keywords - Array of strings */
    DP_RMD_METADATA_AWARDS_LIST                     = 9U,   /*! List of awards - Array of strings */
    DP_RMD_METADATA_CRITICS_REVIEW_LIST             = 10U,   /*! Critics Review List - Array of strings */
    DP_RMD_METADATA_COPY_PROTECTION                 = 11U,   /*! Copy Protection - DP_RMD_COPY_PROTECTION_TYPE */
    DP_RMD_METADATA_HDCP                            = 12U,   /*! HDCP - uint8_t */
    DP_RMD_METADATA_MACROVISION                     = 13U,   /*! Macrovision - uint8_t */
    DP_RMD_METADATA_AUDIO_LANG_LIST                 = 14U,   /*! Audio Lang Details  - Array of strings*/
    DP_RMD_METADATA_DRM_FLAGS                       = 15U,   /*! DRM Flags For Content - DP_RMD_CONTENT_DRM_FLAGS */
    DP_RMD_METADATA_AUDIO_DECRIPTION                = 16U,   /*! Audio Description Available - uint8_t */
    DP_RMD_METADATA_CREDIT_MEDIALIST                = 17U,   /*! Credit Media List -  */
    DP_RMD_METADATA_SCORE                           = 18U,   /*! Score Details - Integer */
    DP_RMD_METADATA_LOCATOR                         = 19U,   /*! Locator - String */
    DP_RMD_METADATA_CONTENT_ID_EXPIRY               = 20U,   /*! Content Id Expiry - DP_RMD_64BIT_UINT */
    DP_RMD_METADATA_SERIES_ID_EXPIRY                = 21U,   /*! Series Id Expiry - DP_RMD_64BIT_UINT */
    DP_RMD_METADATA_MIXSOURCE                       = 22U,   /*! MixSource - uint8_t */
    DP_RMD_METADATA_MIXCONTENTID                    = 23U,   /*! Mix Content Id - INTEGER */
    DP_RMD_METADATA_CREDITLIST                      = 24U,   /*! Credit List - DP_RMD_CREDIT */
    DP_RMD_METADATA_WEBKEY_INFO_LIST                = 25U,   /*! WebKey Info - DP_RMD_WEBKEY */
    DP_RMD_METADATA_MEDIA_INFO_LIST                 = 26U,   /*! Media Info for Content/Classification/Offer - DP_RMD_MEDIA */
    DP_RMD_METADATA_COLLAPSING_LOCATOR              = 27U,   /*! Collapsing Locator details  - String */
    DP_RMD_METADATA_GENRE_LIST                      = 28U,   /*! Genre details - DP_RMD_CONTENT_GENRE_DETAILS */
    DP_RMD_METADATA_RELATED_MATERIAL_LIST           = 29U,   /*! List of material related to the content/classification - DP_RMD_RELATED_MATERIAL_DETAILS */
    DP_RMD_METADATA_ORDERNUM                        = 30U,   /*! Order number / rank associated with the content.  Only applies when sort is 'seq' - Integer*/
    DP_RMD_METADATA_SUBTITLE_HOH                    = 31U,   /*! Is subtitles for the hard of hearing available for this content  - uint8_t */
    DP_RMD_METADATA_CONTENT_USAGE                   = 32U,   /*! Content usage classification   - DP_RMD_CONTENT_USAGE_TYPE */
    DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY       = 33U,   /*! DP_RMD_CONTENT_INSTANCE_DELIVERY : can be queried based on offerId*/
    DP_RMD_METADATA_BASE_OFFER                      = 34U,   /*! Offer  - DP_RMD_BASE_OFFER */
    DP_RMD_METADATA_OFFER_FECM                      = 35U,   /*! FECM details - BAse64 encoded uint8_t* */
    DP_RMD_METADATA_BASE_CLASSIFICATION             = 36U,   /*! Classification - DP_RMD_BASE_CLASSIFICATION*/
    DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION      = 37U,   /*! Classification description.*/
    DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME    = 38U,   /*! Soft key (RCU coloured button) name */
    DP_RMD_METADATA_CLASSIFICATION_FILTERS          = 39U,   /*! Classification Filter type */
    DP_RMD_METADATA_CLASSIFICATION_MEDIALIST        = 40U,   /*! Classification Media List - Deprecated */
    DP_RMD_METADATA_OFFER_DRM_FLAGS                 = 41U,   /*! DRM Flags For Offer - DP_RMD_OFFER_DRM_FLAGS */
    DP_RMD_METADATA_OFFER_FECM_LENGTH               = 42U,   /*! Offer FECM Length - Unsigned char */
    DP_RMD_METADATA_CONTENT_URI                     = 43U,   /*! Content URI / Download uri for downloaded content */
    DP_RMD_METADATA_CLASSIFICATION_ID               = 44U,   /*! Unique identifier for the locating the classification within the tree */
    DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS  = 45U,   /*! Number of contents in the hierarchy from this classification node */
    DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION = 46U,   /*! Leaf Information */
    DP_RMD_METADATA_CATALOGUE_ID                    = 47U,   /* Catalogue Id  - DP_RMD_CATALOGUE_ID */
    DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE        = 48U,   /* Identifies entry points for the classification schemes  - SystemString*/
    DP_RMD_METADATA_EXTENDED_DESCRIPTION            = 49U,   /* Extended Description - DP_RMD_EXTENDED_DESCRIPTION */
    DP_RMD_METADATA_OFFER_NAME                      = 50U,    /* Name of the Offer - SystemString */
    DP_RMD_METADATA_OFFER_PRIORITY                  = 51U,    /* Relative priority of the offer with respect to others for sorting USHORT */
    DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS     = 52U,    /* List of classification keys associated to the content - Array of Systemstrings */
    DP_RMD_METADATA_CLASSIFICATION_OBJECT           = 53U,    /* Used to retrieve classification object details within base classification - DP_RMD_BASE_CLASSIFICATION */
    DP_RMD_METADATA_ONDEMAND_SERVER_OBJECT          = 54U,
    DP_RMD_METADATA_ONDEMAND_OOB_CONFIG_SERVER      = 55U,
    DP_RMD_METADATA_SERVICE_OBJECT                  = 56U,
    DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME         = 57U,    /*! UBYTE* - VOD Asset Provider Name */
    DP_RMD_METADATA_OFFER_LASTBUY_DATETIME          = 58U,    /*! ULONG - Last date-time when this offer can be purchased */
    DP_RMD_METADATA_CLASSIFICATION_ID_MAP           = 59U,   /*! Vod classification ID mapping*/
    DP_RMD_METADATA_CLASSIFICATION_NODE             = 60U,   /*! Classification node properties like node ID and node path */
    DP_RMD_METADATA_SERIES_SEASON_LOCATOR           = 61U,   /*! content locator for season of a series.. */
    DP_RMD_METADATA_SERIES_SEASON_EPISODE_LOCATOR   = 62U,   /*! Content locator for episode of a season */
    /* 4K IPMC added: Start */
    DP_RMD_METADATA_OFFER_ID_LIST                   = 63U,    /*! ULONG - Offer Id */
    DP_RMD_METADATA_LINEAR_OFFER                    = 64U,    /*! Offer  - DP_RMD_METADATA_LINEAR_OFFER */
    DP_RMD_METADATA_LINEAR_OFFER_FECM               = 65U,    /*! FECM details - BAse64 encoded uint8_t* */
    /* 4K IPMC added: End */


    /* DVR Properties Start */
    DP_RMD_METADATA_OBJECT_ID                      = 1001U,    /* UBYTE* - Object Id */
    DP_RMD_METADATA_PDL_ASSET_ID                   = 1002U,    /* SYSTEMLOCATOR - PDL Asset Id */
    DP_RMD_METADATA_PDL_CATALOGUE_ID               = 1003U,    /* SYSTEMLOCATOR - PDL Catalogue Id */
    DP_RMD_METADATA_PDL_GROUP_ID                   = 1004U,    /* SYSTEMLOCATOR - Group Id */
    DP_RMD_METADATA_PROGRAM_ID                     = 1005U,    /* SYSTEMLOCATOR -   Unique identifier of the programme event reference */
    DP_RMD_METADATA_CHANNEL_NUMBER                 = 1006U,    /* ULONG - channel number */
    DP_RMD_METADATA_CHANNEL_NAME                   = 1007U,    /* UBYTE* - channel name */
    DP_RMD_METADATA_RECORDED_START_DATE_TIME       = 1008U,    /* ULONG - Actual recording start time (Seconds)*/
    DP_RMD_METADATA_CONTENT_STATUS                 = 1009U,    /* DP_RMD_CONTENT_STATUS - Content Status */
    DP_RMD_METADATA_BOOKING_TYPE                   = 1010U,    /* DP_RMD_BOOKING_DETAILS - booking details */
    DP_RMD_METADATA_RECORD_STATUS                  = 1011U,    /* DP_RMD_RECORD_DETAILS -  Record Status */
    DP_RMD_METADATA_BOOKING_TIME                   = 1012U,    /* ULONG -     The time the recording/reminder was booked (Seconds)*/
    DP_RMD_METADATA_RECORD_SIZE                    = 1013U,    /* unsigned long long -  recorded content size in bytes */
    DP_RMD_METADATA_RECORDED_DURATION              = 1014U,    /* ULONG - actual recorded duration */
    DP_RMD_METADATA_LAST_PLAYBACK_POSITION         = 1015U,    /* unsigned long long - Offset within file reached during last playback */
    DP_RMD_METADATA_RECORD_EXCEPTION_CODE          = 1016U,    /* ULONG -    The exception code associated with a failed recording
                                                                 * It will be in accordance with the XRECORD_REASON as defined in x37_common.h
                                                                 */
    DP_RMD_METADATA_REMINDER_STATUS                = 1017U,    /* DP_RMD_REMINDER_STATE - Reminder state of an event  */
    DP_RMD_METADATA_DISK_QUOTA_NAME                = 1018U,    /* UBYTE* -     The name of the disk quota that the recording is assigned to */
    DP_RMD_METADATA_RESTRICTED_FLAG                = 1019U,    /* bool - specifies whether update obeject(meaning properties updation from client) is supported or not */
    DP_RMD_METADATA_PLAYING_FLAG                   = 1020U,    /* bool - is the recorded content playing */
    DP_RMD_METADATA_KEEP_FLAG                      = 1021U,    /* bool - keep flag */
    DP_RMD_METADATA_LOCKED_FLAG                    = 1022U,    /* bool - locked flag */
    DP_RMD_METADATA_VIEWED_FLAG                    = 1023U,    /* bool - Flag denoting whether the event has been viewed  */
    DP_RMD_METADATA_DOWNLOAD_STATUS                = 1024U,    /* DP_RMD_DOWNLOAD_STATUS - Download status */
    DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS      = 1025U,    /* bool - Flag denoting that the playback is available on PDL */
    DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE        = 1026U,    /* ULONG -    The exception code associated with a failed download
                                                                 * It will be in accordance with the XRECORD_REASON as defined in x37_common.h
                                                                 */
    DP_RMD_METADATA_PURCHASE_INFO                  = 1027U,    /* DP_RMD_PURCHASE_INFO_DETAILS - Purchase Details  */
    DP_RMD_METADATA_DISK_ESTIMATED_SIZE            = 1028U,    /* ULONG - Disk Size  */
    DP_RMD_METADATA_IS_FULLY_VIEWED                = 1029U,    /* bool -Flag to denote whether the recorded content is fully viewed */
    DP_RMD_METADATA_SIGNUP_CRID_INFO               = 1030U,    /* System String - Crid Information  */
    DP_RMD_METADATA_OPPV_OPCODE                    = 1031U,    /* System String - OPPV code  */
    DP_RMD_METADATA_SERVICE_TYPE                   = 1032U,    /* type of service DP_RMD_SERVICE_TYPE */
    DP_RMD_METADATA_PDL_CONTENT_TYPE               = 1033U,    /* DP_RMD_PDL_CONTENT_TYPE - PDL Content Type */
    DP_RMD_METADATA_SERIES_ID                      = 1034U,    /* ULONG - Series ID */
    DP_RMD_METADATA_FRIENDLY_NAME                  = 1035U,    /* UBYTE* - Friendly Name for Indentifing Server */
    DP_RMD_METADATA_OFFER_ID                       = 1036U,    /* DP_RMD_OFFER_ID - Offer Id */
    DP_RMD_METADATA_IS_HEP_PURCHASED               = 1037U,    /* DP_RMD_IS_HEP_PURCHASED - Is Event is Hep Purchased */
    DP_RMD_METADATA_REPORTED_VIEWED                = 1038U,    /* DP_RMD_REPORTED_VIEWED - content viewing is repoted */

    DP_RMD_METADATA_PROPERTIES_LAST_VALUE          = 65535U   /*! Last Value */
}DP_RMD_METADATA_PROPERTIES;

/*!
 *   Type of Booking
 */
typedef enum _DP_RMD_BOOKING_TYPE_
{
    DP_RMD_BOOKING_TYPE_UNDEF,                 /*!< @brief Undefined booking type */

    DP_RMD_BOOKING_TYPE_REMINDER,              /*!< @brief Booked For Reminder */
    DP_RMD_BOOKING_TYPE_RECORD,                /*!< @brief Booked For Recording */
    DP_RMD_BOOKING_TYPE_SOFTWARE_DOWNLOAD,     /*!< @brief Booked For Software Download */
    DP_RMD_BOOKING_TYPE_DOWNLOAD,              /*!< @brief Booked For PDL download */

    DP_RMD_BOOKING_TYPE_LAST                   /*!< @brief Last Value Of Booking type */
} DP_RMD_BOOKING_TYPE;

/*!
 *   Base Type
 */
typedef enum _DP_RMD_BASE_TYPE_
{
    DP_RMD_BASE_TYPE_UNDEF,                /*!< @brief Undefined BASE TYPE */
    DP_RMD_BASE_TYPE_TIMER,                /*!< @brief Time based */
    DP_RMD_BASE_TYPE_EPG,                  /*!< @brief Event based */
    DP_RMD_BASE_TYPE_DOWNLOAD,             /*!< @brief Download */
    DP_RMD_BASE_TYPE_AUTOTUNE,             /*!< @brief Autotune */

    DP_RMD_BASE_TYPE_LAST                  /*!< @brief Last value of record status */
} DP_RMD_BASE_TYPE;

/*!
 *   Booking Source
 */
typedef enum _DP_RMD_BOOKING_SOURCE_
{
    DP_RMD_BOOKING_SOURCE_UNDEF,               /*!< @brief Undefined Booking Source */

    DP_RMD_BOOKING_SOURCE_USER,                /*!< @brief Booked By User */
    DP_RMD_BOOKING_SOURCE_REMOTE,              /*!< @brief Booked Remotely */
    DP_RMD_BOOKING_SOURCE_BOOKABLE_PROMO,       /*!< @brief Promo booking */
    DP_RMD_BOOKING_SOURCE_PUSH_SIGNUP,         /*!< @brief Push */
    DP_RMD_BOOKING_SOURCE_SERIES_SIGNUP,       /*!< @brief Series */
    DP_RMD_BOOKING_SOURCE_TIME_BASED_SIGNUP,   /*!< @brief Time Based */
    DP_RMD_BOOKING_SOURCE_DYNAMIC,             /*!< @brief Dynamic */

    DP_RMD_BOOKING_SOURCE_LAST                  /*!< @brief Last value of Booking Source */
} DP_RMD_BOOKING_SOURCE;

/*!
 *   Status of the recording
 */
typedef enum _DP_RMD_RECORD_STATUS_
{
    DP_RMD_RECORD_STATUS_UNDEF,                /*!< @brief Undefined record status */

    DP_RMD_RECORD_STATUS_BOOKED,               /*!< @brief Booked For Recording */
    DP_RMD_RECORD_STATUS_STARTING,             /*!< @brief Starting Record Process */
    DP_RMD_RECORD_STATUS_RECORDING,            /*!< @brief Currently recording */
    DP_RMD_RECORD_STATUS_STOPPING,             /*!< @brief Stopping Record Process */
    DP_RMD_RECORD_STATUS_FINISHED,             /*!< @brief Finished Recording */
    DP_RMD_RECORD_STATUS_SUSPENDED,            /*!< @brief Temporarily Suspended */
    DP_RMD_RECORD_STATUS_FAILED,               /*!< @brief Recording Failed */

    DP_RMD_RECORD_STATUS_LAST                  /*!< @brief Last value of record status */
} DP_RMD_RECORD_STATUS;

/*!
 *  Status of the content in the recording
 */
typedef enum _DP_RMD_CONTENT_STATUS_
{
    DP_RMD_CONTENT_STATUS_UNDEF,               /*!< @brief Undefined content status*/

    DP_RMD_CONTENT_STATUS_NO_CONTENT,          /*!< @brief No content available */
    DP_RMD_CONTENT_STATUS_PARTIAL,             /*!< @brief Only part of conmtent is available */
    DP_RMD_CONTENT_STATUS_ALL,                 /*!< @brief All content so far is available */
    DP_RMD_CONTENT_STATUS_CORRUPTED,           /*!< @brief Content is corrupted and cannot be accessed */

    DP_RMD_CONTENT_STATUS_LAST                 /*!< @brief Last content status */
} DP_RMD_CONTENT_STATUS;

/*!   Request response type
 * Retrieval type to be set for every request made
 */
typedef enum _DP_RMD_RETRIEVAL_TYPE_
{
    DP_RMD_RETRIEVAL_TYPE_UNDEF                      = -1,  /*!<  Undefined value */
    DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL      = 0U,  /*!<  Classification detail request/response type */
    DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY   = 1U,  /*!<  Classification hierarchy request/response type */
    DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL             = 2U,  /*!<  Content detail request/response type */
    DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY           = 3U,  /*!<  Content delivery request/response type */
    DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER              = 4U,  /*!<  Content group member request/response type */
    DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST         = 5U,  /*!<  Content next group member request/response type */
    DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID               = 6U,  /*!<  Content next group member request/response type */
    DP_RMD_RETRIEVAL_TYPE_CONTENT_LIST               = 7U,  /*!<  Content List for Other Identifier */
    DP_RMD_RETRIEVAL_TYPE_SERVICE_LIST               = 8U,  /*!<  Service list for channel logo */
    DP_RMD_RETRIEVAL_TYPE_OOB_TUNNEL                 = 9U,
    DP_RMD_RETRIEVAL_TYPE_LAST                       = 64U  /*!<  Last value */
} DP_RMD_RETRIEVAL_TYPE;

/* Set type indicates whether to set or reset the values
 * Used for configuring / reconfiguring the filter params
 */
typedef enum _DP_RMD_SET_TYPE_
{
    DP_RMD_SET_TYPE_UNDEF       = -1,    /*!<  Undefined value                           */
    DP_RMD_SET_TYPE_SET         = 0U,    /*! Flag to identify to SET the FILTER/SORT Params       */
    DP_RMD_SET_TYPE_CLEAR       = 1U,    /*! Flag to identify to CLEAR the FILTER/SORT Params     */
    DP_RMD_SET_TYPE_LAST_VALUE  = 4U     /*!<  Last value                             */
} DP_RMD_SET_TYPE;



/* List of enumerations to be set for every request made
 *  Based on the filter type mentioned the data is retrieved from the server
 *  This filter types are for the metdata properties
*/
typedef enum _DP_RMD_FILTER_TYPE_
{
    DP_RMD_FILTER_TYPE_UNDEF                = -1, /*!<  Undefined value                                                         */
    DP_RMD_FILTER_TYPE_CONTENT_ID           = 0U, /*! Deprecated - Content or content instance for which to retrieve the associated offers / content details            */
    DP_RMD_FILTER_TYPE_CONTENT_INSTANCE_ID  = 1U, /*! Deprecated - Content ID to retrieve the detail for                                              */
    DP_RMD_FILTER_TYPE_OFFER_ID             = 2U, /*! Offer ID to request properties for                                              */
    DP_RMD_FILTER_TYPE_GROUP_ID             = 3U, /*! Deprecated - Null Terminated String - Content group ID to retrieve the members for                                       */
    DP_RMD_FILTER_TYPE_LANGUAGE             = 4U, /*! ISO-639-2 3 letters language code - classification detail                                */
    DP_RMD_FILTER_TYPE_CURRENCY             = 5U, /*! The currency for which to return the price - content offer                                  */
    DP_RMD_FILTER_TYPE_CA_SYSTEMID          = 6U, /*! Identifies the CA system to return the offers for -content offer                            */
    DP_RMD_FILTER_TYPE_CLASSIFICATION_ID    = 7U, /*! Unique Classification identifier - Systemlocator */
    DP_RMD_FILTER_TYPE_SKIP_INDEX           = 8U, /*! Number of Contents / Offers to skip from the located content.- Offer                        */
    DP_RMD_FILTER_TYPE_COUNT                = 9U, /*! Number of offers / Contents to return                                           */
    DP_RMD_FILTER_TYPE_LOCATOR              = 10U,/*! Returns services (and events within the window) from this Service locator.                     */
    DP_RMD_FILTER_TYPE_ADULT_FLAG           = 11U,/*! Filter classification / content based on their adult flag - (content list) classification Hierarchy        */
    DP_RMD_FILTER_TYPE_PARENTALRATING       = 12U,/*! Filter classification / content based on their parental rating - (content list) classification Hierarchy      */
    DP_RMD_FILTER_TYPE_CATALOGUE_ID         = 13U,/*! Catalogue identifier - Classification detail / hierarchy                                 */
    DP_RMD_FILTER_TYPE_EXPAND_LEVELS        = 14U,/*! Number of level to expand the tree of classifications in the hierarchy                         */
    DP_RMD_FILTER_TYPE_PROFILE_ID           = 15U,/*! Unique identifier for a customer's user profile */
    DP_RMD_FILTER_TYPE_REGION_ID            = 16U,/*! Unique identifier Region ID - System String */
    DP_RMD_FILTER_TYPE_CLASSIFICATION_KEY   = 17U,/*! Classification key  to retrieve the detail for - Classification detail */
    DP_RMD_FILTER_TYPE_VERSION              = 18U,/*! STB's software version */
    DP_RMD_FILTER_TYPE_OTHER_IDENTIFIER     = 19U,/*! Null Terminated String: Format content_id~instance_id  */
    DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER   = 20U,/*!  Null Terminated String: Format content_id~instance_id */
    DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE  = 21U,/*!  Classification Type - Integer value */
    DP_RMD_FILTER_TYPE_IS_PURCHASABLE       = 22U,/*!  To retrieve all Purchasable assets */ /* ULive01469255 */
    DP_RMD_FILTER_TYPE_LOCATION_ID          = 23U,/*!  Location Id */
    DP_RMD_FILTER_TYPE_METADATA_ORIGIN      = 24U, /*!   */
    DP_RMD_FILTER_TYPE_LAST_VALUE           = 64U /*!<  Last value                                                           */
}DP_RMD_FILTER_TYPE;


typedef enum _DP_RMD_METADATA_ORIGIN_
{
    DP_RMD_METADATA_ORIGIN_CACHED_PERSONALIZED = 1, /*Fetch from cached copy of Personalized recommendations*/
}DP_RMD_METADATA_ORIGIN;


/*!   Error Ids as found in response
 * The error ID is notified in response callback
 *    NOTE: Values defined based on head-end spec,
 *    Any change / additions to be cross verified with Specficication
 */
typedef enum _DP_RMD_ERROR_ID_
{
    /* For MRDVR, the UPNP error codes are in the range of
     * (-100) to (-911) as defined in upnp.h
     */

    /* CMDC Response Error Codes */
    DP_RMD_ERROR_ID_UNDEF                         = -1,    /*!<  Undefined ERROR_ID */
    DP_RMD_ERROR_ID_GENERAL                       = 0U,    /*!<  an unknown and unrecoverable error occurred                    */
    DP_RMD_ERROR_ID_BAD_REQUEST                   = 1U,    /*!<  the request contained incorrect or missing mandatory parameters.     */
    DP_RMD_ERROR_ID_DATA_COMMS_ERROR              = 2U,    /*!<  an error occurred when tried to communicate with external systems.      */
    DP_RMD_ERROR_ID_DATA_UNAVAILABLE              = 3U,    /*!<  the request was for an unknown resource.                    */
    DP_RMD_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR   = 4U,    /*!<  The request failed to be executed on the PENG.                 */
    /*PPS Response Error Codes */
    DP_RMD_ERROR_ID_PPSC_INTERNAL_ERROR = 5U,
    DP_RMD_ERROR_ID_PPS_COMMUNICATION_ERROR = 6U,
    DP_RMD_ERROR_ID_PPS_INTERNAL_SERVER_ERROR = 7U,
    DP_RMD_ERROR_ID_PPS_SERVER_NOT_IMPLEMENTED = 8U,
    DP_RMD_ERROR_ID_PPS_SERVICE_UNAVAILABLE = 9U,
    DP_RMD_ERROR_ID_PPS_BAD_REQUEST = 10U,
    DP_RMD_ERROR_ID_PPS_NOT_AUTHORIZED = 11U,
    DP_RMD_ERROR_ID_PPS_RESOURCE_DOES_NOT_EXIST = 12U,
    DP_RMD_ERROR_ID_PPS_INVALID_ACCEPT_HEADER = 13U,
    DP_RMD_ERROR_ID_PPS_TRANSACTION_TIMEOUT = 14U,
    DP_RMD_ERROR_ID_PPS_MISSING_METADATA = 15U,
    DP_RMD_ERROR_ID_PPS_UNKNOWN = 16U,

    /* For MRDVR, the UPNP SOAP error codes are in the range of
     * (401) to (501) as defined in upnp.h
     */

    DP_RMD_ERROR_ID_LAST                          = 65535U /*!<  Last value                                         */
}DP_RMD_ERROR_ID;


/*!
 *  The error source as defined in head-end spec
 *  The error source notification are part of response callback
 */
typedef enum _DP_RMD_ERROR_SOURCE_
{
    DP_RMD_ERROR_SOURCE_UNDEF         = -1, /*!<  Undefined value                                    */
    DP_RMD_ERROR_SOURCE_CDMC          = 0U, /*!<  Indicates the source of the failure is either internal to CMDC.      */
    DP_RMD_ERROR_SOURCE_TWC           = 1U, /*!<  Indicates the source of the failure is the Two Way Catalogue.     */
    DP_RMD_ERROR_SOURCE_P_ENGINE      = 2U, /*!<  Indicates the source of the failure is the promotions engine.     */
    DP_RMD_ERROR_SOURCE_R_ENGINE      = 3U, /*!<  Indicates the source of the failure is the recommendations engine.   */
    DP_RMD_ERROR_SOURCE_TRAXIS_WEB    = 4U, /*!<  Indicates the source of the failure is Traxis.Web.                */
    DP_RMD_ERROR_SOURCE_HOME_NETWORK  = 5U, /*!<  Indicates the source of the failure is Home Network Server */
    DP_RMD_ERROR_SOURCE_LAST          = 32U /*!<  Last value                                      */
} DP_RMD_ERROR_SOURCE;


/*!
  *   Audio type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change  / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_AUDIO_TYPE_
{
    DP_RMD_AUDIO_TYPE_UNDEF              = 0U,    /*!<  Undefined value                  */
    DP_RMD_AUDIO_TYPE_NO_SOUND           = 0x1U,  /*!<  Indicates audio has No sound        */
    DP_RMD_AUDIO_TYPE_MONO               = 0x2U,  /*!<  Indicates audio type is Mono        */
    DP_RMD_AUDIO_TYPE_STEREO             = 0x4U,  /*!<  Indicates audio type is Stereo         */
    DP_RMD_AUDIO_TYPE_SURROUND           = 0x8U,  /*!<  Indicates audio type is Surround       */
    DP_RMD_AUDIO_TYPE_DOLBY_DIGITAL      = 0x10U, /*!<  Indicates audio type is Dolby digital     */
    DP_RMD_AUDIO_TYPE_DOLBY_PROLOGIC     = 0x20U, /*!<  Indicates audio type is Prologic       */
    DP_RMD_AUDIO_TYPE_MOVIE_THEATRE      = 0x40U, /*!<  Indicates audio type is Movie theatre  */
    DP_RMD_AUDIO_TYPE_DOLBY_DIGITAL_PLUS = 0x80U, /*!<  Indicates audio type is Dolby digital Plus  */
    DP_RMD_AUDIO_TYPE_LAST_VALUE         = 0xFFU  /*!<  Last value                            */
} DP_RMD_AUDIO_TYPE;


/*!
 * Aspect Ratio - of the content
 * The Values are as defined in head-end spec
 * NOTE: Any change / additions in values has to be
 * cross verified with headend spec
 */
typedef enum _DP_RMD_ASPECT_RATIO_
{
    DP_RMD_ASPECT_RATIO_UNDEF         = 0U,    /*!<  Undefined value      */
    DP_RMD_ASPECT_RATIO_4_3           = 0x1U,  /*! Aspect ratio 4:3       */
    DP_RMD_ASPECT_RATIO_16_9          = 0x2U,  /*!Aspect ratio 16:9       */
    DP_RMD_ASPECT_RATIO_LAST_VALUE    = 32U    /*!<  Last value        */
} DP_RMD_ASPECT_RATIO;


/*!
  *   Video format - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CONTENT_VIDEO_FORMAT_
{
    DP_RMD_CONTENT_VIDEO_FORMAT_UNDEF           = 0U,   /*!<  Undefined value       */
    DP_RMD_CONTENT_VIDEO_FORMAT_SD              = 0x1U, /*! Video format SD         */
    DP_RMD_CONTENT_VIDEO_FORMAT_HD              = 0x2U, /*! Video format HD         */
    DP_RMD_CONTENT_VIDEO_FORMAT_3D              = 0x4U, /*! Video format 3D         */
    DP_RMD_CONTENT_VIDEO_FORMAT_UHD_4K          = 0x8U, /*! Video format UHD 4K     */
    DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10       = 0x10U,/*! Video format UHD HDR10  */
    DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS  = 0x20U,/*! Video format UHD HDR10+ */
    DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HLG         = 0x40U,/*! Video format UHD HLG    */
    DP_RMD_CONTENT_VIDEO_FORMAT_LAST_VALUE      = 0xFFU /*!<  Last value            */
} DP_RMD_CONTENT_VIDEO_FORMAT;


/*!
  *   Type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
*/
typedef enum _DP_RMD_CONTENT_TYPE_
{
    DP_RMD_CONTENT_TYPE_UNDEF               = 0U, /*!<  Undefined value                  */
    DP_RMD_CONTENT_TYPE_INSTANCE            = 1U, /*!<  Content type is Instance            */
    DP_RMD_CONTENT_TYPE_GROUP               = 2U, /*!<  Content type is Group            */
    DP_RMD_CONTENT_TYPE_COLLAPSED_INSTANCE  = 3U, /*!<  Content type is Collapsed instance     */
    DP_RMD_CONTENT_TYPE_LAST_VALUE          = 64U /*!<  Last value                    */
} DP_RMD_CONTENT_TYPE;


/*!
  *   Source - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CONTENT_SOURCE_TYPE_
{
    DP_RMD_CONTENT_SOURCE_TYPE_UNDEF     = 0x0U,  /*!<  Undefined value            */
    DP_RMD_CONTENT_SOURCE_TYPE_VOD       = 0x1U,  /*!<  Content source is VOD      */
    DP_RMD_CONTENT_SOURCE_TYPE_LTV       = 0x2U,  /*!<  Content source is Local TV    */
    DP_RMD_CONTENT_SOURCE_TYPE_WIDGET    = 0x4U,  /*!<  Content source is Wideget  */
    DP_RMD_CONTENT_SOURCE_TYPE_PDL       = 0x8U,  /*!<  Content source is PDL      */
    DP_RMD_CONTENT_SOURCE_TYPE_XPUSH     = 0x10U, /*!<  Content source is XPUSH       */
    DP_RMD_CONTENT_SOURCE_TYPE_PVR       = 0x20U, /*!<  Content source is User Recorded       */
    DP_RMD_CONTENT_SOURCE_TYPE_HN        = 0x40U, /*!<  Content source is HN       */
    DP_RMD_CONTENT_SOURCE_TYPE_GROUP     = 0x80U, /*!<  Content source is Group       */

    DP_RMD_CONTENT_SOURCE_TYPE_LASTVALUE = 0x100U /*!<  Last value              */
} DP_RMD_CONTENT_SOURCE;


/*!
  *   Group Type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CONTENT_GROUP_TYPE_
{
    DP_RMD_CONTENT_GROUP_TYPE_UNDEF      = 0x0U, /*!<  Undefined value                           */
    DP_RMD_CONTENT_GROUP_PUSH            = 0x1U, /*!<  Indicates this content belongs to group Show          */
    DP_RMD_CONTENT_GROUP_SERIES          = 0x2U, /*!<  Indicates this content belongs to a Series         */
    DP_RMD_CONTENT_GROUP_PRESENTATION    = 0x4U, /*!<  Indicates this content belongs to a group Presentaion    */
    DP_RMD_CONTENT_GROUP_SHOW            = 0x8U, /*!<  Indicates this content belongs to a Push           */
    DP_RMD_CONTENT_GROUP_TYPE_LAST_VALUE = 0xFFFFFFFFU /*!<  Last value                             */
} DP_RMD_CONTENT_GROUP_TYPE;


/*!
  *   Copy protection type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_COPY_PROTECTION_TYPE_
{
    DP_RMD_COPY_PROTECTION_TYPE_UNDEF          = 0U, /*!<  Undefined value   */
    DP_RMD_COPY_PROTECTION_TYPE_COPY_FREELY    = 1U, /*! COPY FREELY      */
    DP_RMD_COPY_PROTECTION_TYPE_COPY_NO_MORE   = 2U, /*! COPY NO MORE  */
    DP_RMD_COPY_PROTECTION_TYPE_COPY_ONCE      = 3U, /*! COPY ONCE     */
    DP_RMD_COPY_PROTECTION_TYPE_COPY_NEVER     = 4U, /*! COPY NEVER       */
    DP_RMD_COPY_PROTECTION_TYPE_LAST_VALUE     = 32U /*!<  Last value     */
} DP_RMD_COPY_PROTECTION_TYPE;


/*!
  *   Media type - content/credit/classification/offer
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_MEDIA_TYPE_
{
    DP_RMD_MEDIA_TYPE_UNDEF           = 0U, /*!<  Undefined value      */
    DP_RMD_MEDIA_TYPE_POSTER          = 1U, /*!<  Poster image type    */
    DP_RMD_MEDIA_TYPE_TRAILER         = 2U, /*!<  Trailer type         */
    DP_RMD_MEDIA_TYPE_BOX_COVER       = 3U, /*!<  Box Cover type       */
    DP_RMD_MEDIA_TYPE_CHANNEL_LOGO    = 3U, /*!<  Box Cover/Channel Logo are same. we are using channel logo
                                              *    just for readability purpose */
    DP_RMD_MEDIA_TYPE_THUMBNAIL       = 4U, /*!<  Thumbnail type       */
    DP_RMD_MEDIA_TYPE_BARKER_CHANNEL  = 5U, /*!<  Barker channel       */
    DP_RMD_MEDIA_TYPE_HELP_VIDEO      = 6U, /*!<  Help Video           */
    DP_RMD_MEDIA_TYPE_THEATRE         = 7U, /*!<  Theatre logo         */
    DP_RMD_MEDIA_TYPE_LAST            = 64U /*!<  Last value           */
} DP_RMD_MEDIA_TYPE;


/*!
  *   delivery type - for content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CONTENT_DELIVERY_TYPE_
{
    DP_RMD_CONTENT_DELIVERY_TYPE_UNDEF         = 0U,    /*!<  Undefined value         */
    DP_RMD_CONTENT_DELIVERY_TYPE_DVB           = 1U,    /*! Delivery Type : DVB       */
    DP_RMD_CONTENT_DELIVERY_TYPE_NDSABR        = 2U,    /*! Delivery Type : NDSABR       */
    DP_RMD_CONTENT_DELIVERY_TYPE_PDL           = 3U,    /*! Delivery Type : PDL       */
    DP_RMD_CONTENT_DELIVERY_TYPE_VODRTSP       = 4U,    /*! Delivery Type : VODRTSP   */
    DP_RMD_CONTENT_DELIVERY_TYPE_HOME_NETWORK  = 5U,    /*! Delivery Type : Home Network   */
    DP_RMD_CONTENT_DELIVERY_TYPE_SMOOTHABR     = 6U,    /*! Delivery Type : SMOOTHABR       */
    DP_RMD_CONTENT_DELIVERY_TYPE_HLSABR        = 7U,    /*! Delivery Type : HLSABR       */
    DP_RMD_CONTENT_DELIVERY_TYPE_LAST_VALUE    = 32U    /*!<  Last value           */
} DP_RMD_CONTENT_DELIVERY_TYPE;


/*!
  *   Credit type
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CREDIT_TYPE_
{
    DP_RMD_CREDIT_TYPE_UNDEF                 = 0U,  /*!<  Undefined value                  */
    DP_RMD_CREDIT_TYPE_ACTOR                 = 1U,  /*!<  Indicates Credits type is Actor        */
    DP_RMD_CREDIT_TYPE_DIRECTOR              = 2U,  /*!<  Indicates Credits type is Director     */
    DP_RMD_CREDIT_TYPE_PRODUCER              = 3U,  /*!<  Indicates Credits type is producer        */
    DP_RMD_CREDIT_TYPE_WRITER                = 4U,  /*!<  Indicates Credits type is writer     */
    DP_RMD_CREDIT_TYPE_MUSIC_GROUP           = 5U,  /*!<  Indicates Credits type is music group        */
    DP_RMD_CREDIT_TYPE_EDITOR_IN_CHIEF       = 6U,  /*!<  Indicates Credits type is editor in chief     */
    DP_RMD_CREDIT_TYPE_CINEMATOGRAPHY        = 7U,  /*!<  Indicates Credits type is cinematography        */
    DP_RMD_CREDIT_TYPE_SCREENPLAY            = 8U,  /*!<  Indicates Credits type is screenplay     */
    DP_RMD_CREDIT_TYPE_PRODUCTION_COMPANY    = 9U,  /*!<  Indicates Credits type is production company        */
    DP_RMD_CREDIT_TYPE_ASSISTANT_DIRECTOR    = 10U, /*!<  Indicates Credits type is assistant director     */
    DP_RMD_CREDIT_TYPE_GUEST                 = 11U, /*!<  Indicates Credits type is guest        */
    DP_RMD_CREDIT_TYPE_LAST                  = 64U  /*!<  Last value                    */
} DP_RMD_CREDIT_TYPE;


/*!
  *   Content Usage Type
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CONTENT_USAGE_TYPE_
{
    DP_RMD_CONTENT_USAGE_TYPE_UNDEF         = 0U, /*!<  Undefined value      */
    DP_RMD_CONTENT_USAGE_TYPE_TRAILER       = 1U, /*!<  Trailer           */
    DP_RMD_CONTENT_USAGE_TYPE_MAIN_FEATURE  = 2U, /*!<  Main Feature      */
    DP_RMD_CONTENT_USAGE_TYPE_LAST          = 32U /*!<  Last value        */
} DP_RMD_CONTENT_USAGE_TYPE;


/*!
  *   Parental Rating Schemes
  */
typedef enum _DP_RMD_PARENTAL_RATING_SCHEME_
{
   DP_RMD_PARENTAL_RATING_SCHEME_UNDEF     = 0U, /*!<  Undefined value         */

   DP_RMD_PARENTAL_RATING_SCHEME_DVB       = 1U, /*!< @brief parental rating scheme dvb */
   DP_RMD_PARENTAL_RATING_SCHEME_MPAA      = 2U, /*!< @brief parental rating scheme mpaa */
   DP_RMD_PARENTAL_RATING_SCHEME_USTV      = 3U, /*!< @brief parental rating scheme ustv */
   DP_RMD_PARENTAL_RATING_SCHEME_OFRB      = 4U, /*!< @brief parental rating scheme ofrb */
   DP_RMD_PARENTAL_RATING_SCHEME_CSTV      = 5U, /*!< @brief parental rating scheme cstv */
   DP_RMD_PARENTAL_RATING_SCHEME_FCTV      = 6U, /*!< @brief parental rating scheme fctv */
   DP_RMD_PARENTAL_RATING_SCHEME_RQC       = 7U, /*!< @brief parental rating scheme rqc */
   DP_RMD_PARENTAL_RATING_SCHEME_CUSTOM    = 8U, /*!< @brief parental rating scheme custom */
   DP_RMD_PARENTAL_RATING_SCHEME_XSI       = 9U, /*!< @brief parental rating scheme xsi */
   DP_RMD_PARENTAL_RATING_SCHEME_CCNR      = 10U, /*!< @brief parental rating scheme ccnr */

   DP_RMD_PARENTAL_RATING_SCHEME_LAST     = 32U /*!<  Last value           */
} DP_RMD_PARENTAL_RATING_SCHEME;

/*!
  *   Material Classification Values
  */
typedef enum _DP_RMD_MATERIAL_CLASSIFICATION_TYPE_
{
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_UNDEF                      = 0U, /*!<  Undefined value      */

    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_TRAILER                    = 1U, /*!< Material classification type trailer    */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD                = 2U, /*!< Material classification type Linked Pvod */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD             = 3U, /*!< Material classification type Alternate Pvod */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_HELP_VIDEO                 = 4U, /*!< Material classification type Help Video    */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_MARKETING_VIDEO_VIAPLAY    = 5U, /*!< Material classification type marketing Video viaplay   */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_MARKETING_VIDEO_VIASTORE   = 6U, /*!< Material classification type marketing Video viastore    */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_RESTART_TV                 = 7U, /*!< Material classification type restart tv    */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_CATCHUP_TV                 = 8U, /*!< Material classification type catchup tv    */

    DP_RMD_MATERIAL_CLASSIFICATION_TYPE_LAST                       = 64U /*!<  Last value        */

} DP_RMD_MATERIAL_CLASSIFICATION_TYPE;

/*!
  *   Material Content Type
  */
typedef enum _DP_RMD_MATERIAL_CONTENT_TYPE_
{
    DP_RMD_MEDIA_CONTENT_TYPE_UNDEF        = 0U, /*!<  Undefined value      */

    DP_RMD_MEDIA_CONTENT_TYPE_SELECTABLE   = 1U, /*!< Selectable content Type */
    DP_RMD_MEDIA_CONTENT_TYPE_SUPPORTING   = 2U, /*!< Supporting Content type */

    DP_RMD_MEDIA_CONTENT_TYPE_LAST         = 64U /*!<  Last value        */
} DP_RMD_MATERIAL_CONTENT_TYPE;


/*!
  *   PDL Content Type
  */
typedef enum _DP_RMD_PDL_CONTENT_TYPE_
{
    DP_RMD_PDL_CONTENT_TYPE_UNDEF              = 0U, /*!<  Undefined value      */

    DP_RMD_PDL_CONTENT_TYPE_REGULAR_VIDEO      = 1U, /*!< Regular video content Type */
    DP_RMD_PDL_CONTENT_TYPE_HELP_VIDEO         = 2U, /*!< Help Video Content type */
    DP_RMD_PDL_CONTENT_TYPE_MARKETING_VIDEO    = 3U, /*!< Marketing video content Type */
    DP_RMD_PDL_CONTENT_TYPE_TRAILER_VIDEO      = 4U, /*!< Trailer video Content type */

    DP_RMD_PDL_CONTENT_TYPE_LAST               = 64U /*!<  Last value        */
} DP_RMD_PDL_CONTENT_TYPE;

/*!
  *   Type of classification
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _DP_RMD_CLASSIFICATION_TYPE_
{
    DP_RMD_CLASSIFCATION_TYPE_UNDEF                        = 0U, /*!<  Undefined value                     */
    DP_RMD_CLASSIFCATION_TYPE_GENRE                        = 1U, /*!<  Classification based on Genre             */
    DP_RMD_CLASSIFCATION_TYPE_CONTENT_TYPE                 = 2U, /*! Classification based on   Content type         */
    DP_RMD_CLASSIFCATION_TYPE_CREDITS                      = 3U, /*! Classification based on   Credits           */
    DP_RMD_CLASSIFCATION_TYPE_RANKING                      = 4U, /*! Classification based on   Rankings          */
    DP_RMD_CLASSIFCATION_TYPE_PARENTAL_RATING              = 5U, /*! Classification based on   Parental Rating      */
    DP_RMD_CLASSIFCATION_TYPE_LABEL                        = 6U, /*! Classification based on  Label              */
    DP_RMD_CLASSIFCATION_TYPE_AZ                           = 7U, /*! Classification based on     AZ                  */
    DP_RMD_CLASSIFCATION_TYPE_MEDIA                        = 8U, /*! Classification based on     Media               */
    DP_RMD_CLASSIFCATION_TYPE_RANK                         = 9U, /*! Classification based on Rank                */
    DP_RMD_CLASSIFCATION_TYPE_EDITORIALLY_CONTROLLED       = 10U,/*! Classification based on  Editorially Controlled     */
    DP_RMD_CLASSIFCATION_TYPE_BUTTON                       = 11U,/*! Classification based on     Button              */
    DP_RMD_CLASSIFCATION_TYPE_LISTING                      = 12U,/*! Classification based on     Listing             */
    DP_RMD_CLASSIFCATION_TYPE_PROVIDE_GROUP                = 13U,/*! Classification based on     Group               */
    DP_RMD_CLASSIFCATION_TYPE_ASK_PARENT                   = 14U,/*! Classification based on  Ask Parent         */
    DP_RMD_CLASSIFCATION_TYPE_RECOMMENDATIONS              = 20U,/*! Classification based on  Recommendations        */
    DP_RMD_CLASSIFCATION_TYPE_BARKER                       = 21U,/*! Classification based on  Barker                 */
    DP_RMD_CLASSIFCATION_TYPE_PROMOTIONS                   = 22U,/*! Classification based on  Promotions             */
    DP_RMD_CLASSIFCATION_TYPE_PERSONALISED_RECOMMENDATION  = 23U,/*! Classification based on  Personalised Recommendation */
    DP_RMD_CLASSIFCATION_TYPE_FILTER                       = 24U,/*! Classification based on  Filter Type             */
    DP_RMD_CLASSIFICATION_TYPE_LAST                        = 128U /*!<  Last value                       */
}DP_RMD_CLASSIFICATION_TYPE;


typedef enum _DP_RMD_MODULE_TAG_
{
    DP_RMD_MODULE_TAG_NATIVE            = 1,
    DP_RMD_MODULE_TAG_DATARETRIEVER     = 2,
    DP_RMD_MODULE_TAG_MAX               = 3

} DP_RMD_MODULE_TAG;


/* RMD request events. */
typedef enum _MDM_EVENT
{
    MDM_EV_INVALID      = 0,
    MDM_EV_REQUEST      = 1,
    MDM_EV_DESTROYED    = 2
} MDM_EVENT;


/* THESE CONSTANTS ARE DEFIEND FOR DATAPROVIDER */
/* This property is defined for vod phase3 feature */
/* Feature diversity is FEATURE_VOD_PHASE3 */
typedef enum _DP_RMD_PROPERTY_DATA_
{
    DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS = 201
} DP_RMD_PROPERTY_DATA;


/* Enum to list column index for various fields in CLASSIF table */
typedef enum _DP_RMD_CLASSIF_COL_INDEX_
{
    DP_RMD_CLASSIF_COL_INDEX_NODE_ID           = 0,
    DP_RMD_CLASSIF_COL_INDEX_CLASSIF_KEY,
    DP_RMD_CLASSIF_COL_INDEX_PARENT_CLASSIF_ID,
    DP_RMD_CLASSIF_COL_INDEX_CLASSIF_NAME,
    DP_RMD_CLASSIF_COL_INDEX_CLASSIF_TYPE,
    DP_RMD_CLASSIF_COL_INDEX_IS_ADULT,
    DP_RMD_CLASSIF_COL_INDEX_IS_LEAF,
    DP_RMD_CLASSIF_COL_INDEX_LAST
} DP_RMD_CLASSIF_COL_INDEX;


/* Enum to list column index for various fields in CONTENT table */
typedef enum _DP_RMD_CONTENT_COL_INDEX_
{
    DP_RMD_CONTENT_COL_INDEX_INSTANCE_ID     = 0,
    DP_RMD_CONTENT_COL_INDEX_AVAIL_FLAGS     = 1,
    DP_RMD_CONTENT_COL_INDEX_ID              = 2,
    DP_RMD_CONTENT_COL_INDEX_TITLE           = 3,
    DP_RMD_CONTENT_COL_INDEX_PARENTAL_RATING = 4,
    DP_RMD_CONTENT_COL_INDEX_DURATION        = 5,
    DP_RMD_CONTENT_COL_INDEX_FIELD_TYPE      = 6,
    DP_RMD_CONTENT_COL_INDEX_GROUP_TYPE      = 7,
    DP_RMD_CONTENT_COL_INDEX_PARENT_ID       = 8,
    DP_RMD_CONTENT_COL_INDEX_SEASON_LOCATOR  = 9,
    DP_RMD_CONTENT_COL_INDEX_EPISODE_LOCATOR = 10,
    DP_RMD_CONTENT_COL_INDEX_LAST
} DP_RMD_CONTENT_COL_INDEX;


/*!===========================================================*/
/*================== STRUCTURES -- RICHUI ====================*/
/* ===========================================================*/

/*!
  *   64 Bit - Unsigned Int Type
 */
typedef struct _DP_RMD_64BIT_UINT_
{
    ULONG lsb; /*!< LSB value  */
    ULONG msb; /*!< MSB value */
} DP_RMD_64BIT_UINT;


/*!
  *   Error response structure
  */
typedef struct _DP_RMD_ERROR_RESPONSE_
{
    ULONG                num_descriptions; /*! Number of error descriptions */
    UBYTE                p_description[DP_RMD_MAX_ERROR_DESCRIPTION_COUNT][DP_RMD_ERROR_DESCRIPTION_LEN];   /*! array of error Descriptions*/
    DP_RMD_ERROR_ID      error_id;         /*! Error Id */
    DP_RMD_ERROR_SOURCE  error_source;     /*! Error Source */
} DP_RMD_ERROR_RESPONSE;


/*!
  *   Filter configuration params to be set for each request before sending
  */
typedef struct _DP_RMD_PARENTAL_RATING_INFO_
{
    DP_RMD_PARENTAL_RATING_SCHEME parental_rating_scheme; /* The parental rating scheme the rating and advisories are administered by */
    ULONG parental_rating;                              /* The parental rating */
    ULONG parental_rating_advisories;                   /* A bit mask specifying the advisories which have been set */
} DP_RMD_PARENTAL_RATING_INFO;

/*!
  *   Base Content Data structure
  */
typedef struct _DP_RMD_BASE_CONTENT_DATA_
{
    DP_RMD_Object_Handle    self_handle;   /*! handle to the self media object */

    UBYTE                   *production_location; /*! Country of content production */
    UBYTE                   *title;             /*! Content title */
    UBYTE                   *episode_title;     /*! Series episode title.Only present if this content is an
                                                              * episode of a series. In this case, the content title is the series name
                                                              */
    DP_RMD_CONTENT_TYPE          content_type;         /*! Type of the content  - Instance / group */
    DP_RMD_CONTENT_SOURCE        content_source;       /*! Source of the content.Only present for a content of type instance or
                                                                          * collapsed instance.*/
    UBYTE                        user_nibbles[DP_RMD_USER_NIBBLE];         /*! Hexadecimal encoding of the user nibbles */
    DP_RMD_CONTENT_GROUP_TYPE    group_type;           /*! Type of the group.Only present for a content of type group - show / series.*/
    DP_RMD_AUDIO_TYPE            audio_type;           /*! Content audio type */
    DP_RMD_ASPECT_RATIO          aspect_ratio;         /*! Aspect Ratio of the content */
    DP_RMD_CONTENT_VIDEO_FORMAT  video_format;         /*! Video Format of the content */
    ULONG                        event_id;             /*! DVB Event Id.  Only present for broadcast content */
    DP_RMD_PARENTAL_RATING_INFO  parental_rating_info;      /*! content parental rating information */
    ULONG                        duration;                  /*! 32 bit: Content duration in seconds.*/
    ULONG                        season_number;        /*! Series season number - Only present if this content is a
                                                       * season of a show or series */
    ULONG                        episode_number;       /*! Series episode number. Only present if this content is an episode of a series */
    ULONG                        num_of_members;       /*! Number of members of the group or number of collapsed instances.
                                                                                            * Only present for a content of type group or collapsed instance.*/
    ULONG                        broadcast_date_time;  /*! 32 bit: Broadcast date time of this content.*/
    ULONG                        end_availability;     /*! 32 bit: End date time of availability for this content */
    ULONG                        production_year;      /*! Year of release.*/
    ULONG                        series_id;            /*! Series Id - only present if the content is of type series */
    ULONG                        star_rating;          /*! Content provider star rating */
    UBYTE                        *content_identifier;          /* Null Terminated String: Format content_id~instance_id */
    UBYTE                        *channel_identifier;          /* Null Terminated String  - Channel associated to this content rep as dvb triplet LSC:DVB://AA.BB.CC  */
    UBYTE                        *parent_group_identifier;     /* Null Terminated String - Group content id this content belongs to - GCC:groupid://groupid */
    bool                         is_catchup;           /*! Flag indicating the content is a CatchUp event.Applicable to source of vod/pdl */
    bool                         is_adult_content;     /*! Adult flag for the content */
}DP_RMD_BASE_CONTENT_DATA;


typedef struct _DP_RMD_AUDIO_LANG_LIST_
{
    USHORT num_of_lang;
    UBYTE  audio_lang_list[DP_RMD_MAX_AUDIO_LANGUAGE][DP_RMD_MAX_LENGTH_OF_AUDIO_LANG];
} DP_RMD_AUDIO_LANG_LIST;

typedef struct _DP_RMD_SUBTITLE_LANG_LIST_
{
    USHORT num_of_lang;
    UBYTE  subtitle_lang_list[DP_RMD_MAX_SUBTITLE_LANGUAGE][DP_RMD_MAX_LENGTH_OF_SUBTITLE_LANG];
} DP_RMD_SUBTITLE_LANG_LIST;

typedef struct _DP_RMD_KEYWORD_LIST_
{
    USHORT num_of_keyword;
    UBYTE  keyword_list[DP_RMD_MAX_KEY_TAGS][DP_RMD_MAX_KEY_TAG_LEN];
} DP_RMD_KEYWORD_LIST;

typedef struct _DP_RMD_CRITIC_REVIEWS_
{
    USHORT num_of_critics;
    UBYTE  critics_review_list[DP_RMD_MAX_CRITIC_REVIEWS][DP_RMD_MAX_CRITIC_REVIEW_LEN];
} DP_RMD_CRITIC_REVIEWS;

typedef struct _DP_RMD_AWARDS_LIST_
{
    USHORT num_of_awards;
    UBYTE  awards_list[DP_RMD_MAX_AWARDS][DP_RMD_MAX_AWARDS_LEN];
} DP_RMD_AWARDS_LIST;

/*!
  *  Media Object structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_MEDIA_
{
    DP_RMD_Object_Handle    self_handle;   /*! handle to the self media object */

    DP_RMD_MEDIA_TYPE       media_type;                       /*! Media Type */
    UBYTE                   *uri;             /*! Media URI */
    SYSTEMSTRING_Handle     mime_type;     /*! mime Type */
} DP_RMD_MEDIA;


/*!
  *   Content DRM Flags structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  *   This has been Depricated. Maintaining for backward compatability
  */
typedef struct _DP_RMD_CONTENT_DRM_FLAGS_
{
    DP_RMD_Object_Handle    self_handle;   /*! handle to the self media object */

    unsigned long long      price;       /*! List price of the offer */
    UBYTE                   currency_symbol[DP_RMD_CURRENCY_SYMBOL_SIZE+1];         /*! Currency symbol for price */
    ULONG                   last_offer_enddatetime;  /*! The end date and time of the latest current offer associated with the content */
    ULONG                   rental_duration;         /*! rental duration */
    bool                    is_ippv;                 /*! Identifies content has an IPPV offer */
    bool                    is_oppv;                 /*! Identifies content has an OPPV offer */
    bool                    is_subscription;         /*! Identifies content has a subscription offer */
    bool                    is_drmFree;              /*! Identifies content is not encrypted and has no DRM associated with it */
    bool                    isISU;                   /*! Identifies an impulse subscription upgrade is available */
} DP_RMD_CONTENT_DRM_FLAGS;

typedef struct _DP_RMD_OFFER_DRM_FLAGS_
{
    DP_RMD_Object_Handle    self_handle;   /*! handle to the self media object */

    unsigned long long      price;                   /*! List price of the offer */
    UBYTE                   currency_symbol[DP_RMD_CURRENCY_SYMBOL_SIZE+1];         /*! Currency symbol for price */
    ULONG                   rental_duration;         /*! rental duration */
    bool                    is_ippv;                 /*! Identifies content has an IPPV offer */
    bool                    is_oppv;                 /*! Identifies content has an OPPV offer */
    bool                    is_subscription;         /*! Identifies content has a subscription offer */
    bool                    is_drmFree;              /*! Identifies content is not encrypted and has no DRM associated with it */
    bool                    has_fecm;                /*! Identifies content has at least one FECM associated with it.*/
    bool                    isISU;                   /*! Identifies an impulse subscription upgrade is available */
    bool                    is_bundle;               /*! Identifies a bundle offer is available */
} DP_RMD_OFFER_DRM_FLAGS;

/*!
  *   Credit structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_CREDIT_
{
    DP_RMD_Object_Handle    self_handle;       /*! handle to the self Credit object */
    DP_RMD_CREDIT_TYPE      classification;      /*! credit classification */
    UBYTE                   *person_title;        /*! credit person title */
    UBYTE                   *person_given_name;   /*! credit person given name */
    UBYTE                   *person_family_name;  /*! credit person family name */
    UBYTE                   *organisation;        /*! Credit Organisation name */
} DP_RMD_CREDIT;

typedef struct _DP_RMD_CREDIT_LIST_
{
    USHORT          num_credits;
    DP_RMD_CREDIT   credit[DP_RMD_MAX_CREDITS];
} DP_RMD_CREDIT_LIST;


typedef struct _DP_RMD_MEDIA_LIST_
{
    USHORT num_of_media;
    DP_RMD_MEDIA media_list[DP_RMD_MAX_MEDIA_POSTER];
} DP_RMD_MEDIA_LIST;

/*!
  *   Content Instance delivery
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_CONTENT_INSTANCE_DELIVERY_
{
    DP_RMD_Object_Handle            self_handle;       /*! handle to the self Credit object */
    ULONG                           instance_id;         /*! Deprecated - Id for Delivery parameters for the content instance */
    UBYTE                           *instance_identifier;          /* Null Terminated String - Id for Delivery parameters for the content instance*/
    UBYTE                           *uri;                 /*! Delivery URI for the content instance */
    UBYTE                           *physical_content_id; /*! Id for the content file associated with the licence.*/
    UBYTE                           *keyfileurl;          /*! Uri for the keyfile associated with content / licence */
    DP_RMD_CONTENT_DELIVERY_TYPE    deliverytype;        /*! Defines the delivery method specified by the URI.*/
    unsigned long long              file_size;           /*! This is the size of the file in bytes */
    UBYTE                           *drm_token;           /*! DRM token, returned if DRM requires token to provided to access content. */
    bool                            drm_free;            /*! Set to true if the content is not DRM protected */
}DP_RMD_CONTENT_INSTANCE_DELIVERY;


/*!
  *   Base Offer Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_BASE_OFFER_
{
    DP_RMD_Object_Handle    self_handle;         /*! handle to the self offer object */
    UBYTE                   *offer_description;          /*! Description of offer */
    uint32_t                offer_id;                                 /*! Offer id. */
    SYSTEMTIME_TIMEDATE     start_date_time;        /*! Start date and time of the offer */
    SYSTEMTIME_TIMEDATE     expiry_date_time;       /*! Expiry date and time of the offer */
    uint32_t                planner_retention;                        /*! Planner retention in days. Specifies the number of days to
                                                             * retain the offer within the planner */
} DP_RMD_BASE_OFFER;

typedef struct _DP_RMD_CONTENT_GENRE_DETAILS_
{
    UBYTE   *genre_name;             /*! The genre name */// Not Filling this Since the Size is not Known.
    ULONG   genre;                  /*! Genre */
    ULONG   sub_genre;              /*! Sub Genre */
} DP_RMD_CONTENT_GENRE_DETAILS;

/*!
  *   Material Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_RELATED_MATERIAL_DETAILS_
{
    DP_RMD_Object_Handle                self_handle;   /*! handle to the self media object */

    UBYTE                               *content_identifier;          /* Null Terminated String: Format content_id~instance_id */
    DP_RMD_MATERIAL_CLASSIFICATION_TYPE classification_type;    /* Material classification type. */
    DP_RMD_MATERIAL_CONTENT_TYPE        content_type;           /* Type of Content Being referenced */
} DP_RMD_RELATED_MATERIAL_DETAILS;

/*!
  *   Catalogue ID Details
  */
typedef struct _DP_RMD_CATALOGUE_ID_
{
    DP_RMD_Object_Handle    self_handle;         /*! handle to the self catalogue id object */
    UBYTE                   *catalogue_id;        /*! catalogue id */
} DP_RMD_CATALOGUE_ID;


/*!
 * Key value pairs where the key is the tag identifying the type of description
 * and the value is the description
 */
typedef struct _DP_RMD_EXTENDED_DESCRIPTION_
{
    DP_RMD_Object_Handle    self_handle;   /*! handle to the self media object */

    UBYTE *                 desc_key;           /*! key is the tag identifying the type of description */
    UBYTE *                 desc_handle;        /*! handle is the description */
} DP_RMD_EXTENDED_DESCRIPTION;

typedef struct _DP_RMD_OOB_INFO_
{
    SYSTEMSTRING_Handle url_path;
    uint32_t            retry_count;
    uint32_t            retry_timeout;
} DP_RMD_OOB_INFO;

/*!
  *   Booking Details
  */
typedef struct _DP_RMD_BOOKING_DETAILS_
{
    DP_RMD_BOOKING_TYPE    booking_type;
    DP_RMD_BASE_TYPE       base_type;
    DP_RMD_BOOKING_SOURCE  booking_source;
} DP_RMD_BOOKING_DETAILS;

/*!
  *   Record Details
  */
typedef struct _DP_RMD_RECORD_DETAILS_
{
    DP_RMD_RECORD_STATUS   record_status;
    DP_RMD_CONTENT_STATUS  content_status;
} DP_RMD_RECORD_DETAILS;

/*!
  *   Record Details
  */
typedef struct _DP_RMD_PURCHASE_INFO_DETAILS_
{
    UBYTE   *purchase_packet;
    bool    is_purchase_packet_valid;
} DP_RMD_PURCHASE_INFO_DETAILS;

typedef struct _EXTENDED_CONTENT_DATA_
{
    DP_RMD_CONTENT_STATUS   content_status;
    UBYTE   short_synopsis[DP_RMD_MAX_EVENT_SYNOPSIS];
    UBYTE   long_synopsis[DP_RMD_MAX_LONG_SYNOPSIS];
    UBYTE   marketing_message[DP_RMD_MARKET_MSG_MAX_LEN];
    UBYTE   content_uri[DP_RMD_MAX_CONTENT_SRC_URL_LEN];
    UBYTE   channel_name[DP_RMD_CHANNEL_NAME];
    UBYTE   disk_quota_name[DP_RMD_MAX_DISK_QUOTA_NAME];
    UBYTE   oppv_opcode[DP_RMD_OPPV_CODE_DATA_MAX_LEN];
    UBYTE   pdl_asset_id[DP_RMD_XTV_S_ASSET_ID_LEN];
    ULONG   pdl_group_id;
    ULONG   pdl_content_type;
    /* This record_reason_code can be used for
     * RECORD_REASON,
     * DOWNLOAD_EXCEPTION_CODE,
     * RECORD_EXCEPTION_CODE, and
     * DOWNLOAD_EXCEPTION_CODE
     */
    ULONG   record_reason_code;
    ULONG   reminder_status;
    ULONG   download_status;
    ULONG   service_type;
    ULONG   record_start_time;
    ULONG   booking_start_time;
    ULONG   record_duration;
    ULONG   disk_estimated_size;
    ULONG   keep_flag;
    xuint64_t   record_size;
    xuint64_t   last_played_position;
    BOOLEAN is_blocked;
    BOOLEAN is_viewed;
    BOOLEAN is_fully_viewed;
    BOOLEAN is_restricted;
    BOOLEAN is_playing;
    BOOLEAN is_hep_purchased;
    USHORT  channel_number;
    ULONG   is_help_video;
    ULONG   is_trailer;
    ULONG   is_marketing_video;
} EXTENDED_CONTENT_DATA;


typedef void(*MetadataResponseCallbackHandler)(
                        _in_ DP_RMD_Request_Handle request_handle,
                        _in_ UBYTE request_status,
                        _in_ DP_RMD_RETRIEVAL_TYPE request_type,
                        _in_ DP_RMD_ERROR_RESPONSE *error_response,
                        _in_ DP_RMD_Response_Handle rmd_response_handle,
                        _in_ DP_RMD_Object_Handle   object_handle);

/*!
  *   Configuration information for Filter Type
  */
typedef struct _DP_RMD_CONFIG_INFO_
{
   DP_RMD_SET_TYPE   type;           /*!< Value Set type */
   ULONG             num_of_values;  /*!< Used when a list of ids (offer / instance) has to be passed */
   void *            p_config_value; /*!< Array of values - MDM Caller has to fill value as per Filter/Sort Data Type.
                                                 For Boolean values Caller has to fill the values in Integer Pointer */
} DP_RMD_CONFIG_INFO;

/*!
  *   Classifiction Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _DP_RMD_BASE_CLASSIFICATION_
{
    DP_RMD_Object_Handle self_handle;                   /*! handle to the self Classification object */
    UBYTE *classification_name;                         /*! Name of the classification. */
    UBYTE *classification_key;                          /* Classification Key */
    UBYTE *short_name;                                  /*! Short name for classification */
    UBYTE *recommend_attributes;                        /*! attributes to use when requesting recommendations for the classification */
    DP_RMD_CLASSIFICATION_TYPE classification_type;     /*! Type of Classification */
    DP_RMD_PARENTAL_RATING_INFO parental_rating_info;   /*! Classification parental rating.*/
    bool                            is_adult;                  /*! Adult flag for the classification.*/
    bool                            hidden;                 /*! Should this classification be displayed */
    bool                            default_peer_classification;  /*! Is this classification the default peer classification */
} DP_RMD_BASE_CLASSIFICATION;

/*!
  *   Filter configuration params to be set for each request before sending
  */
typedef struct _DP_RMD_FILTER_CONFIG_PARAMS_
{
   DP_RMD_FILTER_TYPE  filter_type;
   DP_RMD_CONFIG_INFO  config_info;
} DP_RMD_FILTER_CONFIG_PARAMS;


typedef struct _DP_RMD_REQUEST_INFO_
{
    USHORT                      num_of_filters;
    DP_RMD_RETRIEVAL_TYPE       request_type;
    DP_RMD_FILTER_CONFIG_PARAMS *filter_params;
} DP_RMD_REQUEST_INFO;


typedef struct _DP_MDM_CACHE_REQUEST_INFO_
{
    uint32_t                        num_filters;            /*! IN:  Number of Filter Params passed in p_filter_params */
    DP_RMD_FILTER_CONFIG_PARAMS    *p_filter_params;       /*! IN:  List of filter params as per num_filters */
    uint32_t                        request_index;          /*! IN:  Request index with from which the objects is to be retrieved */
    uint32_t                        request_count;          /*! IN:  Request count specifying no. of objects expected */
    uint32_t                        actual_count;           /*! OUT: Actual No of Objects available in the response */
    uint32_t                        total_count;            /*! OUT: Total No of objects matching the req in the database */
} DP_MDM_CACHE_REQUEST_INFO;


/*!
  *   Response Notofication structure
  */
typedef struct _DP_RMD_NOTIFY_RESPONSE_
{
   DP_RMD_Request_Handle    request_handle;      /*!<  Request handle - Unique identifier to track the request */
   DP_RMD_Response_Handle   response_handle;     /*!< Response handle - Unique identifier to track the response.
                                                    * Response handle is the list handle for the top level objects of the request type (eg., Content, Classification, Offer, etc.,) */
   DP_RMD_RETRIEVAL_SOURCE  retrieval_source;      /*!< Retrieval source */
   DP_RMD_UserTag           user_tag;            /*!<  Client user tag */
   STATUS                   status;              /*!< status of the response */
                                                    /*
                                                    *  DR_RESPONSE_STATUS_SUCCESS       If response reteieval is successful
                                                    *  DR_RESPONSE_STATUS_FAILED        If retrieval is failed
                                                    *  DR_RESPONSE_STATUS_TIMEDOUT      If response times out
                                                    *  DR_RESPONSE_STATUS_PARTIAL       If response retrieval partial
                                                    */
   ULONG                    total;               /*!<  Total number fulfilling the requests in the server side - apart from the 'count' requested for */
   DP_RMD_ERROR_RESPONSE*   error_response;      /*!<  This is valid only when SYSTEM_STATUS returned in the response callback is DP_RMD_STATUS_FAILED or DP_RMD_STATUS_PARTIAL */
} DP_RMD_NOTIFY_RESPONSE;


/*!
 *    This is callback which tells the application that response is received from Server
 * @param - response A pointer to the response structure
 *    @warning - DONOT CALL ANY MDM API's IN THE CALLBACK CONTEXT
 *    @note - MINIMAL OPERATIONS IN CALLBACK CONTEXT
 */
typedef void(*DP_RMD_ResponseListenerCb)(DP_RMD_NOTIFY_RESPONSE *response);


/*!
  *   Data Return Structure
  *   The memory is to be filled by the caller
  */
typedef struct _DP_RMD_DATA_
{
    DP_RMD_METADATA_PROPERTIES    metadata_property_type;
    union
    {
        UBYTE **                            p_awards_info;  /* Caller has to pass the double pointer memory */
        UBYTE **                            p_critics_review;
        UBYTE **                            p_keywords;
        UBYTE **                            p_audio_lang;
        UBYTE **                            p_subtitle_lang;
        UBYTE **                            p_content_classfication_keys;

        DP_RMD_BASE_CONTENT_DATA            base_content_data;
        DP_RMD_CONTENT_DRM_FLAGS            content_drm_flags;
        DP_RMD_OFFER_DRM_FLAGS              offer_drm_flags;
        DP_RMD_MEDIA                        media;
        DP_RMD_CREDIT                       credit;
        DP_RMD_CONTENT_INSTANCE_DELIVERY    content_instance;
        DP_RMD_BASE_OFFER                   offer;
        DP_RMD_BASE_CLASSIFICATION          classification_details;
        DP_RMD_RELATED_MATERIAL_DETAILS     material;
        DP_RMD_CATALOGUE_ID                 catalogue_id;
        DP_RMD_64BIT_UINT                   id_expiry; /* Series id & content id Expiry */
        DP_RMD_CONTENT_GENRE_DETAILS        content_genre;
        DP_RMD_OOB_INFO                     oob_info;
        DP_RMD_BOOKING_DETAILS              booking_details;
        DP_RMD_RECORD_DETAILS               record_details;
        DP_RMD_PURCHASE_INFO_DETAILS        purchase_info;
        DP_RMD_EXTENDED_DESCRIPTION *       p_extended_desc_data;
        void *                              p_extended_content_data;
    }request_data_ptr;
} DP_RMD_DATA;

/* Payload for Rich MetaData module self posted notifications. */
typedef struct _AP_PL_METADATA_EVENT
{
    DP_RMD_EVENT event;
    union
    {
        DP_RMD_NOTIFY_RESPONSE pl_md_resp;
    } data;
} AP_PL_METADATA_EVENT;


typedef struct _DP_RMD_GENERIC_NODE_
{
    struct _DP_RMD_GENERIC_NODE_* next;
} DP_RMD_GENERIC_NODE;


typedef struct _RMD_CLASSIFICATION_OBJECT
{
    UBYTE                       *classification_key;
    UBYTE                       *classification_name;
    USHORT                      classification_type;
    BOOLEAN                     is_adult;
} RMD_CLASSIFICATION_OBJECT;


typedef struct _RMD_DB_CLASSIF_OBJECT
{
    RMD_CLASSIFICATION_OBJECT   classif_obj;
    UBYTE *                     classification_id;
    BOOLEAN                     is_leaf;
} RMD_DB_CLASSIF_OBJECT;


typedef struct _RMD_DB_CONTENT_OBJECT
{
    ULONG                       availability_flags;
    DP_RMD_CONTENT_TYPE         content_type;
    DP_RMD_CONTENT_SOURCE       content_source;
    DP_RMD_CONTENT_GROUP_TYPE   group_type;
    ULONG                       parental_rating;
    ULONG                       duration;
    UBYTE                       *title;
    ULONG                       title_len;
    UBYTE                       *content_identifier;
    UBYTE                       *parent_group_identifier;
    UBYTE                       *season_content_id;
    UBYTE                       *episode_content_id;
} RMD_DB_CONTENT_OBJECT;


typedef struct _RMD_DB_RESULT
{
    union
    {
        RMD_DB_CLASSIF_OBJECT   *classif_object_list;
        RMD_DB_CONTENT_OBJECT   *content_object_list;
    }db_data;

    DP_RMD_Request_Handle       req_handle;
    DP_RMD_RETRIEVAL_TYPE       req_type;
    USHORT                      result_count;
} RMD_DB_RESULT;


/***********************************************************************
                               STRUCTURES --END [RICHUI]
************************************************************************/

/*****************************************************************************
*
* Function Name :   ENGAPIMDMCreateMetadataSet
* Description   :   Function to create the dataset handle for the property set
*                   provided by application.
* Parameters    :   API_MDM_METADATA_PROPERTIES *integer_property_array - integer property array.
*                   USHORT integer_param_len - integer property array length.
*                   UBYTE **string_property_array - string property array.
*                   USHORT string_property_len - string property array length.
*                   API_MDM_MetadataSet_Handle *dataset_handle - dataset handle.
*
* Returns       :   DP_RMD_STATUS - OK if dataset handle creation is successful.
*                            ERROR if input parameters are invalid or creating the dataset
*                                  handle with MDM failed.
*
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMCreateMetadataSet(
                    _in_ DP_RMD_METADATA_PROPERTIES *   integer_property_array,
                    _in_ USHORT                         integer_param_len,
                    _in_ UBYTE **                       string_property_array,
                    _in_ USHORT                         string_property_len,
                    _out_ DP_RMD_MetadataSet_Handle *   dataset_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyMetaDataSet
* Description   :   Function to destroy the dataset handle when no more required
*                   by application.
* Parameters    :   API_MDM_MetadataSet_Handle dataset_handle - dataset handle
*                                                               that need to be
*                                                               destroyed.
*
* Returns       :   DP_RMD_STATUS - OK if dataset handle destruction is successful.
*                            ERROR if input parameters are invalid or destroying
*                                  the dataset handle with MDM failed.
*
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMDestroyMetaDataSet(
                    _in_ DP_RMD_MetadataSet_Handle dataset_handle);


/*!
 *
 * @Brief         Each request to be performed / send is through a request handle
 *          This API returns a unique request handle to the caller
 *
 * @Params:
 *             OUT: *p_request_handle                 Handle to the request
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
*/
DP_RMD_STATUS ENGAPIMDMCreateRequest(
                    _in_out_ DP_RMD_Request_Handle * request_handle);


/*****************************************************************************
*
* Function Name :   ENGAPIMDMConfigureRequest
* Description   :   Function to configure the request.
* Parameters    :   DP_RMD_Request_Handle request_handle - request handle.
*                   DP_RMD_RETRIEVAL_TYPE request_type - Request type i.e. whether this request
*                                                       is for Content Detail or Offer list etc.
*                   DP_RMD_MetadataSet_Handle dataset_handle - Dataset Handle
*                                                               holding the property
*                                                               Identifiers required
*                                                               by application.
                    DP_RMD_MODULE_TAG : - module tag -This information is associated with
                                                   user tag value to identify the metadata requester while receiving
                                                   the responses, if more than one requests initiated from different module.
*
* Returns       :   DP_RMD_STATUS_OK
*                   DP_RMD_STATUS_NOT_OK
*                   DP_RMD_STATUS_INVALID_PARAMETER
*                   DP_RMD_STATUS_NOT_INITIALISED
*
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMConfigureRequest(
                            _in_ DP_RMD_MODULE_TAG          module_tag,
                            _in_ DP_RMD_Request_Handle      request_handle,
                            _in_ DP_RMD_RETRIEVAL_TYPE      request_type,
                            _in_ DP_RMD_MetadataSet_Handle  dataset_handle);


/*!
 *
 * @Brief         This API performs the actual sending of the request to the server
 *          If called twice, before the first response is received, the API
 *          returns request in progress status.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_REQUEST_IN_PROGRESS.
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
 */
DP_RMD_STATUS ENGAPIMDMPerformRequest(
                                _in_ DP_RMD_Request_Handle  request_handle,
                                _in_ DP_RMD_REQUEST_INFO    *request_info
                               );



/*!
 *
 * @Brief         This API cancels the request send to server.
 *          Should be called before the response is arrivied
 *          If called after response, this API will return failure.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
*/
DP_RMD_STATUS ENGAPIMDMCancelRequest(
                        _in_ DP_RMD_Request_Handle request_handle);


/*!
 *
 * @Brief         Destroys a created/performed/cancelled request
 * If the Destroy is called without cancelling the request, this API will
 *          implicitly cancels the request and destroys the request.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 * @return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
 */
DP_RMD_STATUS ENGAPIMDMDestroyRequest(
                            _in_ DP_RMD_Request_Handle request_handle);

/*!
 *
 * @Brief         Entry point to data retrieval
 *          get the number of elements available
 *          The generic handle will be - response handle for base data
 *                                        corresponding parent object handle for sub level objects
 *
 * @Params:
 *             IN: generic_handle               Handle to the base object
 *          IN: metadata_prop_type     property for which num object is required
 *          IN: metadata_retrieval_type      retrieval type - Content detail/ classification
 *          OUT: *p_num_objects        number of objects available for the property
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
*/
DP_RMD_STATUS ENGAPIMDMGetListSize( _in_ DP_RMD_Response_Handle     rmd_response_handle,
                                    _in_ DP_RMD_Response_Handle     object_handle,
                                    _in_ DP_RMD_METADATA_PROPERTIES property_type,
                                    _in_ DP_RMD_RETRIEVAL_TYPE      request_type,
                                    _in_out_ ULONG *                list_size);

/*!
 *
 * @Brief         After numer of objects are retrieved
 *          If number of objects are > 1
 *          Give the parent handle and get the corresponding sub metadata
 *                        property handle list as per the sub property requested
 *          The caller is required to call ENGAPIMDMGetListSize to know the
 *             number of objects available.
 *          sub metadata handle memory to be allocated by caller
 *          If num_handle_requested is more than that is available
 *          the API returns STATUS_NOT_OK
 *          If number of objects is 1, give start_index = 0 and
 *          num_handle_requested = 1.
 *
 * @Params:
 *          IN: parent_handle                   Handle to the base object
 *          IN: metadata_prop_type              property for which object handle is required
 *          IN: metadata_retrieval_type         retrieval type - Content detail/ classification
 *          IN: start_index            starting index from which handle is required
 *          IN/OUT: p_num_handle_requested      number of handles required from start index
 *          OUT: *p_metadata_sub_handle   list of object handles
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
*/
DP_RMD_STATUS ENGAPIMDMGetDataSetHandles(
                    _in_ DP_RMD_Response_Handle rmd_response_handle,
                    _in_ DP_RMD_Response_Handle object_handle,
                    _in_ ULONG requested_size,
                    _in_ ULONG property_type,
                    _in_ ULONG request_type,
                    _in_ ULONG start_index,
                    _in_out_ DP_RMD_Object_Handle *data_handle_array);
/*!
 *
 * @Brief         After retrieving the metadata handle
 *          If single object data is queried:
 *             Give object handle as input
 *             start_index as zero
 *             num elements as 1
 *             and allocate memory for the corresponding object
 *          If paging support is required
 *             Give list of object handles, returned from ENGAPIMDMGetDataSetHandles
 *             the  required start_index
 *             the required number of elements from start index
 *                         and allocate memory for the number of elements of the object
 *
 * @Params:
 *          IN: *p_object_handle                List of handles to the base object
 *          IN: start_index            start index in the list of handles passed
 *          IN/OUT: num_elements           number of elements from start index
 *          OUT: *p_data               list of objects to which data has to be filled back
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
*/

DP_RMD_STATUS ENGAPIMDMRetrieveMetadata(
                        _in_ DP_RMD_Response_Handle     rmd_response_handle,
                        _in_ DP_RMD_Object_Handle*      object_handle,
                        _in_ ULONG                      start_index,
                        _in_ ULONG                      num_elements,
                        _in_out_ DP_RMD_DATA *          p_req_metadata);

 /*!
 *
 * @Brief         Clears the response data acquired with the request
 *          Must be called after every data retrieval and usage
 *
 * @Params:
 *             IN: response_handle                 Response handle to be cleared
 *@return:
 *          DP_RMD_STATUS_OK
 *          DP_RMD_STATUS_NOT_OK
 *          DP_RMD_STATUS_INVALID_PARAMETER
 *          DP_RMD_STATUS_NOT_INITIALISED
 */
DP_RMD_STATUS ENGAPIMDMDestroyResponse(
                        _in_ DP_RMD_Response_Handle response_handle);

/*==========================================================================
                   MDM GENERIC INTERFACES -- END - RICHUI
============================================================================*/


/*****************************************************************************
*
* Function Name :   ENGAPIMDMRegisterResponseListener
* Description   :   Register a Metadata Response handler for recieving the
*                   Metadata response status events. Application will be notified
*                   of Metadata query status events only if this is registered.
* Parameters    :   MetadataResponseCallbackHandler handler - Metadata response Handler
*
* Returns       :   void.
*
*****************************************************************************/
void ENGAPIMDMRegisterResponseListener(
                    _in_ DP_RMD_MODULE_TAG                  module_tag,
                    _in_ MetadataResponseCallbackHandler    handler);


/*****************************************************************************
*
* Function Name :   DP_RMD_InitGlobals
* Description   :   Initializes all the global vairables of the DP RMD module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void DP_RMD_InitGlobals(void);


/*****************************************************************************
*
* Function Name :   DP_RMD_Init
* Description   :   Initialize all the DP RMD module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void DP_RMD_Init(void);


/*****************************************************************************
*
* Function Name :   MDM_Handler
* Description   :   Handler EPGE Self-posted notifications in RMD module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS MDM_Handler(
                _in_ ULONG      event,
                _in_ void *     payload);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/*****************************************************************************
*
* Function Name :   ENGAPIMDMGetDiagnosticInfo
* Description   :   Gets the MDM diagnostic information.
*
* Parameters    :   _in_ ULONG featureId,
*                   _out_ UBYTE * diaginfo_buffer,
*                   _in_ USHORT buffer_size
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIMDMGetDiagnosticInfo(
                    _in_ ULONG          feature_id,
                    _out_ UBYTE *       diaginfo_buffer,
                    _in_ USHORT         buffer_size);
#endif

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRequestCacheInfo
* Description   :   Function to request the metadata for the content indicated
*                   as part of input cache request info.
* Parameters    :   [OUT] DP_RMD_Request_Handle *req_handle - request handle.
*                   [IN/OUT] DP_MDM_CACHE_REQUEST_INFO* req_info - Cache Request informations.
*
* Returns       :   STATUS - DP_RMD_STATUS_OK if request is successful.
*                            DP_RMD_STATUS_INVALID_PARAMETER if invalid input.
*                            DP_RMD_STATUS_NOT_OK if error while requesting.
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMRequestCacheInfo(_out_ DP_RMD_Request_Handle* req_handle,
    _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRetrieveCacheInfo
* Description   :   Function to retrieve the Metadata synchronously from the
*                   cached database.
* Parameters    :   [IN] DP_RMD_Request_Handle req_handle - Request Handle
*                   [IN] ULONG start_index - Start index from where to retrieve the
*                                       metadata for.
*                   [IN/OUT] ULONG *num_of_data - Number of metadata to be retrieved at one
*                                       shot starting from the index specified above.
*                   [IN/OUT] DP_RMD_DATA *req_metadata - output memory where the data will
*                                                be filled by data provider.
*
* Returns       :   STATUS - DP_RMD_STATUS_OK if retrieval of metadata is successful.
*                            DP_RMD_STATUS_INVALID_PARAMETER if invalid input.
*                            DP_RMD_STATUS_NOT_OK if retrieval is failed.
*
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMRetrieveCacheInfo(
                _in_        DP_RMD_Request_Handle   req_handle,
                _in_        ULONG                   start_index,
                _in_out_    ULONG *                 num_of_data,
                _in_out_    DP_RMD_DATA *           req_metadata);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyCacheRequest
* Description   :   Function to destroy the request memory which was got as a
*                   result of ENGAPIMDMRequestCacheInfo().
* Parameters    :   [IN] DP_RMD_Request_Handle req_handle - Request handle.
*
* Returns       :   STATUS - DP_RMD_STATUS_OK if operation is successful.
*                            DP_RMD_STATUS_INVALID_PARAMETER if invalid input.
*                            DP_RMD_STATUS_NOT_OK if destroying the request failed.
*
*****************************************************************************/
DP_RMD_STATUS ENGAPIMDMDestroyCacheRequest(
                    DP_RMD_Request_Handle req_handle);

DP_RMD_STATUS RMD_Util_AddNodeToList(
                    DP_RMD_GENERIC_NODE **  list_head,
                    DP_RMD_GENERIC_NODE *   node );

DP_RMD_STATUS RMD_Util_RemoveNodeFromList(
                    DP_RMD_GENERIC_NODE **  list_head,
                    DP_RMD_GENERIC_NODE *   node );

void ExtractMediaInfoFromBuffer(_in_ UBYTE *media_ptr,
                        _out_ DP_RMD_MEDIA_LIST *credit_media_list);

/* this should be based on agend and has to be moved to agent soon */
DP_RMD_STATUS destroyResultNode(
                        DP_RMD_Response_Handle response_handle);

#endif /* __DP_RMD_H__ */

