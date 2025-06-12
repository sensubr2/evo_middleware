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


#include "diag_log.h"
#include "http_api.h"
#include "nds/xstd.h"


/* FFMPEG */
#include "config.h"
#include "avformat.h"
#include "libavutil/mem.h"
#include "internal.h"

#include "rawdec.h"
#include "url.h"


/* AVCU */
#include "avcu_api.h"
#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_http.h"
#include "http_api_async.h"
#include "avcu_config.h"

/* #define EXTENDED_DEBUG */


/*****************************************************************************\
\Constants
\*****************************************************************************/
#define WRITTEN_BYTES_SO_FAR(p_context)					/*lint -e(946)*/(p_context->buffer_write_ptr - p_context->base_ptr)/* pointers subtracting is safe */
#define BUFFER_FREE_SPACE(p_context) 					(p_context->buffer_size - WRITTEN_BYTES_SO_FAR(p_context))
#define NO_SPACE_IN_BUFFER(p_context)					/*lint -e(960)*/((uint32_t)WRITTEN_BYTES_SO_FAR(p_context) >= p_context->buffer_size)	/* cast is safe */

#define MAX_DECIMAL_DIGITS_IN_64		32U		/* 2^64 => 21 digits + reserve bytes */
#define MAX_RANGE_STR_SIZE				64U
#define min(a, b)	(((a) < (b)) ? a : b)


/* following timeout values are in seconds */
#define AVCU_HTTP_READ_TIMEOUT		256
#define AVCU_HTTP_CONNECT_TIMEOUT	25
#define AVCU_HTTP_DOWNLOAD_TIMEOUT	99999   /* Duration: 27:46:39 */
#define AVCU_HTTP_DATA_READ_TIMEOUT	16

/* following timeout values are in milliseconds */
#define AVCU_HTTP_ASYNC_READ_TIMEOUT_FOR_DLNA_ASSET	5000U
#define AVCU_HTTP_ASYNC_READ_TIMEOUT_FOR_NON_DLNA_ASSET	60000U
#define AVCU_HTTP_ASYNC_START_DOWNLOAD_TIMEOUT	2000U
#define AVCU_HTTP_ASYNC_RETRY_DOWNLOAD_TIMEOUT	1000U

#define AVCU_HTTP_CONNECT_REQUEST_NONE		0x01U
#define AVCU_HTTP_CONNECT_REQUEST_HEAD		0x02U
#define AVCU_HTTP_CONNECT_REQUEST_RANGE		0x04U
#define AVCU_HTTP_CONNECT_REQUEST_ALL		(AVCU_HTTP_CONNECT_REQUEST_NONE | AVCU_HTTP_CONNECT_REQUEST_HEAD | AVCU_HTTP_CONNECT_REQUEST_RANGE)

#define AVCU_HTTP_REDUCE_SINGLE_REQUEST(connect_requests)		connect_requests = (connect_requests >> 1)


#define AVCU_HTTP_DOES_REQUEST_INVALID(http_res_code)	((http_res_code == 400U) || (http_res_code == 416U) || (http_res_code == 500U) || (http_res_code == 501U))

#ifdef IP_SECURE_SOCKETS
/*SSL globals*/
#define IS_STR_EQ(str1,str2)		(!strncmp( str1, str2, strlen(str2) ))
#define HTTPS_PREFIX_LOWER_CASE	"https:"
#define HTTPS_PREFIX_UPPER_CASE	"HTTPS:"
#endif

static char content_range_prefix[] 		= {'c', 'o', 'n', 't', 'e', 'n', 't', '-', 'r', 'a', 'n', 'g', 'e', ':', '\0'};
static char accept_range_byte_string[] 	= {'a', 'c', 'c', 'e', 'p', 't', '-', 'r', 'a', 'n', 'g', 'e', 's', ':', ' ', 'b', 'y', 't', 'e', 's', '\0'};
static char dlna_profile_prefix[]		= {'D', 'L', 'N', 'A', '.', 'O', 'R', 'G', '_', 'P', 'N', '\0'};
static char input_format_name_mp3[] 	= {'m', 'p', '3', '\0'};
static char input_format_name_aac[] 	= {'a', 'a', 'c', '\0'};


/* Detect if given source is DLNA asset, by the existance of dlna profile prefix in dlna additional info structure*/
#define DOES_CONTENT_IS_DLNA_ASSET(p_dlna_additional_info)	(	(p_dlna_additional_info != NULL) \
															&&	((strstr(p_dlna_additional_info, dlna_profile_prefix)) != NULL))

