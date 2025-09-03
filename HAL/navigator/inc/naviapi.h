/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core Service Layer
*  Task/Module Name    :  NAVIGATOR
*  File Name           :  naviapi.h
*  Author              :  Raghavendra Vemappa
*  Originated          :  24/9/2010
*
*  Description         :  Prototypes of the api for MH Core Navigator module
*
*****************************************************************************/


#ifndef _INCLUDE_API_NAVIGATOR_H_DEFINED
#define _INCLUDE_API_NAVIGATOR_H_DEFINED



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @addtogroup general_definitions  */
/* @{ */
#define NAV_UPNP_ROOT_CONTAINER_ID      "0" /* Value as per UPNP Spec */

#define NAV_COMPONENT_ID                (20)   /*! @brief The unique Component ID of Navigator */

#define NAV_ENGINE_INTERFACE_ID     (0x02) /*! @brief The Interface ID with Engine */

#define NAV_INVALID_HANDLE              (0)    /*! @brief Valud of Invalid Handle value*/

#define NAV_INVALID_INDEX              (0XFF)    /*! @brief Valud of Invalid Handle value
                                                                         for all the handles defined by Navigator. */
#define NAV_INTERNAL_ERROR                            (0xFF)    /*! @brief Navigator internal error for app*/
#define NAV_INVALID_ULONG_IDENTFIER         (0xFFFFFFFF)
/* @} */


/** @addtogroup configurations */
/* @{ */
#define NAV_MAX_URI_LEN                                                              (256)   /*!< @brief Maximum Length of URL */

#define NAV_MAX_STR_LEN                                                              (256)  /*!< @brief Maximum Length of string */

#define NAV_MAX_OBJ_ID_BUFF_LEN                                                      (13) /*This is in accordance with our implementation os RS ids*/

#define NAV_MAX_DATE_TIME_LEN                                                        (32)

#define NAV_MAX_DEVICE_FILTER_LEN                                      (256)     /*!< @brief Maximum number of filters */

#define NAV_MAX_UDN_LEN                                                             (256)  /*!< @brief Maximum length of udn  */

#define NAV_MAX_SEARCH_TARGET_LEN                                          (128)

#define NAV_MAX_SUPPORTED_SORT_CRITERIA                                 (10)

#define NAV_MAX_SUPPORTED_SEARCH_CRITERIA                             (10)

#define NAV_MAX_IMAGE_MIME_TYPES                                       (3)

#define NAV_MAX_AUDIO_MIME_TYPES                                       (3)

#define NAV_MAX_VIDEO_MIME_TYPES                                       (3)

#define NAV_MAX_IP_LEN  (16)

/*!< @brief Max length for the DRM device Identifier. */
#define NAV_MAX_DRM_DEVICE_ID_LEN                                      (36)

#ifndef NAV_MAX_NUM_OF_DEVICE_FILTERS
#define NAV_MAX_NUM_OF_DEVICE_FILTERS (4)    /* This is expected to be set in defines.mk, otherwise default value is this */
#endif

#define NAV_MAX_DISC_HANDLE_LEN (10)

/* @}*/

/*! \file api_navigator.h
 *  \brief API for MH Core navigator - Navigator module.
 *
 * The Navigator module is responsible for the device discovery and gives the
 * catalog browsing and global search options.
 *
 */


 /*****************************************************************************\
  \Type Defines
\*****************************************************************************/
/*! @brief Used by the API caller to establish the context of the NAVIGATOR call-back fucntions */
typedef NAV_ULONG NAV_USER_COOKIE;

/*! @brief Handle to any operation- discovery/browse/search - performed on NAVIGATOR*/
typedef NAV_ULONG NAV_OPERATION_HANDLE;

/*! @brief NAVIGATOR timer handle*/
typedef void* NAV_TMR_HDL;


/* @} */

 /*****************************************************************************\
  \                                             Enumerations Section Begin
\*****************************************************************************/

typedef enum _nav_device_type
{
    DLNA_DMS = 1,                       /*! \brief  Digital Media Server */
    DLNA_DMR,                            /*! \brief  Digital Media Renderer (currently not supported) */
    DLNA_DMC,                             /*! \brief  Digital Media Control point */
    DLNA_DMP,                              /*! \brief  Digital Media Player */
    DLNA_DMU,                             /*! \brief  Digital Media Uploader (currently not supported) */
    DLNA_COMBO,                        /*! \brief  Digital Media Player,Server (currently not supported) */
    OIG_CLIENT,                            /*! \brief  On Demand Information Generator */
    AGF_CLIENT,                          /* KBW Specific Search */
    AGF_METER                            /* KBW Specific Search */
}NAV_DEVICE_TYPE;

 /*! \brief  type of devices to search */

 typedef enum _nav_discovery_type
 {
     DLNA_DISCOVER_DMS = 1,                       /*! \brief  Digital Media Server */
     DLNA_DISCOVER_DMR,                            /*! \brief  Digital Media Renderer (currently not supported) */
     DLNA_DISCOVER_ALL,                              /*! \brief  discover all type of devices(server,renderer etc) */
     DISCOVER_OIG_SERVER,                          /*! \brief  On Demand Information Generator */
     DISCOVER_AGF_METER                            /* KBW Specific Search */
 }NAV_DISCOVERY_TYPE;

 typedef enum _nav_supported_protocols
 {
     NAV_SUPPORTED_PROTOCOL_HTTP,
     NAV_SUPPORTED_PROTOCOL_RTP,
     NAV_SUPPORTED_PROTOCOL_HTTPANDRTP
 }NAV_SUPPORTED_PROTOCOLS;

 typedef enum _nav_session_type
 {
     NAV_SESSION_TYPE_DISCOVERY_SESSION,
     NAV_SESSION_TYPE_BROWSE_SESSION,
     NAV_SESSION_TYPE_SEARCH_SESSION
 }NAV_SESSION_TYPE;

 /*! \brief  navigator results */

 typedef enum  _nav_api_status
 {
     NAV_STATUS_OK,
     NAV_STATUS_NOT_OK,
     NAV_STATUS_ASYNC,
     NAV_STATUS_INVALID_PARAMS,
     NAV_STATUS_FEATURE_NOT_SUPPORTED,
     NAV_STATUS_NOT_INITIALIZED,
     NAV_STATUS_SYNC_POST_FAILED,
     NAV_STATUS_NAV_ALREADY_INITIALIZED,
     NAV_STATUS_POST_FAILED
 }NAV_API_STATUS;

    /*! \brief  _nav_api_type */

  typedef enum _nav_api_type
  {
      NAV_API_TYPE_DISCOVERY,
      NAV_API_TYPE_BROWSE,
      NAV_API_TYPE_SEARCH,
      NAV_API_TYPE_GENERIC
  } NAV_API_TYPE;

  /*! \brief  navigator property query status */

 typedef enum  _nav_property_query_status
 {
     NAV_QUERY_STATUS_OK,
     NAV_QUERY_STATUS_NOT_OK,              /* when many requests from many session arise at same time */
     NAV_QUERY_STATUS_ASYNC,
     NAV_QUERY_STATUS_INVALID_PARAMS
 }NAV_PROPERTY_QUERY_STATUS;

  /*! \brief  device_information_request */

typedef enum  _nav_browse_request_type
{
    NAV_BROWSE_DIRETCHILDREN,
    NAV_BROWSE_METADATA
}NAV_BROWSE_REQUEST_TYPE;

 /*! \brief  device_information_request */

 typedef enum  _nav_device_info_request_type
 {
     NAV_DEVICE_INFO_PARTIAL,
     NAV_DEVICE_INFO_COMPLETE
 }NAV_DEVICE_INFO_REQUEST_TYPE;

 /*! @brief Enumeration listing the validity states of Parameter Bag Parameter */

 typedef enum _nav_parameter_validity
 {
     NAV_PARAMETER_INVALID,      /*!< Parameter Invalid */
     NAV_PARAMETER_VALID         /*!< Parameter valid */
 }NAV_PARAMETER_VALIDITY;


 /*! @brief Enumeration listing the Status of Results Retrieval. */

 typedef enum _nav_result_retrieval_status
 {
     NAV_RESULT_RETRIEVAL_FAILED,     /*!< @brief Result Retrieval Failed */
     NAV_RESULT_RETRIEVAL_SUCCESS,     /*!< @brief Result Retrieval Success */
     NAV_RESULT_RETRIEVAL_INSUFFICIENT_MEMORY     /*!< @brief Result Retrieval Insufficient memory */
 }NAV_RESULT_RETRIEVAL_STATUS;

 /*! @brief Enumeration listing type of data's possible. */

 typedef enum _nav_type_of_data
 {
     NAV_TYPE_INT,     /*!< @brief integer type of data */
     NAV_TYPE_STRING,     /*!< @brief string type of data */
     NAV_TYPE_AGGREGATE     /*!< @brief aggregate(void *) type of data */
 }NAV_TYPE_OF_DATA;

 /*! \brief  _nav_param_sort_type  */
typedef enum _nav_param_sort_type
{
    NAV_SORT_NONE,
    NAV_SORT_TITLE,         /*! \brief  SORT_CRITERIA */
    NAV_SORT_SCHEDULED_START_TIME,
    NAV_SORT_CHANNEL_NUMBER,  /*ULive01505195*/
    NAV_SORT_DOWNLOAD_ENDTIME,
    NAV_SORT_SERIES_LINKED,   /*ULive01505195*/
    NAV_SORT_EXPIRATION_TIME  /*ULive01505195*/
}NAV_PARAM_SORT_TYPE;

 /*! \brief  _nav_param_sort_criteria  */

typedef enum _nav_param_sort_order
{
    /*! \brief  SORT_CRITERIA based on title, this can be extendible to any other sort criteria */
     NAV_SORT_ORDER_NONE,
     NAV_SORT_ASCENDING,
     NAV_SORT_DESCENDING
}NAV_PARAM_SORT_ORDER;

typedef enum _nav_set_parameter_type
{
    NAV_SET_PARAMETER_LVP,
    NAV_SET_PARAMETER_VIEW_STATUS,
    NAV_SET_PARAMETER_FULLY_VIEW_STATUS,
    NAV_SET_PARAMETER_REPORTED_VIEWED
}NAV_SET_PARAMETER_TYPE;

typedef enum _nav_param_search_criteria
{
    NAV_SEARCH_NONE,
    NAV_SEARCH_TITLE,                              /*! \brief  SEARCH_CRITERIA */
    NAV_SEARCH_DATE,
    NAV_SEARCH_SERIES_ID,
    NAV_SEARCH_RATING,
    NAV_SEARCH_RECORDED_START_DATE_TIME,
    NAV_SEARCH_CHANNEL_NR,
    NAV_SEARCH_GENRE,
    NAV_SEARCH_EXTENDED_GENRE,
    NAV_SEARCH_IPPV,
    NAV_SEARCH_OPPV,
    NAV_SEARCH_BOOKINGTYPE,
    NAV_SEARCH_BOOKINGLOCK,
    NAV_SEARCH_KEEP, /*Dixit - To be added*/
    NAV_SEARCH_RECSTATUS,
    NAV_SEARCH_CONTENT_STATUS, /* Dixit - To be added - Usage not clear - Download status record status here*/
    NAV_SEARCH_ISVIEWED,
    NAV_SEARCH_ISCOLLAPSED,
    NAV_SEARCH_PROP_FLAGS, /* Dixit required for checking if PPV event contains FECM */
    NAV_SEARCH_RECORDING_SHAREABLE,
    NAV_SEARCH_FINAL_EXPIRY_DATE,
    NAV_SEARCH_REMINDER_STATUS,
    NAV_SEARCH_DOWNLOAD_STATUS,
    NAV_SEARCH_BASE_TYPE,
    NAV_SEARCH_BOOKING_SOURCE,
    NAV_SEARCH_PDL_CONTENT_TYPE,
    NAV_SEARCH_SUBSCRIPTION,
    NAV_SEARCH_CLEAR,
    NAV_SEARCH_HEP_PURCHASED,
    NAV_SEARCH_SIGNUP_ID,
    NAV_SEARCH_IS_SERIES_LINKED,
    NAV_SEARCH_GROUP_TYPE,/*ULive01505195*/
    NAV_SEARCH_PROGRAM_ID,
    NAV_SEARCH_SCHD_START_TIME,
    NAV_SEARCH_RECORD_TASK_ID, /* upnp:srsRecordTaskID */
    NAV_SEARCH_ALL
}NAV_PARAM_SEARCH_CRITERIA;

