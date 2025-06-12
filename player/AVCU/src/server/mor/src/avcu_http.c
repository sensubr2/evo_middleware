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
#include <semaphore.h>


/* SYSTEM */
#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif

#include "xtvtypes.h"
#include "FLM.h"

/* FFMPEG */
#include "config.h"
#include "avformat.h"
#include "mem.h"
#include "internal.h"


/* AVCU */
#include "avcu_api.h"
#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_http.h"
#include "avcu_port.h"
#include "avcu_config.h"


/*****************************************************************************\
\Constants
\*****************************************************************************/
#define MAX_DECIMAL_DIGITS_IN_64        32        /* 2^64 => 21 digits + reserve bytes */
#define MAX_RANGE_STR_SIZE                64

/* following timeout values are in milliseconds */
#define AVCU_HTTP_CONNECT_TIMEOUT        5000
#define AVCU_HTTP_ASYNC_READ_TIMEOUT    5000
#define AVCU_HTTP_REDIRECTION_MAX        4


#define AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, wait_timeout,stat)\
            stat = AVCU_COMMON_AcquireSem(&(p_context)->semaphore, (wait_timeout));\
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to block AVCU sem, stat=%#x", stat))        

#define AVCU_HTTP_BLOCK_AVCU_ABORT_SET_ERR_ON_FAILURE(p_context, wait_timeout,stat,error)\
            stat = AVCU_COMMON_AcquireSem(&(p_context)->semaphore, (wait_timeout));\
            STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat,stat, error, ("failed to block AVCU sem, stat=%#x", stat));        

#define AVCU_HTTP_BLOCK_AVCU_CONTINUE_ON_FAILURE(p_context, wait_timeout,stat)\
            stat = AVCU_COMMON_AcquireSem(&(p_context)->semaphore, (wait_timeout));\
            STAT_CHECK_REPORT_ERR(stat, ("failed to block AVCU sem, stat=%#x", stat));


#define AVCU_HTTP_UNBLOCK_AVCU(p_context)                     AVCU_COMMON_ReleaseSem(&(p_context)->semaphore)

#define AVCU_MAX_FLM_OPT_SIZE 8
#define AVCU_MAX_FLM_INFO_SIZE 8

/* Handle flm errors */
#define DOES_READ_EXITS_WITH_ERROR(     flm_status)             ( (    flm_status != E_FLM_OK) && (flm_status != E_FLM_EOF))
#define IS_FLM_ERR_RECOVERABLE(        avcu_status)            (     avcu_status == AVCU_API_STATUS_IP_NETWORK_DOWN  ||     \
                                                                avcu_status == AVCU_API_STATUS_CONNECTION_ERROR )
#define AVCU_RESET_OPT_LIST(p_context)    p_context->flmOptList.count=0
#define AVCU_FLM_SET_OPT(p_context, option, val)                                                \
    {                                                                                                \
        p_context->flmOptList.optValues[p_context->flmOptList.count].opt    = (FLM_OPTION)option;    \
        p_context->flmOptList.optValues[p_context->flmOptList.count].value    = (void*)val;            \
        p_context->flmOptList.count++;                                                                \
    }    \
    (void)0
    
#define AVCU_RESET_INFO_LIST(p_context)    p_context->flmInfoList.count=0
#define AVCU_FLM_SET_INFO_VAL(p_context, info_type, val_size, val_ptr)                    \
    {                                                                                        \
        p_context->flmInfoList.infoValues[p_context->flmInfoList.count].info = info_type;    \
        memset(val_ptr, 0, val_size);                                                        \
        p_context->flmInfoList.infoValues[p_context->flmInfoList.count].value = val_ptr;    \
        p_context->flmInfoList.count++;                                                     \
    }    \
    (void)0
    
#define AVCU_HTTP_HEADERS_BUFFER_SIZE    512

static char input_format_name_mp3[]     = {'m', 'p', '3', '\0'};
static char input_format_name_aac[]     = {'a', 'a', 'c', '\0'};


#define DOES_FORMAT_IS_AUDIO_ONLY(iformat)                                                                \
        /*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strcmp has no side-effects. */                         \
        (    (strcmp((iformat->name), input_format_name_mp3) == 0) ||                                    \
            (strcmp((iformat->name), input_format_name_aac) == 0)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */


typedef enum AVCU_HTTP_CONTEXT_MODE_Tag
{
    AVCU_HTTP_CONTEXT_MODE_UNDEFINED    = 0U,
    AVCU_HTTP_CONTEXT_MODE_STREAMING    = 1U,    /* operate http in ASYNC mode */
    AVCU_HTTP_CONTEXT_MODE_DATA         = 2U,    /* operate http in SYNC mode */
}AVCU_HTTP_CONTEXT_MODE;

/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct
{
    int64_t    start;
    int64_t    end;
}HTTP_RANGE;


typedef struct
{
    uint32_t    status;
    uint32_t    size;
}AVCU_FLM_RESPONSE;

typedef struct
{
    AVCU_BOOL                        is_in_use;
    AVCU_HTTP_CONTEXT_HANDLE        self_handle;
    AVCU_API_CONTEXT_HANDLE            master_hdl;    /* avcu api context handle, that this http context related with */

    FFMPEG_IO_CONTEXT                   *p_byte_io_context;
    AVFormatContext                       *p_avformat_context;

    uint32_t                        buffer_size;

    int64_t                            file_size;
     int64_t                            current_offset_in_file;
     uint8_t                               *base_ptr;

    AVCU_BOOL                        download_started;
    AVCU_BOOL                        download_canceled;
    AVCU_BOOL                        download_completed;
    AVCU_BOOL                        download_interrupted_by_error;
    AVCU_BOOL                        download_halt_requested;

    AVCU_COMMON_HTTP_SERVER_CAPS    server_caps;
    AVCU_HTTP_CONTEXT_MODE            context_mode;

    sem_t                            semaphore;

    HTTP_RANGE                        read_request_range;

    /* FLM dependent variables */
    FLM_CallbackObject                flmObj;
    FLM_OPTION_VALUE                flmOptValue[AVCU_MAX_FLM_OPT_SIZE];
    FLM_OPTION_VALUE_LIST            flmOptList;
    FLM_INFO_VALUE                    flmInfoValue[AVCU_MAX_FLM_INFO_SIZE];
    FLM_INFO_VALUE_LIST             flmInfoList;
    AVCU_FLM_RESPONSE                flm_response;

    const char*                        p_url;
    AVCU_BOOL                        reset_connection;
}AVCU_HTTP_CONTEXT;


/*****************************************************************************\
\Variables
\*****************************************************************************/
/* reference to the next handle that will be retunred to the client */
static AVCU_HTTP_CONTEXT_HANDLE        g_last_used_handle = 1U;

/* avcu http main contexts */
static AVCU_HTTP_CONTEXT g_http_context_array[MAX_NUM_AVCU_HTTP_CONTEXTS];

/* http error notification function  */
static AVCU_HTTP_ERROR_NOTIFY_FUNC g_error_notify_func = NULL;

#ifdef ANALYZE_TIMING
extern double read_time_accumulator;
extern double GetTimeInMilli(void);
#endif

#ifdef ANALYZE_MEMORY_USAGE
char active_parser[64];
int64_t g_file_size;
#endif

extern URLProtocol avcu_http_protocol;
extern URLProtocol avcu_HTTP_protocol;



/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AVCU_HTTP_CreateSession(const char *url, AVCU_COMMON_HTTP_SERVER_CAPS server_caps, AVCU_HTTP_CONTEXT_MODE context_mode, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context);

static SYSTEM_STATUS AVCU_HTTP_DestroySession(AVCU_HTTP_CONTEXT  *p_context);

SYSTEM_STATUS AVCU_HTTP_GetServerCaps(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps);

static int AVCU_HTTP_Read(void *opaque, uint8_t *buf, int buf_size);

static int64_t AVCU_HTTP_Seek(void *opaque, int64_t offset, int whence);

static SYSTEM_STATUS AVCU_HTTP_HandleRetries(AVCU_HTTP_CONTEXT *p_context);

static SYSTEM_STATUS AVCU_HTTP_RetrieveAvcuStatus(AVCU_HTTP_CONTEXT* p_context);

static void reset_context(AVCU_HTTP_CONTEXT *p_context);

static void reset_flm_object(AVCU_HTTP_CONTEXT *p_context);

static SYSTEM_STATUS generate_context_handle(AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context);

static SYSTEM_STATUS retrieve_context_from_handle (AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_HTTP_CONTEXT **pp_context);

static SYSTEM_STATUS release_context_handle (AVCU_HTTP_CONTEXT_HANDLE handle);

uint32_t range_size(const HTTP_RANGE *p_range);

static int64_t int64_mod(const int64_t *p_num64, const int64_t *p_mod_val64);

static SYSTEM_STATUS avcu_http_async_start_download(AVCU_HTTP_CONTEXT *p_context);
static SYSTEM_STATUS avcu_http_async_stop_download( AVCU_HTTP_CONTEXT *p_context);
static SYSTEM_STATUS avcu_http_async_reset_connection(AVCU_HTTP_CONTEXT *p_context);

void convert_int64_to_decimal_string(const int64_t *p_num64,
                                       char *str,
                                       uint32_t str_len);

static SYSTEM_STATUS generate_range_string(char *range_str, const int64_t *p_range_start, const int64_t *p_range_end);

static void FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS stat);
static void FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS stat);
static void FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS stat);
static void FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS stat);
static void FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat);
static void FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat);
static void FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS stat);
static void FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS stat);