#define DOES_FORMAT_IS_AUDIO_ONLY(iformat)											\
		/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strcmp has no side-effects. */ 						\
		(	(strcmp((iformat->name), input_format_name_mp3) == 0) ||	\
			(strcmp((iformat->name), input_format_name_aac) == 0)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */

typedef enum AVCU_HTTP_CONTEXT_MODE_Tag
{
	AVCU_HTTP_CONTEXT_MODE_UNDEFINED	= 0U,
	AVCU_HTTP_CONTEXT_MODE_STREAMING	= 1U,	/* operate http in ASYNC mode */
	AVCU_HTTP_CONTEXT_MODE_DATA 		= 2U,	/* operate http in SYNC mode */
}AVCU_HTTP_CONTEXT_MODE;


/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct
{
	xint64_t	start;
	xint64_t	end;
}HTTP_RANGE;

typedef struct
{
	AVCU_BOOL						is_in_use;
	AVCU_HTTP_CONTEXT_HANDLE		self_handle;
	AVCU_API_CONTEXT_HANDLE			master_hdl;	/* avcu api context handle, that this http context related with */

	HTTP_API_Handle_t			   *p_http_handle;
	FFMPEG_IO_CONTEXT 			   *p_byte_io_context;
	AVFormatContext				   *p_avformat_context;

	uint32_t						buffer_size;

	xint64_t						file_size;
 	xint64_t						current_offset_in_file;
 	uint8_t						   *base_ptr;
 	uint8_t						   *base_ptr_bkup ;
 	uint8_t						   *buffer_write_ptr;

	AVCU_BOOL						range_supported_indicator_arrived;
	AVCU_BOOL						download_started;
	AVCU_BOOL						download_canceled;
	AVCU_BOOL						download_completed;
	AVCU_BOOL						download_interrupted_by_error;
	AVCU_BOOL						download_cancellation_inprogress;
	AVCU_BOOL						download_halt_requested;
	AVCU_BOOL						write_data_clbk_inprogress;
	uint32_t						bytes_written_so_far;
	HTTP_API_ASYNC_Handle_t		   *p_http_lib_queue_handle;
	AVCU_COMMON_HTTP_SERVER_CAPS	server_caps;
	AVCU_HTTP_CONTEXT_MODE			context_mode;
	uint32_t						read_timeout;

	/* Semaphore for synchronization with HTTP thread */
	sem_t							block_avcu_sem;
	sem_t							block_http_sem;

	/* Semaphore for protecting shared data with HTTP thread */
	sem_t							shared_data_sem;

	sem_t							ctx_destroy_sem;
    AVCU_BOOL						context_destroyed;

	HTTP_RANGE						read_request_range;

	char					   *p_url;
}AVCU_HTTP_CONTEXT;


/*****************************************************************************\
\Variables
\*****************************************************************************/
/* reference to the next handle that will be retunred to the client */
static AVCU_HTTP_CONTEXT_HANDLE		g_last_used_handle = 1U;

/* MAX of two async context, one for subtitile and one for the main context */
#define AVCU_HTTP_NUM_HTTP_QUEUES	2U

/* HTTP Async handle */
static HTTP_API_ASYNC_Handle_t	   *p_http_lib_queue_handle_arr[AVCU_HTTP_NUM_HTTP_QUEUES];
static int g_http_avail_lib_queue[AVCU_HTTP_NUM_HTTP_QUEUES];




/* avcu http main contexts */
static AVCU_HTTP_CONTEXT g_http_context_array[MAX_NUM_AVCU_HTTP_CONTEXTS];

/* http error notification function  */
static AVCU_HTTP_ERROR_NOTIFY_FUNC g_error_notify_func = NULL;

#ifdef ANALYZE_TIMING
extern double read_time_accumulator;
extern double GetTimeInMilli(void);
#endif

extern URLProtocol avcu_http_protocol;
extern URLProtocol avcu_HTTP_protocol;


static AVCU_HTTP_CONTEXT * g_context = NULL;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AVCU_HTTP_CreateSession(const char *url, AVCU_COMMON_HTTP_SERVER_CAPS server_caps, AVCU_HTTP_CONTEXT_MODE context_mode, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context, AVCU_API_PARAM_DLNA_ADDITIONAL_INFO dlna_additional_info);

static SYSTEM_STATUS AVCU_HTTP_ConnectToServer(AVCU_HTTP_CONTEXT *p_context, uint32_t connect_requests);

static SYSTEM_STATUS AVCU_HTTP_StopSession(AVCU_HTTP_CONTEXT  *p_context);

static SYSTEM_STATUS AVCU_HTTP_DestroySession(AVCU_HTTP_CONTEXT  *p_context);

static int AVCU_HTTP_Read(void *opaque, uint8_t *buf, int buf_size);

static int64_t AVCU_HTTP_Seek(void *opaque, int64_t offset, int whence);

static size_t AVCU_HTTP_HeadersClbk(const char *ptr, size_t size, size_t nitems, void *stream);

static size_t AVCU_HTTP_WriteDataClbk(const void *ptr, size_t size, size_t nmemb, void *stream);

static SYSTEM_STATUS AVCU_HTTP_HandleError(AVCU_HTTP_CONTEXT *p_context, char *p_range_string);

static int AVCU_HTTP_ReadAsync(void *opaque, uint8_t *buf, int buf_size);

static int64_t AVCU_HTTP_SeekAsync(void *opaque, int64_t offset, int whence);

static size_t AVCU_HTTP_WriteDataClbkAsync(const void *ptr, size_t size, size_t nmemb, void *stream);

static void AVCU_HTTP_EventClbkAsync(HTTP_API_Handle_t *http_session_handler,
								HTTP_API_ASYNC_Event_t event,
								SYSTEM_STATUS status,
								void *p_user_data);

static SYSTEM_STATUS AVCU_HTTP_HandleTimeoutAsync(AVCU_HTTP_CONTEXT *p_context);



static void reset_context(AVCU_HTTP_CONTEXT *p_context);

static SYSTEM_STATUS generate_context_handle(AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context);

static SYSTEM_STATUS retrieve_context_from_handle (AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_HTTP_CONTEXT **pp_context);

static SYSTEM_STATUS release_context_handle (AVCU_HTTP_CONTEXT_HANDLE handle);

uint32_t range_size(const HTTP_RANGE *p_range);

static xint64_t xint64_mod(const xint64_t *p_num64, const xint64_t *p_mod_val64);

/* This feature is defined to avoid infinite read operation on playbacks in network failure scenario's */
#ifdef AVCU_STOP_DOWNLOAD
	void  AVCU_HTTP_Stop_Download();
#endif

/* #define AVCU_HTTP_DEBUG_SEM */
#ifdef AVCU_HTTP_DEBUG_SEM
static int avcu_sem_count = 0;
static int http_sem_count = 0;

#define AVCU_HTTP_BLOCK_FUNC_PARAMS (AVCU_HTTP_CONTEXT *p_context, uint32_t wait_timeout, char *file, int line)
#define AVCU_HTTP_UNBLOCK_FUNC_PARAMS (AVCU_HTTP_CONTEXT *p_context, char *file, int line)


#define AVCU_HTTP_BLOCK_AVCU(p_context, wait_timeout) avcu_http_block_avcu_sem(p_context, wait_timeout, __FILE__, __LINE__)
#define AVCU_HTTP_UNBLOCK_AVCU(p_context) avcu_http_unblock_avcu_sem(p_context, __FILE__, __LINE__)
#define AVCU_HTTP_BLOCK_HTTP(p_context, wait_timeout) avcu_http_block_http_sem(p_context, wait_timeout, __FILE__, __LINE__)
#define AVCU_HTTP_UNBLOCK_HTTP(p_context) avcu_http_unblock_http_sem(p_context, __FILE__, __LINE__)

#define BLOCK_AVCU_SEM_DBG		DIAG_LOG_INFO(gAvcuSegmentId, ("SEMDBG-CON%#x  Blocking AVCU sem, line=%d, count=%d\n", p_context->self_handle, line, avcu_sem_count)); \
								avcu_sem_count--

#define UNBLOCK_AVCU_SEM_DBG	avcu_sem_count++;	\
								DIAG_LOG_INFO(gAvcuSegmentId, ("SEMDBG-CON%#x  UNBlocking AVCU sem, line=%d, count=%d\n", p_context->self_handle, line, avcu_sem_count))

#define BLOCK_HTTP_SEM_DBG		DIAG_LOG_INFO(gAvcuSegmentId, ("SEMDBG-CON%#x  Blocking HTTP sem, line=%d, count=%d\n", p_context->self_handle, line, http_sem_count));	\
								http_sem_count--

#define UNBLOCK_HTTP_SEM_DBG	http_sem_count++;	\
								DIAG_LOG_INFO(gAvcuSegmentId, ("SEMDBG-CON%#x  UNBlocking HTTP sem, line=%d, count=%d\n", p_context->self_handle,  line, http_sem_count));
#else
#define AVCU_HTTP_BLOCK_FUNC_PARAMS (AVCU_HTTP_CONTEXT *p_context, uint32_t wait_timeout)
#define AVCU_HTTP_UNBLOCK_FUNC_PARAMS (AVCU_HTTP_CONTEXT *p_context)

#define AVCU_HTTP_BLOCK_AVCU(p_context, wait_timeout) avcu_http_block_avcu_sem(p_context, wait_timeout)
#define AVCU_HTTP_UNBLOCK_AVCU(p_context) avcu_http_unblock_avcu_sem(p_context)
#define AVCU_HTTP_BLOCK_HTTP(p_context, wait_timeout) avcu_http_block_http_sem(p_context, wait_timeout)
#define AVCU_HTTP_UNBLOCK_HTTP(p_context) avcu_http_unblock_http_sem(p_context)

#define BLOCK_AVCU_SEM_DBG
#define UNBLOCK_AVCU_SEM_DBG
#define BLOCK_HTTP_SEM_DBG
#define UNBLOCK_HTTP_SEM_DBG
#endif /* AVCU_HTTP_DEBUG_SEM */


static SYSTEM_STATUS avcu_http_block_avcu_sem AVCU_HTTP_BLOCK_FUNC_PARAMS;
static SYSTEM_STATUS avcu_http_unblock_avcu_sem AVCU_HTTP_UNBLOCK_FUNC_PARAMS;
static SYSTEM_STATUS avcu_http_block_http_sem AVCU_HTTP_BLOCK_FUNC_PARAMS;
static SYSTEM_STATUS avcu_http_unblock_http_sem AVCU_HTTP_UNBLOCK_FUNC_PARAMS;

static SYSTEM_STATUS avcu_http_allocate_http_queue(AVCU_HTTP_CONTEXT *p_context);
static SYSTEM_STATUS avcu_http_deallocate_http_queue(const AVCU_HTTP_CONTEXT *p_context);

static SYSTEM_STATUS avcu_http_async_start_download(AVCU_HTTP_CONTEXT *p_context);
static SYSTEM_STATUS avcu_http_async_stop_download(AVCU_HTTP_CONTEXT *p_context, AVCU_BOOL save_last_pos);




void convert_xint64_to_decimal_string(const xint64_t *p_num64,
									   char *str,
									   uint32_t str_len);

static SYSTEM_STATUS generate_range_string(char *range_str, const xint64_t *p_range_start, const xint64_t *p_range_end);

/*****************************************************************************\
\Public functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_Init(void)
{
	uint32_t i = 0U;
	uint32_t httplib_thread_prio = 133U;
	int					err = 0;
	SYSTEM_STATUS		stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_Init");

	for(i=0U; i < MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
	{
		reset_context(&g_http_context_array[i]);
	}

	stat = HTTP_API_Init();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to init HTTP library, stat=%#x", stat));

	stat = HTTP_API_ASYNC_Init();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to init HTTP library, stat=%#x", stat));

	for(i=0U; i < AVCU_HTTP_NUM_HTTP_QUEUES; i++)
	{
		p_http_lib_queue_handle_arr[i] = HTTP_API_ASYNC_CreateQueue(httplib_thread_prio, (uint32_t*)NULL);
		g_http_avail_lib_queue[i] = 1;
		COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_http_lib_queue_handle_arr[i] != NULL), stat, AVCU_API_STATUS_FAILURE, ("failed to create queue %d", i));
		/* WP1588: many HTTP ASYNC API clients can share one thread.
			calling HTTP_API_ASYNC_Setopt with HTTP_API_ASYNC_OPT_SEPARATE_THREAD param, will ensure that we will have separated thread.
		*/
		stat = HTTP_API_ASYNC_Setopt(p_http_lib_queue_handle_arr[i], HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_ASYNC_OPT_SEPARATE_THREAD, stat=%#x", stat));
	}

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
/*
 * By defining this macro DISABLE_AVCU_HTTP_ERROR_NOTIFICATION, 
 * this error notify function is suspended 
 * as this error notification is unhandled and it took the STB to infinite state. 
 * Need to have new design work to handle this notification.
 */
#ifndef DISABLE_AVCU_HTTP_ERROR_NOTIFICATION
	g_error_notify_func = error_notify_func;
#else
	g_error_notify_func = NULL;
#endif /* DISABLE_AVCU_HTTP_ERROR_NOTIFICATION */
	return AVCU_API_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_CreateContext(const char *url, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE master_hdl, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVFormatContext **pp_avformat_context)
{
	AVCU_HTTP_CONTEXT 		   *p_context = NULL;
	int							is_http_session_created = 0;
	int							is_base_buffer = 0;
	int							is_put_byte_allocated = 0;
	int                         is_format_context_allocated = 0;
	int 						is_pcm_info_initiated = 0;
	AVInputFormat 			   *p_url_avformat = NULL;

	static FFMPEG_PCM_ENCODING_TYPE_PARAMS ap;
	FFMPEG_PCM_ENCODING_TYPE_PARAMS	*p_ap = &ap; /* p_ap point to ap*/


	int							err = 0;
	SYSTEM_STATUS				stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS				tmp_stat = AVCU_API_STATUS_OK;
	int							sample_size = 0;
	int							sample_rate = 0;
	int							channel_num = 0;
	AVCU_COMMON_HTTP_SERVER_CAPS	server_caps = AVCU_COMMON_HTTP_SERVER_CAPS_NONE;
	uint32_t					audio_buffer_size = 0;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_CreateContext");

	DIAG_LOG_MIL(gAvcuSegmentId, ("creating context for url[%s]", url));

    

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((url != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL url pointer has been arrived, stat=%#x", stat));

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_handle != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL handle pointer has been arrived, stat=%#x", stat));

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_param_bag != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_param_bag pointer has been arrived, stat=%#x", stat));

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((pp_avformat_context != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL avformat_conrext pointer has been arrived, stat=%#x", stat));

	memset(&ap, 0, sizeof(ap));

	stat = AVCU_SERVER_COMMON_ExtractServerCapsFromAdditionalInfo(p_param_bag->dlna_additional_info, &server_caps);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("failed to extract server caps from dlna additional info, stat=%#x", stat));

	stat = AVCU_HTTP_CreateSession(url, server_caps, AVCU_HTTP_CONTEXT_MODE_STREAMING, p_handle, &p_context, p_param_bag->dlna_additional_info);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to create http session, stat=%#x", stat));
	is_http_session_created = 1;

	stat = AVCU_COMMON_CreateSem(&p_context->ctx_destroy_sem, 1U);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_FAILURE, ("failed to init destroy semaphore, stat=%#x", stat));
	p_context->context_destroyed=AVCU_BOOL_FALSE;


	/* Set appropriate timeout value for read operatoin */
	if(DOES_CONTENT_IS_DLNA_ASSET(p_param_bag->dlna_additional_info))
	{
		/* For DLNA asset set short timeout */
		p_context->read_timeout = AVCU_HTTP_ASYNC_READ_TIMEOUT_FOR_DLNA_ASSET;
	}
	else
	{
		/* Non DLNA asset might be an OTT asset, that require long timeout */
		p_context->read_timeout = AVCU_HTTP_ASYNC_READ_TIMEOUT_FOR_NON_DLNA_ASSET;
	}

	/* set error notify func if arrived in the param bag */
	p_context->master_hdl = master_hdl;
	if(		(p_context->file_size == i64minus_one)
		/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as xint64_t_cmp has no side-effects. */
		&&	(xint64_t_cmp(&p_param_bag->file_size, &i64zero) > 0)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
	{
		/* content length is missing from http headers, use file length sent by the client */
		DIAG_LOG_MIL(gAvcuSegmentId, ("Content length is missing from http headers, use param bag file size[%d, %d]", xint64_t_high(&p_param_bag->file_size), xint64_t_low(&p_param_bag->file_size)));
		p_context->file_size = p_param_bag->file_size;
	}

	stat = AVCU_CONFIG_GetHTTPChunkSize(&p_context->buffer_size, AVCU_HTTP_CONTEXT_TYPE_MAIN);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set get http chunk size, stat=%#x", stat));

	p_context->base_ptr = av_malloc(p_context->buffer_size);
        p_context->base_ptr_bkup = p_context->base_ptr;
	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->base_ptr != NULL), stat, AVCU_API_STATUS_NO_AVAIL_MEM, ("failed to allocate %d bytes for http cache, stat=%#x", p_context->buffer_size, stat));
	is_base_buffer = 1;

	p_context->p_byte_io_context = FFMPEG_ALLOC_AVIO_CONTEXT(
								(unsigned char*)p_context->base_ptr,
								(int)p_context->buffer_size,
								0,
								/*lint -e(923) */(void*)p_context->self_handle, /* The void* cast is safe */
								AVCU_HTTP_ReadAsync,
								NULL,
								AVCU_HTTP_SeekAsync);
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
			is_pcm_info_initiated = 1;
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
			/* Server doesn't cuppot range request, set byte IO context in streaming mode - doesn't support seek. */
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

	/* Allocate the avformat context if needed */
	FFMPEG_SET_AVFORMAT(p_context->p_avformat_context, p_context->p_byte_io_context,p_ap,is_format_context_allocated);

	err = FFMPEG_OPEN_INPUT_STREAM(&p_context->p_avformat_context,p_context->p_byte_io_context,url,p_url_avformat,p_ap);
	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((err == 0), stat, AVCU_API_STATUS_FAILURE, ("failed to open input stream for url<%s>, stat=%#x", url, stat));

	if (is_pcm_info_initiated !=0)
	{
		FFMPEG_SET_AVFORMAT_PCM_CLASS(p_context->p_avformat_context);
	}

    /* since the p_avformat_context is preallocated in the new ffmpeg version this is relevant only for the old version
         in the new version is set before. */

#if LIBAVFORMAT_VERSION_MAJOR >= 58
//TODO AVFormatContext deosnot have streaming_offset member in ffmpeg-4.2.2
#else
    p_context->p_avformat_context->streaming_offset = -1;
#endif

	*pp_avformat_context = p_context->p_avformat_context;


	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	if(stat != AVCU_API_STATUS_OK)
	{
		/*lint -e613 */ /* p_context will not be accessed in case of NULL */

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
            		tmp_stat=AVCU_HTTP_StopSession(p_context);
            STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to stop http sessionstat=%#x", stat));

			tmp_stat = AVCU_HTTP_DestroySession(p_context);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy http sessionstat=%#x", stat));
			tmp_stat = release_context_handle(p_context->self_handle);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to release context handle, stat=%#x", tmp_stat));
		}

		/*lint +e613 */

		/* Dealloc the avformat context */
		FFMPEG_DESTROY_AVFORMAT_CONTEXT(p_context->p_avformat_context,is_format_context_allocated);

        /* svs - set NULL explicitly */        
        *pp_avformat_context = NULL;
	}
	else
	{
		/* print out milestone for the created context */
		DIAG_LOG_MIL(gAvcuSegmentId, ("context_hadle %#x has been created for url[%s], size[%d, %d] (size==-1 means size is not available from this http server)", *p_handle, url, xint64_t_high(&p_context->file_size), xint64_t_low(&p_context->file_size)));
	}

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_StallContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable)
{
	AVCU_HTTP_CONTEXT  *p_context = NULL;
	SYSTEM_STATUS 		stat = AVCU_API_STATUS_OK;
	xint64_t			last_pos = i64zero;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_StallContext");

	DIAG_LOG_MIL(gAvcuSegmentId, ("Stalling context_handle %#x", handle));

	stat = retrieve_context_from_handle(handle, &p_context);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

	if(enable == AVCU_BOOL_TRUE)
	{
		/* Stop download function reset current offset in file to 0 / move it back to the BEGINNING of tha last chunk read.
		    When context is stalled and exit stalling later on, we want to resume the http context from the EXACTLY CURRENT POSITION in file,
		    thus current offset must be saved and re-set after stop download has been called */
		last_pos = p_context->current_offset_in_file;

		/* activating context stalling by stopping download */
		stat = avcu_http_async_stop_download(p_context, AVCU_BOOL_FALSE);
		STAT_CHECK_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->p_http_handle, stat));

		/* re-set current offset to last position saved */
		p_context->current_offset_in_file = last_pos;
	}
	else
	{
		/*
		  for now do nothing. Next time read will be performed
		  download will restart from last point stopped, same as in seek.
		*/
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_HTTP_HaltContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable)
{
	uint32_t			i = 0U;
	AVCU_HTTP_CONTEXT  *p_context = NULL;
	SYSTEM_STATUS 		stat = AVCU_API_STATUS_OK;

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

	/* look for secondary contexts, and update their halt flag */
	for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
	{
		if(		(p_context != &g_http_context_array[i]) /* skip master context, it has been already updated !!!*/
			&&	(g_http_context_array[i].is_in_use == AVCU_BOOL_TRUE)
			/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strncmp has no side-effects. */
			&&	(!strncmp(p_context->p_url, g_http_context_array[i].p_url, AVCU_COMMON_URL_MAX_LEN))) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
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
	SYSTEM_STATUS 		stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS 		tmp_stat = AVCU_API_STATUS_OK;
    sem_t				temp_sem_hold_dst;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_DestroyContext");

	DIAG_LOG_MIL(gAvcuSegmentId, ("Destroying context_handle %#x", handle));

	stat = retrieve_context_from_handle(handle, &p_context);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

	tmp_stat = AVCU_HTTP_StopSession(p_context);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to stop avcu http session, stat=%#x", tmp_stat));
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = tmp_stat;
	}


    stat = AVCU_COMMON_AcquireSem(&p_context->ctx_destroy_sem,AVCU_COMMON_SEM_TIMEOUT_INVALID);
    p_context->context_destroyed=AVCU_BOOL_TRUE;

	/* once context has found, try to close/free all its ingredients,
	   but save FIRST error occurance and return it */
	tmp_stat = AVCU_HTTP_DestroySession(p_context);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy avcu http session, stat=%#x", tmp_stat));
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = tmp_stat;
	}