typedef enum _nav_param_filter_type
{
    NAV_FILTER_ALL,
    NAV_FILTER_TITLE,                 /* Dublin Core */ /* GSA. result_name and GSA.sort_name*/
    NAV_FILTER_DATE,                  /* Dublin Core */ /* GSA. result_name and GSA.sort_name*/
    NAV_FILTER_OBJECT_ID,             /* DIDL-Lite */ /* GSA.locator - including mrdvr://udn/id*/
    NAV_FILTER_PARENT_ID,             /* DIDL-Lite */
    NAV_FILTER_CHANNEL_ID,            /* UPnP */     /* GSA. channel_locator*/
    NAV_FILTER_SERIES_ID,             /* UPnP */ /* GSA.series_id*/
    NAV_FILTER_RATING,                /* UPnP */ /* GSA. parental_rating*/
    NAV_FILTER_RECORD_START_DATETIME, /* UPnP */ /* GSA. recorded_time*/
    NAV_FILTER_DURATION,              /* DIDL-Lite */ /* GSA.duration*/
    NAV_FILTER_RECORD_DURATION,       /* DIDL-Lite */ /* GSA. actual_duration*/
    NAV_FILTER_THUMBNAIL_URL,         /* UPnP upnp:icon */
    NAV_FILTER_PDL_ASSET_ID,
    NAV_FILTER_PDL_CATALOG_ID,
    NAV_FILTER_PDL_GROUP_ID,
    NAV_FILTER_PDL_CONTENT_TYPE,
    NAV_FILTER_RES,                  /* DIDL-Lite */
    NAV_FILTER_GENRE,                /* vx:X_genre */ /* GSA.genre*/
    NAV_FILTER_SUB_GENRE,            /* vx:X_genre@extended */ /* GSA.sub_genre*/
    NAV_FILTER_HD_FLAG,              /* vx:X_flags */  /* GSA. content, GSA. dvr_flag*/
    NAV_FILTER_SD_FLAG,              /* vx:X_flags */  /* GSA. content, GSA. dvr_flag*/
    NAV_FILTER_3D_FLAG,              /* vx:X_flags */  /* GSA. content, GSA. dvr_flag*/
    NAV_FILTER_LINKED_FLAG,          /* vx:X_flags */ /* GSA.content, GSA. dvr_flag */
    NAV_FILTER_IPPV_FLAG,            /* vx:X_flags */   /* GSA.content, GSA. dvr_flag*/
    NAV_FILTER_OPPV_FLAG,            /* vx:X_flags */ /* GSA.content, GSA. dvr_flag */
    NAV_FILTER_REC_STATUS,           /* vx:X_recStatus*/  /* GSA.record_state */
    NAV_FILTER_CONTENT_STATUS,       /* vx:X_recStatus@contentStatus maps to XCONTENT_STATUS GSA.content_status; Open - Dilip to check usage in Fusion */
    NAV_FILTER_IS_FAILED,            /* vx:X_recStatus@failed GSA.is_failed */
    NAV_FILTER_RESTRICTED,           /* DIDL-Lite */
    NAV_FILTER_CLASS,
    NAV_FILTER_CHILD_COUNT,
    NAV_FILTER_SEARCHABLE,
    NAV_FILTER_DESCRIPTION,                   /* dc:description */
    NAV_FILTER_LONG_DESCRIPTION,              /* upnp:longdescription */
    NAV_FILTER_PROGRAM_ID,                    /* upnp:programID */
    NAV_FILTER_CHANNEL_NR,                    /* upnp:channelNr */
    NAV_FILTER_CHANNEL_NAME,                  /* upnp:channelName */
    NAV_FILTER_SCHD_START_TIME,               /* upnp:scheduledStartTime */
    NAV_FILTER_SCHD_END_TIME,                 /* upnp:scheduledEndTime */
    NAV_FILTER_SCHD_DURATION,                 /* upnp:scheduledDuration */
    NAV_FILTER_SRS_REC_SCHD_ID,               /* upnp:srsRecordScheduleID */
    NAV_FILTER_SRS_REC_TASK_ID,               /* upnp:srsRecordTaskID */
    NAV_FILTER_LAST_PLAYBACK_POS,             /* vx:X_lastPlaybackPosition */
    NAV_FILTER_SERVICE_TYPE,                  /* vx:X_serviceType */
    NAV_FILTER_PARENT_SERV_LOCATOR,           /* vx:X_parentServiceLocator */
    NAV_FILTER_BASE_TYPE,                     /* vx:X_baseType */
    NAV_FILTER_BOOKING_TIME,                  /* vx:X_bookingTimeOffset */
    NAV_FILTER_BOOKING_TYPE,                  /* vx:X_bookingType */
    NAV_FILTER_BOOKING_DISK_QUOTA_NAME,       /* vx:X_bookingDiskQuotaName */
    NAV_FILTER_BOOKING_ACTIVE,                /* vx:X_bookingActive */
    NAV_FILTER_BOOKING_KEEP,                  /* vx:X_bookingKeep */
    NAV_FILTER_BOOKING_LOCK,                  /* vx:X_bookingLock */
    NAV_FILTER_EXTENSION_START_DURATION,      /* vx:X_extensionStartDur */
    NAV_FILTER_REC_EXCEPTION,                 /* vx:X_recStatus@exception */
    NAV_FILTER_REC_STATE,                     /* vx:X_recStatus@recState */
    NAV_FILTER_REMINDER_STATUS,               /* vx:X_reminderStatus */
    NAV_FILTER_BOOKING_SOURCE,                /* vx:X_bookingSource */
    NAV_FILTER_CANONICAL_NAME,                /* vx:X_canonicalName */
    NAV_FILTER_IS_SERIES_LINKED,              /* vx:X_isSeriesLinked */
    NAV_FILTER_IS_VIEWED,                     /* vx:X_isViewed */
    NAV_FILTER_PDL_DOWNLOAD_STATUS,           /* vx:X_pdlDownloadStatus */
    NAV_FILTER_PDL_PLAYBACK_AVAILABLE,        /* vx:X_pdlPlaybackAvailable */
    NAV_FILTER_PUSH_LOCATOR,                  /* vx:X_pushLocator */
    NAV_FILTER_REC_SHAREABLE,                 /* vx:X_recordingShareable */
    NAV_FILTER_CONTENT_FLAGS,                 /* vx:X_ContentFlags */
    NAV_FILTER_FINAL_EXPIRY_DATE,             /* vx:X_FinalExpiryDate */
    NAV_FILTER_FECM_ID,                       /* vx:X_FECMID */
    NAV_FILTER_PURCHASE_PACKET,               /* vx:X_PurchasePacket@Valid */
    NAV_FILTER_PURCHASE_PACKET_VALID,         /* vx:X_PurchasePacket@Valid */
    NAV_FILTER_BOOKING_TIME_OFFSET,           /* vx:X_bookingTimeOffset */
    NAV_FILTER_IS_PLAYING,                    /* vx:X_isPlaying */
    NAV_FILTER_RES_SIZE,                      /* res@size */
    NAV_FILTER_AUDIO_TYPE,                    /* vx:X_audioType */
    NAV_FILTER_DISK_ESTIMATED_SIZE,           /* vx:X_DiskEstimatedSize */
    NAV_FILTER_PAY_PERVIEW,                   /* upnp:payPerView */  /* Boolean */
    NAV_FILTER_CONTENT_URI,                   /* vx:X_ContentSourceURL */
    NAV_FILTER_IS_FULLY_VIEWED,               /* vx:X_isFullyViewed */
    NAV_FILTER_SIGNUP_CRID_INFO,
    NAV_FILTER_OPPV_OPCODE,                   /* vx:X_OPPVCode */
    NAV_FILTER_OPCODEDOWNLOAD_EXCEPTION_CODE,
    NAV_FILTER_IPVOD_EXPIRY_TIME,
    NAV_FILTER_MED,
    NAV_FILTER_SERIES_TITLE,
    NAV_FILTER_EPG_INFO_BITS,
    NAV_FILTER_SIGNUP_ID,
    NAV_FILTER_IS_COLLAPSED,
    NAV_FILTER_DOWNLOAD_ENDTIME,
    NAV_FILTER_BOOKING_SAVE,
    NAV_FILTER_GROUP_TYPE, /*ULive01505195*/
    NAV_FILTER_EXPIRATION_TIME, /*ULive01505195*/
    NAV_FILTER_HEP_PURCHASED,
    NAV_FILTER_REPORTED_VIEWED,
    NAV_FILTER_OFFER_ID,
    NAV_FILTER_XTV_PHY_ASSET_ID               /* vx:X_XtvPhyAssetId */
}NAV_PARAM_FILTER_TYPE;


  /*! \brief  _nav_device_notify_type */

typedef enum _nav_device_notify_type
{
    NAV_DEV_ADDED_COMPATIBLE,
    NAV_DEV_REMOVED,
    NAV_DEV_UPDATE,
    NAV_DEV_RETRIEVE_LIST,          /*On this Event Application should Retrieve the List */
    NAV_DEV_DISCOVERY_TIMEOUT,
    NAV_DEV_DISCOVERY_FAILED,
    NAV_DEV_DISCOVERY_STOPPED
} NAV_DEVICE_NOTIFY_TYPE;

   /*! \brief  _nav_browse_ntfy_type */

typedef enum _nav_browse_notify_type
{
    NAV_BROWSE_OK,
    NAV_BROWSE_NOT_OK,
    NAV_BROWSE_EMPTY
}NAV_BROWSE_NOTIFY_TYPE;

   /*! \brief  _nav_search_ntfy_type */

typedef enum _nav_search_notify_type
{
    NAV_SEARCH_OK,
    NAV_SEARCH_NOT_OK,
    NAV_SEARCH_EMPTY
}NAV_SEARCH_NOTIFY_TYPE;

   /*! \brief  _nav_response_type */

typedef enum _nav_response_type
{
    NAV_MEDIASHARE_RESPONSE,
    NAV_MRDVR_RESPONSE,
    NAV_INVALID_RESPONSE
}NAV_RESPONSE_TYPE;


   /*! \brief  _nav_device_monitored */

typedef enum _nav_device_monitored
{
    NAV_DMS_MEDIASHARE,
    NAV_DMS_MRDVR,
    NAV_DMS_MEDIASHARE_MRDVR,
    NAV_DMS_MEDIA_GATEWAY,
    NAV_DMS_VIDEOSCAPE,
    NAV_DMS_MRDVR_VIDEOSCAPE,
    NAV_DMS_MAX
}NAV_DEVICE_MONITORED;

typedef enum _nav_server_type
{
   NAV_SERVER_TYPE_INVALID,
   NAV_SERVER_TYPE_MEDIASHARE,
   NAV_SERVER_TYPE_MRDVR,
   NAV_SERVER_TYPE_MEDIAGATEWAY,
   NAV_SERVER_TYPE_VIDEOSCAPE,
   NAV_SERVER_TYPE_MAX
}NAV_SERVER_TYPE;


/*! \brief  _nav_discovery_session_status */

typedef enum _nav_disc_session_status
{
    NAV_DISC_SESSION_ADDED,
    NAV_DISC_SESSION_REMOVED
}NAV_DISC_SESSION_STATUS;


/*! \brief  type of NAV browse objects */
typedef enum _nav_object_type
{
    CDS_DUMMY,
    CDS_ITEM,
    CDS_AUDIO_ITEM,
    CDS_MUSIC_TRACK,
    CDS_AUDIO_BROADCAST,
    CDS_AUDIO_BOOK,
    CDS_VIDEO_ITEM,
    CDS_MOVIE,
    CDS_VIDEO_BROADCAST,
    CDS_MUSIC_VIDEOCLIP,
    CDS_IMAGE_ITEM,
    CDS_PHOTO,
    CDS_PLAYLIST_ITEM,
    CDS_TEXT_ITEM,
    CDS_CONTAINER,
    CDS_ALBUM,
    CDS_PHOTO_ALBUM,
    CDS_MUSIC_ALBUM,
    CDS_GENRE,
    CDS_MUSIC_GENRE,
    CDS_MOVIE_GENRE,
    CDS_PLAYLIST_CONTAINER,
    CDS_PERSON,
    CDS_MUSIC_ARTIST,
    CDS_STORAGE_SYSTEM,
    CDS_STORAGE_VOLUME,
    CDS_STORAGE_FOLDER,
    /********** PRIVATE CONTAINER TYPES *********/
    PRIVATE_AUDIO_ROOT,
    PRIVATE_VIDEO_ROOT,
    PRIVATE_IMAGE_ROOT,
    PRIVATE_INTERNET_ROOT,
    PRIVATE_FOLDER_ROOT,
    PRIVATE_GENRE_ROOT,
    PRIVATE_PUBLISHER_ROOT,
    PRIVATE_ALBUM_ROOT,
    PRIVATE_PLAYLIST_ROOT,
    PRIVATE_ARTIST_ROOT,
    PRIVATE_DATE_ROOT,
    PRIVATE_ALL_ROOT,
    PRIVATE_ALL_ITEM_TYPE
} NAV_OBJECT_TYPE;

/*! \brief  Navigator Parameters  */

/*! \brief  _nav_param_type  */

typedef enum _nav_param_type
{
    NAV_PARAM_TYPE_INVALID,
    NAV_PARAM_TYPE_INT_INVLAID_LOW,
    NAV_PARAM_TYPE_BROWSE_SEARCH_SEARCH_CRITERIA,               /* Search Criteria to be followed */
    NAV_PARAM_TYPE_DISCOVERY_TIMEOUT,                           /*  Device Discovery Timeout (if app is Client)*/
    NAV_PARAM_TYPE_DISCOVERY_ADVERTISEMENT_TIMEOUT,             /* Time after which advertisements to be resent (if application is Server) */
    NAV_PARAM_TYPE_DISCOVERY_BLOCK_ADVERTISEMENT_FLAG,          /* Block sending Advertisements(server) */
    NAV_PARAM_TYPE_DISCOVERY_BLOCK_DEVICE_UPDATE_NOTIFICATIONS, /* Blocks the device update notifications */
    NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE,                    /* Type of application(player, server etc) */
    NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE,                    /* Discovery Criteria to be followed(server,renderere)*/
    NAV_PARAM_TYPE_BROWSE_OBJECT_TYPE_FILTER,                   /* Browse Filter to be used in Browse Request(Not DLNA standard),
                                                                                                           bitmask containing all browse object type filters,
                                                                                                           currently only one type is supported */
    NAV_PARAM_TYPE_ACTION_RESULT_FORMAT,                        /* Parameter representing SOAP action result format: ULive01723356*/
    NAV_PARAM_TYPE_INT_INVLAID_HIGH,

    NAV_PARAM_TYPE_STRING_INVLAID_LOW,
                                                               /*!< @brief This enumeration denotes the least value of string type search param enums.
                                                                                                           Any new string type enum must be added such that its value is higher than this. */
    NAV_PARAM_TYPE_GENERIC_USER_AGENT,                          /* User-Agent Header for HTTP */
    NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE,
    NAV_PARAM_TYPE_DEVICE_ID,                                   /* disc_handle##udn will be used to retrieve partial info from discvry session */
    NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET,                     /* Search Target String */
    NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL,                   /* control URL on which action is to made */
    NAV_PARAM_TYPE_STRING_INVLAID_HIGH,

    NAV_PARAM_TYPE_AGGREGATE_INVALID_LOW ,
    NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA,                 /* Sort Criteria to be followed */
    NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER,                     /* Array which contains filters */
    NAV_PARAM_TYPE_BROWSE_REQUEST,                            /* Browse Request to be made(NAV_BROWSE_REQUEST structure) */

    NAV_PARAM_TYPE_SET_PARAM_LVP_AT_SERVER,                     /* Set last viewed position at server */
    NAV_PARAM_TYPE_SET_PARAM_LVP_STR_OBJECT_ID,                 /* Object id of the object for which LVP need to be set */
    NAV_PARAM_TYPE_SET_PARAM_LVP_INT_LVP,                       /* LVP value that need to be set */
    NAV_PARAM_TYPE_SET_PARAM_LVP_STR_CONTROL_URL,               /* Control URL of the server */
    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,

    NAV_PARAM_TYPE_SEARCH_CONFIGURATION,                        /* Search configuration to be used to perform search */
    NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE,                      /* asset type required in search response */
    NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA,                      /* search criteria to be used for search operation */
    NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA,                        /* sort criteria to be used on search response */
    NAV_PARAM_TYPE_SEARCH_FILTERS,                              /* Filters i.e. properties required from search response assets */
    NAV_PARAM_TYPE_AUTHENTICATION_SETTINGS,  /*Aggregated Value set should be of type NAV_PARAM_AUTHENTICATION_SETTINGS*/
    NAV_PARAM_TYPE_AGGREGATE_INVALID_HIGH
} NAV_PARAM_TYPE;


 /* session specific parameters which are read-only parameters*/

