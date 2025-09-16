/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Purpose: defines XT-T048 API between XTV services and middleware

\*****************************************************************************/


#ifndef XT_T048_H
#define XT_T048_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"   /* common XTV types */

#include "tv_core.h"    /* provided by the middleware vendor - defines middleware specific data structures (all MW_... types) */

#include "xt_t448.h"   /* Separate set of functions to be shared with projects that don't have full XTV Services */

#include "xinit.h"   /* Separate set of functions for initailization. Separation is because we may want to use those functions on
                        platforms that don't have full XTV Services or 48 support. */
#include "xi64api.h"

#include "x48_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @addtogroup xtv_general_defs */
/* @{ */
/*****************************************************************************/

/* @} */


/*****************************************************************************/
/** @addtogroup x48_misc  */
/* @{ */
/* XTV STB platform definitions section */

/** @brief XTV STB platform information */
typedef struct XPLATFORM_INFO_
{
    /* TBD add platform type, name, chipset, ... ? */
    XBOOL is_video_HD_capable;   /*!< @brief Indicates whether platform is capable of tuning to and presenting HD video.  */
} XPLATFORM_INFO;
/* @} */

/*****************************************************************************/
/* XCONNECTION definitions section */
/** @addtogroup x48_connections  */
/* @{ */

/*****************************************************************************/
/* XRESOURCE definitions section */

/** @brief Type of resource; used for specifying sharing of resources. */
typedef XUCHAR  XRESOURCE_TYPE;

#define XRESOURCE_TYPE_UNSPECIFIED  (F_XRESOURCE_TYPE_NONE) /*!< @brief No resources to share. */
#define XRESOURCE_TYPE_TUNER        (F_XRESOURCE_TYPE_TUNER) /*!< @brief Share a tuner resource. */


/*****************************************************************************/
/* speed / offset tags definition section */

#define XMW_SPEED_TAG_DEFAULT (0xFFFFFFFF)      /*!< @brief Default tag for playback speed requests and notifications. */
#define XMW_OFFSET_TAG_DEFAULT (0xFFFFFFFF)     /*!< @brief Default tag for playback offset requests and notifications. */

#define MAX_DRM_LICENSE_LEN         MW_DRM_LICENSE_INFO_LEN         /*!< @brief Maximum length of DRM license blob. */
#define MAX_DRM_SUB_LICENSE_LEN     MW_DRM_SUB_LICENSE_INDEX_LEN    /*!< @brief Maximum length of DRM sub license index. */
#define CA_TO_DRM_ATTRIB_CONTENT_STREAMABLE            0x01
#define CA_TO_DRM_ATTRIB_CONTENT_SIDE_LOADABLE         0x02

#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define MAX_CONTENT_ID_LEN   (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)/* Content id length*/
#else
#define MAX_CONTENT_ID_LEN   (64)/* Content id length*/
#endif

#define MAX_ASSET_ID_LEN (256)
#define MAX_CONTENT_TYPE_LEN (10)


/** @brief DRM license xconnection extended information. */
typedef struct _drm_license_info_
{
     XUCHAR  *drm_license_blob;
     XULONG drm_license_blob_length;
     XUCHAR *drm_transcoding_license_blob;  /*This is used only during resume of transcoding of partially transcoded content on disk*/
     XULONG drm_transcoding_license_blob_length; /*Used to set the license of partially transcoded content*/
     XUCHAR *drm_sublicense_index;
     XULONG drm_sublicense_index_length;
     XULONG  expiration_time;
     XUSHORT  reserved[7];
}DRM_LICENSE_INFO;

/** @brief  xconnection stream extended information. */

typedef struct _stream_info
{
      XSTREAM_ENCODING_TYPE  encoding_type;
      XUCHAR                 lang[4];
      XUSHORT  reserved[4];
}XTVSTREAM_INFO;

typedef struct _current_stream_info
{
    XTVSTREAM_INFO *stream_info_array;
    XUCHAR      num_of_stream_info;
}CURRENT_STREAM_INFO;

typedef struct _current_transcode_stream_info
{
    XTVSTREAM_INFO *audio_stream_info_array;
    XUCHAR      num_of_audio_stream_info;
    XTVSTREAM_INFO *subtitle_stream_info_array;
    XUCHAR      num_of_subtitle_stream_info;
}CURRENT_TRANSCODE_STREAM_INFO;


typedef enum _transcode_info_type
{
    TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE = 0x00000001,
    TRANSCODE_INFO_TYPE_IS_RESUME           = 0x00000002,
    TRANSCODE_INFO_TYPE_RESUME_POSITION     = 0x00000004,
    TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO = 0x00000008,
    TRANSCODE_INFO_TYPE_DRM_LICENSE_INFO    = 0x00000010,
    TRANSCODE_INFO_TYPE_STREAM_INFO         = 0x00000020,
    TRANSCODE_INFO_TYPE_IS_APPEND           = 0x00000040

}TRANSCODE_INFO_TYPE;

typedef enum _xcon_content_type
{
    CONTENT_TYPE_RB, /* RB recording .Only RB and non SFRB */
    CONTENT_TYPE_EBR, /* Event based recording (can be SFRB or background )*/
    CONTENT_TYPE_TBR, /* Time based based recording */
    CONTENT_TYPE_MRDVR_EBR, /* Playback of event based recording from server */
    CONTENT_TYPE_MRDVR_TBR, /* Playback of time based recording from server */
    CONTENT_TYPE_PDL,       /* PDL Content */
    CONTENT_TYPE_LIVE,       /* Streaming of live content in IPC from MGW's tuner */
    CONTENT_TYPE_LAST
} XCON_CONTENT_TYPE;

typedef struct _transcode_info_
{
  XULONG trans_info_mask;                            /* ORed value of TRANSCODE_INFO_TYPE */
  XCON_CONTENT_TYPE content_type;   /* Soruce Content Type */
  XBOOL  is_resume;                                         /* Is Resuming an existing transcoding */
  XBOOL     is_append;
  XULONG   position;                                        /* Resuming position(in seconds) if is_resume flag is set. */
  union
  {
    MW_EVENT_REF   event_ref; /* DVB recorded Content*/
    XDATA          asset_id;  /* PDL Content */
  }content_info;                                     /* Source Content information */
  DRM_LICENSE_INFO     license_info;
  CURRENT_TRANSCODE_STREAM_INFO cur_transcode_stream_info;
}TRANSCODE_INFO;


typedef struct _record_info_
{
    XCON_CONTENT_TYPE recording_con_type;

    XBOOL   is_appended;

}RECORD_INFO;

typedef struct _playback_info_
{
    XCON_CONTENT_TYPE playback_content_type;
    XSTREAM_DEFINITION_TYPE  stream_video_type; /* Stream component definition type*/
    XBOOL  is_resume;
    XLONG  position;                            /* Resuming position(in seconds) if is_resume flag is set. */
}PLAYBACK_INFO;


#define MAX_TEXT_LENGTH 9
#define OFP_REGION_DATA_LENGTH 11


typedef struct _finger_print_info_
{
    XUCHAR ofp_active;
    XUCHAR region_data[OFP_REGION_DATA_LENGTH];
    XUCHAR text_length;
    XUCHAR text[MAX_TEXT_LENGTH]; /* first byte of text */

} FINGERPRINT_INFO;
typedef struct _parental_rating_info_
{
    XCHAR parental_rating;
    XLONG p_rating_time;
}PARENTALRATING_INFO;


typedef enum
{
    CLEAR,
    CA,
    DRM,
    ENC_UNKNOWN

}ENCRYPTION_SCHEME;

typedef struct _key_file_uri_
{
    XUCHAR  *uri;
    XUSHORT length;

}KEY_FILE_URI;

typedef struct _abr_vod_config_param_
{

    XUCHAR content_id[MAX_CONTENT_ID_LEN];
    HFECM_TYPE fcem;
    XULONG offer_id;
    ENCRYPTION_SCHEME flags;
    KEY_FILE_URI server_uri;
    PHYSICAL_CONTENT_ID physical_content_id;
    XULONG delivery_type;
    XLONG   initial_playback_position;
    XLONG   last_viewed_position;
    XUCHAR content_type[MAX_CONTENT_TYPE_LEN];
}ABR_VOD_CONFIG_PARAM;

typedef enum _program_info_type_
{
    PROGRAM_INFO_MULTIPLE_STREAM = 0x00000001,
    PROGRAM_INFO_CA_TO_DRM_ATTRIB = 0x00000002,
    PROGRAM_INFO_ENCRYPTION_TYPE = 0x00000003,
    PROGRAM_INFO_FUSION_VFILE_LOCATOR = 0x00000004,
}PROGRAM_INFO_TYPE;

typedef struct _PROGRAM_PROPERTY_INFO
{
    PROGRAM_INFO_TYPE   prog_info_type;
    union
    {
        CURRENT_STREAM_INFO multi_stream;   /* Subtitle yet to be defined */
        XULONG               ca_to_drm_attrib;      /* CA to DRM attributes. Ored Value of CA_TO_DRM_ATTRIB_xxxx */
        XCONTENT_ENCRYPTION_TYPE encryption_type;
        XUCHAR *fusion_vfile_locator; /*FUSION_PVR_PLAYBACK_SUPPORT */
    }prog_info;

}PROGRAM_PROPERTY_INFO;

typedef struct _abr_live_param
{
    XPOSITION_OFFSET    offset_type;
    XDURATION           offset_in_ms;
    XUCHAR              abrcontent_url[MAX_URI_LEN];
    HFECM_TYPE          fcem;
    PHYSICAL_CONTENT_ID physical_content_id;
    XUCHAR              content_type[MAX_CONTENT_TYPE_LEN];
} ABR_LIVE_PARAM;

typedef struct _ipc_info_
{
    XLONG   cm_con_id;
    XULONG  http_sesion_id;
    XCON_CONTENT_TYPE ipc_streaming_content_type;
} LIVESTREAMING_IPC_PARAM;

typedef enum XCONN_EVENT_RESULT_
{
    XCONN_EVENT_SIGNAL_LOSS = 0,/*!< @brief The xconnection signal loss.*/
    XCONN_EVENT_LAST
} XCONN_EVENT_RESULT;

typedef struct VIRTUAL_BOUNDARY_INFO_
{
    XULONG  start_position_in_ms;
    XULONG  end_position_in_ms;


} VIRTUAL_BOUNDARY_INFO;

typedef enum XCONN_SIGNAL_INFO_
{
    XCONN_SIGNAL_UNDEFINED = 0,
    XCONN_SIGNAL_LOSS,
    XCONN_SIGNAL_GAIN,
    XCONN_SIGNAL_LAST
} XCONN_SIGNAL_INFO;

typedef enum _decoder_type
{
    DECODER_TYPE_DEFAULT, /* default value for existing decoders */
    DECODER_TYPE_4K
} DECODER_TYPE;

typedef struct _decoder_type_info_
{
    DECODER_TYPE decoder_type;
    XLOCATOR src_locator;
} DECODER_TYPE_INFO;

typedef struct START_OFFSET_INFO_
{
    XLONG  start_offset;

} START_OFFSET_INFO;

typedef struct NONTS_PLAY_PARAM_INFO_
{
    XULONG content_type;    /* 1 - VOD 2-LINEAR Refer DRM_CONTENT_TYPE (apiplay.h)*/

} NONTS_PLAY_PARAM_INFO;


/** @brief Payload related to the xconnection extended information. */
typedef struct _xconn_ext_info_
{
    union
    {
        PLAYBACK_INFO playback;
        RECORD_INFO record;
        DECODER_TYPE_INFO decoder_type_info;
        DRM_LICENSE_INFO drm_info;
        TRANSCODE_INFO transcode;
        PROGRAM_PROPERTY_INFO   program;
        ABR_VOD_CONFIG_PARAM    abrvod_param;
        ABR_LIVE_PARAM  abr_live_param;
        LIVESTREAMING_IPC_PARAM ipc_param;
        XCONN_EVENT_RESULT  evt_result;
        FINGERPRINT_INFO    fingerprint_info;
        XBOOL abr_sm_enabled; /* ABR session management enabled status on abr content playbacks */
        PARENTALRATING_INFO parental_rating_info;
        VIRTUAL_BOUNDARY_INFO   boundary_info;
        XCONN_SIGNAL_INFO signal_info;
        START_OFFSET_INFO    start_offset_info; /* New RB file start offset after trimming.*/
        XBOOL growing_status; /* Used to denote whether the requested streaming content is growing one
                                 or non-growing one. In case of live streaming, growing_status will be 1
                                 In case of recorded content streaming, growing status will be 0
                                 In case of recording content streaming, initially growing status will be 1
                                 and will be changed to 0 once the recording is completed
                                 (i.e., when end boundary is set)*/
        NONTS_PLAY_PARAM_INFO  nonts_play_param;
    }INFO;

}XCONN_EXT_INFO;

/** @brief Type of the xconnection extended information. */
typedef enum XCONN_EXT_INFO_TYPE_
{
    PLAYBACK_EXT_INFO = 0,
    RECORD_EXT_INFO,
    DECODER_EXT_INFO,
    DRM_LICENSE_EXT_INFO,
    TRANSCODE_EXT_INFO,
    PROGRAM_EXT_INFO,
    ABR_VOD_CONFIG_INFO,
    ABR_LIVE_INFO,
    LIVESTREAMING_IPC_INFO,
    XCONN_EVENT_EXT_INFO,   /* Send this as the type for sending the signal loss status */
    ABR_SM_INFO,
    FINGER_PRINT_INFO,
    PARENTAL_RATING_INFO,
    SIGNAL_STATUS_INFO,
    PB_FILE_VIRTUAL_BOUNDARY_INFO,
    EXT_INFO_START_OFFSET_INFO,
    EXT_INFO_SPLIT_OCCURRED,
    EXT_INFO_GROWING_STATUS,
    NON_TS_PLAYBACK_INFO,
    EXT_INFO_LAST
} XCONN_EXT_INFO_TYPE;


/** @brief Structure that helps query information about playback. */
typedef struct _xpvr_ext_info_
{
    union
    {
        XBOOL abr_is_stop_requested; /* ABR session management enabled status on abr content playbacks */
    }INFO;

}XPVR_EXT_INFO;

/** @brief Type of the xconnection extended information. */
typedef enum XPVR_QUERY_INFO_TYPE_
{
    XPVR_QUERY_IS_STOP_REQUESTED,
    XPVR_QUERY_LAST
} XPVR_QUERY_INFO_TYPE;

/** @brief Type of the connection configuration. */
typedef enum XCONN_CONFIG_TYPE_
{
    E_XCONN_CONFIG_TYPE_UNDEF = 0,  /*!< @brief Dummy first value */
    E_XCONN_CONFIG_TYPE_PLAY, /*!< @brief Playback configuration */
    E_XCONN_CONFIG_TYPE_LAST /* dummy - last enum value */
} XCONN_CONFIG_TYPE;

/** @brief Payload related to the configuration type. */
typedef union XCONN_CONFIG_INFO_PARAM_ {
    /** @brief payload for #E_XCONN_CONFIG_TYPE_PLAY */
    struct config_play_param_ {
        XPOSITION_OFFSET position_offset; /*!< @brief What the position is relative to. */
        XDURATION position_milli;  /*!< @brief The playback position to start with, in milliseconds. */
        XLONG speed; /*!< @brief The playback speed to start with. The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed. */
    } config_play_param;
} XCONN_CONFIG_INFO_PARAM;

/** @brief Connection configuration info */
typedef struct XCONN_CONFIG_INFO_
{
    XCONN_CONFIG_TYPE config_type;  /*!< @brief Type of the connection configuration. */
    XCONNID conn_id; /*!< @brief #XCONNID to be configured */

    /* resource sharing data - for any config type */
    XRESOURCE_TYPE resource_to_share; /*!< @brief Bit mask of which type of resource to share.
                                           This parameter could be the source of the existing_connection,
                                           the destination of the existing_connection, or both of them. */
    XCONNECTION existing_connection; /*!< @brief Existing xconnection to share a resource with;
                                           for non-sharing == #XCONNECTION_INVALID. */
    XCONN_CONFIG_INFO_PARAM config_param; /*!< @brief Payload related to the configuration type. */
} XCONN_CONFIG_INFO;