#ifdef FREE_BASE_BUFFER_AT_FFMPEG_CLIENT
	FFMPEG_COLSE_INPUT_FILE(p_context->p_avformat_context);

	if (p_context->base_ptr_bkup!= NULL)
	   if (p_context->p_byte_io_context->buffer != p_context->base_ptr_bkup )
	   {
		av_free(p_context->base_ptr_bkup);
	   }

	av_free(p_context->p_byte_io_context->buffer);
#else
	av_free(p_context->p_byte_io_context->buffer);

	FFMPEG_COLSE_INPUT_FILE(p_context->p_avformat_context);
#endif

	av_free(p_context->p_byte_io_context);

	stat = AVCU_COMMON_ReleaseSem(&p_context->ctx_destroy_sem);

	/* Delete it at the end of this function, makes more sense*/
	temp_sem_hold_dst=p_context->ctx_destroy_sem;

	tmp_stat = release_context_handle(handle);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to release context handle, stat=%#x", tmp_stat));
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = tmp_stat;
	}
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("error occurs while destroying context, handle=%#x, stat=%#x", handle, stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;


 	stat = AVCU_COMMON_DestroySem(&temp_sem_hold_dst);
	return stat;
}


/*****************************************************************************\
\Private functions bodies
\*****************************************************************************/
static SYSTEM_STATUS AVCU_HTTP_CreateSession(const char *url, AVCU_COMMON_HTTP_SERVER_CAPS server_caps, AVCU_HTTP_CONTEXT_MODE context_mode, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context, AVCU_API_PARAM_DLNA_ADDITIONAL_INFO dlna_additional_info)
{
	AVCU_HTTP_CONTEXT		   *p_context = NULL;
	int							is_context_generated = 0;
	int							is_http_session_created = 0;
	int							is_http_queue_allocated = 0;
	int							is_shared_data_semaphore_initialized = 0;
	int							is_avcu_semaphore_initialized = 0;
	int							is_http_semaphore_initialized = 0;
	SYSTEM_STATUS				stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS				tmp_stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS				opt_stat = AVCU_API_STATUS_OK;
	uint32_t					res_code = 0U;
	uint32_t					connect_requests = AVCU_HTTP_CONNECT_REQUEST_ALL;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_CreateSession");

	stat = generate_context_handle(p_handle, &p_context);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to generate context handle for url<%s>, stat=%#x", url, stat));
	is_context_generated = 1;



	/* store url for future use (Halt API)
	   NOTE : Given url pointer is persistent (avcu_api.c / nds_parser),
	          thus there is no need to duplicate it */
	//p_context->p_url = url;

    p_context->p_url = url;


	p_context->server_caps = server_caps;
	p_context->context_mode = context_mode;


	if(context_mode == AVCU_HTTP_CONTEXT_MODE_STREAMING)
	{

		stat = AVCU_COMMON_CreateSem(&p_context->shared_data_sem, 1U);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_FAILURE, ("failed to init shared data semaphore, stat=%#x", stat));
		is_shared_data_semaphore_initialized = 1;

		stat = AVCU_COMMON_CreateSem(&p_context->block_avcu_sem, 0U);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_FAILURE, ("failed to init AVCU semaphore, stat=%#x", stat));
		is_avcu_semaphore_initialized = 1;

		stat = AVCU_COMMON_CreateSem(&p_context->block_http_sem, 0U);
		COND_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_FAILURE, ("failed to init HTTP semaphore, stat=%#x", stat));
		is_http_semaphore_initialized = 1;

		stat = avcu_http_allocate_http_queue(p_context);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("no avail http queue for handle=%#x, stat=%#x", *p_handle, stat));

		is_http_queue_allocated = 1;
	}
	else
	{
		/* In DATA HTTP Context, this semaphore will be used
		   when recovering http errors while reading */
		stat = AVCU_COMMON_CreateSem(&p_context->block_avcu_sem, 0U);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_FAILURE, ("failed to init AVCU semaphore, stat=%#x", stat));
		is_avcu_semaphore_initialized = 1;
	}

	/* Create and configure http session to the target url */
	p_context->p_http_handle =	HTTP_API_SessionCreate();
	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context->p_http_handle != NULL), stat, AVCU_API_STATUS_OS_FAILURE, ("failed to create HTTP context for url<%s>, stat=%#x", url, stat));

	is_http_session_created = 1;


	/*
	  For DLNA asset (where DLNA profile exists), we are not requesting range in HEAD request
	  and derive server capabilities from DLNA additional info
	*/
	if(dlna_additional_info && DOES_CONTENT_IS_DLNA_ASSET(dlna_additional_info))
	{
		DIAG_LOG_MIL(gAvcuSegmentId, ("DLNA Profile[%s], don't look for server capabilities by requesting RANGE in HEAD request", dlna_additional_info));
		connect_requests = (AVCU_HTTP_CONNECT_REQUEST_NONE | AVCU_HTTP_CONNECT_REQUEST_HEAD);
	}
	else
	{
		connect_requests = AVCU_HTTP_CONNECT_REQUEST_ALL;
	}

	while(connect_requests != 0U)
	{
	
		stat = AVCU_HTTP_ConnectToServer(p_context, connect_requests);
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			/* connected successfully*/
			break;
		}
		else
		{
			/* Check if it is a recoverable error? */
			opt_stat = HTTP_API_GetInfo(p_context->p_http_handle, HTTP_API_INFO_RESPONSE_CODE, &res_code);
			STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(opt_stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to get HTTP_API_INFO_RESPONSE_CODE, stat=%#x", stat));

			if(AVCU_HTTP_DOES_REQUEST_INVALID(res_code))
			{
				/* recoverable - retry after reducing conenction mode */
				AVCU_HTTP_REDUCE_SINGLE_REQUEST(connect_requests);
				continue;
			}
			else
			{
				break;
			}
		}
	}
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to connect to url[%s], stat=%#x", url, stat));

	/*
	  If it is not a DLNA asset, and http headers indicates range is NOT supported, update server caps accordingly
	  IMPORANT NOTE :
	  For DLNA asset (where DLNA profile exists), we are not requesting range in HEAD request
	  and derive server capabilities from DLNA additional info
	*/
/* AVCU Seek is failtng due this state, to be commented */
#if 0
	if(		(!DOES_CONTENT_IS_DLNA_ASSET(dlna_additional_info))
		&&	DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps)
		&& (p_context->range_supported_indicator_arrived == AVCU_BOOL_FALSE))
	{
		/*lint -esym(960,10.5) , ~ usage  has been verified */
		p_context->server_caps = (AVCU_COMMON_HTTP_SERVER_CAPS)(p_context->server_caps & (~AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED)); /*lint -esym(960,10.5) */
	}
#endif /* #if 0 */

	DIAG_LOG_MIL(gAvcuSegmentId, ("server range caps is set to [%d]", (p_context->server_caps & AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED)));

	/* we don't need the headers anymore, so remove headers user data */
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_WRITEHEADER, NULL);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_WRITEHEADER for url<%s>, stat=%#x", url, stat));

	/* we don't need the headers anymore, so remove headers callback */
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_HEADERFUNCTION, NULL);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_HEADERFUNCTION for url<%s>, stat=%#x", url, stat));

	/* for reading content form http source ,set correct timeout */
	if(context_mode == AVCU_HTTP_CONTEXT_MODE_STREAMING)
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_TIMEOUT, AVCU_HTTP_DOWNLOAD_TIMEOUT);
	}
	else if(context_mode == AVCU_HTTP_CONTEXT_MODE_DATA)
	{
             stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_TIMEOUT_MS, (AVCU_HTTP_DATA_READ_TIMEOUT * 1000) );
        }
	else
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_TIMEOUT, AVCU_HTTP_READ_TIMEOUT);
	}
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_TIMEOUT for url<%s>, stat=%#x", url, stat));

	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_HTTPGET, 1);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_HTTPGET for url<%s>, stat=%#x", url, stat));
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_WRITEDATA, *p_handle);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_WRITEDATA for url<%s>, stat=%#x", url, stat));

	if(context_mode == AVCU_HTTP_CONTEXT_MODE_STREAMING)
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_WRITEFUNCTION, AVCU_HTTP_WriteDataClbkAsync);
	}
	else
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_WRITEFUNCTION, AVCU_HTTP_WriteDataClbk);
	}
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_WRITEFUNCTION for url<%s>, stat=%#x", url, stat));

	(*pp_context)= p_context;
	g_context		= 	p_context;
	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	if(stat != AVCU_API_STATUS_OK)
	{
		if(is_http_queue_allocated)
		{
			tmp_stat = avcu_http_deallocate_http_queue(p_context);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to deallocate queue from handle=%#x, stat=%#x", *p_handle, stat));
		}

 		if(is_shared_data_semaphore_initialized == 1)
		{
			tmp_stat = AVCU_COMMON_DestroySem(&p_context->shared_data_sem);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy shared data semaphore, stat=%#x", tmp_stat));
		}

		if(is_avcu_semaphore_initialized == 1)
		{
			tmp_stat = AVCU_COMMON_DestroySem(&p_context->block_avcu_sem);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy AVCU semaphore, stat=%#x", tmp_stat));
		}

		if(is_http_semaphore_initialized == 1)
		{
			tmp_stat = AVCU_COMMON_DestroySem(&p_context->block_http_sem);
			STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy HTTP semaphore, stat=%#x", tmp_stat));
		}

		/* reset and close all allocated resources on failure */
		if(is_http_session_created != 0)
		{
			HTTP_API_SessionDestroy(p_context->p_http_handle);
		}

		if(is_context_generated != 0)
		{

			tmp_stat = release_context_handle(*p_handle);
			STAT_CHECK_REPORT_WRN(tmp_stat, ("release_context_handle has failed with status %d", tmp_stat));
		}
	}
	else
	{
		/* milestone will be rinted from caller - and Misra happy ;-) */
	}

	return stat;

}

static SYSTEM_STATUS AVCU_HTTP_StopSession(AVCU_HTTP_CONTEXT  *p_context)
{
	SYSTEM_STATUS 		stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS 		tmp_stat = AVCU_API_STATUS_OK;
	DIAG_DECLARE_FUNCTION("AVCU_HTTP_StopSession");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_context pointer has been arrived, stat=%#x", stat));

	if(p_context->context_mode == AVCU_HTTP_CONTEXT_MODE_STREAMING)
	{
		/* download will be canceled (by the function) only if required */
		stat = avcu_http_async_stop_download(p_context, AVCU_BOOL_FALSE);
		STAT_CHECK_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->p_http_handle, stat));
	}

	EXCEPTION_HANDLER;
	return stat;
}

