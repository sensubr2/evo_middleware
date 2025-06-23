/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mediaplayer.h
 *  \brief Media Player module of AppEngine.
 *
 *  Interfaces to provide the media player capbilites & notifcations to Application
 *  Engines (like Browser ...)
 *  \author Satish Ambati
 *  \see streamstate.h player.h stream.h playercontext.h
 *
 */

#ifndef _MEDIA_PLAYER_H_
#define _MEDIA_PLAYER_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*! Maximum allowed client name length including NULL */
#define MAX_CLIENT_NAME_LENGTH 32

/*! Invalid client handle */
#define INVALID_PLAYER_CLIENT_HANDLE 	(0)

/*! Invalid session handle */
#define INVALID_PLAYER_SESSION_HANDLE 	(0)

/*! Invalid http response code */
#define INVALID_HTTP_RESPONSE_CODE      (0xFFFFFFFF)



#ifdef FEATURE_ANALYTICS_LOGGER 
#ifdef ENABLE_VC_SUPPORT
#define MAX_MEDIAPLAYER_CLIENTS     (6)
#else
#define MAX_MEDIAPLAYER_CLIENTS     (5)
#endif    /*  ENABLE_VC_SUPPORT   */

#else     /*  FEATURE_ANALYTICS_LOGGER  */
#ifdef ENABLE_VC_SUPPORT
#define MAX_MEDIAPLAYER_CLIENTS     (5)
#else
#define MAX_MEDIAPLAYER_CLIENTS     (4)
#endif     /*    ENABLE_VC_SUPPORT   */
#endif    /*    FEATURE_ANALYTICS_LOGGER   */





#ifdef FEATURE_ANALYTICS_LOGGER
// Channel Name & Event Name for ABR Linear
#define MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH 64
#define MEDIAPLAYER_MAX_EVENT_NAME_LENGTH 128
#endif
// Content types are LINEAR/VOD/RESTART/CATCHUP/CDVR.
#define MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH 16
#define MAX_METRICS_INST    5

/*! Mediaplayer Max content identifier URL length
  * In case of Http play, the URL length can be 1K. In that case MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
  * will be defined.
  * The default value is equal to content identifier max URL length.
  */
#if defined (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#define MEDIAPLAYER_MAX_URL_LENGTH                    (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MEDIAPLAYER_MAX_URL_LENGTH                    (EPGE_MAX_LOCATOR_URI_LENGTH)
#endif

#define MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH (10)

#define MEDIAPLAYER_MAX_BLOB_LENGTH    1024
#define MEDIAPLAYER_MAX_ASSETID_LENGTH 512
#define MEDIAPLAYER_MAX_TOKENID_LENGTH 512
#define MEDIAPLAYER_MAX_ERROR_STR_LEN  10

#define MEDIAPLAYER_DVB_CONTENT_PREFIX_1                "dvb://"
#define MEDIAPLAYER_RTSP_CONTENT_PREFIX_1               "rtsp://"
#define MEDIAPLAYER_HTTP_CONTENT_PREFIX_1               "http"        /* Allows player agent to process both http:// & https:// requests */
#define MEDIAPLAYER_RB_CONTENT_PREFIX_1                 "rb://"
#define MEDIAPLAYER_PVR_CONTENT_PREFIX_1                "pvr://"

/* This is a format expected by a Content Identifier module */
#define MEDIAPLAYER_DVB_CONTENT_PREFIX_2                "LSL:DVB://"
#define MEDIAPLAYER_RTSP_CONTENT_PREFIX_2               "VAC:RTSP://"
#define MEDIAPLAYER_HTTP_CONTENT_PREFIX_2               "DIM:HTTP://"
#define MEDIAPLAYER_RB_CONTENT_PREFIX_2                 "MP:RB://"
#define MEDIAPLAYER_PVR_CONTENT_PREFIX_2                "PEL:PVR://"
#define MEDIAPLAYER_PVR_DEVICE_CONTENT_PREFIX_2         "PED:PVR://"

#define MEDIAPLAYER_CONTENT_TYPE_LINEAR                 "LINEAR"
#define MEDIAPLAYER_CONTENT_TYPE_TSTV_RESTART           "TSTV-RESTART"
#define MEDIAPLAYER_CONTENT_TYPE_VOD                    "VOD"
#define MEDIAPLAYER_CONTENT_TYPE_PVR                    "PVR"
#define MEDIAPLAYER_CONTENT_TYPE_CDVR                   "CDVR"


typedef uint32_t				MEDIAPLAYER_CLIENT_HANDLE;

typedef uint32_t				MEDIAPLAYER_SESSION_HANDLE;

typedef XPOSITION_OFFSET	MEDIAPLAYER_OFFSET;

/*! \brief Mediaplayer Remote play error type
 * This erros are also called as Diagnostic Errors which has sub errors.
 */
typedef DIAG_ERROR_TYPE		MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE;

typedef enum _MEDIAPLAYER_POSITION_ENUM
{
    MEDIAPLAYER_POSITION_BOF = 0,		          /* Play position given since the beggining of file */
    MEDIAPLAYER_POSITION_EOF = 1,		          /* Play position given from end of File */
    MEDIAPLAYER_POSITION_CURRENT = 2,	          /* Play position given relative to the current play position */
    MEDIAPLAYER_POSITION_NEW_EVENT_REACHED = 3,   /* Play position given current playing event boundary is crossed while RB Playback. */

    MEDIAPLAYER_OFFSET_LAST
} MEDIAPLAYER_POSITION;

typedef enum _MEDIAPLAYER_CONTENT_TYPE_ENUM
{
    MEDIAPLAYER_CONTENT_TYPE_LIVE = 0,				/* Content type is live ( tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_HDDPLAY = 1,			/* Content type is HDD play ( HDD -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_IPVOD = 2,				/* content type is IP VOD (VOD servier -> IP Tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_CABLEVOD = 3,			/* content type is IP VOD (VOD servier -> RF Tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_MRDVR = 4,				/* content type is MRDVR (Server HDD -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY = 5,			/* content type is HTTPPLAY (Server -> Decoder )*/

    MEDIAPLAYER_CONTENT_TYPE_LAST
} MEDIAPLAYER_CONTENT_TYPE;