/*****************************************************************************\
\Public functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_Init(void)
{
    uint32_t i =0U;
    int                    err = 0;
    SYSTEM_STATUS        stat = AVCU_API_STATUS_FAILURE;
    FLM_STATUS            flm_status  = E_FLM_OK;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_Init");

    for(i=0U; i<MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
    {
        reset_context(&g_http_context_array[i]);
    }
    
    flm_status = FLM_Init();
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK),stat, AVCU_API_STATUS_FAILURE,(" failed to init FUSION HTTP library, flm_status=%#x", flm_status));

    err = FFMPEG_REGISTER_PROTOCOL(&avcu_http_protocol, (int)sizeof(avcu_http_protocol));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to register protocol, err=%#x", err));

    err = FFMPEG_REGISTER_PROTOCOL(&avcu_HTTP_protocol, (int)sizeof(avcu_HTTP_protocol));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to register protocol, err=%#x", err));
    

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_RegisterErrorNotifyFunc(AVCU_HTTP_ERROR_NOTIFY_FUNC error_notify_func)
{
    g_error_notify_func = error_notify_func;

    return AVCU_API_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_CreateContext(const char *url, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE master_hdl, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVFormatContext **pp_avformat_context)
{
    AVCU_HTTP_CONTEXT                    *p_context = NULL;
    int                                is_http_session_created = 0;
    int                                is_base_buffer = 0;
    int                                is_put_byte_allocated = 0;
    int                             is_format_context_allocated = 0;
    AVInputFormat                        *p_url_avformat = NULL;
    FFMPEG_PCM_ENCODING_TYPE_PARAMS ap, *p_ap = &ap; /* p_ap point to ap by default*/
    int                                err = 0;
    SYSTEM_STATUS                    stat = AVCU_API_STATUS_OK;
    SYSTEM_STATUS                    tmp_stat = AVCU_API_STATUS_OK;
    int                                sample_size = 0;
    int                                sample_rate = 0;
    int                                channel_num = 0;
    AVCU_COMMON_HTTP_SERVER_CAPS    server_caps = AVCU_COMMON_HTTP_SERVER_CAPS_NONE;
    uint32_t                        audio_buffer_size = 0;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_CreateContext");

    DIAG_LOG_MIL(gAvcuSegmentId, ("creating context for url[%s]", url));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((url != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL url pointer has been arrived, stat=%#x", stat));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_handle != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL handle pointer has been arrived, stat=%#x", stat));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_param_bag != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_param_bag pointer has been arrived, stat=%#x", stat));

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pp_avformat_context != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL avformat_conrext pointer has been arrived, stat=%#x", stat));

    memset(&ap, 0, sizeof(ap));

    stat = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo(p_param_bag->dlna_additional_info, &server_caps);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("failed to extract server caps from dlna additional info, stat=%#x", stat));

    stat = AVCU_HTTP_CreateSession(url, server_caps, AVCU_HTTP_CONTEXT_MODE_STREAMING, p_handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to create http session, stat=%#x", stat));
    is_http_session_created = 1;
    p_context->master_hdl = master_hdl;

    stat = AVCU_CONFIG_GetHTTPChunkSize(&p_context->buffer_size, AVCU_HTTP_CONTEXT_TYPE_MAIN);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set get http chunk size, stat=%#x", stat));

    p_context->base_ptr = av_malloc(p_context->buffer_size);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->base_ptr != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate %d bytes for http cache, stat=%#x", p_context->buffer_size, stat));
    is_base_buffer = 1;

    /* Create byteIO context and attahe it to the created libavformat context */
    p_context->p_byte_io_context = FFMPEG_ALLOC_AVIO_CONTEXT(
                                    (unsigned char*)p_context->base_ptr,
                                    (int)p_context->buffer_size,
                                    0,
                                    /*lint -e(923) */(void*)p_context->self_handle, /* The void* cast is safe */
                                    AVCU_HTTP_Read,
                                    NULL,
                                    AVCU_HTTP_Seek);

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->p_byte_io_context != NULL), stat, AVCU_API_STATUS_FAILURE, ("failed to allocate byte io context, stat=%#x", p_context->buffer_size, stat));
    is_put_byte_allocated = 1;

    p_context->p_byte_io_context->max_packet_size = (int)p_context->buffer_size; /* stream is not packetized */
    FFMPEG_SET_STERAMING_MODE_FLAG(p_context->p_byte_io_context,0); /* no streaming for now */

    /* probe the file in order to determine the avformat parameter */
    if(p_param_bag->dlna_pcm_mime_type != NULL)
    {
        stat = AVCU_SERVER_COMMON_ExtractFormatFromMimeType(p_param_bag->dlna_pcm_mime_type, &p_url_avformat, &sample_size, &sample_rate, &channel_num);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            ap.sample_rate = sample_rate;
            ap.channels = channel_num;
        }
        else
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to parse param bag - has been set incorrectly by client"));
        }
    }

    /*
      in case format didn't detected from param bag
      (PCM is the common case for that),probe buffer for format detection
    */
    if(p_url_avformat == NULL)
    {
        /*
          p_ap didn't from param bag, so it will be set by open input buffer func
        */
        p_ap = NULL;

        err = FFMPEG_PROBE_INPUT_BUFFER(&p_context->p_byte_io_context, &p_url_avformat, url);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("failed to probe url<%s>, stat=%#x", url, stat));
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_url_avformat != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("didn't detect format/demuxer for url<%s>, stat=%#x", url, stat));

        if( ! DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps))
        {
            /* Server doesn't cuppot range request, set byte IO context in streaming mode */
            FFMPEG_SET_STERAMING_MODE_FLAG(p_context->p_byte_io_context,1);
        }
    }

    DIAG_LOG_MIL(gAvcuSegmentId, ("input format<%s> has been selected for file<%s>", p_url_avformat->name, url));
    
    /* Decrease buffer for audio files to avoid audio playback to start late. */
    if(DOES_FORMAT_IS_AUDIO_ONLY(p_url_avformat))
    {
    
        stat = AVCU_CONFIG_GetHTTPAudioOnlyChunkSize(&audio_buffer_size);
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to get http audio only chunk size, stat=%#x", stat));
        av_set_buf_size(p_context->p_byte_io_context, audio_buffer_size);
        p_context->p_byte_io_context->max_packet_size = audio_buffer_size; /* stream is not packetized */
        DIAG_LOG_MIL(gAvcuSegmentId, ("changing buffer size to %d for audio only <%s> container", audio_buffer_size, p_url_avformat->name));
    }
    