static SYSTEM_STATUS AVCU_HTTP_DestroySession(AVCU_HTTP_CONTEXT  *p_context)
{
	SYSTEM_STATUS 		stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS 		tmp_stat = AVCU_API_STATUS_OK;
	DIAG_DECLARE_FUNCTION("AVCU_HTTP_DestroySession");

      	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_context != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_context pointer has been arrived, stat=%#x", stat));

	if(p_context->context_mode == AVCU_HTTP_CONTEXT_MODE_STREAMING)
	{
		tmp_stat = AVCU_COMMON_DestroySem(&p_context->shared_data_sem);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy shared data semaphore, stat=%#x", tmp_stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}

		tmp_stat = AVCU_COMMON_DestroySem(&p_context->block_avcu_sem);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy AVCU semaphore, stat=%#x", tmp_stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}

		tmp_stat = AVCU_COMMON_DestroySem(&p_context->block_http_sem);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy HTTP semaphore, stat=%#x", tmp_stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}

		tmp_stat = avcu_http_deallocate_http_queue(p_context);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("no avail http queue for handle=%#x, stat=%#x", p_context->self_handle, stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}
	}
	else
	{
		tmp_stat = AVCU_COMMON_DestroySem(&p_context->block_avcu_sem);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy AVCU semaphore, stat=%#x", tmp_stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}
	}

	HTTP_API_SessionDestroy(p_context->p_http_handle);

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}


/* This feature is defined to avoid infinite read operation on playbacks in network failure scenario's */
#ifdef AVCU_STOP_DOWNLOAD
void  AVCU_HTTP_Stop_Download()
{
	DIAG_DECLARE_FUNCTION("AVCU_HTTP_Stop_Download");
	
	if(g_context != NULL)
	{
		HTTP_API_ASYNC_CancelDownload(g_context->p_http_lib_queue_handle,
											 g_context->p_http_handle);
	}
}
#endif

static SYSTEM_STATUS AVCU_HTTP_ConnectToServer(AVCU_HTTP_CONTEXT *p_context, uint32_t connect_requests)
{
	SYSTEM_STATUS				stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS				opt_stat = AVCU_API_STATUS_OK;
	double						size_http = 0.0;
	char						*httpUserAgent	= NULL;
#ifdef IP_SECURE_SOCKETS
	char						*ssl_cainfo  = NULL;
	char						*ssl_cipher_list  = NULL;
#endif

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_ConnectToServer");


	HTTP_API_Reset(p_context->p_http_handle);

	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_URL, p_context->p_url);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_URL for url<%s>, stat=%#x", p_context->p_url, stat));

	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_FAILONERROR, 1);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_FAILONERROR for url<%s>, stat=%#x", p_context->p_url, stat));

#ifdef IP_SECURE_SOCKETS
	/* If it is HTTPS, set SSL */
	if ( (IS_STR_EQ(p_context->p_url, HTTPS_PREFIX_LOWER_CASE)) ||
		 (IS_STR_EQ(p_context->p_url, HTTPS_PREFIX_UPPER_CASE)))
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSV1);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_SSLVERSION for url<%s>, stat=%#x", p_context->p_url, stat));

		stat = AVCU_CONFIG_GetSSLCaInfo(&ssl_cainfo);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get ssl_cainfo, stat=%#x", stat));

		if(ssl_cainfo != NULL)
		{
                    stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_CAPATH, ssl_cainfo);
                    STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_CAPATH for url<%s>, stat=%#x", p_context->p_url, stat));
		}

		stat = AVCU_CONFIG_GetSSLCipherList(&ssl_cipher_list);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get ssl_cipher_list, stat=%#x", stat));

		if(ssl_cipher_list != NULL)
		{
			stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list);
			STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_SSL_CIPHER_LIST for url<%s>, stat=%#x", p_context->p_url, stat));
		}

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_SSL_VERIFYHOST, 0);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_SSL_VERIFYHOST url<%s>, stat=%#x", p_context->p_url, stat));

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_SSL_VERIFYPEER, 0);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_SSL_VERIFYPEER for url<%s>, stat=%#x", p_context->p_url, stat));

	}
#endif
	stat = AVCU_CONFIG_GetHTTPUserAgent(&httpUserAgent);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get http user agent, stat=%#x", stat));

	if(httpUserAgent != NULL)
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_USERAGENT, httpUserAgent);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_USERAGENT for url<%s>, stat=%#x", p_context->p_url, stat));

	}
	/*
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_PROXY, g_Proxy);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_PROXY for url<%s>, stat=%#x", url, stat));
	*/


	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_FOLLOWLOCATION, 1);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_FOLLOWLOCATION for url<%s>, stat=%#x", p_context->p_url, stat));

	if(connect_requests & AVCU_HTTP_CONNECT_REQUEST_RANGE)
	{
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_WRITEHEADER, p_context->self_handle);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_WRITEHEADER for url<%s>, stat=%#x", p_context->p_url, stat));

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_HEADERFUNCTION, AVCU_HTTP_HeadersClbk);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_HEADERFUNCTION for url<%s>, stat=%#x", p_context->p_url, stat));

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_RANGE, "0-");
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_RANGE for url<%s>, stat=%#x", p_context->p_url, stat));
	}

	/* for connecting the url, set appropriate timeout */
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_CONNECTTIMEOUT, AVCU_HTTP_CONNECT_TIMEOUT);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_CONNECTTIMEOUT for url<%s>, stat=%#x", p_context->p_url, stat));

	/*
	  Aquiring file size from http.
	  NOTE - file size is used for supporting AVSEEK_SIZE and SEEK_END.
	  These options are not mandatory, for ffmpeg de-multiplexing.
	  Therefor don't return an error if acquiring file size failed
	*/
	if(connect_requests & AVCU_HTTP_CONNECT_REQUEST_HEAD)
	{
		opt_stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_NOBODY, 1);
		STAT_CHECK_REPORT_WRN(opt_stat, ("failed to set opt HTTP_API_OPT_NOBODY statt=%#x, file size is not mandatory for playback, continuing...", opt_stat));
	}

	if(SYSTEM_STATUS_IS_OK(stat) && (connect_requests & AVCU_HTTP_CONNECT_REQUEST_HEAD))
	{
		/* failure here casue function failure, since this perform activating previous op. (url address etc...) */
		opt_stat = HTTP_API_Perform(p_context->p_http_handle);
		STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(opt_stat, opt_stat, AVCU_API_STATUS_IO_ERROR, ("failed to perform http op, stat=%#x", opt_stat));
	}

	if(		(SYSTEM_STATUS_IS_OK(stat))
		&&	(connect_requests & AVCU_HTTP_CONNECT_REQUEST_HEAD))
	{
		opt_stat = HTTP_API_GetInfo(p_context->p_http_handle, HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD, &size_http);
		STAT_CHECK_REPORT_WRN(opt_stat, ("failed to get info HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD statt=%#x, file size is not mandatory for playback, continuing...", opt_stat));

		if(SYSTEM_STATUS_IS_OK(opt_stat))
		{
			p_context->file_size = (xint64_t)size_http;
		}
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

SYSTEM_STATUS AVCU_HTTP_GetServerCaps(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps)
{

	AVCU_HTTP_CONTEXT  *p_context = NULL;
	SYSTEM_STATUS		stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_GetServerCaps");
	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((p_server_caps != NULL), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("NULL p_server_caps pointer has been arrived, stat=%#x", stat));

	stat = retrieve_context_from_handle(handle, &p_context);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

	(*p_server_caps) = p_context->server_caps;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}


/**  @brief Read data from url socket.
 *		This function is registered to the ffmpeg ByteIOContext
 *  @param[in] opaque		context handle to read from.
 *  @param[in] buf			buffer to store data read.
 *  @param[in] buf_size		buffer size/amount of data requested to read.
 *  @retval amount of data read.
 */
static int AVCU_HTTP_Read(void *opaque, uint8_t *buf, int buf_size)
{
	char range_string[MAX_RANGE_STR_SIZE];
	xint64_t x64_buf_size = i64zero;
	uint32_t bytes_written = 0U;
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS opt_stat = AVCU_API_STATUS_OK;
	uint32_t	res_code = 0U;

#ifdef ANALYZE_TIMING
	double	start, end;

	start = GetTimeInMilli();
#endif

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_Read");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

	if(p_context->file_size != i64minus_one)
	{
		/* we have valid file size, sanity check for EOF */
		if(xint64_t_cmp(&p_context->current_offset_in_file, &p_context->file_size) >= 0)
		{
			/* EOF reached */
			DIAG_LOG_WARN(gAvcuSegmentId, ("Current offset[%lld] >= EOF[%lld]",
						  p_context->current_offset_in_file,
						  p_context->file_size));

			bytes_written = 0U;
			GOTO_EXEPTION_HANDLER;
		}
	}

	x64_buf_size = i32_to_xint64_t(0, (uint32_t)buf_size);
	p_context->buffer_size = (uint32_t)buf_size;
	p_context->buffer_write_ptr = (p_context->base_ptr = buf);
	p_context->read_request_range.start = p_context->current_offset_in_file;
	p_context->read_request_range.end = xint64_t_add(&p_context->current_offset_in_file, &x64_buf_size);

	/* In case we have the file size, ensure that range.end will no be set beyond EOF */
	if(		(p_context->file_size != i64minus_one)
		&&	(xint64_t_cmp(&p_context->file_size,  &p_context->read_request_range.end) < 0))
	{
		DIAG_LOG_WARN(gAvcuSegmentId, ("handle=%#x, range.end[%d, %d] beyond EOF, reset end range to file size[%d, %d]",
			p_context->self_handle, xint64_t_high(&p_context->read_request_range.end), xint64_t_low(&p_context->read_request_range.end),
			xint64_t_high(&p_context->file_size), xint64_t_low(&p_context->file_size)));
		p_context->read_request_range.end = p_context->file_size;
	}

	memset(range_string, 0, MAX_RANGE_STR_SIZE);
	stat = generate_range_string(range_string, &p_context->read_request_range.start, &p_context->read_request_range.end);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to generate range string, handle=%#x, stat=%#x", opaque, stat));

#ifndef ANALYZE_TIMING
	DIAG_LOG_INFO(gAvcuSegmentId, ("Request to Download range : '%s' (%d bytes)",
	   range_string,
	   buf_size));
#endif


	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_RANGE, range_string);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_RANGE, stat=%#x", stat));


	/* set buffer parameters to the http, in order to optimize reading */
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_DOWNLOAD_BUFFER, p_context->base_ptr);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFER, stat=%#x", stat));
	stat = HTTP_API_Setopt(p_context->p_http_handle,  HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, p_context->buffer_size);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, stat=%#x", stat));

	stat = HTTP_API_Perform(p_context->p_http_handle);
	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		/* NOTE - DON'T abort on error, handle it by retries */
		STAT_CHECK_REPORT_ERR(stat, ("failed to perform http op, stat=%#x, recovering...", stat));

		stat = AVCU_HTTP_HandleError(p_context, range_string);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to handle error, stat=%#x", stat));
		if(p_context->download_halt_requested == AVCU_BOOL_TRUE)
		{
			/* in case halt as been requested, exit with 0 bytes read,
			   without returnning an error since connection will be destroyed on the next step */
			bytes_written = 0U;
			stat = AVCU_API_STATUS_OK;

			if(g_error_notify_func != NULL)
			{
				/* raise non-direct error notificatoin to the client for halting*/
				g_error_notify_func(p_context->master_hdl, AVCU_API_STATUS_OPERATION_HALTED, AVCU_BOOL_FALSE);
			}

			RAISE_ABORT;
		}
	}

	bytes_written = /*lint --e(946)*/ (uint8_t *)p_context->buffer_write_ptr - buf; /* pointers subtracting is safe */

#ifndef ANALYZE_TIMING
	DIAG_LOG_INFO(gAvcuSegmentId, ("Downloaded range : got %d bytes stat : %x",
		bytes_written,
		stat));
#endif

	if(bytes_written < (range_size(&p_context->read_request_range) - 1U))
	{
		/* arrived data is less then requested, check if EOF reached */
		opt_stat = HTTP_API_GetInfo(p_context->p_http_handle, HTTP_API_INFO_RESPONSE_CODE, &res_code);
		STAT_CHECK_REPORT_WRN(opt_stat, ("failed to get info HTTP_API_INFO_RESPONSE_CODE statt=%#x, not mandatory for playback, continuing...", opt_stat));

		DIAG_LOG_WARN(gAvcuSegmentId, ("Requested range arrived partially : <%s, size=%d>, arrived=%d, http_response_code=%d",
					  range_string,
					  range_size(&p_context->read_request_range) - 1U,
					  bytes_written,
					  res_code));

		if(SYSTEM_STATUS_IS_OK(opt_stat) && (res_code == 416U) )
		{
			bytes_written = 0U;
		}
	}


