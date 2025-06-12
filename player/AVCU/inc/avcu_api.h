/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_API_H_
#define AVCU_API_H_

#ifdef __cplusplus
    extern "C" {
#endif

#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "system_common.h"
#endif
#include "systemlocator.h"
#include "nds/xstd.h"


#define AVCU_API_LANG_CODE_SIZE                 4U
#define AVCU_API_MAX_ES_IN_STREAM               32U

#define AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH 32U

#define AVCU_API_MAX_EXTRA_DATA_SIZE            32U

#define AVCU_API_SESSION_HANDLE_ILLEGAL         0xFFFFFFFF

#ifndef AVCU_API_MAX_CENC_INFO_SAMPLES
#define AVCU_API_MAX_CENC_INFO_SAMPLES          50U
#endif

/** @brief stream ID */
typedef uint32_t        AVCU_API_STREAM_ID;
#define AVCU_API_STREAM_ID_ILLEGAL              (0xFFFFFFFFU)   /*!< @brief Illegal stream id. */

/** @brief Handle to the context */
typedef uint32_t        AVCU_API_CONTEXT_HANDLE;
#define AVCU_API_CONTEXT_HANDLE_ILLEGAL         (0xFFFFFFFFU)   /*!< @brief Illegal handle. */

/* Time stamp is in milil seconds */
typedef uint32_t        AVCU_API_TIME_STAMP;
#define AVCU_API_TIME_STAMP_ILLEGAL             (0xFFFFFFFFU)   /*!< @brief Illegal timestamp. */

/** @brief Playback speed. */
typedef int32_t         AVCU_API_SPEED;
#define AVCU_API_SPEED_PAUSE 0
#define AVCU_API_SPEED_PLAY  1000

#define MAX_MSE_STREAMS     10U                                 /*!< @brief Maximum number of elementary streams per session. */

typedef int32_t         AVCU_API_TIME_OFFSET;

/** @brief Default frame rate */
#define AVCU_API_FRAME_RATE_INVALID              (float)0.0

/** @brief Content capabilities */
typedef uint32_t        AVCU_API_CONTEXT_CAPS ;
#define AVCU_API_CONTEXT_CAPS_CONTAINER_NONE                 0U
#define AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK                 1U
#define AVCU_API_CONTEXT_CAPS_HTTP_RANGE                    ((uint32_t)1 << 1)
#define AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE               ((uint32_t)1 << 2)
#define AVCU_API_CONTEXT_CAPS_HTTP_STALL                    ((uint32_t)1 << 3U)
#define AVCU_API_CONTEXT_CAPS_FREEZE_FRAME_ON_UNDERFLOW     ((uint32_t)1 << 4U) /*!< @brief Indicates that on video decoder underflow the last
                                                                                            decoded frame should remain displayed rather than
                                                                                            the screen being blanked. */
#define AVCU_API_CONTEXT_CAPS_TM_I_FRAME                    ((uint32_t)1 << 16) /*!< @brief Indicates that I-frame trick modes are available. */
#define AVCU_API_CONTEXT_CAPS_TM_PAUSE                      ((uint32_t)1 << 18)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_SLOW               ((uint32_t)1 << 19)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH     ((uint32_t)1 << 20)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X            ((uint32_t)1 << 21)
#define AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED     ((uint32_t)1 << 25)
#define AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START          ((uint32_t)1 << 26)
#define AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED      ((uint32_t)1 << 31)


#define AVCU_API_ID (1) /*!< @brief File id for avcu_api.h for creating specific statuses */

/** Error status definitions for entire AVCU components. Values are explicit and
in hexadecimal for easy reference when appear in DIAG traces. */
#ifndef AVCU_COMP_ID
#define AVCU_COMP_ID (100U)
#endif
#define AVCU_ERR_STAT(val, severity) (SYSTEM_MAKE_COMPONENT_STATUS(AVCU_COMP_ID, AVCU_API_ID, (severity), (val))) /*!< @brief RMF return status values */

/** @brief AVCU_API success return values. */
#define AVCU_API_STATUS_OK                                          (SYSTEM_MAKE_COMPONENT_STATUS(AVCU_COMP_ID, AVCU_API_ID, SEVERITY_NONE,0))
/** @brief AVCU_API failure return values. */
#define AVCU_API_STATUS_OPEN_FILE_FAILURE                           AVCU_ERR_STAT(0x1U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_FAILURE                                     AVCU_ERR_STAT(0x2U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_IO_ERROR                                    AVCU_ERR_STAT(0x3U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OS_FAILURE                                  AVCU_ERR_STAT(0x4U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_AVAIL_MEM                                AVCU_ERR_STAT(0x5U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_AVAIL_CONTEXT                            AVCU_ERR_STAT(0x6U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_ILLEGAL_PARAMETER                           AVCU_ERR_STAT(0x7U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_STREAM_SELECTED                          AVCU_ERR_STAT(0x8U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_EOF_REACHED                                 AVCU_ERR_STAT(0x9U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_READ_WHILE_STALLED                          AVCU_ERR_STAT(0xAU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NOT_SUPPORTED                               AVCU_ERR_STAT(0xBU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OS_TIMEOUT                                  AVCU_ERR_STAT(0xCU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_INVALID_URL                                 AVCU_ERR_STAT(0xDU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OPERATION_HALTED                            AVCU_ERR_STAT(0xEU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_OBJECT_REDIRECTED                           AVCU_ERR_STAT(0xFU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_ACCESS_FORBIDDEN                            AVCU_ERR_STAT(0x10U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_NOT_FOUND                           AVCU_ERR_STAT(0x11U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_GONE                                AVCU_ERR_STAT(0x12U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_SERVER_ERROR                                AVCU_ERR_STAT(0x13U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_IP_NETWORK_DOWN                             AVCU_ERR_STAT(0x14U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONNECTION_ERROR                            AVCU_ERR_STAT(0x15U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NAME_LOOKUP_FAILED                          AVCU_ERR_STAT(0x16U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_NO_AVAIL_SESSION                            AVCU_ERR_STAT(0x17U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_PTS_UNDEFINED                               AVCU_ERR_STAT(0x18U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_DECRYPTION_FAILED                   AVCU_ERR_STAT(0x19U, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_READ_DISK_ERROR                     AVCU_ERR_STAT(0x1AU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR    AVCU_ERR_STAT(0x1BU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_INDEX_RETRIEVAL_ERROR                       AVCU_ERR_STAT(0x1CU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_UNSUPPORTED_MEDIA_KEYSYSTEM                 AVCU_ERR_STAT(0x1DU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_INVALID_SOURCE_URL                          AVCU_ERR_STAT(0x1EU, SEVERITY_SEVERE)
#define AVCU_API_STATUS_INVALID_POSITION                            AVCU_ERR_STAT(0x1FU, SEVERITY_SEVERE)

/** @brief AVCU internal API failure return values. */
#define AVCU_API_STATUS_CDM_CREATE_DECRYPTER_INSTANCE_FAILURE       AVCU_ERR_STAT(0x30U, SEVERITY_SEVERE)

/** @brief Supported AV metadata format versions in CM buffer */
#define AVCU_METADATA_FORMAT_1              1

/** @brief Byte length of AV metadata entry in CM buffer (see metadata_entry_v1 below) */
#define AVCU_METADATA_FORMAT_1_LENGTH       80

#define AVCU_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION (25000)

#define AVCU_HTTP_ERROR_CODE_502 (502)

/** @brief As per spec period_id size not defined. As of now we using static size of 128 bytes.*/
#define AVCU_DASH_PERIOD_ID_SIZE 128

#define AVCU_ABR_MAX_STREAM_TYPE 3

/** @brief Stream types */
typedef enum AVCU_API_STREAM_TYPE_Tag
{
    AVCU_API_STREAM_TYPE_UNDEF    = 0U,
    AVCU_API_STREAM_TYPE_VIDEO    = 1U,     /*!< @brief video stream type */
    AVCU_API_STREAM_TYPE_AUDIO    = 2U,     /*!< @brief audio stream type */
    AVCU_API_STREAM_TYPE_SUBTITLE = 4U,     /*!< @brief subtitles stream type */
    AVCU_API_STREAM_TYPE_LAST     = 5U
}AVCU_API_STREAM_TYPE;

/** @brief coding types */
typedef enum AVCU_API_STREAM_ENCODING_TYPE_Tag
{
    AVCU_API_STREAM_ENCODING_TYPE_UNDEF         = 0,
    AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1       = 1,    /*!< @brief MPEG1 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2       = 2,    /*!< @brief MPEG2 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_AVC         = 3,    /*!< @brief AVC encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_VC1         = 4,    /*!< @brief VC1 encoding type*/
    AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP      = 5,    /*!< @brief VC1 AP encoding type*/
    AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2     = 6,    /*!< @brief MPEG4 Part 2 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V1 = 7,    /*!< @brief Microsoft MPEG4 V1 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V2 = 8,    /*!< @brief Microsoft MPEG4 V2 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V3 = 9,    /*!< @brief Microsoft MPEG4 V3 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV1     = 10,   /*!< @brief Microsoft WMV1 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV2     = 11,   /*!< @brief Microsoft WMV2 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V1 = 12,   /*!< @brief Sorenson V1 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V3 = 13,   /*!< @brief Sorenson V3 encoding type */
    AVCU_API_STREAM_ENCODING_TYPE_V_HEVC        = 14,   /*!< @brief HEVC encoding type */

    AVCU_API_STREAM_ENCODING_TYPE_A_MP1         = 0x100,
    AVCU_API_STREAM_ENCODING_TYPE_A_MP2         = 0x101,
    AVCU_API_STREAM_ENCODING_TYPE_A_MP3         = 0x102,
    AVCU_API_STREAM_ENCODING_TYPE_A_AAC         = 0x103,
    AVCU_API_STREAM_ENCODING_TYPE_A_AC3         = 0x104,
    AVCU_API_STREAM_ENCODING_TYPE_A_EAC3        = 0x105,
    AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1      = 0x106,
    AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2      = 0x107,
    AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO     = 0x108,
    AVCU_API_STREAM_ENCODING_TYPE_A_WMA_LOSSLESS= 0x109,
    AVCU_API_STREAM_ENCODING_TYPE_A_PCM         = 0x110,

    AVCU_API_STREAM_ENCODING_TYPE_S_DVD_SUBTITLE= 0x200,
    AVCU_API_STREAM_ENCODING_TYPE_S_DVB_SUBTITLE= 0x201,
    AVCU_API_STREAM_ENCODING_TYPE_S_TEXT        = 0x202,
    AVCU_API_STREAM_ENCODING_TYPE_S_XSUB        = 0x203,
    AVCU_API_STREAM_ENCODING_TYPE_S_SSA         = 0x204,
    AVCU_API_STREAM_ENCODING_TYPE_S_MOV_TEXT    = 0x205,
    AVCU_API_STREAM_ENCODING_TYPE_S_HDMV_PGS_SUBTITLE = 0x206,
    AVCU_API_STREAM_ENCODING_TYPE_S_DVB_TELETEXT= 0x207,
    AVCU_API_STREAM_ENCODING_TYPE_S_SRT         = 0x208,
    AVCU_API_STREAM_ENCODING_TYPE_S_TTML        = 0x209,
    AVCU_API_STREAM_ENCODING_TYPE_S_WEBVTT      = 0x210,

    AVCU_API_STREAM_ENCODING_TYPE_LAST          = 0x211
}AVCU_API_STREAM_ENCODING_TYPE;


typedef enum AVCU_API_PCM_ENDIAN_Tag
{
    AVCU_API_PCM_ENDIAN_BIG,
    AVCU_API_PCM_ENDIAN_LITTLE,
    AVCU_API_PCM_ENDIAN_NEUTRAL /* used for uint8_t / int8_t */
}AVCU_API_PCM_ENDIAN;


typedef enum AVCU_API_PCM_SIGN_Tag
{
    AVCU_API_PCM_SIGN_SIGNED,
    AVCU_API_PCM_SIGN_UNSIGNED,
    AVCU_API_PCM_SIGN_FLOAT
}AVCU_API_PCM_SIGN;

/** @brief Seek direction */
typedef enum AVCU_API_SEEK_DIRECTION_Tag
{
    AVCU_API_SEEK_DIRECTION_UNDEF         = 0U,
    AVCU_API_SEEK_DIRECTION_NEXT_KEY      = 1U,    /*!< @brief seek to the next key frame form the requested  time*/
    AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY  = 2U,    /*!< @brief seek to previous key frame form the requested time */
    AVCU_API_SEEK_DIRECTION_CURRENT       = 3U,    /*!< @brief seek to the requested time (also if not a key frame) */
    AVCU_API_SEEK_DIRECTION_LAST          = 4U
}AVCU_API_SEEK_DIRECTION;

/** @brief Streaming type of a session */
typedef enum AVCU_API_SOURCE_TYPE_Tag
{

    AVCU_API_SOURCE_TYPE_UNDEF                   = 0U,
    AVCU_API_SOURCE_TYPE_FRAME_INJECTION         = 1U,
    AVCU_API_SOURCE_TYPE_DOWNLOAD                = 2U,
    AVCU_API_SOURCE_TYPE_LAST                    = 3U
} AVCU_API_SOURCE_TYPE;

/** @brief Event types passed to session callback */
typedef enum AVCU_API_SESSION_EVENT_TYPE_Tag
{
    AVCU_API_SESSION_EVENT_TYPE_UNDEF                   = 0U,
    AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES     = 1U,
    AVCU_API_SESSION_EVENT_TYPE_UNRECOVERABLE_ERROR     = 2U,
    AVCU_API_SESSION_EVENT_TYPE_SEEK_STARTED            = 3U,
    AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED          = 4U,
    AVCU_API_SESSION_EVENT_TYPE_KEY_NOT_VALID           = 5U,
    AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_EXPIRED     = 6U,
    AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_NOT_FOUND   = 7U,
    AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_REALTIME_EXPIRED = 8U,
    AVCU_API_SESSION_EVENT_TYPE_DRM_RIGHTS_NOT_AVAILABLE= 9U,
    AVCU_API_SESSION_EVENT_TYPE_DRM_LIC_KEY_DECODE_FAILURE= 10U,
    AVCU_API_SESSION_EVENT_TYPE_CANCEL_SAMPLES_REQUEST     = 11U,
    AVCU_API_SESSION_EVENT_TYPE_ABR_ASSET_INFO          = 12U,
    AVCU_API_SESSION_EVENT_TYPE_EVENTSTREAM_INFO     = 13U,
    AVCU_API_SESSION_EVENT_TYPE_SELECT_STREAM_INFO     = 14U,
    AVCU_API_SESSION_EVENT_TYPE_PLAYBACK_PROGRESS_INFO  =   15U,
    AVCU_API_SESSION_EVENT_TYPE_LAST                    = 16U
} AVCU_API_SESSION_EVENT_TYPE;


/** @brief Event types passed to download status callback */
typedef enum AVCU_API_DOWNLOAD_EVENT_TYPE_Tag
{
    AVCU_API_DOWNLOAD_EVENT_TYPE_UNDEF                 = 0U,
    AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED,
    AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED,
    AVCU_API_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR,
    AVCU_API_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_FAILED,
    AVCU_API_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_FAILED,
    AVCU_API_DOWNLOAD_EVENT_TYPE_DISK_ERROR,
    AVCU_API_DOWNLOAD_EVENT_TYPE_LAST
} AVCU_API_DOWNLOAD_EVENT_TYPE;

typedef enum AVCU_API_SESSION_TYPE_Tag
{
    AVCU_API_SESSION_TYPE_UNDEF,
    AVCU_API_SESSION_TYPE_ABR_STREAMING,
    AVCU_API_SESSION_TYPE_DOWNLOAD,
    AVCU_API_SESSION_TYPE_PDL_PLAYBACK,
    AVCU_API_SESSION_TYPE_MSE_STREAMING
} AVCU_API_SESSION_TYPE;

/** @brief HDCP status */
typedef enum AVCU_API_HDCP_STATUS_Tag
{
    AVCU_API_HDCP_STATUS_ENGAGED = 0,        /*!< @brief hdcp status is engaged */
    AVCU_API_HDCP_STATUS_NOT_ENGAGED         /*!< @brief hdcp status is not engaged */
}AVCU_API_HDCP_STATUS;


typedef enum AVCU_API_ENCRYPTION_SCHEME_Tag
{
    AVCU_API_ENCRYPTION_SCHEME_UNDEF      = 0U,
    AVCU_API_ENCRYPTION_SCHEME_NONE       = 1U,     /*!< @brief clear content */
    AVCU_API_ENCRYPTION_SCHEME_AES_CTR    = 2U,     /*!< @brief encrypted content: AESCTR */
    AVCU_API_ENCRYPTION_SCHEME_AES_CBC    = 3U,     /*!< @brief encrypted content: AES CBC */
    AVCU_API_ENCRYPTION_SCHEME_AES_128    = 4U,     /*!< @brief encrypted content: AES 128 */
    AVCU_API_ENCRYPTION_SCHEME_LAST       = 5U
}AVCU_API_ENCRYPTION_SCHEME;

/** @brief video auto preview video selection pram cap */
typedef struct _AVCU_API_VIDEO_SELECTION_CAP{
    int             video_h_res;   /*!< @brief video horizontal resolution cap */
    int             video_v_res;   /*!< @brief vertical resolution cap */
    unsigned long   bitrate_cap;   /*!< @brief bitrate cap */  
}AVCU_API_VIDEO_SELECTION_CAP;

typedef struct AVCU_SecureSampleCMRegion_TAG
{
    uint32_t length;        /*!< @brief size of secure data video/audio */
    uint32_t region_offset; /* can be removed if not required */
    uint32_t regionID;      /*!< @brief secure cm region id video/audio */
    int mapperFD;           /*!< @brief cm mapper video/audio */
    int securecmfd;         /*!< @brief secure cm region video/audio */
    void *opaque_handle;    /*!< @brief secure data video/audio */
}AVCU_SecureSampleCMRegion;

#ifndef AVCU_METADATA_USE_V2

typedef struct AVCU_METADATA_V1_Tag
{
    uint32_t                        offset;                         /* Offset of first byte of sample in CM buffer */
    uint32_t                        length;                         /* Number of bytes in sample */
    uint32_t                        time_position;                  /* Position in stream in milli-seconds */
    uint32_t                        is_timeposition_accurate;       /* Non-zero if timePosition is accurate */
    uint32_t                        stream_id;                      /* stream id (unique ID for ES) */
    uint32_t                        stream_type;                    /* stream type, should use SYSTEM_STREAM_TYPE_XXXXX definitions in system_stream_types.h */
    uint32_t                        sample_duration;                /* Frame/sample duration in ms */
    uint8_t                         language[4];                    /* ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined) */
    uint32_t                        extra_data_dize;                /* extraData size */
    uint8_t                         extra_data[32];                 /* buffer containing extradata. */

    union
    {
        struct
        {
            uint32_t                sample_rate;                    /* Samples per second */
            uint32_t                channels_num;                   /* Number of channels */
        } audio;

        struct
        {
            uint32_t                width;                          /* Video width in pixels */
            uint32_t                height;                         /* Video height in pixels */
        } video;
    } stream;
} AVCU_METADATA_V1;

#else

#ifdef AVCU_ABR_METADATA_HANDLING
typedef struct AVCU_METADATA_V2_Tag
{
    uint32_t                        offset;                         /* Offset of first byte of sample in CM buffer */
    uint32_t                        length;                         /* Number of bytes in sample */
    uint32_t                        time_position;                  /* Position in stream in milli-seconds */
    uint32_t                        is_timeposition_accurate;       /* Non-zero if timePosition is accurate */
    uint32_t                        stream_id;                      /* stream id (unique ID for ES) */
    uint32_t                        stream_type;                    /* stream type, should use SYSTEM_STREAM_TYPE_XXXXX definitions in system_stream_types.h */
    uint32_t                        sample_duration;                /* Frame/sample duration in ms */
    uint8_t                         language[4];                    /* ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined) */
    uint32_t                        extra_data_dize;                /* extraData size */
    uint32_t                        num_of_samples;                 /* Number of Samples for which the cenc_info should be parsed */
    uint8_t                         extra_data[32];                 /* buffer containing extradata: First 8 bytes of this array is used to store dash segment timeline. */

    union
    {
        struct
        {
            uint32_t                sample_rate;                    /* Samples per second */
            uint32_t                channels_num;                   /* Number of channels */
            uint64_t                bitrate;                        /* bitrate of the stream in bps */
        } audio;

        struct
        {
            uint32_t                width;                          /* Video width in pixels */
            uint32_t                height;                         /* Video height in pixels */
            uint64_t                bitrate;                        /* bitrate of the stream in bps */
        } video;
    } stream;
    uint8_t                 period_id[AVCU_DASH_PERIOD_ID_SIZE]; /* Period ID 128bytes*/
    uint32_t                period_length;  /* Length of the Period id */
    uint8_t                 is_last_packet_of_period;  /* Last packet of the period or segment if linear*/
    uint8_t                 unused_member[3];  /* unused member. Word align purpose we added this.*/

    AVCU_SecureSampleCMRegion        *sampleRegionInfo;
    AVCU_API_ENCRYPTION_SCHEME        encryption_scheme;

    struct
    {
        uint32_t                        keyIdOffset;                    /* Offset to the location of the Key Id */
        uint32_t                        keyIdLen;                       /* Length of Key Id */
        uint32_t                        initVectorOffset;               /* Offset to the location of the initialization vector */
        uint32_t                        initVectorLen;                  /* Length of initialization vector */
        uint32_t                        subSampleInfoOffset;            /* Offset to the location of the sub sample info table */
        uint32_t                        subSampleInfoLen;               /* Length of sub-sample Info table */
    }cenc_info[AVCU_API_MAX_CENC_INFO_SAMPLES];
} AVCU_METADATA_V2;

#else
typedef struct AVCU_METADATA_V2_Tag
{
    uint32_t                        offset;                         /* Offset of first byte of sample in CM buffer */
    uint32_t                        length;                         /* Number of bytes in sample */
    uint32_t                        time_position;                  /* Position in stream in milli-seconds */
    uint32_t                        is_timeposition_accurate;       /* Non-zero if timePosition is accurate */
    uint32_t                        stream_id;                      /* stream id (unique ID for ES) */
    uint32_t                        stream_type;                    /* stream type, should use SYSTEM_STREAM_TYPE_XXXXX definitions in system_stream_types.h */
    uint32_t                        sample_duration;                /* Frame/sample duration in ms */
    uint8_t                         language[4];                    /* ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined) */
    uint32_t                        extra_data_dize;                /* extraData size */
    uint8_t                         extra_data[32];                 /* buffer containing extradata. */

    union
    {
        struct
        {
            uint32_t                sample_rate;                    /* Samples per second */
            uint32_t                channels_num;                   /* Number of channels */
        } audio;

        struct
        {
            uint32_t                width;                          /* Video width in pixels */
            uint32_t                height;                         /* Video height in pixels */
        } video;
    } stream;
    uint32_t                        keyIdOffset;                    /* Offset to the location of the Key Id */
    uint32_t                        keyIdLen;                       /* Length of Key Id */
    uint32_t                        initVectorOffset;               /* Offset to the location of the initialization vector */
    uint32_t                        initVectorLen;                  /* Length of initialization vector */
    uint32_t                        subSampleInfoOffset;            /* Offset to the location of the sub sample info table */
    uint32_t                        subSampleInfoLen;               /* Length of sub-sample Info table */
} AVCU_METADATA_V2;
#endif
#endif

/** @brief AVCU_API_SESSION_CREATION_INFO Data returned on creation of a new session */
typedef struct AVCU_API_SESSION_CREATION_INFO_Tag
{
    uint32_t                sessionHandle;
    uint32_t                deviceInstance;                     /*!< @brief the device instance of contiguous memory device */
    uint32_t                deviceInstanceEncryptedCm; /*!< @brief the device instance of contiguous memory device (in which encrypted content is shared with VGDRM and CDI for decryption) */
    uint32_t                regionId;                           /*!< @brief the Region ID within contiguous memory device */
    SYSTEMLOCATOR_Handle    url;                                /*!< @brief URL assigned to this session, in form mse://... */
    SYSTEMLOCATOR_Handle    download_dir;              /*!< @brief Download Director assigned to this session (applicable for playback from disk) */
    uint8_t                 isSecure;                           /*!< @brief the flag indicate, use secure video pipeline for playback */
    uint32_t                thumbnailSeekInterval;              /*!< @brief the time interval to jump between each frame in Thumbnail scrubbing*/
    AVCU_API_VIDEO_SELECTION_CAP videoSelectionCap;             /*!< @brief preferred resolution/bitrate cap for auto video preview*/
    bool                    isThumbnailScrubbingActive;         /*!< @brief Thumbnail scrubbing is required or not */
} AVCU_API_SESSION_CREATION_INFO;

/** @brief AVCU_AUDIO_FLUSH_DATA Data required to invalidate old audio after audio change */
typedef struct AVCU_AUDIO_FLUSH_DATA_Tag
{
    uint32_t                sampleNumberToIgnore;               /*!< @brief the sample number until which Audio Samples of previous language are to b ignored */
    uint32_t                requestID;                          /*!< @brief the request ID until which Audio Samples are to be ignored */
    uint32_t                position;                           /*!< @brief the position at the time at which the audio flush was called  */
} AVCU_AUDIO_FLUSH_DATA;

/** @brief A structure containing the ABR URI */
typedef struct AVCU_API_ABR_URI_Tag
{
    uint16_t streamID;
    const char *uri;
} AVCU_API_ABR_URI;

/** @brief A structure containing the ABR SUBCHANNEL */
typedef struct AVCU_API_ABR_SUBCHANNEL_Tag
{
    int canBeSelected;
    unsigned long bitrateKbps;
    const char *name;
} AVCU_API_ABR_SUBCHANNEL;

/* Asset Information */

/** !!! Note: Any change in this enum needs modifications in
 * PLAYER_ASSET_TYPE in apiplay.h.
 * @brief An enumeration of ABR asset types. */
typedef enum AVCU_API_ABR_ASSET_TYPE_Tag{
    AVCU_API_ABR_ASSET_TYPE_UNDEFINED,
    /** The asset type is a live asset. */
    AVCU_API_ABR_ASSET_TYPE_LIVE,
    /** The asset type is a VOD asset. */
    AVCU_API_ABR_ASSET_TYPE_VOD,
    /** The asset has a fixed start point, but the duration is growing. */
    AVCU_API_ABR_ASSET_TYPE_GROWING_VOD
}AVCU_API_ABR_ASSET_TYPE;

typedef struct AVCU_API_ABR_SEGMENT_RANGE_Tag{
    bool valid;          ///< Will be false if structure is not intended segment range for a stream
    unsigned long start; ///< Start index of the segment range.
    unsigned long end;   ///< End index of the segment range.
}AVCU_API_ABR_SEGMENT_RANGE;

typedef struct _AVCU_ABR_PLAYLIST_STATS {
    AVCU_API_ABR_ASSET_TYPE     assetType;             ///< Assest type Live or VOD
    unsigned long      downloadElapsedTime;   ///< Time taken in Playlist file download
    union{
        struct _dash
        {
            uint64_t    publishTime;          /// publishTime attribute from MPD file.
        } dash;
        struct _hls
        {
            // TBD
        } hls;
    }attrib;                                  ///< Union for DASH or HLS playlist specific attribute
} AVCU_ABR_PLAYLIST_STATS;

/** @brief A structure containing the ABR statistics */
typedef struct AVCU_API_ABR_STATISTICS_Tag {
    uint32_t bufferLevelBytes;                 /*!< @brief buffer level in bytes */
    uint32_t bufferDuration;                   /*!< @brief buffer duration in milliseconds */
    uint32_t bufferFullnessPercentage;         /*!< @brief how full the circular ABR buffer is as a percentage */
    uint32_t observedBitrate;                  /*!< @brief currently observed bitrate, subject to averaging  */
    uint32_t downloadedChunkNo;                /*!< @brief the number of last downloaded chunk */
    uint32_t decoderChunkNo;                   /*!< @brief the number of the chunk currently being delivered out of the library  */
    uint32_t downloadedChunkSize;              /*!< @brief size of the last downloaded chunk in bytes  */
    uint32_t decoderChunkSize;                 /*!< @brief size of the chunk being delivered out of the library  */
    uint32_t downloadedChunkBitrate;           /*!< @brief the content rate of the last downloaded chunk, according to playlist  */
    uint32_t decoderChunkBitrate;              /*!< @brief rate of the chunk being delivered out of the library  */
    uint32_t downloadedChunkObservedBitrate;   /*!< @brief content rate averaged for the downloaded chunk, calculated using the PCR  */
    uint32_t decoderChunkObservedBitrate;      /*!< @brief content rate averaged for the chunk that is being delivered out of the library, calculated using the PCR */
    uint32_t initialBufferingAmountMs;         /*!< @brief the amount of data acquired before allowing playback to start  */
    uint32_t acquiredByteCount;                /*!< @brief the number of bytes acquired since the last tune/random access attempt  */
    AVCU_API_ABR_URI *activeUriList;           /*!< @brief the list of active URIs (note: this must be copied before callback returns) */
    uint32_t activeUriListLength;              /*!< @brief number URIs on the list */
    AVCU_API_ABR_SUBCHANNEL *subChannelList;   /*!< @brief the list of available subchannels (note: this must be copied before callback returns) */
    uint32_t subChannelListLength;             /*!< @brief number subchannels on the list */
    uint32_t downloadProgressPercentage;       /*!< @brief percentage of asset downloaded (fn(last_delivered_pts, asset_duration)) */
    AVCU_API_ABR_SEGMENT_RANGE segmentRanges[AVCU_ABR_MAX_STREAM_TYPE]; /*!< V/A/S stream start and end segment number available in downloaded manifest */
    uint32_t downloadElapsedTime[AVCU_ABR_MAX_STREAM_TYPE]; /*!< Time taken in Video/Audio/Subtitle segment download */
    AVCU_ABR_PLAYLIST_STATS playlistStats;     /*!< @brief Playlist related data like assetType,publishTime,donwloadTime etc for DASH or HLS protocol */
} AVCU_API_ABR_STATISTICS;

/** @brief An union containing the statistics */
typedef union AVCU_API_STATISTICS_Tag {
    AVCU_API_ABR_STATISTICS abr;
} AVCU_API_STATISTICS;

typedef struct AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO_Tag
{
    unsigned char *attrId;
    uint32_t attrIdLength;
    unsigned char *attrValue;
    uint32_t attrValueLength;
} AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO;

/* Below structure can  be used to represent eventstream for DASH playback. */
typedef struct AVCU_DATE_RANGE_INFO_Tag
{
    unsigned char *classId;
    uint32_t classIdLength;
    unsigned char *id;
    uint32_t idLength;
    unsigned char *classIdValue;
    uint32_t classIdValueLength;
    uint64_t startOffset;
    uint64_t endOffset;
    AVCU_DATE_RANGE_INSTANCE_PARAMS_INFO *dateRangeParams;
    uint32_t dateRangeParamsCount;
} AVCU_DATE_RANGE_INFO;

/* eventstream Info */
typedef struct AVCU_API_EVENTSTREAM_INFO_Tag
{
    AVCU_DATE_RANGE_INFO *dateRangeInfo; /*!< It can be tracking event or adbreak. */
    uint32_t dateRangeCount;
    uint64_t segmentStartTime;
} AVCU_API_EVENTSTREAM_INFO;

/* Below structure can  be used to represent iframe segment list and iframe init URI for DASH playback. */
typedef struct AVCU_IFRAME_SEGMENT_INIT_INFO_Tag
{
    uint32_t segmentListStartIndex; ///< Start index within ABR_IFRAME_SEGMENT_INFO list.
    uint32_t segmentListCount;      ///< Count from the start index.
    uint64_t duration;              ///< Duration of the period within the asset.
    unsigned char* uri;             ///< Init URI of that period.
    uint32_t uriLength;             ///< URI length.
    uint64_t segmentId;
} AVCU_IFRAME_SEGMENT_INIT_INFO;

typedef struct AVCU_IFRAME_SEGMENT_INFO_Tag
{
    uint64_t targetOffset;        ///< Time offset in milli sec to which this Segment Id is mapped. Eg: 0 10000          20000         30000
    uint64_t segmentId;           ///< The actual Segment ID.                                       Eg: 0 2              3             5
    uint64_t timeUntilSegment;    ///< Time in milli sec until the start of this segment.           Eg: 0 12000          18000         30000
                                  ///< (above examples are for a preferred seekInterval of 10sec(10000ms) and with iframe segmet duration 6sec(6000ms)
} AVCU_IFRAME_SEGMENT_INFO;

typedef struct AVCU_API_IFRAME_INFO_Tag
{
    AVCU_IFRAME_SEGMENT_INFO *iframeSegmentList;//< iframe Segment list array
    uint32_t iframeSegmentListCount;      //< Segment list array size.
    AVCU_IFRAME_SEGMENT_INIT_INFO *iframeSegmentInitList;//< Init Segment List
    uint32_t iframeSegmentInitCount; //< Init Segment array size.
} AVCU_API_IFRAME_INFO;

/** @brief A structure containing information about the asset being played. */
typedef struct AVCU_API_ABR_ASSET_INFO_Tag
{
    AVCU_API_ABR_ASSET_TYPE assetType;          /*!< @brief The type of the asset being played. */
    uint32_t                assetDurationMs;    /*!< @brief The duration of the asset in milliseconds. */
    uint32_t                trickModeAvailable; /*!< @brief Indication of whether trick modes are available. */
    AVCU_API_EVENTSTREAM_INFO eventStreamInfo;  /*!< @brief This will carry eventstream information of the asset. */
    AVCU_API_IFRAME_INFO iframeInfo;            /*!< @brief This will carry iframe init segment urls of the asset. */
} AVCU_API_ABR_ASSET_INFO;

/** @brief An union containing the asset info */
typedef union AVCU_API_ASSET_INFO_Tag {
    AVCU_API_ABR_ASSET_INFO abr; /*!< Data related to an ABR asset. */
} AVCU_API_ASSET_INFO;

typedef struct AVCU_API_TNL_DECODE_REQUEST_Tag
{
    uint32_t startSegmentNumber;
    uint32_t segmentCount;
    uint32_t frameLimit;
    char* initSegmentPath;
    char* segmentFileNamePrefixWithPath;
    char* segmentFileNameSuffix;
    char* decodedIframeFileNamePrefixWithPath;
    char* decodedIframeFileNameSuffix;
    uint32_t width;
    uint32_t height;
} AVCU_API_TNL_DECODE_REQUEST;

typedef enum _AVCU_ABR_URI_REQUEST_TYPE {
    /* For requesting urls for some continuous set of segments in the segment list map. */
    AVCU_ABR_URI_RANGE_REQUEST = 0,
    /* For requesting urls of random segmenst in the segment list map. */
    AVCU_ABR_URI_INDEX_LIST_REQUEST = 1
} AVCU_ABR_URI_REQUEST_TYPE;

typedef struct AVCU_API_TNL_IFRAME_DETAILS_REQUEST_Tag
{
    AVCU_ABR_URI_REQUEST_TYPE requestType;
    unsigned long startSegmentId;/* This is the segmentId of the first expected iframe url from abr. */
    uint32_t count;
    uint32_t requestId;/* Up to these are the input parameters exppected by ABR. */
    uint32_t segmentUrlListCount;
    uint32_t segmentUrlFilledCount;
    uint32_t sizeAllocatedForSingleUrl;
    char * segmentUrlList;
} AVCU_API_TNL_IFRAME_DETAILS_REQUEST;

typedef struct AVCU_API_TNL_POSITION_REQUEST_Tag
{
    uint32_t position;      /* In msecs */
} AVCU_API_TNL_POSITION_REQUEST;


/** @brief An enumeration of position types */
typedef enum AVCU_API_POSITION_TYPE_Tag {
    /**
     * The seek request or position query is relative to the start of the asset.
     *  - For live, the start point is considered the point of first tuning and
     *    the seek request can be a negative or positive value.
     *  - For VOD, the start point is considered the start of the asset and the
     *    seek request can only be a positive value.
     *  - The start point used can be overriden in HLS content by using an
     *    EXT-X-START:TIME-OFFSET tag in the playlist.
     */
    AVCU_API_POSITION_START_POINT,

    /**
     * The seek request or position query is relative to the end of the current
     * asset or live point. Seek values for both VOD and live must always be a
     * zero or negative value.
     */
    AVCU_API_POSITION_END_POINT,

    /**
     * The seek request or position query is relative to the current position in
     * the stream.  This allows jump forward or backward from the current position.
     */
    AVCU_API_POSITION_RELATIVE,

    /**
     * The seek request or position query is relative to the start of the review buffer.
     *  - For live, the review buffer start point is the chunk of the review buffer
     *    available on the CDN as indicated in the pointer file.
     *  - For VOD, the review buffer start point is considered the start of the
     *    asset.
     * For both asset types the seek request can only be a positive value.
     */
    AVCU_API_POSITION_REVIEW_BUFFER_START,

    /**
     * The seek request or position query is relative to the start of the current
     * asset.  This allows restarting of the current asset when joining a channel.
     * After the first call, seeks with the API should use ABR_POSITION_RELATIVE,
     * to prevent a seek jumping to the next asset if the current one expires.
     */
    AVCU_API_POSITION_RESTART
}AVCU_API_POSITION_TYPE;


/** @brief Payload of AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES event */
/*

Example format of CM buffer
===========================
Layout may be different but if offset/lengths are respected by client this doesn't matter. AVCU will track memory usage and request additional
samples when suitable free memory is available and any heuristics are met, e.g. requesting multiple samples at a time to reduce overheads.
Client should only write complete samples to CM and if not all requested samples fit in buffer then send as many as possible. The other samples
should be queued up and sent in subsequent requests.

Base (offset=0) -->    +--------+
                       |        |
                       |        |
                       +--------+   <---   sampleSegmentOffset
                       |        |
                       |        |
                       |        |
                       |        |
                       |        |
                       |        |
                       +--------+   <---   (sampleSegmentOffset + sampleSegmentLength)
                       |        |
                       |        |
                       |        |
                       +--------+   <---   metadataSegmentOffset
                       | md[0]  |
                       +--------+   <---   metadataSegmentOffset + metadataEntryLength
                       | md[1]  |
                       +--------+   <---   metadataSegmentOffset + metadataEntryLength*2
                       | md[2]  |
                       +--------+   <---   metadataSegmentOffset + metadataEntryLength*3
                       | md[3]  |
                       +--------+   <---   metadataSegmentOffset + metadataEntryLength*4
                       |        |
                       |        |
End of CM -->          +--------+




CM format of metadata entry version 1 (int types use native platform format)
=====================================

metadata_entry_v1
{
    uint32_t                        offset;                         # Offset of first byte of sample in CM buffer
    uint32_t                        length;                         # Number of bytes in sample
    uint32_t                        time_position;                  # Position in stream in milli-seconds
    uint32_t                        is_timeposition_accurate;       # Non-zero if timePosition is accurate
    uint32_t                        stream_id;                      # stream id (unique ID for ES)
    uint32_t                        stream_type;                    # stream type, should use SYSTEM_STREAM_TYPE_XXXXX definitions in system_stream_types.h
    uint32_t                        sample_duration;                # Frame/sample duration in ms
    uint8_t                         language[4];                    # ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined)
    uint32_t                        extra_data_dize;                # extraData size
    uint8_t                         extra_data[32];                 # buffer containing extradata.

    if IS_AUDIO(streamType)
    {
        uint32_t                    sample_rate;                    # Samples per second
        uint32_t                    channels_num;                   # Number of channels
    }
    else IS_VIDEO(streamType)
    {
        uint32_t                    width;                          # Video width in pixels
        uint32_t                    height;                         # Video height in pixels
    }
}

 */
typedef struct AVCU_API_REQUEST_SAMPLES_PAYLOAD_Tag
{
    uint32_t        formatVersion;                      /*!< @brief Data format of payload member. Note: only version 1 currently supported */
    uint32_t        requestId;                          /*!< @brief Identifier for this request, should be passed in corresponding callback to AVCU_API_SessionSendSamples() */
    uint32_t        numSamples;                         /*!< @brief Maximum number of samples to fetch */

    union
    {
        struct
        {
            uint32_t        sampleSegmentOffset;                /*!< @brief Offset of sample segment in CM, will be uint32_t aligned */
            uint32_t        sampleSegmentLength;                /*!< @brief Length in bytes of sample segment in CM */

            uint32_t        metadataSegmentOffset;              /*!< @brief Base offset of metadata segment in CM. Additional segments will be at metadataEntryLength intervals. uint32_t aligned */
            uint32_t        metadataEntryLength;                /*!< @brief Byte length of 1 metadata entry */
        } V1;
    } payload;
} AVCU_API_REQUEST_SAMPLES_PAYLOAD;

/** @brief Payload of AVCU_API_SESSION_EVENT_TYPE_SEEK_STARTED and AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED events */
typedef struct AVCU_API_SEEK_PAYLOAD_Tag
{
    int32_t        position;                      /*!< @brief The seek position */
} AVCU_API_SEEK_PAYLOAD;


/** @brief Event types passed to session callback */
typedef enum AVCU_API_STREAM_STATUS_Tag
{
       AVCU_API_STREAM_STATUS_UNDEF                    = 0U,
       AVCU_API_STREAM_STATUS_OK                       = 1U,  /*! @brief Continue processing stream normally */
       AVCU_API_STREAM_STATUS_EOS                      = 2U,  /*! @brief End of stream - no more data available */
       AVCU_API_STREAM_STATUS_FAILURE                  = 3U,  /*! @brief Read error - no more data available */
       AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS         = 4U,  /*! @brief Seek operation underway, no more data available from old location but data will be available once seek operation has completed  */
       AVCU_API_STREAM_STATUS_DESTROYING               = 5U,  /*! @brief Destroy operation starting, no more data available and do not request more  */
       AVCU_API_STREAM_STATUS_ILLEGAL_DATA             = 6U,  /*! @brief Error in samples/metadata detected, session will enter irrecoverable error state */
       AVCU_API_STREAM_STATUS_LAST                     = 7U
} AVCU_API_STREAM_STATUS;


/** @brief A structure containing data for a session */
typedef struct AVCU_API_SESSION_EVENT_Tag
{
    AVCU_API_SESSION_EVENT_TYPE eventType;
    union {
        AVCU_API_REQUEST_SAMPLES_PAYLOAD    requestSamples;     /*!< @brief if eventType==AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES */
        AVCU_API_SEEK_PAYLOAD                   seek;               /*!< @brief if eventType==AVCU_API_SESSION_EVENT_TYPE_SEEK_STARTED or AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED */
    } payload;
} AVCU_API_SESSION_EVENT;

typedef struct AVCU_API_ERROR_STATUS_Tag
{
    SYSTEM_STATUS status;
    uint32_t error_code; /* http error code for vod streaming and disk error for offline playback */
} AVCU_API_ERROR_STATUS;

/** @brief A structure representing the triplet selected streams. Each of the streams can be AVCU_STREAM_ID_ILLEGAL,
*   meaning that there is no such stream type in the selection. */
typedef struct AVCU_API_SELECTED_STREAM_Tag
{
    AVCU_API_STREAM_ID audioStreamId;           /*!< @brief the selected audio stream id */
    AVCU_API_STREAM_ID videoStreamId;           /*!< @brief the selected video stream id */
    AVCU_API_STREAM_ID subtitleStreamId;        /*!< @brief the selected subtitles stream id */
} AVCU_API_SELECTED_STREAM;

/** @brief A structure representing get elementary stream details from core */
typedef struct AVCU_API_CORE_SELECTED_STREAM_Tag
{
    AVCU_API_SELECTED_STREAM selected_streams;
    void* user_data;
} AVCU_API_CORE_SELECTED_STREAM;

/** @brief A structure representing the elementary stream parameters */
typedef struct AVCU_API_ES_PARAMS_Tag
{
    AVCU_API_STREAM_ID              streamId;                           /*!< @brief stream id */
    AVCU_API_STREAM_TYPE            streamType;                         /*!< @brief stream type */
    AVCU_API_STREAM_ENCODING_TYPE   encodingType;                       /*!< @brief encoding type */
    char                            language[AVCU_API_LANG_CODE_SIZE];  /*!< @brief ISO 639-2/B 3-letter language code followed by NULL (empty string if undefined) */

    /* audio / video params */
    uint32_t                        extraDataSize;                  /*!< @brief extradata size */
    void                            *pExtraData;                        /*!< @brief pointer to extradata */
    float                           frame_rate;

    /* video params */
    uint16_t                        width;                              /*!< @brief width */
    uint16_t                        height;                             /*!< @brief height */

    /* audio params */
    AVCU_API_PCM_SIGN               sign;
    AVCU_API_PCM_ENDIAN             endian;
    uint32_t                        sample_rate;
    uint32_t                        sample_size;
    uint32_t                        channels_num;
}AVCU_API_ES_PARAMS;

/** @brief A structure representing the stream info */
typedef struct AVCU_API_STREAM_INFO_Tag
{
    AVCU_API_CONTEXT_CAPS       contextCaps;
    uint32_t                    esNumber;                           /*!< @brief number of elementary streams */
    AVCU_API_ES_PARAMS          esArray[AVCU_API_MAX_ES_IN_STREAM]; /*!< @brief array of elementary streams */
}AVCU_API_STREAM_INFO;

typedef void* AVCU_API_PARAM_USER_DATA;
typedef xint64_t AVCU_API_PARAM_FILE_SIZE;
typedef uint32_t AVCU_API_PARAM_FILE_DURATION;
typedef uint32_t AVCU_API_PARAM_INITIAL_POSITION;
typedef char* AVCU_API_PARAM_DLNA_PCM_MIME_TYPE;
typedef char* AVCU_API_PARAM_DLNA_ADDITIONAL_INFO;
typedef char* AVCU_API_PARAM_DOWNLOAD_DIRECTORY;
typedef void(*AVCU_API_PARAM_ERROR_NOTIFY_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status);
typedef void(*AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_ERROR_STATUS *error_status);
typedef void(*AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_DOWNLOAD_EVENT_TYPE event, uint32_t status_code);
typedef void(*AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_STATISTICS *statistics);
typedef void(*AVCU_API_PARAM_NEW_PERIOD_STREAM_UPDATE_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_SELECTED_STREAM selectedStreamsInfo, AVCU_API_STREAM_INFO *streamInfo);
typedef void(*AVCU_API_PARAM_NEW_PERIOD_ASYNC_STREAM_SELECTION_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_STREAM_INFO *streamInfo);
typedef void(*AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_ASSET_INFO *statistics);
typedef SYSTEM_STATUS (*AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC) (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, xint64_t *pts);
typedef SYSTEM_STATUS (*AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC)           (SYSTEMLOCATOR_Handle content_locator, void **pdl_playback_user_data);
typedef SYSTEM_STATUS (*AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC) (void *pdl_playback_user_data, char *p_content_uri, uint32_t content_uri_size);
typedef void          (*AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC)            (void *pdl_playback_user_data);




typedef void(*AVCU_API_SESSION_CB_FUNC) (uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

typedef void (* AVCU_API_SessionCallback)(uint32_t sessionHandle,
                                                const void *userData,
                                                AVCU_API_SESSION_EVENT_TYPE eventType,
                                                const uint8_t *eventData,
                                                uint32_t eventLen);
/** @brief Set AVCU session callback.
 *  @param[in] avcuSessionHandle AVCU session handle
 *  @param[in] userData            - User Data
 *  @param[in] sessionCallback     - A callback from AVCU once it receives eventstream/asset details callback
 *                                  from abr
 *  @retval #AVCU_API_STATUS_OK if completed successfully
 *  @retval #AVCU_API_STATUS_FAILURE if failed
 */

SYSTEM_STATUS AVCU_API_RegisterSessionCallback(uint32_t avcuSessionHandle,
                                       void *userData,
                                       AVCU_API_SessionCallback sessionCallback);

/** @brief  structure representing the parameters bag */

typedef struct AVCU_API_PARAM_BAG_Tag
{
    AVCU_API_PARAM_USER_DATA                user_data;
    AVCU_API_PARAM_FILE_SIZE                file_size;
    AVCU_API_PARAM_FILE_DURATION            file_duration;
    AVCU_API_PARAM_DLNA_PCM_MIME_TYPE       dlna_pcm_mime_type;
    AVCU_API_PARAM_DLNA_ADDITIONAL_INFO     dlna_additional_info;
    AVCU_API_PARAM_INITIAL_POSITION         initial_position;

    AVCU_API_ABR_ASSET_TYPE                 abr_asset_type;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC        error_notify_func;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX    error_notify_func_ex;
    AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC   statistics_notify_func;
    AVCU_API_PARAM_NEW_PERIOD_STREAM_UPDATE_FUNC          new_period_update_func;
    AVCU_API_PARAM_NEW_PERIOD_ASYNC_STREAM_SELECTION_FUNC     new_period_async_stream_select_func;
    AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC   asset_info_notify_func;
    AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC get_last_displayed_pts_func;
    AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC  download_event_notify_func;

    AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC           pdl_playback_start_func;
    AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC pdl_playback_resolve_locator_func;
    AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC            pdl_playback_stop_func;

}AVCU_API_PARAM_BAG;

/** @brief A structure representing the elementary stream parameters */
typedef struct AVCU_API_ES_STREAM_INFO_Tag
{
    AVCU_API_STREAM_ID  streamId;                           /*!< @brief stream id */
    uint32_t            streamType;                         /*!< @brief stream type, use SYSTEM_STREAM_TYPE_XXXXX definitions in system_stream_types.h */
    uint32_t            width;                              /*!< @brief video resolution max width */
    uint32_t            height;                             /*!< @brief video resoltuion max height */
}AVCU_API_ES_STREAM_INFO;

/** @brief A structure representing a frame in a stream */
typedef struct AVCU_API_FRAME_Tag
{
    AVCU_API_STREAM_TYPE    streamType;       /*!< @brief the stream id to which the frame belongs */
    AVCU_API_STREAM_ID      streamId;       /*!< @brief the stream id to which the frame belongs */
    AVCU_API_TIME_STAMP     timePosition;   /*!< @brief Position in stream - in milli seconds */
    void                    *pBuffer;       /*!< @brief buffer that contains the frame row data */
    uint32_t                bufferSize;     /*!< @brief the frame row data buffer size */

    uint8_t                 is_timeposition_accurate; /*!< @brief indicates if frame time position is accurate */
    uint8_t                 is_last_packet_of_period; /*!< @brief to identify the last packet of the period or segment if linear */
    uint64_t                dash_segStarttime; /*!< @brief segment start time of dash segments */
    uint64_t                bitrate;         /*!< @brief bitrate of the stream in bps */
    uint32_t                width;           /*!< @brief width/horizontal resolution of frame */
    uint32_t                height;          /*!< @brief height/vertical resolution of frame */
    uint32_t                period_length; /*!< @brief segment start time of dash segments */
    uint8_t                 period_id[AVCU_DASH_PERIOD_ID_SIZE]; /*!< @brief segment start time of dash segments */
    AVCU_SecureSampleCMRegion avcu_svp_info;    /*! < @brief secure video pipeline information */
}AVCU_API_FRAME;

 /** @brief A structure representing the CMD device Info */
typedef struct AVCU_API_ENCRYPTED_CMD_DEVICE_INFO_Tag
{
    uint32_t encryptedRegionSize;       /* Region size of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    uint8_t  *encryptedCmRegion;        /* Region of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    uint32_t encryptedDeviceInstance;   /* Device instance of CM in which encrypted content is shared with VGDRM and CDI for decryption */
}AVCU_API_ENCRYPTED_CMD_DEVICE_INFO;

typedef struct AVCU_API_REQUEST_HEADER_INFO_Tag
{
    uint32_t http_header_len;   /* http header len */
    char *header;               /* http header */
}AVCU_API_REQUEST_HEADER_INFO;

typedef struct AVCU_API_REQUEST_HEADERS_PARAMS_Tag
{
    uint32_t num_of_header_info;                    /* Number of http header params in the list */
    AVCU_API_REQUEST_HEADER_INFO *http_header_info; /* Http header list */
}AVCU_API_HTTP_REQUEST_HEADERS_PARAMS;

/* !!! Note: Any change in this structure needs modifications in
 * PLAY_STATUS_INFO (apiplay.h) and PLAYER_PLAY_STATUS_INFO (uplayer.h)
 */
typedef struct AVCU_API_PLAY_STATUS_INFO_Tag
{
    bool        is_drm_content;                        /* < ! \brief  Boolean indicate whether content is encrypted or not > */
    uint32_t    total_segment_response_time;           /* < ! \brief  Total segment download response time for all component streams  (Audio/Video/Subtitle) > */
    uint32_t    total_segment_size;                    /* < ! \brief  All ES components downloaded segment bytes > */
    uint32_t    playback_bandwidth;                    /* < ! \brief  Current Observed Bandwidth > */
    double      average_segment_size;                  /* < ! \brief  Average segment size for all the component streams  (Audio/Video/Subtitle) > */
    double      average_segment_time;                  /* < ! \brief  Average of total segment response time for all component streams from last play status > */
    double      average_segment_response_time;         /* < ! \brief  Average response time for all the video segments – (In case of HLS, it will be Video &Audio) > */
}AVCU_API_PLAY_STATUS_INFO;

/** @brief Type of Segment being downloaded */
typedef enum AVCU_API_DOWNLOAD_SEGMENT_TYPE_Tag
{
    AVCU_API_DOWNLOAD_SEGMENT_TYPE_UNDEF        = 0U,
    AVCU_API_DOWNLOAD_SEGMENT_TYPE_MEDIA        = 1U,
    AVCU_API_DOWNLOAD_SEGMENT_TYPE_NON_MEDIA    = 2U
}AVCU_API_DOWNLOAD_SEGMENT_TYPE;

/** @brief Playback Progress - Segment Download/MS Sample Delivery */
typedef enum AVCU_API_PLAYBACK_PROGRESS_TYPE_Tag
{
    AVCU_API_PLAYBACK_PROGRESS_TYPE_UNDEF               = 0U,
    AVCU_API_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD    = 1U,
    AVCU_API_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY     = 2U,
}AVCU_API_PLAYBACK_PROGRESS_TYPE;

/** @brief Payload for Segment download */
typedef struct AVCU_API_PLAYBACK_SEGMENT_DOWNLOAD_METADATA_Tag
{
    AVCU_API_DOWNLOAD_SEGMENT_TYPE segment_type;
    uint32_t    segment_download_in_percent;
}AVCU_API_PLAYBACK_SEGMENT_DOWNLOAD_METADATA;

/** @brief Playback Progress metadata  */
typedef struct AVCU_API_PLAYBACK_PROGRESS_METADATA_Tag
{
    AVCU_API_PLAYBACK_PROGRESS_TYPE playback_progress_type;
    union {
        AVCU_API_PLAYBACK_SEGMENT_DOWNLOAD_METADATA    segment_download_metadata;
        /* No payload for AVCU_API_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY*/
    } metadata_payload;
}AVCU_API_PLAYBACK_PROGRESS_METADATA;


/**  @brief Initialize the interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred
 */
SYSTEM_STATUS   AVCU_API_Init(void);


/**  @brief Terminate the interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_Term(void);


/**  @brief Create a AVCU context
 *  @param[in] source the source of the content. can be url or file path
 *  @param[in] param_bag optional, can be set to NULL if not required
 *  @param[out] pContextHandle handle to the new context
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_CreateContext(const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE *pContextHandle);


/**  @brief Stall a AVCU context, notify that context will stop reading
 *  @param[in] contextHandle handle to the context to stall
 *  @param[in] enable   boolean indicating if stalling enabled or disabled
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
           AVCU_API_STATUS_NOT_SUPPORTED will return in case context can't be stalled (range not supported, thus pause functionality is illegal)
 */
SYSTEM_STATUS AVCU_API_StallContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable);


/**  @brief Halt a AVCU context. Calling this function ensures that if operation is in progress, it will exit and return.
 *              NOTES : 1. This function is NOT a long operation, and will return immediately
                        2. Once this function has been called for enabling halt mechanism, it must be called for disabling
                            BEFORE resume seek/read operations
 *  @param[in] contextHandle handle to the context to halt
 *  @param[in] enable   boolean indicating if halt mechanism enabled or disabled
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_HaltContext(AVCU_API_CONTEXT_HANDLE contextHandle, uint8_t enable);


/**  @brief Destroy a AVCU context
 *  @param[in] contextHandle handle to the context to destroy
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  In case the last frame is still opened, AVCU_API_DestroyContext() frees it.
 */
SYSTEM_STATUS   AVCU_API_DestroyContext(AVCU_API_CONTEXT_HANDLE contextHandle);


/**  @brief Create an AVCU session for injecting AV content to AVCU.
 *  See http://wikicentral.cisco.com/display/SPVSSCAT/Media+Source+Extensions for design details.
 *  @param[in] sourceType the streaming type, currently only "frame injection" supported
 *  @param[in] cbListener callback invoked to send event to creating client
 *  @param[in] numStreams number of elemntary streams
 *  @param[in] streamInfo array of elementary stream info, should have numStreams elements
 *  @param[in/out] sessionInfo as an input parameter, this may contain the URL of a DASH stream,
                               as an output parameter it returns session handle and session specific data
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE sourceType,
                                     AVCU_API_SESSION_CB_FUNC cbListener,
                                     uint32_t numStreams,
                                     AVCU_API_ES_STREAM_INFO *streamInfo,
                                     AVCU_API_SESSION_CREATION_INFO *sessionInfo);


/**  @brief Destroy an AVCU.
 *  Frees CM buffer so this should not be accessed after this call. TBC: Need to close CM mapper first???
 *  @param[in] sessionHandle Session to free
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_DestroySession(uint32_t sessionHandle);
SYSTEM_STATUS AVCU_API_AudioInvalidate(uint32_t sessionHandle,AVCU_AUDIO_FLUSH_DATA *data);
/**  @brief Sends AV samples for a session
 *  @param[in] sessionHandle Session handle
 *  @param[in] numSamples Number of samples
 *  @param[in] requestId ID of AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES request that triggered this callback
 *  @param[in] status OK indicates that data can continue to be requested. EOS means no more data is available so no more
 *                      sample requests should be sent until another operation allows it (e.g. seek)
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_SessionSendSamples(uint32_t sessionHandle, uint32_t numSamples, uint32_t requestId, AVCU_API_STREAM_STATUS stream_status);


/**  @brief Read the stream info from a previously opened context.
 *  @param[in] contextHandle handle to the context to read the stream info from.
 *  @param[out] ppStreamInfo pointer to the stream info.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  @pre  function AVCU_CreateContext has been called.
 *  @post ppStreamInfo has to be freed using AVCU_API_FreeStreamInfo()
 */
SYSTEM_STATUS   AVCU_API_ReadStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO **ppStreamInfo);

