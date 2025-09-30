/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                 : MDM
*  Task/Module Name             : Application Programming Interface (API)
*  File Name                    : apimdm.h
*  Author                       : Pooja S
*  Originated                   : 19/08/11
*
*  Description                  :   API header file for MDM component.
*                                   It exposes all the data structures
*                                   and API functions of MDM

*  $Revision        1.2
*  $Author
*  $Date
*******************************************************************************/
#ifndef __INC_API_MDM__
#define __INC_API_MDM__

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*! apimdm.h
 *   API header file for MDM component.
 *
 *  It provides all the exposed data structures and interfaces from MDM.
 */


#ifdef __cplusplus
extern "C" {
#endif

/*lint -e717*/ /* To remove do...while(false); PC lint Warning */
/*lint -e830*/ /* To remove PC warning for the Function which got called
                 from other Modules(CMCs) */
/*lint -e820*/ /* To remove PC warning for Boolean test of a
                  parenthesized assignment */

/*!============================================================================*/
/*!====================General Definitions and Macros====================================*/
/*!============================================================================*/

#if !defined (MDM_COMP_ID)
#define MDM_COMP_ID  ((uint32_t)0x60) /*!< Defines the Component ID for MDM. */

#endif


/*! Macro to generate error status. */
#define MDM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) \
            | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) \
            | (((uint32_t)STATUS & (uint32_t)0xFFF))))

/*! Various interface ID's of MDM.
 * MDMI_IF_ID_GENERAL - For General Return Status
 * MDM_IF_ID_INIT - For Initialisation Return satatus
 */
#define MDM_IF_ID_GENERAL      (1)   /*!< General Interface ID. */
#define MDM_IF_ID_INIT         (2)   /*!< Init Interface ID. */
#define MAX_GENRE_TYPES        (10)  /*!< Project specific config */

#if defined (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
#define MDM_MAX_IDENTIFIER_LENGTH   (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) /*!< Max Indentifier length */
#else
#define MDM_MAX_IDENTIFIER_LENGTH   (32U) /*!< Max Indentifier length */
#endif

#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t API_MDM_UserTag;
#else
typedef uint32_t API_MDM_UserTag;
#endif /* ENABLE_LP64_SUPPORT */

typedef uint32_t API_MDM_Request_Handle;

#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t API_MDM_Response_Handle;
#else
typedef uint32_t API_MDM_Response_Handle;
#endif /* ENABLE_LP64_SUPPORT */

typedef uint32_t API_MDM_Object_Handle;

#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t API_MDM_MetadataSet_Handle;
#else
typedef uint32_t API_MDM_MetadataSet_Handle;
#endif /* ENABLE_LP64_SUPPORT */




typedef uint32_t API_MDM_HANDLE;

typedef uint32_t API_MDM_EVENT;


/*!
 *  Return status of the MDM requests.to the Application
 */

/*! @ingroup severity_levels */
/*! @{ */

#if defined (SEVERITY_NONE)
#define MDM_SEVERITY_NONE           (SEVERITY_NONE)
#else
#define MDM_SEVERITY_NONE           (0)
#endif

#if defined (SEVERITY_WARNING)
#define MDM_SEVERITY_WARNING        (SEVERITY_WARNING)
#else
#define MDM_SEVERITY_WARNING        (1)
#endif

#if defined (SEVERITY_SEVERE)
#define MDM_SEVERITY_SEVERE         (SEVERITY_SEVERE)
#else
#define MDM_SEVERITY_SEVERE         (2)
#endif

#if defined (SEVERITY_FATAL)
#define MDM_SEVERITY_FATAL          (SEVERITY_FATAL)
#else
#define MDM_SEVERITY_FATAL          (3)
#endif

/*!
 *  @ingroup api_mdm_status
 *  @{
 */
typedef uint32_t API_MDM_STATUS;

#define API_MDM_MAX_STRING_LEN              (128)

#define API_MDM_INVALID_VALUE               (0xFFFFFFFFU)

#define API_MDM_INVALID_GENRE_VALUE         (0xFFFF)

#define API_MDM_INVALID_SUB_GENRE_VALUE     (0xFFFF)

#define MDM_CLIENT_NAME             "MDME"

#define API_MDM_MAX_FILE_PATH_LEN           (256)

typedef enum MDM_STATUS
{
    MDM_STATUS_OK                    = 0x0U,     /* Requested operation was successful */
    MDM_STATUS_NOT_OK                = 0x1U,     /* error occurred while executing the request */
    MDM_STATUS_INVALID_PARAMETER     = 0x2U,     /* parameter is not valid for the request */
    MDM_STATUS_NOT_INITIALISED       = 0x3U,     /* MDM Component is not initialised */
    MDM_STATUS_NOT_SUPPORTED         = 0x4U,     /* Requested feature is not supported */
    MDM_STATUS_TIMEOUT               = 0x5U,     /* A timeout occurs for the request - comes in response */
    MDM_STATUS_PARTIAL               = 0x6U,     /* Returned in case of partial retrieval of response */
    MDM_STATUS_REQUEST_IN_PROGRESS      = 0x7U, /* Returned when a request is already in progress for the same request handle*/
    MDM_STATUS_MEMORY_UNAVAILABLE    = 0x8U,     /* If response retrieval fails due to memory unavailability  */
    MDM_STATUS_PARSER_ERROR          = 0x9U,     /* Returned in case of JSON PARSING Error  */
    MDM_STATUS_HTTP_COMM_ERROR       = 0xAU,     /* Returned when error occured during HTTP communication or internal error in HTTP  */
    MDM_STATUS_SERVER_ERROR          = 0xBU,     /* Returned in case CMDC server throws an error while serving the request  */
    MDM_STATUS_UNAVAILABLE           = 0xCU     /* Returned when a CMDC-C is configured as  unavailable  */
}MDM_STATUS;


/*!
 *  Requested operation was successful.
 */
#define API_MDM_STATUS_OK \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE,  MDM_STATUS_OK))

/*!
 *  There was an unknown error occurred while executing the request.
 */
#define API_MDM_STATUS_NOT_OK \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_SEVERE, MDM_STATUS_NOT_OK))

/*!
 *  One of the parameter is not valid for the request. Possible reasons
 *          for this error are:
 *              1. NULL Pointer as parameter,
 *              2. Value out of expected range (especially enumerations values).
 */
#define API_MDM_STATUS_INVALID_PARAMETER \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_SEVERE, MDM_STATUS_INVALID_PARAMETER))


/*!
 *  MDM Component is not initialised
 */
#define API_MDM_STATUS_NOT_INITIALISED \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_SEVERE, MDM_STATUS_NOT_INITIALISED))

/*!
 * Requested feature is not supported
 */
#define API_MDM_STATUS_NOT_SUPPORTED \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_SEVERE, MDM_STATUS_NOT_SUPPORTED))

/*!
 * A timeout occurs during the request
 */
#define API_MDM_STATUS_TIMEOUT \
            (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_SEVERE, MDM_STATUS_TIMEOUT))

/*!
 * Returned in case of partial retrieval of response
 */
#define API_MDM_STATUS_PARTIAL \
         (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_PARTIAL))

/*!
 * Returned when a request is already in progress for the same request handle
 */
#define API_MDM_STATUS_REQUEST_IN_PROGRESS \
         (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_REQUEST_IN_PROGRESS))
/*!
  * If response retrieval fails due to memory unavailability
  */
#define API_MDM_STATUS_MEMORY_UNAVAILABLE \
    (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_MEMORY_UNAVAILABLE))

/*!
  * Returned in case of JSON PARSING Error
  */
#define API_MDM_STATUS_PARSER_ERROR \
    (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_PARSER_ERROR))

/*!
  * Returned when error occured during HTTP communication or internal error in HTTP
  */
#define API_MDM_STATUS_HTTP_COMM_ERROR \
    (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_HTTP_COMM_ERROR))

/*!
  * Returned in case CMDC server throws an error while serving the request
  */
#define API_MDM_STATUS_SERVER_ERROR \
    (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_SERVER_ERROR))

/*!
  * Returned when a CMDC-C is configured as  unavailable
  */
#define API_MDM_STATUS_UNAVAILABLE \
    (MDM_MAKE_COMPONENT_STATUS(MDM_COMP_ID, MDM_IF_ID_GENERAL, \
                MDM_SEVERITY_NONE, MDM_STATUS_UNAVAILABLE))


/* INVALID values for the common properties across several objects */
#define API_MDM_PARENTAL_RATING_INVALID                        (-1)     /*! Range (0...15): From Spec */
#define API_MDM_BROADCAST_DATE_TIME_INVALID                    (-1)     /*! Min - 0, Max - 0X7FFFFFFF */
#define API_MDM_SCORE_INVALID                                  (-1)     /*! Min - 0, Max - 100 */
#define API_MDM_SERIES_ID_EXPIRY_INVALID                       (0U)     /*! Min - 1, Max - 0X7FFFFFFF */
#define API_MDM_CONTENT_ID_EXPIRY_INVALID                      (0U)     /*! Min - 1, Max - 18446744073709551616 */

/* INVALID values for the properties in the CONTENT Object */
#define API_MDM_CONTENT_STAR_RATING_INVALID                    (0U)     /*!<  Min - 1, Max - 5 */
#define API_MDM_CONTENT_DURATION_INVALID                       (-1)     /*!<  Min - 0, Max - 0X7FFFFFFF */
#define API_MDM_CONTENT_END_AVAILABILITY_INVALID               (-1)     /*!<  Min - 0, Max - 0X7FFFFFFF */
#define API_MDM_CONTENT_EPISODE_NUMBER_INVALID                 (0U)     /*!<  Min - 1, Max - 0xFFFFFFFE  */
#define API_MDM_CONTENT_SEASON_NUMBER_INVALID                  (0U)     /*!<  Min - 1, Max - 0xFFFFFFFE  */
#define API_MDM_CONTENT_SERIES_ID_INVALID                      (-1)     /*!<  Min - 0, Max -0X7FFFFFFF */

#define API_MDM_INVALID_HANDLE                                 (0xFFFFFFFFU)  /*!<  invalid handle */
#define API_MDM_INVALID_TAG                                    (0xFFFFFFFFU)  /*!< invalid tag */
#define API_MDM_INVALID_INT_METADATA_PROPERTY                  (-1)    /*!< invalid integer metadata property */
#define API_MDM_INVALID_STRING_METADATA_PROPERTY               (NULL)  /*!< invalid string metadata property */

#define MDM_SAM_ENC_CLIENT_ID                        18
#define MDM_SAM_CLIENT_ID_SQL                        16

/* ENC TOC database name */
#define ENC_TOC_DB_NAME                     "enc_toc.db"

/* ENC SERVICE LOGO TOC database name */
#define ENC_SERVICE_LOGO_TOC_DB_NAME        "service_logo_toc.db"
#define ENC_SERVICE_LOGO_TOC_BKUP_DB_NAME   "service_logo_toc_bkup.db"

/*!======================================================*/
/*  =========EVENTS--(might be common section in near furuture)==========*/
/*  ===================Thumbnail============================*/
/*  ======================================================*/
/*!
 *  @ingroup api_mdm_event
 *  @{
 */
#define API_MDM_EVENT_BASE                      (0x0F000000U)
#define API_MDM_EVENT_MASK                      (0xFF000000UL)

/*!
 * API_MDM_EVENT_DATA_AVAILABLE - event on image acqusition success
 * The payload is API_MDM_PL_DATA_ACQUIRED
 */
#define API_MDM_EVENT_DATA_AVAILABLE                   (API_MDM_EVENT_BASE + 0x01U)

/*!
 * API_MDM_EVENT_DATA_FAILED - event on image acqusition failed
 * The payload is NULL
 */
#define API_MDM_EVENT_DATA_UNAVAILABLE               (API_MDM_EVENT_BASE + 0x02U)


/*!======================================================*/
/*  ==================ENUMERATIONS =========================*/
/*  ==================COMMON[RICHUI/TNL/SL]===================*/
/*  ======================================================*/

/*!
  *   Retrieval source type - for all the data retrieval
  */
typedef enum _API_MDM_RETRIEVAL_SOURCE_
{
   API_MDM_RETRIEVAL_SOURCE_UNDEF   = 0U, /*!<  Undefined value         */
   API_MDM_RETRIEVAL_SOURCE_CMDC    = 1U, /*! retrieval Source CMDC     */
   API_MDM_RETRIEVAL_SOURCE_HTTP    = 2U, /*! retrieval Source HTTP     */
   API_MDM_RETRIEVAL_SOURCE_MRDVR   = 3U, /*! retrieval Source MRDVR    */
   API_MDM_RETRIEVAL_SOURCE_PCDB    = 4U, /*! retrieval Source PCDB     */
   API_MDM_RETRIEVAL_SOURCE_MHC     = 5U, /*! retrieval Source MHC     */
   API_MDM_RETRIEVAL_SOURCE_CACHE   = 6U, /*! retrieval Source CACHE    */
   API_MDM_RETRIEVAL_SOURCE_LAST    = 32U /*!<  Last value              */
}API_MDM_RETRIEVAL_SOURCE;

/*!======================================================*/
/*  ==================ENUMERATIONS - - END====================*/
/*  ==================COMMON[RICHUI/TNL/SL]===================*/
/*  =====================================================*/


/*!======================================================*/
/*  ==================ENUMERATIONS ----RICHUI==================*/
/*  ======================================================*/

/*!
  *   MDM Data Types : Metadata types supported by MDM
 */
typedef enum API_MDM_DATA_TYPE
{
    API_MDM_DATA_TYPE_UNDEF         =   -1,

    API_MDM_DATA_TYPE_BOOL          =   0U,
    API_MDM_DATA_TYPE_INT           =   1U,
    API_MDM_DATA_TYPE_INT_64        =   2U,
    API_MDM_DATA_TYPE_STRING        =   3U,
    API_MDM_DATA_TYPE_LANG          =   4U,
    API_MDM_DATA_TYPE_TIME          =   5U,
    API_MDM_DATA_TYPE_OBJECT        =   6U,

    API_MDM_DATA_TYPE_LAST_VALUE    =   100
}API_MDM_DATA_TYPE;

/*!
  *   Metadata properties : Enumerations for metadata properties that is supported from MDM
 */