/** @brief Enumeration listing why an xconnection was not configured. */
typedef enum XCONN_CONNECT_RESULT_
{
    XCONN_CONNECT_RESULT_OKAY = 0,               /*!< @brief No error */
    XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE = 1, /*!< @brief One or more devices was not available. */

    /* the following errors can be sent by the middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_ERROR_FILE_FAILED = 2,     /*!< @brief The file handling failed (e.g., file corrupted or file not found), when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_UNKNOWN = 3,         /*!< @brief An unknown error was encountered when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE = 4,   /*!< @brief No disk space to record.*/
    XCONN_CONNECT_RESULT_ERROR_CA = 5,              /*!< @brief CA error occurred. Specific message sent up through CA interface. */
    XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND  = 6,   /*!< @brief The TS is not available. */

    XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT = 7, /*START : Add during OTT */
    XCONN_CONNECT_RESULT_ERROR_HTTP_BAD_SYNTAX = 8,
    XCONN_CONNECT_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED = 9,
    XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED = 10,
    XCONN_CONNECT_RESULT_ERROR_CONTENT_NOT_FOUND = 11,
    XCONN_CONNECT_RESULT_ERROR_INVALID_URL = 12,
    XCONN_CONNECT_RESULT_ERROR_HTTP_OBJECT_REDIRECTED = 13,
    XCONN_CONNECT_RESULT_ERROR_HTTP_INTERNAL = 14,
    XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR = 15,
    XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN = 16,
    XCONN_CONNECT_RESULT_ERROR_CONNECTION_REFUSED = 17,
    XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN = 18,
    XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED = 19,
    XCONN_CONNECT_RESULT_ERROR_HTTP_CONTENT_GONE = 20,
    XCONN_CONNECT_RESULT_ERROR_UNSPECIFIED_IP_ERROR = 21,
    XCONN_CONNECT_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED = 22,
    XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED = 23,
    XCONN_CONNECT_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED = 24,
    XCONN_CONNECT_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE = 25,
    XCONN_CONNECT_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE = 26,
    XCONN_CONNECT_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE = 27, /*END : Add during OTT */

    XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED = 28, /*!< @brief MR-DVR Server reached maximum supported clients*/
    XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL = 29, /*!< @brief XCDecoderConfig -> Decoder config fails */

    XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL = 30,    /*!< @brief XCFrontendConfig -> Front end config fails */
    XCONN_CONNECT_RESULT_ERROR_FILEPRODUCER_CONFIG_FAIL = 31,/*!< @brief NwfSharedProdConfigIPMulticast -> Producer config fails */
    XCONN_CONNECT_RESULT_ERROR_DEMUX_INIT_FAIL = 32,         /*!< @brief XCInitDemux -> Demux route fails    */

    XCONN_CONNECT_RESULT_ERROR_PROGRAM_FAILED = 33, /*START : Add during side loading */
    XCONN_CONNECT_RESULT_ERROR_MDI_CORRUPTED = 34,
    XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 35,
    XCONN_CONNECT_RESULT_ERROR_DRM_NOT_ENTITLED = 36,
    XCONN_CONNECT_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED = 37,
    XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_EXPIRED = 38,
    XCONN_CONNECT_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED = 39,
    XCONN_CONNECT_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED = 40,
    XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED = 41,
    XCONN_CONNECT_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT = 42,
    XCONN_CONNECT_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED = 43,
    XCONN_CONNECT_RESULT_ERROR_DRM_CONCURRENCY_ERROR = 44,
    XCONN_CONNECT_RESULT_ERROR_DRM_ACCESS_DENIED = 45,
    XCONN_CONNECT_RESULT_ERROR_DRM_DOMAIN_RESTRICTED = 46,
    XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR = 47,
    XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 48,
    XCONN_CONNECT_RESULT_ERROR_DRM_SUBLICENSE_MISSING = 49,
    XCONN_CONNECT_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING = 50,
    XCONN_CONNECT_RESULT_ERROR_DRM_SECURE_DEVICE_ERROR = 51,
    XCONN_CONNECT_RESULT_ERROR_DRM_SDLL_LAUNCH_FAILED = 52,
    XCONN_CONNECT_RESULT_ERROR_DRM_SDLL_CREATE_FAILED = 53,
    XCONN_CONNECT_RESULT_ERROR_DRM_SDLL_SESSION_TIMEDOUT = 54, /*END : Add during side loading */
    XCONN_CONNECT_RESULT_ERROR_NETWORK = 55,         /*!<@brief error occured due to Network Jitter*/
    XCONN_CONNECT_RESULT_ERROR_WRITE_DELAY = 56,     /*!<@brief error occured due to delay while writing to socket*/

    XCONN_CONNECT_RESULT_WARNING = 80,                  /*!< @brief Beginning of warning section. Warning means the middleware continues to retry the action. */
    XCONN_CONNECT_RESULT_WARN_PENDING = 81,             /*!< @brief The required resources are currently used by a different xconnection, but the MW will keep trying to configure this xconnection.*/

    /* the following warnings can be sent by the middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_WARN_TUNE_FAILED = 82,         /*!< @brief The tuning action has failed.*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE = 83,   /*!< @brief Failed to find the service.*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED = 84,      /*!< @brief Failed to retrieve SDT information for this service.*/
    XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED = 85,      /*!< @brief Failed to retrieve PMT information for this program.*/
    XCONN_CONNECT_RESULT_WARN_STREAM_FAILED = 86,       /*!< @brief Failed to retrieve one of the essential streams.*/
    XCONN_CONNECT_RESULT_WARN_CA = 87,                  /*!< @brief A CA warning was received. */
    XCONN_CONNECT_RESULT_WARN_SYSTEM_SIGNAL_LOSS = 88,  /*!< @brief Signal was "stolen" by the system for other uses
                                                           (e.g., PIP acquisition in DIRECTV project). */

    XCONN_CONNECT_RESULT_WARN_SVL_FAILURE = 89,         /*!< @brief Failed to obtain SVL handle (OpenTV error).  */
    XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE = 90,   /*!< @brief Failed to obtain index for the service in the SVL (OpenTV error).*/
    XCONN_CONNECT_RESULT_WARN_REALIZE_FAILURE = 91,     /*!< @brief Failed to allocate resources for the connection. */
    XCONN_CONNECT_RESULT_WARN_UNEXPECTED_RUN = 92,      /*!< @brief Received unexpeceted stream was opened. */
    XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE = 93,        /*!< @brief Pluggable DTT tuner not connected (Viasat DTT)*/
    XCONN_CONNECT_RESULT_OKAY_CONFIGURED = 94           /*!< @brief XCONN configured notification */
} XCONN_CONNECT_RESULT;

/** @brief Enumeration listing why an attempt to run an xconnection was unsuccessful. */
typedef enum XCONN_RUN_RESULT_
{
    XCONN_RUN_RESULT_OKAY = 0,                      /*!< @brief No error. */
    XCONN_RUN_RESULT_ERROR_UNKNOWN = 1,             /*!< @brief An unknown error was encountered when attempted to run an xconnection.*/
    XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE = 2,       /*!< @brief Unable to run due to lack of disk space to record.*/
    XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED = 3,      /*!< @brief Failed to retrieve PMT information for this program.*/
    XCONN_RUN_RESULT_ERROR_STREAM_FAILED = 4,       /*!< @brief Failed to retrieve one of the essential streams.*/
    XCONN_RUN_RESULT_ERROR_CA = 5,                  /*!< @brief A CA error was received. Details sent through CA interface.*/
    XCONN_RUN_RESULT_ERROR_FILE_FAILED = 6,         /*!< @brief The file handling failed (e.g. record cannot start), when attempted to run an xconnection.*/

    XCONN_RUN_RESULT_ERROR_VOD_401_UNAUTHORIZED = 7, /*!< @brief VOD RTSP ERR 401 RTSP Setup not authorized. */
    XCONN_RUN_RESULT_ERROR_VOD_402_PAYMENT_REQUIRED = 8,  /*!< @brief VOD RTSP ERR 402. */
    XCONN_RUN_RESULT_ERROR_VOD_404_NOT_FOUND = 9,    /*!< @brief VOD RTSP ERR 404 content not found; therefore,there is nothing playable.This probably means that the primary asset (or the trailer) cannot be located. */
    XCONN_RUN_RESULT_ERROR_VOD_414_URI_TOO_LONG = 10,  /*!< @brief VOD RTSP ERR 414 (Requested URI too large)  In current implementation,this error code denotes any error with the Delivery-uri. */
    XCONN_RUN_RESULT_ERROR_VOD_451_INVALID_PARAMETER = 11, /*!< @brief VOD RTSP ERR 451 (Invalid parameter) e.g., invalid Client. */
    XCONN_RUN_RESULT_ERROR_VOD_453_NO_BANDWIDTH = 12,  /*!< @brief VOD RTSP ERR 453 Not enough bandwidth. */
    XCONN_RUN_RESULT_ERROR_VOD_457_INVALID_RANGE = 13,  /*!< @brief VOD RTSP ERR 457. */
    XCONN_RUN_RESULT_ERROR_VOD_462_DESTINATION_UNREACH = 14, /*!< @brief VOD RTSP ERR 462 Destination unreachable. */
    XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_CLIENT_ERROR = 15,  /*!< @brief Any other error returned by SRM. */
    XCONN_RUN_RESULT_ERROR_VOD_500_INTERNAL_SERVER_ERROR = 16, /*!< @brief VOD RTSP ERR 500. */
    XCONN_RUN_RESULT_ERROR_VOD_501_NOT_IMPLEMENTED = 17,  /*!< @brief VOD RTSP ERR 501. */
    XCONN_RUN_RESULT_ERROR_VOD_502_BAD_GATEWAY = 18,    /*!< @brief VOD RTSP ERR 502. */
    XCONN_RUN_RESULT_ERROR_VOD_503_SERVICE_UNAVAILABLE = 19,  /*!< @brief VOD RTSP ERR 503. */
    XCONN_RUN_RESULT_ERROR_VOD_504_GATEWAY_TIMEOUT = 20,  /*!< @brief VOD RTSP ERR 504. */
    XCONN_RUN_RESULT_ERROR_VOD_505_RTSP_VERSION_NOT_SUPPORT = 21, /*!< @brief VOD RTSP ERR 505. */
    XCONN_RUN_RESULT_ERROR_VOD_551_OPTION_NOT_SUPPORT = 22,  /*!< @brief VOD RTSP ERR 551. */
    XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_SERVER_ERROR = 23, /*!< @brief Any other VOD server error. */
    XCONN_RUN_RESULT_ERROR_VOD_2401_TICKET_EXPIRED = 24,  /*!< @brief VOD RTSP ERR 2401. The VOD playback session has reached the time limit defined by broadcaster. This is a warning that session teardown is imminent. However,the STB has sufficient time to teardown the session gracefully. If the STB doesnot do so, server shutdown will follow (Announce Event-Code 5403).*/
    XCONN_RUN_RESULT_ERROR_VOD_4400_ERROR_READING_CONTENT = 25, /*!< @brief VOD RTSP ERR 4400 Error Reading Content Data :the play out has stopped (from VOD server only). */
    XCONN_RUN_RESULT_ERROR_VOD_5200_RESOURCE_UNAVAILABLE = 26, /*!< @brief VOD RTSP ERR 5200 Server Resources Unavailable: the play out has stopped (from SRM server only). */
    XCONN_RUN_RESULT_ERROR_VOD_5402_CLIENT_TERMINATED = 27,  /*!< @brief VOD RTSP ERR 5402 Client Session Terminated: teardown has been initiated by the server, the session is closed (from SRM server only). */
    XCONN_RUN_RESULT_ERROR_VOD_5403_SERVER_SHUTDOWN = 28,   /*!< @brief VOD RTSP ERR 5403 Server Shutting Down: the play out has stopped, if from SRM server, the session is closed. If from VOD server, the client must issue a Teardown of the session. */
    XCONN_RUN_RESULT_ERROR_VOD_5502_INTERNAL_SERVER_ERROR = 29, /*!< @brief VOD RTSP ERR 5502 Internal Server error: the play out has stopped. The client must issue a Teardown of the session. (from either SRM server or VOD server). */
    XCONN_RUN_RESULT_ERROR_VOD_UNEXPECTED_ANNOUNCE_CODE = 30,   /*!< @brief An ANNOUNCE code was received that is different from those in this list. */
    XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_TIMEOUT = 31,   /*!< @brief The VOD Server has not responded in time to a GET PARAMETER (heartbeat) request. */
    XCONN_RUN_RESULT_ERROR_VOD_HEART_BEAT_ERROR = 32,  /*!< @brief The VOD Server has returned an error in response to a GET PARAMETER (heartbeat) request. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INVALID_REQUEST_SIGNATURE = 33,  /*!< @brief For VOD connection - invalid request signature. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED = 34,  /*!< @brief For VOD connection - purchase not validated. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_1 = 35, /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_2 = 36, /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_3 = 37,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_4 = 38,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_5 = 39,   /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_6 = 40,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_7 = 41,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_8 = 42,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_VOD_CA_INTERNAL_ERROR_9 = 43,   /*!< @brief For VOD connection - failure due to internal CA error. */
    XCONN_RUN_RESULT_ERROR_PLAYBACK_START_FAIL     = 44,   /*!< @brief XCFileProducerRun -> StartPlayback fails. */
    XCONN_RUN_RESULT_ERROR_START_RECORD_FAIL       = 45,   /*!< @briefXCFileConsumerCARun -> StartRecord fails. */

    XCONN_RUN_RESULT_ERROR_CONTENT_NOT_AUTHORISED = 46,     /*!< @brief Source content not authorized. */
    XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT = 47,/*!< @brief License template ID not present in ECM. */
    XCONN_RUN_RESULT_ERROR_FILE_READ_FAILED = 48,          /*!< @brief File system read error. */
    XCONN_RUN_RESULT_ERROR_FILE_WRITE_FAILED = 49,          /*!< @brief File system write error. */
    XCONN_RUN_RESULT_ERROR_CDI_DEVICE_ERROR = 50,                    /*!< @brief CDI device errorr. */
    XCONN_RUN_RESULT_ERROR_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 51,
    XCONN_RUN_RESULT_ERROR_DRM_NOT_ENTITLED = 52,
    XCONN_RUN_RESULT_ERROR_DRM_ENTITLEMENT_EXPIRED = 53,
    XCONN_RUN_RESULT_ERROR_DRM_IDENTITY_RENEWAL_FAILED = 54,
    XCONN_RUN_RESULT_ERROR_CA_DESCRAMBLING_NOT_ALLOWED = 55,
    XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_FAILED = 56,
    XCONN_RUN_RESULT_ERROR_DRM_SERVER_COMMUNICATION_TIMEDOUT = 57,
    XCONN_RUN_RESULT_ERROR_DRM_PLAYBACK_NOT_ALLOWED = 58,
    XCONN_RUN_RESULT_ERROR_DRM_CONCURRENCY_ERROR = 59,
    XCONN_RUN_RESULT_ERROR_DRM_ACCESS_DENIED = 60,
    XCONN_RUN_RESULT_ERROR_DRM_DOMAIN_RESTRICTED = 61,
    XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_ERROR = 62,
    XCONN_RUN_RESULT_ERROR_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 63,
    XCONN_RUN_RESULT_ERROR_DRM_SUBLICENSE_MISSING = 64,
    XCONN_RUN_RESULT_ERROR_DRM_LICENSE_TEMPLATE_MISSING = 65,  /*END : Add during side loading */
    XCONN_RUN_RESULT_ERROR_HTTP_NETWORK_DOWN = 66,
    XCONN_RUN_RESULT_WARNING=80,     /*!< @brief Beginning of warning section. Warning means the MW continues to retry the action. */
    XCONN_RUN_RESULT_WARN_CA  =  81, /*!< @brief A CA warning was received. */
    XCONN_RUN_RESULT_WARN_TUNE_FAILED  = 82,    /*!< @brief The tuning has been lost.*/
    XCONN_RUN_RESULT_WARN_TUNER_DEVICE = 83,    /*!< @brief Pluggable DTT tuner not connected (Viasat DTT)*/
    XCONN_RUN_RESULT_WARN_UNKNOWN_CAS = 84,            /*!< @brief Unknown CAS */

    XCONN_RUN_RESULT_OKAY_TO_RESUME = 100,      /*!< @brief The remux overflow has been fixed. XTV Shouldre-run the connection if MDI file have been closed. See XCONN_STOP_RESULT_WARN_NEED_RESET */

    XCONN_RUN_RESULT_EVENT_UNDERFLOW_RECOVERED =101, /*added during OTT ,corresponds to MS_ITEM_EVENT_UNDERFLOW_RECOVERED*/

    XCONN_RUN_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 102, /*!< @brief DRM license localisation issue*/
    XCONN_RUN_RESULT_WARN_DRM_NOT_ENTITLED = 103, /*!< @brief DRM license not valid*/
    XCONN_RUN_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED = 104, /*!< @brief DRM license expired*/
    XCONN_RUN_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED = 105, /*!< @brief DRM identity renewal was failed*/
    XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED = 106, /*!< @brief server not reachable*/
    XCONN_RUN_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT = 107, /*!< @brief DRM server timeout*/
    XCONN_RUN_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED = 108, /*!< @brief CA descrambling is not allowed by DRM*/
    XCONN_RUN_RESULT_WARN_DRM_PLAYBACK_NOT_ALLOWED = 109, /*!< @brief DRM playback not allowed */
    XCONN_RUN_RESULT_WARN_DRM_DOMAIN_RESTRICTED = 110,/*!< @brief DRM domain is not valid*/
    XCONN_RUN_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 111, /*!< @brief DRM license invalid encryption*/
    XCONN_RUN_RESULT_WARN_DRM_SUBLICENSE_MISSING = 112, /*!< @brief DRM Sub license is missing*/
    XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR = 113, /*!< @brief DRM license template issue*/
    XCONN_RUN_RESULT_WARN_DRM_ACCESS_DENIED = 114, /*!< @brief DRM access is not allowed*/
    XCONN_RUN_RESULT_WARN_DRM_CONCURRENCY_ERROR = 115, /*!< @brief DRM concurrency error*/
    XCONN_RUN_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING = 116, /*!< @brief DRM license template missing*/
    XCONN_RUN_RESULT_WARN_EVENT_UNDERFLOW = 117, /*!< @Buffer underflow happened during streaming on IPClient side*/
    XCONN_RUN_RESULT_WARN_DRM_SEC_DEVICE_ERROR = 118,   /*!< @brief DRM swecurity device error*/
    XCONN_RUN_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL = 119,          /*!< @brief DRM launch SDLL failed*/
    XCONN_RUN_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA = 120,       /*!< @brief DRM missing activation data*/
    XCONN_RUN_RESULT_WARN_DRM_NO_DEVICE_ERROR = 121            /*!< @brief DRM no device*/

} XCONN_RUN_RESULT;