/**  @brief Update Stream info for ES injection Framework.
 *  See http://wikicentral.cisco.com/display/SPVSSCAT/Media+Source+Extensions for design details.
 *  @param[in] sessionHandle current active session
 *  @param[in] numStreams number of elemntary streams
 *  @param[in] streamInfo array of elementary stream info, should have numStreams elements
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
 SYSTEM_STATUS AVCU_API_UpdateStreamInfo ( uint32_t sessionHandle,uint32_t numStreams,AVCU_API_ES_STREAM_INFO *streamInfo );

/**  @brief Release the stream info.
 *  @param[in] contextHandle handle to the context.
 *  @param[in] pStreamInfo pointer to the stream info to release.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_FreeStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_INFO *pStreamInfo);

/**  @brief Select a stream info from a previously opened context.
 *  @param[in] contextHandle handle to the context.
 *  @param[in] pSelectedStreams pointer to the selected streams
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_SelectStreamInfo(AVCU_API_CONTEXT_HANDLE contextHandle, const AVCU_API_SELECTED_STREAM *pSelectedStreams);

/**  @brief Select a stream info for next period when mpd has multi-period with different adaptation set order across periods.
 *  This selection will allow ABR to download next period data.
 *  @param[in] contextHandle handle to the context.
 *  @param[in] pSelectedStreams pointer to the selected streams
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_NewPeriodSelectStreams(AVCU_API_CONTEXT_HANDLE handle, const AVCU_API_SELECTED_STREAM *pSelectedStreams);

/**  @brief Get the data of the current read frame ( which will be one of the previously selected streams)
 *  @param[in] contextHandle handle to the context
 *  @param[out] pFrame pointer to frame to be read.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  @pre  function AVCU_SelectStreamInfo has been called.
 *
 *  The function can be called an unlimited amount of time to retrieve the current frame info, until the next call of
 *  AVCU_API_AdvanceFrame()
 */