typedef enum _API_MDM_METADATA_PROPERTIES_
{
    API_MDM_METADATA_UNDEF                           = -1,    /*!<  Undefined value */

    API_MDM_METADATA_PROPERTIES_START                = 0U,    /*! Start  Range */
    API_MDM_METADATA_BASE_CONTENT_DATA               = 1U,    /*! Basic Content Data  - API_MDM_BASE_CONTENT_DATA */
    API_MDM_METADATA_SYNOPSIS                        = 2U,    /*! Synopsis - String : Min length - 0, Max Length- 255*/
    API_MDM_METADATA_SHORT_SYNOPSIS                  = 3U,    /*! Short Synopsis - String : Min length - 0, Max Length- 255*/
    API_MDM_METADATA_LONG_SYNOPSIS                   = 4U,    /*! Long Synopsis - String : Min length - 0, Max Length- 1300 */
    API_MDM_METADATA_MARKETING_MSG                   = 5U,    /*! Marketing Message - String : Min length - 0, Max Length- 128 */
    API_MDM_METADATA_BROADCASTER                     = 6U,    /*! Broadcaster - String  */
    API_MDM_METADATA_SUBTITLE_LANG_LIST              = 7U,    /*! Subtitle Language  - Array of strings */
    API_MDM_METADATA_KEYWORDS_LIST                   = 8U,    /*! List of Keywords - Array of strings */
    API_MDM_METADATA_AWARDS_LIST                     = 9U,    /*! List of awards - Array of strings */
    API_MDM_METADATA_CRITICS_REVIEW_LIST             = 10U,   /*! Critics Review List - Array of strings */
    API_MDM_METADATA_COPY_PROTECTION                 = 11U,   /*! Copy Protection - API_MDM_COPY_PROTECTION_TYPE */
    API_MDM_METADATA_HDCP                            = 12U,   /*! HDCP - uint8_t */
    API_MDM_METADATA_MACROVISION                     = 13U,   /*! Macrovision - uint8_t */
    API_MDM_METADATA_AUDIO_LANG_LIST                 = 14U,   /*! Audio Lang Details  - Array of strings*/
    API_MDM_METADATA_DRM_FLAGS                       = 15U,   /*! DRM Flags For Content - API_MDM_CONTENT_DRM_FLAGS */
    API_MDM_METADATA_AUDIO_DECRIPTION                = 16U,   /*! Audio Description Available - uint8_t */
    API_MDM_METADATA_CREDIT_MEDIALIST                = 17U,   /*! Credit Media List -  */
    API_MDM_METADATA_SCORE                           = 18U,   /*! Score Details - Integer */
    API_MDM_METADATA_LOCATOR                         = 19U,   /*! Locator - String */
    API_MDM_METADATA_CONTENT_ID_EXPIRY               = 20U,   /*! Content Id Expiry - API_MDM_64BIT_UINT */
    API_MDM_METADATA_SERIES_ID_EXPIRY                = 21U,   /*! Series Id Expiry - API_MDM_64BIT_UINT */
    API_MDM_METADATA_MIXSOURCE                       = 22U,   /*! MixSource - uint8_t */
    API_MDM_METADATA_MIXCONTENTID                    = 23U,   /*! Mix Content Id - INTEGER */
    API_MDM_METADATA_CREDITLIST                      = 24U,   /*! Credit List - API_MDM_CREDIT */
    API_MDM_METADATA_WEBKEY_INFO_LIST                = 25U,   /*! WebKey Info - API_MDM_WEBKEY */
    API_MDM_METADATA_MEDIA_INFO_LIST                 = 26U,   /*! Media Info for Content/Classification/Offer - API_MDM_MEDIA */
    API_MDM_METADATA_COLLAPSING_LOCATOR              = 27U,   /*! Collapsing Locator details  - String */
    API_MDM_METADATA_GENRE_LIST                      = 28U,   /*! Genre details - API_MDM_CONTENT_GENRE_DETAILS */
    API_MDM_METADATA_RELATED_MATERIAL_LIST           = 29U,   /*! List of material related to the content/classification - API_MDM_RELATED_MATERIAL_DETAILS */
    API_MDM_METADATA_ORDERNUM                        = 30U,   /*! Order number / rank associated with the content.  Only applies when sort is 'seq' - Integer*/
    API_MDM_METADATA_SUBTITLE_HOH                    = 31U,   /*! Is subtitles for the hard of hearing available for this content  - uint8_t */
    API_MDM_METADATA_CONTENT_USAGE                   = 32U,   /*! Content usage classification   - API_MDM_CONTENT_USAGE_TYPE */
    API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY       = 33U,   /*! API_MDM_CONTENT_INSTANCE_DELIVERY : can be queried based on offerId*/
    API_MDM_METADATA_BASE_OFFER                      = 34U,   /*! Offer  - API_MDM_BASE_OFFER */
    API_MDM_METADATA_OFFER_FECM                      = 35U,   /*! FECM details - BAse64 encoded uint8_t* */
    API_MDM_METADATA_BASE_CLASSIFICATION             = 36U,   /*! Classification - API_MDM_BASE_CLASSIFICATION*/
    API_MDM_METADATA_CLASSIFICATION_DESCRIPTION      = 37U,   /*! Classification description.*/
    API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME    = 38U,   /*! Soft key (RCU coloured button) name */
    API_MDM_METADATA_CLASSIFICATION_FILTERS          = 39U,   /*! Classification Filter type */
    API_MDM_METADATA_CLASSIFICATION_MEDIALIST        = 40U,   /*! Classification Media List - Deprecated */
    API_MDM_METADATA_OFFER_DRM_FLAGS                 = 41U,   /*! DRM Flags For Offer - API_MDM_OFFER_DRM_FLAGS */
    API_MDM_METADATA_OFFER_FECM_LENGTH               = 42U,   /*! Offer FECM Length - Unsigned char */
    API_MDM_METADATA_CONTENT_URI                     = 43U,   /*! Content URI / Download uri for downloaded content */
    API_MDM_METADATA_CLASSIFICATION_ID               = 44U,   /*! Unique identifier for the locating the classification within the tree */
    API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS  = 45U,   /*! Number of contents in the hierarchy from this classification node */
    API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION = 46U,   /*! Leaf Information */
    API_MDM_METADATA_CATALOGUE_ID                    = 47U,   /*! Catalogue Id  - API_MDM_CATALOGUE_ID */
    API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE        = 48U,   /*! Identifies entry points for the classification schemes  - SystemString*/
    API_MDM_METADATA_EXTENDED_DESCRIPTION            = 49U,   /*! Extended Description - API_MDM_EXTENDED_DESCRIPTION */
    API_MDM_METADATA_OFFER_NAME                      = 50U,   /*! Name of the Offer - SystemString */
    API_MDM_METADATA_OFFER_PRIORITY                  = 51U,   /*! Relative priority of the offer with respect to others for sorting uint16_t */
    API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS     = 52U,   /*! List of classification keys associated to the content - Array of Systemstrings */
    API_MDM_METADATA_CLASSIFICATION_OBJECT           = 53U,   /*! Used to retrieve classification object details within base classification - API_MDM_BASE_CLASSIFICATION */
    API_MDM_METADATA_ONDEMAND_SERVER_OBJECT          = 54U,
    API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER      = 55U,
    API_MDM_METADATA_SERVICE_OBJECT                  = 56U,
    API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME         = 57U,   /*! SYSTEMSTRING_Handle - VOD Asset Provider Name */
    API_MDM_METADATA_OFFER_LASTBUY_DATETIME          = 58U,   /*! SYSTEMTIME_TIMEDATE - Last date-time when this offer can be purchased */
    API_MDM_METADATA_CLASSIFICATION_ID_MAP           = 59U,   /*! Vod classification ID mapping*/
    API_MDM_METADATA_CLASSIFICATION_NODE             = 60U,   /*! Classification node properties like node ID and node path */
    API_MDM_METADATA_SERIES_SEASON_LOCATOR           = 61U,   /*! content locator for season of a series.. */
    API_MDM_METADATA_SERIES_SEASON_EPISODE_LOCATOR   = 62U,   /*! Content locator for episode of a season */
    API_MDM_METADATA_STAR_RATINGS                    = 63U,   /*! Star Ratings - API_MDM_STAR_RATINGS */

    /* DVR Properties Start */
    API_MDM_METADATA_OBJECT_ID                      = 1001U,   /*! SYSTEMSTRING_Handle - Object Id */
    API_MDM_METADATA_PDL_ASSET_ID                   = 1002U,   /*! SYSTEMLOCATOR - PDL Asset Id */
    API_MDM_METADATA_PDL_CATALOGUE_ID               = 1003U,   /*! SYSTEMLOCATOR - PDL Catalogue Id */
    API_MDM_METADATA_PDL_GROUP_ID                   = 1004U,   /*! SYSTEMLOCATOR - Group Id */
    API_MDM_METADATA_PROGRAM_ID                     = 1005U,   /*! SYSTEMLOCATOR -   Unique identifier of the programme event reference */
    API_MDM_METADATA_CHANNEL_NUMBER                 = 1006U,   /*! uint32_t - channel number */
    API_MDM_METADATA_CHANNEL_NAME                   = 1007U,   /*! SYSTEMSTRING_Handle - channel name */
    API_MDM_METADATA_RECORDED_START_DATE_TIME       = 1008U,   /*! SYSTEMTIME_TIMEDATE - Actual recording start time (Seconds)*/
    API_MDM_METADATA_CONTENT_STATUS                 = 1009U,   /*! API_MDM_CONTENT_STATUS - Content Status */
    API_MDM_METADATA_BOOKING_TYPE                   = 1010U,   /*! API_MDM_BOOKING_DETAILS - booking details */
    API_MDM_METADATA_RECORD_STATUS                  = 1011U,   /*! API_MDM_RECORD_DETAILS -  Record Status */
    API_MDM_METADATA_BOOKING_TIME                   = 1012U,   /*! SYSTEMTIME_TIMEDATE -     The time the recording/reminder was booked (Seconds)*/
    API_MDM_METADATA_RECORD_SIZE                    = 1013U,   /*! xuint64_t -  recorded content size in bytes */
    API_MDM_METADATA_RECORDED_DURATION              = 1014U,   /*! uint32_t - actual recorded duration */
    API_MDM_METADATA_LAST_PLAYBACK_POSITION         = 1015U,   /*! xuint64_t - Offset within file reached during last playback */
    API_MDM_METADATA_RECORD_EXCEPTION_CODE          = 1016U,   /*! uint32_t -    The exception code associated with a failed recording
                                                                 * It will be in accordance with the XRECORD_REASON as defined in x37_common.h
                                                                 */
    API_MDM_METADATA_REMINDER_STATUS                = 1017U,   /*! API_MDM_REMINDER_STATE - Reminder state of an event  */
    API_MDM_METADATA_DISK_QUOTA_NAME                = 1018U,   /*! SYSTEMSTRING_Handle -     The name of the disk quota that the recording is assigned to */
    API_MDM_METADATA_RESTRICTED_FLAG                = 1019U,   /*! bool - specifies whether update obeject(meaning properties updation from client) is supported or not */
    API_MDM_METADATA_PLAYING_FLAG                   = 1020U,   /*! bool - is the recorded content playing */
    API_MDM_METADATA_KEEP_FLAG                      = 1021U,   /*! bool - keep flag */
    API_MDM_METADATA_LOCKED_FLAG                    = 1022U,   /*! bool - locked flag */
    API_MDM_METADATA_VIEWED_FLAG                    = 1023U,   /*! bool - Flag denoting whether the event has been viewed  */
    API_MDM_METADATA_DOWNLOAD_STATUS                = 1024U,   /*! API_MDM_DOWNLOAD_STATUS - Download status */
    API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS      = 1025U,   /*! bool - Flag denoting that the playback is available on PDL */
    API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE        = 1026U,   /*! uint32_t -    The exception code associated with a failed download
                                                                 * It will be in accordance with the XRECORD_REASON as defined in x37_common.h
                                                                 */
    API_MDM_METADATA_PURCHASE_INFO                  = 1027U,   /*! API_MDM_PURCHASE_INFO_DETAILS - Purchase Details  */
    API_MDM_METADATA_DISK_ESTIMATED_SIZE            = 1028U,   /*! uint32_t - Disk Size  */
    API_MDM_METADATA_IS_FULLY_VIEWED                = 1029U,   /*! bool -Flag to denote whether the recorded content is fully viewed */
    API_MDM_METADATA_SIGNUP_CRID_INFO               = 1030U,   /*! System String - Crid Information  */
    API_MDM_METADATA_OPPV_OPCODE                    = 1031U,   /*! System String - OPPV code  */
    API_MDM_METADATA_SERVICE_TYPE                   = 1032U,   /*! type of service API_MDM_SERVICE_TYPE */
    API_MDM_METADATA_PDL_CONTENT_TYPE               = 1033U,   /*! API_MDM_PDL_CONTENT_TYPE - PDL Content Type */
    API_MDM_METADATA_SERIES_ID                      = 1034U,   /*! uint32_t - Series ID */
    API_MDM_METADATA_FRIENDLY_NAME                  = 1035U,   /*! SYSTEMSTRING_Handle - Friendly Name for Indentifing Server */
    API_MDM_METADATA_OFFER_ID                       = 1036U,   /*! API_MDM_OFFER_ID - Offer Id */
    API_MDM_METADATA_IS_HEP_PURCHASED               = 1037U,   /*! API_MDM_IS_HEP_PURCHASED - Is Event is Hep Purchased */
    API_MDM_METADATA_REPORTED_VIEWED                = 1038U,   /*! API_MDM_REPORTED_VIEWED - content viewing is repoted */
    API_MDM_METADATA_PROPERTIES_LAST_VALUE          = 65535U   /*! Last Value */
}API_MDM_METADATA_PROPERTIES;


/*!
  *   Service Type
 */
typedef enum _API_MDM_SERVICE_TYPE_
{
    API_MDM_SERVICE_TYPE_UNDEF                              = 0x00U,

    API_MDM_SERVICE_TYPE_DIGITAL_TV                         = 0x01U,
    API_MDM_SERVICE_TYPE_DIGITAL_RADIO                      = 0x02U,
    API_MDM_SERVICE_TYPE_TELETEXT                           = 0x03U,
    API_MDM_SERVICE_TYPE_NVOD_REF                           = 0x04U,
    API_MDM_SERVICE_TYPE_NVOD_TIME_SHIFTED                  = 0x05U,
    API_MDM_SERVICE_TYPE_MOSAIC                             = 0x06U,
    API_MDM_SERVICE_TYPE_PAL_CODED                          = 0x07U,
    API_MDM_SERVICE_TYPE_SECAM_CODED                        = 0x08U,
    API_MDM_SERVICE_TYPE_D2_MAC                             = 0x09U,
    API_MDM_SERVICE_TYPE_FM_RADIO                           = 0x0AU,
    API_MDM_SERVICE_TYPE_NTSC_CODED                         = 0x0BU,
    API_MDM_SERVICE_TYPE_DATA_BROADCAST                     = 0x0CU,

    API_MDM_SERVICE_TYPE_RCS_MAP                            = 0x0EU,
    API_MDM_SERVICE_TYPE_RCS_FLS                            = 0x0FU,
    API_MDM_SERVICE_TYPE_DVB_MHP                            = 0x10U,
    API_MDM_SERVICE_TYPE_MPEG2_HD_DIGITAL_TV                = 0x11U,

    API_MDM_SERVICE_TYPE_AVC_SD_DIGITAL_TV                  = 0x16U,
    API_MDM_SERVICE_TYPE_AVC_SD_NVOD_TIME_SHIFT             = 0x17U,
    API_MDM_SERVICE_TYPE_AVC_SD_NVOD_REFERENCE              = 0x18U,

    API_MDM_SERVICE_TYPE_AVC_HD_DIGITAL_TV                  = 0x19U,
    API_MDM_SERVICE_TYPE_AVC_HD_NVOD_TIME_SHIFTED           = 0x1AU,
    API_MDM_SERVICE_TYPE_AVC_HD_NVOD_REFERENCE              = 0x1BU,
    API_MDM_SERVICE_TYPE_3D_DIGITAL_TV                      = 0x1CU,
    API_MDM_SERVICE_TYPE_3D_NVOD_TIME_SHIFT                 = 0x1DU,
    API_MDM_SERVICE_TYPE_3D_NVOD_REFERENCE                  = 0x1EU,

    API_MDM_SERVICE_TYPE_PURE_INTERACTIVE                   = 0x82U,

    API_MDM_SERVICE_TYPE_RECORDABLE_INTERACTIVE             = 0x92U,

    API_MDM_SERVICE_TYPE_BROADCASTER_DOWNLOAD               = 0xC6U,

    API_MDM_SERVICE_TYPE_MULTIFEED_TYPE_1                   = 0xD3U,

    API_MDM_SERVICE_TYPE_MULTIFEED_TYPE_2                   = 0xD4U,

    API_MDM_SERVICE_TYPE_LAST                               = 0xFFFFFFFFU
}API_MDM_SERVICE_TYPE;


/*!
 *   Type of Booking
 */
typedef enum _API_MDM_BOOKING_TYPE_
{
    API_MDM_BOOKING_TYPE_UNDEF,                 /*!< @brief Undefined booking type */

    API_MDM_BOOKING_TYPE_REMINDER,              /*!< @brief Booked For Reminder */
    API_MDM_BOOKING_TYPE_RECORD,                /*!< @brief Booked For Recording */
    API_MDM_BOOKING_TYPE_SOFTWARE_DOWNLOAD,     /*!< @brief Booked For Software Download */
    API_MDM_BOOKING_TYPE_DOWNLOAD,              /*!< @brief Booked For PDL download */

    API_MDM_BOOKING_TYPE_LAST                   /*!< @brief Last Value Of Booking type */
}API_MDM_BOOKING_TYPE;


/*!
 *   Base Type
 */
typedef enum _API_MDM_BASE_TYPE_
{
    API_MDM_BASE_TYPE_UNDEF,                /*!< @brief Undefined BASE TYPE */

    API_MDM_BASE_TYPE_TIMER,                /*!< @brief Time based */
    API_MDM_BASE_TYPE_EPG,                  /*!< @brief Event based */
    API_MDM_BASE_TYPE_DOWNLOAD,             /*!< @brief Download */
    API_MDM_BASE_TYPE_AUTOTUNE,             /*!< @brief Autotune */

    API_MDM_BASE_TYPE_LAST                  /*!< @brief Last value of record status */
}API_MDM_BASE_TYPE;

/*!
 *   Booking Source
 */
typedef enum _API_MDM_BOOKING_SOURCE_
{
    API_MDM_BOOKING_SOURCE_UNDEF,               /*!< @brief Undefined Booking Source */

    API_MDM_BOOKING_SOURCE_USER,                /*!< @brief Booked By User */
    API_MDM_BOOKING_SOURCE_REMOTE,              /*!< @brief Booked Remotely */
    API_MDM_BOOKING_SOURCE_BOOKABLE_PROMO,       /*!< @brief Promo booking */
    API_MDM_BOOKING_SOURCE_PUSH_SIGNUP,         /*!< @brief Push */
    API_MDM_BOOKING_SOURCE_SERIES_SIGNUP,       /*!< @brief Series */
    API_MDM_BOOKING_SOURCE_TIME_BASED_SIGNUP,   /*!< @brief Time Based */
    API_MDM_BOOKING_SOURCE_DYNAMIC,             /*!< @brief Dynamic */

    API_MDM_BOOKING_SOURCE_LAST                  /*!< @brief Last value of Booking Source */
}API_MDM_BOOKING_SOURCE;

/*!
 *   Status of the recording
 */
typedef enum _API_MDM_RECORD_STATUS_
{
    API_MDM_RECORD_STATUS_UNDEF,                /*!< @brief Undefined record status */

    API_MDM_RECORD_STATUS_BOOKED,               /*!< @brief Booked For Recording */
    API_MDM_RECORD_STATUS_STARTING,             /*!< @brief Starting Record Process */
    API_MDM_RECORD_STATUS_RECORDING,            /*!< @brief Currently recording */
    API_MDM_RECORD_STATUS_STOPPING,             /*!< @brief Stopping Record Process */
    API_MDM_RECORD_STATUS_FINISHED,             /*!< @brief Finished Recording */
    API_MDM_RECORD_STATUS_SUSPENDED,            /*!< @brief Temporarily Suspended */
    API_MDM_RECORD_STATUS_FAILED,               /*!< @brief Recording Failed */

    API_MDM_RECORD_STATUS_LAST                  /*!< @brief Last value of record status */
}API_MDM_RECORD_STATUS;

/*!
 *  Status of the content in the recording
 */