/** @brief Enumeration listing why an attempt to stop an xconnection was unsuccessful. */
typedef enum XCONN_STOP_RESULT_
{
    XCONN_STOP_RESULT_OKAY = 0,                  /*!< @brief No error. Streaming has stopped as requested.*/
    XCONN_STOP_RESULT_ERROR_UNABLE_TO_STOP = 1,     /*!< @brief The request to stop streaming has failed.*/
    XCONN_STOP_RESULT_ERROR_UNKNOWN = 2,            /*!< @brief Streaming on an xconnection has fatally stopped due to an unknown reason. */
    XCONN_STOP_RESULT_ERROR_FILE_FAILED = 3,        /*!< @brief File System failed to work with this file (e.g. file corrupted)*/
    XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE = 4,      /*!< @brief Ran out of disk space while recording.*/
    XCONN_STOP_RESULT_ERROR_CA = 5,                 /*!< @brief A CA error has occurred. */

    XCONN_STOP_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT = 6, /*Errors related to IP(added during Viasat OTT)*/
    XCONN_STOP_RESULT_ERROR_HTTP_BAD_SYNTAX = 7,
    XCONN_STOP_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED = 8,
    XCONN_STOP_RESULT_ERROR_IP_CONNECT_REQ_FAILED = 9,
    XCONN_STOP_RESULT_ERROR_CONTENT_NOT_FOUND = 10,
    XCONN_STOP_RESULT_ERROR_INVALID_URL = 11,
    XCONN_STOP_RESULT_ERROR_HTTP_OBJECT_REDIRECTED = 12,
    XCONN_STOP_RESULT_ERROR_HTTP_INTERNAL = 13,
    XCONN_STOP_RESULT_HTTP_SERVER_ERROR = 14,
    XCONN_STOP_RESULT_ERROR_HTTP_NETWORK_DOWN = 15,
    XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED = 16,
    XCONN_STOP_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN = 17,
    XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED = 18,
    XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE = 19,
    XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR = 20,
    XCONN_STOP_RESULT_ERROR_PROTOCOL_NOT_SUPPORTED = 21,
    XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED = 22,
    XCONN_STOP_RESULT_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED = 23,
    XCONN_STOP_RESULT_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE = 24,
    XCONN_STOP_RESULT_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE = 25,
    XCONN_STOP_RESULT_ERROR_ABR_PMT_IS_NOT_AVAILABLE = 26, /*END-Errors related to IP(added during Viasat OTT)*/

    XCONN_STOP_RESULT_WARNING=80,                    /*!< @brief Beginning of warning section. A warning means that the MW continues to retry the action. */
    XCONN_STOP_RESULT_WARN_TUNE_FAILED = 81,         /*!< @brief The tuning action has failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_FAILED = 82,      /*!< @brief The attempt to configure to this service failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE = 83,   /*!< @brief Failed to find the service.*/
    XCONN_STOP_RESULT_WARN_PROGRAM_FAILED = 84,      /*!< @brief Failed to retrieve PMT information for this program.*/
    XCONN_STOP_RESULT_WARN_STREAM_FAILED = 85,       /*!< @brief Failed to retrieve one of the essential streams.*/
    XCONN_STOP_RESULT_WARN_UNKNOWN = 86,             /*!< @brief Streaming on an xconnection has stopped due to an unknown reason. Middleware will attempt to recover.*/
    XCONN_STOP_RESULT_WARN_CA = 87,                  /*!< @brief A CA warning was received. */
    XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS = 88,  /*!< @brief Signal was "stolen" by the system for other uses (e.g., PIP acquisition in
                                                    DirecTV project) */
    XCONN_STOP_RESULT_WARN_NEED_RESET = 89,          /*!< @brief Remux overflow. XTV should re-run connection after MDI file have been closed and MW has notified XCONN_RUN_RESULT_OKAY_TO_RESUME */
    XCONN_STOP_RESULT_WARN_PMT_CHANGE = 90,          /* !< @brief PMT update reason. XTV should re-run connection after MDI file have been closed and MW has notified XCONN_RUN_RESULT_OKAY_TO_RESUME */
    XCONN_STOP_RESULT_WARN_EVENT_UNDERFLOW = 91,     /* !< @brief Added during OTT :corresponds to MS_ITEM_EVENT_UNDERFLOW*/
    XCONN_STOP_RESULT_WARN_TUNER_DEVICE = 92,        /*!< @brief Pluggable DTT tuner not connected (Viasat DTT)*/
    XCONN_STOP_RESULT_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 93, /*!< @brief DRM license localisation issue*/
    XCONN_STOP_RESULT_WARN_DRM_NOT_ENTITLED = 94,                  /*!< @brief DRM license not valid*/
    XCONN_STOP_RESULT_WARN_DRM_ENTITLEMENT_EXPIRED = 95,           /*!< @brief DRM license expired*/
    XCONN_STOP_RESULT_WARN_DRM_IDENTITY_RENEWAL_FAILED = 96,       /*!< @brief DRM identity renewal was failed*/
    XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_FAILED = 97,   /*!< @brief server not reachable*/
    XCONN_STOP_RESULT_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT = 98, /*!< @brief DRM server timeout*/
    XCONN_STOP_RESULT_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED = 99,   /*!< @brief CA descrambling is not allowed by DRM*/
    XCONN_STOP_RESULT_WARN_DRM_PLAYBACK_NOT_ALLOWED = 100,         /*!< @brief DRM playback not allowed*/
    XCONN_STOP_RESULT_WARN_DRM_DOMAIN_RESTRICTED = 101,            /*!< @brief DRM domain is not valid*/
    XCONN_STOP_RESULT_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 102, /*!< @brief DRM license invalid encryption*/
    XCONN_STOP_RESULT_WARN_DRM_SUBLICENSE_MISSING = 103,       /*!< @brief DRM Sub license is missing*/
    XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_ERROR = 104,   /*!< @brief DRM license template issue*/
    XCONN_STOP_RESULT_WARN_DRM_ACCESS_DENIED = 105,            /*!< @brief DRM access is not allowed*/
    XCONN_STOP_RESULT_WARN_DRM_CONCURRENCY_ERROR = 106,        /*!< @brief DRM concurrency error*/
    XCONN_STOP_RESULT_WARN_DRM_LICENSE_TEMPLATE_MISSING = 107, /*!< @brief DRM license template missing*/
    XCONN_STOP_RESULT_WARN_DRM_SEC_DEVICE_ERROR = 108,         /*!< @brief DRM swecurity device error*/
    XCONN_STOP_RESULT_WARN_DRM_LAUNCH_SDLL_FAIL = 109,         /*!< @brief DRM launch SDLL failed*/
    XCONN_STOP_RESULT_WARN_DRM_MISSING_ACTIVATION_DATA = 110,  /*!< @brief DRM missing activation data*/
    XCONN_STOP_RESULT_WARN_DRM_NO_DEVICE_ERROR = 111           /*!< @brief DRM no device*/
} XCONN_STOP_RESULT;

/** @brief Enumeration listing why a request to free the xconnection resources failed. */
typedef enum XCONN_DISCONNECT_RESULT_
{
    XCONN_DISCONNECT_RESULT_OKAY = 0,           /*!< @brief The xconnection resources have been freed successfully.*/
    XCONN_DISCONNECT_RESULT_WARN_UNKNOWN = 1,   /*!< @brief The request to free the xconnection resources has failed.*/
    XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN = 2   /*!< @brief The request to free the xconnection resources has fatally failed.*/
} XCONN_DISCONNECT_RESULT;


typedef enum verifier_operation_crypto_key_type
{
    VERIFIER_OPERATION_CRYPTO_KEY_TYPE_INDEX,
    VERIFIER_OPERATION_CRYPTO_KEY_TYPE_SEED,
    VERIFIER_OPERATION_CRYPTO_KEY_TYPE_CLEAR
}VERIFIER_OPERATION_CRYPTO_TYPE;

typedef enum verifier_operation_type
{
    VERIFIER_OPERATION_TYPE_ENCRYPT,
    VERIFIER_OPERATION_TYPE_DECRYPT,
    VERIFIER_OPERATION_TYPE_HASH_CALC,
    VERIFIER_OPERATION_TYPE_MINI_ENCRYPT,
    VERIFIER_OPERATION_TYPE_MINI_DECRYPT
}VERIFIER_OPERATION_TYPE;

/*! \brief Key details for crypto operation(encrypt/decrypt) */
typedef struct verifier_operation_crypto_key_data
{
    VERIFIER_OPERATION_CRYPTO_TYPE key_type;
    XUCHAR key_length;
    XUCHAR *key_data;

}VERIFIER_OPERATION_CRYPTO_KEY_DATA;

typedef struct key_data_set
{
    XUCHAR key_length;
    XUCHAR *key_data;
}KEY_DATA_SET;

typedef struct key_seed_data_set
{
    XUCHAR seed_length;
    XUCHAR *seed_data;
    XUCHAR key_length;
    XUCHAR *key_data;
}KEY_SEED_DATA_SET;

typedef union {
    KEY_DATA_SET key_data_set;
    KEY_SEED_DATA_SET key_seed_data_set;
}KEY_SET;

/*! \brief Key details for crypto operation(encrypt/decrypt) */
typedef struct verifier_operation_crypto_appkey_key_data
{
    VERIFIER_OPERATION_CRYPTO_TYPE   key_type;
    KEY_SET                           key_set;
}VERIFIER_OPERATION_CRYPTO_APPKEY_KEY_DATA;

/** @brief The type of tag used by the MW for identifying the xconnection in the lower layers (e.g. MDI) */
typedef XCONNECTION XCONN_MW_TAG;


 /* @} */

/*****************************************************************************/
/** @addtogroup x48_locators  */
/* @{ */
/* XLOCATOR definitions section */

/* XLOCATOR types */

#define XLOCATOR_TYPE_UNSPECIFIED               (0x00)     /*!< @brief No type specified. */
#define XLOCATOR_TYPE_EVENT_DVB_SI              (0x10)     /*!< @brief DVB SI event locator. */
#define XLOCATOR_TYPE_EVENT_XSI                 (0x20)     /*!< @brief XSI event locator. */
#define XLOCATOR_TYPE_FILE                      (0x30)     /*!< @brief File locator. */
#define XLOCATOR_TYPE_DECODER                   (0x40)     /*!< @brief Decoder locator. */
#define XLOCATOR_TYPE_NULL                      (0x50)     /*!< @brief Null value locator. */
#define XLOCATOR_TYPE_IP_PROGRAM                (0x60)     /*!< @brief IP PROGRAM locator */
#define XLOCATOR_TYPE_IP_TV                     (0x70)     /*!< @brief IP TV event locator */
#define XLOCATOR_TYPE_CONTEXT                   (0x80)



/*****************************************************************************/
/* XFILE  definitions section */

/* File open modes - Read/Write are determined by how the file is to be used */

#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   (0x01)   /*!< @brief Open as a circular file in "truncate" mode. Old content will be replaced by new content. */
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     (0x02)   /*!< @brief Open as a circular file in "append" mode. New content will be appended to old content. */
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     (0x03)   /*!< @brief Open as a linear file in "truncate" mode. Old content will be replaced by new content. */
#define XFILE_OPEN_MODE_LINEAR_APPEND       (0x04)   /*!< @brief Open as a linear file in "append" mode. New content will be appended to old content. */
#define XFILE_OPEN_MODE_BDL       (0x05)   /*!< @brief Indicates BDL locator type. The file is actually NULL. */
/* @} */

/*****************************************************************************/
/** @addtogroup x48_sems  */
/* @{ */
/* XSEMS definitions section */

/** @brief XSEMS change type */
typedef enum XSEMS_CHANGE_
{
    XSEMS_CHANGE_UNDEF,     /*!< @brief undefined value */
    XSEMS_CHANGE_MOVED=0,   /*!< @brief The original event has moved to a different time in the SEMS. */
    XSEMS_CHANGE_REAPPEARED, /*!< @brief The original event has reappeared in the SEMS, after it was reported as cancelled.  */
    XSEMS_CHANGE_CANCELLED, /*!< @brief The original event has been cancelled and replaced with another event. This notification may include events that were postponed beyond the range of the schedule. */
    XSEMS_CHANGE_EVENT_INFO_AVAILABLE, /*!< @brief The information for that SEMS event has been acquired. */
    XSEMS_CHANGE_SERVICE_INFO_AVAILABLE, /*!< @brief The service-related information for that SEMS event has been acquired. */
    XSEMS_CHANGE_LAST     /*!< @brief Last value. */
} XSEMS_CHANGE;


/** @brief XSEMS monitoring type. A bit mask defining what needs to be monitored. */
typedef XULONG XSEMS_MONITOR_TYPE;

#define XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE  (0x01) /*!< @brief Requests to monitor changes to event schedule. */
#define XSEMS_MONITOR_TYPE_EVENT_INFO   (0x02) /*!< @brief Requests event information other than time and duration
                                            @note The flag can't be used together with the #XSEMS_MONITOR_TYPE_SERVICE_INFO flag*/
#define XSEMS_MONITOR_TYPE_SERVICE_INFO (0x04) /*!< @brief Requests the service related information.
                                            @note The flag can't be used together with the #XSEMS_MONITOR_TYPE_EVENT_INFO flag*/
#define XSEMS_MONITOR_TYPE_EVENT_REAPPEARED (0x08) /*!< @brief Request to notify when the previously disappeared event reappears in the
                                                    schedule. */


/** @brief XSEMS event time window */
typedef struct XSEMS_WINDOW_
{
    XTIME       start_time;     /*!< @brief Start time of the event in #XTIME format.  */
    XDURATION   duration;       /*!< @brief Duration of the event in milliseconds.    */
} XSEMS_WINDOW;


/** @brief XSEMS event info */
typedef struct XSEMS_EVENT_INFO_
{
    XLOCATOR_EVENT event_ref;      /*!< @brief The updated event locator of the monitored event. */
    XSEMS_WINDOW   schedule;       /*!< @brief The updated start time and duration of the monitored event. */
    XBOOL          is_cached_valid;    /*!< @brief Indicates whether the cached information is available. */
    MW_CACHED_PRIVATE_DATA      cached_info;        /*!< @brief Cached information of the monitored event. */
    XBOOL          is_extended_valid;   /*!< @brief Indicates whether the extended information is available .*/
    MW_EXTENDED_PRIVATE_DATA    extended_info;       /*!< @brief Extended information of the monitored event. */
} XSEMS_EVENT_INFO;

/* @} */

/*****************************************************************************/
/** @addtogroup x48_conn_event  */
/* @{ */
/* XCONN_EVENT_STATUS_ definitions section */

#define  XCONN_EVENT_CA_RECORD_NOT_ALLOWED  (0x01) /*!< @brief Set if the event should not be recorded according to CA information .*/
#define  XCONN_EVENT_RECORD_NOT_ALLOWED_WRONG_TIER_TABLE  (0x02) /*!< @brief Set if the event should not be recorded because
                                                                        of invalid tier table. */


/** @brief xconnection event status */
/* If this enum has changed please correct type2str.c file */
typedef enum XCONN_EVENT_STATUS_
{
    XCONN_EVENT_STATUS_NEW_EVENT= 0,        /*!< @brief A new event has been identified. */
    XCONN_EVENT_STATUS_ERROR_NO_INFO        /*!< @brief There was a problem getting schedule information. */
} XCONN_EVENT_STATUS;


/** @brief Event info */
/* struct MW_CACHED_PRIVATE_DATA is defined in tv_core.h*/
/* struct MW_EXTENDED_PRIVATE_DATA is defined in tv_core.h*/
/* @note This struct is used within the MW callback function. The pointers are expected to be valid only within the callback. */
typedef struct XCONN_EVENT_INFO_
{
    XTIME           start_time;       /*!< @brief Start time of the event in #XTIME format.  */
    XDURATION       duration;        /*!< @brief Duration of the event in milliseconds.    */
    XULONG          record_restrictions;  /*!< @brief Recording restrictions that apply to the event. Zero means no restrictions. Other possible value is #XCONN_EVENT_CA_RECORD_NOT_ALLOWED.  */
    MW_CACHED_PRIVATE_DATA   *cached /* \XRPC IN */;    /*!< @brief Cached information of the event.  */
    MW_EXTENDED_PRIVATE_DATA *extended /*\XRPC IN */;  /*!< @brief Extended information of the event.  */
} XCONN_EVENT_INFO;

/* @} */

/*****************************************************************************/
/** @addtogroup x48_alarm  */
/* @{ */
/* ALARM definitions section */

/** @brief Type definition of callback function to be called when the alarm is activated. {ASYNCH}
    @param[in] alarm_tag The tag identifying this specific alarm request. */
typedef void (MW_ALARM_CALLBACK) /* \XRPC_CB ASYNC */  (_in_ MW_ALARM_TAG alarm_tag);
/* @} */


/*****************************************************************************/
/** @addtogroup x48_led  */
/* @{ */
/* XLED definitions section */

