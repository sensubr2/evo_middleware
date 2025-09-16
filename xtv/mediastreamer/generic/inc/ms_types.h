/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Type definitions common for all the Media Streamer

  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/


#ifndef MS_TYPES_H
#define MS_TYPES_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdbool.h> /* for bool used in MS_APP_INFO */
/* project include files */
#ifndef MS_CONFIG_NO_SYSTEM_STRING
#include "systemstring.h"
#endif

#include "ms.h"
#define VIRTUAL
#define PROTECTED

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
//#include  "drm_vgc_client.hpp"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XULONG          ITEM_ID;
typedef XULONG          MS_FILTER_ID;
typedef XI64                    MS_PACKET_NUMBER;

#ifndef SYSTEM_TYPE_MHA
#define MS_PATH_SEPARATOR '\\'
#else
#define MS_PATH_SEPARATOR '/'
#endif

#define MS_HANDLE_INVALID      ((MS_HANDLE)-1)
#define MS_SESSION_HANDLE_INVALID  MS_HANDLE_INVALID
#define ITEM_HANDLE_INVALID    MS_HANDLE_INVALID
#define MS_MONITOR_HANDLE_INVALID  MS_HANDLE_INVALID
#define HOME_NETWORK_EOF_SPEED_HINT (5000000)
typedef XSHORT MS_SEMAPHORE_ID;

#define MS_DEFAULT_SPEED      1000  /* speed of "regular" live viewing */
/* The maximum PMT size we can handle */
#define MAX_PMT_SIZE    2048

/* 6 packets for PMT (PMT section length has 10 bits, so it can be maximum 6 packets)
   and 1 packet for PAT as in playback we have only 1 program so it'll never be larger than 1 packet */
#define MAX_PAT_PMT_LENGTH (6+1)*MPEG_PACKET_SIZE

/* the maximum size allowed for record/playback file name */
#define MS_MAX_FILE_NAME 100

/* the maximum size allowed for record/playback file name */
#define MS_MAX_FILE_PATH_NAME 256

/* the maximum http url allowed for stream from network
@todo maybe we should get the define from the system */
#define MS_MAX_HTTP_URL_LEN_FUSION 255

/* the maximum network tranport unit */
#define MS_MTU 1500

#define DEVICE_NAME_PREFIX    "/dev/nds"

#define DISK_SECTOR_SIZE_512      512
#define DISK_SECTOR_SIZE_4K       4096

/* TBD: Average number of bytes per second */
#define BYTES_PER_SECOND      80000
#define NOTICE_TIME_IN_BYTES    (BYTES_PER_SECOND/100)  /* want 10ms notice */

#define MPEG_PACKET_SIZE      188
#define MPEG_PTS_RESOLUTION 90
#define MAX_APP_INFO_RATING   (10) /* the number is 10, as the maximum number of digits for an 32 bit unsigned number is 10 digits long */

#define MAX_NETWORK_SOURCES 5 /* max net sources to be remuxed per item */

#define INITIAL_COMMAND_SYNC_NUMBER (1)    /* initial sync number - for client-server trick-mode synchronization */
#define MAX_SYNC_NUMBER (32767-1)          /* max valid sync number (the following number is INITIAL_COMMAND_SYNC_NUMBER again - cyclicly) */
#define DISCARD_DATA_SYNC_NUMBER (32767)   /* when setting this sync number - data from server is automatically discarded */
#define FORCE_STALLING_SYCN_NUMBER (INITIAL_COMMAND_SYNC_NUMBER-1) /* when setting this sync number - data from server is stalled */

#define MAX_IPTV_INPUT_DEVICES     7
#define MS_MAX_IPTV_INPUT_DEV_NAME 32 /* /virtual/dev/iptvinputXXX\0 */

#define MS_MAX_APP_INFO_LEN 256 /*maximum length of X-HN-AppInfo request */

#define MS_MAX_APP_INFO 5

#define MS_MAX_APP_INFO_BUFFER_LEN (MS_MAX_APP_INFO*MS_MAX_APP_INFO_LEN)

#define MS_MAX_UDN_LENGTH 42 /* client UPnP Unique Device Name  */

#define MS_MAX_ABR_SUBCHANNEL_NAME_LENGTH 64U

/* definitions missing in the posix subset. No problem defining them
   explicitly, as they really can not change */