typedef enum _MEDIAPLAYER_STATE_ENUM
{
    MEDIAPLAYER_STATE_NONE = 0,
    MEDIAPLAYER_STATE_PLAY_STARTING = 1,		/* Play start requested only in case the player play state was SKIPPED */
    MEDIAPLAYER_STATE_PLAY_STARTED = 2,			/* Play streaming started */
    MEDIAPLAYER_STATE_PLAY_STOPPED = 3,			/* Play stopped */
    MEDIAPLAYER_STATE_PLAY_STOPPING = 4, 		/* Play stop requested */
    MEDIAPLAYER_STATE_BUFFERING = 5,			/* Content is buffering before it is started or after started */
    MEDIAPLAYER_STATE_PAUSE = 6,				/* Pause completed for the given play session */
    MEDIAPLAYER_STATE_ERROR = 7,			/* Playback Error in mid due to some unrecoverable error */
    MEDIAPLAYER_STATE_HAS_ENOUGH_DATA = 8,	        /* Underflow recovered case we will send this */
    MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED = 9,	/* Video Started status sending to application */
    MEDIAPLAYER_STATE_VIDEO_COMPONENT_PRESENTED = 10, /* This new state has been introduced to represent when first video frame presented along with current bitrate information */
    MEDIAPLAYER_STATE_ABR_ASSET_INFO = 11,   /* ABR asset info availability sending to application */
    MEDIAPLAYER_STATE_PLAY_CONFIGURED = 12,   /* Resources for the player is allocated */

    MEDIAPLAYER_STATE_LAST
} MEDIAPLAYER_STATE;

typedef enum _MEDIAPLAYER_FAILURE_REASON_ENUM
{
    MEDIAPLAYER_ERR_REASON_NONE = 0,
    MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND = 1,           /* Play failed for content not found  */
    MEDIAPLAYER_ERR_REASON_UNKNOWN = 2,                     /* Play failed for unknown reason  */
    MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE = 3,             /* Play failed as it is not supported (Like MPEG-4 tune not supported on SD Zapper) */
    MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT = 4,           /* Play update for request timeout */
    MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE = 5,        /* Play not allowed for resource not avaialble (like Tuner..)  */
    MEDIAPLAYER_ERR_REASON_NETWORK_ERROR = 6,               /* play errors for network failures like connectivity lost, socket error...  */
    MEDIAPLAYER_ERR_REMOTE_ERROR = 7,                       /* NEW: errors generated by VOD server */
    MEDIAPLAYER_ERR_SWAP_IN_PROGRESS = 8,                   /* swap is in progress */
    MEDIAPLAYER_EHDD_NOT_ENABLED = 9,                       /* external disk entitlement bit is not enabled*/
    MEDIAPLAYER_ERR_REASON_NETWORK_INVALID_URL = 10,        /* play errors for network failures - Invalid url */
    MEDIAPLAYER_ERR_REASON_NETWORK_ACCESS_DENIED = 11,      /* play errors for network failures - Server access denied, Proxy Error */
    MEDIAPLAYER_ERR_REASON_NETWORK_CONNECTION_ERROR = 12,   /* play errors for network failures - Error in connecting to Server */
    MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND = 13,  /* play errors for network failures - Content not found */
    MEDIAPLAYER_ERR_REASON_DRM_PROV_CERTIFICATE_ERROR = 14, /* play error for network failures - provisioning certificate fetch failure */
    MEDIAPLAYER_ERR_REASON_DRM_LIC_CERTIFICATE_ERROR = 15,  /* play error for network failures - license fetch failure */
    MEDIAPLAYER_ERR_REASON_DRM_PROV_UPDATE_ERROR = 16,      /* play error for provisioning certificate update failure */
    MEDIAPLAYER_ERR_REASON_DRM_LIC_UPDATE_ERROR = 17,       /* play error for license update failure */
    MEDIAPLAYER_ERR_REASON_CONTENT_ERROR = 18,              /* play errors for network failures - Content not found */
    MEDIAPLAYER_ERR_REASON_DRM_SERVICE_CERT_ERROR = 19,
    MEDIAPLAYER_ERR_REASON_DISK_ERROR = 20,                 /* play errors for content expiry */
    MEDIAPLAYER_ERR_REASON_MGW_COMMUNICATION_ERROR = 21,    /*communication error during streaming from Media Gateway Server*/
    MEDIAPLAYER_ERR_REASON_MGW_READ_DELAY_ERROR = 22,       /*read delay error during streaming from Media Gateway Server*/
    MEDIAPLAYER_ERR_REASON_PLAYER_ERROR_UNKNOWN_SERVICE = 23,   /* play errors when box booted without RF & tried to tune default service */
    MEDIAPLAYER_ERR_REASON_INTERNAL_API_FAILURE = 24,     /* play error due to internal API failure. */
    MEDIAPLAYER_FAILURE_REASON_LAST
} MEDIAPLAYER_ERR_REASON;

/*! Mediaplayer Notify event type when notifed via callback.
  */

typedef enum _MEDIAPLAYER_NOTIFY_EVENT
{
    MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE           = 1,            /* Play state chnage notifications */
    MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE        = 2,            /* Position change notification */
    MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE           = 3,            /* Speed change notification */
    MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE  = 4,            /* Network Signal status change notification */
    MEDIAPLAYER_NOTIFY_EVENT_VIDEO_PROFILE_CHANGE   = 5,            /* Video profile change notification */
    MEDIAPLAYER_NOTIFY_EVENT_AD_STARTED             = 6,            /* AD Started notification in current playback */
    MEDIAPLAYER_NOTIFY_EVENT_COMPONENT_STATUS       = 7,            /* Component status notification*/
    MEDIAPLAYER_NOTIFY_EVENT_LINEAR_AD_STATUS       = 8,            /* Substituted Ad start/stop on linear */
    MEDIAPLAYER_NOTIFY_EVENT_STATE_CONFIGURED       = 9,            /* Player is configured */
    MEDIAPLAYER_NOTIFY_EVENT_LAST
} MEDIAPLAYER_NOTIFY_EVENT;

/*! Mediaplayer start play request status when media play is requested.
  */
typedef enum _MEDIAPLAYER_PLAY_REQUEST
{
    MEDIAPLAYER_PLAY_REQUEST_NONE                   = 0x000,
    MEDIAPLAYER_PLAY_REQUEST_INITIATED              = 0x001,
    MEDIAPLAYER_PLAY_REQUEST_PENDING                = 0x002,
    MEDIAPLAYER_PLAY_REQUEST_SKIPPED                = 0x003,
    MEDIAPLAYER_PLAY_REQUEST_FAILED                 = 0x004,
    MEDIAPLAYER_PLAY_REQUEST_RESOURCE_CONFLICT      = 0X005,			/*Resource Unavailable*/
    MEDIAPLAYER_PLAY_REQUEST_CONTENT_NOT_FOUND      = 0X006,
    MEDIAPLAYER_PLAY_REQUEST_SWAP_IN_PROGESS        = 0X007,
    MEDIAPLAYER_PLAY_REQUEST_ILLEGAL_FEATURE        = 0X008,
    MEDIAPLAYER_PLAY_REQUEST_REASON_UNKNOWN         = 0X009,
    MEDIAPLAYER_PLAY_REQUEST_REASON_UNKNOWN_SERVICE = 0X00A,

    MEDIAPLAYER_PLAY_REQUEST_LAST
} MEDIAPLAYER_PLAY_REQUEST;