/** @brief System LED identifiers */
typedef enum XLED_ID_
{
    XLED_ID_ALL=0,  /*!< @brief All of the box's LEDs */
    XLED_ID_DEMO, /*!< @brief All LEDs demo mode */
    XLED_ID_RECORD, /*!< @brief Recording LED */
    XLED_ID_PLAY, /*!< @brief Playback LED */
    XLED_ID_SPIN, /*!< @brief Spinning LED */

    /* more values TBD */
    XLED_ID_DISK_FULL, /*!< @brief Disk full LED */
    XLED_ID_CONFLICT, /*!< @brief Conflict occurred LED */

    XLED_TYPE_LAST /* dummy - last enum value */
} XLED_ID;

/** @brief LED operation modes */
typedef enum XLED_OP_MODE_
{
    E_XLED_OP_MODE_OFF=0, /*!< @brief LED is off */
    E_XLED_OP_MODE_ON, /*!< @brief LED is on */
    E_XLED_OP_MODE_FLASH, /*!< @brief LED is flashing */
    E_XLED_OP_MODE_ANIMATE, /*!< @brief LED is animated */

    /* TBD other LED operation modes */

    XLED_OP_MODE_LAST /* dummy - last enum value */
} XLED_OP_MODE;


/* speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_DEFAULT      1000  /*!< @brief Normal speed for the #E_XLED_OP_MODE_FLASH and #E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_PAUSE        0     /*!< @brief Pause speed for the #E_XLED_OP_MODE_FLASH and #E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_REVERSE_DEFAULT      (-1 * XLED_SPEED_DEFAULT)  /*!< @brief Rewind speed for the #E_XLED_OP_MODE_FLASH and #E_XLED_OP_MODE_ANIMATE modes */


/** @brief Extra parameters for the LED request */
typedef union XLED_REQUEST_DATA_ {
    XLONG   speed; /*!< @brief Data for #E_XLED_OP_MODE_FLASH and #E_XLED_OP_MODE_ANIMATE, relative to #XLED_SPEED_DEFAULT */
} XLED_REQUEST_DATA;

/** @brief LED request parameters */
typedef struct XLED_REQUEST_ {
    XLED_ID led_id;     /*!< @brief Identifier of the requested LED */
    XLED_OP_MODE    mode;   /*!< @brief Mode of operation requested for the LED */
    XLED_REQUEST_DATA request_data; /*!< @brief Extra parameters for the request */

} XLED_REQUEST;

 /* @} */

/*****************************************************************************/
/** @addtogroup x48_ca  */
/* @{ */
/* CA definitions section */

/** @brief CA request types */
typedef enum XMW_CA_REQUEST_TYPE_ {
    E_XMW_CA_REQUEST_TYPE_UNDEF = 0,   /*!< @brief Unspecifed type */
    E_XMW_CA_REQUEST_TYPE_CONVERSION,  /*!< @brief Request to check conversion */
    E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT,  /*!< @brief Request to close card slot */

    E_XMW_CA_REQUEST_TYPE_LAST

} XMW_CA_REQUEST_TYPE;


/** @brief Data for the CA request */
typedef union XMW_CA_REQ_INFO_ {
    XDATA   purchase_packets;    /*!< @brief Purchase packets (for #E_XMW_CA_REQUEST_TYPE_CONVERSION request) */
    XDATA   ca_record_handle;    /*!< @brief CA record handle (for #E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT request)  */
} XMW_CA_REQ_INFO;

/** @brief CA request parameters*/
typedef struct XMW_CA_REQUEST_INFO_ {
    XMW_CA_REQUEST_TYPE type;        /*!< @brief Type of request */
    XMW_CA_REQ_INFO ca_req_info;  /*!< @brief Data for the CA request */
} XMW_CA_REQUEST_INFO;


/** @brief Conversion query response types */
typedef enum XMW_CA_REQUEST_CONVERSION_RESPONSE_
{
    E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NONE = 0,         /*!< @brief Unspecifed response */

    E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_NOW,     /*!< @brief Content may be converted now. */
    E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_LATER,   /*!< @brief Content may not be converted now, but conversion may be possible at a later time. */
    E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NOT_POSSIBLE,     /*!< @brief Conversion of the content is not possible. */

    E_XMW_CA_REQUEST_CONVERSION_RESPONSE_LAST
}XMW_CA_REQUEST_CONVERSION_RESPONSE;

/** @brief Data for the CA request response */
typedef union XMW_CA_REQ_RESPONSE_ {
    XMW_CA_REQUEST_CONVERSION_RESPONSE  conversion_response;    /*!< @brief Indicates whether event is convertible (for #E_XMW_CA_REQUEST_TYPE_CONVERSION check) */
} XMW_CA_REQ_RESPONSE;

/** @brief CA request response parameter*/
typedef struct XMW_CA_REQUEST_RESPONSE_ {
    XMW_CA_REQUEST_TYPE type;           /*!< @brief Type of request */
    XSTATUS             request_status; /*!< @brief Return status of the request (#XSTATUS_OK if there are no errors) */
    XMW_CA_REQ_RESPONSE ca_req_resp;  /*!< @brief Data for the CA request response */
} XMW_CA_REQUEST_RESPONSE;
/* @} */

/*****************************************************************************/
/** @addtogroup x48_conmgr  */
/* @{ */
/* Connection manager definitions section */

/** @brief Limit on number of bytes used by string buffer for device paths */
#define XCONMGR_MAX_PATH         64
#define XCONMGR_MAX_USB_STR      127
#define XCONMGR_MAX_COLDPLUG_DEVICES 3  /*!< @brief Number of cold plug devices scanned */
#define XCONMGR_USB_ID_UNAVAILABLE   0x10000


/** @brief Device addition/removal event enumeration, self explanatory */
typedef enum XCONMGR_EVENT_ {
     XCONMGR_DEV_ADD = 1, /*!< Device plugged in */
     XCONMGR_DEV_REMOVE,  /*!< Device removed in */
     XCONMGR_DEV_ERROR    /*!< Internal error */
} XCONMGR_EVENT;

/** @brief Device descriptor bit field semantics */
typedef enum XCONMGR_DEV_DESC_FLAGS_ {
     XCONMGR_DEV_REMOVABLE     = 0x0001, /*!< Drive uses removable media */
     XCONMGR_DEV_MEDIA_HDD     = 0x0002, /*!< Drive is a hard-disk drive */
     XCONMGR_DEV_MEDIA_FLASH   = 0x0004, /*!< Drive uses flash media     */
     XCONMGR_DEV_MEDIA_OPTICAL = 0x0008, /*!< Drive uses optical media   */
     XCONMGR_DEV_LINK_USB      = 0x0010, /*!< Drive uses 'external' device USB link with host  */
     XCONMGR_DEV_LINK_ESATA    = 0x0020, /*!< Drive uses 'external' device ESATA link with host  */
     XCONMGR_DEV_INTERNAL      = 0x8000, /*!< Drive is internal to the host  */
     XCONMGR_DEV_TUNER           = 0x10000 /*!<Device is USB Tuner*/
} XCONMGR_DEV_DESC_FLAGS;

/** @brief Connection message Extra info type */
typedef enum _XCONMGR_EXINFO_TYPE  {
    XCONMGR_EXINFO_USB_DEV,
     XCONMGR_EXINFO_ESATA_DEV,
     XCONMGR_EXINFO_TUNER_DEV   /*For Viasat USB DTT*/
     /* XCONMGR_EXINFO_ATA - or something else later */
} XCONMGR_EXINFO_TYPE;

/** @brief Connection message Extra info for devices */
typedef struct XCONMGR_DEVICE_EXTRA_USB_ {
   XULONG vendorId;                            /*!< USB Vendor ID */
   XULONG productId;                           /*!< Product ID */
   XUCHAR productName [XCONMGR_MAX_USB_STR];   /*!< Product name, string */
   XUCHAR manufacturer [XCONMGR_MAX_USB_STR];  /*!< Manufacturer Name */
   XUCHAR serialNumber [XCONMGR_MAX_USB_STR];  /*!< Serialnumber */
} XCONMGR_DEVICE_EXTRA_USB;

/** @brief Connection message Extra info for ESATA devices */
typedef struct XCONMGR_DEVICE_EXTRA_ESATA_ {
    XUCHAR modelNumber [XCONMGR_MAX_USB_STR];     /*!< Product name, string */
    XUCHAR serialNumber [XCONMGR_MAX_USB_STR];    /*!< Serialnumber */

} XCONMGR_DEVICE_EXTRA_ESATA;

typedef struct XCONMGR_DEVICE_EXTRA_TUNER_ {      /**new**/
    XULONG tuner_id ;                             /*!< Tuner id*/
    XFRONTEND_TYPE  tuner_type ;                  /*!< Tuner type */
} XCONMGR_DEVICE_EXTRA_TUNER;

typedef union XCONMGR_DEVICE_EXTRA_ {
    XCONMGR_DEVICE_EXTRA_USB usb_dev;
    XCONMGR_DEVICE_EXTRA_ESATA esata_dev;
     XCONMGR_DEVICE_EXTRA_TUNER tuner;
} XCONMGR_DEVICE_EXTRA;


typedef struct XCONMGR_EXTRAINFO_ {
    XCONMGR_EXINFO_TYPE type; /*!< extra info type */
    XCONMGR_DEVICE_EXTRA info;
} XCONMGR_EXTRAINFO;



/** @brief Connection manager message */
typedef struct XCONMGR_MESSAGE_ {
     XCONMGR_EVENT event;     /*!< Plug/Unplug event */
     XUCHAR   sysfs_dev   [XCONMGR_MAX_PATH];      /*!< Sysfs path (direct from kernel) */
     XUCHAR   device_name [XCONMGR_MAX_PATH];      /*!< Device node path */
     XUCHAR   usb_port    [XCONMGR_MAX_USB_STR];   /*!< "bus-port.port.port" */
     XULONG   dev_desc;       /*!< Device Descriptor */
     XULONG   sect_size;      /*!< Sector size in bytes */
     XULONG   num_sect_hi;    /*!< Number of sectors (higher 32 bits) */
     XULONG   num_sect_lo;    /*!< Number of sectors (lower 32 bits) */
     XULONG   extra_len;      /*!< Length (in bytes) of extra information (parameter bucket) */
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
     XUCHAR   device_no;
#endif
     /*@dependent@*/ /*@null@*/
     XCONMGR_EXTRAINFO* extra_info/* \XRPC SIZECONST(20) */;      /*!< Extra information (a.k.a parameter bucket) */
} XCONMGR_MESSAGE;


typedef struct _XPLAYER_CONFIG_PARAM_
{
    XUCHAR content_id[MAX_CONTENT_ID_LEN];
    HFECM_TYPE hfcem;
    XULONG offer_id;
    XUSHORT drm_flags;
} XPLAYER_CONFIG_PARAM;

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
typedef struct _XDEV_DISCOVERY_PnP_DEVICE_INFO
{
    XCONMGR_EXINFO_TYPE bus_type;
    XCONMGR_EVENT action;
    XULONG  device_type;
    XUCHAR  device_no;
} XDEV_DISCOVERY_PnP_DEVICE_INFO;
#endif

/** @brief Enumeration listing the various types of Input Parameters for XMW_CONN_GrabScreen(). */
typedef enum _XMW_PARAM_TYPE_
{
    XMW_PARAM_TYPE_UNDEF = 0,         /*!< @brief Input Parameter type undefined */
    XMW_PARAM_TYPE_BASIC_INFO = 1,    /*!< @brief Input Parameter type basic (#XMW_PARAM_BASIC_INFO) */
    XMW_PARAM_TYPE_LAST_VALUE         /*!< @brief Input Parameter type last value */
}XMW_PARAM_TYPE;

/** @brief Enumeration listing the various Screenshot Encoding formats.  */
typedef enum _XMW_SCREENSHOT_ENCODING_TYPE_
{
    XMW_SCREENSHOT_ENCODING_TYPE_UNDEF = 0,         /*!< @brief Encoding type undefined */
    XMW_SCREENSHOT_ENCODING_TYPE_BMP = 1,           /*!< @brief Encoding type Microsoft Bit Map */
    XMW_SCREENSHOT_ENCODING_TYPE_LAST_VALUE         /*!< @brief Encoding type last value */
}XMW_SCREENSHOT_ENCODING_TYPE;

/** @brief Structure defining the Screenshot Resolution */
typedef struct _XMW_SCREENSHOT_RESOLUTION_
{
    XUSHORT width;                           /*!< @brief Screenshot width in pixels */
    XUSHORT height;                          /*!< @brief Screenshot height in pixels */
}XMW_SCREENSHOT_RESOLUTION;

/** @brief Structure defining the User Screenshot input parameters */
typedef struct _XMW_PARAM_BASIC_INFO_
{
    XMW_SCREENSHOT_ENCODING_TYPE encoding_type;  /*!< @brief Screenshot encoding format */
    XMW_SCREENSHOT_RESOLUTION resolution;        /*!< @brief Screenshot resoulution */
}XMW_PARAM_BASIC_INFO;

/** @brief Structure defining the input parameters for XMW_CONN_GrabScreen() */
typedef struct _XMW_SCREENSHOT_PARAM_
{
    XMW_PARAM_TYPE param_type;            /*!< @brief Parameter type */
    /** @brief Input parameters */
    union {
        XMW_PARAM_BASIC_INFO *basic_info; /*!< @brief Basic parameter */
    }param;
}XMW_SCREENSHOT_PARAM;


typedef enum XMW_AD_SUBSTITUTION_STATUS_ {
    E_XMW_AD_SUBSTITUTION_STATUS_UNDEF = 0,   /*!< @brief Unspecifed type */
    E_XMW_LIVE_TO_SUBSTITION_TRANSITION,      /*!< @brief Live to substitution transition */
    E_XMW_SUBSTITION_TO_LIVE_TRANSITION,      /*!< @brief substitution to Live transition */
    E_XMW_AD_SUBSTITUTION_STATUS_LAST

} XMW_AD_SUBSTITUTION_STATUS;

/* @} */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*********************************************************************/
/* general functions section */

/** @addtogroup x48_init_deprecated  */
/* @{ */
                                                                                                              /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Called by the MW to initialize the XTV services.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    It is expected that the middleware will call this function before starting the application
    task.
    It is to be replaced by X48_XTVServicesMWEnterRunStage() with stage #E_XMW_RUN_STAGE_MW_READY.
    @Called_By Middleware