#ifndef UINT16_MAX
#define UINT16_MAX 65535  /* = (2^16 - 1) */
#endif /* UINT16_MAX */

#ifndef UINT32_MAX
#define UINT32_MAX 4294967295U /* = (2^32 - 1) */
#endif /* UINT32_MAX */

#define MAX_HFECM_SIZE 512 /* size that was give by the He*/

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
#define DRM_CLIENT_SUBLICENSE_INDEX_LEN 32U /* VGC_DRM_SUBLICENSE_INDEX_LEN */
#define DRM_CLIENT_LICENSE_INFO_LEN 102400U /* VGC_DRM_MAX_LICENSE_BODY_LEN */ /* current size is 100*1024 */
#else
#define DRM_CLIENT_SUBLICENSE_INDEX_LEN 32U
#define DRM_CLIENT_LICENSE_INFO_LEN 32U
#endif

/*this is for user content - this is the extension needed for
  some content - we add this to the uri and remove it before passing it to avcu*/
#define URI_CONTENT_FORMAT_EXTENSION "?CONTENT_FORMAT="
#define URI_ADDITINAL_INFO_EXTENSION "?ADDITINAL_INFO="
#define URI_RES_SIZE_EXTENSION "?RES_SIZE="
#define URI_RES_DURATION_EXTENSION "?RES_DURATION="
/* error notification callback */
typedef void (*ERROR_NFY_CB)(
    _in_ void           *p_user_data,
    _in_ MS_STATUS  	 error_status);

/* Continues the MS_STATUS enumeration for internal statuses */
typedef enum _MS_STATUS_INTERNAL
{
    MS_STATUS_BOF = MS_STATUS_LAST + 1,
    MS_STATUS_EOF,
    MS_STATUS_MDI_INFO_MISSING,
    MS_STATUS_INTERNAL_LAST
} MS_STATUS_INTERNAL;

/* Secure memory region containing information about video/audio samples */
typedef struct _MS_SECURE_SAMPLE_REGION
{
    void *opaque_handle;      /* secure memory region handle to video/audio data */
    uint32_t length;               /* size of secure video/audio data */
    uint32_t region_offset;    /* offser within memory region allocated */
    uint32_t aligned_length;  /* alignment of memory region */
    uint32_t region_id;          /* secure cm region id video/audio */
    int32_t mapper_fd;         /* cm mapper of video/audio */
    int32_t secure_cm_fd;     /* secure contiguous memory region of video/audio */
} MS_SECURE_SAMPLE_REGION;

/* 
 PACKET_DESC:
    Packet Descriptor contains metadata information for every Audio, Video, Subtitle packets received.
    It stores information that is used to fill in VideoDecoderPacketDescriptor/AudioDecoderPacketDescriptor which shall
    be pushed to secure decoders for its consumption.
*/
struct __PACKET_DESC
{
    MS_SECURE_SAMPLE_REGION contig_region; /*region data corresponding to each sample/packet */
    struct __PACKET_DESC *next;                     /* pointer to next element */
    void *es_data_handle;                                 /* A/V sample's data */
    uint8_t  *pes_header;                                /*  A/V sample's pes header data */
    uint32_t es_data_size;                                 /* A/V sample's size */
    uint32_t pes_header_size;                           /* A/V sample's pes header size */
    uint32_t flags;                                         /* flags indicating below
                                                                     VIDEO_PACKET_TYPE_PES_FLAG_START_FRAME_INDICATOR,
                                                                     VIDEO_PACKET_TYPE_PES_FLAG_END_FRAME_INDICATOR,
                                                                     VIDEO_PACKET_TYPE_PES_FLAG_SEQUENCE_DATA */
    uint8_t stream_id;                                     /* sample type like Audio, video */
 };

typedef struct __PACKET_DESC PACKET_DESC;