#ifdef ANALYZE_TIMING
	end = GetTimeInMilli();
	read_time_accumulator += (double)(end - start);
#endif


	EXCEPTION_HANDLER;
	/* halt flag will be reset before api layer will return to the client */

	return (int)bytes_written;
}


/**  @brief Seek the position in the file presented by the socket.
 *		This function is registered to the ffmpeg ByteIOContext
 *		When this function called, the position will be stored and
 *		will be used on the next read.
 *  @param[in] opaque	context handle to read from.
 *  @param[in] offset	requeste offset in the file presented by the socket.
 *  @param[in] whence	relative value of the offset.
 *  @retval position seeked to on success, -1 on failure.
 */
static int64_t AVCU_HTTP_Seek(void *opaque, int64_t offset, int whence)
{
	xint64_t 				desired_offset = i64zero;
	xint64_t				xint64_offset = i64zero;
	AVCU_HTTP_CONTEXT	   *p_context = NULL;
	SYSTEM_STATUS			stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_Seek");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

	xint64_offset = AVCU_COMMON_INT64_TO_XINT64(offset);

	switch(whence)
	{
		case SEEK_SET:
			p_context->current_offset_in_file = xint64_offset;
			desired_offset = p_context->current_offset_in_file;
			DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
			break;

		case SEEK_CUR:
			p_context->current_offset_in_file = xint64_t_add(&p_context->current_offset_in_file, &xint64_offset);
			desired_offset = p_context->current_offset_in_file;
			DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
			break;

		case SEEK_END:
			if(p_context->file_size == i64minus_one)
			{
				/* invalid file size,  SEEK_END isn't supported */
				DIAG_LOG_WARN(gAvcuSegmentId, ("SEEK_END not supported for current http server"));
				desired_offset = i64minus_one;
			}
			else
			{
				if(xint64_t_cmp(&p_context->file_size,  &xint64_offset) < 0)
				{
					DIAG_LOG_WARN(gAvcuSegmentId, ("handle=%#x, offset[%d, %d]cross BOF, set offset to BOF", p_context->self_handle, xint64_t_high((xint64_t*)&offset), xint64_t_low((xint64_t*)&offset)));
					p_context->current_offset_in_file = i64zero;
				}
				else
				{
					p_context->current_offset_in_file = xint64_t_sub(&p_context->file_size, &xint64_offset);
					desired_offset = p_context->current_offset_in_file;
					DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to %lld bytes", p_context->self_handle, p_context->current_offset_in_file));
				}
			}

			break;

		case AVSEEK_SIZE:
			if(p_context->file_size == i64minus_one)
			{
				/* invalid file size,  AVSEEK_SIZE isn't supported */
				DIAG_LOG_WARN(gAvcuSegmentId, ("AVSEEK_SIZE not supported for current http server"));
				desired_offset = i64minus_one;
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

	return AVCU_COMMON_XINT64_TO_INT64(desired_offset);

}

/**  @brief Write callback for headers arrived from http.
 *		This function is registered to http stack. It will be called
 * 		when Headers has been read from the http server.
 *  @param[in] ptr		pointer holds arrived data.
 *  @param[in] size	number of nmemb elemnts in ptr.
 *  @param[in] nmemb	size of single nmemb.
 *  @param[in] stream	http context ( - registered to http stack using HTTP_API_OPT_WRITEHEADER).
 *  @retval amount of data writen from ptr.
 */
static size_t AVCU_HTTP_HeadersClbk(const char *ptr, size_t size, size_t nitems, void *stream)
{
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_HeadersClbk");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)stream, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", stream, stat));

	DIAG_LOG_INFO(gAvcuSegmentId, ("HTTP Header arrived - %s", ptr));

	/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strstr has no side-effects. */
	if(		(p_context->range_supported_indicator_arrived == AVCU_BOOL_FALSE)
		&&	(	(NULL != AVCU_COMMON_strcasestr(ptr, content_range_prefix))
			 ||	(NULL != AVCU_COMMON_strcasestr(ptr, accept_range_byte_string))))
		/*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
	{
		/* sign that server support range request */
		p_context->range_supported_indicator_arrived = AVCU_BOOL_TRUE;
		DIAG_LOG_INFO(gAvcuSegmentId, ("range_supported_indicator_arrived is set to true"));

	}

	EXCEPTION_HANDLER;
	return (size * nitems);
}

/**  @brief Write callback for data arrived from http.
 *		This function is registered to http stack. It will be called
 * 		After setting reqested range and call the perform API.
 *		NOTE : It may be called several times till all data requested arrived.
 *  @param[in] ptr		pointer holds arrived data.
 *  @param[in] size	number of nmemb elemnts in ptr.
 *  @param[in] nmemb	size of single nmemb.
 *  @param[in] stream	http context ( - registered to http stack using HTTP_API_OPT_WRITEDATA).
 *  @retval amount of data writen from ptr.
 */
static size_t AVCU_HTTP_WriteDataClbk(const void *ptr, size_t size, size_t nmemb, void *stream)
{

	uint32_t bytes_to_write = 0U;
	uint32_t bytes_written = 0U;
	xint64_t bytes_written64 = i64zero;
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_WriteDataClbk");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)stream, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", stream, stat));

	bytes_to_write = size * nmemb;

#ifdef EXTENDED_DEBUG
	DIAG_LOG_INFO(gAvcuSegmentId, ("data arrived: requested[%d] bytes, arrived so far[%d], got[%d] bytes",
		range_size(&p_context->read_request_range),
		WRITTEN_BYTES_SO_FAR(p_context),
		bytes_to_write));
#endif

	if (range_size(&p_context->read_request_range) < (WRITTEN_BYTES_SO_FAR(p_context) + bytes_to_write))
	{
		DIAG_LOG_ERROR(gAvcuSegmentId, ("Arrived data[%d] + arrived so far[%d] exceeds requested range[%d], ignore additional data[%d]",
		bytes_to_write,
		WRITTEN_BYTES_SO_FAR(p_context),
		range_size(&p_context->read_request_range),
		(WRITTEN_BYTES_SO_FAR(p_context) + bytes_to_write) - range_size(&p_context->read_request_range)));

		bytes_to_write = (range_size(&p_context->read_request_range) - WRITTEN_BYTES_SO_FAR(p_context));
	}

	bytes_written = bytes_to_write;

	bytes_written64 = i32_to_xint64_t(0, bytes_written);
	p_context->current_offset_in_file = xint64_t_add(&(p_context->current_offset_in_file), &bytes_written64);

	/* No need to copy the content to the buffer,
	  since we are giving the buffer to the http component
	  and when the data callback is called data has been already written in the buffer
	  memcpy(p_context->buffer_write_ptr, ptr, bytes_to_write); */
	p_context->buffer_write_ptr += bytes_to_write;


	EXCEPTION_HANDLER;

	return (size_t) bytes_written;
}

/**  @brief handle http error of HTTP.
 *		This function handles HTTP error, and tries to recover the http connection
 *  @param[in] p_context		pointer to the relevant avcu http context.
 *  @param[in] p_range_string 	pointer to the requested range.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_HTTP_HandleError(AVCU_HTTP_CONTEXT *p_context, char *p_range_string)
{
	xint64_t		last_pos = i64zero;
	xint64_t		bytes_written64 = i64zero;
	SYSTEM_STATUS	stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_HandleError");

	/* notify func may be called once, per timeout occurance, so it is out of retries loop */
	if(g_error_notify_func != NULL)
	{
		/* raise direct error notificatoin to the client */
		g_error_notify_func(p_context->master_hdl, AVCU_API_STATUS_IO_ERROR, AVCU_BOOL_TRUE);
	}

	do
	{
		/* wait for a while before next retry */
		stat = AVCU_HTTP_BLOCK_AVCU(p_context, AVCU_HTTP_ASYNC_RETRY_DOWNLOAD_TIMEOUT);
		COND_CHECK_ABORT_REPORT_ERR(((stat == AVCU_API_STATUS_OK) || (stat == AVCU_API_STATUS_OS_TIMEOUT)), ("failed to block AVCU sem, stat=%#x", stat));

		/*
		  Save current offset.
		  Current offset will be used for re-setting the range from last position
		  Note :	When calculating last position, we are taking care the data that didn't returned to the client,
				thus we are subtracting bytes written so far from last position.
		*/
		bytes_written64 = i32_to_xint64_t(0, WRITTEN_BYTES_SO_FAR(p_context));
		if(xint64_t_cmp(&p_context->current_offset_in_file,  &bytes_written64) < 0)
		{
			/* We are not expecting to get here, but validate that last_pos will not be negative */
			DIAG_LOG_WARN(gAvcuSegmentId, ("handle=%#x, last_pos[%d, %d] smaller then byte written[%d, %d]",
						  p_context->self_handle, xint64_t_high((xint64_t*)&p_context->current_offset_in_file), xint64_t_low((xint64_t*)&p_context->current_offset_in_file),
						  xint64_t_high((xint64_t*)&bytes_written64), xint64_t_low((xint64_t*)&bytes_written64)));
			last_pos = i64zero;
		}
		else
		{
			last_pos = xint64_t_sub(&p_context->current_offset_in_file, &bytes_written64);
		}

		/* re-set current offset to last position */
		p_context->current_offset_in_file = last_pos;
		p_context->buffer_write_ptr = p_context->base_ptr;

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_RANGE, p_range_string);
		STAT_CHECK_REPORT_ERR(stat, ("failed to set opt HTTP_API_OPT_RANGE, stat=%#x", stat));
		if(!SYSTEM_STATUS_IS_OK(stat))
		{
			continue;
		}

		stat = HTTP_API_Perform(p_context->p_http_handle);
		STAT_CHECK_REPORT_ERR(stat, ("failed to perform http op, stat=%#x", stat));
		if(!SYSTEM_STATUS_IS_OK(stat))
		{
			continue;
		}
		else
		{
			/* read  has been succeeded - exit retry loop and return */
			break;
		}
	}while(p_context->download_halt_requested == AVCU_BOOL_FALSE);

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}


/**  @brief Read data from url socket.
 *		This function is registered to the ffmpeg ByteIOContext
 *  @param[in] opaque		context handle to read from.
 *  @param[in] buf			buffer to store data read.
 *  @param[in] buf_size		buffer size/amount of data requested to read.
 *  @retval amount of data read.
 */
static int AVCU_HTTP_ReadAsync(void *opaque, uint8_t *buf, int buf_size)
{
	uint32_t bytes_written = 0U;
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

#ifdef ANALYZE_TIMING
	double	start, end;

	start = GetTimeInMilli();
#endif

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_ReadAsync");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

	if((p_context->download_interrupted_by_error == AVCU_BOOL_TRUE) || (p_context->download_canceled == AVCU_BOOL_TRUE))
	{
		stat = AVCU_API_STATUS_IO_ERROR;
		STAT_CHECK_ABORT_REPORT_ERR(stat,
									("download interrupted by an error, Current offset[%lld], EOF[%lld], stat=%#x",
									p_context->current_offset_in_file,
				  					p_context->file_size,
				  					stat));
	}
	else if(	(p_context->download_completed == AVCU_BOOL_TRUE)
			/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as xint64_t_cmp has no side-effects. */
			||	(	(p_context->file_size != i64minus_one) /* we have valid file size, sanity check for EOF */
				 &&	(xint64_t_cmp(&p_context->current_offset_in_file, &p_context->file_size) >= 0))) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
	{
		/* EOF reached */
		DIAG_LOG_WARN(gAvcuSegmentId, ("download_completed[%d], Current offset[%lld] >= EOF[%lld]",
				  p_context->download_completed,
				  p_context->current_offset_in_file,
				  p_context->file_size));

		bytes_written = 0U;
		GOTO_EXEPTION_HANDLER;
 	}
	else
	{
		/* Keep Misra happy */
	}

	p_context->base_ptr = buf;
	p_context->buffer_size = (uint32_t)buf_size;
	p_context->buffer_write_ptr = p_context->base_ptr;
	p_context->bytes_written_so_far = 0U;

	/* set buffer parameters to the http, in order to optimize reading */
	stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_DOWNLOAD_BUFFER, p_context->base_ptr);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFER, stat=%#x", stat));
	stat = HTTP_API_Setopt(p_context->p_http_handle,  HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, p_context->buffer_size);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, stat=%#x", stat));

	if(p_context->download_started == AVCU_BOOL_FALSE)
	{
		stat = avcu_http_async_start_download(p_context);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to start download, stat=%#x", stat));
	}
	else
	{
		stat = AVCU_HTTP_UNBLOCK_HTTP(p_context);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to unblock HTTP sem, stat=%#x", stat));
	}

	stat = AVCU_HTTP_BLOCK_AVCU(p_context, p_context->read_timeout);
	if(stat == AVCU_API_STATUS_OS_TIMEOUT)
	{
		if(p_context->download_canceled != AVCU_BOOL_TRUE)
		{
			stat = AVCU_HTTP_HandleTimeoutAsync(p_context);
			STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to handle timeout, stat=%#x", stat));
		}
		else
		{
			stat = AVCU_API_STATUS_IO_ERROR;
			STAT_CHECK_ABORT_REPORT_ERR(stat,
									("download cancelled , Current offset[%lld], EOF[%lld], stat=%#x",
									p_context->current_offset_in_file,
				  					p_context->file_size,
				  					stat));
		}
	}
	else
	{
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to block AVCU sem, stat=%#x", stat));
	}

	if(p_context->download_halt_requested == AVCU_BOOL_TRUE)
	{
		/* in case halt as been requested, exit with 0 bytes read,
		   without returnning an error since connection will be destroyed on the next step */
		bytes_written = 0U;
		stat = AVCU_API_STATUS_OK;

		if(g_error_notify_func != NULL)
		{
			/* raise non-direct error notificatoin to the client for halting*/
			g_error_notify_func(p_context->master_hdl, AVCU_API_STATUS_OPERATION_HALTED, AVCU_BOOL_FALSE);
		}

		/* operation has been halted, reset halt flag */
		p_context->download_halt_requested = AVCU_BOOL_FALSE;

		/* stop download since it has been halted */
		stat = avcu_http_async_stop_download(p_context, AVCU_BOOL_TRUE);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->p_http_handle, stat));
		RAISE_ABORT;
	}

	bytes_written = p_context->bytes_written_so_far;