#ifdef ANALYZE_MEMORY_USAGE
    memset(active_parser, 0, sizeof(active_parser));
    strcpy(active_parser, p_url_avformat->name);

    g_file_size = p_context->file_size;
#endif

    /* Allocate the avformat context if needed */
    FFMPEG_SET_AVFORMAT(p_context->p_avformat_context, p_context->p_byte_io_context,p_ap,is_format_context_allocated);

    err = FFMPEG_OPEN_INPUT_STREAM(&p_context->p_avformat_context,
                                    p_context->p_byte_io_context,
                                    url,
                                    p_url_avformat,
                                    p_ap);

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to open input stream for url<%s>, stat=%#x", url, stat));
    p_context->p_avformat_context->streaming_offset = -1;

    *pp_avformat_context = p_context->p_avformat_context;
    

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    if(stat != AVCU_API_STATUS_OK)
    {
        /* free base buffer if it has been allocated */
        if(is_base_buffer != 0)
        {
            /* base buffer may be replaced by the ffmpeg, taking into concideration */
            if((p_context->p_byte_io_context != NULL) &&
               (p_context->p_byte_io_context->buffer != NULL) &&
               (p_context->p_byte_io_context->buffer != p_context->base_ptr))
            {
                av_free(p_context->p_byte_io_context->buffer);
            }
            else
            {
                av_free(p_context->base_ptr);
            }            
        }

        /* reset and close all allocated resources on failure */
        if(is_put_byte_allocated != 0)
        {
            av_free(p_context->p_byte_io_context);
        }
        
        if(is_http_session_created != 0)
        {
            tmp_stat = AVCU_HTTP_DestroySession(p_context);
            STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy avcu http session, stat=%#x", tmp_stat));
        }

        /* Dealloc the avformat context */
        FFMPEG_DESTROY_AVFORMAT_CONTEXT(p_context->p_avformat_context,is_format_context_allocated);
        
    }
    else
    {
        /* print out milestone for the created context */
        DIAG_LOG_MIL(gAvcuSegmentId, ("context_hadle %#x has been created for url[%s], size[%d, %d] (siz==-1 means size is not available from this http server)", *p_handle, url, (uint32_t)((p_context->file_size & 0xFFFFFFFF00000000)>>32), (uint32_t)(p_context->file_size & 0x00000000FFFFFFFF)));
    }

    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_StallContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable)
{
    /* we don't need to do anything, since http stalled internally by the flm */
    return AVCU_API_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_HaltContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable)
{
    uint32_t            i = 0U;
    AVCU_HTTP_CONTEXT  *p_context = NULL;
    SYSTEM_STATUS         stat = AVCU_API_STATUS_OK;
    uint32_t    max_url_len;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_HaltContext");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Halting context_handle %#x enable[%d]", handle, enable));

    stat = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

    if(enable == AVCU_BOOL_TRUE)
    {
        p_context->download_halt_requested = AVCU_BOOL_TRUE;

        /* release AVCU semaphore, in order to halt operation in progress (long read)
           NOTE : The option of releasing avcu semaphore while cancellation is in progress
                   IS handled by avcu_http_async_stop_download function !!! */
        stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to unblock AVCU sem, stat=%#x", stat));        
    }
    else
    {
        p_context->download_halt_requested = AVCU_BOOL_FALSE;
    }

    stat = AVCU_CONFIG_GetURLMaxLength(&max_url_len);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to get max url length, stat=%#x", stat));
            
    /* look for secondary contexts, and update their halt flag */
    for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
    {
        if(        (p_context != &g_http_context_array[i]) /* skip master context, it has been already updated !!!*/
            &&    (g_http_context_array[i].is_in_use == AVCU_BOOL_TRUE)
            &&    (!strncmp(p_context->p_url, g_http_context_array[i].p_url, max_url_len)))
        {
            /* secondary context exists, updat its halt flag */
            g_http_context_array[i].download_halt_requested = enable;
        }
        else
        {
            continue;
        }
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;

}


/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_DestroyContext(AVCU_HTTP_CONTEXT_HANDLE handle)
{
    AVCU_HTTP_CONTEXT  *p_context = NULL;
    SYSTEM_STATUS         stat = AVCU_API_STATUS_OK;
    SYSTEM_STATUS         tmp_stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_DestroyContext");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Destroying context_handle %#x", handle));

    stat = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

    /* once context has found, try to free/close all its ingredients */
    av_free(p_context->p_byte_io_context->buffer);

    FFMPEG_COLSE_INPUT_FILE(p_context->p_avformat_context);

    av_free(p_context->p_byte_io_context);
       
    tmp_stat = AVCU_HTTP_DestroySession(p_context);
    STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy avcu http session, stat=%#x", tmp_stat));
    if(SYSTEM_STATUS_IS_OK(stat))
    {
        stat = tmp_stat;
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

/*****************************************************************************\
\Private functions bodies
\*****************************************************************************/
static SYSTEM_STATUS AVCU_HTTP_CreateSession(const char *url, AVCU_COMMON_HTTP_SERVER_CAPS server_caps, AVCU_HTTP_CONTEXT_MODE context_mode, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context)
{
    AVCU_HTTP_CONTEXT            *p_context = NULL;
    int                            is_context_generated = 0;
    int                            is_http_session_created = 0;
    SYSTEM_STATUS                stat = AVCU_API_STATUS_OK;
    SYSTEM_STATUS                tmp_stat = AVCU_API_STATUS_OK;
    long                        http_timout=0;
    long                        max_redirect=0;
    int                            is_semaphore_created=0;
    char                        http_headers[AVCU_HTTP_HEADERS_BUFFER_SIZE];
    FLM_STATUS                    flm_status  = E_FLM_OK;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_CreateSession");

    stat = generate_context_handle(p_handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to generate context handle for url<%s>, stat=%#x", url, stat));
    is_context_generated = 1;

    /* store url for future use (Halt API)
       NOTE : Given url pointer is persistent (avcu_api.c / nds_parser),
              thus there is no need to duplicate it */
    p_context->p_url = url;
    p_context->server_caps  = server_caps;
    p_context->context_mode = context_mode;

    stat = AVCU_COMMON_CreateSem(&p_context->semaphore, (unsigned int)0);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to init semaphore, stat=%#x", stat));
    is_semaphore_created = 1;

    /* Create and configure http session to the target url */

    flm_status = FLM_Open(&p_context->flmObj);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_Open Failed for url<%s>, flm_status=%#x", url, flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("Failed to create an HTTP context for url<%s>, stat=%#x", url, stat));
    is_http_session_created = 1;    
    
    AVCU_RESET_OPT_LIST(p_context);
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_URL, url);

    /* AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_PROXY, g_Proxy); */
    /* Set appropriate option for getting notification when 
      trying to acces a socket that hasb been closed by the server */
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_CHUNK_REQD_DURING_ERROR,1);
    /* for connecting the url, set appropriate timeout */
    http_timout = AVCU_HTTP_CONNECT_TIMEOUT;
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_TIMEOUT, http_timout);
    /*for url auto redirection support*/
    max_redirect = AVCU_HTTP_REDIRECTION_MAX;
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_AUTO_REDIRECTION , max_redirect);

    flm_status = FLM_SetOpt(p_context->flmObj.handle, &p_context->flmOptList);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_SetOpt Failed for url<%s>, flm_status=%#x", url, flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("Failed to set timeout to the http for url<%s>, stat=%#x", url, p_context->flm_response.status));

    flm_status = FLM_ReadHeader(p_context->flmObj.handle, http_headers, AVCU_HTTP_HEADERS_BUFFER_SIZE);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("FLM_ReadHeader Failed to read http headers, flm_status=%#x", flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_HTTP_RetrieveAvcuStatus(p_context), ("Failed to read http headers, stat=%#x", stat));

    AVCU_RESET_INFO_LIST(p_context);
    AVCU_FLM_SET_INFO_VAL(p_context, E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD, sizeof(p_context->file_size), &p_context->file_size);

    flm_status = FLM_GetInfo(p_context->flmObj.handle, &p_context->flmInfoList);
    COND_CHECK_REPORT_WRN((flm_status == E_FLM_OK), ("FLM_GetInfo Failed to get info  flm_status=%#x, file size is not mandatory for playback, continuing...", flm_status));
    if(flm_status == E_FLM_OK)
    {
        AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
        COND_CHECK_REPORT_WRN((p_context->flm_response.status == E_FLM_OK), ("Failed to get info E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD stat=%#x, file size is not mandatory for playback, continuing...", p_context->flm_response.status));
    }
     /* FLM may support a single timeout setting
          Thus the following scope of code, for setting
          a different timeout for read is commented out
    AVCU_RESET_OPT_LIST(p_context);
    http_timout = AVCU_HTTP_ASYNC_READ_TIMEOUT;
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_TIMEOUT, http_timout);
    FLM_SetOpt(p_context->flmObj.handle, &p_context->flmOptList);
    stat = AVCU_HTTP_BLOCK_AVCU(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to lock semaphore"));
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("Failed to set timeout to the http, stat=%#x", url, p_context->flm_response.status));
    */
    (*pp_context)= p_context;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    if(stat != AVCU_API_STATUS_OK)
    {
        /* reset and close all allocated resources on failure */
        if(is_http_session_created != 0)
        {
            flm_status = FLM_Close(p_context->flmObj.handle);
            COND_CHECK_REPORT_WRN((flm_status == E_FLM_OK), ("FLM_Close,failed flm_status =  %#x", flm_status));
            if(flm_status == E_FLM_OK)
            {
                AVCU_HTTP_BLOCK_AVCU_CONTINUE_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,tmp_stat);
            COND_CHECK_REPORT_WRN((p_context->flm_response.status == E_FLM_OK), ("Failed to close flm object %#x", p_context->flmObj));
        }

        }

        if(is_semaphore_created != 0)
        {
            tmp_stat = AVCU_COMMON_DestroySem(&p_context->semaphore);
            STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy semaphore, stat=%#x", tmp_stat));
        }
    
        if(is_context_generated != 0)
        {
            release_context_handle(*p_handle);
        }
    }
    else
    {
        /* milestone will be rinted from caller - and MISRA happy ;-) */
    }

    return stat;
}