#ifdef __cplusplus
/*forward declaration on cpp files */
namespace MSCPP{
    class BUFFERPUMP_FILTER;
    class DECODER_WRITER_FILTER;
    class DISPLAY_FILTER;
    class SECURITY_FILTER;
    class POSITION_TRACKER_FILTER;
    class USER_CONTENT_TRANSITION_CONTROLLER;
    class DISKDEST_FILTER;
    class BLOB_INJECTOR_FILTER;
    class ITEM;
    class TRANSITION_CONTROLLER;
    class GPDMA;
    class GENERAL_OBJECT;
    class GENERAL_PULL;
    class GENERAL_PUSH;
    class UC_PARSER_FILTER;
    class POSITIONER_FILTER;
    class REMUX_FILTER;
    class DISKSRC;
    class CMDManager;
    class MS_DEST_PUSH;
    class MS_SRC_PUSH;
    class MS_DEST_PULL;
    class MS_SRC_PULL;
    class MS_FILTER;
    class HFIFO;
    class BUFFER_MGR;
    class SECURE_BUFFER_MGR;
    class ABRSRC_ASYNC_FILTER;
    class ABRSRC_SYNC_FILTER;
    class MEMORY_MGR;
    class FTSRC_FILTER;
    class PULL_PACER_FILTER;
    class GRAPH_ENGINE;
    class PULL_HORIZONTAL_NETSRC_FILTER;
    class REPEATER_FILTER;
    class NETDEST_FILTER;
    class HUB_FILTER;
    class PACER_FILTER;
    class NETSRC_FILTER;
    class VOD_SECURITY_FILTER;
    class INJECTION_LIMITER_FILTER;
    class ESP_FILTER;
    class SPLICER;
    class SESSION;
    class SESSION_MGR;
    class INDEXING_SYNC_FILTER;
    class STREAMING_SYNC_FILTER;
    class BUFF_DEST_FILTER;
    class DTT_FILTER;
    class DRM_PUSH_FILTER;
    class DRM_PULL_FILTER;
    class TRANSCODER_FILTER;
    class GW_TO_HORIZON_TRANSITION_CONTROLLER;
}
#endif





////////////////////////////////////////////////////////


/* The various modes in which the trick play operates */
typedef enum _PLAYBACK_MODE
{
    E_PB_MODE_INVALID = 0,
    E_PB_MODE_SMOOTH,
    E_PB_MODE_I_FRAMES_FORWARD,
    E_PB_MODE_I_FRAMES_REVERSE,
    E_PB_MODE_REVERSE_BLOCKS,
    E_PB_MODE_DSFF,
    E_PB_MODE_LAST
} PLAYBACK_MODE;

/* encoding types */
typedef enum _ITEM_VIDEO_ENCODING_TYPE
{
    E_ITEM_VIDEO_ENCODING_TYPE_INVALID = 0,

    E_ITEM_VIDEO_ENCODING_TYPE_MPEG1,
    E_ITEM_VIDEO_ENCODING_TYPE_MPEG2,
    E_ITEM_VIDEO_ENCODING_TYPE_MPEG4,
    E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2,
    E_ITEM_VIDEO_ENCODING_TYPE_VC1,
    E_ITEM_VIDEO_ENCODING_TYPE_HEVC,

    E_ITEM_VIDEO_ENCODING_TYPE_LAST
} ITEM_VIDEO_ENCODING_TYPE;

/* smooth rewind overlap requirement */
typedef enum _SMOOTH_REVERSE_OVERLAP
{
    SMOOTH_REVERSE_OVERLAP_INVALID = 0,

    SMOOTH_REVERSE_OVERLAP_UNSUPPORTED,
    SMOOTH_REVERSE_OVERLAP_NONE,
    SMOOTH_REVERSE_OVERLAP_1_FRAME,
    SMOOTH_REVERSE_OVERLAP_1_GOP,
    SMOOTH_REVERSE_OVERLAP_2_GOPS,

    SMOOTH_REVERSE_OVERLAP_LAST
} SMOOTH_REVERSE_OVERLAP;

typedef enum _MS_CONTENT_ENCRYPTION_TYPE
{
	MS_CONTENT_ENCRYPTION_TYPE_INVALID = 0,
	MS_CONTENT_ENCRYPTION_TYPE_CA,
	MS_CONTENT_ENCRYPTION_TYPE_DRM,
	MS_CONTENT_ENCRYPTION_TYPE_LAST
}MS_CONTENT_ENCRYPTION_TYPE;

/**
 * @brief types of method for querying position that can be sent through FILTER_GetPosition.
 */