#ifdef ANALYZE_TIMING
	end = GetTimeInMilli();
	read_time_accumulator += (double)(end - start);
#endif


	EXCEPTION_HANDLER;
	/* operation has been ended, reset halt flag */
	p_context->download_halt_requested = AVCU_BOOL_FALSE;

	if(stat == AVCU_API_STATUS_IO_ERROR)
	{
		/* in case of error, return io error to the caller (ffmpeg) */
		/*lint -e960 */ /*lint -e570 */
		/* singed unsigned mismatch is safe here, we are returning the appropriate error code to ffmpeg framework */
		bytes_written = FFMPEG_AVERROR_IO;
		/*lint +e960 */ /*lint +e570 */
	}
	return (int)bytes_written;
}


/**  @brief Seek the position in the file presented by the socket.
 *		This function is registered to the ffmpeg ByteIOContext
 *		When this function called, the position will be stored and
 *		will be used on the next read.
 *  @param[in] opaque	context handle to read from.
 *  @param[in] offset	requeste offset in the file presented by the socket.
 *  @param[in] whence	relative value of the offset.
 *  @retval position seeked to on success, -1 on failure.
 */
static int64_t AVCU_HTTP_SeekAsync(void *opaque, int64_t offset, int whence)
{
	xint64_t				xint64_offset = i64zero;
	xint64_t 				desired_offset = i64zero;
	AVCU_HTTP_CONTEXT	   *p_context = NULL;
	AVCU_BOOL				b_query_only = AVCU_BOOL_FALSE;
	AVCU_BOOL				b_stop_download_required = AVCU_BOOL_FALSE;
	SYSTEM_STATUS 			stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_SeekAsync");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)opaque, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", opaque, stat));

	xint64_offset = AVCU_COMMON_INT64_TO_XINT64(offset);

    if(whence == AVSEEK_SIZE)
    {
        b_query_only = AVCU_BOOL_TRUE;
        /*AVSEEK_SIZE is only for asking the file length so do nothing in this case*/
    }
    else
    {
        if(DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps))
        {
            b_stop_download_required = AVCU_BOOL_TRUE;
        }
        else
        {
#if LIBAVFORMAT_VERSION_MAJOR >= 58
//TODO AVFormatContext deosnot have streaming_offset member in ffmpeg-4.2.2
#else

            /* seek has been requested for streaming mode, validate it is to the sync point */
            if( (whence == SEEK_SET) &&
                (   (offset == 0)   ||
                    (   (p_context->p_avformat_context != NULL) &&
                        (offset == p_context->p_avformat_context->streaming_offset))))
            {
                /* this is the seek back to sync point */
                b_stop_download_required = AVCU_BOOL_TRUE;
                DIAG_LOG_INFO(gAvcuSegmentId, ("Seek has been requested for streaming offset / BOF, stay in single GET mode. offset[%lld]", offset));
            }
            else
            {
                desired_offset = -1;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Seek to offset[%lld] has been requested in streaming mode - return an error", offset));
                RAISE_ABORT;
            }
#endif
        }
    }

	switch(whence)
	{
		case SEEK_SET:
			desired_offset = xint64_offset;
			DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to offset[%d, %d] in bytes", p_context->self_handle, xint64_t_high(&desired_offset), xint64_t_low(&desired_offset)));
			break;

		case SEEK_CUR:
			desired_offset = xint64_t_add(&p_context->current_offset_in_file, &xint64_offset);
			DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to offset[%d, %d] in bytes", p_context->self_handle, xint64_t_high(&desired_offset), xint64_t_low(&desired_offset)));
			break;

		case SEEK_END:
			if(p_context->file_size == i64minus_one)
			{
				/* invalid file size,  SEEK_END isn't supported, don't stop download */
				desired_offset = i64minus_one;
				b_stop_download_required = AVCU_BOOL_FALSE;
				DIAG_LOG_WARN(gAvcuSegmentId, ("SEEK_END not supported for current http server"));
			}
			else
			{
				if(xint64_t_cmp(&p_context->file_size,  &xint64_offset) < 0)
				{
					DIAG_LOG_WARN(gAvcuSegmentId, ("handle=%#x, offset[%d, %d]cross BOF, set offset to BOF", p_context->self_handle, xint64_t_high(&xint64_offset), xint64_t_low(&xint64_offset)));
					desired_offset = i64zero;
				}
				else
				{

					desired_offset = xint64_t_sub(&p_context->file_size, &xint64_offset);
					DIAG_LOG_INFO(gAvcuSegmentId, ("handle=%#x, Seek to offset[%d, %d] in bytes", p_context->self_handle, xint64_t_high(&desired_offset), xint64_t_low(&desired_offset)));
				}
			}

			break;

		case AVSEEK_SIZE:
			if(p_context->file_size == i64minus_one)
			{
				/* invalid file size,  AVSEEK_SIZE isn't supported */
				desired_offset = i64minus_one;
				DIAG_LOG_WARN(gAvcuSegmentId, ("AVSEEK_SIZE not supported for current http server"));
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

	if(b_stop_download_required == AVCU_BOOL_TRUE)
	{
		stat = avcu_http_async_stop_download(p_context, AVCU_BOOL_FALSE);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->p_http_handle, stat));
	}

	/* update flags and position if needed -
	   In case download is completed, it is illegal to call HTTP stop API.
	   Thus if we will resset "download_completed" flag before calling the stop function
	   It may lead to a case where we are stopping the download after it has been completed.
	   Thus this flag is updated AFTER stop has been performed. */
	p_context->download_completed = AVCU_BOOL_FALSE;
	if((desired_offset != i64minus_one) && (b_query_only == AVCU_BOOL_FALSE))
	{
		p_context->current_offset_in_file = desired_offset;
	}

	EXCEPTION_HANDLER;

	return AVCU_COMMON_XINT64_TO_INT64(desired_offset);

}


/**  @brief Write callback for data arrived from http.
 *		This function is registered to http stack. It will be called
 * 		After setting reqested range and call the perform API.
 *		NOTE : It may be called several times till all data requested arrived.
 *  @param[in] ptr		pointer holds arrived data.
 *  @param[in] size	number of nmemb elemnts in ptr.
 *  @param[in] nmemb	size of single nmemb.
 *  @param[in] stream	http context ( - registered to http stack using HTTP_API_OPT_WRITEDATA).
 *  @retval amount of data writen from ptr.
 */
static size_t AVCU_HTTP_WriteDataClbkAsync(const void *ptr, size_t size, size_t nmemb, void *stream)
{
	int64_t position_in_file = 0;
	uint32_t slice_size = 0U;
	uint32_t bytes_to_write = 0U;
	uint32_t bytes_written = 0U;
	uint32_t ignored_bytes = 0U;
	xint64_t bytes_written64 = i64zero;
	/*uint8_t *source_ptr = (uint8_t *)ptr;*/
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_WriteDataClbkAsync");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)stream, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", stream, stat));

	bytes_to_write = size * nmemb;

#ifdef EXTENDED_DEBUG
	DIAG_LOG_INFO(gAvcuSegmentId, ("data arrived: requested[%d] bytes, arrived so far[%d], got[%d] bytes",
		range_size(&p_context->read_request_range),
		WRITTEN_BYTES_SO_FAR(p_context),
		bytes_to_write));
#endif

    {

#if LIBAVFORMAT_VERSION_MAJOR >= 58
//TODO AVFormatContext does not have streaming_offset member in 4.2.2 version
#else

        if( (p_context->p_avformat_context != NULL) &&
            (p_context->p_avformat_context->streaming_offset != -1))
        {
            position_in_file = AVCU_COMMON_XINT64_TO_INT64(p_context->current_offset_in_file);
            if((position_in_file + /*lint -e(923) */(int64_t)bytes_to_write)/* Cast is safe */ <= p_context->p_avformat_context->streaming_offset)
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("ignoring %d bytes due to stream offset=%lld", ignored_bytes, p_context->p_avformat_context->streaming_offset));

				/* update offset in file */
				bytes_written64 = i32_to_xint64_t(0, bytes_to_write);
				p_context->current_offset_in_file = xint64_t_add(&(p_context->current_offset_in_file), &bytes_written64);

				bytes_written = bytes_to_write;
				RAISE_ABORT;
			}
			else
			{
				COND_CHECK_REPORT_ERR((p_context->p_avformat_context->streaming_offset >= position_in_file),
									  ("streaming offset[%lld] < position in file[%lld]!!!", p_context->p_avformat_context->streaming_offset, position_in_file));
				/*lint -esym(960,10.1) Suppressing Misra warning 10.1 */
				/* ignored_bytes calculation is based on ffmpeg streaming_offset variable. and it may be a small number */
				ignored_bytes = (p_context->p_avformat_context->streaming_offset - position_in_file); /*lint +esym(960,10.1) Re-enabling Misra warning 10.1. */
				/*source_ptr += ignored_bytes;*/
				bytes_written += ignored_bytes;
				bytes_to_write -= ignored_bytes;

				DIAG_LOG_WARN(gAvcuSegmentId, ("ignoring %d bytes due to stream offset=%lld", ignored_bytes, p_context->p_avformat_context->streaming_offset));

				/* update offset in file */
				bytes_written64 = i32_to_xint64_t(0, ignored_bytes);
				p_context->current_offset_in_file = xint64_t_add(&(p_context->current_offset_in_file), &bytes_written64);
			}

            p_context->p_avformat_context->streaming_offset = -1;

        }
#endif

		do
		{
			slice_size = min(BUFFER_FREE_SPACE(p_context), bytes_to_write);
			/*lint -e946*/
			/* pointers substruction is safe */
			COND_CHECK_REPORT_ERR(((p_context->buffer_write_ptr + slice_size) <= (p_context->base_ptr + p_context->buffer_size)),
					  			  ("(buffer_write_ptr + slice_size)[%#x] < (base_ptr + buffer_size)[%#x]!!!",
					  			  p_context->buffer_write_ptr + slice_size, p_context->base_ptr + p_context->buffer_size));
			/*lint +e946*/
			/* No need to copy the content to the buffer,
			    since we are giving the buffer to the http component
			    and when the data callback is called data has been already written in the buffer
			memcpy(p_context->buffer_write_ptr, source_ptr, slice_size);*/

			/*source_ptr += slice_size;*/
			bytes_written += slice_size;
			bytes_to_write -= slice_size;
			p_context->buffer_write_ptr += slice_size;
			p_context->bytes_written_so_far += slice_size;

			/* update offset in file */
			bytes_written64 = i32_to_xint64_t(0, slice_size);
			p_context->current_offset_in_file = xint64_t_add(&(p_context->current_offset_in_file), &bytes_written64);

			if(NO_SPACE_IN_BUFFER(p_context))
			{
				/*	1. Unblock avcu for processing the data
					2. Wait till buffer will be consumed - before copying the next slice */
				p_context->write_data_clbk_inprogress = AVCU_BOOL_TRUE;
#ifndef ANALYZE_TIMING
				DIAG_LOG_INFO(gAvcuSegmentId, ("Downloaded range con[%#x]: got %d bytes, new_pos[%d, %lu]",
												p_context->self_handle,
												p_context->bytes_written_so_far,
												xint64_t_high(&p_context->current_offset_in_file),
												xint64_t_low(&p_context->current_offset_in_file)));
#endif
				stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
				STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to unblock AVCU sem, stat=%#x", stat));

				stat = AVCU_HTTP_BLOCK_HTTP(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID);
				STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to block HTTP sem, stat=%#x", stat));

				p_context->write_data_clbk_inprogress = AVCU_BOOL_FALSE;
				if(p_context->download_cancellation_inprogress == AVCU_BOOL_TRUE)
				{
					DIAG_LOG_WARN(gAvcuSegmentId, ("cancel requested, exiting loop"));
					RAISE_ABORT;
				}
			}
		}while((bytes_to_write > 0U) && (p_context->download_halt_requested == AVCU_BOOL_FALSE));
	}

	EXCEPTION_HANDLER;

	return (size_t) bytes_written;
}