typedef enum _nav_session_property_type
{
    NAV_SESSION_PROPERTY_INT_INVLAID_LOW,
    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT,                /* Number of compatible devices discovered (read-only)*/
    NAV_SESSION_PROPERTY_INT_INVLAID_HIGH,
    NAV_SESSION_PROPERTY_STRING_INVLAID_LOW,
    NAV_SESSION_PROPERTY_BROWSE_SEARCH_SUPPORTED_SORT_CRITERIA, /* Supported sort criteria (read-only) */
    NAV_SESSION_PROPERTY_SEARCH_SUPPORTED_SEARCH_CRITERIA,      /* Supported search criteria (read-only) */
    NAV_SESSION_PROPERTY_STRING_INVLAID_HIGH,
    NAV_SESSION_PROPERTY_AGGREGATE_INVALID_LOW,
    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST,         /* device information request */
    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING,  /* CQ1256712: device information request through UDN */
    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST,         /* List of the compatible devices discovered (read-only)*/
    NAV_SESSION_PROPERTY_BROWSE_SEARCH_GET_REQUIRED_METADATA,   /* Get Required Metadata */
    NAV_SESSION_PROPERTY_BROWSE_SEARCH_ALLOCATED_SUPPORTED_SORT_CRITERIA_MEMORY,   /* Allocated memory for supported sort criteria */
    NAV_SESSION_PROPERTY_SEARCH_ALLOCATED_SUPPORTED_SEARCH_CRITERIA_MEMORY,        /* Allocated memory for supported search criteria */
    NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS,                /*  Total and current index of the given file will be returned
                                                                    this is to support play from here use-case */
    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC,    /*CQ01482617: List of the compatible devices discovered (read-only)returned synchronously*/
    NAV_SESSION_PROPERTY_AGGREGATE_INVALID_HIGH
}NAV_SESSION_PROPERTY_TYPE;

  /* Common parameters which are read-only parameters*/

 typedef enum _nav_common_parameters_type
 {
     NAV_COMMON_PARAMETERS_INT_INVLAID_LOW,
     NAV_COMMON_PARAMS_PROTOCOLS_SUPPORTED,
     NAV_COMMON_PARAMETERS_INT_INVLAID_HIGH,

     NAV_COMMON_PARAMETERS_STRING_INVLAID_LOW,
     NAV_COMMON_PARAMS_MODEL_NAME,             /* STB Model Name */
     NAV_COMMON_PARAMETERS_STRING_INVLAID_HIGH,

     NAV_COMMON_PARAMETERS_AGGREGATE_INVALID_LOW,
     NAV_COMMON_PARAMS_SUPPORTED_MIME_TYPES,   /* Supported mime types */
     NAV_COMMON_PARAMETERS_AGGREGATE_INVALID_HIGH
 }NAV_COMMON_PARAMETERS_TYPE;

 typedef enum _nav_logical_operator_
 {
     NAV_LOGICAL_OP_NONE,
     NAV_LOGICAL_OP_AND,
     NAV_LOGICAL_OP_OR
 }NAV_LOGICAL_OPERATOR;

  typedef enum _nav_operator_
  {
      NAV_OPERATOR_NONE,
      NAV_OPERATOR_LESS_THEN,
      NAV_OPERATOR_GREATER_THEN,
      NAV_OPERATOR_LESS_THEN_EQUAL_TO,
      NAV_OPERATOR_GREATER_THEN_EQUAL_TO,
      NAV_OPERATOR_EQUAL_TO,
      NAV_OPERATOR_NOT_EQUAL_TO,
      NAV_OPERATOR_CONTAINS
  }NAV_OPERATOR;

   typedef enum _nav_language_
   {
      NAV_LANGUAGE_INVALID,
      NAV_LANGUAGE_ENGLISH,
      NAV_LANGUAGE_HEBREW

   }NAV_LANGUAGE;

   typedef enum _navigator_action_result_format
   {/*ULive01723356*/
       NAV_ACTION_RESULT_FORMAT_MIN,
       NAV_ACTION_RESULT_FORMAT_AGGREGATE,
       NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE,
       NAV_ACTION_RESULT_FORMAT_MAX
   }NAV_ACTION_RESULT_FORMAT;

    typedef enum _nav_authentication_status
    {
        NAV_AUTHENTICATION_SUCCESS,
        NAV_AUTHENTICATION_DUMMY,
        NAV_AUTHENTICATION_ERROR,
        NAV_AUTHENTICATION_USER_CREDENTIALS_ERROR,
        NAV_AUTHENTICATION_COMMUNICATION_ERROR,
        NAV_AUTHENTICATION_INVALID_CREDENTIALS_ERROR,
        NAV_AUTHENTICATION_SEC_DEVICE_ERROR,
        NAV_AUTHENTICATION_DEVICE_PROBLEM_ERROR,
        NAV_AUTHENTICATION_NUM_OF_DEVICES_EXCEED_ERROR,
        NAV_AUTHENTICATION_SECURITY_ERROR,
        NAV_AUTHENTICATION_TIMEOUT_ERROR,
        NAV_AUTHENTICATION_SERVER_ERROR,
        NAV_AUTHENTICATION_OUT_OF_RESOURCE,
        NAV_AUTHENTICATION_SERVER_BUSY,
        NAV_AUTHENTICATION_UNKNOWN_ERROR,
        NAV_AUTHENTICATION_FAILED,
        NAV_AUTHENTICATION_LAST
    } NAV_AUTHENTICATION_STATUS;

 /*****************************************************************************\
  \                                             Enumerations Section End
\*****************************************************************************/


  /*****************************************************************************\
   \                                          Structures/Unions section Begin
 \*****************************************************************************/
 /*! \brief  string type of data  */
 typedef struct _nav_string_data
 {
     NAV_UBYTE   *string;
     NAV_ULONG    string_len;
 }NAV_STRING_DATA;

 /*! \brief  structure type of data  */
 typedef struct _nav_aggregate_data
 {
     void    *data;
     NAV_ULONG data_len;
 }NAV_AGGREGATE_DATA;

 /* initialisation parameters for Navigator module */

 typedef struct _nav_init_params
 {
     NAV_USHORT   NAV_TASK_PRIORITY;
     NAV_USHORT   NAV_STACK_SIZE;
 } NAV_INIT_PARAMS;

typedef struct _nav_resolution
{
    NAV_USHORT   height;
    NAV_USHORT   width;
} NAV_RESOLUTION;

typedef struct _nav_device_filter_string_data
{
    NAV_UBYTE   string[NAV_MAX_DEVICE_FILTER_LEN];
    NAV_ULONG   string_len;
}NAV_DEVICE_FILTER_STRING_DATA;

typedef struct _nav_device_filter
{
    NAV_USHORT   number_of_device_filters;
    NAV_DEVICE_FILTER_STRING_DATA   device_filters[NAV_MAX_NUM_OF_DEVICE_FILTERS];
} NAV_DEVICE_FILTER;