typedef enum _MEDIAPLAYER_REQUEST_STATUS_
{
    /* generic errors */
    MEDIAPLAYER_REQUEST_STATUS_SUCCESS                  = 0,
    MEDIAPLAYER_REQUEST_STATUS_ERROR                    = 1,
    MEDIAPLAYER_REQUEST_STATUS_UNKNOWN                  = 2,

    /* errors specific to live/pvr agent */
    MEDIAPLAYER_REQUEST_STATUS_HDD_POWER_OFF            = 100,
    MEDIAPLAYER_REQUEST_STATUS_PVR_NOT_ENABLED          = 102,
    MEDIAPLAYER_REQUEST_STATUS_CARD_ERROR               = 103,
    MEDIAPLAYER_REQUEST_STATUS_XTV_NOT_SUPPORTED        = 104,
    MEDIAPLAYER_REQUEST_STATUS_LIVE_IN_FASTZAP          = 105,
    MEDIAPLAYER_REQUEST_STATUS_EVENT_NOT_FOUND          = 106,
    MEDIAPLAYER_REQUEST_STATUS_NOT_ALLOWED_SERVICE      = 107,

    /* errors specific to vod agent */
    /* errors specific to http agent */

    MEDIAPLAYER_REQUEST_STATUS_LAST
} MEDIAPLAYER_REQUEST_STATUS;

/*! Mediaplayer config param type when requested for play.
  */
typedef enum _MEDIAPLAYER_CONFIG_PARAM_TYPE_ENUM
{
    MEDIAPLAYER_CONFIG_PARAM_TYPE_NONE		= 0x000,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY      = 0x001,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE      = 0x002,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD		= 0x003,

    MEDIAPLAYER_CONFIG_PARAM_TYPE_LAST
} MEDIAPLAYER_CONFIG_PARAM_TYPE;

typedef enum _MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE
{
    MEDIAPLAYER_VIDEO_RESOLUTION_NONE          = 0,
    //SD
    MEDIAPLAYER_VIDEO_RESOLUTION_180x144       = 1,  //144p
    MEDIAPLAYER_VIDEO_RESOLUTION_360x288       = 2,  //288p
    MEDIAPLAYER_VIDEO_RESOLUTION_450x360       = 3,  //360p
    MEDIAPLAYER_VIDEO_RESOLUTION_600x480       = 4,  //480p
    MEDIAPLAYER_VIDEO_RESOLUTION_720x576       = 5,  //576p
    //HD
    MEDIAPLAYER_VIDEO_RESOLUTION_256x144       = 6,  //144p
    MEDIAPLAYER_VIDEO_RESOLUTION_512x288       = 7,  //288p
    MEDIAPLAYER_VIDEO_RESOLUTION_640x360       = 8,  //360p
    MEDIAPLAYER_VIDEO_RESOLUTION_854x480       = 9,  //480p
    MEDIAPLAYER_VIDEO_RESOLUTION_1024x576      = 10, //576p
    MEDIAPLAYER_VIDEO_RESOLUTION_1280x720      = 11, //720p
    MEDIAPLAYER_VIDEO_RESOLUTION_1920x1080     = 12, //1080p
    MEDIAPLAYER_VIDEO_RESOLUTION_1920x1084     = 13, //1084p
    //UHD
    MEDIAPLAYER_VIDEO_RESOLUTION_1280x736      = 14, //736p
    MEDIAPLAYER_VIDEO_RESOLUTION_1920x1088     = 15, //1088p
    MEDIAPLAYER_VIDEO_RESOLUTION_2560x1440     = 16, //1440p
    MEDIAPLAYER_VIDEO_RESOLUTION_3840x2176     = 17, //2176p
    MEDIAPLAYER_VIDEO_RESOLUTION_MAX           = 18
} MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY
*/
typedef struct _MEDIAPLAYER_PLAY_CONTROL_PARAM
{
    MEDIAPLAYER_OFFSET  origin;                 /* Play from a given postion */
    LONG                position;               /* Play from a given relative Position in MilliSeconds */
    LONG                speed;                  /* Play with a given speed */
    BOOLEAN             mp_lo_player_noIpCheck; /* Optional parameter to choose (TRUE)HTTP_LO_PLAYER or (FALSE)HTTP_PLAYER which sent by client application */
    ULONG               thumbnail_seek_interval;     /* Preferred seek interval for Thumbnail scrubbing in mS*/
    MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE video_resolution; /* Max capped resolution for this session*/
    ULONG bitrate_cap;                         /*maximum caped bitrate for this session*/
} MEDIAPLAYER_PLAY_PARAM;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE
*/
typedef struct _MEDIAPLAYER_TUNE_CONTROL_PARAM
{
    BOOLEAN force_tune;							/* In case of LIVE, TRUE - tune irrespective of current tuned service */
} MEDIAPLAYER_TUNE_PARAM;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY
*/
typedef struct _MEDIAPLAYER_VOD_PARAM
{
    MEDIAPLAYER_PLAY_PARAM						play_control_param;		/* Optional data to pass to control the play while start play */
    PLAYER_PARAMETER_DELIVERY_INFO              delivery_info;
    PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC        vod_vendor_params;
    ULONG                                       vod_service_group_id;	/* Valid for IP VoD only */
    BOOLEAN                                     sgd_force_acq;			/* Valid for Cable VoD only -
                                                                        TRUE - means force SGD to get the GroupId.
                                                                        FALSE - means use the m/w cache GroupId Available, if
                                                                        not Available do the SGDto get the GroupId. */
    ULONG                                       asset_flags;			/* As per file apiplay.h */
    ULONG										content_duration;		/* Asset content duration in seconds */
    PLAYER_PARAMETER_VOD_SERVER_URL_EX          vod_serv_url_ex;		/* VOD Server URI along with content identification */
}MEDIAPLAYER_VOD_PARAM;

/*! \brief Mediaplayer play start configuration paramters based on the MEDIAPLAYER_CONFIG_PARAM_TYPE.
 */
typedef union _MEDIAPLAYER_START_CONFIG_PARAM {
    MEDIAPLAYER_TUNE_PARAM tune_param;
    MEDIAPLAYER_PLAY_PARAM play_control_param;
    MEDIAPLAYER_VOD_PARAM vod_play_param;
} MEDIAPLAYER_START_CONFIG_PARAM;