typedef enum _GET_POSITION_METHOD
{
    E_GET_POS_METHOD_INVALID,
    E_GET_POS_METHOD_HEURISTIC,
    E_GET_POS_METHOD_TPID_MONITORING,
    E_GET_POS_METHOD_DISPLAYED_PTS,
    E_GET_POS_METHOD_LAST_WRITTEN_PTS,
    E_GET_POS_METHOD_INJECTED_PACKET,
    E_GET_POS_METHOD_INJECTED_CHUNK_TIME,
    E_GET_POS_METHOD_LAST,
} GET_POSITION_METHOD;

/* file seek mode */
typedef enum _MS_SEEK_MODE
{
	MS_SEEK_MODE_SET = 0,  /* offset from begining of file */
	MS_SEEK_MODE_CUR,  /* offset from current file pointer */
	MS_SEEK_MODE_END,  /* offset from end of file */
}MS_SEEK_MODE;

#define MAX_GET_POSITION_METHODS 4


typedef enum _MS_DURATION_TYPE
{
    E_MS_DURATION_TYPE_INVALID=0,
    E_MS_DURATION_TYPE_BY_TIME,
    E_MS_DURATION_TYPE_BY_FRAMES,
    E_MS_DURATION_TYPE_LAST
} MS_DURATION_TYPE;

typedef struct _MS_DURATION
{
    MS_DURATION_TYPE type;
    union
    {
	XULONG time;
	XULONG frames;
    } u;
} MS_DURATION;


typedef struct _USER_DATA
{
    const void* user_data1;
    const void* user_data2;
}USER_DATA;

#define MAX_SOCKET_PARAMS 2

typedef struct _MS_SOCKET_PARAMS
{
	int send_buffer_size;
	int ip_tos_value;
} MS_SOCKET_PARAMS;


#ifdef ENABLE_DYNAMIC

/* Dynamic specific types */

typedef enum _MS_SPLICE_POINT_DATA_TYPE
{
    E_MS_SPLICE_POINT_DATA_TYPE_INVALID     = 0x00000000,
    E_MS_SPLICE_POINT_DATA_TYPE_PTS         = 0x00000001,
    E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET = 0x00000002, /*!< @brief Must come together. */
    E_MS_SPLICE_POINT_DATA_TYPE_PCR_OFFSET  = 0x00000004,
    E_MS_SPLICE_POINT_DATA_TYPE_LAST        = 0x00000008
} MS_SPLICE_POINT_DATA_TYPE;

typedef struct _MS_SPLICE_STREAM_DATA
{
    XCONNECTION                xcon;                      /*!< @brief Required for MPM API. */
    MS_XCON_TYPE               xcon_type;                 /*!< @brief Required for splice discontinuity flags. */
    XBOOL                      is_main_asset;             /*!< @brief Required for playback - whether it is allowed to work with PTS. */
    MS_SPLICE_POINT_DATA_TYPE  point_type_bitmask;        /*!< @brief Bitmask for which data is being placed. */
    XI64                       pts;                       /*!< @brief PTS value to splice in or out. */
    XI64                       time;                      /*!< @brief KTAL @tbd SHREC? */
    XI64                       packet;                    /*!< @brief Shrec splice point packet number. */
    XBOOL                      is_estimated_time_packet;  /*!< @brief indicate is the time and packet are estimated */
    XI64                       pcr_offset;
} MS_SPLICE_STREAM_DATA;

typedef enum _MS_SPLICE_STREAM_DATA_TYPE
{
    E_MS_SPLICE_STREAM_DATA_TYPE_INVALID = 0x00000000,
    E_MS_SPLICE_STREAM_DATA_TYPE_CURRENT = 0x00000001,
    E_MS_SPLICE_STREAM_DATA_TYPE_NEXT    = 0x00000002,
    E_MS_SPLICE_STREAM_DATA_TYPE_MAIN    = 0x00000004,
    E_MS_SPLICE_STREAM_DATA_TYPE_LAST    = 0x00000008
} MS_SPLICE_STREAM_DATA_TYPE;

typedef enum _MS_SPLICE_POINT_TYPE
{
    E_MS_SPLICE_POINT_TYPE_INVALID = 0,
    E_MS_SPLICE_POINT_TYPE_OUT     = 1,
    E_MS_SPLICE_POINT_TYPE_IN      = 2,
    E_MS_SPLICE_POINT_TYPE_LAST    = 3
} MS_SPLICE_POINT_TYPE;