typedef enum _API_MDM_CONTENT_STATUS_
{
    API_MDM_CONTENT_STATUS_UNDEF,               /*!< @brief Undefined content status*/

    API_MDM_CONTENT_STATUS_NO_CONTENT,          /*!< @brief No content available */
    API_MDM_CONTENT_STATUS_PARTIAL,             /*!< @brief Only part of conmtent is available */
    API_MDM_CONTENT_STATUS_ALL,                 /*!< @brief All content so far is available */
    API_MDM_CONTENT_STATUS_CORRUPTED,           /*!< @brief Content is corrupted and cannot be accessed */

    API_MDM_CONTENT_STATUS_LAST                 /*!< @brief Last content status */
}API_MDM_CONTENT_STATUS;

/*!
 *  Reminder State of an event
 */
typedef enum _API_MDM_REMINDER_STATE_
{
    API_MDM_REMINDER_STATE_UNDEF,                   /*!< @brief Undefined reminder state */

    API_MDM_REMINDER_STATE_SCHEDULED_FOR_REMINDER,  /*!< @brief Booked for reminder */
    API_MDM_REMINDER_STATE_REMINDER_TRIGGERED,      /*!< @brief Reminder has been initiated */
    API_MDM_REMINDER_STATE_REMINDER_ENDED,          /*!< @brief Reminder Ended */

    API_MDM_REMINDER_STATE_LAST                     /*!< @brief Last reminder state*/
}API_MDM_REMINDER_STATE;


/*!
 *  PDL Download Status
 */
typedef enum _API_MDM_DOWNLOAD_STATUS_
{
    API_MDM_DOWNLOAD_STATUS_UNDEF,                  /*!< @brief Undefined download status */

    API_MDM_DOWNLOAD_STATUS_SCHEDULED,              /*!< @brief booked for download */
    API_MDM_DOWNLOAD_STATUS_STARTING,               /*!< @brief download started */
    API_MDM_DOWNLOAD_STATUS_DOWNLOADING,            /*!< @brief download in progress */
    API_MDM_DOWNLOAD_STATUS_STOPPING,               /*!< @brief Download is Ending */
    API_MDM_DOWNLOAD_STATUS_ENDED,                  /*!< @brief Download has ended */
    API_MDM_DOWNLOAD_STATUS_SUSPENDED,              /*!< @brief Temporarily Suspended */
    API_MDM_DOWNLOAD_STATUS_FAILED,                 /*!< @brief Download Failed */

    API_MDM_DOWNLOAD_STATUS_LAST                    /*!< @brief Last download status */
}API_MDM_DOWNLOAD_STATUS;


/*!   Request response type
 * Retrieval type to be set for every request made
 */
typedef enum  _API_MDM_RETRIEVAL_TYPE_
{
    API_MDM_RETRIEVAL_TYPE_UNDEF                      = -1,  /*!<  Undefined value */
    API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL      = 0U,  /*!<  Classification detail request/response type */
    API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY   = 1U,  /*!<  Classification hierarchy request/response type */
    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL             = 2U,  /*!<  Content detail request/response type */
    API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY           = 3U,  /*!<  Content delivery request/response type */
    API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER              = 4U,  /*!<  Content group member request/response type */
    API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST         = 5U,  /*!<  Content next group member request/response type */
    API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID               = 6U,  /*!<  Content next group member request/response type */
    API_MDM_RETRIEVAL_TYPE_CONTENT_LIST               = 7U,  /*!<  Content List for Other Identifier */
    API_MDM_RETRIEVAL_TYPE_SERVICE_LIST               = 8U,  /*!<  Service list for channel logo */
    API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL                 = 9U,
    API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP   = 10U, /*!<  Retrieve classification ID's belongs to a classification key*/
    API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH      = 11U, /*!<  Request classifications according to a classification search */
    API_MDM_RETRIEVAL_TYPE_LAST                       = 64U  /*!<  Last value */
}API_MDM_RETRIEVAL_TYPE;


/*
 * Configuration type of the request
*/
typedef enum _API_MDM_REQUEST_CONFIG_TYPE_
{
   API_MDM_REQUEST_CONFIG_TYPE_UNDEF         = -1,    /*!<  Undefined value */
   API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS = 0U,    /*!< Parameter type of struct API_MDM_REQUEST_CONFIG_PARAMS */
   API_MDM_REQUEST_CONFIG_TYPE_LAST          = 8U     /*!<  Last value */
}API_MDM_REQUEST_CONFIG_TYPE;



/* Set type indicates whether to set or reset the values
 * Used for configuring / reconfiguring the filter params
 */
typedef enum _API_MDM_SET_TYPE_
{
    API_MDM_SET_TYPE_UNDEF       = -1,    /*!<  Undefined value                           */
    API_MDM_SET_TYPE_SET         = 0U,    /*! Flag to identify to SET the FILTER/SORT Params       */
    API_MDM_SET_TYPE_CLEAR       = 1U,    /*! Flag to identify to CLEAR the FILTER/SORT Params     */
    API_MDM_SET_TYPE_LAST_VALUE  = 4U     /*!<  Last value                             */
}API_MDM_SET_TYPE;



/* List of enumerations to be set for every request made
 *  Based on the filter type mentioned the data is retrieved from the server
 *  This filter types are for the metdata properties
*/
typedef enum _API_MDM_FILTER_TYPE_
{
    API_MDM_FILTER_TYPE_UNDEF                = -1, /*!<  Undefined value                                                         */
    API_MDM_FILTER_TYPE_CONTENT_ID           = 0U, /*! Deprecated - Content or content instance for which to retrieve the associated offers / content details            */
    API_MDM_FILTER_TYPE_CONTENT_INSTANCE_ID  = 1U, /*! Deprecated - Content ID to retrieve the detail for                                              */
    API_MDM_FILTER_TYPE_OFFER_ID             = 2U, /*! Offer ID to request properties for                                              */
    API_MDM_FILTER_TYPE_GROUP_ID             = 3U, /*! Deprecated - Null Terminated String - Content group ID to retrieve the members for                                       */
    API_MDM_FILTER_TYPE_LANGUAGE             = 4U, /*! ISO-639-2 3 letters language code - classification detail                                */
    API_MDM_FILTER_TYPE_CURRENCY             = 5U, /*! The currency for which to return the price - content offer                                  */
    API_MDM_FILTER_TYPE_CA_SYSTEMID          = 6U, /*! Identifies the CA system to return the offers for -content offer                            */
    API_MDM_FILTER_TYPE_CLASSIFICATION_ID    = 7U, /*! Unique Classification identifier - Systemlocator */
    API_MDM_FILTER_TYPE_SKIP_INDEX           = 8U, /*! Number of Contents / Offers to skip from the located content.- Offer                        */
    API_MDM_FILTER_TYPE_COUNT                = 9U, /*! Number of offers / Contents to return                                           */
    API_MDM_FILTER_TYPE_LOCATOR              = 10U,   /*! Returns services (and events within the window) from this Service locator.                     */
    API_MDM_FILTER_TYPE_ADULT_FLAG           = 11U,   /*! Filter classification / content based on their adult flag - (content list) classification Hierarchy        */
    API_MDM_FILTER_TYPE_PARENTALRATING       = 12U,   /*! Filter classification / content based on their parental rating - (content list) classification Hierarchy      */
    API_MDM_FILTER_TYPE_CATALOGUE_ID         = 13U,   /*! Catalogue identifier - Classification detail / hierarchy                                 */
    API_MDM_FILTER_TYPE_EXPAND_LEVELS        = 14U,   /*! Number of level to expand the tree of classifications in the hierarchy                         */
    API_MDM_FILTER_TYPE_PROFILE_ID           = 15U,   /*! Unique identifier for a customer's user profile */
    API_MDM_FILTER_TYPE_REGION_ID            = 16U,   /*! Unique identifier Region ID - System String */
    API_MDM_FILTER_TYPE_CLASSIFICATION_KEY   = 17U, /*! Classification key  to retrieve the detail for - Classification detail */
    API_MDM_FILTER_TYPE_VERSION              = 18U,  /*! STB's software version */
    API_MDM_FILTER_TYPE_OTHER_IDENTIFIER     = 19U, /*! Null Terminated String: Format content_id~instance_id  */
    API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER   = 20U, /*!  Null Terminated String: Format content_id~instance_id */
    API_MDM_FILTER_TYPE_CLASSIFICATION_TYPE  = 21U, /*!  Classification Type - Integer value */
    API_MDM_FILTER_TYPE_IS_PURCHASABLE       = 22U, /*!  To retrieve all Purchasable assets */ /* ULive01469255 */
    API_MDM_FILTER_TYPE_LOCATION_ID          = 23U, /*!  Location Id */
    API_MDM_FILTER_TYPE_METADATA_ORIGIN      = 24U, /*!   */
    API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_STRING  = 25U, /*! Classification string to retrieve the detail for - Classification Search */
    API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD   = 26U, /*! Classification field to retrieve the detail for - Classification Search */
    API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX  = 27U, /*! Classification prefix to retrieve the detail for - Classification Search */
    API_MDM_FILTER_TYPE_LAST_VALUE           = 64U /*!<  Last value                                                           */
}API_MDM_FILTER_TYPE;

/*  List of enumerations to be set for every request made
 *  type of Sorts - Currently MDM supports Sort for Offers
*/
typedef enum _API_MDM_SORT_TYPE_
{
    API_MDM_SORT_TYPE_UNDEF             = -1, /*!<  Undefined value */

    API_MDM_SORT_TYPE_PRIORITY          = 0U, /*! Sort based on priority */
    API_MDM_SORT_TYPE_EXPIRY_DATE_TIME  = 1U, /*! Sort based on expiryDateTime */

    API_MDM_SORT_TYPE_LAST_VALUE        = 64U /*!<  Last value */
}API_MDM_SORT_TYPE;

/*  Sort Order - Ascending /Descending
*/
typedef enum _API_MDM_SORT_ORDER_
{
    API_MDM_SORT_ORDER_UNDEF         = -1, /*!<  Undefined value */

    API_MDM_SORT_ORDER_ASCENDING     = 0U, /*! Indicates the sort order is ascending. */
    API_MDM_SORT_ORDER_DESCENDING    = 1U, /*! Indicates the sort order is descending */

    API_MDM_SORT_ORDER_LAST_VALUE    = 64U /*!<  Last value */
}API_MDM_SORT_ORDER;

/*!   Error Ids as found in response
 * The error ID is notified in response callback
 *    NOTE: Values defined based on head-end spec,
 *    Any change / additions to be cross verified with Specficication
 */
typedef enum _API_MDM_ERROR_ID_
{
    /* For MRDVR, the UPNP error codes are in the range of
     * (-100) to (-911) as defined in upnp.h
     */

    /* CMDC Response Error Codes */
    API_MDM_ERROR_ID_UNDEF                         = -1,    /*!<  Undefined ERROR_ID */
    API_MDM_ERROR_ID_GENERAL                       = 0U,    /*!<  an unknown and unrecoverable error occurred                    */
    API_MDM_ERROR_ID_BAD_REQUEST                   = 1U,    /*!<  the request contained incorrect or missing mandatory parameters.     */
    API_MDM_ERROR_ID_DATA_COMMS_ERROR              = 2U,    /*!<  an error occurred when tried to communicate with external systems.      */
    API_MDM_ERROR_ID_DATA_UNAVAILABLE              = 3U,    /*!<  the request was for an unknown resource.                    */
    API_MDM_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR   = 4U,    /*!<  The request failed to be executed on the PENG.                 */
    API_MDM_ERROR_ID_OFFER_EXPIRED                 = 5U,    /*!< @brief Indicates offer price expired. */
    API_MDM_ERROR_ID_OFFER_ALREADY_RESERVED        = 6U,    /*!< @brief Indicates offer already reserved . */
    API_MDM_ERROR_ID_OFFER_ALREADY_ENTITLED        = 7U,    /*!< @brief Indicates offer already entitled */
    API_MDM_ERROR_ID_CMDC_SERVER_BUSY              = 8U,    /*!< @brief Indicates Server too busy */
    API_MDM_ERROR_ID_EXT_HTTP_COULDNT_RESOLVE_HOST  = 9U, /*!< @brief Couldn't resolve host name */
    API_MDM_ERROR_ID_EXT_HTTP_COULDNT_CONNECT = 10U,/*!< @brief Couldn't connect to server */

    /* For MRDVR, the UPNP SOAP error codes are in the range of
     * (401) to (501) as defined in upnp.h
     */

    API_MDM_ERROR_ID_LAST                          = 65535U /*!<  Last value                                         */
}API_MDM_ERROR_ID;


/*!
 *  The error source as defined in head-end spec
 *  The error source notification are part of response callback
 */
typedef enum _API_MDM_ERROR_SOURCE_
{
    API_MDM_ERROR_SOURCE_UNDEF         = -1, /*!<  Undefined value                                    */
    API_MDM_ERROR_SOURCE_CDMC          = 0U, /*!<  Indicates the source of the failure is either internal to CMDC.      */
    API_MDM_ERROR_SOURCE_TWC           = 1U, /*!<  Indicates the source of the failure is the Two Way Catalogue.     */
    API_MDM_ERROR_SOURCE_P_ENGINE      = 2U, /*!<  Indicates the source of the failure is the promotions engine.     */
    API_MDM_ERROR_SOURCE_R_ENGINE      = 3U, /*!<  Indicates the source of the failure is the recommendations engine.   */
    API_MDM_ERROR_SOURCE_TRAXIS_WEB    = 4U, /*!<  Indicates the source of the failure is Traxis.Web.                */
    API_MDM_ERROR_SOURCE_HOME_NETWORK  = 5U, /*!<  Indicates the source of the failure is Home Network Server */
    API_MDM_ERROR_SOURCE_LAST          = 32U /*!<  Last value                                      */
}API_MDM_ERROR_SOURCE;


/*!
  *   Audio type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change  / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_AUDIO_TYPE_
{
    API_MDM_AUDIO_TYPE_UNDEF              = 0U,    /*!<  Undefined value                  */
    API_MDM_AUDIO_TYPE_NO_SOUND           = 0x1U,  /*!<  Indicates audio has No sound        */
    API_MDM_AUDIO_TYPE_MONO               = 0x2U,  /*!<  Indicates audio type is Mono        */
    API_MDM_AUDIO_TYPE_STEREO             = 0x4U,  /*!<  Indicates audio type is Stereo         */
    API_MDM_AUDIO_TYPE_SURROUND           = 0x8U,  /*!<  Indicates audio type is Surround       */
    API_MDM_AUDIO_TYPE_DOLBY_DIGITAL      = 0x10U, /*!<  Indicates audio type is Dolby digital     */
    API_MDM_AUDIO_TYPE_DOLBY_PROLOGIC     = 0x20U, /*!<  Indicates audio type is Prologic       */
    API_MDM_AUDIO_TYPE_MOVIE_THEATRE      = 0x40U, /*!<  Indicates audio type is Movie theatre  */
    API_MDM_AUDIO_TYPE_DOLBY_DIGITAL_PLUS = 0x80U, /*!<  Indicates audio type is Dolby digital Plus     */
    API_MDM_AUDIO_TYPE_LAST_VALUE         = 0xFFU  /*!<  Last value                            */
}API_MDM_AUDIO_TYPE;


/*!
 * Aspect Ratio - of the content
 * The Values are as defined in head-end spec
 * NOTE: Any change / additions in values has to be
 * cross verified with headend spec
 */
typedef enum _API_MDM_ASPECT_RATIO_
{
    API_MDM_ASPECT_RATIO_UNDEF         = 0U,    /*!<  Undefined value      */
    API_MDM_ASPECT_RATIO_4_3           = 0x1U,  /*! Aspect ratio 4:3       */
    API_MDM_ASPECT_RATIO_16_9          = 0x2U,  /*!Aspect ratio 16:9       */
    API_MDM_ASPECT_RATIO_LAST_VALUE    = 32U    /*!<  Last value        */
}API_MDM_ASPECT_RATIO;


/*!
  *   Video format - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CONTENT_VIDEO_FORMAT_
{
    API_MDM_CONTENT_VIDEO_FORMAT_UNDEF           = 0U,    /*!<  Undefined value       */
    API_MDM_CONTENT_VIDEO_FORMAT_SD              = 0x1U,  /*! Video format SD         */
    API_MDM_CONTENT_VIDEO_FORMAT_HD              = 0x2U,  /*! Video format HD         */
    API_MDM_CONTENT_VIDEO_FORMAT_3D              = 0x4U,  /*! Video format 3D         */
    API_MDM_CONTENT_VIDEO_FORMAT_UHD_4K          = 0x8U,  /*! Video format UHD 4k     */
    API_MDM_CONTENT_VIDEO_FORMAT_UHD_HDR10       = 0x10U, /*! Video format UHD HDR10  */
    API_MDM_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS  = 0x20U, /*! Video format UHD HDR10+ */
    API_MDM_CONTENT_VIDEO_FORMAT_UHD_HLG         = 0x40U, /*! Video format UHD HLG    */
    API_MDM_CONTENT_VIDEO_FORMAT_LAST_VALUE      = 0xFFU  /*!<  Last value            */
}API_MDM_CONTENT_VIDEO_FORMAT;