*/
XSTATUS X48_XTVServicesMWInit(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to initiate XTV shutdown.
    @param[in] reserved Reserved for future use.
    @return void
    @see XMW_XTVServicesMWShutdownComplete()

    XTV shutdown is an asynchronous process. When that process ends,
    XTV Services will call XMW_XTVServicesMWShutdownComplete().
    It is to be replaced by X48_XTVServicesMWEnterRunStage() with stage #E_XMW_RUN_STAGE_SHUTDOWN.

    @Called_By Middleware
*/
void X48_XTVServicesMWShutdown(_in_ void *reserved);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify MW that XTV Shutdown is complete.
    @param[in] reserved Reserved for future use
    @return void
    @see X48_XTVServicesMWShutdown()

    It is to be replaced by XMW_XTVServicesRunStageComplete() with stage #E_XMW_RUN_STAGE_SHUTDOWN.
    @Called_By XTV PVR Services
*/
void XMW_XTVServicesMWShutdownComplete(_in_ void *reserved);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Called by the MW to notify that all
    the initialization process required to be able to record has finished.
    @return void

    This function may be called only after function X48_XTVServicesMWInit() has been called.
    It is to be replaced by X48_XTVServicesMWEnterRunStage() with stage #E_XMW_RUN_STAGE_RECORD_PERMITTED.
    @Called_By Middleware
*/
void X48_Notify_Record_Permitted (void);
/*===========================================================================*/

/* @} */

/** @addtogroup x48_misc  */
/* @{ */

/*===========================================================================*/
/** @brief Called by the MW to notify that a new application is starting.
    @param[in] pMW_appl_desc  Application unique identifier
    @return void

    @note This callback should be called BEFORE the application makes any calls to XTV services.
    @Called_By Middleware
*/
void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc            /* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify that a new application has stopped.
    @param[in] pMW_appl_desc  Application unique identifier
    @return void

    @note This callback should be called AFTER the application made its last call to XTV services.
    @Called_By Middleware
*/
void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc            /* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets info about the STB capabilities.
    @param[out] pPlatform_info  Pointer to the returned platform info
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info);
/*===========================================================================*/
                                                                                             /* \XRPC_ON */
/*===========================================================================*/
/** @brief Prints an ANSI standard C null-terminated string to the standard output stream.
    @param[in] string  The string to be printed  {SIZENULL SIZECONST(256)}
    @return void

    The standard output stream depends on STB configuration (e.g. one of its serial ports).
    @Called_By XTV PVR Services
*/
void XMW_Printf (_in_ XUCHAR*   string                                          /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Starts a warm boot sequence of the STB.
    @return void

    @Called_By XTV PVR Services
*/
void XMW_WarmBoot(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates virtual PMT from a given broadcast-type PMT.
    @param[in] pOriginal_pmt  Pointer to the broadcast-type PMT
    @param[in,out] pVirtual_pmt  Pointer to the created virtual PMT
        The length field of the #XDATA* parameter that is passed is the maximum buffer size allocated by the caller.
        The middleware passes back the actual length of the buffer used for the virtual PMT.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt  /* \XRPC IN */ , _in_out_ XDATA *pVirtual_pmt  /* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Activate idle tuning mode,i.e., tuner will tune to a certain service when idle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ActivateIdleTuningMode (void);
/*===========================================================================*/


/* @} */

/*****************************************************************************/
/* SETUP functions section */
/** @addtogroup x48_setup  */
/* @{ */

/*===========================================================================*/
/** @brief Sets the preferred audio languages.
    @param[in,out] pLangs  The preferred languages
        The length field of the #XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_GetFavoriteAudioLangs()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(_in_out_ XDATA* pLangs                      /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred audio languages.
    @param[in,out] pLangs  The preferred languages
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_SetFavoriteAudioLangs()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(_in_out_ XDATA *pLangs                       /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the preferred subtitle languages.
    @param[in,out] pLangs  The preferred languages
        The length field of the #XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_GetFavoriteSubtitleLangs()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(_in_out_ XDATA* pLangs                   /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred subtitle languages.
    @param[in,out] pLangs  The preferred languages
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_SetFavoriteSubtitleLangs()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(_in_out_ XDATA *pLangs                  /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the closed captions on/off.
    @param[in] on   If XTRUE then turn on, otherwise turn off
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_GetClosedCaptions()

    Closed-caption subtitles are subtitles that contain more detailed information
    than is available in regular subtitles. For example, the closed captions display
    which sound effects are in use. This function turns the closed captions on or off.
    @note Closed-caption subtitles that are available in any of the preferred subtitle
    languages take priority over regular subtitles.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_SetClosedCaptions(_in_ XBOOL on);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the closed captions setting.
    @param[out] pOn   The closed captions setting
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_SetClosedCaptions()

    Closed-caption subtitles are subtitles that contain more detailed information
    than is available in regular subtitles. For example, the closed captions display
    which sound effects are in use. This function turns the closed captions on or off.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_GetClosedCaptions(_out_ XBOOL *pOn                               /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the redundant subtitles to Show or Hide.
    @param[in] show   If XTRUE then turn on, otherwise turn off
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_GetShowRedundantSubtitle()

    @note Redundant subtitles are subtitles that are in the same language as the audio.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(_in_ XBOOL show);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the redundant subtitles setting.
    @param[out] pShow  the redundant subtitles setting
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_SetShowRedundantSubtitle()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(_out_ XBOOL *pShow                     /* \XRPC OUT */ );
/*===========================================================================*/
/*\XRPC_OFF*/
/*===========================================================================*/
/** @brief set the supported languages, for the UI in the STB.
    @param[in,out] pLangs  The UI supported languages, in the MW-specific format.
        The length field of the #XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_GetLangsInfo()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_SetLangsInfo(_in_out_ XUCHAR* pLangs /* \XRPC IN OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the supported languages for the UI in the STB.
    @param[in,out] pLangs  The UI supported languages, in the MW specific format, as set in the MW.
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_SETUP_SetLangsInfo()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SETUP_GetLangsInfo(_in_out_ XUCHAR* pLangs /* \XRPC IN OUT */);
/*===========================================================================*/

/* @} */
/* \XRPC_ON */

/*****************************************************************************/
/* XCONNECTION functions section */
/** @addtogroup x48_connections  */
/* @{ */

/*===========================================================================*/
/** @brief Prepares an xconnection for streaming by configuring the source to its destination.
    @param[in] conn_id  ID of the connection to be configured
    @param[in] src_cfg  Source of the connection
    @param[in] dest_cfg  Destination of the connection
    @param[out] pNew_connection  Unique handle that identifies this configuration
    @param[in] existing_connection  Existing xconnection to share a resource    with;
        for non-sharing == #XCONNECTION_INVALID
    @param[in] resource_to_share  bit mask of which type of resource to share. This
        parameter could be the source of the existing_connection, the destination
        of the existing_connection, or both of them.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow.
    @return #XSTATUS_IN_USE If the required resources are in use.
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Connected(), XMW_CONN_FreeConn(), XMW_CONN_IsPending(),
          XMW_CONN_ConfigConn()


    This function is used to configure the source and destination of a connection. It returns
    an xconnection so that when a notification is received, XTV PVR Services is able to associate the notification
    with its corresponding configuration request.\n
    If a resource-sharing request cannot be fulfilled (e.g., when requesting to share the tuner for a transport stream
    which is different from the transport stream of the existing_connection), this function will return #XSTATUS_ERROR.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_Configure (_in_ XCONNID       conn_id,
                             _in_ const XLOCATOR      *src_cfg                     /* \XRPC IN */ ,
                             _in_ const XLOCATOR      *dest_cfg                    /* \XRPC IN */ ,
                             _out_ XCONNECTION   *pNew_connection                  /* \XRPC OUT */ ,
                             _in_ XCONNECTION   existing_connection,
                             _in_ XRESOURCE_TYPE resource_to_share);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Prepares an xconnection for streaming by configuring the source to its destination.
    @param[in] src_cfg  Source of the connection
    @param[in] dest_cfg  Destination of the connection
    @param[in] pConfig_info  Information related to the configuration request.
    @param[out] pNew_connection  Unique handle that identifies this configuration
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow.
    @return #XSTATUS_IN_USE If the required resources are in use.
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Connected(), XMW_CONN_FreeConn(), XMW_CONN_IsPending(), XMW_CONN_Configure()

    This function is used to configure the source and destination of a connection. It returns
    an xconnection so that when a notification is received, XTV PVR Services is able to associate the notification
    with its corresponding configuration request.\n
    If a resource-sharing request cannot be fulfilled (e.g., when requesting to share the tuner for a transport stream
    which is different from the transport stream of the existing_connection), this function will return #XSTATUS_ERROR.
    @note This function is intended to replace XMW_CONN_Configure() function, adding startup parameters to be used
    in systems where such additional parameters are required.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_ConfigConn (_in_ const XLOCATOR *src_cfg/* \XRPC IN */,
                            _in_ const XLOCATOR *dest_cfg/* \XRPC IN */,
                            _in_ XCONN_CONFIG_INFO *pConfig_info/* \XRPC IN */,
                            _out_ XCONNECTION *pNew_connection/* \XRPC OUT */);
/*===========================================================================*/
 /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Checks to see if it is possible to build a connection using the given #XCONNID.
    @param[in] conn_id  ID of the connection to be checked
    @param[out] pPossible  XTRUE if the connection is possible, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_Id_Possible (_in_ XCONNID   conn_id,
                              _out_ XBOOL     *pPossible                            /* \XRPC OUT*/ );
/*===========================================================================*/
                                                                                                               /* \XRPC_ON */
/*===========================================================================*/
/** @brief Gets the #XCONNID that is used by this connection.
    @param[in] connection  connection
    @param[out] pConn_id   #XCONNID that is configured in this connection
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note This function is used by the application to determine which of the #XCONNID types are possible in the STB.
    This function is used primarily to determine whether the STB supports XTV altogether, and if so, if it supports one or
    two tuners.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetConnID (_in_ XCONNECTION   connection,
                            _out_ XCONNID       *pConn_id                          /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Activates a configured connection.
    @param[in] connection  Connection to be activated
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Running(), XMW_CONN_IsRunning(), XMW_CONN_Stop()

    @note For playback, the default behavior is that streaming will begin at the beginning of the file and at the normal speed (see XMW_CONN_SetSpeed()).
    If a specific position is desired other than the beginning of the file, the XMW_CONN_SetPosition() function should be called.
    Similarly, if a speed is desired that is not the normal speed, the XMW_CONN_SetSpeed() function should be called. In order
    to avoid glitches, it is recommended that XMW_CONN_SetSpeed() and XMW_CONN_SetPosition() be called prior to calling XMW_CONN_Run().

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_Run (_in_ XCONNECTION connection);
/*===========================================================================*/
                                                                                                                            /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Checks if a connection is currently active.
    @param[in] connection  Connection to be checked
    @param[out] pRunning   XTRUE if the connection is active, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Running(), XMW_CONN_Run()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_IsRunning (_in_ XCONNECTION   connection,
                            _out_ XBOOL         *pRunning                         /* \XRPC OUT */ );
/*===========================================================================*/
                                                                                                                            /* \XRPC_ON */
/*===========================================================================*/
/** @brief Stops streaming on connection (but does not free its resources).
    @param[in] connection  Connection to be stopped
    @param[in] stop_mode   How to stop the connection
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Stopped(), XMW_CONN_Run()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_Stop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stops streaming on connection (but does not free its resources).
    @param[in] connection  Connection to be stopped
    @param[in] stop_mode   How to stop the connection
    @param[in] stop_reason   reason why it is stopped
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Stopped(), XMW_CONN_Run()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_StopEx (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode,
                       _in_ XULONG     stop_reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stops sends error to MS through xconnection(but does not free its resources).
    @param[in] connection  Connection to be stopped
    @param[in] stop_mode   How to stop the connection
    @param[in] stop_reason   reason why it is stopped
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Stopped(), XMW_CONN_Run()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_SetXconError (_in_ XCONNECTION xconnection, _in_ XULONG error_code);

/*===========================================================================*/