static SYSTEM_STATUS AVCU_HTTP_DestroySession(AVCU_HTTP_CONTEXT  *p_context)
{
    SYSTEM_STATUS         stat = AVCU_API_STATUS_OK;
    SYSTEM_STATUS         tmp_stat = AVCU_API_STATUS_OK;
    FLM_STATUS            flm_status  = E_FLM_OK;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_DestroySession");

    /* Destory session, be aware to save FIRST error occurance and return it */

    flm_status = FLM_Close(p_context->flmObj.handle);
    COND_CHECK_REPORT_WRN((flm_status == E_FLM_OK), ("FLM_Close,failed flm_status =  %#x", flm_status));
    if(flm_status == E_FLM_OK)
    {
        AVCU_HTTP_BLOCK_AVCU_CONTINUE_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,tmp_stat);
    COND_CHECK_REPORT_WRN((p_context->flm_response.status == E_FLM_OK), ("Failed to close flm object %#x", p_context->flmObj));
    if(SYSTEM_STATUS_IS_OK(stat))
    {
        stat = tmp_stat;
    }
    }
    tmp_stat = AVCU_COMMON_DestroySem(&p_context->semaphore);
    STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy semaphore, stat=%#x", stat));
    if(SYSTEM_STATUS_IS_OK(stat))
    {
        stat = tmp_stat;
    }

    tmp_stat = release_context_handle(p_context->self_handle);
    STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to release context handle, stat=%#x", tmp_stat));
    if(SYSTEM_STATUS_IS_OK(stat))
    {
        stat = tmp_stat;
    }

    return stat;
}

/*
    04/07/2013 chgreen : at of now there is no support for this function in mor. The function was copied from Fusion
    with returning that Range is always supported.
 */
SYSTEM_STATUS AVCU_HTTP_GetServerCaps(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps)
{

    AVCU_HTTP_CONTEXT  *p_context = NULL;
    SYSTEM_STATUS        stat = AVCU_API_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("AVCU_HTTP_GetServerCaps");    
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_server_caps != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_server_caps pointer has been arrived, stat=%#x", stat));
    
    stat = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

    /*This was added to return that range is always supported */
    p_context->server_caps |= AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED;

    (*p_server_caps) = p_context->server_caps;
    
    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
    
}


/**  @brief Read data from url socket.
 *        This function is registered to the ffmpeg ByteIOContext
 *  @param[in] opaque        context handle to read from.
 *  @param[in] buf            buffer to store data read.
 *  @param[in] buf_size        buffer size/amount of data requested to read.
 *  @retval amount of data read.
 */
static int AVCU_HTTP_Read(void *opaque, uint8_t *buf, int buf_size)
{
    uint32_t             bytes_written     = 0U;
    AVCU_HTTP_CONTEXT*    p_context         = NULL;
    SYSTEM_STATUS         stat             = AVCU_API_STATUS_OK;
    int64_t             bytes_written64    = 0;
    FLM_STATUS            flm_status  = E_FLM_OK;

#ifdef ANALYZE_TIMING
    double    start, end;

    start = GetTimeInMilli();
#endif

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_Read");

    stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context); /* Cast is safe */
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

    if (p_context->download_interrupted_by_error == AVCU_BOOL_TRUE)
    {
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(AVCU_API_STATUS_IO_ERROR, stat, AVCU_API_STATUS_IO_ERROR,
                                            ("download interrupted by an error, Current offset[%lld], EOF[%lld], stat=%#x",
                                            p_context->current_offset_in_file,
                                              p_context->file_size,
                                              stat));
    }
    else if(    (p_context->download_completed == AVCU_BOOL_TRUE)
            ||    (    (p_context->file_size != -1) /* we have valid file size, sanity check for EOF */
                     &&    (p_context->current_offset_in_file >= p_context->file_size)))
    {
        /* EOF reached */
        DIAG_LOG_WARN(gAvcuSegmentId, ("download_completed[%d], Current offset[%lld] >= EOF[%lld]",
                  p_context->download_completed,
                  p_context->current_offset_in_file,
                  p_context->file_size));

        bytes_written = 0U;
        GOTO_EXEPTION_HANDLER;
     }

    p_context->base_ptr = buf;
    p_context->buffer_size = (uint32_t)buf_size;
    if(p_context->download_started == AVCU_BOOL_FALSE)
    {
        stat = avcu_http_async_start_download(p_context);
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to start download, stat=%#x", stat));
    }

    flm_status = FLM_ReadData(p_context->flmObj.handle, (char*)buf, (unsigned long)buf_size);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_ReadData Failed , flm_status=%#x", flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    if (DOES_READ_EXITS_WITH_ERROR(p_context->flm_response.status))
    {
        stat = AVCU_HTTP_RetrieveAvcuStatus(p_context);
        if (IS_FLM_ERR_RECOVERABLE(stat))
        {
            /* notify func may be called once, per timeout occurance */
            if((g_error_notify_func != NULL) && (p_context->reset_connection == AVCU_BOOL_FALSE))
            {
                /* raise direct error notificatoin to the client */
                g_error_notify_func(p_context->master_hdl, stat, AVCU_BOOL_TRUE);
            }
            
            /* read failed with recoverable error, retry... */
            stat = AVCU_HTTP_HandleRetries(p_context);
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to handle timeout, stat=%#x", stat));
        }
        else
        {
            if(g_error_notify_func != NULL)
            {
                /* raise non-direct error notificatoin to the client */
                g_error_notify_func(p_context->master_hdl, stat, AVCU_BOOL_FALSE);
            }

            stat = AVCU_API_STATUS_IO_ERROR;
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("non recoverable error detected, stat=%#x", stat));
        }
    }

    
    if(p_context->download_halt_requested == AVCU_BOOL_TRUE)
    {
        if(g_error_notify_func != NULL)
        {
            /* raise non-direct error notificatoin to the client for halting*/
            g_error_notify_func(p_context->master_hdl, AVCU_API_STATUS_OPERATION_HALTED, AVCU_BOOL_FALSE);
        }

        /* operation has been halted, reset halt flag */
        p_context->download_halt_requested = AVCU_BOOL_FALSE;

        /* stop download since it has been halted */
        stat = avcu_http_async_stop_download(p_context);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload for handle=%#x, stat=%#x", p_context->self_handle, stat));    

        /* Jump to exit label with IO error
          This way the parser will not retry reading */    
        stat = AVCU_API_STATUS_IO_ERROR;
        RAISE_ABORT;
    }

    bytes_written = p_context->flm_response.size;
    bytes_written64 = (int64_t)bytes_written;
    p_context->current_offset_in_file = p_context->current_offset_in_file + bytes_written64;