/*lint -e818 */
/* http_session_handler parameter could be const,
	but the function AVCU_HTTP_EventClbkAsync must be declared
 	according to the http api, that receives this fucntion as a parameter */
static void AVCU_HTTP_EventClbkAsync(HTTP_API_Handle_t *http_session_handler,
								HTTP_API_ASYNC_Event_t event,
								SYSTEM_STATUS status,
								void *p_user_data)
{
	AVCU_HTTP_CONTEXT *p_context = NULL;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_EventClbkAsync");

	stat = retrieve_context_from_handle(/*lint -e(923) */ (AVCU_HTTP_CONTEXT_HANDLE)p_user_data, &p_context); /* Cast is safe */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", p_user_data, stat));

    stat = AVCU_COMMON_AcquireSem(&p_context->ctx_destroy_sem,AVCU_COMMON_SEM_TIMEOUT_INVALID);
    if (p_context->context_destroyed == AVCU_BOOL_TRUE)
    {
        RAISE_ABORT;
    }

	/* eliminate race condition (see start_download func) */
	stat = AVCU_COMMON_AcquireSem(&p_context->shared_data_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to block shared data sem, stat=%#x", stat));


	switch(event)
	{
		case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
			DIAG_LOG_WARN(gAvcuSegmentId, ("HTTP Download Success event received, offset[%lld], file_size[%lld]",
			  p_context->current_offset_in_file,
			  p_context->file_size));
			p_context->download_completed = AVCU_BOOL_TRUE;
			p_context->download_started = AVCU_BOOL_FALSE;
		break;

		case HTTP_API_ASYNC_EVENT_ERROR:
			DIAG_LOG_ERROR(gAvcuSegmentId, ("HTTP ERROR event received, status=%#x", status));
			p_context->download_interrupted_by_error = AVCU_BOOL_TRUE;
			p_context->download_started = AVCU_BOOL_FALSE;
		break;

		case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
			DIAG_LOG_WARN(gAvcuSegmentId, ("HTTP canceled event received, status=%#x", status));
			p_context->download_canceled = AVCU_BOOL_TRUE;
			p_context->download_started = AVCU_BOOL_FALSE;
		break;

		default:
			DIAG_LOG_ERROR(gAvcuSegmentId, ("Unhandled event received, status=%#x", status));
			p_context->download_interrupted_by_error = AVCU_BOOL_TRUE;
			p_context->download_started = AVCU_BOOL_FALSE;
		break;
	}

	stat = AVCU_COMMON_ReleaseSem(&p_context->shared_data_sem);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to unblock shared data sem, stat=%#x", stat));

	stat = AVCU_HTTP_UNBLOCK_AVCU(p_context);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to unblock AVCU sem, stat=%#x", stat));

    stat = AVCU_COMMON_ReleaseSem(&p_context->ctx_destroy_sem);


	EXCEPTION_HANDLER;
	return;
}
/*lint +e818 */

/**  @brief handle http timeout of HTTP ASYNC API.
 *		This function handles timeout and recover http connecionis
 *  @param[in] p_context	pointer to the relevant avcu http context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS AVCU_HTTP_HandleTimeoutAsync(AVCU_HTTP_CONTEXT *p_context)
{
	SYSTEM_STATUS	stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_HTTP_HandleTimeoutAsync");

	/* notify func may be called once, per timeout occurance, so it is out of retries loop */
	if(g_error_notify_func != NULL)
	{
		/* raise direct error notificatoin to the client */
		g_error_notify_func(p_context->master_hdl, AVCU_API_STATUS_IO_ERROR, AVCU_BOOL_TRUE);
	}

	do
	{
		if(p_context->download_started == AVCU_BOOL_TRUE)
		{
			stat = avcu_http_async_stop_download(p_context, AVCU_BOOL_TRUE);
			STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->p_http_handle, stat));
		}

		/* Restart download */
		p_context->buffer_write_ptr = p_context->base_ptr;
		p_context->bytes_written_so_far = 0U;

		/* set buffer parameters to the http, in order to optimize reading */
		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_DOWNLOAD_BUFFER, p_context->base_ptr);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFER, stat=%#x", stat));
		stat = HTTP_API_Setopt(p_context->p_http_handle,  HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, p_context->buffer_size);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, stat=%#x", stat));

		stat = avcu_http_async_start_download(p_context);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to start download, stat=%#x", stat));

		stat = AVCU_HTTP_BLOCK_AVCU(p_context, AVCU_HTTP_ASYNC_START_DOWNLOAD_TIMEOUT);
		if(stat == AVCU_API_STATUS_OS_TIMEOUT)
		{
			/* timeout occurs, try to restart download */
			continue;
		}
		else
		{
			if(p_context->download_interrupted_by_error == AVCU_BOOL_TRUE)
			{
				/* restart download failed, wait for a while and restart the download */
				stat = AVCU_HTTP_BLOCK_AVCU(p_context, AVCU_HTTP_ASYNC_RETRY_DOWNLOAD_TIMEOUT);
				COND_CHECK_ABORT_REPORT_ERR(((stat == AVCU_API_STATUS_OK) || (stat == AVCU_API_STATUS_OS_TIMEOUT)), ("failed to block AVCU sem, stat=%#x", stat));
				continue;
			}
			else
			{
				/* restart download succeeded and chunk arrived
				   exit retry loop and return*/
				break;
			}
		}
	}while(p_context->download_halt_requested == AVCU_BOOL_FALSE);

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}


/**  @brief  reset given context
 *   @param[in] p_context	pointer to context to reset.
 *   @retval void.
 */
static void reset_context(AVCU_HTTP_CONTEXT *p_context)
{
	memset(p_context, 0, sizeof(AVCU_HTTP_CONTEXT));
	p_context->self_handle = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;
	p_context->range_supported_indicator_arrived = AVCU_BOOL_FALSE;
	p_context->download_started = AVCU_BOOL_FALSE;
	p_context->download_canceled = AVCU_BOOL_FALSE;
	p_context->download_completed = AVCU_BOOL_FALSE;
	p_context->download_interrupted_by_error = AVCU_BOOL_FALSE;
	p_context->download_halt_requested = AVCU_BOOL_FALSE;

	p_context->master_hdl = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
}


/**  @brief  generate new context and its handle
 *  @param[out] p_handle	pointer to handle of new context created.
 *  @param[out] pp_context	pointer to new context created.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_context_handle(AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVCU_HTTP_CONTEXT **pp_context)
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
	int			empty_context_found=0;
	uint32_t	i = 0U;

	DIAG_DECLARE_FUNCTION("generate_context_handle");

	/* safe init */
	*p_handle = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;

	for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
	{
		if(g_http_context_array[i].is_in_use == AVCU_BOOL_FALSE)
		{
			empty_context_found = 1;
			break;
		}
	}

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((empty_context_found == 1), stat, AVCU_API_STATUS_NO_AVAIL_CONTEXT, ("no available context, stat=%#x", stat));

	/*lint -e661 */
	/* There is no option to access out of array bound,
	  since it is protected by empty_context_found  adn the macro above */
	g_http_context_array[i].is_in_use = AVCU_BOOL_TRUE;
	g_http_context_array[i].self_handle = g_last_used_handle;
	g_http_context_array[i].file_size = i64minus_one; /* set invalid file size */
	INCREMENT_CONTEXT_HANDLE(g_last_used_handle);

	*pp_context = &g_http_context_array[i];
	*p_handle = g_http_context_array[i].self_handle;
	/*lint +e661 */

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}