/*!
  *   Type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
*/
typedef enum _API_MDM_CONTENT_TYPE_
{
    API_MDM_CONTENT_TYPE_UNDEF               = 0U, /*!<  Undefined value                  */
    API_MDM_CONTENT_TYPE_INSTANCE            = 1U, /*!<  Content type is Instance            */
    API_MDM_CONTENT_TYPE_GROUP               = 2U, /*!<  Content type is Group            */
    API_MDM_CONTENT_TYPE_COLLAPSED_INSTANCE  = 3U, /*!<  Content type is Collapsed instance     */
    API_MDM_CONTENT_TYPE_LAST_VALUE          = 64U /*!<  Last value                    */
}API_MDM_CONTENT_TYPE;


/*!
  *   Source - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CONTENT_SOURCE_TYPE_
{
    API_MDM_CONTENT_SOURCE_TYPE_UNDEF     = 0x0U, /*!<  Undefined value            */
    API_MDM_CONTENT_SOURCE_TYPE_VOD       = 0x1U, /*!<  Content source is VOD      */
    API_MDM_CONTENT_SOURCE_TYPE_LTV       = 0x2U, /*!<  Content source is Local TV    */
    API_MDM_CONTENT_SOURCE_TYPE_WIDGET    = 0x4U, /*!<  Content source is Wideget  */
    API_MDM_CONTENT_SOURCE_TYPE_PDL       = 0x8U, /*!<  Content source is PDL      */
    API_MDM_CONTENT_SOURCE_TYPE_XPUSH     = 0x10U, /*!<  Content source is XPUSH       */
    API_MDM_CONTENT_SOURCE_TYPE_PVR       = 0x20U, /*!<  Content source is User Recorded       */
    API_MDM_CONTENT_SOURCE_TYPE_HN        = 0x40U, /*!<  Content source is HN       */
    API_MDM_CONTENT_SOURCE_TYPE_GROUP     = 0x80U, /*!<  Content source is Group       */

    API_MDM_CONTENT_SOURCE_TYPE_LASTVALUE = 16U /*!<  Last value              */
}API_MDM_CONTENT_SOURCE;


/*!
  *   Group Type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CONTENT_GROUP_TYPE_
{
    API_MDM_CONTENT_GROUP_TYPE_UNDEF      = 0U, /*!<  Undefined value                           */
    API_MDM_CONTENT_GROUP_PUSH            = 0x1U, /*!<  Indicates this content belongs to a Push           */
    API_MDM_CONTENT_GROUP_SERIES          = 0x2U, /*!<  Indicates this content belongs to a Series         */
    API_MDM_CONTENT_GROUP_PRESENTATION    = 0x4U, /*!<  Indicates this content belongs to a group Presentaion    */
    API_MDM_CONTENT_GROUP_SHOW            = 0x8U, /*!<  Indicates this content belongs to group Show          */
    API_MDM_CONTENT_GROUP_TYPE_LAST_VALUE = 0xFFFFFFFFU /*!<  Last value                             */
}API_MDM_CONTENT_GROUP_TYPE;


/*!
  *   Copy protection type - of the content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_COPY_PROTECTION_TYPE_
{
    API_MDM_COPY_PROTECTION_TYPE_UNDEF          = 0U, /*!<  Undefined value   */
    API_MDM_COPY_PROTECTION_TYPE_COPY_FREELY    = 1U, /*! COPY FREELY      */
    API_MDM_COPY_PROTECTION_TYPE_COPY_NO_MORE   = 2U, /*! COPY NO MORE  */
    API_MDM_COPY_PROTECTION_TYPE_COPY_ONCE      = 3U, /*! COPY ONCE     */
    API_MDM_COPY_PROTECTION_TYPE_COPY_NEVER     = 4U, /*! COPY NEVER       */
    API_MDM_COPY_PROTECTION_TYPE_LAST_VALUE     = 32U /*!<  Last value     */
}API_MDM_COPY_PROTECTION_TYPE;


/*!
  *   Media type - content/credit/classification/offer
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_MEDIA_TYPE_
{
    API_MDM_MEDIA_TYPE_UNDEF           = 0U, /*!<  Undefined value      */
    API_MDM_MEDIA_TYPE_POSTER          = 1U, /*!<  Poster image type    */
    API_MDM_MEDIA_TYPE_TRAILER         = 2U, /*!<  Trailer type         */
    API_MDM_MEDIA_TYPE_BOX_COVER       = 3U, /*!<  Box Cover type       */
    API_MDM_MEDIA_TYPE_CHANNEL_LOGO    = 3U, /*!<  Box Cover/Channel Logo are same. we are using channel logo
                                              *    just for readability purpose */
    API_MDM_MEDIA_TYPE_THUMBNAIL       = 4U, /*!<  Thumbnail type       */
    API_MDM_MEDIA_TYPE_BARKER_CHANNEL  = 5U, /*!<  Barker channel       */
    API_MDM_MEDIA_TYPE_HELP_VIDEO      = 6U, /*!<  Help Video           */
    API_MDM_MEDIA_TYPE_THEATRE         = 7U, /*!<  Theatre logo         */
    API_MDM_MEDIA_TYPE_ENHANCED_CHANNEL_LOGO  = 10U, /*!<  logo highlighted         */
    /* Constants 8 to 11, viz. PROVIDER_LOGO, LOGO, LOGO_HIGHLIGHTED & ARR are not used by Evolution. */
    API_MDM_MEDIA_TYPE_SVOD            = 12U, /*!<  SVOD Classification Media         */
    API_MDM_MEDIA_TYPE_TSTV            = 13U, /*!<  TSTV Classification Media         */
    API_MDM_MEDIA_TYPE_TITLE_POSTER     = 15U, /*!<  Title Poster         */
    API_MDM_MEDIA_TYPE_LAST            = 64U /*!<  Last value           */
}API_MDM_MEDIA_TYPE;


/*!
  *   delivery type - for content
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CONTENT_DELIVERY_TYPE_
{
    API_MDM_CONTENT_DELIVERY_TYPE_UNDEF         = 0U,    /*!<  Undefined value         */
    API_MDM_CONTENT_DELIVERY_TYPE_DVB           = 1U,    /*! Delivery Type : DVB       */
    API_MDM_CONTENT_DELIVERY_TYPE_NDSABR        = 2U,    /*! Delivery Type : NDSABR       */
    API_MDM_CONTENT_DELIVERY_TYPE_PDL           = 3U,    /*! Delivery Type : PDL       */
    API_MDM_CONTENT_DELIVERY_TYPE_VODRTSP       = 4U,    /*! Delivery Type : VODRTSP   */
    API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK  = 5U,    /*! Delivery Type : Home Network   */
    API_MDM_CONTENT_DELIVERY_TYPE_SMOOTHABR     = 6U,    /*! Delivery Type : SMOOTHABR       */
    API_MDM_CONTENT_DELIVERY_TYPE_HLSABR        = 7U,    /*! Delivery Type : HLSABR       */
    API_MDM_CONTENT_DELIVERY_TYPE_LAST_VALUE    = 32U    /*!<  Last value           */
}API_MDM_CONTENT_DELIVERY_TYPE;


/*!
  *   Credit type
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CREDIT_TYPE_
{
    API_MDM_CREDIT_TYPE_UNDEF                 = 0U,  /*!<  Undefined value                  */
    API_MDM_CREDIT_TYPE_ACTOR                 = 1U,  /*!<  Indicates Credits type is Actor        */
    API_MDM_CREDIT_TYPE_DIRECTOR              = 2U,  /*!<  Indicates Credits type is Director     */
    API_MDM_CREDIT_TYPE_PRODUCER              = 3U,  /*!<  Indicates Credits type is producer        */
    API_MDM_CREDIT_TYPE_WRITER                = 4U,  /*!<  Indicates Credits type is writer     */
    API_MDM_CREDIT_TYPE_MUSIC_GROUP           = 5U,  /*!<  Indicates Credits type is music group        */
    API_MDM_CREDIT_TYPE_EDITOR_IN_CHIEF       = 6U,  /*!<  Indicates Credits type is editor in chief     */
    API_MDM_CREDIT_TYPE_CINEMATOGRAPHY        = 7U,  /*!<  Indicates Credits type is cinematography        */
    API_MDM_CREDIT_TYPE_SCREENPLAY            = 8U,  /*!<  Indicates Credits type is screenplay     */
    API_MDM_CREDIT_TYPE_PRODUCTION_COMPANY    = 9U,  /*!<  Indicates Credits type is production company        */
    API_MDM_CREDIT_TYPE_ASSISTANT_DIRECTOR    = 10U, /*!<  Indicates Credits type is assistant director     */
    API_MDM_CREDIT_TYPE_GUEST                 = 11U, /*!<  Indicates Credits type is guest        */
    API_MDM_CREDIT_TYPE_LAST                  = 64U  /*!<  Last value                    */
}API_MDM_CREDIT_TYPE;


/*!
  *   Type of classification
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CLASSIFICATION_TYPE_
{
    API_MDM_CLASSIFCATION_TYPE_UNDEF                        = 0U, /*!<  Undefined value                     */
    API_MDM_CLASSIFCATION_TYPE_GENRE                        = 1U, /*!<  Classification based on Genre             */
    API_MDM_CLASSIFCATION_TYPE_CONTENT_TYPE                 = 2U, /*! Classification based on   Content type         */
    API_MDM_CLASSIFCATION_TYPE_CREDITS                      = 3U, /*! Classification based on   Credits           */
    API_MDM_CLASSIFCATION_TYPE_RANKING                      = 4U, /*! Classification based on   Rankings          */
    API_MDM_CLASSIFCATION_TYPE_PARENTAL_RATING              = 5U, /*! Classification based on   Parental Rating      */
    API_MDM_CLASSIFCATION_TYPE_LABEL                        = 6U,   /*! Classification based on  Label              */
    API_MDM_CLASSIFCATION_TYPE_AZ                           = 7U,   /*! Classification based on     AZ                  */
    API_MDM_CLASSIFCATION_TYPE_MEDIA                        = 8U,   /*! Classification based on     Media               */
    API_MDM_CLASSIFCATION_TYPE_RANK                         = 9U,   /*! Classification based on Rank                */
    API_MDM_CLASSIFCATION_TYPE_EDITORIALLY_CONTROLLED       = 10U,  /*! Classification based on  Editorially Controlled     */
    API_MDM_CLASSIFCATION_TYPE_BUTTON                       = 11U,  /*! Classification based on     Button              */
    API_MDM_CLASSIFCATION_TYPE_LISTING                      = 12U,  /*! Classification based on     Listing             */
    API_MDM_CLASSIFCATION_TYPE_PROVIDE_GROUP                = 13U,  /*! Classification based on     Group               */
    API_MDM_CLASSIFCATION_TYPE_ASK_PARENT                   = 14U,   /*! Classification based on  Ask Parent         */
    API_MDM_CLASSIFCATION_TYPE_RECOMMENDATIONS              = 20U,  /*! Classification based on  Recommendations        */
    API_MDM_CLASSIFCATION_TYPE_BARKER                       = 21U,  /*! Classification based on  Barker                 */
    API_MDM_CLASSIFCATION_TYPE_PROMOTIONS                   = 22U,  /*! Classification based on  Promotions             */
    API_MDM_CLASSIFCATION_TYPE_PERSONALISED_RECOMMENDATION  = 23U,  /*! Classification based on  Personalised Recommendation */
    API_MDM_CLASSIFCATION_TYPE_FILTER                       = 24U,  /*! Classification based on  Filter Type             */
    API_MDM_CLASSIFCATION_TYPE_TAGS                         = 25U,  /*! Classification based on  Tags             */
    API_MDM_CLASSIFCATION_TYPE_WISH_LIST                    = 48U,  /*! Classification based on  whish list             */ 
    API_MDM_CLASSIFCATION_TYPE_CUSTOM_54                    = 54U,  /*! Classification based on  Project specific usage  */
    API_MDM_CLASSIFICATION_TYPE_LAST                        = 128U   /*!<  Last value                       */
}API_MDM_CLASSIFICATION_TYPE;


/*!
  *   Content Usage Type
  *   The Values are as defined in head-end spec
  *   NOTE: Any change / additions in values has to be
  *   cross verified with headend spec
  */
typedef enum _API_MDM_CONTENT_USAGE_TYPE_
{
    API_MDM_CONTENT_USAGE_TYPE_UNDEF         = 0U, /*!<  Undefined value      */
    API_MDM_CONTENT_USAGE_TYPE_TRAILER       = 1U, /*!<  Trailer           */
    API_MDM_CONTENT_USAGE_TYPE_MAIN_FEATURE  = 2U, /*!<  Main Feature      */
    API_MDM_CONTENT_USAGE_TYPE_LAST          = 32U /*!<  Last value        */
}API_MDM_CONTENT_USAGE_TYPE;


/*!
  *   Parental Rating Schemes
  */
typedef enum _API_MDM_PARENTAL_RATING_SCHEME_
{
   API_MDM_PARENTAL_RATING_SCHEME_UNDEF     = 0U, /*!<  Undefined value         */

   API_MDM_PARENTAL_RATING_SCHEME_DVB       = 1U, /*!< @brief parental rating scheme dvb */
   API_MDM_PARENTAL_RATING_SCHEME_MPAA      = 2U, /*!< @brief parental rating scheme mpaa */
   API_MDM_PARENTAL_RATING_SCHEME_USTV      = 3U, /*!< @brief parental rating scheme ustv */
   API_MDM_PARENTAL_RATING_SCHEME_OFRB      = 4U, /*!< @brief parental rating scheme ofrb */
   API_MDM_PARENTAL_RATING_SCHEME_CSTV      = 5U, /*!< @brief parental rating scheme cstv */
   API_MDM_PARENTAL_RATING_SCHEME_FCTV      = 6U, /*!< @brief parental rating scheme fctv */
   API_MDM_PARENTAL_RATING_SCHEME_RQC       = 7U, /*!< @brief parental rating scheme rqc */
   API_MDM_PARENTAL_RATING_SCHEME_CUSTOM    = 8U, /*!< @brief parental rating scheme custom */
   API_MDM_PARENTAL_RATING_SCHEME_XSI       = 9U, /*!< @brief parental rating scheme xsi */
   API_MDM_PARENTAL_RATING_SCHEME_CCNR      = 10U, /*!< @brief parental rating scheme ccnr */

   API_MDM_PARENTAL_RATING_SCHEME_LAST     = 32U /*!<  Last value           */
}API_MDM_PARENTAL_RATING_SCHEME;

/*!
  *   Material Classification Values
  */
typedef enum _API_MDM_MATERIAL_CLASSIFICATION_TYPE_
{
    API_MDM_MATERIAL_CLASSIFICATION_TYPE_UNDEF                      = 0U, /*!<  Undefined value      */

    API_MDM_MATERIAL_CLASSIFICATION_TYPE_TRAILER                    = 1U, /*!< Material classification type trailer    */
    API_MDM_MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD                = 2U, /*!< Material classification type Linked Pvod */
    API_MDM_MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD             = 3U, /*!< Material classification type Alternate Pvod */
    API_MDM_MATERIAL_CLASSIFICATION_TYPE_HELP_VIDEO                 = 4U, /*!< Material classification type Help Video    */

    API_MDM_MATERIAL_CLASSIFICATION_TYPE_LAST                       = 64U /*!<  Last value        */

}API_MDM_MATERIAL_CLASSIFICATION_TYPE;

/*!
  *   Material Content Type
  */
typedef enum _API_MDM_MATERIAL_CONTENT_TYPE_
{
    API_MDM_MEDIA_CONTENT_TYPE_UNDEF        = 0U, /*!<  Undefined value      */

    API_MDM_MEDIA_CONTENT_TYPE_SELECTABLE   = 1U, /*!< Selectable content Type */
    API_MDM_MEDIA_CONTENT_TYPE_SUPPORTING   = 2U, /*!< Supporting Content type */

    API_MDM_MEDIA_CONTENT_TYPE_LAST         = 64U /*!<  Last value        */
}API_MDM_MATERIAL_CONTENT_TYPE;


/*!
  *   PDL Content Type
  */
typedef enum _API_MDM_PDL_CONTENT_TYPE_
{
    API_MDM_PDL_CONTENT_TYPE_UNDEF              = 0U, /*!<  Undefined value      */

    API_MDM_PDL_CONTENT_TYPE_REGULAR_VIDEO      = 1U, /*!< Regular video content Type */
    API_MDM_PDL_CONTENT_TYPE_HELP_VIDEO         = 2U, /*!< Help Video Content type */
    API_MDM_PDL_CONTENT_TYPE_MARKETING_VIDEO    = 3U, /*!< Marketing video content Type */
    API_MDM_PDL_CONTENT_TYPE_TRAILER_VIDEO      = 4U, /*!< Trailer video Content type */

    API_MDM_PDL_CONTENT_TYPE_LAST               = 64U /*!<  Last value        */
}API_MDM_PDL_CONTENT_TYPE;

/*!
  *   Origin type of the content
  */
typedef enum _API_MDM_CONTENT_ORIGIN_TYPE_
{
    API_MDM_CONTENT_ORIGIN_TYPE_UNDEF           = 0U, /*!<  Undefined value            */

    API_MDM_CONTENT_ORIGIN_TYPE_LOCAL           = 1U, /*!< Content Origin is Local */
    API_MDM_CONTENT_ORIGIN_TYPE_HOME_NETWORK    = 2U, /*!< Content Origin is Home Network */
    API_MDM_CONTENT_ORIGIN_TYPE_REMOTE_NETWORK  = 3U, /*!< Content Origin is Remote Network */

    API_MDM_CONTENT_ORIGIN_TYPE_LASTVALUE       = 16U /*!<  Last value              */
}API_MDM_CONTENT_ORIGIN_TYPE;