SYSTEM_STATUS   AVCU_API_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_FRAME *pFrame);

/**  @brief Advance to the next frame, after freeing the previously (potentially) opened frame.
 *  @param[in] contextHandle handle to the context.
 *  @param[in] pFrame pointer to frame to free.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_AdvanceFrame(AVCU_API_CONTEXT_HANDLE contextHandle);

/**  @brief Seek to the given timestamp.
 *  @param[in] contextHandle handle to the context.
 *  @param[in] position position to seek to, relative to the video stream
 *  @param[in] direction seek type and direction - next key/previous key/accurate position (also not key)
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_Seek(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction);

/**  @brief Seek to the given timestamp.
 *  @param[in] contextHandle    handle to the context.
 *  @param[in] StreamId         The ES to bet with this offset
 *  @param[in] offset           Offset (in ms) to set the ES with. Signed.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_API_SetStreamOffset(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_STREAM_ID StreamId, AVCU_API_TIME_OFFSET offset);

/**  @brief Change the playback speed.
 *   @param[in] contextHandle     handle to the context.
 *   @param[in] speed             the new speed.
 *   The value #AVCU_API_SPEED_PLAY represents normal speed.
 *   The absolute value of the ratio (speed/#AVCU_API_SPEED_PLAY) represents the ratio of the request speed to normal speed.
 *   A negative value means playback in reverse.
 *   The value AVCU_API_SPEED_PAUSE (=0) means pausing on the current frame.
 *   @retval #AVCU_API_STATUS_OK  if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_SetSpeed(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_SPEED speed);


/**  @brief Get sample duration for the given handle.
 *  @param[in] contextHandle handle to the context.
 *  @param[out] p_duration pointer hold the duration in milli seconds
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetDuration(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP *p_duration);

/**  @brief Initialise a parameter Bag
  *  @param[out] pBag parameter bag
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Initialize the parameter bag
  */