#ifndef ANALYZE_TIMING
    DIAG_LOG_INFO(gAvcuSegmentId, ("Downloaded range : got %d bytes stat : %x",
        bytes_written,
        stat));
#endif

    if(bytes_written < buf_size)
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("Requested range arrived partially : <size=%d>, arrived=%d, flm_response_status_code=%d",
                  buf_size,
                  bytes_written,
                  p_context->flm_response.status));

        /* arrived data is less then requested, check if EOF reached */
        if((p_context->flm_response.status == E_FLM_EOF) || (p_context->flm_response.status == E_FLM_READ_EOF))
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("flm detect EOF . . ."));
        }
    }

#ifdef ANALYZE_TIMING
    end = GetTimeInMilli();
    read_time_accumulator += (double)(end - start);
#endif

    EXCEPTION_HANDLER;

    if(stat == AVCU_API_STATUS_IO_ERROR)
    {
        /* in case of error, return io error to the caller (ffmpeg) */
        bytes_written = FFMPEG_AVERROR_IO;
    }

    return (int)bytes_written;
}

/**  @brief Seek the position in the file presented by the socket.
 *        This function is registered to the ffmpeg ByteIOContext
 *        When this function called, the position will be stored and
 *        will be used on the next read.
 *  @param[in] opaque    context handle to read from.
 *  @param[in] offset    requeste offset in the file presented by the socket.
 *  @param[in] whence    relative value of the offset.
 *  @retval position seeked to on success, -1 on failure.
 */
static int64_t AVCU_HTTP_Seek(void *opaque, int64_t offset, int whence)
{
    int64_t desired_offset = 0;
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_Seek");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

    if(whence == AVSEEK_SIZE)
    {
        /*AVSEEK_SIZE is only for asking the file length so do nothing in this case*/
    }
    else
    {
        if(DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps))
        {
            stat = avcu_http_async_stop_download(p_context);
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload, FLM handle=%#x, stat=%#x", p_context->flmObj.handle, stat));
        }
        else
        {
            /* seek has been requested for streaming mode, validate it is to the sync point */
            if(    (whence == SEEK_SET) &&
                (    (offset == 0)    ||
                    (    (p_context->p_avformat_context != NULL) &&
                        (offset == p_context->p_avformat_context->streaming_offset))))
            {
                /* this is the seek back to sync point */
                DIAG_LOG_INFO(gAvcuSegmentId, ("Seek has been requested for streaming offset / BOF, stay in single GET mode. offset[%lld]", offset));

                stat = avcu_http_async_stop_download(p_context);
                STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload, FLM handle=%#x, stat=%#x", p_context->flmObj.handle, stat));
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Seek to offset[%lld] has been requested in streaming mode - return an error", offset));
                desired_offset = -1;
                RAISE_ABORT;
            }
        }
    }

    p_context->download_completed = AVCU_BOOL_FALSE;

    switch(whence)
    {
        case SEEK_SET:
            p_context->current_offset_in_file = offset;
            desired_offset = p_context->current_offset_in_file;
            DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
            break;

        case SEEK_CUR:
            p_context->current_offset_in_file = p_context->current_offset_in_file + offset;
            desired_offset = p_context->current_offset_in_file;
            DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
            break;

        case SEEK_END:
            if(p_context->file_size == -1)
            {
                /* invalid file size,  SEEK_END isn't supported */
                DIAG_LOG_WARN(gAvcuSegmentId, ("SEEK_END not supported for current http server"));
                desired_offset = -1;
            }
            else
            {
                if(p_context->file_size < offset)
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("handle=%#x, offset[%d, %d]cross BOF, set offset to BOF", p_context->self_handle, (uint32_t)((p_context->file_size & 0xFFFFFFFF00000000)>>32), (uint32_t)(offset & 0x00000000FFFFFFFF)));
                    p_context->current_offset_in_file = 0;
                }
                else
                {
                    p_context->current_offset_in_file = p_context->file_size - offset;
                    desired_offset = p_context->current_offset_in_file;
                    DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
                }
            }
            break;

        case AVSEEK_SIZE:
            if(p_context->file_size == -1)
            {
                /* invalid file size,  AVSEEK_SIZE isn't supported */
                DIAG_LOG_WARN(gAvcuSegmentId, ("AVSEEK_SIZE not supported for current http server"));
                desired_offset = -1;
            }
            else
            {
                desired_offset = p_context->file_size;
            }
            break;

        default:
            DIAG_LOG_ERROR(gAvcuSegmentId, ("UNHANDLED whence option [%#x]!!!", whence));
            break;
    }


    EXCEPTION_HANDLER;

    return (int64_t)desired_offset;
}

/**  @brief handle http read retries.    
 *        This function handles errors/timeout and recover http connections
 *  @param[in] p_context    pointer to the relevant avcu http context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_HTTP_HandleRetries(AVCU_HTTP_CONTEXT *p_context)
{
    SYSTEM_STATUS    stat = AVCU_API_STATUS_OK;
    int64_t            last_pos = 0;
    FLM_STATUS        flm_status  = E_FLM_OK;
    uint32_t        http_retries = 0;


    DIAG_DECLARE_FUNCTION("AVCU_HTTP_HandleRetries");

    stat = AVCU_CONFIG_GetHTTPConnectionRetries(&http_retries);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to get max http connection retries, stat=%#x", stat));
    DIAG_LOG_MIL(gAvcuSegmentId, ("http connection retries = [%d]", http_retries));

    do
    {
        if(p_context->download_started == AVCU_BOOL_TRUE)
        {
            /*
              Stop download if it is running, save last position to restart download from last point.
            */
            last_pos = p_context->current_offset_in_file;
            
            stat = avcu_http_async_stop_download(p_context);
            STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->flmObj.handle, stat));

            if(p_context->reset_connection == AVCU_BOOL_TRUE)
            {
                DIAG_LOG_MIL(gAvcuSegmentId, ("calling to reset connection"));
                stat = avcu_http_async_reset_connection(p_context);
                STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to reset connection, stat=%#x", stat));
            }

            /* reset read position to last position */
            p_context->current_offset_in_file = last_pos;
        }

        /* Restart download */
        stat = avcu_http_async_start_download(p_context);
        STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to start download, stat=%#x", stat));

        flm_status = FLM_ReadData(p_context->flmObj.handle, (char*)p_context->base_ptr, p_context->buffer_size);
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_ReadData Failed , flm_status=%#x", flm_status));
        AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
        if (DOES_READ_EXITS_WITH_ERROR(p_context->flm_response.status))
        {
            stat = AVCU_HTTP_RetrieveAvcuStatus(p_context);
            /* If recoverable, continue */
            if (IS_FLM_ERR_RECOVERABLE(stat))
            {
                http_retries --;

                /* Handle error in case the max retries has exceed*/
                if(http_retries <= 0)
                {
                    if(g_error_notify_func != NULL)
                    {    
                        /* raise direct error notificatoin to the client */
                        g_error_notify_func(p_context->master_hdl, stat, AVCU_BOOL_TRUE);
                    }
                    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(0,stat,AVCU_API_STATUS_IO_ERROR,("Max http retries were done"));
                }
                /* sleep for a second between retries */
                sleep(1);
                
                continue;
            }
            else
            {
                stat = AVCU_API_STATUS_IO_ERROR;
                STAT_CHECK_ABORT_REPORT_ERR(stat, ("non recoverable error detected while recovering, stat=%#x", stat));
            }
        }
        else
        {
            /* Read completed successfully, exit retries loop */
            break;
        }
    }while(p_context->download_halt_requested == AVCU_BOOL_FALSE);

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    
    return stat;
}