/*! \brief Parameter for DRM inforamtion*/

typedef struct _MEDIAPLAYER_DRM_INFO
{
    char *asset_id;
    char *token_id;
    char *tp_cp_blob;  /* DRM Blob information (e.g. "playbackType","playUrl","contentId" etc.) for Third party contents */
    char *tp_tokens;   /* DRM Token information (e.g. "sensaraToken", "authToken", "wynkToken" and "uid")for Third party contents */
    int asset_id_len;
    int token_id_len;
    int tp_cp_blob_len; /* Total length of DRM Blob information for Third party contents */
    int tp_token_len;   /* Total length of DRM token information for Third party contents */
    int content_type;
    int content_source; /* This will be either "Synamedia" OR "Third-party" based on contents.
    And this info will help to decide in middleware which blob info need to take care. If content
    source is Synamedia then we will concentrate about "AssetID" and "TokenID". If content source
    is Third party then we will bother about Tp_Cp_Blob and Tp_Token only. */
}MEDIAPLAYER_DRM_INFO;


/*! \brief Mediaplayer Play start parameters.
 *  First Paramter is Source content_id string which will be dereferred by M/w content util or
 *  Application generated content url in the specified format:
 *  1. dvb://<onid.tsid.serviceid>		-- For Dvb service tune
 *  2. rtsp://<AssetId>					-- For VoD playback
 *  3. http://<remote_host>\<path>		-- For Http playback
 */
typedef struct _MEDIAPLAYER_START_PARAM
{
    UBYTE								content_id[MEDIAPLAYER_MAX_URL_LENGTH];
    uint8_t								abr_vod_download_dir[MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH + 1];
    CONTEXT_ID							context_id;		/* Destination context ID which will be dereferred by core */
    MEDIAPLAYER_CONFIG_PARAM_TYPE		param_type;		/* Optional content playback start parameter type */
    MEDIAPLAYER_START_CONFIG_PARAM		start_param;	/* Optional content playback start parameter */
    MEDIAPLAYER_DRM_INFO			    mp_drm_info;	/* DRM information containing auth_token, token length and assetID*/
} MEDIAPLAYER_START_PARAM;

/*! \brief Streaming session object parameters.
 */
typedef struct{
    const char *session_id;
    const char *content_type;
    const char *content_id;
    const char *channel_name;
    const char *event_name;
    const char *url;
}STREAMING_SESSION_INFO;

/*! \brief Mediaplayer Error reason data
 * for notify type is MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE when the value is
 * MEDIAPLAYER_STATE_ERROR
 */
typedef struct _MEDIAPLAYER_ERROR_REASON_DATA {
    MEDIAPLAYER_ERR_REASON                  failure_reason;                                         /* Failure reason, if state change is MEDIAPLAYER_STATE_ERROR */
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE      remote_error_type;                                      /* Detailed/Additional Failure information, This value could be
                                                                                                       used to get the detailed sub error with Core for diagnostic purposes. */
    char                                    failure_reason_str[MEDIAPLAYER_MAX_ERROR_STR_LEN];      /* failure reason string - error codes */
    uint32_t                                http_response_code;                                     /* http response code for playback error scenario. */
    uint32_t                                playback_bandwidth;                                     /* current playback bandwidth in Bps. */
    BOOLEAN                                 is_drm_content;                                         /* Indicating whether content is DRM encrypted or not. */
} MEDIAPLAYER_ERROR_REASON_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is 'MEDIAPLAYER_STATE_PLAY_STARTED'.
 */
typedef struct _MEDIAPLAYER_STATE_PLAY_START_DATA
{
    uint64_t  bitrate;               /*! \brief  bitrate in Bps. */
    uint32_t  initial_buffer_time;   /*! \brief  timestamp when the first frame was rendered in Miliseconds. */
    uint32_t  click_to_play;         /*! \brief  time taken to see AV from user click onwards in Milliseconds. */
    uint32_t  playback_bandwidth;       /*! \brief  current playback bandwidth in Bps. */
} MEDIAPLAYER_STATE_PLAY_START_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is 'MEDIAPLAYER_STATE_PLAY_STOPPED'.
 */
typedef struct _MEDIAPLAYER_STATE_PLAY_STOP_DATA
{
    uint64_t  bitrate;                  /*! \brief  bitrate in Bps. */
    uint32_t  play_time;         /*! \brief  last played position on receiving stop notification in Miliseconds*/
    uint32_t  playback_bandwidth;       /*! \brief  current playback bandwidth in Bps. */
} MEDIAPLAYER_STATE_PLAY_STOP_DATA;


/*! \brief Mediaplayer callback notify event data when notify
 * type is 'MEDIAPLAYER_STATE_PAUSE'.
 */
typedef struct _MEDIAPLAYER_STATE_PLAY_PAUSE_DATA
{
    uint64_t  bitrate;           /*! \brief  bitrate in Bps. */
    uint32_t  play_time;         /*! \brief  last played position on receiving pause notification in Miliseconds*/
    uint32_t  playback_bandwidth;       /*! \brief  current playback bandwidth in Bps. */
} MEDIAPLAYER_STATE_PLAY_PAUSE_DATA;

typedef struct _MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA
{
    uint64_t    total_iframe_duration;  /*! \brief  total IFrame duration of a specific asset */
    uint32_t    available_iframe_count; /*! \brief  total number of IFrames available at this time in a specific asset */
    BOOLEAN     is_ad_list_changed;     /*! \brief  ads changed since last report */
} MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA;


/*! \brief Mediaplayer callback notify event data when
 * notify type is MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA
{
    MEDIAPLAYER_STATE               play_state;
    MEDIAPLAYER_ERROR_REASON_DATA   failure_reason_data;		/* Failure reason data, if state change is MEDIAPLAYER_STATE_ERROR */
    union {
        MEDIAPLAYER_STATE_PLAY_START_DATA         play_start_data;  /* Data for Notify type 'play_started' */
        MEDIAPLAYER_STATE_PLAY_STOP_DATA          play_stop_data;   /* Data for Notify type 'play_stopped' */
        MEDIAPLAYER_STATE_PLAY_PAUSE_DATA         play_pause_data;  /* Data for Notify type 'play_pause' */
        MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA     abr_asset_info;   /* Data for play state is abr_asset_info */
    }extra_info;
} MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA
{
    BOOLEAN connected;			/* Network status change: TRUE - Network connected, FALSE - Disconnected*/
} MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA;

/*! Mediaplayer Notify speed type when notifed via callback.
  */
typedef enum _MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE
{
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_FORWARD       = 1,    /* Seek Forward notification */
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_REWIND        = 2,    /* Seek Rewind notification */
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_LAST
} MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE;