SYSTEM_STATUS AVCU_API_InitParameterBag(AVCU_API_PARAM_BAG *p_bag);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_DLNA_PCM_MIME_TYPE within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] p_dlna_pcm_mime parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_PCM_MIME_TYPE parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagPcmMimeType(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE    *p_dlna_pcm_mime_type);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_DLNA_ADDITIONAL_INFO within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] p_dlna_additional_info parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_ADDITIONAL_INFO parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagAdditionalInfo(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_ADDITIONAL_INFO *p_dlna_additional_info);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_USER_DATA within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] user_data parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DLNA_ADDITIONAL_INFO parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagUserData(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_USER_DATA user_data);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] error_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFuncEx(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX error_notify_func_ex);


/**  @brief Sets a parameter whose type is AVCU_API_PARAM_ERROR_NOTIFY_FUNC within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] error_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_ERROR_NOTIFY_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC error_notify_func);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC within a parameter Bag
  *  @param[in] p_bag parameter bag to modify
  *  @param[in] download_event_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagDownloadEventNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC download_event_notify_func);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] statistics_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagStatisticsNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC statistics_notify_func);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC within a parameter Bag
  *  @param[in] p_bag parameter bag to modify
  *  @param[in] get_last_displayed_pts_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagGetLastDisplayedPtsFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC get_last_displayed_pts_func);

/**  @brief Sets a parameter whose type is AVCU_API_SetParameterBagNewPeriodStreamUpdateFunc within a parameter Bag
  *  @param[in] p_bag parameter bag to modify
  *  @param[in] new_period_update_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_SetParameterBagNewPeriodStreamUpdateFunc parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagNewPeriodStreamUpdateFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_NEW_PERIOD_STREAM_UPDATE_FUNC newperiod_update_func);


/**  @brief Sets a parameter whose type is AVCU_API_SetParameterBagNewPeriodAsyncStreamSelectionFunc within a parameter Bag
  *  @param[in] p_bag parameter bag to modify
  *  @param[in] new_period_select_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_SetParameterBagNewPeriodAsyncStreamSelectionFunc parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagNewPeriodAsyncStreamSelectionFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_NEW_PERIOD_ASYNC_STREAM_SELECTION_FUNC newperiod_select_func);


/**  @brief Sets a parameter whose type is AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] asset_info_notify_func parameter to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagAssetInfoNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC asset_info_notify_func);

/** @brief Sets a parameters required for PDL playback of of AVCU context
 * @param[in] p_bag                 Parameter bag to modify
 * @param[in] start_func            Called by AVCU whenever the playback is starting
 * @param[in] resolve_locator_func  Translate the playback locator to a uri (Note that the playback must have been started)
 * @param[in] stop_func             Called by AVCU whenever the playback is stopped
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occured.
 * Sets the AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC parameter with the passed value
 */