/*!======================================================*/
/*                                         ENUMERATIONS --END [RICHUI]                                   */
/*  ======================================================*/


/*!============================================================*/
/*  ==================ENUMERATIONS --THUMBNAIL/CHANNEL LOGO====*/
/*  ===========================================================*/

/*!
  *  Main Asset info .
  *
  */
typedef enum API_MDM_ASSET_TYPE
{
    API_MDM_ASSET_TYPE_START   = 0U,
    API_MDM_ASSET_TYPE_IMAGE   = 1U,
    API_MDM_ASSET_TYPE_METADATA  = 2U,
    API_MDM_ASSET_TYPE_END     = 32U
}API_MDM_ASSET_TYPE;

/*!
  *   Retrieval asset type - for all the data retrieval
  */
typedef enum _API_MDM_ASSET_PROP_TYPE_
{
    API_MDM_ASSET_PROP_TYPE_UNDEF                       = 0U, /*!< Undefined Value */
    API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO                = 1U, /*!< Logo type is service*/
    API_MDM_ASSET_PROP_TYPEE_CREDITS_LOGO               = 2U, /*!< Logo type is credits*/
    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL             = 3U, /*!< Asset type is thumbnails*/
    API_MDM_ASSET_PROP_TYPE_ASSET_POSTER                = 4U, /*!< Asset type is poster*/
    API_MDM_ASSET_PROP_TYPE_ASSET_METADATA              = 16U,/*!< Asset type is vod db. 16 is intentionally given as this property type is entirely of differnent type */
    API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION       = 32U,/*!< Asset type is Recommendation db */
    API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION = 64U,/*!< Asset type is Promotion db */
    API_MDM_ASSET_PROP_TYPE_LAST                        = 128U /*!< Last value */
}API_MDM_ASSET_PROP_TYPE;

/*!
  *   Different type of images type
  */
typedef enum _API_MDM_ASSET_IMAGE_MASK_
{
    API_MDM_ASSET_IMAGE_MASK_RESET     = 0x00U,     /*!< Undefined Value */
    API_MDM_ASSET_IMAGE_MASK_1         = 0x01U,     /*!< SD IMAGE - Yet To Be Defined */
    API_MDM_ASSET_IMAGE_MASK_2         = 0x02U,     /*!< HD IMAGE - Yet To Be Defined */
    API_MDM_ASSET_IMAGE_MASK_3         = 0x04U,     /*!< Yet To Be defined*/
    API_MDM_ASSET_IMAGE_MASK_32        = 0x100000U, /*!< default value */
    API_MDM_ASSET_IMAGE_MASK_ALL       = 0xFFFFU    /*!< Last value */
}API_MDM_ASSET_IMAGE_MASK;

/*!
  *  asset index type - for a paticular asset
  */
typedef enum _API_MDM_ASSET_INFO_TAG_
{
    API_MDM_ASSET_INFO_UNDEF            =  0U, /*!< Undefined Value */
    API_MDM_ASSET_INFO_IMAGE_SUB_TYPE   =  1U, /*!< Index for IMAGE subtype */
    API_MDM_ASSET_INFO_LAST             =  32U /*!< Last value */
}API_MDM_ASSET_INFO_TAG;

/*!
  *  loactor type -
  */
typedef enum  _API_MDM_LOCATOR_TYPE_
{
    API_MDM_LOC_TYPE_START              = 0U, /*!< Undefined Value */
    API_MDM_LOC_TYPE_CONTENT_IDENTIFIER = 1U, /*! < content identifier */
    API_MDM_LOC_TYPE_URL                = 2U, /*! < content URL */
    API_MDM_LOC_TYPE_LAST               = 32U /*!< Last value */
}API_MDM_LOCATOR_TYPE;

/*!
  *  acquistion mask type -
  */
typedef enum  _API_MDM_ACQUSITION_MASK_
{
    API_MDM_ACQ_MASK_TYPE_START              = 0U, /*!< Undefined Value */
    API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND  = 1U, /*!< to acquire on demand ,only for furture use*/
    API_MDM_ACQ_MASK_TYPE_TO_BE_STORED       = 2U,/*!< to store the data if acquired*/
    API_MDM_ACQ_MASK_TYPE_LAST               = 32U /*!< Last value */
}API_MDM_ACQUSITION_MASK;

 /*!
  *  localization type -
  */
 typedef enum API_MDM_LOCALIZATION_INFO_TYPE
{
    API_MDM_LOCALIZATION_INFO_UNDEF                     = 0U,    /*!<  Undefined value */
    API_MDM_LOCALIZATION_INFO_REGION_ID                 = 0x1U,  /*!   region id  */
    API_MDM_LOCALIZATION_INFO_CATALOGUE_ID              = 0x2U,  /*!   catalogue id */
    API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG              = 0x3U,  /*!   region id & Catalogue Id */
    API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR   = 0x4U,  /*!   Service Delivery Descriptor */
    API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG     = 0x5U,  /*!   Region config  struct*/
    API_MDM_LOCALIZATION_INFO_LAST_VALUE                = 32U    /*!<  Last value      */
}API_MDM_LOCALIZATION_INFO_TYPE;


 /*!
  *  Request type -
  */
typedef enum _API_MDM_PROPERTY_TYPE_
{
    API_MDM_PROPERTY_TYPE_UNDEF                   = 0U,   /*!<  Undefined value */
    API_MDM_PROPERTY_TYPE_LATEST_UPDATED_TIME     = 1U,   /*!<  Latest image acquisition update */
    API_MDM_PROPERTY_TYPE_QUOTA_STATUS            = 2U,   /*!<  Quota status */
    API_MDM_PROPERTY_TYPE_URLSUFFIX_FOR_CDN       = 3U,   /*!<  Specify the suffix to be added to the URL */
    API_MDM_PROPERTY_TYPE_LAST                    = 32U   /*!<  Last value */
}API_MDM_PROPERTY_TYPE;

/*!
 *	Response when the request type is quota status.
 */
typedef enum _API_MDM_QUOTA_RESPONSE_
{
	API_MDM_QUOTA_RESPONSE_UNDEF          = 0U, /*!<  Undefined value    */
	API_MDM_QUOTA_RESPONSE_AVAILABLE      = 1U, /*! Quota is available     */
	API_MDM_QUOTA_RESPONSE_NOT_AVAILABLE  = 2U, /*! quota non available  */
	API_MDM_QUOTA_RESPONSE_LAST           = 32U /*!<  Last value            */
}API_MDM_QUOTA_RESPONSE;



/*!
 *  Instance-
 *
 *  In hybrid box, each instance will be associated
 *  with each LOCALIZATION INFO. client "should" use same INSTANCE
 *  to update the existing configuration. Otherwise that will be considered
 *  as new configuration.
 *
 *  For example
 *  -----------
 *  Assume, Client is setting INSTANCE_1 and INSTANCE_2 for HYBRID box.
 *  Client wants to update the configuration of INSTANCE_2, then they
 *  must use the INSTANCE_2 to update.
 *
 */
typedef enum _API_MDM_INSTANCE_
{
    API_MDM_INSTANCE_UNDEF  = -1,
    API_MDM_INSTANCE_1      = 0x0U,
    API_MDM_INSTANCE_2      = 0x1U,
    API_MDM_INSTANCE_3      = 0x2U,
    API_MDM_INSTANCE_4      = 0x3U,
    API_MDM_INSTANCE_LAST
}API_MDM_INSTANCE;

/*!
  *  metadata type -
  */
typedef enum _API_MDM_METADATA_TYPE_
{
    API_MDM_METADATA_TYPE_UNDEF  = 0U,      /*!<  Undefined value */
    API_MDM_METADATA_TYPE_URL    = 0x01,    /*! url will be retrieved from mdm as part of metadata */
    API_MDM_METADATA_TYPE_LAST              /*!<  Last value      */
} API_MDM_METADATA_TYPE;

/*!
  *  VOD DB status -
  */
typedef enum _API_MDM_VOD_DB_STATUS_
{
    API_MDM_VOD_DB_STATUS_UNDEF     = 0U,    /*!<  Undefined value */
    API_MDM_VOD_DB_DOWNLOADED       = 0x01,  /*!DB is downloaded */
    API_MDM_VOD_DB_DOWNLOAD_FAILED  = 0x02,  /*!DB download failed */
    API_MDM_VOD_DB_DELETED          = 0x03,  /*!DB got deleted */
    API_MDM_VOD_DB_STATUS_LAST               /*!<  Last value      */
} API_MDM_VOD_DB_STATUS;

    /*!
  *  VOD DB Download FAILURE REASON-
  */
typedef enum _API_MDM_VOD_DB_UPDATE_REASON_
{
    API_MDM_VOD_DB_UPDATE_REASON_UNDEF        = 0U,   /*!<  Undefined value */
    API_MDM_VOD_DB_UPDATE_CATALOGUE_FAILED    = 0x01, /*!Failed to fetch catalog */
    API_MDM_VOD_DB_UPDATE_OOB_FAILED          = 0x02, /*!Failed to uncompress VOD DB */
    API_MDM_VOD_DB_UPDATE_CFG_FAILED          = 0x04, /*!Failed to download CFG.DB */
    API_MDM_VOD_DB_UPDATE_UNCOMPRESS_FAILED   = 0x08, /*!Failed to uncompress VOD DB */
    API_MDM_VOD_DB_UPDATE_DLD_FAILED          = 0x10, /*!Failed to download VOD DB */
    API_MDM_VOD_DB_UPDATE_STORAGE_FAILED      = 0x20, /*!Failed to download as STORAGE is inactive */
    API_MDM_VOD_DB_UPDATE_SI_LANG_CHANGED     = 0x40, /*!Failed to download as STORAGE is inactive */
    API_MDM_VOD_DB_UPDATE_CHECKSUM_FAILED     = 0x80, /*!Failed to download as checksum failed */
    API_MDM_VOD_DB_UPDATE_NO_UPDATE           = 0x100, /*!Failed to only resending. no update*/
    API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE  = 0x101, /*!No server reponse*/
    API_MDM_VOD_DB_UPDATE_DNS_ERROR           = 0x102, /*!Failed to get DNS server response*/
    API_MDM_VOD_DB_UPDATE_FAILURE_REASON_LAST = 0x200  /*!<  Last value      */
} API_MDM_VOD_DB_UPDATE_REASON;


typedef enum _API_MDM_METADATA_ORIGIN_
{
    API_MDM_METADATA_ORIGIN_CACHED_PERSONALIZED = 1, /*Fetch from cached copy of Personalized recommendations*/
}API_MDM_METADATA_ORIGIN;

typedef enum _API_MDM_SUBSCRIBER_TYPE
{
    MDM_SUBSCRIBER_TYPE_SUBSCRIBER_ID = 0,
    MDM_SUBSCRIBER_TYPE_CARD_ID       = 1
}API_MDM_SUBSCRIBER_TYPE;


/*!
  *  loactor type for poster acquisition
  */
typedef enum _API_MDM_POSTER_LOCATOR_TYPE
{
    API_MDM_POSTER_LOC_TYPE_START              = 0U, /*!< Undefined Value */
    API_MDM_POSTER_LOC_TYPE_SERVICE_REF        = 1U, /*! < service triplet */
    API_MDM_POSTER_LOC_TYPE_MODULE_ID          = 2U, /*! < module ID */
    API_MDM_POSTER_LOC_TYPE_LAST               = 32U /*!< Last value */
}API_MDM_POSTER_LOCATOR_TYPE;


/*********************************************************************************/
/*                                  ENUMERATIONS --END [THUMBNAIL/CHANNEL LOGO]  */
/*********************************************************************************/

/*!===========================================================*/
/* ========================STRUCTURES -- [RICHUI===================*/
/* ===========================================================*/

/*!
  *   64 Bit - Unsigned Int Type
 */
typedef struct _API_MDM_64BIT_UINT_
{
    uint32_t lsb; /*!< LSB value  */
    uint32_t msb; /*!< MSB value */
} API_MDM_64BIT_UINT;


/*!
  *   Configuration information for Filter Type
  */
typedef struct _API_MDM_CONFIG_INFO_
{
   API_MDM_SET_TYPE         type;           /*!< Value Set type */
   uint32_t                 num_of_values;  /*!< Used when a list of ids (offer / instance) has to be passed */
   void *                   p_config_value; /*!< Array of values - MDM Caller has to fill value as per Filter/Sort Data Type.
                                                 For Boolean values Caller has to fill the values in Integer Pointer */
}API_MDM_CONFIG_INFO;


/*!
  *   Error response structure
  */
typedef struct _API_MDM_ERROR_RESPONSE_
{
    uint32_t                num_descriptions; /*! Number of error descriptions */
    SYSTEMSTRING_Handle     *p_description;   /*! array of error Descriptions*/
    API_MDM_ERROR_ID        error_id;         /*! Error Id */
    API_MDM_ERROR_SOURCE    error_source;     /*! Error Source */
}API_MDM_ERROR_RESPONSE;


/*!
  *   Response Notofication structure
  */
typedef struct _API_MDM_NOTIFY_RESPONSE_
{
   API_MDM_Request_Handle     request_handle;      /*!<  Request handle - Unique identifier to track the request */
   API_MDM_Response_Handle    response_handle;     /*!< Response handle - Unique identifier to track the response.
                                                    * Response handle is the list handle for the top level objects of the request type (eg., Content, Classification, Offer, etc.,) */
   API_MDM_RETRIEVAL_TYPE     retrieval_type;      /*!< Retrieval Type */

   API_MDM_UserTag            user_tag;            /*!<  Client user tag */
   API_MDM_STATUS             status;              /*!< status of the response */
                                                    /*
                                                      *  API_MDM_STATUS_OK                      If response reteieval is successful
                                                                                  *  API_MDM_STATUS_PARTIAL                         If retrieval is partial
                                                                                  *  API_MDM_STATUS_TIMEOUT                     If HTTP response times out
                                                                                  *  API_MDM_STATUS_NOT_OK                      If response retrieval fails
                                                                                  *  API_MDM_STATUS_INVALID_PARAMETER       If response retrieval fails due to bad requests
                                                                                  *  API_MDM_STATUS_MEMORY_UNAVAILABLE      If response retrieval fails due to memory unavailability
                                                                                  */
   uint32_t                   total;               /*!<  Total number fulfilling the requests in the server side - apart from the 'count' requested for */
   API_MDM_ERROR_RESPONSE*    error_response;      /*!<  This is valid only when SYSTEM_STATUS returned in the response callback is API_MDM_STATUS_FAILED or API_MDM_STATUS_PARTIAL */
}API_MDM_NOTIFY_RESPONSE;

/*!
 *    This is callback which tells the application that response is received from Server
 * @param - response A pointer to the response structure
 *    @warning - DONOT CALL ANY MDM API's IN THE CALLBACK CONTEXT
 *    @note - MINIMAL OPERATIONS IN CALLBACK CONTEXT
 */
typedef void(*API_MDM_ResponseListenerCb)(API_MDM_NOTIFY_RESPONSE *response);


/*!
  *   Configuration params for setting up the data request
  */
typedef struct _API_MDM_REQUEST_CONFIG_PARAMS_
{
    API_MDM_RETRIEVAL_TYPE       retrieval_type;      /*! what sort of request: maps to the field set in the outgoing request  */
    API_MDM_RETRIEVAL_SOURCE     retrieval_source;    /*! Input source Configuration */
    API_MDM_MetadataSet_Handle   metadata_handle;     /*! Handle To the Metadata Set Created */
    uint8_t                      *p_dataset_id;       /*! Null-terminated string: In case Client already knows the property set ID - NULL for invalid */
    API_MDM_UserTag              user_tag;            /*! Client user tag */
    API_MDM_ResponseListenerCb   res_callback;        /*! callback to invoke when the request is complete OR response is received */
}API_MDM_REQUEST_CONFIG_PARAMS;


/*!
  *   Configuration params info
  */
typedef struct _API_MDM_REQUEST_CONFIG_PARAMS_INFO_
{
   API_MDM_REQUEST_CONFIG_TYPE config_type;
   union
   {
      API_MDM_REQUEST_CONFIG_PARAMS config_params;    /* of type API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS */
   }config_details;
}API_MDM_REQUEST_CONFIG_PARAMS_INFO;


/*!
  *   Filter configuration params to be set for each request before sending
  */
typedef struct _API_MDM_FILTER_CONFIG_PARAMS_
{
   API_MDM_FILTER_TYPE  filter_type;
   API_MDM_CONFIG_INFO  config_info;
}API_MDM_FILTER_CONFIG_PARAMS;

/*!
  *   Sort Configuration Parameters to be set for Offer request
  */
typedef struct _API_MDM_SORT_CONFIG_PARAMS_
{
    API_MDM_SORT_TYPE       sort_type;
    API_MDM_SORT_ORDER      sort_order;
    API_MDM_CONFIG_INFO     sort_config_info;   /* Only for Relevancy sort, where the parameter based
                                                 * on which the sort should be performed is known
                                                 * End-to-End
                                                 */
}API_MDM_SORT_CONFIG_PARAMS;


/*!
  *   Filter configuration params to be set for each request before sending
  */
typedef struct _API_MDM_PARENTAL_RATING_INFO_
{
    API_MDM_PARENTAL_RATING_SCHEME parental_rating_scheme; /* The parental rating scheme the rating and advisories are administered by */
    uint32_t parental_rating;                              /* The parental rating */
    uint32_t parental_rating_advisories;                   /* A bit mask specifying the advisories which have been set */
}API_MDM_PARENTAL_RATING_INFO;