/**************************************************************
  ***********Content Directory Service(CDS) HIERARCHY UPnP Device Type****
***************************************************************/
typedef struct _nav_upnp_cds_object
{
    NAV_UBYTE     id[NAV_MAX_STR_LEN];                   /* DIDL-Lite */
    NAV_UBYTE     parent_id[NAV_MAX_STR_LEN];            /* DIDL-Lite */
    NAV_UBYTE     grand_parent_id[NAV_MAX_STR_LEN];      /* Navigator Specific */
    NAV_UBYTE     title[NAV_MAX_STR_LEN];                /* Dublin Core */
    NAV_UBYTE     creator[NAV_MAX_STR_LEN];              /* Dublin Core */
    NAV_UBYTE     class[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_BOOL      restricted;                            /* DIDL-Lite */
    NAV_UBYTE     rating;                                /* UPnP */
    NAV_UBYTE     write_status[NAV_MAX_STR_LEN];         /* UPnP */
    NAV_UBYTE     icon[NAV_MAX_URI_LEN];                 /* UPnP, each container/item will have
                                                            corresponding image associated with it */
} NAV_UPNP_CDS_OBJECT;


/***************************************************************
*************  CDS ITEM HIERARCHY *******************************
***************************************************************/
typedef struct _nav_reource_attributes
{
    NAV_UBYTE  url[NAV_MAX_URI_LEN];
}NAV_RESOURCE_ATTRIBUTES;

typedef struct _nav_upnp_cds_item
{
    NAV_UPNP_CDS_OBJECT           object;

    NAV_UBYTE                     res[NAV_MAX_URI_LEN];             /* DIDL-Lite */
    NAV_UBYTE                     ref_id[NAV_MAX_STR_LEN];          /* DIDL-Lite */
    NAV_UBYTE                     bitmask_flag; /* (MSB)8th bit - HTTP(Set-1)orNon-HTTP(NotSet-0), 7 bit - Supported MIME type(SET-1) or not(NotSet-0) */
    NAV_UBYTE                     albumArtURI[NAV_MAX_URI_LEN];
} NAV_UPNP_CDS_ITEM;

typedef struct _nav_upnp_cds_audio_item
{
    NAV_UPNP_CDS_ITEM   item;
    NAV_ULONG         duration;                                     /* DIDL-Lite */
    NAV_ULONG         bitrate;                                      /* DIDL-Lite */
    NAV_UBYTE         genre[NAV_MAX_STR_LEN];                       /* UPnP */
    NAV_UBYTE         description[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         long_description[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE         publisher[NAV_MAX_STR_LEN];                   /* Dublin Core */
    NAV_UBYTE         language[NAV_MAX_STR_LEN];                    /* Dublin Core */
    NAV_UBYTE         relation[NAV_MAX_STR_LEN];                    /* Dublin Core */
    NAV_UBYTE         rights[NAV_MAX_STR_LEN];                      /* Dublin Core */
} NAV_UPNP_CDS_AUDIO_ITEM;

/* Following are the possible date formats
   Object D that has “2005-02-10” .
   Object A that has “2004-05-08T10:00:00” .
   Object C that has “2004-05-11T12:00:00” .
   Object B that has “2003-02-12T18:30:00” . */

typedef struct _nav_upnp_cds_music_track
{
    NAV_UPNP_CDS_AUDIO_ITEM audio_item;
    NAV_UBYTE               artist[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_UBYTE               album[NAV_MAX_STR_LEN];                   /* UPnP */
    NAV_UBYTE             original_track_number[NAV_MAX_STR_LEN];   /* UPnP */
    NAV_UBYTE             playlist[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             contributor[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             date[NAV_MAX_DATE_TIME_LEN];              /* Dublin Core */
    NAV_UBYTE             time[NAV_MAX_DATE_TIME_LEN];              /* private data */
} NAV_UPNP_CDS_MUSIC_TRACK;

typedef struct _nav_upnp_cds_audio_broadcast
{
    NAV_UPNP_CDS_AUDIO_ITEM audio_item;
    NAV_UBYTE             region[NAV_MAX_STR_LEN];                    /* UPnP */
    NAV_UBYTE             radio_call_sign[NAV_MAX_STR_LEN];           /* UPnP */
    NAV_UBYTE             radio_station_id[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             radio_band[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_UBYTE             channel_num[NAV_MAX_STR_LEN];               /* UPnP */
} NAV_UPNP_CDS_AUDIO_BROADCAST;

typedef struct _nav_upnp_cds_audio_book
{
    NAV_UPNP_CDS_AUDIO_ITEM audio_item;
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             producer[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_UBYTE             contributor[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             date[NAV_MAX_DATE_TIME_LEN];              /* Dublin Core */
    NAV_UBYTE             time[NAV_MAX_DATE_TIME_LEN];              /* private data */
} NAV_UPNP_CDS_AUDIO_BOOK;

typedef struct _nav_upnp_cds_video_item
{
    NAV_UPNP_CDS_ITEM   item;
    NAV_ULONG         duration;                                     /* DIDL-Lite */
    NAV_ULONG         bitrate;                                      /* DIDL-Lite */
    NAV_UBYTE         rating;                                       /* UPnP */
    NAV_UBYTE         genre[NAV_MAX_STR_LEN];                       /* UPnP */
    NAV_UBYTE         long_description[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE         producer[NAV_MAX_STR_LEN];                    /* UPnP */
    NAV_UBYTE         actor[NAV_MAX_STR_LEN];                       /* UPnP */
    NAV_UBYTE         director[NAV_MAX_STR_LEN];                    /* UPnP */
    NAV_UBYTE         description[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         publisher[NAV_MAX_STR_LEN];                   /* Dublin Core */
    NAV_UBYTE         language[NAV_MAX_STR_LEN];                    /* Dublin Core */
    NAV_UBYTE         relation[NAV_MAX_STR_LEN];                    /* Dublin Core */
#if defined(MRDVR_SRS_CLIENT)
    NAV_UBYTE         rs_id[NAV_MAX_STR_LEN];
#endif /* MRDVR_SRS_CLIENT */
    NAV_RESOLUTION    resolution;                                   /* UPnP */
    NAV_ULONG         last_position_this_stb;                       /* UPnP */
    NAV_ULONG         last_position_most_recent_stb;                /* UPnP */
    NAV_ULONG         last_time_position_this_stb;                  /* UPnP */
    NAV_ULONG         last_time_position_most_recent_stb;           /* UPnP */
} NAV_UPNP_CDS_VIDEO_ITEM;

typedef struct _nav_upnp_cds_movie
{
    NAV_UPNP_CDS_VIDEO_ITEM video_item;
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE             dvd_region_code[NAV_MAX_STR_LEN];           /* UPnP */
    NAV_UBYTE             channel_name[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE             scheduled_start_time[NAV_MAX_STR_LEN];      /* UPnP */
    NAV_UBYTE             scheduled_end_time[NAV_MAX_STR_LEN];        /* UPnP */
} NAV_UPNP_CDS_MOVIE;

/* CQ958779: "last viewed position" option doesn't display in the synopsis
            screen for youtube contents */

typedef struct _nav_upnp_cds_video_broadcast
{
    NAV_UPNP_CDS_VIDEO_ITEM video_item;
    NAV_UBYTE             region[NAV_MAX_STR_LEN];                    /* UPnP */
    NAV_UBYTE             channel_number[NAV_MAX_STR_LEN];            /* UPnP */
} NAV_UPNP_CDS_VIDEO_BROADCAST;

typedef struct _nav_upnp_cds_music_videoclip
{
    NAV_UPNP_CDS_VIDEO_ITEM video_item;
    NAV_UBYTE             artist[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             album[NAV_MAX_STR_LEN];                   /* UPnP */
    NAV_UBYTE             scheduled_start_time[NAV_MAX_STR_LEN];    /* UPnP */
    NAV_UBYTE             scheduled_end_time[NAV_MAX_STR_LEN];      /* UPnP */
    NAV_UBYTE             director[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_UBYTE             contributor[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             date[NAV_MAX_DATE_TIME_LEN];              /* Dublin Core */
    NAV_UBYTE             time[NAV_MAX_DATE_TIME_LEN];              /* private data */
} NAV_UPNP_CDS_MUSIC_VIDEOCLIP;

typedef struct _nav_upnp_cds_image_item
{
    NAV_UPNP_CDS_ITEM   item;
    NAV_UBYTE         rating;                                       /* UPnP */
    NAV_UBYTE         long_description[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE         storage_medium[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE         description[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         publisher[NAV_MAX_STR_LEN];                   /* Dublin Core */
    NAV_UBYTE         date[NAV_MAX_DATE_TIME_LEN];                  /* Dublin Core */
    NAV_UBYTE         time[NAV_MAX_DATE_TIME_LEN];                  /* private data */
    NAV_UBYTE         rights[NAV_MAX_STR_LEN];                      /* Dublin Core */
    NAV_RESOLUTION    resolution;                                   /* UPnP */
    NAV_ULONG         size;                                         /* DIDL-Lite */
} NAV_UPNP_CDS_IMAGE_ITEM;

typedef struct _nav_upnp_cds_photo
{
    NAV_UPNP_CDS_IMAGE_ITEM image_item;
    NAV_UBYTE             album[NAV_MAX_STR_LEN];                     /* UPnP */
} NAV_UPNP_CDS_PHOTO;

typedef struct _nav_upnp_cds_playlist_item
{
    NAV_UPNP_CDS_ITEM   item;
    NAV_UBYTE         artist[NAV_MAX_STR_LEN];                      /* UPnP */
    NAV_UBYTE         genre[NAV_MAX_STR_LEN];                       /* UPnP */
    NAV_UBYTE         long_description[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE         storage_medium[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE         description[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         date[NAV_MAX_DATE_TIME_LEN];                  /* Dublin Core */
    NAV_UBYTE         time[NAV_MAX_DATE_TIME_LEN];                  /* private data */
    NAV_UBYTE         language[NAV_MAX_STR_LEN];                    /* Dublin Core */
} NAV_UPNP_CDS_PLAYLIST_ITEM;

typedef struct _nav_upnp_cds_text_item
{
    NAV_UPNP_CDS_ITEM   item;
    NAV_UBYTE         rating;                                       /* UPnP */
    NAV_UBYTE         author[NAV_MAX_STR_LEN];                      /* UPnP */
    NAV_UBYTE         protection[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_UBYTE         long_description[NAV_MAX_STR_LEN];            /* UPnP */
    NAV_UBYTE         storage_medium[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE         description[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         publisher[NAV_MAX_STR_LEN];                   /* Dublin Core */
    NAV_UBYTE         contributor[NAV_MAX_STR_LEN];                 /* Dublin Core */
    NAV_UBYTE         date[NAV_MAX_DATE_TIME_LEN];                  /* Dublin Core */
    NAV_UBYTE         time[NAV_MAX_DATE_TIME_LEN];                  /* private data */
    NAV_UBYTE         relation[NAV_MAX_STR_LEN];                    /* Dublin Core */
    NAV_UBYTE         language[NAV_MAX_STR_LEN];                    /* Dublin Core */
    NAV_UBYTE         rights[NAV_MAX_STR_LEN];                      /* Dublin Core */
} NAV_UPNP_CDS_TEXT_ITEM;

/**************************************************************
**************** CDS CONTAINER HIERARCHY ********************
***************************************************************/

typedef struct _nav_upnp_cds_container
{
    NAV_UPNP_CDS_OBJECT object;
    NAV_USHORT        child_count;                                /* DIDL-Lite */
    NAV_UBYTE         create_class[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_UBYTE         search_class[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_BOOL          searchable;                                 /* DIDL-Lite */
    NAV_BOOL          restricted;                       /* DIDL-Lite */
} NAV_UPNP_CDS_CONTAINER;

typedef struct _nav_upnp_cds_album
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             language[NAV_MAX_STR_LEN];                /* Dublin Core */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             description[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             long_description[NAV_MAX_STR_LEN];        /* UPnP */
    NAV_UBYTE             publisher[NAV_MAX_STR_LEN];               /* Dublin Core */
    NAV_UBYTE             contributor[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             date[NAV_MAX_DATE_TIME_LEN];              /* Dublin Core */
    NAV_UBYTE             time[NAV_MAX_DATE_TIME_LEN];              /* private data */
    NAV_UBYTE             relation[NAV_MAX_STR_LEN];                /* Dublin Core */
    NAV_UBYTE             rights[NAV_MAX_STR_LEN];                  /* Dublin Core */
} NAV_UPNP_CDS_ALBUM;

typedef struct _nav_upnp_cds_music_album
{
    NAV_UPNP_CDS_ALBUM  album;
    NAV_UBYTE         artist[NAV_MAX_STR_LEN];                        /* UPnP */
    NAV_UBYTE         genre[NAV_MAX_STR_LEN];                         /* UPnP */
    NAV_UBYTE         producer[NAV_MAX_STR_LEN];                      /* UPnP */
    NAV_UBYTE         albumArt_url[NAV_MAX_URI_LEN];                  /* UPnP */
    NAV_UBYTE         toc[NAV_MAX_STR_LEN];                           /* UPnP */
} NAV_UPNP_CDS_MUSIC_ALBUM;

typedef struct _nav_upnp_cds_photo_album
{
    NAV_UPNP_CDS_ALBUM  album;
} NAV_UPNP_CDS_PHOTO_ALBUM;


/* This is common for music genre and movie genre */
typedef struct _nav_upnp_cds_genre
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             long_description[NAV_MAX_STR_LEN];        /* UPnP */
    NAV_UBYTE             description[NAV_MAX_STR_LEN];             /* Dublin Core */
} NAV_UPNP_CDS_GENRE;

typedef struct _nav_upnp_cds_music_genre
{
    NAV_UPNP_CDS_GENRE genre;
} NAV_UPNP_CDS_MUSIC_GENRE;

typedef struct _nav_upnp_cds_movie_genre
{
    NAV_UPNP_CDS_GENRE genre;
} NAV_UPNP_CDS_MOVIE_GENRE;


typedef struct _nav_upnp_cds_playlist_container
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             artist[NAV_MAX_STR_LEN];                  /* UPnP */
    NAV_UBYTE             genre[NAV_MAX_STR_LEN];                   /* UPnP */
    NAV_UBYTE             producer[NAV_MAX_STR_LEN];                /* UPnP */
    NAV_UBYTE             description[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             long_description[NAV_MAX_STR_LEN];        /* UPnP */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];          /* UPnP */
    NAV_UBYTE             contributor[NAV_MAX_STR_LEN];             /* Dublin Core */
    NAV_UBYTE             date[NAV_MAX_DATE_TIME_LEN];              /* Dublin Core */
    NAV_UBYTE             time[NAV_MAX_DATE_TIME_LEN];              /* private data */
    NAV_UBYTE             language[NAV_MAX_STR_LEN];                /* Dublin Core */
    NAV_UBYTE             rights[NAV_MAX_STR_LEN];                  /* Dublin Core */
} NAV_UPNP_CDS_PLAYLIST_CONTAINER;

typedef struct _nav_upnp_cds_person
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             language[NAV_MAX_STR_LEN];                /* Dublin Core */
} NAV_UPNP_CDS_PERSON;

typedef struct _nav_upnp_cds_music_artist
{
    NAV_UPNP_CDS_PERSON person;
    NAV_UBYTE         genre[NAV_MAX_STR_LEN];                         /* UPnP */
    NAV_UBYTE         artist_discography_uri[NAV_MAX_URI_LEN];        /* UPnP */
} NAV_UPNP_CDS_MUSIC_ARTIST;

typedef struct _nav_upnp_cds_storage_system
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             storage_total[NAV_MAX_STR_LEN];             /* UPnP */
    NAV_UBYTE             storage_used [NAV_MAX_STR_LEN];             /* UPnP */
    NAV_UBYTE             storage_free[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE             storage_max_partition[NAV_MAX_STR_LEN];     /* UPnP */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];            /* UPnP */
} NAV_UPNP_CDS_STORAGE_SYSTEM;

typedef struct _nav_upnp_cds_storage_volume
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             storage_total[NAV_MAX_STR_LEN];             /* UPnP */
    NAV_UBYTE             storage_used [NAV_MAX_STR_LEN];             /* UPnP */
    NAV_UBYTE             storage_free[NAV_MAX_STR_LEN];              /* UPnP */
    NAV_UBYTE             storage_medium[NAV_MAX_STR_LEN];            /* UPnP */
} NAV_UPNP_CDS_STORAGE_VOLUME;

typedef struct _nav_upnp_cds_storage_folder
{
    NAV_UPNP_CDS_CONTAINER  container;
    NAV_UBYTE             storage_used [NAV_MAX_STR_LEN];             /* UPnP */
} NAV_UPNP_CDS_STORAGE_FOLDER;


/**************************************************************
************* BROWSE DATA TYPES *******************************
***************************************************************/

typedef union _nav_generic_object
{
    NAV_UPNP_CDS_ITEM               item;
    NAV_UPNP_CDS_AUDIO_ITEM         audio_item;
    NAV_UPNP_CDS_MUSIC_TRACK        music_track;
    NAV_UPNP_CDS_AUDIO_BROADCAST    audio_broadcast;
    NAV_UPNP_CDS_AUDIO_BOOK         audio_book;
    NAV_UPNP_CDS_VIDEO_ITEM         video_item;
    NAV_UPNP_CDS_MOVIE              movie;
    NAV_UPNP_CDS_VIDEO_BROADCAST    video_broadcast;
    NAV_UPNP_CDS_MUSIC_VIDEOCLIP    music_videoclip;
    NAV_UPNP_CDS_IMAGE_ITEM         image_item;
    NAV_UPNP_CDS_PHOTO              photo;
    NAV_UPNP_CDS_PLAYLIST_ITEM      playlist_item;
    NAV_UPNP_CDS_TEXT_ITEM          text_item;
    NAV_UPNP_CDS_CONTAINER          container;
    NAV_UPNP_CDS_ALBUM              album;
    NAV_UPNP_CDS_MUSIC_ALBUM        music_album;
    NAV_UPNP_CDS_PHOTO_ALBUM        photo_album;
    NAV_UPNP_CDS_GENRE              genre;
    NAV_UPNP_CDS_MUSIC_GENRE        music_genre;
    NAV_UPNP_CDS_MOVIE_GENRE        movie_genre;
    NAV_UPNP_CDS_PLAYLIST_CONTAINER playlist_container;
    NAV_UPNP_CDS_PERSON             person;
    NAV_UPNP_CDS_MUSIC_ARTIST       music_artist;
    NAV_UPNP_CDS_STORAGE_SYSTEM     storage_system;
    NAV_UPNP_CDS_STORAGE_VOLUME     storage_volume;
    NAV_UPNP_CDS_STORAGE_FOLDER     storage_folder;
} NAV_GENERIC_OBJECT ;

typedef struct _nav_object
{
    NAV_OBJECT_TYPE       type;
    NAV_GENERIC_OBJECT    generic_object;
    NAV_UBYTE             udn[NAV_MAX_UDN_LEN];
} NAV_OBJECT;

typedef struct _nav_browse_response
{
    NAV_RESPONSE_TYPE      type;              /* Type of response(mediashare/mrdvr) */
    NAV_OBJECT            *p_dlna_object;      /* Array of Objects Returned */
    NAV_ULONG             mrdvr_resp_handle;  /* Response handle for MRDVR */
    NAV_ULONG             number_returned;    /* Number of Objects Returned */
    NAV_ULONG             total_count;        /* Total Number of Objects in browse response */
    NAV_USHORT            containers_returned;/* Number of Containers in current response */
    NAV_USHORT            items_returned;      /* Number of Items in current response */
    NAV_ULONG             update_id;           /* changes when earlier given search response changes */
}NAV_BROWSE_RESPONSE;

typedef struct _nav_search_response
{
    NAV_RESPONSE_TYPE      type;              /* Type of response(mediashare/mrdvr) */
    NAV_OBJECT            *p_dlna_object;      /* Array of Objects Returned */
    NAV_ULONG             mrdvr_resp_handle;  /* Response handle for MRDVR */
    NAV_ULONG             number_returned;    /* Number of Objects Returned */
    NAV_ULONG             total_count;        /* Total Number of Objects in browse response */
    NAV_USHORT            containers_returned;/* Number of Containers in current response */
    NAV_USHORT            items_returned;      /* Number of Items in current response */
    NAV_ULONG             update_id;           /* changes when earlier given search response changes */
}NAV_SEARCH_RESPONSE;

 typedef struct _nav_search_sort_criteria_
 {

     NAV_UBYTE                  no_of_values;           /* No of values */
     NAV_PARAM_SORT_TYPE        *sort_by;               /* title,..*/
     NAV_PARAM_SORT_ORDER       *sort_order;            /* ascending ,descending etc */
     PARAMBAG_PARAMETER_BAG     param_bag;              /* For future use */

 }NAV_SEARCH_SORT_CRITERIA;

 typedef struct _nav_search_reqd_asset_type_
 {

     NAV_UBYTE                  no_of_values;           /* No of values */
     NAV_OBJECT_TYPE            *reqd_asset_type;       /* Audio/video .. tile/date..*/
     NAV_LOGICAL_OPERATOR       *logical_operator;      /* AND , OR, NONE  to be used between multiple entry */
     PARAMBAG_PARAMETER_BAG      param_bag;             /* For future use */

 }NAV_SEARCH_REQD_ASSET_TYPE;

 typedef struct _nav_search_reqd_filters_
 {

     NAV_UBYTE                  no_of_values;           /* No of values */
     NAV_PARAM_FILTER_TYPE      *filter_type;           /* required fields in response title,id,duration etc.*/
     PARAMBAG_PARAMETER_BAG param_bag;                   /* For future use */

 }NAV_SEARCH_REQD_FILTERS;

 typedef struct _nav_reqd_filters_
 {

     NAV_UBYTE                  no_of_values;           /* No of values */
     NAV_PARAM_FILTER_TYPE      *filter_type;           /* required fields in response title,id,duration etc.*/
     PARAMBAG_PARAMETER_BAG param_bag;                   /* For future use */

 }NAV_REQD_FILTERS;

 typedef struct _nav_search_search_criteria_
 {
     NAV_UBYTE                  no_of_values;           /* No of values */
     NAV_UBYTE                *group_count;
     NAV_UBYTE                *group_start;
     NAV_UBYTE                *group_end;
     NAV_PARAM_SEARCH_CRITERIA  *search_by;             /* Audio/video .. tile/date..*/
     NAV_OPERATOR               *operator;              /* < , > , <= , >= , == ,contains */
     NAV_UBYTE                  **value;                /* value */
     NAV_LOGICAL_OPERATOR       *logical_operator;      /* AND , OR, NONE  will be used by between multiple entry */
     PARAMBAG_PARAMETER_BAG param_bag;                   /* For future use */

 }NAV_SEARCH_SEARCH_CRITERIA;

#if defined(MRDVR_SRS_CLIENT)
 typedef struct _nav_create_rs_response
 {
     /* Record schedule id for the booking created.
        This would be used while deleting this booking using DeleteRecordSchedule.
        This would also be used to fetch the properties on need basis which would not be part of this sturcture*/
     NAV_UBYTE   rs_id[NAV_MAX_OBJ_ID_BUFF_LEN];

     /* Title of the booking created*/
     NAV_UBYTE   title[NAV_MAX_STR_LEN];

     /*More fields would be added to this structure*/
 }NAV_CREATE_REC_SCHED_RESPONSE;

#endif /* MRDVR_SRS_CLIENT */
 /*! \brief  _nav_param_sort_criteria  */

 typedef struct _nav_param_sort_criteria
{
    /*! \brief  SORT_CRITERIA based on title, this can be extendible to any other sort criteria */
     NAV_PARAM_SORT_TYPE  type_of_sort;
     NAV_PARAM_SORT_ORDER sort_order;
}NAV_PARAM_SORT_CRITERIA;


/* this is type of structure for NAV_ALLOCATE_MEMORY */

typedef struct _nav_application_allocated_memory
{
    void *allocated_memory;
    NAV_ULONG allocate_size;
}NAV_APPLICATION_ALLOCATED_MEMORY;


typedef struct _nav_device_info
{
    NAV_UBYTE     base_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     device_type[NAV_MAX_STR_LEN];
    NAV_UBYTE     friendly_name[NAV_MAX_STR_LEN];
    NAV_UBYTE     manufacturer_name[NAV_MAX_STR_LEN];
    NAV_UBYTE     manufacturer_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     model_name[NAV_MAX_STR_LEN];
    NAV_UBYTE     stb_feature_list[NAV_MAX_STR_LEN];             /* feature_set supported by the device */	
    NAV_UBYTE     model_description[NAV_MAX_STR_LEN];
    NAV_UBYTE     model_number[NAV_MAX_STR_LEN];
    NAV_UBYTE     model_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     serial_number[NAV_MAX_STR_LEN];
    NAV_UBYTE     udn[NAV_MAX_UDN_LEN];     /* Universal Device Name, This used for searching a device*/
    NAV_UBYTE     upc[NAV_MAX_STR_LEN];
    NAV_UBYTE     presentation_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     config_url[NAV_MAX_URI_LEN]; /* configuration url for 'Videoscape' device */
    NAV_UBYTE     dev_ip_address[NAV_MAX_IP_LEN];
    NAV_UBYTE     drm_device_id[NAV_MAX_DRM_DEVICE_ID_LEN];
    NAV_USHORT    port_no; /* Port Number which is used for SAC4 creation */
    NAV_USHORT    advertise_timeout;
} NAV_DEVICE_INFO;

/*! \brief  _nav_param_service information  */

typedef struct _nav_service
{
    NAV_UBYTE     service_type[NAV_MAX_STR_LEN];
    NAV_UBYTE     service_id[NAV_MAX_STR_LEN];
    NAV_UBYTE     scpd_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     control_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     event_sub_url[NAV_MAX_URI_LEN];
    NAV_UBYTE     event_sid[NAV_MAX_STR_LEN];       /* Upnp_SID */
    NAV_USHORT    subscr_timeout;
    NAV_ULONG     service_handle;               /* UPNP: CDS service handle */
} NAV_SERVICE;

typedef enum _nav_device_auth_status
{
    NAV_DEVICE_AUTH_STATUS_INITAIL,
    NAV_DEVICE_AUTH_STATUS_AUTHORISED,
    NAV_DEVICE_AUTH_STATUS_UNAUTHORISED,
    NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED,
    NAV_DEVICE_AUTH_STATUS_ERROR,
    NAV_DEVICE_AUTH_STATUS_USER_CREDENTIALS_ERROR,
    NAV_DEVICE_AUTH_STATUS_COMMUNICATION_ERROR,
    NAV_DEVICE_AUTH_STATUS_INVALID_CREDENTIALS_ERROR,
    NAV_DEVICE_AUTH_STATUS_SEC_DEVICE_ERROR,
    NAV_DEVICE_AUTH_STATUS_DEVICE_PROBLEM_ERROR,
    NAV_DEVICE_AUTH_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,
    NAV_DEVICE_AUTH_STATUS_SECURITY_ERROR,
    NAV_DEVICE_AUTH_STATUS_TIMEOUT_ERROR,
    NAV_DEVICE_AUTH_STATUS_SERVER_ERROR,
    NAV_DEVICE_AUTH_STATUS_OUT_OF_RESOURCE,
    NAV_DEVICE_AUTH_STATUS_SERVER_BUSY,
    NAV_DEVICE_AUTH_STATUS_UNKNOWN_ERROR,
    NAV_DEVICE_AUTH_STATUS_LAST
} NAV_DEVICE_AUTH_STATUS;

/*! \brief  _nav_param_dms device */

/* Define a NAV_DEVICE */
typedef struct _nav_device
{
    NAV_DEVICE_INFO     device;
    NAV_ULONG           device_number;
    NAV_ULONG           upnp_wrap_client_handle;            /* UPNP:Wrapper client handle */
    NAV_SERVICE         device_specific_service;            /* CDS Service for DMS, RCS in case of DMR */
    NAV_SERVICE         srs_service;
    NAV_SERVICE         metadata_service;                   /* Metadata service details */
    NAV_ULONG           cm_service_handle;
    NAV_ULONG           avt_service_handle;
    NAV_ULONG           bms_service_handle;
    NAV_ULONG           vsoapi_service_handle;
    NAV_UBYTE           supported_sort_capabilities[NAV_MAX_STR_LEN];
    NAV_UBYTE           supported_search_capabilities[NAV_MAX_STR_LEN];
    NAV_ULONG           cds_service_handle;                       /* UPNP: CDS service handle */
    NAV_BOOL            ready_to_use;                       /* whether this device can be used or not */
    NAV_DEVICE_AUTH_STATUS auth_status; /* device authorisartion status */
} NAV_DEVICE;

/*! \brief  _nav_device_list request  */

typedef struct _nav_partial_device_info
{
    NAV_ULONG     device_number;                            /* Device Number given by Navigator */
    NAV_UBYTE     device_type[NAV_MAX_STR_LEN];             /* needed if application searches for both servers/renderers */
    NAV_UBYTE     friendly_name[NAV_MAX_STR_LEN];           /* friendly name for device */
    NAV_UBYTE     manufacturer_name[NAV_MAX_STR_LEN];       /* manufacturer name of device */
    NAV_UBYTE     model_number[NAV_MAX_STR_LEN];            /* model number of the device*/
    NAV_UBYTE     stb_feature_list[NAV_MAX_STR_LEN];             /* feature_set supported by the device */	
    NAV_UBYTE     control_url[NAV_MAX_URI_LEN];             /* control url for Service, CDS control url incase of server */
    NAV_UBYTE     config_url[NAV_MAX_URI_LEN];              /* configuration url for 'Videoscape' device */
    NAV_UBYTE     metadata_service_url[NAV_MAX_URI_LEN];    /* Metadata service url */
    NAV_UBYTE     supported_sort_capabilities[NAV_MAX_STR_LEN];
    NAV_UBYTE     supported_search_capabilities[NAV_MAX_STR_LEN];
    NAV_UBYTE     udn[NAV_MAX_UDN_LEN];
    NAV_UBYTE     dev_ip_address[NAV_MAX_IP_LEN];           /*  IP address of the device */
    NAV_UBYTE     drm_device_id[NAV_MAX_DRM_DEVICE_ID_LEN];
    NAV_ULONG     upnp_wrap_client_handle;                  /* UPNP:Wrapper client handle  */
    NAV_ULONG     cds_service_handle;                       /* UPNP: CDS service handle */
    NAV_ULONG     avt_service_handle;                       /* UPNP: CDS service handle */
    NAV_ULONG     cm_service_handle;                       /* UPNP: CDS service handle */
    NAV_ULONG     bms_service_handle;
    NAV_ULONG     x_md_service_handle;                      /* UPNP: X_METADATA service handle */
    NAV_ULONG     srs_service_handle;                       /* UPNP: SRS service handle */
    NAV_USHORT    port_no;                                  /* port number which is used for SAC4 creation */
    NAV_DEVICE_AUTH_STATUS auth_status; /* device authorisartion status */
} NAV_PARTIAL_DEVICE_INFO;

/*! \brief  _nav_device_info request  */

typedef struct _nav_device_info_request
{
    NAV_USHORT device_number;
    NAV_DEVICE_INFO_REQUEST_TYPE type_of_request;
    NAV_APPLICATION_ALLOCATED_MEMORY   application_mem;
} NAV_DEVICE_INFO_REQUEST;

/*! \brief  _nav_device_list request using a string */
typedef struct _nav_device_info_request_string
{
    NAV_UBYTE   device_string[NAV_MAX_UDN_LEN] ;
    NAV_DEVICE_INFO_REQUEST_TYPE type_of_request;
    NAV_APPLICATION_ALLOCATED_MEMORY   application_mem;
} NAV_DEVICE_INFO_REQUEST_STRING;


/*! \brief  _nav_device_list request  */

typedef struct _nav_device_list_request
{
    NAV_USHORT starting_index;
    NAV_USHORT requested_count;
    NAV_DEVICE_INFO_REQUEST_TYPE type_of_request;
    NAV_APPLICATION_ALLOCATED_MEMORY   application_mem;
} NAV_DEVICE_LIST_REQUEST;


/*! \brief  _nav_browse_filter request  */

typedef struct _nav_browse_filter
{
    NAV_USHORT *filter;
    NAV_USHORT  number_of_filters;   /* currently number_of_filters supported are 5 */
}NAV_BROWSE_FILTER;

/*! \brief  _nav_param_browse request  */

typedef struct _nav_browse_req
{
    NAV_UBYTE   *object_id;        /*! \brief  Object Identifier of container to be browsed */
    NAV_USHORT starting_index;   /*! \brief  Starting Index */
    NAV_USHORT  requested_count;  /*! \brief  Requested Count */
    NAV_BROWSE_REQUEST_TYPE     browse_flag;    /* value 1 indicates get metadata of object, value 0 indicates browse directchildren */
    NAV_BROWSE_FILTER   browse_filter;  /* currently only 5 filters are supported */
    NAV_REQD_FILTERS  property_filters;  /* Metadata which are needed in response */
    NAV_APPLICATION_ALLOCATED_MEMORY application_mem;
    PARAMBAG_PARAMETER_BAG param_bag;
}NAV_BROWSE_REQUEST;

#if defined(MRDVR_SRS_CLIENT)
typedef enum
{
    NAV_RECORD_SCHEDULE_EVENT,
    NAV_RECORD_SCHEDULE_TIME_BASED,
    NAV_RECORD_SCHEDULE_PROG_CODE,
    NAV_RECORD_SCHEDULE_SERIES_LINK,
    NAV_RECORD_SCHEDULE_REVIEW_BUFFER,
    NAV_RECORD_SCHEDULE_MAX
}NAV_RECORD_SCHEDULE_TYPE;

typedef enum
{
    NAV_RS_PROG_CODE_PDL,
    NAV_RS_PROG_CODE_EVENT,
    NAV_RS_PROG_CODE_MAX
}NAV_RS_PROGRAME_CODE_TYPE;

typedef struct _nav_locator_
{
    NAV_USHORT network_id;
    NAV_USHORT ts_id;
    NAV_USHORT service_id;
    NAV_USHORT event_id;
}NAV_LOCATOR;

typedef enum _nav_booking_type_
{
    NAV_BOOKING_TYPE_RECORD,
    NAV_BOOKING_TYPE_REMIND,
    NAV_BOOKING_TYPE_MAX
}NAV_BOOKING_TYPE;

typedef struct _nav_rs_prog_code_parts_
{
    NAV_BOOKING_TYPE booking_type;
    NAV_RS_PROGRAME_CODE_TYPE pc_type;
    union
    {
        NAV_UBYTE *pdl_uri;
        NAV_LOCATOR evt_locator;
    }pc_details;
}NAV_RS_PROG_CODE_PARTS;

typedef struct _nav_rs_series_parts
{
    NAV_ULONG xtv_progid;
    NAV_ULONG series_id;
    NAV_ULONG max_recordings;
}NAV_RS_SERIES_PARTS;

typedef struct _nav_create_rs_parts_
{
    NAV_RECORD_SCHEDULE_TYPE rs_type;
    union
    {
      /*NAV_RS_SCHED_EVENT_PARTS evt_parts;
        NAV_RS_TIME_BASED_PARTS  tb_parts;*/
        NAV_RS_PROG_CODE_PARTS   prog_code_parts;
        NAV_RS_SERIES_PARTS      ser_parts;
      /*NAV_RS_RB_PARTS          rb_parts;*/
    }rs_parts;
}NAV_CREATE_RS_PARTS;

typedef struct _nav_delete_rs_params_
{
    NAV_UBYTE *rs_id;
    NAV_UBYTE *secure_key;
    NAV_UBYTE secure_key_len;
}NAV_DELETE_RS_PARAMS;

typedef struct _nav_destroy_object_
{
    NAV_UBYTE *obj_id;
    NAV_UBYTE *secure_key;
    NAV_UBYTE secure_key_len;
}NAV_DESTROY_OBJECT_PARAMS;

#endif /* MRDVR_SRS_CLIENT */

/*! \brief  this structure specifies sorting parameters required for play from here
            use case for mixed folders */

typedef struct _nav_sort_parameters
{
    NAV_PARAM_SORT_CRITERIA sort_criteria;     /* sorting criteria, sort type and sort order */
    NAV_TYPE_OF_DATA  type_of_data;           /* indicate type of data(integer/string/void */
    NAV_UBYTE  number_of_parameters;   /* number of parameters sent for particular type of sort */

    union
    {
        NAV_ULONG *int_value;            /* Array of integers */
        NAV_STRING_DATA *string_data;    /* Array of strings */
        NAV_AGGREGATE_DATA *aggr_data;   /* Array of aggregate datas
                                            (basically aggregate is void * data */
    }array_of_data;
}NAV_SORT_PARAMETERS;

/*! \brief  this structure is to support play-from-here use-case for mixed folders  */

typedef struct _nav_playlist_parameters
{
    NAV_STRING_DATA parent_object_id;           /* object id of container which need to played */
    NAV_OBJECT_TYPE type_of_data_to_search;     /* type of data to be serached(audio/video/image) */
    NAV_STRING_DATA name_of_file;               /* name of the file which will be used for searching */
    NAV_UBYTE number_of_sort_types;             /* specifies how many sort types are present */
    NAV_SORT_PARAMETERS  *sort_values;          /* Array of sort values */
    NAV_APPLICATION_ALLOCATED_MEMORY   application_mem;
}NAV_PLYALIST_PARAMETERS;


/*! \brief  this structure will be returned in callback of getsession properties
            for play from here use case */

typedef struct _nav_playlist_callback_data
{
    NAV_USHORT total_count;    /* Total number of items of particular type in specified container */
    NAV_USHORT index_of_file;  /* Index of particular file in filtered list in specified container */
}NAV_PLYALIST_CALLBACK_DATA;


 /*! \brief  used to set/get particular session properties  */

 typedef struct _nav_session_property
 {
     NAV_SESSION_PROPERTY_TYPE type;
     NAV_PROPERTY_QUERY_STATUS status;

     union
     {
         NAV_ULONG int_value;
         NAV_STRING_DATA string_data;
         NAV_AGGREGATE_DATA aggr_data;
     }data;
 }NAV_SESSION_PROPERTY;

/*! \brief  used to set supported mime types  */

typedef struct _nav_supported_mime_types
{
    NAV_USHORT number_of_image_mime_fiters;
    NAV_USHORT number_of_audio_mime_fiters;
    NAV_USHORT number_of_video_mime_fiters;
    NAV_STRING_DATA *supported_image_mime_types[NAV_MAX_IMAGE_MIME_TYPES];
    NAV_STRING_DATA *supported_audio_mime_types[NAV_MAX_AUDIO_MIME_TYPES];
    NAV_STRING_DATA *supported_video_mime_types[NAV_MAX_VIDEO_MIME_TYPES];
}NAV_SUPPORTED_MIME_TYPES;

typedef struct _nav_get_required_metadata
{
    NAV_STRING_DATA *metadata_requested;
    NAV_APPLICATION_ALLOCATED_MEMORY application_mem;
}NAV_GET_REQUIRED_METADATA;


typedef struct _nav_search_req
{
    NAV_USHORT      starting_index;                     /*! \brief  Starting Index */
    NAV_USHORT      requested_count;                    /*! \brief  Requested Count */
    NAV_APPLICATION_ALLOCATED_MEMORY application_mem;   /*! \brief App memory to get the result. */
    PARAMBAG_PARAMETER_BAG param_bag;

}NAV_SEARCH_REQUEST;


typedef struct _nav_search_configuration
{
    NAV_UBYTE       url[NAV_MAX_URI_LEN];             /*! \brief  url on which search has to be performed */
    NAV_UBYTE       object_id[NAV_MAX_STR_LEN];       /*! \brief  Object Identifier of container to be searched (if required) */
    NAV_ULONG       max_results_req;                  /*! \brief Maximum results required from the search operation. */
    NAV_ULONG       time_out_limit;                   /*! \brief Maximum time to search. Zero means no limit. */
    NAV_LANGUAGE    search_lang;                      /*!< @brief Search Language Set for the session.
                                                                                               The search string and search results are expected to be in this language. */
    PARAMBAG_PARAMETER_BAG param_bag;

}NAV_SEARCH_CONFIGURATION;

typedef struct _nav_set_lvp
{
    NAV_UBYTE      object_id[NAV_MAX_STR_LEN];
    NAV_ULONG     value;
    NAV_UBYTE      udn[NAV_MAX_STR_LEN];
} NAV_SET_LVP;

typedef union _nav_set_parameter_data
{
    NAV_SET_LVP           lvp_data;
} NAV_SET_PARAMETER_DATA;

typedef struct _nav_set_parameter
{
  NAV_SET_PARAMETER_TYPE      set_param_type;
  NAV_UBYTE      object_id[NAV_MAX_STR_LEN];
  NAV_UBYTE      udn[NAV_MAX_STR_LEN];
  NAV_BYTE      string_value[NAV_MAX_STR_LEN];
  NAV_SET_PARAMETER_DATA     set_param_data;
} NAV_SET_PARAMETER;

/* This will specify what kind of authentication need to be done for upnp device */
typedef enum _nav_authentication_type
{
    NAV_AUTHENTICATION_TYPE_NONE = 0,
    NAV_AUTHENTICATION_TYPE_SAC4 = 1,
    NAV_AUTHENTICATION_TYPE_MAX
} NAV_AUTHENTICATION_TYPE;

/*Below struct contains the information of whether or not authentication is required
for the give server type*/
typedef struct _nav_authentication_settings
{
    NAV_SERVER_TYPE server_type;
    NAV_AUTHENTICATION_TYPE authentication_type;
}NAV_AUTHENTICATION_SETTINGS;

/*Below struct is used to set the authentication setting to parambag.
User of this struct can set the authentication settings for NAV_SERVER_TYPE_MAX kind of servers*/
typedef struct _nav_param_authentication_settings
{
    NAV_UBYTE no_of_servers;
    NAV_AUTHENTICATION_SETTINGS auth_settings[NAV_SERVER_TYPE_MAX];
}NAV_PARAM_AUTHENTICATION_SETTINGS;

  /*****************************************************************************\
   \                                          Structures/Unions section End
 \*****************************************************************************/


 /**************
 *  Protos    *
 **************/


  /******************************************************************************
  *
  *  Function Name : Navigator_ComponentInit
  *
  ******************************************************************************/
  /*!
  *     \brief This is the API to initialise the Navigator component.
  *              This should be the first call to the Navigator component. This method initialsises the
  *              Navigator task, internal data strucutres .
  *              This will not be called from application, this will be called by service layer(core).
  *              Navigator component is not restricted for home-networking, it can be used only for
  *              device discovery, only for browsing, only for searching etc, that is why it should
  *              not be called from application.
  *
  *     \param[in] init_parmeters - contains initialization parameters like task priority, task stack size etc
  *
  *
  *      \return  Returns the status of the request as NAV_API_STATUS.
  *                  Possible values are
  *                           1. NAV_STATUS_OK - If succesful with the initialisation
  *                           2. NAV_STATUS_NOT_OK - If initialisation failed.
  *                           3. NAV_STATUS_NAV_ALREADY_INITIALIZED - Navigator is already
  *                               initialized.
  *
  ******************************************************************************/

  NAV_API_STATUS NAVIGATOR_ComponentInit(void);

 /******************************************************************************
 *
 *  Function Name : Navigator_ComponentUnInit
 *
 ******************************************************************************/
 /*!
 *     \brief This is the API to Un initialise the Navigator component.
 *              This should be the last call to the Navigator component. This method destroys the
 *              Navigator task, internal data strucutres .
 *              This will not be called from application, this will be called by service layer(core) whenever
 *              box goes down.
 *              Navigator component is not restricted for home-networking, it can be used only for
 *              device discovery, only for browsing, only for searching etc, that is why it should
 *              not be called from application.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/

 NAV_API_STATUS NAVIGATOR_ComponentUnInit(void);

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_GetDeviceInfoByUDN
 *
 ******************************************************************************/
 /*!
 *     \brief This is the API to get the device descrition i.e. Friendly Name etc

 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with getting the list
 *                           2. NAV_STATUS_NOT_OK - If the details are not retrieved
 ******************************************************************************/

 NAV_API_STATUS  NAVIGATOR_API_GetDeviceInfoByUDN( NAV_UBYTE *device_udn , NAV_OUT NAV_DEVICE *device_info );


/******************************************************************************
*
*  Function Name : NAV_DiscoveryCallBackFn
*
******************************************************************************/
/*!
 *  \brief This Callback function is called in following cases
 *          1)  discovery response arrives for compatible devices
 *          2)  some device advertisement arrives of compatible devices
 *          3)  to notify destroy discovery sessions response.
 *
 *  \param[in] discovery_session_handle - The discovery handle corresponding to the discovery session.
 *  \param[in] device_number - unique device number for device(will be zero for NAVIGATOR_API_DeviceDiscoveryStop)
 *  \param[in] ntfy_type - type of the notification(whether device added/removed etc).
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
******************************************************************************/

typedef NAV_API_STATUS (*NAV_DeviceDiscoveryCallBackFn)
                                        (NAV_OPERATION_HANDLE discovery_session_handle,
                                         NAV_ULONG device_number,
                                         NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                         NAV_API_TYPE api_type,
                                         NAV_USHORT upnp_error_code);

  /******************************************************************************
 *
  *  Function Name : NAV_ObserverCallBackFn
  *
  ******************************************************************************/
  /*!
   *  \brief This Callback function is called in following cases
   *          1)  some discovery session opened successfully.
   *
   *  \param[in] discovery_session_handle - The discovery handle corresponding to the discovery session.
   *  \param[in] device_type_monitored - type of device being monitored
   *
   *  \return #NAV_STATUS_OK on successful execution.
   *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  ******************************************************************************/

  typedef NAV_API_STATUS (*NAV_ObserverCallBackFn)
                                          (NAV_OPERATION_HANDLE discovery_session_handle,
                                           NAV_DEVICE_MONITORED device_type_monitored,
                                           NAV_DISC_SESSION_STATUS disc_session_status);


  /******************************************************************************
 *
 *  Function Name : NAV_BrowseCallBackFn
 *
 ******************************************************************************/
 /*!
 *   \brief   This Callback function will be called in following cases
 *        1) to inform browse session creation status
 *        2) to inform browse session destruction status
 *        3) to return browse response(data)
 *
 *   \param[in] browse_session_handle - The browse handle corresponding to the browse session.
 *   \param[out] browse_response  - response to browse related queries(will be NULL for create/destroy) browse
 *                                                 session.
 *   \param[in] ntfy_type - type of the notification(whether success/failure).
 *   \param[in] user_ctx - The user context given by the client in the browse related APIs.
 *
 *   \return #NAV_STATUS_OK on successful execution.
 *   \return Other #NAV_STATUS_NOK value if an error occured.
 *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


typedef NAV_API_STATUS  (*NAV_BrowseCallBackFn)
                                         (NAV_OPERATION_HANDLE  browse_session_handle,
                                          void *browse_response,
                                          NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                          NAV_API_TYPE api_type,
                                          NAV_INT32 upnp_error_code,
                                          NAV_USER_COOKIE user_ctx);

#if defined(MRDVR_SRS_CLIENT)

  /******************************************************************************
 *
 *  Function Name : NAV_BrowseCallBackFn
 *
 ******************************************************************************/
 /*!
 *   \brief   This Callback function will be called in following cases
 *        1) to inform browse session creation status
 *        2) to inform browse session destruction status
 *        3) to return browse response(data)
 *
 *   \param[in] browse_session_handle - The browse handle corresponding to the browse session.
 *   \param[out] browse_response  - response to browse related queries(will be NULL for create/destroy) browse
 *                                                 session.
 *   \param[in] ntfy_type - type of the notification(whether success/failure).
 *   \param[in] user_ctx - The user context given by the client in the browse related APIs.
 *
 *   \return #NAV_STATUS_OK on successful execution.
 *   \return Other #NAV_STATUS_NOK value if an error occured.
 *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


typedef NAV_API_STATUS (*NAV_CreateRecordScheduleCb)(NAV_CREATE_REC_SCHED_RESPONSE *rs_response,
                                                     NAV_INT32 upnp_error_code,
                                                     NAV_USER_COOKIE user_ctx);

  /******************************************************************************
 *
 *  Function Name : NAV_BrowseCallBackFn
 *
 ******************************************************************************/
 /*!
 *   \brief   This Callback function will be called in following cases
 *        1) to inform browse session creation status
 *        2) to inform browse session destruction status
 *        3) to return browse response(data)
 *
 *   \param[in] browse_session_handle - The browse handle corresponding to the browse session.
 *   \param[out] browse_response  - response to browse related queries(will be NULL for create/destroy) browse
 *                                                 session.
 *   \param[in] ntfy_type - type of the notification(whether success/failure).
 *   \param[in] user_ctx - The user context given by the client in the browse related APIs.
 *
 *   \return #NAV_STATUS_OK on successful execution.
 *   \return Other #NAV_STATUS_NOK value if an error occured.
 *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


typedef NAV_API_STATUS  (*NAV_DeleteRecordScheduleCb)(NAV_INT32 upnp_error_code,
                                                      NAV_USER_COOKIE user_ctx);


  /******************************************************************************
 *
 *  Function Name : NAV_DestroyObjectResponseCb
 *
 ******************************************************************************/
 /*!
 *   \brief   This Callback function will be called in following cases
 *        1) to inform browse session creation status
 *        2) to inform browse session destruction status
 *        3) to return browse response(data)
 *
 *   \param[in] browse_session_handle - The browse handle corresponding to the browse session.
 *   \param[out] browse_response  - response to browse related queries(will be NULL for create/destroy) browse
 *                                                 session.
 *   \param[in] ntfy_type - type of the notification(whether success/failure).
 *   \param[in] user_ctx - The user context given by the client in the browse related APIs.
 *
 *   \return #NAV_STATUS_OK on successful execution.
 *   \return Other #NAV_STATUS_NOK value if an error occured.
 *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


typedef NAV_API_STATUS  (*NAV_DestroyObjectResponseCb)(NAV_INT32 upnp_error_code,
                                                      NAV_USER_COOKIE user_ctx);

#endif /* MRDVR_SRS_CLIENT */

/******************************************************************************
 *
 *  Function Name : NAV_GetSessionPropertiesCallBackFn
 *
 ******************************************************************************/
 /*!
 *   \brief   This Callback function will be called in following cases
 *        1) whenever some response to GetSessionProperties come
 *
 *   \param[in] session_type  - type of session(discovery/browse/search)
 *   \param[in] session_handle - The handle corresponding to the session.
 *   \param[out] properties - properties values for which query is done
 *
 *   \return #NAV_STATUS_OK on successful execution.
 *   \return Other #NAV_STATUS_NOK value if an error occured.
 *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


typedef NAV_API_STATUS  (*NAV_GetSessionPropertiesCallBackFn)
                                         (NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested);

/******************************************************************************
   *
   *  Function Name : NAV_Retrieve_Results_CallBackFn
   *
******************************************************************************/
   /*!
 *     \brief   This Callback function is currently called in following cases
 *          1) to give device information for particular device
 *
 *     \param[in] session_type - type of session(discovery/browse/search)
 *     \param[in] session_handle - The handle corresponding to the session.
 *     \param[in] retrieval_status - status of result retrieval.
 *     \param[out] retrieved_results - results retrieved.
 *     \param[in]number_of_bytes_copied  - number of bytes copied into memory
 *     \param[in] user_ctx - The user context given by the client is a unique number to
 *                    match request with response.
 *
 *     \return #NAV_STATUS_OK on successful execution.
 *     \return Other #NAV_STATUS_NOK value if an error occured.
 *
 ******************************************************************************/


  typedef NAV_API_STATUS  (*NAV_Retrieve_Results_CallBackFn)
                                           (NAV_SESSION_TYPE session_type,
                                            NAV_OPERATION_HANDLE  session_handle,
                                            NAV_RESULT_RETRIEVAL_STATUS retrieval_status,
                                            void *retrieved_results,
                                            NAV_USHORT number_of_bytes_copied,
                                            NAV_USER_COOKIE user_ctx);


  /******************************************************************************
     *
     *  Function Name : NAV_SetObjectValueCallbackFn
     *
  ******************************************************************************/
     /*!
   *     \brief   This Callback function is currently called in following cases
   *          1) to give device information for particular device
   *
   *     \param[in] session_type - type of session(discovery/browse/search)
   *     \param[in] session_handle - The handle corresponding to the session.
   *     \param[in] retrieval_status - status of result retrieval.
   *     \param[out] retrieved_results - results retrieved.
   *     \param[in]number_of_bytes_copied  - number of bytes copied into memory
   *     \param[in] user_ctx - The user context given by the client is a unique number to
   *                    match request with response.
   *
   *     \return #NAV_STATUS_OK on successful execution.
   *     \return Other #NAV_STATUS_NOK value if an error occured.
   *
   ******************************************************************************/

  typedef void  (*NAV_SetObjectValueCallbackFn)( NAV_API_STATUS status, NAV_USER_COOKIE  user_ctx);




  typedef NAV_API_STATUS  (*NAV_SetParameterCallBackFn)( );



  /******************************************************************************
   *
   *  Function Name : NAV_SearchCallBackFn
   *
   ******************************************************************************/
   /*!
   *   \brief   This Callback function will be called in following cases
   *        1) to inform search session creation status
   *        2) to inform search session destruction status
   *        3) to return search response(data)
   *
   *   \param[in] search_session_handle - The search handle corresponding to the search session.
   *   \param[out] search_response  - response to search related queries(will be NULL for create/destroy) search
   *                                                 session.
   *   \param[in] ntfy_type - type of the notification(whether success/failure).
   *   \param[in] user_ctx - The user context given by the client in the search related APIs.
   *
   *   \return #NAV_STATUS_OK on successful execution.
   *   \return Other #NAV_STATUS_NOK value if an error occured.
   *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
   *
   ******************************************************************************/


  typedef NAV_API_STATUS  (*NAV_SearchCallBackFn)
                                           (NAV_OPERATION_HANDLE  search_session_handle,
                                            void *search_response,
                                            NAV_SEARCH_NOTIFY_TYPE ntfy_type,
                                            NAV_API_TYPE api_type,
                                            NAV_INT32 upnp_error_code,
                                            NAV_USER_COOKIE user_ctx);




    /******************************************************************************
   *
   *  Function Name : NAV_DestroyObjectCallBackFn
   *
   ******************************************************************************/
   /*!
   *   \brief   This Callback function will be called in following cases
   *        1) to inform destroy object session creation status
   *        2) to inform destroy object session destruction status
   *        3) to return destroy object response(data)
   *
   *   \param[in] destroy_object_session_handle - The destroy object session handle.
   *   \param[in] api_type  - API type of the response.
   *   \param[in] upnp_error_code - The result code of the destroy object action.
   *   \param[in] user_ctx - The user context given by the client in the Destroy object API.
   *
   *   \return #NAV_STATUS_OK on successful execution.
   *   \return Other #NAV_STATUS_NOK value if an error occured.
   *   \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
   *
   ******************************************************************************/


  typedef NAV_API_STATUS  (*NAV_DestroyObjectCallBackFn)
                                           (NAV_OPERATION_HANDLE  destroy_object_session_handle,
                                            NAV_API_TYPE api_type,
                                            NAV_INT32 upnp_error_code,
                                            NAV_USER_COOKIE user_ctx);

  /*---------------------------------------------------------------------------
                             DISCOVERY APIs
 ----------------------------------------------------------------------------*/

 /** @addtogroup discovery_operations */
 /* @{ */

 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoveryStart
 *
 ******************************************************************************/
 /*!
 *   \brief   - Initiates a Discovery operation based on the parameters set in the parameter bag.
 *
 *            The Discovery is performed ayschronously while a discovery handle is returned
 *            in the API. The call-back provided is called once or mutilple times based
 *            on new compatible device advertisements arrival
 *
 *            Application should not free this memory till the end of session as
 *            Navigator copies the device information into same memory as and when
 *            new device is added
 *
 *   \param[out] discovery_handle - Pointer to the Discovery handle which is set by NAVIGATOR.
 *   \param[in] param_bag  -  Parameter bag containing discovery parameters.
 *   \param[in] discovery_callback - Pointer to the callback function that is called to notify
 *                               device update status.
 *   \return           NAV_STATUS_OK on successful execution.
 *   \return Other  NAV_STATUS_NOT_OK value if an error occured.
 *   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
 *   \return Other  NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/
 NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryStart
                         ( NAV_IN_OUT NAV_OPERATION_HANDLE *discovery_handle,
                           NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                           NAV_IN        NAV_DeviceDiscoveryCallBackFn discovery_callback);


 /******************************************************************************
*
*  Function Name : NAVIGATOR_API_StopDiscovery
*
******************************************************************************/
/*!
 *  \brief Destroys the discovery session created previoulsy.
 *
 *         This API is used to destroy the required discovery session.
 *         All result cache associated with session are destroyed and thus no
 *         result retrieval is possible after this call.
 *
 *
 *  \param[in] discovery_handle - Handle to the search session to be closed.
 *                                    in the call-back function NAV_DiscoveryCallBackFn
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


 NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryStop
                    ( NAV_IN NAV_OPERATION_HANDLE discovery_session_handle);


  /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoverySetObserver
 *
 ******************************************************************************/
 /*!
  *  \brief This function sets the observer for any type of discovery.
  *
  *         This API is used to set observer for any kind of discovery session
  *         openend.  Whenever someone opens discovery session with
  *         NAVIGATOR_API_DeviceDiscoveryStart, if NAVIGATOR_API_DeviceDiscoveryStart
  *         succeeds, observer callback will be given.
  *
  *  \param[in] observer_CB - observer callback funtion.
  *  \param[in] param_bag - for future use
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
  *
  ******************************************************************************/
 NAV_API_STATUS NAVIGATOR_API_DeviceDiscoverySetObserver(
                     NAV_IN  NAV_ObserverCallBackFn observer_CB,
                     NAV_IN  PARAMBAG_PARAMETER_BAG param_bag );


 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoveryGetCloneHandle
 *
 ******************************************************************************/
 /*!
  *  \brief This function clones the discovery handle.
  *
  *         This API is used to get the one more handle for the existing discovery
  *         session.
  *
  *  \param[in] discovery_handle - discovery handle already created.
  *  \param[out] clone_handle - clone handle
  *   \param[in] discovery_callback - Pointer to the callback function that is called to notify
  *                                   device update status.
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
  *
  ******************************************************************************/
 NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(
                     NAV_IN     NAV_OPERATION_HANDLE discovery_handle,
                     NAV_IN_OUT NAV_OPERATION_HANDLE *clone_handle,
                     NAV_IN     NAV_DeviceDiscoveryCallBackFn discovery_callback);


 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle
 *
 ******************************************************************************/
 /*!
  *  \brief This function destroys the clone handle created previously..
  *
  *         This API is used to destroy the clone handle created
  *
  *  \param[in] discovery_handle - discovery handle already created.
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *
  ******************************************************************************/
 NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(
                     NAV_IN     NAV_OPERATION_HANDLE discovery_handle);


 /*---------------------------------------------------------------------------
                             BROWSE APIs
 ----------------------------------------------------------------------------*/

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_BrowseCreateSession
*
******************************************************************************/
/*!
 *  \brief creates Browser session.
 *
 *         This API is used to create the browse session.
 *         This will create one browse session with Navigator and initiates browse request for root container.
 *
 *  \param[out] browse_session_handle -  Handle to the browse session.
 *  \param[in] param_bag - bag containing all the parameters required for browse
 *  \param[in] browse_CallBackFn - Pointer to the call-back function which
 *                                                 will be called after execution of create/destroy/browse session.
 *  \param[in] user_ctx  - Client User Context which is returned as-is in the call-back function.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_BrowseCreateSession
                        (NAV_IN_OUT NAV_OPERATION_HANDLE *browse_session_handle,
                         NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                         NAV_IN        NAV_BrowseCallBackFn browse_CallBackFn);

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_Browse
*
******************************************************************************/
/*!
 *  \brief starts browse session.
 *
 *         This API is used to browse particular container
 *
 *  \param[in] browse_session_handle - Handle to the browse session.
 *  \param[in] param_bag  -  bag containing any extra parameters which need to be set such
 *                                     as user-agent, accept-language etc
 *  \param[in] user_ctx  -  Client User Context which is returned as-is
 *                                  in the call-back function NAV_BrowseCallBackFn
 *  \param[in] browse_request - browse request to send
 *  \param[in] allocated_memory - application allocated memory to get browse response
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_Browse
                              ( NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_IN  NAV_BROWSE_REQUEST *browse_request,
                                NAV_IN  NAV_USER_COOKIE user_ctx);

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DestroyBrowse
*
******************************************************************************/
/*!
 *  \brief Destroys Browse with user_context and browse_session_handle provided.
 *
 *         This API is allows caller to destroy ongoing browse.  This indicates Navigator,
            that client is no more interested in response for browse.
 *
 *  \param[in] browse_session_handle - Handle to the browse session.
 *  \param[in] user_ctx  -  Client User Context which is returned as-is
 *                                  in the call-back function NAV_BrowseCallBackFn
 *
 *   SYNCHRONOUS: Yes
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DestroyBrowse
                               (NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_BrowseDestroySession
*
******************************************************************************/
/*!
 *  \brief Destroys the browse session created previoulsy.
 *\\
 *         This API is used to destroy the required browse session.
 *         All result cache associated with session are destroyed and thus no
 *         result retrieval is possible after this call.
 *
 *
 *  \param[in] browse_session_handle - Handle to the search session to be closed.
 *  \param[in] user_ctx - Client User Context which is returned as-is in the
 *                                call-back function NAV_BrowseCallBackFn
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_BrowseDestroySession
                        (NAV_IN NAV_OPERATION_HANDLE browse_session_handle);


 /*---------------------------------------------------------------------------
                             MISCELLANEOUS APIs
 ----------------------------------------------------------------------------*/
/******************************************************************************
*
*  Function Name : NAVIGATOR_API_GetSessionProperties
*
******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *         This API is used to get the value of specific session parameter.
 *         It can be used to retrieve the values of the parameters such as
 *         device list, device count, required metadata in browse response etc.
 *         This API is used only to get the values of read-only parameters.
 *
 *  \param[in] session_type - type of session(discovery/browse/search)
 *  \param[in] session_handle - Handle to the session.
 *  \param[in_out]properties -  properties whose values to be queried
 *  \param[in]num_properties_requested - number of properties requested
 *  \param[in]GetParmeter_Callback - callback which will be called after GetSessionProperties
 *  \param[in] user_ctx - Client User Context which is returned as-is
 *                                in the call-back function NAV_GetSessionPropertiesCallBackFn
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_GetSessionProperties
                        (NAV_IN         NAV_SESSION_TYPE session_type,
                         NAV_IN         NAV_OPERATION_HANDLE session_handle,
                         NAV_IN_OUT NAV_SESSION_PROPERTY *properties,
                         NAV_IN         NAV_USHORT num_properties_requested,
                         NAV_IN         NAV_GetSessionPropertiesCallBackFn GetParmeter_Callback);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetParameter
*
******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *        This API is used to set a properties.
 *        The property can be set either locally or at the server side.
 *        Present implementation will support setting only network properties.
 *        we can use this api to set network properties like last viewed position.
 *

 *
 *  \param[in] session_type - type of session(discovery/browse/search)
 *  \param[in] session_handle - Handle to the session.
 *  \param[in_out]properties -  properties whose values to be queried
 *  \param[in]num_properties_requested - number of properties requested
 *  \param[in]GetParmeter_Callback - callback which will be called after GetSessionProperties
 *  \param[in] user_ctx - Client User Context which is returned as-is
 *                                in the call-back function NAV_GetSessionPropertiesCallBackFn
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_SetParameter
                        (NAV_IN         NAV_SESSION_TYPE        session_type,
                         NAV_IN         NAV_OPERATION_HANDLE    session_handle,
                         NAV_IN         PARAMBAG_PARAMETER_BAG  param_bag,
                         NAV_IN         NAV_SetParameterCallBackFn SetParameter_Callback,
                         NAV_IN         NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetObjectValue
*
******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *        This API is used to set a properties.
 *        The property can be set either locally or at the server side.
 *        Present implementation will support setting only network properties.
 *        we can use this api to set network properties like last viewed position.
 *

 *
 *  \param[in] session_type - type of session(discovery/browse/search)
 *  \param[in] session_handle - Handle to the session.
 *  \param[in_out]properties -  properties whose values to be queried
 *  \param[in]num_properties_requested - number of properties requested
 *  \param[in]GetParmeter_Callback - callback which will be called after GetSessionProperties
 *  \param[in] user_ctx - Client User Context which is returned as-is
 *                                in the call-back function NAV_GetSessionPropertiesCallBackFn
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_SetObjectValue
                        (NAV_IN         NAV_SESSION_TYPE            session_type,
                         NAV_IN         NAV_OPERATION_HANDLE        session_handle,
                         NAV_IN         NAV_SET_PARAMETER *set_param_info,
                         NAV_IN         NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                         NAV_IN         NAV_USER_COOKIE             user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetCommonParameters
*
******************************************************************************/
/*!
* \brief Kept API as generic result retriever for future use
*
*        This API is used to set the common parameters values.
*
*  \param[in] param_bag bag containing common parameters whose values to be setparam_bag

*  \return #NAV_STATUS_OK on successful execution.
*  \return Other #NAV_STATUS_NOT_OK  value if an error occured.
*  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
******************************************************************************/

 NAV_API_STATUS  NAVIGATOR_API_SetCommonParameters
                    ( NAV_IN  PARAMBAG_PARAMETER_BAG param_bag );


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_RetrieveResults
*
******************************************************************************/
/*!
*   \brief Kept API as generic result retriever for future use
*
*          This API is used is currently not used, it can be used to retrieve the results of search session
*
*   \param[in] session_type - type of the session whose results to be copied
*   \param[in] session_handle - Handle to the session whose results to be copied
*   \param[in] param_bag - bag containing all the parameters to retreive results, currently
*                                              it is used for retrieval of device information by giving device
*                                              number and memory information as input
*   \param[in] retrieve_results_callback - callback of application containing retrieved results
*   \param[in] user_ctx - Client User Context which is returned as-is
*                                              in the call-back function NAV_DiscoveryCallBackFn
*
*   \return #NAV_STATUS_OK on successful execution.
*   \return Other #NAV_STATUS_ASYNC  result will be returned asynchronously
*   \return Other #NAV_STATUS_NOK  value if an error occured.
*   \return #NAV_STATUS_INVALID_PARAMS   invalid parameters
*
******************************************************************************/


 NAV_API_STATUS  NAVIGATOR_API_RetrieveResults
                    ( NAV_IN NAV_SESSION_TYPE session_type,
                      NAV_IN NAV_OPERATION_HANDLE session_handle,
                      NAV_IN PARAMBAG_PARAMETER_BAG param_bag,
                      NAV_IN NAV_Retrieve_Results_CallBackFn retrieve_results_callback,
                      NAV_IN NAV_USER_COOKIE user_ctx);




/*---------------------------------------------------------------------------
                             SEARCH APIs
 ----------------------------------------------------------------------------*/


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_ CreateSearchSession(sync)
*
******************************************************************************/
/*!
 *  \brief creates Search session.
 *
 *         This API is used to create the search session.
 *         This will create one search session with Navigator
 *        and internall it initiates all search related data structures.
 *
 *  \param[out]    search_session_handle -      Handle to the search session.
 *
 *  \param[in]      param_bag -                      bag containing all the parameters required for
 *                                                             search
 *
 *  \param[in]      Search_CallBackFn -            Pointer to the call-back function which
 *                                                             will be called after execution of
 *                                                             create/destroy/search session.
 *
 *  \return                 #NAV_STATUS_OK                         on successful execution.
 *  \return Other         #NAV_STATUS_NOK                       value if an error occured.
 *  \return                 #NAV_STATUS_INVALID_PARAMS,     invalid parameters
 *  \return Other         #NAV_STATUS_ASYNC                    result will be returned asynchronously
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_CreateSearchSession
              (NAV_IN_OUT    NAV_OPERATION_HANDLE *search_session_handle,
               NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
               NAV_IN        NAV_SearchCallBackFn search_CallBackFn);



/******************************************************************************
*
*  Function Name : NAVIGATOR_API_Search (Async)
*
******************************************************************************/
/*!
 *  \brief This API is used to start search operation.
 *          After successfull completion of search operation a callback function NAV_SearchCallBackFn
 *          given in NAVIGATOR_API_CreateSearchSession will be called.
 *
 *
 *  \param[in] search_session_handle - Handle to the search session.

 *  \param[in] param_bag  -  bag containing all the parameters required for search

 *  \param[in] search_request  -  required info to form search request is passed in this structure.

 *  \param[in] user_ctx  -  Client User Context which is returned as-is
 *                          in the call-back function NAV_SearchCallBackFn
 *
 *  \return #NAV_STATUS_OK                      on successful execution.
 *  \return #NAV_STATUS_NOK                     value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS,  invalid parameters
 *  \return #NAV_STATUS_ASYNC                 result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_Search
                            ( NAV_IN  NAV_OPERATION_HANDLE search_session_handle,
                              NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                              NAV_IN  NAV_SEARCH_REQUEST *search_request,
                              NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DestroySearch
*
******************************************************************************/
/*!
 *  \brief Destroys Browse with user_context and search_session_handle provided.
 *
 *         This API is allows caller to destroy ongoing search.  This indicates Navigator,
            that client is no more interested in response for search.
 *
 *  \param[in] serach_session_handle - Handle to the serach session.
 *  \param[in] user_ctx  -  Client User Context which is returned as-is
 *                                  in the call-back function NAV_BrowseCallBackFn
 *
 *   SYNCHRONOUS: Yes
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_DestroySearch
                               (NAV_IN  NAV_OPERATION_HANDLE search_session_handle,
                                NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_ DestroySearchSession(Sync)
*
******************************************************************************/
/*!
 *  \brief Destroy Search session.
 *
 *         This API is used to Destroy the search session.
 *
 *
 *  \param[in] search_session_handle -  Handle to the search session.

 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_DestroySearchSession
              (NAV_IN_OUT    NAV_OPERATION_HANDLE search_session_handle);




/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_GetSearchCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Search Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_GetSearchCapabilities
              (NAV_OUT       NAV_OPERATION_HANDLE search_session_handle,
               NAV_IN        NAV_UBYTE *cds_ctrl_url,
               NAV_OUT       NAV_UBYTE *search_capabilities);


/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_GetSortCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Sort Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_GetSortCapabilities
              (NAV_OUT       NAV_OPERATION_HANDLE search_session_handle,
               NAV_IN        NAV_UBYTE *cds_ctrl_url,
               NAV_OUT       NAV_UBYTE *sort_capabilities);


/*CQ01461654*/
/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_EnableServices
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used enable services from Navigator(CP) component.
 *            Note: Currently suppported for Discovery services.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - Operation completed successfully
 *                           2. NAV_STATUS_NOT_OK - Operation failed
 *                           3. NAV_STATUS_FEATURE_NOT_SUPPORTED - If navigator is not enabled
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_EnableServices(void);

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DisableServices
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used disable services from Navigator(CP) component.
 *            Note: Currently suppported for Discovery services.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - Operation completed successfully
 *                           2. NAV_STATUS_NOT_OK - Operation failed
 *                           3. NAV_STATUS_FEATURE_NOT_SUPPORTED - If navigator is not enabled
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DisableServices(void);

/*! @}  */

#if defined(MRDVR_SRS_CLIENT)

/****************************Record Schedule APIs****************************/

/* This APIs are declared for deleting/booking programs on a server STB.
   These would be invoked from a Client STB*/

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_CreateRecordSchedule
*
******************************************************************************/
/*!
 *  \brief Creates a Record Schedule(Booking) in the specified server STB
 *
 *         NOTE: This is a sync API. So the caller would wait unless the operation of this API
 *         completed.
 *
 *         This API is used to create a record schedule on the specified server STB.
 *
 *  \param[in] param_bag - bag containing all the parameters required for browse
 *  \param[out] upnp_error_code - The resultant code indicating the status of the creation action
 *  \param[out] response - Properties of the record schedule which got created in the server STB.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_CreateRecordSchedule(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                                  NAV_IN  NAV_CREATE_RS_PARTS *rs_parts,
                                                  NAV_IN  NAV_CreateRecordScheduleCb CallBackFn,
                                                  NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DeleteRecordSchedule
*
******************************************************************************/
/*!
 *  \brief Deletes a Record Schedule earlier created by NAVIGATOR_API_CreateRecordSchedule
 *         or of other record schedules by directly passing the Record Schedule ID
 *         in the specified server STB.
 *
 *         NOTE: This is a sync API. So the caller would wait unless the operation of this API
 *         completed.
 *
 *         This API is used to delete a particular record schedule.
 *
 *  \param[in]  param_bag - bag containing all the parameters required for deleting a record schedule
 *  \param[out] upnp_error_code - The resultant code indicating the status of the deletion action
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_DeleteRecordSchedule(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                                  NAV_IN  NAV_DELETE_RS_PARAMS *delete_rs_params,
                                                  NAV_IN  NAV_DeleteRecordScheduleCb CallBackFn,
                                                  NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DestroyObject
*
******************************************************************************/
/*!
 *  \brief Deletes the object(Recorded content) from the XCATALOG
 *
 *         This API is used to destroy a particular recorded content.
 *         This wil invoke Destroy Object action of CDS on the Server STB.
 *
 *  \param[out] destroy_object_session_handle -  Handle to the destroy object session.
 *
 *  \param[in] param_bag - bag containing all the parameters required for destory object
 *                         This would contain the CDS object id of the item to be deleted
 *                         and the secure key, in case the content is protected by PIN.
 *
 *  \param[in] user_ctx  - Client User Context which is returned as-is in the call-back function.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_DestroyObject(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                           NAV_IN  NAV_DESTROY_OBJECT_PARAMS *destroy_obj_params,
                                           NAV_IN  NAV_DestroyObjectResponseCb CallBackFn,
                                           NAV_IN  NAV_USER_COOKIE user_ctx);


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_CreateDestroyObjectSession(sync)
*
******************************************************************************/
/*!
 *  \brief creates a destroy object session.
 *
 *         This API is used to create the destroy object session.
 *         This will create a destroy session with Navigator
 *        and internall it initiates all search related data structures.
 *
 *  \param[out]    destroy_object_session_handle -      Handle to the destroy session.
 *
 *  \param[in]      param_bag -                      bag containing all the parameters required for
 *                                                             destroying an object
 *                  The parambags would contain the device identification params
 *
 *  \param[in]      destroy_CallBackFn -            Pointer to the call-back function which
 *                                                             will be called after execution of
 *                                                             create/destroy session.
 *
 *  \return                 #NAV_STATUS_OK                         on successful execution.
 *  \return Other         #NAV_STATUS_NOK                       value if an error occured.
 *  \return                 #NAV_STATUS_INVALID_PARAMS,     invalid parameters
 *  \return Other         #NAV_STATUS_ASYNC                    result will be returned asynchronously
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_CreateDestroyObjectSession
                              (NAV_IN_OUT    NAV_OPERATION_HANDLE *destroy_object_session_handle,
                               NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                               NAV_IN        NAV_DestroyObjectCallBackFn destroy_CallBackFn);


/******************************************************************************
*
*  Function Name :  NAVIGATOR_API_DeleteDestroyObjectSession
*
******************************************************************************/
/*!
 *  \brief Destroy Search session.
 *
 *         This API is used to Delete the destroy object session.
 *
 *
 *  \param[in] destroy_object_session_handle -  Handle to the destroy object session.

 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/


NAV_API_STATUS NAVIGATOR_API_DeleteDestroyObjectSession
              (NAV_IN_OUT    NAV_OPERATION_HANDLE destroy_object_session_handle);



#endif /* MRDVR_SRS_CLIENT */

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_GetDRMTagFromUDN
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to DRM TAG from device UDN
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_GetDRMTagFromUDN
              (NAV_OUT     NAV_ULONG *DRM_Tag,
               NAV_IN      NAV_UBYTE *udn);


/** @addtogroup rescan_operations */
/* @{ */

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DeviceDiscoveryRescan
*
******************************************************************************/
/*!
*   \brief   - Initiates a Rescan Discovery operation .
*
*
*   \param[in] discovery_handle  -  valid session handle
*   \return           NAV_STATUS_OK on successful execution.
*   \return Other  NAV_STATUS_NOT_OK value if an error occured.
*   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
*   \return Other  NAV_STATUS_ASYNC result will be returned asynchronously
*
******************************************************************************/
NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryRescan(NAV_IN NAV_OPERATION_HANDLE *discovery_handle);
#endif