SYSTEM_STATUS AVCU_API_SetParameterBagPdlPlaybackFuncs(AVCU_API_PARAM_BAG                               *p_bag,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC            start_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC  resolve_locator_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC             stop_func);


/**  @brief Sets a parameter whose type is AVCU_API_PARAM_FILE_SIZE within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] file_size to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_FILE_SIZE parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagFileSize(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_SIZE file_size);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_FILE_DURATION within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] file_duration file to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_FILE_DURATION parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagFileDuration(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_DURATION file_duration);

/**  @brief Sets a parameter whose type is AVCU_API_PARAM_INITIAL_POSITION within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] file_initial_position initial position to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_PARAM_INITIAL_POSITION parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagFileInitialPosition(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_INITIAL_POSITION file_initial_position);

/**  @brief Sets a parameter whose type is AVCU_API_ABR_ASSET_TYPE within a parameter Bag
  *  @param[in] pBag parameter bag to modify
  *  @param[in] asset type to set
  *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
  *
  *  Sets the AVCU_API_ABR_ASSET_TYPE parameter with the passed value
  */
SYSTEM_STATUS AVCU_API_SetParameterBagAbrAssetType(AVCU_API_PARAM_BAG *p_bag, AVCU_API_ABR_ASSET_TYPE abr_asset_type);