/**  @brief Retrieves AVCU system status error code according to flm status after flm read func
 *  @param[in]     p_context    pointer to the relevant avcu http context.
 *  @retval        AVCU system status that correspons the flm status saved in avcu context
 */
static SYSTEM_STATUS AVCU_HTTP_RetrieveAvcuStatus(AVCU_HTTP_CONTEXT* p_context)
{
    SYSTEM_STATUS     status = AVCU_API_STATUS_IO_ERROR;
    FLM_STATUS         flm_stat = E_FLM_OK;
    XSTATUS         flm_ex_stat = 0;

    DIAG_DECLARE_FUNCTION("AVCU_HTTP_RetrieveAvcuStatus");


    if(p_context->flm_response.status == E_FLM_RST)
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("got E_FLM_RST, reset connection will be performed shortly"));
        status = AVCU_API_STATUS_IP_NETWORK_DOWN;
        p_context->reset_connection    = AVCU_BOOL_TRUE;
    }
    else if (p_context->flm_response.status != E_FLM_HTTP_ERROR)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Operation has been added with flm error [%#x]", p_context->flm_response.status));
        status = AVCU_API_STATUS_IO_ERROR;
    }
    else
    {
        flm_stat = FLM_GetExtendedErrorCode(p_context->flmObj.handle, &flm_ex_stat);
        if (flm_stat != E_FLM_OK)
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("FLM_GetExtendedErrorCode failed with status[%#x]", flm_stat));
            status = AVCU_API_STATUS_IO_ERROR;
        }
        else
        {
            status = AVCU_PORT_ConvertStatus2AVCU(flm_ex_stat);
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Got failure reason flm_x_status=%#x, avcu_status=%#x", flm_ex_stat, status));
        }
    }

    return status;
}

/**  @brief  reset flm object
 *   @param[in] p_context    pointer to context.
 *   @retval void.
 */
static void reset_flm_object(AVCU_HTTP_CONTEXT *p_context)
{
    p_context->flmObj.vft.nfyOpen             = FlmNotifyOpen;
    p_context->flmObj.vft.nfyClose             = FlmNotifyClose;
    p_context->flmObj.vft.nfySetOpt         = FlmNotifySetOpt;
    p_context->flmObj.vft.nfyGetInfo         = FlmNotifyGetInfo;
    p_context->flmObj.vft.nfyReadHeader     = FlmNotifyReadHeader;    
    p_context->flmObj.vft.nfyReadData         = FlmNotifyReadData;
    p_context->flmObj.vft.nfyAbort             = FlmNotifyAbort;        
    p_context->flmObj.vft.nfyWriteHeader    = NULL;
    p_context->flmObj.vft.nfyWriteData        = NULL;    
    p_context->flmObj.vft.nfyError            = FlmNotifyError;
    p_context->flmObj.handle                 = FLM_UNVALID_HANDLE;

    p_context->flmOptList.optValues         = p_context->flmOptValue;
    p_context->flmOptList.count             = 0;

    p_context->flmInfoList.infoValues         = p_context->flmInfoValue;
    p_context->flmInfoList.count             = 0;
}

/**  @brief  reset given context
 *   @param[in] p_context    pointer to context to reset.
 *   @retval void.
 */
static void reset_context(AVCU_HTTP_CONTEXT *p_context)
{
    memset(p_context, 0, sizeof(AVCU_HTTP_CONTEXT));
    
    reset_flm_object(p_context);

    p_context->self_handle                    = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;

    p_context->download_started             = AVCU_BOOL_FALSE;
    p_context->download_canceled             = AVCU_BOOL_FALSE;
    p_context->download_completed             = AVCU_BOOL_FALSE;
    p_context->download_interrupted_by_error= AVCU_BOOL_FALSE;
    p_context->download_halt_requested         = AVCU_BOOL_FALSE;
    p_context->reset_connection                = AVCU_BOOL_FALSE;

    p_context->master_hdl = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
}