typedef struct _MS_SPLICE_DATA
{
    MS_SPLICE_POINT_TYPE       splice_point_type;
    MS_SPLICE_STREAM_DATA_TYPE data_type_bitmask;
    MS_SPLICE_STREAM_DATA      current_stream_data;
    MS_SPLICE_STREAM_DATA      next_stream_data;
    MS_SPLICE_STREAM_DATA      main_stream_data;
} MS_SPLICE_DATA;
#endif /* ENABLE_DYNAMIC */

/*@tbd consider bitmask in the future*/
/* this enum desribe the different support features in server-client model
   each number is acumlative to the previous enums values
   for example, VERSION_TRICKMODE also includes USE_NET_TAG
*/
typedef enum _NETWORK_PROTOCOL_VERSION
{
    E_NETWORK_PROTOCOL_VERSION_INVALID ,
    E_NETWORK_PROTOCOL_VERSION_BASIC =1,
    E_NETWORK_PROTOCOL_USE_NET_TAG,
    E_NETWORK_PROTOCOL_VERSION_TRICKMODE,
    E_NETWORK_PROTOCOL_VERSION_DRM,
    E_NETWORK_PROTOCOL_VERSION_LAST ,
}NETWORK_PROTOCOL_VERSION;

typedef enum _NETWORK_CONNECTION_CHANNEL_TYPE
{
    E_CONNECTION_TYPE_INVALID,
    E_CONNECTION_TYPE_DATA_CHANNEL,
    E_CONNECTION_TYPE_COMMAND_CHANNEL,
    E_CONNECTION_TYPE_LAST
} NETWORK_CONNECTION_CHANNEL_TYPE;

typedef enum _NETWORK_LAYER_TYPE
{
    E_NETWORK_LAYER_TYPE_INVALID = 0,
    E_NETWORK_LAYER_TYPE_HTTP,
    E_NETWORK_LAYER_TYPE_FLM,
    E_NETWORK_LAYER_TYPE_UDP,
    E_NETWORK_LAYER_TYPE_LAST
} NETWORK_LAYER_TYPE;

enum NETWORK_REQ_METHOD_TYPE
{
    E_NETWORK_REQ_METHOD_TYPE_INVALID = 0,
    E_NETWORK_REQ_METHOD_TYPE_GET,
    E_NETWORK_REQ_METHOD_TYPE_HEAD,
    E_NETWORK_REQ_METHOD_TYPE_LAST
};

typedef enum _STREAMING_MODE
{
    E_STREAMING_MODE_INVALID = 0,
    E_STREAMING_MODE_LIVE,
    E_STREAMING_MODE_PLAYBACK,
    E_STREAMING_MODE_LAST
}STREAMING_MODE;

typedef enum _DRM_SESSION_MODE
{
    E_DRM_SESSION_MODE_INVALID = 0,
    E_DRM_SESSION_MODE_INTERNAL,
    E_DRM_SESSION_MODE_ENCRYPTION,
    E_DRM_SESSION_MODE_DECRYPTION,
    E_DRM_SESSION_MODE_DECRYPT_PASSTHROUGH,
    E_DRM_SESSION_MODE_ENCRYPT_PASSTHROUGH,
    E_DRM_SESSION_MODE_LAST
}DRM_SESSION_MODE;

/* enum describes what kind of info is needed to be retrieved from DRM component */
typedef enum _DRM_INFO_TYPE
{
    E_DRM_INFO_TYPE_INVALID     = 0x0,
    E_DRM_INFO_TYPE_SUB_LICENSE = 0x1,
    E_DRM_INFO_TYPE_RAW_LICENSE = 0x2,
    E_DRM_INFO_TYPE_IV 	    = 0x4,
    E_DRM_INFO_TYPE_LAST
}DRM_INFO_TYPE;


    /* pointera and actual sizes of the DRM info buffers */
typedef struct _DRM_INFO_BUFFERS
{
    char *p_sub_license_buf;
    XULONG sub_license_buf_size;

    char *p_raw_license_buf;
    XULONG raw_license_buf_size;

    char *p_iv_buf;
    XULONG iv_buf_size;
}DRM_INFO_BUFFERS;

/*
   RANGE_INFO is used for horizontal client (e.g DLNA) when handling range request.
   note1 - the time value is in shrec offset.
   note2 - end range will be set only in case of close range,
           in other cases it will be set with infinity (-1).
*/
struct RANGE_INFO
{
    XI64                          start_time;
    XI64                          end_time;
    XI64                          start_packet;
    XI64                          end_packet;
};