/**  @brief Retrieve the Device Instance of CM in which encrypted content is shared with VGDRM and CDI for decryption
 *
 *  @param[in] sessionHandle AVCU Session
 *  @param[out] device_instance returns the device instance
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetEncryptedCMDeviceInstance(uint32_t sessionHandle, uint32_t *device_instance);

/**  @brief Retrieve the Device Instance of CM in which encrypted content is shared with VGDRM and CDI for decryption
 *
 *  @param[in] sessionHandle AVCU Session
 *  @param[out] device_info returns the CMD devive information
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetEncryptedCMDeviceInfo(uint32_t sessionHandle, AVCU_API_ENCRYPTED_CMD_DEVICE_INFO *device_info);

/**  @brief Retrieve the session source type
 *
 *  @param[in] sessionHandle AVCU Session
 *  @param[out] session_type returns the session source type
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetSessionType(uint32_t sessionHandle, AVCU_API_SESSION_TYPE *session_type);

/**  @brief Retrieve the session secure output type
 *
 *  @param[in] sessionHandle AVCU Session
 *  @param[out] session_type returns the session secure output type
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_API_GetSecureOutputType(uint32_t sessionHandle, uint8_t *is_output_secure);

/**  @brief Sets the list of HTTP headers with AVCU
*
*  @param[in] sessionHandle AVCU Session
*  @param[in] request_header_params HTTP header parameters
*  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVCU_API_SetHttpRequestHeaderParams(uint32_t sessionHandle, AVCU_API_HTTP_REQUEST_HEADERS_PARAMS request_header_params);

/**  @brief Sets the copy protection status with AVCU
*
*  @param[in] sessionHandle AVCU Session
*  @param[in] copyProtectionStatus Current hdcp status engaged or not engaged
*  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVCU_API_SetHLSCopyProtectionStatus(uint32_t sessionHandle, AVCU_API_HDCP_STATUS copyProtectionStatus);


/**  @brief Retrieves the Play Status information
*
*  @param[in] sessionHandle AVCU Session
*  @param[in] play_status_info Play status information
*  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/SYSTEM_STATUS AVCU_API_GetPlayStatusInfo(uint32_t sessionHandle,AVCU_API_PLAY_STATUS_INFO *play_status_info);

/**  @brief CleanUp of AVCU session on client crash
*  This interface should be called only in client and server model.
*  When the client crashes, this API needs to be invoked to freeup the resources.
*  @param[in] sessionHandle AVCU Session
*  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVCU_API_SessionCleanUp (uint32_t sessionHandle);

/**  @brief Get current avcu session output mode
*  This interface is called to check the avcu session playback mode (secure or non secure),
*  based on the mode, ip_service_delivery type is set to NonTS secure/non secure.
*  @param[out] isSessionOutputModeSecure returns true, current session uses secure mode, false otherwise
*  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVCU_API_GetCurrentSessionOutputMode (bool *isSessionOutputModeSecure);


#ifdef __cplusplus
}
#endif

#endif