/**  @brief  Retrive context by a context handle
 *  @param[in] handle		handle of requested context.
 *  @param[out] pp_context	pointer holds found context.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS retrieve_context_from_handle (AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_HTTP_CONTEXT **pp_context)
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;
	int			context_found=0;
	uint32_t	i = 0U;

	DIAG_DECLARE_FUNCTION("retrieve_context_from_handle");

	/* safe init */
	*pp_context = NULL;

	for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
	{
		if((g_http_context_array[i].self_handle == handle) &&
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
 *  @param[in] handle		handle of context to reset.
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
 *  @param[in] p_range		pointer to range data structure.
 *  @retval uint32_t formalize size of the given range.
 */
uint32_t range_size(const HTTP_RANGE *p_range)
{
	xint64_t	res;

	res = xint64_t_sub(&p_range->end, &p_range->start);
	res = xint64_t_add(&res, &i64one);

	return xint64_t_low(&res);
}


/**  @brief  Generate http range string to be use in set opt command
		NOTE : http range string include BOTH srart byte and end byte of the range
		thus (p_range_end-1) inserting into the formalized range string
 *  @param[in] p_range_start	start position of requested range.
 *  @param[in] p_range_end		end position of requested range.
 *  @param[out] range_str		range string buffer.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
static SYSTEM_STATUS generate_range_string(char *range_str, const xint64_t *p_range_start, const xint64_t *p_range_end)
{
	uint32_t	low_start 	= 0U;
	int32_t		high_start	= 0;
	uint32_t	low_end		= 0U;
	int32_t		high_end	= 0;
	char        offset_str[MAX_DECIMAL_DIGITS_IN_64];
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	xint64_t	range_end	= xint64_t_sub(p_range_end, &i64one);	/* NOTE : http request include end byte !!!*/

	DIAG_DECLARE_FUNCTION("generate_range_string");

	low_start	= xint64_t_low(p_range_start);
	high_start	= xint64_t_high(p_range_start);
	low_end		= xint64_t_low(&range_end);
	high_end	= xint64_t_high(&range_end);

	if((high_start == 0) && (high_end == 0))
	{
		/* NO 64 bit range */
		sprintf(range_str, "%u-%u", low_start, low_end);
	}
	else
	{
		/* 64 bit range  */
		COND_CHECK_ABORT_SET_ERR_REPORT_ERR((high_start >= 0), stat, AVCU_API_STATUS_ILLEGAL_PARAMETER, ("incorrect range parameter (high_start < 0), stat=%#x", stat));
		/* negative value of end position for range is valid case, see below detailed comment */

		if(high_start > 0)
		{
			memset(offset_str, 0, MAX_DECIMAL_DIGITS_IN_64);

			convert_xint64_to_decimal_string(p_range_start, offset_str, MAX_DECIMAL_DIGITS_IN_64);
			sprintf(range_str, "%s-", offset_str);
		}
		else
		{
			sprintf(range_str, "%u-", low_start);
		}

		if(high_end > 0)
		{
			memset(offset_str, 0, MAX_DECIMAL_DIGITS_IN_64);

			convert_xint64_to_decimal_string(&range_end, offset_str, MAX_DECIMAL_DIGITS_IN_64);
			strncat(range_str, offset_str, MAX_DECIMAL_DIGITS_IN_64);
		}
		else
		{
			/*end position is negative value (peobably -1)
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
	SYSTEM_STATUS tmp_stat = AVCU_API_STATUS_OK;
	char range_string[MAX_RANGE_STR_SIZE];
	int shared_data_sem_aquired = 0;

	DIAG_DECLARE_FUNCTION("avcu_http_async_start_download");

	if(DOES_SERVER_SUPPORT_RANGE_REQUEST(p_context->server_caps))
	{
		p_context->read_request_range.start = p_context->current_offset_in_file;
		p_context->read_request_range.end = p_context->file_size;

		memset(range_string, 0, MAX_RANGE_STR_SIZE);
		stat = generate_range_string(range_string, &p_context->read_request_range.start, &p_context->read_request_range.end);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to generate range string, handle=%#x, stat=%#x", p_context->self_handle	, stat));

		stat = HTTP_API_Setopt(p_context->p_http_handle, HTTP_API_OPT_RANGE, range_string);
		STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to set opt HTTP_API_OPT_RANGE, stat=%#x", stat));
	}

	DIAG_LOG_INFO(gAvcuSegmentId, ("Calling HTTP_API_ASYNC_Perform"));

	/* eliminate race condition of download_completed flag (see event_clbk func) */
	stat = AVCU_COMMON_AcquireSem(&p_context->shared_data_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to block shared data sem, stat=%#x", stat));

	shared_data_sem_aquired = 1;


	stat = HTTP_API_ASYNC_Perform(p_context->p_http_lib_queue_handle,
			p_context->p_http_handle,
			AVCU_HTTP_EventClbkAsync,
			/*lint -e(923) */(void*)p_context->self_handle /* The void* cast is safe */);

	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to perform HTTP ASYNC GET request, stat=%#x", stat));
	DIAG_LOG_INFO(gAvcuSegmentId, ("HTTP_API_ASYNC_Perform returned"));

	p_context->download_started = AVCU_BOOL_TRUE;
	p_context->download_canceled = AVCU_BOOL_FALSE;
	p_context->download_completed = AVCU_BOOL_FALSE;
	p_context->download_interrupted_by_error = AVCU_BOOL_FALSE;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	/*
	  Mase sure to release shared data semaphore
	  in case an error happens after it has been acquired
	*/
	if(shared_data_sem_aquired != 0)
	{
		tmp_stat = AVCU_COMMON_ReleaseSem(&p_context->shared_data_sem);
		STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to unblock shared data sem, stat=%#x", stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}
	}

	return stat;
}

static SYSTEM_STATUS avcu_http_async_stop_download(AVCU_HTTP_CONTEXT *p_context, AVCU_BOOL save_last_pos)
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	xint64_t bytes_written64 = i64zero;

	DIAG_DECLARE_FUNCTION("avcu_http_async_stop_download");

	if((p_context->download_completed == AVCU_BOOL_FALSE) &&
	   (p_context->download_started == AVCU_BOOL_TRUE))
	{
		stat = HTTP_API_ASYNC_CancelDownload(p_context->p_http_lib_queue_handle,
											 p_context->p_http_handle);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to stop async donwload=%#x, stat=%#x", p_context->self_handle, stat));

		/* raise cancellation in progress flag for write callback */
		p_context->download_cancellation_inprogress = AVCU_BOOL_TRUE;

		/* Wait for cancelation completion */
		do
		{
			if(p_context->write_data_clbk_inprogress == AVCU_BOOL_TRUE)
			{
				/* if write data is in progress release it, so the cancel call back will received */
				stat = AVCU_HTTP_UNBLOCK_HTTP(p_context);
				STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to block HTTP sem, stat=%#x", stat));
			}

			stat = AVCU_HTTP_BLOCK_AVCU(p_context, AVCU_COMMON_SEM_TIMEOUT_INVALID);
			STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_OS_FAILURE, ("failed to block AVCU sem, stat=%#x", stat));

			/*
			  We MUST validate that the download has been cancelled / stopped before exiting this scope,
			  Handling the case where the AVCU sem has been signalled by fulfilled of buffer with data...
			  Additionally - Take care cases of download completion / error, before cancel handled by the HTTP
			*/
		}while(		(p_context->download_canceled == AVCU_BOOL_FALSE)			  /* expected case */
				&&	(p_context->download_completed == AVCU_BOOL_FALSE)			  /* edge case */
				&&	(p_context->download_interrupted_by_error == AVCU_BOOL_FALSE) /* edge case */);

		p_context->download_cancellation_inprogress = AVCU_BOOL_FALSE;

		p_context->download_started = AVCU_BOOL_FALSE;
		p_context->download_canceled = AVCU_BOOL_FALSE;
		p_context->download_interrupted_by_error = AVCU_BOOL_FALSE;
		if(save_last_pos == AVCU_BOOL_TRUE)
		{
			/* By default stop download function reset current offset in file.
		    	     In order to resume download from last position when required by the caller,
		    	     current offset must be set correctly */
			bytes_written64 = i32_to_xint64_t(0, WRITTEN_BYTES_SO_FAR(p_context));
			p_context->current_offset_in_file = xint64_t_sub(&p_context->current_offset_in_file, &bytes_written64);

			DIAG_LOG_MIL(gAvcuSegmentId, ("Recover last position while stopping download, position[%d, %d]", xint64_t_high(&p_context->current_offset_in_file), xint64_t_low(&p_context->current_offset_in_file)));
		}
		else
		{
			p_context->current_offset_in_file = i64zero;
		}
		p_context->buffer_write_ptr = p_context->base_ptr;
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

static SYSTEM_STATUS avcu_http_allocate_http_queue(AVCU_HTTP_CONTEXT *p_context)
{
	uint32_t i = 0U;

	for(i=0U; i<AVCU_HTTP_NUM_HTTP_QUEUES; i++)
	{
		if(g_http_avail_lib_queue[i] == 1)
		{
			g_http_avail_lib_queue[i] = 0;
			p_context->p_http_lib_queue_handle = p_http_lib_queue_handle_arr[i];
			HTTP_API_ASYNC_SetQueueActiveState(p_context->p_http_lib_queue_handle,true);
			return AVCU_API_STATUS_OK;
		}
	}

	return AVCU_API_STATUS_NO_AVAIL_CONTEXT;
}

static SYSTEM_STATUS avcu_http_deallocate_http_queue(const AVCU_HTTP_CONTEXT *p_context)
{
	uint32_t i = 0U;

	for(i=0U; i<AVCU_HTTP_NUM_HTTP_QUEUES; i++)
	{
		if(p_context->p_http_lib_queue_handle == p_http_lib_queue_handle_arr[i])
		{
			HTTP_API_ASYNC_SetQueueActiveState(p_context->p_http_lib_queue_handle,false);
			g_http_avail_lib_queue[i] = 1;
			return AVCU_API_STATUS_OK;
		}
	}

	return AVCU_API_STATUS_NO_AVAIL_CONTEXT;
}



/**  @brief  Convert xint64 number to decimal string
 *  @param[in] p_num64	xint64_t number to convert.
 *  @param[out] str		buffer stores the decimal string number.
 *  @param[in] str_len		length of given str.
 *  @retval void.
 */
void convert_xint64_to_decimal_string(const xint64_t* p_num64,
									   char *str,
									   uint32_t str_len)
{
    uint32_t    i = 0U;
    uint32_t    num_str_len = 0U;
    char      	temp = 0;
    xint64_t    mod_val = i64zero;
    xint64_t    mod_result = i64zero;
    uint32_t    mod_low = 0U;
	xint64_t	num64 = *p_num64;

    /* itoa */
	mod_val = i32_to_xint64_t(0, 10U);
    i=0U;

    while ((xint64_t_cmp(&num64, &i64zero) > 0) &&
	   (i < (str_len-1U /* reserve last byte for NULL terminator */)))
    {
		mod_result = xint64_mod(&num64, &mod_val);

		mod_low = xint64_t_low(&mod_result);
		str[i] = (char)mod_low + (char)'0';

		num64 = xint64_t_div(&num64, &mod_val);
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
 *  @param[in] p_num64	pointer of number to compute the mod on.
 *  @param[in] p_num64	pointer of mod value.
 *  @retval mod result.
 */
static xint64_t xint64_mod(const xint64_t *p_num64, const xint64_t *p_mod_val64)
{
	xint64_t result = i64zero;

    /* result = num - ((num / mod_val) * mod_val) */
    result = xint64_t_div(p_num64, p_mod_val64);
    result = xint64_t_mult(&result, p_mod_val64);
    result = xint64_t_sub(p_num64, &result);

    return result;
}

static SYSTEM_STATUS avcu_http_block_avcu_sem AVCU_HTTP_BLOCK_FUNC_PARAMS
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	DIAG_DECLARE_FUNCTION("avcu_http_block_avcu_sem");

	BLOCK_AVCU_SEM_DBG;

	stat = AVCU_COMMON_AcquireSem(&p_context->block_avcu_sem, wait_timeout);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire AVCU sem, stat=%#x", stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

static SYSTEM_STATUS avcu_http_unblock_avcu_sem AVCU_HTTP_UNBLOCK_FUNC_PARAMS
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("avcu_http_unblock_avcu_sem");

	UNBLOCK_AVCU_SEM_DBG;

	stat = AVCU_COMMON_ReleaseSem(&p_context->block_avcu_sem);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release AVCU sem, stat=%#x", stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

static SYSTEM_STATUS avcu_http_block_http_sem AVCU_HTTP_BLOCK_FUNC_PARAMS
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	DIAG_DECLARE_FUNCTION("avcu_http_block_http_sem");

	BLOCK_HTTP_SEM_DBG;

	stat = AVCU_COMMON_AcquireSem(&p_context->block_http_sem, wait_timeout);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to acquire HTTP sem, stat=%#x", stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

static SYSTEM_STATUS avcu_http_unblock_http_sem AVCU_HTTP_UNBLOCK_FUNC_PARAMS
{
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("avcu_http_unblock_http_sem");

	UNBLOCK_HTTP_SEM_DBG;

	stat = AVCU_COMMON_ReleaseSem(&p_context->block_http_sem);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to release HTTP sem, stat=%#x", stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	return stat;
}

static int avcu_http_open(URLContext *h, const char *uri, int flags)
{
	int res = -1;
	uint32_t			i = 0U;
	SYSTEM_STATUS stat = AVCU_API_STATUS_OK;
	AVCU_HTTP_CONTEXT *p_context = NULL;
	AVCU_HTTP_CONTEXT_HANDLE http_handle = AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL;

	DIAG_DECLARE_FUNCTION("avcu_http_open");

	stat = AVCU_HTTP_CreateSession(uri, AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED, AVCU_HTTP_CONTEXT_MODE_DATA, &http_handle, &p_context, NULL);
	STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, stat, AVCU_API_STATUS_IO_ERROR, ("failed to create http session, stat=%#x", stat));

	DIAG_LOG_MIL(gAvcuSegmentId, ("context_hadle %#x has been created as secondary http cotext for uri[%s], size[%d, %d] (size==-1 means size is not available from this http server)", p_context->self_handle, uri, xint64_t_high(&p_context->file_size), xint64_t_low(&p_context->file_size)));
	/* look for secondary contexts, and update their halt flag */
	for(i=0U; i< MAX_NUM_AVCU_HTTP_CONTEXTS; ++i)
	{
		if(		(p_context != &g_http_context_array[i]) /* skip new context created */
			&&	(g_http_context_array[i].is_in_use == AVCU_BOOL_TRUE)
			/*lint -esym(960,12.4) Suppressing Misra warning 12.4 as strncmp has no side-effects. */
			&&	(!strncmp(p_context->p_url, g_http_context_array[i].p_url, AVCU_COMMON_URL_MAX_LEN))
			&&	(g_http_context_array[i].master_hdl != AVCU_API_CONTEXT_HANDLE_ILLEGAL)) /*lint +esym(960,12.4) Re-enabling Misra warning 12.4. */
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
	SYSTEM_STATUS 				stat = AVCU_API_STATUS_OK;
	SYSTEM_STATUS 				tmp_stat = AVCU_API_STATUS_OK;
	AVCU_HTTP_CONTEXT		   *p_context = NULL;
	AVCU_HTTP_CONTEXT_HANDLE	handle = /*lint -e(923) */(AVCU_HTTP_CONTEXT_HANDLE)(h->priv_data)/* The cast is safe */;

	DIAG_DECLARE_FUNCTION("avcu_http_close");

	DIAG_LOG_MIL(gAvcuSegmentId, ("Destroying context_handle %#x", handle));

	stat = retrieve_context_from_handle(handle, &p_context);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to retrieve context for handle=%#x, stat=%#x", handle, stat));

	tmp_stat = AVCU_HTTP_StopSession(p_context);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to stop avcu http session, stat=%#x", tmp_stat));
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = tmp_stat;
	}

	/* once context has found, try to close/free all its ingredients,
	   but save FIRST error occurance */
	tmp_stat = AVCU_HTTP_DestroySession(p_context);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to destroy session, stat=%#x", tmp_stat));
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = tmp_stat;
	}

	tmp_stat = release_context_handle(handle);
	STAT_CHECK_REPORT_ERR(tmp_stat, ("failed to release context handle, stat=%#x", tmp_stat));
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
    .url_write = NULL,	/* not write access . . .*/
    .url_seek = avcu_http_seek,
    .url_close = avcu_http_close,
};

URLProtocol avcu_HTTP_protocol = {
    .name = "HTTP",
    .url_open = avcu_http_open,
    .url_read = avcu_http_read,
    .url_write = NULL,	/* not write access . . .*/
    .url_seek = avcu_http_seek,
    .url_close = avcu_http_close,
};