/*!
  *   Base Content Data structure
  */
typedef struct _API_MDM_BASE_CONTENT_DATA_
{
   API_MDM_Object_Handle        self_handle;          /*! Handle to the Base Content Data */
   SYSTEMLOCATOR_Handle         content_id;           /*! Deprecated - Id for Basic details about the content being described */
   SYSTEMLOCATOR_Handle         instance_id;          /*! Deprecated - Identifier for an instance of a content */
   SYSTEMSTRING_Handle          production_location;  /*! Country of content production */
   SYSTEMSTRING_Handle          title;                /*! Content title */
   SYSTEMSTRING_Handle          episode_title;        /*! Series episode title.Only present if this content is an
                                                       * episode of a series. In this case, the content title is the series name
                                                       */
   SYSTEMLOCATOR_Handle         channel;              /*! Deprecated - Channel associated to this content rep as dvb triplet dvb://onid.tsid.sid */
   SYSTEMLOCATOR_Handle         parent_group_id;      /*! Deprecated - Group content id this content belongs to */
   API_MDM_CONTENT_TYPE         content_type;         /*! Type of the content  - Instance / group */
   API_MDM_CONTENT_SOURCE       content_source;       /*! Source of the content.Only present for a content of type instance or
                                                                          * collapsed instance.*/
   SYSTEMSTRING_Handle          user_nibbles;         /*! Hexadecimal encoding of the user nibbles */
   API_MDM_CONTENT_GROUP_TYPE   group_type;           /*! Type of the group.Only present for a content of type group - show / series.*/
   API_MDM_AUDIO_TYPE           audio_type;           /*! Content audio type */
   API_MDM_ASPECT_RATIO         aspect_ratio;         /*! Aspect Ratio of the content */
   API_MDM_CONTENT_VIDEO_FORMAT video_format;         /*! Video Format of the content */
   uint32_t                     event_id;             /*! DVB Event Id.  Only present for broadcast content */
   API_MDM_PARENTAL_RATING_INFO parental_rating_info;      /*! content parental rating information */
   uint32_t                     duration;                  /*! 32 bit: Content duration in seconds.*/
   uint32_t                     season_number;        /*! Series season number - Only present if this content is a
                                                       * season of a show or series */
   uint32_t                     episode_number;       /*! Series episode number. Only present if this content is an episode of a series */
   uint32_t                     num_of_members;       /*! Number of members of the group or number of collapsed instances.
                                                                                            * Only present for a content of type group or collapsed instance.*/
   uint32_t                     broadcast_date_time;  /*! 32 bit: Broadcast date time of this content.*/
   uint32_t                     end_availability;     /*! 32 bit: End date time of availability for this content */
   uint32_t                     production_year;      /*! Year of release.*/
   uint32_t                     series_id;            /*! Series Id - only present if the content is of type series */
   uint32_t                     signup_id;            /*! Signup Id - only present if the content is booked as series */
   uint32_t                     star_rating;          /*! Content provider star rating */
   uint8_t                      content_identifier[MDM_MAX_IDENTIFIER_LENGTH];          /* Null Terminated String: Format content_id~instance_id */
   uint8_t                      channel_identifier[MDM_MAX_IDENTIFIER_LENGTH];          /* Null Terminated String  - Channel associated to this content rep as dvb triplet LSC:DVB://AA.BB.CC  */
   uint8_t                      parent_group_identifier[MDM_MAX_IDENTIFIER_LENGTH];     /* Null Terminated String - Group content id this content belongs to - GCC:groupid://groupid */
   bool                         is_catchup;           /*! Flag indicating the content is a CatchUp event.Applicable to source of vod/pdl */
   bool                         is_adult_content;     /*! Adult flag for the content */
}API_MDM_BASE_CONTENT_DATA;


/*!
  *  Media Object structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_MEDIA_
{
    API_MDM_Object_Handle  self_handle;   /*! handle to the self media object */
    SYSTEMSTRING_Handle    uri;           /*! Media URI.*/
    API_MDM_MEDIA_TYPE     media_type;    /*! Media Type */
    SYSTEMSTRING_Handle    mime_type;     /*! mime Type */
}API_MDM_MEDIA;


/*!
  *   Content DRM Flags structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  *   This has been Depricated. Maintaining for backward compatability
  */
typedef struct _API_MDM_CONTENT_DRM_FLAGS_
{
   API_MDM_Object_Handle   self_handle;             /*! handle to the self DRM Flag object */
   xuint64_t               price;                   /*! List price of the offer */
   SYSTEMSTRING_Handle     currency_symbol;         /*! Currency symbol for price */
   SYSTEMTIME_TIMEDATE     last_offer_enddatetime;  /*! The end date and time of the latest current offer associated with the content */
   SYSTEMTIME_TIMEDATE     rental_duration;         /*! rental duration */
   bool                    is_ippv;                 /*! Identifies content has an IPPV offer */
   bool                    is_oppv;                 /*! Identifies content has an OPPV offer */
   bool                    is_subscription;         /*! Identifies content has a subscription offer */
   bool                    is_drmFree;              /*! Identifies content is not encrypted and has no DRM associated with it */
   bool                    isISU;                   /*! Identifies an impulse subscription upgrade is available */
}API_MDM_CONTENT_DRM_FLAGS;

typedef struct _API_MDM_OFFER_DRM_FLAGS_
{
   API_MDM_Object_Handle   self_handle;             /*! handle to the self DRM Flag object */
   xuint64_t               price;                   /*! List price of the offer */
   SYSTEMSTRING_Handle     currency_symbol;         /*! Currency symbol for price */
   SYSTEMTIME_TIMEDATE     rental_duration;         /*! rental duration */
   bool                    is_ippv;                 /*! Identifies content has an IPPV offer */
   bool                    is_oppv;                 /*! Identifies content has an OPPV offer */
   bool                    is_subscription;         /*! Identifies content has a subscription offer */
   bool                    is_drmFree;              /*! Identifies content is not encrypted and has no DRM associated with it */
   bool                    has_fecm;                /*! Identifies content has at least one FECM associated with it.*/
   bool                    isISU;                   /*! Identifies an impulse subscription upgrade is available */
   bool                    is_bundle;               /*! Identifies a bundle offer is available */
}API_MDM_OFFER_DRM_FLAGS;

/*!
  *   Web Key structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_WEBKEY_
{
   API_MDM_Object_Handle   self_handle;         /*! handle to the self WEB Key object */
   SYSTEMSTRING_Handle     key;                 /*! Web resource key used to provide information about related resource on the web */
   SYSTEMSTRING_Handle     source_name;         /*! Source name of resource specified by this web key */
   SYSTEMSTRING_Handle     source_logo;         /*! Logo URI for the source */
   SYSTEMSTRING_Handle     source_homepage;     /*! Home page URI for the source */
   SYSTEMSTRING_Handle     uri;                 /*! URI used for fetching resource */
}API_MDM_WEBKEY;


/*!
  *   Credit structure
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_CREDIT_
{
    API_MDM_Object_Handle self_handle;       /*! handle to the self Credit object */
    API_MDM_CREDIT_TYPE classification;      /*! credit classification */
    SYSTEMSTRING_Handle person_title;        /*! credit person title */
    SYSTEMSTRING_Handle person_given_name;   /*! credit person given name */
    SYSTEMSTRING_Handle person_family_name;  /*! credit person family name */
    SYSTEMSTRING_Handle organisation;        /*! Credit Organisation name */
}API_MDM_CREDIT;


/*!
  *   Content Instance delivery
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_CONTENT_INSTANCE_DELIVERY_
{
    API_MDM_Object_Handle           self_handle;         /*! handle to the self Content instance delivery object */
    SYSTEMLOCATOR_Handle            instance_id;         /*! Deprecated - Id for Delivery parameters for the content instance */
    uint8_t                         instance_identifier[MDM_MAX_IDENTIFIER_LENGTH];          /* Null Terminated String - Id for Delivery parameters for the content instance*/
    SYSTEMSTRING_Handle             uri;                 /*! Delivery URI for the content instance */
    SYSTEMSTRING_Handle             physical_content_id; /*! Id for the content file associated with the licence.*/
    SYSTEMSTRING_Handle             keyfileurl;          /*! Uri for the keyfile associated with content / licence */
    API_MDM_CONTENT_DELIVERY_TYPE   deliverytype;        /*! Defines the delivery method specified by the URI.*/
    xuint64_t                       file_size;           /*! This is the size of the file in bytes */
    SYSTEMSTRING_Handle             drm_token;           /*! DRM token, returned if DRM requires token to provided to access content. */
    bool                            drm_free;            /*! Set to true if the content is not DRM protected */
}API_MDM_CONTENT_INSTANCE_DELIVERY;


/*!
  *   Base Offer Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_BASE_OFFER_
{
    API_MDM_Object_Handle  self_handle;         /*! handle to the self offer object */
    SYSTEMSTRING_Handle    offer_description;          /*! Description of offer */
    uint32_t offer_id;                                 /*! Offer id. */
    SYSTEMTIME_TIMEDATE start_date_time;        /*! Start date and time of the offer */
    SYSTEMTIME_TIMEDATE expiry_date_time;       /*! Expiry date and time of the offer */
    uint32_t planner_retention;                        /*! Planner retention in days. Specifies the number of days to
                                                             * retain the offer within the planner */
}API_MDM_BASE_OFFER;


typedef struct _API_MDM_CONTENT_GENRE_DETAILS_
{
    SYSTEMSTRING_Handle    genre_name;             /*! The genre name */
    uint32_t               genre;                  /*! Genre */
    uint32_t               sub_genre;              /*! Sub Genre */
}API_MDM_CONTENT_GENRE_DETAILS;

/*!
  *   Classifiction Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_BASE_CLASSIFICATION_
{
    API_MDM_Object_Handle self_handle;                /*! handle to the self Classification object */
    SYSTEMSTRING_Handle classification_name;          /*! Name of the classification. */
    SYSTEMSTRING_Handle classification_key;          /* Classification Key */
    SYSTEMSTRING_Handle                   short_name;                      /*! Short name for classification */
    SYSTEMSTRING_Handle recommend_attributes;               /*! attributes to use when requesting recommendations for the classification */
    API_MDM_CLASSIFICATION_TYPE classification_type;  /*! Type of Classification */
    API_MDM_PARENTAL_RATING_INFO parental_rating_info;  /*! Classification parental rating.*/
    bool                            is_adult;                  /*! Adult flag for the classification.*/
    bool                            hidden;                 /*! Should this classification be displayed */
    bool                            default_peer_classification;  /*! Is this classification the default peer classification */
}API_MDM_BASE_CLASSIFICATION;


/*!
  *   Material Details
  *   The Members are as defined in head-end spec
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_RELATED_MATERIAL_DETAILS_
{
   API_MDM_Object_Handle                self_handle;            /*! handle to the self Classification object */
   SYSTEMLOCATOR_Handle                 content_id;             /* Deprecated - Content Id */
   SYSTEMLOCATOR_Handle                 instance_id;            /* Deprecated - Content Instance Id. */
   uint8_t                              content_identifier[MDM_MAX_IDENTIFIER_LENGTH];          /* Null Terminated String: Format content_id~instance_id */
   API_MDM_MATERIAL_CLASSIFICATION_TYPE classification_type;    /* Material classification type. */
   API_MDM_MATERIAL_CONTENT_TYPE        content_type;           /* Type of Content Being referenced */
}API_MDM_RELATED_MATERIAL_DETAILS;


/*!
 * Key value pairs where the key is the tag identifying the type of description
 * and the value is the description
 */
typedef struct _API_MDM_EXTENDED_DESCRIPTION_
{
    API_MDM_Object_Handle self_handle;      /*! handle to the self Extended Description object */
    SYSTEMSTRING_Handle desc_key;           /*! key is the tag identifying the type of description */
    SYSTEMSTRING_Handle desc_handle;        /*! handle is the description */
}API_MDM_EXTENDED_DESCRIPTION;

/*!
 * Key value pairs where the key is the tag identifying the type of description
 * and the value is the integer as a star rating
 */
typedef struct _API_MDM_STAR_RATINGS_
{
    API_MDM_Object_Handle self_handle;      /*! handle to the self star rating object */
    SYSTEMSTRING_Handle desc_key;           /*! key is the tag identifying the type of description */
    uint32_t desc_value;                    /*! handle is the description */
}API_MDM_STAR_RATINGS;


/*!
  *   Catalogue ID Details
  */
typedef struct _API_MDM_CATALOGUE_ID_
{
    API_MDM_Object_Handle  self_handle;         /*! handle to the self catalogue id object */
    SYSTEMSTRING_Handle    catalogue_id;        /*! catalogue id */
}API_MDM_CATALOGUE_ID;

/*!
  *   Booking Details
  */
typedef struct _API_MDM_BOOKING_DETAILS_
{
    API_MDM_BOOKING_TYPE    booking_type;
    API_MDM_BASE_TYPE       base_type;
    API_MDM_BOOKING_SOURCE  booking_source;
}API_MDM_BOOKING_DETAILS;

/*!
  *   Record Details
  */
typedef struct _API_MDM_RECORD_DETAILS_
{
    API_MDM_RECORD_STATUS   record_status;
    API_MDM_CONTENT_STATUS  content_status;
}API_MDM_RECORD_DETAILS;

/*!
  *   Record Details
  */
typedef struct _API_MDM_PURCHASE_INFO_DETAILS_
{
    SYSTEMSTRING_Handle     purchase_packet;
    bool                    is_purchase_packet_valid;
}API_MDM_PURCHASE_INFO_DETAILS;

typedef struct _API_MDM_OOB_INFO_
{
    uint32_t            server_type;
    SYSTEMSTRING_Handle url_path;
    uint32_t            retry_count;
    uint32_t            retry_timeout;
}API_MDM_OOB_INFO;

/*!
  *   ClassificationIdMappings structure
  *   The Members are as defined in head-end spec for Classification Lookup API response.
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_CLASSIFICATION_ID_MAP_
{
    API_MDM_Object_Handle self_handle;       /*! handle to the self Credit object */
    SYSTEMSTRING_Handle classification_key;  /*! Classification key */
}API_MDM_CLASSIFICATION_ID_MAP;

/*!
  *   ClassificationIdMappings structure
  *   The Members are as defined in head-end spec for Classification Lookup API response.
  *   NOTE: Any change / additions in members has to be
  *   cross verified with headend spec
  */
typedef struct _API_MDM_CLASSIFICATION_NODE_
{
    API_MDM_Object_Handle self_handle;       /*! handle to the self Credit object */
    SYSTEMLOCATOR_Handle classification_id;  /*! Classification ID */
    SYSTEMSTRING_Handle path_name;          /*! Navigation path of the Node from root */
    SYSTEMSTRING_Handle node_id_path;       /*! Seperated list of parentIds for the Node from the Root */
}API_MDM_CLASSIFICATION_NODE;

/*!
  *   seriesID structure
  */
typedef struct _API_MDM_SERIES_DETAILS
{
    uint32_t    series_id;  /*! Series ID */
}API_MDM_SERIES_DETAILS;

/*!
  *   Data Return Structure
  *   The memory is to be filled by the caller
  */
typedef struct _API_MDM_DATA_
{
     API_MDM_METADATA_PROPERTIES    metadata_property_type;
     union
     {
         SYSTEMSTRING_Handle  *p_awards_info;
         SYSTEMSTRING_Handle  *p_critics_review;
         SYSTEMSTRING_Handle *p_keywords;
         SYSTEMSTRING_Handle *p_audio_lang;
         SYSTEMSTRING_Handle *p_subtitle_lang;
         SYSTEMSTRING_Handle *p_content_classfication_keys;
         API_MDM_BASE_CONTENT_DATA  *p_base_content_data;
         API_MDM_MEDIA    *p_media;
         API_MDM_CREDIT      *p_credit;
         API_MDM_CONTENT_GENRE_DETAILS  *p_content_genre;
         API_MDM_CONTENT_INSTANCE_DELIVERY     *p_content_instance;
         API_MDM_WEBKEY   *p_web_key;
         API_MDM_BASE_OFFER *p_offer_list;
         API_MDM_BASE_CLASSIFICATION *p_classification_details;
         API_MDM_64BIT_UINT  *p_id_expiry; /* Series id & content id Expiry */
         API_MDM_RELATED_MATERIAL_DETAILS  *p_material;
         API_MDM_CONTENT_DRM_FLAGS *p_content_drm_flags;
         API_MDM_OFFER_DRM_FLAGS *p_offer_drm_flags;
         API_MDM_EXTENDED_DESCRIPTION *p_extended_desc_data;
         API_MDM_CATALOGUE_ID *p_catalogue_id;
         API_MDM_BOOKING_DETAILS *p_booking_details;
         API_MDM_RECORD_DETAILS *p_record_details;
         API_MDM_PURCHASE_INFO_DETAILS *p_purchase_info;
         API_MDM_OOB_INFO *p_oob_info;
         void              *p_extended_content_data;
         API_MDM_CLASSIFICATION_ID_MAP *p_cid_map;
         API_MDM_CLASSIFICATION_NODE *p_cnode;
         API_MDM_SERIES_DETAILS *p_series_id;
         API_MDM_STAR_RATINGS *p_star_ratings_data;
     }request_data_ptr;
}API_MDM_DATA;


/*!
  *   Client Info Structure
  *   One time configuration values
  */
typedef struct _API_MDM_CLIENT_INFO_
{
   SYSTEMSTRING_Handle        stb_id;     /*! Customer Premises Equipment identifier */
   SYSTEMSTRING_Handle        household_id;  /*! Unique identifier for a customer */
}API_MDM_CLIENT_INFO;