/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE 'forward'/'rewind'.
 */
typedef struct MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO
{
    uint64_t  bitrate;               /*! \brief  bitrate in Bps. */
    uint32_t  playback_bandwidth;       /*! \brief  current playback bandwidth in Bps. */
} MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO;


/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHNAGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA
{
    LONG					position;			/* Relative Position in MilliSeconds for position change notifcation */
    MEDIAPLAYER_POSITION	position_offset;
    LOCATOR new_event_locator;
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE         position_chng_type;         /*!  \brief  position change direction i.e. 'seek_fwd' / 'seek_rwd'  */
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO   position_chng_extra_info;   /*!  \brief  extra info regarding position change. */
} MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA
{
    LONG speed;			/* new speed value for speed change notifcation */
} MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_AD_STARTED_DATA.
 */
typedef struct _MEDIAPLAYER_NOTIFY_AD_STARTED_DATA
{
    ULONG start_position;     /* start position of advertisement */
    ULONG duration;           /* duration of the advertisement */
} MEDIAPLAYER_NOTIFY_AD_STARTED_DATA;

typedef struct _MEDIAPLAYER_NOTIFY_COMPONENT_STATUS_DATA
{
    COMPONENT_STATUS component_status;     /* component status */
    COMPONENT_TYPE component_type;     /* COMPONENT_TYPE like video, audio, subtitles etc */
} MEDIAPLAYER_NOTIFY_COMPONENT_STATUS_DATA;


/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_VIDEO_PROFILE_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA
{
    uint64_t bitrate_Bps;           /*! \brief  bitrate in Bps */
    uint32_t horizontal_resolution; /*! \brief  horizontal resolution */
    uint32_t vertical_resolution;   /*! \brief  vertical resolution */
    BOOLEAN  interlaced;            /*! \brief  scan mode - interlaced OR progressive */
} MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA;

/*! \brief Mediaplayer callback notify event data.
 */
typedef struct _MEDIAPLAYER_NOTIFY_PAYLOAD
{
    MEDIAPLAYER_NOTIFY_EVENT event_type;
    MEDIAPLAYER_SESSION_HANDLE session_handle;
    MEDIAPLAYER_CONTENT_TYPE content_type;
    CONTEXT_ID				context_id;				/* Context on which the notify event belongs to */
    union {
        MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA speed_change_data;			/* Data for Notify type 'Speed change' */
        MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA position_change_data;	/* Data for Notify type 'Position change' */
        MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA state_change_data;			/* Data for Notify type 'State change' */
        MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA network_status;			/* Data for Notify type 'Network status change' */
        MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA video_profile;             /* Data for Notify type 'Video profile change' */
        MEDIAPLAYER_NOTIFY_AD_STARTED_DATA ad_started_data;    /* Data for Notify 'AD_Started with AD info' */
        MEDIAPLAYER_NOTIFY_COMPONENT_STATUS_DATA  comp_status_data; /* Data for component status notification */
        BOOLEAN live_to_ad_trans;      /* Status to notify whether Linear Ad substitution has started or ended. */
    }event_payload;
} MEDIAPLAYER_NOTIFY_PAYLOAD;

/*! \brief Mediaplayer current streaming infromation.
 */
typedef struct _MEDIAPLAYER_STREAMING_INFO
{
    MEDIAPLAYER_CONTENT_TYPE content_type;
    MEDIAPLAYER_SESSION_HANDLE session_handle;
    MEDIAPLAYER_STATE play_state;
    MEDIAPLAYER_ERROR_REASON_DATA failure_reason_data;		/* Failure reason data, if state change is
                                                        MEDIAPLAYER_STATE_ERROR */
    BOOLEAN is_http_local_playback; /* Filled when content_type is MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY and played from locally */
} MEDIAPLAYER_STREAMING_INFO;

typedef struct _MEDIAPLAYER_CONTEXT_INFO
{
    CONTEXT_ID context_id;
    BOOLEAN is_primary_context;
} MEDIAPLAYER_CONTEXT_INFO;

#define MAX_RESOLUTION_STR_LEN                  (12)    /* "XXXX * XXXX" */

typedef struct _MEDIAPLAYER_BUFFERING_INST
{
    uint32_t    pos;    /*in msecs of current position      */
    uint32_t    dur;    /*in msecs of buffering duration    */
}MEDIAPLAYER_BUFFERING_INST;

typedef struct _MEDIAPLAYER_BITRATESWITCH_INST
{
    uint32_t    pos;    /*in msecs of current position      */
    uint64_t    bitrate;/*in bps of current observed bitrate*/
}MEDIAPLAYER_BITRATESWITCH_INST;

typedef struct _MEDIAPLAYER_PLAY_STATUS_INFO
{
    char        current_resolution[MAX_RESOLUTION_STR_LEN]; /* < ! \brief  Current resolution of playback > */
    uint32_t    total_segment_response_time;                /* < ! \brief  Total segment download response time for all component streams in milliseconds (Audio/Video/Subtitle) > */
    uint32_t    initial_buffer_time;                        /* < ! \brief  Timestamp when the first frame was rendered > */
    uint32_t    rebuffer_time;                              /* < ! \brief  Total buffer (underflow) from last play status event > */
    uint32_t    total_segment_size;                         /* < ! \brief  All ES components downloaded segment bytes > */
    uint32_t    click_to_play;                              /* < ! \brief  Time taken for displaying the first frame > */
    uint32_t    rebuffer_count;                             /* < ! \brief  Total number of Buffering(Underflow) Events > */
    uint32_t    play_time;                                  /* < ! \brief  Current play position > */
    uint32_t    playback_bandwidth;                         /* < ! \brief  Current Observed Bandwidth > */
    double      average_segment_size;                       /* < ! \brief  Average segment size for all the component streams  (Audio/Video/Subtitle) > */
    double      average_segment_time;                       /* < ! \brief  Average of total segment response time for all component streams from last play status > */
    double      average_segment_response_time;              /* < ! \brief  Average response time for all the video segments – (In case of HLS, it will be Video &Audio) > */
    double      rebuffer_percentage;                        /* < ! \brief  Total buffer (underflow) % from last play status event > */
    uint64_t    bitrate;                                    /* < ! \brief  Current bitrate > */
    uint32_t    failure_reason;                             /* if state change is MEDIAPLAYER_STATE_ERROR, then NWF,IRE,PR,PUE,LIC,LUE,CRE,CDE */
    uint32_t    http_response_code;                         /* error code for playback error scenario. http/internal */
    MEDIAPLAYER_BUFFERING_INST      rebuffer_inst[MAX_METRICS_INST];	/* Last 5 rebuffering instances */
    MEDIAPLAYER_BITRATESWITCH_INST  rateswitch_inst[MAX_METRICS_INST];	/* Last 5 bitrate switch instances */
} MEDIAPLAYER_PLAY_STATUS_INFO ;