/**  @brief  generate new context and its handle
 *  @param[out] p_handle    pointer to handle of new context created.
 *  @param[out] pp_context    pointer to new context created.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_context_handle(AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
    int            empty_context_found=0;
    uint32_t    i = 0U;

    DIAG_DECLARE_FUNCTION("generate_context_handle");

    /* safe init */
    *p_handle = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;

    for(i=0; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
    {
        if(g_http_context_array[i].is_in_use == AVCU_BOOL_FALSE)
        {
            empty_context_found = 1;
            break;
        }
    }
    
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((empty_context_found == 1), stat, AVCU_API_STATUS_NO_AVAIL_CONTEXT, ("no available context, stat=%#x", stat));

    g_http_context_array[i].is_in_use = AVCU_BOOL_TRUE;
    g_http_context_array[i].self_handle = g_last_used_handle;
    g_http_context_array[i].file_size = -1; /* set invalid file size */
    g_http_context_array[i].flmObj.privateData = (void*)g_http_context_array[i].self_handle;
    INCREMENT_CONTEXT_HANDLE(g_last_used_handle);

    *pp_context = &g_http_context_array[i];
    *p_handle = g_http_context_array[i].self_handle;
    
    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/**  @brief  Retrive context by a context handle
 *  @param[in] handle        handle of requested context.
 *  @param[out] pp_context    pointer holds found context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS retrieve_context_from_handle (AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_HTTP_CONTEXT **pp_context)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
    int            context_found=0;
    uint32_t    i = 0U;
    
    DIAG_DECLARE_FUNCTION("retrieve_context_from_handle");

    /* safe init */
    *pp_context = NULL;

    for(i=0; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
    {
        if ((g_http_context_array[i].self_handle == handle) &&
            (g_http_context_array[i].is_in_use == AVCU_BOOL_TRUE))
        {
            context_found = 1;
            *pp_context = &g_http_context_array[i];
            break;
        }
    }

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((context_found == 1), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("context %#x not found, stat=%#x", handle, stat));
    
    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/**  @brief  Reset context by its handle
 *  @param[in] handle        handle of context to reset.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS release_context_handle (AVCU_HTTP_CONTEXT_HANDLE handle)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
    AVCU_HTTP_CONTEXT *p_context = NULL;

    DIAG_DECLARE_FUNCTION("release_context_handle");

    stat = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

    reset_context(p_context);

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/**  @brief  Compute range size and return it in uint32_t format
 *  @param[in] p_range        pointer to range data structure.
 *  @retval uint32_t formalize size of the given range.
 */
uint32_t range_size(const HTTP_RANGE *p_range)
{
    int64_t    res;

    res = p_range->end - p_range->start;
    res = res + 1;

    return (uint32_t)(res & 0x00000000FFFFFFFF);
}


/**  @brief  Generate http range string to be use in set opt command
        NOTE : http range string include BOTH srart byte and end byte of the range
        thus (p_range_end-1) inserting into the formalized range string
 *  @param[in] p_range_start    start position of requested range.
 *  @param[in] p_range_end        end position of requested range.
 *  @param[out] range_str        range string buffer.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_range_string(char *range_str, const int64_t *p_range_start, const int64_t *p_range_end)
{
    uint32_t    low_start     = 0U;
    int32_t        high_start    = 0;
    uint32_t    low_end        = 0U;
    int32_t        high_end    = 0;
    char        offset_str[MAX_DECIMAL_DIGITS_IN_64];
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    int64_t    range_end    = (*p_range_end) - 1;    /* NOTE : http request include end byte !!!*/

    DIAG_DECLARE_FUNCTION("generate_range_string");

    low_start    = (uint32_t)((*p_range_start) & 0x00000000FFFFFFFFLL);
    high_start    = (int32_t)(((*p_range_start) & 0xFFFFFFFF00000000LL) >> 32);
    low_end        = (uint32_t)(range_end & 0x00000000FFFFFFFFLL);
    high_end    = (int32_t)((range_end & 0xFFFFFFFF00000000LL) >> 32);

    if((high_start == 0) && (high_end == 0))
    {
        /* NO 64 bit range */
        sprintf(range_str, "%lu-%lu", (unsigned long)low_start, (unsigned long)low_end);
    }
    else
    {
        /* 64 bit range  */
        COND_CHECK_ABORT_SET_ERR_REPORT_ERR((high_start >= 0), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("incorrect range parameter (high_start < 0), stat=%#x", stat));
        /* Negative value of end position for range is valid case, see below detailed comment */

        if(high_start > 0)
        {
            memset(offset_str, 0, MAX_DECIMAL_DIGITS_IN_64);
            
            convert_int64_to_decimal_string(p_range_start, offset_str, MAX_DECIMAL_DIGITS_IN_64);
            sprintf(range_str, "%s-", offset_str);
        }
        else
        {
            sprintf(range_str, "%lu-", (unsigned long)low_start);
        }

        if(high_end > 0)
        {
            memset(offset_str, 0, MAX_DECIMAL_DIGITS_IN_64);
            
            convert_int64_to_decimal_string(&range_end, offset_str, MAX_DECIMAL_DIGITS_IN_64);
            strncat(range_str, offset_str, MAX_DECIMAL_DIGITS_IN_64);
        }
        else
        {
            /*End position is negative value (peobably -1)
              (content length is -1 since it is missing from http content headers)
              In this case, we will generate range string such "start_pos-"
              meaning the requested range starts at start_pos, and ends in the enf of the file
              Thus leave the range_str as is*/
        }
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    
    return stat;
}

static SYSTEM_STATUS avcu_http_async_start_download(AVCU_HTTP_CONTEXT *p_context)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    char range_string[MAX_RANGE_STR_SIZE];
    FLM_STATUS    flm_status  = E_FLM_OK;
    long            max_redirect=0;

    DIAG_DECLARE_FUNCTION("avcu_http_async_start_download");

    AVCU_RESET_OPT_LIST(p_context);

    /* Set url */
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_URL, p_context->p_url);

    /* Set raquested range */
    if(DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps))
    {
        p_context->read_request_range.start = p_context->current_offset_in_file;
        p_context->read_request_range.end     = -1;

        memset(range_string, 0, MAX_RANGE_STR_SIZE);
        stat = generate_range_string(range_string, &p_context->read_request_range.start, &p_context->read_request_range.end);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to generate range string, handle=%#x, stat=%#x", p_context->self_handle    , stat));

        AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_RANGE, range_string);
    }
    /* CR */ else
    {
        /* Perform single GET request */
    }

    /* Set reqd optoin for getting socket close notification */
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_CHUNK_REQD_DURING_ERROR,1);

    
    /*for url auto redirection support*/
    max_redirect = AVCU_HTTP_REDIRECTION_MAX;
    AVCU_FLM_SET_OPT(p_context, E_FLM_OPT_AUTO_REDIRECTION , max_redirect);

    DIAG_LOG_INFO(gAvcuSegmentId, ("Calling FLM_SetOpt"));
    flm_status = FLM_SetOpt(p_context->flmObj.handle, &p_context->flmOptList);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_SetOpt Failed to set timeout for  flm_status=%#x", flm_status));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FLM_SetOpt Returned"));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_IO_ERROR, ("failed to perform FLM ASYNC GET request, stat=%#x", p_context->flm_response.status));

    p_context->download_started = AVCU_BOOL_TRUE;
    p_context->download_canceled = AVCU_BOOL_FALSE;
    p_context->download_completed = AVCU_BOOL_FALSE;
    p_context->download_interrupted_by_error = AVCU_BOOL_FALSE;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

static SYSTEM_STATUS avcu_http_async_stop_download(AVCU_HTTP_CONTEXT *p_context)
{
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    FLM_STATUS        flm_status  = E_FLM_OK;

    DIAG_DECLARE_FUNCTION("avcu_http_async_stop_download");

    DIAG_LOG_INFO(gAvcuSegmentId, ("Calling FLM_Abort"));
    flm_status = FLM_Abort(p_context->flmObj.handle);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_Abort Failed for ,flm_status=%#x", flm_status));


    /* Wait for cancelation completion */
    do
    {
        AVCU_HTTP_BLOCK_AVCU_ABORT_SET_ERR_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat,AVCU_API_STATUS_OS_FAILURE);
        /*
          We MUST validate that the download has been cancelled / stopped before exiting this scope
          It can be guaranteed by download_canceled flag which is raised when abort callback is called.
        */                
    }while(p_context->download_canceled == AVCU_BOOL_FALSE);

    p_context->download_started = AVCU_BOOL_FALSE;    
    p_context->download_canceled = AVCU_BOOL_FALSE;
    p_context->download_interrupted_by_error = AVCU_BOOL_FALSE; 
    p_context->current_offset_in_file = 0;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

static SYSTEM_STATUS avcu_http_async_reset_connection(AVCU_HTTP_CONTEXT *p_context)
{
    SYSTEM_STATUS stat            = AVCU_API_STATUS_OK;
    FLM_STATUS    flm_status    = E_FLM_OK;

    DIAG_DECLARE_FUNCTION("avcu_http_async_reset_connection");

    
    flm_status = FLM_Close(p_context->flmObj.handle);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("FLM_Close Failed, for avcu_http_h=%#x, flm_status=%#x",p_context->self_handle, flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("Failed to close FLM"));

    reset_flm_object(p_context);

    flm_status = FLM_Open(&p_context->flmObj);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((flm_status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, (" FLM_Open Failed, flm_status=%#x", flm_status));
    AVCU_HTTP_BLOCK_AVCU_ABORT_ON_FAILURE(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID,stat);
    COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->flm_response.status == E_FLM_OK), stat, AVCU_API_STATUS_OS_FAILURE, ("Failed to open FLM, stat=%#x", stat));

    p_context->reset_connection = AVCU_BOOL_FALSE;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;

    return stat;
}

/**  @brief  Convert xint64 number to decimal string
 *  @param[in] p_num64    xint64_t number to convert.
 *  @param[out] str        buffer stores the decimal string number.
 *  @param[in] str_len        length of given str.
 *  @retval void.
 */