/*===========================================================================*/
/** @brief Releases the connection (and its resources).
    @param[in] connection  Connection to be freed
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see X48_CONN_Notify_Disconnected(), XMW_CONN_Configure(), XMW_CONN_ConfigConn()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_FreeConn (_in_ XCONNECTION    connection);
/*===========================================================================*/
                                                                                                                   /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Checks if a connection is pending.
    @param[in] connection  Connection to check
    @param[in] pPending  XTRUE if the connection is pending, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_Configure(), XMW_CONN_ConfigConn()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_IsPending (_in_ XCONNECTION   connection,
                            _in_ XBOOL         *pPending                            /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the audio languages available on this connection.
    @param[in] connection  Connection for which to get audio languages
    @param[in,out] pLangs  The available languages
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetAvailableSubtitleLangs(), XMW_CONN_GetAvailableClosedCaptionLangs(),
      XMW_CONN_QueryStreamComponent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetAvailableAudioLangs(_in_ XCONNECTION   connection,
                                         _in_out_ XDATA         *pLangs            /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the subtitle languages available on this connection.
    @param[in] connection  Connection for which to get subtitle languages
    @param[in,out] pLangs  The available languages
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS Value if an error occurred.
    @see XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableClosedCaptionLangs(),
      XMW_CONN_QueryStreamComponent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(_in_ XCONNECTION   connection,
                                           _in_out_ XDATA         *pLangs         /* \XRPC IN OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief get the closed caption languages available on this connection.
    @param[in] connection  Connection for which to get available languages
    @param[in,out] pLangs   The available languages
        The length field of the #XDATA* parameter that is passed is the maximum available space for data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableSubtitleLangs(),
      XMW_CONN_QueryStreamComponent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(_in_ XCONNECTION connection,
                                                _in_out_ XDATA       *pLangs      /* \XRPC IN OUT */ );
/*===========================================================================*/
                                                                                                                   /* \XRPC_ON */
/*===========================================================================*/
/** @brief Checks if a stream component of a given reference is currently running on the xconnection, and
        gets MW information about the running component.
    @param[in] connection  The connection for which to query streams
    @param[in] component_ref  Reference to queried stream
    @param[out] pIs_running  XTRUE if such a component is currently running in the stream, XFALSE if not
    @param[out] pComponent_data  Component-specific data
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableSubtitleLangs(),
      XMW_CONN_GetAvailableClosedCaptionLangs(), XMW_CONN_GetStreamComponentInfo()

    Currently running means: in case the connection is
    actually running - the stream is actually running, in case the connection is not currently running, this stream
    will be running after the call to XMW_CONN_Run().
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_QueryStreamComponent (_in_ XCONNECTION                 connection,
                                        _in_ const MW_STREAM_COMPONENT_REF  *component_ref       /* \XRPC IN */ ,
                                        _out_ XBOOL                     *pIs_running             /* \XRPC OUT */ ,
                                        _out_ MW_STREAM_COMPONENT_DATA  *pComponent_data         /* \XRPC OUT */ );
/*===========================================================================*/
                                                                                           /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Gets MW connection specific information.
    @param[in] connection  Connection to get information for
    @param[out] pMw_xconn_info  MW connection specific information
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetStreamInfo()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetMWInfo (_in_ XCONNECTION        connection,
                            _out_ MW_XCONN_INFO *pMw_xconn_info                               /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets xconnection from the identifying MW tag.
    @param[in] tag  MW tag identifying the connection
    @param[out] pConnection   The xconnection matching the tag
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetTag()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG tag,
                            _out_ XCONNECTION   *pConnection                                  /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the identifying MW tag from the xconnection.
    @param[in] connection  The xconnection for which the MW tag is needed
    @param[out] pTag   MW tag identifying the connection
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetFromTag()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetTag (_in_ XCONNECTION connection,
                            _out_ XCONN_MW_TAG  *pTag                                        /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Recommends whether the MW may stop streaming on the connection for MW actions.
    @param[in] connection  The connection
    @param[in] is_stop_allowed  XTRUE if connection may be stopped, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    This function is used for supporting cases where a middleware action requires stopping a
    recording that was not specifically requested by the user. For example, in Sky+, the system
    is required to postpone switching to new downloaded software until all scheduled recordings
    have finished (i.e., non-Review Buffer recordings). This function recommends to the middleware
    whether a current connection may be stopped for middleware actions or not.
    In general, XTV PVR Services calls this function whenever a new recording begins. It may
    also call this function when the recording is in progress. The middleware is recommended
    not to stop a recording unless XTV PVR Services has called XMW_CONN_AllowMWStop() for this xconnection.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_AllowMWStop (_in_ XCONNECTION      connection,
                              _in_ XBOOL                is_stop_allowed);
/*===========================================================================*/


/*****************************************************************************/
/* PVR functions section */


/*===========================================================================*/
/** @brief Sets the streaming position for the connection.
    @param[in] connection  The connection for which the streaming position is to be set
    @param[in] from_where  What the position is relative to
    @param[in] position_milli  The position to set, in milliseconds
    @param[in] request_tag  A tag identifying the request, to be used when returning the response in a notification
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS if a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetPosition(), X48_CONN_Notify_Position(), \ref time_offsets_file

    The change is asynchronous; the actual position that is set will be in the response notification.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_SetPosition(_in_ XCONNECTION       connection,
                             _in_ XPOSITION_OFFSET  from_where,
                             _in_ XDURATION         position_milli,
                             _in_ XULONG            request_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the streaming position for this connection.
    @param[in] connection  Connection
    @param[in] request_tag  Tag identifying the request, to be used when returning the response in a notification
    @param[out] pPosition_milli  Current position relative to the BOF, in milliseconds.
         Zero if status == #XSTATUS_ASYNCHRONOUS
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS if a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_SetPosition(), XMW_CONN_GetDuration(), X48_CONN_Notify_Position(), \ref time_offsets_file

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetPosition(_in_ XCONNECTION       connection,
                             _in_ XULONG            request_tag,
                             _out_ XDURATION        *pPosition_milli                         /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/

/*!<
  \Description: get the streaming position on this connection. This is same as XMW_CONN_GetPosition() Except offset_type
  \Parameters:
      \- connection : connection
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
     \- offset_type: offset type from where position is required.
      \- position_milli : current position relative to the offset type requested in milliseconds.
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

    XSTATUS XMW_CONN_GetPositionEx(XCONNECTION xconnection,
                                                XULONG request_tag,
                                                XPOSITION_OFFSET offset_type,
                                                XDURATION *position_milli);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the streaming speed for this connection.
    @param[in] connection  Connection
    @param[in] speed  Speed to set
    @param[in] request_tag  Tag identifying the request; to be used when returning the response in a notification
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS if a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetSpeed(), X48_CONN_Notify_Speed(), XMW_CONN_IsSpeedSupported()

    The change is asynchronous; the actual speed that is set will be in the response notification.
    The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_SetSpeed(_in_ XCONNECTION  connection,
                          _in_ XLONG        speed,
                          _in_ XULONG       request_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the streaming speed for this connection.
    @param[in] connection  Connection
    @param[in] request_tag  Tag identifying the request; to be used when returning the response in a notification
    @param[out] pSpeed  current speed
         Zero if status == #XSTATUS_ASYNCHRONOUS
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS if a notification is expected to follow
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_SetSpeed(), X48_CONN_Notify_Speed(), XMW_CONN_IsSpeedSupported()

    The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetSpeed(_in_ XCONNECTION connection,
                          _in_ XULONG       request_tag,
                          _out_ XLONG       *pSpeed                                        /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if the specified speed is supported by the STB.
    @param[in] connection  Connection
    @param[in,out] pSpeed  IN - the speed to check, OUT - the closest supported speed if desired speed is not supported
    @param[out] pIs_supported  XTRUE if the speed is supported, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_SetSpeed(), XMW_CONN_GetSpeed()

    The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @note   If the speed is supported (i.e., pIs_supported is returned XTRUE), the returned speed will not be checked in this function.
    If pIs_supported is returned as XFALSE, the function determines the closest speed to the requested speed.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_IsSpeedSupported(_in_ XCONNECTION   connection,
                                  _in_out_ XLONG         *pSpeed                               /* \XRPC IN OUT */ ,
                                  _out_ XBOOL         *pIs_supported                           /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the length in milliseconds of the stream that is associated with the specified connection.
    @param[in] connection  Connection
    @param[out] pPosition_milli  The position in milliseconds from the beginning to the end of the stream
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetPosition(), XMW_PROGRAM_GetDuration(), \ref time_offsets_file

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetDuration (_in_ XCONNECTION connection,
                              _out_ XDURATION *pPosition_milli                                 /* \XRPC OUT */ );

/*===========================================================================*/

/*===========================================================================*/
/** @brief Grabs the current video frame for the screen. Screen from where to
           grab the data is identified using the input XCONNECTION.
    @param[in]  xconn           Xconnection for which the frame need to be captured from.
    @param[in]  in_param        Input parameters which will indicate the various informations.
                                Refer (#XMW_SCREENSHOT_PARAM)
    @param[in]  num_of_params   Input parameters length
    @param[out] screen_buffer   Pointer to the buffer where image data will be copied.
    @param[out] buffer_len      Length of the buffer provided by the caller. This value will
                                be updated by size copied.
    @return #XSTATUS_OK          Upon successful completion.
    @return #XSTATUS_PARAM_ERROR If the input parameters are invalid.
    @return #XSTATUS_ERROR       If the operation failed.


    This function captures the current video frame being presented to viewer and converts
    into the corresponding image encoding type and size as specified by the input
    parameters and copy the data into the buffer provided by the caller.
    Screen from which the video frame is needed to be captured is identified by xconn parameter.
    This is a synchronous API and hence caller need not wait for any notification.
*/
XSTATUS XMW_CONN_GrabScreen (_in_ XCONNECTION xconn,                  /* \XRPC IN */
                             _in_ const XMW_SCREENSHOT_PARAM *in_param, /* \XRPC IN */
                             _in_ XUCHAR num_of_params,               /* \XRPC IN */
                             _out_ XUCHAR *screen_buffer,             /* \XRPC OUT */
                             _in_out_ XULONG *buffer_len);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the expected size of transcode program in KB.
    @param[in] transcode_profile_id  Profile ID to transcode
    @param[in] src_duration  duration of transcode source in mill seconds
    @param[out] expected_size_kb  expected size of transcode program in KB
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_GetExpectedTranscodeSize (_in_ XULONG transcode_profile_id          /* \XRPC IN */,
                                        _in_ XULONG src_duration                            /* \XRPC IN */,
                                        _out_ XULONG *expected_size_kb                      /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the extended information of xconnection to MW.
    @param[in] connection  Connection
    @param[in] info_type  type of the info
    @param[in] xconn_ext_info  extended information of xconnection
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
PUBFUNC XSTATUS  XMW_SetXconnExtendedInfo (_in_ XCONNECTION connection              /* \XRPC IN */ ,
                                                    _in_ XCONN_EXT_INFO_TYPE info_type          /* \XRPC IN */ ,
                                                    _in_ XCONN_EXT_INFO *xconn_ext_info         /* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the extended information of xconnection from MW.
    @param[in] connection  Connection
    @param[in] info_type  type of the info
    @param[out] xconn_ext_info  extended information of xconnection
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
PUBFUNC XSTATUS  XMW_GetXconnExtendedInfo (_in_ XCONNECTION connection              /* \XRPC IN */ ,
                                                    _in_ XCONN_EXT_INFO_TYPE info_type          /* \XRPC IN */ ,
                                                    _out_ XCONN_EXT_INFO *xconn_ext_info            /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets information and requests in queue of xconnection from MW.
    @param[in] connection  Connection
    @param[in] xpvr_query_info_type  type of the info
    @param[out] xpvr_ext_info  extended information and queued request data of xconnection
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.


        @Called_By XTV MS Services
*/

PUBFUNC XSTATUS XPVR_QueryExtendedInfo (
                _in_  XCONNECTION xconnection,
                _in_  XPVR_QUERY_INFO_TYPE  xpvr_query_info_type,
                _out_ XPVR_EXT_INFO *xpvr_ext_info);

/*****************************************************************************/
/* XCONNECTION notify functions section */


/*===========================================================================*/
/** @brief Called by the MW to notify that a connection was configured.
    @param[in] connection  Connection
    @param[in] reason  Result of the operation
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_Configure(), XMW_CONN_ConfigConn(), X48_CONN_Notify_Disconnected()

    Can be called as a response to XMW_CONN_Configure() or unsolicited, if there
    are problems with the connection, while it is in "connecting" or "connected" states.
    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Connected(_in_ XCONNECTION          connection,
                                  _in_ XCONN_CONNECT_RESULT reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify that a connection is running.
    @param[in] connection  Connection
    @param[in] reason  Result of the operation
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_Run(), X48_CONN_Notify_Stopped()

    Can be called as a response to XMW_CONN_Run() or unsolicited, if there
    are problems with the connection, while it is in "recording" state.
    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Running(_in_ XCONNECTION        connection,
                                _in_ XCONN_RUN_RESULT   reason);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Called by the MW to notify that a connection was stopped.
    @param[in] connection  Connection
    @param[in] reason  Result of the operation
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_Stop(), X48_CONN_Notify_Running()

    Can be called as a response to XMW_CONN_Stop() or unsolicited, if there
    are problems with the connection, while it is in "recording" state.
    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Stopped(_in_ XCONNECTION       connection,
                                _in_ XCONN_STOP_RESULT reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify that a connection was disconnected.
    @param[in] connection   Connection
    @param[in] reason   Result of the operation
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_FreeConn(), X48_CONN_Notify_Connected()

    The connection will not be valid after the function exits.
    Called as a response to XMW_CONN_FreeConn().
    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Disconnected(_in_ XCONNECTION connection,
                                     _in_ XCONN_DISCONNECT_RESULT reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify that a connection reached EOF or BOF.
    @param[in] connection   Connection that reached an end of the file
    @param[in] begin_or_end   Which end of the file has been reached
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Eof(_in_ XCONNECTION     connection,
                            _in_ XEOF_POSITION   begin_or_end);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify that a connection's streaming speed was changed.
    @param[in] connection   Connection which changed speed
    @param[in] speed   Current speed
    @param[in] request_tag   Tag identifying the request for which a response is returned in this notification
                       #XMW_SPEED_TAG_DEFAULT if the change was done spontaneously by the system
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetSpeed(), XMW_CONN_SetSpeed()

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Speed(_in_ XCONNECTION connection,
                              _in_ XLONG       speed,
                              _in_ XULONG       request_tag);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Called by the MW to notify a connection's Duration.
    @param[in] connection   Connection whose duration is updated.
    @param[in] duration     Current Duration of content.
    @param[in] request_tag  Tag identifying the request for which a response is returned in this notification

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Duration(_in_ XCONNECTION connection,
                                 _in_ XULONG       duration,
                              _in_ XULONG       request_tag);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Called by the MW to notify that a connection's streaming position was changed.
    @param[in] connection   Connection which changed position
    @param[in] position_milli   Current position (in milliseconds) relative to BOF
    @param[in] request_tag   Tag identifying the request for which a response is returned in this notification \n
                       #XMW_OFFSET_TAG_DEFAULT if the change was done spontaneously by the system
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetPosition(), XMW_CONN_SetPosition(), \ref time_offsets_file

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_Position(_in_ XCONNECTION    connection,
                                 _in_ XDURATION      position_milli,
                                 _in_ XULONG        request_tag);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Called by the MW to notify that a PMT version was changed.
    @param[in] connection   Connection which PMT changed
    @param[in] packet_num   Packet number of PMT change
    @param[in] reserved     Reserved for future use

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_PMTVersionChange(_in_ XCONNECTION    connection,
                                                    _in_ XI64    packet_num,
                                                    _in_ void *reserved);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify CA_STATUS update on DECODING type xconnections
    @param[in] connection   Connection which PMT change for CA status updated.
    @param[in] ca_status    overall CA status of selected video and audio streams.

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_CONN_Notify_DecodingCaStatus(_in_ XCONNECTION connection,
                                         _in_ XDECODING_CA_STATUS ca_status);
/*===========================================================================*/

/* @} */

/*****************************************************************************/
/** @addtogroup x48_conn_event  */
/* @{ */
/* XCONN_EVENT functions section */

/* \XRPC_ON */
/*===========================================================================*/
/** @brief Starts monitoring for events on the specified connection.
    @param[in] connection   Connection to start monitoring
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_XCONN_EVENT_Monitor(_in_ XCONNECTION    connection);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Called by the MW to notify that the event on
    the connection being monitored has changed.
    @param[in] connection   The connection that the event is on
    @param[in] pEvent_reference   The event that is currently running on the connection, #XNULL if not available
    @param[in] event_status   The status of the event
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_XCONN_EVENT_Notify_Status(_in_ XCONNECTION      connection,
                                    _in_ XLOCATOR_EVENT     *pEvent_reference                   /* \XRPC IN */ ,
                                    _in_ XCONN_EVENT_STATUS     event_status);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by the MW to notify of the latest information for
    the event on the specified connection.
    @param[in] connection   Connection that the event is on
    @param[in] info   Information about the event
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_XCONN_EVENT_Notify_Info(_in_ XCONNECTION    connection,
                                _in_ const XCONN_EVENT_INFO* info                          /* \XRPC IN */ );
/*===========================================================================*/

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
/*===========================================================================*/
/** @brief Called by the MW to notify the disk detection in Android
    environment
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_PostDiskDetection(void);
/*===========================================================================*/
#endif

/*===========================================================================*/
/** @brief Called by the MW to notify of the linked information for
    the event on the specified connection.
    @param[in] connection   Connection that the event is on
    @param[in] linked_event   The linked event locator
    @param[in] event_info   Information about the linked event
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By Middleware
*/
XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(_in_ XCONNECTION     connection,
                                      _in_ const XLOCATOR_EVENT* linked_event             /* \XRPC IN*/ ,
                                      _in_ const XCONN_EVENT_INFO*  event_info            /* \XRPC IN*/ );
/*===========================================================================*/

/* @} */

/*****************************************************************************/
/** @addtogroup x48_sems  */
/* @{ */
/* \XRPC_ON */
/* SEMS functions section */


/*===========================================================================*/
/** @brief Gets the maximum number of events that can be monitored.
    @param[out] pMax   The maximum number of monitored events
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_GetTotalMonitoredEvents()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(_out_ XUSHORT    *pMax                     /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Gets the number of events that are currently being monitored.
    @param[out] pNum   The current number of monitored events
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_GetMaxTotalMonitoredEvents()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(_out_ XUSHORT    *pNum                        /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Starts monitoring of the specified event.
    @param[in] event_ref   The event to start monitoring
    @param[in] nominal_schedule   The period to monitor, #XNULL if unknown
    @param[in] monitor_type   Bitmask of monitoring type flags (e.g. #XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE).
    @param[out] pMw_event_handle   MW handle to identify this SEMS event, or
        #MW_SEMS_HANDLE_INVALID if the function failed
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_MonitorOff()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_MonitorOn (_in_ const XLOCATOR_EVENT       *event_ref                 /* \XRPC IN */ ,
                            _in_ const XSEMS_WINDOW         *nominal_schedule          /* \XRPC IN */ ,
                            _in_ XSEMS_MONITOR_TYPE     monitor_type,
                            _out_ MW_SEMS_HANDLE        *pMw_event_handle              /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the next SEMS event that has changed and the information relevant to this change.
    @param[out] pMw_event_handle   The SEMS handle of the monitored event which had changed
    @param[out] pEvent_info   The new information for the event
    @param[out] pChange_reason   The type of information change
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     X48_SEMS_Notify_Changed()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_GetChangedEventInfo(_out_ MW_SEMS_HANDLE   *pMw_event_handle             /* \XRPC OUT */ ,
                                    _out_ XSEMS_EVENT_INFO  *pEvent_info                  /* \XRPC OUT */ ,
                                    _out_ XSEMS_CHANGE      *pChange_reason               /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stops monitoring of the specified SEMS event.
    @param[in] mw_event_handle   The SEMS event handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_MonitorOn(), XMW_SEMS_ClearAll()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears the monitored events list.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_MonitorOff()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_SEMS_ClearAll (void);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Called by the MW to notify that some of the
    SEMS events information has changed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_SEMS_GetChangedEventInfo()

    @Called_By Middleware
*/
XSTATUS X48_SEMS_Notify_Changed(void);
/*===========================================================================*/

/* @} */

/*****************************************************************************/
/** @addtogroup x48_init_deprecated  */
/* @{ */
/*===========================================================================*/
/** @brief Called by the MW to notify that time is available in the system .
    @param[in] current_time   The current time
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_TIME_GetCurrent()

    It is to be replaced by X48_XTVServicesMWEnterRunStage() with stage #E_XMW_RUN_STAGE_TIME_AVAILABLE.
    @Called_By Middleware
*/
XSTATUS X48_TIME_Notify_Available(_in_ const XTIME *current_time                            /* \XRPC IN */ );
/*===========================================================================*/

/* @} */

/** @addtogroup x48_time  */
/* @{ */
/* \XRPC_ON */
/* TIME functions section */

/*===========================================================================*/
/** @brief Converts UTC time to local time.
    @param[in] utc_time   The UTC time to be converted
    @param[out] pLocal_time   The UTC time converted to local time
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_NOT_AVAILABLE  If the time is not currently available.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_TIME_ConvertToUTC()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
                               _out_ XTIME *pLocal_time                             /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Converts local time to UTC time.
    @param[in] local_time   The local time to be converted
    @param[out] pUtc_time   The local time converted to UTC time
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_NOT_AVAILABLE  If the time is not currently available.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_TIME_ConvertToLocal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_TIME_ConvertToUTC (_in_ XTIME local_time,
                               _out_ XTIME *pUtc_time                             /* \XRPC OUT */ );
/*===========================================================================*/

/* @} */

/*****************************************************************************/
/** @addtogroup x48_alarm  */
/* @{ */
/* ALARM functions section */

/*===========================================================================*/
/** @brief Sets an alarm to go off at the specified time offset relative to the current time.
    @param[in] time_offset   The time at which the alarm is required, relative to the current time (milliseconds)
    @param[in] pCb_function   The callback function to be called at the alarm time
    @param[out] pAlarm_tag   The tag identifying the alarm request
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_ALARM_Cancel()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ALARM_Set(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function                /* \XRPC CALLBACK(10) */ ,
                            _out_ MW_ALARM_TAG *pAlarm_tag                        /* \XRPC OUT */ );
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Sets an alarm to go off at the specified time offset relative to the current time. The alarm should be based only on
    internal STB ticks and not use any external time sources.
    @param[in] time_offset   The time at which the alarm is required, relative to the current time (milliseconds)
    @param[in] pCb_function   The callback function to be called at the alarm time
    @param[out] pAlarm_tag   The tag identifying the alarm request
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_ALARM_Cancel()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ALARM_SetTicksAlarm(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function                /* \XRPC CALLBACK(10) */ ,
                            _out_ MW_ALARM_TAG *pAlarm_tag                        /* \XRPC OUT */ );
/*===========================================================================*/
/* \XRPC_ON */
/*===========================================================================*/
/** @brief Cancels an alarm which was previously set. The alarm
                is identified by its tag.
    @param[in] alarm_tag   The identifying tag of the alarm.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_ALARM_Set(), XMW_ALARM_CancelAll()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG               alarm_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Query the details of the alarm identified by the given tag.
    @param[in] alarm_tag   The identifying tag of the alarm.
    @param[out] remaining_time   The time remaining from the current time until the alarm time (milliseconds).
    @param[out] ppCb_function   Pointer to the callback function which will be called at the alarm time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG         alarm_tag,
                        _out_ XDURATION           *remaining_time             /* \XRPC OUT */ ,
                        _out_ MW_ALARM_CALLBACK   **ppCb_function                   /* \XRPC OUT HANDLE */ );
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Cancels all the alarms previously set via the XT-T048 alarm API requests.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_ALARM_Cancel()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_ALARM_CancelAll(void);
/*===========================================================================*/
/* @} */

/*****************************************************************************/
/** @addtogroup x48_led  */
/* @{ */

/* \XRPC_ON */
/* LED functions section */


/*===========================================================================*/
/** @brief Sets the status of a front pannel LED.
    @param[in] request   The parameters for the LED request
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST   request);
/*===========================================================================*/

/* @} */

/*********************************************************************/
/* PROGRAM functions section */

/** @addtogroup x48_program  */
/* @{ */

/*===========================================================================*/
/** @brief Creates a program on the disk, using the given file locator.
    @param[in] pFile   The file locator to be created.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ALREADY_EXIST If such file already exists.
    @return Other #XSTATUS value if an error occurred.

  @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_Create (_in_ const XLOCATOR_FILE *pFile                             /* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes a program from the disk.
    @param[in] pFile   The file locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile                             /* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the size of a program on the disk.
    @param[in] pFile   The file locator
    @param[out] pSize   Length of the program (in kilobytes)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_PROGRAM_GetDuration(), XMW_PROGRAM_IsExist()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_GetSize (_in_ const XLOCATOR_FILE *pFile                            /* \XRPC IN */ ,
                             _out_ XULONG *pSize                                        /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets whether a program exists on the disk.
    @param[in] pFile the file locator
    @param[out] pIs_exist XTRUE if program exists on the disk
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see        XMW_PROGRAM_GetSize(), XMW_PROGRAM_GetDuration()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_IsExist (_in_ const XLOCATOR_FILE *pFile     /* \XRPC IN */,
                             _out_ XBOOL *pIs_exist                   /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the duration of a program on the disk.
    @param[in] pFile   The file locator
    @param[out] pDuration   The duration of the program (in milliseconds)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see     XMW_PROGRAM_GetSize(), XMW_CONN_GetDuration(), XMW_PROGRAM_IsExist(), \ref time_offsets_file

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_GetDuration (_in_ const XLOCATOR_FILE *pFile                        /* \XRPC IN */ ,
                                _out_ XDURATION     *pDuration                          /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Cuts a part of a program.
    @param[in] pFile  The file locator
    @param[in] from_where   Where the cut position is relative to
    @param[in] cut_position   The cut position (in milliseconds)
    @param[out] pReal_cut_position   The duration of the cut program (in milliseconds)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_PROGRAM_CutAndSave()

    Currently, cut can be made only from the beginning of the program. Cutting from
    the end can only be made on the whole program.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_Cut (_in_ const XLOCATOR_FILE                   *pFile             /* \XRPC IN */ ,
                         _in_ XPOSITION_OFFSET              from_where,
                         _in_ XDURATION                     cut_position,
                         _out_ XDURATION                        *pReal_cut_position    /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Cuts a part of a program and saves it as another program.
    @param[in] pFile   Locator of the file to be cut
    @param[in] pSave_file   Locator of the file it is to be saved to.
    @param[in] from_where   Where the cut position is relative to
    @param[in] cut_position   The cut position (in milliseconds)
    @param[out] pReal_cut_position   The offset position from BOF, where the file was actually cut (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_PROGRAM_Cut()

    Currently, cut can be made only from the beginning of the program. Cutting from
    the end can only be made on the whole program, and it is equivalent to renaming the program.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_CutAndSave (
                   _in_ const XLOCATOR_FILE                 *pFile                    /* \XRPC IN */ ,
                   _in_ const XLOCATOR_FILE                 *pSave_file               /* \XRPC IN */ ,
                    _in_ XPOSITION_OFFSET               from_where,
                    _in_ XDURATION                      cut_position,
                    _out_ XDURATION                     *pReal_cut_position           /* \XRPC OUT */ );
/*===========================================================================*/

/* @} */

/*****************************************************************************/
/* LOCATOR functions section */
/** @addtogroup x48_locators  */
/* @{ */


/*===========================================================================*/
/** @brief Gets the type of the specified #XLOCATOR.
    @param[in] pLocator   The locator whose type is requested
    @param[out] pLocator_type   The type of the locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *pLocator                       /* \XRPC IN */ ,
                                  _out_ XUCHAR      *pLocator_type                /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves MW-specific information regarding the specified locator.
    @param[in] pLocator   The locator whose MW information is requested
    @param[out] pMw_locator_info   The locator's MW-specific information
                @note struct #MW_XLOCATOR_INFO is defined in tv_core.h
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_GetMWInfo(_in_ const XLOCATOR *pLocator/* \XRPC IN */ , _out_ MW_XLOCATOR_INFO *pMw_locator_info/* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if two locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see    XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_FILE_IsSame(), XMW_LOCATOR_DECODER_IsSame(),
    XMW_LOCATOR_IsSameService()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IsSame (
                            _in_ const  XLOCATOR                *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR                *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL                 *pIs_same/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks whether the specified locator is a legal locator.
    @param[in] pLocator   Locator to check
    @param[out] pIs_legal XTRUE if the locator is legal\n
                     XFALSE if the locator is not legal
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_IsLegal(), XMW_LOCATOR_FILE_IsLegal(), XMW_LOCATOR_DECODER_IsLegal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator/* \XRPC IN */, _out_ XBOOL *pIs_legal/* \XRPC OUT */);
/*===========================================================================*/

#ifdef XTVSER_FEATURE_BDL
/*===========================================================================*/
/** @brief Checks whether the specified locator is a BDL locator.
    @param[in] pLocator   Locator to check
    @param[out] pIs_bdl XTRUE if the locator is BDL\n
                     XFALSE if the locator is not BDL
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_IsBDL( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_bdl);
/*===========================================================================*/
#endif

/*===========================================================================*/
/** @brief Copies one locator to another.
    @param[out] pDest_locator Destination locator
    @param[in] pSource_locator Source locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_Copy(), XMW_LOCATOR_FILE_Copy(), XMW_LOCATOR_DECODER_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_Copy (_out_     XLOCATOR                *pDest_locator/* \XRPC OUT */,
                _in_ const  XLOCATOR                *pSource_locator/* \XRPC IN */);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Serializes a locator into a character buffer.
    @param[in] pLocator Locator to be serialized.
    @param[in,out] pSerialize_buffer The buffer to serialize the locator into.
        The length field of the #XDATA* parameter that is passed is the maximum buffer size.
        The middleware passes back the actual length of the buffer used for the serialization.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    This function may be called when storing the locator in persistent memory
    or when passing it to a different process.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_Serialize (_in_     const XLOCATOR  *pLocator/* \XRPC IN */,
                _in_out_    XDATA   *pSerialize_buffer/* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deserializes a locator from a character buffer representing that locator.
    @param[in] pBuffer Buffer containing serialized locator.
    @param[out] pLocator Locator into which to deserialize.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    This function may be called when restoring the locator from persistent memory
    or when passing it to a different process.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_Deserialize (_in_ XCDATA   *pBuffer/* \XRPC IN */,
                _out_    XLOCATOR  *pLocator/* \XRPC IN */);

/*===========================================================================*/
/* \XRPC_ON */
/*===========================================================================*/
/** @brief Creates an #XLOCATOR describing the event or the service, based on the data provided.
    @param[in] valid_event_id   Identifies if the event_id parameter is valid:\n
                            XTRUE       The event_id is valid (i.e., the locator refers to a specific event)\n
                            XFALSE      The event_id is not valid (i.e., the locator refers to a service).
    @param[in] mw_event_ref   Event reference in MW format
    @param[out] pEvent_ref   Event locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS Value if an error occurred.
    @see XMW_LOCATOR_ReadEvent(), XMW_LOCATOR_EVENT_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL        valid_event_id,
                              _in_ MW_EVENT_REF  mw_event_ref,
                              _out_ XLOCATOR    *pEvent_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR that describes an event
                or a service.
    @param[in] event_ref   event locator
    @param[out] pValid_event_id   Identifies if the event_id parameter is valid:\n
                            XTRUE       The event_id is valid (i.e. the locator refers to a specific event)\n
                            XFALSE      The event_id is not valid (i.e. the locator refers to a service).
    @param[out] pMw_event_ref   Event reference in MW format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeEvent(), XMW_LOCATOR_EVENT_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadEvent(_in_ const XLOCATOR       *event_ref/* \XRPC IN */,
                                    _out_ XBOOL             *pValid_event_id/* \XRPC OUT */,
                                    _out_ MW_EVENT_REF      *pMw_event_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR_EVENT describing the event or the service from the data
                provided.
    @param[in] valid_event_id   Identifies if the event_id parameter is valid:\n
                            XTRUE       The event_id is valid (i.e., the locator refers to a specific event)\n
                            XFALSE      The event_id is not valid (i.e., the locator refers to a service).
    @param[in] mw_event_ref   Event reference in MW format
    @param[out] pEvent_ref   Event locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_Read(), XMW_LOCATOR_MakeEvent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL               valid_event_id,
                               _in_ MW_EVENT_REF    mw_event_ref,
                               _out_ XLOCATOR_EVENT     *pEvent_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR_EVENT that describes an event
                or a service.
    @param[in] event_ref   Event locator
    @param[out] pValid_event_id   Identifies if the event_id parameter is valid:\n
                            XTRUE       The event_id is valid (i.e. the locator refers to a specific event)\n
                            XFALSE      The event_id is not valid (i.e. the locator refers to a service).
    @param[out] pMw_event_ref   Event reference in MW format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_Make(), XMW_LOCATOR_ReadEvent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_Read(_in_ const XLOCATOR_EVENT  *event_ref/* \XRPC IN */,
                                     _out_ XBOOL           *pValid_event_id/* \XRPC OUT */,
                                     _out_ MW_EVENT_REF     *pMw_event_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #XLOCATOR_EVENT.
    @param[in] event   Event locator in #XLOCATOR_EVENT format
    @param[out] pEvent_ref   Event locator in #XLOCATOR format
    @return Pointer to pEvent_ref
    @see XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_EVENT_MakeFromLocator()


    This function can be used only by native level clients, since it returns a pointer to
    the event_ref.
    @Called_By XTV PVR Services
*/
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_ const XLOCATOR_EVENT *event/* \XRPC IN */,
                                                 _out_ XLOCATOR       *pEvent_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #XLOCATOR_EVENT, returning #XSTATUS, for use by
                external components.
    @param[in] event   Event locator in #XLOCATOR_EVENT format
    @param[out] pEvent_ref   Event locator in #XLOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorEvent(), XMW_LOCATOR_EVENT_MakeFromLocator()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_ const XLOCATOR_EVENT *event/* \XRPC IN */,
                                         _out_ XLOCATOR       *pEvent_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR_EVENT from an #XLOCATOR that contains an event locator.
    @param[in] event   Locator in #XLOCATOR format
    @param[out] pEvent_ref   Event locator in #XLOCATOR_EVENT format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_MakeFromLocatorEvent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_ const XLOCATOR *event/* \XRPC IN */,
                                         _out_ XLOCATOR_EVENT        *pEvent_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if two event locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame(), XMW_LOCATOR_IsSameService()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_IsSame (
                            _in_ const  XLOCATOR_EVENT              *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR_EVENT              *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL                 *pIs_same/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks whether a given event locator is a legal event locator.
    @param[in] pLocator   Event locator to check
    @param[out] pIs_legal XTRUE if the locator is legal
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsLegal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_IsLegal( _in_ XLOCATOR_EVENT    *pLocator/* \XRPC IN */, _out_ XBOOL *pIs_legal/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Copies one event locator to another.
    @param[out] pDest_locator: Destination event locator
    @param[in] pSource_locator: Source event locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_Copy (_out_   XLOCATOR_EVENT              *pDest_locator/* \XRPC OUT */,
                _in_ const  XLOCATOR_EVENT              *pSource_locator/* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check if both event locators refer to same service.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same_service   XTRUE if both locators refer to the same service, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame(), XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_IsSameTransportStream()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IsSameService (
                            _in_ const  XLOCATOR_EVENT  *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR_EVENT  *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL         *pIs_same_service/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check if both event locators refer to same transport stream.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same_transport_stream   XTRUE if both locators refer to the same transport stream, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame(), XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_IsSameService()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IsSameTransportStream (
                            _in_ const  XLOCATOR_EVENT  *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR_EVENT  *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL         *pIs_same_transport_stream/* \XRPC OUT */);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Checks if the event locator is bookable (in the bouquet etc.).
    @param[in] pEvent_locator   The event locator to check for.
    @param[out] pIs_bookable   XTRUE if the event is bookable, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_PARAM_ERROR  In case of any parameter error
    @return #XSTATUS_NOT_AVAILABLE  If SVL is not available to check the channel
    @return #XSTATUS_ERROR  In case of any other error

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_IsEventBookable( _in_ const XLOCATOR_EVENT *pEvent_locator /* \XRPC IN */,
                                            _out_ XBOOL *pIs_bookable /* \XRPC OUT */);
/*===========================================================================*/

/* \XRPC_ON */
/*===========================================================================*/
/** @brief Creates an #XLOCATOR describing the file from the data provided.
    @param[in] file_name   Name of the file
    @param[in] file_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_ref   Locator for the specified file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_ReadFile(), XMW_LOCATOR_FILE_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFile(_in_ const XCDATA      *file_name/* \XRPC IN */,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR    *pFile_ref/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR that describes a file.
    @param[in] file_ref   File locator
    @param[out] pFile_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_name   Name of the file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFile(), XMW_LOCATOR_FILE_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadFile(_in_ const XLOCATOR *file_ref/* \XRPC IN */,
                                    _out_ XUCHAR   *pFile_open_type/* \XRPC OUT */,
                                    _out_ XDATA    *pFile_name/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR_FILE describing the file from the data
                provided.
    @param[in] file_name   Name of the file
    @param[in] file_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_ref   Locator for the specified file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFile(), XMW_LOCATOR_FILE_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_Make(_in_ const XCDATA      *file_name/* \XRPC IN */,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR_FILE    *pFile_ref/* \XRPC OUT */);
/*===========================================================================*/
/*\XRPC_OFF*/
/*===========================================================================*/
/** @brief Gets the data from the #XLOCATOR_FILE structure.
    @param[in] file_ref   File locator
    @param[out] pFile_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_name   Name of the file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_ReadFile(), XMW_LOCATOR_FILE_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_Read(_in_ const XLOCATOR_FILE *file_ref/* \XRPC IN */,
                                    _out_ XUCHAR   *pFile_open_type/* \XRPC OUT */,
                                    _out_ XDATA    *pFile_name/* \XRPC OUT */);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #XLOCATOR_FILE, returning #XSTATUS.
    @param[in] pFile   File locator in #XLOCATOR_FILE format
    @param[out] pXloc   File locator in #XLOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_FILE_MakeFromLocator()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFromLocatorFile(_in_ const XLOCATOR_FILE *pFile/* \XRPC IN */,
                                         _out_ XLOCATOR       *pXloc/* \XRPC OUT */);
/*===========================================================================*/
/*\XRPC_OFF*/
/*===========================================================================*/
/** @brief Creates an #XLOCATOR_FILE from an #XLOCATOR that contains a file locator.
    @param[in] pXloc   Locator in #XLOCATOR format
    @param[out] pFile   File locator in #XLOCATOR_FILE format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorFile()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_ const XLOCATOR *pXloc/* \XRPC IN */,
                                         _out_ XLOCATOR_FILE        *pFile/* \XRPC OUT */);
/*===========================================================================*/
/*\XRPC_ON*/

/*===========================================================================*/
/** @brief Checks if two file locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_IsSame (
                            _in_ const  XLOCATOR_FILE               *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR_FILE               *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL                 *pIs_same/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks whether a given file locator is a legal file locator.
    @param[in] pLocator   File locator to check
    @param[out] pIs_legal XTRUE if the locator is legal, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsLegal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator/* \XRPC IN */, _out_ XBOOL *pIs_legal/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Copies one file locator to another.
    @param[out] pDest_locator Destination file locator
    @param[in] pSource_locator Source file locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_Copy (_out_    XLOCATOR_FILE               *pDest_locator/* \XRPC OUT */,
                _in_ const  XLOCATOR_FILE               *pSource_locator/* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR describing the decoder from the data
                provided.
    @param[in] decoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @param[out] pDecoder_locator   The decoder's locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_ReadDecoder(), XMW_LOCATOR_DECODER_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeDecoder(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR    *pDecoder_locator/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR that describes a decoder.
    @param[in] decoder_locator   The decoder's locator
    @param[out] pDecoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeDecoder(), XMW_LOCATOR_DECODER_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadDecoder(_in_ const XLOCATOR *decoder_locator/* \XRPC IN */,
                                       _out_ XULONG    *pDecoder_id/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Puts the data provided into the #XLOCATOR_DECODER format.
    @param[in] decoder_id   identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @param[out] pDecoder_locator   The decoder's locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeDecoder(), XMW_LOCATOR_DECODER_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR_DECODER    *pDecoder_locator/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the data from the #XLOCATOR_DECODER structure.
    @param[in] decoder_locator   The decoder's locator
    @param[out] pDecoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_DECODER_Make(), XMW_LOCATOR_ReadDecoder()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_Read (_in_ const XLOCATOR_DECODER *decoder_locator/* \XRPC IN */,
                                       _out_ XULONG    *pDecoder_id/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #XLOCATOR_DECODER, returning #XSTATUS.
    @param[in] pDecoder   The decoder's locator in #XLOCATOR_DECODER format
    @param[out] pXloc   The decoder's locator in #XLOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_DECODER_MakeFromLocator()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_ const XLOCATOR_DECODER *pDecoder/* \XRPC IN */,
                                         _out_ XLOCATOR       *pXloc/* \XRPC OUT */);
/*===========================================================================*/
/*\XRPC_OFF*/
/*===========================================================================*/
/** @brief Creates an #XLOCATOR_DECODER from an #XLOCATOR which contains a decoder locator.
    @param[in] pXloc   Locator in #XLOCATOR format
    @param[out] pDecoder   Decoder locator in #XLOCATOR_DECODER format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorDecoder()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_ const XLOCATOR *pXloc/* \XRPC IN */,
                                         _out_ XLOCATOR_DECODER        *pDecoder/* \XRPC OUT */);
/*===========================================================================*/
/*\XRPC_ON*/

/*===========================================================================*/
/** @brief Checks whether two decoder locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_IsSame (
                            _in_ const  XLOCATOR_DECODER                *pFirst_locator/* \XRPC IN */,
                            _in_ const  XLOCATOR_DECODER                *pSecond_locator/* \XRPC IN */,
                            _out_ XBOOL                 *pIs_same/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks whether a given decoder locator is a legal decoder locator.
    @param[in] pLocator   The decoder locator to check
    @param[out] pIs_legal XTRUE if the locator is legal, XFALSE if it is not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsLegal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator/* \XRPC IN */, _out_ XBOOL *pIs_legal/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Copies one decoder locator to another.
    @param[out] pDest_locator  Destination decoder locator
    @param[in] pSource_locator  Source decoder locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_DECODER_Copy (_out_     XLOCATOR_DECODER                *pDest_locator/* \XRPC OUT */,
                _in_ const  XLOCATOR_DECODER                *pSource_locator/* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR describing the ip program asset, based on the data provided.
    @param[in] mw_ip_program_ref   ip program reference in MW format
    @param[out] pIp_program_ref    ip program locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS Value if an error occurred.
    @see XMW_LOCATOR_ReadIpProgram(), XMW_LOCATOR_IP_PROGRAM_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeIpProgram(_in_  MW_IP_PROGRAM_REF    mw_ip_program_ref,
                                      _out_ XLOCATOR         *pIp_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR that describes an ip program.
    @param[in] pIp_program_ref   ip program locator
    @param[out] pMw_ip_program_ref   ip program reference in MW format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeIpProgram(), XMW_LOCATOR_IP_PROGRAM_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadIpProgram(_in_  const XLOCATOR  *pIp_program_ref /* \XRPC IN */,
                                      _out_ MW_IP_PROGRAM_REF   *pMw_ip_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR_IP_PROGRAM describing the ip program from the data
                provided.
    @param[in] mw_ip_program_ref ip program reference in MW format
    @param[out] pIp_program_ref   ip program locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IP_PROGRAM_Read(), XMW_LOCATOR_MakeIpProgram()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(_in_  MW_IP_PROGRAM_REF     mw_ip_program_ref,
                                       _out_ XLOCATOR_IP_PROGRAM    *pIp_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data from the #XLOCATOR_IP_PROGRAM that describes an ip program.
    @param[in] pIp_program_ref       ip program locator
    @param[out] pMw_ip_program_ref   ip program reference in MW format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IP_PROGRAM_Make(), XMW_LOCATOR_ReadIpProgram()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_Read (_in_  const XLOCATOR_IP_PROGRAM    *pIp_program_ref /* \XRPC IN */,
                                          _out_ MW_IP_PROGRAM_REF           *pMw_ip_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an #XLOCATOR from an #XLOCATOR_IP_PROGRAM.
    @param[in]  pIp_program      ip program locator in #XLOCATOR_IP_PROGRAM format
    @param[out] pIp_program_ref  ip program locator in #XLOCATOR format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IP_PROGRAM_MakeFromLocator()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(_in_  const XLOCATOR_IP_PROGRAM *pIp_program /* \XRPC IN */,
                                                 _out_ XLOCATOR              *pIp_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Creates an XLOCATOR_IP_PROGRAM from an #XLOCATOR that contains an ip program locator.
    @param[in] pIp_program       ip program locator in #XLOCATOR format
    @param[out] pIp_program_ref  ip program locator in #XLOCATOR_IP_PROGRAM format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorIpProgram()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(_in_  const XLOCATOR     *pIp_program /* \XRPC IN */,
                                                   _out_ XLOCATOR_IP_PROGRAM    *pIp_program_ref /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if two ip program locators are the same.
    @param[in] pFirst_ip_program     First locator
    @param[in] pSecond_ip_program    Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame (_in_  const XLOCATOR_IP_PROGRAM  *pFirst_ip_program /* \XRPC IN */,
                                           _in_  const XLOCATOR_IP_PROGRAM  *pSecond_ip_program /* \XRPC IN */,
                                           _out_ XBOOL                  *pIs_same /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks whether a given ip program locator is a legal ip program locator.
    @param[in]  pIp_program_locator   ip program locator to check
    @param[out] pIs_legal XTRUE if the locator is legal
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsLegal()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal( _in_ const XLOCATOR_IP_PROGRAM    *pIp_program_locator /* \XRPC IN */,
                                            _out_ XBOOL *pIs_legal /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Copies one ip program locator to another.
    @param[out] pDest_locator: Destination ip program locator
    @param[in] pSource_locator: Source ip program locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy (_out_ XLOCATOR_IP_PROGRAM          *pDest_locator /* \XRPC OUT */,
                                         _in_  const XLOCATOR_IP_PROGRAM    *pSource_locator /* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Generates a null locator.
    @param[out] pNull_locator   A null locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator/* \XRPC OUT */);
/*===========================================================================*/
/* @} */

/*****************************************************************************/
/* CA functions section */
/** @addtogroup x48_ca  */
/* @{ */

/*===========================================================================*/
/** @brief Makes a CA-related request.
    @param[in] pRequest_info   The request parameters
    @param[in] request_tag   The tag identifying the request, to be used when returning the response in the notification
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CA_CancelRequest(), X48_Notify_CA_Request()

    This function may be asynchronous, depending on the type of the request. If it is asynchronous, the
    response will be returned in X48_Notify_CA_Request().
    @Called_By XTV PVR Services

*/
XSTATUS XMW_CA_Request(_in_ XMW_CA_REQUEST_INFO *pRequest_info/* \XRPC IN */, _in_ XULONG request_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stops a CA related request.
    @param[in] request_tag   The tag identifying the request
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CA_Request()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CA_CancelRequest (_in_ XULONG request_tag);
/*===========================================================================*/
/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Called by the MW in response to the XMW_CA_Request() call.
    @param[in]  pResponse   XTRUE if the purchase packets a check was requested for indicate that the related
                        program is convertible
    @param[in]  request_tag   The identifying tag from the XMW_CA_Request() call
    @return void
    @see XMW_CA_Request()

    @Called_By Middleware
*/
void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse/* \XRPC IN */, _in_ XULONG request_tag);


/*===========================================================================*/

/** @brief Called by the MW to get the xconnection extended information
    @param[in]  xconnection   connection.
    @param[in]  xcon_type   type of xconnection (ex. play, record,..)
    @param[out]  xconn_ext_info has the information about the xconnection. (ex. play, record information in detail)
    @return XSTATUS

    @Called_By Middleware
*/
PUBFUNC XSTATUS X48_GetXconnExtendedInfo (_in_  XCONNECTION xconnection,_in_  XCONN_EXT_INFO_TYPE xcon_type,
                                                                        _out_ XCONN_EXT_INFO *xconn_ext_info);

/** @brief Called by the MW to Set the xconnection extended information
    @param[in]  xconnection   connection.
    @param[in]  xcon_type   type of xconnection (ex. transcode, transfer..)
    @param[out]  xconn_ext_info has the information about the xconnection. (ex. transcode, DRM information in detail)
    @return XSTATUS
    @Called_By Middleware
*/
PUBFUNC XSTATUS X48_SetXconnExtendedInfo (_in_  XCONNECTION xconnection,_in_  XCONN_EXT_INFO_TYPE xcon_type,
                                                                        _in_ XCONN_EXT_INFO *xconn_ext_info);


/*===========================================================================*/
/** @brief Called by the MW for passing verifier notifications to the PSC.
    @param[in]  event_id   The event ID as sent by the verifier
    @param[in]  event_payload_handle   The event payload handle as sent by the verifier
    @return void

    @Called_By Middleware
*/
void X48_Notify_CA_Message (_in_ XULONG event_id, _in_ XULONG event_payload_handle);
/*===========================================================================*/
/* @} */
/* \XRPC_ON */

/*****************************************************************************/
/** @addtogroup x48_conmgr  */
/* @{ */
/* Connection manager functions section  */

/** @brief Initialize Connection Manager
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    Initializes connection manager, a single instance component for
    delivery of USB and other device plugin notification.

    @Called_By XTV Deviceman
 */
XSTATUS    XMW_CONMGR_Init (void);

/*===========================================================================*/

/*===========================================================================*/

/** @brief Notification from Core to Deviceman once device is connected
    @param[in] msg reference to pointer to XCONMGR_MESSAGE structure.

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    The message structure is allocated and returned. It should be freed
    after use.

    @Called_By Core
 */
XSTATUS    X48_CONMGR_NotifyEvent (_in_ XCONMGR_MESSAGE *msg/* \XRPC IN */ );
/*===========================================================================*/

/*===========================================================================*/

/** @brief Free the new message allocated by Core for X48_CONMGR_NotifyEvent
    @param[in] msg Reference to XCONMGR_MESSAGE structure whose memory is to be released.

    The message structure allocated should be freed by caller using this function.

    @Called_By XTV Deviceman
 */
void       XMW_CONMGR_FreeEvent (_in_ XCONMGR_MESSAGE *msg/* \XRPC IN */);

/*===========================================================================*/

/*===========================================================================*/

/** @brief Cleanup and close connection manager

    Finalizes the connection manager for another phase of
    initialization and use if necessary.

    @Called_By XTV Deviceman
 */
void       XMW_CONMGR_Close (void);
/*===========================================================================*/

#ifdef XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE
/*===========================================================================*/

/** @brief query middleware to get the xLocator of the disappeared event (by giving the service reference and start time)
    @param[in] old_event_ref Reference to the old event
    @param[in] event_details details of the event to be searched
    @param[out] new_event_ref reply by MW with event details

    @Called_By XTV XPsched
 */
XSTATUS XMW_GetDisappearedLocator(_in_ XLOCATOR_EVENT old_event_ref,
                                _in_ XSEMS_WINDOW  event_details,
                               _out_ XLOCATOR_EVENT* new_event_ref);
/*===========================================================================*/
#endif  /* XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE */


/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_Compare                               */
/*                                                                   */
/* Description: Compares two XLOCATOR_EVENT structure's elements     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if any of the parameters was incorrect   */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT IN      Pointer to the first locator             */
/*   XLOCATOR_EVENT IN      Pointer to the second locator            */
/*   XLONG          OUT     Pointer to the comparison result and this*/
/*                          is invalid if return XSTATUS is          */
/*                          XSTATUS_PARAM_ERROR                      */
/*                          -1 if struct1.field < struct2.field      */
/*                           0 if struct1.field == struct2.field     */
/*                           1 if struct1.field > struct2.field      */
/*********************************************************************/

XSTATUS XMW_LOCATOR_EVENT_Compare (_in_ const   XLOCATOR_EVENT *pFirst_locator/* \XRPC IN */,
                                                            _in_ const XLOCATOR_EVENT    *pSecond_locator/* \XRPC IN */,
                                                            _out_ XLONG *pAnswer/* \XRPC OUT */);

/*===========================================================================*/

/*===========================================================================*/
/*Below 2 API's added during VIASAT_OTT*/
/* @} */


/** @brief query middleware to get number of fronts ends of type 'front_end_type.
    @param[out] number_of_frontends: Number of front ends of the  given input type
    @param[in] front_end_type: input front_end
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_GetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type ,_out_ XUCHAR *number_of_frontends/* \XRPC OUT */);


/*===========================================================================*/

/*===========================================================================*/
/** @brief  get   'src_locator' frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @param[in] src_locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/

XSTATUS XMW_LOCATOR_GetFrontEndType (_in_ const XLOCATOR   *src_locator/* \XRPC IN */, _out_ XFRONTEND_TYPE *frontend_type/* \XRPC OUT */ );

/*===========================================================================*/

/*===========================================================================*/

/*===========================================================================*/
/** @brief  get   'xconn' frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @param[in] xconn
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/

XSTATUS XMW_LOCATOR_GetXconFrontEndType(_in_ XCONNECTION xconn, _out_  XFRONTEND_TYPE *frontend_type );

/*===========================================================================*/

/*===========================================================================*/
/** @brief  get   default frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/

XSTATUS XMW_GetDefaultFrontEndTypeHybridService(_out_ XFRONTEND_TYPE *frontend_type );


/*===========================================================================*/

/*===========================================================================*/

/*===========================================================================*/
/** @brief  get   'xconn' frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @param[in] xconn
    @param[in] pref_level
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/

XSTATUS XMW_LOCATOR_GetPrefLevelFrontEndType(_in_ XCONNECTION xconn, XFRONTEND_TYPE_PREF_LEVEL pref_level, XFRONTEND_TYPE *frontend_type );

/*===========================================================================*/


/*==============================================================================*/
/** @brief Change the source locator of curently configured xconnection.
    @param[in] xconnection  Connection whose source has to be changed
    @param[in] src_cfg  Source for the xconnection
    @return #XSTATUS_ASYNCHRONOUS If a notification is expected to follow
    @return #XSTATUS_PARAM_ERROR  If XLOCATOR is NULL OR
                                     xconnection is invalid OR
                                     xconnection is NOT associated to the Live
    @return #XSTATUS_ERROR  If selection of new service failed

    @Called_By XTV PVR Services
                X48_CONN_Notify_Connected() is called as a response.
**/
XSTATUS XMW_SelectAVService(_in_ XCONNECTION xconnection , _in_ XLOCATOR *src_cfg/* \XRPC IN */);
/*================================================================================*/

XSTATUS XMW_CONN_SessionConfigure( XULONG handle, XPLAYER_CONFIG_PARAM *config_param);

/* @} */

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_Copy                                */
/*                                                                   */
/* Description: Duplicates a context locator                         */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*          OUT    Duplicated context locator    */
/*   XLOCATOR_CONTEXT*          IN     Source Decoder locator        */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_Copy (_out_ XLOCATOR_CONTEXT *pDest_locator,_in_ const XLOCATOR_CONTEXT *pSource_locator);

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_Make                                */
/*                                                                   */
/* Description: Creates a new context locator from i/p context id    */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*       OUT    Pointer to Context locator       */
/*   XULONG                  IN     context id                       */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_Make(_in_ const XULONG context_id,_out_ XLOCATOR_CONTEXT *pContext_locator);

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeContext                                 */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG      IN      Identifier for a context.                   */
/*   XLOCATOR*   OUT     Locator for the file specified.             */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeContext(_in_ const XULONG context_id,_out_ XLOCATOR *pLocator);

/*********************************************************************/
/* Function: XMW_LOCATOR_ReadContext                                 */
/*                                                                   */
/* Description: Get the data from the XLOCATOR structure.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*      IN      Context Locator to be interpreted.       */
/*   XULONG*        OUT     Context identifier.                      */
/*********************************************************************/
XSTATUS XMW_LOCATOR_ReadContext(_in_ const XLOCATOR *context_locator,_out_ XULONG *pContext_id);

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_Read                                */
/*                                                                   */
/* Description: Gets a context locator and read the context id of it */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*      IN      First event locator              */
/*   XULONG*                OUT     Context ID of CONTEXT XLOCATOR   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_Read (_in_ const XLOCATOR_CONTEXT *context_locator,_out_ XULONG    *pContext_id);

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorContext                      */
/*                                                                   */
/* Description: Creates an XLOCATOR from a context locator           */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*          IN      Context locator              */
/*   XLOCATOR*                  OUT     xlocator made with context   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeFromLocatorContext(_in_ const XLOCATOR_CONTEXT *pContext,_out_ XLOCATOR  *pXloc);

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_MakeFromLocator                     */
/*                                                                   */
/* Description: Creates a Context locator from a XLOCATOR            */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*              IN      XLOCATOR with Context info       */
/*   XLOCATOR_CONTEXT*      OUT     Context locator                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_MakeFromLocator(_in_ const XLOCATOR *pXloc,_out_ XLOCATOR_CONTEXT *pContext);

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_IsSame                              */
/*                                                                   */
/* Description: Gets two context locators and checks whether         */
/* both are same or not                                              */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*       IN      First context locator           */
/*   XLOCATOR_CONTEXT*       IN      Second context locator          */
/*   XBOOL*                  OUT     XTRUE if both locators are same */
/*                                                    XFALSE if not  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_IsSame(_in_ const XLOCATOR_CONTEXT *pFirst_locator,_in_ const XLOCATOR_CONTEXT *pSecond_locator,_out_ XBOOL *pIs_same);

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_IsLegal                             */
/*                                                                   */
/* Description: Gets a context locator and checks whether            */
/* the locator is valid or not                                       */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*       IN    Event locator                     */
/*   XBOOL*                  OUT   XTRUE if locator has a valid one  */
/*                                                    XFALSE if not  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_IsLegal( _in_ XLOCATOR_CONTEXT *pLocator,_out_ XBOOL *pIs_legal);

/*********************************************************************/
/* Function: XMW_PerformVerifierOperation                             */
/*                                                                   */
/* Description: API to perform encryption and decryption on          */
/* given data                                                        */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/* VERIFIER_OPERATION_TYPE       CA Operation required               */
/* VERIFIER_OPERATION_CRYPTO_KEY_DATA encryption key information     */
/* input_data                         Input to be encrypted/decrypted*/
/* input_data_size                    Size of input data             */
/* output_data                        Output data                    */
/* output_data_size                     Size of output (bytes)       */
/*********************************************************************/

XSTATUS XMW_PerformVerifierOperation( _in_ VERIFIER_OPERATION_TYPE operation_type,
                                        _in_ VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data,
                                        _in_ XUCHAR *input_data,
                                        _in_ XULONG input_data_size,
                                        _out_ XUCHAR *output_data,
                                        _out_ XULONG *output_data_size );

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
XSTATUS XMW_CONN_ReConfigResources(_in_ XCONNECTION xconnection, _in_ XFRONTEND_TYPE frontend_type , _in_ XRESOURCE_TYPE resource_to_share );
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

/*********************************************************************/
/* Function: XMW_NotifySubstitutionStatus                            */
/*                                                                   */
/* Description: API to notify ad substitution status to middleware   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/* XMW_AD_SUBSTITUTION_STATUS       ad substitution status           */
/*********************************************************************/

XSTATUS XMW_NotifySubstitutionStatus(XMW_AD_SUBSTITUTION_STATUS subst_status);


#ifdef __cplusplus
}
#endif

#endif  /* XT_T048_H */