/*************************************************************************/
/*                               STRUCTURES --END [RICHUI]                                                */
/************************************************************************/



/************************************************************************/
/******************* STRUCTURES -- [THUMBNAIL/CHANNEL LOGO] *************/
/************************************************************************/



/*!
  *    Image subtype properties
  *
  */
typedef struct _API_MDM_IMAGE_SUB_TYPE_
{
    API_MDM_ASSET_IMAGE_MASK       image_type;
}API_MDM_IMAGE_SUB_TYPE;

/*!
  *  Sub type Asset info .. configuration values
  *
  */
typedef struct _API_MDM_ASSET_SUB_CONFIG_
{
    API_MDM_ASSET_INFO_TAG        tag;
    union
    {
        API_MDM_IMAGE_SUB_TYPE image_sub_type;
    }asset_details;
}API_MDM_ASSET_SUB_CONFIG;

/*!
  *  contentidentifier holding the type,source,id and inst id.
  *
  */

typedef struct _API_MDM_CONTENT_IDENTIFIER_
{
     uint8_t   content_id[MDM_MAX_IDENTIFIER_LENGTH];
}API_MDM_CONTENT_IDENTIFIER;


/*!
  *  locator type.
  *
  */
typedef struct _API_MDM_LOCATOR_
{
    API_MDM_LOCATOR_TYPE locator_type;
    union
    {
        API_MDM_CONTENT_IDENTIFIER content;
        uint8_t*                    image_url;
    }type;
}API_MDM_LOCATOR;



typedef struct _API_MDM_ASSET_LOCATOR_
{
     API_MDM_LOCATOR         locator;
     SYSTEMSTRING_Handle    image_uri;
}API_MDM_ASSET_LOCATOR;


/*!
  *  Configuring asset
  *
  */
typedef struct _API_MDM_ASSET_CONFIG_PARAMS_
{
    API_MDM_ASSET_TYPE           asset_type;
    API_MDM_ASSET_PROP_TYPE      asset_property;
} API_MDM_ASSET_CONFIG_PARAMS;

/*!
  *  Configuring media
  *
  */
typedef struct _API_MDM_MEDIA_CONFIG_PARAMS_
{
    API_MDM_RETRIEVAL_SOURCE            src_type;
    API_MDM_ASSET_CONFIG_PARAMS         asset_config;
    API_MDM_ASSET_SUB_CONFIG            minor_type;
} API_MDM_MEDIA_CONFIG_PARAMS;



/*!
  *  size and Data for the locator type
  *
  */
typedef struct _API_MDM_DATA_INFO_
{
    API_MDM_LOCATOR         locator_details;
    uint32_t                size;
    uint8_t                 *data;
}API_MDM_DATA_INFO;

typedef struct _API_MDM_SVC_DESC_INFO_
{
    uint16_t    event_id;
    uint16_t    service_id;
    uint16_t    ts_id;
    uint16_t    network_id;
}API_MDM_SVC_DESC_INFO;

/*!
  *  Configuring for each request
  *
  */
typedef struct _API_MDM_IMAGE_DATA_INFO_
{
    uint32_t                        image_mask;      /*API_MDM_ASSET_IMAGE_MASK*/
    uint32_t                        acqusition_mask;/*API_MDM_ACQUSITION_MASK*/
    uint32_t                        num_locator;
    API_MDM_ASSET_LOCATOR  *        locator_details;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                        user_context;	/*to be given back in listener*/
#else
    uint32_t                        user_context;   /*to be given back in listener*/
#endif
}API_MDM_IMAGE_DATA_INFO;

/*!
  *  Payload to passed for the event MDM_API_EVENT_DATA _ACQUIRED
  *
  */
typedef struct _API_MDM_PL_DATA_ACQUIRED_
{
    API_MDM_DATA_INFO *data_info;
    uint16_t           num_locators;
}API_MDM_PL_DATA_ACQUIRED;

/*!
  *  Typedef has done because we want to use the same elements
  *  which are present in API_MDM_PL_DATA_ACQUIRED. But name of
  *  this structure denoting that this will be used for ASYNC
  *  data retrieval. So we are doing typedef of same structure
  *  with different name which can be used for SYNC. so if there
  *  is any change in API_MDM_PL_DATA_ACQUIRED, then the
  *  API_MDM_METADATA_INFO has to be revisited
  */
typedef API_MDM_PL_DATA_ACQUIRED API_MDM_METADATA_INFO;

/*!
  *  config to pass both region id  & the catalogue id.
  *
  */
typedef struct _API_MDM_LOCAL_CONFIG_INFO_
{
    SYSTEMSTRING_Handle       region_id;
    SYSTEMSTRING_Handle       catalogue_id;
    SYSTEMSTRING_Handle       version;
}API_MDM_LOCAL_CONFIG_INFO;

/*!
  *  config localization params. The variables not used are to be set to NULL by client.
  *
  */
typedef struct _API_MDM_EXTENDED_LOCAL_CONFIG_INFO_
{
    SYSTEMSTRING_Handle       bouquet_id;
    SYSTEMSTRING_Handle       catalogue_id;
    SYSTEMSTRING_Handle       version;
    SYSTEMSTRING_Handle       region_id; /*RegionId from smart card*/
}API_MDM_EXTENDED_LOCAL_CONFIG_INFO;

/*!
  *  config to pass region id.
  *
  */
typedef struct _API_MDM_LOCAL_REGION_INFO_
{
    SYSTEMSTRING_Handle     region_id;
}API_MDM_LOCAL_REGION_INFO;

/*!
  *  config to pass catalogue id.
  *
  */
typedef struct _API_MDM_LOCAL_CATALOGUE_INFO_
{
    SYSTEMSTRING_Handle     catalogue_id;
}API_MDM_LOCAL_CATALOGUE_INFO;

/*!
  *  config to pass the region id  or the catalogue id
  *  with instance
  */
typedef struct _API_MDM_LOCALIZATION_INFO_
{
    API_MDM_INSTANCE                instance;
    API_MDM_LOCALIZATION_INFO_TYPE  type;

    union
    {
        API_MDM_LOCAL_REGION_INFO           region_info;
        API_MDM_LOCAL_CATALOGUE_INFO        catalogue_info;
        API_MDM_LOCAL_CONFIG_INFO           config_info;
        API_MDM_SVC_DESC_INFO               svc_desc_info;
        API_MDM_EXTENDED_LOCAL_CONFIG_INFO  extended_info;
    }info;
}API_MDM_LOCALIZATION_INFO;


/*!
  *   Diagnostics Output depending on the property
  */
typedef struct _API_MDM_PROPERTY_INFO_
{
   API_MDM_PROPERTY_TYPE type; /*!<  Type of Diagnostic Info */
   union
   {
		uint32_t 				 latest_updated_time;  /*!< Latest image acquisition update */
		API_MDM_QUOTA_RESPONSE   quota_status;         /*!< Get the Quota status */
   }value;
}API_MDM_PROPERTY_INFO;

/*!
  *  structure is used to fill input params
  *  to retrieve metadata from mdm (like url for CHL )
  */
typedef struct _API_MDM_METADATA_CONFIG_
{
    API_MDM_ASSET_TYPE          asset_type;         /* asset type would be image */
    API_MDM_ASSET_PROP_TYPE     asset_property;     /* metadata for channel logo/tnl/event logo */
    API_MDM_METADATA_TYPE       metadata_type;      /*! what kind of metadata application wants from mdm like URL    */
    uint32_t                    image_mask;         /* what kind of image application wants(SD,HD) #API_MDM_ASSET_IMAGE_MASK */
    uint32_t                    acqusition_mask;    /* using this mask value, MDM can fill void* of meta_data_output #API_MDM_ACQUSITION_MASK */
} API_MDM_METADATA_CONFIG;


/********************************************************************************/
/*                                  STRUCTURES --END [THUMBNAIL/CHANNEL LOGO]   */
/********************************************************************************/


/********************************************************************************/
/*                                  STRUCTURES --START [METADATA CACHING]       */
/********************************************************************************/

/*!
 *   Metadata Caching Request Info structure
 *   for getting Response Handle
 */
typedef struct _API_MDM_CACHE_REQUEST_INFO_
{
    uint32_t                        num_filters;            /*! IN:  Number of Filter Params passed in p_filter_params */
    API_MDM_FILTER_CONFIG_PARAMS    *p_filter_params;       /*! IN:  List of filter params as per num_filters */
    uint32_t                        request_index;          /*! IN:  Request index with from which the objects is to be retrieve */
    uint32_t                        request_count;          /*! IN:  Request count specifying no. of objects expected */
    uint32_t                        actual_count;           /*! OUT: Actual No of Objects available in the response */
    uint32_t                        total_count;            /*! OUT: Total No of objects matching the req in the database */
} API_MDM_CACHE_REQUEST_INFO;

/*!
 *   VOD DB  Info structure
 *   for getting DB updates
 */
typedef struct _API_MDM_VOD_DB_INFO_
{
    API_MDM_VOD_DB_STATUS                   db_status;
    uint8_t*                                db_file_name;
    API_MDM_VOD_DB_UPDATE_REASON            failure_reason;
    uint32_t                                error_code;
} API_MDM_VOD_DB_INFO;

/*!
 *   Download Status  structure
 *   for getting download updates
 */
typedef struct _API_MDM_DOWNLOAD_STATUS_DATA_
{
    API_MDM_ASSET_CONFIG_PARAMS asset_config_params;
    union
    {
        API_MDM_VOD_DB_INFO vod_db_info;
    }data;
} API_MDM_DOWNLOAD_STATUS_DATA;

/*!
 *   Subscriber info structure
 */
typedef struct _API_MDM_SUBSCRIBER_INFO
{
    ULONG subscriber_id;
    ULONG card_id;
}API_MDM_SUBSCRIBER_INFO;

/*!
 *   Locator info to acquire poster
 */
typedef struct _API_MDM_POSTER_INFO
{
    API_MDM_POSTER_LOCATOR_TYPE locator_type;
    union
    {
        SERVICE_REF service_ref;
        uint16_t module_id;
    }type;
}API_MDM_POSTER_INFO;

/*!
 *   Path of the acquired poster
 */
typedef struct _API_MDM_POSTER_PATH_INFO
{
    uint8_t path[API_MDM_MAX_FILE_PATH_LEN];
}API_MDM_POSTER_PATH_INFO;

/********************************************************************************/
/*                                  STRUCTURES --END [METADATA CACHING]         */
/********************************************************************************/


/*!============================================================================*/
/*!======================== MDM GENERIC INTERFACES --  RICHUI==========================*/
/*!============================================================================*/
/*! @addtogroup mdm_functional_interface
 *
 * @{
*/

/*!
 *
 * @Brief         This API is used by Middleware to initialise MDM task
 *
 * @Params:
 *                None
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 */
API_MDM_STATUS API_MDM_Init(void);

/*!
 *
 * @Brief         This Interface is used by Middleware to set the language with MDM task
 *
 * @Params:
 *                ISO639 * lang[IN] - lang to be set.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 */

API_MDM_STATUS API_MDM_SetSiLang(ISO639 * lang);

/*!
 *
 * @Brief         This API is used by client to initialise MDM Component
 *
 * @Params:
 *                None
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 */
API_MDM_STATUS APIMdmInitialize(void);

/*!
 *
 * @Brief         Registering the Client Related Infomation
 *                Client ID allowing identifying the CPE making the request
 *                stb_id and household_id
 * @Params:
 *             IN:  client_info:    stb_id & household_id
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_NOT_INITIALIZED
 */
API_MDM_STATUS APIMdmRegisterClientInfo(API_MDM_CLIENT_INFO client_info);


/*!
 *
 * @Brief           Lets caller to create a set / collection of metadata properties
 *              Each metadata in this set can be specified by providing the ID, API_MDM_METADATA_PROPERTIES
 *              This API can also be used by the caller who knows the underlying schema, in  such a case
 *              the caller has to pass the interested properties as Strings
 *              Also can be used for any new property is added which is not available in enum - API_MDM_METADATA_PROPERTIES
 *              String format: "BASE_OBJECT_NAME:PROPERTY_NAME" and limited to API_MDM_MAX_STRING_LEN
 *              NOTE: This API call is not required in cases of caller using only "GROUPS" of schema.
 *              In such cases caller can use the APIMdmConfigureRequest, with the schema strings
 *              eg: "group0"
 *
 * @Params:
 * IN:  num_of_items:                Number Of Items in the Metadata List
 * IN:  metadata_list                List Of Defined Properties
 * IN:  num_strings                  Num Of strings
 * IN:  metadata_property_name       String Property OR any new property
 * OUT: metadata_handle              Handle To the Metadata Set Created
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmCreateMetaDataSet(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        uint8_t                      **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle);


/*!
 *
 * @Brief         Lets caller to destroy the metadata set already created.
 *          The metadata handle is invalid after this call.
 *
 * @Params:
 *             IN: metadata_handle                 Handle To the Metadata to be destroyed
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmDestroyMetaDataSet(API_MDM_MetadataSet_Handle metadata_handle);


/*!
 *
 * @Brief         Each request to be performed / send is through a request handle
 *          This API returns a unique request handle to the caller
 *
 * @Params:
 *             OUT: *p_request_handle                 Handle to the request
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmCreateRequest(API_MDM_Request_Handle *p_request_handle);


/*!
 *
 * @Brief         This API configures the request that has to be performed
 *          The retrieval type and source, user tag and callback has to be configured for each request
 *          The API can be also used for configuring a request without a metadata handle
 *          In such cases, the variable *p_dataset_id has to be passed with the schema name
 *          The caller is assumed to know the end-to-end schema, MDM donot validate
 *          the schema name in such cases.
 *          The caller can also do a combination of metadata_handle and *p_dataset_id
 *          for configuring the request. In such cases; where *p_dataset_id is filled, caller
 *          takes the responsibility of giving the corrent en-to-end schema name.
 * @Params:
 *             IN: request_handle               Handle to the request
 *          IN: config_params          Condiguration params to be set
 *@return:
 *          API_MDM_STATUS_OK
 *          APIMDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmConfigureRequest(
                                 API_MDM_Request_Handle              request_handle,
                                 API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params);


 /*!
 *
 * @Brief         Used to configure the filter params for the dataset
 * While setting the filter params, if the request_handle already holds the
 * filter_type & value and the same filter type is given again in the next API call
 * it'll be overwritten with the given latest value.
 * While setting the filter params, if the filter was already configured for the
 * request_handle with filter_type & value and a different filter type is given
 * again in the next API call, the new filter type will be appended to the already existing one
 *
 * While Clearing, if num_filters = 0, then all the filters associated with the request_handle
 * are deleted. Otherwise based on the num_filters and the filter type, the filters
 * associated with the request_handle are cleared
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 *          IN: num_filters            num of filters to be configured
 *          IN: *p_filter_params       List of filter params as per num_filters
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmConfigureFilterParams(
                                        API_MDM_Request_Handle       request_handle,
                                        uint32_t                     num_filters,
                                        API_MDM_FILTER_CONFIG_PARAMS *p_filter_params);

 /*!
 *
 * @Brief         Used to configure the sort params for the dataset
 * While setting the sort params, if the request_handle already holds the
 * sort_type & sort_direction and the same sort type is given again in the next API call
 * it'll be overwritten with the given latest value.
 *
 * While Clearing, if num_sort_params = 0, then all the sort criteria associated with
 * the request_handle are deleted. Otherwise based on the num_sort_params and the sort type,
 * the sort criteria associated with the request_handle are cleared
 *
 * @Params:
 *          IN: request_handle         Handle to the request
 *          IN: num_sort_params        num of sort criterias to be configured
 *          IN: *p_sort_params         List of sort params as per num_sort_params
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmConfigureSortParams(
                                        API_MDM_Request_Handle     request_handle,
                                        uint32_t                   num_sort_params,
                                        API_MDM_SORT_CONFIG_PARAMS *p_sort_params);



/*!
 *
 * @Brief         This API performs the actual sending of the request to the server
 *          If called twice, before the first response is received, the API
 *          returns request in progress status.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_REQUEST_IN_PROGRESS.
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmPerformRequest(
                                    API_MDM_Request_Handle request_handle);


/*!
 *
 * @Brief         This API cancels the request send to server.
 *          Should be called before the response is arrivied
 *          If called after response, this API will return failure.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmCancelRequest(
                                    API_MDM_Request_Handle request_handle);


/*!
 *
 * @Brief         Destroys a created/performed/cancelled request
 * If the Destroy is called without cancelling the request, this API will
 *          implicitly cancels the request and destroys the request.
 *
 * @Params:
 *             IN: request_handle               Handle to the request
 * @return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmDestroyRequest(
                                    API_MDM_Request_Handle request_handle);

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
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmGetNumDataSet(
                                    API_MDM_Object_Handle         generic_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      *p_num_objects);


/*!
 *
 * @Brief         After numer of objects are retrieved
 *          If number of objects are > 1
 *          Give the parent handle and get the corresponding sub metadata
 *                        property handle list as per the sub property requested
 *          The caller is required to call APIMdmGetNumDataSet to know the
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
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmGetDataSetHandles(
                                    API_MDM_Object_Handle         parent_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      start_index,
                                    uint32_t                      *p_num_handle_requested,
                                    API_MDM_Object_Handle         *p_metadata_sub_handle);


/*!
 *
 * @Brief         After retrieving the metadata handle
 *          If single object data is queried:
 *             Give object handle as input
 *             start_index as zero
 *             num elements as 1
 *             and allocate memory for the corresponding object
 *          If paging support is required
 *             Give list of object handles, returned from APIMdmGetDataSetHandles
 *             the  required start_index
 *             the required number of elements from start index
 *                         and allocate memory for the number of elements of the object
 *
 * @Params:
 *          IN: *p_object_handle                List of handles to the base object
 *          IN: start_index            start index in the list of handles passed
 *          IN/OUT: *p_num_elements           number of elements from start index
 *          OUT: *p_data               list of objects to which data has to be filled back
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmRetrieveMetaData(
                                    API_MDM_Object_Handle  *p_object_handle,
                                    uint32_t                start_index,
                                    uint32_t                *p_num_elements,
                                    API_MDM_DATA            *p_data);


/*!
 *
 * @Brief      API retrieves properties by name. The name should be
 *             in the format: "BASE OBJECT NAME:PROPERTYNAME"
 *             This API is to be used by the caller who knows the underlying schema
 *             New properties which are not available in enum - API_MDM_METADATA_PROPERTIES
 *             can also be queried using this API.
 *
 * @Params:
 *             IN: object_handle          Handle to the base object
 *             IN: *p_property_name       Name of the property interested
 *             IN: property_type          Property type
 *             OUT: *p_data               Data returned, memory to be filled by caller
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
*/
API_MDM_STATUS APIMdmRetrieveMetaDataByName(
                                          API_MDM_Object_Handle   object_handle,
                                          uint8_t                 *p_property_name,
                                          API_MDM_DATA_TYPE       property_type,
                                          void                    *p_data);


 /*!
 *
 * @Brief         Clears the response data acquired with the request
 *          Must be called after every data retrieval and usage
 *
 * @Params:
 *             IN: response_handle                 Response handle to be cleared
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmFreeResponse(API_MDM_Response_Handle response_handle);



/*!============================================================================*/
/*!                                               MDM GENERIC INTERFACES -- END - RICHUI                                                          */
/*!============================================================================*/