void convert_int64_to_decimal_string(const int64_t* p_num64,
                                       char *str,
                                       uint32_t str_len)
{
    uint32_t    i = 0U;
    uint32_t    num_str_len = 0U;
    char          temp = 0;
    int64_t     mod_val = 0;
    int64_t     mod_result = 0;
    uint32_t    mod_low = 0U;
    int64_t    num64 = *p_num64;

    /* itoa */
    mod_val = 10;
    i=0U;
    
    while ((num64 > 0) && 
       (i < str_len))
    {
        mod_result = int64_mod(&num64, &mod_val);

        mod_low = (uint32_t)(mod_result & 0x00000000FFFFFFFF);
        str[i] = (char)mod_low + (char)'0';

        num64 = num64 / mod_val;
        i++;
    }
    
    if (i == 0U)
    {
        /* the number given to convert is 0. 
               Need to place a zero string. */
        str[0] = '0';
        str[1] = '\0';
    }
    else /* a normal string - just put a null */
    {
        str[i] = '\0';
    }
    
    /* reverse the string */
    num_str_len = i;
    for (i = 0U; i < (num_str_len / 2U); i++)
    {
        temp = str[i];
        str[i] = str[(num_str_len-i)-1U];
        str[(num_str_len-i)-1U] = temp;
    }
}


/**  @brief  Compute % of given xint64_t number
 *  @param[in] p_num64    pointer of number to compute the mod on.
 *  @param[in] p_num64    pointer of mod value.
 *  @retval mod result.
 */
static int64_t int64_mod(const int64_t *p_num64, const int64_t *p_mod_val64)
{
    int64_t result = 0;

    /* result = num - ((num / mod_val) * mod_val) */
    result = (*p_num64) / (*p_mod_val64);
    result = result * (*p_mod_val64);
    result = (*p_num64) - result;

    return result;
}

static int avcu_http_open(URLContext *h, const char *uri, int flags)
{
    int res = -1;
    uint32_t            i = 0U;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    AVCU_HTTP_CONTEXT *p_context = NULL;
    AVCU_HTTP_CONTEXT_HANDLE http_handle = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;
    uint32_t    max_url_len;

    DIAG_DECLARE_FUNCTION("avcu_http_open");

    stat = AVCU_HTTP_CreateSession(uri, AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED, AVCU_HTTP_CONTEXT_MODE_DATA, &http_handle, &p_context);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to create http session, stat=%#x", stat));

    DIAG_LOG_MIL(gAvcuSegmentId, ("context_hadle %#x has been created as secondary http cotext for uri[%s], size[%d, %d] (size==-1 means size is not available from this http server)", p_context->self_handle, uri, (uint32_t)((p_context->file_size & 0xFFFFFFFF00000000)>>32), (uint32_t)(p_context->file_size & 0x00000000FFFFFFFF)));

    stat = AVCU_CONFIG_GetURLMaxLength(&max_url_len);
    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to get max url length, stat=%#x", stat));
    /* look for secondary contexts, and update their halt flag */
    for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
    {
        if(        (p_context != &g_http_context_array[i]) /* skip new context created */
            &&    (g_http_context_array[i].is_in_use == AVCU_BOOL_TRUE)
            &&    (!strncmp(p_context->p_url, g_http_context_array[i].p_url, max_url_len))
            &&    (g_http_context_array[i].master_hdl != AVCU_API_CONTEXT_HANDLE_ILLEGAL))
        {
            /* found main context, set master_hdl from it */
            p_context->master_hdl = g_http_context_array[i].master_hdl;
        }
        else
        {
            continue;
        }
    }

    h->priv_data = /*lint -e(923) */(void*)http_handle; /* The void* cast is safe */ 
    h->is_streamed = 0;

    res = 0;
    EXCEPTION_HANDLER;

    return res;
}

/*lint -e818 */
/* 'h' poointer could be const,
    but the function avcu_http_read must be declared as is
    due to the URLProtocol data structure which expects
    a pointer to function in a specific format */
static int avcu_http_read(URLContext *h, unsigned char *buf, int size)
{
    return AVCU_HTTP_Read(h->priv_data, buf, size);
}
/*lint +e818 */

/*lint -e818 */
/* 'h' poointer could be const,
    but the function avcu_http_seek must be declared as is
    due to the URLProtocol data structure which expects
    a pointer to function in a specific format */
static int64_t avcu_http_seek(URLContext *h, int64_t off, int whence)
{
    return AVCU_HTTP_Seek(h->priv_data, off, whence);
}
/*lint +e818 */


/*lint -e818 */
/* 'h' poointer could be const,
    but the function avcu_http_close must be declared as is
    due to the URLProtocol data structure which expects
    a pointer to function in a specific format */
static int avcu_http_close(URLContext *h)
{
    int ret = -1;
    SYSTEM_STATUS                 stat         = AVCU_API_STATUS_OK;
    SYSTEM_STATUS               tmp_stat     = AVCU_API_STATUS_OK;
    AVCU_HTTP_CONTEXT           *p_context = NULL;
    AVCU_HTTP_CONTEXT_HANDLE    handle = /*lint -e(923) */(AVCU_HTTP_CONTEXT_HANDLE)(h->priv_data)/* The cast is safe */;

    DIAG_DECLARE_FUNCTION("avcu_http_close");

    DIAG_LOG_MIL(gAvcuSegmentId, ("Destroying context_handle %#x", handle));

    stat = retrieve_context_from_handle(handle, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

    tmp_stat = AVCU_HTTP_DestroySession(p_context);
    STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy session, stat=%#x", tmp_stat));
    if(SYSTEM_STATUS_IS_OK(stat))
    {
        stat = tmp_stat;
    }

    STAT_CHECK_ABORT_REPORT_ERR(stat, ("error occurs while closing http context, handle=%#x, stat=%#x", handle, stat));

    ret = 0;
    EXCEPTION_HANDLER;
    
    return ret;
}
/*lint +e818 */



URLProtocol avcu_http_protocol = {
    .name = "http",
    .url_open = avcu_http_open,
    .url_read = avcu_http_read,
    .url_write = NULL,    /* not write access . . .*/
    .url_seek = avcu_http_seek,
    .url_close = avcu_http_close,
};


URLProtocol avcu_HTTP_protocol = {
    .name = "HTTP",
    .url_open = avcu_http_open,
    .url_read = avcu_http_read,
    .url_write = NULL,    /* not write access . . .*/
    .url_seek = avcu_http_seek,
    .url_close = avcu_http_close,
};

/**  @brief Called by the FLM on open completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the open request.
 *  @retval void.
 */
static void FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyOpen");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyOpen has been called"));

    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}

/**  @brief Called by the FLM on close completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyClose");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyClose has been called"));

    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}


/**  @brief Called by the FLM on set option completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifySetOpt");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifySetOpt has been called"));

    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}

/**  @brief Called by the FLM on get info completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyGetInfo");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyGetInfo has been called"));

    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}

/**  @brief Called by the FLM on read header completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] size    size of bytes read
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyReadHeader");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyReadHeader has been called"));

    p_context->flm_response.size = size;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}

/**  @brief Called by the FLM on read data completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] size    size of bytes read
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyReadData");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyReadData has been called"));

    p_context->flm_response.size = size;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}

/**  @brief Called by the FLM on abort completion.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyAbort");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyAbort has been called, status=%#x", status));

    p_context->download_canceled = AVCU_BOOL_TRUE;
    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}


/**  @brief Called by the FLM on general error occurs.
 *  @param[in] cb        flm callback object.
 *  @param[in] stat     stat of the close request.
 *  @retval void.
 */
static void FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS status)
{
    AVCU_HTTP_CONTEXT *p_context = NULL;
    SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("FlmNotifyError");

    stat = retrieve_context_from_handle((AVCU_HTTP_CONTEXT_HANDLE)cb->privateData, &p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", cb->privateData, stat));

    DIAG_LOG_INFO(gAvcuSegmentId, ("FlmNotifyError has been called"));

    p_context->flm_response.size = 0;
    p_context->flm_response.status = status;

    stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
    STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release semaphore"));

    EXCEPTION_HANDLER;
}