#define AUDIO_TRACK_KIND_ALTERNATIVE            "alternative"
#define AUDIO_TRACK_KIND_CAPTIONS               "captions"
#define AUDIO_TRACK_KIND_DESCRIPTIONS           "descriptions"
#define AUDIO_TRACK_KIND_MAIN                   "main"
#define AUDIO_TRACK_KIND_MAIN_DESC              "main-desc"
#define AUDIO_TRACK_KIND_SIGN                   "sign"
#define AUDIO_TRACK_KIND_SUBTITLES              "subtitles"
#define AUDIO_TRACK_KIND_TRANSLATION            "translation"
#define AUDIO_TRACK_KIND_COMMENTARY             "commentary"
#define AUDIO_TRACK_KIND_EMPTY                  ""

#define TEXT_TRACK_KIND_MAIN                   "main"

#define MAX_AUDIO_KIND_LENGTH                   16
#define MAX_AUDIO_LABEL_LENGTH                  16

#define MAX_TEXT_KIND_LENGTH                   16
#define MAX_TEXT_LABEL_LENGTH                  16


#define MAX_AUDIO_TRACK_COUNT                   10
#define MAX_ISO_LANG_LEN                        3

#ifdef FEATURE_PCM_PLAYER_SUPPORT
#ifndef MAX_SESSIONS_FOR_PCM
#define MAX_SESSIONS_FOR_PCM                    10
#endif

#ifndef MAX_MEMORY_FOR_PCM_DATA
#define MAX_MEMORY_FOR_PCM_DATA                 (7 * 1024 * 1024)
#endif

#define START_SESSION_INDEX_FOR_PCM_DATA        10

#define END_SESSION_INDEX_FOR_PCM_DATA          (START_SESSION_INDEX_FOR_PCM_DATA + MAX_SESSIONS_FOR_PCM)

#define MAX_URL_LEN                             256

/*! \brief Mediaplayer PCM buffer
 */
typedef struct _MEDIAPLAYER_PCM_DATA_INFO_
{
    BOOLEAN in_use;                     /* Slot in use status */
    UBYTE *pcm_raw_data;                /* Buffer for Raw PCM data */
    UBYTE *pcm_buffer;                  /* Actual PCM data */
    UBYTE url[MAX_URL_LEN];             /* URL for the PCM data to be played */
    CONTEXT_ID context_id;              /* Mediaplayer context id */
    USHORT session_id;                  /* Session Id for the URl data */
    USHORT is_playing;                  /* Playing status for the URL */
    ULONG sample_size;                  /* Sample Size ofthe PCM data */
    ULONG sample_rate;                  /* Sample Rate of the PCM data */
    ULONG channels;                    /* Number of channels */
    ULONG duration;                     /* Duration of the data to be played */
    ULONG object_tag;                   /* OFS object data tag */
    ULONG pcm_raw_data_size;            /* Actual PCM buffer */
    ULONG pcm_buffer_size;              /* Raw PCM buffer Size */
}MEDIAPLAYER_PCM_DATA_INFO;

typedef struct _MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL_
{
    ULONG session_handle;
}MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL;

typedef struct _MEDIAPLAYER_PCM_AUDIO_PLAYING_PL_
{
    ULONG session_handle;
}MEDIAPLAYER_PCM_AUDIO_PLAYING_PL;


typedef struct _MEDIAPLAYER_PCM_AUDIO_STOPPED_PL_
{
    ULONG session_handle;
}MEDIAPLAYER_PCM_AUDIO_STOPPED_PL;


typedef struct _MEDIAPLAYER_PCM_DATA_PAYLOAD_
{
    ULONG session_handle;
    ULONG object_tag;
}MEDIAPLAYER_PCM_DATA_PAYLOAD;

#endif

typedef struct _MEDIAPLAYER_AUDIO_TRACK_INFO
{
    USHORT      id;
    char        kind[MAX_AUDIO_KIND_LENGTH];
    char        label[MAX_AUDIO_LABEL_LENGTH];
    char        language[MAX_ISO_LANG_LEN];
    BOOLEAN     enabled;
    AUDIO_COMPONENT_TYPE audio_comp_type;
} MEDIAPLAYER_AUDIO_TACK_INFO;

typedef struct _MEDIAPLAYER_TEXT_TRACK_INFO
{
    USHORT      id;
    char        kind[MAX_TEXT_KIND_LENGTH];
    char        label[MAX_TEXT_LABEL_LENGTH];
    char        language[MAX_ISO_LANG_LEN];
    BOOLEAN     enabled;
    SUBTITLE_STANDARD standard;
    SUB_TYPE sub_type;
} MEDIAPLAYER_TEXT_TRACK_INFO;

typedef struct _MEDIAPLAYER_AUDIO_TRACK_LIST
{
    USHORT length;
    MEDIAPLAYER_AUDIO_TACK_INFO audio_track[MAX_AUDIO_TRACK_COUNT];
} MEDIAPLAYER_AUDIO_TRACK_LIST;


typedef struct MEDIAPLAYER_AD_INFO
{
    ULONG start_position;
    ULONG end_position;
    unsigned int iframe_count;
} MEDIAPLAYER_AD_INFO;

typedef struct MEDIAPLAYER_CONTENT_INFO
{
    ULONG start_position;
    ULONG end_position;
} MEDIAPLAYER_CONTENT_INFO;

typedef struct _MEDIAPLAYER_AD_LIST
{
    unsigned int ad_count;
    MEDIAPLAYER_AD_INFO *ad_info;
    MEDIAPLAYER_CONTENT_INFO content_info;
} MEDIAPLAYER_AD_LIST;

/* !!! Note: Any change in this enum needs modifications in
 * PLAYER_MANIFEST_TYPE(uplayer.h).
 * @brief Enum defining the mediaplayer manifest types */
typedef enum _MEDIAPLAYER_MANIFEST_TYPE
{
    /** The manifest type is undefined */
    MEDIAPLAYER_MANIFEST_TYPE_UNDEFINED,
    /** The manifest is a static one. */
    MEDIAPLAYER_MANIFEST_TYPE_STATIC,
    /** The manifest is a growing one. */
    MEDIAPLAYER_MANIFEST_TYPE_GROWING
} MEDIAPLAYER_MANIFEST_TYPE;

typedef struct _MEDIAPLAYER_VOD_METADATA
{
    MEDIAPLAYER_MANIFEST_TYPE manifest_type;
} MEDIAPLAYER_VOD_METADATA;