typedef void (* API_MDM_APP_LISTENER) (
                        uint32_t                   user_context,
                        API_MDM_HANDLE             req_handle,
                        API_MDM_EVENT               event,
                        void *                      payload );




 /*!============================================================================*/
 /*!======================== MDM GENERIC INTERFACES --  THUMBNAIL/CHANNEL LOGO =*/
 /*!============================================================================*/

/*!
 *
 * @Brief    This API is used to configure the data acquisition type for
 *           the appropriate source type with MDM. MDM will acquire and
 *           monitor data only for the sub type of data specified by the
 *           application through this API.
 *           Image mask is not valid for thumbnail/channel logo at present.
 *
 * @Params:
 *
 *             IN: num_localization     num of localization to be configured
 *
 *             IN: localization_config  configure region id /catalogue id with
 *                                      corresponding instance.Instance is mandatory.
 *                                      each region id will be associated with one
 *                                      instance id. if user dont want the existing
 *                                      region id, then client set INVALID REGION ID
 *                                      with same instance id.
 *
 *             IN: data_config         Configure metadata to be acquired for
 *                                      source, data type and the data sub type specified.
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmConfigureDataAcquisitionParam(
                            uint32_t                     num_localization,
                            API_MDM_LOCALIZATION_INFO*   localization_config,
                            API_MDM_MEDIA_CONFIG_PARAMS* data_config);



/*!
 *
 * @Brief    Based on the mdm locator, the source type and the image
 *           type specified by the application, the appropriate image
 *           data is retrieved and passed to the client. The number of
 *           locators specifies how many locator_details are provided.
 *           Each locator gives the detail of the metadata/image to be fetched.
 *           MDM on request to get data first checks the  data presence
 *           in the persistence store and if available passes on to the application.
 *           If not available fetches from the URI given by the client. If image mask is null
 *           mdm will not try acquiring on demand.
 *
 *           The acqusition_mask contains the bit mask reperesent in API_MDM_ACQUSITION_MASK.
 *           NOTE: acquire_on_demand flag is presently unused.
 *           On acquiring the data , if to_be_stored variable is opted then the data
 *           is stored on to the persistence store. If to_be _stored is not
 *           set then the data is available only till the request_handle  is
 *           deleted by the application.
 *
 *           When all the requested data is populated the application is informed
 *           through an event API_MDM_EVENT_DATA_AVAILABLE.In case of failure,
 *           API_MDM_EVENT_DATA_UNAVAILABLE is posted to the client. On partial
 *           acqusition i.e few reqest data is available  and few f the request data is unavailable
 *           API_MDM_EVENT_DATA_PARTIAL_AVAILABLE is passed.
 *
 *           If the image data is to be retrieved for more than one locator
 *           and if for one of the locator the image data is not available,
 *           the parameter "data" for the corresponding locator is initialized to
 *           NULL.
 *           In the data configuration, the application might fill in the required
 *           image type, while in the APIMdmConfigureDataAcquisitionParam the image
 *           requested to be acquired would be superset.(Eg: HD,SD both may be set
 *           for acquisition on configuration but while only HD
 *           may be requested)
 *           NOTE: The memory given is of MDM pool.Its client responsibility to call
 *           destroy data and free the memory.
 *
 * @Params:
 *             IN: data_config           requesting for particular asset type .
 *             IN: *data_info            The image data will be retrieved based on
 *                                       the mdm locator,the source type and the image
 *                                       type information specified by the Application
 *             IN: listener              Callback to post the event when acquisition is
 *                                       successful/ failed for the particular request.
 *             OUT:req_handle            A unique handle will be given. The same will be
 *                                       given on data acquire event for the respective request.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmRequestMetaData(
                                API_MDM_ASSET_CONFIG_PARAMS *         data_config,
                                API_MDM_IMAGE_DATA_INFO*              data_info,
                                API_MDM_APP_LISTENER                  listener,
                                API_MDM_HANDLE *                      req_handle);
/*!
 *
 * @Brief    This SYNC api is used to fetch metadata from mdm.
 *           Based on the mdm locator, the source type and the image
 *           type specified by the application, the appropriate data
 *           will be retrieved and passed to the client. The number of
 *           locators specifies how many locator_details are provided.
 *           Each locator gives the detail of the metadata to be fetched.
 *           In the data configuration, the application might fill in the required
 *           image type(Eg: HD,SD both may be set). metadata type will say, what is
 *           the metadata is asked by application.(like getting url.. )
 *           Application requested information will be available in API_MDM_DATA_INFO.
 *           The metadata result will be filled in *data and memory of this reference
 *           will be allocated/free by application. The resultant data void* will be
 *           recognized by metadata_type. based on metadata_type, the void* will
 *           typecaseted to corresponding datatype
 *
 * @Params:
 *             IN: data_config           requesting for particular asset type .
 *             IN/OU: *data_info         The meta data will be retrieved based on
 *                                       the mdm locator,the source type and the image
 *                                       type information specified by the Application
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmRequestMetaDataSync(
                                API_MDM_METADATA_CONFIG *   data_config,
                                API_MDM_METADATA_INFO *     data_acq_info);
/*!
 *
 * @Brief   This function is used for clearing the config values that is
 *            already set using APIMdmConfigureDataAcquisitionParam
 *
 * @Params:
 *             IN: *data_config          The number of tags that is specified in data_tag
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmClearDataAcquisitionParam(
                                          API_MDM_MEDIA_CONFIG_PARAMS * data_config);




/*!
 *
 * @Brief  This function clears/ frees the memory allocated while retrieving
 *         the image data by MDM and returns with status of API_MDM_STATUS_OK.
 *         The req_handle that is passed to the application when data was
 *         requested(APIMdmRequestMetaData).If the data_ptr is NULL,
 *         the whole request handle data will be freed. If the data ptr is valid
 *         it would delete only that instance.
 *         NOTE: Its client responsiblity to delete all the requests related to a
 *         single request handle if a data_ptr mechanism is used untill which MDM
 *         keeps track of the request handle.
 *
 * @Params:
 *             IN: req_handle      The image tags associated with the
 *                                 request handle will be cleared
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
    API_MDM_STATUS APIMdmDestroyData(
                        API_MDM_HANDLE  req_handle,
                        uint8_t*        data_ptr);

/*!
 *
 * @Brief   This function will return the download status of the asset it
 *          has requested for.The download status will be TRUE only if all
 *          the images present in the index are tried acquiring once even though
 *          few files might be unacquired.
 *          If there are images yet not requested from the list then it would return FALSE.
 *
 * @Params:
 *             IN: API_MDM_ASSET_CONFIG_PARAMS     The status requested would be for this asset
 *             OUT: status                         Status will be reported.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmGetDownloadStatus(
                    API_MDM_ASSET_CONFIG_PARAMS    asset_config,
                    bool *                         status);


/*!
 *
 * @Brief    This API is used to retrieve the  information for a particular
 *           asset type acquisition
 *
 * @Params:
 *             IN:  asset_type             Asset type for which the property is requested
 *             IN:  diag_info_type        Type of request information being made
 *             OUT: diagnostic_info      details for the required asset type and request type
 *@return:
 *          API_MDM_STATUS_OK                   - Successfully retrieved the diagnostics information
 *          API_MDM_STATUS_NOT_OK               - Unable to retrieve the diagnostics information
 *          API_MDM_STATUS_INVALID_PARAMETER    - Invalid Parameter
 *          API_MDM_STATUS_NOT_INITIALISED      - MDM not initialised
 */
 API_MDM_STATUS APIMdmRetrieveProperty(
                                            API_MDM_ASSET_CONFIG_PARAMS     asset_config,
                                            API_MDM_PROPERTY_TYPE           info_type,
                                            API_MDM_PROPERTY_INFO*          retrieve_info);


/*!
 *
 * @Brief    This SYNC api is used to dump all required diagnostic information
 *           of particular feature from MDM . if the source buffer size
 *           is more than destination buffer size, then this api will dump an information
 *           into source buffer based on destination buffer size. In this case return status
 *           will be OK only.
 * @Params:
 *             IN    : feature_type         asking diagnostics information for which feature
 *                                          like Channel logo, thumbnail caching, event logo....
 *
 *             IN/OUT: diagnostics_buffer   MDM will fill all required diagnostics information
 *                                          into this buffer.
 *
 *             IN    : buffer_size          size of downloaded buffer
 *@return:
 *          API_MDM_STATUS_OK                -> if all are success
 *          API_MDM_STATUS_NOT_OK            -> failed to fill the diagnostic information
 *          API_MDM_STATUS_INVALID_PARAMETER -> If any of arguement is invalid
 */
API_MDM_STATUS APIDBG_MDM_GetDiagnosticsInfo(
                            API_MDM_ASSET_PROP_TYPE feature_type,
                            uint8_t *               diagnostics_buffer,
                            uint32_t                buffer_size );

/*!===============================================================================*/
/*!======================== MDM GENERIC INTERFACES -- END-THUMBNAIL/CHANNEL LOGO =*/
/*!===============================================================================*/


/*!===============================================================================*/
/*!======================== MDM GENERIC INTERFACES -- START- [METADATA CACHING]===*/
/*!===============================================================================*/

/*!
 *
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 *          MDM client shall use this function to retrieve the MetaData for
 *          given filter params. MDM will request to the Source of Cache MetaData
 *          to get the response_handle for requested filter params.
 *          MDM client shall request the response handle for request_count starts
 *          from request_index. MDM will returns the Actual No of Objects available
 *          in the response in actual_count & Total No of objects matching
 *          the request in the database(total_count).
 *
 *          Eg. If request count in first query is 100 and request_index = 0 &
 *              total results count = 50 and actual returned is 30
 *              Then next request will have request_count can be 70 and
 *              request_index will be 30
 *
 *          MDM client has to destroy the returned response_handle by using
 *          APIMdmDestroyCacheResponse().
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData.
 *
  *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to get the response Handle
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 */
API_MDM_STATUS APIMdmRequestCacheInfo(
            API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
            API_MDM_Response_Handle *       response_handle);


/*!
 *
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given response handle.
 *
 *          This is syncronous API to retrieve the Cache MetaData.
 *
 *          This function retrieves the Cache Metadata per Property. The caller
 *          pass the required property along with the response_handle which is
 *          acquired from APIMdmRequestCacheInfo(). Parameter p_num_elements
 *          which indicate that MDM caller has allocated that much memory for
 *          p_data to retrieve the MetaData Property. MDM will update
 *          p_num_elements as per MetaData avialability in the Source of
 *          Cache MetaData.
 *
 *          The caller is expected to give the corresponding p_num_elements
 *          memory as per the type of property that is requested.
 *
 * @Params:
 *             [IN]     :  response_handle     Response Handle.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to retrieve the Cache MetaData
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 */
API_MDM_STATUS APIMdmRetrieveCacheInfo(
            API_MDM_Response_Handle         response_handle,
            uint32_t                        start_index,
            uint32_t *                      p_num_elements,
            API_MDM_DATA *                  p_data);


/*!
 *
 * @Brief   The functionality of this API is clear the response data
 *          associated with the request done to retrieve the Cache Info.
 *          This must be called after every data retrieval and the
 *          data is no more needed by MDM Caller.
 *
 * @Params:
 *             [IN]:  response_handle     Handle to the response which has
 *                                        to be cleared
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to Clear the Response.
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 */
API_MDM_STATUS APIMdmDestroyCacheResponse(
            API_MDM_Response_Handle        response_handle);

/*!
 *    This is callback which tells the data provider that VOD DB is downloaded.
 * @param - Downloaded VOD DB file name
 */
typedef API_MDM_STATUS (*MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN) ( API_MDM_DOWNLOAD_STATUS_DATA  * download_status_info);

/*!
 *
 * @Brief   The functionality of this API is to register the callback function to get the db download updates.
 *
 * @Params:
 *             [IN]:  db_clbk    Call back Fn to be registered to get the db download updates.
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 */
API_MDM_STATUS APIMdmRegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk);

 /*!
 *
 * @Brief  This function requests for start downloading DB file based on
 *         asset configuration parameters set.
 *
 * @Params:
 *             IN: data_config     requesting to download for particular asset
 *                                 type and asset property.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmRequestDatabaseDownload(
                                    API_MDM_ASSET_CONFIG_PARAMS *            data_config);

/*!
 *
 * @Brief   This function is to set the subscriber info in MDM.
 *
 * @Params:
 *             [IN]:   subscriber_info to be set
 *
 *@return:
 *          API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK
 *
 */
API_MDM_STATUS APIMDMSetSubscriberInfo(API_MDM_SUBSCRIBER_INFO *subscriber_info);

/*!
 *
 * @Brief   This function is used to set any MDM property , which can we be used furthur by MDM client.
 *
 * @Params:
 *             [IN]:   prop_type - property to be set , value - It is void pointer. which carry any value which need to be set
 *@return:
 *              success case API_MDM_STATUS_OK
 *              error case return depend upon the type of error
 *
 */

API_MDM_STATUS APIMDMSetProperty(
                                 API_MDM_PROPERTY_TYPE    prop_type,void *value);

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
/*!
 *
 * @Brief   This function is to set the locators' info(either service ref OR module id) in MDM for which Channel
 *          Logos/Additional Posters need to be downloaded.This API can be called again with additional posters'
 *          info to be downloaded. However, APIMDMDeletePoster() should be invoked for posters which are no longer
 *          required by the client.
 *
 * @Params:
 *             [IN]:    poster_info to be set
 *             [IN]:    num_posters, number of posters to be acquired
 *
 *@return:
 *          API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK
 *
 */
API_MDM_STATUS APIMDMSetPosterAcquisitionInfo(API_MDM_POSTER_INFO *poster_info, uint32_t num_posters);

/*!
 *
 * @Brief   This function is to delete the poster from ENC storage which is no longer needed.
 *
 * @Params:
 *             [IN]:    del_poster_info, info of poster to be deleted
 *
 *@return:
 *          API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK
 *
 */
API_MDM_STATUS APIMDMDeletePoster(API_MDM_POSTER_INFO *del_poster_info);

/*!
 *
 * @Brief   This function is to get the storage path of a poster which was requested via API APIMDMSetPosterAcquisitionInfo()
 *
 * @Params:
 *             [IN]:    poster_info, info of poster for which path is requested
 *             [OUT]:   poster_path, path of the poster,if downloaded
 *
 *@return:
 *          API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK
 *
 */
API_MDM_STATUS APIMDMGetPosterStoragePath(API_MDM_POSTER_INFO *poster_info, API_MDM_POSTER_PATH_INFO *poster_path);
#endif

/*!
 *
 * @Brief   This function is to update the NVRAM reset info to the module to take further action if any required.
 *
 * @Params:
 *          None
 *
 *@return:
 *          API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK
 *
 */
API_MDM_STATUS APIMDMNotifyResetInfo(void);

/*!
 *
 * @Brief   This function is to get the poster diagnostics info.
 *
 * @Params:
 *              [IN]:   diaginfo_buffer, Buffer to fill diagnostics info
 *              [IN]:   buffer_size, size to fill
 *
 *@return:
 *          API_MDM_STATUS_OK
 *
 */
API_MDM_STATUS APIMDMGetDiagnosticsPosterAcquitionInfo(char *diaginfo_buffer, uint16_t buffer_size);

/*!===============================================================================*/
/*!======================== MDM GENERIC INTERFACES -- END- [METADATA CACHING] =*/
/*!===============================================================================*/


#ifdef __cplusplus
}
#endif




#endif /*! __INC_API_MDM__ */



