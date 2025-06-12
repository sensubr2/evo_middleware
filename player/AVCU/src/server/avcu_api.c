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

/*****************************************************************************\
\Include files
\*****************************************************************************/
/*CRT*/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <contiguousmemory.h>
#include "cmmapper.h"
#ifdef SUPPORT_CDM_v15
#include "OEMCryptoCENC.h"
#endif /* SUPPORT_CDM_v15 */
#include <strings.h>
#include "ucos.h"
#include "diag_log.h"
#include "xtvtypes.h"
#include "type.h"
#include "device.h"
#include "apisvm.h"
#include "abrdiagnostics.h"

/* SYSTEM */
#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif
#include "system_stream_types.h"

#ifdef IP_SECURE_SOCKETS
#ifndef USE_OSS_SSL
#include "ssl_api.h"
#endif
#endif

/* FFMPEG */
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "config.h"
#endif
#include "libavutil/mem.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "cmdutils.h"
#endif
#include "libavutil/log.h"
#include "avformat.h"
#include "avcodec.h" /* bit stream filter */
#include "libavutil/opt.h"
#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "swscale.h"
#include "swscale_internal.h"
#endif

/* AVCU */
#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_server_ipc.h"
#include "avcu_config.h"
#include "avcu_mem.h"
#include "avcu_http.h"
#include "avcu_cdm_api.h"
#include "avcu.h" /* version string */
#include "abr_wrapper_api.h"
#include "avcu_cdm_server.h"
#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "tnl_api.h"
#endif

#ifdef NDS_CUSTOM_PARSERS


#if LIBAVFORMAT_VERSION_MAJOR >= 54

#else
#include "shim_ctxt_wrappers.h"
#endif

#if LIBAVFORMAT_VERSION_MAJOR >=58
/*All AVCU changes of ffmpeg-0.11.1 is stubbed*/
#include "ffmpeg_4_2_2_stubs.h"
#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#endif /* FEATURE_MULTI_PROC_SYSTEM */

#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

extern  AVInputFormat   nds_asf_demuxer;
extern  AVInputFormat   nds_mp4_demuxer;
extern  AVInputFormat   nds_matroska_demuxer;

#define ASF_DEMUXER nds_asf_demuxer
#else
extern  AVInputFormat   FFMPEG_ASF_DEMUXER;

#define ASF_DEMUXER FFMPEG_ASF_DEMUXER
#endif /* NDS_CUSTOM_PARSERS */

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#define AVCU_FFMPEG_ERROR_STRING_LENGTH 256
#define AVCU_TNL_FFMPEG_READ_BUFFER_SIZE (32 * 1024)

//#define AVCU_TNL_PRINT_CONCATENATED_BUFFER 1//enable this to print the concatenated segmentbuffer passed to ffmpeg
//#define AVCU_TNL_ANALYZE_DECODE_TIME 1//enable this to print the time taken for decoding

typedef struct
{
    FILE *current_fp;//can initialize to -1
    int32_t start_seg;
    int32_t seg_count;
    int32_t cur_seg;//can initialize to -1
    int64_t total_size;
    int32_t *segment_sizes;
    AVCU_API_TNL_DECODE_REQUEST decode_request;
} AVCU_IframeSegmentReader;

typedef struct
{
    SwsContext *sws_ctx;
    FFMPEG_IO_CONTEXT     *p_byte_io_context;
    AVFormatContext       *p_avformat_context;
    uint8_t               *base_ptr;
    uint8_t               *base_ptr_bkup;
    uint32_t              buffer_size;
    AVCodecContext *codec_context;
    AVFrame *picture;
    int32_t start_segment;
    int32_t frame;
    AVPacket pkt;
    AVCU_API_TNL_DECODE_REQUEST *decode_request;
    AVCU_IframeSegmentReader segment_reader;
} AVCU_TNL_DECODE_CONTEXT;

typedef struct
{
   uint8_t *data;
   int size;
}ScratchPad;

/* avcu tnl main contexts */
static AVCU_TNL_DECODE_CONTEXT g_tnl_decode_context={0};
SYSTEM_STATUS AVCU_TNL_DecodeIframes(AVCU_API_TNL_DECODE_REQUEST *decode_request);
SYSTEM_STATUS AVCU_TNL_CreateDecodeContext(AVCU_TNL_DECODE_CONTEXT *p_context);
SYSTEM_STATUS AVCU_TNL_DestroyDecodeContext(AVCU_TNL_DECODE_CONTEXT *p_context);
SYSTEM_STATUS AVCU_TNL_Decode(AVCU_API_TNL_DECODE_REQUEST *decode_request, AVCU_TNL_DECODE_CONTEXT *p_context);
int decode_single(AVCU_TNL_DECODE_CONTEXT *p_context, uint8_t *scratchPad, int scratchPadSize);
void frame_to_ppm(AVCU_TNL_DECODE_CONTEXT *p_context, char* filename, uint8_t *scratchPad, int scratchPadSize);
static int AVCU_IFRAME_Read(void *opaque, uint8_t *buf, int buf_size);
int32_t read_concatenated(AVCU_IframeSegmentReader *segment_reader, uint8_t *buf, int buf_size);
int64_t position(AVCU_IframeSegmentReader *segment_reader, int segment_number, int64_t offset);
void segment_reader_reset(AVCU_IframeSegmentReader *segment_reader, AVCU_API_TNL_DECODE_REQUEST *decode_request);
void prepare_reader(AVCU_IframeSegmentReader *segment_reader);
static int64_t AVCU_IFRAME_Seek(void *opaque, int64_t offset, int whence);
int64_t seek_concatenated(AVCU_IframeSegmentReader *segment_reader, int64_t offset, int whence);
SYSTEM_STATUS AVCU_TNL_EventCallback(uint32_t avcuSessionHandle, TNL_EVENT_TYPE eventType, const uint8_t *eventData);
#endif /* ENABLE_THUMBNAIL_SCRUBBING */

AVCU_ABR_DIAGNOSTICS g_avcu_diagnostics;
static SYSTEMUTIL_THR_Mutex_t f_avcu_diag_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


#ifdef CONFIG_ENABLE_CDM_SUPPORT
extern AVCU_CDM_DIAGNOSTICS g_clearKeyDiagnostics;
extern AVCU_CDM_DIAGNOSTICS g_widevineDiagnostics;
#endif /* CONFIG_ENABLE_CDM_SUPPORT */

static SYSTEMUTIL_THR_Mutex_t f_play_status_info_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/*****************************************************************************\
\Constants
\*****************************************************************************/
#define IS_STR_EQ(str1,str2)        (!strncmp( str1, str2, strlen(str2) ))
#define HTTP_PREFIX_LOWER_CASE  "http:"
#define HTTP_PREFIX_UPPER_CASE  "HTTP:"
#define HTTPS_PREFIX_LOWER_CASE "https:"
#define HTTPS_PREFIX_UPPER_CASE "HTTPS:"

#define AVCU_TIMESTAMP_UNITS_PER_SECOND     1000

#define NO_STREAM_SELECTED(p_container_context) (   ((p_container_context)->selected_streams.videoStreamId == AVCU_API_STREAM_ID_ILLEGAL)   &&  \
                                                    ((p_container_context)->selected_streams.audioStreamId == AVCU_API_STREAM_ID_ILLEGAL)   &&  \
                                                    ((p_container_context)->selected_streams.subtitleStreamId == AVCU_API_STREAM_ID_ILLEGAL))


#define TIME_BASE_NUMERATOR(  p_container_context, idx)     ((p_container_context)->p_ffmpeg_ctx->streams[idx]->time_base.num)
#define TIME_BASE_DENOMINATOR(p_container_context, idx)     ((p_container_context)->p_ffmpeg_ctx->streams[idx]->time_base.den)

/* alinging avcu timestamp to stream pts, will be active
   only for no header containers (such TS/PS), for other containers.
   it may cause side effect, such seeking to BOF in the middle of playback /
   seek to other position in the file other then 0, before reading the first frame*/
#define STREAM_START_PTS(     p_container_context, idx) \
    /*lint -e960 */ \
    /* bitwise / parameters mismatch are OK in this case, it's ffmpeg parameters and coding standard */ \
    ((((p_container_context)->p_ffmpeg_ctx->ctx_flags) & AVFMTCTX_NOHEADER) ? ((p_container_context)->p_ffmpeg_ctx->streams[idx]->start_time) : FFMPEG_INVALID_PTS_VALUE) \
    /*lint +e960*/

#define FFMPEG_INVALID_PTS_VALUE    (int64_t)(AV_NOPTS_VALUE)

#define IS_STREAM_TYPE_UNDEFINED(str_type)          (   (str_type <= AVCU_API_STREAM_TYPE_UNDEF)    \
                                                     || (str_type >= AVCU_API_STREAM_TYPE_LAST))

#define IS_ENCODING_TYPE_UNDEFINED(enc_type)        (   (enc_type <= AVCU_API_STREAM_ENCODING_TYPE_UNDEF)   \
                                                     || (enc_type >= AVCU_API_STREAM_ENCODING_TYPE_LAST))

/*
  pts represents a presentation time in time_base units.
  time_base is a fundamental unit of time - in SECONDS -
  represented by two fields, numerator and denominator.
  So for fixed fps content, time base will be 1/frame_rate.

  AVCU_API_TIME_STAMP is in milli seconds, compute it according to the above.
*/
#define PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, pts, idx) /*lint -e960 */ /* no signed unsigned mismatch between timestamp and pts values */ \
                                        ((pts == FFMPEG_INVALID_PTS_VALUE) ? \
                                         (AVCU_API_TIME_STAMP_ILLEGAL) : \
                                         ((pts * TIME_BASE_NUMERATOR(p_container_context, idx) * AVCU_TIMESTAMP_UNITS_PER_SECOND) / \
                                         (TIME_BASE_DENOMINATOR(p_container_context, idx)))) /*lint +e960 */


#define AVCU_TIMESTAMP_TO_PKT_PTS(p_container_context, timestamp, idx)       /*lint -e960 */ /* timstamp will never have a problematic value for a signed-unsigned casting */ \
                                                                             (int64_t)(((int64_t)timestamp * TIME_BASE_DENOMINATOR(p_container_context, idx)) / \
                                                                            (TIME_BASE_NUMERATOR(p_container_context, idx) * AVCU_TIMESTAMP_UNITS_PER_SECOND)) /*lint +e960 */


#define HAS_VALID_EXTRADATA(p_container_context, idx)                   (   (((AVFormatContext *)((p_container_context)->p_ffmpeg_ctx))->streams[idx]->codec->extradata_size > 0)   \
                                                                         && (((AVFormatContext *)((p_container_context)->p_ffmpeg_ctx))->streams[idx]->codec->extradata != NULL))

#define IS_PKT_ENCODING_TYPE_EQ(p_container_context, encoding_type)     (((AVFormatContext *)((p_container_context)->p_ffmpeg_ctx))->streams[(p_container_context)->pkt.stream_index]->codec->codec_id == encoding_type)

#define AVCU_HTTP_SRT_PATH_PADDING  10U

#define DEMUXER_NAME(container_ctxt)                        (container_ctxt->p_ffmpeg_ctx->iformat->name)
#define DEMUXER_LONG_NAME(container_ctxt)                   (container_ctxt->p_ffmpeg_ctx->iformat->long_name)
#define IS_DEMUXER_NAME_EQUAL(container_ctxt, dmux_name)    (strcmp(DEMUXER_NAME(container_ctxt), dmux_name) == 0)
#define STREAM_INFO_CONTENT_CAPS(avcu_ctxt)                 (avcu_ctxt->stream_info.contextCaps)
#define STREAM_INPUT_FORMAT(avcu_ctxt)                      (avcu_ctxt->main_container.p_ffmpeg_ctx->iformat)
#define FRAME_INJECTION_URL_PREFIX                          "avcu://"

#define AVCU_MAX_SESSION_URL_LENGTH                         AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH
#define AVCU_DOWNLOAD_URL_PREFIX                            "avcu://download/"
#define MPD_URL_EXTENSION                                   ".mpd"

#define AVCU_DEFAULT_AUX_BUFFER_LENGTH      (0)
#define INVALID_BUFFER_NUM      (0xFFFFFFFF)
#define INVALID_SAMPLE_NUM      (0xFFFFFFFF)
#define INVALID_REQUEST_ID      (0xFFFFFFFF)
#define INVALID_SESSION_ID      (0xFFFFFFFF)
#define INVALID_DASH_SEG_START_TIME     (0xFFFFFFFFFFFFFFFF)
#define AVCU_DEFAULT_CM_LENGTH      (1024 * 1024)
#define AVCU_DEFAULT_CM_NAME        "/dev/nds/contiguousmemory2"
#define AVCU_DEFAULT_ENCRYPTED_CM_LENGTH (1024 * 1024)
#define AVCU_DEFAULT_ENCRYPTED_CM_NAME   "/dev/nds/contiguousmemory2"
#define AVCU_MAX_NUM_BUFFERS        (20U)
#if defined(AVCU_USES_AUX_BUFFER)
#define NUMBER_OF_AUX_BUFFERS 1
/*TODO  Need to change this to a configurable parameter */
#define SAMPLE_REQUEST_FOR_AUX_BUFFER 1000
#else
#define NUMBER_OF_AUX_BUFFERS 0
#define SAMPLE_REQUEST_FOR_AUX_BUFFER 100
#endif
#define AVCU_SAMPLES_READY_SEMAPHORE_TIMEOUT    AVCU_COMMON_SEM_TIMEOUT_INVALID

#define AVCU_CM_MAPPER_DEVICE_NAME              "/dev/nds/cmmapper"
#define AVCU_INVALID_ID                   (-1)

#ifdef ANALYZE_MEMORY_USAGE
/*
  This scope will be removed after stabilization stage
*/
char duration_str[512];
#define COLLECT_DURATION_PARAMETERS(p_container_context)            \
    {                                                   \
        char tmp_str[32];                               \
        uint32_t j = 0U;                                \
                                                        \
        memset(duration_str, 0, sizeof(duration_str));  \
        /* get duration from container */                   \
        sprintf(duration_str, "%d   ", (AVCU_API_TIME_STAMP)(p_container_context->p_ffmpeg_ctx->duration/1000U));   \
        /* get duration from master ES */                   \
        sprintf(tmp_str, "%d    ", PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->p_ffmpeg_ctx->streams[p_container_context->master_stream_id]->duration, p_container_context->master_stream_id)); \
        strcat(duration_str, tmp_str);                  \
                                                        \
        /* get duration from other ES then master */            \
        for(j=0U; j<p_container_context->p_ffmpeg_ctx->nb_streams; j++)     \
        {                                                                   \
            memset(tmp_str, 0, sizeof(tmp_str));                            \
            if(j == p_container_context->master_stream_id)                  \
            {                                                               \
                /* we've already try the master context, so continue to the next ES */  \
                continue;                                                   \
            }                                                               \
            else                                                            \
            {                                                               \
                if(p_container_context->p_ffmpeg_ctx->streams[j]->codec->codec_type != AVMEDIA_TYPE_SUBTITLE)   \
                {                                                                                               \
                    sprintf(tmp_str, "%d    ", PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->p_ffmpeg_ctx->streams[j]->duration, j)); \
                    strcat(duration_str, tmp_str);                                                                  \
                }                                                           \
            }                                                               \
        }                                                                   \
    }   \
    (void)0
#define PKT_ES_IS_SELECTED(p_container_context) (1)
#else
#define PKT_ES_IS_SELECTED(p_container_context) (   ((uint32_t)p_container_context->pkt.stream_index == p_container_context->selected_streams.videoStreamId) \
                                                 || ((uint32_t)p_container_context->pkt.stream_index == p_container_context->selected_streams.audioStreamId) \
                                                 || ((uint32_t)p_container_context->pkt.stream_index == p_container_context->selected_streams.subtitleStreamId))

#define COLLECT_DURATION_PARAMETERS(p_container_context)    (void)0
#endif /* ANALYZE_MEMORY_USAGE */

#define HAS_VALID_DURATION(p_container_context)         (   ((p_container_context)->duration != AVCU_API_TIME_STAMP_ILLEGAL) \
                                                         && ((p_container_context)->duration != 0U))

#define TIMESTAMP_REACH_DURATION(time_stamp, p_container_context)   (   (time_stamp != AVCU_API_TIME_STAMP_ILLEGAL)                 \
                                                                &&      (((time_stamp + (p_container_context)->eof_threshold_value)     \
                                                                      >= (p_container_context)->duration)))


#define MASK_STREAM_ID(  stream_id, mask)     (stream_id+mask)
#define UNMASK_STREAM_ID(stream_id, mask)   (((stream_id-(uint32_t)mask) < AVCU_API_MAX_ES_IN_STREAM) ? (stream_id-(uint32_t)mask) : AVCU_API_STREAM_ID_ILLEGAL)

#define IS_SUBTITLE_CONTAINER_EXISTS(p_context)     (p_context->subt_container.p_ffmpeg_ctx != NULL)
#define IS_SUBTITLE_STREAM_SELECTED( p_context)     (p_context->subt_container.selected_streams.subtitleStreamId != AVCU_API_STREAM_ID_ILLEGAL)

static char input_format_name_ps[]  = {'m', 'p', 'e', 'g', '\0'};
static char input_format_name_ts[]  = {'m', 'p', 'e', 'g', 't', 's', '\0'};
static char input_format_name_asf[] = {'a', 's', 'f', '\0'};
static char input_format_name_avi[] = {'a', 'v', 'i', '\0'};
static char input_format_name_pcm[] = {'P', 'C', 'M', '\0'};
static char input_format_name_mp3[] = {'m', 'p', '3', '\0'};
static char input_format_name_mp4[] = {'m', 'p', '4', '\0'};

#define DOES_FORMAT_REQUIRE_HEURISTIC_SEEK(p_container_context)                                         \
    /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strcmp has no side-effects. */                         \
    (   (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name), input_format_name_ps) == 0) ||    \
        (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name), input_format_name_ts) == 0)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */

#define DOES_FORMAT_HANDLE_B_FRAMES_INCORRECTLY(p_container_context)                                            \
    /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strcmp has no side-effects. */                         \
    (   (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name), input_format_name_avi) == 0)      ||      \
        (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name), input_format_name_asf) == 0)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */

#define AVCU_ISO639_UNDEF_LANG_CODE "und"

#define AVCU_ADTS_HEADER_SIZE   7U

#define RETURN_STATUS(status, p_context, self_handle)                           \
    if(p_context && (p_context->notified_error != AVCU_API_STATUS_OK))          \
    {                                                                           \
        status = p_context->notified_error;                                     \
        p_context->notified_error = AVCU_API_STATUS_OK;                         \
        if(status == AVCU_API_STATUS_OPERATION_HALTED)                          \
        {                                                                       \
            /* validate that http contextx will be unhalted                     \
              as halt status will be return now to the client */                \
            (void) AVCU_API_HaltContext(self_handle , 0U);                      \
        }                                                                       \
    }                                                                           \
    return status

#define DOES_FORMAT_AUDIO_ONLY_MISSING_DURATION(ffmpeg_ctx)                           \
     /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strcmp has no side-effects. */        \
     ((strcmp((ffmpeg_ctx->iformat->name), input_format_name_mp3) == 0) &&            \
       !av_has_duration(ffmpeg_ctx))

// Maximum time (milliseconds) to wait for an IFrame to be delivered by the ABR library
#define MAX_WAIT_FOR_IFRAME (1000)


#define VGC_ASSET_ID "cisco_vgc_asset_id="
#define VGC_TOKEN_ID "cisco_vgc_token_id="
#define VGC_MEDIA_KEY_SYSTEM "VGCDRM"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#ifdef NDS_BUILD_SYSTEM_FUSION
// LE - reinstated for SI build...
typedef uint32_t DeviceInstance; /* TODO: The is an ffmpeg file called common.h as well so how do we manage this? */
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
AVCU_BOOL g_wv_license_key_set = FALSE;
#endif

#define MAX_SECURE_REGION_HANDLE   100

typedef struct SecureRegionHandle_t
{
    AVCU_SecureSampleCMRegion *sampleRegionInfo;
    bool occupied;
}SecureRegionHandle;


#ifdef AVCU_METADATA_USE_V2

const uint32_t x = 0x00000055;
#define is_little_endian() ( (*(char*)&x) == 0x55 )

#define AVCU_NUM_OF_WORDS_TO_FETCH  (2)
#define AVCU_WORD_SIZE              (4)
#define AVCU_INIT_VECTOR_EXPECTED_SIZE  (16)

typedef struct AVCU_ENCRYPTED_BUFFER_t
{
    uint8_t *data;
    uint32_t size;
    uint32_t offset;
}AVCU_ENCRYPTED_BUFFER;

typedef struct AVCU_DECRYPT_BUFFER_INFO_t
{
    uint32_t numSamples;
    uint32_t bufferSize;
    uint8_t *bufferDataStart;
    uint8_t *bufferDataEnd;
}AVCU_DECRYPT_BUFFER_INFO;
#endif

typedef enum AVCU_FRAME_STATUS_Tag
{
    AVCU_FRAME_STATUS_UNDEF = 0,
    AVCU_FRAME_STATUS_NO_FRAME_PRESENT,         /*!< @brief no frame loaded into memory */
    AVCU_FRAME_STATUS_NEW_FRAME_PRESENT,        /*!< @brief new frame loaded into memory */
    AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ, /*!< @brief exits in memory was read by the client */
    AVCU_FRAME_STATUS_LAST
}AVCU_FRAME_STATUS;

typedef enum AVCU_CONTEXT_MASK_Tag
{
    AVCU_CONTEXT_MASK_MAIN_CTX = 0,
    AVCU_CONTEXT_MASK_SUBT_CTX = 0x20
}AVCU_CONTEXT_MASK;

typedef enum AVCU_CONTEXT_TYPE_Tag
{
    AVCU_CONTEXT_TYPE_UNDEF = 0,
    AVCU_CONTEXT_TYPE_HORIZONTAL,               /*!< @brief horizontal playback (AVCU fetches data via HTTP for FFMPEG to decontainerise) */
    AVCU_CONTEXT_TYPE_FRAME_INJECTION,          /*!< @brief raw AV frame injection mode as used by MSE */
    AVCU_CONTEXT_TYPE_DOWNLOAD,                 /*!< @brief download context type */
    AVCU_CONTEXT_TYPE_LAST
}AVCU_CONTEXT_TYPE;

/* bit field holds the exists stream types in the container context */
typedef uint32_t AVCU_EXIST_STREAM_TYPES;


/* Every ffmpeg context is represnted by a CONTAINER_CONTEXT object */
typedef struct CONTAINER_CONTEXT_Tag
{
    /* ffmpeg data structures */
    AVFormatContext            *p_ffmpeg_ctx;
    AVBitStreamFilterContext   *p_bsfc;
    AVPacket                    pkt;

    AVCU_BOOL                   is_format_v_frame_pts_accurate; /* indicates that B frames timestamps handled correctly in this container */
    AVCU_BOOL                   use_heuristic_seek;
    double                      bytes_per_millisecond;

    /* AVCU data structures */
    AVCU_BOOL                   is_time_position_relative_to_first_frame_time;
                                    /* True:  time position of frame = frame_time - first_frame_time; (makes the first frame to be always 0)
                                       False: time position of frame = frame_time; */
    AVCU_FRAME_STATUS           frame_status;               /* Frame Status */
    uint8_t                     frame_arrived;              /* bit field indicates if frame has been arrived */

    uint32_t                    eof_threshold_value;

    AVCU_API_TIME_STAMP         cur_frame_time_position;    /* time position of current frame read (adjusted to offset) */
    AVCU_API_TIME_STAMP         last_time_position;         /* greater time position read (adjusted to offset) */
    AVCU_API_TIME_STAMP         duration;                   /* sample duration
                                                               extracted from ES/container headers */
    AVCU_API_TIME_OFFSET        offset;                     /* Signed offset in msec (see more details in AVCU_API_SetStreamOffset() ) */

    AVCU_API_SELECTED_STREAM    selected_streams;
    AVCU_API_STREAM_ID          master_stream_id;   /* used for seek */
    AVCU_CONTEXT_MASK           stream_id_mask;

    AVCU_EXIST_STREAM_TYPES     stream_type_exists;


    AVCU_API_CONTEXT_HANDLE     avcu_handle;

#ifdef USE_NDS_HTTP
    int                         is_http_source;
    AVCU_HTTP_CONTEXT_HANDLE    http_ctx_hanlde;
#endif /* USE_NDS_HTTP */

    uint8_t                     is_adts_obtained;
    uint8_t                     adts_hdr[AVCU_ADTS_HEADER_SIZE];

}CONTAINER_CONTEXT;

typedef struct AVCU_HORIZONTAL_CONTEXT_Tag
{
    CONTAINER_CONTEXT               main_container;
    CONTAINER_CONTEXT               subt_container;
    AVCU_BOOL                       streaming_started;
    AVCU_COMMON_HTTP_SERVER_CAPS    server_caps;

    AVCU_API_STREAM_INFO            stream_info;

    SYSTEM_STATUS                   notified_error;
}AVCU_HORIZONTAL_CONTEXT;


typedef struct AVCU_SESSION_Tag AVCU_SESSION;

typedef struct AVCU_DOWNLOAD_CONTEXT_Tag
{
    AVCU_SESSION                    *session;
    AVCU_CDM_API_DECRYPTER_HANDLE   decrypterHandle;
}AVCU_DOWNLOAD_CONTEXT;

typedef struct AVCU_FRAME_INJECTION_CONTEXT_Tag
{
    AVCU_SESSION                    *session;
    uint32_t                        video_stream_id;
    uint32_t                        valid_stream_id;
    void                            *pdl_playback_user_data;
    AVCU_BOOL                       in_IFrame_mode;
    AVCU_CDM_API_DECRYPTER_HANDLE   decrypterHandle;
}AVCU_FRAME_INJECTION_CONTEXT;

typedef struct VIDEO_RESOLUTION_Tag
{
    uint32_t                width;                          /* Video width in pixels */
    uint32_t                height;                         /* Video height in pixels */
} VIDEO_RESOLUTION;

typedef struct AVCU_CONTEXT_Tag
{
    AVCU_CONTEXT_TYPE                                type;
    AVCU_BOOL                                        is_in_use;
    AVCU_API_CONTEXT_HANDLE                          self_handle;
    AVCU_COMMON_URL                                  source_url;
    AVCU_API_STREAM_INFO* p_stream_info;
    AVCU_API_PARAM_USER_DATA                         user_data;
    AVCU_API_ABR_ASSET_TYPE                          abr_asset_type;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC                 error_notify_func;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX                 error_notify_func_ex;
    AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC            statistics_notify_func;
    AVCU_API_PARAM_NEW_PERIOD_STREAM_UPDATE_FUNC         new_period_update_func;
    AVCU_API_PARAM_NEW_PERIOD_ASYNC_STREAM_SELECTION_FUNC          new_period_async_stream_select_func;
    AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC       get_last_displayed_pts_func;
    AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC            asset_info_notify_func;
    AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC           pdl_playback_start_func;
    AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC pdl_playback_resolve_locator_func;
    AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC            pdl_playback_stop_func;
    AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC        download_event_notify_func;
    AVCU_BOOL                                        is_stalled;
    VIDEO_RESOLUTION                                 curr_vid_res;
    VIDEO_RESOLUTION                                 prev_vid_res;
    VIDEO_RESOLUTION                                 max_vid_res;
    uint16_t                                         netflix_opl;
    uint16_t                                         reserved;
    BOOLEAN                                          is_besteffort_set;
    uint32_t                                         initial_position;
    union
    {
        AVCU_HORIZONTAL_CONTEXT         horizontalContext;
        AVCU_FRAME_INJECTION_CONTEXT    frameInjectionContext;
        AVCU_DOWNLOAD_CONTEXT           downloadContext;
    } ctx;
} AVCU_CONTEXT;


typedef struct ACVU_BUFFER_REQUEST_Tag
{
    uint32_t                    num_samples_requested;      /* Number of samples requested for this buffer */
    uint32_t                    request_id;                 /* The unique ID for this request */
    uint32_t                    num_samples_received;       /* The number of samples actually received for this request */
    uint32_t                    sample_idx;                 /* The index of the next sample to be processed */
    bool                        isAllSampleProcessed;       /* To mark sample process status */
} AVCU_BUFFER_REQUEST;

/* Structure containing information relating to the CM region.
 *
 * The size of the CM region is defined in the configuration file.
 *   see #AVCU_FI_CM_SIZE
 *
 * The CM region is then split equally into a number of buffers as defined in the configuration file.
 *   see #AVCU_FI_CM_NUM_BUFFERS
 *
 * Each of the buffers can then contain up to a pre-configured number of data samples.
 *   see #AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER
 */
typedef struct AVCU_BUFFER_Tag
{
    uint32_t                    num_buffers;                /* Number of Buffers in the CM region */
    uint32_t                    num_samples_per_buffer;     /* Number of samples contained in a single buffer */
    uint32_t                    aux_buffer_num;             /* Buffer Number of Auxillary buffer */
    uint32_t                    buffer_size;                /* Size of a single Buffer */
    uint32_t                    sample_size;                /* Size of the sample data area */
    uint32_t                    metadata_size;              /* Size of a single item of metadata */
    uint32_t                    medadata_area_size;         /* Size of ALL items of metadata in a buffer */
    uint32_t                    metadata_area_offset;       /* The start offset of the metadata area */

    AVCU_BUFFER_REQUEST         request[AVCU_MAX_NUM_BUFFERS];  /* The array of requests for the buffers */
} AVCU_BUFFER;

struct AVCU_SESSION_Tag
{
    SYSTEMLOCATOR_Handle        asset_locator;
    SYSTEMLOCATOR_Handle        download_dir_locator;
    AVCU_API_SESSION_TYPE           type;
    AVCU_BOOL                   is_in_use;
    AVCU_CONTEXT                *ctx;
    uint32_t                    self_handle;
    uint8_t                     url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    uint32_t                    deviceInstance;
    uint32_t                    regionId;
    uint32_t                    regionSize;
    int                         cmfd;
    uint8_t                     *cmRegion;
    SYSTEMUTIL_THR_Mutex_t      sessionMutex;
    SYSTEMUTIL_SYNC_Cond_t      sessionCond;
    AVCU_API_STREAM_STATUS      stream_status;
    AVCU_API_SESSION_CB_FUNC    cbListener;
    AVCU_ABR_WRAPPER_Handle     abr_wrapper_handle;

    /* Private Buffer Data */
    AVCU_BUFFER                 buffer;
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
    uint32_t                    encryptedRegionSize;  /* Region size of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    int                         encryptedCmfd;     /* fd of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    uint8_t                     *encryptedCmRegion;    /* Region of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    uint32_t                    encryptedDeviceInstance; /* Device instance of CM in which encrypted content is shared with VGDRM and CDI for decryption */
#ifdef FEATURE_DASH_WIDEVINE_DRM
    uint32_t                    cryptoencryptedRegionSize;  /* Region size of CM in which decrypted content will be copied by the CryptoDMA */
    int                         cryptoencryptedCmfd;     /* fd of CM in which decrypted content will be copied by the CryptoDMA */
    uint8_t                     *cryptoencryptedCmRegion;    /* Region of CM in which encrypted content is shared with VGDRM and CDI for decryption */
    uint32_t                    cryptoencryptedDeviceInstance; /* Device instance of CM in which encrypted content is shared with VGDRM and CDI for decryption */
#endif
#endif
#if defined(AVCU_USES_AUX_BUFFER)
    uint8_t                     *auxBufRegion;
    uint32_t                    auxBufferSize;  /* Region size of CM priority Video or Audio Data may be written to */
#endif
#ifdef AVCU_METADATA_USE_V2
    AVCU_DECRYPT_BUFFER_INFO    *gDecryptBufferInfo;
    AVCU_ENCRYPTED_BUFFER       encryptedBuffer;
#endif

    int                         secureCmVideofd;     /* fd of secure CM in which encrypted video content is shared with Widevine DRM & CDI for decryption */
    int                         secureCmAudiofd;     /* fd of secure CM in which encrypted audio content is shared with Widevine DRM & CDI for decryption */
    uint8_t                     *secureCmVideoRegion;    /* Region of CM in which encrypted video content is shared */
    uint8_t                     *secureCmAudioRegion;    /* Region of CM in which encrypted audio content is shared */
    uint32_t                    secureCmVideoRegionSize;  /* Region size of secure CM in which encrypted video content is shared with Widevine DRM & CDI for decryption */
    uint32_t                    secureCmAudioRegionSize;  /* Region size of secure CM in which encrypted audio content is shared with Widevine DRM & CDI for decryption */
    uint32_t                    secureCmVideoDevIns;     /* fd of secure CM in which encrypted video content is shared with Widevine DRM & CDI for decryption */
    uint32_t                    secureCmAudioDevIns;     /* fd of secure CM in which encrypted audio content is shared with Widevine DRM & CDI for decryption */
    uint32_t                    secureCmVideoRegionId;   /* To keep the next available video region id */
    uint32_t                    secureCmAudioRegionId;    /* To keep the next available audio region id */
    uint32_t                    OEMCryptoSession;       /* To store oem crypto session */
    AVCU_BOOL                   exit_playback;          /* To have playback exit status and is used to break the region creation loop */
    uint32_t                    secureCmVideoRegionMax;  /* To store maximum region available in secure video contig mem */
    uint32_t                    secureCmAudioRegionMax;  /* To store maximum region available in secure adio contig mem */
    SecureRegionHandle          secureRegionHandles[MAX_SECURE_REGION_HANDLE];  /* To cache the region handles */

    uint8_t                     isSecure;               /*!< @brief the flag indicate, use secure video pipeline for playback */
    uint32_t                    sample_offset[AVCU_MAX_NUM_BUFFERS]; /* to keep the analysed sample offset */
    int32_t                     position; /* seek position */
    int32_t                     seekedRequestId; /* Request Id after Seek Call */
    AVCU_BOOL                   is_audio_invalidate_in_progress;
    uint32_t                    numStreams;
    AVCU_API_ES_STREAM_INFO     streamInfo[MAX_MSE_STREAMS];
    AVCU_BOOL                   send_seek_completed;
    SYSTEM_STATUS               playready_error_status;
    AVCU_API_SessionCallback    sessionCb; /* New generic session callback; Currently using it for listening to ad eventstream info*/
    void * sessionCbPrivData;
    AVCU_API_HTTP_REQUEST_HEADERS_PARAMS request_header_params;
    AVCU_API_HDCP_STATUS        copy_protection_status; /* This session variable is used to store the copy protection status for HLS playbacks.*/
    bool                        first_ms_sample_delivery; /* Flag to mark the first sample delivery to MS */
    uint32_t                    preferredTNLSeekIntervalInMs;   /* preferred seek interval for thumbnail scrubbing for this playback session. */
    AVCU_API_VIDEO_SELECTION_CAP video_selection_cap;
    bool                        is_thumbnail_scrubbing_active;  /* Thumbnail scrubbing is requried or not */
};

/*****************************************************************************\
\Variables
\*****************************************************************************/
/* reference to the next handle that will be retunred to the client */
static AVCU_API_CONTEXT_HANDLE      g_last_used_handle = 1U;

/* avcu main contexts */
static AVCU_CONTEXT                 g_avcu_context_array[MAX_NUM_AVCU_CONTEXTS];

/* Initialization indicator */
static uint32_t isInitialized = 0U;

/** AVCU segment ID for DIAG */
uint32_t gAvcuSegmentId;
static char avcu_version_string_buf[256] = {0};

/* AVCU session contexts */
static uint32_t                     g_last_used_session_handle = 1000U;
static AVCU_SESSION                 g_avcu_session_array[MAX_NUM_AVCU_SESSIONS];
static uint32_t                     g_current_session_handle = NULL;
static AVCU_AUDIO_FLUSH_DATA        f_flush_data;
static uint32_t                     f_request_idx = 0U;

/*Issue: In MPEG DASH VOD playback, STB crash observed on pressing STOP before playback has started.
One reason for this crash is explained below:
It is observed that, sometimes AVCU_DestroyFrameInjectionContext() and
AVCU_ABRAssetAcquireLicense() callback are executing parallelly, which is resulting
in unnecessary execution of AVCU_CDM_API_CreateDecrypterInstance () and
AVCU_CDM_API_GenerateKey even after destroy context, which is causing memory leak, or crash;
also close and removal of media key may not happen, which will affect next playback.
Fix:g_context_destroy_mutex is introduced to prevent these scenarios */
static SYSTEMUTIL_THR_Mutex_t f_api_create_destroy_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* used to synchronize secure handle access function */
static SYSTEMUTIL_THR_Mutex_t f_api_secure_handle_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static int pos_for_tnl = 0;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AVCU_ContainerCreateContext    (CONTAINER_CONTEXT* p_container_context, const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_CONTEXT_MASK mask, AVCU_API_CONTEXT_HANDLE avcu_container_handle);
static SYSTEM_STATUS AVCU_ContainerDestroyContext   (CONTAINER_CONTEXT* p_container_context);
static SYSTEM_STATUS AVCU_ContainerReadStreamInfo   (CONTAINER_CONTEXT* p_container_context,
                                                     AVCU_API_STREAM_INFO* p_stream_info,
                                                     AVCU_API_STREAM_TYPE  allowed_types);
static SYSTEM_STATUS AVCU_ContainerSelectStreamInfo (CONTAINER_CONTEXT* p_container_context, const AVCU_API_SELECTED_STREAM* pSelectedStreams);
static SYSTEM_STATUS AVCU_ContainerGetCurrentFrame  (CONTAINER_CONTEXT* p_container_context, AVCU_API_FRAME *pFrame);
static SYSTEM_STATUS AVCU_ContainerAdvanceFrame     (CONTAINER_CONTEXT* p_container_context);
static SYSTEM_STATUS AVCU_ContainerSeek             (CONTAINER_CONTEXT* p_container_context, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction);
static SYSTEM_STATUS AVCU_FilterBitStream           (CONTAINER_CONTEXT* p_container_context);
static SYSTEM_STATUS AVCU_ContainerAdvanceUntil     (CONTAINER_CONTEXT* p_container_context, AVCU_API_TIME_STAMP time_target);
static void          AVCU_GetFileDuration           (CONTAINER_CONTEXT *p_container_context);
static void          AVCU_CalculateAvgByteRate(CONTAINER_CONTEXT *p_container_context);

static SYSTEM_STATUS AVCU_MaintainSequenceHeader    (CONTAINER_CONTEXT* p_container_context);

static SYSTEM_STATUS AVCU_CreateHorizontalContext   (const AVCU_API_PARAM_BAG *p_param_bag,
                                                     const AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                     const AVCU_CONTEXT *p_ctx,
                                                     AVCU_HORIZONTAL_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_CreateDownloadContext     (const AVCU_API_PARAM_BAG *p_param_bag,
                                                     AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                     AVCU_CONTEXT *p_ctx,
                                                     AVCU_DOWNLOAD_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_CreateFrameInjectionContext(const AVCU_API_PARAM_BAG *p_param_bag,
                                                     AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                     AVCU_CONTEXT *p_ctx,
                                                     AVCU_FRAME_INJECTION_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_DestroyHorizontalContext  (AVCU_HORIZONTAL_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_DestroyFrameInjectionContext(AVCU_FRAME_INJECTION_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_DestroyDownloadContext    (AVCU_DOWNLOAD_CONTEXT *p_context);
static SYSTEM_STATUS AVCU_ReadHorizontalStreamInfo  (const AVCU_HORIZONTAL_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo);
static SYSTEM_STATUS AVCU_ReadFrameInjectionStreamInfo(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo);
static SYSTEM_STATUS AVCU_ReadDownloadStreamInfo(AVCU_DOWNLOAD_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo);

static AVCU_API_TIME_STAMP getFrameTimePosition     (const CONTAINER_CONTEXT* p_container_context);
static SYSTEM_STATUS noFrameAvailable(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_FRAME *pFrame, bool need_sleep);

static void generate_subtitles_filename(const char* source_vid, char* source_srt);

static SYSTEM_STATUS AVCU_SetContextCaps(AVCU_HORIZONTAL_CONTEXT *p_context);

static SYSTEM_STATUS initDiagSegments(void);

static SYSTEM_STATUS generate_context_handle(AVCU_API_CONTEXT_HANDLE *pHandle, AVCU_CONTEXT **pp_context);

static SYSTEM_STATUS retrieve_context_from_handle (AVCU_API_CONTEXT_HANDLE handle,
                                                AVCU_CONTEXT **pp_context);

static SYSTEM_STATUS release_context_handle (AVCU_API_CONTEXT_HANDLE handle);

static void reset_context           (AVCU_CONTEXT*      p_context);
static void reset_horizontal_context (AVCU_HORIZONTAL_CONTEXT *p_context);
static void reset_frame_injection_context (AVCU_FRAME_INJECTION_CONTEXT *p_context);
static void reset_download_context (AVCU_DOWNLOAD_CONTEXT *p_context);
static void reset_container_context (CONTAINER_CONTEXT* p_container_context);

static SYSTEM_STATUS generate_session_handle(uint32_t *p_handle, AVCU_SESSION **pp_session);
static SYSTEM_STATUS retrieve_session_from_handle (uint32_t handle, AVCU_SESSION **pp_session);
static SYSTEM_STATUS release_session (uint32_t handle);
static void reset_session (AVCU_SESSION *p_session);

static AVCU_API_STREAM_TYPE convert_ffmpeg_media_type_2_avcu_stream_type(enum AVMediaType codec_type);

static void set_avcu_encoding_parameters(const AVCodecContext *p_ffmpeg_codec, AVCU_API_ES_PARAMS *p_avcu_es_params);

static AVCU_CONTEXT_TYPE url_to_context_type(const char *url);

static void AVCU_API_HTTPErrorNotify(AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status, AVCU_BOOL b_direct_notification);

void AVCU_API_ABRContentRetrievalErrorNotifyEx(uint32_t avcu_session_handle, AVCU_API_ERROR_STATUS *error_status);
static void AVCU_API_ABRContentRetrievalErrorNotify(uint32_t avcu_session_handle, SYSTEM_STATUS status);
static void AVCU_API_ABRIndexErrorNotifyEx(uint32_t avcu_session_handle, AVCU_API_ERROR_STATUS *error_status);
static void AVCU_API_ABRIndexErrorNotify(uint32_t avcu_session_handle, SYSTEM_STATUS status);
STATUS AVCU_API_ReadDiagnosticsCallback(ABR_DIAGNOSTICS_REPORT *diag_report, XCONNECTION *xconn);
static void AVCU_ABRNewPeriodSyncStreamSelection(uint32_t avcu_session_handle, AVCU_API_STREAM_INFO *streamInfo, AVCU_API_SELECTED_STREAM *p_selectedStreams);
static void AVCU_ABRPlaybackProgressMetadataNotify(uint32_t avcu_session, AVCU_API_PLAYBACK_PROGRESS_METADATA playback_progress_metadata);

// ABR Wrapper callbacks
static void AVCU_ABRStatisticsNotify(uint32_t avcu_session_handle, AVCU_API_ABR_STATISTICS *abr_statistics);
static void AVCU_ABRAssetInfoNotify(uint32_t avcu_session_handle, AVCU_API_ABR_ASSET_INFO *abr_asset_info);
static void AVCU_ABRDiskFailureNotify(uint32_t avcu_session_handle, uint32_t status);
static void AVCU_ABRDownloadEofNotify(uint32_t avcu_session_handle);
static SYSTEM_STATUS AVCU_ABRGetLastDisplayedPts(uint32_t avcu_session_handle, xint64_t *pts);
static void AVCU_ABRNewPeriodStreamUpdate(uint32_t avcu_session_handle, AVCU_API_SELECTED_STREAM selectedStreams, AVCU_API_STREAM_INFO *streamInfo);
static void AVCU_ABRNewPeriodAsyncStreamSelection(uint32_t avcu_session_handle, AVCU_API_STREAM_INFO *streamInfo);
static void AVCU_Buffer_SendFailureEvent (AVCU_SESSION *p_session);
static SYSTEM_STATUS AVCU_ABRAssetDecryptHandler(uint32_t avcu_session,
                                                 int sectionInfoFlag,
                                                 uint8_t *pCiphertext,
                                                 uint32_t pCiphertextLen,
                                                 const uint8_t *keyId,
                                                 uint32_t keyIdLen,
                                                 uint8_t *iv);

static SYSTEM_STATUS AVCU_ABRAssetAcquireLicense(
        const uint32_t avcu_session,
        const uint8_t *mediaKeySystem,
        const uint8_t *initData,
        uint32_t    initDataLen,
        const uint8_t *appData,
        uint32_t    appDataLen) ;

STATUS AVCU_ABRAssetDownloadClearkeyKey(const uint32_t avcuSession,
                                               const uint8_t *mediaKeySystem,
                                               const uint8_t *keyUri);

static void AVCU_API_LogCallback (void* ptr, int level, const char *fmt, va_list args);

static SYSTEM_STATUS AVCU_Buffer_Init                      (AVCU_SESSION *p_session);
static SYSTEM_STATUS AVCU_Buffer_GetBufferParams           (const AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t *sampleSegmentOffset, uint32_t *sampleSegmentLength, uint32_t *metadataSegmentOffset, uint32_t *metadataEntryLength);
static SYSTEM_STATUS AVCU_Buffer_SendRequestSamplesEvent   (AVCU_SESSION *p_session, uint32_t buffer_num);
static void          AVCU_Buffer_SendSeekStartedEvent      (AVCU_SESSION *p_session, int32_t position);
static void          AVCU_Buffer_SendSeekCompletedEvent    (AVCU_SESSION *p_session);
static SYSTEM_STATUS AVCU_Buffer_GetBufferNumFromRequestId (const AVCU_SESSION *p_session, uint32_t request_id, uint32_t *buffer_num);
static SYSTEM_STATUS AVCU_Buffer_GetBufferStatus           (const AVCU_SESSION *p_session, uint32_t buffer_num, bool *is_request_outstanding, uint32_t *num_samples_ready, uint32_t *request_id);
static SYSTEM_STATUS AVCU_Buffer_GetNextEmptyBuffer        (AVCU_SESSION *p_session, uint32_t *buffer_num, bool *found, bool *is_request_outstanding);
static SYSTEM_STATUS AVCU_Buffer_GetNextBufferWithData     (AVCU_SESSION *p_session, uint32_t *request_id, uint32_t *buffer_num, bool *found);
static SYSTEM_STATUS AVCU_Buffer_IsSampleValid             (AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t sample_num, bool *is_valid);
#ifndef AVCU_METADATA_USE_V2
static SYSTEM_STATUS AVCU_Buffer_GetSample                 (AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t sample_num, AVCU_METADATA_V1 **metadata, uint8_t **sample, bool *found);
static SYSTEM_STATUS AVCU_Buffer_GetCurrentSample          (AVCU_SESSION *p_session, AVCU_METADATA_V1 **metadata, uint8_t **sample, bool *found,bool *is_invalid);
#else
static SYSTEM_STATUS AVCU_Buffer_GetSample                 (AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t sample_num, AVCU_METADATA_V2 **metadata, uint8_t **sample, bool *found);
static SYSTEM_STATUS AVCU_Buffer_GetCurrentSample          (AVCU_SESSION *p_session, AVCU_METADATA_V2 **metadata, uint8_t **sample, bool *found,bool *is_invalid);
#ifdef AVCU_ABR_METADATA_HANDLING
static SYSTEM_STATUS AVCU_Buffer_GetKeyId                  (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint32_t sample_count, uint8_t *sample, ACVU_CDM_RAW_DATA *pKeyId);
static SYSTEM_STATUS AVCU_Buffer_GetInitVector             (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint32_t sample_count, uint8_t *sample, ACVU_CDM_RAW_DATA *pInitVector);
static SYSTEM_STATUS AVCU_Buffer_GetSubSampleInfo          (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint32_t sample_count, uint8_t *sample, ACVU_CDM_RAW_DATA *pSubsampleInfo);
static void AVCU_Buffer_IsClearContent                          (AVCU_METADATA_V2 *metadata,uint32_t    sample_count,bool *pClearContent);
#else
static SYSTEM_STATUS AVCU_Buffer_GetKeyId                  (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint8_t *sample, ACVU_CDM_RAW_DATA *pKeyId);
static SYSTEM_STATUS AVCU_Buffer_GetInitVector             (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint8_t *sample, ACVU_CDM_RAW_DATA *pInitVector);
static SYSTEM_STATUS AVCU_Buffer_GetSubSampleInfo          (AVCU_SESSION *p_session, AVCU_METADATA_V2 *metadata, uint8_t *sample, ACVU_CDM_RAW_DATA *pSubsampleInfo);
static void AVCU_Buffer_IsClearContent                          (AVCU_METADATA_V2 *metadata,bool *pClearContent);
#endif
#endif
static SYSTEM_STATUS AVCU_Buffer_AdvanceCurrentSample      (AVCU_SESSION *p_session);
static SYSTEM_STATUS AVCU_Buffer_RequestSamples            (AVCU_SESSION *p_session, bool *found, bool *is_request_outstanding);
static SYSTEM_STATUS AVCU_Buffer_ValidateReceivedSamples   (AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t num_samples);

static void parse_drm_query_strings_from_url(char * url_path, uint32_t url_length);
static void get_next_url_param(char          *p_url,
                               const char    *var,
                               const char   **p_val,
                               uint32_t      *p_val_len);
static void avcu_api_abr_wrapper_SessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

static SYSTEM_STATUS AVCU_GetFrameInjectionPosition(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_POSITION_TYPE position_type, int *position);

#ifdef AVCU_METADATA_USE_V2
static void AVCU_Buffer_GetWord(uint8_t *addr, uint32_t offset, uint32_t *word);

static SYSTEM_STATUS AVCU_Buffer_AllocDecryptBuffers(AVCU_SESSION *p_session);

static SYSTEM_STATUS AVCU_Buffer_DeallocDecryptBuffers( AVCU_SESSION *p_session );

static SYSTEM_STATUS AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber(AVCU_SESSION *p_session,
                                                                      AVCU_METADATA_V2 *metadata,
                                                                      uint32_t buffer_num,
                                                                      uint8_t **decrypt_buffer);

static SYSTEM_STATUS AVCU_Buffer_ProcessSubsamples(AVCU_SESSION *p_session,
                                            uint8_t *pInBuf,
                                            uint8_t *pOutBuf,
                                            uint8_t *pEncDecBuf,
                                            ACVU_CDM_RAW_DATA *pSubSampleInfo,
                                            bool bConcatenated);

static SYSTEM_STATUS AVCU_Buffer_AnalyseSample_SVP(AVCU_SESSION *p_session,
                                               AVCU_METADATA_V2 *metadata,
                                               uint8_t *sample);

static SYSTEM_STATUS AVCU_Buffer_AnalyseSample(AVCU_SESSION *p_session,
                                               AVCU_METADATA_V2 *metadata,
                                               uint8_t *sample,
                                               uint8_t **decrypted_sample);

static SYSTEM_STATUS AVCU_Buffer_GetDecryptedSample(AVCU_SESSION *p_session,
                                                    uint32_t buffer_num,
                                                    uint32_t sample_num,
                                                    AVCU_METADATA_V2 **metadata,
                                                    uint8_t **sample,
                                                    bool *found);

static SYSTEM_STATUS AVCU_Buffer_AnalyseAndDecryptReceivedSamples(AVCU_SESSION *p_session,
                                                                  uint32_t buffer_num,
                                                                  AVCU_METADATA_V2 *metadata,
                                                                  uint8_t *sample);

#endif
static void cdm_session_callback(
        AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
        const void *userData,
        AVCU_CDM_API_EventType eventType,
        const uint8_t *eventData,
        uint32_t eventLen);

#ifdef FEATURE_MULTI_PROC_SYSTEM
static void AVCU_API_CleanUp_Handler ( CRASH_INFO *CrashInfo );
#endif /* FEATURE_MULTI_PROC_SYSTEM */
static SYSTEM_STATUS AVCU_GetServiceCertificate(ACVU_CDM_RAW_DATA *serviceCertificateData);


static SYSTEM_STATUS AVCU_AddSecureRegionHandleToCache(AVCU_SESSION *p_session, AVCU_SecureSampleCMRegion *sampleRegionInfo) ;
static SYSTEM_STATUS AVCU_RemoveSecureRegionHandleFromCache(AVCU_SESSION *p_session, AVCU_SecureSampleCMRegion *sampleRegionInfo, AVCU_BOOL bDestroyRegion) ;
static SYSTEM_STATUS AVCU_RemoveAllSecureRegionHandleInCache(AVCU_SESSION *p_session) ;
static AVCU_SecureSampleCMRegion* AVCU_CreateSecureSampleBufferRegion(AVCU_SESSION *p_session,
                                                            uint32_t stream_type,
                                                            uint32_t sample_size);
static SYSTEM_STATUS AVCU_API_DeleteSecureSampleBufferRegion (AVCU_SecureSampleCMRegion *sampleRegionInfo, AVCU_BOOL bExitPlayback);
static SYSTEM_STATUS AVCU_OpenSecureContiguousMemoryDevices (AVCU_SESSION *p_session );
static SYSTEM_STATUS AVCU_CloseSecureContiguousMemoryDevices (AVCU_SESSION *p_session );
static void AVCU_WidevineCencIvIncrement(uint8_t* pivData);

static SYSTEM_STATUS AVCU_OpenAndMMapContiguousMemoryDevice(const char * name,
                                                            uint32_t *size,
                                                            const uint32_t regionID,
                                                            int * fd,
                                                            void ** mmapped_region,
                                                            uint32_t * deviceInstance,
                                                            uint8_t streamtype,
                                                            uint32_t *numRegionsMax);

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS(int32_t fd, uint32_t *version )
{
    int32_t rv;
    rv = ioctl(fd, CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS, version);
    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX(int32_t fd, uint32_t version, void *capsv )
{
    int32_t rv;
    ContiguousMemoryCapsEx caps;

    caps.version = version;
    DIAG_DECLARE_FUNCTION("AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX");

    if ((version & CONTIGUOUS_MEMORY_CAP_V1)== CONTIGUOUS_MEMORY_CAP_V1)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Get CONTIGUOUS_MEMORY_CAP_V1 caps"));
        caps.capability = capsv;
        caps.capabilitySize = sizeof(ContiguousMemoryCapsV1);
    }
    else if ((version & CONTIGUOUS_MEMORY_CAP_V2)== CONTIGUOUS_MEMORY_CAP_V2)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Get CONTIGUOUS_MEMORY_CAP_V2 caps"));
        caps.capability = capsv;
        caps.capabilitySize = sizeof(ContiguousMemoryCapsV2);
    }
    else
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Get CONTIGUOUS_MEMORY_CAP_Vx caps"));
    }

    rv = ioctl(fd, CONTIGUOUS_MEMORY_GET_CAPS_EX, &caps);

    DIAG_LOG_MIL(gAvcuSegmentId, ("CONTIGUOUS_MEMORY_GET_CAPS_EX ret = %d", rv));

    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_CONFIGURE(int32_t fd, uint8_t appusageType, uint8_t type, int length )
{
    int32_t rv = 0;
    ContiguousMemoryConfigure config;

    config.appUsageType = CONTIGUOUS_MEMORY_APPLICATION_USE_SECURE;
    config.areaType = type;
    config.length = (size_t)length;
    rv = ioctl(fd, CONTIGUOUS_MEMORY_CONFIGURE, &config);

    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE(int32_t fd, size_t *size )
{
    int32_t rv;
    DIAG_DECLARE_FUNCTION("AVCU_CDI_CONTIGUOUS_MEMORY_SET_BUFFER_SIZE");
    rv = ioctl(fd, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, size);
    DIAG_LOG_MIL(gAvcuSegmentId, ("CONTIGUOUS_MEMORY_SET_BUFFER_SIZE = %d return value = %d", *size, rv));

    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE(int32_t fd, uint32_t *deviceInstance )
{
    int32_t rv;
    uint32_t dev_instance = 10;
    DIAG_DECLARE_FUNCTION("AVCU_CDI_CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE");

    rv = ioctl(fd, CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE, &dev_instance);
    DIAG_LOG_MIL(gAvcuSegmentId, ("CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE = %d return value = %d", dev_instance, rv));
    *deviceInstance = dev_instance;

    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_CREATE_REGION(int32_t fd, uint32_t regionID, uint32_t offset, uint32_t length )
{
    int32_t rv = 0;
    ContiguousMemoryCreateRegion region;
    DIAG_DECLARE_FUNCTION("AVCU_CDI_CONTIGUOUS_MEMORY_CREATE_REGION");

    DIAG_LOG_MIL(gAvcuSegmentId, ("CONTIGUOUS_MEMORY_CREATE_REGION length = %d, regionID = %d", length, regionID));

    region.regionID = regionID;
    region.offset   = offset;
    region.length   = length ;
    rv = ioctl(fd, CONTIGUOUS_MEMORY_CREATE_REGION, &region);
    //*offset = region.offset;

    DIAG_LOG_MIL(gAvcuSegmentId, ("CONTIGUOUS_MEMORY_CREATE_REGION length = %d, offset = %d regionID = %d ret = %d",
                region.length, region.offset, region.regionID, rv));

    return rv;
}

static int32_t AVCU_CDI_CONTIGUOUS_MEMORY_DESTROY_REGION(int32_t fd, uint32_t *regionID )
{
    int32_t rv;
    rv = ioctl(fd, CONTIGUOUS_MEMORY_DESTROY_REGION, regionID);
    return rv;
}

static int32_t AVCU_CDI_CM_MAPPER_CONFIGURE(int32_t mapperID, uint32_t devInstance, uint32_t length, uint32_t mem_type, uint32_t regionID )
{
    int32_t rv = 0;
    CMMapperConfigure config;

    config.deviceInstance = devInstance;
    config.regionID = regionID;
    config.memoryType = CM_MAPPER_TYPE_CACHED;
    config.length   = length;
    rv = ioctl(mapperID, CM_MAPPER_CONFIGURE, &config);
    return rv;
}

static int32_t AVCU_CDI_CM_MAPPER_GET_DEVICE_INSTANCE(int32_t mapperfd, uint32_t *deviceInstance )
{
    int32_t rv;
    rv = ioctl(mapperfd, CM_MAPPER_GET_DEVICE_INSTANCE, deviceInstance);
    return rv;
}


static int32_t AVCU_CDI_CM_MAPPER_GET_REGION_HANDLE(int32_t mapperfd, uint32_t *deviceInstance, uint32_t regionID, uint64_t *region_handle )
{
    int32_t rv;
    CMMapperMemoryRegion mapper_memory_region;
    DIAG_DECLARE_FUNCTION("AVCU_CDI_CM_MAPPER_GET_REGION_HANDLE");

    mapper_memory_region.deviceInstance = deviceInstance;
    mapper_memory_region.regionID = regionID;
    mapper_memory_region.regionHandle = 0;

    rv = ioctl(mapperfd, CM_MAPPER_GET_REGION_HANDLE, &mapper_memory_region);
    *region_handle = (uint64_t *)mapper_memory_region.regionHandle;
    DIAG_LOG_MIL(gAvcuSegmentId, ("CM_MAPPER_GET_REGION_HANDLE status = %d mapper region = %p\n", rv, mapper_memory_region.regionHandle));

    return rv;
}

SYSTEM_STATUS AVCU_API_GetCurrentSessionOutputMode (bool *sessionOutputMode)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION *p_session = NULL;
    uint32_t        i = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetCurrentSessionOutputType");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    *sessionOutputMode = false;

    /* find the avcu session in use */
    for(i=0U; i< MAX_NUM_AVCU_SESSIONS; ++i)
    {
        if(g_avcu_session_array[i].is_in_use == AVCU_BOOL_TRUE)
        {
            p_session = &g_avcu_session_array[i];
            break;
        }
    }

    /* check the session type and secure flag and update the play session mode */
    if (p_session != NULL)
    {
        *sessionOutputMode = p_session->isSecure;
        DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU session output mode %d", *sessionOutputMode));
        status = AVCU_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU session is not in USE"));
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

#ifdef AVCU_METADATA_USE_V2

/**
 * @brief Allocate the internal decrypt buffers and their corresponding struct within the session
 *
 * @param[in] p_session:              Pointer to the AVCU session structure.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_AllocDecryptBuffers(AVCU_SESSION *p_session)
{
   SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
   AVCU_DECRYPT_BUFFER_INFO *decrypt_buf_info = NULL;
   uint32_t buffer_size = 0U;
   uint32_t idx = 0U;

   DIAG_DECLARE_FUNCTION("AVCU_Buffer_AllocDecryptBuffers");
   DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

   if(p_session == NULL)
   {
       DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid Params"));
   }
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
   else if(p_session->encryptedRegionSize == 0U)
   {
       DIAG_LOG_ERROR(gAvcuSegmentId, ("Shared Memory region is still not initialized"));
   }
   else
   {
       buffer_size = p_session->encryptedRegionSize;

       /* Allocate EncDec Buffer */
       p_session->encryptedBuffer.data = p_session->encryptedCmRegion;
       DIAG_LOG_INFO(gAvcuSegmentId, ("p_session->encryptedBuffer.data 0x%X", p_session->encryptedBuffer.data));
       p_session->encryptedBuffer.size = buffer_size;
       p_session->encryptedBuffer.offset = 0U;
       status = AVCU_API_STATUS_OK;
    }
#else /* use heap memory, if contig memory is not available or not required */
    buffer_size = AVCU_DEFAULT_CM_LENGTH;

    /* Allocate EncDec Buffer */
    if((p_session->encryptedBuffer.data = AVCU_MEM_malloc(buffer_size)) == NULL)
    {
        buffer_size = 0;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("encryptedBuffer Allocation Failed"));
        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("p_session->encryptedBuffer.data 0x%X", p_session->encryptedBuffer.data));
        p_session->encryptedBuffer.size = buffer_size;
        p_session->encryptedBuffer.offset = 0U;
        status = AVCU_API_STATUS_OK;
   }
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE || AVCU_DECRYPTION_USES_SHARED_MEMORY */

#ifndef AVCU_AVOID_DECRYPT_BUFFER_FROM_HEAP

    if(status == AVCU_API_STATUS_OK)
    {
       if((p_session->gDecryptBufferInfo = (AVCU_DECRYPT_BUFFER_INFO *) AVCU_MEM_malloc(p_session->buffer.num_buffers * sizeof(AVCU_DECRYPT_BUFFER_INFO))) == NULL)
       {
           DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_DECRYPT_BUFFER_INFO Allocation Failed"));
           status = AVCU_API_STATUS_FAILURE;
       }
       else
       {
           /* Initialize the decrypt buffer info */
           memset(p_session->gDecryptBufferInfo, 0U, (p_session->buffer.num_buffers * sizeof(AVCU_DECRYPT_BUFFER_INFO)));

           for(idx = 0U; idx < (p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS); ++idx)
           {
               decrypt_buf_info = &p_session->gDecryptBufferInfo[idx];
               decrypt_buf_info->numSamples = p_session->buffer.num_samples_per_buffer;
               decrypt_buf_info->bufferSize = (p_session->regionSize/(p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS));
               decrypt_buf_info->bufferDataStart = (uint8_t *) AVCU_MEM_malloc(p_session->gDecryptBufferInfo->bufferSize);
               if(decrypt_buf_info->bufferDataStart == NULL)
               {
                   DIAG_LOG_ERROR(gAvcuSegmentId, ("Allocation failed for decrypt buffers"));
                   status = AVCU_API_STATUS_FAILURE;
                   break;
               }
               else
               {
                   decrypt_buf_info->bufferDataEnd = decrypt_buf_info->bufferDataStart + p_session->gDecryptBufferInfo->bufferSize;
                   DIAG_LOG_INFO(gAvcuSegmentId, ("Decrypt Buffer %d buffer starts @ %#x ends @ %#x buffer size %#x",
                                                  idx, decrypt_buf_info->bufferDataStart, decrypt_buf_info->bufferDataEnd, decrypt_buf_info->bufferSize));
               }
           }
#if defined(AVCU_USES_AUX_BUFFER)
               decrypt_buf_info = &p_session->gDecryptBufferInfo[p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS];
               decrypt_buf_info->numSamples = SAMPLE_REQUEST_FOR_AUX_BUFFER;
               decrypt_buf_info->bufferSize = p_session->auxBufferSize;
               decrypt_buf_info->bufferDataStart = (uint8_t *) AVCU_MEM_malloc(p_session->auxBufferSize);
               if(decrypt_buf_info->bufferDataStart == NULL)
               {
                   DIAG_LOG_ERROR(gAvcuSegmentId, ("Allocation failed for decrypt buffers"));
                   status = AVCU_API_STATUS_FAILURE;
               }
               else
               {
                   decrypt_buf_info->bufferDataEnd = decrypt_buf_info->bufferDataStart + p_session->auxBufferSize;
                   DIAG_LOG_INFO(gAvcuSegmentId, ("Decrypt Aux Buffer %d buffer starts @ %#x ends @ %#x buffer size %#x",
                                                  p_session->buffer.num_buffers-1, decrypt_buf_info->bufferDataStart, decrypt_buf_info->bufferDataEnd, decrypt_buf_info->bufferSize));
               }
#endif /*#if defined(AVCU_USES_AUX_BUFFER)*/
       }
   }

   if(status != AVCU_API_STATUS_OK)
   {
      (void) AVCU_Buffer_DeallocDecryptBuffers(p_session);
   }
#endif /*#ifndef AVCU_AVOID_DECRYPT_BUFFER_FROM_HEAP*/

   DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
   return status;
}

/**
 * @brief Deallocate the internal decrypt buffers and their corresponding struct within the session
 *
 * @param[in] p_session:              Pointer to the AVCU session structure.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_DeallocDecryptBuffers( AVCU_SESSION *p_session )
{
   SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
   AVCU_DECRYPT_BUFFER_INFO *decrypt_buf_info = NULL;
   uint32_t idx = 0U;

   DIAG_DECLARE_FUNCTION("AVCU_Buffer_DeallocDecryptBuffers");
   DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

   if(p_session == NULL)
   {
       DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid Params"));
   }
   else
   {
       for(idx = 0U; idx < p_session->buffer.num_buffers; ++idx)
       {
           decrypt_buf_info = &p_session->gDecryptBufferInfo[idx];

           if(decrypt_buf_info)
           {
               if(decrypt_buf_info->bufferDataStart != NULL)
               {
                   AVCU_MEM_free(decrypt_buf_info->bufferDataStart);
               }

               memset(decrypt_buf_info, 0, sizeof(AVCU_DECRYPT_BUFFER_INFO));
           }
       }

       AVCU_MEM_free(p_session->gDecryptBufferInfo);

       DIAG_LOG_INFO(gAvcuSegmentId, ("Decrypt Buffer freed successfully "));

#if !defined(AVCU_DECRYPTION_USES_CM_DEVICE)
       AVCU_MEM_free(p_session->encryptedBuffer.data);
#endif
       status = AVCU_API_STATUS_OK;
   }

   DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );

   return status;
}

/**
 * @brief Get a word i.e., the length of subsamples in the subsample info table
 *
 * @param[in] addr      : The buffer address from which to get a word
 * @param[in] offset    : The offset into the buffer
 * @param[in/out] word  : The word to be returned
**/
void AVCU_Buffer_GetWord(uint8_t *addr, uint32_t offset, uint32_t *word)
{
   *word = *(uint32_t *)(addr + offset);
}

/**
 * @brief Get the decrypt buffer offset given the buffer number
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] metadata: metadata corresponding to this sample
 * @param[in] buffer_num: Decrypt buffer number
 * @param[in/out] decrypt_buffer: Decrypt buffer offset based on the sample offset in CM region
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */

static SYSTEM_STATUS AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber(AVCU_SESSION *p_session,
                                                                      AVCU_METADATA_V2 *metadata,
                                                                      uint32_t buffer_num,
                                                                      uint8_t **decrypt_buffer)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_DECRYPT_BUFFER_INFO *decrypt_buf_info = NULL;
    uint32_t offset = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || (metadata == NULL) || (decrypt_buffer == NULL))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid param"));
    }
    else
    {
        decrypt_buf_info = &p_session->gDecryptBufferInfo[buffer_num];

        if(decrypt_buf_info)
        {
            /* Make sure we get the correct offset into the decrypt buffer */
            if(metadata->offset >= (decrypt_buf_info->bufferSize * buffer_num))
            {
                offset = metadata->offset - (decrypt_buf_info->bufferSize * buffer_num);
            }
            else
            {
                offset = metadata->offset;
            }

            if((decrypt_buf_info->bufferDataStart + offset) <= decrypt_buf_info->bufferDataEnd)
            {
                *decrypt_buffer = decrypt_buf_info->bufferDataStart + offset;
                DIAG_LOG_INFO(gAvcuSegmentId, (" decrypt_buffer %#x, buffer_num %u offset %#x ", *decrypt_buffer, buffer_num, offset));
                status = AVCU_API_STATUS_OK;
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, (" Decrypt buffer %#x limit exceeds offset %#x > buffer end %#x buffer_num %u ",
                            decrypt_buf_info->bufferDataStart, decrypt_buf_info->bufferDataStart + offset, decrypt_buf_info->bufferDataEnd, buffer_num));
            }
        }
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Concatenate all the encrypted subsamples in a sample
 * and store them in a buffer and change its offset accordingly
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] pEncryptedSubSample: Subsample to be concatenated
 * @param[in] length: Subsample length
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */

static SYSTEM_STATUS AVCU_Buffer_ConcatenateEncryptedData(AVCU_SESSION *p_session,
                                                          uint8_t *pEncryptedSubSample,
                                                          uint32_t length)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_ENCRYPTED_BUFFER *pEncryptedBuffer = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_ConcatenateEncryptedData");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || pEncryptedSubSample == NULL )
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else
    {
        pEncryptedBuffer = &p_session->encryptedBuffer;

        if(pEncryptedBuffer->data == NULL)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, (" Encrypted Buffer is not yet allocated "));
        }
        else if((pEncryptedBuffer->offset + length) > pEncryptedBuffer->size)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, (" Incoming sample size %u exceeds encrypted Buffer size %u ",
                                            (pEncryptedBuffer->offset + length), pEncryptedBuffer->size));
        }
        else
        {
            memcpy((pEncryptedBuffer->data + pEncryptedBuffer->offset), pEncryptedSubSample, length);
            pEncryptedBuffer->offset += length;

            status = AVCU_API_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Main routinue that does these two things:
 *        1) Concatenates all the encrypted subsamples in a sample
 *        2) Once concatenated, decrypt the concatenated encrypted subsamples in-place
 *
 * @param[in] p_session         : Pointer to the AVCU session structure
 * @param[in] pInBuf            : Input buffer containing both clear and encrypted subsamples
 * @param[in/out] pOutBuf       : Output buffer containing the decrypted sample
 * @param[in/out] pEncDecBuf    : A buffer may contain encrypted/decrypted subsamples
 * @param[in] pSubSampleInfo    : Subsample Info
 * @param[in] bConcatenated     : A flag to decide the status of concatenation
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_ProcessSubsamples(AVCU_SESSION *p_session,
                                            uint8_t *pInBuf,
                                            uint8_t *pOutBuf,
                                            uint8_t *pEncDecBuf,
                                            ACVU_CDM_RAW_DATA *pSubSampleInfo,
                                            bool bConcatenated)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t subsampleLengthClear = 0U;
    uint32_t subsampleLengthEncrypted = 0U;
    uint32_t idx = 0U;
    uint32_t offset = 0U;
    uint32_t offset_enc = 0U;
    uint32_t bytes_per_loop = 0U;
    uint32_t element_size = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_ProcessSubsamples");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || pInBuf == NULL || pOutBuf == NULL || pEncDecBuf == NULL || pSubSampleInfo == NULL)
    {
       DIAG_LOG_ERROR(gAvcuSegmentId, (" Invalid Params"));
       status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        bytes_per_loop = (AVCU_NUM_OF_WORDS_TO_FETCH * AVCU_WORD_SIZE);
        element_size = pSubSampleInfo->size/bytes_per_loop;

        for(idx = 0U; idx < element_size; ++idx)
        {
            AVCU_Buffer_GetWord(pSubSampleInfo->pData, (idx * bytes_per_loop), &subsampleLengthClear);
            AVCU_Buffer_GetWord(pSubSampleInfo->pData, ((idx * bytes_per_loop) + AVCU_WORD_SIZE), &subsampleLengthEncrypted);

            DIAG_LOG_INFO(gAvcuSegmentId, ("subsampleLengthClear %u subsampleLengthEncrypted %u", subsampleLengthClear, subsampleLengthEncrypted));

            /* End of sample */
            if(subsampleLengthClear == 0U && subsampleLengthEncrypted == 0U)
            {
               /**/
            }
            /* Only clear subsample */
            else if(subsampleLengthEncrypted == 0U && subsampleLengthClear != 0U)
            {
                if(bConcatenated)
                {
                    /* Copy the clear data first */
                    memcpy((pOutBuf + offset), (pInBuf + offset), subsampleLengthClear);
                }

                offset += subsampleLengthClear;
            }
            /* Only encrypted subsample */
            else if(subsampleLengthEncrypted != 0U && subsampleLengthClear == 0U)
            {
                if(bConcatenated)
                {
                    /* Copy decrypted content to out buffer */
                    memcpy((pOutBuf + offset), (pEncDecBuf + offset_enc), subsampleLengthEncrypted);

                    offset_enc += subsampleLengthEncrypted;
                }
                else
                {
                    if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_ConcatenateEncryptedData(p_session,
                                                                                 (pInBuf + offset),
                                                                                 subsampleLengthEncrypted)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_ConcatenateEncryptedData Failed"));
                        status = AVCU_API_STATUS_FAILURE;
                        break;
                    }
                    else
                    {
                        /**/
                    }
                }

                offset += subsampleLengthEncrypted;
            }
            /* Both clear and encrypted subsample */
            else
            {
                if(bConcatenated)
                {
                    /* Copy the clear data first */
                    memcpy((pOutBuf + offset), (pInBuf + offset), subsampleLengthClear);

                    offset += subsampleLengthClear;

                    /* Copy the decrypted content next; make sure you move the pInBuf as well here */
                    memcpy((pOutBuf + offset), (pEncDecBuf + offset_enc), subsampleLengthEncrypted);

                    offset += subsampleLengthEncrypted;
                    offset_enc += subsampleLengthEncrypted;
                }
                else
                {
                    /* Move the pInBuf to point to the encrypted subsample */
                    offset += subsampleLengthClear;

                    if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_ConcatenateEncryptedData(p_session,
                                                                                 (pInBuf + offset),
                                                                                 subsampleLengthEncrypted)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_ConcatenateEncryptedData Failed"));
                        status = AVCU_API_STATUS_FAILURE;
                        break;
                    }
                    else
                    {
                        offset += subsampleLengthEncrypted;
                    }
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

#ifdef AVCU_ABR_METADATA_HANDLING
static void AVCU_Buffer_IsClearContent(AVCU_METADATA_V2 *metadata,
                                                    uint32_t    sample_count,
                                                    bool *pClearContent)
#else
static void AVCU_Buffer_IsClearContent(AVCU_METADATA_V2 *metadata,
                                        bool *pClearContent)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_IsClearContent");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(metadata == NULL || pClearContent == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
#ifdef AVCU_ABR_METADATA_HANDLING
    else if(metadata->cenc_info[sample_count].subSampleInfoLen == 0U)
#else
    else if(metadata->subSampleInfoLen == 0U)
#endif
    {
        *pClearContent = true;
    }
    else
    {
        *pClearContent = false;
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
}

static void AVCU_WidevineCencIvIncrement(uint8_t* pivData)
{
    uint32_t ivIndex = 16;

    do
    {
        if(++pivData[--ivIndex] != 0)
        {
            return;
        }
    }while(ivIndex > 8);
}

/**
 * @brief To copy the sample to secure contig memory using
 * existing CDM session or OEM Crypto copy function
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] stream_type: stream type of the sample
 * @param[in] InBuffer: sample to be copied
 * @param[in] buffer_size: sample buffer size, OutBuffer
 * @param[out] OutBuffer: secure handle
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */

static SYSTEM_STATUS AVCU_CopyClearBuffer (
                    AVCU_SESSION *p_session, uint32_t stream_type, const uint8_t *InBuffer, uint32_t buffer_size, void *OutBuffer)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CopyClearBuffer");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || InBuffer == NULL )
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else
    {

        DIAG_LOG_INFO(gAvcuSegmentId, ("p_session %p InBuffer %p", p_session, InBuffer));

        status =  AVCU_CDM_API_CopyClearBuffer (stream_type,
                    InBuffer, buffer_size, OutBuffer);

        /*
         * if copy clear buffer function status is session available,
         * then WV CDM decrypt function can be used to copy the sample to secure contig memory
         */
        if (status == AVCU_CDM_API_STATUS_SESSION_AVAILABLE)
        {
            ACVU_CDM_RAW_DATA KeyId;
            ACVU_CDM_RAW_DATA InitVector;
            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info;

            subsample_info.is_secure = p_session->isSecure;
            subsample_info.is_video = ( stream_type == AVCU_API_STREAM_TYPE_VIDEO)?true:false;
            subsample_info.SecureRegionOffset = 0;
            subsample_info.is_clear = true;
            subsample_info.block_offset = 0;
            subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST;
            subsample_info.output_length = buffer_size;
            KeyId.pData = NULL;
            KeyId.size = 0;
            InitVector.pData = NULL;
            InitVector.size = 0;
            status = AVCU_CDM_API_DecryptSubSampleData(p_session->self_handle,
                            &KeyId,
                            InBuffer,
                            buffer_size,
                            &InitVector,
                            subsample_info,
                            (uint8_t *)OutBuffer);
        }
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Analyse the given sample by reading the subsample table inside metadata
 * and decrypt them into decrypt buffers at appropriate offsets
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] metadata: metadata corresponding to this sample
 * @param[in] sample: sample to be analysed
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */

static SYSTEM_STATUS AVCU_Buffer_AnalyseSample_SVP(AVCU_SESSION *p_session,
                                               AVCU_METADATA_V2 *metadata,
                                               uint8_t *sample)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint8_t *pInBuf = NULL;
    ACVU_CDM_RAW_DATA KeyId = {};
    ACVU_CDM_RAW_DATA InitVector = {};
    ACVU_CDM_RAW_DATA SubsampleInfo = {};
    bool isClearContent = false;
    uint32_t subsampleLengthClear = 0U;
    uint32_t subsampleLengthEncrypted = 0U;
    uint32_t idx = 0U;
    uint32_t bytes_per_loop = 0U;
    uint32_t element_size = 0U;
    AVCU_CDM_API_SUBSAMPLE_INFO subsample_info;
    uint32_t sample_count = 0;
#ifdef SUPPORT_CDM_v15
    uint32_t encryptedOffset = 0;
    uint32_t blockCounter = 0;
    uint32_t previous_blockCounter = 0;
    uint32_t indexCounter = 0;
    uint32_t totalEncryptedByte = 0U;
#endif

    AVCU_SecureSampleCMRegion *sampleRegionInfo = NULL;
    uint32_t mapped_region_offset = 0;
    uint32_t sub_sample_idx = 0, max_sub_sample_idx = 0;
    uint32_t total_sample_size = 0;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_AnalyseSample_SVP");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || metadata == NULL || sample == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("p_session %p metadata %p sample %p", p_session, metadata, sample));

        p_session->playready_error_status = AVCU_CDM_API_STATUS_OK;
        pInBuf = sample;

        subsample_info.is_secure = p_session->isSecure;
        subsample_info.is_video = ( metadata->stream_type == AVCU_API_STREAM_TYPE_VIDEO)?true:false;

        DIAG_LOG_MIL(gAvcuSegmentId, ("num_of_samples %d & metadata length = %d", metadata->num_of_samples, metadata->length));
        DIAG_LOG_MIL(gAvcuSegmentId, ("metadata->stream_id %d & metadata->stream_type = %d",metadata->stream_id, metadata->stream_type));

        /* calculate the totla sample length, as it is required to create region and opaque handle from secure contig memory */
        if(metadata->num_of_samples == 0)
        {
            total_sample_size = metadata->length;
        }
        else
        {
            uint32_t total_subsample_size = 0;
            for (sample_count = 0; sample_count < metadata->num_of_samples; sample_count++)
            {
                AVCU_Buffer_IsClearContent(metadata, sample_count, &isClearContent);
                if(!isClearContent)
                {
                    if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetSubSampleInfo(p_session,metadata,sample_count,sample,&SubsampleInfo)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetSubSampleInfo Failed"));
                    }
                    bytes_per_loop = (AVCU_NUM_OF_WORDS_TO_FETCH * AVCU_WORD_SIZE);
                    element_size = SubsampleInfo.size/bytes_per_loop;

                    DIAG_LOG_INFO(gAvcuSegmentId, ("element_size %d",element_size));
                    for(idx = 0U; idx < element_size; ++idx)
                    {
                        subsampleLengthClear = 0;
                        subsampleLengthEncrypted = 0;
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, (idx * bytes_per_loop), &subsampleLengthClear);
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, ((idx * bytes_per_loop) + AVCU_WORD_SIZE), &subsampleLengthEncrypted);

                        total_subsample_size+=subsampleLengthClear+subsampleLengthEncrypted;

                        if (subsampleLengthClear != 0)
                            max_sub_sample_idx++;
                        if (subsampleLengthEncrypted != 0)
                            max_sub_sample_idx++;
                    }
                }
             }
             sub_sample_idx = 0;

             /* if the subsample size is zero, then use the metadata legnth to create region */
             total_sample_size = (total_subsample_size != 0 ) ? total_subsample_size : metadata->length;
        }

        /* create region and get secure handle for the samples */
        sampleRegionInfo = AVCU_CreateSecureSampleBufferRegion(p_session,metadata->stream_type,total_sample_size);
        if (sampleRegionInfo == NULL || metadata->length == 0 )
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("metadata->stream_type = %d, metadata->length = %d",metadata->stream_type, metadata->length));

            if (sampleRegionInfo != NULL)
            {
                AVCU_RemoveSecureRegionHandleFromCache(p_session, sampleRegionInfo, AVCU_BOOL_TRUE);
                sampleRegionInfo = NULL;
            }
            metadata->sampleRegionInfo = NULL;
            p_session->playready_error_status = AVCU_CDM_API_STATUS_OS_FAILURE;

            status = AVCU_API_STATUS_OK;
            goto __Exit;
        }
        subsample_info.output_length = total_sample_size;
        metadata->sampleRegionInfo = sampleRegionInfo;

        if(metadata->num_of_samples == 0)
        {
            status = AVCU_CopyClearBuffer(p_session, metadata->stream_type,
                                            pInBuf, total_sample_size, sampleRegionInfo->opaque_handle);
            if(status != AVCU_CDM_API_STATUS_OK)
            {
                p_session->playready_error_status = AVCU_CDM_API_STATUS_OS_FAILURE;
                AVCU_RemoveSecureRegionHandleFromCache(p_session, sampleRegionInfo, AVCU_BOOL_TRUE);
                metadata->sampleRegionInfo = NULL;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_SVP_CopyClearBuffer Failed"));
            }
            status = AVCU_API_STATUS_OK;
            goto __Exit;
        }
        else
        {
            for (sample_count = 0; sample_count < metadata->num_of_samples; sample_count++)
            {
#ifdef SUPPORT_CDM_v15
                encryptedOffset = 0;
                blockCounter = 0;
                previous_blockCounter = 0;
                indexCounter = 0;
                totalEncryptedByte = 0U;
#endif

                AVCU_Buffer_IsClearContent(metadata, sample_count, &isClearContent);
                if(!isClearContent)
                {
                    if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetKeyId(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &KeyId)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetKeyId Failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetInitVector(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &InitVector)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetInitVector Failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetSubSampleInfo(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &SubsampleInfo)))

                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetSubSampleInfo Failed"));
                    }
                    bytes_per_loop = (AVCU_NUM_OF_WORDS_TO_FETCH * AVCU_WORD_SIZE);
                    element_size = SubsampleInfo.size/bytes_per_loop;

                    DIAG_LOG_INFO(gAvcuSegmentId, ("element_size %d",element_size));

                    for(idx = 0U; idx < element_size; ++idx)
                    {
                        subsampleLengthClear = 0;
                        subsampleLengthEncrypted = 0;

                        AVCU_Buffer_GetWord(SubsampleInfo.pData, (idx * bytes_per_loop), &subsampleLengthClear);
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, ((idx * bytes_per_loop) + AVCU_WORD_SIZE), &subsampleLengthEncrypted);

                        /* clear subsample */
                        if(subsampleLengthClear != 0)
                        {
                            subsample_info.SecureRegionOffset = mapped_region_offset;
                            subsample_info.is_clear = true;
                            subsample_info.block_offset = 0;

                            if (max_sub_sample_idx == 1)
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST;
                            }
                            else if(sub_sample_idx == 0)
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST;
                            }
                            else if (sub_sample_idx == (max_sub_sample_idx -1))
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_LAST;
                            }
                            else
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_INTERMEDIATE;
                            }
                            sub_sample_idx++;

                            DIAG_LOG_INFO(gAvcuSegmentId, ("DecryptSubSample CLR regionoffset %d size %d type %d stream id = %d",mapped_region_offset, subsampleLengthClear, subsample_info.sample_type, metadata->stream_id));
                            if(!SYSTEM_STATUS_IS_OK((status = AVCU_CDM_API_DecryptSubSampleData(p_session->self_handle,
                                            &KeyId,
                                            (pInBuf + mapped_region_offset),
                                            subsampleLengthClear,
                                            &InitVector,
                                            subsample_info,
                                            (uint8_t *)sampleRegionInfo->opaque_handle))))
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("DecryptSubSample failed for opaque handle %p idx %d & size = %d", sampleRegionInfo->opaque_handle, idx, subsampleLengthClear));
                                break;
                            }
                            mapped_region_offset += subsampleLengthClear;
                        }

                        /* encrypted subsample */
                        if(subsampleLengthEncrypted != 0)
                        {
                            //DIAG_LOG_INFO(gAvcuSegmentId, ("subsample_info.sample_type %d",subsample_info.sample_type));
                            subsample_info.SecureRegionOffset = mapped_region_offset;
                            subsample_info.is_clear = false;

#ifdef SUPPORT_CDM_v15
                            if(metadata->encryption_scheme == AVCU_API_ENCRYPTION_SCHEME_AES_CTR)
                            {
                                blockCounter = totalEncryptedByte / InitVector.size;

                                for(indexCounter = 0; indexCounter < (blockCounter-previous_blockCounter); indexCounter++)
                                {
                                    AVCU_WidevineCencIvIncrement(InitVector.pData);
                                }

                                encryptedOffset = totalEncryptedByte % InitVector.size;
                                totalEncryptedByte += subsampleLengthEncrypted;
                                previous_blockCounter = blockCounter;
                                subsample_info.block_offset = encryptedOffset;
                            }
                            else
                            {
                                subsample_info.block_offset = 0;
                            }
#else
                            subsample_info.block_offset = 0;
#endif
                            if (max_sub_sample_idx == 1)
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST;
                            }
                            else if(sub_sample_idx == 0)
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST;
                            }
                            else if (sub_sample_idx == (max_sub_sample_idx -1))
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_LAST;
                            }
                            else
                            {
                                subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_INTERMEDIATE;
                            }
                            sub_sample_idx++;

                            DIAG_LOG_INFO(gAvcuSegmentId, ("DecryptSubSample ENC regionoffset %d size %d type %d stream id = %d",mapped_region_offset,subsampleLengthEncrypted, subsample_info.sample_type, metadata->stream_id));
                            if(!SYSTEM_STATUS_IS_OK((status = AVCU_CDM_API_DecryptSubSampleData(p_session->self_handle,
                                            &KeyId,
                                            (pInBuf + mapped_region_offset),
                                            subsampleLengthEncrypted,
                                            &InitVector,
                                            subsample_info,
                                            (uint8_t *)sampleRegionInfo->opaque_handle))))
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("DecryptSubSample failed for opaque handle %p  region ID %d size = %d status = 0x%x",sampleRegionInfo->opaque_handle, sampleRegionInfo->regionID, subsampleLengthEncrypted, status));
                                break;
                            }
                            mapped_region_offset += subsampleLengthEncrypted;
                        }
                    }

                    /* Once the last subsample is decrypted , copy the buffer */
                    if(status == AVCU_CDM_API_STATUS_OK)
                    {
                        status = AVCU_API_STATUS_OK;
                    }
                    else
                    {
                       /* If decryption fails exit the loop */
                       p_session->playready_error_status = status;
                       status = AVCU_API_STATUS_OK;
                       break;
                    }
                }
                /* It's a clear content */
                else
                {
                    /* which means no data found in subsample, */
                    status = AVCU_CopyClearBuffer(p_session, metadata->stream_type,
                                pInBuf, total_sample_size, sampleRegionInfo->opaque_handle);
                    status = AVCU_API_STATUS_OK;
                    goto __Exit;
                }
            }
        }
    }

__Exit:
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Analyse the given sample by reading the subsample table inside metadata
 * and decrypt them into decrypt buffers at appropriate offsets
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] metadata: metadata corresponding to this sample
 * @param[in] sample: sample to be analysed
 * @param[in/out] decrypted_sample: sample that got decrypted
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
#ifdef AVCU_ABR_METADATA_HANDLING
static SYSTEM_STATUS AVCU_Buffer_AnalyseSample(AVCU_SESSION *p_session,
                                               AVCU_METADATA_V2 *metadata,
                                               uint8_t *sample,
                                               uint8_t **decrypted_sample)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint8_t *pInBuf = NULL;
    uint8_t *pOutBuf = NULL;
    uint8_t *pEncDecBuffer = NULL;
    uint32_t offset = 0U;
    ACVU_CDM_RAW_DATA KeyId = {};
    ACVU_CDM_RAW_DATA InitVector = {};
    ACVU_CDM_RAW_DATA SubsampleInfo = {};
    bool isClearContent = false;
    uint32_t subsampleLengthClear = 0U;
    uint32_t subsampleLengthEncrypted = 0U;
    uint32_t total_sample_len = 0;
    uint32_t idx = 0U;
    uint32_t offset_enc = 0U;
    uint32_t bytes_per_loop = 0U;
    uint32_t element_size = 0U;
    uint32_t subsample_offset = 0;
    AVCU_CDM_API_SUBSAMPLE_INFO subsample_info;
    uint32_t encrypted_content = 0;
    uint32_t total_encrypted_content = 0;
    uint32_t element_offset = 0;
    uint32_t sample_count = 0;
#ifdef SUPPORT_CDM_v15
    uint32_t encryptedOffset = 0;
    uint32_t blockCounter = 0;
    uint32_t previous_blockCounter = 0;
    uint32_t indexCounter = 0;
    uint32_t totalEncryptedByte = 0U;
#endif

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_AnalyseSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || metadata == NULL || sample == NULL || decrypted_sample == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("p_session %ld metadata %ld sample %ld decrypted_sample %ld",
                                        p_session, metadata, sample, decrypted_sample));

        pInBuf = sample;
        pEncDecBuffer = p_session->encryptedBuffer.data;
        pOutBuf = *decrypted_sample;
        subsample_info.is_secure = p_session->isSecure;

        DIAG_LOG_INFO(gAvcuSegmentId, ("num_of_samples %d",metadata->num_of_samples));

        if(metadata->num_of_samples == 0)
        {
            memcpy((pOutBuf + offset), (pInBuf + offset), metadata->length);
            offset += metadata->length;
            status = AVCU_API_STATUS_OK;
        }
        else
        {
            for (sample_count = 0; sample_count < metadata->num_of_samples; sample_count++)
            {

#ifdef SUPPORT_CDM_v15
                encryptedOffset = 0;
                blockCounter = 0;
                previous_blockCounter = 0;
                indexCounter = 0;
                totalEncryptedByte = 0U;
#endif

                AVCU_Buffer_IsClearContent(metadata, sample_count, &isClearContent);
                if(!isClearContent)
                {
                    if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetKeyId(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &KeyId)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetKeyId Failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetInitVector(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &InitVector)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetInitVector Failed"));
                    }
                    else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetSubSampleInfo(p_session,
                                    metadata,
                                    sample_count,
                                    sample,
                                    &SubsampleInfo)))

                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetSubSampleInfo Failed"));
                    }
                    bytes_per_loop = (AVCU_NUM_OF_WORDS_TO_FETCH * AVCU_WORD_SIZE);
                    element_size = SubsampleInfo.size/bytes_per_loop;

                    DIAG_LOG_INFO(gAvcuSegmentId, ("element_size %d",element_size));

                    total_sample_len = 0;
                    total_encrypted_content = 0;
                    for(idx = 0U; idx < element_size; ++idx)
                    {
                        subsampleLengthClear = 0;
                        subsampleLengthEncrypted = 0;
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, (idx * bytes_per_loop), &subsampleLengthClear);
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, ((idx * bytes_per_loop) + AVCU_WORD_SIZE), &subsampleLengthEncrypted);
                        total_sample_len += subsampleLengthClear + subsampleLengthEncrypted;
                        if(subsampleLengthEncrypted > 0)
                        {
                            total_encrypted_content++;
                        }
                        DIAG_LOG_INFO(gAvcuSegmentId, ("clear %d encrypted %d total_sample_len %d total_encrypted_content %d",subsampleLengthClear,subsampleLengthEncrypted,total_sample_len,total_encrypted_content));
                    }
                    status = AVCU_Buffer_ConcatenateEncryptedData(p_session,
                                                                  (pInBuf + offset),
                                                                  total_sample_len);
                    encrypted_content = 0;

                    element_offset = 0;
                    for(idx = 0U; idx < element_size; ++idx)
                    {
                        subsampleLengthClear = 0;
                        subsampleLengthEncrypted = 0;

                        AVCU_Buffer_GetWord(SubsampleInfo.pData, (idx * bytes_per_loop), &subsampleLengthClear);
                        AVCU_Buffer_GetWord(SubsampleInfo.pData, ((idx * bytes_per_loop) + AVCU_WORD_SIZE), &subsampleLengthEncrypted);

                        /* clear subsample */
                        if(subsampleLengthClear != 0)
                        {
                            subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST;
                            p_session->encryptedBuffer.offset = subsampleLengthClear;
                            subsample_info.is_clear = true;
                            subsample_info.block_offset = 0;

                            if(!SYSTEM_STATUS_IS_OK((status = AVCU_CDM_API_DecryptSubSampleData(p_session->self_handle,
                                            &KeyId,
                                            (p_session->encryptedBuffer.data + element_offset),
                                            p_session->encryptedBuffer.offset,
                                            &InitVector,
                                            subsample_info,
                                            (p_session->encryptedBuffer.data + element_offset)))))
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_DecryptData Failed for idx %d",idx));
                                break;
                            }
                            subsample_offset += subsampleLengthClear;
                            element_offset += subsampleLengthClear;
                        }

                        /* encrypted subsample */
                        if(subsampleLengthEncrypted != 0)
                        {
                            encrypted_content++;
                            DIAG_LOG_INFO(gAvcuSegmentId, ("encrypted_content %d total_encrypted_content %d",encrypted_content,total_encrypted_content));
                            if(encrypted_content < total_encrypted_content)
                            {
                                if(encrypted_content == 1)
                                {
                                    subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST;
                                }
                                else
                                {
                                    subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_INTERMEDIATE;
                                }
                            }
                            else if(encrypted_content == total_encrypted_content)
                            {
                                if(total_encrypted_content == 1)
                                {
                                    subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST;
                                }
                                else
                                {
                                    subsample_info.sample_type = AVCU_CDM_API_SUBSAMPLE_TYPE_LAST;
                                }
                            }
                            DIAG_LOG_INFO(gAvcuSegmentId, ("subsample_info.sample_type %d",subsample_info.sample_type));
                            p_session->encryptedBuffer.offset = subsampleLengthEncrypted;
                            subsample_info.is_clear = false;

#ifdef SUPPORT_CDM_v15
                            if(metadata->encryption_scheme == AVCU_API_ENCRYPTION_SCHEME_AES_CTR)
                            {
                                blockCounter = totalEncryptedByte / InitVector.size;

                                for(indexCounter = 0; indexCounter < (blockCounter-previous_blockCounter); indexCounter++)
                                {
                                    AVCU_WidevineCencIvIncrement(InitVector.pData);
                                }
                                encryptedOffset = totalEncryptedByte % InitVector.size;
                                totalEncryptedByte += subsampleLengthEncrypted;
                                subsample_info.block_offset = encryptedOffset;
                                previous_blockCounter = blockCounter;
                            }
                            else
                            {
                                subsample_info.block_offset = 0;
                            }
#else
                            subsample_info.block_offset = 0;
#endif
                            /* Data copied on to ContigMem should be synced before CRYPTO could use it. */
                            if(subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST)
                            {
                                if (msync((void *)(p_session->encryptedBuffer.data), \
                                            (size_t)(element_offset+p_session->encryptedBuffer.offset), \
                                            MS_SYNC) != 0)
                                {
                                    DIAG_LOG_ERROR(gAvcuSegmentId, ("msync Failed for addr %x",p_session->encryptedBuffer.data));
                                }
                            }
                            if(!SYSTEM_STATUS_IS_OK((status = AVCU_CDM_API_DecryptSubSampleData(p_session->self_handle,
                                            &KeyId,
                                            (p_session->encryptedBuffer.data + element_offset),
                                            p_session->encryptedBuffer.offset,
                                            &InitVector,
                                            subsample_info,
                                            (p_session->encryptedBuffer.data + element_offset)))))
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_DecryptData Failed for idx %d",idx));
                                break;
                            }
                            else
                            {
                                /* Data DMA'd by CRYPTO at times is not synced to ContigMem. */
                                if (msync((void *)(p_session->encryptedBuffer.data), \
                                            (size_t)(element_offset+p_session->encryptedBuffer.offset), \
                                            MS_SYNC) != 0)
                                {
                                    DIAG_LOG_ERROR(gAvcuSegmentId, ("msync Failed for addr %x",p_session->encryptedBuffer.data));
                                }
                            }

                            subsample_offset += subsampleLengthEncrypted;
                            element_offset += subsampleLengthEncrypted;
                        }
                    }

                    /* Once the last subsample is decrypted , copy the buffer */
                    if(status == AVCU_CDM_API_STATUS_OK)
                    {
                        memcpy((pOutBuf + offset), (p_session->encryptedBuffer.data + offset_enc),total_sample_len);
                        /* Clear the decrypted buffer for the next sample */
                        p_session->encryptedBuffer.offset = 0U;
                        status = AVCU_API_STATUS_OK;
                    }
                    else
                    {
                       /* If decryption fails exit the loop */
                       p_session->playready_error_status = status;
                       status = AVCU_API_STATUS_OK;
                       break;
                    }
                    offset = subsample_offset;
                }
                /* It's a clear content */
                else
                {
                    /* Simply copy the clear sample into the decrypted buffer */
                    memcpy((pOutBuf + offset), (pInBuf + offset), metadata->length);
                    offset += metadata->length;

                    status = AVCU_API_STATUS_OK;
                }
            }
        }
    }

__Exit:
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}
#else
static SYSTEM_STATUS AVCU_Buffer_AnalyseSample(AVCU_SESSION *p_session,
                                               AVCU_METADATA_V2 *metadata,
                                               uint8_t *sample,
                                               uint8_t **decrypted_sample)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint8_t *pInBuf = NULL;
    uint8_t *pOutBuf = NULL;
    uint8_t *pEncDecBuffer = NULL;
    uint32_t offset = 0U;
    ACVU_CDM_RAW_DATA KeyId = {};
    ACVU_CDM_RAW_DATA InitVector = {};
    ACVU_CDM_RAW_DATA SubsampleInfo = {};
    bool isClearContent = false;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_AnalyseSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || metadata == NULL || sample == NULL || decrypted_sample == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("p_session %#x metadata %#x sample %#x decrypted_sample %#x",
                                        p_session, metadata, sample, decrypted_sample));

        pInBuf = sample;
        pEncDecBuffer = p_session->encryptedBuffer.data;
        pOutBuf = *decrypted_sample;

        AVCU_Buffer_IsClearContent(metadata, &isClearContent);

        if(!isClearContent)
        {
            if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetKeyId(p_session,
                            metadata,
                            sample,
                            &KeyId)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetKeyId Failed"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetInitVector(p_session,
                            metadata,
                            sample,
                            &InitVector)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetInitVector Failed"));
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_GetSubSampleInfo(p_session,
                            metadata,
                            sample,
                            &SubsampleInfo)))

            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetSubSampleInfo Failed"));
            }
            /* Loop through all the subsamples in a sample and concatenate all the encrypted subsamples */
            else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_ProcessSubsamples(p_session,
                                                                       pInBuf,
                                                                       pOutBuf,
                                                                       pEncDecBuffer,
                                                                       &SubsampleInfo,
                                                                       false)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_ProcessSubsamples Failed"));
            }

            if (p_session->encryptedBuffer.offset == 0 )
            {
                /* All data is clear from the given subsample & IV is available, so simply copy the clear sample into the output buffer */
                memcpy((pOutBuf + offset), (pInBuf + offset), metadata->length);
                offset += metadata->length;
                status = AVCU_API_STATUS_OK;
                goto __Exit;
            }

            /* Now it's safe to call decrypt and expecting it to do in-place decryption */
            else if(!SYSTEM_STATUS_IS_OK((status = AVCU_CDM_API_DecryptData(p_session->self_handle,
                            &KeyId,
                            p_session->encryptedBuffer.data,
                            p_session->encryptedBuffer.offset,
                            &InitVector,
                            p_session->encryptedBuffer.data))))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_DecryptData Failed"));

                /* copy the playready error status and set the analyse sample status as OK */
                p_session->playready_error_status = status;
                status = AVCU_API_STATUS_OK;
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_Buffer_ProcessSubsamples(p_session,
                            pInBuf,
                            pOutBuf,
                            pEncDecBuffer,
                            &SubsampleInfo,
                            true)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_ProcessSubsamples Failed"));
            }
            else
            {
                /* Clear the decrypted buffer for the next sample */
                memset(p_session->encryptedBuffer.data, 0U, p_session->encryptedBuffer.size);
                p_session->encryptedBuffer.offset = 0U;
                status = AVCU_API_STATUS_OK;
            }
        }
        /* It's a clear content */
        else
        {
            /* Simply copy the clear sample into the decrypted buffer */
            memcpy((pOutBuf + offset), (pInBuf + offset), metadata->length);
            offset += metadata->length;

            status = AVCU_API_STATUS_OK;
        }
    }

__Exit:
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}
#endif /* AVCU_ABR_METADATA_HANDLING */

/**
 * @brief Get a decypted sample from decrypt buffers for a valid sample when MSM requests for a frame.
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] buffer_num: buffer_num this sample belongs to.
 * @param[in] sample_num: sample_num that has got valid data.
 * @param[in/out] metadata: metadata corresponding to this sample
 * @param[in/out] sample: sample to be analysed
 * @param[in/out] found: Is valid sample found
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetDecryptedSample(AVCU_SESSION *p_session,
                                                    uint32_t buffer_num,
                                                    uint32_t sample_num,
                                                    AVCU_METADATA_V2 **metadata,
                                                    uint8_t **sample,
                                                    bool *found)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    static uint32_t decrypt_sample_count = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetDecryptedSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || metadata == NULL || sample == NULL )
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid params"));
    }
    else if((status = AVCU_Buffer_GetSample(p_session, buffer_num, sample_num, metadata, sample, found)) != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetSample failed"));
    }
    else if (*found == false)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Requested sample not valid <%d,%d>", buffer_num, sample_num));
        status = AVCU_API_STATUS_OK;
    }

#ifndef AVCU_AVOID_DECRYPT_BUFFER_FROM_HEAP
    else
    {
        /* as no need seperate decrypt buffer for svp, have added this condition check */
        if (p_session->isSecure != TRUE )
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("buffer_num %u sample_num %u, offset %#x length %#x, sample %#x",
                                           buffer_num, sample_num, (*metadata)->offset, (*metadata)->length, *sample));

            if((status = AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber(p_session, *metadata, buffer_num, sample)) != AVCU_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber failed"));
            }
            else
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Sample %u: Decrypted sample @ %#x sample_num %u ", ++decrypt_sample_count, *sample, sample_num));
                status = AVCU_API_STATUS_OK;
            }
        }
    }
#endif

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Once we receive the samples from application, analyse them and decrypt when necessary
 * and store them separately into decrypt buffers.
 *
 * @param[in] p_session: Pointer to the AVCU session structure.
 * @param[in] buffer_num: buffer_num this sample belongs to.
 * @param[in] metadata: metadata corresponding to this sample
 * @param[in] sample: sample to be analysed
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_AnalyseAndDecryptReceivedSamples(AVCU_SESSION *p_session,
                                                                  uint32_t buffer_num,
                                                                  AVCU_METADATA_V2 *metadata,
                                                                  uint8_t *sample)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint8_t *out_buf = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_AnalyseAndDecryptReceivedSamples");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if(p_session == NULL || metadata == NULL || sample == NULL )
    {
        DIAG_LOG_ERROR(gAvcuSegmentId,("Invalid params\n"));
    }
    else
    {
#ifndef AVCU_AVOID_DECRYPT_BUFFER_FROM_HEAP
        if (p_session->isSecure != TRUE)
        {
            status = AVCU_Buffer_GetDecryptBufferOffsetByBufferNumber(p_session, metadata, buffer_num, &out_buf);
            if (status == AVCU_API_STATUS_OK)
            {
                status = AVCU_Buffer_AnalyseSample(p_session, metadata, sample, &out_buf);
            }
        }
        else
        {
            status = AVCU_Buffer_AnalyseSample_SVP (p_session, metadata, sample);
        }
#else
        status = AVCU_Buffer_AnalyseSample(p_session, metadata, sample, &sample);
#endif
    }


    if (status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId,("AVCU_Buffer_AnalyseSample failed \n"));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId,("Successfully analysed sample %#x \n", sample));
        status = AVCU_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

#endif /* AVCU_METADATA_USE_V2 */

SYSTEM_STATUS AVCU_API_GetEncryptedCMDeviceInfo(uint32_t sessionHandle, AVCU_API_ENCRYPTED_CMD_DEVICE_INFO *device_info)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetEncryptedCMDeviceInfo");

#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
#ifdef FEATURE_DASH_WIDEVINE_DRM

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    if (p_session->isSecure!= TRUE)
    {
        device_info->encryptedDeviceInstance = p_session->cryptoencryptedDeviceInstance;
        device_info->encryptedCmRegion = p_session->cryptoencryptedCmRegion;
        device_info->encryptedRegionSize = p_session->cryptoencryptedRegionSize;

        DIAG_LOG_INFO(gAvcuSegmentId, ("device_instance = 0x%x", device_info->encryptedDeviceInstance));
        DIAG_LOG_INFO(gAvcuSegmentId, ("encryptedCmRegion = 0x%x", device_info->encryptedCmRegion));
        DIAG_LOG_INFO(gAvcuSegmentId, ("encryptedRegionSize = 0x%x", device_info->encryptedRegionSize));
    }

    EXCEPTION_HANDLER;
#endif
#else /* AVCU_DECRYPTION_USES_CM_DEVICE */
    DIAG_LOG_WARN(gAvcuSegmentId, ("Not supported"));
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */

    return status;

}

SYSTEM_STATUS AVCU_API_GetEncryptedCMDeviceInstance(uint32_t sessionHandle, uint32_t *device_instance)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetEncryptedCMDeviceInstance");

#ifdef AVCU_DECRYPTION_USES_CM_DEVICE

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    if (p_session->isSecure!= TRUE)
    {
        *device_instance = p_session->encryptedDeviceInstance;
        DIAG_LOG_INFO(gAvcuSegmentId, ("*device_instance = 0x%x", *device_instance));
    }

    EXCEPTION_HANDLER;
#else /* AVCU_DECRYPTION_USES_CM_DEVICE */
    DIAG_LOG_WARN(gAvcuSegmentId, ("Not supported"));
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */

    return status;

}

SYSTEM_STATUS AVCU_API_GetSessionType(uint32_t sessionHandle, AVCU_API_SESSION_TYPE *session_type)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetSessionType");

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    *session_type = AVCU_API_SESSION_TYPE_UNDEF;

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    *session_type = p_session->type;

    DIAG_LOG_INFO(gAvcuSegmentId, ("session_type = 0x%x", *session_type));

    EXCEPTION_HANDLER;

    return status;
}

SYSTEM_STATUS AVCU_API_GetSecureOutputType(uint32_t sessionHandle, uint8_t *is_output_secure)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetSecureOutputType");

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    *is_output_secure = false;

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    *is_output_secure = p_session->isSecure;

    DIAG_LOG_INFO(gAvcuSegmentId, ("is_output_secure = 0x%x", *is_output_secure));

    EXCEPTION_HANDLER;

    return status;
}

SYSTEM_STATUS AVCU_API_GetPlayStatusInfo(uint32_t sessionHandle,AVCU_API_PLAY_STATUS_INFO *play_status_info)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetPlayStatusInfo");

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    if((NULL != p_session) && (NULL != p_session->abr_wrapper_handle))
    {
        status = AVCU_ABR_WRAPPER_API_GetPlayStatusInfo(p_session->abr_wrapper_handle,play_status_info);
        DIAG_LOG_INFO(gAvcuSegmentId, ("play_status_info = 0x%x", play_status_info));
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("p_seesion OR abr_wrapper_handle is NULL."));
        status = AVCU_API_STATUS_FAILURE;
    }
    EXCEPTION_HANDLER;

    return status;
}


/**
 * @brief Initialise the buffers structure within the session, and calculate the sizes and offsets from
 * the configuration options.
 *
 * @param[in/out] p_session:              Pointer to the AVCU session structure.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_Init(AVCU_SESSION *p_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t idx = 0U;
    uint32_t num_buffers = 0U;
    uint32_t num_samples_per_buffer = 0U;
    uint32_t word_align = 3;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_Init");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Get config data */
    status = AVCU_CONFIG_GetFrameInjectionCMNumBuffers(&num_buffers);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get CM length, status=%#x", status));

    status = AVCU_CONFIG_GetFrameInjectionCMNumSamplesPerBuffer(&num_samples_per_buffer);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get CM name, status=%#x", status));
    /* Assign Auxillary Buffer Number if Aux Buf Used */
    if (NUMBER_OF_AUX_BUFFERS)
    {
        p_session->buffer.aux_buffer_num = num_buffers;
    }
    else
    {
        p_session->buffer.aux_buffer_num = INVALID_BUFFER_NUM;
    }
    /* Initialsie data */
    p_session->buffer.num_buffers            = num_buffers + NUMBER_OF_AUX_BUFFERS ;
    p_session->buffer.num_samples_per_buffer = num_samples_per_buffer;
    p_session->buffer.buffer_size            = ((p_session->regionSize / (p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS)) & (~word_align)); /* Ensure alignment */
#ifndef AVCU_METADATA_USE_V2
    p_session->buffer.metadata_size          = sizeof (AVCU_METADATA_V1);
#else
    p_session->buffer.metadata_size          = sizeof (AVCU_METADATA_V2);
#endif
    p_session->buffer.medadata_area_size     = (p_session->buffer.metadata_size * p_session->buffer.num_samples_per_buffer);
    p_session->buffer.metadata_area_offset   = (p_session->buffer.buffer_size - p_session->buffer.medadata_area_size);
    p_session->buffer.sample_size            = p_session->buffer.metadata_area_offset;

    /* Initialise the requests */
    for(idx = 0U; idx < p_session->buffer.num_buffers; idx++)
    {
        p_session->buffer.request[idx].num_samples_requested = 0U;
        p_session->buffer.request[idx].request_id = 0U;
        p_session->buffer.request[idx].num_samples_received = 0U;
        p_session->buffer.request[idx].sample_idx = 0U;

        /*
         * In secure video pipeline implementation, synchronization between Send samples for ABR and Read sample from MS
         * is relaxed when there is failure in region creation. To avoid giving samples until all the
         * received samples of the particular request id is processed, isAllSampleProcess flag is added in the buffer
         */
        if(p_session->isSecure)
        {
            p_session->buffer.request[idx].isAllSampleProcessed = false;
        }

        /*
         * To keep the previous calculated sample offset to avoid
         * calculating the same for everytime buffer got changed
         */
        p_session->sample_offset[idx] = 0;
    }

    memset(p_session->cmRegion, 0, p_session->regionSize);

    /* Debug for Sanity */
    DIAG_LOG_INFO(gAvcuSegmentId, ("CM: Region %p, Size: %d", p_session->cmRegion, p_session->regionSize));
    DIAG_LOG_INFO(gAvcuSegmentId, ("BUFFERS: Num: %d, Size: %d", p_session->buffer.num_buffers, p_session->buffer.buffer_size));
    DIAG_LOG_INFO(gAvcuSegmentId, ("SAMPLES: Num: %d, Size: %d", p_session->buffer.num_samples_per_buffer, p_session->buffer.sample_size));
    DIAG_LOG_INFO(gAvcuSegmentId, ("METADATA: Area Size: %d, Area Offset: %d, Size: %d", p_session->buffer.medadata_area_size, p_session->buffer.metadata_area_offset, p_session->buffer.metadata_size));

    if (p_session->isSecure == TRUE)
    {
        AVCU_RemoveAllSecureRegionHandleInCache(p_session);
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Returns the length parameters and the offset data for the requested buffer.
 *
 * @param[in/out] p_session:              Pointer to the AVCU session structure.
 * @param[in]     buffer_num:             The number of the buffer requested to be filled.
 * @param[out]    sampleSegmentOffset:    Offset of sample segment in CM.
 * @param[out]    sampleSegmentLength:    Length in bytes of sample segment in CM.
 * @param[out]    metadataSegmentOffset:  Base offset of metadata segment in CM. Additional segments will be at metadataEntryLength intervals.
 * @param[out]    metadataEntryLength:    Byte length of 1 metadata entry.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetBufferParams (const AVCU_SESSION *p_session,
                                                  uint32_t buffer_num,
                                                  uint32_t *sampleSegmentOffset,
                                                  uint32_t *sampleSegmentLength,
                                                  uint32_t *metadataSegmentOffset,
                                                  uint32_t *metadataEntryLength)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetBufferParams");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((buffer_num < p_session->buffer.num_buffers), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("Requested buffer out of range: <%d,%d>", buffer_num, p_session->buffer.num_buffers));

    /* Return the parameters for this buffer */
#if defined (AVCU_USES_AUX_BUFFER)
    if(buffer_num == p_session->buffer.aux_buffer_num) {
        *sampleSegmentOffset   = 0;
        *sampleSegmentLength   = p_session->buffer.sample_size;
        *metadataSegmentOffset = (*sampleSegmentOffset) + (p_session->auxBufferSize - (p_session->buffer.metadata_size * SAMPLE_REQUEST_FOR_AUX_BUFFER));
        *metadataEntryLength   = p_session->buffer.metadata_size;
    }
    else
#endif
    {
        *sampleSegmentOffset   = (buffer_num * p_session->buffer.buffer_size);
        *sampleSegmentLength   = p_session->buffer.sample_size;
        *metadataSegmentOffset = (*sampleSegmentOffset) + p_session->buffer.metadata_area_offset;
        *metadataEntryLength   = p_session->buffer.metadata_size;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Sends the request samples event for a given buffer number.
 * The maximum number of samples are currently always requested for the buffer
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 * @param[in]     buffer_num:  The number of the buffer requested to be filled.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_SendRequestSamplesEvent (AVCU_SESSION *p_session,
                                                          uint32_t buffer_num)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_API_SESSION_EVENT event;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_SendRequestSamplesEvent");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((buffer_num < p_session->buffer.num_buffers), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("Requested buffer out of range: <%d,%d>", buffer_num, p_session->buffer.num_buffers));

    DIAG_LOG_INFO(gAvcuSegmentId, ("Buffer (%d) is empty - Sending refill request", buffer_num));

    /* Initialise request */
    if(!p_session->is_audio_invalidate_in_progress){
        p_session->buffer.request[buffer_num].num_samples_requested = p_session->buffer.num_samples_per_buffer;
        event.payload.requestSamples.numSamples = p_session->buffer.num_samples_per_buffer;
    } else {
        p_session->buffer.request[buffer_num].num_samples_requested = SAMPLE_REQUEST_FOR_AUX_BUFFER;
        event.payload.requestSamples.numSamples = SAMPLE_REQUEST_FOR_AUX_BUFFER;
    }
    p_session->buffer.request[buffer_num].num_samples_received = 0U;
    p_session->buffer.request[buffer_num].sample_idx = 0U;
    p_session->buffer.request[buffer_num].request_id = ++f_request_idx;

    if(p_session->isSecure)
    {
        p_session->buffer.request[buffer_num].isAllSampleProcessed = false;
    }

    /* populate event - requesting the information specific to this buffer */
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES;
    event.payload.requestSamples.formatVersion = 1U;
    event.payload.requestSamples.requestId = f_request_idx;
#ifdef FEATURE_NETFLIX_APP
    if(p_session->send_seek_completed == TRUE)
    {
        p_session->seekedRequestId = f_request_idx;
    }
#endif
    status = AVCU_Buffer_GetBufferParams (p_session, buffer_num,
                                          &event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                                          &event.payload.requestSamples.payload.V1.sampleSegmentLength,
                                          &event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                                          &event.payload.requestSamples.payload.V1.metadataEntryLength);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get buffer params, status=%#x", status));

    /* Call Listener to send event */
    if (p_session->cbListener != NULL)
    {
        p_session->cbListener(p_session->self_handle, event);
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Sends the seek requested event.
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 * @param[in] position:        Position requested for this seek operation.
 *
 * @retval None
 */
static void AVCU_Buffer_SendSeekStartedEvent (AVCU_SESSION *p_session, int32_t position)
{
    AVCU_API_SESSION_EVENT event;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_SendSeekStartedEvent");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Save the position into the session for use with the Seek Completed event */
    p_session->position = (int32_t)position;

    /* Populate seek started event */
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_SEEK_STARTED;
    event.payload.seek.position = p_session->position;

    /* Call Listener to send event */
    if (p_session->cbListener != NULL)
    {
        p_session->cbListener(p_session->self_handle, event);
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, 0U );
    return;
}

/**
 * @brief Sends the seek completed event.
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 *
 * @retval None
 */
static void AVCU_Buffer_SendSeekCompletedEvent (AVCU_SESSION *p_session)
{
    AVCU_API_SESSION_EVENT event;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_SendSeekCompletedEvent");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Populate seek started event */
    event.eventType = AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED;
    event.payload.seek.position = p_session->position;

    /* Call Listener to send event */
    if (p_session->cbListener != NULL)
    {
        p_session->cbListener(p_session->self_handle, event);
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, 0U );
    return;
}
/**
 * @brief Sends the key not valid event.
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 *
 * @retval None
 */
static void AVCU_Buffer_SendFailureEvent(AVCU_SESSION *p_session)
{
    AVCU_API_SESSION_EVENT event;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_SendFailureEvent");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Populate seek started event */
    memset(&event, 0x0, sizeof(AVCU_API_SESSION_EVENT));

    switch ( p_session->playready_error_status )
    {
        case AVCU_CDM_API_STATUS_KEY_NOT_SUPPORTED:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_KEY_NOT_VALID;
            break;
        case AVCU_CDM_API_STATUS_DRM_LICENSE_EXPIRED:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_EXPIRED;
            break;
        case AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_NOT_FOUND;
            break;
        case AVCU_CDM_API_STATUS_DRM_LICENSE_REALTIME_EXPIRED:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_DRM_LICENSE_REALTIME_EXPIRED;
            break;
        case AVCU_CDM_API_STATUS_DRM_RIGHTS_NOT_AVAILABLE:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_DRM_RIGHTS_NOT_AVAILABLE;
            break;
        case AVCU_CDM_API_STATUS_DRM_LIC_KEY_DECODE_FAILURE:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_DRM_LIC_KEY_DECODE_FAILURE;
            break;
        default:
            event.eventType = AVCU_API_SESSION_EVENT_TYPE_UNDEF;
            break;
    }

    /* Call Listener to send event */
    if (p_session->cbListener != NULL && event.eventType != AVCU_API_SESSION_EVENT_TYPE_UNDEF)
    {
        p_session->cbListener(p_session->self_handle, event);
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, 0U );
    return;

}

/**
 * @brief Returns the buffer number which matches the request ID given.
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 * @param[in]     request_id:  The sequential ID of the request made to fill this buffer.
 * @param[out]    buffer_num:  The number of the buffer found.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetBufferNumFromRequestId (const AVCU_SESSION *p_session,
                                                            uint32_t request_id,
                                                            uint32_t *buffer_num)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t idx;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetBufferNumFromRequestId");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    for(idx = 0U; idx < p_session->buffer.num_buffers; idx++)
    {
        if (p_session->buffer.request[idx].request_id == request_id)
        {
            *buffer_num = idx;
            status = AVCU_API_STATUS_OK;
            break;
        }
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Returns the status of a buffer.
 *
 * @param[in/out] p_session:               Pointer to the AVCU session structure.
 * @param[in]     buffer_num:              The number of the buffer to query.
 * @param[out]    is_request_outstanding:  True the buffer is currently empty but a request has been sent to fill it.
 * @param[out]    num_samples_ready:       The number of valid samples currently available in the buffer.
 * @param[out]    request_id:              The sequential ID of the request made to fill this buffer.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetBufferStatus (const AVCU_SESSION *p_session,
                                                  uint32_t buffer_num,
                                                  bool *is_request_outstanding,
                                                  uint32_t *num_samples_ready,
                                                  uint32_t *request_id)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetBufferStatus");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((buffer_num < p_session->buffer.num_buffers), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("Requested buffer out of range: <%d,%d>", buffer_num, p_session->buffer.num_buffers));
    if (p_session->buffer.request[buffer_num].request_id == 0U)
    {
        /* Buffer is empty */
        *is_request_outstanding = false;
        *num_samples_ready = 0U;
        *request_id = 0U;
    }
    else if (p_session->buffer.request[buffer_num].num_samples_received == 0U)
    {
        /* Request outstanding */
        *is_request_outstanding = true;
        *num_samples_ready = 0U;
        *request_id = 0U;
    }
    else
    {
        /* Samples waiting to be processed */
        *is_request_outstanding = false;
        *num_samples_ready = (p_session->buffer.request[buffer_num].num_samples_received - p_session->buffer.request[buffer_num].sample_idx);
        *request_id = p_session->buffer.request[buffer_num].request_id;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Returns the buffer number of the first empty buffer.
 *
 * @param[in/out] p_session:               Pointer to the AVCU session structure.
 * @param[out]    buffer_num:              The number of the buffer found.
 * @param[out]    found:                   True if a valid buffer is returned.
 * @param[out]    is_request_outstanding:  True if a buffer is currently empty but a request has been sent to fill it.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetNextEmptyBuffer (AVCU_SESSION *p_session,
                                                     uint32_t *buffer_num,
                                                     bool *found,
                                                     bool *is_request_outstanding)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t idx;
    uint32_t num_samples_ready;
    uint32_t request_id;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetNextEmptyBuffer");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    *found = false;
    *is_request_outstanding = false;
    *buffer_num = 0U;

    /* First check if any outstanding request has been made - this prevents any others being sent */
    /* We Should not be checking the Aux buffer during the regular sample flow*/
    for(idx = 0U; idx < (p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS); idx++)
    {
        status = AVCU_Buffer_GetBufferStatus (p_session, idx, is_request_outstanding, &num_samples_ready, &request_id);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferStatus failed: status=%#x", status));

        if (*is_request_outstanding == true)
        {
            /* A request for a buffer fill has already been made */
            break;
        }
    }

    if (*is_request_outstanding == false)
    {
        /* Find the first buffer which is empty but has not already been requested */
        for(idx = 0U; idx < (p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS); idx++)
        {
            status = AVCU_Buffer_GetBufferStatus (p_session, idx, is_request_outstanding, &num_samples_ready, &request_id);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferStatus failed: status=%#x", status));

            if ((*is_request_outstanding == false) && (num_samples_ready == 0U))
            {
                *found = true;
                *buffer_num = idx;
                break;
            }
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Returns the next available buffer which contains valid sample data.  The buffer with the next
 * greatest request ID from the one provided will be returned ensuring the data can be processed in
 * order.
 *
 * @param[in]     p_session:    Pointer to the AVCU session structure.
 * @param[in/out] request_id:   The request id of the buffer.
 * @param[out]    buffer_num:   The number of the buffer found.
 * @param[out]    found:        True if a valid buffer is returned.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetNextBufferWithData (AVCU_SESSION *p_session,
                                                        uint32_t *request_id,
                                                        uint32_t *buffer_num,
                                                        bool *found)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t idx;
    bool is_request_outstanding;
    uint32_t num_samples_ready;
    uint32_t l_request_id;
    uint32_t start_request_id = 0U;
    uint32_t selected_request_id = 0U;
    uint32_t selected_request_buffer_num = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetNextBufferWithData");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Initialise the lowest request ID from the value passed in */
    start_request_id = *request_id;
    *found = false;
    if(!p_session->is_audio_invalidate_in_progress)
    {
        /* Find the first buffer which is empty but has not already been requested */
        for(idx = 0U; idx < (p_session->buffer.num_buffers); idx++)
        {
            status = AVCU_Buffer_GetBufferStatus (p_session, idx, &is_request_outstanding, &num_samples_ready, &l_request_id);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferStatus failed: status=%#x", status));

            if ((is_request_outstanding == false) && (num_samples_ready != 0U))
            {
                if ( (l_request_id > start_request_id) &&     /* The request ID of this buffer is greater than the start ID - it is a possible candidate */
                    ((l_request_id < selected_request_id) ||  /* This request is lower than the current selection - update the candidate to this one */
                     (selected_request_id == 0U)))            /* This is the first valid request - select it now */

                {
                    selected_request_id = l_request_id;
                    selected_request_buffer_num = idx;
                }
            }
        }

        /* A buffer has been found */
        if (selected_request_id != 0U)
        {
            *found = true;
            *request_id = selected_request_id;
            *buffer_num = selected_request_buffer_num;
        }
    } else {
        status = AVCU_Buffer_GetBufferStatus (p_session, (p_session->buffer.aux_buffer_num), &is_request_outstanding, &num_samples_ready, &l_request_id);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferStatus failed: status=%#x", status));
        if((num_samples_ready == 0)||(is_request_outstanding == true)||(l_request_id==0)) {
            *found = false;
            *request_id = 0;
        } else {
            *found = true;
            *buffer_num = p_session->buffer.aux_buffer_num;
            *request_id = p_session->buffer.request[*buffer_num].request_id;
        }
    }
    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

static SYSTEM_STATUS AVCU_GetServiceCertificate(ACVU_CDM_RAW_DATA *serviceCertificateData)
{
    char *service_cert_path_name = NULL;
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("AVCU_GetServiceCertificate");

    /* Read data from file. */
#ifdef FEATURE_DASH_WIDEVINE_DRM
    status = AVCU_CONFIG_GetServiceCertFilePath(&service_cert_path_name);
#endif
    if (AVCU_API_STATUS_OK != status)
        return status;

    FILE *fp = fopen((const char*)service_cert_path_name, "r");
    if (fp == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("fopen() failed, file = %s, errno = %d", service_cert_path_name, errno));
    }
    else
    {
        long file_size = 0u;

        if (-1 == fseek(fp, 0, SEEK_END))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("fseek(..., SEEK_END) failed, errno = %d", errno));
        }
        else if ((file_size = ftell(fp)) <= 0)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("ftell() failed, errno = %d", errno));
        }
        else if (-1 == fseek(fp, 0, SEEK_SET))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("fseek(..., SEEK_SET) failed, errno = %d", errno));
        }
        else
        {
            /* We know the size of file and it is not empty. Let's try to load it.
             */
            serviceCertificateData->pData = AVCU_MEM_malloc(file_size);
            if (serviceCertificateData->pData!= NULL)
            {
                if (1 != fread(serviceCertificateData->pData, file_size, 1, fp))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to read %ld bytes from file: %s", file_size, service_cert_path_name));
                    AVCU_MEM_free(serviceCertificateData->pData);
                    serviceCertificateData->pData = NULL;
                }
                else
                {
                   serviceCertificateData->size = file_size;
                }
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Services::read()  buffer allocation failed...!!"));
            }
        }

      (void)fclose(fp);
    }
    DIAG_LOG_INFO(gAvcuSegmentId, ("Services::read()  success (%d)",
                                           status));
    return status;
}

/**
 * @brief For a given buffer and sample index - this returns if a sample is valid or not.
 *
 * @param[in/out] p_session:    Pointer to the AVCU session structure.
 * @param[in]     buffer_num:   The number (index) of the buffer.
 * @param[in]     sample_num:   The number (index) of sample in this buffer.
 * @param[out]    is_valid:     True if a valid sample is returned.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_IsSampleValid (AVCU_SESSION *p_session,
                                                uint32_t buffer_num,
                                                uint32_t sample_num,
                                                bool *is_valid)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    bool is_request_outstanding = false;
    uint32_t num_samples_ready = 0U;
    uint32_t request_id = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_IsSampleValid");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* First verify the buffer has samples waiting to be processed */
    status = AVCU_Buffer_GetBufferStatus (p_session, buffer_num, &is_request_outstanding, &num_samples_ready, &request_id);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get buffer status, status=%#x", status));

    if (((is_request_outstanding == false) &&
        (num_samples_ready != 0U) &&
        (p_session->buffer.request[buffer_num].sample_idx <= sample_num) &&
        (p_session->buffer.request[buffer_num].num_samples_received > sample_num)))
    {
        *is_valid = true;
    }
    else
    {
        *is_valid = false;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Get the metadata of given sample from the buffer and
 * remove the region info reference from the cache.
 *
 * @param[in]     p_session:    Pointer to the AVCU session structure.
 * @param[in]     buffer_num:   The number (index) of the buffer.
 * @param[in]     sample_num:   The number (index) of sample in this buffer.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
#ifdef AVCU_METADATA_USE_V2
static SYSTEM_STATUS AVCU_Buffer_RemoveRegionInfo (AVCU_SESSION *p_session,uint32_t buffer_num,uint32_t sample_num)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t sampleSegmentOffset = 0U;
    uint32_t sampleSegmentLength = 0U;
    uint32_t metadataSegmentOffset = 0U;
    uint32_t metadataEntryLength = 0U;
    uint32_t sample_metadata_offset = 0U;
    AVCU_METADATA_V2 *metadata = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_RemoveRegionInfo");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Get the offset of this sample of metadata in the CM structure */
    status = AVCU_Buffer_GetBufferParams(p_session, buffer_num, &sampleSegmentOffset, &sampleSegmentLength, &metadataSegmentOffset, &metadataEntryLength);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferParams failed, status=%#x", status));

    sample_metadata_offset = (metadataSegmentOffset + (p_session->buffer.metadata_size * sample_num));
    metadata = (AVCU_METADATA_V2*)(p_session->cmRegion + sample_metadata_offset);

    if (metadata != NULL )
    {
        if (metadata->sampleRegionInfo != NULL)
        {
            AVCU_RemoveSecureRegionHandleFromCache(p_session, metadata->sampleRegionInfo, AVCU_BOOL_FALSE);
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}
#endif

/**
 * @brief Returns a sample data pointer and metadata for the sample requested.  The sample is
 * indexed by sample and buffer number, and will only be returned if it contains valid data.
 *
 * @param[in]     p_session:    Pointer to the AVCU session structure.
 * @param[in]     buffer_num:   The number (index) of the buffer.
 * @param[in]     sample_num:   The number (index) of sample in this buffer.
 * @param[out]    metadata:     The AVCU Metadata V2 strcuture returned for this sample.
 * @param[out]    sample:       The sample data.
 * @param[out]    found:        True if a valid sample is returned.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
#ifndef AVCU_METADATA_USE_V2
static SYSTEM_STATUS AVCU_Buffer_GetSample (AVCU_SESSION *p_session,
                                            uint32_t buffer_num,
                                            uint32_t sample_num,
                                            AVCU_METADATA_V1 **metadata,
                                            uint8_t **sample,
                                            bool *found)
#else
static SYSTEM_STATUS AVCU_Buffer_GetSample (AVCU_SESSION *p_session,
                                            uint32_t buffer_num,
                                            uint32_t sample_num,
                                            AVCU_METADATA_V2 **metadata,
                                            uint8_t **sample,
                                            bool *found)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t sampleSegmentOffset = 0U;
    uint32_t sampleSegmentLength = 0U;
    uint32_t metadataSegmentOffset = 0U;
    uint32_t metadataEntryLength = 0U;
    uint32_t sample_metadata_offset = 0U;
    uint32_t count = 0;
#ifdef AVCU_ABR_METADATA_HANDLING
    uint32_t total_subsample_len = 0;
    uint32_t prev_offset = 0;
    static uint32_t current_buffer_num = 0xFF;
#endif
    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    *metadata = NULL;
    *sample = NULL;
    *found = false;

#ifdef AVCU_ABR_METADATA_HANDLING
    if(current_buffer_num == buffer_num)
    {
        if(sample_num == 0)
        {
            p_session->sample_offset[buffer_num] = 0;
        }
    }

    if(current_buffer_num != buffer_num)
    {
        current_buffer_num = buffer_num;
        if(sample_num == 0)
        {
            p_session->sample_offset[buffer_num] = 0;
        }
    }
#endif

    /* Verify that the sample requested is actually available */
    status = AVCU_Buffer_IsSampleValid (p_session, buffer_num, sample_num, found);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_IsSampleValid failed: status=%#x", status));

    if (*found == true)
    {
        /* Get the offset of this sample of metadata in the CM structure */
        status = AVCU_Buffer_GetBufferParams(p_session, buffer_num, &sampleSegmentOffset, &sampleSegmentLength, &metadataSegmentOffset, &metadataEntryLength);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferParams failed, status=%#x", status));

        sample_metadata_offset = (metadataSegmentOffset + (p_session->buffer.metadata_size * sample_num));
#if defined (AVCU_USES_AUX_BUFFER)
        if(buffer_num == p_session->buffer.aux_buffer_num)
        {
            *metadata = (AVCU_METADATA_V2*)(p_session->auxBufRegion + sample_metadata_offset);
            *sample = (p_session->auxBufRegion) + ((*metadata)->offset);
            DIAG_LOG_INFO(gAvcuSegmentId,("Sample offset(%d),buffer_num(%d),sample_num(%d)>", ((*metadata)->offset), buffer_num, sample_num));
            DIAG_LOG_INFO(gAvcuSegmentId,("Metadata Length = %d time_position = %d, Stream ID = %d , Stream Type = %d \n"
                                      ,((*metadata)->length),((*metadata)->time_position),((*metadata)->stream_id),((*metadata)->stream_type)));
        }
        else
#endif
        {
#ifndef AVCU_METADATA_USE_V2
            *metadata = (AVCU_METADATA_V1*)(p_session->cmRegion + sample_metadata_offset);
#else
            *metadata = (AVCU_METADATA_V2*)(p_session->cmRegion + sample_metadata_offset);

#ifdef AVCU_ABR_METADATA_HANDLING
            for(count = 0; count < ((*metadata)->num_of_samples) ; count++)
            {
                total_subsample_len += ((*metadata)->cenc_info[count].keyIdLen) + ((*metadata)->cenc_info[count].initVectorLen) + ((*metadata)->cenc_info[count].subSampleInfoLen);
            }
#endif
#endif

#ifdef AVCU_ABR_METADATA_HANDLING
            DIAG_LOG_INFO(gAvcuSegmentId,("Sample offset(%d),buffer_num(%d),total_subsample_len(%d)>", ((*metadata)->offset), buffer_num, total_subsample_len));
            if(((*metadata)->offset) != 0)
            {
                *sample = (p_session->cmRegion) + ((*metadata)->offset) + p_session->sample_offset[buffer_num];
                 p_session->sample_offset[buffer_num]+=total_subsample_len;
            }
            else
            {
                *sample = (p_session->cmRegion) + ((*metadata)->offset);
                 p_session->sample_offset[buffer_num]=total_subsample_len;
            }
#else
             *sample = (p_session->cmRegion) + ((*metadata)->offset);
#endif
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Requested sample not valid <%d,%d>", buffer_num, sample_num));
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

#ifdef AVCU_METADATA_USE_V2


/**
 * @brief Returns a init vector data pointer read from the sample data. The sample is indexed by
 * sample and buffer number using AVCU_Buffer_GetSample, and it is provided to this function to
 * retrieve the initialization Vector (IV).
 *
 * @param[in]   p_session:  Pointer to the AVCU session structure.
 * @param[in]   metadata:   The AVCU Metadata V2 strcuture returned for this sample.
 * @param[in]   sample_count: sample number
 * @param[in]   sample:     The sample data.
 * @param[out]  initVector: The pointer to the init vector (IV) from the sample.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */

#ifdef AVCU_ABR_METADATA_HANDLING
static SYSTEM_STATUS AVCU_Buffer_GetInitVector (AVCU_SESSION *p_session,
                                                AVCU_METADATA_V2 *metadata,
                                                uint32_t sample_count,
                                                uint8_t *sample,
                                                ACVU_CDM_RAW_DATA *pInitVector)
#else
static SYSTEM_STATUS AVCU_Buffer_GetInitVector (AVCU_SESSION *p_session,
                                                AVCU_METADATA_V2 *metadata,
                                                uint8_t *sample,
                                                ACVU_CDM_RAW_DATA *pInitVector)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetInitVector");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if((p_session == NULL) || (metadata == NULL) || (sample == NULL) || (pInitVector == NULL))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("metadata(0x%x) is not valid", metadata));
    }
    else
    {
#ifdef AVCU_ABR_METADATA_HANDLING
        pInitVector->pData = p_session->cmRegion + metadata->cenc_info[sample_count].initVectorOffset;
        pInitVector->size = metadata->cenc_info[sample_count].initVectorLen;

        DIAG_LOG_INFO(gAvcuSegmentId, ("initVectorLen(%u) initVectorOffset (%#x)",
                                       metadata->cenc_info[sample_count].initVectorLen, metadata->cenc_info[sample_count].initVectorOffset));

#else
    pInitVector->pData = p_session->cmRegion + metadata->initVectorOffset;
    pInitVector->size = metadata->initVectorLen;
    DIAG_LOG_INFO(gAvcuSegmentId, ("initVectorLen(%u) initVectorOffset (%#x)",
                                   metadata->initVectorLen, metadata->initVectorOffset));
#endif
    status = AVCU_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/**
 * @brief Returns a Key Id data pointer read from the sample data. The sample is indexed by
 * sample and buffer number using AVCU_Buffer_GetSample, and it is provided to this function to
 * retrieve the Key identifier.
 *
 * @param[in]   p_session:  Pointer to the AVCU session structure.
 * @param[in]   metadata:   The AVCU Metadata V2 strcuture returned for this sample.
 * @param[in]   sample_count: sample number
 * @param[in]   sample:     The sample data.
 * @param[out]  keyId:      The pointer to the Key Id from the sample.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
#ifdef AVCU_ABR_METADATA_HANDLING
static SYSTEM_STATUS AVCU_Buffer_GetKeyId (AVCU_SESSION *p_session,
                                                AVCU_METADATA_V2 *metadata,
                                                uint32_t sample_count,
                                                uint8_t *sample,
                                                ACVU_CDM_RAW_DATA *pKeyId)
#else
static SYSTEM_STATUS AVCU_Buffer_GetKeyId (AVCU_SESSION *p_session,
                                                AVCU_METADATA_V2 *metadata,
                                                uint8_t *sample,
                                                ACVU_CDM_RAW_DATA *pKeyId)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetKeyId");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if((p_session == NULL) || (metadata == NULL) || (sample == NULL) || (pKeyId == NULL))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("metadata(0x%x) is not valid", metadata));
    }
    else
    {
#ifdef AVCU_ABR_METADATA_HANDLING
        pKeyId->pData = p_session->cmRegion + metadata->cenc_info[sample_count].keyIdOffset;
        pKeyId->size = metadata->cenc_info[sample_count].keyIdLen;

        DIAG_LOG_INFO(gAvcuSegmentId, ("keyIdLen (%u) KeyIdOffset (%#x) key_id %s",
                                       metadata->cenc_info[sample_count].keyIdLen, metadata->cenc_info[sample_count].keyIdOffset,pKeyId->pData));
#else
        pKeyId->pData = p_session->cmRegion + metadata->keyIdOffset;
        pKeyId->size = metadata->keyIdLen;
        DIAG_LOG_INFO(gAvcuSegmentId, ("keyIdLen (%u) KeyIdOffset (%#x)",
                                       metadata->keyIdLen, metadata->keyIdOffset));
#endif
        status = AVCU_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/**
 * @brief Returns a Key Id data pointer read from the sample data. The sample is indexed by
 * sample and buffer number using AVCU_Buffer_GetSample, and it is provided to this function to
 * retrieve the Key identifier.
 *
 * @param[in]   p_session:  Pointer to the AVCU session structure.
 * @param[in]   metadata:   The AVCU Metadata V2 strcuture returned for this sample.
 * @param[in]   sample_count: sample number
 * @param[in]   sample:     The sample data.
 * @param[out]  pSubsampleInfo:      The pointer to the sub sample info from the sample.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
#ifdef AVCU_ABR_METADATA_HANDLING
static SYSTEM_STATUS AVCU_Buffer_GetSubSampleInfo (AVCU_SESSION *p_session,
                                                    AVCU_METADATA_V2 *metadata,
                                                    uint32_t sample_count,
                                                    uint8_t *sample,
                                                    ACVU_CDM_RAW_DATA *pSubsampleInfo)
#else
static SYSTEM_STATUS AVCU_Buffer_GetSubSampleInfo (AVCU_SESSION *p_session,
                                                    AVCU_METADATA_V2 *metadata,
                                                    uint8_t *sample,
                                                    ACVU_CDM_RAW_DATA *pSubsampleInfo)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetSubSampleInfo");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    if((p_session == NULL) || (metadata == NULL) || (sample == NULL) || (pSubsampleInfo == NULL))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("metadata(0x%x) is not valid", metadata));
    }
    else
    {
#ifdef AVCU_ABR_METADATA_HANDLING
        pSubsampleInfo->pData = p_session->cmRegion + metadata->cenc_info[sample_count].subSampleInfoOffset;
        pSubsampleInfo->size = metadata->cenc_info[sample_count].subSampleInfoLen;

        DIAG_LOG_INFO(gAvcuSegmentId, ("READ - p_session->cmRegion (%p) subsampleInfoLen (%u) subsampleInfoOffset (%d)",
                                       p_session->cmRegion, metadata->cenc_info[sample_count].subSampleInfoLen, metadata->cenc_info[sample_count].subSampleInfoOffset));
#else
        pSubsampleInfo->pData = p_session->cmRegion + metadata->subSampleInfoOffset;
        pSubsampleInfo->size = metadata->subSampleInfoLen;

        DIAG_LOG_INFO(gAvcuSegmentId, ("READ - p_session->cmRegion (0x%x) subsampleInfoLen (%u) subsampleInfoOffset (%#x)",
                                       p_session->cmRegion, metadata->subSampleInfoLen, metadata->subSampleInfoOffset));
#endif
    status = AVCU_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}
#endif


#ifndef AVCU_METADATA_USE_V2
/**
 * @brief Returns the currently selected sample data pointer and metadata.
 *
 * @param[in/out] p_session: Pointer to the AVCU session structure.
 * @param[out]    metadata:  The AVCU Metadata V1 structure returned for this sample.
 * @param[out]    sample:    The sample data.
 * @param[out]    found:     True if a valid sample is returned.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetCurrentSample (AVCU_SESSION *p_session,
                                                   AVCU_METADATA_V1 **metadata,
                                                   uint8_t **sample,
                                                   bool *found,
                                                   bool *is_invalid)
#else
/**
 * @brief Returns the currently selected sample data pointer and metadata.
 *
 * @param[in/out] p_session: Pointer to the AVCU session structure.
 * @param[out]    metadata:  The AVCU Metadata V2 structure returned for this sample.
 * @param[out]    sample:    The sample data.
 * @param[out]    found:     True if a valid sample is returned.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_GetCurrentSample (AVCU_SESSION *p_session,
                                                   AVCU_METADATA_V2 **metadata,
                                                   uint8_t **sample,
                                                   bool *found,
                                                   bool *is_invalid)
#endif
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t request_id = 0U;
    uint32_t buffer_num = 0U;
    bool buffer_found = false;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_GetCurrentSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    *metadata = NULL;
    *sample = NULL;
    *found = false;

    /* Get the first buffer which contains valid data */
    status = AVCU_Buffer_GetNextBufferWithData (p_session, &request_id, &buffer_num, &buffer_found);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetNextBufferWithData failed: status=%#x", status));

    if (buffer_found == true)
    {
#ifndef AVCU_METADATA_USE_V2
        /* Get the first available sample from the buffer - should always be valid as the buffer contained data */
        status = AVCU_Buffer_GetSample (p_session, buffer_num, p_session->buffer.request[buffer_num].sample_idx, metadata, sample, found);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetSample failed: status=%#x", status));
#else
        if (p_session->isSecure == true )
        {
            if ( p_session->buffer.request[buffer_num].isAllSampleProcessed == true )
            {
                status = AVCU_Buffer_GetDecryptedSample (p_session, buffer_num, p_session->buffer.request[buffer_num].sample_idx, metadata, sample, found);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetDecryptedSample failed: status=%#x", status));
            }
        }
        else
        {
            status = AVCU_Buffer_GetDecryptedSample (p_session, buffer_num, p_session->buffer.request[buffer_num].sample_idx, metadata, sample, found);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetDecryptedSample failed: status=%#x", status));
        }
#endif
    }

    if((!p_session->is_audio_invalidate_in_progress) && ((*metadata)!=NULL))
    {
        if(f_flush_data.sampleNumberToIgnore != INVALID_SAMPLE_NUM)
        {
            if((*metadata)->stream_id == 1)
            {
                if((p_session->buffer.request[buffer_num].request_id < f_flush_data.requestID) && (p_session->buffer.request[buffer_num].sample_idx <=f_flush_data.sampleNumberToIgnore)) {
                    *is_invalid = TRUE;
                } else {
                    DIAG_LOG_INFO(gAvcuSegmentId,("Sample within Range Going back to normal %d\n",(*metadata)->time_position));
                    f_flush_data.sampleNumberToIgnore = INVALID_SAMPLE_NUM;
                    f_flush_data.requestID = -1;
                }
            }
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Advances the currently selected sample onto the next one.  The current sample is marked
 * as processed.  If the buffer no longer contains any unprocessed data, then an event is triggered
 * to refill the buffer.
 *
 * @param[in/out] p_session: Pointer to the AVCU session structure.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_AdvanceCurrentSample (AVCU_SESSION *p_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t request_id = 0U;
    uint32_t buffer_num = 0U;
    bool buffer_found = false;
    bool is_request_outstanding = false;
    AVCU_API_SESSION_EVENT event;
    DIAG_DECLARE_FUNCTION("AVCU_Buffer_AdvanceCurrentSample");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );
    /* The buffer which has the lowest request ID is the oldest and should be used first. */
    status = AVCU_Buffer_GetNextBufferWithData (p_session, &request_id, &buffer_num, &buffer_found);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetNextBufferWithData failed: status=%#x", status));

    if (buffer_found == true)
    {
#ifdef AVCU_METADATA_USE_V2
        if (p_session->isSecure == TRUE)
        {
            /*
             * For SVP, each sample has set of driver fd's, these need to be released,
             * after the samples are used in MS or no longer needed
             */
            AVCU_Buffer_RemoveRegionInfo (p_session, buffer_num, p_session->buffer.request[buffer_num].sample_idx);
        }
#endif /* AVCU_METADATA_USE_V2 */

        /* Move the index on by 1 */
        p_session->buffer.request[buffer_num].sample_idx++;

        if (p_session->buffer.request[buffer_num].sample_idx == p_session->buffer.request[buffer_num].num_samples_received)
        {
            /* Buffer has now all been used up - Trigger it to get refilled if there are not outstanding requests */
            p_session->buffer.request[buffer_num].num_samples_requested = 0U;
            p_session->buffer.request[buffer_num].num_samples_received = 0U;
            p_session->buffer.request[buffer_num].sample_idx = 0U;
            p_session->buffer.request[buffer_num].request_id = 0U;
            if(p_session->isSecure)
            {
                p_session->buffer.request[buffer_num].isAllSampleProcessed = false;
            }
            /* We dont want this buffer to be requested to be filled from here */
            if(p_session->is_audio_invalidate_in_progress) {
                DIAG_LOG_INFO(gAvcuSegmentId,("Completed processing the priority request %d\n"));
                p_session->is_audio_invalidate_in_progress = AVCU_BOOL_FALSE;

                event.eventType = AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED;
                event.payload.seek.position = 0;

                /* Call Listener to send event */
                if (p_session->cbListener != NULL)
                {
                    p_session->cbListener(p_session->self_handle, event);
                }
            } else {
            /* Ensure that a request for more samples has been made unless we are in an Iframe trick
             * mode - in these trick modes we only want to request samples when actually getting
             * the current frame so that the delivery of the data can be paced by the ABR library. */
            if ( (p_session->ctx->type != AVCU_CONTEXT_TYPE_FRAME_INJECTION) ||
                 (p_session->ctx->ctx.frameInjectionContext.in_IFrame_mode == AVCU_BOOL_FALSE) )
            {
                status = AVCU_Buffer_RequestSamples (p_session, &buffer_found, &is_request_outstanding);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
            }
          }
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Cancels the outstanding sample requests.
 *
 * @param[in/out] p_session:              Pointer to the AVCU session structure.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_CancelRequest (AVCU_SESSION *p_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t idx = 0;
    uint32_t num_samples_ready;
    uint32_t request_id;

    bool is_request_outstanding = false;
    AVCU_API_SESSION_EVENT event = {0};

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_CancelRequest");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* First check if any outstanding request has been made. */
    for(idx = 0U; idx < (p_session->buffer.num_buffers - NUMBER_OF_AUX_BUFFERS); idx++)
    {
        status = AVCU_Buffer_GetBufferStatus (p_session, idx, &is_request_outstanding, &num_samples_ready, &request_id);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferStatus failed: status=%#x", status));

        if (is_request_outstanding == true)
        {
            /* A request for a buffer fill has already been made, cancel it now. */
            DIAG_LOG_INFO(gAvcuSegmentId, ("Posting cancel Buffer Request. buffer_num = %d, p_session->buffer.request[idx].request_id = %x", idx, p_session->buffer.request[idx].request_id));

            event.eventType = AVCU_API_SESSION_EVENT_TYPE_CANCEL_SAMPLES_REQUEST;
            event.payload.requestSamples.requestId = p_session->buffer.request[idx].request_id;

            /* Call Listener to send event */
            if (p_session->cbListener != NULL )
            {
                p_session->cbListener(p_session->self_handle, event);
            }
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Returns the buffer number of the first empty buffer.
 *
 * @param[in/out] p_session:               Pointer to the AVCU session structure.
 * @param[out]    found:                   True if a valid buffer is returned.
 * @param[out]    is_request_outstanding:  True if a buffer is currently empty but a request has been sent to fill it.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_RequestSamples (AVCU_SESSION *p_session, bool *found, bool *is_request_outstanding)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t buffer_num = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_RequestSamples");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    /* Get the number of the first empty buffer - and request samples to fill it */
    if( !p_session->is_audio_invalidate_in_progress) {
       status = AVCU_Buffer_GetNextEmptyBuffer (p_session, &buffer_num, found, is_request_outstanding);
       STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get next empty buffer, status=%#x", status));
    } else {
       buffer_num = p_session->buffer.aux_buffer_num;
    }

    if ((*found == true) && ((p_session->stream_status == AVCU_API_STREAM_STATUS_OK) || (p_session->stream_status == AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS)))
    {
        /* Request samples to fill the buffer */
        status = AVCU_Buffer_SendRequestSamplesEvent(p_session, buffer_num);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/**
 * @brief Finds if there is a Resolution change in the Netflix samples, if the resolution changes then the Netflix HDCP output protection policy is recalulated.
 *
 * @param[in/out] p_session:               Pointer to the AVCU session structure.
 * @param[in/out] metadata:               Pointer to the AVCU metadata structure.
 */

#ifndef AVCU_METADATA_USE_V2
static void AVCU_Buffer_NetflixSampleResolutionChange(AVCU_SESSION *p_session,AVCU_METADATA_V1 *metadata)
#else
static void AVCU_Buffer_NetflixSampleResolutionChange(AVCU_SESSION *p_session,AVCU_METADATA_V2 *metadata)
#endif
{
    DIAG_DECLARE_FUNCTION("AVCU_Buffer_NetflixSampleResolutionChange");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    BOOLEAN netflixBestEffortForHDCP = (BOOLEAN)FALSE;
    BOOLEAN netflixBestEffortForAnalog = (BOOLEAN)FALSE;
    uint8_t setNetflixOutputCopyProtection = 0;
    uint8_t sampleResolutionChanged = 0;
    p_session->ctx->prev_vid_res.width = p_session->ctx->curr_vid_res.width;
    p_session->ctx->prev_vid_res.height = p_session->ctx->curr_vid_res.height;

    if (metadata->stream_type == AVCU_API_STREAM_TYPE_VIDEO)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Retrieving Video width and height from Video Stream"));
        p_session->ctx->curr_vid_res.width = metadata->stream.video.width;
        p_session->ctx->curr_vid_res.height = metadata->stream.video.height;
    }
    /*If netflix_opl is 0 ,250, 300 Do Nothing*/
    /*if OPL equals 270, then resolution change will change the HDCP policy*/
    if(p_session->ctx->netflix_opl == NETFLIX_HDCP_LEVEL_270)
    {
        /*Check for change in resolution*/
        if(p_session->ctx->curr_vid_res.width != p_session->ctx->prev_vid_res.width)
        {
            /*if resolution changes/increases and it changes from SD to HD, apply HDCP_ANY policy, make netflixBestEffortForHDCP FALSE */
            if((p_session->ctx->curr_vid_res.width > p_session->ctx->prev_vid_res.width)&&(p_session->ctx->curr_vid_res.width > MAX_SD_VIDEO_RESOLUTION_WIDTH) &&(p_session->ctx->prev_vid_res.width <= MAX_SD_VIDEO_RESOLUTION_WIDTH))
            {
                netflixBestEffortForHDCP = (BOOLEAN)FALSE;
                sampleResolutionChanged = 1;
            }
            /*if resolution changes/decreases and it changes from HD to SD, apply BEST_EFFORT policy, make netflixBestEffortForHDCP TRUE */
            else if((p_session->ctx->curr_vid_res.width < p_session->ctx->prev_vid_res.width)&&(p_session->ctx->curr_vid_res.width <= MAX_SD_VIDEO_RESOLUTION_WIDTH)&&(p_session->ctx->prev_vid_res.width > MAX_SD_VIDEO_RESOLUTION_WIDTH))
            {
                netflixBestEffortForHDCP = (BOOLEAN)TRUE;
                sampleResolutionChanged = 1;
            }
        }
        /*Do this only if resolution changes*/
        if(sampleResolutionChanged == 1)
        {
            /*If there is a change in BestEffort Policy enforced , then call APISetNetflixOutputCopyProtection, else if the POLICY remained same, no need to reapply */
            if(netflixBestEffortForHDCP == (BOOLEAN)FALSE)
            {
                if(p_session->ctx->is_besteffort_set == (BOOLEAN)TRUE)
                {
                    setNetflixOutputCopyProtection =1;
                }
            }
            else
            {
                if(p_session->ctx->is_besteffort_set == (BOOLEAN)FALSE)
                {
                    setNetflixOutputCopyProtection =1;
                }
            }
            if(setNetflixOutputCopyProtection == 1)
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Setting netflixBestEffortForHDCP %d netflixBestEffortForAnalog %d",netflixBestEffortForHDCP,netflixBestEffortForAnalog));
                APISetNetflixOutputCopyProtection(netflixBestEffortForHDCP, netflixBestEffortForAnalog);
                p_session->ctx->is_besteffort_set = netflixBestEffortForHDCP;
            }
        }
    }
}


/**
 * @brief Checks the when samples are received that the metadata does not contain any data that could crash the middleware.
 * At the moment this means check that each sample is contained within in the buffer's boundaries.
 *
 * @param[in/out] p_session:   Pointer to the AVCU session structure.
 * @param[in]     buffer_num:  The number of the buffer requested to be checked.
 * @param[in]     num_samples: The number of samples in the buffer.
 *
 * @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_Buffer_ValidateReceivedSamples(AVCU_SESSION *p_session, uint32_t buffer_num, uint32_t num_samples)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    bool found = false;
#ifndef AVCU_METADATA_USE_V2
    AVCU_METADATA_V1 *metadata;
#else
    AVCU_METADATA_V2 *metadata;
#endif
    uint8_t *sample;
    uint32_t sample_num;
    uint32_t sampleSegmentOffset;
    uint32_t sampleSegmentLength;
    uint32_t metadataSegmentOffset;
    uint32_t metadataEntryLength;
    uint32_t metadataEnd;
    uint32_t segmentEnd;

    DIAG_DECLARE_FUNCTION("AVCU_Buffer_ValidateReceivedSamples");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );
    DIAG_LOG_PARAMS(gAvcuSegmentId, ("p_session %p buffer_num %d num_samples %d", p_session, buffer_num, num_samples));

    /* Get buffer config */
    status = AVCU_Buffer_GetBufferParams (p_session, buffer_num, &sampleSegmentOffset, &sampleSegmentLength,
                                          &metadataSegmentOffset, &metadataEntryLength);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetBufferParams failed: status=%#x", status));

    /* For each sample received */
    for (sample_num = 0; sample_num < num_samples; sample_num++)
    {
        metadata = NULL;
        sample = NULL;
        found = false;

        /* Get sample metadata */
        status = AVCU_Buffer_GetSample(p_session, buffer_num, sample_num, &metadata, &sample, &found);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_Buffer_GetSample failed: status=%#x", status));
        status = AVCU_API_STATUS_FAILURE; /* Set error status in case next check fails */
        COND_CHECK_ABORT_REPORT_ERR(found, ("sample %d not found", sample_num));

        /*** Check sample metadata ***/
        if (metadata->stream_type == AVCU_API_STREAM_TYPE_VIDEO)
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Retrieving Video width and height from Video Stream"));
            p_session->ctx->curr_vid_res.width = metadata->stream.video.width;
            p_session->ctx->curr_vid_res.height = metadata->stream.video.height;
        }
        status = AVCU_API_STATUS_FAILURE; /* Set error status in case next checks fails */
        /*Check if the Netflix samples recieved has a resolution change */
        //AVCU_Buffer_NetflixSampleResolutionChange(p_session,metadata);

        /* Don't check 0 length data */
        if (metadata->length > 0)
        {
            /* Offset & length are in bounds for each sample (i.e. in expected region of CM buffer) */
            segmentEnd = sampleSegmentOffset + sampleSegmentLength;
            metadataEnd = metadata->offset + metadata->length;
            COND_CHECK_ABORT_REPORT_ERR(metadataEnd > metadata->offset, ("sample %d end < start", sample_num));
            COND_CHECK_ABORT_REPORT_ERR(metadata->offset >= sampleSegmentOffset, ("sample %d start OOB low", sample_num));
            COND_CHECK_ABORT_REPORT_ERR(metadata->offset < segmentEnd, ("sample %d start OOB high", sample_num));
            COND_CHECK_ABORT_REPORT_ERR(metadataEnd >= sampleSegmentOffset, ("sample %d end OOB low", sample_num));
            COND_CHECK_ABORT_REPORT_ERR(metadataEnd < segmentEnd, ("sample %d end OOB high", sample_num));
        }
#ifdef AVCU_METADATA_USE_V2
        status = AVCU_Buffer_AnalyseAndDecryptReceivedSamples(p_session, buffer_num, metadata, sample);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to analyse and decrypt samples, status=%#x", status));
#endif

        /* If we get here all checks must have passed */
        status = AVCU_API_STATUS_OK;

        /* as there is decrypt error on the samples, there is no need to process the remaining samples */
        if (p_session->playready_error_status != AVCU_CDM_API_STATUS_OK && p_session->playready_error_status != AVCU_CDM_API_STATUS_KEY_NOT_SUPPORTED)
        {
            /* on playback decrypt errors, we should ignore the rest of the samples to be sent to media streamer */
            p_session->buffer.request[buffer_num].num_samples_received = 0;
            break;
        }
    }

    EXCEPTION_HANDLER;

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("validation failed, buffer_num %d, sampleSegmentOffset=%d, sampleSegmentLength=%d, metadataSegmentOffset=%d metadataEntryLength=%d \n"
                                                           ,buffer_num, sampleSegmentOffset, sampleSegmentLength, metadataSegmentOffset, metadataEntryLength));
        p_session->stream_status = AVCU_API_STREAM_STATUS_ILLEGAL_DATA;
    }

    DIAG_LOG_FN_EXIT( gAvcuSegmentId, status );
    return status;
}

/*****************************************************************************\
\Public functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_Init(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t i =0U;
#ifdef FEATURE_MULTI_PROC_SYSTEM
    CRASH_ACTION avcuCrashAction;
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    DIAG_DECLARE_FUNCTION("AVCU_API_Init");

    DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU has been called for initialization"));

    /* Perform initialization only once */
    if(isInitialized == 0U)
    {
        status = initDiagSegments();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to init diag segments, status=%#x", status));

        status = AVCU_CONFIG_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to load config parameters, status=%#x", status));

        status = AVCU_COMMON_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to init AVCU Common, status=%#x", status));

        status = AVCU_MEM_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to init AVCU memory pool, status=%#x", status));

#ifdef USE_NDS_HTTP
        status = AVCU_HTTP_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to init HTTP, status=%#x", status));

        status = AVCU_HTTP_RegisterErrorNotifyFunc(AVCU_API_HTTPErrorNotify);
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_FAILURE, ("failed to init HTTP, status=%#x", status));
#endif /* USE_NDS_HTTP */
        status = AbrDiag_RegisterCallback(ABR_DIAG_SOURCE_COMP_AVCU, AVCU_API_ReadDiagnosticsCallback);
#ifdef FEATURE_MULTI_PROC_SYSTEM
        /* Initialize server side IPC */
        status = AVCU_SVR_IPC_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to init AVCU IPC, status=%#x", status));
#endif /* FEATURE_MULTI_PROC_SYSTEM */

#ifdef IP_SECURE_SOCKETS
#ifndef USE_OSS_SSL
        status = SSL_API_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_FAILURE, ("failed to init SSL, stat=%#x", status));
#endif
#endif

#ifdef CONFIG_ENABLE_CDM_SUPPORT
        /* Initialize AVCU CDM */
        status = AVCU_CDM_API_Init();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_CDM_API_STATUS_OS_FAILURE, ("failed to init AVCU CDM, status=%#x", status));
#endif  /* CONFIG_ENABLE_CDM_SUPPORT */

#ifdef ENABLE_THUMBNAIL_SCRUBBING
        /* Initialize TNL HANDLER */
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling TNL_API_Init"));
        status = TNL_API_Init();
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("TNL_API_Init status = %x", status));
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, TNL_API_STATUS_FAILURE, ("failed to init TNL HANDLER, status=%#x", status));
#endif

        status = SYSTEMOBJECT_Init();

        av_log_set_level(AV_LOG_DEBUG);

        av_log_set_callback(AVCU_API_LogCallback);

        for(i=0U; i< MAX_NUM_AVCU_CONTEXTS; ++i)
        {
            reset_context(&g_avcu_context_array[i]);
        }

        for(i=0U; i< MAX_NUM_AVCU_SESSIONS; ++i)
        {
            reset_session(&g_avcu_session_array[i]);
        }

        av_register_all();

#ifdef NDS_CUSTOM_PARSERS
        av_register_input_format(&nds_asf_demuxer);
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Not Registering nds_mp4_demuxer with ffmpeg ++++++ "));
        /* not registering the NDS custom mp4 demuxer if thumbnail scrubbing feature is enabled,
        as we use standard ffmpeg functions for thumbnail decoding. */
#else
        av_register_input_format(&nds_mp4_demuxer);
#endif
        av_register_input_format(&nds_matroska_demuxer);
#endif /* NDS_CUSTOM_PARSERS */

        /* Initialize client crash handler */
#ifdef FEATURE_MULTI_PROC_SYSTEM
        avcuCrashAction.crash_componentID = AVCU_COMP_ID;
        avcuCrashAction.interested_instanceID = 0;
        avcuCrashAction.handler = AVCU_API_CleanUp_Handler;
        if (APPMGR_RegisterCrashInfo ( &avcuCrashAction ) == ERROR )
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to register AVCU crash handler"));
        }
#endif /* FEATURE_MULTI_PROC_SYSTEM */

        if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&f_api_create_destroy_mutex))
        {
             DIAG_LOG_ERROR(gAvcuSegmentId, ("f_api_create_destroy_mutex init failed"));
        }

        isInitialized = 1U;
    }

    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&f_avcu_diag_mutex))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("f_avcu_diag_mutex Init failed"));
    }

    if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&f_play_status_info_mutex))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("f_play_status_info_mutex Init failed"));
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_API_Term(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_Term");

    DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU has been called for termination"));

    if(isInitialized)
    {
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling TNL_API_Term"));
        status = TNL_API_Term();
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("TNL_API_Term: status = %x", status));
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, TNL_API_STATUS_FAILURE, ("failed to Terminate TNL HANDLER, status=%#x", status));
#endif

#ifdef CONFIG_ENABLE_CDM_SUPPORT
        /* Terminate AVCU CDM */
        status = AVCU_CDM_API_Term();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to terminate AVCU CDM, status=%#x", status));
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM
        status = AVCU_SVR_IPC_Term();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to terminate AVCU IPC, status=%#x", status));
#endif
#ifdef IP_SECURE_SOCKETS
#ifndef USE_OSS_SSL
        status = SSL_API_Term();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_FAILURE, ("failed to terminate SSL, stat=%#x", status));
#endif
#endif

        status = AVCU_MEM_Term();
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(status, status, AVCU_API_STATUS_OS_FAILURE, ("failed to close memory pool, status=%#x", status));

        AVCU_COMMON_MutexDestroy(&f_api_create_destroy_mutex);
        AVCU_COMMON_MutexDestroy(&f_avcu_diag_mutex);
        AVCU_COMMON_MutexDestroy(&f_play_status_info_mutex);

        status = AVCU_API_STATUS_OK;
        isInitialized = 0U;
    }
    EXCEPTION_HANDLER;
    return status;
}

#ifdef FEATURE_MULTI_PROC_SYSTEM

/******************************************************************************
 * Function   : AVCU_API_CleanUp_Handler
 * Description: This function is to be called on receiving program-error signals.
 *              It frees the resources used by Client process - Contig-Mem and
 *              deregisters RPC clients with MW.
 * Input Parameter:
 *     - Application Manager handle.
 * Output Parameter:
 *    None.
 * Return Value:
 *    None
 *****************************************************************************/
static void AVCU_API_CleanUp_Handler ( CRASH_INFO *CrashInfo )
{
    SYSTEM_STATUS                   status = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("AVCU_API_CleanUp_CDMServer");

#ifdef FEATURE_NETFLIX_APP

    /* clean the CDM server */
    AVCU_CDM_Server_CleanUp(AVCU_API_SESSION_HANDLE_ILLEGAL);

    /* clean & re-init the CDM SVR IPC resource */
    AVCU_CDM_SVR_IPC_Term();
    AVCU_CDM_SVR_IPC_Init();

    /* clean & re-init the SVR IPC resource */
    AVCU_SVR_IPC_Term();
    AVCU_SVR_IPC_Init();
#endif /* FEATURE_NETFLIX_APP */
}

SYSTEM_STATUS AVCU_API_SessionCleanUp (uint32_t sessionHandle)
{
    DIAG_DECLARE_FUNCTION("AVCU_API_SessionCleanUp");

#ifdef CONFIG_ENABLE_CDM_SUPPORT
    /* clean the CDM server */
    AVCU_CDM_Server_CleanUp(sessionHandle);

    /* clean & re-init the CDM SVR IPC resource */
    AVCU_CDM_SVR_IPC_Term();
    AVCU_CDM_SVR_IPC_Init();
#endif /* CONFIG_ENABLE_CDM_SUPPORT */

    /* clean & re-init the SVR IPC resource */
    AVCU_SVR_IPC_Term();
    AVCU_SVR_IPC_Init();
    return AVCU_API_STATUS_OK;
}

#endif /* FEATURE_MULTI_PROC_SYSTEM */

/*===========================================================================*/
SYSTEM_STATUS   AVCU_API_CreateContext(const char *source, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE *p_context_handle)
{
    AVCU_CONTEXT                    *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT         *p_horizontal_context = NULL;
    AVCU_FRAME_INJECTION_CONTEXT    *p_frame_injection_context = NULL;
    AVCU_DOWNLOAD_CONTEXT           *p_downloadContext = NULL;
    int                 is_context_generated = 0;
    SYSTEM_STATUS                   status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS                   tmp_stat = AVCU_API_STATUS_OK;
    uint32_t            max_url_len;
    BOOLEAN     IsBestEffortForHDCP = (BOOLEAN)FALSE;
    BOOLEAN     IsBestEffortForAnalog = (BOOLEAN)FALSE;
    AVCU_BOOL     create_mutex_locked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_CreateContext");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((source != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL source, status=%#x", status));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_param_bag != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL p_param_bag, status=%#x", status));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context_handle != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL p_context_handle, status=%#x", status));

    tmp_stat = AVCU_GetVersionString(avcu_version_string_buf);
    if(SYSTEM_STATUS_IS_OK(tmp_stat))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Using AVCU baseline <%s>", avcu_version_string_buf));
    }
    DIAG_LOG_MIL(gAvcuSegmentId, ("creating context for source<%s>", source));

    // Take mutex for session create / destroy
    status = AVCU_COMMON_MutexLock(&f_api_create_destroy_mutex);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session create / destroy mutex, status=%#x", status));
    create_mutex_locked = AVCU_BOOL_TRUE;

    status = generate_context_handle(p_context_handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to generate context handle for source<%s>, status=%#x", source, status));
    is_context_generated = 1;

    /* Source url should not have ".mpd" extension, this can only happen if and only if
       AVCU_API_CreateSession() is FAILED. Hence this needs to be handled before calling
       Create context for Horizontal/FrameInjection/Download context type.
     */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((strstr(source, MPD_URL_EXTENSION) == NULL), status, AVCU_API_STATUS_INVALID_SOURCE_URL, ("invalid source url due to create session failure."));

    /* Check URL type */
    p_ctx->type = url_to_context_type(source);
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        p_horizontal_context = &p_ctx->ctx.horizontalContext;
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        p_frame_injection_context = &p_ctx->ctx.frameInjectionContext;
        break;
    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        p_downloadContext = &p_ctx->ctx.downloadContext;
        break;
    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        RAISE_ABORT;
        break;
    }

    /* copy source url (validate NULL terminator existance) */
    tmp_stat = AVCU_CONFIG_GetURLMaxLength(&max_url_len);
    if (!SYSTEM_STATUS_IS_OK(tmp_stat))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("failed to get URL max length for source<%s>, status=%#x", source, tmp_stat));
        max_url_len = AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH;
    }

    p_ctx->source_url = AVCU_MEM_malloc(max_url_len*sizeof(char));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_ctx->source_url), status, AVCU_API_STATUS_NO_AVAIL_MEM, ("Failed to allocate memory for source_url, status=%#x", status));
    strncpy(p_ctx->source_url, source, max_url_len - 1U);
    p_ctx->source_url[max_url_len-1U] = '\0'; /* Ensure string null terminated */
    p_ctx->user_data = p_param_bag->user_data;
    p_ctx->abr_asset_type = p_param_bag->abr_asset_type;
    p_ctx->error_notify_func = p_param_bag->error_notify_func;
    p_ctx->error_notify_func_ex = p_param_bag->error_notify_func_ex;
    p_ctx->statistics_notify_func = p_param_bag->statistics_notify_func;
    p_ctx->new_period_update_func = p_param_bag->new_period_update_func;
    p_ctx->new_period_async_stream_select_func = p_param_bag->new_period_async_stream_select_func;
    p_ctx->asset_info_notify_func = p_param_bag->asset_info_notify_func;
    p_ctx->get_last_displayed_pts_func = p_param_bag->get_last_displayed_pts_func;
    p_ctx->pdl_playback_resolve_locator_func = p_param_bag->pdl_playback_resolve_locator_func;
    p_ctx->pdl_playback_start_func = p_param_bag->pdl_playback_start_func;
    p_ctx->pdl_playback_stop_func = p_param_bag->pdl_playback_stop_func;
    p_ctx->download_event_notify_func = p_param_bag->download_event_notify_func;
    p_ctx->curr_vid_res.width = 0;
    p_ctx->curr_vid_res.height = 0;
    p_ctx->prev_vid_res.width = 0;
    p_ctx->prev_vid_res.height = 0;
    p_ctx->is_besteffort_set = (BOOLEAN)FALSE;
    p_ctx->netflix_opl = NETFLIX_HDCP_LEVEL_DEFAULT;
    p_ctx->initial_position = p_param_bag->initial_position;

    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_CreateHorizontalContext(p_param_bag, p_context_handle, p_ctx, p_horizontal_context);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_CreateFrameInjectionContext(p_param_bag, p_context_handle, p_ctx, p_frame_injection_context);
        if(status == AVCU_API_STATUS_OK)
        {
            //Enable HDCP BestEffort by default for all Playbacks
            IsBestEffortForHDCP = (BOOLEAN)FALSE;
            APISetNetflixOutputCopyProtection(IsBestEffortForHDCP, IsBestEffortForAnalog);
            p_ctx->is_besteffort_set = (BOOLEAN)FALSE;
        }
        break;
    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        status = AVCU_CreateDownloadContext(p_param_bag, p_context_handle, p_ctx, p_downloadContext);
        break;
    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    EXCEPTION_HANDLER;

    if(status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to create context, status=0x%X", status));
        /*lint -e613 */ /* p_context and p_context_handle will not be accessed in case of NULL */
        if (is_context_generated == 1)
        {
            /* reset context on failure */
            if (p_ctx->source_url != NULL)
            {
                AVCU_MEM_free(p_ctx->source_url);
            }
            tmp_stat = release_context_handle(*p_context_handle);
            STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to release_context_handle"));
        }
        /*lint +e613 */
    }

    if (AVCU_BOOL_TRUE == create_mutex_locked)
    {
        (void)AVCU_COMMON_MutexUnlock(&f_api_create_destroy_mutex);
    }

    return status;
}


static SYSTEM_STATUS AVCU_CreateHorizontalContext(const AVCU_API_PARAM_BAG *p_param_bag,
                                                  const AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                  const AVCU_CONTEXT *p_ctx,
                                                  AVCU_HORIZONTAL_CONTEXT *p_context)
{
    int                     is_context_created = 0;
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS           tmp_stat = AVCU_API_STATUS_OK;
    char                    *source_srt = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CreateHorizontalContext");

    reset_horizontal_context(p_context);

    status = AVCU_CONFIG_GetEOFThreshold(&(p_context->main_container.eof_threshold_value));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get EOF threshhold, source<%s>, status=%#x", p_ctx->source_url, status));

    status = AVCU_ContainerCreateContext(&p_context->main_container, p_ctx->source_url, p_param_bag, AVCU_CONTEXT_MASK_MAIN_CTX, *p_context_handle);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create context for main container, source<%s>, status=%#x", p_ctx->source_url, status));
    is_context_created = 1;

#ifdef USE_NDS_HTTP
    if (p_context->main_container.is_http_source)
    {
        status = AVCU_HTTP_GetServerCaps(p_context->main_container.http_ctx_hanlde, &p_context->server_caps);
        STAT_CHECK_ABORT_REPORT_WRN(status, ("failed to extract server caps from additional info, source=<%s>, status=%#x", p_ctx->source_url, status));
    }
    else
    {
        status = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo(p_param_bag->dlna_additional_info, &p_context->server_caps);
        STAT_CHECK_ABORT_REPORT_WRN(status, ("failed to extract server caps from additional info, source=<%s>, status=%#x", p_ctx->source_url, status));
    }
#endif /* USE_NDS_HTTP */

    /*
      Note : main container must have elementary streams, while subt is optional
    */
    status = AVCU_ContainerReadStreamInfo(&p_context->main_container, &p_context->stream_info, (AVCU_API_STREAM_TYPE)((uint32_t)AVCU_API_STREAM_TYPE_VIDEO | (uint32_t)AVCU_API_STREAM_TYPE_AUDIO));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to read stream info for main container, handle=%#x, status=%#x", *p_context_handle, status));
    /* Make sure that the main container has Video and/or Audio elemtry streams (since we looked for Video | Audio ESs in the main container when calling
        AVCU_ContainerReadStreamInfo(), if we get 0 ESs it is an error) */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->stream_info.esNumber != 0U), status, AVCU_API_STATUS_FAILURE, ("didn't find video and/or audio ESs in the main container"));

    p_context->main_container.is_time_position_relative_to_first_frame_time = AVCU_BOOL_TRUE;

    status = AVCU_SetContextCaps(p_context);
    STAT_CHECK_ABORT_REPORT_WRN(status, ("failed to set context caps, source=<%s>, status=%#x", p_ctx->source_url, status));

#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    /* Try to open subtitle context ONLY IF video ES exists on main container */
    if (p_context->main_container.stream_type_exists & (uint32_t)AVCU_API_STREAM_TYPE_VIDEO)
    {
        /* generating srt file path, adding spare 4 character for extension */
        source_srt = AVCU_MEM_malloc(strlen(p_ctx->source_url) + AVCU_HTTP_SRT_PATH_PADDING);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((source_srt != NULL), status, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate srt path, status=%#x", status));
        memset(source_srt, 0, strlen(p_ctx->source_url) + AVCU_HTTP_SRT_PATH_PADDING);

        generate_subtitles_filename(p_ctx->source_url, source_srt);
        status = AVCU_ContainerCreateContext(&p_context->subt_container, source_srt, p_param_bag, AVCU_CONTEXT_MASK_SUBT_CTX, *p_context_handle);
        /* srt file isn't mandatory, don't raise error in failure */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("Subtitle was found, context %#x, url<%s>, subt_container=%#x", *p_context_handle, source_srt, p_context->subt_container.p_ffmpeg_ctx));
            p_context->subt_container.is_time_position_relative_to_first_frame_time = AVCU_BOOL_FALSE;
        }
        else
        {
            /* Keep Misra happy */
            DIAG_LOG_MIL(gAvcuSegmentId, ("Subtitle was not found, context %#x, url<%s>", *p_context_handle, source_srt));
        }

        AVCU_MEM_free(source_srt);

        if(IS_SUBTITLE_CONTAINER_EXISTS(p_context))
        {
            status = AVCU_ContainerReadStreamInfo(&p_context->subt_container, &p_context->stream_info, AVCU_API_STREAM_TYPE_SUBTITLE);
            STAT_CHECK_REPORT_WRN(status, ("failed to read stream info from subtitile context"));
        }
    }
#endif

    DIAG_LOG_MIL(gAvcuSegmentId, ("Context %#x created for url<%s>, main_container=%#x", *p_context_handle, p_ctx->source_url, p_context->main_container.p_ffmpeg_ctx));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    if(status != AVCU_API_STATUS_OK)
    {
        /*lint -e613 */ /* p_context and p_context_handle will not be accessed in case of NULL */
        if (is_context_created == 1)
        {
            /* destroy context if created */
            tmp_stat = AVCU_ContainerDestroyContext(&p_context->main_container);
            STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to destroy main context, continue to releasing the context"));
        }
        /*lint +e613 */
    }

    return status;
}

static SYSTEM_STATUS AVCU_CreateDownloadContext ( const AVCU_API_PARAM_BAG *p_param_bag,
                                                     AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                     AVCU_CONTEXT *p_ctx,
                                                     AVCU_DOWNLOAD_CONTEXT *p_context )
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    AVCU_BOOL               session_found = AVCU_BOOL_FALSE;
    uint32_t                i = 0U;
    uint8_t                 url_of_asset[AVCU_IPC_MAX_URI_SIZE];
    uint8_t                 download_directory[AVCU_IPC_MAX_FILE_PATH_SIZE];

    DIAG_DECLARE_FUNCTION("AVCU_CreateDownloadContext");

    reset_download_context(p_context);

    /* Find session with matching URL */
    for (i = 0U; i < MAX_NUM_AVCU_SESSIONS; i++)
    {
        if (g_avcu_session_array[i].is_in_use && (strncmp(p_ctx->source_url, (char *)g_avcu_session_array[i].url, AVCU_MAX_SESSION_URL_LENGTH) == 0))
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_CreateDownloadContext found matching session: urls [%s] == [%s]",
                        p_ctx->source_url, g_avcu_session_array[i].url));
            session_found = AVCU_BOOL_TRUE;
            break;
        }
        else
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_CreateDownloadContext session doesn't match: is_use[%d], urls [%s] != [%s]",
                        g_avcu_session_array[i].is_in_use, p_ctx->source_url, g_avcu_session_array[i].url));
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((session_found), status, AVCU_API_STATUS_FAILURE, ("couldn't find session for url [%s]", p_ctx->source_url));

    /* Set session <-> context references */
    p_context->session = &g_avcu_session_array[i];
    g_avcu_session_array[i].ctx = p_ctx;

    if (AVCU_API_SESSION_TYPE_DOWNLOAD == p_context->session->type)
    {
        status = SYSTEMLOCATOR_GetStringProperty(p_context->session->asset_locator, SYSTEMLOCATOR_PROPID_S_URI, AVCU_IPC_MAX_URI_SIZE, url_of_asset);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get string property from system locator, status=%#x", status));

        status = SYSTEMLOCATOR_GetStringProperty(p_context->session->download_dir_locator, SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, download_directory);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get string property from system locator, status=%#x", status));

#ifndef FEATURE_DASH_WIDEVINE_DRM
        // Now strip the strings from the URL
        parse_drm_query_strings_from_url((char *)url_of_asset, (uint32_t)strlen((char *)url_of_asset) + 1U);
#endif

        p_context->session->cbListener = avcu_api_abr_wrapper_SessionCb;
        status = AVCU_ABR_WRAPPER_API_CreateDownloadSession(
                &p_context->session->abr_wrapper_handle,
                p_context->session->self_handle,
                url_of_asset,
                p_param_bag->abr_asset_type,
                download_directory);

        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create the ABR session object"));

        DIAG_LOG_MIL(gAvcuSegmentId,
                ("Created ABR download context(%p), cache=%s, url=%s",
                 p_context->session->abr_wrapper_handle,
                 download_directory,
                 url_of_asset));

        // Register a listener for asset info notify
        AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(p_context->session->abr_wrapper_handle, AVCU_ABRAssetInfoNotify);

        // Register a listener for end of file notifications
        AVCU_ABR_WRAPPER_API_RegisterEndOfFileListener(p_context->session->abr_wrapper_handle, AVCU_ABRDownloadEofNotify);

        // Register a listener for download event notifications
        AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener(p_context->session->abr_wrapper_handle, AVCU_ABRDiskFailureNotify);

        // Register statistics listener
        AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(p_context->session->abr_wrapper_handle, AVCU_ABRStatisticsNotify);

        // Register content retrieval error listener
        AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRContentRetrievalErrorNotify);
        AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRIndexErrorNotify);
#ifdef FEATURE_DASH_WIDEVINE_DRM
        AVCU_ABR_WRAPPER_API_RegisterLicenseHandler(p_context->session->abr_wrapper_handle, AVCU_ABRAssetAcquireLicense);
#endif

    }
    else
    {
        status = AVCU_API_STATUS_FAILURE;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_context->session->type));
    }

    EXCEPTION_HANDLER;

    return status;
}

static SYSTEM_STATUS AVCU_CreateFrameInjectionContext(const AVCU_API_PARAM_BAG *p_param_bag,
                                                     AVCU_API_CONTEXT_HANDLE *p_context_handle,
                                                     AVCU_CONTEXT *p_ctx,
                                                     AVCU_FRAME_INJECTION_CONTEXT *p_context)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS           tmp_stat = AVCU_API_STATUS_OK;
    AVCU_BOOL               session_found = AVCU_BOOL_FALSE;
    uint32_t                i = 0U;
    uint8_t                 url_of_asset[AVCU_IPC_MAX_URI_SIZE];
    uint8_t                 download_directory[AVCU_IPC_MAX_FILE_PATH_SIZE];
    AVCU_ABR_WRAPPER_API_StreamingSessionParams wrapper_session_params;

    DIAG_DECLARE_FUNCTION("AVCU_CreateFrameInjectionContext");

    reset_frame_injection_context(p_context);

    /* Find session with matching URL */
    for (i = 0U; i < MAX_NUM_AVCU_SESSIONS; i++)
    {
        if (g_avcu_session_array[i].is_in_use && (strncmp(p_ctx->source_url, (char *)g_avcu_session_array[i].url, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH) == 0))
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_CreateFrameInjectionContext found matching session: urls [%s] == [%s]",
                        p_ctx->source_url, g_avcu_session_array[i].url));
            session_found = AVCU_BOOL_TRUE;
            break;
        }
        else
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_CreateFrameInjectionContext session doesn't match: is_use[%d], urls [%s] != [%s]",
                        g_avcu_session_array[i].is_in_use, p_ctx->source_url, g_avcu_session_array[i].url));
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((session_found), status, AVCU_API_STATUS_FAILURE, ("couldn't find session for url [%s]", p_ctx->source_url));

    /* Set session <-> context references */
    p_context->session = &g_avcu_session_array[i];
    g_avcu_session_array[i].ctx = p_ctx;

    p_context->in_IFrame_mode = AVCU_BOOL_FALSE;

    if (p_context->session->type == AVCU_API_SESSION_TYPE_MSE_STREAMING || \
        p_context->session->type == AVCU_API_SESSION_TYPE_ABR_STREAMING )
    {
        if ( p_context->session->isSecure == TRUE )
        {
            AVCU_SESSION *p_session;
            p_session = &g_avcu_session_array[i];
            AVCU_OpenSecureContiguousMemoryDevices(p_session);

            /* initialize the cm mapper device no to 0 for each session */
            p_session->secureCmVideoRegionId = 0;
            p_session->secureCmAudioRegionId = 0;
            p_session->exit_playback= AVCU_BOOL_FALSE;

            /* initialize the secure region handles */
            memset(p_session->secureRegionHandles,0,sizeof(p_session->secureRegionHandles));
            DIAG_LOG_MIL(gAvcuSegmentId, ("Initialized secureRegionHandles"));

            if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&f_api_secure_handle_mutex))
            {
                 DIAG_LOG_ERROR(gAvcuSegmentId, ("f_api_secure_handle_mutex init failed"));
            }
        }
    }

    switch (p_context->session->type)
    {
        case AVCU_API_SESSION_TYPE_PDL_PLAYBACK:
            {
                /* For PDL of DASH content the locator is a VFILE locator. We need to translate that in a URI. */
                if ((NULL != p_context->session->ctx->pdl_playback_start_func) &&
                        (NULL != p_context->session->ctx->pdl_playback_resolve_locator_func) &&
                        (NULL != p_context->session->ctx->pdl_playback_stop_func))
                {
                    status = p_context->session->ctx->pdl_playback_start_func(p_context->session->asset_locator, &(p_context->pdl_playback_user_data));
                    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to start pdl playback for handle=%#x, status=%#x", p_ctx, status));

                    status = p_context->session->ctx->pdl_playback_resolve_locator_func(p_context->pdl_playback_user_data, (char*)url_of_asset, AVCU_IPC_MAX_URI_SIZE);
                    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to resolve content locator for handle %#x, status=%#x", p_ctx, status));

                    p_context->session->cbListener = avcu_api_abr_wrapper_SessionCb;

                    wrapper_session_params.avcu_session = p_context->session->self_handle;
                    wrapper_session_params.cmd_region_size = p_context->session->regionSize;
                    wrapper_session_params.p_cmd_region = p_context->session->cmRegion;
                    wrapper_session_params.p_manifest_uri = url_of_asset;
                    wrapper_session_params.decryption_params = NULL;
                    wrapper_session_params.is_hd_constrained = false;
                    wrapper_session_params.p_cache_folder = NULL;
                    /* PDL_playback is not ABR DASH, safely initialize to default value as VOD */
                    wrapper_session_params.abr_asset_type = AVCU_API_ABR_ASSET_TYPE_VOD;

                    status = AVCU_ABR_WRAPPER_API_CreateSession(
                            &p_context->session->abr_wrapper_handle,
                            &wrapper_session_params);

                    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create the ABR session object"));

                    DIAG_LOG_MIL(gAvcuSegmentId, ("Created PDL playback context, url=%s", url_of_asset));

                    AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(p_context->session->abr_wrapper_handle, AVCU_ABRStatisticsNotify);
                    AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(p_context->session->abr_wrapper_handle, AVCU_ABRAssetInfoNotify);
                    AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRContentRetrievalErrorNotify);
                    AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRIndexErrorNotify);
                    AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodSyncStreamSelection);
                    if ((p_param_bag != NULL) && (p_param_bag->new_period_async_stream_select_func != NULL))
                    {
                        AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodAsyncStreamSelection);
                    }
                    if ((p_param_bag != NULL) && (p_param_bag->new_period_update_func != NULL))
                    {
                        AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodStreamUpdate);
                    }
                    if ((p_param_bag != NULL) && (p_param_bag->get_last_displayed_pts_func != NULL))
                    {
                        AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback(p_context->session->abr_wrapper_handle, AVCU_ABRGetLastDisplayedPts);
                    }
                }
                else
                {
                    status = AVCU_API_STATUS_FAILURE;
                    STAT_CHECK_ABORT_REPORT_ERR(status, ("Context client did not register support for PDL Playback=%#x, status=%#x", p_ctx, status));
                }
            } break;
        case AVCU_API_SESSION_TYPE_ABR_STREAMING:
            {
                AVCU_ABR_WRAPPER_API_DecryptionParams abr_wrapper_decryption_params;
                memset(&abr_wrapper_decryption_params, 0, sizeof(AVCU_ABR_WRAPPER_API_DecryptionParams));

                status = SYSTEMLOCATOR_GetStringProperty(p_context->session->asset_locator, SYSTEMLOCATOR_PROPID_S_URI, AVCU_IPC_MAX_URI_SIZE, url_of_asset);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get string property from system locator, status=%#x", status));

                if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(p_context->session->download_dir_locator, SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, download_directory)))
                {
                    DIAG_LOG_MIL(gAvcuSegmentId, ("Using CACHE folder %s for playback of asset %s",
                                download_directory, url_of_asset));
                    wrapper_session_params.p_cache_folder = (char *)download_directory;
                }
                else
                {
                    wrapper_session_params.p_cache_folder = NULL;
                }

                wrapper_session_params.avcu_session = p_context->session->self_handle;
                wrapper_session_params.cmd_region_size = p_context->session->regionSize;
                wrapper_session_params.p_cmd_region = p_context->session->cmRegion;
                wrapper_session_params.is_hd_constrained = false;
                wrapper_session_params.abr_asset_type = p_param_bag->abr_asset_type;


#ifndef FEATURE_DASH_WIDEVINE_DRM
                const char * asset_id = NULL;
                uint32_t asset_id_len = 0U;
                const char * token_id = NULL;
                uint32_t token_id_len = 0U;
                AVCU_CDM_API_SESSION_DECRYPTION_PARAMS sessionDecryptionParams;

                memset(&sessionDecryptionParams, 0, sizeof(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS));

                // EE-139 strip off asset id token id from URL before it is passed to ABR_WRAPPER
                // We will want to use these query strings to to create a decryptor (if they are present)
                // so we need to have them available.
                get_next_url_param((char *)url_of_asset, VGC_ASSET_ID, &asset_id, &asset_id_len);
                get_next_url_param((char *)url_of_asset, VGC_TOKEN_ID, &token_id, &token_id_len);
                if ((asset_id_len != 0U) && (token_id_len != 0U))
                {
                    // US13355 - Create a CDM decrypter instance with the asset ID and token ID that have been
                    // parsed from the asset URL.
                    status = AVCU_CDM_API_CreateDecrypterInstance(
                            AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle),
                            (uint8_t*)VGC_MEDIA_KEY_SYSTEM,
                            (uint8_t*)asset_id,
                            asset_id_len,
                            (uint8_t*)token_id,
                            token_id_len,
                            &p_context->decrypterHandle);

                    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create the decrypter instance"));

                    // Now that we have the decrypter we need to make a licence request so that we will
                    // be able to actually decrypt data.
                    status = AVCU_CDM_API_GenerateKey(
                            p_context->decrypterHandle,
                            AVCU_CDM_LICENSE_TYPE_DEFAULT,
                            NULL,
                            cdm_session_callback);
                    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request licence"));

                    DIAG_LOG_MIL(gAvcuSegmentId,
                            ("Created cdmDecrypterInstance(%p) for ABR streaming context with cdmInstanceHandle=0x%x",
                             p_context->session->abr_wrapper_handle,
                             AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle)));

                    status = AVCU_CDM_API_SessionGetDecryptionParams(p_context->decrypterHandle,
                                                                     &sessionDecryptionParams);

                    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CDM_API_SessionGetDecryptionParams() failed, status=0x%x", status));
                    COND_CHECK_ABORT_REPORT_ERR(sessionDecryptionParams.inPlaceSupported, ("inPlaceSupported == 0"));

                    DIAG_LOG_INFO(gAvcuSegmentId, ("sessionDecryptionParams.inPlaceSupported=%u", sessionDecryptionParams.inPlaceSupported));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("sessionDecryptionParams.blockSizeMin=%u", sessionDecryptionParams.blockSizeMin));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("sessionDecryptionParams.blockSizeMax=%u", sessionDecryptionParams.blockSizeMax));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("sessionDecryptionParams.blockSizeStep=%u", sessionDecryptionParams.blockSizeStep));
                    DIAG_LOG_INFO(gAvcuSegmentId, ("sessionDecryptionParams.blockAddressAlignment=%u", sessionDecryptionParams.blockAddressAlignment));

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
                    abr_wrapper_decryption_params.p_cmd_region = p_context->session->encryptedCmRegion;
                    abr_wrapper_decryption_params.cmd_region_size = p_context->session->encryptedRegionSize;
#else
#ifdef AVCU_METADATA_USE_V2
                    abr_wrapper_decryption_params.p_cmd_region = p_context->session->encryptedBuffer.data;
                    abr_wrapper_decryption_params.cmd_region_size = p_context->session->encryptedBuffer.size;
#endif
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */
                    abr_wrapper_decryption_params.block_size_min = sessionDecryptionParams.blockSizeMin;
                    abr_wrapper_decryption_params.block_size_max = sessionDecryptionParams.blockSizeMax;
                    abr_wrapper_decryption_params.block_size_step = sessionDecryptionParams.blockSizeStep;
                    abr_wrapper_decryption_params.block_address_alignment = sessionDecryptionParams.blockAddressAlignment;
                }
                // Now strip the strings from the URL
                parse_drm_query_strings_from_url((char *)url_of_asset, strlen((char *)url_of_asset) + 1U);

                p_context->session->cbListener = avcu_api_abr_wrapper_SessionCb;

                wrapper_session_params.p_manifest_uri = url_of_asset;
                wrapper_session_params.decryption_params = &abr_wrapper_decryption_params;

                status = AVCU_ABR_WRAPPER_API_CreateSession(
                        &p_context->session->abr_wrapper_handle,
                        &wrapper_session_params);

                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create the ABR session object"));

                // US13352 - Get CDM instance handle relating to session here.
                COND_CHECK_ABORT_REPORT_ERR(AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL != AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle),
                ("Illegal AVCU_CDM instance handle returned for AVCU session"));
                DIAG_LOG_MIL(gAvcuSegmentId,
                        ("Created ABR streaming context(%p), url=%s retrieved cdmInstanceHandle=0x%x",
                         p_context->session->abr_wrapper_handle,
                         url_of_asset,
                         AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle)));

                AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(p_context->session->abr_wrapper_handle, AVCU_ABRStatisticsNotify);
                AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(p_context->session->abr_wrapper_handle, AVCU_ABRAssetInfoNotify);
                AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRContentRetrievalErrorNotify);
                AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener(p_context->session->abr_wrapper_handle, AVCU_API_ABRIndexErrorNotify);
                AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodSyncStreamSelection);
                if ((p_param_bag != NULL) && (p_param_bag->new_period_async_stream_select_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodAsyncStreamSelection);
                }
                if ((p_param_bag != NULL) && (p_param_bag->new_period_update_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodStreamUpdate);
                }
                if ((p_param_bag != NULL) && (p_param_bag->get_last_displayed_pts_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback(p_context->session->abr_wrapper_handle, AVCU_ABRGetLastDisplayedPts);
                }
                else

                // US13356 - If there are DRM query strings on the URI we need to register a decrypt
                // handler with the ABR wrapper.  We also update the decrypter session with the
                // Device Instance of the CM device used for decryption.
                if ((asset_id_len != 0U) && (token_id_len != 0U))
                {
#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
                    status = AVCU_CDM_API_UpdateDecrypterDeviceInstance(p_context->decrypterHandle,
                                                                        p_context->session->encryptedDeviceInstance);
                    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CDM_API_UpdateDecrypterDeviceInstance() failed, status=0x%x", status));
                    status = AVCU_API_STATUS_OK;
#endif
                    AVCU_ABR_WRAPPER_API_RegisterDecryptHandler(p_context->session->abr_wrapper_handle, AVCU_ABRAssetDecryptHandler);
                }
#else /* #ifdef FEATURE_DASH_WIDEVINE_DRM */
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
                abr_wrapper_decryption_params.p_cmd_region = p_context->session->encryptedCmRegion;
                abr_wrapper_decryption_params.cmd_region_size = p_context->session->encryptedRegionSize;
#else
#ifdef AVCU_METADATA_USE_V2
                abr_wrapper_decryption_params.p_cmd_region = p_context->session->encryptedBuffer.data;
                abr_wrapper_decryption_params.cmd_region_size = p_context->session->encryptedBuffer.size;
#endif
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */
                p_context->session->cbListener = avcu_api_abr_wrapper_SessionCb;

                wrapper_session_params.p_manifest_uri = url_of_asset;
                wrapper_session_params.decryption_params = NULL;
                wrapper_session_params.initial_position = p_ctx->initial_position;

                // ABR-C skips the iframe enumeration if interval is set to 0.
                wrapper_session_params.preferred_tnl_seek_interval_in_ms = 0;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
                //Thumbnail scrubbing is required for full screen view VOD/Restart session.
                if ( p_context->session->is_thumbnail_scrubbing_active ){
                    wrapper_session_params.preferred_tnl_seek_interval_in_ms = p_context->session->preferredTNLSeekIntervalInMs;
                }
#endif
                wrapper_session_params.video_selection_cap.video_h_res = p_context->session->video_selection_cap.video_h_res;
                wrapper_session_params.video_selection_cap.video_v_res = p_context->session->video_selection_cap.video_v_res;
                wrapper_session_params.video_selection_cap.bitrate_cap = p_context->session->video_selection_cap.bitrate_cap;

                status = AVCU_ABR_WRAPPER_API_CreateSession(
                        &p_context->session->abr_wrapper_handle,
                        &wrapper_session_params);

                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create the ABR session object"));

                // US13352 - Get CDM instance handle relating to session here.
                COND_CHECK_ABORT_REPORT_ERR(AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL != AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle),
                ("Illegal AVCU_CDM instance handle returned for AVCU session"));
                DIAG_LOG_MIL(gAvcuSegmentId,
                        ("Created ABR streaming context(%p), url=%s retrieved cdmInstanceHandle=0x%x",
                         p_context->session->abr_wrapper_handle,
                         url_of_asset,
                         AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_context->session->self_handle)));
                AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(p_context->session->abr_wrapper_handle, AVCU_ABRStatisticsNotify);
                AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(p_context->session->abr_wrapper_handle, AVCU_ABRAssetInfoNotify);
                AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx(p_context->session->abr_wrapper_handle, AVCU_API_ABRContentRetrievalErrorNotifyEx);
                AVCU_ABR_WRAPPER_API_RegisterIndexErrorListenerEx(p_context->session->abr_wrapper_handle, AVCU_API_ABRIndexErrorNotifyEx);
                AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodSyncStreamSelection);
                AVCU_ABR_WRAPPER_API_RegisterPlaybackProgressMetadataNotify(p_context->session->abr_wrapper_handle, AVCU_ABRPlaybackProgressMetadataNotify);
                if ((p_param_bag != NULL) && (p_param_bag->new_period_async_stream_select_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodAsyncStreamSelection);
                }
                if ((p_param_bag != NULL) && (p_param_bag->new_period_update_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback(p_context->session->abr_wrapper_handle, AVCU_ABRNewPeriodStreamUpdate);
                }
                if ((p_param_bag != NULL) && (p_param_bag->get_last_displayed_pts_func != NULL))
                {
                    AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback(p_context->session->abr_wrapper_handle, AVCU_ABRGetLastDisplayedPts);
                }

                AVCU_ABR_WRAPPER_API_RegisterLicenseHandler(p_context->session->abr_wrapper_handle, AVCU_ABRAssetAcquireLicense);

                AVCU_ABR_WRAPPER_API_RegisterKeyDownloadHandler(p_context->session->abr_wrapper_handle, AVCU_ABRAssetDownloadClearkeyKey);

                if (p_context->session->download_dir_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE)
                {
                    /* For offline playback, register disk failure listener */
                    AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener(p_context->session->abr_wrapper_handle, AVCU_ABRDiskFailureNotify);
                }
#endif // #ifdef FEATURE_DASH_WIDEVINE_DRM
                if(p_context->session->download_dir_locator == SYSTEMLOCATOR_ILLEGAL_HANDLE)
                {
                    tmp_stat = AVCU_SERVER_COMMON_RestoreStoredAbrSession(p_context->session->abr_wrapper_handle);
                    if(tmp_stat != AVCU_API_STATUS_OK)
                    {
                        DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to restore the stored ABR session, status:0x%X", tmp_stat));
                    }
                }
                // For TNL module. where else to reset?
                pos_for_tnl = 0;

            }
            break;
        default:
            break;
    }

    EXCEPTION_HANDLER;

    if (NULL != p_context->pdl_playback_user_data)
    {
        p_context->session->ctx->pdl_playback_stop_func(p_context->pdl_playback_user_data);
        p_context->pdl_playback_user_data = NULL;
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (p_context->decrypterHandle != 0)
        {
            (void) AVCU_CDM_API_MediaKeyClose(p_context->decrypterHandle);

            (void) AVCU_CDM_API_MediaKeyRemove(p_context->decrypterHandle, NULL, NULL);
        }
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_StallContext(AVCU_API_CONTEXT_HANDLE handle, uint8_t enable)
{
    AVCU_CONTEXT                    *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT         *p_horizontal_context = NULL;
    AVCU_FRAME_INJECTION_CONTEXT    *p_frame_injection_context = NULL;
    AVCU_DOWNLOAD_CONTEXT           *p_download_context = NULL;
    AVCU_BOOL                       stall_enabled = AVCU_BOOL_FALSE;
    SYSTEM_STATUS                   status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_StallContext");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    if(enable == 0U)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Unstalling context[%#x] requsted", handle));
        stall_enabled = AVCU_BOOL_FALSE;
    }
    else
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Stalling context[%#x] requsted", handle));
        stall_enabled = AVCU_BOOL_TRUE;
    }

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        p_horizontal_context = &p_ctx->ctx.horizontalContext;

        if (stall_enabled)
        {
            /* validate stalling is legal */
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((DOES_SERVER_CAN_BE_STALLED(p_horizontal_context->server_caps)), status, AVCU_API_STATUS_NOT_SUPPORTED, ("Stalling is not supported, status=%#x", status));
        }

#ifdef USE_NDS_HTTP
        /* http_ctx_hanlde exists in p_horizontal_context only if USE_NDS_HTTP defined */
        status = AVCU_HTTP_StallContext(p_horizontal_context->main_container.http_ctx_hanlde, stall_enabled);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to stall main context"));
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

        if (IS_SUBTITLE_CONTAINER_EXISTS(p_horizontal_context))
        {
                status = AVCU_HTTP_StallContext(p_horizontal_context->subt_container.http_ctx_hanlde, stall_enabled);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to stall subtitile context"));
        }
#endif
#endif /* USE_NDS_HTTP */

        p_ctx->is_stalled = stall_enabled;

        break;

    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        p_frame_injection_context = &p_ctx->ctx.frameInjectionContext;

        p_ctx->is_stalled = stall_enabled;
        if (NULL != p_frame_injection_context->session->abr_wrapper_handle)
        {
            status = AVCU_ABR_WRAPPER_API_Stall(p_frame_injection_context->session->abr_wrapper_handle,
                    stall_enabled);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_ABR_WRAPPER_API_StallContext(session_handle=0x%p, enables=%d)=0x%08X FAILED",
                        p_frame_injection_context->session,
                        stall_enabled,
                        status));
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Nothing to do for Frame Injection stall_enabled=%d", stall_enabled));
        }
        break;

    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        p_download_context = &p_ctx->ctx.downloadContext;

        p_ctx->is_stalled = stall_enabled;
        if (NULL != p_download_context->session->abr_wrapper_handle)
        {
            status = AVCU_ABR_WRAPPER_API_Stall(p_download_context->session->abr_wrapper_handle,
                    stall_enabled);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_ABR_WRAPPER_API_StallContext(session_handle=0x%p, enables=%d)=0x%08X FAILED",
                        p_download_context->session,
                        stall_enabled,
                        status));
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Nothing to do for Download stall_enabled=%d", stall_enabled));
        }
        break;
    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }


    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_API_HaltContext(AVCU_API_CONTEXT_HANDLE handle, uint8_t enable)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT *p_context = NULL;
    AVCU_BOOL                halt_enabled = AVCU_BOOL_FALSE;
    SYSTEM_STATUS            status = AVCU_API_STATUS_OK;
    AVCU_DOWNLOAD_CONTEXT           *p_download_context = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_HaltContext");

    /* This is to remove the compiler warning for unused varibales */
    halt_enabled = halt_enabled;

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:

        p_context = &p_ctx->ctx.horizontalContext;

    if(enable == 0U)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("UnHalting context[%#x] requsted", handle));
        halt_enabled = AVCU_BOOL_FALSE;
    }
    else
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Halting context[%#x] requsted", handle));

        /* validate stalling is legal */
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((DOES_SERVER_CAN_BE_STALLED(p_context->server_caps)), status, AVCU_API_STATUS_NOT_SUPPORTED, ("Stalling is not supported, status=%#x", status));
        halt_enabled = AVCU_BOOL_TRUE;
    }

#ifdef USE_NDS_HTTP
    /* http_ctx_hanlde exists in p_context only if USE_NDS_HTTP defined */
        status = AVCU_HTTP_HaltContext(p_context->main_container.http_ctx_hanlde, halt_enabled);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to halt main context"));
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    if (IS_SUBTITLE_CONTAINER_EXISTS(p_context))
    {
            status = AVCU_HTTP_HaltContext(p_context->subt_container.http_ctx_hanlde, halt_enabled);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to halt subtitile context"));
    }
#endif
#endif /* USE_NDS_HTTP */

        break;

    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        DIAG_LOG_INFO(gAvcuSegmentId, ("Nothing to do for Frame Injection"));
        break;

    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        DIAG_LOG_INFO(gAvcuSegmentId, ("Nothing to do for Download"));
        break;

    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_API_DestroyContext(AVCU_API_CONTEXT_HANDLE handle)
{
    AVCU_CONTEXT                    *p_ctx = NULL;
    SYSTEM_STATUS                   status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_OK;
    AVCU_BOOL     create_mutex_locked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_DestroyContext");

    // Take mutex for session create / destroy
    status = AVCU_COMMON_MutexLock(&f_api_create_destroy_mutex);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session create / destroy mutex, status=%#x", status));
    create_mutex_locked = AVCU_BOOL_TRUE;

    DIAG_LOG_MIL(gAvcuSegmentId, ("Destroying context %#x", handle));
    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_DestroyHorizontalContext(&p_ctx->ctx.horizontalContext);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_DestroyFrameInjectionContext(&p_ctx->ctx.frameInjectionContext);
        break;
    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        status = AVCU_DestroyDownloadContext(&p_ctx->ctx.downloadContext);
        break;
    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    AVCU_MEM_free(p_ctx->source_url);

    tmp_stat = release_context_handle(handle);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* keep first status raised */
        status = tmp_stat;
    }
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to destroy AVCU context, handle=%#x, status=%#x", handle, status));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (AVCU_BOOL_TRUE == create_mutex_locked)
    {
        (void)AVCU_COMMON_MutexUnlock(&f_api_create_destroy_mutex);
    }

    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS AVCU_DestroyHorizontalContext(AVCU_HORIZONTAL_CONTEXT *p_context)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS   tmp_stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_DestroyHorizontalContext");

    status = AVCU_ContainerDestroyContext(&p_context->main_container);
    STAT_CHECK_REPORT_WRN(status, ("failed to destroy main context, continue cleanup"));
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    if (IS_SUBTITLE_CONTAINER_EXISTS(p_context))
    {
        tmp_stat = AVCU_ContainerDestroyContext(&p_context->subt_container);
        STAT_CHECK_REPORT_WRN(status, ("failed to destroy subtitle context, continue cleanup"));
    }
#endif
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* keep first status raised */
        status = tmp_stat;
    }

    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_DestroyDownloadContext (AVCU_DOWNLOAD_CONTEXT *p_context)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_DestroyDownloadContext");

    if ( AVCU_API_SESSION_TYPE_DOWNLOAD == p_context->session->type )
    {
        status = AVCU_ABR_WRAPPER_API_DestroySession(p_context->session->abr_wrapper_handle);
        STAT_CHECK_REPORT_WRN(status, ("AVCU_ABR_WRAPPER_DestroySession() FAILED"));
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_context->session->type));
    }

    if (p_context->decrypterHandle != 0)
    {

        if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_API_MediaKeyClose(p_context->decrypterHandle)))
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_CDM_API_MediaKeyClose() failed"));

            status = AVCU_API_STATUS_FAILURE;
        }

        if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_API_MediaKeyRemove(p_context->decrypterHandle, NULL, NULL)))
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_CDM_API_MediaKeyRemove() failed"));

            status = AVCU_API_STATUS_FAILURE;
        }
    }

    /* Clear context/session references */
    p_context->session->ctx = NULL;
    p_context->session = NULL;

    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS AVCU_DestroyFrameInjectionContext(AVCU_FRAME_INJECTION_CONTEXT *p_context)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS   internal_status;

    DIAG_DECLARE_FUNCTION("AVCU_DestroyFrameInjectionContext");

    if( (NULL != p_context) && (NULL != p_context->session) )
    {
        if (NULL != p_context->pdl_playback_user_data)
        {
            if (NULL != p_context->session->ctx->pdl_playback_stop_func)
            {
                p_context->session->ctx->pdl_playback_stop_func(p_context->pdl_playback_user_data);
                p_context->pdl_playback_user_data = NULL;
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Context client did not register support for PDL Playback=%#x, status=%#x", p_context, AVCU_API_STATUS_FAILURE));
            }
        }

        switch (p_context->session->type)
        {
            case AVCU_API_SESSION_TYPE_MSE_STREAMING:
                if (p_context->session->isSecure == TRUE)
                {
                    p_context->session->exit_playback= AVCU_BOOL_TRUE;
                    AVCU_RemoveAllSecureRegionHandleInCache(p_context->session);
                    AVCU_CloseSecureContiguousMemoryDevices(p_context->session);

                    /* clean up the resources created from CDM for this context */
                    AVCU_CDM_API_CleanUpCDMLeftOver();

                    AVCU_COMMON_MutexDestroy(&f_api_secure_handle_mutex);
                }
                break;

            case AVCU_API_SESSION_TYPE_ABR_STREAMING:
                {

                    p_context->session->exit_playback= AVCU_BOOL_TRUE;
                    // For TNL module. where else to reset?
                    pos_for_tnl = 0;

                    if(p_context->session->download_dir_locator == SYSTEMLOCATOR_ILLEGAL_HANDLE)
                    {
                        /* Store the ABR session before destroying it for later use */
                        internal_status = AVCU_SERVER_COMMON_StoreAbrSession(p_context->session->abr_wrapper_handle);
                        if(!SYSTEM_STATUS_IS_OK(internal_status))
                        {
                            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to store the ABR session info"));

                            status = AVCU_API_STATUS_FAILURE;
                        }
                    }

                    /* Set the stream status - AVCU_API_STREAM_STATUS_DESTROYING */
                    p_context->session->stream_status = AVCU_API_STREAM_STATUS_DESTROYING;
                    internal_status = AVCU_ABR_WRAPPER_API_DestroySession(p_context->session->abr_wrapper_handle);
                    if(!SYSTEM_STATUS_IS_OK(internal_status))
                    {
                        DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_ABR_WRAPPER_API_DestroySession() failed"));

                        status = AVCU_API_STATUS_FAILURE;
                    }
#ifdef FEATURE_DASH_WIDEVINE_DRM
                    g_wv_license_key_set = AVCU_BOOL_FALSE;
#endif
                    if (p_context->decrypterHandle != 0)
                    {

                        internal_status = AVCU_CDM_API_MediaKeyClose(p_context->decrypterHandle);
                        if(!SYSTEM_STATUS_IS_OK(internal_status))
                        {
                            DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_CDM_API_MediaKeyRemove() failed"));

                            status = AVCU_API_STATUS_FAILURE;
                        }

                        internal_status = AVCU_CDM_API_MediaKeyRemove(p_context->decrypterHandle, NULL, NULL);
                        if(!SYSTEM_STATUS_IS_OK(internal_status))
                        {
                            DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_CDM_API_MediaKeyRemove() failed"));

                            status = AVCU_API_STATUS_FAILURE;
                        }
                    }

                    if (p_context->session->isSecure == TRUE)
                    {
                        AVCU_RemoveAllSecureRegionHandleInCache(p_context->session);
                        AVCU_CloseSecureContiguousMemoryDevices(p_context->session);

                        /* clean up the resources created from CDM for this context */
                        AVCU_CDM_API_CleanUpCDMLeftOver();

                        AVCU_COMMON_MutexDestroy(&f_api_secure_handle_mutex);
                    }
                }
                break;
            case AVCU_API_SESSION_TYPE_PDL_PLAYBACK:
                status = AVCU_ABR_WRAPPER_API_DestroySession(p_context->session->abr_wrapper_handle);
                STAT_CHECK_REPORT_WRN(status, ("AVCU_ABR_WRAPPER_DestroySession() FAILED"));
                break;
            default:
                break;
        }

        /* Clear context/session references */
        p_context->session->abr_wrapper_handle = NULL;
        p_context->session->ctx = NULL;
        p_context->session = NULL;
        p_context->pdl_playback_user_data = NULL;

    }
    else
    {
         DIAG_LOG_ERROR(gAvcuSegmentId, ("p_context or  p_context->session is null"));
         status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

static void avcu_api_abr_wrapper_SessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    SYSTEM_STATUS status;
    AVCU_SESSION *p_session;

    DIAG_DECLARE_FUNCTION("avcu_api_abr_wrapper_SessionCb");

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));
    AVCU_ABR_WRAPPER_API_SessionCb(p_session->abr_wrapper_handle, event);

    EXCEPTION_HANDLER;
}
/*===========================================================================*/


/**
 * @brief Creates a Shared Memory region and mmaps it.
 *
 * @param[in] name The name to assign to the shared memory region.
 * @param[in] size The size of the shared memory region in bytes.
 * @param[out] fd Will be set to the file descriptor of the shared memory region.
 * @param[out] region Will point to the mapped area.
 *
 * @retval #AVCU_API_STATUS_OK if successful
 *         #AVCU_API_STATUS_OS_ERROR on error
 */
static SYSTEM_STATUS AVCU_CreateAndMMapSharedMemoryDevice(const char * name,
                                                          const off_t size,
                                                          int * fd,
                                                          void ** mmapped_region)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CreateSharedMemoryDevice");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    *fd = shm_open(name, O_RDWR | O_CREAT, S_IRWXU | S_IRWXG);

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((*fd != -1), status, AVCU_API_STATUS_OS_FAILURE, ("failed to open shm device %s", name));

    /* Set size of the shared memory file and map it into memory */
    int rv = ftruncate(*fd, size);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv != -1), status, AVCU_API_STATUS_OS_FAILURE, ("failed to truncate size to %d", size));
    *mmapped_region = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((*mmapped_region != MAP_FAILED), status, AVCU_API_STATUS_OS_FAILURE, ("mmap failed"));

    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}


static SYSTEM_STATUS AVCU_AddSecureRegionHandleToCache(AVCU_SESSION *p_session, AVCU_SecureSampleCMRegion *sampleRegionInfo)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t iloop = 0;

    DIAG_DECLARE_FUNCTION("AVCU_AddSecureRegionHandleToCache");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = AVCU_COMMON_MutexLock(&f_api_secure_handle_mutex);

    if (p_session != NULL && sampleRegionInfo != NULL)
    {
        for(iloop=0; iloop < MAX_SECURE_REGION_HANDLE; iloop++){
            if(p_session->secureRegionHandles[iloop].occupied == FALSE){
                break;
            }
        }

        if(iloop < MAX_SECURE_REGION_HANDLE) {
            p_session->secureRegionHandles[iloop].sampleRegionInfo = sampleRegionInfo;
            p_session->secureRegionHandles[iloop].occupied = TRUE;
            DIAG_LOG_MIL(gAvcuSegmentId, ("index = %d", iloop));
        } else {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Handle cache is full!!!! %d", iloop));
        }
    }
    else
    {
        status = AVCU_API_STATUS_FAILURE;
    }
    status = AVCU_COMMON_MutexUnlock(&f_api_secure_handle_mutex);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

static SYSTEM_STATUS AVCU_RemoveSecureRegionHandleFromCache(AVCU_SESSION *p_session, AVCU_SecureSampleCMRegion *sampleRegionInfo, AVCU_BOOL bDestroyRegion)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t iloop;

    DIAG_DECLARE_FUNCTION("AVCU_RemoveSecureRegionHandleFromCache");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = AVCU_COMMON_MutexLock(&f_api_secure_handle_mutex);

    if (p_session != NULL && sampleRegionInfo != NULL)
    {
        for(iloop=0; iloop < MAX_SECURE_REGION_HANDLE; iloop++){
            if(p_session->secureRegionHandles[iloop].sampleRegionInfo == sampleRegionInfo){
                if(bDestroyRegion == AVCU_BOOL_TRUE)
                {
                    AVCU_API_DeleteSecureSampleBufferRegion(p_session->secureRegionHandles[iloop].sampleRegionInfo, p_session->exit_playback);
                }
                else
                {
                    AVCU_MEM_free((void *) sampleRegionInfo);
                    sampleRegionInfo = NULL;
                }
                DIAG_LOG_MIL(gAvcuSegmentId, ("index = %d", iloop));
                p_session->secureRegionHandles[iloop].sampleRegionInfo = NULL;
                p_session->secureRegionHandles[iloop].occupied = FALSE;
                break;
            }
        }
    }
    else
    {
        status = AVCU_API_STATUS_FAILURE;
    }

    status = AVCU_COMMON_MutexUnlock(&f_api_secure_handle_mutex);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

static SYSTEM_STATUS AVCU_RemoveAllSecureRegionHandleInCache(AVCU_SESSION *p_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t iloop;

    DIAG_DECLARE_FUNCTION("AVCU_RemoveAllSecureRegionHandleInCache");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_RemoveAllSecureRegionHandleInCache"));

    status = AVCU_COMMON_MutexLock(&f_api_secure_handle_mutex);

    if (p_session != NULL )
    {
        for(iloop=0; iloop < MAX_SECURE_REGION_HANDLE; iloop++){
            if(p_session->secureRegionHandles[iloop].occupied == TRUE){
                AVCU_API_DeleteSecureSampleBufferRegion(p_session->secureRegionHandles[iloop].sampleRegionInfo, p_session->exit_playback);
                p_session->secureRegionHandles[iloop].sampleRegionInfo = NULL;
                p_session->secureRegionHandles[iloop].occupied = FALSE;
            }
        }
    }
    else
    {
        status = AVCU_API_STATUS_FAILURE;
    }

    status = AVCU_COMMON_MutexUnlock(&f_api_secure_handle_mutex);

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/* utility api needed to loop the region id for audio/video/subtitle and cm mapper devices */
static uint32_t  AVCU_GetNextIndex ( uint32_t index, uint32_t max_index )
{
    /* increment to next index and reset if it reach the maximum limit */
    if (++index >= max_index )
        index = 0;

    return index;
}

static AVCU_SecureSampleCMRegion* AVCU_CreateSecureSampleBufferRegion(AVCU_SESSION *p_session,
                                                            uint32_t stream_type,
                                                            uint32_t sample_size)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t devInstance;
    uint32_t nextRegionId;
    DeviceInstance cmmapper_device_instance;
    int rv;
    AVCU_SecureSampleCMRegion *sampleRegionInfo = NULL;
    AVCU_BOOL bMutexUnlocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_CreateSecureSampleBufferRegion");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (p_session == NULL)
        return sampleRegionInfo;

    if (p_session->exit_playback == AVCU_BOOL_TRUE )
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Stop processing the buffer exit_playback  = %d stream_type = %d",
            p_session->exit_playback, stream_type));
        return sampleRegionInfo;
    }

    if((sampleRegionInfo = (AVCU_SecureSampleCMRegion *) AVCU_MEM_malloc(sizeof(AVCU_SecureSampleCMRegion))) == NULL)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("sampleRegionInfo Allocation Failed"));
        return sampleRegionInfo;
    }
    else
    {
        /* Initialize the frame injustion memory buffer info */
        memset(sampleRegionInfo, 0U, (sizeof(AVCU_SecureSampleCMRegion)));
        sampleRegionInfo->mapperFD = AVCU_INVALID_ID;
        sampleRegionInfo->opaque_handle = MAP_FAILED;
    }

    /* assign sample size */
    sampleRegionInfo->length = sample_size;
    sampleRegionInfo->region_offset = 0;

    if (stream_type == AVCU_API_STREAM_TYPE_VIDEO )
    {
        sampleRegionInfo->securecmfd = p_session->secureCmVideofd;
        devInstance = p_session->secureCmVideoDevIns;
        nextRegionId = p_session->secureCmVideoRegionId;
    }
    else if (stream_type == AVCU_API_STREAM_TYPE_AUDIO )
    {
        sampleRegionInfo->securecmfd = p_session->secureCmAudiofd;
        devInstance = p_session->secureCmAudioDevIns;
        nextRegionId = p_session->secureCmAudioRegionId;
    }
    else if (stream_type == AVCU_API_STREAM_TYPE_SUBTITLE )
    {
        sampleRegionInfo->securecmfd = AVCU_INVALID_ID;
        sampleRegionInfo->opaque_handle = malloc(sample_size);
        AVCU_AddSecureRegionHandleToCache(p_session, sampleRegionInfo);
        return sampleRegionInfo;
    }

    /* Create memory region */
    do{
        sampleRegionInfo->regionID = nextRegionId;
        rv = AVCU_CDI_CONTIGUOUS_MEMORY_CREATE_REGION(
                       sampleRegionInfo->securecmfd, sampleRegionInfo->regionID, sampleRegionInfo->region_offset, sample_size);
        DIAG_LOG_INFO(gAvcuSegmentId, ("region ID = %d type = %d, sample size = %d  status = %d\n",
		sampleRegionInfo->regionID, stream_type, sample_size, rv));

        if(rv < 0 )
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("reg ID = %d typ = %d, size = %d reg stat = %d\n",
                    sampleRegionInfo->regionID, stream_type, sample_size, rv));

            if (bMutexUnlocked != AVCU_BOOL_TRUE)
            {
                AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
                bMutexUnlocked = AVCU_BOOL_TRUE;
            }

            usleep(100000);

            if (p_session->exit_playback == AVCU_BOOL_TRUE )
            {
                status =  AVCU_API_STATUS_OS_FAILURE;
                GOTO_EXEPTION_HANDLER;
            }

        }
        else
        {
            if (stream_type == AVCU_API_STREAM_TYPE_VIDEO )
            {
            	p_session->secureCmVideoRegionId = AVCU_GetNextIndex(p_session->secureCmVideoRegionId, p_session->secureCmVideoRegionMax);
            }
            else if (stream_type == AVCU_API_STREAM_TYPE_AUDIO )
            {
            	p_session->secureCmAudioRegionId = AVCU_GetNextIndex(p_session->secureCmAudioRegionId, p_session->secureCmAudioRegionMax);
            }

        }

    }while (rv < 0 );

    if (bMutexUnlocked == AVCU_BOOL_TRUE)
    {
        AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
        bMutexUnlocked = AVCU_BOOL_FALSE;
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("Created region.regionID = %u, region.length = %u", sampleRegionInfo->regionID, sample_size));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_CREATE_REGION failed"));
    DIAG_LOG_INFO(gAvcuSegmentId, ("CREATED Region ID [%d] & length [%d]", sampleRegionInfo->regionID, sample_size));

    sampleRegionInfo->mapperFD = open(AVCU_CM_MAPPER_DEVICE_NAME, O_RDWR);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((sampleRegionInfo->mapperFD >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("cmmapper open failed"));
    DIAG_LOG_INFO(gAvcuSegmentId, ("CM mapper device successfully opened = %d\n", sampleRegionInfo->mapperFD));

    /* configure cmmapper */
    rv = AVCU_CDI_CM_MAPPER_CONFIGURE(sampleRegionInfo->mapperFD, devInstance, sample_size,
                    CM_MAPPER_TYPE_CACHED, sampleRegionInfo->regionID);
    DIAG_LOG_INFO(gAvcuSegmentId, ("CM mapper configure status = %d\n", rv));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CM_MAPPER_CONFIGURE failed"));

    /* Get CM Mapper device instance */
    rv = AVCU_CDI_CM_MAPPER_GET_DEVICE_INSTANCE(sampleRegionInfo->mapperFD, &cmmapper_device_instance);
    DIAG_LOG_INFO(gAvcuSegmentId, ("CM Mapper device instance status = %d & cmmapper_device_instance = %d\n", rv, cmmapper_device_instance));

    /*
     * as cm mapper get region handle functionality is not supported yet, the blow code block is commented.
     * this can be reused if any project support this function instead of mmap
     *if (sampleRegionInfo->mapperFD != AVCU_INVALID_ID )
     *{
     *    uint64_t ui64_opaque_handle;
     *    rv = AVCU_CDI_CM_MAPPER_GET_REGION_HANDLE(sampleRegionInfo->mapperFD,
     *                &cmmapper_device_instance, sampleRegionInfo->regionID, &ui64_opaque_handle);
     *    sampleRegionInfo->opaque_handle = (void *)ui64_opaque_handle;
     *    DIAG_LOG_MIL(gAvcuSegmentId, ("CM Mapper region status = %d & mapper region = %p\n", rv, sampleRegionInfo->opaque_handle));
     *}
     *
     */

    sampleRegionInfo->opaque_handle = mmap(NULL, sample_size,
                    PROT_READ | PROT_WRITE, MAP_SHARED, sampleRegionInfo->mapperFD, sampleRegionInfo->region_offset);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((sampleRegionInfo->opaque_handle != MAP_FAILED), status, AVCU_API_STATUS_OS_FAILURE, ("MMAP failed"));
    DIAG_LOG_MIL(gAvcuSegmentId, ("mmap CM Mapper opaque_handle = %p\n", sampleRegionInfo->opaque_handle));

    if (status == AVCU_API_STATUS_OK )
    {
        AVCU_AddSecureRegionHandleToCache(p_session, sampleRegionInfo);
    }

    EXCEPTION_HANDLER;
    if ( status ==  AVCU_API_STATUS_OS_FAILURE )
    {
        /* need to add clean up in case of failure in any of the above steps */
        AVCU_API_DeleteSecureSampleBufferRegion(sampleRegionInfo, AVCU_BOOL_FALSE);
        sampleRegionInfo = NULL;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return sampleRegionInfo;
}

static SYSTEM_STATUS AVCU_API_DeleteSecureSampleBufferRegion (AVCU_SecureSampleCMRegion *sampleRegionInfo, AVCU_BOOL bExitPlayback )
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    int rv = 0;

    DIAG_DECLARE_FUNCTION("AVCU_API_DeleteSecureSampleBuffer");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (sampleRegionInfo == NULL)
        return AVCU_API_STATUS_FAILURE;

    /*
     * if the securecmfd is not valid and and opaque handle is valid,
     * then the given sample is for subtitle
     */
    if ( (sampleRegionInfo->securecmfd == AVCU_INVALID_ID) && (sampleRegionInfo->mapperFD == AVCU_INVALID_ID ))
    {
        if (sampleRegionInfo->opaque_handle != NULL)
        {
            free(sampleRegionInfo->opaque_handle);
            sampleRegionInfo->opaque_handle = NULL;
        }
    }
    else
    {
        /* close cm mapper device */
        if (sampleRegionInfo->opaque_handle != MAP_FAILED)
        {
            rv = munmap(sampleRegionInfo->opaque_handle, (size_t)sampleRegionInfo->length);
            DIAG_LOG_MIL(gAvcuSegmentId, ("munmap = %p = %d", sampleRegionInfo->opaque_handle, rv ));
        }

        if (sampleRegionInfo->mapperFD != AVCU_INVALID_ID)
        {
            close(sampleRegionInfo->mapperFD);
        }

        if (sampleRegionInfo->securecmfd != AVCU_INVALID_ID )
        {
            rv = AVCU_CDI_CONTIGUOUS_MEMORY_DESTROY_REGION(sampleRegionInfo->securecmfd, &sampleRegionInfo->regionID );
            DIAG_LOG_INFO(gAvcuSegmentId, ("Destroyed Region ID = %d & rv = %d", sampleRegionInfo->regionID, rv ));
        }
    }

    if ( sampleRegionInfo != NULL )
    {
        AVCU_MEM_free((void *)sampleRegionInfo);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

static SYSTEM_STATUS AVCU_OpenSecureContiguousMemoryDevices ( AVCU_SESSION *p_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_OpenSecureContiguousMemoryDevices");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

#ifdef FEATURE_DASH_WIDEVINE_DRM
    if (p_session != NULL)
    {
        char *secure_audo_cm_name,*secure_video_cm_name;

        status = AVCU_CONFIG_GetFrameInjectionSecureAudioCMSize(&p_session->secureCmAudioRegionSize);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CONFIG_GetFrameInjectionSecureAudioCMSize() failed, status=%x", status));

        status = AVCU_CONFIG_GetFrameInjectionSecureAudioCMDeviceName(&secure_audo_cm_name);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CONFIG_GetFrameInjectionSecureAudioCMDeviceName failed, status=%x", status));
        DIAG_LOG_MIL(gAvcuSegmentId,("CM config Audio, length:%d name:%s\n", p_session->secureCmAudioRegionSize, secure_audo_cm_name));

        status = AVCU_CONFIG_GetFrameInjectionSecureVideoCMSize(&p_session->secureCmVideoRegionSize);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CONFIG_GetFrameInjectionSecureVideoCMSize failed, status=%x", status));

        status = AVCU_CONFIG_GetFrameInjectionSecureVideoCMDeviceName(&secure_video_cm_name);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("v failed, status=%x", status));
        DIAG_LOG_MIL(gAvcuSegmentId,("CM config Video, length:%d name:%s\n", p_session->secureCmVideoRegionSize, secure_video_cm_name));

        status = AVCU_OpenAndMMapContiguousMemoryDevice(secure_video_cm_name,
                       &p_session->secureCmVideoRegionSize,CONTIGUOUS_MEMORY_AREA_VIDEO,
                       &p_session->secureCmVideofd, (void **) &p_session->secureCmVideoRegion,
                       &p_session->secureCmVideoDevIns, CONTIGUOUS_MEMORY_AREA_VIDEO,
                       &p_session->secureCmVideoRegionMax);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_OpenAndMMapContiguousMemoryDevice() for video failed, status=%x", status));
        DIAG_LOG_MIL(gAvcuSegmentId,("secureCmVideoRegion =0x%x & size = %d secureCmVideoDevIns = %d\n", p_session->secureCmVideoRegion, p_session->secureCmVideoRegionSize, p_session->secureCmVideoDevIns ));

        status = AVCU_OpenAndMMapContiguousMemoryDevice(secure_audo_cm_name,
                       &p_session->secureCmAudioRegionSize, CONTIGUOUS_MEMORY_AREA_AUDIO,
                       &p_session->secureCmAudiofd, (void **) &p_session->secureCmAudioRegion,
                       &p_session->secureCmAudioDevIns, CONTIGUOUS_MEMORY_AREA_AUDIO,
                       &p_session->secureCmAudioRegionMax);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_OpenAndMMapContiguousMemoryDevice() for audio failed, status=%x", status));
        DIAG_LOG_MIL(gAvcuSegmentId,("secureCmAudioRegion =0x%x & size = %d secureCmAudioDevIns %d\n", p_session->secureCmAudioRegion, p_session->secureCmAudioRegionSize, p_session->secureCmAudioDevIns ));
    }
#endif /* FEATURE_DASH_WIDEVINE_DRM*/

    EXCEPTION_HANDLER;
    /* On error, free allocated resources */
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if (p_session != NULL)
        {
            AVCU_CloseSecureContiguousMemoryDevices(p_session);
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;

}

static SYSTEM_STATUS AVCU_CloseSecureContiguousMemoryDevices (AVCU_SESSION *p_session )
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    int rv = 0;

    DIAG_DECLARE_FUNCTION("AVCU_CloseSecureContiguousMemoryDevices");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (p_session != NULL )
    {
        if (p_session->secureCmVideoRegion != MAP_FAILED)
        {
            rv = munmap(p_session->secureCmVideoRegion, p_session->secureCmVideoRegionSize);
            DIAG_LOG_MIL(gAvcuSegmentId, ("video region unmap return status = %d", rv ));
        }

        if (p_session->secureCmVideofd != AVCU_INVALID_ID)
        {
            rv = close(p_session->secureCmVideofd);
            DIAG_LOG_MIL(gAvcuSegmentId, ("Close video region fd"));
        }

        /* Close the audio & video CM devices */
        if (p_session->secureCmAudioRegion != MAP_FAILED)
        {
            rv = munmap(p_session->secureCmAudioRegion, p_session->secureCmAudioRegionSize);
            DIAG_LOG_MIL(gAvcuSegmentId, ("Audio region unmap return status = %d", rv ));
        }

        if (p_session->secureCmAudiofd != AVCU_INVALID_ID)
        {
            rv = close(p_session->secureCmAudiofd);
            DIAG_LOG_MIL(gAvcuSegmentId, ("Close audio region fd"));
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/**
 * @brief Opens a contiguous memory device and mmaps it.
 *
 * This function opens a contiguous memory device, creates a single region of 'size'
 * bytes and then mmaps the device.
 *
 * @param[in] name The name of the contiguous memory device to open.
 * @param[in] size The minimum size of the contiguous memory device in bytes.
 * @param[in] regionID The Region ID to assign to the contiguous memory device region.
 * @param[out] fd Will be set to the file descriptor of the contiguous memory device..
 * @param[out] region Will point to the mapped area.
 * @param[out] deviceInstance Will receive the Device Instance of the contiguous memory device.
 *
 * @retval #AVCU_API_STATUS_OK if successful
 *         #AVCU_API_STATUS_OS_ERROR on error
 */
static SYSTEM_STATUS AVCU_OpenAndMMapContiguousMemoryDevice(const char * name,
                                                            uint32_t *size,
                                                            const uint32_t regionID,
                                                            int * fd,
                                                            void ** mmapped_region,
                                                            uint32_t * deviceInstance,
                                                            uint8_t streamtype,
                                                            uint32_t *numRegionsMax)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint32_t versions;
    ContiguousMemoryCapsV1 capsV1;
    ContiguousMemoryCapsV2 capsV2;
    int rv;

    DIAG_DECLARE_FUNCTION("AVCU_CreateContiguousMemoryDevice");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    *fd = open(name, O_RDWR);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((*fd != -1), status, AVCU_API_STATUS_OS_FAILURE, ("failed to open cm device %s", name));

    /* Check capabilities */
    rv = AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS (*fd, &versions);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS failed"));
    DIAG_LOG_INFO(gAvcuSegmentId, ("CDI CM version=%d", versions));

    if(CONTIGUOUS_MEMORY_CAP_V1 == versions)
    {
        size_t buffer_size = (size_t)*size;
        rv = AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX(*fd, versions, (void *)&capsV1 );
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_GET_CAPS_EX failed"));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((capsV1.features & CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE not supported"));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((capsV1.features & CONTIGUOUS_MEMORY_FEATURE_CM_MAPPER_REGIONS), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_FEATURE_CM_MAPPER_REGIONS not supported"));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((capsV1.bufferSizeMax >= buffer_size), status, AVCU_API_STATUS_OS_FAILURE, ("CM too small (%d)", capsV1.bufferSizeMax));
        DIAG_LOG_INFO(gAvcuSegmentId, ("CDI CM capsV1.bufferSizeMax=%d", capsV1.bufferSizeMax));

        /* set CM buffer size */
        rv = ioctl(*fd, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, &buffer_size);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_SET_BUFFER_SIZE failed"));

        /* Create memory region */
        DIAG_LOG_MIL(gAvcuSegmentId, ("regionID = %u, length = %u", regionID, buffer_size));
        rv = AVCU_CDI_CONTIGUOUS_MEMORY_CREATE_REGION(*fd, regionID, 0, buffer_size);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_CREATE_REGION failed"));
    }
    else if (CONTIGUOUS_MEMORY_CAP_V2 == versions)
    {
        rv = AVCU_CDI_CONTIGUOUS_MEMORY_GET_CAPS_EX(*fd, versions, (void *)&capsV2 );
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_GET_CAPS_EX failed"));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((capsV2.features & CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE not supported"));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((capsV2.features & CONTIGUOUS_MEMORY_FEATURE_CM_MAPPER_REGIONS), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_FEATURE_CM_MAPPER_REGIONS not supported"));

        DIAG_LOG_MIL(gAvcuSegmentId, ("CDI CM capsV2.features=0x%x", capsV2.features));
        DIAG_LOG_MIL(gAvcuSegmentId, ("CDI CM capsV2.bufferSizeMax=%d", capsV2.bufferSizeMax));
        DIAG_LOG_MIL(gAvcuSegmentId, ("CDI CM capsV2.numRegionsMax=%d", capsV2.numRegionsMax));
        DIAG_LOG_MIL(gAvcuSegmentId, ("CDI CM capsV2.applicationUseTypes=%d", capsV2.applicationUseTypes));
        DIAG_LOG_MIL(gAvcuSegmentId, ("CDI CM capsV2.areaType=%d", capsV2.areaType));

        if(capsV2.features & CONTIGUOUS_MEMORY_FEATURE_APPLICATION_USE)
        {
              /*
               Use ioctl CONTIGUOUS_MEMORY_CONFIGURE when feature
               CONTIGUOUS_MEMORY_FEATURE_APPLICATION_USE  is supported on a contig mem device
              */

             DIAG_LOG_MIL(gAvcuSegmentId, ("CM area size =%d", *size));
             *numRegionsMax = capsV2.numRegionsMax;
             *size = capsV2.bufferSizeMax;

              rv = AVCU_CDI_CONTIGUOUS_MEMORY_CONFIGURE (*fd, 1, streamtype, capsV2.bufferSizeMax );
              DIAG_LOG_MIL(gAvcuSegmentId, ("CDI config memory area return value = %d", rv));
        }
        else
       {
            /*
              Use ioctl CONTIGUOUS_MEMORY_SET_BUFFER_SIZE when feature
              CONTIGUOUS_MEMORY_FEATURE_APPLICATION_USE  is not supported on a contig mem device
              Some contig memory devices dont support  feature CONTIGUOUS_MEMORY_FEATURE_APPLICATION_USE yet.
              Backward compatability support to set buffer size on those contig memory devices.
            */
            size_t buffer_size = (size_t)*size;
            /* set CM buffer size */
            rv = ioctl(*fd, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, &buffer_size);
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_SET_BUFFER_SIZE failed"));

            /* Create memory region */
            DIAG_LOG_MIL(gAvcuSegmentId, ("regionID = %u, length = %u", regionID, buffer_size));
            rv = AVCU_CDI_CONTIGUOUS_MEMORY_CREATE_REGION(*fd, regionID, 0, buffer_size);
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((rv >= 0), status, AVCU_API_STATUS_OS_FAILURE, ("CONTIGUOUS_MEMORY_CREATE_REGION failed"));
       }
    }

    /* Map CM Region */
    *mmapped_region = mmap(NULL, *size, PROT_READ | PROT_WRITE, MAP_SHARED, *fd, 0);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((*mmapped_region != MAP_FAILED), status, AVCU_API_STATUS_OS_FAILURE, ("mmap failed"));
    DIAG_LOG_MIL(gAvcuSegmentId, ("mmap CM region = %p\n", *mmapped_region ));

    /* Get device instance */
    rv = AVCU_CDI_CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE(*fd, deviceInstance);
    DIAG_LOG_MIL(gAvcuSegmentId, ("CDI Get device instance return value = %d & devIns = %d", rv, *deviceInstance));

    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE sourceType,
                                     AVCU_API_SESSION_CB_FUNC cbListener,
                                     uint32_t numStreams,
                                     AVCU_API_ES_STREAM_INFO *streamInfo,
                                     AVCU_API_SESSION_CREATION_INFO *sessionInfo)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_OK;
    AVCU_SESSION *p_session = NULL;
    uint32_t      cm_length;
    char         *cm_name;
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
    uint32_t      encrypted_cm_length;
    char         *encrypted_cm_name;
#endif
#if defined (AVCU_USES_AUX_BUFFER)
    uint32_t      aux_buf_length;
#endif
    AVCU_BOOL     mutex_created = AVCU_BOOL_FALSE;
    AVCU_BOOL     cond_created = AVCU_BOOL_FALSE;
    SYSTEMLOCATOR_Type locator_type;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    uint32_t      crypto_encrypted_cm_length;
    char         *crypto_encrypted_cm_name;
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
    char         *secure_audo_cm_name;
    char         *secure_video_cm_name;
#endif /* FEATURE_DASH_WIDEVINE_DRM */

    AVCU_BOOL     create_mutex_locked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_CreateSession");
    /* Validate parameters */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((sourceType > AVCU_API_SOURCE_TYPE_UNDEF) && (sourceType < AVCU_API_SOURCE_TYPE_LAST)), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL source, status=%#x", status));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((sessionInfo != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("sessionInfo==NULL"));

    // Take mutex for session create / destroy
    status = AVCU_COMMON_MutexLock(&f_api_create_destroy_mutex);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session create / destroy mutex, status=%#x", status));
    create_mutex_locked = AVCU_BOOL_TRUE;

    /* Allocate session handle */
    status = generate_session_handle(&sessionInfo->sessionHandle, &p_session);

    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to generate session handle for sourceType<%d>, status=%#x", sourceType, status));

    if (NULL == cbListener)
    {
        // Stash the URL locator as we will need it when the context is created.
        p_session->asset_locator = sessionInfo->url;

        p_session->download_dir_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
        if (sessionInfo->download_dir != SYSTEMLOCATOR_ILLEGAL_HANDLE)
        {
            // Stash the download directory locator as we will need it when the context is created.
            p_session->download_dir_locator = sessionInfo->download_dir;
        }

        /* For PDL of DASH content the locator is a VFILE locator. We need to translate that in a URI. */
        status = SYSTEMLOCATOR_GetType(sessionInfo->url, &locator_type);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get the type of system locator, status=%#x", status));

        if (SYSTEMLOCATOR_TYPE_VFILE == locator_type)
        {
            DIAG_LOG_MIL(gAvcuSegmentId, ("PDL session, sourceType=%d sessionInfo=%p", sourceType, sessionInfo));
            p_session->type = AVCU_API_SESSION_TYPE_PDL_PLAYBACK;
        }
        else
        {
            if ( AVCU_API_SOURCE_TYPE_DOWNLOAD == sourceType )
            {
                DIAG_LOG_MIL(gAvcuSegmentId, ("Download session:  sourceType=%d sessionInfo=%p", sourceType, sessionInfo));
                p_session->type = AVCU_API_SESSION_TYPE_DOWNLOAD;
            }
            else
            {
                DIAG_LOG_MIL(gAvcuSegmentId, ("ABR streaming, sourceType=%d sessionInfo=%p", sourceType, sessionInfo));
                p_session->type = AVCU_API_SESSION_TYPE_ABR_STREAMING;
            }
        }
    }
    else
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("sourceType=%d cbListener=%p numStreams=%d streamInfo=%p sessionInfo=%p", sourceType, cbListener, numStreams, streamInfo, sessionInfo));
        p_session->type = AVCU_API_SESSION_TYPE_MSE_STREAMING;
    }

    p_session->numStreams = numStreams;
    memcpy(&p_session->streamInfo, streamInfo, numStreams * sizeof(*(streamInfo)));

    sessionInfo->url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    /* Assign MSE URL */
    status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE, &sessionInfo->url);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create system locator, status=%#x", status));
    if ( AVCU_API_SESSION_TYPE_DOWNLOAD == p_session->type )
    {
        snprintf((char *)p_session->url, AVCU_MAX_SESSION_URL_LENGTH, "%s%d", AVCU_DOWNLOAD_URL_PREFIX, sessionInfo->sessionHandle);
    }
    else
    {
        snprintf((char *)p_session->url, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, "%s%d", FRAME_INJECTION_URL_PREFIX, sessionInfo->sessionHandle);
    }
    status = SYSTEMLOCATOR_SetStringProperty(sessionInfo->url, SYSTEMLOCATOR_PROPID_S_URI, p_session->url);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to set URL, status=%#x", status));

    status = AVCU_COMMON_MutexInit(&p_session->sessionMutex);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create session mutex, status=%#x", status));
    mutex_created = AVCU_BOOL_TRUE;

    status = AVCU_COMMON_CondInit(&p_session->sessionCond);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to create session cond, status=%#x", status));
    cond_created = AVCU_BOOL_TRUE;

    /* Save the session config */
    p_session->cbListener = cbListener;
    p_session->abr_wrapper_handle = NULL;
    p_session->send_seek_completed = AVCU_BOOL_FALSE;
    p_session->playready_error_status = AVCU_CDM_API_STATUS_OK;
    p_session->copy_protection_status = AVCU_API_HDCP_STATUS_ENGAGED;
    p_session->stream_status = AVCU_API_STREAM_STATUS_OK;
    p_session->sessionCb = NULL;
    p_session->first_ms_sample_delivery = AVCU_BOOL_FALSE;

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
    p_session->encryptedCmfd = AVCU_INVALID_ID;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    p_session->cryptoencryptedCmfd = AVCU_INVALID_ID;
#endif /* FEATURE_DASH_WIDEVINE_DRM */
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE or AVCU_DECRYPTION_USES_SHARED_MEMORY */

    /* Get config data - For download sessions we don't care about CM sizes as we will not be allocating
     * any CM device memory. */
    if ( AVCU_API_SESSION_TYPE_DOWNLOAD != p_session->type )
    {
        tmp_stat = AVCU_CONFIG_GetFrameInjectionCMSize(&cm_length);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            cm_length = AVCU_DEFAULT_CM_LENGTH;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read frame injection buffer length from config, using default length %d, stat=%#x", cm_length, tmp_stat));
        }
        AVCU_LockDiagnosticsMutex();
        g_avcu_diagnostics.sample_buffer_size = cm_length;
        AVCU_UnlockDiagnosticsMutex();

#if defined (AVCU_USES_AUX_BUFFER)
        tmp_stat = AVCU_CONFIG_GetFrameInjectionAuxBufSize(&aux_buf_length);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            aux_buf_length = AVCU_DEFAULT_AUX_BUFFER_LENGTH;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read Aux Buffer length from config, using default length %d, stat=%#x", aux_buf_length, tmp_stat));
        }
#endif
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
        tmp_stat = AVCU_CONFIG_GetEncryptedCMSize(&encrypted_cm_length);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            encrypted_cm_length = AVCU_DEFAULT_CM_LENGTH;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read CM length from config, using default length %d, stat=%#x", encrypted_cm_length, tmp_stat));
        }
        tmp_stat = AVCU_CONFIG_GetEncryptedCMDeviceName(&encrypted_cm_name);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            encrypted_cm_name = AVCU_DEFAULT_ENCRYPTED_CM_NAME;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read CM name from config, using default <%d>, stat=%#x", encrypted_cm_name, tmp_stat));
        }
        DIAG_LOG_INFO(gAvcuSegmentId,("CM config, length:%d name:%s \n", encrypted_cm_length, encrypted_cm_name));

#ifdef FEATURE_DASH_WIDEVINE_DRM
        tmp_stat = AVCU_CONFIG_GetCryptoEncryptedCMSize(&crypto_encrypted_cm_length);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            encrypted_cm_length = AVCU_DEFAULT_CM_LENGTH;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read CM length from config, using default length %d, stat=%#x", crypto_encrypted_cm_length, tmp_stat));
        }
        tmp_stat = AVCU_CONFIG_GetCryptoEncryptedCMDeviceName(&crypto_encrypted_cm_name);
        if (!SYSTEM_STATUS_IS_OK(tmp_stat))
        {
            encrypted_cm_name = AVCU_DEFAULT_ENCRYPTED_CM_NAME;
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read CM name from config, using default <%d>, stat=%#x", crypto_encrypted_cm_name, tmp_stat));
        }
        DIAG_LOG_INFO(gAvcuSegmentId,("CM config, length:%d name:%s\n", crypto_encrypted_cm_length, crypto_encrypted_cm_name));
#endif
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */

        if (NULL != cbListener)
        {
            p_session->asset_locator = sessionInfo->url;
        }

        /* Initialise session info */
        p_session->isSecure = sessionInfo->isSecure;
        sessionInfo->regionId = sessionInfo->sessionHandle;
        p_session->regionId   = sessionInfo->regionId;
        p_session->regionSize = cm_length;
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
        p_session->encryptedRegionSize = encrypted_cm_length;
#endif
#if defined (AVCU_USES_AUX_BUFFER)
        p_session->auxBufferSize = aux_buf_length;
#endif
        p_session->seekedRequestId = INVALID_REQUEST_ID;
        p_session->is_audio_invalidate_in_progress = AVCU_BOOL_FALSE;

        /*** Create buffer for Frame Injection ***/
        if (AVCU_API_SESSION_TYPE_MSE_STREAMING == p_session->type)
        { /* Used by browser, Netflix */
            status = AVCU_CreateAndMMapSharedMemoryDevice("/cmdevice",
                    ((off_t) p_session->regionSize
#if defined (AVCU_USES_AUX_BUFFER)
                    + p_session->auxBufferSize
#endif
                    ),
                    &p_session->cmfd,
                    (void **) &p_session->cmRegion);

            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CreateAndMapSharedMemoryDevice() failed, status=%x", status));
            memset(p_session->cmRegion, 0, p_session->regionSize);

#if defined (AVCU_USES_AUX_BUFFER)
            memset((p_session->cmRegion + p_session->regionSize),0,p_session->auxBufferSize);
            p_session->auxBufRegion = (p_session->cmRegion + p_session->regionSize);
#endif

            sessionInfo->deviceInstance = (uint32_t)p_session->cmRegion;
            p_session->deviceInstance = sessionInfo->deviceInstance;
        }
        else
        {
            /* allocate frame injection memory from heap */
            if ((p_session->cmRegion = (uint8_t *) AVCU_MEM_malloc(p_session->regionSize * sizeof(uint8_t))) == NULL) {
               DIAG_LOG_ERROR(gAvcuSegmentId, ("p_session->cmRegion Allocation Failed"));
               status = AVCU_API_STATUS_FAILURE;
               STAT_CHECK_ABORT_REPORT_ERR(status, ("p_session->cmRegion memory allocation failed, status=%x", status));
            } else {
               DIAG_LOG_MIL(gAvcuSegmentId, ("p_session->cmRegion Allocation successfull"));
               /* Initialize the frame injustion memory buffer info */
               memset(p_session->cmRegion, 0U, (p_session->regionSize * sizeof(uint8_t)));
            }

#if defined (AVCU_USES_AUX_BUFFER)
            memset((p_session->cmRegion + p_session->regionSize),0,p_session->auxBufferSize);
            p_session->auxBufRegion = (p_session->cmRegion + p_session->regionSize);
#endif
            sessionInfo->deviceInstance = p_session->deviceInstance;
            /* Create memory region */
        } /* AVCU_API_SESSION_TYPE_MSE_STREAMING == p_session->type */

        if ( p_session->isSecure != TRUE )
        {
            p_session->secureCmAudiofd = AVCU_INVALID_ID;
            p_session->secureCmVideofd = AVCU_INVALID_ID;

            if(p_session->type != AVCU_API_SESSION_TYPE_MSE_STREAMING)
            {
                /*** Create buffer for Decryption ***/
#ifdef AVCU_DECRYPTION_USES_SHARED_MEMORY
                status = AVCU_CreateAndMMapSharedMemoryDevice("/cmdeviceenc",
                        (off_t) p_session->encryptedRegionSize,
                        (void **) &p_session->encryptedCmfd,
                        &p_session->encryptedCmRegion);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CreateAndMapSharedMemoryDevice() failed, status=%x", status));
                memset(p_session->encryptedCmRegion, 0, p_session->encryptedRegionSize);

                sessionInfo->deviceInstanceEncryptedCm = (uint32_t)p_session->encryptedCmRegion;
                p_session->encryptedDeviceInstance = sessionInfo->deviceInstanceEncryptedCm;
#else
#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
                status = AVCU_OpenAndMMapContiguousMemoryDevice(encrypted_cm_name,
                        &p_session->encryptedRegionSize,
                        sessionInfo->regionId,
                        &p_session->encryptedCmfd,
                        (void **) &p_session->encryptedCmRegion,
                        &p_session->encryptedDeviceInstance,
                        AVCU_API_STREAM_TYPE_UNDEF, &p_session->secureCmVideoRegionMax);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_OpenAndMMapContiguousMemoryDevice() failed, status=%x", status));
                memset(p_session->encryptedCmRegion, 0, p_session->encryptedRegionSize);

                sessionInfo->deviceInstanceEncryptedCm = p_session->encryptedDeviceInstance;
#endif /* AVCU_DECRYPTION_USES_CM_DEVICE */
#endif /* AVCU_DECRYPTION_USES_SHARED_MEMORY */

#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
#ifdef FEATURE_DASH_WIDEVINE_DRM
                p_session->cryptoencryptedRegionSize = crypto_encrypted_cm_length;

                status = AVCU_OpenAndMMapContiguousMemoryDevice(crypto_encrypted_cm_name,
                        &p_session->cryptoencryptedRegionSize,
                        sessionInfo->regionId,
                        &p_session->cryptoencryptedCmfd,
                        (void **) &p_session->cryptoencryptedCmRegion,
                        &p_session->cryptoencryptedDeviceInstance,
                        AVCU_API_STREAM_TYPE_UNDEF, &p_session->secureCmVideoRegionMax);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_OpenAndMMapContiguousMemoryDevice() failed, status=%x", status));
                memset(p_session->cryptoencryptedCmRegion, 0, p_session->cryptoencryptedRegionSize);
#endif /* FEATURE_DASH_WIDEVINE_DRM */
#endif
            }
        }
        status = AVCU_Buffer_Init(p_session);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to initialise the buffers, status=%#x", status));

#if defined (AVCU_METADATA_USE_V2)
        if (p_session->isSecure != TRUE)
        {
            status = AVCU_Buffer_AllocDecryptBuffers(p_session);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to initialise the decrypt buffers, status=%#x", status));
        }
#endif

#ifdef ENABLE_THUMBNAIL_SCRUBBING
        //Thumbnail scrubbing is required for full screen view VOD/Restart session.
        if(sessionInfo->isThumbnailScrubbingActive)
        {
            p_session->preferredTNLSeekIntervalInMs = sessionInfo->thumbnailSeekInterval;
            p_session->is_thumbnail_scrubbing_active = sessionInfo->isThumbnailScrubbingActive;

            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("p_session->preferredTNLSeekIntervalInMs = %d", p_session->preferredTNLSeekIntervalInMs));

            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" AVCU session create: status = 0x%x, calling TNL_API_SetAVCUSessionAndStart()", status));
            status = TNL_API_SetAVCUSessionAndStart(sessionInfo->sessionHandle,             \
                                        (TNL_API_SessionCallback) AVCU_TNL_EventCallback,   \
                                        p_session->preferredTNLSeekIntervalInMs);
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("AVCU session create:TNL_API_SetAVCUSessionAndStart() returned status = 0x%x", status));
            status = AVCU_API_STATUS_OK;
        }
#endif
        p_session->video_selection_cap = sessionInfo->videoSelectionCap;
    }

    EXCEPTION_HANDLER;
    /* On error, free allocated resources */
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if (p_session != NULL)
        {
            if ( AVCU_API_SESSION_TYPE_DOWNLOAD != p_session->type )
            {
                if (AVCU_API_SESSION_TYPE_MSE_STREAMING == p_session->type)
                {
                    if (p_session->cmRegion != MAP_FAILED)
                    {
#if defined (AVCU_USES_AUX_BUFFER)
                        munmap(p_session->cmRegion, (p_session->regionSize + p_session->auxBufferSize));
#else
                        munmap(p_session->cmRegion, (p_session->regionSize));
#endif
                    }
                    if (p_session->cmfd != AVCU_INVALID_ID)
                    {
                        close(p_session->cmfd);
                    }
                }
                else
                {
                    if ( p_session->cmRegion != NULL )
                    {
                      /* deallocate the frame injuction buffer */
                      AVCU_MEM_free(p_session->cmRegion);
                      p_session->cmRegion = NULL;
                    }
                }
            }
            if (mutex_created)
            {
                tmp_stat = AVCU_COMMON_MutexDestroy(&(p_session->sessionMutex));
                STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to destroy sessionMutex, status=%#x", tmp_stat));
            }
            if (cond_created)
            {
                tmp_stat = AVCU_COMMON_CondDestroy(&(p_session->sessionCond));
                STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to destroy sessionCond, status=%#x", tmp_stat));
            }
        }
        if (sessionInfo->url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
        {
            tmp_stat = SYSTEMLOCATOR_Delete(sessionInfo->url);
            STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to free URI locator"));
        }

        tmp_stat = release_session(sessionInfo->sessionHandle);
        STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to release_session"));
    }

    if (AVCU_BOOL_TRUE == create_mutex_locked)
    {
        (void)AVCU_COMMON_MutexUnlock(&f_api_create_destroy_mutex);
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_DestroySession(uint32_t sessionHandle)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS tmp_stat;
    AVCU_SESSION *p_session = NULL;
    int           rv = 0;
    AVCU_BOOL     sessionLocked = AVCU_BOOL_FALSE;
    AVCU_BOOL     create_mutex_locked = AVCU_BOOL_FALSE;
    uint32_t indx = 0;
    DIAG_DECLARE_FUNCTION("AVCU_API_DestroySession");

    DIAG_LOG_MIL(gAvcuSegmentId, ("sessionHandle = 0x%x", sessionHandle));

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));

    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", sessionHandle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    /* Check context destroyed (or never created) */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(p_session->ctx == NULL, status, AVCU_API_STATUS_FAILURE, ("DestroySession called before DestroyContext"));

#ifdef ENABLE_THUMBNAIL_SCRUBBING
    //Thumbnail scrubbing is required for full screen view VOD/Restart session.
    if ( p_session->is_thumbnail_scrubbing_active )
    {
        TNL_API_ResetAVCUSessionAndStop(sessionHandle);
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" TNL_API_ResetAVCUSessionAndStop() Returned. TNL Threads stopped and destroyed."));
    }
#endif

    /* For DOWNLOAD session types we never allocated any CM devices so we don't want to be
     * trying to destroy regions etc. if they were never created. */
    if ( AVCU_API_SESSION_TYPE_DOWNLOAD != p_session->type )
    {
        /* Free the Http header list memory */
        if(p_session->request_header_params.num_of_header_info > 0)
        {
            for(indx = 0; indx < p_session->request_header_params.num_of_header_info; indx++)
            {
                if(p_session->request_header_params.http_header_info[indx].header != NULL)
                {
                    AVCU_MEM_free(p_session->request_header_params.http_header_info[indx].header);
                    p_session->request_header_params.http_header_info[indx].header = NULL;
                }
            }
            if(p_session->request_header_params.http_header_info != NULL)
            {
                AVCU_MEM_free(p_session->request_header_params.http_header_info);
                p_session->request_header_params.http_header_info = NULL;
            }
        }

        if (AVCU_API_SESSION_TYPE_MSE_STREAMING == p_session->type)
        {
            /* Unmap CM Region */
            if (p_session->cmRegion != MAP_FAILED)
            {
                rv = munmap(p_session->cmRegion, p_session->regionSize
#if defined (AVCU_USES_AUX_BUFFER)
                        + p_session->auxBufferSize
#endif
                        );
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to unmap region"));
            }
            /* Close CM buffer */
            if (p_session->cmfd != AVCU_INVALID_ID)
            {
                close(p_session->cmfd);
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to close cm"));
            }
        }
        else
        {
            /* deallocate the cmRegion memory from heap */
            if ( p_session->cmRegion != NULL )
            {
                /* deallocate the frame injuction buffer */
                AVCU_MEM_free(p_session->cmRegion);
                p_session->cmRegion = NULL;
            }
        }
        if (p_session->isSecure != TRUE)
        {
#if defined(AVCU_DECRYPTION_USES_SHARED_MEMORY) || defined(AVCU_DECRYPTION_USES_CM_DEVICE)
            /* Unmap CM Region */
            if (p_session->encryptedCmRegion != MAP_FAILED)
            {
                rv = munmap(p_session->encryptedCmRegion, p_session->encryptedRegionSize);
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to unmap region"));
            }

#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
            /* Destroy memory region in CM */
            if (p_session->encryptedCmfd != AVCU_INVALID_ID)
            {
                rv = ioctl(p_session->encryptedCmfd, CONTIGUOUS_MEMORY_DESTROY_REGION, &p_session->regionId);
                COND_CHECK_REPORT_WRN(rv >= 0, ("Failed to destroy region"));
            }
#endif

            /* Close CM buffer */
            if (p_session->encryptedCmfd != AVCU_INVALID_ID)
            {
                close(p_session->encryptedCmfd);
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to close cm"));
            }
#endif /* AVCU_DECRYPTION_USES_SHARED_MEMORY || AVCU_DECRYPTION_USES_CM_DEVICE */

#if defined(AVCU_DECRYPTION_USES_SHARED_MEMORY) || defined(AVCU_DECRYPTION_USES_CM_DEVICE)
#ifdef FEATURE_DASH_WIDEVINE_DRM
            /* Unmap CM Region */
            if (p_session->cryptoencryptedCmRegion != MAP_FAILED)
            {
                rv = munmap(p_session->cryptoencryptedCmRegion, p_session->cryptoencryptedRegionSize);
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to unmap region"));
            }

#ifdef AVCU_DECRYPTION_USES_CM_DEVICE
            /* Destroy memory region in CM */
            if (p_session->cryptoencryptedCmfd != AVCU_INVALID_ID)
            {
                rv = ioctl(p_session->cryptoencryptedCmfd, CONTIGUOUS_MEMORY_DESTROY_REGION, &p_session->regionId);
                COND_CHECK_REPORT_WRN(rv >= 0, ("Failed to destroy region"));
            }
#endif

            /* Close CM buffer */
            if (p_session->cryptoencryptedCmfd != AVCU_INVALID_ID)
            {
                close(p_session->cryptoencryptedCmfd);
                COND_CHECK_REPORT_WRN(rv == 0, ("Failed to close cm"));
            }
#endif
#endif /* AVCU_DECRYPTION_USES_SHARED_MEMORY || AVCU_DECRYPTION_USES_CM_DEVICE */
        }
    }

    /* Set sessionCb to NULL as session is being destroyed. */
    p_session->sessionCb = NULL;

    /* Free mutex */
    status = AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to unlock session mutex for handle=%#x, status=%#x", sessionHandle, status));
    sessionLocked = AVCU_BOOL_FALSE;

    tmp_stat = AVCU_COMMON_MutexDestroy(&(p_session->sessionMutex));
    STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to destroy sessionMutex, status=%#x", tmp_stat));

    tmp_stat = AVCU_COMMON_CondDestroy(&(p_session->sessionCond));
    STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to destroy sessionCond, status=%#x", tmp_stat));
#if defined (AVCU_METADATA_USE_V2) && !defined (AVCU_AVOID_DECRYPT_BUFFER_FROM_HEAP)
    if (p_session->isSecure != TRUE)
    {
        tmp_stat = AVCU_Buffer_DeallocDecryptBuffers(p_session);
        STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to free decrypt buffers status=%#x", tmp_stat));
    }
#endif

    // Take mutex for session create / destroy
    status = AVCU_COMMON_MutexLock(&f_api_create_destroy_mutex);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session create / destroy mutex, status=%#x", status));
    create_mutex_locked = AVCU_BOOL_TRUE;

    /* Free session */
    status = release_session(sessionHandle);
    STAT_CHECK_REPORT_WRN(status, ("failed to release_session"));

    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
       (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    if (AVCU_BOOL_TRUE == create_mutex_locked)
    {
        (void)AVCU_COMMON_MutexUnlock(&f_api_create_destroy_mutex);
    }


    return status;
}

SYSTEM_STATUS AVCU_API_RegisterSessionCallback(uint32_t avcuSessionHandle,
                                       void *userData,
                                       AVCU_API_SessionCallback sessionCallback)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION *p_session = NULL;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_RegisterSessionCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = retrieve_session_from_handle(avcuSessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", avcuSessionHandle, status));

    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", avcuSessionHandle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    /* Store the registered session callback in p_session. */
    p_session->sessionCb = sessionCallback;
    p_session->sessionCbPrivData = userData;

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SessionSendSamples(uint32_t sessionHandle, uint32_t numSamples, uint32_t requestId, AVCU_API_STREAM_STATUS stream_status)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION *p_session = NULL;
    uint32_t buffer_num = 0U;
    bool is_found = false;
    bool is_request_outstanding = false;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_SessionSendSamples");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);
    DIAG_LOG_PARAMS(gAvcuSegmentId, ("sessionHandle %d, numSamples %d, requestId %d, stream_status = 0x%x \n", sessionHandle, numSamples, requestId, stream_status));

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", sessionHandle, status));

    COND_CHECK_ABORT_REPORT_ERR((p_session->ctx != NULL),
            ("Context for session has been destroyed - unable to send samples"));

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    /* Don't update status if session has failed or we've start destroying it */
    if ((p_session->stream_status != AVCU_API_STREAM_STATUS_DESTROYING) &&
        (p_session->stream_status != AVCU_API_STREAM_STATUS_ILLEGAL_DATA))
    {
        p_session->stream_status = stream_status;
    }

    /* Store the number of samples which have actually been received for this request */
    status = AVCU_Buffer_GetBufferNumFromRequestId (p_session, requestId, &buffer_num);
    if(stream_status == AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS)
    {
        if(SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Got dummy sample signal"));
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Trying to return halted but get buff failed"));
        }
    }
    /* If invalid request Id is passed with stream status as EOS or ERROR then unblock the semaphore, if blocked */
    else if(!SYSTEM_STATUS_IS_OK(status) && (stream_status != AVCU_API_STREAM_STATUS_OK))
    {
       THROW_WARN_EXCEPTION(("Invalid requestId = 0x%x and stream status = 0x%x", requestId, stream_status));
    }

    /* If no buffer matches the request ID discard the data. This can happen after a seek due to race condition between */
    /* request samples event and seek request from client. It shouldn't happen at any other time.                       */
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (p_session->stream_status == AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS)
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Ignoring unknown requestId=%#x during seek operation, status=%#x", requestId, status));
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Request not found! requestId=%#x, status=%#x", requestId, status));
        }
        status = AVCU_API_STATUS_OK;
        RAISE_ABORT;
    }
#ifdef FEATURE_NETFLIX_APP
    /* Netflix only supports flush and not Seek so we do not get a specific position till which samples need to be ignored        */
    /* and so we are ignoring all responses to requests that were made befor the flush call.                                      */
    /* This implementation would need to be relooked at once we try supporting multiple engines with flush and seek requirements. */
    if( p_session->seekedRequestId != INVALID_REQUEST_ID)
    {
        if(p_session->buffer.request[buffer_num].request_id != p_session->seekedRequestId)
        {
             DIAG_LOG_WARN(gAvcuSegmentId, ("IGNORING REQUEST ID = [%d] \n",p_session->buffer.request[buffer_num].request_id ));
             if ((stream_status != AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS) &&
                 ( (p_session->ctx->type != AVCU_CONTEXT_TYPE_FRAME_INJECTION) ||
                 (p_session->ctx->ctx.frameInjectionContext.in_IFrame_mode == AVCU_BOOL_FALSE) ))
             {
                  status = AVCU_Buffer_RequestSamples (p_session, &is_found, &is_request_outstanding);
                  STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
             }
             status = AVCU_API_STATUS_OK;
             RAISE_ABORT;
        }
        else
        {
             p_session->seekedRequestId = INVALID_REQUEST_ID;
        }
    }
#endif

    p_session->buffer.request[buffer_num].num_samples_received = numSamples;
    if(p_session->isSecure)
    {
        p_session->buffer.request[buffer_num].isAllSampleProcessed = false;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("Received %d samples into buffer number %d", numSamples, buffer_num));

    /* Perform sanity checks on metadata */
    status = AVCU_Buffer_ValidateReceivedSamples(p_session, buffer_num, numSamples);

    if(p_session->isSecure)
    {
        if(p_session->playready_error_status == AVCU_CDM_API_STATUS_OK )
        {
            p_session->buffer.request[buffer_num].isAllSampleProcessed = true;
        }
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("g_avcu_diagnostics.content_type = %d, p_session->copy_protection_status = %d", g_avcu_diagnostics.content_type, p_session->copy_protection_status));
    if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS)
    {
        if(p_session->copy_protection_status == AVCU_API_HDCP_STATUS_NOT_ENGAGED)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("p_session->copy_protection_status is AVCU_API_HDCP_STATUS_NOT_ENGAGED, trigger CDE:2"));

            p_session->playready_error_status = AVCU_CDM_API_STATUS_DRM_COPY_PROTECTION_FAILURE;
        }
    }

    /* Notify AVCU error to player */
    if(p_session->playready_error_status != AVCU_CDM_API_STATUS_OK )
    {
        AVCU_Buffer_SendFailureEvent (p_session);
#ifdef FEATURE_DASH_WIDEVINE_DRM
        /* In case of AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND, the error notification will be via Session Callback */
        if(p_session->playready_error_status != AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND)
        {
            AVCU_API_ERROR_STATUS error_status = {0};
            error_status.status = AVCU_API_STATUS_OK;
            if(AVCU_CDM_API_STATUS_DRM_COPY_PROTECTION_FAILURE == p_session->playready_error_status)
            {
                error_status.status = AVCU_API_STATUS_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR;
            }
            else if (AVCU_CDM_API_STATUS_OS_FAILURE != p_session->playready_error_status)
            {
                error_status.status = AVCU_API_STATUS_CONTENT_DECRYPTION_FAILED;
            }

            /* Inform MS about the content decryption error */
            if (error_status.status != AVCU_API_STATUS_OK)
            {
                AVCU_API_ABRContentRetrievalErrorNotifyEx(p_session->self_handle, &error_status);
            }
        }
#endif
        p_session->playready_error_status = AVCU_CDM_API_STATUS_OK;
    }

    /* If required, send the seek completed event */
    if (p_session->send_seek_completed)
    {
        AVCU_Buffer_SendSeekCompletedEvent (p_session);
        p_session->send_seek_completed = AVCU_BOOL_FALSE;
    }

    /* Ensure that a request for more samples has been made unless we are in trick modes or the session is already in destroying mode, in
     * which case we want to release the semaphore and let the caller of AVCU_GetCurrentFrameInjectionFrame
     * (MS) pick up the frame that has just been delivered. */
    if ((stream_status != AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS) &&
        (p_session->stream_status != AVCU_API_STREAM_STATUS_DESTROYING) &&
        ( (p_session->ctx->type != AVCU_CONTEXT_TYPE_FRAME_INJECTION) ||
          (p_session->ctx->ctx.frameInjectionContext.in_IFrame_mode == AVCU_BOOL_FALSE) ) &&
          (!p_session->is_audio_invalidate_in_progress))
    {
        status = AVCU_Buffer_RequestSamples (p_session, &is_found, &is_request_outstanding);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
    }

    if ( (p_session->ctx->type == AVCU_CONTEXT_TYPE_FRAME_INJECTION) &&
          (p_session->ctx->ctx.frameInjectionContext.in_IFrame_mode == AVCU_BOOL_TRUE) )
    {
        (void)AVCU_COMMON_CondSignal(&(p_session->sessionCond));
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

SYSTEM_STATUS AVCU_API_UpdateStreamInfo(uint32_t sessionHandle,uint32_t numStreams,AVCU_API_ES_STREAM_INFO *streamInfo)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION *p_session = NULL;
    uint32_t buffer_num = 0U;
    bool is_found = false;
    bool is_request_outstanding = false;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;
    int stream;

    DIAG_DECLARE_FUNCTION("AVCU_API_UpdateStreamInfo");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", sessionHandle, status));

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    /* Don't update status if session has failed or we've start destroying it */
    if ((p_session->stream_status != AVCU_API_STREAM_STATUS_DESTROYING) &&
         (p_session->stream_status != AVCU_API_STREAM_STATUS_ILLEGAL_DATA))
    {
        p_session->stream_status = AVCU_API_STREAM_STATUS_OK;
    }

    p_session->numStreams = numStreams;
    memcpy(&p_session->streamInfo, streamInfo, numStreams * sizeof(*(streamInfo)));
    for (stream = 0; stream < p_session->numStreams; stream++)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("STR[%d][%d][0x%x]", stream, p_session->streamInfo[stream].streamId, p_session->streamInfo[stream].streamType));
    }
    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_ReadStreamInfo(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_STREAM_INFO** ppStreamInfo)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    SYSTEM_STATUS           status   = AVCU_API_STATUS_OK;
    SYSTEM_STATUS   tmp_stat = AVCU_API_STATUS_OK;
    int             is_stream_info_allocated = 0;

    DIAG_DECLARE_FUNCTION("AVCU_API_ReadStreamInfo");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((ppStreamInfo != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL ppStreamInfo, status=%#x", status));

    (*ppStreamInfo) = AVCU_MEM_malloc(sizeof(AVCU_API_STREAM_INFO));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((*ppStreamInfo) != NULL), status, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate stream info, status=%#x", status));
    p_ctx->p_stream_info = *ppStreamInfo;

    is_stream_info_allocated = 1;
    memset(*ppStreamInfo, 0, sizeof(AVCU_API_STREAM_INFO));

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_ReadHorizontalStreamInfo(&p_ctx->ctx.horizontalContext, *ppStreamInfo);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_ReadFrameInjectionStreamInfo(&p_ctx->ctx.frameInjectionContext, *ppStreamInfo);
        break;
    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        status = AVCU_ReadDownloadStreamInfo(&p_ctx->ctx.frameInjectionContext, *ppStreamInfo);
        break;
    default:
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    EXCEPTION_HANDLER;
    if((!SYSTEM_STATUS_IS_OK(status)) && (is_stream_info_allocated != 0))
    {
        /*lint -e613 */ /* ppStreamInfo will not be accessed in case of NULL */

        /* If failure detected and stream info has been alocated, free it */
        tmp_stat = AVCU_API_FreeStreamInfo(handle, (*ppStreamInfo));
        STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to AVCU_API_FreeStreamInfo"));

        *ppStreamInfo = NULL;

        /*lint +e613 */
    }
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_ReadHorizontalStreamInfo(const AVCU_HORIZONTAL_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo)
{
    SYSTEM_STATUS           status   = AVCU_API_STATUS_OK;

    memcpy(ppStreamInfo, &p_context->stream_info, sizeof(p_context->stream_info));

    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_ReadDownloadStreamInfo(AVCU_DOWNLOAD_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo)
{
    SYSTEM_STATUS           status   = AVCU_API_STATUS_OK;
    AVCU_API_ES_PARAMS      *si;
    AVCU_SESSION            *p_session = NULL;
    AVCU_BOOL               sessionLocked = AVCU_BOOL_FALSE;
    int                     stream;

    DIAG_DECLARE_FUNCTION("AVCU_ReadDownloadStreamInfo");

    /* Retrieve the session from the context */
    p_session = p_context->session;


    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    if (NULL != p_session->abr_wrapper_handle)
    {
        status = AVCU_ABR_WRAPPER_API_GetStreamInfo(p_session->abr_wrapper_handle, ppStreamInfo);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to complete ReadStreamInfo on ABR session for handle=%#x, status=%#x", p_session->self_handle, status));
    }
    else
    {
         status = AVCU_API_STATUS_IO_ERROR;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("esNumber=%d", ppStreamInfo->esNumber));

    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS AVCU_ReadFrameInjectionStreamInfo(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_STREAM_INFO* ppStreamInfo)
{
    SYSTEM_STATUS           status   = AVCU_API_STATUS_OK;
    AVCU_API_ES_PARAMS      *si;
    AVCU_SESSION            *p_session = NULL;
    AVCU_BOOL               sessionLocked = AVCU_BOOL_FALSE;
    int                     stream;

    DIAG_DECLARE_FUNCTION("AVCU_ReadFrameInjectionStreamInfo");

    /* Retrieve the session from the context */
    p_session = p_context->session;


    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    DIAG_LOG_INFO(gAvcuSegmentId, ("numStreams=%d", p_session->numStreams));
    for (stream = 0; stream < p_session->numStreams; stream++)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("s[%d] %d %d", stream, p_session->streamInfo[stream].streamId, p_session->streamInfo[stream].streamType));
    }

    if (NULL != p_session->abr_wrapper_handle)
    {
        status = AVCU_ABR_WRAPPER_API_ReadStreamInfo(p_session->abr_wrapper_handle, ppStreamInfo);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to complete ReadStreamInfo on ABR session for handle=%#x, status=%#x", p_session->self_handle, status));
    }
    else
    {
        /* Initialise stream info structure */
        ppStreamInfo->contextCaps = AVCU_API_CONTEXT_CAPS_HTTP_STALL | AVCU_API_CONTEXT_CAPS_TM_PAUSE | AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START;
        ppStreamInfo->esNumber = 0U;

        for (stream = 0; stream < p_session->numStreams; stream++)
        {
            si = &ppStreamInfo->esArray[ppStreamInfo->esNumber];

            si->streamId               = p_session->streamInfo[stream].streamId;
            p_context->valid_stream_id = si->streamId;

            if (p_session->streamInfo[stream].streamType == SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS)
            {
                si->streamType      = AVCU_API_STREAM_TYPE_AUDIO;
                si->encodingType    = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;
                ppStreamInfo->esNumber++;
            }
            else if (p_session->streamInfo[stream].streamType == SYSTEM_STREAM_TYPE_AUDIO_ENC_MPEG_ISO)
            {
                si->streamType      = AVCU_API_STREAM_TYPE_AUDIO;
                si->encodingType    = AVCU_API_STREAM_ENCODING_TYPE_A_MP3;
                ppStreamInfo->esNumber++;
            }
            else if ( p_session->streamInfo[stream].streamType == SYSTEM_STREAM_TYPE_AUDIO_ENC_AC3_PLUS )
            {
                si->streamType      = AVCU_API_STREAM_TYPE_AUDIO;
                si->encodingType    = AVCU_API_STREAM_ENCODING_TYPE_A_EAC3;
                ppStreamInfo->esNumber++;
            }
            else if (p_session->streamInfo[stream].streamType == SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC)
            {
                si->streamType      = AVCU_API_STREAM_TYPE_VIDEO;
                si->encodingType    = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;
                ppStreamInfo->esNumber++;
                p_context->video_stream_id = si->streamId;
                p_session->ctx->max_vid_res.width = p_session->streamInfo[stream].width;
                p_session->ctx->max_vid_res.height = p_session->streamInfo[stream].height;
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Unsupported stream type %s", getStreamTypeToStream(p_session->streamInfo[stream].streamType)));
            }

            si->extraDataSize   = 0;
            si->pExtraData      = NULL;
            si->frame_rate      = 0;
            si->language[0]     = '\0';
            si->width           = 0;
            si->height          = 0;
            si->sample_rate     = 0;
            si->channels_num    = 0;
        }
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("esNumber=%d", ppStreamInfo->esNumber));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_FreeStreamInfo(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_STREAM_INFO *pStreamInfo)
{
    uint32_t i=0U;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_API_STREAM_INFO *p_locStreamInfo = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_FreeStreamInfo");

    DIAG_LOG_MIL(gAvcuSegmentId, ("freeing stream info of context %u", handle));
    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    p_locStreamInfo = p_ctx->p_stream_info;
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_locStreamInfo != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL p_locStreamInfo, status=%#x", status));

    for(i=0U; i<p_locStreamInfo->esNumber; ++i)
    {
        if(p_locStreamInfo->esArray[i].pExtraData != NULL)
        {
            AVCU_MEM_free(p_locStreamInfo->esArray[i].pExtraData);
        }
    }

    AVCU_MEM_free(p_locStreamInfo);
    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SelectStreamInfo(AVCU_API_CONTEXT_HANDLE handle, const AVCU_API_SELECTED_STREAM *pSelectedStreams)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT *p_context = NULL;
    SYSTEM_STATUS           status = AVCU_API_STATUS_FAILURE;
    SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_FAILURE;
    AVCU_FRAME_INJECTION_CONTEXT    *p_frame_injection_context = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_SelectStreamInfo");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pSelectedStreams != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL pSelectedStreams, status=%#x", status));

    DIAG_LOG_MIL(gAvcuSegmentId, ("Selected streams for context %u, V=%d, A=%d, S=%d",
                 handle,
                 pSelectedStreams->videoStreamId,
                 pSelectedStreams->audioStreamId,
                 pSelectedStreams->subtitleStreamId));

    /* Check context type */
    switch (p_ctx->type)
    {
        case AVCU_CONTEXT_TYPE_HORIZONTAL:
        {
            p_context = &p_ctx->ctx.horizontalContext;

            status = AVCU_ContainerSelectStreamInfo(&p_context->main_container, pSelectedStreams);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to select stream info for main container, handle=%#x, status=%#x", handle, status));
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

            if(IS_SUBTITLE_CONTAINER_EXISTS(p_context))
            {
                tmp_stat = AVCU_ContainerSelectStreamInfo(&p_context->subt_container, pSelectedStreams);
                STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to select stream info for subtitle context"));
            }
#endif
            AVCU_GetFileDuration(&p_context->main_container);
            if(p_context->main_container.use_heuristic_seek == AVCU_BOOL_TRUE)
            {
                /* if heuristic mechahism is used for seek,
                we need to re/calculate byte rate per stream selection,
                since master stream id may changed */
                AVCU_CalculateAvgByteRate(&p_context->main_container);
            }
            DIAG_LOG_MIL(gAvcuSegmentId, ("master_stream[%d], start_pts[%lld], duration=%d",
            p_context->main_container.master_stream_id,
            STREAM_START_PTS(&p_context->main_container, p_context->main_container.master_stream_id),
            p_context->main_container.duration));
        }
        break;

        case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        {
            /* TODO?
            * - Add some validation of the selected streams
            * - Currently the code assumes that AVCU_ReadFrameInjectionStreamInfo will only be called once at the start. Save the stream info into a
            *   structure of some kind, at start in the read func, and maybe doing some checks here
            */
            p_frame_injection_context = &p_ctx->ctx.frameInjectionContext;
            if (NULL != p_frame_injection_context->session->abr_wrapper_handle)
            {
                status = AVCU_ABR_WRAPPER_API_TriggerStreamRefresh(p_frame_injection_context->session->abr_wrapper_handle, pSelectedStreams);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_ABR_WRAPPER_API_TriggerStreamRefresh(session_handle=0x%p)=0x%08X FAILED",
                                            p_frame_injection_context->session,
                                            status));
            }
            else
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Nothing to do"));
            }
        }
        break;

        default:
        {
            status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
            RAISE_ABORT;
            break;
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_NewPeriodSelectStreams(AVCU_API_CONTEXT_HANDLE handle, const AVCU_API_SELECTED_STREAM *pSelectedStreams)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT *p_context = NULL;
    SYSTEM_STATUS           status = AVCU_API_STATUS_FAILURE;
    SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_FAILURE;
    AVCU_FRAME_INJECTION_CONTEXT    *p_frame_injection_context = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_API_NewPeriodSelectStreams");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pSelectedStreams != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL pSelectedStreams, status=%#x", status));

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: New Period Selected streams for context %u, V=%d, A=%d, S=%d",
                 handle,
                 pSelectedStreams->videoStreamId,
                 pSelectedStreams->audioStreamId,
                 pSelectedStreams->subtitleStreamId));

    /* Check context type */
    switch (p_ctx->type)
    {
        case AVCU_CONTEXT_TYPE_HORIZONTAL:
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("multiperiod_dbg: Nothing to do for horizontal context"));
        }
        break;

        case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        {
            p_frame_injection_context = &p_ctx->ctx.frameInjectionContext;
            if (NULL != p_frame_injection_context->session->abr_wrapper_handle)
            {
                status = AVCU_ABR_WRAPPER_API_StoreNewPeriodSelectedStreams(p_frame_injection_context->session->abr_wrapper_handle, pSelectedStreams);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_ABR_WRAPPER_API_StoreNewPeriodSelectedStreams(session_handle=0x%p)=0x%08X FAILED",
                                            p_frame_injection_context->session,
                                            status));
            }
            else
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("multiperiod_dbg: Nothing to do"));
            }
        }
        break;

        default:
        {
            status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("multiperiod_dbg: invalid type<%d>", p_ctx->type));
            RAISE_ABORT;
            break;
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_GetCurrentHorizontalFrame(AVCU_HORIZONTAL_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_FRAME *pFrame)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS           tmp_stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_GetCurrentHorizontalFrame");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pFrame != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL pFrame, status=%#x", status));

    p_context->streaming_started = AVCU_BOOL_TRUE;

    /* If we already raised frame in previous GetCurrentFrame call (and advanceFrame was not called in between),
            raise the same frame again */
    if (p_context->main_container.frame_status == AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ)
    {
        status = AVCU_ContainerGetCurrentFrame(&p_context->main_container, pFrame);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get current frame from main container, handle=%#x, status=%#x", handle, status));
    }
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    else if (p_context->subt_container.frame_status == AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ)
    {
        status = AVCU_ContainerGetCurrentFrame(&p_context->subt_container, pFrame);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get current frame from subtitle container, handle=%#x, status=%#x", handle, status));
    }
#endif
    /* If there is no presented_was_read frame in the buffer */
    else
    {
        if (p_context->main_container.frame_status == AVCU_FRAME_STATUS_NO_FRAME_PRESENT)
        {
            /* Advance main container */
            status = AVCU_ContainerAdvanceFrame(&p_context->main_container);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to advance frame on main container, handle=%#x, status=%#x", handle, status));
        }
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

        if  (IS_SUBTITLE_CONTAINER_EXISTS(p_context) &&                                 /* Subtitles context created */
             IS_SUBTITLE_STREAM_SELECTED (p_context) &&
            (p_context->subt_container.frame_status == AVCU_FRAME_STATUS_NO_FRAME_PRESENT) &&
            (p_context->main_container.last_time_position != AVCU_API_TIME_STAMP_ILLEGAL))      /* Main context has a valid PTS */
        {
            /* Advance subtitles container */
            tmp_stat = AVCU_ContainerAdvanceUntil(&p_context->subt_container, p_context->main_container.last_time_position);
            STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to advance subtitle frame until time<%d>", p_context->main_container.last_time_position));
        }
#endif
        /* Decide which frame to raise */
        if ((!IS_SUBTITLE_CONTAINER_EXISTS(p_context)) ||                       /* Subtitles context not created */
            (!IS_SUBTITLE_STREAM_SELECTED (p_context)) ||
            (p_context->subt_container.frame_status == AVCU_FRAME_STATUS_NO_FRAME_PRESENT) ||
            (p_context->main_container.last_time_position < p_context->subt_container.last_time_position))
        {
            status = AVCU_ContainerGetCurrentFrame(&p_context->main_container, pFrame);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get current frame from main container, handle=%#x, status=%#x", handle, status));
        }
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

        else
        {
            status = AVCU_ContainerGetCurrentFrame(&p_context->subt_container, pFrame);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get current frame from subtitle container, handle=%#x, status=%#x", handle, status));
            DIAG_LOG_INFO(gAvcuSegmentId, ("subtitle frame was raised, time = %u",
                    p_context->subt_container.last_time_position));
        }
#endif
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    RETURN_STATUS(status, p_context, handle);
}

/*===========================================================================*/
static SYSTEM_STATUS noFrameAvailable(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_FRAME *pFrame, bool need_sleep)
{
    if (need_sleep == true)
    {
        /* MSM can get in a tight loop requesting frames when none will be available. Force it to */
        /* back off to prevent excessive CPU usage. This allows time for new frames to arrive or  */
        /* for MSM to process new requests such as seek or destroy.                               */
        usleep(10000);
    }

    pFrame->pBuffer = NULL;
    pFrame->streamId = p_context->valid_stream_id;
    pFrame->timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
    pFrame->bufferSize = 0;
    pFrame->is_timeposition_accurate = 0;

    return AVCU_API_STATUS_OPERATION_HALTED;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_GetCurrentFrameInjectionFrame(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_FRAME *pFrame)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION            *p_session = NULL;
#ifndef AVCU_METADATA_USE_V2
    AVCU_METADATA_V1        *metadata = NULL;
#else
    AVCU_METADATA_V2        *metadata = NULL;
#endif
    uint8_t                 *sample = NULL;
    bool                    is_found;
    bool                    is_invalid = false;
    bool                    buffer_found;
    bool                    is_request_outstanding;
    bool                    waiting_for_frames = false;
    bool                    return_no_frame_available = false;
    bool                    need_sleep = true;
    AVCU_BOOL               sessionLocked = AVCU_BOOL_FALSE;
    // In Iframe mode the ABR wrapper will deliver an IFrame while the AVCU context is blocked in
    // the data callback handler. So that we pick up the IFrame that has been delivered this way we
    // may need to go around our loop twice to check for a frame
    int32_t                 number_of_times_to_check_for_data = (p_context->in_IFrame_mode == AVCU_BOOL_TRUE) ? 2 : 1;
    AVCU_API_PLAYBACK_PROGRESS_METADATA playback_progress_metadata = {0};

    DIAG_DECLARE_FUNCTION("AVCU_GetCurrentFrameInjectionFrame");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pFrame != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL pFrame, status=%#x", status));

    /* Retrieve the session from the context */
    p_session = p_context->session;

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    do {
        number_of_times_to_check_for_data--;

        /* Returns the current sample and metadata */
        status = AVCU_Buffer_GetCurrentSample (p_session, &metadata, &sample, &is_found, &is_invalid);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("error from AVCU_Buffer_GetCurrentSample(), status=%#x", status));

        if(p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA)
        {
            status = AVCU_API_STATUS_FAILURE;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Session error handle=%#x, status=%#x"));
        }
        else if( (p_session->stream_status == AVCU_API_STREAM_STATUS_EOS)     ||
                 (p_session->stream_status == AVCU_API_STREAM_STATUS_FAILURE) ||
                 (p_session->stream_status == AVCU_API_STREAM_STATUS_DESTROYING) )
        {
            status = AVCU_API_STATUS_EOF_REACHED;
            DIAG_LOG_MIL2(gAvcuSegmentId, ("EOF reached, handle=%#x, status=%#x, stream status=%#x", p_session->self_handle, status, p_session->stream_status));
        }
        else
        {
            if ((is_found == false) && (p_session->stream_status != AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS) && (!p_session->is_audio_invalidate_in_progress))
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Samples not available: waiting..."));

                /* Ensure that a request for more samples has been made */
                status = AVCU_Buffer_RequestSamples (p_session, &buffer_found, &is_request_outstanding);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));

                waiting_for_frames = true;
            }
            if ((is_found == false) && (p_session->is_audio_invalidate_in_progress))
            {
                return_no_frame_available = true;
                DIAG_LOG_INFO(gAvcuSegmentId, ("Making no new requests and sending return_no_frame_available to MS as invalidate is in progress \n "));
            }
            if(p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA)
            {
                status = AVCU_API_STATUS_FAILURE;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Session error handle=%#x, status=%#x", p_session->self_handle, status));
            }
            else if (is_found == true)
            {
                return_no_frame_available = false;

                if(p_session->stream_status == AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS)
                {
                    return_no_frame_available = true;
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Seeking, handle=%#x, pBuffer=%p, pFrame->streamId=%d, status=%#x", p_session->self_handle, pFrame->pBuffer, pFrame->streamId, status));
                }
                else
                {

                    DIAG_LOG_INFO(gAvcuSegmentId, ("Sample Length %d\n ", metadata->length));

                    if (p_session->isSecure == TRUE)
                    {
#ifdef AVCU_METADATA_USE_V2
                        if (metadata->sampleRegionInfo != NULL)
                        {
                            pFrame->avcu_svp_info.securecmfd = metadata->sampleRegionInfo->securecmfd;
                            pFrame->avcu_svp_info.mapperFD = metadata->sampleRegionInfo->mapperFD;
                            pFrame->avcu_svp_info.regionID = metadata->sampleRegionInfo->regionID;
                            pFrame->avcu_svp_info.opaque_handle = metadata->sampleRegionInfo->opaque_handle;
                            pFrame->bufferSize = metadata->length;

                            DIAG_LOG_INFO(gAvcuSegmentId, ("Frame Info securecmfd = %d, mapperFD = %d, regionID = %d & opaquehandle = %p, buffer size %d for streamid %d \n ",
                                pFrame->avcu_svp_info.securecmfd,
                                pFrame->avcu_svp_info.mapperFD,
                                pFrame->avcu_svp_info.regionID,
                                pFrame->avcu_svp_info.opaque_handle,
                                metadata->length, metadata->stream_id));

                        }
                        else
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("sampleRegionInfo is Null for streamid %d \n ", metadata->stream_id));
                            pFrame->bufferSize = 0;
                            pFrame->avcu_svp_info.mapperFD = -1;
                            pFrame->avcu_svp_info.regionID = 0;
                            pFrame->avcu_svp_info.opaque_handle = MAP_FAILED;
                            pFrame->avcu_svp_info.securecmfd = -1;
                            pFrame->pBuffer = NULL;

                            return_no_frame_available = true;
                            need_sleep = true;
                        }
#endif /* AVCU_METADATA_USE_V2*/
                    }
                    else
                    {
                        pFrame->pBuffer = sample;
                        pFrame->bufferSize = metadata->length;
                    }

                    pFrame->streamId = metadata->stream_id;
                    pFrame->streamType = metadata->stream_type;
                    pFrame->timePosition = metadata->time_position;
                    pFrame->is_timeposition_accurate = metadata->is_timeposition_accurate;

                    pFrame->width = metadata->stream.video.width;
                    pFrame->height = metadata->stream.video.height;
#ifdef AVCU_ABR_METADATA_HANDLING
                    pFrame->bitrate = metadata->stream.video.bitrate;
                    if((metadata->period_length > 0) && (metadata->period_length <= AVCU_DASH_PERIOD_ID_SIZE))
                    {
                        pFrame->period_length = metadata->period_length;
                        memcpy(&pFrame->period_id, metadata->period_id,pFrame->period_length);
                    }
                    else
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("Period Length invalid : %d (Max period size %d)", metadata->period_length, AVCU_DASH_PERIOD_ID_SIZE));
                        pFrame->period_length = 0;
                    }
                    pFrame->is_last_packet_of_period = metadata->is_last_packet_of_period;
#else
                    pFrame->period_length = 0;
#endif

                    /* first 8 bytes of extra data is used to store dash segment start time */
                    if(metadata->extra_data_dize == sizeof(uint64_t))
                    {
                        memcpy(&pFrame->dash_segStarttime, metadata->extra_data, sizeof(uint64_t) );
                    }
                    else
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("No EXTRA DATA TO COPY to Frame"));
                        pFrame->dash_segStarttime = INVALID_DASH_SEG_START_TIME;
                    }

                    status = AVCU_API_STATUS_OK;

                    DIAG_LOG_MIL2(gAvcuSegmentId, ("Giving frame of type = %s to MS with Time position %u ", getStreamTypeToStream(pFrame->streamType), metadata->time_position));

                    AVCU_LockDiagnosticsMutex();
                    if(pFrame->streamType == AVCU_API_STREAM_TYPE_VIDEO)
                    {
                        g_avcu_diagnostics.last_position_delivered_to_ms = metadata->time_position;
                    }

                    /* Notify the first PES data delivery during start of the playback/Underflow */
                    if((pFrame->streamType == AVCU_API_STREAM_TYPE_VIDEO) && (p_session->first_ms_sample_delivery == AVCU_BOOL_TRUE))
                    {
                        p_session->first_ms_sample_delivery = AVCU_BOOL_FALSE;
                        if(NULL != p_session->sessionCb)
                        {
                            playback_progress_metadata.playback_progress_type = AVCU_API_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY;
                            p_session->sessionCb(p_session->self_handle,
                                                                p_session->sessionCbPrivData,
                                                                AVCU_API_SESSION_EVENT_TYPE_PLAYBACK_PROGRESS_INFO,
                                                                (uint8_t*)&playback_progress_metadata,
                                                                sizeof(AVCU_API_PLAYBACK_PROGRESS_METADATA));
                        }
                    }

                    AVCU_UnlockDiagnosticsMutex();

                    /* Netflix only supports flush and not Seek so we do not get a specific position till which samples need to be ignored        */
                    /* and so we are ignoring all responses to requests that were made befor the flush call.                                      */
                    /* This implementation would need to based on flush or seek required flag once we try supporting multiple engines with        */
                    /* flush and seek requirements.                                                                                               */
#ifndef FEATURE_NETFLIX_APP
                    /* If the PTS of the video data is less than the last requested seek position, discard this data.
                     * This ensures that if the video GOP is out of sync with the audio it will be discarded, and the
                     * playback will commence from the start of the next GOP.
                     */
                    if ((pFrame->timePosition < (uint32_t)p_session->position) &&
                            (p_context->video_stream_id == pFrame->streamId))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Discard Video Sample: PTS %d, Seek PTS %d", pFrame->timePosition, (uint32_t)p_session->position));

                        if (p_session->isSecure == TRUE)
                        {
#ifdef AVCU_METADATA_USE_V2
                            DIAG_LOG_INFO(gAvcuSegmentId, ("Discard Video Sample: PTS %d, Seek PTS %d", pFrame->timePosition, (uint32_t)p_session->position));
                            AVCU_RemoveSecureRegionHandleFromCache(p_session, metadata->sampleRegionInfo, AVCU_BOOL_TRUE);
#endif /* AVCU_METADATA_USE_V2 */
                        }
                        status = AVCU_Buffer_AdvanceCurrentSample (p_session);
                        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed advance frame handle=%#x, status=%#x", p_session->self_handle, status));

                        return_no_frame_available = true;
                        need_sleep = false;
                    }
#endif
                    /* Discarding samples that the client may give which are from the new language/codec but have a timestamp older than the Position */
                    /* that we know till which we have presented .Tis is data from the aux buffer*/
                    if(p_session->is_audio_invalidate_in_progress) {
                        if( pFrame->timePosition < f_flush_data.position) {
                            DIAG_LOG_INFO(gAvcuSegmentId,("Discard Audio Sample: PTS %d,Ignoring till position %d\n", pFrame->timePosition, f_flush_data.position));
                            if (p_session->isSecure == TRUE)
                            {
#ifdef AVCU_METADATA_USE_V2
                                DIAG_LOG_INFO(gAvcuSegmentId,("Discard Audio Sample: PTS %d,Ignoring till position %d\n", pFrame->timePosition, f_flush_data.position));
                                AVCU_RemoveSecureRegionHandleFromCache(p_session, metadata->sampleRegionInfo, AVCU_BOOL_TRUE);
#endif /* AVCU_METADATA_USE_V2 */
                            }
                            status = AVCU_Buffer_AdvanceCurrentSample (p_session);
                            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed advance frame handle=%#x, status=%#x", p_session->self_handle, status));

                            return_no_frame_available = true;
                            need_sleep = false;
                        }
                    }

                    /* Discarding samples that the client may have given which are from the old language/codec already present in Buffers 0/1 */
                    if(f_flush_data.sampleNumberToIgnore != INVALID_SAMPLE_NUM) {
                        if(is_invalid == TRUE) {
                            DIAG_LOG_INFO(gAvcuSegmentId,("Discard Audio Sample: PTS %d,Ignoring till sample %d and request %d\n", pFrame->timePosition, f_flush_data.sampleNumberToIgnore,f_flush_data.requestID));

                            status = AVCU_Buffer_AdvanceCurrentSample (p_session);
                            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed advance frame handle=%#x, status=%#x", p_session->self_handle, status));

                            return_no_frame_available = true;
                            need_sleep = false;
                        }
                    }
                }
            }
            else if(waiting_for_frames || (p_session->stream_status == AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS))
            {
                if (number_of_times_to_check_for_data > 0)
                {
                    // If we're checking for an I-frame being delivered we
                    // need to unlock the mutex so that the SendSamples API
                    // (which also takes that mutex) can be called and can
                    // post the condition.
                    AVCU_COMMON_CondTimedWait(&(p_session->sessionCond),
                                              &(p_session->sessionMutex),
                                              MAX_WAIT_FOR_IFRAME);
                }
                else
                {
                    return_no_frame_available = true;

                    if (waiting_for_frames)
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("No frames available yet"));
                    }
                    else
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("Seeking, handle=%#x, pBuffer=%p, pFrame->streamId=%d, status=%#x", p_session->self_handle, pFrame->pBuffer, pFrame->streamId, status));
                    }
                }
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("No samples available!"));
            }
        }
    } while (number_of_times_to_check_for_data > 0);

    if(return_no_frame_available == true)
    {
        /* Unlock the semaphore so that send samples can be processed as it uses the same mutex */
       (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
       sessionLocked = AVCU_BOOL_FALSE;
       status = noFrameAvailable(p_context, pFrame, need_sleep);
    }

    EXCEPTION_HANDLER;
    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_FRAME *pFrame)
{
    AVCU_CONTEXT  *p_ctx = NULL;
    SYSTEM_STATUS  status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetCurrentFrame");

    DIAG_LOG_INFO(gAvcuSegmentId, ("handle: 0x%08x", handle));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pFrame != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL pFrame, status=%#x", status));

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Sanity check that context is not stalling */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_ctx->is_stalled == AVCU_BOOL_FALSE), status, AVCU_API_STATUS_READ_WHILE_STALLED, ("Read requested while stalling, status=%#x", status));

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_GetCurrentHorizontalFrame(&p_ctx->ctx.horizontalContext, handle, pFrame);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_GetCurrentFrameInjectionFrame(&p_ctx->ctx.frameInjectionContext, handle, pFrame);
        break;
    default:
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS AVCU_AdvanceHorizontalFrame(AVCU_HORIZONTAL_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS           tmp_stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_AdvanceHorizontalFrame");

    p_context->streaming_started = AVCU_BOOL_TRUE;

    if ((p_context->main_container.frame_status == AVCU_FRAME_STATUS_NO_FRAME_PRESENT) ||
        (p_context->main_container.frame_status == AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ))
    {
        /* Advance main container */
        status = AVCU_ContainerAdvanceFrame(&(p_context->main_container));
        STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(status, status, status, ("failed to advance frame on main container, handle=%#x, status=%#x", handle, status));
    }
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    if (IS_SUBTITLE_CONTAINER_EXISTS(p_context) &&
        IS_SUBTITLE_STREAM_SELECTED (p_context) &&
        (p_context->main_container.last_time_position != AVCU_API_TIME_STAMP_ILLEGAL))
    {
        if ((p_context->subt_container.frame_status == AVCU_FRAME_STATUS_NO_FRAME_PRESENT) ||
            (p_context->subt_container.frame_status == AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ))
        {
            /* Advance subtitles container */
            DIAG_LOG_INFO(gAvcuSegmentId, ("going to advance subtitle frame to time = %u",
                    p_context->main_container.last_time_position));
            tmp_stat = AVCU_ContainerAdvanceUntil(&p_context->subt_container, p_context->main_container.last_time_position);
            STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to advance subtitle frame until time<%d>", p_context->main_container.last_time_position));
        }
    }
#endif

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    RETURN_STATUS(status, p_context, handle);
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_AdvanceFrameInjectionFrame(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    AVCU_SESSION            *p_session = NULL;
    AVCU_BOOL               sessionLocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_AdvanceFrameInjectionFrame");

    /* Retrieve the session from the context */
    p_session = p_context->session;

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    if(p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA)
    {
        status = AVCU_API_STATUS_FAILURE;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Session error handle=%#x, status=%#x"));
    }
    else
    {
        status = AVCU_Buffer_AdvanceCurrentSample (p_session);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed advance frame handle=%#x, status=%#x", p_session->self_handle, status));
    }

    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_AdvanceFrame(AVCU_API_CONTEXT_HANDLE handle)
{
    AVCU_CONTEXT  *p_ctx = NULL;
    SYSTEM_STATUS  status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_AdvanceFrame");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Sanity check that context is not stalling */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_ctx->is_stalled == AVCU_BOOL_FALSE), status, AVCU_API_STATUS_READ_WHILE_STALLED, ("Read requested while stalling, status=%#x", status));

    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_AdvanceHorizontalFrame(&p_ctx->ctx.horizontalContext, handle);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_AdvanceFrameInjectionFrame(&p_ctx->ctx.frameInjectionContext, handle);
        break;
    default:
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to advance frame, handle=%#x, status=%#x", handle, status));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_SeekHorizontal(AVCU_HORIZONTAL_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_SeekHorizontal");

    if ((position == 0U)    &&
        (p_context->streaming_started == AVCU_BOOL_FALSE)   &&
        ((!DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps)) ||
          (DOES_OCNTAINER_HAS_NO_HEADER(p_context))))
    {
        /*
          If it is a format without header, seek to position 0 may force binary search, which will take time.
          So in case streaming has not been started yet, if seek to position 0 has been requested, ignore it, since WE ARE  in position 0
        */
        DIAG_LOG_WARN(gAvcuSegmentId, ("context %#x : In streaming mode/no header format, ignoring seek to BOF before streaming started ;-)", handle));
            status = AVCU_API_STATUS_OK;
        RAISE_ABORT;
    }

    status = AVCU_ContainerSeek(&p_context->main_container, position, direction);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to seek on main container, handle=%#x, pos=%d, status=%#x", handle, position, status));
#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    if (IS_SUBTITLE_CONTAINER_EXISTS(p_context) &&
        IS_SUBTITLE_STREAM_SELECTED (p_context))
    {
        tmp_stat = AVCU_ContainerSeek(&p_context->subt_container, position, AVCU_API_SEEK_DIRECTION_UNDEF);
        STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to seek subtitle context until time<%d>", position));
    }
#endif
    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    RETURN_STATUS(status, p_context, handle);
}

/*===========================================================================*/
static SYSTEM_STATUS AVCU_SeekFrameInjection(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    SYSTEM_STATUS  status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION  *p_session = NULL;
    AVCU_BOOL      sessionLocked = AVCU_BOOL_FALSE;
    bool buffer_found = false;
    bool is_request_outstanding = false;

    DIAG_DECLARE_FUNCTION("AVCU_SeekFrameInjection");

    /* Retrieve the session from the context */
    p_session = p_context->session;

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));
    sessionLocked = AVCU_BOOL_TRUE;
    if(!p_session->is_audio_invalidate_in_progress) {
        /* Cancel the outstanding data requests */
        status = AVCU_Buffer_CancelRequest(p_session);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to cancel the outstanding request, status=%#x", status));

        /* Empty Buffers */
        status = AVCU_Buffer_Init(p_session);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to initialise the buffers, status=%#x", status));

        if ((p_session->stream_status == AVCU_API_STREAM_STATUS_DESTROYING) ||
            (p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA))
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Ignoring seek request as session failure or destroy in progress"));
        }
        else
        {
            if (p_session->abr_wrapper_handle != NULL)
            {
                // In ABR frame injection we need to call the ABR wrapper to perform
                // the seek, and after that we should be good to fetch new data.
                status = AVCU_ABR_WRAPPER_API_Seek(p_session->abr_wrapper_handle,
                                                   position,
                                                   direction);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to seek via ABR WRAPPER, status=%#x", status));
            }
            else
            {
                // In MSE frame injection the App must be informed that seeking
                // has begun so that it knows where to deliver samples from.
                /* Send the Seek Started event */
                AVCU_Buffer_SendSeekStartedEvent (p_session, (int32_t)position);
                p_session->send_seek_completed = AVCU_BOOL_TRUE;
            }
            /* Overwrite any session status (eg EOS) */
            p_session->stream_status = AVCU_API_STREAM_STATUS_OK;

            /* Trigger buffer refill */
            status = AVCU_Buffer_RequestSamples (p_session, &buffer_found, &is_request_outstanding);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
        }
    }
    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_AudioInvalidate(uint32_t sessionHandle,AVCU_AUDIO_FLUSH_DATA *flush_data)
{
    AVCU_SESSION *p_session = NULL;
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    bool buffer_found = true;
    bool is_request_outstanding = false;

    DIAG_DECLARE_FUNCTION("AVCU_API_AudioInvalidate");

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("retrieve_session_from_handle failed with status = 0x%x", status));
    p_session->is_audio_invalidate_in_progress = AVCU_BOOL_TRUE;
    f_flush_data.sampleNumberToIgnore = flush_data->sampleNumberToIgnore;
    f_flush_data.position             = flush_data->position;
    /* Trigger buffer refill */
    status = AVCU_Buffer_RequestSamples (p_session, &buffer_found, &is_request_outstanding);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to request samples, status=%#x", status));
    f_flush_data.requestID            = f_request_idx;

    status = AVCU_API_STATUS_OK;
    DIAG_LOG_INFO(gAvcuSegmentId,("Position = %lu Sample To Ignore = %d Request Id to ignore = %d , Correct Req ID = %d \n"
                                            ,flush_data->position,flush_data->sampleNumberToIgnore,flush_data->requestID,f_flush_data.requestID));
    EXCEPTION_HANDLER;
    return status;

}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_Seek(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    AVCU_CONTEXT   *p_ctx = NULL;
    SYSTEM_STATUS   status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_API_Seek");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Seeking to position: %d [ms]", position));

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));


    /* Check context type */
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        status = AVCU_SeekHorizontal(&p_ctx->ctx.horizontalContext, handle, position, direction);
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        status = AVCU_SeekFrameInjection(&p_ctx->ctx.frameInjectionContext, handle, position, direction);
        break;
    default:
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
        RAISE_ABORT;
        break;
    }

    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to seek, handle=%#x, status=%#x", handle, status));

    EXCEPTION_HANDLER;
    return status;
}

static SYSTEM_STATUS AVCU_GetFrameInjectionPosition(AVCU_FRAME_INJECTION_CONTEXT *p_context, AVCU_API_CONTEXT_HANDLE handle, AVCU_API_POSITION_TYPE position_type, int *position)
{
    SYSTEM_STATUS  status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION  *p_session = NULL;
    AVCU_BOOL      sessionLocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_GetFrameInjectionPosition");

    /* Retrieve the session from the context */
    p_session = p_context->session;

    /* Take the session mutex */
    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", p_session->self_handle, status));

    sessionLocked = AVCU_BOOL_TRUE;

    if ((p_session->stream_status == AVCU_API_STREAM_STATUS_DESTROYING) ||
        (p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Ignoring get position request as session failure or destroy in progress"));
    }
    else
    {
        if (p_session->abr_wrapper_handle != NULL)
        {
            AVCU_ABR_WRAPPER_API_GetPosition(p_session->abr_wrapper_handle,
                                           position_type,
                                           position);
            pos_for_tnl = *position;
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Handle is NULL"));
            status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
        }
    }

    EXCEPTION_HANDLER;
    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }
    return status;
}

/*===========================================================================*/
/*
    API to retrieve the current position of the stream from ABR with respect to the
 * position type specified by the caller
*/
SYSTEM_STATUS AVCU_API_GetPosition(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_POSITION_TYPE position_type,int *position)
{
    AVCU_CONTEXT   *p_ctx = NULL;
    SYSTEM_STATUS   status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetPosition");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Check context type */
    switch (p_ctx->type)
    {
        case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
            status = AVCU_GetFrameInjectionPosition(&p_ctx->ctx.frameInjectionContext, handle, position_type,position);
            break;
        default:
            status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
            RAISE_ABORT;
            break;
    }

    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to get position, handle=%#x, status=%#x", handle, status));

    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/

/*===========================================================================*/
/* Offset:
    Offset allows to change the sync between containers.
    - Positive offset values shall delay the presentation of the frames of the stream.
    - Negative values shall present the frames of the stream earlier.
    Actually there are 2 time scales:
    - The time of the frame AVCU provides to its client (let's call it AVCU_Frame_time)
    - The time of the frame AVCU gets from the container (let's call it FFMPEG_Frame_time)
    The relationship between them is: AVCU_Frame_time = FFMPEG_Frame_time + offset or FFMPEG_Frame_time = AVCU_Frame_time - offset
    For example, if referenced time=4 (meaning AVCU_Frmae_time = 4):
    - For negative offset (e.g. -2), we will raise the frame that its position on the container is FFMPEG_Frame_time = 4 - (-2) = 6
    - For positive offset (e.g. 2), we will raise the frame that its position on the container is FFMPEG_Frame_time = 4 - 2 = 2
       but there is no such frame (time of the frame cannot be negative).
    The edge cases of setting offset are:
    - For negative value offset: frames from the stream in time range of 0 to offset (container time) will never be raised.
    - For positive value offset: until the referecned time >= offset, there are no frames in the stream that can be raised.
*/
SYSTEM_STATUS   AVCU_API_SetStreamOffset(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_STREAM_ID StreamId, AVCU_API_TIME_OFFSET offset)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT *p_context = NULL;
    SYSTEM_STATUS           status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetStreamOffset");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Setting context %#x stream %d offset to be: %ld [ms]", handle, StreamId, offset));

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Check context type */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_ctx->type == AVCU_CONTEXT_TYPE_HORIZONTAL), status, AVCU_API_STATUS_FAILURE, ("invalid type=%d", p_ctx->type));
    p_context = &p_ctx->ctx.horizontalContext;

#ifndef FEATURE_DISABLE_SUBTITLE_PARSING

    /* Make sure subtitle context and the ES given are valid */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((IS_SUBTITLE_CONTAINER_EXISTS(p_context)) &&
                                    (UNMASK_STREAM_ID(StreamId, p_context->subt_container.stream_id_mask) != AVCU_API_STREAM_ID_ILLEGAL)),
                                  status, AVCU_API_STATUS_ILLEGAL_PARAMETER,
                                  ("Illegal parameter for set offset, handle=%#x, status=%#x", handle, status));

    /* Set the offset member, and seek to 0 (let advanceUntil do get the synched frame later) */
    p_context->subt_container.offset = offset;
#endif

    status = AVCU_ContainerSeek(&p_context->subt_container, 0U, AVCU_API_SEEK_DIRECTION_UNDEF);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to seek to 0, handle=%#x, status=%#x", handle, status));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


SYSTEM_STATUS AVCU_API_SetSpeed(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_SPEED speed)
{
    AVCU_CONTEXT *p_ctx = NULL;
    SYSTEM_STATUS status = AVCU_API_STATUS_NOT_SUPPORTED;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetSpeed");

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    switch (p_ctx->type)
    {
        case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        {
            AVCU_FRAME_INJECTION_CONTEXT *p_context = &p_ctx->ctx.frameInjectionContext;
            if (p_context->session->abr_wrapper_handle != NULL)
            {
                status = AVCU_Buffer_CancelRequest(p_context->session);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to cancel the outstanding request, status=%#x", status));

                /* Empty Buffers */
                status = AVCU_Buffer_Init(p_context->session);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to initialise the buffers, status=%#x", status));

                status = AVCU_ABR_WRAPPER_API_SetSpeed(p_context->session->abr_wrapper_handle, speed);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                   DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_ABR_WRAPPER_API_SetSpeed(%x, %d) failed with status 0x%08x", handle, speed, status));
                }
                else
                {
                    if ((speed < AVCU_API_SPEED_PAUSE) || (speed > AVCU_API_SPEED_PLAY))
                    {
                        p_context->in_IFrame_mode = AVCU_BOOL_TRUE;
                    }
                    else
                    {
                        p_context->in_IFrame_mode = AVCU_BOOL_FALSE;
                    }
                }
            }
            else
            {
                status = AVCU_API_STATUS_NOT_SUPPORTED;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SetSpeed not supported"));
                RAISE_ABORT;
            }
            break;
        }

        case AVCU_CONTEXT_TYPE_DOWNLOAD:
        {
            AVCU_DOWNLOAD_CONTEXT *p_context = &p_ctx->ctx.downloadContext;
            if ((p_context->session->abr_wrapper_handle != NULL) && (speed == AVCU_API_SPEED_PLAY))
            {
                status = AVCU_ABR_WRAPPER_API_SetSpeed(p_context->session->abr_wrapper_handle, speed);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_ABR_WRAPPER_API_SetSpeed(%x, %d) failed with status 0x%08x", handle, speed, status));
                }
                else
                {
                    if (p_ctx->download_event_notify_func != NULL)
                    {
                        p_ctx->download_event_notify_func(p_ctx->user_data, p_ctx->self_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED, 0);
                    }
                }
            }
            else
            {
                status = AVCU_API_STATUS_NOT_SUPPORTED;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SetSpeed not supported"));
                RAISE_ABORT;
            }
            break;
        }

        default:
        {
            status = AVCU_API_STATUS_NOT_SUPPORTED;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SetSpeed not supported for context type %d", p_ctx->type));
            RAISE_ABORT;
            break;
        }
    }

    EXCEPTION_HANDLER;
    return status;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_API_GetDuration(AVCU_API_CONTEXT_HANDLE handle, AVCU_API_TIME_STAMP *p_duration)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_GetDuration");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_duration != NULL), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("pass NULL parameter, status=%#x", status));

    status = retrieve_context_from_handle(handle, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));

    /* Default length is unknown */
    *p_duration = AVCU_API_TIME_STAMP_ILLEGAL;

    /* Check context type */
    switch (p_ctx->type)
    {
        case AVCU_CONTEXT_TYPE_HORIZONTAL:
        {
            AVCU_HORIZONTAL_CONTEXT *p_context = &p_ctx->ctx.horizontalContext;
            if (HAS_VALID_DURATION(&p_context->main_container))
            {
                *p_duration = p_context->main_container.duration;
            }
            break;
        }
        case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        {
            AVCU_FRAME_INJECTION_CONTEXT *p_context = &p_ctx->ctx.frameInjectionContext;
            if (p_context->session->abr_wrapper_handle != NULL)
            {
                *p_duration = AVCU_ABR_WRAPPER_API_GetDuration(p_context->session->abr_wrapper_handle);
                DIAG_LOG_INFO(gAvcuSegmentId, ("Duration for FRAME_INJECTION (ABR_WRAPPER): %u", *p_duration));
            }
            else
            {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Assuming unknown content length for Frame Injection playback"));
            }
            break;
        }
        default:
        {
            status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_ctx->type));
            RAISE_ABORT;
            break;
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_InitParameterBag(AVCU_API_PARAM_BAG *p_bag)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_InitParameterBag");
    if(p_bag)
    {
        memset(p_bag, 0, sizeof(AVCU_API_PARAM_BAG));
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent for initialisation . . ."));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagPcmMimeType(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_PCM_MIME_TYPE    *p_dlna_pcm_mime_type)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagPcmMimeType");
    if(p_bag && p_dlna_pcm_mime_type)
    {
        p_bag->dlna_pcm_mime_type = *p_dlna_pcm_mime_type;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent pcm mime type, p_bag=%#x, p_dlna_pcm_mime_type=%#x", p_bag, p_dlna_pcm_mime_type));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagAdditionalInfo(AVCU_API_PARAM_BAG *p_bag, const AVCU_API_PARAM_DLNA_ADDITIONAL_INFO *p_dlna_additional_info)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagAdditionalInfo");
    if(p_bag && p_dlna_additional_info)
    {
        p_bag->dlna_additional_info = *p_dlna_additional_info;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, p_dlna_additional_info=%#x", p_bag, p_dlna_additional_info));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagUserData(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_USER_DATA user_data)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagUserData");
    if(p_bag && user_data)
    {
        p_bag->user_data = user_data;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, user_data=%#x", p_bag, user_data));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFuncEx(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX error_notify_func_ex)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterErrNotifyFunc");
    if (p_bag && error_notify_func_ex)
    {
        p_bag->error_notify_func_ex = error_notify_func_ex;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, error_notify_func_ex=%#x", p_bag, error_notify_func_ex));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagErrNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ERROR_NOTIFY_FUNC error_notify_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterErrNotifyFunc");
    if(p_bag && error_notify_func)
    {
        p_bag->error_notify_func = error_notify_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, error_notify_func=%#x", p_bag, error_notify_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagDownloadEventNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_DOWNLOAD_EVENT_NOTIFY_FUNC download_event_notify_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagDowloadEventNotifyFunc");
    if(p_bag && download_event_notify_func)
    {
        p_bag->download_event_notify_func = download_event_notify_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, download_event_notify_func=%#x", p_bag, download_event_notify_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagPdlPlaybackFuncs(AVCU_API_PARAM_BAG *p_bag,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_START_FUNC           start_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_RESOLVE_LOCATOR_FUNC resolve_locator_func,
                                                       AVCU_API_PARAM_PDL_PLAYBACK_STOP_FUNC            stop_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterResolveLocatorFunc");
    if(p_bag && resolve_locator_func && start_func && stop_func)
    {
        p_bag->pdl_playback_start_func = start_func;
        p_bag->pdl_playback_resolve_locator_func = resolve_locator_func;
        p_bag->pdl_playback_stop_func = stop_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, resolve_locator_func=%#x", p_bag, resolve_locator_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagStatisticsNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_STATISTICS_NOTIFY_FUNC statistics_notify_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagStatisticsNotifyFunc");
    if(p_bag && statistics_notify_func)
    {
        p_bag->statistics_notify_func = statistics_notify_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, statistics_notify_func=%#x", p_bag, statistics_notify_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagNewPeriodAsyncStreamSelectionFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_NEW_PERIOD_ASYNC_STREAM_SELECTION_FUNC new_period_async_stream_select_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagNewPeriodAsyncStreamSelectionFunc");

    if(p_bag && new_period_async_stream_select_func)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Selection Function configured"));
        p_bag->new_period_async_stream_select_func = new_period_async_stream_select_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, new_period_async_stream_select_func=%#x", p_bag, new_period_async_stream_select_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

SYSTEM_STATUS AVCU_API_SetParameterBagNewPeriodStreamUpdateFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_NEW_PERIOD_STREAM_UPDATE_FUNC new_period_update_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagNewPeriodStreamUpdateFunc");

    if(p_bag && new_period_update_func)
    {
        p_bag->new_period_update_func = new_period_update_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, new_period_update_func=%#x", p_bag, new_period_update_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagGetLastDisplayedPtsFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_GET_LAST_DISPLAYED_PTS_FUNC get_last_displayed_pts_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagGetLastDisplayedPtsFunc");
    if(p_bag && get_last_displayed_pts_func)
    {
        p_bag->get_last_displayed_pts_func = get_last_displayed_pts_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, get_last_displayed_pts_func=%#x", p_bag, get_last_displayed_pts_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagAssetInfoNotifyFunc(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_ASSET_INFO_NOTIFY_FUNC asset_info_notify_func)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagAssetInfoNotifyFunc");
    if(p_bag && asset_info_notify_func)
    {
        p_bag->asset_info_notify_func = asset_info_notify_func;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x, asset_info_notify_func=%#x", p_bag, asset_info_notify_func));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagFileSize(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_SIZE file_size)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagFileSize");
    if(p_bag)
    {
        p_bag->file_size = file_size;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x", p_bag));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagFileDuration(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_FILE_DURATION file_duration)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagFileDuration");
    if(p_bag)
    {
        p_bag->file_duration = file_duration;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x", p_bag));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagFileInitialPosition(AVCU_API_PARAM_BAG *p_bag, AVCU_API_PARAM_INITIAL_POSITION file_initial_position)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagFileInitialPosition");
    if(p_bag)
    {
        p_bag->initial_position = file_initial_position;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x", p_bag));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_API_SetParameterBagAbrAssetType(AVCU_API_PARAM_BAG *p_bag, AVCU_API_ABR_ASSET_TYPE abr_asset_type)
{
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetParameterBagAbrAssetType");
    if(p_bag)
    {
        p_bag->abr_asset_type = abr_asset_type;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("NULL pointer has been sent additional info, p_bag=%#x", p_bag));
        status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
    }

    return status;
}

/*****************************************************************************\
\Private functions bodies
\*****************************************************************************/

/**  @brief Create an AVCU container context
 *  @param[in] p_container_context      The container context to be created
 *  @param[in] source                   The source of the content. can be url or file path
 *  @param[in] mask                     A mask to set for this container's ES ids.
 *  @param[in] avcu_container_handle    The handle of the AVCU context that contain this container context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerCreateContext(CONTAINER_CONTEXT* p_container_context,
                                                 const char *source,
                                                 const AVCU_API_PARAM_BAG *p_param_bag,
                                                 AVCU_CONTEXT_MASK mask,
                                                 AVCU_API_CONTEXT_HANDLE avcu_container_handle)
{
    int64_t                 opt_val = 0;
    int                     err     = 0;

    SYSTEM_STATUS           status  = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerCreateContext");

#ifdef USE_NDS_HTTP
    /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strncmp has no side-effects. */
    if ((IS_STR_EQ(source, HTTP_PREFIX_LOWER_CASE)) ||
        (IS_STR_EQ(source, HTTP_PREFIX_UPPER_CASE))
#ifdef IP_SECURE_SOCKETS
        || (IS_STR_EQ(source, HTTPS_PREFIX_LOWER_CASE))
        || (IS_STR_EQ(source, HTTPS_PREFIX_UPPER_CASE))
#endif
       )   /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
    {
        p_container_context->is_http_source = 1;
        status = AVCU_HTTP_CreateContext(source, p_param_bag, avcu_container_handle, &(p_container_context->http_ctx_hanlde), &(p_container_context->p_ffmpeg_ctx));
        STAT_CHECK_ABORT_REPORT_WRN(status, ("failed to create ffmpeg and http context for source=<%s>, status=%#x", source, status));
    }
    else
#endif /* USE_NDS_HTTP */
    {
        /* open context and file */
        err = FFMPEG_OPEN_INPUT_FILE(&(p_container_context->p_ffmpeg_ctx), source);
        COND_CHECK_ABORT_SET_ERR_REPORT_WRN((err == 0), status, AVCU_API_STATUS_FAILURE, ("FFMPEG failed to open source<%s>, status=%#x", source, status));
    }

    if(DOES_FORMAT_REQUIRE_HEURISTIC_SEEK(p_container_context))
    {
        p_container_context->use_heuristic_seek = AVCU_BOOL_TRUE;
        DIAG_LOG_MIL(gAvcuSegmentId, ("Heuristic will be used for context %#x", avcu_container_handle));
    }

    if(DOES_FORMAT_HANDLE_B_FRAMES_INCORRECTLY(p_container_context))
    {
        p_container_context->is_format_v_frame_pts_accurate = AVCU_BOOL_FALSE;
    }
    else
    {
        p_container_context->is_format_v_frame_pts_accurate = AVCU_BOOL_TRUE;
    }

    p_container_context->stream_id_mask = mask;
    p_container_context->avcu_handle    = avcu_container_handle;

    /* don't look for irrelevant parameters while analyzing stream */
    opt_val = av_get_int(p_container_context->p_ffmpeg_ctx, "siflags", NULL);

    /*lint -e960 */ /*lint -e571 */
    /* cast and bits manupilations have been validated, it's ffmpeg coding standard */
    opt_val = (int64_t)((uint64_t)opt_val & (~((uint32_t)F_STREAM_INFO_FLAG_CALCULATE_FR | (uint32_t)F_STREAM_INFO_FLAG_CACHE_READ_PACKETS)));

    /* enable timing estimation - used for file duration */
    opt_val = (int64_t)((uint64_t)opt_val | (uint64_t)F_STREAM_INFO_FLAG_ESTIMATE_TIMINGS);
    /*lint +e960 */ /*lint +e571 */

    /* enable probing for mp3 files  to extract the stream bitrate for calculating the file duration    */
    if(DOES_FORMAT_AUDIO_ONLY_MISSING_DURATION(p_container_context->p_ffmpeg_ctx))
    {
        opt_val = (int64_t)((uint64_t)opt_val | (uint32_t)F_STREAM_INFO_FLAG_WAIT_FOR_DTS);
    }
    else
    {
        opt_val = (int64_t)((uint64_t)opt_val & ~(uint32_t)F_STREAM_INFO_FLAG_WAIT_FOR_DTS);
    }

    /*The return value is checked within the macro */
    FFMPEG_AV_SET_INT(p_container_context->p_ffmpeg_ctx, "siflags", opt_val);

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/**  @brief Destroy an AVCU container context
 *  @param[in] p_container_context      The container context to be destroyed
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerDestroyContext(CONTAINER_CONTEXT* p_container_context)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerDestroyContext");

    /* validate freeing of last packet if exists */
    av_free_packet(&p_container_context->pkt);

    if(p_container_context->p_bsfc != NULL)
    {
        av_bitstream_filter_close(p_container_context->p_bsfc);
        p_container_context->p_bsfc = NULL;
    }
#ifdef USE_NDS_HTTP
    if(p_container_context->is_http_source != 0)
    {
        status = AVCU_HTTP_DestroyContext(p_container_context->http_ctx_hanlde);

        /* only print an error, and continue dsetroying the context */
        STAT_CHECK_REPORT_ERR(status, ("AVCU_ContainerDestroyContext failed status=%#x", status));
    }
    else
#endif /* USE_NDS_HTTP */
    {
        FFMPEG_COLSE_INPUT_FILE(p_container_context->p_ffmpeg_ctx);
    }
    return status;
}

/**  @brief Read the stream info from a previously opened container context.
 *  @param[in]  p_container_context pointer to the container context to read the stream info from.
 *  @param[out] p_stream_info       pointer to the stream info. Filled (or appended if not empty) be the function
 *  @param[in]  allowed_types       List of stream types allowed to e added to the p_stream_info.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  @pre  function AVCU_CreateContext has been called.
 *  @post ppStreamInfo has to be freed using AVCU_API_FreeStreamInfo()
 */
static SYSTEM_STATUS AVCU_ContainerReadStreamInfo( CONTAINER_CONTEXT*    p_container_context,
                                                   AVCU_API_STREAM_INFO* p_stream_info,
                                                   AVCU_API_STREAM_TYPE  allowed_types)
{
    uint32_t        i            = 0U;
    uint32_t        num_es_found;
    int             err          = 0;
    SYSTEM_STATUS   status       = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerReadStreamInfo");

    err = FFMPEG_AV_FIND_STREAM_INFO(p_container_context->p_ffmpeg_ctx);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err >= 0), status, AVCU_API_STATUS_FAILURE, ("FFMPEG failed to find stream info, status=%#x", status));

    DIAG_LOG_MIL(gAvcuSegmentId, ("Stream info has been found for context %u:", p_container_context->avcu_handle));

    num_es_found = p_stream_info->esNumber;

    for (i=0U; i<((AVFormatContext*)(p_container_context->p_ffmpeg_ctx))->nb_streams; ++i)
    {
        memset(&(p_stream_info->esArray[num_es_found]), 0, sizeof(AVCU_API_ES_PARAMS));

        p_stream_info->esArray[num_es_found].streamId   = MASK_STREAM_ID(i, (uint32_t)p_container_context->stream_id_mask);
        p_stream_info->esArray[num_es_found].streamType = convert_ffmpeg_media_type_2_avcu_stream_type(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->codec_type);
        if(IS_STREAM_TYPE_UNDEFINED(p_stream_info->esArray[num_es_found].streamType))
        {
            /* stream type is undefined, ignore it and continue to the next ES */
            DIAG_LOG_WARN(gAvcuSegmentId, ("context %#x : ffmpeg stream[%d] has undefined codec_type[%#x], ignore it.",
                          p_container_context->avcu_handle,
                          i,
                          ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->codec_type));
            continue;
        }

        /* Ignore not allowed stream types */
        if(((uint32_t)(p_stream_info->esArray[num_es_found].streamType) & (uint32_t)allowed_types) == 0U)
        {
            /* stream type is not allowed (by caller), ignore it and continue to the next ES */
            DIAG_LOG_WARN(gAvcuSegmentId, ("context %#x : ffmpeg stream[%d] stream type[%#x] not allowd, ignore it.",
                          p_container_context->avcu_handle,
                          i,
                          p_stream_info->esArray[num_es_found].streamType));
            continue;
        }

        set_avcu_encoding_parameters(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec, &p_stream_info->esArray[num_es_found]);
        if(IS_ENCODING_TYPE_UNDEFINED(p_stream_info->esArray[num_es_found].encodingType))
        {
            /* encoding type is undefined, ignore it and continue to the next ES */
            DIAG_LOG_WARN(gAvcuSegmentId, ("context %#x : ffmpeg stream[%d] has undefined codec_id[%#x], ignore it.",
                          p_container_context->avcu_handle,
                          i,
                          ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->codec_id));
            continue;
        }


        /*Set elementry stream language */
        FFMPEG_SET_LANG_CODE(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i],p_stream_info->esArray[num_es_found]);

            /* In case the lang code for A/S ES didn't set, set ISO639 undefined lang code */
            if(( (p_stream_info->esArray[num_es_found].streamType == AVCU_API_STREAM_TYPE_AUDIO)
                ||(p_stream_info->esArray[num_es_found].streamType == AVCU_API_STREAM_TYPE_SUBTITLE))
                &&(p_stream_info->esArray[num_es_found].language[0] == 0))
            {
                strncpy(p_stream_info->esArray[num_es_found].language, AVCU_ISO639_UNDEF_LANG_CODE, AVCU_API_LANG_CODE_SIZE - 1U);
            }



        /*
        Copy extradata and other fields
        */
        {
            p_stream_info->esArray[num_es_found].width          = (uint16_t)((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->width;
            p_stream_info->esArray[num_es_found].height         = (uint16_t)((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->height;
            if(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->extradata_size > 0)
            {
                p_stream_info->esArray[num_es_found].extraDataSize  = (uint32_t)((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->extradata_size;
                p_stream_info->esArray[num_es_found].pExtraData     = AVCU_MEM_malloc(p_stream_info->esArray[num_es_found].extraDataSize);
                COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_stream_info->esArray[num_es_found].pExtraData != NULL),
                                             status, AVCU_API_STATUS_FAILURE,
                                             ("failed to allocate %d butes for extra data", p_stream_info->esArray[num_es_found].extraDataSize));

                if(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->extradata != NULL)
                {
                    /* copy the information only if extradata != NULL */
                    memcpy(p_stream_info->esArray[num_es_found].pExtraData, ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->extradata, p_stream_info->esArray[num_es_found].extraDataSize);
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("context %#x : Incorrect extradata parameters for ffmpeg stream[%d]. <extradata_size=%d, extradata=NULL>",
                                   p_container_context->avcu_handle,
                                   i,
                                   ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[i]->codec->extradata_size));
                }

            }
        }

        if(p_stream_info->esArray[num_es_found].encodingType == AVCU_API_STREAM_ENCODING_TYPE_V_AVC)
        {
            /*
              Bit Stream process may be done by media streamer - this code will be removed later.
              initialize bit stream filter for AVC
            */
            p_container_context->p_bsfc = av_bitstream_filter_init("h264_mp4toannexb");
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_container_context->p_bsfc != NULL),
                                          status, AVCU_API_STATUS_FAILURE,
                                          ("failed to initialize bitstream filter for AVC encoding type"));
        }

        p_container_context->stream_type_exists |= (uint32_t)p_stream_info->esArray[num_es_found].streamType;
        /*lint -e960 */
        DIAG_LOG_MIL(gAvcuSegmentId, ("StreamID=%d, StreamType=%s, Enc=%d, language=%s, es_duration=%d, fmt_duration=%d",
                                    p_stream_info->esArray[num_es_found].streamId,
                                    getStreamTypeToStream(p_stream_info->esArray[num_es_found].streamType),
                                    p_stream_info->esArray[num_es_found].encodingType,
                                    p_stream_info->esArray[num_es_found].language,
                                    (uint32_t)(PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->p_ffmpeg_ctx->streams[i]->duration, i)),
                                    (uint32_t)(p_container_context->p_ffmpeg_ctx->duration/1000)));

        p_stream_info->esArray[num_es_found].frame_rate = AVCU_API_FRAME_RATE_INVALID;
        if(     (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name),(input_format_name_avi)) == 0)
            &&  (p_stream_info->esArray[num_es_found].streamType == AVCU_API_STREAM_TYPE_VIDEO))
        {
            /* in case of video ES in AVI container, extract the frame rate */
            p_stream_info->esArray[num_es_found].frame_rate = (float)((float)p_container_context->p_ffmpeg_ctx->streams[i]->time_base.den / (float)p_container_context->p_ffmpeg_ctx->streams[i]->time_base.num);
            DIAG_LOG_MIL(gAvcuSegmentId, ("FRAME_RATE is set to %.3f", p_stream_info->esArray[num_es_found].frame_rate));
        }
        else if(    (p_stream_info->esArray[num_es_found].streamType == AVCU_API_STREAM_TYPE_VIDEO)
                &&  (strcmp(((p_container_context)->p_ffmpeg_ctx->iformat->name),(input_format_name_mp4)) == 0)
                &&  (p_container_context->p_ffmpeg_ctx->streams[i]->avg_frame_rate.den  != 0))
        {
            p_stream_info->esArray[num_es_found].frame_rate = (float)((float)p_container_context->p_ffmpeg_ctx->streams[i]->avg_frame_rate.num / (float)p_container_context->p_ffmpeg_ctx->streams[i]->avg_frame_rate.den);
            DIAG_LOG_MIL(gAvcuSegmentId, ("FRAME_RATE is set to %.3f", p_stream_info->esArray[num_es_found].frame_rate));
        }
        else
        {
            /* Keep Misra Happy */
            p_stream_info->esArray[num_es_found].frame_rate = AVCU_API_FRAME_RATE_INVALID;
        }


        /*lint +e960 */
        num_es_found++;
    }

    p_stream_info->esNumber = num_es_found;

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    /*
        Caller will handle the error, since this function called for both main and subt container-contexts
    */
    return status;
}

/**  @brief Select a stream info from a previously opened container context.
 *  @param[in]  p_container_context pointer to the container context.
 *  @param[in]  pSelectedStreams pointer to the selected streams
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerSelectStreamInfo(CONTAINER_CONTEXT*              p_container_context,
                                                    const AVCU_API_SELECTED_STREAM* pSelectedStreams)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerSelectStreamInfo");

    p_container_context->frame_arrived              = 0U;
    p_container_context->frame_status               = AVCU_FRAME_STATUS_NO_FRAME_PRESENT;
    p_container_context->cur_frame_time_position    = AVCU_API_TIME_STAMP_ILLEGAL;

    p_container_context->selected_streams.videoStreamId     = UNMASK_STREAM_ID(pSelectedStreams->videoStreamId,     (uint32_t)p_container_context->stream_id_mask);
    p_container_context->selected_streams.audioStreamId     = UNMASK_STREAM_ID(pSelectedStreams->audioStreamId,     (uint32_t)p_container_context->stream_id_mask);
    p_container_context->selected_streams.subtitleStreamId  = UNMASK_STREAM_ID(pSelectedStreams->subtitleStreamId,  (uint32_t)p_container_context->stream_id_mask);

    COND_CHECK_ABORT_SET_ERR_REPORT_WRN((NO_STREAM_SELECTED(p_container_context) == 0), status, AVCU_API_STATUS_NO_STREAM_SELECTED, ("Select stream info has been called with no stream selected, RECALL REQUIRED with at least 1 valid selected stream, status=%#x", status));

    /* seek will be based on video ES, unless no video ES exists */
    if(p_container_context->selected_streams.videoStreamId != AVCU_API_STREAM_ID_ILLEGAL)
    {
        p_container_context->master_stream_id = p_container_context->selected_streams.videoStreamId;
    }
    else if(p_container_context->selected_streams.audioStreamId != AVCU_API_STREAM_ID_ILLEGAL)
    {
        p_container_context->master_stream_id = p_container_context->selected_streams.audioStreamId;
    }
    else
    {
        p_container_context->master_stream_id = p_container_context->selected_streams.subtitleStreamId;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return status;
}

/**  @brief Get the data of the current read frame ( which will be one of the previously selected streams)
 *  @param[in]  p_container_context pointer to the container context.
 *  @param[out] pFrame pointer to frame to be read.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  @pre  function AVCU_SelectStreamInfo has been called.
 *
 *  The function can be called an unlimited amount of time to retrieve the current frame info, until the next call of
 *  AVCU_API_AdvanceFrame()
 */
static SYSTEM_STATUS AVCU_ContainerGetCurrentFrame( CONTAINER_CONTEXT*  p_container_context,
                                                    AVCU_API_FRAME*     pFrame)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerGetCurrentFrame");

    if ((p_container_context->frame_status == AVCU_FRAME_STATUS_NEW_FRAME_PRESENT) ||
        (p_container_context->frame_status == AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ))
    {
        /* Copy parameteres to client out param */
        pFrame->streamId     = (uint32_t)MASK_STREAM_ID((uint32_t)p_container_context->pkt.stream_index, (uint32_t)p_container_context->stream_id_mask);
        pFrame->bufferSize   = (uint32_t)p_container_context->pkt.size;
        pFrame->pBuffer      = (void*)(p_container_context->pkt.data);
        pFrame->timePosition = p_container_context->cur_frame_time_position;
        if(     (p_container_context->selected_streams.videoStreamId == UNMASK_STREAM_ID((uint32_t)p_container_context->pkt.stream_index, (uint32_t)p_container_context->stream_id_mask))
            &&  (p_container_context->is_format_v_frame_pts_accurate == AVCU_BOOL_FALSE)
            /*lint -esym(960,12.7) Suppressing Misra warning 12.7 as bitwise operator OK in this case, it's ffmpeg parameters and coding standard */
            &&  ((p_container_context->pkt.flags & AV_PKT_FLAG_KEY) == 0)) /*lint +esym(960,12.7) Re-enabling Misra warning 12.7. */
        {
            /* Some of the containers, such avi and asf, didn't handled B frame pts correctly
                so media streamer will be notified about that, in order to handle it correctly.
                For these containers only Key frame PTS will be referred as accurate value */
            pFrame->is_timeposition_accurate = 0U;
        }
        else
        {
            pFrame->is_timeposition_accurate = 1U;
        }

        p_container_context->frame_status = AVCU_FRAME_STATUS_FRAME_PRESENTED_WAS_READ;

#ifdef EXTENDED_FRAME_DEBUG
        DIAG_LOG_INFO(gAvcuSegmentId, ("Frame returned: streamId=%d, size[%d], timeStamp[%ld], key[%d], %s",
                      pFrame->streamId,
                      pFrame->bufferSize,
                      pFrame->timePosition,
                      (int)((uint32_t)p_container_context->pkt.flags & (uint32_t)AV_PKT_FLAG_KEY),
                      (pFrame->is_timeposition_accurate == 1) ? "PTS ACCURATE" : "PTS NOT ACCURATE"));
#endif
    }

    status = AVCU_API_STATUS_OK;

    return status;
}

/**  @brief Advance to the frame in time of time_target.
 *  @param[in]  p_container_context pointer to the container context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerAdvanceUntil(CONTAINER_CONTEXT* p_container_context, AVCU_API_TIME_STAMP time_target)
{
    SYSTEM_STATUS       status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerAdvanceUntil");

    p_container_context->frame_status = AVCU_FRAME_STATUS_NO_FRAME_PRESENT;

    /* time_target too early due to offset, just exit */
    COND_CHECK_ABORT_REPORT_WRN(!((p_container_context->offset > 0) && ((int32_t)time_target < p_container_context->offset)),
                                ("no frame yet due to offset, time_target = %u, offset = %ld, handle=%#x", time_target, p_container_context->offset, p_container_context->avcu_handle));

    do
    {
        status = AVCU_ContainerAdvanceFrame(p_container_context);
        if(     SYSTEM_STATUS_IS_OK(status)
            &&  ((AVCU_API_STREAM_ID)p_container_context->pkt.stream_index == p_container_context->master_stream_id)
            &&  (p_container_context->cur_frame_time_position != AVCU_API_TIME_STAMP_ILLEGAL)
            &&  (p_container_context->cur_frame_time_position  >= time_target))
        {
            break;
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Skipping frame : streamId=%d, size[%d], timeStamp[%ld]",
                                            MASK_STREAM_ID(p_container_context->pkt.stream_index, p_container_context->stream_id_mask),
                                            p_container_context->pkt.size,
                                            p_container_context->cur_frame_time_position));
        }
    }while (SYSTEM_STATUS_IS_OK(status));

    EXCEPTION_HANDLER;
    return status;
}

/**  @brief Advance to the next frame, after freeing the previously (potentially) opened frame.
 *  @param[in]  p_container_context pointer to the container context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerAdvanceFrame(CONTAINER_CONTEXT* p_container_context)
{
    int                     readStat = 0;
    SYSTEM_STATUS           status = AVCU_API_STATUS_OK;
    AVCU_API_STREAM_TYPE    pkt_stream_type = AVCU_API_STREAM_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("AVCU_ContainerAdvanceFrame");
    COND_CHECK_ABORT_SET_ERR_REPORT_WRN((NO_STREAM_SELECTED(p_container_context) == 0), status, AVCU_API_STATUS_NO_STREAM_SELECTED, ("Advance frame has been called while no stream selected, status=%#x", status));

    p_container_context->frame_status = AVCU_FRAME_STATUS_NO_FRAME_PRESENT;

    /* av_free_packet is safe for freeing packet twice ( av_free_packet resets packet's internal fields as well)
     BTW - it doesn't return a status */
    av_free_packet(&p_container_context->pkt);

    while(1)
    {
        readStat = av_read_frame(p_container_context->p_ffmpeg_ctx, &(p_container_context->pkt));
        if(readStat < 0)
        {
            if(readStat == AVERROR(EAGAIN))
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("av_read_frame returns EAGAIN, continue to read the next frame"));
                continue;
            }
            else if(readStat == AVERROR_EOF)
            {
                /* EOF reached, raise appropriate error */
                status = AVCU_API_STATUS_EOF_REACHED;
                THROW_WARN_EXCEPTION(("AVERROR_EOF error code return by av_read_frame, handle=%#x, status=%#x", p_container_context->avcu_handle, status));
            }
            else
            {
                /* Keep Misra happy */
            }

            if( HAS_VALID_DURATION(p_container_context) &&
                (   TIMESTAMP_REACH_DURATION(p_container_context->last_time_position, p_container_context)
                 || TIMESTAMP_REACH_DURATION(p_container_context->cur_frame_time_position, p_container_context)))
            {
                /* EOF reached, raise appropriate error */
                status = AVCU_API_STATUS_EOF_REACHED;
                THROW_WARN_EXCEPTION(("seems we are at EOF, handle=%#x, status=%#x", p_container_context->avcu_handle, status));
            }
            else
            {
                /* missing duration, or error occur, raise IO error */
                status = AVCU_API_STATUS_IO_ERROR;
                THROW_WARN_EXCEPTION(("error returned from av_read_frame, last_time=%d, duration=%d, handle=%#x, status=%#x", p_container_context->last_time_position, p_container_context->duration, p_container_context->avcu_handle, status));
            }
        }

        if(PKT_ES_IS_SELECTED(p_container_context))
        {
            p_container_context->frame_status = AVCU_FRAME_STATUS_NEW_FRAME_PRESENT;

            /* filter bitstream if needed */
            status = AVCU_FilterBitStream(p_container_context);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to filter bitstream, handle=%#x, status=%#x", p_container_context->avcu_handle, status));

            pkt_stream_type = convert_ffmpeg_media_type_2_avcu_stream_type(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->codec_type);
            if(!(p_container_context->frame_arrived & (uint8_t)pkt_stream_type))
            {
                /*
                  First frame arrived for pkt stream type
                    1. Update context.
                    2. In case of audio only, set 0 zero timestamp
                    3. Maintain sequece header if needed
                    4. Sign first frame after seek as key frame, in order to enforce accuracy sign of its PTS when return to the client
                */
                /*lint -esym(960,12.7) Suppressing Misra warning 12.7 as bitwise operator OK in this case, it's ffmpeg parameters and coding standard */
                p_container_context->pkt.flags |= AV_PKT_FLAG_KEY; /*lint +esym(960,12.7) Re-enabling Misra warning 12.7. */
                p_container_context->frame_arrived |= (uint8_t)pkt_stream_type;
                if ( (!(p_container_context->stream_type_exists & (uint32_t)AVCU_API_STREAM_TYPE_VIDEO))
                    && (p_container_context->stream_type_exists & (uint32_t)AVCU_API_STREAM_TYPE_AUDIO)
                    && (p_container_context->pkt.pts == FFMPEG_INVALID_PTS_VALUE))
                {
                    p_container_context->pkt.pts = (int64_t)0;
                }

                status = AVCU_MaintainSequenceHeader(p_container_context);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to filter maintain sequence header, handle=%#x, status=%#x", p_container_context->avcu_handle, status));
            }
            break;
        }
        else
        {
            /* Skipping unselected stream id packet */
#ifdef EXTENDED_FRAME_DEBUG
            DIAG_LOG_INFO(gAvcuSegmentId, ("Skipping pkt with StreamID=%d", p_container_context->pkt.stream_index));
#endif
            av_free_packet(&p_container_context->pkt);
        }
    }

    p_container_context->cur_frame_time_position = getFrameTimePosition(p_container_context);
    if(     ((AVCU_API_STREAM_ID)p_container_context->pkt.stream_index == p_container_context->master_stream_id)
        &&  (p_container_context->cur_frame_time_position != AVCU_API_TIME_STAMP_ILLEGAL)
        &&  (   (p_container_context->cur_frame_time_position > p_container_context->last_time_position)
             || (p_container_context->last_time_position == AVCU_API_TIME_STAMP_ILLEGAL)))
    {
        /* set greater time position read */
        if (p_container_context->last_time_position == AVCU_API_TIME_STAMP_ILLEGAL)
        {
            /* Keep Misra happy */
            DIAG_LOG_MIL(gAvcuSegmentId, ("Got first last_time_position, p_container_context = 0x%x, streamID = %d, position = %u",
                    p_container_context,
                    MASK_STREAM_ID(p_container_context->pkt.stream_index,p_container_context->stream_id_mask),
                    p_container_context->cur_frame_time_position));
        }
#ifdef EXTENDED_FRAME_DEBUG
        DIAG_LOG_INFO(gAvcuSegmentId, ("Update last_time_position, p_container_context = 0x%x, streamID = %d, position = %u",
                p_container_context,
                MASK_STREAM_ID(p_container_context->pkt.stream_index,p_container_context->stream_id_mask),
                p_container_context->cur_frame_time_position));
#endif
        p_container_context->last_time_position = p_container_context->cur_frame_time_position;
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    if( readStat < 0)
    {
        /* Error handling - EOF/error */
        DIAG_LOG_WARN(gAvcuSegmentId, ("av_read_frame returns error<%s> - ret_stat<%#x>", strerror(-readStat), status));
    }
    return status;
}

/**  @brief Seek the container context to the given timestamp.
 *  @param[in]  p_container_context pointer to the container context.
 *  @param[in]  position position to seek to, relative to the video stream
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_ContainerSeek(CONTAINER_CONTEXT* p_container_context, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_OK;
    int64_t         aligned_position = 0;
    int             ret = 0;
    int             seek_flag = 0; /* default value is to look for key frame */
    int64_t         target_byte_position = 0;
    int             eof_flag = 0;


    DIAG_DECLARE_FUNCTION("AVCU_ContainerSeek");

    if( HAS_VALID_DURATION(p_container_context) &&
        TIMESTAMP_REACH_DURATION(position, p_container_context))
    {
        /*
          In case the time requested was beyond EOF, or inside threshold window to the EOF,
          using the regular mechanism of looking for Key frame, may cause failure of ffmpeg seek command,
          due to missing Key frame / time given that is before EOF, but after the last Key frame.

          In this case, as agreed by architects, the AVCU shall seek to EOF-threshold_value, and look to any frame
          and we will notify the client about it, with an error code of EOF.
        */
        if(p_container_context->duration > p_container_context->eof_threshold_value)
        {
            DIAG_LOG_WARN(gAvcuSegmentId,
                  ("Seek position[%d] + threshold[%d] is beyond EOF[%d], set position as duration-threshold, and set flags to any frame",
                  position, p_container_context->eof_threshold_value, p_container_context->duration));

            seek_flag = AVSEEK_FLAG_ANY;
            eof_flag = 1;
            position = (p_container_context->duration - p_container_context->eof_threshold_value);
        }
        else
        {
            /*
              In case file duration is smaller than threshold value, we can't return EOF when seeking to BOF
              because media streamer seek to 0 positoin when starting playback, and it will cause playback failure
              So we are making the following logic in this case
                If the position is greater than 0
                    We will reset it to 0 and sent EOF error code
                But if the positoin is equal to 0
                    We will reset it to 0 and and not return EOF error code (but OK status code)
            */
            if(position > 0U)
            {
                seek_flag = AVSEEK_FLAG_ANY;
                eof_flag = 1;
            }

            position = 0U;
        }
    }

    /* av_free_packet is safe for freeing packet twice ( av_free_packet resets packet's internal fields as well)
     BTW - it doesn't return a status */
    av_free_packet(&p_container_context->pkt);
    memset(&p_container_context->pkt, 0, sizeof(AVPacket));

    /* reset greater time position read  */
    p_container_context->last_time_position = AVCU_API_TIME_STAMP_ILLEGAL;

    /* force  AVCU_API_GetCurrentFrame to read frame after seek */
    p_container_context->frame_status               = AVCU_FRAME_STATUS_NO_FRAME_PRESENT;
    p_container_context->cur_frame_time_position    = AVCU_API_TIME_STAMP_ILLEGAL;

    /* reset frame arrived bit field */
    p_container_context->frame_arrived              = 0U;

    /* make the required computation and perform the seek request */
    if(p_container_context->use_heuristic_seek == AVCU_BOOL_TRUE)
    {
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_container_context->bytes_per_millisecond != 0), status, AVCU_API_STATUS_NOT_SUPPORTED, ("seek not supported due to missing information, status=%#x", status));

        /*lint -e524 */ /*lint -e960 */
        /* Loss of precision and variables type mismatch are not a problem when computing location heuristically */
        target_byte_position = (int64_t)(p_container_context->bytes_per_millisecond * (double)position);
        /*lint +e524 */ /*lint +e960 */

        ret = av_seek_frame(p_container_context->p_ffmpeg_ctx, (int)(p_container_context->master_stream_id), target_byte_position, AVSEEK_FLAG_BYTE);
        if (ret < 0)
        {
            /* error occur, raise IO error */
            status = AVCU_API_STATUS_IO_ERROR;
            STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(status, status, AVCU_API_STATUS_IO_ERROR, ("seek to byte<%lld> failed, with invalid duration, handle=%#x, status=%#x", target_byte_position, p_container_context->avcu_handle, status));
        }
    }
    else
    {
        /* Adjust position to offset, make sure result not negative */
        if ( (p_container_context->offset > 0) && ((AVCU_API_TIME_OFFSET)position < p_container_context->offset) )
        {
            position = 0U;
        }
        else
        {   /*lint -e960 */
            /* offset can be safely converted to unsigned.
               It is not made to contain a value that might loose data in conversion */
            position -= p_container_context->offset;
        }   /*lint +e960 */

        /* convert AVCU timestamp to master stream id pkt pts time_base units */
        aligned_position = AVCU_TIMESTAMP_TO_PKT_PTS(p_container_context, position, p_container_context->master_stream_id);

        /* Add start pts if needed & exists */
        if( (p_container_context->is_time_position_relative_to_first_frame_time == AVCU_BOOL_TRUE)
            && (STREAM_START_PTS(p_container_context, p_container_context->master_stream_id) != FFMPEG_INVALID_PTS_VALUE) )
        {
            aligned_position += STREAM_START_PTS(p_container_context, p_container_context->master_stream_id);
        }

        DIAG_LOG_INFO(gAvcuSegmentId, ("aligned_position: %lld [ms]", aligned_position));

        /* Update the seek_flag with the provided seek direction
            without touching the edge cases (where the seek flag was already set to AVSEEK_FLAG_ANY)
        */

        if (!(seek_flag & AVSEEK_FLAG_ANY))
        {
            /* */
            if(direction == AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY)
            {
                seek_flag = seek_flag | AVSEEK_FLAG_BACKWARD;
            }
            else if (direction == AVCU_API_SEEK_DIRECTION_CURRENT)
            {
                seek_flag = seek_flag | AVSEEK_FLAG_ANY;
            }
            else
            {
                /* Keep Misra happy */
            }
        }
        ret = av_seek_frame(p_container_context->p_ffmpeg_ctx, (int)(p_container_context->master_stream_id), aligned_position, seek_flag);
        if (ret < 0)
        {
            if (ret == AVERROR_EOF)
            {
                eof_flag = 1;
                RAISE_REPORT_WRN(("seek to time<%lld> failed. seems like seek reached EOF.", aligned_position));
            }
            else
            {
                /* missing duration, or error occur, raise IO error */
                status = AVCU_API_STATUS_IO_ERROR;
                STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(status, status, AVCU_API_STATUS_IO_ERROR, ("seek to time<%lld> failed, with invalid duration, handle=%#x, status=%#x", aligned_position, p_container_context->avcu_handle, status));
            }
        }
    }

    if(eof_flag)
    {
        /*
          seek was requested inside threshold window/after EOF,
          raised appropriate error code to the client
        */
        status = AVCU_API_STATUS_EOF_REACHED;
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }

    EXCEPTION_HANDLER;
    return status;
}

/**  @brief calculate current frame time position in ms.
 *  @param[in]  p_container_context pointer to the container context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 *
 *  @pre  function AVCU_CreateContext has been called.
 */
static AVCU_API_TIME_STAMP getFrameTimePosition(const CONTAINER_CONTEXT* p_container_context)
{
    AVCU_API_TIME_STAMP     timePosition = 0U;
    int64_t                 aligned_pts = 0;

    DIAG_DECLARE_FUNCTION("getFrameTimePosition");

    if (p_container_context->pkt.pts == FFMPEG_INVALID_PTS_VALUE)
    {
        timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
    }
    else
    {
        if( (p_container_context->is_time_position_relative_to_first_frame_time == AVCU_BOOL_TRUE)
            && (STREAM_START_PTS(p_container_context, p_container_context->master_stream_id) != FFMPEG_INVALID_PTS_VALUE))
        {
            /* Reduce initial pts value from given pkt.pts */
            if(p_container_context->pkt.pts >= STREAM_START_PTS(p_container_context, p_container_context->master_stream_id))
            {
                /* reduce start pts from pkt.pts, even if they are equals, since fitst pts in the stream is actually 0 */
                aligned_pts = p_container_context->pkt.pts - STREAM_START_PTS(p_container_context, p_container_context->master_stream_id);
            }
            else
            {
                /* eliminate negative timestamp value */
                aligned_pts = FFMPEG_INVALID_PTS_VALUE;
            }
            timePosition = PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, aligned_pts, p_container_context->pkt.stream_index);

        }
        else    /* First PTS arrived */
        {
            timePosition = PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->pkt.pts, p_container_context->pkt.stream_index);
        }

        /* Adjust to the offset, make sure timePosition is not negative */
        /*lint -e960 */
        /* offset can be safely converted to unsigned.
           It is not made to contain a value that might loose data in conversion */
        if ( (p_container_context->offset < 0) && (timePosition < (AVCU_API_TIME_STAMP)(-p_container_context->offset)) )
        /*lint +e960 */
        {
            timePosition = AVCU_API_TIME_STAMP_ILLEGAL;
        }
        else
        {
            /*lint -e960 */
            /* offset can be safely converted to unsigned.
               It is not made to contain a value that might loose data in conversion */
            timePosition = timePosition + p_container_context->offset;
            /*lint +e960 */
        }

    }
    return timePosition;
}

/**  @brief calculate container context duration.
 *  @param[in]  p_container_context pointer to the container context to calculate duration for.
 *  @retval NONE.
 *
 *  @pre  function AVCU_CreateContext has been called.
 */
static void AVCU_GetFileDuration(CONTAINER_CONTEXT *p_container_context)
{
    uint32_t i = 0U;
    AVCU_API_TIME_STAMP         tmp_duration = 0U;
    AVCU_API_TIME_STAMP         selected_duration = 0U;
    AVCU_API_TIME_STAMP         master_id_duration = 0U;

    DIAG_DECLARE_FUNCTION("AVCU_GetFileDuration");

    COLLECT_DURATION_PARAMETERS(p_container_context);

    /* try to use duration from container headers */
    /*lint -e960 */
    /* no signed unsigned mismatch between timestamp and pts values */
    selected_duration = (AVCU_API_TIME_STAMP)(p_container_context->p_ffmpeg_ctx->duration/(int64_t)1000);
    /*lint +e960 */

    /*
      Since the container may have duration that is greater then actual, take smaller duration if exists in ES's
    */
    {
        master_id_duration = PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->p_ffmpeg_ctx->streams[p_container_context->master_stream_id]->duration, p_container_context->master_stream_id);

        if( ((master_id_duration != 0U) &&
            (   (selected_duration == 0U) ||
                (master_id_duration < selected_duration))))
        {
            /*
              Replace selected duration in two cases
                1. Duration isn't exists in container headers.
                2. Master stream duration exists and smaller then container duration
            */
            DIAG_LOG_MIL(gAvcuSegmentId, ("selected_duration[%d] replaced by master stream id[%d] duration[%d]", selected_duration, p_container_context->master_stream_id, master_id_duration));
            selected_duration = master_id_duration;
        }

        if(master_id_duration == 0U)
        {
            /*
              Override duration from other ES, ONLY if duration of master stream is invalid
            */
            for(i=0U; (i<p_container_context->p_ffmpeg_ctx->nb_streams); i++)
            {
                if(i == p_container_context->master_stream_id)
                {
                    /* we've already try the master context, continue to the next ES */
                    continue;
                }
                else
                {

                    tmp_duration = PKT_PTS_TO_AVCU_TIMESTAMP(p_container_context, p_container_context->p_ffmpeg_ctx->streams[i]->duration, i);
                    if(     ((tmp_duration != 0U) &&
                             (p_container_context->p_ffmpeg_ctx->streams[i]->codec->codec_type != AVMEDIA_TYPE_SUBTITLE)) &&
                            ((selected_duration == 0U) ||
                            (tmp_duration < selected_duration)))
                    {
                        /*
                          ES duration is valid, replace selected duration in two cases
                            1. Duration is invalid.
                            2. Other ES duration is smaller then previous.
                        */
                        DIAG_LOG_MIL(gAvcuSegmentId, ("selected_duration[%d] replaced by stream id[%d] duration[%d]", selected_duration, i, tmp_duration));
                        selected_duration = tmp_duration;
                    }
                }
            }
        }

        COND_CHECK_REPORT_WRN((selected_duration != 0U), ("sample duration didn't set !!!"));
        p_container_context->duration = selected_duration;

    }

    return;
}

/**  @brief calculate container average bitrate.
 *  @param[in]  p_container_context pointer to the container context to calculate Avg bit rate for.
 *  @retval NONE.
 *
 *  @pre  function AVCU_CreateContext has been called.
 */
static void AVCU_CalculateAvgByteRate(CONTAINER_CONTEXT *p_container_context)
{
    int64_t file_size;

    DIAG_DECLARE_FUNCTION("AVCU_CalculateAvgByteRate");

    file_size = FFMPEG_AVIO_SIZE(p_container_context->p_ffmpeg_ctx->pb);
    if((file_size > (int64_t)0) && (p_container_context->duration > 0U))
    {
        p_container_context->bytes_per_millisecond = (double)((double)file_size/(double)p_container_context->duration);
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("file_size[%lld], p_container_context->duration[%lld], p_container_context->bytes_per_millisecond[%lf]",
                                  file_size,
                                  p_container_context->duration,
                                  p_container_context->bytes_per_millisecond));

    return;
}


/**  @brief Insert start sequence to the packet read, in case it is reauired.
            will be called only for the first frame read(Or after seek)
 *  @param[in]  p_container_context pointer to the container context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_MaintainSequenceHeader(CONTAINER_CONTEXT* p_container_context)
{
    uint8_t        *pkt_data = NULL;
    uint32_t        pkt_data_len = 0U;
    SYSTEM_STATUS   status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_MaintainSequenceHeader");
#if LIBAVCODEC_VERSION_MAJOR >= 58
    if(IS_PKT_ENCODING_TYPE_EQ(p_container_context, AV_CODEC_ID_MPEG4))
#else
    if(IS_PKT_ENCODING_TYPE_EQ(p_container_context, CODEC_ID_MPEG4))
#endif
    {
        /*
          MPEG4_P2 require insertion of start sequence from extra data
        */
        if(HAS_VALID_EXTRADATA(p_container_context, p_container_context->pkt.stream_index))
        {
            pkt_data_len = (uint32_t)(p_container_context->pkt.size) + (uint32_t)(((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->extradata_size);
            pkt_data = (uint8_t*)av_malloc(pkt_data_len);

            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pkt_data != NULL), status, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate packet buffer, status=%#x", status));

            /* Insert sequence header before data */
            memcpy(pkt_data,
                  ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->extradata,
                  (size_t)((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->extradata_size);

            /* copy es data from initial pkt buffer*/
            memcpy(pkt_data + ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->extradata_size,
                   p_container_context->pkt.data,
                   (size_t)p_container_context->pkt.size);

            /* free initial pkt data buffer */
            av_free(p_container_context->pkt.data);

            DIAG_LOG_MIL(gAvcuSegmentId, ("Start sequence insertion(extradata) for MP4P2 initial frame"));

            /* set new pkt data variables */
            p_container_context->pkt.data = pkt_data;
            p_container_context->pkt.size = (int)pkt_data_len;
        }
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return status;
}

/**  @brief  filter current context pkt
 *   @param[in] p_context   pointer to context to reset.
 *   @retval void.
 */
static SYSTEM_STATUS AVCU_FilterBitStream(CONTAINER_CONTEXT* p_container_context)
{
    int ret = 0;
    uint8_t *new_data = NULL;
    int   new_size = 0;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_FilterBitStream");
#if LIBAVCODEC_VERSION_MAJOR >= 58
    if((p_container_context->p_bsfc != NULL)
        &&  IS_PKT_ENCODING_TYPE_EQ(p_container_context, AV_CODEC_ID_H264))
#else
    if((p_container_context->p_bsfc != NULL)
        &&  IS_PKT_ENCODING_TYPE_EQ(p_container_context, CODEC_ID_H264))
#endif
    {
        /*lint -e960 */
        /* casting needed for passing int is_key_frame in last parmeter */
        ret = av_bitstream_filter_filter(p_container_context->p_bsfc,
                     (AVCodecContext *)(p_container_context->p_ffmpeg_ctx)->streams[p_container_context->pkt.stream_index]->codec,
                     NULL,
                     &new_data , &new_size,
                     p_container_context->pkt.data, p_container_context->pkt.size,
                     (int)((uint32_t)p_container_context->pkt.flags & (uint32_t)AV_PKT_FLAG_KEY));
        /*lint +e960 */

        if(ret < 0)
        {
            /* error occurs while filtering */
            status = AVCU_API_STATUS_FAILURE;
        }
        else if(ret == 0)
        {
            /* nothing has been done */
        }
        else
        {
            /*
                content has been changed in filtering,
                free previous buffer. and replace pkt buffer with updated buffer
            */
            av_free(p_container_context->pkt.data);
            p_container_context->pkt.data = new_data;
            p_container_context->pkt.size = new_size;
        }
    }
#if LIBAVCODEC_VERSION_MAJOR >= 58
    else if(    IS_PKT_ENCODING_TYPE_EQ(p_container_context, AV_CODEC_ID_AAC)
            &&  HAS_VALID_EXTRADATA(p_container_context, p_container_context->pkt.stream_index))
#else
    else if(    IS_PKT_ENCODING_TYPE_EQ(p_container_context, CODEC_ID_AAC)
            &&  HAS_VALID_EXTRADATA(p_container_context, p_container_context->pkt.stream_index))
#endif
    {
        uint8_t  *frame_buf;
        uint32_t frame_len = (uint32_t)p_container_context->pkt.size + AVCU_ADTS_HEADER_SIZE;


        /*lint -esym(960,10.5) */
        /*Suppressing Misra warning 10.5 as all left shifts below has been verified */
        if(!p_container_context->is_adts_obtained)
        {
            /* build constand header bytes once  . . . */
            uint8_t aac_profile = 0U;
            uint8_t smpl_freq_indx = 0U;
            uint8_t chan_config = 0U;
            uint8_t *p_audio_specific_config = ((AVFormatContext *)(p_container_context->p_ffmpeg_ctx))->streams[p_container_context->pkt.stream_index]->codec->extradata;


            aac_profile =       ((p_audio_specific_config[0] & 0xF1U) >> 3U) - 1U;
            smpl_freq_indx =    (((p_audio_specific_config[0] & 0x07U) << 1U) | ((p_audio_specific_config[1] & 0x80U) >> 7U));
            chan_config =       (p_audio_specific_config[1] & 0x71U) >> 3U;

            DIAG_LOG_MIL(gAvcuSegmentId, ("AAC ADTS header params : aac_profile[%2x] smp_freq[%2x] chan_config[%2x]\n",
                                          aac_profile, smpl_freq_indx, chan_config));

            memset(p_container_context->adts_hdr, 0, AVCU_ADTS_HEADER_SIZE);
            /*
              building adts header -
              For more information about it see http://wiki.multimedia.cx/index.php?title=ADTS
            */
            p_container_context->adts_hdr[0] = 0xFFU;                               /* sync word                - most significant word*/
            p_container_context->adts_hdr[1] = (0x0FU << 4U);                       /* sync word                - least byte */
                                                                                    /* layer                    - always 0, no need to set it */
            p_container_context->adts_hdr[1] |= 1U;                                 /* protection absent        - set, CRC don't exists */
            p_container_context->adts_hdr[2] = ((aac_profile & 0x03U) << 6U);       /* profile                  - set accordingly */
            p_container_context->adts_hdr[2] |= ((smpl_freq_indx & 0x0FU) << 2U);   /* sampling frequency       - set accordingly */
                                                                                    /* private stream           - always 0, no need to set it */
            p_container_context->adts_hdr[2] |= ((chan_config & 0x04U) >> 2U);      /* channel configuration    - most significant bit - set accordingly */
            p_container_context->adts_hdr[3] = ((chan_config & 0x03U) << 6U);       /* channel configuration    - least significant 2 bits - set accordingly */
                                                                                    /* originality              - always 0, no need to set it */
                                                                                    /* home                 - always 0, no need to set it */
                                                                                    /* copyrighted stream       - always 0, no need to set it */
                                                                                    /* copyright start          - always 0, no need to set it */

            p_container_context->is_adts_obtained = 1U;
        }

        /* edit header variables */
        p_container_context->adts_hdr[3] &= 0xFCU;                          /* reset most significant 2 bits of frame length */
        p_container_context->adts_hdr[3] |= (uint8_t)((frame_len & 0x1800U) >> 11U);    /* frame length         - most significant 2 bits - set accordingly */
        p_container_context->adts_hdr[4] = (uint8_t)((frame_len & 0x07F8U) >> 3U);      /* frame length         - mid significant 8 bits - set accordingly */
        p_container_context->adts_hdr[5] = (uint8_t)((frame_len & 0x0007U) << 5U);      /* frame length         - least significant 3 bits - set accordingly */
        p_container_context->adts_hdr[5] |= (uint8_t)((0x07FFU & 0x07C0U) >> 6U);       /* buffer fullness          - most significant 6 bits -set accordingly */
        p_container_context->adts_hdr[6] = (uint8_t)((0x07FFU & 0x003FU) << 2U);        /* buffer fullness          - lest significant 5 bits -set accordingly */
                                                                            /* number of AAC frames - always 0, no need to set it */

        /*lint -esym(960,10.5) */
        /* Re-enabling Misra warning 10.5. */

        frame_buf = (uint8_t*)av_malloc(frame_len);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((frame_buf != NULL), status, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate frame buffer size[%d], status=%#x", frame_len, status));

        memcpy(frame_buf, p_container_context->adts_hdr, AVCU_ADTS_HEADER_SIZE);
        memcpy(&(frame_buf[AVCU_ADTS_HEADER_SIZE]), p_container_context->pkt.data, (uint32_t)p_container_context->pkt.size);

        av_free(p_container_context->pkt.data);
        p_container_context->pkt.data = frame_buf;
        p_container_context->pkt.size = (int)frame_len;
    }
    else
    {
        /* Keep Misra happy */
    }

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return status;
}

/**  @brief  Set the main context stream info capabilities. by the file index information and the dlna profile/http headers.
 *   @param[in] p_context   pointer to context to set the capabilities.
 *   @retval status.
 */
static SYSTEM_STATUS AVCU_SetContextCaps(AVCU_HORIZONTAL_CONTEXT *p_context)
{

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("AVCU_SetContextCaps");

    STREAM_INFO_CONTENT_CAPS(p_context) = AVCU_API_CONTEXT_CAPS_CONTAINER_NONE;

    if (p_context->server_caps & AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED)
    {
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_HTTP_RANGE;
    }

    /* WP2611 3.3.3.1.6 Alway set with no conditions */
    STREAM_INFO_CONTENT_CAPS(p_context) |= ( AVCU_API_CONTEXT_CAPS_TM_FORWARD_SLOW |
                                             AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH );

    CONTAINER_CONTEXT *p_container_context = &(p_context->main_container);
    COND_CHECK_ABORT_REPORT_ERR((p_container_context != NULL),("failed to retrieve AVCU main context"));

    if ( IS_DEMUXER_NAME_EQUAL(p_container_context, input_format_name_ps) ||
         IS_DEMUXER_NAME_EQUAL(p_container_context, input_format_name_ts) )
    {
        /*mpegts and mpegps (name is mpeg) supports seek by using the heuristic seek */
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK;
    }
    else if( strstr(DEMUXER_LONG_NAME(p_container_context), input_format_name_pcm)!= NULL )
    {
        /* all pcm files support seek*/
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK;
    }
    else if((STREAM_INPUT_FORMAT(p_context)->flags & AVFMT_SEEK_ENABLED) != 0U)
    {
        /*
           All other containers will be depend on the new ffmpeg seek enable flag
           for NDS parsesrs - it is set by them in the ffmpeg wrap.
           for ffmpeg avi - change done in avidec.c it is maintained by us
           other ffmpeg demuxers - by default ARE NOT supporting seek functionality,
           unless the seek enable flag will be maintain by us
        */
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK;
    }
    else
    {
        /* files that don't support seek. e.g. flv, wav, swf, mp3
            or containers that usually support seek,  but the file doesn't contain the needed index information (the AVFMT_SEEK_ENABLED is not on) */
        DIAG_LOG_MIL(gAvcuSegmentId, ("seek is not supported for container [%s]", DEMUXER_NAME(p_container_context)));
    }

    /* WP2611 3.3.3.1.7 Support FF unlimited and rewind unlimited if range and seek are supported or time range is supported.
                                 For now time range IS NOT supported.
    */
    if ( (  (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_HTTP_RANGE ) &&
             (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK )
          ) ||
         (  (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE ) )
       )
    {
        STREAM_INFO_CONTENT_CAPS(p_context) |=  ( AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED |
                                                  AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED );
    }

    /* WP2611 3.3.3.1.8 */
    if ( (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH) ||
         (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED))
    {
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X;
    }

    /* WP2611 3.3.3.1.9 support pause if range or time range or http stall is supported
        AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE and
                   AVCU_API_CONTEXT_CAPS_HTTP_STALL
                   ARE NOT supported for now
    */
    if ( (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_HTTP_RANGE) ||
         (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE)||
         (STREAM_INFO_CONTENT_CAPS(p_context) & AVCU_API_CONTEXT_CAPS_HTTP_STALL))

    {
        STREAM_INFO_CONTENT_CAPS(p_context) |= AVCU_API_CONTEXT_CAPS_TM_PAUSE;
    }
    DIAG_LOG_MIL(gAvcuSegmentId, ("STREAM_INFO content caps is set to [0x.%x]", STREAM_INFO_CONTENT_CAPS(p_context)));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return status;
}

#ifndef NDS_BUILD_SYSTEM_FUSION
#ifdef AVCU_STOP_DOWNLOAD
void AVCU_API_Stop_Download()
{
    DIAG_DECLARE_FUNCTION("AVCU_API_Stop_Download");
    AVCU_HTTP_Stop_Download();
}
#endif
#endif

/** @brief parse DRM query strings from a URL
 */
static void parse_drm_query_strings_from_url(char * url_path, uint32_t url_length)
{
    char * p_val;
    char * p_query;
    uint32_t val_len;
    uint32_t remainder_len;
    uint32_t i;
    const char * drm_query_strings[] = {VGC_ASSET_ID, VGC_TOKEN_ID};
    bool trim_following_ampersand;

    DIAG_DECLARE_FUNCTION("parse_drm_query_strings_from_url");

    /* remove any DRM-related params from the URL if there are any */

    if (strstr(url_path, "?") != NULL)
    {
        for (i = 0U; i < (sizeof(drm_query_strings) / sizeof(drm_query_strings[0])); i++)
        {
            trim_following_ampersand = false;
            get_next_url_param(url_path, drm_query_strings[i], (const char **)&p_val, &val_len);
            if(p_val != NULL)
            {
                /* If we have found a query string that matches those in
                 * drm_query_strings we will cut it out of the URL,
                 * leaving other query strings behind. i
                 * First, get the pointer to the start of the query string - p_val
                 * points to the first character after the "=".
                 * If the query string is the first in the URL we want to
                 * preserve the '?' so that we can parse the rest of the strings
                 * from it, and delete a following '&'. Otherwise we want to delete
                 * a preceeding '&'*/
                p_query = p_val - strlen(drm_query_strings[i]) - 1U;
                /* Calculate the length of the URL from the end of the query
                 * string to the end of the URL. */
                remainder_len = strlen(url_path) - ((p_val - url_path) + val_len);
                /* Check if we need to delete the preceeding or following character
                 * along with the query string. If the preceeding character is '?'
                 * we only delete it if the query string is the last thing in the
                 * URL. */
                if ((p_query[0] == '?') && (remainder_len != 0U))
                {
                    p_query++;
                    if (*(p_val + val_len) == '&')
                    {
                        trim_following_ampersand = true;
                    }
                }
                /* Cut and shut the url to chop out the query string and its
                 * value - we use memmove as we are doing an in-place copy
                 * of overlapping regions.
                 * We need to ensure we copy the null terminator at the end
                 * of the string as well, otherwise we get some weird looking
                 * remainders */
                if (trim_following_ampersand)
                {
                    (void)memmove(p_query, (p_val + val_len + 1U), remainder_len);
                }
                else
                {
                    (void)memmove(p_query, (p_val + val_len), remainder_len + 1U);
                }
            }
        }

    }
    DIAG_LOG_INFO(gAvcuSegmentId, ("URI after filtering is %s",url_path));
}

static void get_next_url_param(char          *p_url,
                               const char    *var,
                               const char   **p_val,
                               uint32_t      *p_val_len)
{
    char       * l_start_param_address = NULL;
    char       * l_next_parm_address   = NULL;
    char       * l_val                 = NULL;
    uint32_t     l_val_len             = 0U;

    DIAG_DECLARE_FUNCTION("get_next_url_param");

    p_url = strstr(p_url, "?");
    if (p_url != NULL)
    {
        p_url++; /* Do not need to check for '?' if skipping past it on the URI */

        l_start_param_address = (char *)strstr(p_url, var);
        if (l_start_param_address == p_url)
        {
            /* No characters before the match, must be valid match */
            l_val = l_start_param_address + strlen(var);
        }
        else
        {
            /* (l_start_param_address == NULL) --> implies var could not be found */
            /* (l_start_param_address > param_string) --> implies that there is a potential greedy match */
            while (l_start_param_address != NULL)
            {
                if ((l_start_param_address[-1] == '&') ||
                    (l_start_param_address[-1] == '?'))
                {
                    l_val = l_start_param_address + strlen(var);
                    break; /* something sensible found, stop the search for var */
                }
                else
                {
                    /*
                     * Matching something with a previous character other than sep is greedy,
                     * consider that "<sep>st=..." could match incorrectly against "<sep>manifest=...",
                     * so keep going as a more sensible match may exist
                     */
                }
                l_start_param_address = (char *)strstr(l_start_param_address + 1, var);
            }
        }

        if (l_start_param_address != NULL)
        {
            l_next_parm_address = index(l_val, '&');
            if (l_next_parm_address != NULL)
            {
                l_val_len = (unsigned int)(l_next_parm_address - l_val);
            }
            else
            {
                /* This is the last param in string */
                l_val_len = (unsigned int)strlen(l_val);
            }
            *p_val_len = l_val_len;

            *p_val = l_val;
        }
        else
        {
            *p_val     = NULL;
            *p_val_len = 0;
            DIAG_LOG_INFO(gAvcuSegmentId, ("variable `%s' isn't present in params string", var));
        }
    }
    else
    {
        *p_val     = NULL;
        *p_val_len = 0;
        DIAG_LOG_INFO(gAvcuSegmentId, ("variable `%s' isn't present in params string", var));
    }
}

static void cdm_session_callback(
        AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
        const void *userData,
        AVCU_CDM_API_EventType eventType,
        const uint8_t *eventData,
        uint32_t eventLen)
{
    // TODO - Look up the context that this callback is for, and
    // do something meaningful with the event.
}


/**  @brief  generate subtitles filename from the source filename
 *   @param[in]  source_vid The source video filename
 *   @param[out] source_srt The subtitles filename
 *   @retval void.
 */
static void generate_subtitles_filename(const char* source_vid, char* source_srt)
{
    char *p_dot;
    char *p_slash;
    char srt_extention[] = {'.', 's', 'r', 't', '\0'};

    /* +1 for copying the string null terminator */
    strncpy(source_srt, source_vid, strlen(source_vid) + 1U);

    p_dot = strrchr(source_srt, '.');
    p_slash = strrchr(source_srt, '/');

    /*lint -e946*/ /* pointers arithmetic is safe */
    /*lint -e613 */ /* pointers can be eq to NULL in this arithmetic logic */
    if(p_dot < p_slash)
    /*lint +e946*/ /*lint -e613 */
    {
        /* srt extension can be added only after the last slash character  */
        p_dot = NULL;
    }

    /* If no file extension, just add the srt extension */
    if (!p_dot)
    {
        p_dot = source_srt+strlen(source_srt);
    }

    strncpy (p_dot, srt_extention, sizeof(srt_extention));      /* Add the ".srt" extension */
}

/**  @brief  reset given context
 *   @param[in] p_context   pointer to context to reset.
 *   @retval void.
 */
static void reset_context (AVCU_CONTEXT *p_ctx)
{
    switch (p_ctx->type)
    {
    case AVCU_CONTEXT_TYPE_HORIZONTAL:
        reset_horizontal_context(&(p_ctx->ctx.horizontalContext));
        break;
    case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
        reset_frame_injection_context(&(p_ctx->ctx.frameInjectionContext));
        break;
    case AVCU_CONTEXT_TYPE_DOWNLOAD:
        reset_download_context(&(p_ctx->ctx.downloadContext));
        break;
    default:
        break;
    }
    p_ctx->type                     = AVCU_CONTEXT_TYPE_UNDEF;
    p_ctx->is_in_use                = AVCU_BOOL_FALSE;
    p_ctx->self_handle              = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    p_ctx->source_url               = NULL;
    p_ctx->user_data                = NULL;
    p_ctx->error_notify_func        = NULL;
    p_ctx->error_notify_func_ex   = NULL;
    p_ctx->statistics_notify_func   = NULL;
    p_ctx->new_period_update_func = NULL;
    p_ctx->new_period_async_stream_select_func = NULL;
    p_ctx->get_last_displayed_pts_func = NULL;
    p_ctx->asset_info_notify_func   = NULL;
    p_ctx->is_stalled               = AVCU_BOOL_FALSE;
}

static void reset_horizontal_context (AVCU_HORIZONTAL_CONTEXT *p_context)
{
    memset(p_context, 0, sizeof(AVCU_HORIZONTAL_CONTEXT));

    reset_container_context(&p_context->main_container);
    reset_container_context(&p_context->subt_container);

    p_context->streaming_started = AVCU_BOOL_FALSE;
    p_context->notified_error = AVCU_API_STATUS_OK;
}

static void reset_frame_injection_context (AVCU_FRAME_INJECTION_CONTEXT *p_context)
{
    if(p_context->session != NULL)
    {
        p_context->session->ctx = NULL;
    }
    memset(p_context, 0, sizeof(AVCU_FRAME_INJECTION_CONTEXT));
    p_context->video_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    p_context->valid_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
}

static void reset_download_context (AVCU_DOWNLOAD_CONTEXT *p_context)
{
    if(p_context->session != NULL)
    {
        p_context->session->ctx = NULL;
    }
    (void)memset_s(p_context, sizeof(AVCU_DOWNLOAD_CONTEXT), 0, sizeof(AVCU_DOWNLOAD_CONTEXT));
}

static void reset_container_context (CONTAINER_CONTEXT *p_container_context)
{
    p_container_context->selected_streams.audioStreamId     = AVCU_API_STREAM_ID_ILLEGAL;
    p_container_context->selected_streams.videoStreamId     = AVCU_API_STREAM_ID_ILLEGAL;
    p_container_context->selected_streams.subtitleStreamId  = AVCU_API_STREAM_ID_ILLEGAL;

    p_container_context->duration                           = AVCU_API_TIME_STAMP_ILLEGAL;
    p_container_context->last_time_position                 = AVCU_API_TIME_STAMP_ILLEGAL;
    p_container_context->cur_frame_time_position            = AVCU_API_TIME_STAMP_ILLEGAL;

    p_container_context->avcu_handle                        = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    p_container_context->use_heuristic_seek                 = AVCU_BOOL_FALSE;
    p_container_context->is_format_v_frame_pts_accurate         = AVCU_BOOL_FALSE;
}
static SYSTEM_STATUS store_current_context_handle(uint32_t *p_handle)
{
    DIAG_DECLARE_FUNCTION("store_current_context_handle");
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    if(p_handle != NULL)
    {
        g_current_session_handle = *p_handle;
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

static SYSTEM_STATUS retrieve_current_context_handle(uint32_t *p_handle)
{
    DIAG_DECLARE_FUNCTION("retrieve_current_context_handle");
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    if(p_handle != NULL)
    {
        *p_handle = g_current_session_handle;
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

SYSTEM_STATUS get_current_video_resolution(uint32_t *width, uint32_t *height)
{
    DIAG_DECLARE_FUNCTION("get_current_video_resolution");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t handle = 0;
    AVCU_CONTEXT *p_context = NULL;
    if(AVCU_API_STATUS_OK == retrieve_current_context_handle(&handle))
    {
        if(handle)
        {
            if(AVCU_API_STATUS_OK == retrieve_context_from_handle(handle, &p_context))
            {
                if(p_context != NULL)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Curr video width %d Curr video height %d ",p_context->curr_vid_res.width,p_context->curr_vid_res.height));
                    *width = p_context->max_vid_res.width;
                    *height = p_context->max_vid_res.height;
                    status = AVCU_API_STATUS_OK;
                }
            }
        }
    }
    return status;

}

/**  @brief  set the current Best Effort policy for netflix HDCP copy protection in the context handler
 *   @param[in] isBestEffort   holds whether the current playback has applied BestEffort policy for HDCP or not.
 *   @retval SYSTEM_STATUS if we set the value correctly in the contect handler.
 */
SYSTEM_STATUS set_current_besteffort(BOOLEAN isBestEffort)
{
    DIAG_DECLARE_FUNCTION("set_current_besteffort");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t handle = 0;
    AVCU_CONTEXT *p_context = NULL;
    if(AVCU_API_STATUS_OK == retrieve_current_context_handle(&handle))
    {
        if(handle)
        {
            if(AVCU_API_STATUS_OK == retrieve_context_from_handle(handle, &p_context))
            {
                if(p_context != NULL)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Curr video besteffort value %d ",isBestEffort));
                    p_context->is_besteffort_set = isBestEffort;
                    status = AVCU_API_STATUS_OK;
                }
            }
        }
    }
    return status;

}

/**  @brief  set the current OPL for Netflix HDCP copy protection in the context handler
 *   @param[in] netflixOPL   holds the OPL level for current playback .
 *   @retval SYSTEM_STATUS if we set the value correctly in the contect handler.
 */
SYSTEM_STATUS set_current_netflix_opl(uint16_t netflixOPL)
{
    DIAG_DECLARE_FUNCTION("set_current_netflix_opl");
    DIAG_LOG_FN_ENTRY( gAvcuSegmentId );
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    uint32_t handle = 0;
    AVCU_CONTEXT *p_context = NULL;
    if(AVCU_API_STATUS_OK == retrieve_current_context_handle(&handle))
    {
        if(handle)
        {
            if(AVCU_API_STATUS_OK == retrieve_context_from_handle(handle, &p_context))
            {
                if(p_context != NULL)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Curr video OPL value %d ",netflixOPL));
                    p_context->netflix_opl= netflixOPL;
                    status = AVCU_API_STATUS_OK;
                }
            }
        }
    }
    return status;
}

/**  @brief  generate new context and its handle
 *  @param[out] p_handle    pointer to handle of new context created.
 *  @param[out] pp_context  pointer to new context created.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_context_handle(AVCU_API_CONTEXT_HANDLE *pHandle, AVCU_CONTEXT **pp_context)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    int         empty_context_found=0;
    uint32_t    i = 0U;

    DIAG_DECLARE_FUNCTION("generate_context_handle");

    /* safe init */
    *pHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;

    for(i=0U; i< MAX_NUM_AVCU_CONTEXTS; ++i)
    {
        if(g_avcu_context_array[i].is_in_use == AVCU_BOOL_FALSE)
        {
            empty_context_found = 1;
            break;
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((empty_context_found == 1) && (i < MAX_NUM_AVCU_CONTEXTS)), status, AVCU_API_STATUS_NO_AVAIL_CONTEXT, ("no available context, status=%#x", status));

    g_avcu_context_array[i].is_in_use = AVCU_BOOL_TRUE;
    g_avcu_context_array[i].self_handle = g_last_used_handle;
    INCREMENT_CONTEXT_HANDLE(g_last_used_handle);

    *pp_context = &g_avcu_context_array[i];
    *pHandle = g_avcu_context_array[i].self_handle;
    status = store_current_context_handle(pHandle);

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/**  @brief  Retrieve context by a context handle
 *  @param[in] handle       handle of requested context.
 *  @param[out] pp_context  pointer holds found context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS retrieve_context_from_handle (AVCU_API_CONTEXT_HANDLE handle, AVCU_CONTEXT **pp_context)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    int         context_found=0;
    uint32_t    i = 0U;

    DIAG_DECLARE_FUNCTION("retrieve_context_from_handle");

    /* safe init */
    *pp_context = NULL;

    for(i=0U; i< MAX_NUM_AVCU_CONTEXTS; ++i)
    {
        if((g_avcu_context_array[i].self_handle == handle) &&
           (g_avcu_context_array[i].is_in_use == AVCU_BOOL_TRUE))
        {
            context_found = 1;
            *pp_context = &g_avcu_context_array[i];
            break;
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((context_found == 1), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("context %#x not found, status=%#x", handle, status));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/**  @brief  Reset context by its handle
 *  @param[in] handle       handle of context to reset.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS release_context_handle (AVCU_API_CONTEXT_HANDLE handle)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_CONTEXT *p_context = NULL;

    DIAG_DECLARE_FUNCTION("release_context_handle");

    status = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve context for handle=%#x, status=%#x", handle, status));


    reset_context(p_context);

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}

/**  @brief  generate new session and its handle
 *  @param[out] p_handle    pointer to handle of new session created.
 *  @param[out] pp_session  pointer to new session created.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_session_handle(uint32_t *p_handle, AVCU_SESSION **pp_session)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    int         empty_session_found=0;
    uint32_t    i = 0U;

    DIAG_DECLARE_FUNCTION("generate_session_handle");

    /* safe init */
    *p_handle = AVCU_API_SESSION_HANDLE_ILLEGAL;

    for(i=0U; i< MAX_NUM_AVCU_SESSIONS; ++i)
    {
        if(g_avcu_session_array[i].is_in_use == AVCU_BOOL_FALSE)
        {
            empty_session_found = 1;
            break;
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((empty_session_found == 1) && (i < MAX_NUM_AVCU_SESSIONS)), status, AVCU_API_STATUS_NO_AVAIL_SESSION, ("no available session, status=%#x", status));

    g_avcu_session_array[i].is_in_use = AVCU_BOOL_TRUE;
    g_avcu_session_array[i].self_handle = g_last_used_session_handle;
    INCREMENT_SESSION_HANDLE(g_last_used_session_handle);

    *pp_session = &g_avcu_session_array[i];
    *p_handle = g_avcu_session_array[i].self_handle;

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/**  @brief  Retrive session by a session handle
 *  @param[in] handle       handle of requested session.
 *  @param[out] pp_session  pointer holds found session.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS retrieve_session_from_handle (uint32_t handle, AVCU_SESSION **pp_session)
{
    SYSTEM_STATUS   status = AVCU_API_STATUS_FAILURE;
    AVCU_BOOL       session_found=AVCU_BOOL_FALSE;
    uint32_t        i = 0U;

    DIAG_DECLARE_FUNCTION("retrieve_session_from_handle");

    /* safe init */
    *pp_session = NULL;

    for(i=0U; i< MAX_NUM_AVCU_SESSIONS; ++i)
    {
        if((g_avcu_session_array[i].self_handle == handle) &&
           (g_avcu_session_array[i].is_in_use == AVCU_BOOL_TRUE))
        {
            session_found = AVCU_BOOL_TRUE;
            *pp_session = &g_avcu_session_array[i];
            break;
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((session_found), status, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("session %#x not found, status=%#x", handle, status));

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/**  @brief  Reset session by its handle
 *  @param[in] handle       handle of session to reset.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS release_session(uint32_t handle)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_SESSION *p_session = NULL;

    DIAG_DECLARE_FUNCTION("release_session");

    status = retrieve_session_from_handle(handle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", handle, status));

    reset_session(p_session);

    status = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return status;
}


/**  @brief  reset given session
 *   @param[in] p_session   pointer to session to reset.
 *   @retval void.
 */
static void reset_session (AVCU_SESSION *p_session)
{
    AVCU_API_SESSION_TYPE session_type = p_session->type;

    if (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_session->asset_locator)
    {
        SYSTEMLOCATOR_Delete(p_session->asset_locator);
    }

    if (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_session->download_dir_locator)
    {
        SYSTEMLOCATOR_Delete(p_session->download_dir_locator);
    }

    memset(p_session, 0, sizeof(AVCU_SESSION));

    p_session->self_handle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    p_session->asset_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    p_session->download_dir_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    if (AVCU_API_SESSION_TYPE_MSE_STREAMING == session_type)
    {
        p_session->cmRegion = (uint8_t*)MAP_FAILED;
    }
}


/**  @brief  convert ffmpeg codec type to avcu media type
 *  @param[in] codec_type       ffmpeg codec type.
 *  @retval appropriate AVCU stream type on success or AVCU_API_STREAM_TYPE_UNDEF otherwise.
 */
static AVCU_API_STREAM_TYPE convert_ffmpeg_media_type_2_avcu_stream_type(enum AVMediaType codec_type)
{
    AVCU_API_STREAM_TYPE stream_type = AVCU_API_STREAM_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("convert_ffmpeg_media_type_2_avcu_stream_type");

    switch(codec_type)
    {
    case AVMEDIA_TYPE_VIDEO:
        stream_type = AVCU_API_STREAM_TYPE_VIDEO;
        break;

    case AVMEDIA_TYPE_AUDIO:
        stream_type = AVCU_API_STREAM_TYPE_AUDIO;
        break;

    case AVMEDIA_TYPE_SUBTITLE:
        stream_type = AVCU_API_STREAM_TYPE_SUBTITLE;
        break;
    default:
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Unsupported codec type=%d", codec_type));
        stream_type = AVCU_API_STREAM_TYPE_UNDEF;
        break;
    }

    return stream_type;
}


/**  @brief  determine streaming type by URL
 *  @param[in] url  Stream source URL
 *  @retval Steraming type
 */
static AVCU_CONTEXT_TYPE url_to_context_type(const char *url)
{
    AVCU_CONTEXT_TYPE type = AVCU_CONTEXT_TYPE_HORIZONTAL; /* default */

    DIAG_DECLARE_FUNCTION("url_to_context_type");

    if ( strstr(url, AVCU_DOWNLOAD_URL_PREFIX) == url)
    {
        type = AVCU_CONTEXT_TYPE_DOWNLOAD;
    }
    else if (strstr(url, FRAME_INJECTION_URL_PREFIX) == url)
    {
        type = AVCU_CONTEXT_TYPE_FRAME_INJECTION;
    }

    DIAG_LOG_INFO(gAvcuSegmentId, ("Context type=%d [%s]", type, type==AVCU_CONTEXT_TYPE_FRAME_INJECTION?"MSE":"HORIZ"));

    return type;
}


/**  @brief  convert ffmpeg codec id to avcu encoding type
 *  @param[in] codec_id     ffmpeg codec id.
 *  @retval appropriate AVCU encoding type on success or AVCU_API_STREAM_ENCODING_TYPE_UNDEF otherwise.
 */
#if LIBAVCODEC_VERSION_MAJOR >= 58
static void set_avcu_encoding_parameters(const AVCodecContext *p_ffmpeg_codec, AVCU_API_ES_PARAMS *p_avcu_es_params)
{
    DIAG_DECLARE_FUNCTION("set_avcu_encoding_parameters");


    switch(p_ffmpeg_codec->codec_id)
    {
    /* Video encoding types mapping */
    case AV_CODEC_ID_MPEG1VIDEO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1;
        break;

    case AV_CODEC_ID_MPEG2VIDEO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2;
        break;

    case AV_CODEC_ID_H264:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;
        break;

    case AV_CODEC_ID_WMV3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_VC1;
        break;

    case AV_CODEC_ID_VC1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP;
        break;

    case AV_CODEC_ID_MPEG4:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2;
        break;

    case AV_CODEC_ID_MSMPEG4V1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V1;
        break;

    case AV_CODEC_ID_MSMPEG4V2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V2;
        break;

    case AV_CODEC_ID_MSMPEG4V3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V3;
        break;

    case AV_CODEC_ID_WMV1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV1;
        break;

    case AV_CODEC_ID_WMV2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV2;
        break;

    case AV_CODEC_ID_SVQ1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V1;
        break;

    case AV_CODEC_ID_SVQ3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V3;
        break;

    /* Audio encoding types mapping */
    case AV_CODEC_ID_MP1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP1;
        break;

    case AV_CODEC_ID_MP2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP2;
        break;

    case AV_CODEC_ID_MP3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP3;
        break;

    case AV_CODEC_ID_AAC:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;
        break;

    case AV_CODEC_ID_AC3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_AC3;
        break;

    case AV_CODEC_ID_EAC3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_EAC3;
        break;

    case AV_CODEC_ID_WMAV1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1;
        break;

    case AV_CODEC_ID_WMAV2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2;
        break;

    case AV_CODEC_ID_WMAPRO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO;
        break;

    case AV_CODEC_ID_WMALOSSLESS:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_LOSSLESS;
        break;

    case AV_CODEC_ID_PCM_S8:
        p_avcu_es_params->encodingType  = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign          = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian        = AVCU_API_PCM_ENDIAN_NEUTRAL;
        break;

    case AV_CODEC_ID_PCM_S16LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_S16BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_S24LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_S24BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_S32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_S32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_U8:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_NEUTRAL;
        break;

    case AV_CODEC_ID_PCM_U16LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_U16BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_U24LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_U24BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_U32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_U32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_F32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_F32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case AV_CODEC_ID_PCM_F64LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case AV_CODEC_ID_PCM_F64BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;
/*
    case CODEC_ID_DVD_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVD_SUBTITLE;
        break;

    case CODEC_ID_DVB_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVB_SUBTITLE;
        break;

    case CODEC_ID_TEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_TEXT;
        break;

    case CODEC_ID_XSUB:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_XSUB;
        break;

    case CODEC_ID_SSA:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_SSA;
        break;

    case CODEC_ID_MOV_TEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_MOV_TEXT;
        break;

    case CODEC_ID_HDMV_PGS_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_HDMV_PGS_SUBTITLE;
        break;

    case CODEC_ID_DVB_TELETEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVB_TELETEXT;
        break;
*/
    case AV_CODEC_ID_SRT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_SRT;
        break;

    default:
        DIAG_LOG_WARN(gAvcuSegmentId, ("Unsupported codecID=%#x", p_ffmpeg_codec->codec_id));
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;
        break;
    }

    if(p_avcu_es_params->encodingType == AVCU_API_STREAM_ENCODING_TYPE_A_PCM)
    {
        /*
          These parameters is useful for AVCU client only in case of PCM encoding type
        */
        p_avcu_es_params->sample_rate   = (uint32_t)p_ffmpeg_codec->sample_rate;
        p_avcu_es_params->sample_size   = (uint32_t)p_ffmpeg_codec->bits_per_coded_sample;
        p_avcu_es_params->channels_num  = (uint32_t)p_ffmpeg_codec->channels;
    }

    return;
}
#else
static void set_avcu_encoding_parameters(const AVCodecContext *p_ffmpeg_codec, AVCU_API_ES_PARAMS *p_avcu_es_params)
{
    DIAG_DECLARE_FUNCTION("set_avcu_encoding_parameters");


    switch(p_ffmpeg_codec->codec_id)
    {
    /* Video encoding types mapping */
    case CODEC_ID_MPEG1VIDEO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1;
        break;

    case CODEC_ID_MPEG2VIDEO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2;
        break;

    case CODEC_ID_H264:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;
        break;

    case CODEC_ID_WMV3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_VC1;
        break;

    case CODEC_ID_VC1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP;
        break;

    case CODEC_ID_MPEG4:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2;
        break;

    case CODEC_ID_MSMPEG4V1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V1;
        break;

    case CODEC_ID_MSMPEG4V2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V2;
        break;

    case CODEC_ID_MSMPEG4V3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_MPEG4_V3;
        break;

    case CODEC_ID_WMV1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV1;
        break;

    case CODEC_ID_WMV2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_MS_WMV2;
        break;

    case CODEC_ID_SVQ1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V1;
        break;

    case CODEC_ID_SVQ3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_V_SORENSON_V3;
        break;

    /* Audio encoding types mapping */
    case CODEC_ID_MP1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP1;
        break;

    case CODEC_ID_MP2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP2;
        break;

    case CODEC_ID_MP3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_MP3;
        break;

    case CODEC_ID_AAC:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;
        break;

    case CODEC_ID_AC3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_AC3;
        break;

    case CODEC_ID_EAC3:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_EAC3;
        break;

    case CODEC_ID_WMAV1:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1;
        break;

    case CODEC_ID_WMAV2:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2;
        break;

    case CODEC_ID_WMAPRO:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO;
        break;

    case CODEC_ID_WMALOSSLESS:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_WMA_LOSSLESS;
        break;

    case CODEC_ID_PCM_S8:
        p_avcu_es_params->encodingType  = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign          = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian        = AVCU_API_PCM_ENDIAN_NEUTRAL;
        break;

    case CODEC_ID_PCM_S16LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_S16BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_S24LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_S24BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_S32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_S32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_SIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_U8:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_NEUTRAL;
        break;

    case CODEC_ID_PCM_U16LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_U16BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_U24LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_U24BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_U32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_U32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_UNSIGNED;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_F32LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_F32BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;

    case CODEC_ID_PCM_F64LE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_LITTLE;
        break;

    case CODEC_ID_PCM_F64BE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_A_PCM;
        p_avcu_es_params->sign         = AVCU_API_PCM_SIGN_FLOAT;
        p_avcu_es_params->endian       = AVCU_API_PCM_ENDIAN_BIG;
        break;
/*
    case CODEC_ID_DVD_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVD_SUBTITLE;
        break;

    case CODEC_ID_DVB_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVB_SUBTITLE;
        break;

    case CODEC_ID_TEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_TEXT;
        break;

    case CODEC_ID_XSUB:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_XSUB;
        break;

    case CODEC_ID_SSA:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_SSA;
        break;

    case CODEC_ID_MOV_TEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_MOV_TEXT;
        break;

    case CODEC_ID_HDMV_PGS_SUBTITLE:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_HDMV_PGS_SUBTITLE;
        break;

    case CODEC_ID_DVB_TELETEXT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_DVB_TELETEXT;
        break;
*/
    case CODEC_ID_SRT:
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_S_SRT;
        break;

    default:
        DIAG_LOG_WARN(gAvcuSegmentId, ("Unsupported codecID=%#x", p_ffmpeg_codec->codec_id));
        p_avcu_es_params->encodingType = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;
        break;
    }

    if(p_avcu_es_params->encodingType == AVCU_API_STREAM_ENCODING_TYPE_A_PCM)
    {
        /*
          These parameters is useful for AVCU client only in case of PCM encoding type
        */
        p_avcu_es_params->sample_rate   = (uint32_t)p_ffmpeg_codec->sample_rate;
        p_avcu_es_params->sample_size   = (uint32_t)p_ffmpeg_codec->bits_per_coded_sample;
        p_avcu_es_params->channels_num  = (uint32_t)p_ffmpeg_codec->channels;
    }

    return;
}
#endif
static void AVCU_API_HTTPErrorNotify(AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status, AVCU_BOOL b_direct_notification)
{
    AVCU_CONTEXT            *p_ctx = NULL;
    AVCU_HORIZONTAL_CONTEXT *p_context = NULL;
    SYSTEM_STATUS           stats = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_API_HTTPErrorNotify");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Error notification, handle=%#x, status=%#x, direct=%d", avcu_context, status, b_direct_notification));
    stats = retrieve_context_from_handle(avcu_context, &p_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(stats, ("failed to retrieve context for handle=%#x, status=%#x", avcu_context, stats));

    /* Check context type */
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_ctx->type == AVCU_CONTEXT_TYPE_HORIZONTAL), stats, AVCU_API_STATUS_FAILURE, ("invalid type=%d", p_ctx->type));
    p_context = &p_ctx->ctx.horizontalContext;

    if(b_direct_notification == AVCU_BOOL_TRUE)
    {
        if(p_ctx->error_notify_func != NULL)
        {
            p_ctx->error_notify_func(p_ctx->user_data, p_ctx->self_handle, status);
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("error notify func didn't set via param bag, "
                                           "client will not be notified with this error"));
        }
    }
    else
    {
        p_context->notified_error = status;
        DIAG_LOG_WARN(gAvcuSegmentId, ("indirect error notification. status[%#x] will be return soon", status));
    }

    EXCEPTION_HANDLER;
    return;
}

static void AVCU_ABRStatisticsNotify(uint32_t avcu_session_handle, AVCU_API_ABR_STATISTICS *abr_statistics)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;
#ifdef FEATURE_ANALYTICS_LOGGER
    static uint32_t current_decoder_chunk_bitrate;
#endif


    DIAG_DECLARE_FUNCTION("AVCU_ABRStatisticsNotify");

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if ((p_session->ctx != NULL) && (p_session->ctx->statistics_notify_func != NULL))
        {
            AVCU_API_STATISTICS statistics;

            memcpy(&statistics.abr, abr_statistics, sizeof(AVCU_API_ABR_STATISTICS));

#ifdef FEATURE_ANALYTICS_LOGGER
            if (current_decoder_chunk_bitrate !=
                                            abr_statistics->decoderChunkBitrate)
            {
                current_decoder_chunk_bitrate =
                                            abr_statistics->decoderChunkBitrate;
                NotifyBitrateChange(current_decoder_chunk_bitrate);
            }
#endif

            p_session->ctx->statistics_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, &statistics);
        }
    }
}

static void AVCU_ABRAssetInfoNotify(uint32_t avcu_session_handle, AVCU_API_ABR_ASSET_INFO * abr_asset_info)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRAssetInfoNotify");

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if ((p_session->ctx != NULL) && (p_session->ctx->asset_info_notify_func != NULL) && (abr_asset_info != NULL))
        {
            AVCU_API_ASSET_INFO asset_info;
            asset_info.abr = *abr_asset_info;

            DIAG_LOG_INFO(gAvcuSegmentId, ("assetType: %d, assetDurationMs: %d, trickModeAvailable: %d", asset_info.abr.assetType,
            asset_info.abr.assetDurationMs, asset_info.abr.trickModeAvailable));

            p_session->ctx->asset_info_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, &asset_info);
        }

        /* send this info to registered listenr of core httpplyr.*/
        /* asset_info has to be notified for both DAI and NONDAI assets. Because application
        updatingmarkers(skipIntro, skipRecap) based on this notificaiton*/
        if( (NULL != p_session->sessionCb) && (NULL != abr_asset_info) )
        {
            p_session->sessionCb(p_session->self_handle,
                                                p_session->sessionCbPrivData,
                                                AVCU_API_SESSION_EVENT_TYPE_ABR_ASSET_INFO,
                                                (uint8_t*)abr_asset_info,
                                                sizeof(AVCU_API_ABR_ASSET_INFO));
        }

    }
}

static void AVCU_ABRDiskFailureNotify(uint32_t avcu_session_handle, uint32_t status_code)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRDiskFailureNotify");
    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        /* Disk failure can happen for both download and offline playback session.  In case of disk failure due to download, invoke download event notify callback.
           In case of offline playback, invoke content reterieval error notify callback */
        if ((p_session->ctx != NULL) && (p_session->ctx->download_event_notify_func != NULL))
        {
            p_session->ctx->download_event_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_DISK_ERROR, status_code);
        }
        else if ((p_session->ctx != NULL) && (p_session->ctx->error_notify_func_ex != NULL))
        {
            AVCU_API_ERROR_STATUS error_status;
            error_status.status = AVCU_API_STATUS_CONTENT_READ_DISK_ERROR;
            error_status.error_code = status_code;
            p_session->ctx->error_notify_func_ex(p_session->ctx->user_data, p_session->ctx->self_handle, &error_status);
        }
    }
}

static void AVCU_ABRDownloadEofNotify(uint32_t avcu_session_handle)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRDownloadEofNotify");
    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if ((p_session->ctx != NULL) && (p_session->ctx->download_event_notify_func != NULL))
        {
            p_session->ctx->download_event_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED, 0);
        }
    }
}

static void AVCU_ABRNewPeriodSyncStreamSelection(uint32_t avcu_session_handle, AVCU_API_STREAM_INFO *streamInfo, AVCU_API_SELECTED_STREAM *p_selectedStreams)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRNewPeriodSyncStreamSelection");

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            AVCU_API_CORE_SELECTED_STREAM core_selected_streams={0xFFFF};

            if(NULL != p_session->sessionCb)
            {
                core_selected_streams.user_data = p_session->sessionCbPrivData;
                p_session->sessionCb(p_session->self_handle,
                                    (void*)&core_selected_streams,
                                    AVCU_API_SESSION_EVENT_TYPE_SELECT_STREAM_INFO  ,
                                    (uint8_t*)streamInfo,
                                    sizeof(AVCU_API_STREAM_INFO));
                memcpy(p_selectedStreams,&core_selected_streams.selected_streams,sizeof(AVCU_API_SELECTED_STREAM));
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}

static void AVCU_ABRPlaybackProgressMetadataNotify(uint32_t avcu_session,AVCU_API_PLAYBACK_PROGRESS_METADATA playback_progress_metadata)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRPlaybackProgressMetadataNotify");

    status = retrieve_session_from_handle(avcu_session, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session, status));
    }
    else
    {
        if(NULL != p_session->sessionCb)
        {
            /* The Segment Progress notification will be active only when the buffers are empty */
            p_session->first_ms_sample_delivery = AVCU_BOOL_TRUE;
            p_session->sessionCb(p_session->self_handle,
                                                p_session->sessionCbPrivData,
                                                AVCU_API_SESSION_EVENT_TYPE_PLAYBACK_PROGRESS_INFO,
                                                (uint8_t*)&playback_progress_metadata,
                                                sizeof(AVCU_API_PLAYBACK_PROGRESS_METADATA));
        }
    }
}

static void AVCU_ABRNewPeriodAsyncStreamSelection(uint32_t avcu_session_handle, AVCU_API_STREAM_INFO *streamInfo)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRNewPeriodAsyncStreamSelection");

    DIAG_LOG_MIL(gAvcuSegmentId, ("multiperiod_dbg: Received New period selection Request"));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("multiperiod_dbg: Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            if (NULL != p_session->ctx->new_period_async_stream_select_func)
            {
                p_session->ctx->new_period_async_stream_select_func(p_session->ctx->user_data,
                                p_session->ctx->self_handle,
                                streamInfo);
            }
            else
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("multiperiod_dbg: pmt_select function is NULL and not set in the param bag, so client will not be notified about this error"));
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("multiperiod_dbg: Invalid context, so client will not be notified about this error"));
        }
    }
}

static void AVCU_ABRNewPeriodStreamUpdate(uint32_t avcu_session_handle, AVCU_API_SELECTED_STREAM selectedStreams, AVCU_API_STREAM_INFO *streamInfo)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRNewPeriodStreamUpdate");

    DIAG_LOG_INFO(gAvcuSegmentId, ("Received NewPeriod Stream update with [selected vStreamID=0x%x] [selected aStreamID=0x%x] and [selected sStreamID=0x%x]", selectedStreams.videoStreamId, selectedStreams.audioStreamId, selectedStreams.subtitleStreamId));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            if (NULL != p_session->ctx->new_period_update_func)
            {
                p_session->ctx->new_period_update_func(p_session->ctx->user_data,
                                p_session->ctx->self_handle,
                                selectedStreams,
                                streamInfo);
            }
            else
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("new_period_stream_update function is NULL and not set in the param bag, so client will not be notified about this error"));
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}

static SYSTEM_STATUS AVCU_ABRGetLastDisplayedPts(uint32_t avcu_session_handle, xint64_t *pts)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_ABRGetLastDisplayedPts");

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));

        status = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        if ((p_session->ctx != NULL) && (p_session->ctx->get_last_displayed_pts_func != NULL))
        {
            status = p_session->ctx->get_last_displayed_pts_func(p_session->ctx->user_data, p_session->ctx->self_handle, pts);
        }
        else
        {
            status = AVCU_API_STATUS_FAILURE;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("callback not registered"));
        }
    }
    return status;
}

static SYSTEM_STATUS AVCU_ABRAssetDecryptHandler(uint32_t avcu_session,
                                                 int sectionInfoFlag,
                                                 uint8_t *pCiphertext,
                                                 uint32_t pCiphertextLen,
                                                 const uint8_t *keyId,
                                                 uint32_t keyIdLen,
                                                 uint8_t *iv)
{
    AVCU_SESSION * p_session;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("AVCU_API_ABRAssetDecryptHandler");

    status = retrieve_session_from_handle(avcu_session, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session, status));
    }
    else
    {
        AVCU_CONTEXT * p_ctx = p_session->ctx;
        switch (p_ctx->type)
        {
            case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
            {
                AVCU_FRAME_INJECTION_CONTEXT * pFrameInjectionContext;

                pFrameInjectionContext = &p_ctx->ctx.frameInjectionContext;


                if (p_session->abr_wrapper_handle != 0)
                {
                    if (!SYSTEM_STATUS_IS_OK(status = AVCU_CDM_API_SessionDecrypt(pFrameInjectionContext->decrypterHandle,
                                                                                  sectionInfoFlag,
                                                                                  pCiphertext,
                                                                                  pCiphertextLen,
                                                                                  keyId,
                                                                                  keyIdLen,
                                                                                  iv)))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_SessionDecrypt() failed, status=%x", status));
                        status = AVCU_API_STATUS_FAILURE;
                    }
                    else
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("Decrypt successful"));
                        status = AVCU_API_STATUS_OK;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("pFrameInjectionContext->abr_wrapper_handle == 0"));
                    status = AVCU_API_STATUS_FAILURE;
                }
                break;
            }

            default:
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Invalid context type: %d", p_ctx->type));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
    }

    return status;

}

STATUS AVCU_ABRAssetDownloadClearkeyKey(const uint32_t avcuSession,
                                               const uint8_t *mediaKeySystem,
                                               const uint8_t *keyUri)
{

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_CONTEXT *p_context = NULL;
    AVCU_SESSION * p_session = NULL;
    AVCU_CDM_API_DECRYPTER_HANDLE * p_decrypterHandle = NULL;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    AVCU_BOOL mutexLocked = AVCU_BOOL_FALSE;
#endif

    DIAG_DECLARE_FUNCTION("AVCU_ABRAssetDownloadClearkeyKey");

    if(AVCU_API_STATUS_OK == retrieve_session_from_handle(avcuSession, &p_session))
    {
        p_context = p_session->ctx;
        DIAG_LOG_INFO(gAvcuSegmentId, ("Got context from avcuSession type<%d>", p_context->type));

        if(p_context != NULL)
        {
            switch (p_context->type)
            {
                case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
                    p_decrypterHandle = &p_context->ctx.frameInjectionContext.decrypterHandle;
                    status = AVCU_API_STATUS_OK;
                    break;

                default:
                    status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
                    break;
            }
            if(status == AVCU_API_STATUS_OK)
            {
                /* Don't update status if session has failed or we've start destroying it */
                if ( (p_session != NULL) &&
                     (p_session->stream_status == AVCU_API_STREAM_STATUS_OK) )
                {
                    if(mediaKeySystem != NULL)
                    {
                        /*No Init Data and App data in case of Clearkey. So pass uri as init data*/
                        status = AVCU_CDM_API_CreateDecrypterInstance(AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_session->self_handle),
                                    mediaKeySystem,
                                    keyUri,
                                    (uint32_t)(strlen(keyUri)+1),
                                    keyUri,
                                    (uint32_t)(strlen(keyUri)+1),
                                    p_decrypterHandle);

                        if(status != AVCU_CDM_API_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_CreateDecrypterInstance  failed<%d>", status));

                            AVCU_API_ERROR_STATUS error_status = {0};
                            error_status.status = AVCU_API_STATUS_CDM_CREATE_DECRYPTER_INSTANCE_FAILURE;

                            /* Inform MS about AVCU_CDM_API_CreateDecrypterInstance() error */
                            AVCU_API_ABRContentRetrievalErrorNotifyEx(p_session->self_handle, &error_status);

                        }
                        else
                        {
                            status = AVCU_CDM_API_DownloadKey(  *p_decrypterHandle,
                                                                AVCU_CDM_Server_Get_SessionCallbackData(p_session->self_handle),
                                                                AVCU_CDM_Server_Get_SessionCallback(p_session->self_handle),
                                                                keyUri);
                        }
                    }
                    else
                    {
                        AVCU_API_ERROR_STATUS error_status = {0};
                        error_status.status = AVCU_API_STATUS_UNSUPPORTED_MEDIA_KEYSYSTEM;

                        /* Inform MS about the unsupported MediaKeySystem error */
                        AVCU_API_ABRContentRetrievalErrorNotifyEx(p_session->self_handle, &error_status);
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("session is null or session->stream_status is destroying or illegal"));
                    status = AVCU_API_STATUS_FAILURE;
                }

            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("status is incorrect"));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Unable to retrieve session"));
    }
    return status;
}

static SYSTEM_STATUS AVCU_ABRAssetAcquireLicense(
        const uint32_t avcu_session,
        const uint8_t *mediaKeySystem,
        const uint8_t *initData,
        uint32_t    initDataLen,
        const uint8_t *appData,
        uint32_t    appDataLen)
{

    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;
    AVCU_CONTEXT *p_context = NULL;
    AVCU_SESSION * p_session = NULL;
    AVCU_CDM_API_DECRYPTER_HANDLE * p_decrypterHandle = NULL;
#ifdef FEATURE_DASH_WIDEVINE_DRM
    AVCU_BOOL mutexLocked = AVCU_BOOL_FALSE;
#endif
    AVCU_CDM_API_SERVICE_CERT_INFO serviceCertificateInfo = {0};

    DIAG_DECLARE_FUNCTION("AVCU_ABRAssetAcquireLicense");

    if(AVCU_API_STATUS_OK == retrieve_session_from_handle(avcu_session, &p_session))
    {
        p_context = p_session->ctx;

        if(p_context != NULL)
        {
            switch (p_context->type)
            {
                case AVCU_CONTEXT_TYPE_FRAME_INJECTION:
                    p_decrypterHandle = &p_context->ctx.frameInjectionContext.decrypterHandle;
                    status = AVCU_API_STATUS_OK;
                    break;
                case AVCU_CONTEXT_TYPE_DOWNLOAD:
                    p_decrypterHandle = &p_context->ctx.downloadContext.decrypterHandle;
                    status = AVCU_API_STATUS_OK;
                    break;
                default:
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("invalid type<%d>", p_context->type));
                    status = AVCU_API_STATUS_ILLEGAL_PARAMETER;
                    break;
            }
            if(status == AVCU_API_STATUS_OK)
            {
#ifdef FEATURE_DASH_WIDEVINE_DRM
                status = AVCU_COMMON_MutexTryLock(&f_api_create_destroy_mutex);
                if(status == AVCU_API_STATUS_OK)
                {
                    mutexLocked = AVCU_BOOL_TRUE;
#endif
                    /* Don't update status if session has failed or we've start destroying it */
                    if ( (p_session != NULL) &&
                         (p_session->stream_status == AVCU_API_STREAM_STATUS_OK) )
                    {
                        status = AVCU_CDM_API_STATUS_OK;


                        if (p_session->download_dir_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE)

                        {
                            status = AVCU_CDM_API_SetCacheDirectory(AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_session->self_handle), p_session->download_dir_locator);
                            if (status != AVCU_CDM_API_STATUS_OK)
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_SetCacheDirectory failed<%d>", status));
                            }
                        }

                        if(status == AVCU_CDM_API_STATUS_OK)
                        {
                            if(mediaKeySystem != NULL)
                            {
                                status = AVCU_CDM_API_CreateDecrypterInstance(
                                    AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_session->self_handle),
                                    mediaKeySystem,
                                    initData,
                                    initDataLen,
                                    appData,
                                    appDataLen,
                                    p_decrypterHandle);
                                if(status == AVCU_CDM_API_STATUS_OK)
                                {
                                    /* TBD The condition for [(p_session->type != AVCU_API_SESSION_TYPE_DOWNLOAD)] needs to
                                    be removed once Download scenario is handled */
                                    if (p_session->type != AVCU_API_SESSION_TYPE_DOWNLOAD)
                                    {
                                        status = AVCU_GetServiceCertificate(&(serviceCertificateInfo.serviceCertificateData));
                                        DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_GetServiceCertificate status =[%d]",status));
                                        if(status == AVCU_API_STATUS_OK)
                                        {
                                            status = AVCU_CDM_API_SetServiceCert(
                                                            AVCU_CDM_API_GetInstanceHandleForAvcuSession(p_session->self_handle),
                                                            *p_decrypterHandle,
                                                            &serviceCertificateInfo);
                                            if(serviceCertificateInfo.serviceCertificateData.pData != NULL)
                                            {
                                                AVCU_MEM_free(serviceCertificateInfo.serviceCertificateData.pData);
                                                serviceCertificateInfo.serviceCertificateData.pData = NULL;
                                            }
                                        }
                                    }
                                    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_CDM_API_SetServiceCert status =[%d]",status));
                                    bool is_load_session = false;

                                    if ((p_session->type == AVCU_API_SESSION_TYPE_ABR_STREAMING) &&
                                        (p_session->download_dir_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE))
                                    {
                                        // session is of not download type and download directory is being set.
                                        is_load_session = true;
                                        DIAG_LOG_INFO(gAvcuSegmentId, ("playback from disk, not requesting for license"));
                                    }
                                    if ((!is_load_session)
                                        && (status == AVCU_CDM_API_STATUS_OK))
                                    {
                                        status = AVCU_CDM_API_GenerateKey(
                                                 *p_decrypterHandle,
                                                  AVCU_CDM_LICENSE_TYPE_DEFAULT,
                                                  AVCU_CDM_Server_Get_SessionCallbackData(p_session->self_handle),
                                                  AVCU_CDM_Server_Get_SessionCallback(p_session->self_handle));
                                        if (status != AVCU_CDM_API_STATUS_OK)
                                        {
                                            DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_GenerateKey  failed<%d>", status));

                                            if (p_session->ctx->download_event_notify_func != NULL)
                                            {
                                                p_session->ctx->download_event_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_FAILED, 0);
                                            }
                                        }
                                    }
                                }
                                else
                                {
                                    DIAG_LOG_ERROR(gAvcuSegmentId, ("AVCU_CDM_API_CreateDecrypterInstance  failed<%d>", status));

                                    if (p_session->ctx->download_event_notify_func != NULL)
                                    {
                                        p_session->ctx->download_event_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, AVCU_API_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_FAILED, 0);
                                    }
                                    else
                                    {
                                        AVCU_API_ERROR_STATUS error_status = {0};
                                        error_status.status = AVCU_API_STATUS_CDM_CREATE_DECRYPTER_INSTANCE_FAILURE;

                                        /* Inform MS about AVCU_CDM_API_CreateDecrypterInstance() error */
                                        AVCU_API_ABRContentRetrievalErrorNotifyEx(p_session->self_handle, &error_status);
                                    }
                                }
                            }
                            else
                            {
                                AVCU_API_ERROR_STATUS error_status = {0};
                                error_status.status = AVCU_API_STATUS_UNSUPPORTED_MEDIA_KEYSYSTEM;

                                /* Inform MS about the unsupported MediaKeySystem error */
                                AVCU_API_ABRContentRetrievalErrorNotifyEx(p_session->self_handle, &error_status);
                            }
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("session is null or session->stream_status is destroying or illegal"));
                        status = AVCU_API_STATUS_FAILURE;
                    }

#ifdef FEATURE_DASH_WIDEVINE_DRM
                    /* Unlock mutex */
                    if (mutexLocked == AVCU_BOOL_TRUE)
                    {
                        (void)AVCU_COMMON_MutexUnlock(&f_api_create_destroy_mutex);
                        mutexLocked = AVCU_BOOL_FALSE;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("destroy mutex lock failed, destroy is in progress, just return."));
                    status = AVCU_API_STATUS_FAILURE;
                }
#endif
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("status is incorrect"));
                status = AVCU_API_STATUS_FAILURE;
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Unable to retrieve session"));
    }
    return status;
}

static void AVCU_API_ABRIndexErrorNotifyEx(uint32_t avcu_session_handle, AVCU_API_ERROR_STATUS *error_status)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_API_ABRIndexErrorNotifyEx");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("Received index retreival error avcu_session_handle =[%d] 0x%x", avcu_session_handle, error_status->status));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            if (NULL != p_session->ctx->error_notify_func_ex)
            {
                    p_session->ctx->error_notify_func_ex(p_session->ctx->user_data, p_session->ctx->self_handle, error_status);
            }
            else
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function is NULL and not set in the param bag, so client will not be notified about this error"));
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}
/*AVCU_CONTEXT_TYPE_DOWNLOAD handles error_notify_func. So the AVCU_API_ABRIndexErrorNotify needs to be supported */
static void AVCU_API_ABRIndexErrorNotify(uint32_t avcu_session_handle, SYSTEM_STATUS error_status)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_API_ABRIndexErrorNotify");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("Received index reterival error 0x%x", error_status));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            if (NULL != p_session->ctx->error_notify_func)
            {
                if(p_session->ctx->type!=AVCU_CONTEXT_TYPE_FRAME_INJECTION)
                {
                    p_session->ctx->error_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, error_status);
                }
                else
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function not supports for [AVCU_API_STATUS_CONNECTION_ERROR] in FrameInjectionContext, because client[MS] not have support to handle this error"));
                }
            }
            else
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function is NULL and not set in the param bag, so client will not be notified about this error"));
            }

        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}

void AVCU_API_ABRContentRetrievalErrorNotifyEx(uint32_t avcu_session_handle, AVCU_API_ERROR_STATUS *error_status)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_API_ABRContentRetrievalErrorNotifyEx");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("Received content retrieval error 0x%x", error_status->status));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            if (NULL != p_session->ctx->error_notify_func_ex)
            {
                if (error_status->status != AVCU_API_STATUS_CONNECTION_ERROR)
                {
                    p_session->ctx->error_notify_func_ex(p_session->ctx->user_data, p_session->ctx->self_handle, error_status);
                }
                else
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function not supports for [AVCU_API_STATUS_CONNECTION_ERROR] in FrameInjectionContext, because client[MS] not have support to handle this error"));
                }
            }
            else
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function is NULL and not set in the param bag, so client will not be notified about this error"));
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}

static void AVCU_API_ABRContentRetrievalErrorNotify(uint32_t avcu_session_handle, SYSTEM_STATUS error_status)
{
    AVCU_SESSION *p_session;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_API_ABRContentRetrievalErrorNotify");

    DIAG_LOG_ERROR(gAvcuSegmentId, ("Received content retrieval error 0x%x", error_status));

    status = retrieve_session_from_handle(avcu_session_handle, &p_session);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to retrieve session by session handle, session_handle = %u, status = %#x", avcu_session_handle, status));
    }
    else
    {
        if (NULL != p_session->ctx)
        {
            // Download context sends content retrieval errors to the download notification listener
            if (p_session->ctx->type==AVCU_CONTEXT_TYPE_DOWNLOAD)
            {
                if (NULL != p_session->ctx->download_event_notify_func)
                {
                    p_session->ctx->download_event_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle,AVCU_API_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR, error_status);
                }
                else
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Download event notify function is NULL and not set in the param bag, so client will not be notified about this error"));
                }
            }
            else
            {
                if (NULL != p_session->ctx->error_notify_func)
                {
                    if((p_session->ctx->type!=AVCU_CONTEXT_TYPE_FRAME_INJECTION)||(error_status !=AVCU_API_STATUS_CONNECTION_ERROR))
                    {
                        p_session->ctx->error_notify_func(p_session->ctx->user_data, p_session->ctx->self_handle, error_status);
                    }
                    else
                    {
                        DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function not supports for [AVCU_API_STATUS_CONNECTION_ERROR] in FrameInjectionContext, because client[MS] not have support to handle this error"));
                    }
                }
                else
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Error notify function is NULL and not set in the param bag, so client will not be notified about this error"));
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Invalid context, so client will not be notified about this error"));
        }
    }
}


#ifdef AVCU_RELEASE_BUILD
/* disable logging in release build */
/*lint -e818 */
/* 'ptr' and 'args' poointers could be consts,
   but the function AVCU_API_LogCallback must be declared as is
   due to the call to av_log_set_callback which expects
   a pointer to function in a specific format */
static void AVCU_API_LogCallback (void* ptr, int level, const char *format, va_list args)
{
    /* do nothing */
}
/*lint +e818 */
#else
/* This scope is relevant only in debug/release_dbg build types */
static int getNumOfArgs(const char *format_string)
{
    int num_of_args = 0;

    DIAG_DECLARE_FUNCTION("getNumOfArgs");

    while((*format_string) != '\0')
    {
        /*
           In order to print %, %% is used, and thus in case of %% the counter
           is not increased.
           */
        if((*format_string) == '%')
        {
            if((*(format_string+1)) != '%')
            {
                num_of_args++;
            }
            /*
               Increasing the pointer in case of %%, so that the next % will not
               be considered as a single %.
               */
            else
            {
                format_string++;
            }
        }
        format_string++;
    }

    if(num_of_args > 10)
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("too many arguments in format_string, setting num_of_args to 10"));
        num_of_args = 10;
    }

    return num_of_args;
}

typedef char* X10[10];

/*lint -e818 */
/* 'ptr' and 'args' poointers could be consts,
   but the function AVCU_API_LogCallback must be declared as is
   due to the call to av_log_set_callback which expects
   a pointer to function in a specific format */
static void AVCU_API_LogCallback (void* ptr, int level, const char *format, va_list args)
{
    int i=0;
    X10 parm_ptrs = {0};
    int num_of_args = 0;
    char *fmt = (char*)format;

    DIAG_DECLARE_FUNCTION("AVCU_API_LogCallback");

    if (level > av_log_get_level())
    {
        return;
    }

    num_of_args = getNumOfArgs(fmt);
    if(num_of_args)
    {
        for (i = 0; i < num_of_args; i++)
        {
            /*lint -e 124 */
            /* va_arg declared as a macro, thus "returns" void,
               while in fact return the type we are requesting for */
            parm_ptrs[i] = va_arg(args, char*);
            /*lint +e 124 */
        }
    }

    switch (level)
    {
        case AV_LOG_INFO:
        case AV_LOG_VERBOSE:
        case AV_LOG_DEBUG:
            switch(num_of_args)
            {
                case 0:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt));
                            break;

                case 1:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0]));
                            break;

                case 2:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1]));
                            break;

                case 3:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2]));
                            break;

                case 4:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3]));
                            break;

                case 5:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4]));
                            break;

                case 6:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5]));
                            break;

                case 7:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6]));
                            break;

                case 8:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7]));
                            break;

                case 9:     DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8]));
                            break;

                case 10:    DIAG_LOG_INFO(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8], parm_ptrs[9]));
                            break;

                default:
                            break;
            }
            break;

        case AV_LOG_WARNING:
            switch(num_of_args)
            {
                case 0:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt));
                            break;

                case 1:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0]));
                            break;

                case 2:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1]));
                            break;

                case 3:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2]));
                            break;

                case 4:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3]));
                            break;

                case 5:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4]));
                            break;

                case 6:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5]));
                            break;

                case 7:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6]));
                            break;

                case 8:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7]));
                            break;

                case 9:     DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8]));
                            break;

                case 10:    DIAG_LOG_WARN(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8], parm_ptrs[9]));
                            break;

                default:
                            break;
            }
            break;

        case AV_LOG_ERROR:
            switch(num_of_args)
            {
                case 0:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt));
                            break;

                case 1:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0]));
                            break;

                case 2:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1]));
                            break;

                case 3:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2]));
                            break;

                case 4:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3]));
                            break;

                case 5:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4]));
                            break;

                case 6:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5]));
                            break;

                case 7:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6]));
                            break;

                case 8:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7]));
                            break;

                case 9:     DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8]));
                            break;

                case 10:    DIAG_LOG_ERROR(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8], parm_ptrs[9]));
                            break;

                default:
                            break;
            }
            break;

        case AV_LOG_FATAL:
        case AV_LOG_PANIC:
            switch(num_of_args)
            {
                case 0:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt));
                            break;

                case 1:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0]));
                            break;

                case 2:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1]));
                            break;

                case 3:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2]));
                            break;

                case 4:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3]));
                            break;

                case 5:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4]));
                            break;

                case 6:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5]));
                            break;

                case 7:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6]));
                            break;

                case 8:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7]));
                            break;

                case 9:     DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8]));
                            break;

                case 10:    DIAG_LOG_FATAL(gAvcuSegmentId, (fmt, parm_ptrs[0], parm_ptrs[1], parm_ptrs[2], parm_ptrs[3], parm_ptrs[4], parm_ptrs[5], parm_ptrs[6], parm_ptrs[7], parm_ptrs[8], parm_ptrs[9]));
                            break;

                default:
                            break;
            }
            break;

        default:
            break;
    }

    return;
}
/*lint +e818 */
#endif /* AVCU_RELEASE_BUILD */


/* init DIAG segments */
static SYSTEM_STATUS initDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    /*#if (defined(DIAG_DEBUG) || defined(DIAG_RELEASE_DBG))*/

    DIAG_DECLARE_FUNCTION("initDiagSegments");

    status = DIAG_LOG_Init();
    /* no point in throwing exception, no printing if error */
    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = DIAG_LOG_RegisterTraceSegment(
                "AVCU", strlen("AVCU"),
                NULL /* Irrelevant an RPC table */, &gAvcuSegmentId);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to register AVCU trace segment, status=%#x", status));
    }

    EXCEPTION_HANDLER;
    /*#endif*/
    return status;
}

#ifdef ANALYZE_MEMORY_USAGE
AVFormatContext *get_ffmpeg_context(void);
AVFormatContext *get_ffmpeg_context(void)
{
    if  ((g_avcu_context_array[0].is_in_use == AVCU_BOOL_TRUE) &&
            (g_avcu_context_array[0].main_container.p_ffmpeg_ctx != NULL))
        return g_avcu_context_array[0].main_container.p_ffmpeg_ctx;
    else
        return NULL;
}
#endif /* ANALYZE_MEMORY_USAGE */



STATUS AVCU_API_ReadDiagnosticsCallback(ABR_DIAGNOSTICS_REPORT *diag_report, XCONNECTION *xconn)
{
    STATUS status = NOT_OK;
    if(diag_report != NULL)
    {
        AVCU_LockDiagnosticsMutex();
        memcpy(&diag_report->avcu_diags, &g_avcu_diagnostics, sizeof(AVCU_ABR_DIAGNOSTICS));

        diag_report->avcu_diags.xconnection= *xconn;
        diag_report->avcu_diags.max_video_segment_size = g_avcu_diagnostics.max_video_segment_size;

#ifdef CONFIG_ENABLE_CDM_SUPPORT
        if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_HLS && g_avcu_diagnostics.drm_type == AVCU_API_DRM_TYPE_CLEARKEY)
        {
            diag_report->avcu_diags.license_fetch_time_avg = g_clearKeyDiagnostics.license_fetch_time_avg;
            diag_report->avcu_diags.license_fetch_last_error = g_clearKeyDiagnostics.license_fetch_last_error;
            diag_report->avcu_diags.license_fetch_num_failures = g_clearKeyDiagnostics.license_fetch_num_failures;
            diag_report->avcu_diags.decryption_time_average = g_clearKeyDiagnostics.decryption_time_average;
        }
#ifdef FEATURE_DASH_WIDEVINE_DRM
        else if(g_avcu_diagnostics.content_type == AVCU_API_CONTENT_TYPE_DASH)
        {
            diag_report->avcu_diags.drm_provision_complete = g_widevineDiagnostics.drm_provision_complete;
            diag_report->avcu_diags.license_fetch_time_avg = g_widevineDiagnostics.license_fetch_time_avg;
            diag_report->avcu_diags.license_fetch_last_error = g_widevineDiagnostics.license_fetch_last_error;
            diag_report->avcu_diags.license_fetch_num_failures = g_widevineDiagnostics.license_fetch_num_failures;
            diag_report->avcu_diags.decryption_time_average = g_widevineDiagnostics.decryption_time_average;
        }
#endif /* FEATURE_DASH_WIDEVINE_DRM */
#endif /* CONFIG_ENABLE_CDM_SUPPORT */
        AVCU_UnlockDiagnosticsMutex();

        status = OK;
    }
    return status;
}

SYSTEM_STATUS AVCU_API_SetHttpRequestHeaderParams(uint32_t sessionHandle, AVCU_API_HTTP_REQUEST_HEADERS_PARAMS request_header_params)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_SESSION *p_session = NULL;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;
    uint32_t header_count = 0;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetHttpRequestHeaderParams");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", sessionHandle, status));

    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", sessionHandle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    p_session->request_header_params.http_header_info = (AVCU_API_REQUEST_HEADER_INFO*)AVCU_MEM_malloc((request_header_params.num_of_header_info) * sizeof(AVCU_API_REQUEST_HEADER_INFO));
    if(p_session->request_header_params.http_header_info != NULL)
    {
        memset(p_session->request_header_params.http_header_info,0,((request_header_params.num_of_header_info) * sizeof(AVCU_API_REQUEST_HEADER_INFO)));
        for(header_count = 0; header_count < request_header_params.num_of_header_info; header_count++)
        {
            p_session->request_header_params.http_header_info[header_count].header = (char*)AVCU_MEM_malloc((request_header_params.http_header_info[header_count].http_header_len + 1) * sizeof(char));
            if(p_session->request_header_params.http_header_info[header_count].header != NULL)
            {
                memset(p_session->request_header_params.http_header_info[header_count].header,0,(request_header_params.http_header_info[header_count].http_header_len + 1));
                strncpy(p_session->request_header_params.http_header_info[header_count].header,request_header_params.http_header_info[header_count].header,(request_header_params.http_header_info[header_count].http_header_len));
                p_session->request_header_params.http_header_info[header_count].http_header_len = request_header_params.http_header_info[header_count].http_header_len ;
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for header, session_handle = %u", sessionHandle));
                status = AVCU_API_STATUS_FAILURE;
                break;
            }
        }
        p_session->request_header_params.num_of_header_info = request_header_params.num_of_header_info;
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory for header info, session_handle = %u", sessionHandle));
        status = AVCU_API_STATUS_FAILURE;
    }

    /* Free the allocated memory for any failures */
    if(status == AVCU_API_STATUS_FAILURE)
    {
        for(header_count = 0; header_count < p_session->request_header_params.num_of_header_info; header_count++)
        {
            if(p_session->request_header_params.http_header_info[header_count].header != NULL)
            {
                AVCU_MEM_free(p_session->request_header_params.http_header_info[header_count].header);
                p_session->request_header_params.http_header_info[header_count].header = NULL;
            }
        }
        if(p_session->request_header_params.http_header_info != NULL)
        {
            AVCU_MEM_free(p_session->request_header_params.http_header_info);
            p_session->request_header_params.http_header_info = NULL;
        }
        p_session->request_header_params.num_of_header_info = 0;
    }

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);
    return status;
}

void AVCU_GetRequestHeaderParams(AVCU_API_HTTP_REQUEST_HEADERS_PARAMS* request_header_params)
{
    uint32_t handle = 0 , indx = 0;;
    AVCU_CONTEXT *p_context = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_GetRequestHeaderParams");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if(AVCU_API_STATUS_OK == retrieve_current_context_handle(&handle))
    {
        if(handle)
        {
            if(AVCU_API_STATUS_OK == retrieve_context_from_handle(handle, &p_context))
            {
                if(p_context != NULL)
                {
                    for (indx = 0U;indx < MAX_NUM_AVCU_SESSIONS; indx++)
                    {
                       if(g_avcu_session_array[indx].ctx == p_context)
                       {
                            if( g_avcu_session_array[indx].request_header_params.num_of_header_info > 0)
                            {
                               request_header_params->num_of_header_info = g_avcu_session_array[indx].request_header_params.num_of_header_info;
                               request_header_params->http_header_info = g_avcu_session_array[indx].request_header_params.http_header_info;
                            }
                            break;
                        }
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("context is null"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("retrieving context failed"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to locate the handle"));
        }
    }
}

SYSTEM_STATUS AVCU_API_SetHLSCopyProtectionStatus(uint32_t sessionHandle, AVCU_API_HDCP_STATUS copyProtectionStatus)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_SESSION *p_session = NULL;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;

    DIAG_DECLARE_FUNCTION("AVCU_API_SetHLSCopyProtectionStatus");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = retrieve_session_from_handle(sessionHandle, &p_session);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", sessionHandle, status));

    status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", sessionHandle, status));
    sessionLocked = AVCU_BOOL_TRUE;

    /* Update the copy protection status in AVCU session. */
    p_session->copy_protection_status = copyProtectionStatus;

    DIAG_LOG_INFO(gAvcuSegmentId, (" p_session->copy_protection_status is set to : %d", copyProtectionStatus));

    if (sessionLocked == AVCU_BOOL_TRUE)
    {
        (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
    }

    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);

    return status;
}

void AVCU_LockDiagnosticsMutex()
{
    SYSTEM_STATUS status;

    status = AVCU_COMMON_MutexLock(&f_avcu_diag_mutex);
    if(status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_LockDiagnosticsMutex failed"));
    }
}

void AVCU_UnlockDiagnosticsMutex()
{
    SYSTEM_STATUS status;

    status = AVCU_COMMON_MutexUnlock(&f_avcu_diag_mutex);

    if(status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_UnlockDiagnosticsMutex failed"));
    }
}

void AVCU_LockPlayStatusInfoMutex()
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_LockPlayStatusInfoMutex");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = AVCU_COMMON_MutexLock(&f_play_status_info_mutex);
    if(status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_LockPlayStatusInfoMutex failed"));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);

}
void AVCU_UnlockPlayStatusInfoMutex()
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_UnlockPlayStatusInfoMutex");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    status = AVCU_COMMON_MutexUnlock(&f_play_status_info_mutex);
    if(status != AVCU_API_STATUS_OK)
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("AVCU_UnlockPlayStatusInfoMutex failed"));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);

}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
SYSTEM_STATUS AVCU_TNL_EventCallback(uint32_t avcuSessionHandle, TNL_EVENT_TYPE eventType, const uint8_t *eventData)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_SESSION *p_session = NULL;
    AVCU_BOOL sessionLocked = AVCU_BOOL_FALSE;
    AVCU_API_TNL_DECODE_REQUEST *decode_request = NULL;
    AVCU_API_TNL_POSITION_REQUEST *postion_request = NULL

    DIAG_DECLARE_FUNCTION("AVCU_TNL_EventCallback");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if(NULL != eventData)
    {
        status = retrieve_session_from_handle(avcuSessionHandle, &p_session);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to retrieve session for handle=%#x, status=%#x", avcuSessionHandle, status));

        status = AVCU_COMMON_MutexLock(&(p_session->sessionMutex));
        STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to lock session mutex for handle=%#x, status=%#x", avcuSessionHandle, status));
        sessionLocked = AVCU_BOOL_TRUE;

        if ((p_session->stream_status == AVCU_API_STREAM_STATUS_DESTROYING) ||
            (p_session->stream_status == AVCU_API_STREAM_STATUS_ILLEGAL_DATA))
        {
            DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("Ignoring the request as session failure or destroy in progress"));
        }
        else
        {
            switch(eventType)
            {
                case TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS:
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS received in AVCU callback"));

                    if((NULL != p_session) && (NULL != p_session->abr_wrapper_handle))
                    {
                        status = AVCU_ABR_WRAPPER_API_GetIframeDetails(p_session->abr_wrapper_handle, (AVCU_API_TNL_IFRAME_DETAILS_REQUEST *) eventData);

                        DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_ABR_WRAPPER_API_GetIframeDetails() status  = 0x%x", status));
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("p_seesion OR abr_wrapper_handle is NULL."));
                        status = AVCU_API_STATUS_FAILURE;
                    }

                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS Finished with status : 0X%x.", status));

                    break;

                case TNL_EVENT_TYPE_REQUEST_DECODE:
                    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" TNL_EVENT_TYPE_REQUEST_DECODE received in AVCU callback"));

                    decode_request = (AVCU_API_TNL_DECODE_REQUEST *)eventData;

                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" decode_request->startSegmentNumber = %u, segmentCount = %u, initSegmentPath = %s, segmentFileNamePrefixWithPath = %s, decode_request->segmentFileNameSuffix = %s, decode_request->decodedIframeFileNamePrefixWithPath = %s, decode_request->decodedIframeFileNameSuffix = %s", decode_request->startSegmentNumber, decode_request->segmentCount, decode_request->initSegmentPath, decode_request->segmentFileNamePrefixWithPath, decode_request->segmentFileNameSuffix, decode_request->decodedIframeFileNamePrefixWithPath, decode_request->decodedIframeFileNameSuffix));

                    status = AVCU_TNL_DecodeIframes((AVCU_API_TNL_DECODE_REQUEST *)eventData);
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" TNL_EVENT_TYPE_REQUEST_DECODE Finished with status : 0X%x.", status));
                    break;

                case TNL_EVENT_TYPE_REQUEST_POSITION_PARAM:
                    postion_request = (AVCU_API_TNL_POSITION_REQUEST*)eventData;

                    /* Current position is mid of download window */
                    if(pos_for_tnl < 0)
                    {
                        postion_request->position = 0;
                    }
                    else
                    {
                        postion_request->position = (uint32_t)pos_for_tnl;
                    }

                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" TNL_EVENT_TYPE_REQUEST_WINDOW_PARAM Pos:%d.", postion_request->position));
                    break;
                default:
                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, (" Unsupported Event from TNL HANDLER is received in AVCU"));
                    break;
            }

        }

        if (sessionLocked == AVCU_BOOL_TRUE)
        {
            (void)AVCU_COMMON_MutexUnlock(&(p_session->sessionMutex));
        }
    }
    else
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, (" ERROR! NULL eventData"));
    }

    EXCEPTION_HANDLER;

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, status);

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" Exit with status : 0X%x.", status));
    return status;
}

SYSTEM_STATUS AVCU_TNL_DecodeIframes(AVCU_API_TNL_DECODE_REQUEST *decode_request)
{
    SYSTEM_STATUS               stat = AVCU_API_STATUS_OK;
    AVCU_TNL_DECODE_CONTEXT *p_context = &g_tnl_decode_context;
    AVCU_BOOL continue_decode = AVCU_BOOL_TRUE;

    DIAG_DECLARE_FUNCTION("AVCU_TNL_DecodeIframes");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    while(continue_decode)
    {
        memset(p_context, 0, sizeof(AVCU_TNL_DECODE_CONTEXT));

        segment_reader_reset(&(p_context->segment_reader), decode_request);

        p_context->decode_request = decode_request;//store the decode_request inside context.
        p_context->start_segment = decode_request->startSegmentNumber;

        stat = AVCU_TNL_CreateDecodeContext(p_context);

        DIAG_LOG_INFO(gAvcuSegmentId, (" AVCU_TNL_CreateDecodeContext() stat = 0x%x", stat));

        if(stat == AVCU_API_STATUS_OK)
        {
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" AVCU_TNL_CreateDecodeContext successful. Proceed to decode"));

            stat = AVCU_TNL_Decode(decode_request, p_context);

            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("  AVCU_TNL_Decode() stat = %d", stat));
        }

        if(NULL != p_context->sws_ctx)
        {
            sws_freeContext(p_context->sws_ctx);
            p_context->sws_ctx = NULL;
        }

        if(NULL != p_context->segment_reader.segment_sizes)
        {
            AVCU_MEM_free(p_context->segment_reader.segment_sizes);
            p_context->segment_reader.segment_sizes = NULL;
        }

        /* Have we got all requested frames? */
        if(p_context->frame < (decode_request->segmentCount-1))
        {
            /* No we haven't. decode_single would have created a hole at this index.
             * Move to next segment and let's try Decode again .
             */
            decode_request->startSegmentNumber += p_context->frame+1;
            decode_request->segmentCount -= p_context->frame+1;
            decode_request->frameLimit -= p_context->frame+1;
        }
        else
        {
            /* Got all frames. */
            continue_decode = AVCU_BOOL_FALSE;
        }
    };

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" OUT: stat = %d", stat));

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, stat);

    return stat;
}

AVErrorString(int errnum, char* error_string)
{
    char buf[AVCU_FFMPEG_ERROR_STRING_LENGTH];

    //if (av_strerror(errnum, buf, AVCU_FFMPEG_ERROR_STRING_LENGTH) < 0) {
    if (FFMPEG_AV_STRERROR(errnum, buf, AVCU_FFMPEG_ERROR_STRING_LENGTH) < 0) {
         strcpy(error_string, "libav: Unkown error");
    }

    memcpy(error_string, buf, AVCU_FFMPEG_ERROR_STRING_LENGTH);

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" Error string = %s", error_string));
}

SYSTEM_STATUS AVCU_TNL_Decode(AVCU_API_TNL_DECODE_REQUEST *decode_request, AVCU_TNL_DECODE_CONTEXT *p_context)
{
    SYSTEM_STATUS               stat = AVCU_API_STATUS_OK;
    int ret = -1;
    int videoindex = -1;
    int stream_index = -1;
    AVCodec *codec = NULL;
    bool file_end = false;
    int decode_rc = 0;
    ScratchPad scratchPad = {0};
    int count = 1;
    bool is_input_opened = false;
#ifdef AVCU_TNL_ANALYZE_DECODE_TIME
    struct  timespec ts;
    unsigned long start_time = 0;
    unsigned long end_time = 0;
#endif

    scratchPad.size = p_context->decode_request->width * p_context->decode_request->height * 3;
    scratchPad.data = (uint8_t *)AVCU_MEM_malloc(scratchPad.size);

    if(NULL != scratchPad.data)
    {
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" Calling FFMPEG_OPEN_INPUT_STREAM"));
        ret= FFMPEG_OPEN_INPUT_STREAM(&(p_context->p_avformat_context), p_context->p_byte_io_context, "dummy", NULL, NULL);
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" After FFMPEG_OPEN_INPUT_STREAM : err = %d, 0x%x", ret, ret));

        if(ret < 0)
        {
            char buf[AVCU_FFMPEG_ERROR_STRING_LENGTH] = {0};

            AVErrorString(ret, buf);

            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, (" avformat_open_input() failed, Error string = %s", buf));
        }
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((ret >= 0), stat, AVCU_API_STATUS_FAILURE, ("avformat_open_input() failed with ret=%#x", ret));

        is_input_opened = true;
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("  avformat_open_input() successful."));

        // Peek into stream (for some containers).
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" Calling FFMPEG_AV_FIND_STREAM_INFO"));
        ret = FFMPEG_AV_FIND_STREAM_INFO(p_context->p_avformat_context);
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" After Calling FFMPEG_AV_FIND_STREAM_INFO: ret = %d",ret));
        if(ret < 0)
        {
            char buf[AVCU_FFMPEG_ERROR_STRING_LENGTH] = {0};

            AVErrorString(ret, buf);
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, (" FFMPEG_AV_FIND_STREAM_INFO = avformat_find_stream_info() failed with error string : %s", buf));
        }

        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((ret >= 0), stat, AVCU_API_STATUS_FAILURE, ("avformat_find_stream_info() failed with ret=%#x", ret));

        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" Num streams: %d", p_context->p_avformat_context->nb_streams));

        // Find which code stream is audio or video or subtitles
        videoindex = FFMPEG_AV_FIND_BEST_STREAM(p_context->p_avformat_context, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
        if(videoindex == -1)
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, (" ERR: av_find_best_stream failed!"));
        }
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((videoindex != -1), stat, AVCU_API_STATUS_FAILURE, ("av_find_best_stream() failed"));

        /* avcodec_parameters_to_context and alloc codec context in newer ffmpeg; */
        p_context->codec_context = p_context->p_avformat_context->streams[videoindex]->codec;
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" Dimensions read from codec_context : w,h = %d, %d", p_context->codec_context->width, p_context->codec_context->height));

        /* Get a video decoder using id found in mp4 */
        //h264 decoder must be enabled in ffmpeg compilation if dealing with h.264 content
        codec = FFMPEG_AVCODEC_FIND_DECODER(p_context->codec_context->codec_id);
        if (codec==NULL)
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("avcodec_find_decoder() : codec not found (was looking for id = %d) in mp4", p_context->codec_context->codec_id));
        }
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((codec != NULL), stat, AVCU_API_STATUS_FAILURE, ("avcodec_find_decoder() failed"));

#if LIBAVCODEC_VERSION_MAJOR >= 58
        if(codec->capabilities & AV_CODEC_CAP_TRUNCATED)
#else
        if(codec->capabilities & CODEC_CAP_TRUNCATED)
#endif
        {
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("codec->capabilities & CODEC_CAP_TRUNCATED"));
#if LIBAVCODEC_VERSION_MAJOR >= 58
            p_context->codec_context->flags |= AV_CODEC_FLAG_TRUNCATED; /* we do not send complete frames */
#else
             p_context->codec_context->flags |= CODEC_FLAG_TRUNCATED;
#endif
        }
        else
        {
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("else case of codec->capabilities & CODEC_CAP_TRUNCATED"));
        }

        ret = FFMPEG_AVCODEC_OPEN(p_context->codec_context, codec, NULL);
        if(ret < 0)
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("could not open codec"));
        }
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((ret >= 0 ), stat, AVCU_API_STATUS_FAILURE, ("avcodec_open2() failed, ret = 0x%x", ret));

        if (p_context->picture == NULL)
        {
            p_context->picture = FFMPEG_AVCODEC_ALLOC_FRAME();
            if (p_context->picture == NULL)
            {
                DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("avcodec_alloc_frame() failed."));
            }
            COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->picture != NULL), stat, AVCU_API_STATUS_FAILURE, ("avcodec_alloc_frame() failed"));
        }

        // Assign packet
        FFMPEG_AV_INIT_PACKET(&(p_context->pkt));
        p_context->frame = 0;

#ifdef AVCU_TNL_ANALYZE_DECODE_TIME
        if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
        {
            start_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
        }
        printf("\nDecode start TIME(milli) = %lu\n", start_time);
#endif

        while ((!file_end) && ((p_context->decode_request->frameLimit == 0) || (p_context->frame < p_context->decode_request->frameLimit)))
        {
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("inside while, calling av_read_frame"));

            ret = FFMPEG_AV_READ_FRAME(p_context->p_avformat_context, &(p_context->pkt));
            if(ret < 0)
            {
                if(ret == AVERROR(EAGAIN))
                {
                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("av_read_frame returns EAGAIN, continue to read the next frame"));
                    continue;
                }
                else if(ret == AVERROR_EOF)
                {
                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("av_read_frame returned AVERROR_EOF"));
                }
                else
                {
                    DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("av_read_frame returned error other than EAGAIN or AVERROR_EOF : err = %d", ret));
                    /* Keep Misra happy */
                }
            }

            stream_index = p_context->pkt.stream_index;
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Stream index = %d ret=%d.",  p_context->pkt.stream_index, ret));

            if (p_context->pkt.stream_index == videoindex)
            {
                if (ret >= 0)
                {
                    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Packet: pts=%d, duration=%d (%d/%d), size=%d@%p, sidedata count=%d", p_context->pkt.pts, p_context->pkt.duration,
                           p_context->p_avformat_context->streams[0]->time_base.num,
                           p_context->p_avformat_context->streams[0]->time_base.den,
                           p_context->pkt.size,
                           p_context->pkt.data,
                           p_context->pkt.side_data_elems));

                    decode_rc = decode_single(p_context, scratchPad.data, scratchPad.size);

                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("after calling decode_single 1, decode_rc = %d", decode_rc));
                    if (decode_rc < 0)
                    {
                        file_end = true;
                    }
                }
                else
                {
                    file_end = true;
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("av_read_frame end! rc = %d", ret));
                }
            }

            /* Free the packet. */
            av_free_packet(&(p_context->pkt));
            memset(&(p_context->pkt), 0, sizeof(AVPacket));
        }

        /* Often the 'last' (in our case the 'only') frame comes only on calling this again but
         * with packet size 0 */
        if (stream_index == videoindex)
        {
            p_context->pkt.size = 0;
            while ((decode_rc >= 0)
               && ((p_context->decode_request->frameLimit == 0) || (p_context->frame < p_context->decode_request->frameLimit)))
            {
                count ++;
                DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("calling decode_single 2"));
                decode_rc = decode_single(p_context, scratchPad.data, scratchPad.size);
                DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Trailing call %d gave rc=%d", count, decode_rc));
            }
        }

#ifdef AVCU_TNL_ANALYZE_DECODE_TIME
    if(clock_gettime( CLOCK_MONOTONIC, &ts) != -1)
    {
        end_time = ( ts.tv_sec * 1000 ) + ( ts.tv_nsec / 1000000L);
    }
    printf("\nDecode end TIME(milli) = %lu\n", end_time);
    printf("\nTime taken to Decode %d framaes = %lu. Per frame decode time= %d\n",  p_context->frame, (end_time - start_time), ( ((uint32_t)(end_time - start_time))/(p_context->frame ? p_context->frame : 1)) );
#endif
    }
    else
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Unable to allocate mem for scratchPad.data"));
        stat = AVCU_API_STATUS_FAILURE;
    }

    EXCEPTION_HANDLER;

    if(stat != AVCU_API_STATUS_OK)
    {
        /* free base buffer if it has been allocated */
        DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("IN EXCEPTION_HANDLER!!!"));
    }
    else
    {
        DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("IN EXCEPTION_HANDLER, stats= OK :-)"));
    }

    if(p_context->codec_context)
    {
        avcodec_close(p_context->codec_context);
        p_context->codec_context = NULL;
    }

    if (p_context->picture)
    {
    /*av_frame_free shall be used for ffmpeg version 4.2.2*/
#if LIBAVCODEC_VERSION_MAJOR >= 58
        av_frame_free(&p_context->picture);
#else
        av_free(p_context->picture);
#endif
        p_context->picture = NULL;
    }

    if(NULL != scratchPad.data)
    {
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("freeing scratcdPad.data "));
        AVCU_MEM_free(scratchPad.data);
        scratchPad.data = NULL;
    }

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Destroying decode context "));
    AVCU_TNL_DestroyDecodeContext(p_context);

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("OUT: stat = 0x%x ", stat));
    return stat;
}

int decode_single(AVCU_TNL_DECODE_CONTEXT *p_context, uint8_t *scratchPad, int scratchPadSize)
{
    int got_picture = 0, len = 0;
    char out_file[128] = {0};
    int segment_indx = 0;

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Entered: decode_single(): scratchPadSize = %d. Calling avcodec_decode_video2()", scratchPadSize));
    len = FFMPEG_AVCODEC_DECODE_VIDEO2(p_context->codec_context, p_context->picture, &got_picture, &(p_context->pkt));

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("After avcodec_decode_video2(): len = %d", len));

    if (len < 0) {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Error decoding frame :%d", p_context->frame));
        return len;
    }

    if (got_picture)
    {
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("got_picture. p_context->picture->width = %d, p_context->picture->height=%d", p_context->picture->width, p_context->picture->height));
        if (p_context->picture->pict_type == AV_PICTURE_TYPE_I)
        {
            /* Below block handles 0size file in middle of download files
             * It will create hole (or empty) decode file
             */
            /* segments counts from 1...n Frames count from 0...n-1 */
            segment_indx = p_context->frame+1;
            if(segment_indx <= (p_context->segment_reader.seg_count))
            {
                /* Is SegmentSize corresponding to this frame is 0? */
                if(p_context->segment_reader.segment_sizes[segment_indx] == 0)
                {
                    /* Implies got_picture is from next segment.
                     * For 0size segs, no decoded file will be generated.
                     * Create a hole by increamenting index.
                     */
                    p_context->frame++;
                    /* If a empty decode file is needed as a place holder, create one here. */
                }
            }
            sprintf(out_file, "%s%04d%s", p_context->decode_request->decodedIframeFileNamePrefixWithPath, (p_context->start_segment + p_context->frame), p_context->decode_request->decodedIframeFileNameSuffix);

            DIAG_LOG_AVCU_TNL_MIL2(gAvcuSegmentId, ("Saving frame Seg# %d to %s", (p_context->start_segment + p_context->frame), out_file));

            frame_to_ppm(p_context, out_file, scratchPad, scratchPadSize);

            p_context->frame ++;
        }
    }
    else
    {
        DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("No picture yet, ate : %d bytes", len));

        if (p_context->pkt.size == 0)
        {
            /* Below block handles 0size file(s) in end of download files
             * It will create hole (or empty) decode file
             */
            /* segments counts from 1...n Frames count from 0...n-1 */
            segment_indx = p_context->frame+1;
            if(segment_indx <= (p_context->segment_reader.seg_count))
            {
                /* Is SegmentSize corresponding to this frame is 0? */
                if(p_context->segment_reader.segment_sizes[segment_indx] == 0)
                {
                    /* got_picture is false, as segment size is 0.
                     * For 0size segs, no decoded file will be generated.
                     * Create a hole by increamenting index. And try next segment.
                     */
                    p_context->frame++;
                    return 0;
                    /* If a empty decode file is needed as a place holder, create one here. */
                }
                /* Below block handles corrupt file(s) in end of download files
                 * It will create hole (or empty) decode file
                 */
                else
                {
                    /* No picture as segment maybe corrupt. Exit and DECODE afreash from next segment */
                    DIAG_LOG_AVCU_TNL_MIL2(gAvcuSegmentId, ("skipping corrupt Seg# %d ",
                        (p_context->start_segment + p_context->frame)));
                }
            }
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("p_context->pkt.size =0, returning"));
            return -1;
        }
    }

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("decode_single(): returning, p_context->frame = %d, len = %d", p_context->frame, len));
    return len;
}

void frame_to_ppm(AVCU_TNL_DECODE_CONTEXT *p_context, char* filename, uint8_t *scratchPad, int scratchPadSize)
{
    FILE *f;
    char ppm_hdr[64];
    int ppm_hdr_size = 0;
    int ret = 0;

    if((NULL != p_context) && (NULL != filename) && (NULL != scratchPad) )
    {
        uint8_t *rgbData[1] = { scratchPad };
        int rgbDataLineSize[1] = { p_context->decode_request->width * 3 };
        if(!p_context->sws_ctx)
        {
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("creating p_context->sws_ctx"));
#if LIBAVCODEC_VERSION_MAJOR >= 58
            p_context->sws_ctx = FFMPEG_SWS_GETCONTEXT( p_context->picture->width, p_context->picture->height, p_context->picture->format,  p_context->decode_request->width,  p_context->decode_request->height, AV_PIX_FMT_RGB24, SWS_FAST_BILINEAR, 0, 0, 0);
#else
            p_context->sws_ctx = FFMPEG_SWS_GETCONTEXT( p_context->picture->width, p_context->picture->height, p_context->picture->format,  p_context->decode_request->width,  p_context->decode_request->height, PIX_FMT_RGB24, SWS_FAST_BILINEAR, 0, 0, 0);
#endif
        }
        else
        {
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("p_context->sws_ctx exists. Not creating again"));
        }

        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("0: %p, %d \n", p_context->picture->data[0], p_context->picture->linesize[0]));
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("1: %p, %d \n", p_context->picture->data[1], p_context->picture->linesize[1]));
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("2: %p, %d \n", p_context->picture->data[2], p_context->picture->linesize[2]));

        ppm_hdr_size = snprintf(ppm_hdr, 64, "P6\n%d %d\n%d\n", p_context->decode_request->width, p_context->decode_request->height, 255);

        f = fopen(filename,"w");
        fwrite(ppm_hdr, 1, ppm_hdr_size, f);

        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling sws_scale"));

        ret = FFMPEG_SWS_SCALE(p_context->sws_ctx, p_context->picture->data, p_context->picture->linesize, 0, p_context->picture->height, rgbData, rgbDataLineSize);
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("After calling sws_scale: ret = %d", ret));

        fwrite(scratchPad, 1, (rgbDataLineSize[0]*(p_context->decode_request->height)), f);
        fclose(f);
    }
}

SYSTEM_STATUS AVCU_TNL_DestroyDecodeContext(AVCU_TNL_DECODE_CONTEXT *p_context)
{
    SYSTEM_STATUS               stat = AVCU_API_STATUS_OK;

    if(NULL != p_context)
    {
#ifdef FREE_BASE_BUFFER_AT_FFMPEG_CLIENT
        if(p_context->p_avformat_context)
        {
            FFMPEG_COLSE_INPUT_FILE(p_context->p_avformat_context);
        }
        if (p_context->base_ptr_bkup!= NULL)
        {
             if (p_context->p_byte_io_context->buffer != p_context->base_ptr_bkup )
            {
#if LIBAVCODEC_VERSION_MAJOR >= 58
            if(p_context->p_byte_io_context->buffer!=NULL)
                av_free(p_context->p_byte_io_context->buffer);
#else
                av_free(p_context->base_ptr_bkup);
#endif

           }
    }
#if LIBAVCODEC_VERSION_MAJOR >= 58
    //Do nothing as this buffer is freed in previous step.
#else
       av_free(p_context->p_byte_io_context->buffer);
#endif
#else
       av_free(p_context->p_byte_io_context->buffer);
       if(p_context->p_avformat_context)
       {
           FFMPEG_COLSE_INPUT_FILE(p_context->p_avformat_context);
       }
#endif
#if LIBAVCODEC_VERSION_MAJOR >= 58
        avio_context_free(&(p_context->p_byte_io_context));
#else
        av_free(p_context->p_byte_io_context);
#endif
    }
    return stat;
}

SYSTEM_STATUS AVCU_TNL_CreateDecodeContext(AVCU_TNL_DECODE_CONTEXT *p_context)
{
    SYSTEM_STATUS               stat = AVCU_API_STATUS_OK;
    int                         is_base_buffer = 0;
    int                         is_put_byte_allocated = 0;
    int                         is_format_context_allocated = 0;
    int                         err = 0;

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL context pointer has been arrived, stat=%#x", stat));

    p_context->buffer_size = AVCU_TNL_FFMPEG_READ_BUFFER_SIZE;
#if LIBAVCODEC_VERSION_MAJOR >= 58
    p_context->base_ptr = (uint8_t*) av_malloc(p_context->buffer_size  +AV_INPUT_BUFFER_PADDING_SIZE);
#else
    p_context->base_ptr = (uint8_t*) av_malloc(p_context->buffer_size  +FF_INPUT_BUFFER_PADDING_SIZE);
#endif
    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("After 32kb av_malloc(): ptr = %p", p_context->base_ptr));
    p_context->base_ptr_bkup = p_context->base_ptr;

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->base_ptr != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate %d bytes for tnl deocde buffer, stat=%#x", p_context->buffer_size, stat));

    is_base_buffer = 1;

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling FFMPEG_ALLOC_AVIO_CONTEXT"));
    p_context->p_byte_io_context = FFMPEG_ALLOC_AVIO_CONTEXT(
                                                                (unsigned char*)p_context->base_ptr,
                                                                (int)p_context->buffer_size,
                                                                0,
                                                                (void*)&g_tnl_decode_context, /* The void* cast is safe */
                                                                AVCU_IFRAME_Read,
                                                                NULL,
                                                                AVCU_IFRAME_Seek);

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("After Calling FFMPEG_ALLOC_AVIO_CONTEXT(avio_alloc_context): p_context->p_byte_io_context ptr = %p", p_context->p_byte_io_context));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->p_byte_io_context != NULL), stat, AVCU_API_STATUS_FAILURE, ("failed to allocate byte io context, stat=%#x", p_context->buffer_size, stat));

    is_put_byte_allocated = 1;

    /* Allocate the avformat context if needed */
    FFMPEG_AVFORMAT_ALLOC_CONTEXT(p_context->p_avformat_context, p_context->p_byte_io_context,is_format_context_allocated);

    stat = AVCU_API_STATUS_OK;

    EXCEPTION_HANDLER;

    if(stat != AVCU_API_STATUS_OK)
    {
        /* free base buffer if it has been allocated */
        DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("IN EXCEPTION_HANDLER!!!"));
        if(is_base_buffer != 0)
        {
            /* base buffer may be replaced by the ffmpeg, taking into consideration */
            if((p_context->p_byte_io_context != NULL) &&
                           (p_context->p_byte_io_context->buffer != NULL) &&
                           (p_context->p_byte_io_context->buffer != p_context->base_ptr))
            {
                DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("free 1 >>>>> av_free p_context->p_byte_io_context->buffer"));
                av_free(p_context->p_byte_io_context->buffer);
            }
            else
            {
                DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("else case p_context->base_ptr = %p", p_context->base_ptr));
                if(NULL != p_context->base_ptr )
                {
                    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("free 2 >>>>> av_free p_context->base_ptr\n"));
                    av_free(p_context->base_ptr);
                }
            }
        }

        /* reset and close all allocated resources on failure */
        if(is_put_byte_allocated != 0)
        {
            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("is_put_byte_allocated !=0, p_context->p_byte_io_context = %p", p_context->p_byte_io_context));
#if LIBAVCODEC_VERSION_MAJOR >= 58
            avio_context_free(&(p_context->p_byte_io_context));
#else
            av_free(p_context->p_byte_io_context);
#endif
        }

        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Calling FFMPEG_DESTROY_AVFORMAT_CONTEXT, p_context->p_avformat_contex = %p", p_context->p_avformat_context));
        /* Dealloc the avformat context */
        FFMPEG_DESTROY_AVFORMAT_CONTEXT(p_context->p_avformat_context,is_format_context_allocated);
    }
    else
    {
        /* print out milestone for the created context */
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Decode context created for TNL decoding"));
    }

    return stat;
}

void segment_reader_reset(AVCU_IframeSegmentReader *segment_reader, AVCU_API_TNL_DECODE_REQUEST *decode_request)
{
    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("segment_reader_reset start= %d, seg_count = %d", decode_request->startSegmentNumber, decode_request->segmentCount));

    segment_reader->cur_seg = -1;
    segment_reader->start_seg = decode_request->startSegmentNumber;
    segment_reader->seg_count = decode_request->segmentCount;
    memcpy(&(segment_reader->decode_request), decode_request, sizeof(AVCU_API_TNL_DECODE_REQUEST));//store the decode_request inside context->readerInfo

    prepare_reader(segment_reader);

    if (segment_reader->current_fp != NULL) {
        fclose(segment_reader->current_fp);
        segment_reader->current_fp = NULL;
    }
}

void prepare_reader(AVCU_IframeSegmentReader *segment_reader)
{
    struct stat _stat;
    char segment_path[128] = {0};
    int i = 0;

    if(NULL == segment_reader->segment_sizes)
    {
        segment_reader->segment_sizes = (int32_t *) AVCU_MEM_malloc(sizeof(int32_t) * (segment_reader->seg_count + 1));//+1 to include init segment
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Allocated mem for segment_reader->segment_sizes"));
    }

    if(NULL != segment_reader->segment_sizes)
    {

        segment_reader->total_size = 0;

        if (stat(segment_reader->decode_request.initSegmentPath, &_stat) == -1)
        {
            DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("Could not stat() %s, errno=%d", segment_reader->decode_request.initSegmentPath, errno));
        }
        else
        {
            segment_reader->segment_sizes[0] = _stat.st_size;
            segment_reader->total_size += _stat.st_size;
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("sizeof init segment = %d", _stat.st_size));
        }

        for (i = 0; i < segment_reader->seg_count; i++)
        {
            sprintf(segment_path, "%s%d%s", segment_reader->decode_request.segmentFileNamePrefixWithPath, (segment_reader->start_seg+i), segment_reader->decode_request.segmentFileNameSuffix);
            if (stat(segment_path, &_stat) == -1)
            {
                DIAG_LOG_AVCU_TNL_WARN(gAvcuSegmentId, ("Could not stat() %s, errno=%d", segment_reader->decode_request.initSegmentPath, errno));
            }
            else
            {
                segment_reader->segment_sizes[i+1] = _stat.st_size;//since init segment size is stored at 0th index, start from 1st index.
                segment_reader->total_size += _stat.st_size;
                DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("sizeof segment%d = %d", (segment_reader->start_seg+i),  _stat.st_size));
            }
        }
    }
    else
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("failed to allocate mem for segment_reader->segment_sizes"));
    }
}

int32_t read_concatenated(AVCU_IframeSegmentReader *segment_reader, uint8_t *buf, int buf_size)
{
    int32_t bytes_read = 0;

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("read_concatenated: segment_reader->current_fp = %d, segment_reader->cur_seg = %d, segment_reader->seg_count = %d", segment_reader->current_fp, segment_reader->cur_seg,  segment_reader->seg_count));
    if(segment_reader->current_fp == NULL)
    {
        if (segment_reader->cur_seg >= segment_reader->seg_count)
            return 0;

        if (position(segment_reader, segment_reader->cur_seg, 0) == -1)
            return 0;
    }

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Going to read from fp = %p, segment_reader->cur_seg = %d, segment_sizes[%d+1] = %d\n", segment_reader->current_fp, segment_reader->cur_seg, segment_reader->cur_seg, segment_reader->segment_sizes[segment_reader->cur_seg + 1]));

    bytes_read = fread(buf, 1, buf_size, segment_reader->current_fp);
    if (bytes_read == -1)
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Error in read: errno : %d", errno));
    }
    else if (bytes_read == 0)
    {
        FILE *cfp = segment_reader->current_fp;
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Empty read on seg# %d", segment_reader->cur_seg));
        segment_reader->cur_seg++;
        segment_reader->current_fp = NULL;
        fclose(cfp);
        return read_concatenated(segment_reader, buf, buf_size);
    }
    else if (bytes_read < buf_size)
    {
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Read %d on seg# %d", bytes_read, segment_reader->cur_seg));
        int trail = read_concatenated(segment_reader, buf+bytes_read, buf_size-bytes_read);
        if (trail >= 0)
        {
            bytes_read += trail;
        }
    }
    else
    {
        // Filled buffer.
        DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Read completed or buffer is filled. bytes_read=%d on seg# %d", bytes_read, segment_reader->cur_seg));
    }

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("EXIT read_concatenated: bytes_read = %d", bytes_read));
    return bytes_read;
}

int64_t position(AVCU_IframeSegmentReader *segment_reader, int segment_number, int64_t offset)
{
    char segment_path[128] = {0};

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("IN: position(): segment_number = %d, offset = %d", segment_number, offset));

    if ((segment_reader->cur_seg != segment_number) || (segment_reader->current_fp == NULL))
    {
        if (segment_reader->current_fp != NULL)
        {
            DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("IN: position(): segment_number = %d, offset = %d, current_fp not NULL", segment_number, offset));
            fclose(segment_reader->current_fp);
        }

        if (segment_number == -1)
        {
            segment_reader->cur_seg = -1;
            sprintf(segment_path, "%s", segment_reader->decode_request.initSegmentPath);
        }
        else
        {
            segment_reader->cur_seg = segment_number;
            sprintf(segment_path, "%s%d%s", segment_reader->decode_request.segmentFileNamePrefixWithPath, (segment_reader->cur_seg + segment_reader->start_seg), segment_reader->decode_request.segmentFileNameSuffix);

            DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, (" position(): segment_path = %s, current_fp not NULL", segment_path));
        }

        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Going to call fopen : %s", segment_path));
        segment_reader->current_fp = fopen((const char*)segment_path, "r");
        if (segment_reader->current_fp == NULL)
        {
            DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Error opening: %s, errno=%d , returning!!", segment_path, errno));
            return -1;
        }
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Opened %d at %s", segment_reader->cur_seg, segment_path));
    }

    off_t ofs = fseek(segment_reader->current_fp, offset, SEEK_SET);
    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("Seeked %d at %s to offset : %d", segment_reader->cur_seg, segment_path, ofs));
    if (ofs == -1)
    {
        DIAG_LOG_AVCU_TNL_ERROR(gAvcuSegmentId, ("Error seeking to %d for seg = %d, fd=%d, errno=%d", offset, segment_reader->cur_seg, segment_reader->current_fp,  errno));
    }

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, (" position returning: %d", ofs));

    return ofs;
}

/**  @brief Read Iframe data from /tmp/thumbnails/download/ path. (url socket).
 *              This function is registered to the ffmpeg ByteIOContext
 *  @param[in] opaque           context handle to read from.
 *  @param[in] buf                      buffer to store data read.
 *  @param[in] buf_size         buffer size/amount of data requested to read.
 *  @retval amount of data read.
 */
static int AVCU_IFRAME_Read(void *opaque, uint8_t *buf, int buf_size)
{
    uint32_t bytes_read = 0U;
    AVCU_TNL_DECODE_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

#ifdef ANALYZE_TIMING
        double  start, end;

        start = GetTimeInMilli();
#endif
    DIAG_DECLARE_FUNCTION("AVCU_IFRAME_Read");

    p_context = ( AVCU_TNL_DECODE_CONTEXT *)opaque;

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("IN: AVCU_IFRAME_Read: buf_size = %d, buf = %p", buf_size, buf));

    if(NULL != p_context)
    {
        bytes_read = read_concatenated(&(p_context->segment_reader), buf, buf_size);

#ifdef AVCU_TNL_PRINT_CONCATENATED_BUFFER
        {
            int i =0;
            printf("\n ==== Read BUFFER Start ====\n");
            for(i =0; i<bytes_read;i++)
            {
                printf("%02x", buf[i]);
            }
            printf("\n ==== Read BUFFER End ====\n");
            fflush(stdout);
        }
#endif
    }
    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("OUT: AVCU_IFRAME_Read: bytes_read = %d", bytes_read));

    return (int)bytes_read;
}

/**  @brief Seek the position in the file presented by the socket.
 *              This function is registered to the ffmpeg ByteIOContext
 *              When this function called, the position will be stored and
 *              will be used on the next read.
 *  @param[in] opaque   context handle to read from.
 *  @param[in] offset   requeste offset in the file presented by the socket.
 *  @param[in] whence   relative value of the offset.
 *  @retval position seeked to on success, -1 on failure.
 */
static int64_t AVCU_IFRAME_Seek(void *opaque, int64_t offset, int whence)
{
    int64_t                                desired_offset = 0;
    AVCU_TNL_DECODE_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_IFRAME_Seek");

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("IN: AVCU_IFRAME_seek: offset = %lld, whence = %d, opaque = %p", offset, whence, opaque));

    if(NULL != opaque)
    {
        p_context = ( AVCU_TNL_DECODE_CONTEXT *)opaque;
        desired_offset = seek_concatenated(&(p_context->segment_reader), offset, whence);
    }

    DIAG_LOG_AVCU_TNL_MIL(gAvcuSegmentId, ("OUT: AVCU_IFRAME_Seek: desired_offset = %lld", desired_offset));

    return desired_offset;
}

int64_t seek_concatenated(AVCU_IframeSegmentReader *segment_reader, int64_t offset, int whence)
{
    int seg_index = 0;
    int32_t i=0;
    int64_t accum = 0;
    int64_t seg_offset = 0;

    if (whence == AVSEEK_SIZE)
    {
        DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("returning segment_reader->total_size = %lld", segment_reader->total_size));
        return segment_reader->total_size;
    }

    if (whence & AVSEEK_FORCE)
        return -1;

    if ((offset >= segment_reader->total_size) || (offset < 0))
        return -1;

    accum  = segment_reader->segment_sizes[i];
    while ((i < segment_reader->seg_count) && (accum < offset))
    {
        i++;
        seg_index++;
        accum += (segment_reader->segment_sizes[i]);
    }

    seg_offset = offset - (accum - ( segment_reader->segment_sizes[i]));

    DIAG_LOG_AVCU_TNL_INFO(gAvcuSegmentId, ("Seek request of %d (whence=%d) [ %d @ %d ]", offset, whence, seg_offset, seg_index-1));

    if (position(segment_reader, seg_index -1, seg_offset) == -1)
    {
        return -1;
    }

    return offset;
}

#endif