typedef struct _MEDIAPLAYER_METADATA
{
    /* For all types of playback which uses mphttpagent, content_type will be CONTENT_TYPE_VOD.
     * All types of playbacks which uses mpliveagent, content_type will be CONTENT_TYPE_LINEAR.  */
    DRM_CONTENT_TYPE content_type;
    union {
        /* Below structure is used to expose the metadata associated to mphttpagent playbacks.
         * In future if we want to  expose any linear metadata, one more structure can be added here with required metadata. */
        MEDIAPLAYER_VOD_METADATA vod_md;
    }metadata;
} MEDIAPLAYER_METADATA;


typedef struct _MEDIAPLAYER_BUFFER_PROGRESS_METADATA
{
    uint32_t buffer_progress_percentage; /* Buffer Progress in Percentage */
} MEDIAPLAYER_BUFFER_PROGRESS_METADATA;

typedef struct _MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO
{
    ISO639 audio_language;
    AUDIO_COMPONENT_TYPE audio_type;
    ISO639 subtitle_language;
    SUBTITLE_INFO subtitle_info;
    char content_type[MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH];
} MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO;


/*! \brief Function pointer for the callback.
 *  \param payload - Contains event type, session handle, content type and
 *			event sepecifc Payload information.
*/
typedef void (*MEDIAPLAYER_CALLBACK_FUNC)(MEDIAPLAYER_CLIENT_HANDLE handle,
                                          MEDIAPLAYER_NOTIFY_PAYLOAD *payload);

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Method to register as client with media player
 *  \param[in] client_name Client name.
 *  \param[in] callback_fn Client call back function.
 *  \param[out] client_handle Pointer to store the handle.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERRegisterClient (_in_ char * client_name,
                                         _in_ MEDIAPLAYER_CALLBACK_FUNC  callback_fn,
                                         _out_ MEDIAPLAYER_CLIENT_HANDLE *client_handle);

/*! \brief Method to de register as client with media player
 *  \param[in] client_handle Handle to the client.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERDeRegisterClient (_in_ MEDIAPLAYER_CLIENT_HANDLE client_handle);


/*! \brief Method to get the available play context list.
 *         Each play conext referes to a playback instance.
 *		   The maximum supported context will be EPGE_MAX_NUMBER_OF_CONTEXTS.
 *  \param[out] context_info_list Pointer from the caller to get the list of available
 *				context specific information.
 *  \param[out] no_contexts No of available contexts.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERGetContextInfoList (_in_out_ MEDIAPLAYER_CONTEXT_INFO *context_info_list,
                                            _out_ USHORT *no_contexts);


/*! \brief Method to get provisioning data
 *  \param[in] provision request data to server.
 *  \param[in] provision request size.
 *  \param[out] provision response data from server.
 *  \param[in/out] provision response size.
 *  \retval OK On success.
 *  \retval ERROR On any other failure.
 */
STATUS ENGAPIMEDIAPLAYER_GetProvisioningData (
                        _in_ const uint8_t *provisioning_request_data,
                        _in_ uint32_t provisioning_request_length,
                        _out_  uint8_t *provisioning_response_data,
                        _in_out_ uint32_t    *provisioning_response_data_length);

#ifdef FEATURE_CMAF_2_0
/*! \brief Method to Request playback start
 *  \param[in] start_param Params for playback start request.
 *  \param[in] client_handle Unique client who is requesting.
 *  \param[out] session_handle Unique session handle for the playback start request.
 *  \param[out] request_state State of the request. Valid only if the return STATUS is OK.
 *  \retval OK On success.
 *  \retval ILLEGAL_FEATURE On play not allowed/supported.
 *  \retval STATUS_RESOURCE_UNAVAILABLE On resource unavailable for playing content.
 *  \retval ERROR On any other failure.
 */
STATUS  ENGAPIMEDIAPLAYERStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_ MEDIAPLAYER_CLIENT_HANDLE client_handle,
                                    _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state);
#else
/*! \brief Method to Request playback start
 *  \param[in] start_param Params for playback start request.
 *  \param[out] session_handle Unique session handle for the playback start request.
 *  \param[out] request_state State of the request. Valid only if the return STATUS is OK.
 *  \retval OK On success.
 *  \retval ILLEGAL_FEATURE On play not allowed/supported.
 *  \retval STATUS_RESOURCE_UNAVAILABLE On resource unavailable for playing content.
 *  \retval ERROR On any other failure.
 */
STATUS  ENGAPIMEDIAPLAYERStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state);
#endif

/*! \brief Method to Request playback stop.
 *         After play stop requested the session handle is not valid.
 *  \param[in] session_handle handle for the playback request.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERStopPlay (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle );

/*! \brief Method to set playback speed.
 *         No validation for the given speed value as the capability is dependent to target platform.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERSetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _in_ LONG speed,
                                   _out_ MEDIAPLAYER_REQUEST_STATUS *req_status );

/*! \brief Method to Set the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] origin Playback offset to set position.
 *  \param[in] position Position in milli seconds.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERSetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                      _in_ MEDIAPLAYER_OFFSET origin,
                                      _in_ LONG   position );

/*! \brief Method to get playback speed
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ LONG *speed );

/*! \brief Method to get the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] position to the play session whose play position needs to be retrieved
 *				position:actual position values since the beginning(in milliseconds)
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                      _out_ LONG   *position );

/*! \brief Method to get the available audio track of playback
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Pointer to Structure of AudioTrackList to get Available Audio Tracks
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamGetAudioTrackCount
 *             ENGAPIStreamGetAudioTrackDesc
 *             ENGAPIStreamGetActiveAudioTrack

 */
STATUS  ENGAPIMEDIAPLAYERGetAudioTrackList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list);

/*! \brief Method to enable metioned audio track.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Audio Track ID which needs to be enabled.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamSetActiveAudioTrack
 */
STATUS  ENGAPIMEDIAPLAYEREnableAudioTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT audio_track_id);

/*! \brief Method to enable metioned text track.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Text Track ID which needs to be enabled.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamSetActiveTextTrack
 */
STATUS  ENGAPIMEDIAPLAYEREnableTextTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT text_track_id);

/*! \brief Method to get the audio track information for given track id.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] Audio Track ID for which info required.
 *  \param[out] Audio Track info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamGetAudioTrackDesc
 */
STATUS  ENGAPIMEDIAPLAYERGetAudioTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track_info);

/*! \brief Method to get the count of audio tracks available for playback.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Audio Tracks count.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamGetAudioTrackCount
 */
STATUS  ENGAPIMEDIAPLAYERGetNumberOfAudioTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *audio_tracks_count);