/*
  FLUSH_INFO holds basic information about buffer that needed to be flushed.
  It is currently used for CMD device that works with cached memeory (CQ1848397).
*/
typedef struct _FLUSH_INFO
{
    bool   should_flush;
    char*  p_buffer_address;
    XULONG length;
}FLUSH_INFO;

typedef unsigned char STREAMING_TYPE;
#define STREAMING_TYPE_AUDIO (0x1)
#define STREAMING_TYPE_VIDEO (0x2)


typedef enum _COMMAND_TYPE
{
    E_COMMAND_TYPE_INVALID,
    E_COMMAND_TYPE_ESTABLISH_CONNECTION,
    E_COMMAND_TYPE_SET_SPEED,
    E_COMMAND_TYPE_FLUSH,
    E_COMMAND_TYPE_GET_POSITION,
    E_COMMAND_TYPE_POSITION_RETRIVED,
    E_COMMAND_TYPE_COMMAND_COMPLETED,
    E_COMMAND_TYPE_SET_STREAMING_MODE,
    E_COMMAND_TYPE_LAST
} COMMAND_TYPE;

typedef enum _CONCRETE_COMMAND_COMPLETED_TYPE
{
    E_CONCRETE_COMMAND_COMPLETED_INVALID,
    E_CONCRETE_COMMAND_COMPLETED_FLUSH,
    E_CONCRETE_COMMAND_COMPLETED_SPEED,
    E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE,
    E_CONCRETE_COMMAND_COMPLETED_LAST
}CONCRETE_COMMAND_COMPLETED_TYPE;

typedef enum _THREAD_POOL_TYPE
{
    E_THREAD_POOL_TYPE_INVALID,
    E_THREAD_POOL_TYPE_NETWORK,
    E_THREAD_POOL_TYPE_NETWORK_ERRORS,
    E_THREAD_POOL_TYPE_DECODER_WRITER,
    E_THREAD_POOL_TYPE_ABR_WT,
    E_THREAD_POOL_TYPE_ABR_HTTP_WT,
    E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT,
    E_THREAD_POOL_TYPE_DLI_WT,
    E_THREAD_POOL_TYPE_GENERAL_POOL,
    E_THREAD_POOL_TYPE_DRM_WT,
    E_THREAD_POOL_TYPE_LAST
}THREAD_POOL_TYPE;

typedef enum _MS_DECODER_FRAME_RATE_VALUE
{
    E_MS_DECODER_FRAME_RATE_VALUE_INVALID=0,
    E_MS_DECODER_FRAME_RATE_VALUE_23_976,
    E_MS_DECODER_FRAME_RATE_VALUE_24,
    E_MS_DECODER_FRAME_RATE_VALUE_25,
    E_MS_DECODER_FRAME_RATE_VALUE_29_97,
    E_MS_DECODER_FRAME_RATE_VALUE_30,
    E_MS_DECODER_FRAME_RATE_VALUE_50,
    E_MS_DECODER_FRAME_RATE_VALUE_59_94,
    E_MS_DECODER_FRAME_RATE_VALUE_60,
    E_MS_DECODER_FRAME_RATE_VALUE_7_493,
    E_MS_DECODER_FRAME_RATE_VALUE_10,
    E_MS_DECODER_FRAME_RATE_VALUE_11_988,
    E_MS_DECODER_FRAME_RATE_VALUE_12,
    E_MS_DECODER_FRAME_RATE_VALUE_12_5,
    E_MS_DECODER_FRAME_RATE_VALUE_14_985,
    E_MS_DECODER_FRAME_RATE_VALUE_15,
    E_MS_DECODER_FRAME_RATE_VALUE_20,
    E_MS_DECODER_FRAME_RATE_VALUE_LAST
}MS_DECODER_FRAME_RATE_VALUE;

struct MMAPED_BUFFER
{
    char      *p_buffer;
    XULONG    buffer_capacity;   /* total size of the buffer */
};

extern XI64 ms_zero64;
extern XI64 ms_max64;
extern XI64 ms_one64;
extern XI64 ms_minus_one64;
extern unsigned long ms_max_ulong;
extern XI64 ms_invalid_pts;
#endif /* MS_TYPES_H */