STATUS  ENGAPIMEDIAPLAYERGetTextTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track_info);

STATUS  ENGAPIMEDIAPLAYERGetNumberOfTextTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *text_tracks_count);

/*! \brief Method to get the count of ad list available for playback.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Ad list count.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetAdListCount
 */
STATUS  ENGAPIMEDIAPLAYERGetAdListCount(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *ad_list_count);

/*! \brief Method to collect the ad_list.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Available list of Ads for the playback.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetAdList
 */
STATUS  ENGAPIMEDIAPLAYERGetAdList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_AD_LIST *ad_list);

/*! \brief Method to collect the player metadata like manifest type.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Available metadata for the playback. Currently returns manifest type .
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetMetadata
 */
STATUS  ENGAPIMEDIAPLAYERGetMetadata(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_METADATA *mp_metadata);

/*! \brief Method to get the content duration
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] duration Content duration in milliseconds
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetContentDuration (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                             _out_ ULONG   *duration );

/*! \brief Method to get the current decoding streaming content information
 *  \param[in] context_id Context id for which metadata is requested.
 *  \param[out] streaming_info Current Streaming content metadata.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetCurrentStreamingInfo (_in_ CONTEXT_ID context_id,
                                                  _out_ MEDIAPLAYER_STREAMING_INFO *streaming_info);

/*! \brief Method to stop current playback and catchup with live
*   param[in] session ahndle for current playback
*   param[out] conflict handle from middleware if any
*  \retval OK On success.
*  \retval ERROR On failure.
*/
STATUS  ENGAPIMEDIAPLAYERCatchUpWithLive(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,  _out_ XULONG * conflict_handle);

/*! \brief Method to cache mentioned audio & subtitle language.
 *  \param[in] session_handle for the playback request.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERSetLanguageInAdvance(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info);

/*! \brief Method to Update the active streaming handle with current streaming handle
*   param[in] context_id Context id for which metadata is requested.
*   param[in] currnet session handle to update
*  \retval OK On success.
*  \retval ERROR On failure.
*/
STATUS ENGAPIMEDIAPLAYERUpdateCurrentHandle(_in_ CONTEXT_ID context_id,_in_ MEDIAPLAYER_SESSION_HANDLE cur_session_handle);


/*! \brief Method to Get Secure Video Pipeline (SVP) enabled status from client config
 *  \param[out] true if secure_video_pipeline is enabled else false
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus(_out_ BOOLEAN  *secure_video_pipeline_status);

/*! \brief Method to Send PCM data
 *  \param[in] PCM data
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERPlayPcmData(_in_ PCM_DATA *pcmdata);

/*! \brief Method to stop sending PCM data
 *  \param[in] None
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERStopPcmPlay(void);


/*******************************************************************************
 *                          Public Function Within AppEngine                   *
 ******************************************************************************/

/*! \brief Method to init mediaplayer.
 *  \param[in] void.
 *  \retval void
 */
void MEDIAPLAYER_Init(void);

/*! \brief Method to notify the event happened at plug-in to mediaplayer.
 *  \param[in] streaming_info Streaming info.
 *  \retval TRUE If the event is consumed by media player.
 *  \retval FALSE Otherwise.
 */
BOOLEAN MEDIAPLAYER_Notify (_in_ MEDIAPLAYER_NOTIFY_PAYLOAD *stream_notify  );

/*! \brief Method to handle the event AP_EV_MISC_PCM_AUDIO_STOPPED
 *  \param[in] Payload
 */
void MEDIAPLAYER_HandlePcmAudioStopped(void* payload);

/*! \brief Method to handle the event AP_EV_MISC_PCM_AUDIO_PAUSED
 *  \param[in] Payload
 */
void MEDIAPLAYER_HandlePcmAudioPaused(void* payload);

/*! \brief Method to handle the event AP_EV_MISC_PCM_AUDIO_DATA_ACQUIRED
 *  \param[in] Payload
 */
void MEDIAPLAYER_ParsePcmData(void* payload);

/*! \brief Method to handle the event AP_EV_MISC_PCM_AUDIO_DATA_ACQUISITION_FAILED
 *  \param[in] Payload
 */
void MEDIAPLAYER_HandlePcmDataAcquisitionFailure(void* payload);

/*! \brief Method to handle the event AP_EV_MISC_PCM_AUDIO_PLAYING
 *  \param[in] Payload
 */
void MEDIAPLAYER_HandlePcmAudioPlaying(void* payload);

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS MEDIAPLAYER_GetCurrentContentId(_out_ UBYTE* content_id,_in_ USHORT max_length);
STATUS ENGAPIMEDIAPLAYERSetStreamingSessionObject(_in_ STREAMING_SESSION_INFO *streaming_session_info);
STATUS ENGAPIMEDIAPLAYERSetPlaybackFailureReason(
                                _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                _in_ const char *failure_reason);
#endif

/*! \brief Method to release the audio resources.
 *  \retval OK Audio resources successfully released.
 *  \retval NOT_OK error in releasing the audio resources.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
STATUS ENGAPIMEDIAPLAYERReleaseAudioResources(void);

/*! \brief Method to reacquire the audio resources.
 *  \retval OK Audio resources successfully reacquired.
 *  \retval NOT_OK error in reacquiring the audio resources.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
STATUS ENGAPIMEDIAPLAYERReacquireAudioResources(void);

/*! \brief Method to get audio resources release status
 *  is_released updated with release status
 *  \retval OK Audio resources status updated successfully.
 *  \retval NOT_OK error when invalid param passed.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
STATUS ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus(BOOLEAN *is_released);

/*! \brief Method to retrieve the Play status information
 *  \retval OK Information successfully retrieved.
 *  \retval NOT_OK error in retrieving the information.
*/
STATUS ENGAPIMEDIAPLAYERGetPlayStatusInfo  ( _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                        _out_ MEDIAPLAYER_PLAY_STATUS_INFO *plbk_status_info) ;

/*! \brief Method to retrieve the Buffer Progress Metadata
 *  \retval OK Information successfully retrieved.
 *  \retval NOT_OK error in retrieving the information.
*/
STATUS ENGAPIMEDIAPLAYERGetBufferProgressMetadata  ( _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *mp_buffer_progress_metadata);


#if 0
/*! \brief Method to Initialize payload taking session handle as input.
 *  \param[in] session handle
 *  \retval TRUE If the event is consumed by media player.
 *  \retval FALSE Otherwise.
 */
STATUS MEDIAPLAYER_InitNotifyPayloadHeader(_in_out_ MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl);
#endif

#endif /* _MEDIA_PLAYER_H_ */
