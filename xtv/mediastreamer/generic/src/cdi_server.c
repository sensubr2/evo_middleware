/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

#ifdef STBS
#include <poll.h>
#endif

/*
  If the drivers support AUDIO_DECODER_DISCARD_CONTROL - we allow calling it
  and call AUDIO_DECODER_START_EX instead of AUDIO_DECODER_START

  To enable this feature either uncomment the define below or enable it
  from src.mk
*/
/* #define MS_USE_AUDIO_DECODER_DISCARD_CONTROL */


#define PRINT_CHUNK_RELEASE_AND_COMPLETE 1 /* If set to 1, will print the ID
					      of each chunk released and chunk
					      completed */

#define PRINT_FIRST_BYTES_IN_MPEG2_TS 0 /* if set to 1 the first bytes of
					   the transport packet will be
					   printed to the output */

#define NUM_BYTES_TO_PRINT 188 /* If PRINT_FIRST_BYTES_IN_MPEG2_TS is 1,
				  this is the number of bytes that will
				  be printed */

#define VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE 0 /* if set to 1, each chunk
						    will be validated before
						    released to the demux.
						    This means checking the
						    sync byte of every packet
						    in the chunk */

#define VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER 0 /* if set to 1, each chunk
                            will be validated before
                            released to the demux.
                            This means checking the
                            continuity counter of every packet
                            in the chunk */

#define HACK_EMPTY_RATE_BUFFER_ON_FLUSH_CHUNK_INPUT_Q /* remove when stop/start
							 es filters before
							 flush chunk input
							 is implemented */

#define FLUSH_AUDIO_ON_DISCONTINUITY 0 /* hack which was used
					  in DSFF trick modes
					  since inject discontinuity
					  did not work properly
				       */


#define Kernel_Debug_Dump_BufSize 128   /* buffer for printing Kernel debug when
					   there is an assert in the CDI server thread.
					   Do not increase bufsize before considering the consequences on
					   the child program and read in function PrintKernelDebug */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
/* #include <memory.h> */
#include <sys/types.h>  /* for open() */
#include <sys/stat.h>   /* for open() */
#include <fcntl.h>      /* for open() */
#include <unistd.h>     /* for close() and page size */
#include <errno.h>      /* for errno */
#include <sys/mman.h>   /* for mmap */
#include <stdio.h>      /* for procfs debug: fopen, fclose, etc. */
#include <string.h>     /* for kernel debug printing and memset */

#ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
#include <fcntl.h>      /* for kernel debug printing  */
#endif

#if (!defined SPINTO_PROBLEMS && !defined SYSTEM_TYPE_MHA)
#include <stropts.h> /* ioctl */
#else
#include <sys/ioctl.h> /* ioctl */
#endif

#include "watchdog.hpp"

/* project include files */
#include "../simulators/cdi_simulator/inc/ms_pc.h"
#include "ioctl_debug.h"
#include "ms_es_filter_proxy.h"
#include "xporting.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "event_mgr.hpp"
#include "cdi_server.h"
#include "initerm.hpp"
#include "ms_common.hpp"
#include "ms_utils.hpp"
#include "config_mgr.h"
#include "ms_clocksync_proxy.h"

/* CDI headers */
#include "demuxcommon.h"
#include "demuxoutput.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "demuxchunkinput.h"
#ifdef MS_ENABLE_USB_CAM_LIVE
#include "dvbcicontroller.h"
#endif
#if defined(MS_ENABLE_DRM)  || defined(DRM_MS_PLAYREADY)
#ifdef ENABLE_NAGRA_DRM_SIM
#include "cdi_sim.h"
#endif	/*ENABLE_NAGRA_DRM_SIM*/
#endif	/*MS_ENABLE_DRM*/
#ifdef ENABLE_TRANSCODING
#include "transcodeoutput.h"
#endif /*ENABLE_TRANSCODING*/
#ifdef CDI_ISSUE8_SIMULATOR
#include "cdi_issue8_simulator.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Request messages -
   passed to the CDIServer BG thread. */
typedef enum
{
    E_REQUEST_TYPE_INVALID = 0,
    E_REQUEST_TYPE_CALL_ME_NOW,
    E_REQUEST_TYPE_PREPARE_CHUNK_INPUT,
    E_REQUEST_TYPE_MMAP_CHUNK_INPUT,
    E_REQUEST_TYPE_UNMAP_CHUNK_INPUT,
    E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT,
    E_REQUEST_TYPE_PREPARE_VIDEO_DECODER,
    E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER,
    E_REQUEST_TYPE_PREPARE_AUDIO_DECODER,
    E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER,
    E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER,
    E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER,
    E_REQUEST_TYPE_PREPARE_CLOCK_SYNC,
    E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC,
    E_REQUEST_TYPE_EMPTY_BUFFERS,
    E_REQUEST_TYPE_START_VIDEO_ES_FILTER,
    E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER,
    E_REQUEST_TYPE_START_AUDIO_ES_FILTER,
    E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER,
    E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD,
    E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD,
    E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED,
    E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE,
    E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC,
    E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE,
    E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER,
    E_REQUEST_TYPE_START_DECODERS,
    E_REQUEST_TYPE_STOP_DECODERS,
    E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS,
    E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS,
    E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY,
    E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR,
    E_REQUEST_TYPE_INJECT_DISCONTINUITY,
    E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT,
    E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT,
    E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q,
    E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS,
    E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL,
    E_REQUEST_TYPE_GET_PTS,
    E_REQUEST_TYPE_PREPARE_OUTPUT,
    E_REQUEST_TYPE_PREPARE_TRANSCODING,
    E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS,
    E_REQUEST_TYPE_START_OUTPUT,
    E_REQUEST_TYPE_START_TRANSCODING_DEVICES,
    E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS,
    E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK,
    E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER,
    E_REQUEST_TYPE_STOP_OUTPUT,
    E_REQUEST_TYPE_FLUSH_OUTPUT,
    E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES,
//#ifdef FUSION_TRANSCODING_SUPPORTED
    E_REQUEST_TYPE_GET_TRANSCODER_STATUS,
    E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK,
#ifdef ENABLE_TRANSCODING /*todo why isn't this extended to all the xc functionality?*/
	E_REQUEST_TYPE_TRANSCODER_READ_METADATA,
#endif
//#endif
    E_REQUEST_TYPE_TERMINATE_OUTPUT,
    E_REQUEST_TYPE_TERMINATE_TRANSCODING,
    E_REQUEST_TYPE_PREPARE_GPDMA,
    E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS,
    E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST,
    E_REQUEST_TYPE_GPDMA_GET_EVENTS,
    E_REQUEST_TYPE_TERMINATE_GPDMA,
    E_REQUEST_TYPE_ALLOCATE_CMD,
    E_REQUEST_TYPE_DEALLOCATE_CMD,
    E_REQUEST_TYPE_GPDMA_REGISTER,
    E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER,
    E_REQUEST_TYPE_CMD_REGISTER,
    E_REQUEST_TYPE_IPTV_INPUT_REGISTER,
    E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS,
    E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS,
    E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR,
    E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR,
    E_REQUEST_TYPE_UPDATE_MUXER_MONITOR,
#ifdef ENABLE_DYNAMIC
    E_REQUEST_TYPE_MPM_NOTIFY_OFFSET,
    E_REQUEST_TYPE_ESP_SELECT_SOURCE,
    E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL,
    E_REQUEST_TYPE_ESP_SET_PROCESS_FROM,
    E_REQUEST_TYPE_ESP_RESET,
    E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM,
    E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM,
    E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE,
    E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED,
#endif /* ENABLE_DYNAMIC */
    E_REQUEST_TYPE_PRINT_DEVICE_DEBUG,
    E_REQUEST_TYPE_TERMINATE_SERVER,
    E_REQUEST_TYPE_SET_WMA_EXTRA_DATA,
    E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED,

#ifdef MS_ENABLE_USB_CAM_LIVE
    E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN,
    E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE,
    E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE,
    E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD,
    E_REQUEST_TYPE_DVBCI_GET_STATUS,
    E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT,
    E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE,
#endif

    E_REQUEST_TYPE_LAST
} REQUEST_TYPE;

/* data for a call me now request */
typedef struct _CALL_ME_NOW_DATA
{
    CDI_SERVER_CALL_ME_NOW_FUNC p_func;
} CALL_ME_NOW_DATA;

/* Data of a prepare chunk input request */
typedef struct _PREPARE_CHUNK_INPUT_DATA
{
    const char          *chunk_input_dev_name;
#ifdef ENABLE_LP64_SUPPORT
    size_t                buffer_size;
#else
    unsigned int         buffer_size;
#endif
    unsigned int         packet_size;
    uint32_t  		 max_queue_size_supported;
} PREPARE_CHUNK_INPUT_DATA;

/* Data of a mmap chunk input request */
typedef struct _MMAP_CHUNK_INPUT_DATA
{
    int             	chunk_input_dev_fd;
    unsigned int    	buffer_size;
    XBOOL               get_device_instance;
} MMAP_CHUNK_INPUT_DATA;

/* Data of the unmap chunk input request */
typedef struct _UNMAP_CHUNK_INPUT_DATA
{
    int     		 chunk_input_fd;
    void    		*mmaped_buffer_address;
    unsigned int     	 buffer_size;
} UNMAP_CHUNK_INPUT_DATA;


/* Data of the terminate chunk input request */
typedef struct _TERMINATE_CHUNK_INPUT_DATA
{
    int     		 chunk_input_fd;
} TERMINATE_CHUNK_INPUT_DATA;

/* Data of a prepare video decoder request */
typedef struct _PREPARE_VIDEO_DECODER_DATA
{
    XCONNECTION               connection_handle;
    const char               *video_decoder_dev_name;
    ITEM_VIDEO_ENCODING_TYPE  encoding_type;
    XBOOL                     is_cdi_issue8_supported;
} PREPARE_VIDEO_DECODER_DATA;

/* Data of the terminate video decoder request */
typedef struct _TERMINATE_VIDEO_DECODER_DATA
{
    XCONNECTION          connection_handle;
    XBOOL   		 stop_video_decoder;
    int     		 video_decoder_fd;
    XBOOL                is_video_decoder_support_enhanced_modes;
} TERMINATE_VIDEO_DECODER_DATA;

/* Data of a prepare audio decoder request */
typedef struct _PREPARE_AUDIO_DECODER_DATA
{
    XCONNECTION          connection_handle;
    const char          *audio_decoder_dev_name;
} PREPARE_AUDIO_DECODER_DATA;

/* Data of the terminate audio decoder request */
typedef struct _TERMINATE_AUDIO_DECODER_DATA
{
    XCONNECTION          connection_handle;
    XBOOL   		 stop_audio_decoder;
    int     		 audio_decoder_fd;
} TERMINATE_AUDIO_DECODER_DATA;

/* Data of a prepare subtitles decoder request */
typedef struct _PREPARE_SUBTITLES_DECODER_DATA
{
    XCONNECTION          connection_handle;
    const char          *subtitles_decoder_dev_name;
} PREPARE_SUBTITLES_DECODER_DATA;

/* Data of the terminate subtitles decoder request */
typedef struct _TERMINATE_SUBTITLES_DECODER_DATA
{
    XCONNECTION          connection_handle;
    XBOOL   		 stop_subtitles_decoder;
    int     		 subtitles_decoder_fd;
} TERMINATE_SUBTITLES_DECODER_DATA;

/* Data of a prepare audio decoder request */
typedef struct _PREPARE_CLOCK_SYNC_DATA
{
    XCONNECTION          connection_handle;
    const char          *clock_sync_dev_name;
} PREPARE_CLOCK_SYNC_DATA;

/* Data of the terminate audio decoder request */
typedef struct _TERMINATE_CLOCK_SYNC_DATA
{
    XCONNECTION          connection_handle;
    int     		 clock_sync_fd;
} TERMINATE_CLOCK_SYNC_DATA;

/* Data of the configuration of chunk input to monitor a PID for PTSs */
typedef struct _CHUNK_INPUT_CONFIG_TPMONITOR_DATA
{
    int         chunk_input_fd;
    uint32_t    pid;
} CHUNK_INPUT_CONFIG_TPMONITOR_DATA;

/* data for the add chunk to chunk input command */
typedef struct _ADD_CHUNK_TO_CHUNK_INPUT_DATA
{
    int      chunk_input_fd;
    void     *p_address;
    int      num_bytes;
    uint32_t chunk_id;
    XBOOL    is_cdi_issue8_supported;
} ADD_CHUNK_TO_CHUNK_INPUT_DATA;

/* data for the add chunk to chunk input command */
typedef struct _ADD_CHUNK_LIST_TO_CHUNK_INPUT_DATA
{
    int 			chunk_input_fd;
    uint32_t 			chunklist_id;
    uint32_t 			num_chunks;
    DemuxChunkDescriptorEx* 	chunks;
} ADD_CHUNK_LIST_TO_CHUNK_INPUT_DATA;
/* data for the empty chunk input queue command */
typedef struct _EMPTY_CHUNK_INPUT_QUEUE_DATA
{
    XCONNECTION connection_handle;
    int         chunk_input_fd;
    int         video_decoder_fd;
} EMPTY_CHUNK_INPUT_QUEUE_DATA;

/* data of the get chunk input events command */
typedef struct _GET_CHUNK_INPUT_EVENTS_DATA
{
    int chunk_input_fd;
} GET_CHUNK_INPUT_EVENTS_DATA;

/* data of the get chunk input tpid monitor data command */
typedef struct _GET_CHUNK_INPUT_TPID_MONITOR_DATA
{
    int chunk_input_fd;
} GET_CHUNK_INPUT_TPID_MONITOR_DATA;

/* Data of the empty buffers request */
typedef struct _EMPTY_BUFFERS_DATA
{
    XCONNECTION            connection_handle;
    XBOOL                  empty_video_rate_buffer;
    XBOOL                  stop_video_decoder;
    int                    video_decoder_fd;
    XBOOL                  empty_audio_rate_buffer;
    XBOOL                  stop_audio_decoder;
    int                    audio_decoder_fd;
    XBOOL                  empty_subtitles_rate_buffer;
    XBOOL                  stop_subtitles_decoder;
    int                    subtitles_decoder_fd;
} EMPTY_BUFFERS_DATA;

/* Data of the start video es filter request */
typedef struct _START_VIDEO_ES_FILTER_DATA
{
    XCONNECTION connection;
} START_VIDEO_ES_FILTER_DATA;

/* Data of the stop video es filter request */
typedef struct _STOP_VIDEO_ES_FILTER_DATA
{
    XCONNECTION connection;
} STOP_VIDEO_ES_FILTER_DATA;

/* Data of the start audio es filter request */
typedef struct _START_AUDIO_ES_FILTER_DATA
{
    XCONNECTION connection;
} START_AUDIO_ES_FILTER_DATA;

/* Data of the stop audio es filter request */
typedef struct _STOP_AUDIO_ES_FILTER_DATA
{
    XCONNECTION connection;
} STOP_AUDIO_ES_FILTER_DATA;

/* Data of the enable audio decoder discard request */
typedef struct _ENABLE_DECODERS_DISCARD_DATA
{
    XCONNECTION connection_handle;
    int audio_fd;
    int subtitles_fd;
} ENABLE_DECODERS_DISCARD_DATA;


/* Data of the set speed command */
typedef struct SET_SPEED_DATA
{
    XCONNECTION   connection_handle;
    int           video_decoder_fd;
    int           speed;
} SET_SPEED_DATA;

/* Data of the set video decoding mode command */
typedef struct _SET_VIDEO_DECODING_MODE_DATA
{
    XCONNECTION   connection_handle;
    int           video_decoder_fd;
    CDISERVER_DECODING_MODE decoding_mode;
} SET_VIDEO_DECODING_MODE_DATA;

typedef struct _CONFIGURE_CODEC_DATA
{
    XCONNECTION                                 connection_handle;
    int                                         video_decoder_fd;
    MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE  codec_configure;
} CONFIGURE_CODEC_DATA;

/* Data of the set clock sync pcr mode command */
typedef struct _SET_CLOCK_SYNC_PCR_MODE_DATA
{
    XCONNECTION   	connection_handle;
    int           	clock_sync_fd;
    uint32_t      	pcr_mode;
    uint32_t      	jitter_tolerance;
    STREAMING_MODE 	streaming_mode;
    STREAMING_TYPE      streaming_type;
} SET_CLOCK_SYNC_PCR_MODE_DATA;

/* Data of the start decodedrs command */
typedef struct _START_DECODERS_DATA
{
    XCONNECTION   connection_handle;
    XBOOL         start_video_decoder;
    int           video_decoder_fd;
    XBOOL         start_audio_decoder;
    int           audio_decoder_fd;
    XBOOL         start_subtitles_decoder;
    int           subtitles_decoder_fd;
} START_DECODERS_DATA;

/* Data of the stop decodedrs command */
typedef struct _STOP_DECODERS_DATA
{
    XCONNECTION   connection_handle;
    XBOOL         stop_video_decoder;
    int           video_decoder_fd;
    XBOOL         ignore_error_video;
    XBOOL         stop_audio_decoder;
    int           audio_decoder_fd;
    XBOOL         ignore_error_audio;
    XBOOL         stop_subtitles_decoder;
    int           subtitles_decoder_fd;
    XBOOL         ignore_error_subtitles;
} STOP_DECODERS_DATA;

/* Data of the get video decoder events command */
typedef struct _GET_DECODER_EVENTS_DATA
{
    XCONNECTION connection_handle;
    int     decoder_fd;
} GET_DECODER_EVENTS_DATA;

/* Data of the inject discontinuity command */
typedef struct _INJECT_VIDEO_DISCONTINUITY_DATA
{
    XCONNECTION connection_handle;
    int         video_decoder_fd;
    int         audio_decoder_fd;
} INJECT_VIDEO_DISCONTINUITY_DATA;

typedef union _CDISERVER_DISCONT_DATA
{
#ifdef ENABLE_DYNAMIC
    DemuxChunkSpliceInfo splice;
#endif
} CDISERVER_DISCONT_DATA;

/* Data of the inject discontinuity command */
typedef struct _INJECT_DISCONTINUITY_DATA
{
    XCONNECTION                connection_handle;
    int                        chunk_input_fd;
    uint32_t                   chunk_id;
    CDISERVER_DISCONT_TYPE     discontinuity_type;
    uint32_t                   video_pid;
    uint32_t                   audio_pid;
    CDISERVER_DISCONT_DATA     discontinuity_payload;
} INJECT_DISCONTINUITY_DATA;

/* Data from the query rate buffers level command */
typedef struct _QUERY_RATE_BUFFERS_DATA
{
    XCONNECTION connection_handle;
    int         video_decoder_fd;
    int         audio_decoder_fd;
} QUERY_RATE_BUFFERS_DATA;

/* Data from the get pts command */
typedef struct _GET_PTS_DATA
{
    XCONNECTION connection_handle;
    int         clock_sync_fd;
    int         video_decoder_fd;
    PTS_SOURCE  pts_source;
} GET_PTS_DATA;

typedef struct _PREPARE_OUTPUT_DATA
{
	MS_DEVICE_TYPE output_dev_type;
    const char          *output_dev_name;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t        output_buffer_size;
#else
    unsigned int         output_buffer_size;
#endif
    const char          *mux_dev_name;
} PREPARE_OUTPUT_DATA;

typedef struct _PREPARE_TRANSCODING_DATA
{
	XCONNECTION         connection_handle;
	const char          *audio_encoder_dev_name;
	const char          *video_encoder_dev_name;
} PREPARE_TRANSCODING_DATA;

/* Data of the TerminateRecord request */
typedef struct _TERMINATE_OUTPUT_DATA
{
	MS_DEVICE_TYPE       output_dev_type;
    int                  result;
    int                  output_fd;
    void                *output_mmaped_buffer;
    unsigned int         output_buffer_size;
    int                  mux_fd;
} TERMINATE_OUTPUT_DATA;


/* Data of the TerminateRecord request */
typedef struct _TERMINATE_TRANSCODING_DATA
{
	MS_DEVICE_TYPE       output_dev_type;
    int                  result;
	int                  audio_encoder_fd;
	int                  video_encoder_fd;
} TERMINATE_TRANSCODING_DATA;

#ifdef ENABLE_TRANSCODING
typedef struct _READ_TRANSCODER_METADATA
{
	int transcoder_fd;
	int num_blocks;
}READ_TRANSCODER_METADATA;
#endif /*ENABLE_TRANSCODING*/

typedef struct _PREPARE_GPDMA_DATA
{
    const char  *gpdma_dev_name;
    char        *gpdma_source_name;
    char        *gpdma_dest_name;
}PREPARE_GPDMA_DATA;

typedef struct _GPDMA_SUBSCRIBE_EVENTS
{
    int gpdma_fd;
    int requested_events;
}GPDMA_SUBSCRIBE_EVENTS;

#ifdef MS_ENABLE_DRM_WITH_GPDMA
typedef struct _GPDMA_ADD_CHANNEL_LIST
{
    int  gpdma_fd;
    GPDMAChannelListAddBlock 	*channel_list;
    FLUSH_INFO  flush_info;
}GPDMA_ADD_CHANNEL_LIST;
#endif //MS_ENABLE_DRM_WITH_GPDMA

typedef struct _GPDMA_GET_EVENTS
{
    int gpdma_fd;
}GPDMA_GET_EVENTS;

typedef struct _TERMINATE_GPDMA_DATA
{
    int gpdma_fd;
}TERMINATE_GPDMA_DATA;

typedef struct _ALLOCATE_CMD_DATA
{
    int cmd_fd;
    const char  *cmd_dev_name;
    uint32_t dev_name_length;
    void * base;
#ifdef ENABLE_LP64_SUPPORT
    size_t buffer_lenght;
#else
    uint32_t buffer_lenght;
#endif
    uint32_t alignment;
}ALLOCATE_CMD_DATA;

typedef struct _DEALLOCATE_CMD_DATA
{
    int                  cmd_fd;
    void    		*mmaped_buffer_address;
    unsigned int     	 buffer_size;
}DEALLOCATE_CMD_DATA;



/* Data of the Demux Output set threshold and subs events request */
typedef struct _DEMUX_SET_THRESHOLD_AND_EVENTS_DATA
{
    int        demux_output_fd;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t       push_threshold;
#else
    XULONG     push_threshold;
#endif
    int        requested_events;
} DEMUX_SET_THRESHOLD_AND_EVENTS_DATA;

typedef struct _OUTPUT_SET_THRESHOLD_AND_EVENTS_DATA
{
	MS_DEVICE_TYPE output_dev_type;
    int        output_fd;
    XULONG     push_threshold;
    int        requested_events;
} OUTPUT_SET_THRESHOLD_AND_EVENTS_DATA;

/* Data of the StartOutput request */
typedef struct _START_OUTPUT_DATA
{
	MS_DEVICE_TYPE output_dev_type;
    XCONNECTION connection_handle;
    int         output_fd;
    int         mux_fd;
} START_OUTPUT_DATA;

/* Data of the StartTranscodingDevices request */
typedef struct _START_TRANSCODING_DEVICES_DATA
{
    XCONNECTION connection_handle;
	int         audio_encoder_fd;
	int         video_encoder_fd;
} START_TRANSCODING_DEVICES_DATA;


/* Data of the StopOutput */
typedef struct _STOP_OUTPUT_DATA
{
	MS_DEVICE_TYPE output_dev_type;
    XCONNECTION connection_handle;
    int         output_fd;
    int         mux_fd;
} STOP_OUTPUT_DATA;

/* Data of the FlushOutput */
typedef struct _FLUSH_OUTPUT_DATA
{
	MS_DEVICE_TYPE output_dev_type;
    XCONNECTION connection_handle;
    int         output_fd;
} FLUSH_OUTPUT_DATA;

/* Data of the GetDemuxOutputStatus request */
typedef struct _GET_DEMUX_OUTPUT_STATUS_DATA
{
    int     demux_output_fd;
} GET_DEMUX_OUTPUT_STATUS_DATA;

/* Data of the GetTranscoderOutput request */
typedef struct _GET_TRANSCODER_STATUS_DATA
{
    int     transcoder_fd;
    bool    perform_eof_check;
} GET_TRANSCODER_STATUS_DATA;

/* Data of the DemuxOutputReleaseChunk request */
typedef struct _DEMUX_OUTPUT_RELEASE_CHUNK_DATA
{
    int      demux_output_fd;
    XULONG   bytes_to_release;
} DEMUX_OUTPUT_RELEASE_CHUNK_DATA;

/* Data of the TranscoderOutputReleaseChunk request */
typedef struct _TRANSCODER_RELEASE_CHUNK_DATA
{
    int      transcoder_fd;
    XULONG   bytes_to_release;
} TRANSCODER_OUTPUT_RELEASE_CHUNK_DATA;

typedef struct _SUBSCRIBE_DECODER_EVENTS_DATA
{
    XCONNECTION         connection_handle;
    int                 decoder_fd;
    int                 decoder_events;
} SUBSCRIBE_DECODER_EVENTS_DATA;

typedef struct _UPDATE_DECODER_MONITOR_DATA
{
    XCONNECTION                connection_handle;
    int                        decoder_fd;
    int                        decoder_old_events;
    int                        decoder_new_events;
    MS_CDI_PROXY_EVENT_HANDLER p_events_callback;
} UPDATE_DECODER_MONITOR_DATA;


#ifdef ENABLE_DYNAMIC
typedef struct _MPM_NOTIFY_OFFSET_DATA
{
    XCONNECTION                connection_handle;
    XI64                       offset;
} MPM_NOTIFY_OFFSET_DATA;
typedef struct _MPM_NOTIFY_SUBSTITUTION_COMPLETE_DATA
{
    XCONNECTION                connection_handle;
} MPM_NOTIFY_SUBSTITUTION_COMPLETE_DATA;
typedef struct _MPM_NOTIFY_SUBSTITUTION_ABORTED_DATA
{
    XCONNECTION                connection_handle;
} MPM_NOTIFY_SUBSTITUTION_ABORTED_DATA;

typedef struct _ESP_SELECT_SOURCE_DATA
{
    XCONNECTION                connection_handle;
    XBOOL                      has_video;
    XBOOL                      has_audio;
} ESP_SELECT_SOURCE_DATA;

typedef struct _ESP_PROCESS_UNTIL_DATA
{
    XCONNECTION                connection_handle;
    XBOOL                      is_video;
    XBOOL                      is_audio;
    MS_ESP_PROXY_TRIGGER_DATA  trigger_data;
} ESP_PROCESS_UNTIL_DATA;

typedef struct _ESP_PROCESS_FROM_DATA
{
    XCONNECTION                connection_handle;
    XBOOL                      is_video;
    XBOOL                      is_audio;
    MS_ESP_PROXY_TRIGGER_DATA  trigger_data;
} ESP_PROCESS_FROM_DATA;

typedef struct _ESP_RESET_DATA
{
    XCONNECTION                connection_handle;
    XBOOL                      is_video;
    XBOOL                      is_audio;
} ESP_RESET_DATA;

typedef struct _CLOCKSYNC_SET_ALARM_DATA
{
    XCONNECTION                 connection_handle;
    XI64                        pts;
    MS_CDI_PROXY_PTS_ALARM_CLBK	alarm_callback;
} CLOCKSYNC_SET_ALARM_DATA;

typedef struct _CLOCKSYNC_CANCEL_ALARM_DATA
{
    XCONNECTION                 connection_handle;
    XULONG                      alarm_handle;
} CLOCKSYNC_CANCEL_ALARM_DATA;

#endif /* ENABLE_DYNAMIC */

typedef struct _SET_WMA_EXTRA_DATA_INFO
{
    XCONNECTION   connection_handle;
    void          *p_wma_extra_data;
    uint32_t      p_wma_extra_data_size;
}SET_WMA_EXTRA_DATA_INFO;

typedef struct _QUERY_CODEC_CAP_DATA
{
    XCONNECTION   connection_handle;
}QUERY_CODEC_CAP_DATA;

#ifdef MS_ENABLE_USB_CAM_LIVE

typedef struct DVBCI_COMMON_DATA_ {
    XCONNECTION         connection_handle;
    int                 dev_fd;
} DVBCI_COMMON_DATA;

typedef struct DVBCI_OPEN_DATA_ {
    XCONNECTION        connection_handle;
    const char         *dev_name;
} DVBCI_OPEN_DATA;

typedef struct DVBCI_CONFIGURE_DATA_ {
    XCONNECTION             connection_handle;
    int                     dev_fd;
    DVBCIBufferDescriptor   buf_desc;
} DVBCI_CONFIGURE_DATA;

typedef struct DVBCI_ADD_INPUT_CHUNK_DATA_ {
    XCONNECTION         connection_handle;
    int                 dev_fd;
    DVBCIChunkListReady chunk_list;
} DVBCI_ADD_INPUT_CHUNK_DATA;

typedef struct DVBCI_OUTPUT_CHUNK_LIST_RELEASE_DATA_ {
    XCONNECTION         connection_handle;
    int                 dev_fd;
    DVBCIChunkListReady chunk_list;
} DVBCI_OUTPUT_CHUNK_LIST_RELEASE_DATA;

#endif

/* structure the requests that are sent to the BG thread */
typedef struct _REQUEST
{
    REQUEST_TYPE                            type;
    void                                    *p_user_data;
    CDI_SERVER_NFY_FUNC                     p_func;
    union
    {
	CALL_ME_NOW_DATA                    call_me_now_data;
	PREPARE_CHUNK_INPUT_DATA            prepare_chunk_input_data;
	MMAP_CHUNK_INPUT_DATA               mmap_chunk_input_data;
	UNMAP_CHUNK_INPUT_DATA              unmap_chunk_input_data;
        TERMINATE_CHUNK_INPUT_DATA          terminate_chunk_input_data;
        PREPARE_VIDEO_DECODER_DATA          prepare_video_decoder_data;
        TERMINATE_VIDEO_DECODER_DATA        terminate_video_decoder_data;
        PREPARE_AUDIO_DECODER_DATA          prepare_audio_decoder_data;
        TERMINATE_AUDIO_DECODER_DATA        terminate_audio_decoder_data;
        PREPARE_SUBTITLES_DECODER_DATA      prepare_subtitles_decoder_data;
        TERMINATE_SUBTITLES_DECODER_DATA    terminate_subtitles_decoder_data;
        PREPARE_CLOCK_SYNC_DATA             prepare_clock_sync_data;
        TERMINATE_CLOCK_SYNC_DATA           terminate_clock_sync_data;
	CHUNK_INPUT_CONFIG_TPMONITOR_DATA   chunk_input_config_tpmonitor_data;
	ADD_CHUNK_TO_CHUNK_INPUT_DATA       add_chunk_to_chunk_input_data;
	ADD_CHUNK_LIST_TO_CHUNK_INPUT_DATA  add_chunk_list_to_chunk_input_data;
	EMPTY_CHUNK_INPUT_QUEUE_DATA        empty_chunk_input_queue_data;
	GET_CHUNK_INPUT_EVENTS_DATA         get_chunk_input_events_data;
	GET_CHUNK_INPUT_TPID_MONITOR_DATA   get_chunk_input_tpid_monitor_data;
        EMPTY_BUFFERS_DATA                  empty_buffers_data;
	START_VIDEO_ES_FILTER_DATA          start_video_es_filter_data;
	STOP_VIDEO_ES_FILTER_DATA           stop_video_es_filter_data;
	START_AUDIO_ES_FILTER_DATA          start_audio_es_filter_data;
	STOP_AUDIO_ES_FILTER_DATA           stop_audio_es_filter_data;
        ENABLE_DECODERS_DISCARD_DATA        enable_decoders_discard_data;
        SET_SPEED_DATA                      set_speed_data;
        SET_VIDEO_DECODING_MODE_DATA        set_video_decoding_mode_data;
	CONFIGURE_CODEC_DATA                configure_codec_data;
	SET_CLOCK_SYNC_PCR_MODE_DATA        set_clock_sync_pcr_mode_data;
        START_DECODERS_DATA                 start_decoders_data;
        STOP_DECODERS_DATA                  stop_decoders_data;
	GET_DECODER_EVENTS_DATA             get_decoder_events_data;
	INJECT_VIDEO_DISCONTINUITY_DATA     inject_video_discontinuity_data;
	INJECT_DISCONTINUITY_DATA           inject_discontinuity_data;
	QUERY_RATE_BUFFERS_DATA             query_rate_buffers_level_data;
	GET_PTS_DATA                        get_pts_data;
		PREPARE_OUTPUT_DATA                 prepare_output_data;
		PREPARE_TRANSCODING_DATA            prepare_transcoding_data;
		TERMINATE_OUTPUT_DATA               terminate_output_data;
		TERMINATE_TRANSCODING_DATA          terminate_transcoding_data;
        PREPARE_GPDMA_DATA                  prepare_gpdma_data;
        GPDMA_SUBSCRIBE_EVENTS              gpdma_subscribe_events;
#ifdef MS_ENABLE_DRM_WITH_GPDMA
        GPDMA_ADD_CHANNEL_LIST              gpdma_add_list;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
        GPDMA_GET_EVENTS                    gpdma_get_events;
        TERMINATE_GPDMA_DATA                terminate_gpdma_data;

        ALLOCATE_CMD_DATA	            cmd_allocate_data;
        DEALLOCATE_CMD_DATA	            cmd_deallocate_data;

        DEMUX_SET_THRESHOLD_AND_EVENTS_DATA set_demux_output_threshold_data;
        OUTPUT_SET_THRESHOLD_AND_EVENTS_DATA set_output_threshold_data;
        START_OUTPUT_DATA                    start_output_data;
        START_TRANSCODING_DEVICES_DATA       start_transcoding_devices_data;
		STOP_OUTPUT_DATA                     stop_output_data;
		FLUSH_OUTPUT_DATA                     flush_output_data;
		GET_DEMUX_OUTPUT_STATUS_DATA         get_demux_output_status_data;
		GET_TRANSCODER_STATUS_DATA         get_transcoder_status_data;
		DEMUX_OUTPUT_RELEASE_CHUNK_DATA      demux_output_release_chunk_data;
		TRANSCODER_OUTPUT_RELEASE_CHUNK_DATA      transcoder_release_chunk_data;
#ifdef ENABLE_TRANSCODING
		READ_TRANSCODER_METADATA            read_transcoder_metadata;
#endif /*ENABLE_TRANSCODING*/

	SUBSCRIBE_DECODER_EVENTS_DATA       subscribe_decoder_events_data;
	UPDATE_DECODER_MONITOR_DATA         update_decoder_monitor_data;
#ifdef ENABLE_DYNAMIC
	MPM_NOTIFY_OFFSET_DATA              mpm_notify_offset_data;
	MPM_NOTIFY_SUBSTITUTION_COMPLETE_DATA  mpm_notify_substitution_complete_data;
	MPM_NOTIFY_SUBSTITUTION_ABORTED_DATA  mpm_notify_substitution_aborted_data;
	ESP_SELECT_SOURCE_DATA              esp_select_source_data;
	ESP_PROCESS_UNTIL_DATA              esp_process_until_data;
	ESP_PROCESS_FROM_DATA               esp_process_from_data;
	ESP_RESET_DATA                      esp_reset_data;
	CLOCKSYNC_SET_ALARM_DATA            clocksync_set_alarm_data;
	CLOCKSYNC_CANCEL_ALARM_DATA         clocksync_cancel_alarm_data;
#endif /* ENABLE_DYNAMIC */
	SET_WMA_EXTRA_DATA_INFO             set_wma_extra_data_info;
        QUERY_CODEC_CAP_DATA                query_codec_cap_data;

#ifdef MS_ENABLE_USB_CAM_LIVE
        DVBCI_COMMON_DATA                     dvbci_common_data;
        DVBCI_OPEN_DATA                       dvbci_open_data;
        DVBCI_CONFIGURE_DATA                  dvbci_configure_data;
        DVBCI_ADD_INPUT_CHUNK_DATA            dvbci_add_input_chunk_data;
        DVBCI_OUTPUT_CHUNK_LIST_RELEASE_DATA  dvbci_output_chunk_list_release;
#endif
    } data;

} REQUEST;


/* -------------------------------------------------
   RESPONSE MESSAGES SENT FROM THE BACKGROUND THREAD
   -------------------------------------------------- */

/* structure of responses sent from the BG thread */
typedef struct _RESPONSE
{
    CDI_SERVER_NFY_FUNC p_func;
    CDISERVER_NFY_DATA  nfy_data;
} RESPONSE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CDI_SERVER_FILE_ID, "CDISERVER");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* handle the background thread */
static uint32_t BgThreadMsgQhandle=MS_PORT_ILLEGAL_THREAD_HANDLE;

/* semaphore used to protect the creation of the thread */
static void  *CdiServerSem = XNULL;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#define MS_MAX_DEBUG_LINE     254
#define MS_PROCFS_PATH_LENGTH 254
#define MS_PROCFS_MAX_PATHS 30
#define MS_PROCFS_STRING_DELIMITER_CHAR 0x20 /* 0x20 is Space in ascii */
static char * ProcfsDevicesPaths[MS_PROCFS_MAX_PATHS] = {0};
/* Each path buffer should contain MS_PROCFS_PATH_LENGTH chars and one
   more for the NULL character */
static char   ProcfsDevicesPathsBuffer[MS_PROCFS_MAX_PATHS * (MS_PROCFS_PATH_LENGTH + 1)];
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


#if defined(WRITE_CHUNK_INPUT_CHUNKS_TO_DISK) || defined(WRITE_DVBCI_INPUT_CHUNKS_TO_DISK)
typedef struct _FD_2_FILE
{
    int dev_fd;
    FILE* p_file;
}WCTD_FD_2_FILE;

#define WCTD_MAP_LEN 10

static WCTD_FD_2_FILE WCTD_fd_2_file_map[WCTD_MAP_LEN];
static char WCTD_current_filename[35];
static int WCTD_filename_counter = 0;

static int WCTD_get_index_from_fd(int device_fd);
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK || WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */

#ifdef  VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER

#include <stdbool.h>

/* "VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER" depends on "VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE" */
#ifndef VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
#define VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
#endif

#define MAX_PIDS_TO_EXPECT_IN_A_TS 10 /* Should be large enough */

/* CC means continuity counter */
typedef struct _CC_TO_PID
{
    int pid;
    bool in_use;
    char cc;
} CC_TO_PID ;

CC_TO_PID cc_to_pid_map[MAX_PIDS_TO_EXPECT_IN_A_TS];

int g_packet_count = 0;
int g_cc_err_count = 0;

#endif /*  VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER */

#ifdef MS_ENABLE_USB_CAM_LIVE
DVBCIChunkDescriptor dvbci_to_ms_read_descriptor[DVBCICONTROLLER_MAX_CHUNKS_IN_CHUNKLIST];
DVBCIChunkDescriptor ms_to_dvbci_release_descriptor[DVBCICONTROLLER_MAX_CHUNKS_IN_CHUNKLIST];
#endif
/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/

PRVFUNC void *CdiServerThread(void *arg);

PRVFUNC void SendMsgToBgThread(_in_ REQUEST  *p_request);

PRVFUNC void CDIServerEventMgrCallback(EVENTMGR_NFY_DATA data);

PRVFUNC void LoadConfiguration(void);

PRVFUNC MS_STATUS HandlePrepareChunkInput(
    _in_  const char      *chunk_input_dev_name,
#ifdef ENABLE_LP64_SUPPORT
    _in_  size_t          buffer_size,
#else
    _in_  unsigned int    buffer_size,
#endif
    _in_  unsigned int    packet_size,
    _in_  uint32_t        max_queue_size_supported,
    _out_ int            *p_chunk_input_dev_fd,
    _out_ uint32_t        *p_chunk_input_max_queue_size,
    _out_ uint32_t        *p_chunk_input_required_alignment,
    _out_ uint32_t        *p_reserved_chunk_size ,
    _out_ uint32_t        *p_max_reverse_injection,
    _out_ uint32_t        *p_max_pids_to_monitor,
    _out_ XBOOL 	  *p_is_tpid_monitor_supported,
    _out_ XBOOL          *p_is_get_device_instance_supported);

PRVFUNC MS_STATUS HandleMmapChunkInput(
    _in_  int             chunk_input_dev_fd,
    _in_  unsigned int    buffer_size,
    _in_  XBOOL           get_device_instance,
    _out_ char          **p_mmaped_buffer_address,
    _out_ DeviceInstance *p_device_instance);

PRVFUNC MS_STATUS HandleUnmapChunkInput(
    _in_ int        chunk_input_fd,
    _in_ void 	   *mmaped_buffer_address,
    _in_ unsigned   buffer_size);

PRVFUNC MS_STATUS GetChunkInputCaps(
    _in_  int             chunk_input_dev_fd,
    _out_ uint32_t        *p_chunk_input_max_queue_size,
    _out_ uint32_t        *p_chunk_input_required_alignment,
    _out_ uint32_t        *p_max_reverse_injection,
    _out_ uint32_t        *p_max_pids_to_monitor,
    _out_ XBOOL 	  *p_is_tpid_monitor_supported,
    _out_ XBOOL           *p_is_get_device_instance_supported,
    _out_ uint32_t		*max_buffer_size_supported);


PRVFUNC MS_STATUS HandleTerminateChunkInput(
    _in_ int        chunk_input_fd);

PRVFUNC MS_STATUS HandlePrepareVideoDecoder(
    _in_  XCONNECTION                 connection_handle,
    _in_  const char  	             *video_decoder_dev_name,
    _in_  ITEM_VIDEO_ENCODING_TYPE    enc_type,
    _in_  XBOOL                       is_cdi_issue8_supported,
    _out_ int         	             *p_video_decoder_fd,
    _out_ uint32_t                   *p_video_decoding_modes,
    _out_ SMOOTH_REVERSE_OVERLAP     *p_smooth_reverse_overlap,
    _out_  XBOOL                      *p_is_video_decoder_support_pts,
    _out_ XBOOL                       *p_is_video_decoder_support_enhanced_modes);

PRVFUNC MS_STATUS GetVideoDecoderCaps(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         video_decoder_dev_fd,
    _in_  ITEM_VIDEO_ENCODING_TYPE    enc_type,
    _in_  XBOOL                       is_cdi_issue8_supported,
    _out_ uint32_t                    *p_video_decoding_modes,
    _out_ SMOOTH_REVERSE_OVERLAP      *p_smooth_reverse_overlap,
    _out_ XBOOL                       *p_is_video_decoder_support_pts,
    _out_ XBOOL                       *p_is_video_decoder_support_enhanced_modes,
	_out_ XBOOL                       *p_is_video_decoder_codec_configurable);

PRVFUNC MS_STATUS HandleTerminateVideoDecoder(
    _in_ XCONNECTION connection_handle,
    _in_ XBOOL       stop_video_decoder,
    _in_ int 	     video_decoder_fd,
    _in_ XBOOL is_video_decoder_support_enhanced_modes);

PRVFUNC MS_STATUS HandlePrepareAudioDecoder(
    _in_  XCONNECTION     connection_handle,
    _in_  const char  	  *audio_decoder_dev_name,
    _out_ int         	  *p_audio_decoder_fd);

PRVFUNC MS_STATUS HandleTerminateAudioDecoder(
    _in_  XCONNECTION     connection_handle,
    _in_ XBOOL      stop_audio_decoder,
    _in_ int 	    audio_decoder_fd);

PRVFUNC MS_STATUS HandlePrepareClockSync(
    _in_  XCONNECTION     connection_handle,
    _in_  const char  	  *clock_sync_dev_name,
    _out_ int         	  *p_clock_sync_fd,
    _out_ uint32_t        *p_clock_features,
    _out_ uint32_t        *p_pcr_modes,
    _out_ uint32_t        *p_max_jitter_tolerance);

PRVFUNC MS_STATUS GetClockSyncCaps(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         clock_sync_dev_fd,
    _out_ uint32_t                    *p_clock_sync_features,
    _out_ uint32_t                    *p_clock_sync_pcr_modes,
    _out_ uint32_t                    *p_clock_sync_max_jitter_tolerance);

PRVFUNC MS_STATUS HandleTerminateClockSync(
    _in_ XCONNECTION     connection_handle,
    _in_ int 	         clock_sync_fd);

PRVFUNC MS_STATUS HandleConfigureChunkInputTpidMonitor(
    _in_ int        chunk_input_fd,
    _in_ uint32_t   pid);

PRVFUNC MS_STATUS HandleAddChunkToChunkInput(
    _in_  int       chunk_input_fd,
    _in_  void     *p_address,
    _in_  int       num_bytes,
    _in_  uint32_t  chunk_id,
    _in_  XBOOL     is_cdi_issue8_supported);

PRVFUNC MS_STATUS HandleAddChunkListToChunkInput(
    _in_ int                            chunk_input_fd,
    _in_ uint32_t 			chunklist_id,
    _in_ uint32_t 			num_chunks,
    _in_ DemuxChunkDescriptorEx* 	chunks);

PRVFUNC MS_STATUS HandleEmptyChunkInputQueue(
    _in_  XCONNECTION connection_handle,
    _in_  int         chunk_input_fd,
    _in_  int         video_decoder_fd,
    _out_ int         *p_flush_res,
    _out_ uint32_t    *p_chunk_id);

PRVFUNC MS_STATUS HandleGetChunkInputEvents(
    _in_  int       chunk_input_fd,
    _out_ int             *p_events,
    _out_ uint32_t        *p_chunk_id,
    _out_ CDISERVER_TPID_DATA  *p_tpid_data);

PRVFUNC MS_STATUS HandleGetChunkInputTPIDMonitorData(
    _in_  int                   chunk_input_fd,
    _out_ CDISERVER_TPID_DATA  *p_tpid_data);

PRVFUNC MS_STATUS HandleEmptyBuffers(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 empty_video_rate_buffer,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 empty_audio_rate_buffer,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 empty_subtitles_rate_buffer,
    _in_  XBOOL                 stop_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd);

PRVFUNC MS_STATUS HandleStartVideoEsFilter(
    _in_  XCONNECTION connection);

PRVFUNC MS_STATUS HandleStopVideoEsFilter(
    _in_  XCONNECTION connection);

PRVFUNC MS_STATUS HandleStartAudioEsFilter(
    _in_  XCONNECTION connection);

PRVFUNC MS_STATUS HandleStopAudioEsFilter(
    _in_  XCONNECTION connection);
PRVFUNC MS_STATUS HandlePrepareSubtitlesDecoder(
        _in_  XCONNECTION         connection_handle,
        _in_  const char  	  *subtitles_decoder_dev_name,
        _out_ int         	  *p_subtitles_decoder_fd);

PRVFUNC MS_STATUS HandleTerminateSubtitlesDecoder(
    _in_  XCONNECTION   connection_handle,
    _in_ XBOOL          stop_subtitles_decoder,
    _in_ int 	    subtitles_decoder_fd);

PRVFUNC MS_STATUS HandleEnableDecodersDiscard(
    _in_  XCONNECTION  connection,
    _in_  int audio_fd,
    _in_  int subtitles_fd);

PRVFUNC MS_STATUS HandleDisableDecodersDiscard(
    _in_  XCONNECTION connection_handle,
    _in_  int audio_fd,
    _in_  int subtitles_fd);

PRVFUNC MS_STATUS HandleSetSpeed(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   speed);

PRVFUNC MS_STATUS HandleSetVideoDecodingMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  CDISERVER_DECODING_MODE decoding_mode);

PRVFUNC MS_STATUS HandleConfigureCodec(
    _in_  XCONNECTION                                   connection_handle,
    _in_  int                                           video_decoder_fd,
    _in_  MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE    codec_configure);

PRVFUNC MS_STATUS HandleSetClockSyncPcrMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_  STREAMING_MODE        streaming_mode,
    _in_  STREAMING_TYPE        streaming_type);

PRVFUNC MS_STATUS HandleSetClockSyncPcrModeWithoutResetESFilter(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_  STREAMING_MODE        streaming_mode);

PRVFUNC MS_STATUS HandleStartDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 start_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 start_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 start_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd);

PRVFUNC MS_STATUS HandleStopDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 ignore_error_video,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 ignore_error_audio,
    _in_  XBOOL                 stop_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd,
    _in_  XBOOL                 ignore_error_subtitles);

PRVFUNC MS_STATUS HandleVideoDecoderInjectDiscontinuity(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   audio_decoder_fd);

PRVFUNC MS_STATUS HandleInjectDiscontinuity(
    _in_  XCONNECTION connection_handle,
    _in_  int                     chunk_input_fd,
    _in_  uint32_t                chunk_id,
    _in_  CDISERVER_DISCONT_TYPE  discont_type,
    _in_  uint32_t                video_pid,
    _in_  uint32_t                audio_pid,
    _in_  CDISERVER_DISCONT_DATA  discont_payload);

PRVFUNC MS_STATUS HandleQueryRateBuffersLevel(
    _in_  XCONNECTION connection_handle,
    _in_  int         video_decoder_fd,
    _in_  int         audio_decoder_fd,
    _out_ XLONG       *p_video_num_bytes,
    _out_ XLONG       *p_video_capacity,
    _out_ XLONG       *p_audio_num_bytes,
    _out_ XLONG       *p_audio_capacity);

PRVFUNC MS_STATUS HandleGetPts(
    _in_  XCONNECTION 	 connection_handle,
    _in_  int         	 video_decoder_fd,
    _in_  int         	 clock_sync_fd,
    _in_  PTS_SOURCE     pts_source,
    _out_ uint32_t    	*p_pts_high,
    _out_ uint32_t    	*p_pts_low);
#ifdef ENABLE_LP64_SUPPORT
PRVFUNC MS_STATUS HandlePrepareRecordDevices(
    _in_  const char     *demux_output_dev_name,
    _in_  intptr_t            demux_output_buffer_size,
    _in_  const char     *remux_dev_name,
    _out_ int  	   	 *p_demux_output_fd,
    _out_ void 	   	 **p_demux_output_mmaped_buffer,
    _out_ int      	 *p_remux_fd,
    _out_ DeviceInstance *p_device_instance);
#else
PRVFUNC MS_STATUS HandlePrepareRecordDevices(
    _in_  const char     *demux_output_dev_name,
#ifdef ENABLE_LP64_SUPPORT
    _in_  uintptr_t            demux_output_buffer_size,
#else
    _in_  int             demux_output_buffer_size,
#endif
    _in_  const char     *remux_dev_name,
    _out_ int  	   	 *p_demux_output_fd,
    _out_ void 	   	 **p_demux_output_mmaped_buffer,
    _out_ int      	 *p_remux_fd,
    _out_ DeviceInstance *p_device_instance);
#endif /* ENABLE_LP64_SUPPORT */
PRVFUNC MS_STATUS HandlePrepareTranscoderAndMuxer(
    _in_  const char     *transcoder_dev_name,
    _in_  size_t            transcoder_buffer_size,
    _in_  const char     *muxer_dev_name,
    _out_ int  	   	     *p_transcoder_fd,
    _out_ void 	   	     **p_transcoder_mmaped_buffer,
    _out_ int      	     *p_muxer_fd,
	_out_ DeviceInstance *p_device_instance);

PRVFUNC MS_STATUS HandlePrepareTranscodingDevices(
    _in_  const char     *audio_encoder_dev_name,
    _in_  const char     *video_encoder_dev_name,

    _out_ int      	     *p_audio_encoder_fd,
    _out_ int      	     *p_video_encoder_fd);

PRVFUNC MS_STATUS HandleGetTranscoderOutputStatus(
    _in_  int     transcoder_fd,
    _in_  bool    perform_eof_check,
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux,
	_out_ CDISERVER_TRANSCODER_METADATA *p_tx_metadata);

PRVFUNC MS_STATUS HandleStartTranscoder(
    _in_  XCONNECTION connection_handle,
    _in_  int         transcoder_fd,
    _in_  int         muxer_fd);

PRVFUNC MS_STATUS HandleStartTranscodingDevices(
    _in_  XCONNECTION connection_handle,
    _in_  int         audio_encoder_fd,
    _in_  int         video_encoder_fd);

PRVFUNC MS_STATUS HandleStopTranscoder(
    _in_  XCONNECTION connection_handle,
    _in_ int transcoder_fd,
    _in_  int         muxer_fd);

PRVFUNC MS_STATUS HandleStopTranscodingDevices(
    _in_  XCONNECTION connection_handle,
    _in_  int         audio_encoder_fd,
    _in_  int         video_encoder_fd);

PRVFUNC MS_STATUS HandleTranscoderOutputFlush(_in_ int    xconnection,
											  _in_ int   transcoder_fd);

PRVFUNC MS_STATUS HandleTranscoderOutputSetThresholdAndSubEvents(
    _in_  int           transcoder_fd,
    _in_  XULONG        push_threshold,
    _in_  int           requested_events);


/*this and below call the same sub-routine, remux just has to be unregistered in some builds, though the separate privates, called by type*/
PRVFUNC MS_STATUS HandleTerminateRecordDevices(
    _in_  int                               demux_output_fd,
    _in_  void                              *demux_output_mmaped_buffer,
    _in_  int                               demux_output_buffer_size,
    _in_  int                               remux_fd);

PRVFUNC MS_STATUS HandleTerminateTranscoderAndMuxer(
    _in_  int                               transcoder_fd,
    _in_  void                              *transcoder_mmaped_buffer,
    _in_  int                               transcoder_buffer_size,
    _in_  int                               muxer_fd);

PRVFUNC MS_STATUS HandleTerminateTranscodingDevices(
    _in_  int                               audio_encoder_fd,
    _in_  int                               video_encoder_fd
);


PRVFUNC MS_STATUS TerminateMuxAndOutputBuffDevices(
    _in_ int     output_buff_fd,
    _in_ void  	*p_mmaped_output_buff,
    _in_ int     output_buff_size,
    _in_ int     mux_fd);


PRVFUNC MS_STATUS HandleRegisterTranscode(void);

#ifdef ENABLE_TRANSCODING
PRVFUNC MS_STATUS HandleReadTranscoderMetadata(
    _in_  int                               transcoder_fd,
    _in_  bool                              perform_eof_check,
	_out_ int                              *p_read_blocks,
	_out_ XI64                             *rx_PTS,
	_out_ XI64                             *tx_PTS,
	_out_ XI64                             *p_offset,
	_out_ XBOOL                            *is_pts_same);
#endif /*ENABLE_TRANSCODING*/

#ifdef MS_ENABLE_DRM_WITH_GPDMA
PRVFUNC MS_STATUS HandlePrepareGPDMADevices(
        _in_  const char    *gpdma_dev_name,
        _in_  char          *gpdma_source_name,
        _in_  char          *gpdma_dest_name,
        _out_ int      	    *p_gpdma_fd,
    uint8_t                 *p_gpdma_num_block_list_max,
    uint8_t                 *p_gpdma_num_block_in_block_list_max,
    uint32_t                *p_gpdma_required_alignment,
    size_t                  *p_gpdma_block_length_max,
    size_t                  *p_gpdma_block_length_min,
    size_t                  *p_gpdma_block_length_step);

PRVFUNC MS_STATUS GetGPDMACaps(
    int     *p_gpdma_fd,
    uint8_t *p_gpdma_num_block_list_max,
    uint8_t *p_gpdma_num_block_in_block_list_max,
    uint32_t *p_gpdma_required_alignment,
    size_t  *p_gpdma_block_length_max,
    size_t  *p_gpdma_block_length_min,
    size_t  *p_gpdma_block_length_step);

PRVFUNC MS_STATUS HandleTerminateGPDMADevices(
        _in_ int   gpdma_fd);

PRVFUNC MS_STATUS HandleSubscribeGPDMAEvents(
        _in_  int gpdma_fd,
        _in_  int  requested_events);


PRVFUNC MS_STATUS HandleAddChannelListGPDMA(
        _in_  int 			 gpdma_fd,
        _in_  GPDMAChannelListAddBlock 	*channel_list,
	_in_ FLUSH_INFO   		*p_flush_info);

PRVFUNC MS_STATUS HandleGPDMAEvents(
        _in_  int gpdma_fd,
        _out_ int *events);
PRVFUNC MS_STATUS HandleRegisterGPDMA(void);
PRVFUNC void HandleRegisterGPDMADevices(void);
PRVFUNC void HandleRegisterGPDMAChannels(void);
#endif

#if defined(MS_ENABLE_DRM)  || defined(DRM_MS_PLAYREADY)
PRVFUNC MS_STATUS HandleAllocateCMD(
        _in_ const char 	*cmd_dev_name,
#ifdef ENABLE_LP64_SUPPORT
	_in_ size_t length,
#else
	_in_ uint32_t length,
#endif
        _in_ uint32_t 		 alignment,
        _out_ void ** 		 address,
		_out_ uint32_t 		*actual_length,
        _out_ int 		*cmd_fd,
		_out_ DeviceInstance 	*p_device_instance,
        _out_ uint32_t 		*p_memory_type);

PRVFUNC MS_STATUS GetCMDCaps(
        _in_ int        p_cmd_fd,
        _out_ uint32_t 	*features,
        _out_ size_t	*bufferSizeMax,
        _out_ size_t	*bufferAlignment,
        _out_ uint32_t 	*memoryType) ;

PRVFUNC MS_STATUS HandleDeallocateCMD(
        _in_  int                    cmd_fd,
        _in_  void                	*mmaped_buffer_address,
        _in_  int                 	 buffer_size);

PRVFUNC MS_STATUS HandleRegisterCMD(void);

#endif /* MS_ENABLE_DRM   || DRM_MS_PLAYREADY*/

#if defined(MS_ENABLE_DRM_WITH_GPDMA)
#if !defined(ENABLE_STREAM_FROM_NETWORK) || defined(MS_TEST_HOOKS_ENABLED)
PRVFUNC MS_STATUS HandleRegisterGPDMA(void);
PRVFUNC void HandleRegisterGPDMADevices(void);
PRVFUNC void HandleRegisterGPDMAChannels(void);
#endif
#endif //MS_ENABLE_DRM_WITH_GPDMA

#ifdef ENABLE_IPTV_LIVE
PRVFUNC MS_STATUS HandleRegisterIPTVInput(void);
#endif

PRVFUNC MS_STATUS HandleDemuxOutputSetThresholdAndSubEvents(
    _in_  int                                  demux_output_fd,
#ifdef ENABLE_LP64_SUPPORT
    _in_  uintptr_t                        push_threshold,
#else
    _in_  XULONG                               push_threshold,
#endif
    _in_  int                                  requested_events);

PRVFUNC MS_STATUS HandleStartRemux(
    _in_  XCONNECTION connection_handle,
    _in_  int         remux_fd);

PRVFUNC MS_STATUS HandleStopRemux(
    _in_  XCONNECTION connection_handle,
    _in_  int         remux_fd);

PRVFUNC MS_STATUS HandleGetDemuxOutputStatus(
    _in_  int     demux_output_fd,
    _out_ int    *p_events,
#ifdef ENABLE_LP64_SUPPORT
    _out_ off_t *p_offset,
    _out_ size_t *p_length,
    _out_ size_t *p_length_aux);
#else
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux);
#endif


PRVFUNC MS_STATUS HandleDemuxOutputReleaseChunk(
    _in_  int     demux_output_fd,
#ifdef ENABLE_LP64_SUPPORT
    _in_  uintptr_t  bytes_to_release,
#else
    _in_  XULONG  bytes_to_release,
#endif
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux);

PRVFUNC MS_STATUS HandleCleanDemuxOutputBuffer(
    _in_  int     demux_output_fd);

//#ifdef FUSION_TRANSCODING_SUPPORTED
PRVFUNC MS_STATUS HandleTranscodeOutputReleaseChunk(
    _in_  int     transcoder_fd,
    _in_  XULONG  bytes_to_release,
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux);
//#endif /*FUSION_TRANSCODING_SUPPORTED*/
PRVFUNC MS_STATUS HandleSubscribeVideoDecoderEvents(
    _in_  XCONNECTION connection_handle,
    _in_  int         video_decoder_fd,
    _in_ int                 video_decoder_events);

PRVFUNC MS_STATUS HandleSubscribeAudioDecoderEvents(
    _in_ XCONNECTION         connection_handle,
    _in_ int                 audio_decoder_fd,
    _in_ int                 audio_decoder_events);

PRVFUNC MS_STATUS HandleUpdateVideoDecoderMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        video_decoder_fd,
    _in_ int                        video_decoder_old_events,
    _in_ int                        video_decoder_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data);

PRVFUNC MS_STATUS HandleUpdateAudioDecoderMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        audio_decoder_fd,
    _in_ int                        audio_decoder_old_events,
    _in_ int                        audio_decoder_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data);

PRVFUNC MS_STATUS HandleUpdateMuxerMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        muxer_fd,
    _in_ int                        muxer_old_events,
    _in_ int                        muxer_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data);


#ifdef ENABLE_DYNAMIC
PRVFUNC MS_STATUS HandleMPMNotifYOffset(
    _in_  XCONNECTION               connection_handle,
    _in_  XI64                      offset);
PRVFUNC MS_STATUS HandleMPMNotifySubstitutionComplete(
    _in_  XCONNECTION               connection_handle);
PRVFUNC MS_STATUS HandleMPMNotifySubstitutionAborted(
    _in_  XCONNECTION               connection_handle);
PRVFUNC MS_STATUS HandleEspSelectSource(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio);

PRVFUNC MS_STATUS HandleEspSetProcessUntil(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data);

PRVFUNC MS_STATUS HandleEspSetProcessFrom(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data);

PRVFUNC MS_STATUS HandleEspReset(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio);

PRVFUNC MS_STATUS HandleClockSyncSetAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  XI64                        pts,
    _in_  MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback,
    _in_  void                       *p_user_data,
    _out_ XULONG                     *p_handle);

PRVFUNC MS_STATUS HandleClockSyncCancelAlarm(
    _in_ XCONNECTION connection_handle,
    _in_ XULONG      alarm_handle);

#endif /* ENABLE_DYNAMIC */

PRVFUNC void HandlePrintDeviceDebug(void);

PRVFUNC MS_STATUS HandleGetVideoDecoderEvents(
    _in_  XCONNECTION connection_handle,
    _in_  int         video_decoder_fd,
    _out_ int         *p_events);

PRVFUNC MS_STATUS HandleGetAudioDecoderEvents(
    _in_  XCONNECTION connection_handle,
    _in_  int         audio_decoder_fd,
    _out_ int         *p_events);

#if VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
PRVFUNC void ValidateMpegTsChunk(
    _in_ uint32_t chunk_id,
    _in_ size_t  length,
    _in_ void   *p_chunk);
#endif /* VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE */

PRVFUNC const char* CdiServerRequestToString(REQUEST_TYPE request);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC void PrintProcfsDebug(
    _in_ char *p_device_path);

#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
PRVFUNC void PrintKernelDebug(void);
#endif

/* handles setting the wma extra data*/
PRVFUNC int HandleSetWmaExtraData(
    XCONNECTION   connection_handle,
    void          *p_wma_extra_data,
    uint32_t      p_wma_extra_data_size);

PRVFUNC MS_STATUS  HandleQueryEndianesSupported(XCONNECTION connection_handle, uint32_t *endianes_supported);

#ifdef MS_ENABLE_USB_CAM_LIVE
PRVFUNC MS_STATUS HandleDVBCI_CTRL_Open(REQUEST* req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_Terminate(REQUEST* req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_Configure(REQUEST *req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_InputChunkAdd(REQUEST* req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_GetEventsStatus(REQUEST* req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_OutputChunkListRelease(REQUEST* req, RESPONSE* res);
PRVFUNC MS_STATUS HandleDVBCI_CTRL_InputChunkAbort(REQUEST* req, RESPONSE* res);

#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS CDISERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_Init");

    XDEBUG_TRACE3_0("IN");

    /* lock the semaphore so that the background thread will block until the
       BgThreadMsgQhandle is valid */
    MS_PORT_CreateSemaphore(&CdiServerSem, 0);

    MS_PORT_CreateThread (
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_CDI_WT),
	CdiServerThread,
	E_MS_PORT_THREAD_TYPE_CDI_WT,
	XTRUE, /* create a msg_q */
	&BgThreadMsgQhandle);

    MS_PORT_ReleaseSemaphore(CdiServerSem);


#if defined(WRITE_CHUNK_INPUT_CHUNKS_TO_DISK) || defined(WRITE_DVBCI_INPUT_CHUNKS_TO_DISK)
    int WCTD_i;
    for(WCTD_i=0; WCTD_i < WCTD_MAP_LEN; WCTD_i++)
    {
        WCTD_fd_2_file_map[WCTD_i].dev_fd = 0;
        WCTD_fd_2_file_map[WCTD_i].p_file = NULL;
    }
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK || WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */

    /* this call will block until thread is up */
    INITERM_ThreadCreated("cdi_server_thread");

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void CDISERVER_CallMeNow(
    _in_  CDI_SERVER_CALL_ME_NOW_FUNC   p_func,
    _in_  void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_CallMeNow");
    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_CALL_ME_NOW;
    request.data.call_me_now_data.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareChunkInput(
    _in_  const char                    *chunk_input_dev_name,
    _in_  int                           buffer_size,
    _in_  int                           packet_size,
    _in_  uint32_t                      max_queue_size_supported,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareChunkInput");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_CHUNK_INPUT;
    request.data.prepare_chunk_input_data.chunk_input_dev_name =
	chunk_input_dev_name;
    request.data.prepare_chunk_input_data.buffer_size = buffer_size;
    request.data.prepare_chunk_input_data.packet_size = packet_size;

    request.data.prepare_chunk_input_data.max_queue_size_supported =
	max_queue_size_supported;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_MmapChunkInput(
    _in_  int                    chunk_input_dev_fd,
    _in_  int                    buffer_size,
    _in_  XBOOL                  get_device_instance,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_MmapChunkInput");

    REQUEST request;

    XDEBUG_TRACE1_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_MMAP_CHUNK_INPUT;
    request.data.mmap_chunk_input_data.chunk_input_dev_fd = chunk_input_dev_fd;
    request.data.mmap_chunk_input_data.buffer_size = buffer_size;
    request.data.mmap_chunk_input_data.get_device_instance = get_device_instance;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_UnmapChunkInput(
    _in_  int                 chunk_input_fd,
    _in_  void                *mmaped_buffer_address,
    _in_  int                 buffer_size,
    _in_  CDI_SERVER_NFY_FUNC p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_UnmapChunkInput");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_UNMAP_CHUNK_INPUT;
    request.p_func = p_func;
    request.data.unmap_chunk_input_data.chunk_input_fd =
	chunk_input_fd;
    request.data.unmap_chunk_input_data.mmaped_buffer_address =
	mmaped_buffer_address;
    request.data.unmap_chunk_input_data.buffer_size = buffer_size;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateChunkInput(
    _in_  int                 chunk_input_fd,
    _in_  CDI_SERVER_NFY_FUNC p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateChunkInput");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT;
    request.p_func = p_func;
    request.data.terminate_chunk_input_data.chunk_input_fd =
	chunk_input_fd;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareVideoDecoder(
    _in_  XCONNECTION                 connection_handle,
    _in_  const char                 *video_decoder_dev_name,
    _in_  ITEM_VIDEO_ENCODING_TYPE    encoding_type,
    _in_  XBOOL                       is_cdi_issue8_supported,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareVideoDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_VIDEO_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.prepare_video_decoder_data.connection_handle =
	connection_handle;
    request.data.prepare_video_decoder_data.video_decoder_dev_name =
	video_decoder_dev_name;
    request.data.prepare_video_decoder_data.encoding_type =
	encoding_type;
    request.data.prepare_video_decoder_data.is_cdi_issue8_supported =
	is_cdi_issue8_supported;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateVideoDecoder(
    _in_  XCONNECTION            connection_handle ,
    _in_  XBOOL                  stop_video_decoder,
    _in_  int                    video_decoder_fd,
    _in_  XBOOL                  is_video_decoder_support_enhanced_modes,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateVideoDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.terminate_video_decoder_data.connection_handle =
	connection_handle;
    request.data.terminate_video_decoder_data.stop_video_decoder =
	stop_video_decoder;
    request.data.terminate_video_decoder_data.video_decoder_fd =
	video_decoder_fd;
    request.data.terminate_video_decoder_data.is_video_decoder_support_enhanced_modes =
	is_video_decoder_support_enhanced_modes;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareAudioDecoder(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *audio_decoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareAudioDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_AUDIO_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.prepare_audio_decoder_data.connection_handle =
	connection_handle;
    request.data.prepare_audio_decoder_data.audio_decoder_dev_name =
	audio_decoder_dev_name;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateAudioDecoder(
    _in_  XCONNECTION            connection_handle,
    _in_  XBOOL                  stop_audio_decoder,
    _in_  int                    audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateAudioDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.terminate_audio_decoder_data.connection_handle =
	connection_handle;
    request.data.terminate_audio_decoder_data.stop_audio_decoder =
	stop_audio_decoder;
    request.data.terminate_audio_decoder_data.audio_decoder_fd =
	audio_decoder_fd;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareSubtitlesDecoder(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *subtitles_decoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareSubtitlesDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.prepare_audio_decoder_data.connection_handle =
	connection_handle;
    request.data.prepare_subtitles_decoder_data.subtitles_decoder_dev_name =
	subtitles_decoder_dev_name;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateSubtitlesDecoder(
    _in_  XCONNECTION            connection_handle,
    _in_  XBOOL                  stop_subtitles_decoder,
    _in_  int                    subtitles_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateSubtitlesDecoder");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.terminate_subtitles_decoder_data.connection_handle =
	connection_handle;
    request.data.terminate_subtitles_decoder_data.stop_subtitles_decoder =
	stop_subtitles_decoder;
    request.data.terminate_subtitles_decoder_data.subtitles_decoder_fd =
	subtitles_decoder_fd;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareClockSync(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *clock_sync_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareClockSync");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_CLOCK_SYNC;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.prepare_clock_sync_data.connection_handle =
	connection_handle;
    request.data.prepare_clock_sync_data.clock_sync_dev_name =
	clock_sync_dev_name;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateClockSync(
    _in_  XCONNECTION            connection_handle,
    _in_  int                    clock_sync_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateClockSync");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.terminate_clock_sync_data.connection_handle =
	connection_handle;
    request.data.terminate_clock_sync_data.clock_sync_fd =
	clock_sync_fd;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_ConfigChunkInputTpidMonitor(
    _in_  int  	  		 chunk_input_fd,
    _in_  uint32_t               pid,
    _in_  CDI_SERVER_NFY_FUNC 	 p_func,
    _in_  void                	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ConfigChunkInputTpidMonitor");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR;
    request.data.chunk_input_config_tpmonitor_data.chunk_input_fd = chunk_input_fd;
    request.data.chunk_input_config_tpmonitor_data.pid = pid;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_AddChunkToChunkInput(
    _in_ int  	  		 chunk_input_fd,
    _in_ void 	  		*p_address,
    _in_ unsigned int  	  	 num_bytes,
    _in_ uint32_t             	 chunk_id,
    _in_ XBOOL                   is_cdi_issue8_supported,
    _in_  CDI_SERVER_NFY_FUNC 	 p_func,
    _in_  void                	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_AddChunkToChunkInput");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT;
    request.data.add_chunk_to_chunk_input_data.chunk_input_fd = chunk_input_fd;
    request.data.add_chunk_to_chunk_input_data.p_address = p_address;
    request.data.add_chunk_to_chunk_input_data.num_bytes = num_bytes;
    request.data.add_chunk_to_chunk_input_data.chunk_id = chunk_id;
    request.data.add_chunk_to_chunk_input_data.is_cdi_issue8_supported
	= is_cdi_issue8_supported;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}
/*===========================================================================*/
PUBFUNC void CDISERVER_AddChunkListToChunkInput(
    _in_ int  	  		 chunk_input_fd,
    _in_ uint32_t  		 chunklist_id,
    _in_ uint32_t  	  	 num_chunks,
    _in_ DemuxChunkDescriptorEx* chunks,
    _in_ CDI_SERVER_NFY_FUNC 	 p_func,
    _in_ void                	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_AddChunkListToChunkInputQ");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT;
    request.data.add_chunk_list_to_chunk_input_data.chunk_input_fd = chunk_input_fd;
    request.data.add_chunk_list_to_chunk_input_data.chunklist_id = chunklist_id;
    request.data.add_chunk_list_to_chunk_input_data.num_chunks = num_chunks;
    request.data.add_chunk_list_to_chunk_input_data.chunks = chunks;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EmptyChunkInputQueue(
    _in_ XCONNECTION          connection_handle,
    _in_ int  	              chunk_input_fd,
    _in_ int                  video_decoder_fd,
    _in_ CDI_SERVER_NFY_FUNC  p_func,
    _in_ void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EmptyChunkInputQueue");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.empty_chunk_input_queue_data.connection_handle = connection_handle;
    request.data.empty_chunk_input_queue_data.chunk_input_fd = chunk_input_fd;
    request.data.empty_chunk_input_queue_data.video_decoder_fd = video_decoder_fd;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_GetChunkInputEvents(
    _in_  int		      chunk_input_fd,
    _in_  CDI_SERVER_NFY_FUNC p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetChunkInputEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.get_chunk_input_events_data.chunk_input_fd = chunk_input_fd;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_EmptyBuffers(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL               	empty_video_rate_buffer,
    _in_  XBOOL               	stop_video_decoder,
    _in_  int                 	video_decoder_fd,
    _in_  XBOOL               	empty_audio_rate_buffer,
    _in_  XBOOL               	stop_audio_decoder,
    _in_  int                 	audio_decoder_fd,
    _in_  XBOOL               	empty_subtitles_rate_buffer,
    _in_  XBOOL               	stop_subtitles_decoder,
    _in_  int                 	subtitles_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC 	p_func,
    _in_  void                	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EmptyBuffers");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_EMPTY_BUFFERS;
    request.data.empty_buffers_data.connection_handle = connection_handle;
    request.data.empty_buffers_data.empty_video_rate_buffer = empty_video_rate_buffer;
    request.data.empty_buffers_data.stop_video_decoder = stop_video_decoder;
    request.data.empty_buffers_data.video_decoder_fd = video_decoder_fd;
    request.data.empty_buffers_data.empty_audio_rate_buffer = empty_audio_rate_buffer;
    request.data.empty_buffers_data.stop_audio_decoder = stop_audio_decoder;
    request.data.empty_buffers_data.audio_decoder_fd = audio_decoder_fd;
    request.data.empty_buffers_data.empty_subtitles_rate_buffer = empty_subtitles_rate_buffer;
    request.data.empty_buffers_data.stop_subtitles_decoder = stop_subtitles_decoder;
    request.data.empty_buffers_data.subtitles_decoder_fd = subtitles_decoder_fd;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StartVideoESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartVideoESFilter");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_START_VIDEO_ES_FILTER;
    request.data.start_video_es_filter_data.connection = connection;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StopVideoESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StopVideoESFilter");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER;
    request.data.stop_video_es_filter_data.connection = connection;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_StartAudioESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartAudioESFilter");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_START_AUDIO_ES_FILTER;
    request.data.start_audio_es_filter_data.connection = connection;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StopAudioESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StopAudioESFilter");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER;
    request.data.stop_audio_es_filter_data.connection = connection;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EnableDecodersDiscard(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   audio_fd,
    _in_  int                   subtitles_fd,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EnableDecodersDiscard");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD;
    request.data.enable_decoders_discard_data.connection_handle =
            connection_handle;
    request.data.enable_decoders_discard_data.audio_fd = audio_fd;
    request.data.enable_decoders_discard_data.subtitles_fd = subtitles_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_DisableDecodersDiscard(
        _in_  XCONNECTION           connection_handle,
        _in_  int                   audio_fd,
        _in_  int                   subtitles_fd,
        _in_  CDI_SERVER_NFY_FUNC   p_func,
        _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DisableDecodersDiscard");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD;
    request.data.enable_decoders_discard_data.connection_handle =
            connection_handle;
    request.data.enable_decoders_discard_data.audio_fd = audio_fd;
    request.data.enable_decoders_discard_data.subtitles_fd = subtitles_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_SetSpeed(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   speed,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_SetVideoDecoderSpeed");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED;
    request.data.set_speed_data.connection_handle = connection_handle;
    request.data.set_speed_data.video_decoder_fd = video_decoder_fd;
    request.data.set_speed_data.speed = speed;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_SetVideoDecodingMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  const CDISERVER_DECODING_MODE   *p_decoding_mode,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_SetVideoDecodingMode");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE;
    request.data.set_video_decoding_mode_data.connection_handle = connection_handle;
    request.data.set_video_decoding_mode_data.video_decoder_fd = video_decoder_fd;
    request.data.set_video_decoding_mode_data.decoding_mode = *p_decoding_mode;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_VideoDecoderConfigureCodec(
    _in_  XCONNECTION                                 connection_handle,
    _in_  int                                         video_decoder_fd,
    _in_  MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE *codec_configure,
    _in_  CDI_SERVER_NFY_FUNC                         p_func,
    _in_  void                                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_VideoDecoderConfigureCodec");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC;
    request.data.configure_codec_data.connection_handle = connection_handle;
    request.data.configure_codec_data.video_decoder_fd = video_decoder_fd;
    request.data.configure_codec_data.codec_configure = *codec_configure;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncConfigurePcrMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_ STREAMING_MODE         streaming_mode,
    _in_ STREAMING_TYPE         streaming_type,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ClockSyncConfigurePcrMode");

    REQUEST request;

    XDEBUG_TRACE1_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE;
    request.data.set_clock_sync_pcr_mode_data.connection_handle = connection_handle;
    request.data.set_clock_sync_pcr_mode_data.clock_sync_fd = clock_sync_fd;
    request.data.set_clock_sync_pcr_mode_data.pcr_mode = pcr_mode;
    request.data.set_clock_sync_pcr_mode_data.jitter_tolerance = jitter_tolerance;
    request.data.set_clock_sync_pcr_mode_data.streaming_mode = streaming_mode;
    request.data.set_clock_sync_pcr_mode_data.streaming_type = streaming_type;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncConfigurePcrModeWithoutResetESFilter(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_ STREAMING_MODE         streaming_mode,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ClockSyncConfigurePcrModeWithoutResetESFilter");

    REQUEST request;

    XDEBUG_TRACE1_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER;
    request.data.set_clock_sync_pcr_mode_data.connection_handle = connection_handle;
    request.data.set_clock_sync_pcr_mode_data.clock_sync_fd = clock_sync_fd;
    request.data.set_clock_sync_pcr_mode_data.pcr_mode = pcr_mode;
    request.data.set_clock_sync_pcr_mode_data.jitter_tolerance = jitter_tolerance;
    request.data.set_clock_sync_pcr_mode_data.streaming_mode = streaming_mode;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_StartDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 start_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 start_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 start_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartDecoders");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_START_DECODERS;
    request.data.start_decoders_data.connection_handle = connection_handle;
    request.data.start_decoders_data.start_video_decoder = start_video_decoder;
    request.data.start_decoders_data.video_decoder_fd = video_decoder_fd;
    request.data.start_decoders_data.start_audio_decoder = start_audio_decoder;
    request.data.start_decoders_data.audio_decoder_fd = audio_decoder_fd;
    request.data.start_decoders_data.start_subtitles_decoder = start_subtitles_decoder;
    request.data.start_decoders_data.subtitles_decoder_fd = subtitles_decoder_fd;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_StopDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 ignore_error_video,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 ignore_error_audio,
    _in_  XBOOL                 stop_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd,
    _in_  XBOOL                 ignore_error_subtitles,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StopDecoders");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_STOP_DECODERS;
    request.data.stop_decoders_data.connection_handle  = connection_handle ;
    request.data.stop_decoders_data.stop_video_decoder = stop_video_decoder;
    request.data.stop_decoders_data.video_decoder_fd = video_decoder_fd;
    request.data.stop_decoders_data.ignore_error_video = ignore_error_video;
    request.data.stop_decoders_data.stop_audio_decoder = stop_audio_decoder;
    request.data.stop_decoders_data.audio_decoder_fd = audio_decoder_fd;
    request.data.stop_decoders_data.ignore_error_audio = ignore_error_audio;
    request.data.stop_decoders_data.stop_subtitles_decoder = stop_subtitles_decoder;
    request.data.stop_decoders_data.subtitles_decoder_fd = subtitles_decoder_fd;
    request.data.stop_decoders_data.ignore_error_subtitles = ignore_error_subtitles;

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_GetVideoDecoderEvents(
    _in_ XCONNECTION                connection_handle,
    _in_ int                        video_decoder_fd,
    _in_ CDI_SERVER_NFY_FUNC        p_func,
    _in_ void                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetVideoDecoderEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS;
    request.data.get_decoder_events_data.connection_handle =
	connection_handle;
    request.data.get_decoder_events_data.decoder_fd = video_decoder_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_GetAudioDecoderEvents(
    _in_ XCONNECTION                connection_handle,
    _in_ int                        audio_decoder_fd,
    _in_ CDI_SERVER_NFY_FUNC        p_func,
    _in_ void                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetAudioDecoderEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS;
    request.data.get_decoder_events_data.connection_handle =
	connection_handle ;
    request.data.get_decoder_events_data.decoder_fd = audio_decoder_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_VideoDecoderInjectDiscontinuity(
    _in_  XCONNECTION               connection_handle,
    _in_  int 		       	    video_decoder_fd,
    _in_  int 		       	    audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_VideoDecoderInjectDiscontinuity");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY;
    request.data.inject_video_discontinuity_data.connection_handle =
	connection_handle;
    request.data.inject_video_discontinuity_data.video_decoder_fd =
	video_decoder_fd;
    request.data.inject_video_discontinuity_data.audio_decoder_fd =
	audio_decoder_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_InjectDiscontinuity(
    _in_  XCONNECTION             connection_handle,
    _in_  int                     chunk_input_fd,
    _in_  uint32_t                chunk_id,
    _in_  CDISERVER_DISCONT_TYPE  discont_type,
    _in_  uint32_t                video_pid,
    _in_  uint32_t                audio_pid,
    _in_  const void               *p_discontinuity_payload,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_InjectDiscontinuity");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_INJECT_DISCONTINUITY;
    request.data.inject_discontinuity_data.connection_handle = connection_handle;
    request.data.inject_discontinuity_data.chunk_input_fd = chunk_input_fd;
    request.data.inject_discontinuity_data.chunk_id = chunk_id;
    request.data.inject_discontinuity_data.discontinuity_type = discont_type;
    request.data.inject_discontinuity_data.video_pid = video_pid;
    request.data.inject_discontinuity_data.audio_pid = audio_pid;

    switch(discont_type)
    {
	case E_CDISERVER_DISCONT_TYPE_STREAM:
	case E_CDISERVER_DISCONT_TYPE_REVERSE:
	    /* no payload required */
	    break;
	case E_CDISERVER_DISCONT_TYPE_SPLICE:
#ifdef ENABLE_DYNAMIC
	    memcpy(&request.data.inject_discontinuity_data.discontinuity_payload.splice,
		   p_discontinuity_payload,
		   sizeof(DemuxChunkSpliceInfo));
	    break;
#endif
	case E_CDISERVER_DISCONT_TYPE_INVALID:
	case E_CDISERVER_DISCONT_TYPE_LAST:
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- invalid discontinuity type to inject");
	    break;
    }

    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_QueryRateBuffersLevel(
    _in_  XCONNECTION               connection_handle,
    _in_  int                       video_decoder_fd,
    _in_  int                       audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_QueryRateBuffersLevel");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL;
    request.data.query_rate_buffers_level_data.connection_handle =
	connection_handle;
    request.data.query_rate_buffers_level_data.video_decoder_fd  =
	video_decoder_fd;
    request.data.query_rate_buffers_level_data.audio_decoder_fd  =
	audio_decoder_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_GetPts(
    _in_  XCONNECTION               connection_handle,
    _in_  int                       clock_sync_fd,
    _in_  int                       video_decoder_fd,
    _in_  PTS_SOURCE                pts_source,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetPts");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_PTS;
    request.data.get_pts_data.connection_handle = connection_handle;
    request.data.get_pts_data.clock_sync_fd = clock_sync_fd;
    request.data.get_pts_data.video_decoder_fd = video_decoder_fd;
    request.data.get_pts_data.pts_source = pts_source;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}
/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareOutputDevices(
    _in_  MS_DEVICE_TYPE                       output_dev_type,
    _in_  const char                           *output_dev_name,
    _in_  int                                  output_buffer_size,
    _in_  const char                           *mux_dev_name,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareOutputDevices");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_OUTPUT;
	request.data.prepare_output_data.output_dev_type =
		output_dev_type;
    request.data.prepare_output_data.output_dev_name =
		output_dev_name;
    request.data.prepare_output_data.output_buffer_size =
		output_buffer_size;
    request.data.prepare_output_data.mux_dev_name = mux_dev_name;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}
PUBFUNC void CDISERVER_PrepareTranscodingDevices(
    _in_  const char                           *audio_encoder_dev_name,
    _in_  const char                           *video_encoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareOutputDevices");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_TRANSCODING;
    request.data.prepare_transcoding_data.audio_encoder_dev_name = audio_encoder_dev_name;
    request.data.prepare_transcoding_data.video_encoder_dev_name = video_encoder_dev_name;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

#ifdef ENABLE_TRANSCODING
PUBFUNC void CDISERVER_ReadTOBMetadata(
	_in_ int                                  transcoder_fd,
	_in_ int                                  num_blocks,
	_in_ CDI_SERVER_NFY_FUNC                  p_func,
	_in_ void                                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ReadTOBMetadata");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TRANSCODER_READ_METADATA;
    request.data.read_transcoder_metadata.transcoder_fd = transcoder_fd;
    request.data.read_transcoder_metadata.num_blocks = num_blocks;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}
#endif /*ENABLE_TRANSCODING*/

#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)

//TODO: temp implementation
PUBFUNC	void CDISERVER_AllocateCMD(
        _in_ const char *cmd_dev_name,
#ifdef ENABLE_LP64_SUPPORT
	_in_ size_t length,
#else
	_in_ uint32_t length,
#endif
        _in_ uint32_t alignment,
        _in_ CDI_SERVER_NFY_FUNC              p_func,
        _in_ void                            *p_user_data)
{

    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PreparedCMDDevice");
    REQUEST request;

    /* warn just for debug */
    XDEBUG_WARN1_3("params: cmd_dev_name = %s, length = %d, alignment = %d", cmd_dev_name, length, alignment);

    /* craete the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ALLOCATE_CMD;
    request.data.cmd_allocate_data.cmd_dev_name =
            cmd_dev_name;
    request.data.cmd_allocate_data.dev_name_length =
            strlen(cmd_dev_name);
    request.data.cmd_allocate_data.buffer_lenght = length;
    request.data.cmd_allocate_data.alignment =
            alignment;

    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);

    //  E_REQUEST_TYPE_DEALLOCATE_CMD

}

PUBFUNC	void CDISERVER_DeallocateCMD(
        _in_ int                    cmd_fd,
        _in_  void                	*mmaped_cmd_buffer_address,
        _in_  int                 	 cmd_buffer_size,
        _in_ CDI_SERVER_NFY_FUNC     p_func,
        _in_ void                   *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PreparedCMDDevice");
    REQUEST request;
    XDEBUG_TRACE3_0("in");

    /* craete the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_DEALLOCATE_CMD;
    request.data.cmd_deallocate_data.mmaped_buffer_address =
            mmaped_cmd_buffer_address;

    request.data.cmd_deallocate_data.buffer_size =
            cmd_buffer_size;
    request.data.cmd_deallocate_data.cmd_fd =
            cmd_fd;

    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);

}

PUBFUNC void CDI_SERVER_RegisterCMD(
        _in_ CDI_SERVER_NFY_FUNC              p_func,
        _in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SERVER_RegisterCMD");
    XDEBUG_TRACE3_0("in");
    REQUEST request;

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_CMD_REGISTER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);

}
#endif

#if defined(MS_ENABLE_DRM_WITH_GPDMA)
PUBFUNC void CDISERVER_PrepareGPDMADevices(
        _in_ const char                      *gpdma_dev_name,
        _in_ char                            *gpdma_source_name,
        _in_ char                            *gpdma_dest_name,
        _in_ CDI_SERVER_NFY_FUNC              p_func,
        _in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrepareGPDMADevices");
    REQUEST request;
    XDEBUG_TRACE3_0("in");

    /* craete the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PREPARE_GPDMA;
    request.data.prepare_gpdma_data.gpdma_dev_name =
            gpdma_dev_name;
    request.data.prepare_gpdma_data.gpdma_source_name =
            gpdma_source_name;
    request.data.prepare_gpdma_data.gpdma_dest_name =
            gpdma_dest_name;

    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_GPDMASubscribeEvents(
        _in_ int                             gpdma_fd,
        _in_ int                             requested_events,
        _in_ CDI_SERVER_NFY_FUNC              p_func,
        _in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GPDMASubcribeEvents");
    REQUEST request;
    XDEBUG_TRACE3_0("in");
    request.type = E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS;
    request.data.gpdma_subscribe_events.gpdma_fd =
            gpdma_fd;
    request.data.gpdma_subscribe_events.requested_events =
            requested_events;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_TerminateGPDMADevices(
        _in_ int                             gpdma_fd,
        _in_ CDI_SERVER_NFY_FUNC             p_func,
        _in_ void                            *p_user_data)
{

    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateGPDMADevices");
    REQUEST request;
    XDEBUG_TRACE3_0("in");

    /* create the request and set it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_GPDMA;
    request.p_func = p_func;
    request.data.terminate_gpdma_data.gpdma_fd = gpdma_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_StartGPDMAChannelList(
        _in_ int                         gpdma_fd,
        _in_ GPDMAChannelListAddBlock   *channel_list,
		_in_ FLUSH_INFO   		*p_flush_info,
        _in_ CDI_SERVER_NFY_FUNC         p_func,
        _in_ void                       *p_user_data)
{

    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartGPDMAChannelList");
    REQUEST request;
    XDEBUG_TRACE1_0("in");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST;
    request.p_func = p_func;
    request.data.gpdma_add_list.gpdma_fd = gpdma_fd;
    request.data.gpdma_add_list.channel_list = channel_list;
    request.data.gpdma_add_list.flush_info = *p_flush_info;

    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_GetGPDMAEvent(
        _in_ int                             gpdma_fd,
        _in_ CDI_SERVER_NFY_FUNC             p_func,
        _in_ void                            *p_user_data)
{

    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetGPDMAEvevnt");
    XDEBUG_TRACE3_0("in");
    REQUEST request;

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GPDMA_GET_EVENTS;
    request.p_func = p_func;
    request.data.gpdma_get_events.gpdma_fd = gpdma_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDI_SERVER_RegisterGPDMA(
        _in_ CDI_SERVER_NFY_FUNC              p_func,
        _in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SERVER_RegisterGPDMA");
    XDEBUG_TRACE3_0("in");
    REQUEST request;

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GPDMA_REGISTER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);

}


#endif  //MS_ENABLE_DRM_WITH_GPDMA

PUBFUNC void CDI_SERVER_RegisterTranscodingDevices(
	_in_ CDI_SERVER_NFY_FUNC              p_func,
	_in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_SERVER_RegisterTranscodingDevices");
    XDEBUG_TRACE3_0("in");
    REQUEST request;

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


PUBFUNC void CDISERVER_RegisterIPTVInput(
    _in_ CDI_SERVER_NFY_FUNC              p_func,
    _in_ void                            *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_RegisterIPTVInput");
    XDEBUG_TRACE3_0("in");
    REQUEST request;

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_IPTV_INPUT_REGISTER;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);

}


/*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_OutputSetThresholdAndSubEvents(
	MS_DEVICE_TYPE                             dev_type,
    _in_  int                                  output_fd,
    _in_  XULONG                               push_threshold,
    _in_  int                                  requested_events,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_OutputSetThresholdAndSubEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS;
	request.data.set_output_threshold_data.output_dev_type = dev_type;
    request.data.set_output_threshold_data.output_fd = output_fd;
    request.data.set_output_threshold_data.push_threshold = push_threshold;
    request.data.set_output_threshold_data.requested_events = requested_events;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StartOutput(
	_in_  MS_DEVICE_TYPE              output_dev_type,
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         output_fd,
    _in_  int                         mux_fd,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                        *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartOutput");

    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_START_OUTPUT;
    request.p_func = p_func;
	request.data.start_output_data.output_dev_type = output_dev_type;
    request.data.start_output_data.connection_handle = connection_handle;
    request.data.start_output_data.output_fd = output_fd;
    request.data.start_output_data.mux_fd = mux_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StartTranscodingDevices(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         audio_encoder_fd,
    _in_  int                         video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                        *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StartTranscodingDevices");

    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_START_TRANSCODING_DEVICES;
    request.p_func = p_func;
    request.data.start_transcoding_devices_data.connection_handle = connection_handle;
    request.data.start_transcoding_devices_data.audio_encoder_fd = audio_encoder_fd;
    request.data.start_transcoding_devices_data.video_encoder_fd = video_encoder_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_StopTranscodingDevices(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         audio_encoder_fd,
    _in_  int                         video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                        *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StopTranscodingDevices");

    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES;
    request.p_func = p_func;
    request.data.start_transcoding_devices_data.connection_handle = connection_handle;
    request.data.start_transcoding_devices_data.audio_encoder_fd = audio_encoder_fd;
    request.data.start_transcoding_devices_data.video_encoder_fd = video_encoder_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_GetDemuxOutputStatus(
    _in_  int                                  demux_output_fd,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetDemuxOutputStatus");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS;
    request.p_func = p_func;
    request.data.get_demux_output_status_data.demux_output_fd =
	demux_output_fd;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}
//#ifdef FUSION_TRANSCODING_SUPPORTED
/*===========================================================================*/
PUBFUNC void CDISERVER_GetTranscoderOutputStatus(
    _in_  int                                  transcoder_fd,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data,
    _in_ bool                                   is_eof_to_check)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_GetTranscoderOutputStatus");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_GET_TRANSCODER_STATUS;
    request.p_func = p_func;
    request.data.get_transcoder_status_data.transcoder_fd =
		transcoder_fd;

	request.data.get_transcoder_status_data.perform_eof_check =
		is_eof_to_check;


    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}
//#endif /*FUSION_TRANSCODING_SUPPORTED*/
/*===========================================================================*/
PUBFUNC void CDISERVER_DemuxOutputReleaseChunk(
    _in_  int                                  demux_output_fd,
    _in_  XULONG                               bytes_to_release,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DemuxOutputReleaseChunk");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK;
    request.p_func = p_func;
    request.data.demux_output_release_chunk_data.demux_output_fd =
	demux_output_fd;
    request.data.demux_output_release_chunk_data.bytes_to_release =
	bytes_to_release;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_CleanDemuxOutputBuffer(
    _in_  int     		 demux_output_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_CleanDemuxOutputBuffer");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER;
    request.p_func = p_func;
    request.data.demux_output_release_chunk_data.demux_output_fd =
	demux_output_fd;

    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_TranscodeOutputReleaseChunk(
    _in_  int                                  transcoder_fd,
    _in_  XULONG                               bytes_to_release,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TranscodeOutputReleaseChunk");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK;
    request.p_func = p_func;
    request.data.transcoder_release_chunk_data.transcoder_fd =
		transcoder_fd;
    request.data.transcoder_release_chunk_data.bytes_to_release =
		bytes_to_release;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}
//#endif /*FUSION_TRANSCODING_SUPPORTED*/
/*===========================================================================*/
PUBFUNC void CDISERVER_StopOutput(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  XCONNECTION                         connection_handle,
    _in_  int                                 output_fd,
    _in_  int                                 mux_fd,
    _in_  CDI_SERVER_NFY_FUNC                 p_func,
    _in_  void                                *p_user_data)
{
	XDEBUG_DEFINE_FUNC_INFO("CDISERVER_StopOutput");

    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_STOP_OUTPUT;
	request.data.stop_output_data.output_dev_type = output_dev_type;
    request.data.stop_output_data.connection_handle = connection_handle;
    request.data.stop_output_data.output_fd = output_fd;
    request.data.stop_output_data.mux_fd = mux_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_FlushOutput(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  XCONNECTION                         connection_handle,
    _in_  int                                 output_fd,
    _in_  CDI_SERVER_NFY_FUNC                 p_func,
    _in_  void                                *p_user_data)
{
	XDEBUG_DEFINE_FUNC_INFO("CDISERVER_FlushOutput");

    REQUEST request;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_FLUSH_OUTPUT;
	request.data.flush_output_data.output_dev_type = output_dev_type;
    request.data.flush_output_data.connection_handle = connection_handle;
    request.data.flush_output_data.output_fd = output_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateOutputDevices(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  int                               output_fd,
    _in_  void                              *output_mmaped_buffer,
    _in_  int                               output_buffer_size,
    _in_  int                               mux_fd,
    _in_  CDI_SERVER_NFY_FUNC              p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateOutputDevices");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_TERMINATE_OUTPUT;
    request.data.terminate_output_data.output_dev_type = output_dev_type;
    request.data.terminate_output_data.output_fd = output_fd;
    request.data.terminate_output_data.output_mmaped_buffer = output_mmaped_buffer;
    request.data.terminate_output_data.output_buffer_size = output_buffer_size;
    request.data.terminate_output_data.mux_fd = mux_fd;

    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_TerminateTranscodingDevices(
    _in_  int                               audio_encoder_fd,
    _in_  int                               video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_TerminateTranscodingDevices");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
	request.type = E_REQUEST_TYPE_TERMINATE_TRANSCODING;
    request.data.terminate_transcoding_data.audio_encoder_fd = audio_encoder_fd;
    request.data.terminate_transcoding_data.video_encoder_fd = video_encoder_fd;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_SubscribeVideoDecoderEvents(
    _in_ XCONNECTION                        connection_handle,
    _in_  int                               video_decoder_fd,
    _in_  int                               video_decoder_events,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_SubscribeVideoDecoderEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS;
    request.p_func = p_func;
    request.data.subscribe_decoder_events_data.connection_handle = connection_handle;
    request.data.subscribe_decoder_events_data.decoder_fd = video_decoder_fd;
    request.data.subscribe_decoder_events_data.decoder_events =
	video_decoder_events;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_SubscribeAudioDecoderEvents(
    _in_ XCONNECTION                        connection_handle,
    _in_  int                               audio_decoder_fd,
    _in_  int                               audio_decoder_events,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_SubscribeAudioDecoderEvents");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS;
    request.p_func = p_func;
    request.data.subscribe_decoder_events_data.connection_handle = connection_handle;
    request.data.subscribe_decoder_events_data.decoder_fd = audio_decoder_fd;
    request.data.subscribe_decoder_events_data.decoder_events =
	audio_decoder_events;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_UpdateVideoDecoderMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               video_decoder_fd,
    _in_  int                               video_decoder_old_events,
    _in_  int                               video_decoder_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_UpdateVideoDecoderMonitor");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR;
    request.p_func = p_func;
    request.data.update_decoder_monitor_data.connection_handle =
	connection_handle;
    request.data.update_decoder_monitor_data.decoder_fd = video_decoder_fd;
    request.data.update_decoder_monitor_data.decoder_old_events =
	video_decoder_old_events;
    request.data.update_decoder_monitor_data.decoder_new_events =
	video_decoder_new_events;
    request.data.update_decoder_monitor_data.p_events_callback =
	p_events_callback;

    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_UpdateAudioDecoderMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               audio_decoder_fd,
    _in_  int                               audio_decoder_old_events,
    _in_  int                               audio_decoder_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_UpdateAudioDecoderMonitor");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR;
    request.p_func = p_func;
    request.data.update_decoder_monitor_data.connection_handle =
	connection_handle;
    request.data.update_decoder_monitor_data.decoder_fd = audio_decoder_fd;
    request.data.update_decoder_monitor_data.decoder_old_events =
	audio_decoder_old_events;
    request.data.update_decoder_monitor_data.decoder_new_events =
	audio_decoder_new_events;
    request.data.update_decoder_monitor_data.p_events_callback =
	p_events_callback;

    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


/*===========================================================================*/
PUBFUNC void CDISERVER_UpdateTranscoderMuxerMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               muxer_fd,
    _in_  int                               muxer_old_events,
    _in_  int                               muxer_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_UpdateTranscoderMuxerMonitor");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_UPDATE_MUXER_MONITOR;
    request.p_func = p_func;
    request.data.update_decoder_monitor_data.connection_handle =
		connection_handle;
    request.data.update_decoder_monitor_data.decoder_fd = muxer_fd;
    request.data.update_decoder_monitor_data.decoder_old_events =
		muxer_old_events;
    request.data.update_decoder_monitor_data.decoder_new_events =
		muxer_new_events;
    request.data.update_decoder_monitor_data.p_events_callback =
		p_events_callback;

    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}


#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
/*===========================================================================*/
PUBFUNC void CDISERVER_NotifyMPMOffsetFromMainAsset(
    _in_  XCONNECTION          connection_handle,
    _in_  XI64                 offset_from_main_asset,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_NotifyMPMOffsetFromMainAsset");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    request.type = E_REQUEST_TYPE_MPM_NOTIFY_OFFSET ;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.mpm_notify_offset_data.connection_handle = connection_handle;
    request.data.mpm_notify_offset_data.offset = offset_from_main_asset;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_NotifyMPMSubstitutionComplete(
    _in_  XCONNECTION          connection_handle,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_NotifyMPMSubstitutionComplete");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    request.type = E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.mpm_notify_substitution_complete_data.connection_handle = connection_handle;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_NotifyMPMSubstitutionAborted(
    _in_  XCONNECTION          connection_handle,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_NotifyMPMSubstitutionAborted");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    request.type = E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED;
    request.p_func = p_func;
    request.p_user_data = p_user_data;
    request.data.mpm_notify_substitution_aborted_data.connection_handle = connection_handle;
    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EspSelectSource(
    _in_  XCONNECTION          connection_handle,
    _in_  XBOOL                has_video,
    _in_  XBOOL                has_audio,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_VideoEspSelectSource");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ESP_SELECT_SOURCE;
    request.p_func = p_func;
    request.data.esp_select_source_data.connection_handle =
	connection_handle;
    request.data.esp_select_source_data.has_video =
	has_video;
    request.data.esp_select_source_data.has_audio =
	has_audio;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EspProcessUntil(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     is_video,
    _in_  XBOOL                     is_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA trigger_data,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EspProcessUntil");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.esp_process_until_data.connection_handle =
	connection_handle;
    request.data.esp_process_until_data.is_video = is_video;
    request.data.esp_process_until_data.is_audio = is_audio;
    request.data.esp_process_until_data.trigger_data = trigger_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EspProcessFrom(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     is_video,
    _in_  XBOOL                     is_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA trigger_data,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                     *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EspProcessFrom");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ESP_SET_PROCESS_FROM;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.esp_process_from_data.connection_handle =
	connection_handle;
    request.data.esp_process_from_data.is_video = is_video;
    request.data.esp_process_from_data.is_audio = is_audio;
    request.data.esp_process_from_data.trigger_data = trigger_data;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_EspReset(
    _in_  XCONNECTION              connection_handle,
    _in_  XBOOL                    is_video,
    _in_  XBOOL                    is_audio,
    _in_  CDI_SERVER_NFY_FUNC      p_func,
    _in_  void                    *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_EspReset");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_ESP_RESET;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.esp_reset_data.connection_handle =
	connection_handle;
    request.data.esp_reset_data.is_video = is_video;
    request.data.esp_reset_data.is_audio = is_audio;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncSetPtsAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  const XI64                 *p_pts,
    _in_  MS_CDI_PROXY_PTS_ALARM_CLBK alarm_callback,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ClockSyncSetPtsAlarm");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.clocksync_set_alarm_data.connection_handle =
	connection_handle;
    request.data.clocksync_set_alarm_data.pts = *p_pts;
    request.data.clocksync_set_alarm_data.alarm_callback = alarm_callback;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncCancelAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  XULONG                      alarm_handle,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                       *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_ClockSyncCancelAlarm");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    request.data.clocksync_cancel_alarm_data.connection_handle =
	connection_handle;
    request.data.clocksync_cancel_alarm_data.alarm_handle = alarm_handle;

    SendMsgToBgThread(&request);
}
#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
PUBFUNC void CDISERVER_PrintDeviceDebug(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_PrintDeviceDebug");

    REQUEST request;

    XDEBUG_TRACE3_0("IN\n");

    /* create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_PRINT_DEVICE_DEBUG;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_Term");

    REQUEST request;

    XDEBUG_TRACE3_0("IN");

    /*
      Create a server termination request and send it to the background thread
    */
    request.type = E_REQUEST_TYPE_TERMINATE_SERVER;

    SendMsgToBgThread(&request);
}

/*===========================================================================*/
PUBFUNC void CDISERVER_SetWmaExtraData(
    _in_  XCONNECTION           connection_handle,
    _in_  void                  *p_wma_extra_data,
    _in_  uint32_t              p_wma_extra_data_size,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{

    REQUEST request;

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_SET_WMA_EXTRA_DATA;
    request.data.set_wma_extra_data_info.connection_handle = connection_handle;
    request.data.set_wma_extra_data_info.p_wma_extra_data = p_wma_extra_data;
    request.data.set_wma_extra_data_info.p_wma_extra_data_size = p_wma_extra_data_size;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);

}

PUBFUNC void CDISERVER_QueryVideoDecoderPcmEndianess(
    _in_  XCONNECTION           connection_handle,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data)
{

    REQUEST request;

    /* Create the request and send it to the background thread */
    request.type = E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED;
	request.data.query_codec_cap_data.connection_handle = connection_handle;
    request.p_func = p_func;
    request.p_user_data = p_user_data;

    SendMsgToBgThread(&request);

}

/*---------------------------------------------------------------------------*/
PRVFUNC void *CdiServerThread(void *arg)
/*!<
  \Description: The start routine of the CDI server thread.
  \Parameters:
  \- arg : Argument passed to the thread - not used.
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO("CdiServerThread");

    int is_running = 1;
    REQUEST req;
    RESPONSE res;
    MS_STATUS ms_status = MS_STATUS_OK;
    int watchdog_handle;

    XDEBUG_TRACE3_0("IN");

    MS_PORT_AcquireSemaphore(CdiServerSem);
    MS_PORT_ReleaseSemaphore(CdiServerSem);
    /* At this point the thread id is guaranteed to be valid */

    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    watchdog_handle = WATCHDOG_RegisterThread(
	E_MS_PORT_THREAD_TYPE_CDI_WT,
	WATCHDOG_WARN_TIME_FOR_CDI_SERVER_OP,
	WATCHDOG_ASSERT_TIME_FOR_CDI_SERVER_OP);

    /* load params from config file */
    LoadConfiguration();

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("cdi_server", E_MS_PORT_THREAD_TYPE_CDI_WT);

    /* Start running the server until a server termination request is received */
    while (is_running)
    {
        XDEBUG_TRACE3_0("Reading message");

        /* block until a request is received */
	MS_PORT_GetMessage(BgThreadMsgQhandle,
			   &req,
			   sizeof(req));

	/* copy handle and user data - same for all responses */
        res.p_func = req.p_func;
        res.nfy_data.p_user_data = req.p_user_data;

	/* report begin of operation to watchdog */
	WATCHDOG_BeginOp(watchdog_handle, CdiServerRequestToString(req.type));

        switch (req.type)
        {
	    case E_REQUEST_TYPE_CALL_ME_NOW:
		/* call client's function from this thread */
		req.data.call_me_now_data.p_func(req.p_user_data);
		break;

            case E_REQUEST_TYPE_PREPARE_CHUNK_INPUT:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED;
		ms_status = HandlePrepareChunkInput(
		    req.data.prepare_chunk_input_data.chunk_input_dev_name,
		    req.data.prepare_chunk_input_data.buffer_size,
		    req.data.prepare_chunk_input_data.packet_size,
		    req.data.prepare_chunk_input_data.max_queue_size_supported,
		    &res.nfy_data.data.chunk_input_prepared_data.fd,
		    &res.nfy_data.data.chunk_input_prepared_data.max_q_size,
		    &res.nfy_data.data.chunk_input_prepared_data.req_align,
		    &res.nfy_data.data.chunk_input_prepared_data.req_reserved_chunk_size,
		    &res.nfy_data.data.chunk_input_prepared_data.max_reverse_injection,
		    &res.nfy_data.data.chunk_input_prepared_data.max_pids_to_monitor,
		    &res.nfy_data.data.chunk_input_prepared_data.is_tpid_monitor_supported,
		    &res.nfy_data.data.chunk_input_prepared_data.is_get_device_instance_supported);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

	    case E_REQUEST_TYPE_MMAP_CHUNK_INPUT:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED;
		ms_status = HandleMmapChunkInput(
		    req.data.mmap_chunk_input_data.chunk_input_dev_fd,
		    req.data.mmap_chunk_input_data.buffer_size,
		    req.data.mmap_chunk_input_data.get_device_instance,
		    &res.nfy_data.data.chunk_input_mmaped_data.mmaped_buffer_address,
		    &res.nfy_data.data.chunk_input_mmaped_data.device_instance);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_UNMAP_CHUNK_INPUT:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED;
                ms_status = HandleUnmapChunkInput(
		    req.data.unmap_chunk_input_data.chunk_input_fd,
		    req.data.unmap_chunk_input_data.mmaped_buffer_address,
		    req.data.unmap_chunk_input_data.buffer_size);
		break;

            case E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED;
                ms_status = HandleTerminateChunkInput(
		    req.data.terminate_chunk_input_data.chunk_input_fd);
		break;

            case E_REQUEST_TYPE_PREPARE_VIDEO_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_PREPARED;
		ms_status = HandlePrepareVideoDecoder(
		    req.data.prepare_video_decoder_data.connection_handle,
		    req.data.prepare_video_decoder_data.video_decoder_dev_name,
		    req.data.prepare_video_decoder_data.encoding_type,
		    req.data.prepare_video_decoder_data.is_cdi_issue8_supported,
		    &res.nfy_data.data.video_decoder_prepared_data.fd,
		    &res.nfy_data.data.video_decoder_prepared_data.video_decoding_modes,
		    &res.nfy_data.data.video_decoder_prepared_data.smooth_reverse_overlap,
		    &res.nfy_data.data.video_decoder_prepared_data.is_video_decoder_support_pts,
		    &res.nfy_data.data.video_decoder_prepared_data.is_video_decoder_support_enhanced_modes);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_TERMINATED;
                ms_status = HandleTerminateVideoDecoder(
		    req.data.terminate_video_decoder_data.connection_handle,
		    req.data.terminate_video_decoder_data.stop_video_decoder,
		    req.data.terminate_video_decoder_data.video_decoder_fd,
		    req.data.terminate_video_decoder_data.is_video_decoder_support_enhanced_modes);
		break;

            case E_REQUEST_TYPE_PREPARE_AUDIO_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_PREPARED;
		ms_status = HandlePrepareAudioDecoder(
		    req.data.prepare_audio_decoder_data.connection_handle,
		    req.data.prepare_audio_decoder_data.audio_decoder_dev_name,
		    &res.nfy_data.data.audio_decoder_prepared_data.fd);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_TERMINATED;
                ms_status = HandleTerminateAudioDecoder(
		    req.data.terminate_audio_decoder_data.connection_handle,
		    req.data.terminate_audio_decoder_data.stop_audio_decoder,
		    req.data.terminate_audio_decoder_data.audio_decoder_fd);
		break;

            case E_REQUEST_TYPE_PREPARE_CLOCK_SYNC:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PREPARED;
		ms_status = HandlePrepareClockSync(
		    req.data.prepare_clock_sync_data.connection_handle,
		    req.data.prepare_clock_sync_data.clock_sync_dev_name,
		    &res.nfy_data.data.clock_sync_prepared_data.fd,
		    &res.nfy_data.data.clock_sync_prepared_data.features,
		    &res.nfy_data.data.clock_sync_prepared_data.pcr_modes,
		    &res.nfy_data.data.clock_sync_prepared_data.max_jitter_tolerance);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_TERMINATED;

                ms_status = HandleTerminateClockSync(
		    req.data.terminate_clock_sync_data.connection_handle,
		    req.data.terminate_clock_sync_data.clock_sync_fd);
		break;
	    case E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_SUBTITLES_DECODER_PREPARED;
		ms_status = HandlePrepareSubtitlesDecoder(
		    req.data.prepare_subtitles_decoder_data.connection_handle,
		    req.data.prepare_subtitles_decoder_data.subtitles_decoder_dev_name,
		    &res.nfy_data.data.subtitles_decoder_prepared_data.fd);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_SUBTITLES_DECODER_TERMINATED;
                ms_status = HandleTerminateSubtitlesDecoder(
		    req.data.terminate_subtitles_decoder_data.connection_handle,
		    req.data.terminate_subtitles_decoder_data.stop_subtitles_decoder,
		    req.data.terminate_subtitles_decoder_data.subtitles_decoder_fd);

		break;

	    case E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TPMONITOR_CONFIGURED;
		ms_status = HandleConfigureChunkInputTpidMonitor(
		    req.data.chunk_input_config_tpmonitor_data.chunk_input_fd,
		    req.data.chunk_input_config_tpmonitor_data.pid);
		break;

	    case E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_ADDED_TO_CHUNK_INPUT;
		ms_status = HandleAddChunkToChunkInput(
		    req.data.add_chunk_to_chunk_input_data.chunk_input_fd,
		    req.data.add_chunk_to_chunk_input_data.p_address,
		    req.data.add_chunk_to_chunk_input_data.num_bytes,
		    req.data.add_chunk_to_chunk_input_data.chunk_id,
		    req.data.add_chunk_to_chunk_input_data.is_cdi_issue8_supported);
		break;
	    case E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_LIST_ADDED_TO_CHUNK_INPUT;
		ms_status = HandleAddChunkListToChunkInput(
		    req.data.add_chunk_list_to_chunk_input_data.chunk_input_fd,
		    req.data.add_chunk_list_to_chunk_input_data.chunklist_id,
		    req.data.add_chunk_list_to_chunk_input_data.num_chunks,
		    req.data.add_chunk_list_to_chunk_input_data.chunks);
		break;
	    case E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_QUEUE_EMPTIED;
		ms_status = HandleEmptyChunkInputQueue(
		    req.data.empty_chunk_input_queue_data.connection_handle,
		    req.data.empty_chunk_input_queue_data.chunk_input_fd,
		    req.data.empty_chunk_input_queue_data.video_decoder_fd,
		    &res.nfy_data.data.empty_chunk_input_q_data.flush_res,
		    &res.nfy_data.data.empty_chunk_input_q_data.chunk_id);
		break;

	    case E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT;
		ms_status = HandleGetChunkInputEvents(
		    req.data.get_chunk_input_events_data.chunk_input_fd,
		    &res.nfy_data.data.chunk_input_events_data.events,
		    &res.nfy_data.data.chunk_input_events_data.chunk_id,
		    &res.nfy_data.data.chunk_input_events_data.tpid_data);
		break;

            case E_REQUEST_TYPE_EMPTY_BUFFERS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_BUFFERS_EMPTIED;
		ms_status = HandleEmptyBuffers(
		    req.data.empty_buffers_data.connection_handle,
		    req.data.empty_buffers_data.empty_video_rate_buffer,
		    req.data.empty_buffers_data.stop_video_decoder,
		    req.data.empty_buffers_data.video_decoder_fd,
		    req.data.empty_buffers_data.empty_audio_rate_buffer,
		    req.data.empty_buffers_data.stop_audio_decoder,
		    req.data.empty_buffers_data.audio_decoder_fd,
		    req.data.empty_buffers_data.empty_subtitles_rate_buffer,
		    req.data.empty_buffers_data.stop_subtitles_decoder,
		    req.data.empty_buffers_data.subtitles_decoder_fd);
		break;

	    case E_REQUEST_TYPE_START_VIDEO_ES_FILTER:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STARTED;
		ms_status = HandleStartVideoEsFilter(
		    req.data.start_video_es_filter_data.connection);
		break;

	    case E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STOPPED;
		ms_status = HandleStopVideoEsFilter(
		    req.data.stop_video_es_filter_data.connection);
		break;

	    case E_REQUEST_TYPE_START_AUDIO_ES_FILTER:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STARTED;
		ms_status = HandleStartAudioEsFilter(
		    req.data.start_video_es_filter_data.connection);
		break;

	    case E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STOPPED;
		ms_status = HandleStopAudioEsFilter(
		    req.data.stop_audio_es_filter_data.connection);
		break;

	    case E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_SPEED_SET;
                ms_status = HandleSetSpeed(
		    req.data.set_speed_data.connection_handle,
		    req.data.set_speed_data.video_decoder_fd,
		    req.data.set_speed_data.speed);
		break;

            case E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_ENABLED;
                ms_status = HandleEnableDecodersDiscard(
                        req.data.enable_decoders_discard_data.connection_handle,
                        req.data.enable_decoders_discard_data.audio_fd,
			req.data.enable_decoders_discard_data.subtitles_fd);
                break;

            case E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD:
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_DISABLED;
                ms_status = HandleDisableDecodersDiscard(
                        req.data.enable_decoders_discard_data.connection_handle,
                        req.data.enable_decoders_discard_data.audio_fd,
			req.data.enable_decoders_discard_data.subtitles_fd);
		break;

            case E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODING_MODE_SET;
                ms_status = HandleSetVideoDecodingMode(
		    req.data.set_video_decoding_mode_data.connection_handle,
		    req.data.set_video_decoding_mode_data.video_decoder_fd,
		    req.data.set_video_decoding_mode_data.decoding_mode);
		break;

	    case E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_CODEC_CONFIGURED;
		ms_status = HandleConfigureCodec(
		    req.data.configure_codec_data.connection_handle,
		    req.data.configure_codec_data.video_decoder_fd,
		    req.data.configure_codec_data.codec_configure);
		break;


	    case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET;
                ms_status = HandleSetClockSyncPcrMode(
		    req.data.set_clock_sync_pcr_mode_data.connection_handle,
		    req.data.set_clock_sync_pcr_mode_data.clock_sync_fd,
		    req.data.set_clock_sync_pcr_mode_data.pcr_mode,
		    req.data.set_clock_sync_pcr_mode_data.jitter_tolerance,
		    req.data.set_clock_sync_pcr_mode_data.streaming_mode,
		    req.data.set_clock_sync_pcr_mode_data.streaming_type);
		break;

	    case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER:
                res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET_WITHOUT_RESET_ES_FILTER;
                ms_status = HandleSetClockSyncPcrModeWithoutResetESFilter(
                    req.data.set_clock_sync_pcr_mode_data.connection_handle,
                    req.data.set_clock_sync_pcr_mode_data.clock_sync_fd,
                    req.data.set_clock_sync_pcr_mode_data.pcr_mode,
                    req.data.set_clock_sync_pcr_mode_data.jitter_tolerance,
		    req.data.set_clock_sync_pcr_mode_data.streaming_mode);
		break;

            case E_REQUEST_TYPE_START_DECODERS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DECODERS_STARTED;
                ms_status = HandleStartDecoders(
		    req.data.start_decoders_data.connection_handle,
		    req.data.start_decoders_data.start_video_decoder,
		    req.data.start_decoders_data.video_decoder_fd,
		    req.data.start_decoders_data.start_audio_decoder,
		    req.data.start_decoders_data.audio_decoder_fd,
		    req.data.start_decoders_data.start_subtitles_decoder,
		    req.data.start_decoders_data.subtitles_decoder_fd);
		break;

            case E_REQUEST_TYPE_STOP_DECODERS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DECODERS_STOPPED;
                ms_status = HandleStopDecoders(
		    req.data.stop_decoders_data.connection_handle,
		    req.data.stop_decoders_data.stop_video_decoder,
		    req.data.stop_decoders_data.video_decoder_fd,
		    req.data.stop_decoders_data.ignore_error_video,
		    req.data.stop_decoders_data.stop_audio_decoder,
		    req.data.stop_decoders_data.audio_decoder_fd,
		    req.data.stop_decoders_data.ignore_error_audio,
		    req.data.stop_decoders_data.stop_subtitles_decoder,
		    req.data.stop_decoders_data.subtitles_decoder_fd,
		    req.data.stop_decoders_data.ignore_error_subtitles);
		break;

	    case E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT;
                ms_status = HandleGetVideoDecoderEvents(
		    req.data.get_decoder_events_data.connection_handle,
		    req.data.get_decoder_events_data.decoder_fd,
		    &res.nfy_data.data.decoder_events_data.events);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

	    case E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT;
                ms_status = HandleGetAudioDecoderEvents(
		    req.data.get_decoder_events_data.connection_handle,
		    req.data.get_decoder_events_data.decoder_fd,
		    &res.nfy_data.data.decoder_events_data.events);
		MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_DISCONT_INJECTED;
                ms_status = HandleVideoDecoderInjectDiscontinuity(
		    req.data.inject_video_discontinuity_data.connection_handle,
		    req.data.inject_video_discontinuity_data.video_decoder_fd,
		    req.data.inject_video_discontinuity_data.audio_decoder_fd);
		break;

            case E_REQUEST_TYPE_INJECT_DISCONTINUITY:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DISCONT_INJECTED;
                ms_status = HandleInjectDiscontinuity(
		    req.data.inject_discontinuity_data.connection_handle,
		    req.data.inject_discontinuity_data.chunk_input_fd,
		    req.data.inject_discontinuity_data.chunk_id,
		    req.data.inject_discontinuity_data.discontinuity_type,
		    req.data.inject_discontinuity_data.video_pid,
		    req.data.inject_discontinuity_data.audio_pid,
		    req.data.inject_discontinuity_data.discontinuity_payload);
		break;

            case E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_RATE_BUFFER_QUERIED;
                ms_status = HandleQueryRateBuffersLevel(
		    req.data.query_rate_buffers_level_data.connection_handle,
		    req.data.query_rate_buffers_level_data.video_decoder_fd,
		    req.data.query_rate_buffers_level_data.audio_decoder_fd,
		    &res.nfy_data.data.rate_buffers_level_data.video_num_bytes,
		    &res.nfy_data.data.rate_buffers_level_data.video_capacity,
		    &res.nfy_data.data.rate_buffers_level_data.audio_num_bytes,
		    &res.nfy_data.data.rate_buffers_level_data.audio_capacity);
		break;

	    case E_REQUEST_TYPE_GET_PTS:
		res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_PTS_RETRIEVED;
                ms_status = HandleGetPts(
		    req.data.get_pts_data.connection_handle,
		    req.data.get_pts_data.video_decoder_fd,
		    req.data.get_pts_data.clock_sync_fd,
		    req.data.get_pts_data.pts_source,
		    &res.nfy_data.data.pts_data.high,
		    &res.nfy_data.data.pts_data.low);
		break;

		case E_REQUEST_TYPE_PREPARE_OUTPUT:
                res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_READY;

			switch (req.data.prepare_output_data.output_dev_type)
			{
			case E_MS_DEV_TYPE_DEMUX_OUTPUT:
                ms_status = HandlePrepareRecordDevices(
					req.data.prepare_output_data.output_dev_name,
					req.data.prepare_output_data.output_buffer_size,
					req.data.prepare_output_data.mux_dev_name,
					&res.nfy_data.data.output_ready_data.output_fd,
					&res.nfy_data.data.output_ready_data.output_mmaped_buffer,
					&res.nfy_data.data.output_ready_data.mux_fd,
					&res.nfy_data.data.output_ready_data.device_instance);
				break;
			case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandlePrepareTranscoderAndMuxer(
					req.data.prepare_output_data.output_dev_name,
					req.data.prepare_output_data.output_buffer_size,
					req.data.prepare_output_data.mux_dev_name,
					&res.nfy_data.data.output_ready_data.output_fd,
					&res.nfy_data.data.output_ready_data.output_mmaped_buffer,
					&res.nfy_data.data.output_ready_data.mux_fd,
					&res.nfy_data.data.output_ready_data.device_instance);
				break;
			default:
				MS_ASSERT_ZERO("Not demux nor transcode output");
				ms_status = MS_STATUS_ERROR;
				break;
			}
			MS_ASSERT(ms_status == MS_STATUS_OK);
			break;
		case E_REQUEST_TYPE_PREPARE_TRANSCODING:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODING_READY;
				ms_status = HandlePrepareTranscodingDevices(
					req.data.prepare_transcoding_data.audio_encoder_dev_name,
					req.data.prepare_transcoding_data.video_encoder_dev_name,

					&res.nfy_data.data.transcoding_ready_data.audio_encoder_fd,
					&res.nfy_data.data.transcoding_ready_data.video_encoder_fd);
				MS_ASSERT(ms_status == MS_STATUS_OK);
				break;

		case E_REQUEST_TYPE_TERMINATE_OUTPUT:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_TERMINATED;

			switch (req.data.prepare_output_data.output_dev_type)
			{
			case E_MS_DEV_TYPE_DEMUX_OUTPUT:
                ms_status = HandleTerminateRecordDevices(
					req.data.terminate_output_data.output_fd,
					req.data.terminate_output_data.output_mmaped_buffer,
					req.data.terminate_output_data.output_buffer_size,
					req.data.terminate_output_data.mux_fd);
				XDEBUG_TRACE1_1("HandleTerminateRecordDevices returned %s", MS_COMMON_StatusToString(ms_status));
				break;
			case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandleTerminateTranscoderAndMuxer(
					req.data.terminate_output_data.output_fd,
					req.data.terminate_output_data.output_mmaped_buffer,
					req.data.terminate_output_data.output_buffer_size,
					req.data.terminate_output_data.mux_fd);
				XDEBUG_TRACE1_1("HandleTerminateTranscoderAndMuxer returned %s", MS_COMMON_StatusToString(ms_status));
				break;
			default:
				XDEBUG_ERR1_0("Demux or transcoder output termination only allowed");
				ms_status = MS_STATUS_ERROR;
				break;
			}
			MS_ASSERT(ms_status == MS_STATUS_OK);
			break;
		case E_REQUEST_TYPE_TERMINATE_TRANSCODING:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODING_TERMINATED;

			ms_status = HandleTerminateTranscodingDevices(
				req.data.terminate_transcoding_data.audio_encoder_fd,
				req.data.terminate_transcoding_data.video_encoder_fd);
			XDEBUG_TRACE1_1("HandleTerminateTranscodingDevices returned %s", MS_COMMON_StatusToString(ms_status));
			MS_ASSERT(ms_status == MS_STATUS_OK);
				break;

		case E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_REGISTER;
			ms_status = HandleRegisterTranscode();
			MS_ASSERT(ms_status == MS_STATUS_OK);
		break;

            case E_REQUEST_TYPE_GPDMA_REGISTER:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_REGISTER;
                ms_status = HandleRegisterGPDMA();
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;

            case E_REQUEST_TYPE_CMD_REGISTER:
#if defined(MS_ENABLE_DRM)  || defined(DRM_MS_PLAYREADY)
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CMD_REGISTER;
                ms_status = HandleRegisterCMD();
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM */
                break;
	    case E_REQUEST_TYPE_IPTV_INPUT_REGISTER:
#ifdef ENABLE_IPTV_LIVE
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_IPTV_INPUT_REGISTER;
                ms_status = HandleRegisterIPTVInput();
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* ENABLE_IPTV_LIVE */
                ms_status = MS_STATUS_ERROR;
#endif /* ENABLE_IPTV_LIVE */
                break;
            case E_REQUEST_TYPE_PREPARE_GPDMA:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_PREPARED;
                ms_status = HandlePrepareGPDMADevices(
                        req.data.prepare_gpdma_data.gpdma_dev_name,
                        req.data.prepare_gpdma_data.gpdma_source_name,
                        req.data.prepare_gpdma_data.gpdma_dest_name,
                        &res.nfy_data.data.gpdma_prepared_data.gpdma_fd ,
                        &res.nfy_data.data.gpdma_prepared_data.gpdma_num_block_list_max,
                        &res.nfy_data.data.gpdma_prepared_data.gpdma_num_block_in_block_list_max,
                        &res.nfy_data.data.gpdma_prepared_data.gpdma_required_alignment,
                        &res.nfy_data.data.gpdma_prepared_data.gpdma_block_length_max,
			&res.nfy_data.data.gpdma_prepared_data.gpdma_block_length_min,
			&res.nfy_data.data.gpdma_prepared_data.gpdma_block_length_step);
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;
            case E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_EVENT_SUBSCRIBED;
                ms_status = HandleSubscribeGPDMAEvents(
                        req.data.gpdma_subscribe_events.gpdma_fd ,
                        req.data.gpdma_subscribe_events.requested_events);

                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;
            case E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_LIST_STARTED;
                ms_status = HandleAddChannelListGPDMA(
                        req.data.gpdma_add_list.gpdma_fd ,
                        req.data.gpdma_add_list.channel_list,
						&(req.data.gpdma_add_list.flush_info));

                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;

            case E_REQUEST_TYPE_GPDMA_GET_EVENTS:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_EVENTS;
                ms_status = HandleGPDMAEvents(
                        req.data.gpdma_get_events.gpdma_fd,
                        &res.nfy_data.data.gpdma_events.events);

                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;

            case E_REQUEST_TYPE_TERMINATE_GPDMA:
#ifdef MS_ENABLE_DRM_WITH_GPDMA
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_GPDMA_TERMINATED;
                ms_status = HandleTerminateGPDMADevices(
                        req.data.terminate_gpdma_data.gpdma_fd);

                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
                break;

            case E_REQUEST_TYPE_ALLOCATE_CMD:
#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_CMD_ALLOCATED;
                res.nfy_data.data.cmd_prepared_data.alignment = req.data.cmd_allocate_data.alignment;
                res.nfy_data.data.cmd_prepared_data.buffer_lenght = req.data.cmd_allocate_data.buffer_lenght;
                res.nfy_data.data.cmd_prepared_data.cmd_dev_name = req.data.cmd_allocate_data.cmd_dev_name;
                ms_status = HandleAllocateCMD(
                        req.data.cmd_allocate_data.cmd_dev_name,
                        req.data.cmd_allocate_data.buffer_lenght,
                        req.data.cmd_allocate_data.alignment,
                        &res.nfy_data.data.cmd_prepared_data.base,
                        &res.nfy_data.data.cmd_prepared_data.buffer_lenght,
                        &res.nfy_data.data.cmd_prepared_data.cmd_fd,
						&res.nfy_data.data.cmd_prepared_data.device_instance,
						&res.nfy_data.data.cmd_prepared_data.memory_type);
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM */
                break;

            case E_REQUEST_TYPE_DEALLOCATE_CMD:
#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
                res.nfy_data.type =
                        E_CDISERVER_NFY_TYPE_CMD_DEALLOCATED;
                ms_status = HandleDeallocateCMD(
                        req.data.cmd_deallocate_data.cmd_fd,
                        req.data.cmd_deallocate_data.mmaped_buffer_address,
                        req.data.cmd_deallocate_data.buffer_size);
                MS_ASSERT(ms_status == MS_STATUS_OK);
#else /* MS_ENABLE_DRM */
                ms_status = MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM */
                break;

	    case E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET;

			switch (req.data.set_output_threshold_data.output_dev_type)
			{
			    case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandleTranscoderOutputSetThresholdAndSubEvents(
				    req.data.set_output_threshold_data.output_fd,
				    req.data.set_output_threshold_data.push_threshold,
				    req.data.set_output_threshold_data.requested_events);
				break;
			    case E_MS_DEV_TYPE_DEMUX_OUTPUT:

				ms_status = HandleDemuxOutputSetThresholdAndSubEvents(
				    req.data.set_output_threshold_data.output_fd,
				    req.data.set_output_threshold_data.push_threshold,
				    req.data.set_output_threshold_data.requested_events);
				break;
			    default:
				MS_ASSERT_ZERO("Only demux or transcoder output allowed");
				break;
			}
			break;

	    case E_REQUEST_TYPE_START_OUTPUT:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_STARTED;

			switch (req.data.start_output_data.output_dev_type)
			{
			case E_MS_DEV_TYPE_DEMUX_OUTPUT:
                ms_status = HandleStartRemux(
					req.data.start_output_data.connection_handle,
					req.data.start_output_data.mux_fd);
		MS_ASSERT(ms_status == MS_STATUS_OK);
                break;
			case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandleStartTranscoder(
					req.data.start_output_data.connection_handle,
					req.data.start_output_data.output_fd,
					req.data.start_output_data.mux_fd);
				MS_ASSERT(ms_status == MS_STATUS_OK);
				break;
			default:
				MS_ASSERT_ZERO("Wrong device type");
				break;
			}
			MS_ASSERT(ms_status == MS_STATUS_OK);
			break;

	    case E_REQUEST_TYPE_START_TRANSCODING_DEVICES:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STARTED;
				ms_status = HandleStartTranscodingDevices(
					req.data.start_transcoding_devices_data.connection_handle,
					req.data.start_transcoding_devices_data.audio_encoder_fd,
					req.data.start_transcoding_devices_data.video_encoder_fd);
				MS_ASSERT(ms_status == MS_STATUS_OK);
				break;

	    case E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STOPPED;
				ms_status = HandleStopTranscodingDevices(
					req.data.start_transcoding_devices_data.connection_handle,
					req.data.start_transcoding_devices_data.audio_encoder_fd,
					req.data.start_transcoding_devices_data.video_encoder_fd);
				MS_ASSERT(ms_status == MS_STATUS_OK);
				break;


	    case E_REQUEST_TYPE_STOP_OUTPUT:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED;
			switch (req.data.stop_output_data.output_dev_type)
			{
			case E_MS_DEV_TYPE_DEMUX_OUTPUT:
                ms_status = HandleStopRemux(
					req.data.stop_output_data.connection_handle,
					req.data.stop_output_data.mux_fd);
				break;
			case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandleStopTranscoder(
					req.data.stop_output_data.connection_handle,
					req.data.stop_output_data.output_fd, /*not used, actually, todo remove, flush is only needed, see below*/
					req.data.stop_output_data.mux_fd);
				break;
			default:
				XDEBUG_ERR1_1("Device type %d", req.data.stop_output_data.output_dev_type);
				MS_ASSERT_ZERO("Only remux or transcoder device type allowed.");
				break;
			}
		break;

		case E_REQUEST_TYPE_FLUSH_OUTPUT:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_OUTPUT_FLUSHED;
			switch (req.data.flush_output_data.output_dev_type)
			{
			case E_MS_DEV_TYPE_TRANSCODER:
				ms_status = HandleTranscoderOutputFlush(req.data.flush_output_data.connection_handle,
													req.data.flush_output_data.output_fd);
				break;
			default:
				XDEBUG_ERR1_1("Device type %d", req.data.flush_output_data.output_dev_type);
				MS_ASSERT_ZERO("Only transcoder device type allowed.");
				break;
			}
			break;

	    case E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS;
                ms_status = HandleGetDemuxOutputStatus(
        	    req.data.get_demux_output_status_data.demux_output_fd,
				&res.nfy_data.data.demux_output_status_data.events,
				&res.nfy_data.data.demux_output_status_data.offset,
				&res.nfy_data.data.demux_output_status_data.length,
				&res.nfy_data.data.demux_output_status_data.length_aux);
                break;

	    case E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED;
                ms_status = HandleDemuxOutputReleaseChunk(
        	    req.data.demux_output_release_chunk_data.demux_output_fd,
		    req.data.demux_output_release_chunk_data.bytes_to_release,
		    &res.nfy_data.data.demux_output_chunk_released_data.events,
		    &res.nfy_data.data.demux_output_chunk_released_data.offset,
		    &res.nfy_data.data.demux_output_chunk_released_data.length,
		    &res.nfy_data.data.demux_output_chunk_released_data.length_aux);
                break;

	    case E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER:
		res.nfy_data.type = E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_BUFFER_CLEANED;
		ms_status = HandleCleanDemuxOutputBuffer(req.data.demux_output_release_chunk_data.demux_output_fd);
		break;

	    case E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT_SUBSCRIBED;
		ms_status = HandleSubscribeVideoDecoderEvents(
		    req.data.subscribe_decoder_events_data.connection_handle,
		    req.data.subscribe_decoder_events_data.decoder_fd,
		    req.data.subscribe_decoder_events_data.decoder_events);
		break;

	    case E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT_SUBSCRIBED;
		ms_status = HandleSubscribeAudioDecoderEvents(
		    req.data.subscribe_decoder_events_data.connection_handle,
		    req.data.subscribe_decoder_events_data.decoder_fd,
		    req.data.subscribe_decoder_events_data.decoder_events);
		break;

	    case E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_MONITOR_UPDATED;
		ms_status = HandleUpdateVideoDecoderMonitor(
		    req.data.update_decoder_monitor_data.connection_handle,
		    req.data.update_decoder_monitor_data.decoder_fd,
		    req.data.update_decoder_monitor_data.decoder_old_events,
		    req.data.update_decoder_monitor_data.decoder_new_events,
		    req.data.update_decoder_monitor_data.p_events_callback,
		    req.p_user_data);
		break;

	    case E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_MONITOR_UPDATED;
		ms_status = HandleUpdateAudioDecoderMonitor(
		    req.data.update_decoder_monitor_data.connection_handle,
		    req.data.update_decoder_monitor_data.decoder_fd,
		    req.data.update_decoder_monitor_data.decoder_old_events,
		    req.data.update_decoder_monitor_data.decoder_new_events,
		    req.data.update_decoder_monitor_data.p_events_callback,
		    req.p_user_data);
		break;

	    case E_REQUEST_TYPE_UPDATE_MUXER_MONITOR:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_MUXER_MONITOR_UPDATED;
			ms_status = HandleUpdateMuxerMonitor(
				req.data.update_decoder_monitor_data.connection_handle,
				req.data.update_decoder_monitor_data.decoder_fd,
				req.data.update_decoder_monitor_data.decoder_old_events,
				req.data.update_decoder_monitor_data.decoder_new_events,
				req.data.update_decoder_monitor_data.p_events_callback,
				req.p_user_data);
			break;


#ifdef ENABLE_DYNAMIC
	    case E_REQUEST_TYPE_MPM_NOTIFY_OFFSET:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_MPM_OFFSET_NOTIFIED;
		ms_status = HandleMPMNotifYOffset(req.data.mpm_notify_offset_data.connection_handle,
						  req.data.mpm_notify_offset_data.offset);
		break ;
	    case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_MPM_SUBST_COMPLETE_NOTIFIED;
		ms_status = HandleMPMNotifySubstitutionComplete(
		    req.data.mpm_notify_substitution_complete_data.connection_handle);
		break ;
	    case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_MPM_SUBST_ABORT_NOTIFIED;
		ms_status = HandleMPMNotifySubstitutionAborted(
		    req.data.mpm_notify_substitution_aborted_data.connection_handle);
		break ;
	    case E_REQUEST_TYPE_ESP_SELECT_SOURCE:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_ESP_SOURCE_SELECTED;
		ms_status = HandleEspSelectSource(
		    req.data.esp_select_source_data.connection_handle,
		    req.data.esp_select_source_data.has_video,
		    req.data.esp_select_source_data.has_audio);
		break;

	    case E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_ESP_PROCESS_UNTIL_SET;
		ms_status = HandleEspSetProcessUntil(
		    req.data.esp_process_until_data.connection_handle,
		    req.data.esp_process_until_data.is_video,
		    req.data.esp_process_until_data.is_audio,
		    &(req.data.esp_process_until_data.trigger_data));
		break;

	    case E_REQUEST_TYPE_ESP_SET_PROCESS_FROM:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_ESP_PROCESS_FROM_SET;
		ms_status = HandleEspSetProcessFrom(
		    req.data.esp_process_from_data.connection_handle,
		    req.data.esp_process_from_data.is_video,
		    req.data.esp_process_from_data.is_audio,
		    &(req.data.esp_process_from_data.trigger_data));
		break;

	    case E_REQUEST_TYPE_ESP_RESET:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_ESP_RESET;
		ms_status = HandleEspReset(
		    req.data.esp_reset_data.connection_handle,
		    req.data.esp_reset_data.is_video,
		    req.data.esp_reset_data.is_audio);
		break;

	    case E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM:
                res.nfy_data.data.clocksync_set_alarm_data.alarm_handle = MS_CDI_PROXY_ALARM_HANDLE_INVALID;   /* Initialize the alarm handle */
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CLOCKSYNC_SET_ALARM;
		ms_status = HandleClockSyncSetAlarm(
		    req.data.clocksync_set_alarm_data.connection_handle,
		    req.data.clocksync_set_alarm_data.pts,
		    req.data.clocksync_set_alarm_data.alarm_callback,
		    req.p_user_data,
		    &res.nfy_data.data.clocksync_set_alarm_data.alarm_handle);
		break;

	    case E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_CLOCKSYNC_CANCEL_ALARM;
		ms_status = HandleClockSyncCancelAlarm(
		    req.data.clocksync_cancel_alarm_data.connection_handle,
		    req.data.clocksync_cancel_alarm_data.alarm_handle);
		break;

#endif /* ENABLE_DYNAMIC */

	    case E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODER_CHUNK_RELEASED;
			ms_status = HandleTranscodeOutputReleaseChunk(
        	    req.data.transcoder_release_chunk_data.transcoder_fd,
				req.data.transcoder_release_chunk_data.bytes_to_release,
				&res.nfy_data.data.transcoder_chunk_released_data.events,
				&res.nfy_data.data.transcoder_chunk_released_data.offset,
				&res.nfy_data.data.transcoder_chunk_released_data.length,
				&res.nfy_data.data.transcoder_chunk_released_data.length_aux);
			break;

	    case E_REQUEST_TYPE_GET_TRANSCODER_STATUS:
			res.nfy_data.type =
				E_CDISERVER_NFY_TYPE_TRANSCODER_STATUS;
			ms_status = HandleGetTranscoderOutputStatus(
        	    req.data.get_transcoder_status_data.transcoder_fd,
        	    req.data.get_transcoder_status_data.perform_eof_check,
				&res.nfy_data.data.transcoder_status_data.events,
				&res.nfy_data.data.transcoder_status_data.offset,
				&res.nfy_data.data.transcoder_status_data.length,
				&res.nfy_data.data.transcoder_status_data.length_aux,
				&res.nfy_data.data.transcoder_status_data.tx_metadata);
			break;

	    case E_REQUEST_TYPE_SET_WMA_EXTRA_DATA:
			ms_status = HandleSetWmaExtraData(
		    req.data.set_wma_extra_data_info.connection_handle,
		    req.data.set_wma_extra_data_info.p_wma_extra_data,
		    req.data.set_wma_extra_data_info.p_wma_extra_data_size);

		break;

	    case E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED:
                res.nfy_data.type =
		    E_CDISERVER_NFY_TYPE_QUERY_ENDIANES_SUPPORTED;
				ms_status = HandleQueryEndianesSupported(req.data.query_codec_cap_data.connection_handle,
														 &res.nfy_data.data.query_endianes_supported_data.endianes_supported);
		break;

	    case E_REQUEST_TYPE_PRINT_DEVICE_DEBUG:
		  HandlePrintDeviceDebug();
		break;

        case E_REQUEST_TYPE_TERMINATE_SERVER:
            is_running = 0;
            break;

#ifdef MS_ENABLE_USB_CAM_LIVE
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OPENED;
            ms_status = HandleDVBCI_CTRL_Open(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_TERMINATED;
            ms_status = HandleDVBCI_CTRL_Terminate(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_CONFIGURED;
            ms_status = HandleDVBCI_CTRL_Configure(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_CHUNK_ADDED;
            ms_status = HandleDVBCI_CTRL_InputChunkAdd(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_GET_STATUS:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_EVENTS_STATUS;
            ms_status = HandleDVBCI_CTRL_GetEventsStatus(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED;
            ms_status = HandleDVBCI_CTRL_OutputChunkListRelease(&req, &res);
            break;
        case E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT:
            res.nfy_data.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_ABORT_RESP;
            ms_status = HandleDVBCI_CTRL_InputChunkAbort(&req, &res);
            break;
#endif
            default:
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- received unexpected request.type %d",
			      req.type);
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Unhandled request arrived to CDIServer");
                break;
        }

	/* report end of operation to watchdog */
	WATCHDOG_EndOp(watchdog_handle);

	XDEBUG_TRACE2_3("Request done. request=%s Result=%s, time=%u",
			CdiServerRequestToString(req.type),
			MS_COMMON_StatusToString(ms_status),
			MS_PORT_GetTimeInMilli());

/* if kernel debug dump is enabled then on error dump the kernel debug */
#ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
 	if (ms_status != MS_STATUS_OK)
	    PrintKernelDebug();
#endif
	/* assert if an error occured - but continue the error handling */
	MS_ASSERT(ms_status == MS_STATUS_OK);

        /* send reponse if needed */
        switch (req.type)
        {
            case E_REQUEST_TYPE_PREPARE_CHUNK_INPUT:
	    case E_REQUEST_TYPE_MMAP_CHUNK_INPUT:
	    case E_REQUEST_TYPE_UNMAP_CHUNK_INPUT:
            case E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT:
            case E_REQUEST_TYPE_PREPARE_VIDEO_DECODER:
            case E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER:
            case E_REQUEST_TYPE_PREPARE_AUDIO_DECODER:
            case E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER:
            case E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER:
            case E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER:
            case E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE:
	    case E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC:
            case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE:
	    case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER:
            case E_REQUEST_TYPE_START_DECODERS:
            case E_REQUEST_TYPE_STOP_DECODERS:
	    case E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD:
	    case E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD:
	    case E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED:
	    case E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS:
	    case E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS:
            case E_REQUEST_TYPE_EMPTY_BUFFERS:
	    case E_REQUEST_TYPE_START_VIDEO_ES_FILTER:
	    case E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER:
	    case E_REQUEST_TYPE_START_AUDIO_ES_FILTER:
	    case E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER:
	    case E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL:
	    case E_REQUEST_TYPE_GET_PTS:
	    case E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS:
	    case E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR:
	    case E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT:
	    case E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT:
	    case E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q:
		case E_REQUEST_TYPE_TERMINATE_OUTPUT:
		case E_REQUEST_TYPE_TERMINATE_TRANSCODING:
	    case E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS:
	    case E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS:
	    case E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK:
	    case E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER:
		case E_REQUEST_TYPE_STOP_OUTPUT:
		case E_REQUEST_TYPE_FLUSH_OUTPUT:
		case E_REQUEST_TYPE_START_OUTPUT:
		case E_REQUEST_TYPE_START_TRANSCODING_DEVICES:
		case E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES:
	    case E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS:
	    case E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS:
	    case E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR:
	    case E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR:
		case E_REQUEST_TYPE_UPDATE_MUXER_MONITOR:
	    case E_REQUEST_TYPE_PREPARE_CLOCK_SYNC:
	    case E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC:
	    case E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY:
	    case E_REQUEST_TYPE_INJECT_DISCONTINUITY:
#ifdef ENABLE_DYNAMIC
	    case E_REQUEST_TYPE_MPM_NOTIFY_OFFSET:
	    case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE:
	    case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED:
	    case E_REQUEST_TYPE_ESP_SELECT_SOURCE:
	    case E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL:
	    case E_REQUEST_TYPE_ESP_SET_PROCESS_FROM:
	    case E_REQUEST_TYPE_ESP_RESET:
	    case E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM:
	    case E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM:
#endif /* ENABLE_DYNAMIC */

            case E_REQUEST_TYPE_GPDMA_REGISTER:
		case E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER:
            case E_REQUEST_TYPE_CMD_REGISTER:
            case E_REQUEST_TYPE_PREPARE_GPDMA:
            case E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS:
            case E_REQUEST_TYPE_TERMINATE_GPDMA:
            case E_REQUEST_TYPE_ALLOCATE_CMD:
            case E_REQUEST_TYPE_DEALLOCATE_CMD:
            case E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST:
            case E_REQUEST_TYPE_GPDMA_GET_EVENTS:
	    case E_REQUEST_TYPE_SET_WMA_EXTRA_DATA:
	    case E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED:
	    case E_REQUEST_TYPE_IPTV_INPUT_REGISTER:
		case E_REQUEST_TYPE_PREPARE_OUTPUT:
		case E_REQUEST_TYPE_PREPARE_TRANSCODING:

	    case E_REQUEST_TYPE_GET_TRANSCODER_STATUS:
	    case E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK:
#ifdef ENABLE_TRANSCODING
		case E_REQUEST_TYPE_TRANSCODER_READ_METADATA:
#endif
#ifdef MS_ENABLE_USB_CAM_LIVE
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN:
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE:
        case E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE:
        case E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD:
        case E_REQUEST_TYPE_DVBCI_GET_STATUS:
        case E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT:
        case E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE:
#endif
		/* if callback was requested - return to the callback */
		if (req.p_func)
		{
		    /* set response return status */
		    res.nfy_data.ms_status = ms_status;
		    /* switch to event manager context */
		    EVENTMGR_CallNfyFunc(CDIServerEventMgrCallback,
					 XNULL,
					 &res,
					 sizeof(res));

		}
		break;

	    case E_REQUEST_TYPE_PRINT_DEVICE_DEBUG:
		/* no need to return callback after printing the debug */
		break;

	    case E_REQUEST_TYPE_CALL_ME_NOW:
		/* we already called the requested function from the cdi server
            case E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD:
            case E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD:
		   context, no need to call any callback */
		break;

            case E_REQUEST_TYPE_TERMINATE_SERVER:
		/* ignore for now */
                break;

	    case E_REQUEST_TYPE_INVALID:
	    case E_REQUEST_TYPE_LAST:
		XDEBUG_ASSERT_ZERO("Unexpected");
		break;
        }
    }

    XDEBUG_TRACE2_0("CDI Server closes \n");
    MS_PORT_DestroySemaphore(CdiServerSem);
    CdiServerSem = XNULL;

    INITERM_ThreadIsDown("cdi_server");

    XDEBUG_TRACE3_0("CDIServer Responses callback exiting");
    return NULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CDIServerEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: Callback from the event manager. This function is called
  due to a request from the CDI server thread, to switch
  context to the event manager thread.
  \Parameters:
  \- nfy_data : Contains information passed from the CDI server thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CDIServerEventMgrCallback");

    RESPONSE *p_response;

    XDEBUG_TRACE3_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(RESPONSE));

    p_response = (RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;

    /* Call the callback */
    p_response->p_func(&p_response->nfy_data);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void LoadConfiguration(void)
/*!<
  \Description: Load config file params
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("LoadConfiguration");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    MS_STATUS  ms_status = MS_STATUS_OK;
    char      *p;
    int        i;
    XULONG     procfs_devices_path_length = 0;
    /* Initialize the pointers array */
    for (i=0; i<MS_PROCFS_MAX_PATHS; i++)
    {
	ProcfsDevicesPaths[i] = NULL;
    }

    /* Initialize the paths buffer */
    ProcfsDevicesPathsBuffer[0] = '\0';
    ProcfsDevicesPathsBuffer[sizeof(ProcfsDevicesPathsBuffer) -1] = '\0'; /* Set the last char to NULL */

    /* Read the paths string from the configuration file */
    ms_status = CONFIG_MGR_GetValueStr(
	"ProcfsDevicesPaths",
	sizeof(ProcfsDevicesPathsBuffer),
	ProcfsDevicesPathsBuffer,
	&procfs_devices_path_length);

    /* Make sure that the string was read properly */
    MS_ASSERT(ProcfsDevicesPathsBuffer[sizeof(ProcfsDevicesPathsBuffer) -1] == '\0');

    if ((ms_status == MS_STATUS_OK)
	&& (ProcfsDevicesPathsBuffer[sizeof(ProcfsDevicesPathsBuffer) -1] == '\0'))
    {
	XDEBUG_TRACE1_1("ProcfsDevicesPathsBuffer=[%s]",
			ProcfsDevicesPathsBuffer);
	p = ProcfsDevicesPathsBuffer;
	for (i=0; i<MS_PROCFS_MAX_PATHS; i++)
	{
	    /* Find the first character of the current path.
	       The character value must not be equal to the
	       MS_PROCFS_STRING_DELIMITER_CHAR */
	    while(*p == MS_PROCFS_STRING_DELIMITER_CHAR)
	    {
		/* Omit the MS_PROCFS_STRING_DELIMITER_CHAR
		   and set to NULL character */
		*p = '\0';
		p++;
	    }
	    /* If reached to the end of the string then break */
	    if (*p == '\0')
	    {
		break;
	    }

	    /* Save a pointer to the current path */
	    ProcfsDevicesPaths[i] = p;
	    /*Find the end of the current path */
	    p = strchr(p, MS_PROCFS_STRING_DELIMITER_CHAR);
	    /* If failed to find the MS_PROCFS_STRING_DELIMITER_CHAR then break */
	    if (p == NULL)
	    {
		break;
	    }
	}
	for (i=0; (i<MS_PROCFS_MAX_PATHS) && (ProcfsDevicesPaths[i] != 0); i++)
	{
	    XDEBUG_TRACE1_1("Found procfs path: %s", ProcfsDevicesPaths[i]);
	    MS_ASSERT(strlen(ProcfsDevicesPaths[i]) <= MS_PROCFS_PATH_LENGTH);
	}
    }
    else
    {
	XDEBUG_WARN1_1("Failed to get ProcfsDevicesPaths "
		       "from config file, status = %s.",
		       MS_COMMON_StatusToString(ms_status));
	ProcfsDevicesPathsBuffer[0] = '\0';
	ms_status = MS_STATUS_OK;
    }

    MS_TEST_HOOKS_UPDATE_VALUE(E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH,(int*)ProcfsDevicesPaths[0]);

#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareChunkInput(
    _in_  const char     *chunk_input_dev_name,
#ifdef ENABLE_LP64_SUPPORT
    _in_  size_t           buffer_size,
#else
    _in_  unsigned int    buffer_size,
#endif
    _in_  unsigned int    packet_size,
    _in_  uint32_t        max_queue_size_supported,
    _out_ int            *p_chunk_input_dev_fd,
    _out_ uint32_t       *p_chunk_input_max_queue_size,
    _out_ uint32_t       *p_chunk_input_required_alignment,
    _out_ uint32_t       *p_reserved_chunk_size ,
    _out_ uint32_t       *p_max_reverse_injection,
    _out_ uint32_t       *p_max_pids_to_monitor,
    _out_ XBOOL 	 *p_is_tpid_monitor_supported,
    _out_ XBOOL          *p_is_get_device_instance_supported)
/*!<
  \Description: Prepares chunk input for playback.
  \Parameters:
  \- input_dev_name : name of the chunk input device to open.
  \- buffer_size : The size of the input buffer to request.
  \- packet_size : The size of the packet to be used when alignment calcs are needed
  \- max_queue_size_supported : input param indicates the max queue size supported.
  \- p_chunk_input_dev_fd : Will store the file descriptor of the chunk input device.
  \- p_chunk_input_max_queue_size : Will store the max queue size of the chunk input.
  \- p_chunk_input_required_alignment : Will store the required alignment of the
  chunk input
  \- p_max_reverse_injection: Will store the max size of data injection in bytes
  between a reverse discontinuity command and end of data injection
  or 0 if DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE is not supported
  \- p_max_pids_to_monitor: must be >= 1 if feature supported.
  will be 0 otherwise.
  We only set the video or the audio pid, so 1 in enough.
  \- p_is_tpid_monitor_supported: true if the feature is supported.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error from the chunk input
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareChunkInput");
    MS_STATUS   ms_status = MS_STATUS_OK;
    int 	res;
    int         reserved_chunks_size;
	uint32_t	max_buffer_size_supported = 0;

    XDEBUG_TRACE3_0("IN");

    /* set values to uninitialized */
    *p_chunk_input_dev_fd = -1;

    /* open chunk input device */
    *p_chunk_input_dev_fd = MS_open(chunk_input_dev_name, O_RDWR);
    if (*p_chunk_input_dev_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, open() returned -1",
		      chunk_input_dev_name);
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- CDIServer opened chunk input - fd is %d",
		    *p_chunk_input_dev_fd);

    /* get all relevant info from chunk input capabilities */
    ms_status = GetChunkInputCaps(*p_chunk_input_dev_fd,
				  p_chunk_input_max_queue_size,
				  p_chunk_input_required_alignment,
				  p_max_reverse_injection,
				  p_max_pids_to_monitor,
				  p_is_tpid_monitor_supported,
				  p_is_get_device_instance_supported,
				  &max_buffer_size_supported);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if(*p_chunk_input_max_queue_size > max_queue_size_supported)
    {
	XDEBUG_TRACE1_2("max queue size returned from chunk input caps changed from %d to %d ",
			*p_chunk_input_max_queue_size ,
			max_queue_size_supported);
	*p_chunk_input_max_queue_size = max_queue_size_supported ;
    }
    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- chunk input caps: , "
		    "required alignment is %d, max reverse injection is %d",
		    *p_chunk_input_required_alignment,
		    *p_max_reverse_injection);

    /*We need to add to buffer size the size of reserved chunks.
      the size of reserved chunks is multiply of number of reserved with the
      size of each reserved chunk.
      as reserved chunks is the exact number of the chunks queue ,
      we only need to calculate the size of each reserved chunk.
      the size is alignement depended and calculated as below :
      lcm(packet_size , alignment) / packet_size -1.
    */
    /*In case the alignement is a muliple of packet size  ,
      then we will not have no need for reserved area.*/
    if((packet_size % *p_chunk_input_required_alignment) ==0)
    {
	*p_reserved_chunk_size = 0 ;
    }
    else
    {
	*p_reserved_chunk_size = MSUTILS_Lcm( packet_size,
					      *p_chunk_input_required_alignment);
    }
    reserved_chunks_size =
	((*p_chunk_input_max_queue_size) * (*p_reserved_chunk_size));
    /* for doing memmap, size must be multiple of PAGE_SIZE */
    reserved_chunks_size = ROUND_UP(reserved_chunks_size,
				    MS_PORT_GetPageSize()) ;

    buffer_size += reserved_chunks_size ;

    /* validate that the buffer size is a multiple of PAGE_SIZE */
    if ((buffer_size % MS_PORT_GetPageSize()) != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- Chunk input buffer size must be a multiple of "
		      "PAGESIZE. PAGE_SIZE=%lu,"
		      " but requested buffer_size=%d",
		      MS_PORT_GetPageSize(),
		      buffer_size);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if (max_buffer_size_supported != 0)
    {
	   /* if max_buffer_size_supported is non-zero we need to validate the requested buffer size*/
   		if(buffer_size > max_buffer_size_supported)
   		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- Requested chunk input buffer size exceeds MaxBufferSize !! "
						  "Max buffer size : %d, Requested : %d",
						   max_buffer_size_supported, buffer_size);
			XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    	}
		else
		{
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Max buffer size : %d"
						" Unused buffer in drivers : %d",
						max_buffer_size_supported, max_buffer_size_supported - buffer_size);
		}
    }

    /* Set the input buffer size */
    if ((res = MS_ioctl(*p_chunk_input_dev_fd,
			DEMUX_SET_BUFFER_SIZE,
			&buffer_size)) != 0)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- demux set buffer size failed with"
		      " error %d", res);
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- demux buffer size was set to %d (buffer=%d, reserved=%d)",
		    buffer_size,
		    buffer_size-reserved_chunks_size ,
		    reserved_chunks_size);


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Prepare chunk input done - status = %s",
		    MS_COMMON_StatusToString(ms_status));

    /*
      if an error occured undo what's needed
    */
    if (ms_status != MS_STATUS_OK)
    {
	/* close demux input if it was opened */
	if (*p_chunk_input_dev_fd != -1)
	{
	    MS_close(*p_chunk_input_dev_fd);
	}
    }
#ifdef ENABLE_NAGRA_DRM_SIM
    if (MS_STATUS_OK == ms_status)
    {
        CDI_SIM_registerChunkInput(chunk_input_dev_name, *p_chunk_input_dev_fd);
    }
#endif /* ENABLE_NAGRA_DRM_SIM */


    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleMmapChunkInput(
    _in_  int             chunk_input_dev_fd,
    _in_  unsigned int    buffer_size,
    _in_  XBOOL           get_device_instance,
    _out_ char          **p_mmaped_buffer_address,
    _out_ DeviceInstance *p_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMmapChunkInput");
    MS_STATUS   ms_status = MS_STATUS_OK;
    int 	events;

#ifdef WRITE_CHUNK_INPUT_CHUNKS_TO_DISK
    /* sanity */
    if(WCTD_get_index_from_fd(chunk_input_dev_fd) >= 0)
    {
        MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- file already opened for this chunk_input_dev_fd.");
    }
    else
    {
        int WCTD_i = WCTD_get_index_from_fd(0);   //need the first empty slot
        if(WCTD_i < 0)
        {
            MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- no Empty slot in the Array.");
        }
        else
        {
            WCTD_fd_2_file_map[WCTD_i].dev_fd = chunk_input_dev_fd;
            WCTD_filename_counter++;
                sprintf(WCTD_current_filename,"outstream%d_%d.ts",chunk_input_dev_fd,WCTD_filename_counter);
            WCTD_fd_2_file_map[WCTD_i].p_file = fopen(WCTD_current_filename,"w");
            if( WCTD_fd_2_file_map[WCTD_i].p_file != NULL)
            {
                XDEBUG_TRACE1_3("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- opened file %s for dumping chunks to disk. chunk_input_dev_fd=%d WCTD_i=%d",
                WCTD_current_filename,
                chunk_input_dev_fd,
                WCTD_i);
            }
            else
            {
                MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- failed to open the dest file.");
            }
        }
    }
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK */

#ifdef  VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER
    {
        g_packet_count = 0;
        int pidmap_index;
        for (pidmap_index = 0 ; pidmap_index <  MAX_PIDS_TO_EXPECT_IN_A_TS ; pidmap_index++)
        {
            /* remember that 0 is valid PID */
            cc_to_pid_map[pidmap_index].pid = -1;
            cc_to_pid_map[pidmap_index].in_use = false;
            cc_to_pid_map[pidmap_index].cc = -1;
        }
    }
#endif /*  VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER */


    /* set values to uninitialized */
    *p_mmaped_buffer_address = NULL;

    /* Chunk input must work with mmaped buffer */
    *p_mmaped_buffer_address =
	(char*) mmap(0,
		     buffer_size,
		     (unsigned)PROT_READ|(unsigned)PROT_WRITE,
		     MAP_SHARED,
		     chunk_input_dev_fd,
		     0);
    if (*p_mmaped_buffer_address == MAP_FAILED)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- mmap buffer failed");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- mmaped buffer successfully in address %p",
		    *p_mmaped_buffer_address);

    events = (DEMUX_EVENT_CHUNK_LIST_COMPLETED |
	      DEMUX_EVENT_CHUNK_QUEUE_EMPTY);
#ifdef CDI_ISSUE_10_SUPPORT
    events = ((unsigned) events |
              (DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED |
               DEMUX_EVENT_TPIDMONITOR_OVERFLOW));
#endif /* CDI_ISSUE_10_SUPPORT */

    if (MS_ioctl(chunk_input_dev_fd,
		 DEMUX_SUBSCRIBE_EVENTS,
		 (void*)events) != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not subscribe to events"
		       " on chunk input");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

    XDEBUG_TRACE2_1("Registered for events on the demux chunk input_fd: %d",
		    chunk_input_dev_fd);


/* Get the demux input device instance:
     First, get the caps versions (it was done earlier).
     Then, get the device instance, as long
     as the caps support it */
    if (get_device_instance == XTRUE)
    {
	if(MS_ioctl(chunk_input_dev_fd,
		    DEMUX_CHUNKINPUT_GET_DEVICE_INSTANCE,
		    p_device_instance) < 0)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- demux input  get device instance failed, fd = %d",
			  chunk_input_dev_fd);
	    XERR_RAISE(ms_status,
		       MS_STATUS_DEMUX_INPUT_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- demux input fd = %d, device instance = %X",
			    chunk_input_dev_fd,
			    *p_device_instance);
	}

    }
    else
    {
	XDEBUG_WARN1_1("-MS_CDI_CONTROL- get device instance is not supported, fd = %d",
		       chunk_input_dev_fd);
	*p_device_instance = DEVICE_INSTANCE_INVALID;

#ifdef MS_TEST_HOOKS_ENABLED
	XDEBUG_WARN1_0("in Ms test, override the value, as our driver doesn't support it");
	/* set p_device_instance to demux0 value */
	*p_device_instance = 456;
#endif /* MS_TEST_HOOKS_ENABLED */

    }


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- mmap chunk input done - status = %s",
		    MS_COMMON_StatusToString(ms_status));

    /*
      if an error occured undo what's needed
    */
    if (ms_status != MS_STATUS_OK)
    {
	/* memory unmap the demux input buffer if it was mapped successfully */
	if((*p_mmaped_buffer_address != NULL) &&
	   (*p_mmaped_buffer_address != MAP_FAILED))
	{
	    munmap(*p_mmaped_buffer_address, buffer_size);
	}
    }
#ifdef ENABLE_NAGRA_DRM_SIM
    if (MS_STATUS_OK == ms_status && *p_mmaped_buffer_address != NULL)
    {
        CDI_SIM_setChunkInputBufferPointer(*p_mmaped_buffer_address, buffer_size, chunk_input_dev_fd);
    }
#endif /* ENABLE_NAGRA_DRM_SIM */

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS GetChunkInputCaps(
    _in_  int             chunk_input_dev_fd,
    _out_ uint32_t        *p_chunk_input_max_queue_size,
    _out_ uint32_t        *p_chunk_input_required_alignment,
    _out_ uint32_t        *p_max_reverse_injection,
    _out_ uint32_t        *p_max_pids_to_monitor,
    _out_ XBOOL 	  *p_is_tpid_monitor_supported,
    _out_ XBOOL           *p_is_get_device_instance_supported,
    _out_ uint32_t		*max_buffer_size_supported)
/*!<
  \Description: Get capabilities from chunk input.
  \Parameters:
  \- chunk_input_dev_fd : the file descriptor of the chunk input device.
  \- p_chunk_input_max_queue_size : Will store the max queue size of the chunk input.
  \- p_chunk_input_required_alignment : Will store the required alignment of the
  chunk input
  \- p_max_reverse_injection: Will store the max size of data injection in bytes
  between a reverse discontinuity command and end of data injection
  or 0 if DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE is not supported
  \- p_max_pids_to_monitor: must be >= 1 if feature supported.
  will be 0 otherwise.
  We only set the video or the audio pid, so 1 in enough.
  \- p_is_tpid_monitor_supported: true if the feature is supported.
  \- max_buffer_size_supported - Returns the Max Buffer Size supported by chunk input if caps version >= DEMUX_CHUNKINPUT_CAP_V4.
							Will be 0 for caps version < DEMUX_CHUNKINPUT_CAP_V4.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error from the chunk input
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetChunkInputCaps");
    MS_STATUS               ms_status = MS_STATUS_OK;
    uint32_t                chunk_input_caps_version;
    DemuxChunkinputCapsEx   chunk_input_caps_ex;
    DemuxChunkinputCapsV0   caps_v0;
    DemuxChunkinputCapsV1   caps_v1;
#ifdef CDI_ISSUE_10_SUPPORT
    DemuxChunkinputCapsV2   caps_v2; /* was never used by MS */
    DemuxChunkinputCapsV3   caps_v3; /* from cdi issue8:
                                        contains smooth rewind and tpid monitoring */
    DemuxChunkinputCapsV4   caps_v4;
#endif /* CDI_ISSUE_10_SUPPORT */


    XDEBUG_TRACE3_0("IN");

	*max_buffer_size_supported = 0;

    /* only if max reverse injection is supported will be non-zero */
    *p_max_reverse_injection = 0;

    /* only if TPID monitoring is supported, this will be true and max_pids_to_monitor will be non-zero */
    *p_is_tpid_monitor_supported = XFALSE;
    *p_max_pids_to_monitor = 0;

    /* only if the get_device_instance, thie will be true */
    *p_is_get_device_instance_supported = XFALSE;

    /* get the max entries in queue and the required alignment */
    if (MS_ioctl(chunk_input_dev_fd,
		 DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS,
		 &chunk_input_caps_version) != 0)

    {

	XDEBUG_ERR2_0("-MS_CDI_CONTROL- DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS failed");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

    /* according to the fill chunk input caps version, fill the structure to be passed
       to DEMUX_CHUNKINPUT_GET_CAPS_EX */
#ifdef CDI_ISSUE_10_SUPPORT
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
   	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DEMUX_CHUNKINPUT_CAP_V4");
	chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V4;
	chunk_input_caps_ex.capability = (void*)&caps_v4;
	chunk_input_caps_ex.capabilitySize = sizeof(caps_v4);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DEMUX_CHUNKINPUT_CAP_V3");

	chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V3;
	chunk_input_caps_ex.capability = (void*)&caps_v3;
	chunk_input_caps_ex.capabilitySize = sizeof(caps_v3);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DEMUX_CHUNKINPUT_CAP_V2");
	chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V2;
	chunk_input_caps_ex.capability = (void*)&caps_v2;
	chunk_input_caps_ex.capabilitySize = sizeof(caps_v2);
    }
    else
#endif /* CDI_ISSUE_10_SUPPORT */
	if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
	{
	    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DEMUX_CHUNKINPUT_CAP_V1");
	    chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V1;
	    chunk_input_caps_ex.capability = &caps_v1;
	    chunk_input_caps_ex.capabilitySize = sizeof(caps_v1);
	}
	else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
	{
	    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DEMUX_CHUNKINPUT_CAP_V0");
	    chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V0;
	    chunk_input_caps_ex.capability = (void*)&caps_v0;
	    chunk_input_caps_ex.capabilitySize = sizeof(caps_v0);
	}
	else
	{
	    /* comment just to suppress MISRA warning; assert doesn't exist in release */
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported chunk input caps version");
	}

    /* Get the demux chunk input capabilities */
    if (MS_ioctl(chunk_input_dev_fd,
		 DEMUX_CHUNKINPUT_GET_CAPS_EX,
		 &chunk_input_caps_ex) != 0)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to get chunk input caps fd=%d ",
		      chunk_input_dev_fd);
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- Failed to get chunk input caps");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

    /* retrieve caps' info according to caps version */
#ifdef CDI_ISSUE_10_SUPPORT
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
	*p_chunk_input_max_queue_size = caps_v4.numChunkQueueEntriesMax;
	*p_chunk_input_required_alignment = caps_v4.chunkStartAlignment;
	*max_buffer_size_supported = caps_v4.bufferSizeMax;

	if(XBOOLIFY(caps_v4.features &
		    DEMUX_CHUNKINPUT_FEATURE_GET_DEVICE_INSTANCE))
	{
	    *p_is_get_device_instance_supported = XTRUE;
	    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input support get device instance");
	}

	if(XBOOLIFY(caps_v4.commands &
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE))
	{
	    /* valid reverseInjectionSizeMax only if smooth discont is set */
	    *p_max_reverse_injection = caps_v4.reverseInjectionSizeMax;
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- chunk input supports smooth "
			    "rewind. max_reverseinjection=%d",
			    *p_max_reverse_injection);
	}
	if (XBOOLIFY(caps_v4.features &
		     DEMUX_CHUNKINPUT_FEATURE_TPID_MONITORING))
	{
	    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- chunk input supports TPID "
			    "Monitoring, numTpidMonitorDataBlocks=%d, "
			    "numTpidMonitoredMax=%d, "
			    "ptsDiscontinuityThreshold=%d",
			    caps_v4.numTpidMonitorDataBlocks,
			    caps_v4.numTpidsMonitoredMax,
			    caps_v4.ptsDiscontinuityThreshold);
	    MS_ASSERT(caps_v4.numTpidMonitorDataBlocks > 1);
	    MS_ASSERT(caps_v4.numTpidsMonitoredMax >= 1);
	    if (caps_v4.numTpidsMonitoredMax >= 1 )
	    {
		*p_is_tpid_monitor_supported = XTRUE;
	    }
	    *p_max_pids_to_monitor = caps_v4.numTpidsMonitoredMax;
	}
    if(XBOOLIFY(caps_v4.features &
				DEMUX_CHUNKINPUT_FEATURE_INCOMPLETE_PACKETS ))
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Incomplete packets can be handled by this chunk input device");
    }
    else
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Incomplete packets can NOT be handled by this chunk input device");
    }
    }

    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
	*p_chunk_input_max_queue_size = caps_v3.numChunkQueueEntriesMax;
	*p_chunk_input_required_alignment = caps_v3.chunkStartAlignment;

	if(XBOOLIFY(caps_v3.features &
		    DEMUX_CHUNKINPUT_FEATURE_GET_DEVICE_INSTANCE))
	{
	    *p_is_get_device_instance_supported = XTRUE;
	    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input support get device instance");
	}

	if(XBOOLIFY(caps_v3.commands &
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE))
	{
	    /* valid reverseInjectionSizeMax only if smooth discont is set */
	    *p_max_reverse_injection = caps_v3.reverseInjectionSizeMax;
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- chunk input supports smooth "
			    "rewind. max_reverseinjection=%d",
			    *p_max_reverse_injection);
	}
	if (XBOOLIFY(caps_v3.features &
		     DEMUX_CHUNKINPUT_FEATURE_TPID_MONITORING))
	{
	    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- chunk input supports TPID "
			    "Monitoring, numTpidMonitorDataBlocks=%d, "
			    "numTpidMonitoredMax=%d, "
			    "ptsDiscontinuityThreshold=%d",
			    caps_v3.numTpidMonitorDataBlocks,
			    caps_v3.numTpidsMonitoredMax,
			    caps_v3.ptsDiscontinuityThreshold);
	    MS_ASSERT(caps_v3.numTpidMonitorDataBlocks > 1);
	    MS_ASSERT(caps_v3.numTpidsMonitoredMax >= 1);
	    if (caps_v3.numTpidsMonitoredMax >= 1 )
	    {
		*p_is_tpid_monitor_supported = XTRUE;
	    }
	    *p_max_pids_to_monitor = caps_v3.numTpidsMonitoredMax;
	}
    if(XBOOLIFY(caps_v3.features &
				DEMUX_CHUNKINPUT_FEATURE_INCOMPLETE_PACKETS ))
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Incomplete packets can be handled by this chunk input device");
    }
    else
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Incomplete packets can NOT be handled by this chunk input device");
    }
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
	*p_chunk_input_max_queue_size = caps_v2.numChunkQueueEntriesMax;
	*p_chunk_input_required_alignment = caps_v2.chunkStartAlignment;

	if(XBOOLIFY(caps_v2.features &
		    DEMUX_CHUNKINPUT_FEATURE_GET_DEVICE_INSTANCE))
	{
	    *p_is_get_device_instance_supported = XTRUE;
	    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input support get device instance");
	}

    }
    else
#endif /* CDI_ISSUE_10_SUPPORT */
	if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
	{
	    *p_chunk_input_max_queue_size = caps_v1.numChunkQueueEntriesMax;
	    *p_chunk_input_required_alignment = caps_v1.chunkStartAlignment;
	    MS_ASSERT(XBOOLIFY(caps_v1.features &
			       DEMUX_CHUNKINPUT_FEATURE_CHUNK_LIST));
	    if(XBOOLIFY(caps_v1.features &
			DEMUX_CHUNKINPUT_FEATURE_GET_DEVICE_INSTANCE))
	    {
		*p_is_get_device_instance_supported = XTRUE;
		XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input support get device instance");
	    }

	}
	else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
	{
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- CHUNKINPUT CAPS V0: "
			   "we are using CHUNK LIST ANYHOW!!!");
	    *p_chunk_input_max_queue_size = caps_v0.numChunkQueueEntriesMax;
	    *p_chunk_input_required_alignment = caps_v0.chunkStartAlignment;
	}
	else
	{
	    /* just to suppress MISRA warning; assert is out in release */
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported chunk input caps");
	}

#ifdef CDI_ISSUE8_SIMULATOR
    CDI_ISSUE8_SIM_GetChunkInputSmoothRewindCaps(p_max_reverse_injection);
#endif

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- get caps for chunk input done - "
		    "status = %s", MS_COMMON_StatusToString(ms_status));
    if (*p_is_get_device_instance_supported == XFALSE)
    {
	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- get device instance not suport");
    }

    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleUnmapChunkInput(
    _in_ int        chunk_input_fd,
    _in_ void 	   *mmaped_buffer_address,
    _in_ unsigned   buffer_size)
/*!<
  \Description: Handles the request to unmap the chunk input
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- demux_input_mmaped_buffer - address of the memory mapped demux chunk
  input buffer. The memory will be unmmaped.
  \- demux_input_buffer_size - size of the memory mapped demux input buffer.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error from the chunk input
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnmapChunkInput");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");

#ifdef WRITE_CHUNK_INPUT_CHUNKS_TO_DISK
    int WCTD_i = WCTD_get_index_from_fd(chunk_input_fd);
    if(WCTD_i < 0)
    {
        MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- no file opened for this chunk_input_dev_fd.");
    }
    else
    {
        if(fclose(WCTD_fd_2_file_map[WCTD_i].p_file) == 0)
        {
            WCTD_fd_2_file_map[WCTD_i].dev_fd = 0;
            WCTD_fd_2_file_map[WCTD_i].p_file = NULL;
            XDEBUG_TRACE1_1("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- closed file for chunk_input_fd=%d success",chunk_input_fd);
        }
        else
        {
            MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- failed to close the file.");
        }
    }
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK */

    /* unmap buffer, if previously mapped */
    if (mmaped_buffer_address && (mmaped_buffer_address != MAP_FAILED))
    {
        if ((res = munmap(mmaped_buffer_address, buffer_size)) != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- munmap of the demux buffer %p"
			  " failed, res = %d",
			  mmaped_buffer_address, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_DEMUX_INPUT_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- unmapped the demux buffer %p\n",
			    mmaped_buffer_address);
	}
    }

    return ms_status;
}



/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateChunkInput(
    _in_ int        chunk_input_fd)
/*!<
  \Description: Handles the request to terminates the chunk input
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error from the chunk input
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateChunkInput");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");

    /* close chunk input */
    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid chunk input fd (%d) to close",
		      chunk_input_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	if ((res = MS_close(chunk_input_fd)) != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- chunk input close fd=%d,"
			  " failed, res = %d",
			  chunk_input_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed chunk input %d\n",
			    chunk_input_fd);
	}
    }
#ifdef ENABLE_NAGRA_DRM_SIM
    if (MS_STATUS_OK == ms_status)
    {
        CDI_SIM_unregisterChunkInput(chunk_input_fd);
    }
#endif /* ENABLE_NAGRA_DRM_SIM */
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareVideoDecoder(
    _in_  XCONNECTION                 connection_handle,
    _in_  const char  	             *video_decoder_dev_name,
    _in_  ITEM_VIDEO_ENCODING_TYPE    encoding_type,
    _in_  XBOOL                       is_cdi_issue8_supported,
    _out_ int         	              *p_video_decoder_fd,
    _out_ uint32_t                    *p_video_decoding_modes,
    _out_ SMOOTH_REVERSE_OVERLAP      *p_smooth_reverse_overlap,
    _out_  XBOOL                       *p_is_video_decoder_support_pts,
    _out_ XBOOL                       *p_is_video_decoder_support_enhanced_modes)
/*!<
  \Description: Prepares video decoder
  \Parameters:
  \- video_decoder_dev_name : name of video decoder to open.
  \- p_video_decoder_fd : Will store the file descriptor of the video decoder
  if the client requested to prepare the video decoder.
  \- encoding_type : encoding type (eg MPEG2/MPEG4) to gets its capabilities
  \- p_video_decoding_modes : Will store the decoding mode supported for this enc
  \- p_smooth_reverse_overlap: Will store the required overlap when doing

  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoder
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareVideoDecoder");

    MS_STATUS               ms_status = MS_STATUS_OK;
    XBOOL is_video_decoder_codec_configurable = XFALSE;
    MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE    codec_configure;
    XBOOL ignore_codec_config_return = XFALSE;


    XDEBUG_TRACE3_0("IN");

    /* set values to uninitialized */
    *p_video_decoder_fd = MS_CDI_PROXY_open(video_decoder_dev_name, O_RDWR);
    if (*p_video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, res = -1",
		      video_decoder_dev_name);
	XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- video decoder opened, fd = %d\n",
			*p_video_decoder_fd);
    }

    /* query video decoder capabilities, for the given encoding type:
       1. supported decoding modes,
       2. smooth rewind supported, and required overlap in smooth rewind */
    if (GetVideoDecoderCaps(connection_handle,
				    *p_video_decoder_fd,
				    encoding_type,
				    is_cdi_issue8_supported,
				    p_video_decoding_modes,
				    p_smooth_reverse_overlap,
			    p_is_video_decoder_support_pts,
							p_is_video_decoder_support_enhanced_modes,
							&is_video_decoder_codec_configurable) != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL-  get caps of video_decoder %d failed, using defaults",
		      *p_video_decoder_fd);
    }

    XDEBUG_TRACE1_6("-MS_CDI_CONTROL- caps of video decoder %d, for "
                    "encoding_type=%d are decoding_modes=%d, "
                    "smooth_reverse_overlap=%d, "
					"enhanced_modes=%d, "
					"codec configurable=%d",
		    *p_video_decoder_fd,
		    encoding_type,
		    *p_video_decoding_modes,
		    *p_smooth_reverse_overlap,
					*p_is_video_decoder_support_enhanced_modes,
					is_video_decoder_codec_configurable);

	if (XTRUE==is_video_decoder_codec_configurable)
	{ /*if the bit is on in the featuers, the below shall be called prior to start*/

	    memset(&codec_configure, 0, sizeof(codec_configure));
		/* There's some ambiguity about what to do with codec_configure IOCTL in BRCM and ST boxes.
			IF the chip reports this capability then BRCM expect this IOCTL to be called with empty args
			and ST doesn't want this to be called. If we call this IOCTL with empty args then
			ST drivers return error. THis code is an attempt to make the code work on both vendors.*/
		ignore_codec_config_return = XTRUE;
	    ms_status = HandleConfigureCodec(connection_handle, *p_video_decoder_fd, codec_configure);
	    if ( ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- configuring video decoder codec failed despite feature available");
		if (ignore_codec_config_return != XTRUE)
		{
			XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
		}
		else
		{
			ms_status = MS_STATUS_OK;
			XDEBUG_WARN1_0("-MS_CDI_CONTROL- configuring video decoder codec with null params failed. Ignoring error. ");
		}
	    }
	}
XDEBUG_EXIT_POINT:
    /*
       on error no need to undo something since only open video decoder
       could raise error
    */
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Prepare video decoder done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS GetVideoDecoderCaps(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         video_decoder_dev_fd,
    _in_  ITEM_VIDEO_ENCODING_TYPE    enc_type,
    _in_  XBOOL                       is_cdi_issue8_supported,
    _out_ uint32_t                    *p_video_decoding_modes,
    _out_ SMOOTH_REVERSE_OVERLAP      *p_smooth_reverse_overlap,
    _out_ XBOOL                       *p_is_video_decoder_support_pts,
    _out_ XBOOL                       *p_is_video_decoder_support_enhanced_modes,
	_out_ XBOOL                       *p_is_video_decoder_codec_configurable)
/*!<
  \Description: Get capabilities from video decoder for given encoding type
  \Parameters:
  \- video_decoder_dev_fd : the file descriptor of the video decoder device.
  \- encoding_type : encoding type (eg MPEG2/MPEG4) to gets its capabilities
  \- p_video_decoding_modes : Will store the decoding mode supported for this enc
  \- p_smooth_reverse_overlap: Will store the required overlap when doing
  smooth rewind. unsupported is one of the values in this enum
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from thevideo decoder
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetVideoDecoderCaps");

    MS_STATUS   ms_status = MS_STATUS_OK;

#ifndef CDI_ISSUE_10_SUPPORT
    *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_1_GOP;
    *p_video_decoding_modes = VIDEO_DECODER_SKIP_NONE;
    *p_is_video_decoder_support_pts = XFALSE;
    *p_is_video_decoder_support_enhanced_modes = XFALSE;
    *p_is_video_decoder_codec_configurable = XFALSE;
#else /* CDI_ISSUE_10_SUPPORT */

    uint32_t    cdi_encoding_type;
    int         res;
    uint32_t    generic_features;
    uint32_t    format_features;
    uint32_t    format_decodingModes;
    uint32_t    format_reverseInjectionOverlap;

    /* only if supported will be set otherwise */
    *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_UNSUPPORTED;
    *p_video_decoding_modes = VIDEO_DECODER_SKIP_NONE;

    if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2)
    {
        cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
    }
    else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)
    {
        cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
    }
    else if(enc_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC)
    {
        cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
    }
    else
    {
        XDEBUG_ERR2_3("-MS_CDI_CONTROL- Video encoding type invalid, con=%lu, fd=%d, type=%d",
                       connection_handle,
                       video_decoder_dev_fd,
                       enc_type);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* query decoder capabilities */
    res = MS_CDI_PROXY_VideoDecoderGetCaps(connection_handle,
					   video_decoder_dev_fd,
					   cdi_encoding_type,
					   &generic_features,
					   &format_features,
					   &format_decodingModes,
					   &format_reverseInjectionOverlap);

    if (res != 0)
    {
        XDEBUG_ERR2_3("-MS_CDI_CONTROL- MS_CDI_PROXY_VideoDecoderGetCaps failed con=%lu, fd=%d, res=%d",
                       connection_handle,
                       video_decoder_dev_fd,
                       res);
        XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }

    XDEBUG_TRACE1_4(
	"-MS_CDI_CONTROL- generic_features=0x%x, format_features=0x%x, "
	"format_decodingModes=0x%x, format_reverseInjectionOverlap=0x%x",
	generic_features,
	format_features,
	format_decodingModes,
	format_reverseInjectionOverlap);

    switch(format_reverseInjectionOverlap)
    {
    case 0: /* all bits off - no capabilities */
        *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_UNSUPPORTED;
        break;
    case VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_NONE:
        *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_NONE;
        break;
    case VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_1PIC:
        *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_1_FRAME;
        break;
    case VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_1RAU:
        *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_1_GOP;
        break;
    case VIDEO_DECODER_REVERSE_INJECTION_OVERLAP_2RAU:
        *p_smooth_reverse_overlap = SMOOTH_REVERSE_OVERLAP_2_GOPS;
        break;
    default:
        XDEBUG_ERR2_1("-MS_CDI_CONTROL- MS_CDI_PROXY_VideoDecoderGetCaps returned invalid "\
		      "format_reverseInjectionOverlap value %d", format_reverseInjectionOverlap);
        XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
        break;
    }

    /* check if PTS is supported */
    *p_is_video_decoder_support_pts =
            XBOOLIFY(generic_features & VIDEO_DECODER_FEATURE_PTS_AVAILABLE);
    *p_is_video_decoder_support_enhanced_modes =
            XBOOLIFY(generic_features & VIDEO_DECODER_FEATURE_SET_STREAM_MODE);
#ifdef VIDEO_DECODER_FEATURE_CONFIGURE
    *p_is_video_decoder_codec_configurable =
            XBOOLIFY(generic_features & VIDEO_DECODER_FEATURE_CONFIGURE);
#else
	*p_is_video_decoder_codec_configurable = XFALSE;
#endif /*VIDEO_DECODER_FEATURE_CONFIGURE*/
    if(*p_is_video_decoder_support_pts == XFALSE)
    {
	XDEBUG_WARN1_0("PTS from video not supported");
    }

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- get caps for video decoder done - "
		    "status = %s", MS_COMMON_StatusToString(ms_status));

#endif /* CDI_ISSUE_10_SUPPORT */

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateVideoDecoder(
    _in_ XCONNECTION connection_handle,
    _in_ XBOOL       stop_video_decoder,
    _in_ int 	     video_decoder_fd,
    _in_ XBOOL       is_video_decoder_support_enhanced_modes)
/*!<
  \Description: Handles the request to terminate the video decoder
  \Parameters:
  \- stop_video_decoder - whether to stop the video decoder.
  \- video_decoder_fd - file descriptor of the video decoder.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateVideoDecoder");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;
    CDISERVER_DECODING_MODE mode;
    XDEBUG_TRACE3_0("IN");

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid video decoder fd (-1) to terminate");
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/* stop video decoder if requested */
	if (stop_video_decoder)
	{
	    res = MS_CDI_PROXY_VideoDecoderStop(connection_handle,
						video_decoder_fd);
	    if( res != 0 )
	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping video_decoder %d failed, res = %d",
			      video_decoder_fd, res);
		ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped video decoder %d\n",
				video_decoder_fd);
	    }
	}

	/*
	   resetting video decoder speed to 1000 - this may required if
	   the decoders are not closed and used for live viewing
	   Note that the initial video decoder speed must be zero.
	   The display chunk relies on that and will not set it to 1000
	   again.
	*/
	res = MS_CDI_PROXY_VideoDecoderSetSpeed(connection_handle ,
						video_decoder_fd,
						(void*)1000);

	if(res != 0 )
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- resetting video decoder speed to 1000 fd=%d, "
			  "failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- reset video decoder speed to +1000 %d\n",
			    video_decoder_fd);
	}

	/*
	   resetting video decoder decoding mode back to default (SKIP_NONE)
	   this may required if the decoders are not closed and used for
	   live viewing
	*/
	mode.video_decoder_mode.streamMode = VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD;
	mode.video_decoder_mode.u.skipMode = VIDEO_DECODER_SKIP_NONE;
	mode.is_video_decoder_support_enhanced_modes = is_video_decoder_support_enhanced_modes;
	res=MS_CDI_PROXY_VideoDecoderSetDecodingMode(connection_handle,
						     video_decoder_fd,
						     (void*)&mode);
	if(res != 0 )
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- resetting video decoder mode to VIDEO_DECODER_SKIP_NONE fd=%d, "
			  "failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- reset video decoder mode to VIDEO_DECODER_SKIP_NONE %d\n",
			    video_decoder_fd);
	}

	/* close video decoder */
	if ((res = MS_CDI_PROXY_close(video_decoder_fd)) != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- video decoder close fd=%d, failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed video decoder %d\n",
			    video_decoder_fd);
	}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareAudioDecoder(
    _in_  XCONNECTION     connection_handle,
    _in_  const char  	  *audio_decoder_dev_name,
    _out_ int         	  *p_audio_decoder_fd)
/*!<
  \Description: Prepares the audio decoder.
  \Parameters:
  \- audio_decoder_dev_name : name of audio decoder to open.
  \- p_audio_decoder_fd : Will store the file descriptor of the audio decoder
  if the client requested to prepare the audio decoder.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareAudioDecoder");

    MS_STATUS               ms_status = MS_STATUS_OK;


    XDEBUG_TRACE3_0("IN");

    *p_audio_decoder_fd = MS_CDI_PROXY_open(audio_decoder_dev_name, O_RDWR);
    if (*p_audio_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, res = -1", audio_decoder_dev_name);
	XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- audio decoder opened, fd = %d\n",
			*p_audio_decoder_fd);
    }



XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Prepare audio decoder done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateAudioDecoder(
    _in_ XCONNECTION connection_handle,
    _in_ XBOOL       stop_audio_decoder,
    _in_ int 	     audio_decoder_fd)
/*!<
  \Description: Handles the request to terminates the audio decoder
  \Parameters:
  \- stop_audio_decoder - whether to stop the audio decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.

  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateAudioDecoder");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");

    if (audio_decoder_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid audio decoder fd (-1) to terminate");
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/* stop audio decoder if requested */
	if (stop_audio_decoder)
	{
	    res = MS_CDI_PROXY_AudioDecoderStop(connection_handle,
						audio_decoder_fd);
	    if(res != 0)

	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping audio_decoder %d failed, res = %d",
			      audio_decoder_fd, res);
		ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped audio decoder %d\n",
				audio_decoder_fd);
	    }
	}

	/* close audio decoder */
	if ((res = MS_CDI_PROXY_close(audio_decoder_fd)) != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- audio decoder close fd=%d, failed, res = %d",
			  audio_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed audio decoder %d\n",
			    audio_decoder_fd);
	}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareSubtitlesDecoder(
    _in_  XCONNECTION     connection_handle,
    _in_  const char  	  *subtitles_decoder_dev_name,
    _out_ int         	  *p_subtitles_decoder_fd)
/*!<
  \Description: Prepares the subtitles decoder.
  \Parameters:
  \- subtitles_decoder_dev_name : name of subtitles decoder to open.
  \- p_subtitles_decoder_fd : Will store the file descriptor of the subtitles decoder
  if the client requested to prepare the subtitles decoder.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareSubtitlesDecoder");

    MS_STATUS               ms_status = MS_STATUS_OK;
    int                     res ;


    XDEBUG_TRACE3_0("IN");

    *p_subtitles_decoder_fd = MS_CDI_PROXY_open(subtitles_decoder_dev_name, O_RDWR);
    if (*p_subtitles_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, res = -1", subtitles_decoder_dev_name);
	XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles decoder opened, fd = %d\n",
			*p_subtitles_decoder_fd);
    }

    /* flush subtitles decoder */
    res = MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(connection_handle,
						       *p_subtitles_decoder_fd);
    if( res ==0 )
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles_decoder %d flushed",
			*p_subtitles_decoder_fd);
    }
    else
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- flushing subtitles_decoder %d failed",
		      *p_subtitles_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
    }


XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Prepare subtitles decoder done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateSubtitlesDecoder(
    _in_ XCONNECTION connection_handle,
    _in_ XBOOL       stop_subtitles_decoder,
    _in_ int 	     subtitles_decoder_fd)
/*!<
  \Description: Handles the request to terminates the subtitles decoder
  \Parameters:
  \- stop_subtitles_decoder - whether to stop the subtitles decoder.
  \- subtitles_decoder_fd - file descriptor of the subtitles decoder.

  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateSubtitlesDecoder");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");


    if (subtitles_decoder_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid subtitles decoder fd (-1) to terminate");
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/* stop subtitles decoder if requested */
	if (stop_subtitles_decoder)
	{
	    res = MS_CDI_PROXY_SubtitlesDecoderStop(connection_handle,
						    subtitles_decoder_fd);
	    if(res != 0)

	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping subtitles_decoder %d failed, res = %d",
			      subtitles_decoder_fd, res);
		ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped subtitles decoder %d\n",
				subtitles_decoder_fd);
	    }
	}

	/* flush subtitles decoder */
	res = MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(connection_handle,
							   subtitles_decoder_fd);
	if( res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- flushing subtitles_decoder %d failed, res = %d",
			  subtitles_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles_decoder %d flushed",
			    subtitles_decoder_fd);
	}

	/* close subtitles decoder */
	if ((res = MS_CDI_PROXY_close(subtitles_decoder_fd)) != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- subtitles decoder close fd=%d, failed, res = %d",
			  subtitles_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed audio decoder %d\n",
			    subtitles_decoder_fd);
	}
    }

    return ms_status;
}
PRVFUNC MS_STATUS HandlePrepareClockSync(
    _in_  XCONNECTION     connection_handle,
    _in_  const char  	  *clock_sync_dev_name,
    _out_ int         	  *p_clock_sync_fd,
    _out_ uint32_t        *p_clock_features,
    _out_ uint32_t        *p_pcr_modes,
    _out_ uint32_t        *p_max_jitter_tolerance)
/*!<
  \Description: Prepares the clock sync.
  \Parameters:
  \- clock_sync_dev_name : name of audio decoder to open.
  \- p_clock_sync_fd : Will store the file descriptor of the audio decoder
  if the client requested to prepare the audio decoder.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareClockSync");

    MS_STATUS               ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");

    *p_clock_sync_fd = MS_CDI_PROXY_open(clock_sync_dev_name, O_RDWR);
    if (*p_clock_sync_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, res = -1", clock_sync_dev_name);
	XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- clock sync opened, fd = %d\n",
			*p_clock_sync_fd);
    }

    /* query clock-sync capabilities */
    if (GetClockSyncCaps(connection_handle,
			 *p_clock_sync_fd,
			 p_clock_features,
			 p_pcr_modes,
			 p_max_jitter_tolerance) != MS_STATUS_OK)
    {
	*p_clock_features = 0;
	*p_pcr_modes = 0;
	*p_max_jitter_tolerance = 0;
	XDEBUG_ERR1_1("-MS_CDI_CONTROL-  get caps of clock-sync %d failed, using defaults",
		      *p_clock_sync_fd);
    }

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Prepare clock sync done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS GetClockSyncCaps(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         clock_sync_dev_fd,
    _out_ uint32_t                    *p_clock_sync_features,
    _out_ uint32_t                    *p_clock_sync_pcr_modes,
    _out_ uint32_t                    *p_clock_sync_max_jitter_tolerance)
/*!<
  \Description: Get capabilities from clock sync
  \Parameters:
  \- clock_sync_dev_fd : the file descriptor of the clock sync device.
  \- p_clock_sync_features : will store the features supported for this clock-sync
  \- p_clock_sync_pcr_modes : Will store the PCR modes supported for this clock-sync
  \- p_clock_sync_max_jitter_tolerance : Will store the max jitter-tolerance possible for this clock-sync
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetClockSyncCaps");

    MS_STATUS   ms_status = MS_STATUS_OK;

    int         res;

    /* query clock-sync capabilities */
    res = MS_CDI_PROXY_ClockSyncGetCaps(connection_handle,
					clock_sync_dev_fd,
					p_clock_sync_features,
					p_clock_sync_pcr_modes,
					p_clock_sync_max_jitter_tolerance);
    if (res != 0)
    {
        XDEBUG_ERR2_3("-MS_CDI_CONTROL- MS_CDI_PROXY_ClockSyncGetCaps failed con=%lu, fd=%d, res=%d",
                       connection_handle,
                       clock_sync_dev_fd,
                       res);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_3(
	"-MS_CDI_CONTROL- features=0x%x, pcr_modes=0x%x, "
	"max_jitter_tolerance=0x%x",
	*p_clock_sync_features,
	*p_clock_sync_pcr_modes,
	*p_clock_sync_max_jitter_tolerance);

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- get caps for clock sync done - "
		    "status = %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateClockSync(
    _in_ XCONNECTION connection_handle,
    _in_ int 	     clock_sync_fd)
/*!<
  \Description: Handles the request to terminates the clock sync
  \Parameters:
  \- stop_clock_sync - whether to stop the clock sync.
  \- clock_sync_fd - file descriptor of the clock sync.

  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateClockSync");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");

    if (clock_sync_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid clock sync fd (-1) to terminate");
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/* close clock sync */
	if ((res = MS_CDI_PROXY_close(clock_sync_fd)) != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- clock sync close fd=%d, failed, res = %d",
			  clock_sync_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed clock sync %d\n",
			    clock_sync_fd);
	}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleConfigureChunkInputTpidMonitor(
    _in_ int        chunk_input_fd,
    _in_ uint32_t   pid)
/*!<
  \Description: Configures the chunk input to monitor PTSs in the data
  of the given PID.
  \Parameters:
  \- chunk_input_fd : chunk input file descriptor.
  \- pid : pid in which to look for PTSs.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error when calling CDI
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureChunkInputTpidMonitor");

    MS_STATUS ms_status = MS_STATUS_OK;
    DemuxTPIDMonitorConfigure config;
    uint32_t pids_array[1];

    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid chunk input fd (-1)");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if ((pid > ITEM_INVALID_PID) ||
	((uint16_t)pid == ITEM_INVALID_PID))
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalud PID %lu", pid);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    config.tpidMonitorEvents = (DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR |
				DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR);
    config.dataBlockThreshold = 1;
    config.numTpids = 1;
    config.tpids = pids_array;
    pids_array[0] = pid;

    if ( MS_ioctl(chunk_input_fd,
		  DEMUX_CHUNKINPUT_TPIDMONITOR_CONFIGURE,
		  &config) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- config TPID monitor failed");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- configured TPID monitor, events=%d, "
                    "threshold=%d  pid = %d",
		    config.tpidMonitorEvents,
		    config.dataBlockThreshold,
		    config.tpids[0]);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleAddChunkToChunkInput(
    _in_  int       chunk_input_fd,
    _in_  void     *p_address,
    _in_  int       num_bytes,
    _in_  uint32_t  chunk_id,
    _in_  XBOOL     is_cdi_issue8_supported)
/*!<
  \Description: Adds a chunk to the chunk input queue.
  \Parameters:
  \- chunk_input_fd : chunk input file descriptor.
  \- p_address : address of the content to release.
  \- num_bytes : num bytes to release.
  \- chunk_id : id of the chunk.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error when calling CDI
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAddChunkToChunkInput");

    MS_STATUS ms_status = MS_STATUS_OK;
    DemuxChunkListReady    chunks;    /* support old cdi versions */
    DemuxChunkDescriptor   chunk;     /* support old cdi versions */

#ifdef CDI_ISSUE_10_SUPPORT
    DemuxChunkListReadyEx  chunks_ex; /* from cdi issue 8 */
    DemuxChunkDescriptorEx chunk_ex;  /* from cdi issue 8 */
#endif /* CDI_ISSUE_10_SUPPORT */

#if PRINT_FIRST_BYTES_IN_MPEG2_TS
    int i;
#endif

#if PRINT_CHUNK_RELEASE_AND_COMPLETE
    XDEBUG_TRACE1_4("-MS_CDI_CONTROL- Adding chunk to chunk input queue. "
		    "chunk input fd = %d, p_address = %p, num bytes = %d "
		    "chunk_id = %d",
		    chunk_input_fd,
		    p_address,
		    num_bytes,
		    chunk_id);
#else
    XDEBUG_TRACE3_4("Adding chunk to chunk input queue. "
		    "chunk input fd = %d, p_address = %p, num bytes = %d "
		    "chunk_id = %d",
		    chunk_input_fd,
		    p_address,
		    num_bytes,
		    chunk_id);
#endif

#if PRINT_FIRST_BYTES_IN_MPEG2_TS
    MS_PRINT(("packet bytes are:\n"));
    for (i=0 ; i<NUM_BYTES_TO_PRINT ; ++i)
    {
	if (i % 188 == 0)
	    MS_PRINT(("**** %d: ", i));
	MS_PRINT("%x ", ((unsigned char*)p_address)[i]);
	if ((i+1) % 188 == 0)
	    MS_PRINT(("\n"));
    }
    MS_PRINT(("\n"));
#endif

#ifdef WRITE_CHUNK_INPUT_CHUNKS_TO_DISK
    int WCTD_i = WCTD_get_index_from_fd(chunk_input_fd);
    if(WCTD_i < 0)
    {
        MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- no file opened for this chunk_input_dev_fd.");
    }
    else
    {
        if( WCTD_fd_2_file_map[WCTD_i].p_file != NULL)
        {
            XDEBUG_TRACE1_2("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- about to write %d bytes to file for chunk_input_fd=%d",num_bytes,chunk_input_fd);
            fwrite(p_address , num_bytes , 1 , WCTD_fd_2_file_map[WCTD_i].p_file );
        }
        else
        {
            MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- failed to open the file. can not write to it.");
        }
    }
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK */


    MS_TEST_HOOKS_NOTIFY_VALUE(E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX, 1);

    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid chunk input fd (-1)");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if (num_bytes <= 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- no bytes to write!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    if (p_address == XNULL)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- invalid address of data chunk!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* prepare the chunk struct */
#ifdef CDI_ISSUE_10_SUPPORT
    if (is_cdi_issue8_supported == XTRUE)
    {
	/* new CDI version - use chunk_list_ready_ex */
	chunk_ex.ptr = p_address;
	chunk_ex.length = num_bytes;
	chunk_ex.chunkID = chunk_id;
	chunk_ex.command = DEMUX_CHUNKINPUT_CMD_DATA;

#if VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
	ValidateMpegTsChunk(chunk_ex.chunkID, chunk_ex.length, chunk_ex.ptr);
#endif /* VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE */

    }
    else
#endif /* CDI_ISSUE_10_SUPPORT */
    {
	/* old drivers */
        chunk.ptr = p_address;
        chunk.length = num_bytes;
        chunk.chunkID = chunk_id;

#if VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
	ValidateMpegTsChunk(chunk.chunkID, chunk.length, chunk.ptr);
#endif /* VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE */

    }

    /* Add the chunk to the queue */
#ifdef CDI_ISSUE_10_SUPPORT
    if (is_cdi_issue8_supported == XTRUE)
    {
	/* set the chunks struct for CHUNK_LIST_READY_EX */
	chunks_ex.numChunks = 1;
	/* As chunklist contains only one chunk , we will assign
	   to the chunkList the same value.*/
	chunks_ex.chunkListID = chunk_id;
	chunks_ex.chunks = &chunk_ex;

#ifdef CDI_ISSUE8_SIMULATOR
	if(CDI_ISSUE8_SIM_ChunkListReadyEx(chunk_input_fd,
					   &chunks_ex) != 0)
#else /* no CDI_ISSUE8_SIMULATOR */

	    if ( MS_ioctl(chunk_input_fd,
			  DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX,
			  &chunks_ex) != 0)
#endif /* CDI_ISSUE8_SIMULATOR */
	    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- chunk list ready EX failed, chunk ID %d", chunk_id);
		XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
	    }
    }
    else
#endif /* CDI_ISSUE_10_SUPPORT */
    {
	/* support old drivers */
        chunks.numChunks = 1;
        chunks.chunks = &chunk;

        /* Add the chunk to the queue */
        if ( MS_ioctl(chunk_input_fd,
                      DEMUX_CHUNKINPUT_CHUNK_LIST_READY,
                      &chunks) != 0)
        {
            XDEBUG_ERR1_1("-MS_CDI_CONTROL- chunk list ready failed, chunk ID %d", chunk_id);
            XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
        }
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

PRVFUNC MS_STATUS HandleAddChunkListToChunkInput(
    _in_ int                            chunk_input_fd,
    _in_ uint32_t 			chunklist_id,
    _in_ uint32_t 			num_chunks,
    _in_ DemuxChunkDescriptorEx* 	chunks)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAddChunkListToChunkInput");

    MS_STATUS ms_status = MS_STATUS_OK;
    DemuxChunkListReadyEx  chunklist_ex;

    MS_TEST_HOOKS_NOTIFY_VALUE(E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX, 1);

    XDEBUG_TRACE2_1("about to add chunklist %lu to chunk input",chunklist_id);

    /*fill struct  */
    memset(&chunklist_ex,0,sizeof(chunklist_ex));
    chunklist_ex.numChunks = num_chunks;
    chunklist_ex.chunkListID = chunklist_id;
    chunklist_ex.chunks = chunks;

#ifdef WRITE_CHUNK_INPUT_CHUNKS_TO_DISK
    DemuxChunkDescriptorEx *ptr = chunks ;
    int WCTD_i = WCTD_get_index_from_fd(chunk_input_fd);
    if(WCTD_i < 0)
    {
        MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- no file opened for this chunk_input_dev_fd.");
    }
    else
    {
        if( WCTD_fd_2_file_map[WCTD_i].p_file != NULL)
        {
            for(i = 0; i < num_chunks ;i++){
                XDEBUG_TRACE1_2("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- about to write %d bytes to file for chunk_input_fd=%d",ptr->length,chunk_input_fd);
                fwrite(ptr->ptr , ptr->length ,1, WCTD_fd_2_file_map[WCTD_i].p_file );
                ++ptr;
            }
        }
        else
        {
            MS_ASSERT_ZERO("-WRITE_CHUNK_INPUT_CHUNKS_TO_DISK- failed to open the file. can not write to it.");
        }
    }
#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK */

    /*call the drivers  */
    if ( MS_ioctl(chunk_input_fd,
		  DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX,
		  &chunklist_ex) != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- chunk list ready failed, chunklist ID %d, errno is %d", chunklist_id,errno);

	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEmptyChunkInputQueue(
    _in_  XCONNECTION connection_handle,
    _in_  int         chunk_input_fd,
    _in_  int         video_decoder_fd,
    _out_ int         *p_flush_res,
    _out_ uint32_t    *p_chunk_id)
/*!<
  \Description: Handles the request to empty the chunk input queue
  \Parameters:
  \- chunk_input_fd : file desciptor of the chunk input device
  \- video_decoder_fd - video decoder file descriptor, to flush
  its rate buffer if necessary (otherwise supply -1).
  Goal is to avoid deadlock if buffer is full and a chunk's
  DMA is waiting to finish
  \- p_flush_res : flush result (0 if already empty, -1 if a chunk is processed).
  \- p_chunk_id : id of the last completed chunk.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error when calling CDI
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEmptyChunkInputQueue");

    int       res;
    MS_STATUS ms_status = MS_STATUS_OK;
    int       events;

    XDEBUG_TRACE2_1("Empty chunk input queue chunk input fd = %d",
		    chunk_input_fd);

    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid chunk input fd (%d)",
		      chunk_input_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

#ifdef HACK_EMPTY_RATE_BUFFER_ON_FLUSH_CHUNK_INPUT_Q
    /* if video decoder fd supplied, flush its rate buffer first.
       may be necessary if the decoder is stopped with a full rate buffer,
       and a chunk has started its way to rate buffers */
    if (video_decoder_fd != -1)
    {
	/* flush video decoder */
	res = MS_CDI_PROXY_VideoDecoderFlushRateBuffer(connection_handle,
						       video_decoder_fd);
	if(res != 0 )
	{
	    XDEBUG_WARN1_2("-MS_CDI_CONTROL- flushing video_decoder %d failed, res = %d",
			   video_decoder_fd, res);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- video_decoder %d flushed",
			    video_decoder_fd);
	}
    }
#endif

    /* we might have a "fake" Q empty event waiting. Clean it before we flush. */
    res = MS_ioctl(chunk_input_fd, DEMUX_GET_EVENTS, &events);
    if (res != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get events from demux input");
    }
    XDEBUG_TRACE3_2("events %d %s\n",
                    events,
		    ( XBOOLIFY((events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY) ?
		      "DEMUX_EVENT_CHUNK_QUEUE_EMPTY" : ""));

    /* call flush queue and expect 0 or -1 with errno==ENXIO
       in case a chunk is being processed */
    *p_flush_res = MS_ioctl(chunk_input_fd, DEMUX_CHUNKINPUT_FLUSH_QUEUE);
    if ((*p_flush_res != 0) &&
	((*p_flush_res != -1) ||
	 ((*p_flush_res == -1) && (errno != ENXIO))))
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- flush queue failed");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE3_2("-MS_CDI_CONTROL- chunk input Q flushed fd=%d, result=%d",
                    chunk_input_fd, *p_flush_res);

    /* we might have a Q empty event generated because:
     * 1) brcm send it even when flush Q returns 0
     * 2) Q was emptied in between those calls.
     * we might have a Chunk Completed event if a chunk was indeed completed in between those calls.
     * We will empty the events to avoid "noise" to the display_chunk filter (we might
     * still wake up on poll, but will receive no events).
     * If we see the Q is empty, we will modify:  p_flush_res = 0 */
    events = 0;
    res = MS_ioctl(chunk_input_fd, DEMUX_GET_EVENTS, &events);
    if (res != 0)
    {
        MS_ASSERT_ZERO("cannot get events from demux input");
    }
    XDEBUG_TRACE3_2("events %d %s\n",
                    events,
		    ( XBOOLIFY((events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY) ?
		      "DEMUX_EVENT_CHUNK_QUEUE_EMPTY" : "not empty, maybe CHUNK_COMPLETED"));
    if (XBOOLIFY(((unsigned)events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY) == XTRUE)
    {
        XDEBUG_TRACE2_0("!!!got a QUEUE_EMPTY after flushign Q, returning p_flush_res = 0!!!\n");
        *p_flush_res = 0;
    }

    /* get the id of the last chunk consumed, will be used if *p_flush_res == 0 */
    res = MS_ioctl(chunk_input_fd, DEMUX_CHUNKINPUT_GET_STATUS, p_chunk_id);
    if (res != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get demux chunk input status");
        p_chunk_id = 0;
    }
    else
    {
	XDEBUG_TRACE1_3("-MS_CDI_CONTROL- chunk input Q flushed fd=%d, result=%d, chunk_id=%d",
			chunk_input_fd, *p_flush_res, *p_chunk_id);
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetChunkInputEvents(
    _in_  int        chunk_input_fd,
    _out_ int      *p_events,
    _out_ uint32_t *p_chunk_id,
    _out_ CDISERVER_TPID_DATA           *p_tpid_data)

/*!<
  \Description: Gets the events of the chunk input and the id of the last
  completed chunk.
  \Parameters:
  \- chunk_input_fd : file desciptor of the chunk input device.
  \- p_event : Will store the events that occured.
  \- p_chunk_id : Will store the id of the last completed chunk.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error when calling CDI
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetChunkInputEvents");

    int res;
    MS_STATUS ms_status = MS_STATUS_OK;

    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid chunk input fd (%d)",
		      chunk_input_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* first get the id of the last chunk consumed */
    res = MS_ioctl(chunk_input_fd, DEMUX_CHUNKINPUT_GET_STATUS, p_chunk_id);
    if (res != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get demux chunk input status");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

#if PRINT_CHUNK_RELEASE_AND_COMPLETE
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Last completed chunk is %d", *p_chunk_id);
#endif

    /*
      now get the event that occured on the demux chunk input.
      if we first get the events and then the status,
      we have a race condition with CHUNK_COMPLETED
      that might cause us to declare only chunk completed,
      but with chunk id of the last chunk in the queue.
    */
    res = MS_ioctl(chunk_input_fd, DEMUX_GET_EVENTS, p_events);
    if (res != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get events from demux input");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

    XDEBUG_TRACE3_2("Got events: %s chunk id %d\n",
		    ( XBOOLIFY((*p_events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY) ?
                      "DEMUX_EVENT_CHUNK_QUEUE_EMPTY" : ""),
                    *p_chunk_id);

    /*
      if Q empty, we shall again get the id of the last chunk consumed,
      due to race condition with QUEUE_EMPTY:
      in case chunk id we got above is NOT the last one,
      but then the queue emptied, we might report Q empty but with
      chunk id that was not the last one fed in demux.
    */
    if (XBOOLIFY((unsigned)(*p_events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY))
    {
	uint32_t previous_chunk_id = *p_chunk_id;
	res = MS_ioctl(chunk_input_fd, DEMUX_CHUNKINPUT_GET_STATUS, p_chunk_id);
	if (res != 0)
	{
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get demux chunk input status");
	    XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
	}

	if (*p_chunk_id != previous_chunk_id)
	{
#if PRINT_CHUNK_RELEASE_AND_COMPLETE
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Last completed chunk is %d", *p_chunk_id);
#endif
	}
    }

    /* if got TPID data event, go to read the TPID data */
    if (XBOOLIFY((unsigned)(*p_events) & DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED))
    {
	ms_status = HandleGetChunkInputTPIDMonitorData(chunk_input_fd,
						       p_tpid_data);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_TRACE3_5("Time now is %d, events=%x, queue empty=%s, chunk list completed=%s, chunk_id=%d",
		    MS_PORT_GetTimeInMilli(),
		    *p_events,
		    XBOOL_TO_STRING(((*p_events) & DEMUX_EVENT_CHUNK_QUEUE_EMPTY) > 0),
		    XBOOL_TO_STRING(((*p_events) & DEMUX_EVENT_CHUNK_LIST_COMPLETED) > 0),
		    *p_chunk_id);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetChunkInputTPIDMonitorData(
    _in_  int                        chunk_input_fd,
    _out_ CDISERVER_TPID_DATA       *p_tpid_data)
/*!<
  \Description: get the available TPID monitor data at the chunk input.
  \Parameters:
  \- chunk_input_fd : file desciptor of the chunk input device.
  \- data_blocks_array_lngth : length of the array to be filled.
  \- p_num_blocks_read : number of entries filled by driver in the array.
  \- data_blocks_array : array to read into.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error when calling CDI
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetChunkInputTPIDMonitorData");

    int                     res;
    MS_STATUS               ms_status = MS_STATUS_OK;
    DemuxTPIDMonitorRead    read_data;
    int                     i;

    if (chunk_input_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid chunk input fd (%d)",
		      chunk_input_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }



    read_data.numDataBlocksToRead     = CDISERVER_MAX_TPID_DATA_BLOCKS;
    read_data.dataBlocks              = p_tpid_data->data_blocks_array;

    read_data.numDataBlocksReturned   = 0;

    res = MS_ioctl(chunk_input_fd, DEMUX_CHUNKINPUT_TPIDMONITOR_READ, &read_data);
    if (res != 0)
    {
	MS_ASSERT_ZERO("-MS_CDI_CONTROL- cannot get tpid data demux input");
	XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }
    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- TPIDMONITOR_READ array length %d, "
                    "returned %d entries",
		    read_data.numDataBlocksToRead,
		    read_data.numDataBlocksReturned);
    MS_ASSERT(read_data.numDataBlocksReturned <= read_data.numDataBlocksToRead);

    p_tpid_data->num_blocks_read = read_data.numDataBlocksReturned;

    for (i = 0; i < (int)read_data.numDataBlocksReturned; i++)
    {
	/* st compiler does like macros with more than 10 lines */
	XDEBUG_TRACE1_6("-MS_CDI_CONTROL- FIRST_PTS=%s, DISCONTINUITY=%s pid %d, chunklist ID %d, PTS (%ld,%lu)",
			(((unsigned) p_tpid_data->data_blocks_array[i].eventDescriptor &
			  DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR) ? "true" : "false"),
			(((unsigned) p_tpid_data->data_blocks_array[i].eventDescriptor &
			  DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR) ? "true" : "false"),
			p_tpid_data->data_blocks_array[i].tpid,
			p_tpid_data->data_blocks_array[i].chunkListID,
			p_tpid_data->data_blocks_array[i].data[0],
			p_tpid_data->data_blocks_array[i].data[1]);

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEmptyBuffers(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 empty_video_rate_buffer,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 empty_audio_rate_buffer,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 empty_subtitles_rate_buffer,
    _in_  XBOOL                 stop_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd)

/*!<
  \Description: Handles the client request to empty one or both rate buffers.
  \Parameters:
  \- empty_video_rate_buffer : If true, then the video decoder rate buffer
  needs to be emptied.
  \- stop_video_decoder : If true then the video decoder must be stopped
  before emptying the buffer. This value is ignored
  if empty_video_rate_buffer is false.
  \- video_decoder_fd : file descriptor of the video decoder. This value is
  ignored if empty_video_rate_buffer is false.
  \- empty_audio_rate_buffer : If true, then the audio decoder rate buffer
  needs to be emptied.
  \- stop_audio_decoder : If true then the audio decoder must be stopped
  before emptying the buffer. This value is ignored
  if empty_audio_rate_buffer is false.
  \- audio_decoder_fd : file descriptor of the audio decoder. This value is
  ignored if empty_audio_rate_buffer is false
  \- empty_subtitles_rate_buffer : If true, then the subtitles decoder rate buffer
  needs to be emptied.
  \- stop_subtitles_decoder : If true then the subtitles decoder must be stopped
  before emptying the buffer. This value is ignored
  if empty_subtitles_rate_buffer is false.
  \- subtitles_decoder_fd : file descriptor of the subtitles decoder. This value is
  ignored if empty_subtitles_rate_buffer is false

  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEmptyBuffers");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    /* verify the video, audio and subtitles fd's are valid, otherwise set failure ms_status */
    if ((stop_video_decoder || empty_video_rate_buffer) &&
	(video_decoder_fd == -1))
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
		      video_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    if ((stop_audio_decoder || empty_audio_rate_buffer) &&
	(audio_decoder_fd == -1))
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio decoder fd (%d)",
		      audio_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }

    if ((stop_subtitles_decoder || empty_subtitles_rate_buffer) &&
        (subtitles_decoder_fd == -1))
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid sutitles decoder fd (%d)",
                      subtitles_decoder_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    /* if needed - stop video decoder */
    if (stop_video_decoder && (video_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_VideoDecoderStop(connection_handle,
					    video_decoder_fd);
	if( res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping video_decoder %d failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped video decoder %d\n",
			    video_decoder_fd);
	}

    }

    /* stop audio decoder if needed */
    if (stop_audio_decoder && (audio_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_AudioDecoderStop(connection_handle,
					    audio_decoder_fd);
	if(res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping audio_decoder %d failed, res = %d",
			  audio_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped audio decoder %d\n",
			    audio_decoder_fd);
	}
    }


    /* stop subtitles decoder if needed */
    if (stop_subtitles_decoder && (subtitles_decoder_fd != -1))
    {
        res = MS_CDI_PROXY_SubtitlesDecoderStop(connection_handle,
                                            subtitles_decoder_fd);
        if(res != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping subtitles_decoder %d failed, res = %d",
                          subtitles_decoder_fd, res);
            ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped subtitles decoder %d\n",
                            subtitles_decoder_fd);
        }
    }

    /* empty the video decoder rate buffer if requested */
    if (empty_video_rate_buffer && (video_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_VideoDecoderFlushRateBuffer(connection_handle,
						       video_decoder_fd);
	if(res != 0 )
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- flushing video_decoder %d failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- video_decoder %d flushed",
			    video_decoder_fd);
	}
    }

    /* empty the audio decoder rate buffer if requested */
    if (empty_audio_rate_buffer && (audio_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_AudioDecoderFlushRateBuffer(connection_handle,
						       audio_decoder_fd);
	if(res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- flushing audio_decoder %d failed, res %d",
			  audio_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- audio_decoder %d flushed",
			    audio_decoder_fd);
	}
    }

    /* empty the subtitles decoder rate buffer if requested */
    if (empty_subtitles_rate_buffer && (subtitles_decoder_fd != -1))
    {
        res = MS_CDI_PROXY_SubtitlesDecoderFlushRateBuffer(connection_handle,
							   subtitles_decoder_fd);
        if(res != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- flushing subtitles_decoder %d failed, res %d",
                          subtitles_decoder_fd, res);
            ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles_decoder %d flushed",
                            subtitles_decoder_fd);
        }
    }

    /* restart the video decoder if was stopped by this function */
    if (stop_video_decoder && (video_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_VideoDecoderStart(connection_handle,
					     video_decoder_fd );
	if(res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- starting video_decoder %d failed, res = %d",
			  video_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- started video decoder %d\n",
			    video_decoder_fd);
	}
    }

    /* restart the audio decoder if was stopped by this function */
    if (stop_audio_decoder && (audio_decoder_fd != -1))
    {
	res = MS_CDI_PROXY_AudioDecoderStart(
	    connection_handle,
	    audio_decoder_fd);
	if(res != 0)
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- start audio decoder fd=%d, failed, res = %d",
			  audio_decoder_fd, res);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- audio start succeeded for decoder %d\n",
			    audio_decoder_fd);
	}
    }
    /* restart the subtitles decoder if was stopped by this function */
    if (stop_subtitles_decoder && (subtitles_decoder_fd != -1))
    {
        res = MS_CDI_PROXY_SubtitlesDecoderStart(
            connection_handle,
            subtitles_decoder_fd);
        if(res != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- start subtitles decoder fd=%d, failed, res = %d",
                          subtitles_decoder_fd, res);
            ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles start succeeded for decoder %d\n",
                            subtitles_decoder_fd);
        }

    }


    return ms_status;
}

/*---------------------------------------------------------------------------*/

PRVFUNC MS_STATUS HandleStartVideoEsFilter(
    _in_  XCONNECTION connection)
/*!<
  \Description: Handles the client request to start the video ES filter.
  \Parameters:
  \- connection : ID of the connection
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ES_FILTER_ERROR on error from the ES filter
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartVideoEsFilter");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    if (MS_ES_FILTER_PROXY_StartVideo(connection) != 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_ES_FILTER_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopVideoEsFilter(
    _in_  XCONNECTION connection)
/*!<
  \Description: Handles the client request to stop the video ES filter.
  \Parameters:
  \- connection : ID of the connection
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ES_FILTER_ERROR on error from the ES filter
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopVideoEsFilter");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    if (MS_ES_FILTER_PROXY_StopVideo(connection) != 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_ES_FILTER_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStartAudioEsFilter(
    _in_  XCONNECTION connection)
/*!<
  \Description: Handles the client request to start the audio ES filter.
  \Parameters:
  \- connection : ID of the connection
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ES_FILTER_ERROR on error from the ES filter
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartAudioEsFilter");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    if (MS_ES_FILTER_PROXY_StartAudio(connection) != 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_ES_FILTER_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopAudioEsFilter(
    _in_  XCONNECTION connection)
/*!<
  \Description: Handles the client request to stop the audio ES filter.
  \Parameters:
  \- connection : ID of the connection
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ES_FILTER_ERROR on error from the ES filter
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopAudioEsFilter");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    if (MS_ES_FILTER_PROXY_StopAudio(connection) != 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_ES_FILTER_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEnableDecodersDiscard(_in_  XCONNECTION connection_handle,
					      _in_  int         audio_fd,
					      _in_  int         subtitles_fd)
/*!<
  \Description: Handles the client request to enable the audio and subtitles decoders
  discard mode.
  \Parameters:
  \- audio_fd :     fd of the audio decoder
  \- subtitles_fd : fd of the subtitles decoder
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders.
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEnableDecodersDiscard");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* If MS uses the discard feature - call it */
#if defined(MS_USE_AUDIO_DECODER_DISCARD_CONTROL)
    int res;

    XDEBUG_TRACE3_0("IN");

    if(audio_fd != -1 || subtitles_fd != -1)
    {
	res = MS_CDI_PROXY_DecodersDiscardControl(connection_handle,
						  audio_fd,
						  subtitles_fd,
                                                  (void*)1);
/* If MS uses the discard feature - call it */
	if(res !=0 )
	{
	    XDEBUG_ERR1_3("-MS_CDI_CONTROL- Enabling decoders discard feature failed, "
			  "audio_fd = %d, subtitles_fd = %d, res = %d",
			  audio_fd,
			  subtitles_fd,
		      res);
	    XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
	}
	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Enabled decoders discard feature");
    }
#else
    MS_ASSERT_ZERO("-MS_CDI_CONTROL- Trying to use discard feature when this "
                   "feature is not supported");
    XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
#endif


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleDisableDecodersDiscard(
    _in_ XCONNECTION connection_handle,
    _in_ int audio_fd,
    _in_ int subtitles_fd)
/*!<
  \Description: Handles the client request to disable the audio and subtitles decoder
  discard mode.
  \Parameters:
  \- fd : ID of the connection
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the audio output
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDisableDecodersDiscard");

    MS_STATUS ms_status = MS_STATUS_OK;

/* If MS uses the discard feature - call it */
#if defined(MS_USE_AUDIO_DECODER_DISCARD_CONTROL)
    int res;

    if(audio_fd != -1 || subtitles_fd != -1)
    {
	res = MS_CDI_PROXY_DecodersDiscardControl(connection_handle,
						  audio_fd,
						  subtitles_fd,
                                                  (void*)0);
    if(res != 0)
    {
	    XDEBUG_ERR1_3("-MS_CDI_CONTROL- Disabling decoders discard feature failed, "
			  "audio_fd = %d, subtitles_fd = %d, res = %d",
			  audio_fd,
			  subtitles_fd,
                res);
        XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
    }
	XDEBUG_TRACE1_0("-MS_CDI_CONTROL- Disabled decoders discard feature");
    }
#else
    MS_ASSERT_ZERO("-MS_CDI_CONTROL- Trying to use discard feature when this "
                   "feature is not supported");
    XERR_RAISE(ms_status, MS_STATUS_DECODERS_ERROR);
#endif


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSetSpeed(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   speed)
/*!<
  \Description: Handles the client request to set the video decoder speed.
  \Parameters:
  \- video_decoder_fd : file descriptor of the video decoder.
  \- speed - the speed to set. 1000 is normal playback speed. false
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR if other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSpeed");

    int res = 0;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
		      video_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);

    }
    else
    {
	/* set the video decoder speed */
#if defined CDI_ISSUE8_SIMULATOR
	if (speed < 0)
	{
	    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- CDI_ISSUE8_SIMULATOR: instead of "
                            "setting negative speed %d, setting positive speed",
			    speed);
	    speed *= (-1);
	}
#endif
	res = MS_CDI_PROXY_VideoDecoderSetSpeed(connection_handle,
						video_decoder_fd,
						(void*)speed);
	if(res != 0)
        {
	    XDEBUG_ERR1_3("-MS_CDI_CONTROL- setting video decoder speed to %d, fd=%d, "
		          "failed, res = %d",
		          speed, video_decoder_fd, res);
	    XERR_RAISE(ms_status,
		       MS_STATUS_DECODERS_ERROR);
        }
        else
        {
  	    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- set video decoder speed to %d, fd = %d",
			    speed, video_decoder_fd);
        }
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSetVideoDecodingMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  CDISERVER_DECODING_MODE  decoding_mode)
/*!<
  \Description: Handles the client request to set the video decoding mode
  \Parameters:
  \- video_decoder_fd - file descriptor of the video decoder.
  \- decoding_mode - One of the value of VIDEO_DECODER_SKIP_*. The deocding
  mode must be supported according the capabilities returned
  when the playback devices were opened.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetVideoDecodingMode");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
		      video_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status,
				      MS_STATUS_ERROR);
    }
    else
    {
	res = MS_CDI_PROXY_VideoDecoderSetDecodingMode(connection_handle,
						       video_decoder_fd,
						       (void*)&decoding_mode);
	if(res != 0 )
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- Set video decoding mode fd=%d "
			  " failed, res = %d",
			  video_decoder_fd,
			  res);
	    XERR_RAISE(ms_status,
		       MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    if (decoding_mode.is_video_decoder_support_enhanced_modes) {
		XDEBUG_TRACE1_3("-MS_CDI_CONTROL- Successfully set enhanced video decoding mode fd=%d "
				"decoding_mode=%d:%d",
				video_decoder_fd,
				decoding_mode.video_decoder_mode.streamMode,
				(decoding_mode.video_decoder_mode.streamMode==VIDEO_DECODER_STREAM_MODE_IFRAME)?decoding_mode.video_decoder_mode.u.iFrameMode:decoding_mode.video_decoder_mode.u.skipMode);
	    }
	    else
	    {
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Successfully set video decoding mode fd=%d "
				"decoding_mode=%d",
				video_decoder_fd,
				decoding_mode.video_decoder_mode.u.skipMode);
	    }
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleConfigureCodec(
    _in_  XCONNECTION                                 connection_handle,
    _in_  int                                         video_decoder_fd,
    _in_  MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE  codec_configure)
/*!<
  \Description: Handles set frame rate
  \Parameters:
  \- video_decoder_fd - file descriptor of the video decoder.
  \- codec_configure - struct contains the frame rate to set.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureCodec");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
		      video_decoder_fd);
	ms_status = MORE_SEVERE_ERROR(ms_status,
				      MS_STATUS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("Calling to MS_CDI_PROXY_VideoDecoderConfigureCodec with frame rate %lu", codec_configure.frame_rate);
	res = MS_CDI_PROXY_VideoDecoderConfigureCodec(connection_handle,
						      video_decoder_fd,
						      (void*)&codec_configure);
	if(res != 0 )
	{
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- configure codec fd=%d "
			  " failed, res = %d",
			  video_decoder_fd,
			  res);
	    XERR_RAISE(ms_status,
		       MS_STATUS_DECODERS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Successfully configure codec fd=%d "
			    "frame_rate=%lu",
			    video_decoder_fd,
			    codec_configure.frame_rate);
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSetClockSyncPcrMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_ STREAMING_MODE         streaming_mode,
    _in_ STREAMING_TYPE         streaming_type)
/*!<
  \Description: Handles the client request to set the clock-sync's pcr mode
  \Parameters:
  \- clock_sync_fd - file descriptor of the clock sync.
  \- pcr_mode - Bitfield where one CLOCK_SYNC_PCRMODE_* bit is set. The pcr
                     mode must be supported according the capabilities returned
		     when the clock sync device was opened.
  \- jitter_tolerance - Teh jitter tolerance value in milliseconds.
                     if pcr_mode is CLOCK_SYNC_PCRMODE_HIGH_JITTER, this value shall be
		     greater than zero and less than or equal to jitterToleranceMax value
		     reported in the device capabilites when clokc sync was opened.
		     This value shall be zero if the pcr_mode is not CLOCK_SYNC_PCRMODE_HIGH_JITTER.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetClockSyncPcrMode");

    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("IN");
    int res = 0;
    MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO set_jitter_info;

    if (clock_sync_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid clock sync fd (%d)",
		      clock_sync_fd);
	ms_status = MS_STATUS_ERROR;
    }
    else
    {
	/*
	   although it allowed according to cdi spec to change the pcr mode on the fly,
	   some driver won't use the new value until the es filter are started again.
	   in order to overcome this we stop the es filter before setting the pcr mode and starting them back.
	 */
	if (streaming_type & STREAMING_TYPE_VIDEO)
	{
	    XDEBUG_TRACE1_0("stop the video es filter before setting closc sync pcr mode, as some drivers don't cosider the new setting until the es filter are restarted");
	    ms_status = HandleStopVideoEsFilter(connection_handle);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
	if (streaming_type & STREAMING_TYPE_AUDIO)
	{
	    XDEBUG_TRACE1_0("stop the audio es filter before setting closc sync pcr mode, as some drivers don't cosider the new setting until the es filter are restarted");
	    ms_status = HandleStopAudioEsFilter(connection_handle);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	set_jitter_info.pcr_mode = pcr_mode;
	set_jitter_info.jitter_tolerance = jitter_tolerance;
	set_jitter_info.streaming_mode = streaming_mode;
	res = MS_CDI_PROXY_ClockSyncSetPcrMode(connection_handle,
					       clock_sync_fd,
					       (void*)&set_jitter_info);

	if(res != 0 )
	{
	    XDEBUG_ERR1_4("-MS_CDI_CONTROL- Set clock sync pcr mode fd=%d pcr_mode=0x%x jitter=%d, "
			  " failed, res = %d",
			  clock_sync_fd,
			  pcr_mode,
			  jitter_tolerance,
			  res);
	    XERR_RAISE(ms_status,
		       MS_STATUS_ERROR);
	}
	else
	{
	    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- Successfully set clock sync pcr mode fd=%d "
			    "pcr_mode=0x%x jitter=%d",
			    clock_sync_fd,
			    pcr_mode,
			    jitter_tolerance);
	}


	if (streaming_type & STREAMING_TYPE_VIDEO)
	{
	    XDEBUG_TRACE1_0("start back the es video filter after setting closc sync pcr mode");
	    ms_status = HandleStartVideoEsFilter(connection_handle);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
	if (streaming_type & STREAMING_TYPE_AUDIO)
	{
	    XDEBUG_TRACE1_0("start back the audio es filter after setting closc sync pcr mode");
	    ms_status = HandleStartAudioEsFilter(connection_handle);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

PRVFUNC MS_STATUS HandleSetClockSyncPcrModeWithoutResetESFilter(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_ STREAMING_MODE         streaming_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetClockSyncPcrModeWithoutResetESFilter");

    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("IN");
    int res = 0;
    MS_CDI_PROXY_CLOCK_SYNC_SET_JITTER_INFO set_jitter_info;


    set_jitter_info.pcr_mode = pcr_mode;
    set_jitter_info.jitter_tolerance = jitter_tolerance;
    set_jitter_info.streaming_mode = streaming_mode;
    res = MS_CDI_PROXY_ClockSyncSetPcrMode(connection_handle,
					   clock_sync_fd,
					   (void*)&set_jitter_info);
    if(res != 0 )
    {
	XDEBUG_ERR1_4("-MS_CDI_CONTROL- Set clock sync pcr mode fd=%d pcr_mode=0x%x jitter=%d, "
		      " failed, res = %d",
		      clock_sync_fd,
		      pcr_mode,
		      jitter_tolerance,
		      res);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_3("-MS_CDI_CONTROL- Successfully set clock sync pcr mode fd=%d "
			"pcr_mode=0x%x jitter=%d",
			clock_sync_fd,
			pcr_mode,
			jitter_tolerance);
    }

XDEBUG_EXIT_POINT:
    return ms_status;

}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStartDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 start_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 start_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 start_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd)
/*!<
  \Description: Handles the client request to start one or both decoders
  \Parameters:
  \- start_video_decoder : if true, the video decoder needs to be started.
  \- video_decoder_fd - file descriptor of the video decoder. This value is
  ignored if start_video_decoder is false.
  \- start_audio_decoder : if true, the audio decoder needs to be started.
  \- audio_decoder_fd - file descriptor of the audio decoder. This value is
  ignored if start_audio_decoder is false.
  \- start_subtitles_decoder : if true, the subtitles decoder needs to be started.
  \- subtitles_decoder_fd - file descriptor of the subtitles decoder. This value is
  ignored if start_subtitles_decoder is false.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartDecoders");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- start_video_decoder=%s, "
		    "start_audio_decoder=%s, start_subtitles_decoder=%s",
			XBOOL_TO_STRING(start_video_decoder),
			XBOOL_TO_STRING(start_audio_decoder),
			XBOOL_TO_STRING(start_subtitles_decoder));


    /* start video decoder if requested */
    if (start_video_decoder)
    {
	if (video_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
			  video_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_ERROR);
	}
	else
	{
	    res = MS_CDI_PROXY_VideoDecoderStart(connection_handle ,
						 video_decoder_fd);
	    if(res != 0)
	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- start video decoder fd=%d, failed, res = %d",
			      video_decoder_fd, res);
		XERR_RAISE(ms_status,
			   MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- started video decoder %d\n",
				video_decoder_fd);
	    }
	}
    }
    /* start audio decoder if requested */
    if (start_audio_decoder)
    {
	if (audio_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio decoder fd (%d)",
			  audio_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_ERROR);
	}
	else
	{
	    res = MS_CDI_PROXY_AudioDecoderStart(connection_handle,
						 audio_decoder_fd);
	    if(res != 0)
	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- start audio decoder fd=%d, failed, res = %d",
			      audio_decoder_fd, res);
		XERR_RAISE(ms_status,
			   MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- audio decoder start succeeded for decoder %d\n",
				audio_decoder_fd);
	    }
	}
    }
    if (start_subtitles_decoder)
    {
	if (subtitles_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid subtitles decoder fd (%d)",
			  subtitles_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_ERROR);
	}
	else
	{
	    res = MS_CDI_PROXY_SubtitlesDecoderStart(connection_handle,
						     subtitles_decoder_fd);
	    if(res != 0)
	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- start subtitles decoder fd=%d, failed, res = %d",
			      subtitles_decoder_fd, res);
		XERR_RAISE(ms_status,
			   MS_STATUS_DECODERS_ERROR);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- subtitles decoder start succeeded for decoder %d\n",
				subtitles_decoder_fd);
	    }
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopDecoders(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 ignore_error_video,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL                 ignore_error_audio,
    _in_  XBOOL                 stop_subtitles_decoder,
    _in_  int                   subtitles_decoder_fd,
    _in_  XBOOL                 ignore_error_subtitles)
/*!<
  \Description: Handles the client request to stop one or both decoders
  \Parameters:
  \- stop_video_decoder : if true, the video decoder needs to be stopped.
  \- video_decoder_fd - file descriptor of the video decoder. This value is
  ignored if stop_video_decoder is false.
  \- ignore_error_video : ignore error if stopping failed. Used when stopping
  decoder after a step without a FRAME PRESENTED msg.
  \- stop_audio_decoder : if true, the audio decoder needs to be stopped.
  \- audio_decoder_fd : file descriptor of the audio decoder. This value is
  ignored if stop_audio_decoder is false.
  \- ignore_error_audio : ignore error if stopping failed.
  \- stop_subtitles_decoder : if true, the subtitles decoder needs to be stopped.
  \- subtitles_decoder_fd : file descriptor of the subtitles decoder. This value is
  ignored if stop_subtitles_decoder is false.
  \- ignore_error_subtitles : ignore error if stopping failed.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopDecoders");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- stop_video_decoder=%s, "
		    "stop_audio_decoder=%s, stop_subtitles_decoder=%s",
			XBOOL_TO_STRING(stop_video_decoder),
			XBOOL_TO_STRING(stop_audio_decoder),
			XBOOL_TO_STRING(stop_subtitles_decoder));

    /* stop video decoder if requested */
    if (stop_video_decoder)
    {
	if (video_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
			  video_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
	}
	else
	{
	    res =  MS_CDI_PROXY_VideoDecoderStop(connection_handle,
						 video_decoder_fd);
	    if(res != 0 )
	    {
		if (ignore_error_video)
		{
		    XDEBUG_WARN1_2("-MS_CDI_CONTROL- stopping video_decoder %d failed, res = %d",
				   video_decoder_fd, res);
		}
		else
		{
		    XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping video_decoder %d failed, res = %d",
				  video_decoder_fd, res);
		    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped video decoder %d\n",
				video_decoder_fd);
	    }
	}
    }

    /* stop audio decoder if requested */
    if (stop_audio_decoder)
    {
	if (audio_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio decoder fd (%d)",
			  audio_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
	}
	else
	{
	    res = MS_CDI_PROXY_AudioDecoderStop(connection_handle,
						audio_decoder_fd);
	    if(res != 0)

	    {
		if (ignore_error_audio)
		{
		    XDEBUG_WARN1_2("-MS_CDI_CONTROL- stopping audio_decoder %d failed, res = %d",
				   audio_decoder_fd, res);
		}
		else
		{
		    XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping audio_decoder %d failed, res = %d",
				  audio_decoder_fd, res);
		    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped audio decoder %d\n",
				audio_decoder_fd);
	    }
	}
    }

/* stop subtitles decoder if requested */
    if (stop_subtitles_decoder)
    {
	if (subtitles_decoder_fd == -1)
	{
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid subtitles decoder fd (%d)",
			  subtitles_decoder_fd);
	    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
	}
	else
	{
	    res = MS_CDI_PROXY_SubtitlesDecoderStop(connection_handle,
						    subtitles_decoder_fd);
	    if(res != 0)

	    {
		if (ignore_error_subtitles)
		{
		    XDEBUG_WARN1_2("-MS_CDI_CONTROL- stopping subtitles_decoder %d failed, res = %d",
				   subtitles_decoder_fd, res);
		}
		else
		{
		    XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping subtitles_decoder %d failed, res = %d",
				  subtitles_decoder_fd, res);
		    ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DECODERS_ERROR);
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped subtitles decoder %d\n",
				subtitles_decoder_fd);
	    }
	}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetVideoDecoderEvents(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _out_ int                   *p_events)
/*!<
  \Description: Handles the client's request to get the video decoder events.
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetVideoDecoderEvents");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE2_0("getting video decoder events");

    /* get events */

    res = MS_CDI_PROXY_VideoDecoderGetEvents(connection_handle,
					     video_decoder_fd,
					     p_events);
    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from video decoder");
	XERR_RAISE(ms_status,
		   MS_STATUS_DECODERS_ERROR);
    }

    XDEBUG_TRACE2_1("video decoder events: %d.\n", *p_events);

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetAudioDecoderEvents(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   audio_decoder_fd,
    _out_ int                   *p_events)
/*!<
  \Description: Handles the client's request to get the video decoder events.
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetAudioDecoderEvents");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE2_0("getting audio decoder events");

    /* get events */
    res = MS_CDI_PROXY_AudioDecoderGetEvents(connection_handle,
					     audio_decoder_fd,
					     p_events);
    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from audio decoder");
	XERR_RAISE(ms_status,
		   MS_STATUS_DECODERS_ERROR);
    }

    XDEBUG_TRACE2_1("audio decoder events: %d.\n", *p_events);

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleVideoDecoderInjectDiscontinuity(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   audio_decoder_fd)
/*!<
  \Description: Handles the client request to inject discontinuity to the
  video decoder. The audio decoder is only needed for workarounds on there
  are driver problems.
  \Parameters:
  \- connection_handle- connection handle of this session.
  \- video_decoder_fd - file descriptor of the video decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleVideoDecoderInjectDiscontinuity");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("Injecting discontinuity to video decoder");

    /*
      TODO: Inject discontinuity is not implemented
      our HACK is to flush the audio decoder rate buffer

      The caller sends the audio decoder fd as well as the video decoder fd
    */
    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video decoder fd (%d)",
		      video_decoder_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    res = MS_CDI_PROXY_VideoDecoderInjectionDiscontinuity(
	connection_handle,
	video_decoder_fd);
    if (res != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- video decoder inject_discontinuity, fd=%d, "
		      "failed, res = %d",
		      video_decoder_fd, res);
	XERR_RAISE(ms_status,
		   MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE2_1("video decoder injected discontinuity, fd=%d",
			video_decoder_fd);
    }

#if FLUSH_AUDIO_ON_DISCONTINUITY

    if (audio_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio decoder fd (%d)",
		      audio_decoder_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_DECODERS_ERROR);
    }
    /*
      With jethead drivers it seem that unless we flush the audio rate buffer
      the decoder is stalling and paces the streaming according to the display speed
      Since STC is based on the audio PTC, flushing the rate buffer of the audio
      resets the STC according to the new PTS
    */
    res = MS_CDI_PROXY_AudioDecoderFlushRateBuffer(connection_handle,
						   audio_decoder_fd);
    if( res != 0)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- failed to flush audio rate buffer, fd (%d)",
		      audio_decoder_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_DECODERS_ERROR);
    }

#endif


XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleInjectDiscontinuity(
    _in_  XCONNECTION             connection_handle,
    _in_  int                     chunk_input_fd,
    _in_  uint32_t                chunk_id,
    _in_  CDISERVER_DISCONT_TYPE  discont_type,
    _in_  uint32_t                video_pid,
    _in_  uint32_t                audio_pid,
    _in_  CDISERVER_DISCONT_DATA  discont_payload)
/*!<
  \Description: Handles the client request to inject discontinuity to the
  video decoder. The audio decoder is only needed for workarounds on there
  are driver problems.
  \Parameters:
  \- connection_handle- connection handle of this session.
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- chunk_id : identifier of the chunk supplied by the caller.
  \- discont_type : which discontinuity command to inject.
  \- video_pid : the video pid on which to inject discontinuity
  [or MS_INVALID_PID if none]
  \- audio_pid : the audio pid on which to inject discontinuity
  [or MS_INVALID_PID if none]
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_INPUT_ERROR on error from the chunk input
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInjectDiscontinuity");

#ifndef CDI_ISSUE_10_SUPPORT
    MS_STATUS ms_status = MS_STATUS_ERROR;
#else /* CDI_ISSUE_10_SUPPORT */

    MS_STATUS ms_status = MS_STATUS_OK;
    DemuxChunkListReadyEx chunks;
    DemuxChunkDescriptorEx chunk;
    uint32_t pids[] = {MS_INVALID_PID, MS_INVALID_PID};
    int num_pids = 0;
    uint32_t discont_command = 0;
    int res = 0;

    if(video_pid != MS_INVALID_PID)
    {
	pids[num_pids] = video_pid;
	num_pids++;
    }
    if(audio_pid != MS_INVALID_PID)
    {
	/* inject discontinuity only on audio pid - TM of audio only streams */
	pids[num_pids] = audio_pid;
	num_pids++;
    }
    MS_ASSERT(num_pids != 0); /* some pid should be supplied */

    /* determine discontinuity type */
    switch(discont_type)
    {
	case E_CDISERVER_DISCONT_TYPE_STREAM:
	    discont_command = DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_STREAM;
	    chunk.ptr = pids;
	    MS_ASSERT(sizeof(pids[0]) == 4); /* according to CDI spec, TPID value is 4 bytes */
	    chunk.length = num_pids * sizeof(pids[0]); /* length of ptr array in bytes */
	    break;
	case E_CDISERVER_DISCONT_TYPE_REVERSE:
	    discont_command = DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_REVERSE;
            chunk.ptr = pids;
            MS_ASSERT(sizeof(pids[0]) == 4); /* according to CDI spec, TPID value is 4 bytes */
            chunk.length = num_pids * sizeof(pids[0]); /* length of ptr array in bytes */
	    break;
	case E_CDISERVER_DISCONT_TYPE_SPLICE:
#ifdef ENABLE_DYNAMIC
		discont_command = DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX;
	    /* set splice discontinuity payload */
	    discont_payload.splice.tpids = pids;
            MS_ASSERT(sizeof(pids[0]) == 4);                                    /* according to CDI spec, TPID value is 4 bytes */
            discont_payload.splice.tpidsLength = num_pids * sizeof(pids[0]);    /* length of tpids array in bytes */

            /* Log the information in splice to be helpful in debugging */
            XDEBUG_WARN1_9("-MS_SPLICE- !MIL video_pid=%u, audio_pid=%u, validityBitmask=0x%X, prevStreamFirstPTSToBeDiscarded=(%ld, %lu), "
                           "nextStreamFirstPTSToBeDisplayed=(%ld, %lu), offsetFromLivePCR=(%ld, %lu)",
                           video_pid, audio_pid,
                           discont_payload.splice.validityBitmask,
                           discont_payload.splice.prevStreamFirstPTSToBeDiscarded.high,
                           discont_payload.splice.prevStreamFirstPTSToBeDiscarded.low,
                           discont_payload.splice.nextStreamFirstPTSToBeDisplayed.high,
                           discont_payload.splice.nextStreamFirstPTSToBeDisplayed.low,
                           discont_payload.splice.offsetFromLivePCR.high,
                           discont_payload.splice.offsetFromLivePCR.low);

	    chunk.ptr = (void *)&(discont_payload.splice);
	    chunk.length = sizeof(DemuxChunkSpliceInfo);
	    break;
#endif /* ENABLE_DYNAMIC */
	case E_CDISERVER_DISCONT_TYPE_INVALID:
	case E_CDISERVER_DISCONT_TYPE_LAST:
	    MS_ASSERT_ZERO("-MS_CDI_CONTROL- invalid discontinuity type to inject");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    /* fill the chunk struct */
    chunk.command = discont_command;
    chunk.chunkID = chunk_id;

    /* fill chunk list struct */
    chunks.numChunks = 1; /* only one chunk with the discontinuity */
    chunks.chunks = &chunk;
    /* As chunklist contains only one chunk, assign to the chunkList same value */
    chunks.chunkListID = chunk_id ;


#ifdef CDI_ISSUE8_SIMULATOR
    res = CDI_ISSUE8_SIM_InjectDiscontinuity(
	   chunk_input_fd,
	   discont_command,
	   &chunks);
#elif defined (HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION)
    if (discont_type == E_CDISERVER_DISCONT_TYPE_SPLICE)
    {
	res = 0;
    }
    else
    {
#endif /* CDI_ISSUE8_SIMULATOR || HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION */
	res = MS_ioctl(
	    chunk_input_fd,
	    DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX,
	    &chunks);
#ifdef HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION
    }
#endif /* HIJACK_PLAYBACK_CHAIN_TO_SUBSTITUTION */

    if (res != 0)
	{
	    XDEBUG_ERR1_3("-MS_CDI_CONTROL- inject_discontinuity failed, fd=%d, "
			  "discont_command=%d, res = %d.",
			  chunk_input_fd, discont_command, res);
	    XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
	}
    else
    {
        XDEBUG_TRACE1_5("-MS_CDI_CONTROL- injected discontinuity, fd=%d, "
                        "discont_command=%d, video_pid=%d, audio_pid=%d chunk_id=%d.",
                        chunk_input_fd, discont_command, video_pid, audio_pid, chunk_id);
    }

XDEBUG_EXIT_POINT:

#endif /* CDI_ISSUE_10_SUPPORT */

    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleQueryRateBuffersLevel(
    _in_  XCONNECTION connection_handle,
    _in_  int         video_decoder_fd,
    _in_  int         audio_decoder_fd,
    _out_ XLONG       *p_video_num_bytes,
    _out_ XLONG       *p_video_capacity,
    _out_ XLONG       *p_audio_num_bytes,
    _out_ XLONG       *p_audio_capacity)
/*!<
  \Description: Handles the client request to query the number of bytes
  in the rate buffers.
  \Parameters:
  \- video_decoder_fd - file descriptor of the video decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.
  \- p_video_num_bytes : Will store the number of bytes in the video rate buuffer
  \- p_video_capacity : Will store the total capactity of the video rate buffer
  \- p_audio_num_bytes : Will store the number of bytes in the audio rate buuffer
  \- p_audio_capacity : Will store the total capactity of the audio rate buffer
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoders
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO("HandleQueryRateBuffersLevel");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;
    VideoDecoderRateBufferState video_decoder_rate_buffer_state ={0,0};
    AudioDecoderRateBufferState audio_decoder_rate_buffer_state = {0,0};

    XDEBUG_TRACE3_0("IN");

    *p_video_num_bytes = 0;
    *p_video_capacity = 0;
    *p_audio_num_bytes = 0;
    *p_audio_capacity = 0;

    if (video_decoder_fd != -1)
    {
	res = MS_CDI_PROXY_VideoDecoderGetRateBuffer(
	    connection_handle,
	    video_decoder_fd,
	    &video_decoder_rate_buffer_state);
	if(res != 0 )
        {
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- get video decoder buffer state, fd=%d, "
		          "failed, res = %d",
		          video_decoder_fd, res);
	    video_decoder_rate_buffer_state.currentLevel = 0;
	    video_decoder_rate_buffer_state.size = 1;
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_DECODERS_ERROR);
        }
	XDEBUG_TRACE3_2("*** Buffer state: video level=%d (%d percent)",
			video_decoder_rate_buffer_state.currentLevel,
			(video_decoder_rate_buffer_state.currentLevel*100)/
			video_decoder_rate_buffer_state.size);

	*p_video_num_bytes = video_decoder_rate_buffer_state.currentLevel;
	*p_video_capacity = video_decoder_rate_buffer_state.size;
    }

    if (audio_decoder_fd != -1)
    {
	res = MS_CDI_PROXY_AudioDecoderGetRateBuffer(
	    connection_handle,
	    audio_decoder_fd,
	    &audio_decoder_rate_buffer_state);
	if( res != 0 )
        {
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- get audio decoder buffer state, fd=%d, "
		          "failed, res = %d",
			  audio_decoder_fd, res);
	    audio_decoder_rate_buffer_state.currentLevel = 0;
	    audio_decoder_rate_buffer_state.size = 1;
	    ms_status = MORE_SEVERE_ERROR(ms_status,
					  MS_STATUS_DECODERS_ERROR);
        }
	XDEBUG_TRACE3_2("*** Buffer state: audio level=%d (%d percent )",
			audio_decoder_rate_buffer_state.currentLevel,
			(audio_decoder_rate_buffer_state.currentLevel*100)/
			audio_decoder_rate_buffer_state.size);

	*p_audio_num_bytes = audio_decoder_rate_buffer_state.currentLevel;
	*p_audio_capacity = audio_decoder_rate_buffer_state.size;

    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetPts(
    _in_  XCONNECTION 	 connection_handle,
    _in_  int         	 video_decoder_fd,
    _in_  int         	 clock_sync_fd,
    _in_  PTS_SOURCE     pts_source,
    _out_ uint32_t    	*p_pts_high,
    _out_ uint32_t    	*p_pts_low)
/*!<
  \Description: Handles the client request to get the currently viewed PTS
  Queries the value of the clock sync. if fails, query the video decoder.
  \Parameters:
  \- clock_sync_fd - fd of the clock sync
  \- video_decoder_fd - file descriptor of the video decoder.
  \- p_pts_high - contains the most significant bit (of 33) of the PTS, in the lsb
  \- p_pts_low - contains the bits 0-31 of the pts.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DECODERS_ERROR on error from the decoder
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO("HandleGetPts");

    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res = -1 ;
    PTS  pts = {0, 0};

    XDEBUG_TRACE3_0("IN");

    switch(pts_source)
    {
	case E_CDISERVER_PTS_SOURCE_VIDEO_DECODER:
	    res = MS_CDI_PROXY_VideoDecoderGetPts(connection_handle,
						  video_decoder_fd,
						  &pts);
	    break;

	case E_CDISERVER_PTS_SOURCE_CLOCK_SYNC:
	    res = MS_CDI_PROXY_ClockSyncGetValue(connection_handle,
						 clock_sync_fd,
						 (ClockValue*)&pts);
	    break;

	case E_CDISERVER_PTS_SOURCE_AUDIO_DECODER:
	    MS_ASSERT_ZERO("Get OTS from audio decoder is not supported yetr by CDI");
	    break;

	case E_CDISERVER_PTS_SOURCE_INVALID:
	case E_CDISERVER_PTS_SOURCE_LAST:
	    MS_ASSERT_ZERO("invalid PTS source");
	    break;
    }

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to query clock sync!");
	pts.high = 0;
	pts.low = 0;
	ms_status = MS_STATUS_DECODERS_ERROR;
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- returning PTS [%u,%u]", pts.high, pts.low);

    *p_pts_high = pts.high;
    *p_pts_low = pts.low;

    return ms_status;
}

/*---------------------------------------------------------------------------*/
#ifdef ENABLE_LP64_SUPPORT
PRVFUNC MS_STATUS HandlePrepareRecordDevices(
    _in_  const char     *demux_output_dev_name,
    _in_  intptr_t        demux_output_buffer_size,
    _in_  const char     *remux_dev_name,
    _out_ int  	   	 *p_demux_output_fd,
    _out_ void 	   	 **p_demux_output_mmaped_buffer,
    _out_ int      	 *p_remux_fd,
    _out_ DeviceInstance *p_device_instance)
#else
PRVFUNC MS_STATUS HandlePrepareRecordDevices(
    _in_  const char     *demux_output_dev_name,
#ifdef ENABLE_LP64_SUPPORT
    _in_  intptr_t            demux_output_buffer_size,
#else
    _in_  int             demux_output_buffer_size,
#endif
    _in_  const char     *remux_dev_name,
    _out_ int  	   	 *p_demux_output_fd,
    _out_ void 	   	 **p_demux_output_mmaped_buffer,
    _out_ int      	 *p_remux_fd,
    _out_ DeviceInstance *p_device_instance)

#endif /* ENABLE_LP64_SUPPORT */
/*!<
  \Description: Handles the client request to prepare the devices required
  for record.
  \Parameters:
  \- demux_output_dev_name: name of the demux output device.
  \- demux_output_buffer_size: the size fo the demux output device that should
  be allocated by the drivers.
  \- remux_dev_name: name of the demux remux device.
  \- p_demux_output_fd : Will store the file descriptor of the demux
  output device
  \- p_demux_output_mmaped_buffer : Will store the address of the mmaped
  demux output device
  \-p_remux_fd : Will store the file descriptor of the remux device
  \Return: MS_STATUS_OK on success.
  MS_STATUS_REMUX_ERROR on error from the remux
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareRecordDevices");

    MS_STATUS  ms_status = MS_STATUS_OK;
#ifdef ENABLE_LP64_SUPPORT
    intptr_t        res;
#else
    int            res;
#endif /* ENABLE_LP64_SUPPORT */
    DemuxOutputCapsEx demux_caps;
    DemuxOutputCapsV1 demux_caps_v1;
    DemuxOutputCapsV2 demux_caps_v2;
    uint32_t demux_caps_versions;

    XDEBUG_TRACE3_0("IN\n");

    /* set values to uninitialized */
    *p_demux_output_fd = -1;
    *p_remux_fd = -1;
    *p_demux_output_mmaped_buffer = NULL;
    *p_device_instance = DEVICE_INSTANCE_INVALID;

    /* open demux output device */
    *p_demux_output_fd =
	MS_open(demux_output_dev_name, O_RDWR);
    if (*p_demux_output_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- demux output open failed, res = %d\n",
		      *p_demux_output_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_1("demux output opened, fd = %d\n",
			*p_demux_output_fd);
    }

/* Get the demux output device caps:
     First, get the caps versions. Then ,
     get the device's caps. */
    if((res = MS_ioctl(*p_demux_output_fd,
		       DEMUX_OUTPUT_GET_CAPS_EX_VERSIONS,
		       &demux_caps_versions)) < 0)
    {
	XDEBUG_ERR1_3("-MS_CDI_CONTROL- demux output get caps versions failed, fd = %d, "
		      "res = %d, errno=%d",
		      *p_demux_output_fd, res, errno);
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_2("demux output get caps versions. fd: %d, versions = %d\n",
			*p_demux_output_fd,
			demux_caps_versions);
    }

    switch (demux_caps_versions)
    {
	case DEMUX_OUTPUT_CAP_V1:
	    demux_caps.version = DEMUX_OUTPUT_CAP_V1;
	    demux_caps.capability = &demux_caps_v1;
	    demux_caps.capabilitySize = sizeof(DemuxOutputCapsV1);
		XDEBUG_TRACE1_0("Demux output get caps versions DEMUX_OUTPUT_CAP_V1");
	    break;
	case DEMUX_OUTPUT_CAP_V2:
		demux_caps.version = DEMUX_OUTPUT_CAP_V2;
		demux_caps.capability = &demux_caps_v2;
		demux_caps.capabilitySize = sizeof(DemuxOutputCapsV2);
		XDEBUG_TRACE1_0("Demux output get caps versions DEMUX_OUTPUT_CAP_V2");
		break;

	default:
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- demux caps version is unsupported fd = %d",
			  *p_demux_output_fd);
	    XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
	    break;

    }

    if((res = MS_ioctl(*p_demux_output_fd,
		       DEMUX_OUTPUT_GET_CAPS_EX,
		       &demux_caps)) < 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- demux output get caps failed, fd = %d, "
		      "res = %d",
		      *p_demux_output_fd, res);
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

#ifdef ENABLE_LP64_SUPPORT
    if (((intptr_t)demux_output_buffer_size % MS_PORT_GetPageSize()) != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- Demux output buffer size must be a multiple of "
		      "PAGESIZE. system PAGE_SIZE=%lu, but requested "
		      "demux_output_buffer_size=%ld",
		      MS_PORT_GetPageSize(), demux_output_buffer_size);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#else
    if ((demux_output_buffer_size % MS_PORT_GetPageSize()) != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- Demux output buffer size must be a multiple of "
		      "PAGESIZE. system PAGE_SIZE=%lu, but requested "
		      "demux_output_buffer_size=%d",
		      MS_PORT_GetPageSize(), demux_output_buffer_size);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif /* ENABLE_LP64_SUPPORT */
	if(demux_caps.version == DEMUX_OUTPUT_CAP_V2)
	{
		if(demux_output_buffer_size > demux_caps_v2.bufferSizeMax)
	    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- Requested Demux output buffer size exceeds MaxBufferSize !! "
					  "Max buffer size : %d, Requested : %d",
			      	   demux_caps_v2.bufferSizeMax, demux_output_buffer_size);
		XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
	    }
		else
		{
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Max buffer size : %d"
						" Unused buffer in drivers : %d",
						demux_caps_v2.bufferSizeMax,demux_caps_v2.bufferSizeMax - demux_output_buffer_size);
		}
	}
    /* open demux remux */
    *p_remux_fd =
	MS_CDI_PROXY_open(remux_dev_name, O_RDWR);
    if(*p_remux_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- demux remux open failed, open() returned %d\n",
		      *p_remux_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_DEMUX_REMUX_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_1("demux remux opened, fd = %d\n",
			*p_remux_fd);
    }

    /* set the demux output buffer size */
    if((res = MS_ioctl(*p_demux_output_fd,
		       DEMUX_SET_BUFFER_SIZE,
		       &demux_output_buffer_size)) < 0)
    {
	XDEBUG_ERR1_3("-MS_CDI_CONTROL- demux output set buffer size to %d failed, fd = %d, "
		      "res = %d",
		      demux_output_buffer_size,
		      *p_demux_output_fd, res);
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
	XDEBUG_TRACE2_2("demux output set buffer size fd: %d, size = %d\n",
			*p_demux_output_fd,
			demux_output_buffer_size);
    }

    /* memory map the demux output buffer */
    *p_demux_output_mmaped_buffer =
	(uint8_t*) mmap(0,
			demux_output_buffer_size,
			(unsigned)PROT_READ|(unsigned)PROT_WRITE,
			MAP_SHARED,
			*p_demux_output_fd,
			0);
    if(*p_demux_output_mmaped_buffer == MAP_FAILED)
    {
#ifdef ENABLE_LP64_SUPPORT
        res = (intptr_t)MAP_FAILED;
#else
        res = (int)MAP_FAILED;
#endif /* ENABLE_LP64_SUPPORT */
        XDEBUG_ERR1_3("-MS_CDI_CONTROL- demux output buffer mmap failed fd:%d, size %d,"
       		      " res = %d\n",
		      *p_demux_output_fd,
		      demux_output_buffer_size, res);
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_3(
	    "Demux output buffer mmaped fd:%d, size %d, "
	    "address %p\n",
	    *p_demux_output_fd,
	    demux_output_buffer_size,
	    *p_demux_output_mmaped_buffer);
    }


/* Get the demux output device instance:
     First, get the caps versions (it was done earlier).
     Then, get the device instance, as long
     as the caps support it */
if(demux_caps.version == DEMUX_OUTPUT_CAP_V1)
{
    if (demux_caps_v1.features & DEMUX_OUTPUT_FEATURE_GET_DEVICE_INSTANCE)
    {
		if((res = MS_ioctl(*p_demux_output_fd,
				   DEMUX_OUTPUT_GET_DEVICE_INSTANCE,
				   p_device_instance)) < 0)
		{
		    XDEBUG_ERR1_2("-MS_CDI_CONTROL- demux output get device instance failed, fd = %d, "
				  "res = %d",
				  *p_demux_output_fd, res);
		    XERR_RAISE(ms_status,
						   MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		else
		{
		    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- demux outputfd = %d, device instance = %X",
				    *p_demux_output_fd,
				    *p_device_instance);
		}
	}
	else
	{
	XDEBUG_WARN1_2("-MS_CDI_CONTROL- get device instance is not supported, fd = %d, demux_caps_v1.features = %X",
		       *p_demux_output_fd,
		       demux_caps_v1.features);
	*p_device_instance = DEVICE_INSTANCE_INVALID;

	#ifdef MS_TEST_HOOKS_ENABLED
		XDEBUG_WARN1_0("in Ms test, override the value, as our driver doesn't support it");
		/* set p_device_instance to demux0 value */
		*p_device_instance = 123;
	#endif /* MS_TEST_HOOKS_ENABLED */
	}
}
else if(demux_caps.version == DEMUX_OUTPUT_CAP_V2)
{
#ifdef ENABLE_LP64_SUPPORT_HACK
	/* This feature is not needed. Since drivers had enabled it, hacking it to move ahead. In future, we can ask Drivers to correct the caps */
    if (0)
#else
    if (demux_caps_v2.features & DEMUX_OUTPUT_FEATURE_GET_DEVICE_INSTANCE)
#endif
    {
		if((res = MS_ioctl(*p_demux_output_fd,
				   DEMUX_OUTPUT_GET_DEVICE_INSTANCE,
				   p_device_instance)) < 0)
		{
		    XDEBUG_ERR1_2("-MS_CDI_CONTROL- demux output get device instance failed, fd = %d, "
				  "res = %d",
				  *p_demux_output_fd, res);
		    XERR_RAISE(ms_status,
						   MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		else
		{
		    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- demux outputfd = %d, device instance = %X",
				    *p_demux_output_fd,
				    *p_device_instance);
		}
	}
	else
	{
	XDEBUG_WARN1_2("-MS_CDI_CONTROL- get device instance is not supported, fd = %d, demux_caps_v2.features = %X",
		       *p_demux_output_fd,
		       demux_caps_v2.features);
	*p_device_instance = DEVICE_INSTANCE_INVALID;

	#ifdef MS_TEST_HOOKS_ENABLED
		XDEBUG_WARN1_0("in Ms test, override the value, as our driver doesn't support it");
		/* set p_device_instance to demux0 value */
		*p_device_instance = 123;
	#endif /* MS_TEST_HOOKS_ENABLED */
	}
}

XDEBUG_EXIT_POINT:
    /* if a device opening failed, close all opened devices,
       as on failure the TerminateRecordDevices won't be called. */
    if (ms_status != MS_STATUS_OK)
    {
	/* close demux remux */
	if (*p_remux_fd != -1)
	{
	    if (MS_CDI_PROXY_close(*p_remux_fd) == -1)
	    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- failed to close remux, fd = %d",
			      *p_remux_fd);
	    }
	}

	/* memory unmap the demux output buffer */
	if (((*p_demux_output_mmaped_buffer) != NULL) &&
	    ((*p_demux_output_mmaped_buffer) != MAP_FAILED))
	{
	    munmap(*p_demux_output_mmaped_buffer,
		   demux_output_buffer_size);
	}

	/* close demux output buffer */
	if (*p_demux_output_fd != -1)
	{
	    MS_close(*p_demux_output_fd);
	}
    }
#ifdef ENABLE_NAGRA_DRM_SIM
    CDI_SIM_registerRemux(demux_output_dev_name, *p_demux_output_fd);
    CDI_SIM_setRemuxBufferPointer(*p_demux_output_mmaped_buffer, demux_output_buffer_size, *p_demux_output_fd);
#endif /* ENABLE_NAGRA_DRM_SIM */

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateTranscoderAndMuxer(
    _in_  int                               transcoder_fd,
    _in_  void                              *transcoder_mmaped_buffer,
    _in_  int                               transcoder_buffer_size,
    _in_  int                               muxer_fd)
/*!<
  \Description: Handles the client request to terminate the record devices
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder
  \- transcoder_mmaped_buffer: address of the memory mapped transcoder output buffer.
  \- transcoder_buffer_size: size of the memory mapped transcoder output buffer.
  \- muxer_fd: file descriptor of the muxer
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_REMUX_ERROR on error from the remux

  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateTranscoderAndMuxer");
    MS_STATUS       ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("IN");

	ms_status = TerminateMuxAndOutputBuffDevices(transcoder_fd,
												 transcoder_mmaped_buffer,
												 transcoder_buffer_size,
												 muxer_fd);
    XDEBUG_TRACE1_1("TerminateMuxAndOutputBuffDevices returned %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTerminateRecordDevices(
    _in_  int                               demux_output_fd,
    _in_  void                              *demux_output_mmaped_buffer,
    _in_  int                               demux_output_buffer_size,
    _in_  int                               remux_fd)
/*!<
  \Description: Handles the client request to terminate the record devices
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output
  \- demux_output_mmaped_buffer: address of the memory mapped demux output buffer.
  \- demux_output_buffer_size: size of the memory mapped demux output buffer.
  \- remux_fd: file descriptor of the demux remux
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_REMUX_ERROR on error from the remux

  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateRecordDevices");
    MS_STATUS       ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("IN");

    ms_status = TerminateMuxAndOutputBuffDevices(demux_output_fd,
												 demux_output_mmaped_buffer,
												 demux_output_buffer_size,
												 remux_fd);
#ifdef ENABLE_NAGRA_DRM_SIM
    CDI_SIM_unregisterRemux(demux_output_fd);
#endif /* ENABLE_NAGRA_DRM_SIM */
    XDEBUG_TRACE1_1("TerminateMuxAndOutputBuffDevices returned %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}

PRVFUNC MS_STATUS HandleTerminateTranscodingDevices(
    _in_  int                               audio_encoder_fd,
    _in_  int                               video_encoder_fd
)
/**
 * @brief terminate the devices
 * @pre
 *
 * @param output_buff_fd
 * @param p_mmaped_output_buff
 * @param output_buff_size
 * @param mux_fd
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateTranscodingDevices");
    MS_STATUS       ms_status = MS_STATUS_OK;
	int res = 0;
    XDEBUG_TRACE3_0("IN");
    if (audio_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio encoder fd (%d) to close",
					  audio_encoder_fd);
		ms_status = MORE_SEVERE_ERROR(ms_status,
									  MS_STATUS_ERROR);
    }
    else
    {
		if((res = MS_CDI_PROXY_close(audio_encoder_fd)) != 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- audio encoder close fd=%d, failed, res = %d",
						  audio_encoder_fd, res);
			ms_status = MORE_SEVERE_ERROR(ms_status,
										  MS_STATUS_MUX_ERROR); /*@todo which error?*/
		}
		else
		{
			XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed audio encoder %d\n",
							audio_encoder_fd);
		}
    }
	if (video_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video encoder fd (%d) to close",
					  video_encoder_fd);
		ms_status = MORE_SEVERE_ERROR(ms_status,
									  MS_STATUS_ERROR);
    }
    else
    {
		if((res = MS_CDI_PROXY_close(video_encoder_fd)) != 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- video encoder close fd=%d, failed, res = %d",
						  video_encoder_fd, res);
			ms_status = MORE_SEVERE_ERROR(ms_status,
										  MS_STATUS_MUX_ERROR); /*@todo which error?*/
		}
		else
		{
			XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed video encoder %d\n",
							video_encoder_fd);
		}
    }
	return ms_status;
}

PRVFUNC MS_STATUS TerminateMuxAndOutputBuffDevices(_in_ int    output_buff_fd,
												   _in_ void  *p_mmaped_output_buff,
												   _in_ int    output_buff_size,
												   _in_ int    mux_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("TerminateMuxAndOutputBuffDevices");
    int             res;
    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN");
    /* close muxer/remux  */
    if (mux_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid [re]mux fd (%d) to close",
					  mux_fd);
		ms_status = MORE_SEVERE_ERROR(ms_status,
									  MS_STATUS_ERROR);
    }
    else
    {
		if((res = MS_CDI_PROXY_close(mux_fd)) != 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- [re]mux close fd=%d, failed, res = %d",
						  mux_fd, res);
			ms_status = MORE_SEVERE_ERROR(ms_status,
										  MS_STATUS_MUX_ERROR);
		}
		else
		{
			XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed [re]mux %d\n",
							mux_fd);
		}
    }

    /* memory unmap the transcoder/demux output buffer */
    if(p_mmaped_output_buff)
    {
		if((res = munmap(p_mmaped_output_buff,
						 output_buff_size)) != 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- munmap of output buffer %p failed, res = %d",
						  p_mmaped_output_buff, res);
			ms_status = MORE_SEVERE_ERROR(ms_status,
										  MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		else
		{
			XDEBUG_TRACE1_1("-MS_CDI_CONTROL- unmapped the output buffer %p\n",
							p_mmaped_output_buff);
		}
    }

    /* close output device */
    if (output_buff_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid output buffer fd (%d) to close",
					  output_buff_fd);
		ms_status = MORE_SEVERE_ERROR(ms_status,
									  MS_STATUS_ERROR);
    }
    else
    {
		if((res = MS_close(output_buff_fd)) != 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- output buffer close fd=%d, failed, res = %d",
						  output_buff_fd, res);
			ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		else
		{
			XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed output buffer %d\n",
							output_buff_fd);
		}
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
#ifdef MS_ENABLE_DRM_WITH_GPDMA
/**
 * @brief
 * @pre
 *
 * @param demux_output_dev_name
 * @param gpdma_fd
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 *//*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareGPDMADevices(
        _in_  const char    *gpdma_dev_name,
        _in_  char          *gpdma_source_name,
        _in_  char          *gpdma_dest_name,
        _out_ int      	*p_gpdma_fd,
        uint8_t     	*p_gpdma_num_block_list_max,
        uint8_t 		*p_gpdma_num_block_in_block_list_max,
        uint32_t      	        *p_gpdma_required_alignment,
        size_t 			*p_gpdma_block_length_max,
	size_t  		*p_gpdma_block_length_min,
        size_t  		*p_gpdma_block_length_step)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareGPDMADevices");


    MS_STATUS  			ms_status 	    = MS_STATUS_OK;
    GPDMAChannelConfiguration 	gpdma_configuration ;
    gpdma_configuration.source.name = gpdma_source_name;
    gpdma_configuration.source.length = strlen(gpdma_source_name);
    gpdma_configuration.destination.name = gpdma_dest_name;
    gpdma_configuration.destination.length = strlen(gpdma_dest_name) ;


    XDEBUG_TRACE3_0("in");

    XDEBUG_TRACE1_4("GPDMA params: src name = %s, src len = %d, dest name = %s , dest len = %d",
            gpdma_source_name,strlen(gpdma_source_name) ,gpdma_dest_name,strlen(gpdma_dest_name));


    /* set values to uninitialized */
    *p_gpdma_fd =
            MS_open(gpdma_dev_name, O_RDWR);
    if (*p_gpdma_fd == -1)
    {
        XDEBUG_ERR1_2("gpdma (%s ) open failed, res = %d",
                gpdma_dev_name,
                *p_gpdma_fd);
        XERR_RAISE(ms_status,
                MS_STATUS_ERROR);
    }
    else
    {
        XDEBUG_TRACE2_1("gpdma  opened, fd = %d",
                *p_gpdma_fd);
    }
    /* get all relevant info from chunk input capabilities */
    ms_status = GetGPDMACaps(p_gpdma_fd,
            p_gpdma_num_block_list_max,
            p_gpdma_num_block_in_block_list_max,
            p_gpdma_required_alignment,
			     p_gpdma_block_length_max,
			     p_gpdma_block_length_min,
			     p_gpdma_block_length_step);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    if((ms_status = MS_ioctl(*p_gpdma_fd,
            GPDMA_CHANNEL_CONFIGURE,
            &gpdma_configuration)) != 0)
    {
        XDEBUG_ERR1_2("gpdma CONFIGURE failed, dev name = %s , on fd = %x",
                gpdma_dev_name,
                *p_gpdma_fd);
        XERR_RAISE(ms_status,
                MS_STATUS_ERROR);
    }

    XDEBUG_EXIT_POINT:

    return ms_status;
}

PRVFUNC MS_STATUS GetGPDMACaps(
        int         *p_gpdma_fd,
        uint8_t    	*p_gpdma_num_block_list_max,
        uint8_t 	*p_gpdma_num_block_in_block_list_max,
        uint32_t *p_gpdma_required_alignment,
        size_t 	*p_gpdma_block_length_max,
	size_t  *p_gpdma_block_length_min,
	size_t  *p_gpdma_block_length_step)
{
    XDEBUG_DEFINE_FUNC_INFO("GetGPDMACaps");
    MS_STATUS               ms_status = MS_STATUS_OK;
    uint32_t                gpdma_caps_version;
    GPDMAChannelCapsEx      gpdma_caps_ex;
    GPDMAChannelCapsV0      caps_v0;
    GPDMAChannelCapsV1      caps_v1;
    GPDMAChannelCapsV2      caps_v2;
    /* @tbd: the following two variables are declared for debug needs only */
    uint8_t num_sources;
    uint8_t num_sinks;

    XDEBUG_TRACE3_0("IN");

    if (MS_ioctl(*p_gpdma_fd,
            GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS,
            &gpdma_caps_version) != 0)
    {
        XDEBUG_ERR2_0("-MS_CDI_CONTROL- GPDMA_GET_CAPS_EX_VERSIONS failed");
        XERR_RAISE(ms_status, MS_STATUS_DEMUX_INPUT_ERROR);
    }

    switch(gpdma_caps_version)
    {
        case GPDMA_CHANNEL_CAP_V0:
            XDEBUG_TRACE1_0("-MS_CDI_CONTROL- gpdma caps is: GPDMA_CHANNEL_CAP_V0");
            gpdma_caps_ex.version = GPDMA_CHANNEL_CAP_V0;
            gpdma_caps_ex.capability = (void*)&caps_v0;
            gpdma_caps_ex.capabilitySize = sizeof(caps_v0);
            break;
        case GPDMA_CHANNEL_CAP_V1:
            XDEBUG_TRACE1_0("-MS_CDI_CONTROL- gpdma caps is: GPDMA_CHANNEL_CAP_V1");
            gpdma_caps_ex.version = GPDMA_CHANNEL_CAP_V1;
            gpdma_caps_ex.capability = (void*)&caps_v1;
            gpdma_caps_ex.capabilitySize = sizeof(caps_v1);
            break;
        case GPDMA_CHANNEL_CAP_V2:
            XDEBUG_TRACE1_0("-MS_CDI_CONTROL- gpdma caps is: GPDMA_CHANNEL_CAP_V2");
            gpdma_caps_ex.version = GPDMA_CHANNEL_CAP_V2;
            gpdma_caps_ex.capability = (void*)&caps_v2;
            gpdma_caps_ex.capabilitySize = sizeof(caps_v2);
            break;
        default:
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported gpdma caps version");
            break;
    }

    /* Get the gpdma capabilities */
    if (MS_ioctl(*p_gpdma_fd,
            GPDMA_CHANNEL_GET_CAPS_EX,
            &gpdma_caps_ex) != 0)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to get gpdma caps fd=%d ",
                *p_gpdma_fd);
        MS_ASSERT_ZERO("-MS_CDI_CONTROL- Failed to get gpdma caps");
        XERR_RAISE(ms_status, MS_STATUS_GPDMA_ERROR);
    }


    switch(gpdma_caps_version)
    {
        case GPDMA_CHANNEL_CAP_V0:
            *p_gpdma_num_block_list_max   	     = caps_v0.numBlockListsMax ;
            *p_gpdma_num_block_in_block_list_max = caps_v0.numBlocksInBlockListMax ;
            *p_gpdma_required_alignment  	     = caps_v0.alignment;
            *p_gpdma_block_length_min 	         = 0x1; /* This value is not part of V1 caps */
	    *p_gpdma_block_length_step           = 0x1; /* This value is not part of V0 caps */
            *p_gpdma_block_length_max 	     = caps_v0.blockLengthMax ;
            num_sources = caps_v0.numSourceConnections;
            num_sinks = caps_v0.numDestConnections;
            break;
        case GPDMA_CHANNEL_CAP_V1:
            *p_gpdma_num_block_list_max   	     = caps_v1.numBlockListsMax ;
            *p_gpdma_num_block_in_block_list_max = caps_v1.numBlocksInBlockListMax ;
            *p_gpdma_required_alignment  	     = caps_v1.alignment;
            *p_gpdma_block_length_min 	         = 0x1; /* This value is not part of V1 caps */
	    *p_gpdma_block_length_step           = 0x1; /* This value is not part of V1 caps */
            *p_gpdma_block_length_max 	     = caps_v1.blockLengthMax ;
            num_sources = caps_v1.numSourceConnections;
            num_sinks = caps_v1.numDestConnections;
            break;
        case GPDMA_CHANNEL_CAP_V2:
            *p_gpdma_num_block_list_max   	     = caps_v2.numBlockListsMax ;
            *p_gpdma_num_block_in_block_list_max = caps_v2.numBlocksInBlockListMax ;
            *p_gpdma_required_alignment  	     = caps_v2.alignment;
            *p_gpdma_block_length_min 	         = caps_v2.blockLengthMin;
	    *p_gpdma_block_length_step           = caps_v2.blockLengthStep;
            *p_gpdma_block_length_max 	     = caps_v2.blockLengthMax ;
            num_sources = caps_v2.numSourceConnections;
            num_sinks = caps_v2.numDestConnections;
            break;
        default:
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported gpdma caps version");
            break;
    }


    XDEBUG_TRACE1_8("-MS_CDI_CONTROL- return values from gpdma get caps: "
            "*p_gpdma_num_block_list_max = %d, *p_gpdma_num_block_in_block_list_max = %d, "
		    "*p_gpdma_required_alignment = %d, *p_gpdma_block_length_max = %d, "
		    "*p_gpdma_block_length_min = %d, *p_gpdma_block_length_step = %d, "
            "num_sources = %d, num_sinks = %d (num of sinks/sources is being ignored. Instead we use hard coded values)",
            *p_gpdma_num_block_list_max,
            *p_gpdma_num_block_in_block_list_max,
            *p_gpdma_required_alignment,
            *p_gpdma_block_length_max,
		    *p_gpdma_block_length_min,
		    *p_gpdma_block_length_step,
            num_sources, num_sinks);
    XDEBUG_EXIT_POINT:
    return ms_status;
}

PRVFUNC MS_STATUS HandleTerminateGPDMADevices( _in_ int   gpdma_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerminateGPDMADevices");

    int             res;
    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("IN");

    /* close demux remux */
    if (gpdma_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid gpdma fd (%d) to close",
                gpdma_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status,
                MS_STATUS_ERROR);
    }
    else
    {
        if((res = MS_close(gpdma_fd)) != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- gpdma close fd=%d, failed, res = %d",
                    gpdma_fd, res);
            ms_status = MORE_SEVERE_ERROR(ms_status,
                    MS_STATUS_DEMUX_REMUX_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- closed gpdma %d",
                    gpdma_fd);
        }
    }

    return ms_status;
}

PRVFUNC MS_STATUS HandleSubscribeGPDMAEvents(
        _in_  int gpdma_fd,
        _in_  int  requested_events)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSubscribeGPDMAEvents");


    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res;

    XDEBUG_TRACE3_0("in");

    /* actual processing of a the request */

    if (gpdma_fd== -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid gpdma fd (%d)",
                gpdma_fd);
        XERR_RAISE(ms_status,
                MS_STATUS_ERROR);
    }

    /* subscribe for demux output events */
    XDEBUG_TRACE3_1("Subscribing for events %d",
            requested_events);

    res = MS_ioctl(gpdma_fd,
            GPDMA_CHANNEL_SUBSCRIBE_EVENTS,
            requested_events);
    if(res != 0)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to subscribe events on gpdma ");
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }

    XDEBUG_EXIT_POINT:
    return ms_status;

}

PRVFUNC MS_STATUS HandleAddChannelListGPDMA(
        _in_  int gpdma_fd,
    	_in_  GPDMAChannelListAddBlock  *channel_list,
    	_in_ FLUSH_INFO                 *p_flush_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAddChannelListGPDMA");

    GPDMAChannelListStartEx list_start_arg;
    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res;

    XDEBUG_TRACE3_0("in");
    XDEBUG_TRACE1_3("blocks[0].length=%d blocks[0].sourceOffset=%d blocks[0].destinationOffset=%d",
		    channel_list->blocks[0].length,
		    channel_list->blocks[0].sourceOffset,
		    channel_list->blocks[0].destinationOffset);

    /* actual processing of a the request */

    if (gpdma_fd== -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid gpdma fd (%d)",
                gpdma_fd);
        XERR_RAISE(ms_status,
                MS_STATUS_ERROR);
    }
    if (p_flush_info->should_flush == true)
    {
        MSUTILS_FlushAllPagesContainingGivenBuffer(p_flush_info->p_buffer_address, p_flush_info->length);
    }
    res = MS_ioctl(gpdma_fd,
            GPDMA_CHANNEL_LIST_RESET,
            &(channel_list->blockListID));

    XDEBUG_TRACE1_0("ADD BLOCK TO LIST");
    res = MS_ioctl(gpdma_fd,
            GPDMA_CHANNEL_LIST_ADD_BLOCK,
            channel_list);
    if(res != 0)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to add block %d on gpdma" ,
                channel_list->blockListID);
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }
    list_start_arg.blockListId = channel_list->blockListID;
    list_start_arg.firstBlockIndex = 0 ;
    list_start_arg.lastBlockIndex = (channel_list->numBlocksToAdd - 1) ;

    XDEBUG_TRACE1_2("GPDMA: start list, block index first [%d]last [%d]",
            list_start_arg.firstBlockIndex,
            list_start_arg.lastBlockIndex);
    res = MS_ioctl(gpdma_fd,
            GPDMA_CHANNEL_LIST_START_EX,
            &list_start_arg);
    if(res != 0)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- GPDMA Failed to START LIST" ,
                channel_list->blockListID);
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }
    XDEBUG_EXIT_POINT:
    return ms_status;

}

PRVFUNC MS_STATUS HandleGPDMAEvents(
        _in_  int 	 gpdma_fd,
        _out_ int 	*p_events)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGPDMAEvents");

    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res;

    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a the request */

    if (gpdma_fd== -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid gpdma fd (%d)",
                gpdma_fd);
        XERR_RAISE(ms_status,
                MS_STATUS_ERROR);
    }
    /* subscribe for demux output events */
    res = MS_ioctl(gpdma_fd,
            GPDMA_CHANNEL_GET_EVENTS,
            p_events);
    if(res != 0)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get events on gpdma" );

        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }

    XDEBUG_EXIT_POINT:
    return ms_status;

}


PRVFUNC MS_STATUS HandleRegisterGPDMA(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterGPDMA");
    XDEBUG_TRACE2_0("in");
    HandleRegisterGPDMADevices();
    HandleRegisterGPDMAChannels();
    return MS_STATUS_OK;
}

PRVFUNC void HandleRegisterGPDMADevices(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterGPDMADevices");

    int fd;
    int i = 0;
    char gpdma_dev_name[] 	= "/dev/nds/gpdmaXXX/channel0";	/*assuming that the #gpdma and #channel will be less than 1000*/
    char gpdma_dev_format[] = "/dev/nds/gpdma%d/channel0";
    XDEBUG_TRACE1_0("In");
    for(i=0;; i++)
    {
        sprintf(gpdma_dev_name, gpdma_dev_format, i);
        XDEBUG_TRACE1_1("trying to open device %s\n", gpdma_dev_name);
        fd = MS_open(gpdma_dev_name, O_RDWR);
        if (fd == -1)
        {
            XDEBUG_TRACE1_1("failed to open GPDMA device %d", i);
            break;
        }
        if (MS_CDI_PROXY_RegisterCapabilities(E_MS_DEV_TYPE_GPDMA, &i) != 0)
        {
            XDEBUG_ERR1_1("Can't register GPDMA device %d\n", i);
            break;
        }
        MS_close(fd);
    }
}

PRVFUNC void HandleRegisterGPDMAChannels(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterGPDMAChannels");

    GPDMAChannelCapsEx              gpdma_caps;
    GPDMAChannelCapsV2 				gpdma_caps_v2;
	ConnectionName connection_name;
    int fd;
    int i = 0, j = 0, k = 0;
    XBOOL has_more_gpdma_devices = XTRUE, has_more_gpdma_channels = XTRUE;

    char gpdma_dev_name[] 	= "/dev/nds/gpdmaXXX/channelXXX";	/*assuming that the #gpdma and #channel will be less than 1000*/
    char gpdma_dev_format[] = "/dev/nds/gpdma%d/channel%d";
    char sources[MAX_GPDMA_CHANNEL_SOURCES][NDS_MAX_DEV_LENGTH];
    char sinks[MAX_GPDMA_CHANNEL_SINKS][NDS_MAX_DEV_LENGTH];
    XDEBUG_TRACE1_0("In");
    for(i=0; has_more_gpdma_devices; i++)
    {
        has_more_gpdma_channels = XTRUE;
        for(j=0; has_more_gpdma_channels; j++)
        {
            sprintf(gpdma_dev_name, gpdma_dev_format, i, j);
            XDEBUG_TRACE1_1("trying to open device %s\n", gpdma_dev_name);
            fd = MS_open(gpdma_dev_name, O_RDWR);
            if (fd == -1)
            {
                XDEBUG_TRACE1_1("failed to open device %s", gpdma_dev_name);
                has_more_gpdma_channels = XFALSE;
                continue;
            }
            if((MS_ioctl(fd,
                    GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS,
                    &gpdma_caps.version)) != MS_STATUS_OK)
            {
                XDEBUG_ERR1_1("failed to get caps version on %s", gpdma_dev_name);
                MS_close(fd);
                continue;
            }
			MS_ASSERT(gpdma_caps.version == GPDMA_CHANNEL_CAP_V2);
			/*
            switch(gpdma_caps.version)
            {
                case GPDMA_CHANNEL_CAP_V0:
                    gpdma_caps.capability = &gpdma_caps_v0;
                    gpdma_caps.capabilitySize = sizeof(GPDMAChannelCapsV0);
                    break;
                case GPDMA_CHANNEL_CAP_V1:
                    gpdma_caps.capability = &gpdma_caps_v1;
                    gpdma_caps.capabilitySize = sizeof(GPDMAChannelCapsV1);
                    break;
                case GPDMA_CHANNEL_CAP_V2:
                    gpdma_caps.capability = &gpdma_caps_v2;
                    gpdma_caps.capabilitySize = sizeof(GPDMAChannelCapsV2);
                    break;
            }
			*/
            gpdma_caps.capability = &gpdma_caps_v2;
            gpdma_caps.capabilitySize = sizeof(GPDMAChannelCapsV2);

            if((MS_ioctl(fd,
                    GPDMA_CHANNEL_GET_CAPS_EX,
                    &gpdma_caps)) != MS_STATUS_OK)
            {
                XDEBUG_ERR1_1("failed to get caps on %s", gpdma_dev_name);
                MS_close(fd);
                continue;
            }

            XDEBUG_TRACE1_2("gpdma->numSourceConnection is %d , gpdma->numDestConnection is %d " ,
                    ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numSourceConnections ,
                    ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numDestConnections );

			MS_ASSERT(((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numSourceConnections <= MAX_GPDMA_CHANNEL_SOURCES);
			MS_ASSERT(((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numDestConnections <= MAX_GPDMA_CHANNEL_SINKS);

			/* Collect the list of all availbale sources for the current GPDMA channel */
			for(k = 0; k < ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numSourceConnections; k++)
			{
		sources[k][0] = 0x0;
				connection_name.connectionIndex = k;
				connection_name.device.length = (uint32_t)NDS_MAX_DEV_LENGTH;
				connection_name.device.name = sources[k];

				if (MS_ioctl(fd,
                           (int) GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME,
                           &connection_name) == MS_STATUS_OK)
				{
					XDEBUG_TRACE1_4("GPDMA%d/channel%d source %d is %s", i, j, k, sources[k]);
				}
				else
				{
					XDEBUG_ERR1_3("Failed to get GPDMA%d/channel%d source %d name", i, j, k);
				}
			}

			/* Collect the list of all availbale sinks for the current GPDMA channel */
			for(k = 0; k < ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numDestConnections; k++)
			{
		sinks[k][0] = 0x0;
				connection_name.connectionIndex = k;
				connection_name.device.length = (uint32_t)NDS_MAX_DEV_LENGTH;
				connection_name.device.name = sinks[k];

				if (MS_ioctl(fd,
                           (int) GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME,
                           &connection_name) == MS_STATUS_OK)
				{
		    XDEBUG_TRACE1_4("GPDMA%d/channel%d sink %d is %s", i, j, k, sinks[k]);
				}
				else
				{
					XDEBUG_ERR1_3("Failed to get GPDMA%d/channel%d sink %d name", i, j, k);
				}
			}


            MS_close(fd);
            if (MS_CDI_PROXY_RegisterGPDMAChannelCapabilities(i, j, &gpdma_caps, sources, ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numSourceConnections,
							     sinks, ((GPDMAChannelCapsV2 *)(gpdma_caps.capability))->numDestConnections) != 0)
            {
		XDEBUG_TRACE1_2("EREZ: sources[0] = %p, sinks[0]", sources[0], sinks[0]);
                XDEBUG_ERR1_2("Can't register GPDMA %d, channel %d", i, j);
                break;
            }
        }
        if (1 == j)
        {
            has_more_gpdma_devices = XFALSE;	/*Failed to find the first channel of this device. Therefor, there is no device*/
        }
    }
}


#endif

PRVFUNC MS_STATUS HandleRegisterTranscode(void)
{
	MS_STATUS ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterTranscode");
    int fd;
    int i = 0, j = 0;
    char transcoder_dev_name[] 	= "/dev/nds/transcodeoutputX";	/*assuming that there will be no more then 10*/
    char transcoder_dev_format[] = "/dev/nds/transcodeoutput%d";
    uint32_t   			        caps_versions;
    TranscodeOutputCapsEx   	transcoder_caps_ex;
    TranscodeOutputCapsV0       transcoder_caps_v0;
    static char 		device_names[10][NDS_MAX_DEV_LENGTH];  /*@todo appropriate define for 10*/
	static const char*        names_list[10];  /*!< @brief NULL terminated list of sources the transcode output device can attach to - DOES THIS MEAN THE "LAST" NAME IS "\0" OR NULL? */
    ConnectionName              connection_name;

	XBOOL is_there_more = XTRUE;
	for (i=0; is_there_more; ++i)
	{
		sprintf(transcoder_dev_name, transcoder_dev_format, i);
		fd = MS_open(transcoder_dev_name, O_RDWR);
		if (fd == -1)
		{
			XDEBUG_WARN1_1("-MS_CDI_CONTROL- transcoder output open failed, res = %d\n",
						  fd);
			if (i==0)
			{
				XDEBUG_ERR1_0("-MS_CDI_CONTROL- NO TRANSCODER OUTPUT!");
			}

			is_there_more = XFALSE;
			continue;
		}
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder output opened, fd = %d\n",
						fd);
		if (MS_ioctl(fd,
					 TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,
					 &caps_versions) != 0)
		{
			XDEBUG_ERR2_0("-MS_CDI_CONTROL- TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS failed");
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder output caps versions = 0x%x\n", caps_versions);
		switch(caps_versions)
		{
		case TRANSCODE_OUTPUT_CAP_V0:

			transcoder_caps_ex.version = TRANSCODE_OUTPUT_CAP_V0;
			transcoder_caps_ex.capability = (void*)&transcoder_caps_v0;
			transcoder_caps_ex.capabilitySize = sizeof(transcoder_caps_v0);
			break;
		default:
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- Unknown TRANSCODE_OUTPUT caps version" );
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		if((ms_status = MS_ioctl(fd,
								 TRANSCODE_OUTPUT_GET_CAPS_EX,
								 &transcoder_caps_ex)) != MS_STATUS_OK)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- TRANSCODE_OUTPUT_GET_CAPS_EX failed" );
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}

		XDEBUG_TRACE1_5("-MS_CDI_CONTROL- transcode output device capsV0 returned:\n"
						"features %#x, numSourceConnections %u, lengthMax %u, "
						"dataTypes %#x, numMetadataDataBlocksMax %u",
						transcoder_caps_v0.features, transcoder_caps_v0.numSourceConnections,
						transcoder_caps_v0.lengthMax, transcoder_caps_v0.dataTypes,
						transcoder_caps_v0.numMetadataDataBlocksMax);

		MS_ASSERT(transcoder_caps_v0.numSourceConnections<10); /*@todo appropriate define*/

		if (transcoder_caps_v0.numSourceConnections < 1)
		{
			XDEBUG_ERR1_1("-MS_CDI_CONTROL- Transcoder output buffer numSourceConnections "
						  "must be at least 1. It's value is %d",
						  transcoder_caps_v0.numSourceConnections);
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}

		if ((transcoder_caps_v0.dataTypes & TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS) == 0)
		{
			XDEBUG_ERR1_2("-MS_CDI_CONTROL- Transcoder output data_types = %#x, "
						  "it must support MPEG2TS %#x",
						  transcoder_caps_v0.dataTypes,
						  TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS);
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		if (transcoder_caps_v0.numMetadataDataBlocksMax < 1)
		{
			XDEBUG_ERR1_1("-MS_CDI_CONTROL- Transcoder output max meta blocks = %u"
						  "it must be at least 1",
						  transcoder_caps_v0.dataTypes);
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}


		for (j=0; j<transcoder_caps_v0.numSourceConnections; ++j)
		{
			/* setup device name structure */
			connection_name.connectionIndex = j;
			connection_name.device.name 	= device_names[j];
			connection_name.device.length 	= NDS_MAX_DEV_LENGTH;
			if ((MS_ioctl(fd,
						  TRANSCODE_OUTPUT_GET_CONNECTION_NAME,
						  &connection_name)) < 0)
			{
				XDEBUG_ERR1_1("-MS_CDI_CONTROL- failed to get connection "
							  "name for index %d\n", j);
				XERR_RAISE(ms_status, MS_STATUS_BUFFER_ERROR);
			}
			XDEBUG_ASSERT(connection_name.device.length <= NDS_MAX_DEV_LENGTH);

			XDEBUG_TRACE1_2("-MS_CDI_CONTROL- connection name for index %d is %s",
							j, connection_name.device.name);
			strcpy(&device_names[j][0], connection_name.device.name);
			names_list[j] = &device_names[j][0];
		}
		names_list[j] = NULL;
		if (MS_CDI_PROXY_RegisterTranscodeCapabilities(&transcoder_caps_ex, i, &names_list[0]) != 0)
        {
            XDEBUG_ERR1_1("Can't register Transcoder device %d\n", i);
            break;
        }
		MS_close(fd);
	} /*loop on i /dev/nds/transcodeoutputX*/
    return MS_STATUS_OK;
XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
	return ms_status;
}

#ifdef ENABLE_TRANSCODING


PRVFUNC MS_STATUS HandleReadTranscoderMetadata(
    _in_  int                               transcoder_fd,
    _in_  bool                              perform_eof_check,
	_out_ int                              *p_read_blocks,
	_out_ XI64                             *rx_PTS,
	_out_ XI64                             *tx_PTS,
	_out_ XI64                             *p_offset,
	_out_ XBOOL                            *is_pts_same)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleReadTranscoderMetadata");
#define MAX_BLOCKS_RETURN_EXPECTED (20) /*for some reason*/
	TranscodeOutputMetadataBlock whole_blocks[MAX_BLOCKS_RETURN_EXPECTED];
	TranscodeOutputMetadataRead meta_read;
	int res = 0, j;
	XI64 pts_array[MAX_BLOCKS_RETURN_EXPECTED] = {0};
	int len =0;
	int count =0;
	int indext_to_pts_array =0;
	int md_block_index = 0;
	int real_index = -1;
	int num_md_blocks_to_read = 0; /* Can't use meta_read.numDataBlocksReturned because driver's bug */
	XBOOL video_pts_found = XFALSE;
	MS_STATUS ms_status = MS_STATUS_OK;
	*is_pts_same = XFALSE;
#ifdef SYSTEM_TYPE_MOR_CDI
	XBOOL should_find_video_pts = XTRUE;
#else
	XBOOL should_find_video_pts = XFALSE;
#endif
	*p_read_blocks = 0;
	meta_read.numDataBlocksToRead = MAX_BLOCKS_RETURN_EXPECTED;

    XDEBUG_TRACE1_1("perform_eof_check = %d",perform_eof_check);

	do {

		meta_read.numDataBlocksReturned = 0;
		meta_read.dataBlocks = &whole_blocks[0];
		if ((res = MS_ioctl(
				 transcoder_fd,
				 TRANSCODE_OUTPUT_METADATA_READ,
				 &meta_read)) != 0)
		{
			XDEBUG_ERR1_1("-MS_CDI_CONTROL- reading metadata failed with error %d", res);
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		MS_ASSERT(MAX_BLOCKS_RETURN_EXPECTED>=meta_read.numDataBlocksReturned); /*seems there is a bug in the end of transcoding*/

		/* based on the flag "should_find_video_pts" we return either the first ever PTS that we find OR the first ever PTS that has the stream ID of a video stream  */
		if (((should_find_video_pts == XTRUE) &&
		     (video_pts_found == XFALSE) &&
		     (0 != meta_read.numDataBlocksReturned)) ||
		    ((should_find_video_pts == XFALSE) &&
		     (0==*p_read_blocks) &&
		     (0 != meta_read.numDataBlocksReturned)))
		{

			MS_ASSERT(whole_blocks[md_block_index].dataType = TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS);
			MS_ASSERT(whole_blocks[md_block_index].u.mpeg2ts.metadataEvents & TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_PTS); /*we only subscribe to PTS now*/

		 /* Can't use meta_read.numDataBlocksReturned because driver's bug */
		  if (meta_read.numDataBlocksReturned > MAX_BLOCKS_RETURN_EXPECTED )
		    {
		      num_md_blocks_to_read = MAX_BLOCKS_RETURN_EXPECTED;
		    }
		  else
		    {
		      num_md_blocks_to_read =  meta_read.numDataBlocksReturned;
		    }
            len =0;
            memset(pts_array,0,MAX_BLOCKS_RETURN_EXPECTED);
		  /* For checking EOF based on the PTS, we might need to send only the video PIDs PTS-es. So I have a stream ID based check for now. 0xC0 - 0xDF is audio, 0xE0 - 0xEF is video */
		  for (md_block_index = 0; md_block_index < num_md_blocks_to_read ; md_block_index++)
		    {
		      if ((whole_blocks[md_block_index].u.mpeg2ts.metadataEvents & TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_PTS) &&  (whole_blocks[md_block_index].u.mpeg2ts.streamID >= 0x00E0u)&&(whole_blocks[md_block_index].u.mpeg2ts.streamID <= 0x00EFu))
			  {
                if(true == perform_eof_check)
                {
                    if(-1 == real_index)
                    {
			            real_index = md_block_index;
			        }


		            	/*unpack the offset, 8byte BE*/
			            unsigned long h = 0, l = 0, *p = &h;
			            for (j=0; j<8; ++j)
			            {
				            if (j==4)
				            {
					            p = &l;
				            }
				            *p |= whole_blocks[md_block_index].byteOffset[j];
				             /* Should not left shift the least significant byte of variable h or l which is stored at offset 3 ( of h) and 7 (of l)*/
                            if( (j != 3 ) && ( j != 7 ))
                            {
                                *p <<= 8;
				            }
			            }

			            XI64SetLong(rx_PTS,
						    whole_blocks[md_block_index].u.mpeg2ts.decodePTS.high,
						    whole_blocks[md_block_index].u.mpeg2ts.decodePTS.low);
			            XI64SetLong(tx_PTS,
						    whole_blocks[md_block_index].u.mpeg2ts.encodePTS.high,
						    whole_blocks[md_block_index].u.mpeg2ts.encodePTS.low);

				        XI64SetLong(&(pts_array[len]),
						    whole_blocks[md_block_index].u.mpeg2ts.decodePTS.high,
						    whole_blocks[md_block_index].u.mpeg2ts.decodePTS.low);

                        len++;
                }
			    XDEBUG_TRACE1_1("Found a video PTS  at md block index = %d, going to return this", md_block_index);
			    video_pts_found = XTRUE;
			    if(false == perform_eof_check)
			    {
			        break;
			    }
			  }
			else
			  {
			    XDEBUG_TRACE1_1("Didn't find video PTS at md block index = %d, going to skip this", md_block_index);
			    continue;
			  }
		    }
		  if(true == perform_eof_check)
		  {
		    md_block_index = real_index;
		  }
		  /* check for the case that we didn't get even a single VIDEO PTS in one loop. Should not happen most of the times.   */
		  if (md_block_index == num_md_blocks_to_read)
		    {
		      XDEBUG_ERR1_0("There were no VIDEO PTS-es in this set of  blocks of metadata");
		      XDEBUG_TRACE1_1("going to read the next %d blocks", MAX_BLOCKS_RETURN_EXPECTED);
		    }

		  if (video_pts_found == XTRUE)
		    {

			/*unpack the offset, 8byte BE*/
			unsigned long h = 0, l = 0, *p = &h;
			for (j=0; j<8; ++j)
			{
				if (j==4)
				{
					p = &l;
				}
				*p |= whole_blocks[md_block_index].byteOffset[j];
				/* Should not left shift the least significant byte of variable h or l which is stored at offset 3 ( of h) and 7 (of l)*/
                               if( (j != 3 ) && ( j != 7 ))
				 {
				   *p <<= 8;
				 }
			}
			XI64SetLong(p_offset, h, l);

			XI64SetLong(rx_PTS,
						whole_blocks[md_block_index].u.mpeg2ts.decodePTS.high,
						whole_blocks[md_block_index].u.mpeg2ts.decodePTS.low);
			XI64SetLong(tx_PTS,
						whole_blocks[md_block_index].u.mpeg2ts.encodePTS.high,
						whole_blocks[md_block_index].u.mpeg2ts.encodePTS.low);

			XDEBUG_TRACE1_7("Will return 1 read block, rx_PTS: [%d,%u], tx_PTS: [%d,%u] "
							"byte offset [%d,%u] (packets %u)",
							XI64Hi(rx_PTS),
							XI64Low(rx_PTS),
							XI64Hi(tx_PTS),
							XI64Low(tx_PTS),
							XI64Hi(p_offset),
							XI64Low(p_offset),
							XI64Low(p_offset)/188);

			XDEBUG_TRACE1_5("This block's events: %u, dts (low) %d, streamID %u, streamType %u, tpid %u",
							whole_blocks[md_block_index].u.mpeg2ts.metadataEvents,
							whole_blocks[md_block_index].u.mpeg2ts.dts.low,
							whole_blocks[md_block_index].u.mpeg2ts.streamID,
							whole_blocks[md_block_index].u.mpeg2ts.streamType,
							whole_blocks[md_block_index].u.mpeg2ts.tpid);

			XDEBUG_TRACE1_1("THis is %s PTS", ((whole_blocks[md_block_index].u.mpeg2ts.streamID >= 0xE0u)&&(whole_blocks[md_block_index].u.mpeg2ts.streamID <= 0xEFu))?"video":" possibly audio");
			count =0;
			for(indext_to_pts_array=0;indext_to_pts_array<len;indext_to_pts_array++)
			{
				if(XI64Equal(&(pts_array[indext_to_pts_array]), &(pts_array[indext_to_pts_array+1])))
			    {
			        count++;
			        if(4 == count)
                    {
                        XDEBUG_TRACE1_2("printing the PTS because of which we are going to sent the EOF [%d, %u]",XI64Hi(&(pts_array[indext_to_pts_array])),XI64Low(&(pts_array[indext_to_pts_array])) ) ;
                        *is_pts_same = XTRUE;
			            break;
			        }
			    }
			    else
			    {
			        count = 0;
			    }
			}
		    }
		}
               *p_read_blocks += meta_read.numDataBlocksReturned;
                MS_ASSERT(*p_read_blocks<500); /*ilya added this here as there seems to be a bug in certain drivers making the loop endless*/
                if (*p_read_blocks>=500)
                {
                        XDEBUG_ERR1_0("Drivers' bug: reading loop total reached more 500 events");
                        XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
                }
	}while (meta_read.numDataBlocksReturned == MAX_BLOCKS_RETURN_EXPECTED); /**/

XDEBUG_EXIT_POINT:
    if (XFALSE == video_pts_found)
    {
        XDEBUG_ERR1_0("no PTS found in video PID, increase time out of reading from T O B ??");
        XI64Set(tx_PTS, &ms_invalid_pts);
        XI64Set(rx_PTS, &ms_invalid_pts);
        /* Reset the read block count if no video PTS was found */
        *p_read_blocks = 0;
    }
        return ms_status;
}
#endif /*ENABLE_TRANSCODING*/

#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
PRVFUNC MS_STATUS HandleAllocateCMD(
        _in_ const char *cmd_dev_name,
#ifdef ENABLE_LP64_SUPPORT
	_in_ size_t length,
#else
	_in_ uint32_t length,
#endif
        _in_ uint32_t alignment,
        _out_ void ** address,
		_out_ uint32_t *actual_length,
        _out_ int *cmd_fd,
	    _out_ DeviceInstance *p_device_instance,
	    _out_ uint32_t 	*p_memory_type)
{

    int fd;
    MS_STATUS ms_status;
    uint32_t 	features;
    size_t		bufferSizeMax;
    size_t		bufferAlignment;
    char * p_mmapped_buffer_address ;
    XDEBUG_DEFINE_FUNC_INFO("HandleAllocateCMD");
    XDEBUG_WARN1_0("In");
    if ((fd = MS_open(cmd_dev_name, O_RDWR)) == -1)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to open CMD device" );
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }
    if ((ms_status = GetCMDCaps(fd, &features, &bufferSizeMax, &bufferAlignment, p_memory_type))!=MS_STATUS_OK)
    {
        MS_close(fd);
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get CMD caps" );
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }
#ifdef HACK_FOR_NEWCO7358_CMD_BUG_IN_DRIVER
	bufferSizeMax = 5242880;
#endif

    XDEBUG_WARN1_2("bufferSizeMax = %d, length = %d", bufferSizeMax, length);
    if (length == 0)
    {
	XDEBUG_WARN2_0("Going to ask for MaxCmdBufferSize of buffer");
	length = bufferSizeMax;
    }
    else if (length > bufferSizeMax)
    {
        XDEBUG_ERR1_0("MaxCmdBufferSize is less than the required length");
	length = bufferSizeMax;
    }

    if ((ms_status = MS_ioctl(fd, CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, &length))!=MS_STATUS_OK)
    {
        MS_close(fd);
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to set CMD device buffer of size %d bytes",length );
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);
    }
    p_mmapped_buffer_address =
            (char*) MS_mmap(0,
                    length,
                    (unsigned)PROT_READ|(unsigned)PROT_WRITE,
                    MAP_SHARED,
                    fd,
                    0);
    if(p_mmapped_buffer_address == NULL)
    {
        MS_close(fd);
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to mmap CMD device" );
        XERR_RAISE(ms_status,
                MS_STATUS_GPDMA_ERROR);

    }
    *actual_length = length;
    *address = p_mmapped_buffer_address;
    *cmd_fd = fd;

    if (CONTIGUOUS_MEMORY_FEATURE_GET_DEVICE_INSTANCE & features)
    {
	if ((ms_status = MS_ioctl(fd, CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE, p_device_instance))!=MS_STATUS_OK)
	{
	    MS_close(fd);
	    XDEBUG_ERR1_2("-MS_CDI_CONTROL- Failed to get CMD device instance."
			  "fd=%d features=0x%X", fd, features);
	    XERR_RAISE(ms_status,
		       MS_STATUS_GPDMA_ERROR);
	}
    }
    else
    {
	XDEBUG_WARN1_2("-MS_CDI_CONTROL- The CMD device does not support GET_DEVICE_INSTANCE."
		       "fd=%d, features=0x%X", fd, features);
	*p_device_instance = DEVICE_INSTANCE_INVALID;
    }


    XDEBUG_WARN1_2("Allocate complete , address is #%x, p_mmapped_buffer_address, cmd_fd = %d ",
            p_mmapped_buffer_address , *cmd_fd);
    XDEBUG_EXIT_POINT:
    return ms_status;
}

PRVFUNC MS_STATUS HandleDeallocateCMD(
        _in_  int                    cmd_fd,
        _in_  void                	*mmaped_buffer_address,
        _in_  int                 	 buffer_size)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleDeallocateCMD");

    MS_STATUS ms_status = MS_STATUS_OK;
    int res;

    XDEBUG_TRACE3_0("IN");

    /* unmap buffer, if previously mapped */
    if (mmaped_buffer_address && (mmaped_buffer_address != MAP_FAILED))
    {
        if ((res = MS_munmap(mmaped_buffer_address, buffer_size)) != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- munmap of the cmd buffer %p"
                    " failed, res = %d",
                    mmaped_buffer_address, res);
            ms_status = MORE_SEVERE_ERROR(ms_status,
                    MS_STATUS_CMD_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- unmapped the demux buffer %p\n",
                    mmaped_buffer_address);
        }
    }
    /* we'll continue even if munmap failed. try to close the device anyway*/
    if ((ms_status = MS_close(cmd_fd)) == -1)
    {
        XDEBUG_WARN1_1("failed to close cmd fd %d", cmd_fd);
    }
    else
    {
        XDEBUG_TRACE1_1("cmd device (%d)  closed. ", cmd_fd);
    }
    return ms_status;
}

PRVFUNC MS_STATUS GetCMDCaps(
        _in_ int        p_cmd_fd,
        _out_ uint32_t 	*features,
        _out_ size_t	*bufferSizeMax,
        _out_ size_t	*bufferAlignment,
        _out_ uint32_t 	*memoryType	)
{

    MS_STATUS			 		ms_status;
    uint32_t                	cmd_caps_version;
    ContiguousMemoryCapsEx      cmd_caps_ex;
    ContiguousMemoryCapsV0      caps_v0;
    ContiguousMemoryCapsV1      caps_v1;
    XDEBUG_DEFINE_FUNC_INFO("GetCMDCaps");
    XDEBUG_TRACE1_0("In");
    if((ms_status = MS_ioctl(p_cmd_fd,
            CONTIGUOUS_MEMORY_GET_CAPS_EX_VERSIONS,
            &cmd_caps_version)) != MS_STATUS_OK)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get CMD caps version" );
        XERR_RAISE(ms_status, MS_STATUS_CMD_ERROR);
    }
    switch(cmd_caps_version)
    {
        case CONTIGUOUS_MEMORY_CAP_V0:
            cmd_caps_ex.version = GPDMA_CHANNEL_CAP_V0;
            cmd_caps_ex.capability = (void*)&caps_v0;
            cmd_caps_ex.capabilitySize = sizeof(caps_v0);
            break;
	case CONTIGUOUS_MEMORY_CAP_V1:
	    cmd_caps_ex.version = GPDMA_CHANNEL_CAP_V1;
            cmd_caps_ex.capability = (void*)&caps_v1;
            cmd_caps_ex.capabilitySize = sizeof(caps_v1);
	    break;
        default:
	    XDEBUG_ERR1_1("-MS_CDI_CONTROL- Unknown CMD caps version %d",  cmd_caps_version);
            XERR_RAISE(ms_status, MS_STATUS_CMD_ERROR);
    }

    if((ms_status = MS_ioctl(p_cmd_fd,
            CONTIGUOUS_MEMORY_GET_CAPS_EX,
            &cmd_caps_ex)) != MS_STATUS_OK)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get CMD caps Ex" );
        XERR_RAISE(ms_status, MS_STATUS_CMD_ERROR);
    }

    switch(cmd_caps_version)
    {
        case CONTIGUOUS_MEMORY_CAP_V0:
	    *features 			= ((ContiguousMemoryCapsV0*)(cmd_caps_ex.capability))->features;
	    *bufferSizeMax 		= ((ContiguousMemoryCapsV0*)(cmd_caps_ex.capability))->bufferSizeMax;
	    *bufferAlignment 	        = ((ContiguousMemoryCapsV0*)(cmd_caps_ex.capability))->bufferAlignment;
	    *memoryType 		= ((ContiguousMemoryCapsV0*)(cmd_caps_ex.capability))->memoryType;
            break;
        case CONTIGUOUS_MEMORY_CAP_V1:
	    *features 			= ((ContiguousMemoryCapsV1*)(cmd_caps_ex.capability))->features;
	    *bufferSizeMax 		= ((ContiguousMemoryCapsV1*)(cmd_caps_ex.capability))->bufferSizeMax;
	    *bufferAlignment 	        = ((ContiguousMemoryCapsV1*)(cmd_caps_ex.capability))->bufferAlignment;
	    *memoryType 		= ((ContiguousMemoryCapsV1*)(cmd_caps_ex.capability))->memoryType;
	    break;
        default:
            XDEBUG_ERR1_1("-MS_CDI_CONTROL- Unknown CMD caps version %d",  cmd_caps_version);
            XERR_RAISE(ms_status, MS_STATUS_CMD_ERROR);
    }


    XDEBUG_TRACE1_5("CMD fd=%d caps: features=%X, bufferSizeMax=%X, bufferAlignment=%X, memoryType=%X",
		    p_cmd_fd,
		    *features,
		    *bufferSizeMax,
		    *bufferAlignment,
		    *memoryType);

    XDEBUG_EXIT_POINT:
    return ms_status;

}
#endif

#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
PRVFUNC MS_STATUS HandleRegisterCMD(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterCMD");

    int fd;
    int i = 0;
    char cmd_dev_name[] 	= "/dev/nds/contiguousmemoryXXX";	/*assuming that the #gpdma and #channel will be less than 1000*/
    char cmd_dev_format[] = "/dev/nds/contiguousmemory%d";
    for(i=0;; i++)
    {
        sprintf(cmd_dev_name, cmd_dev_format, i);
        XDEBUG_TRACE2_1("trying to open device %s", cmd_dev_name);
        fd = MS_open(cmd_dev_name, O_RDWR);
        if (fd == -1)
        {
            XDEBUG_TRACE2_1("failed to open device %s", cmd_dev_name);
            break;
        }
        else
        {
            XDEBUG_TRACE1_1("managed to open device %s", cmd_dev_name);
        }
        if (MS_CDI_PROXY_RegisterCapabilities(E_MS_DEV_TYPE_CMD, (void *)&i) != 0)
        {
            XDEBUG_ERR1_1("Can't register CMD %d, ", i);
            break;
        }
        MS_close(fd);
    }
    return MS_STATUS_OK;
}


#endif	/* MS_ENABLE_DRM */

#ifdef ENABLE_IPTV_LIVE
PRVFUNC MS_STATUS HandleRegisterIPTVInput(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterIPTVInput");
    XULONG  numIPTVInput = MAX_IPTV_INPUT_DEVICES;
    MS_STATUS ms_status    = MS_STATUS_OK;
    int i;
    for(i = 0; i < numIPTVInput; i++)
    {
        if (MS_CDI_PROXY_RegisterCapabilities(E_MS_DEV_TYPE_IPTV_INPUT, (void *)&i) != 0)
        {
            XDEBUG_ERR1_1("Can't register IPTVInput %d, ", i);
            ms_status = MS_STATUS_ERROR;
        }
        else
        {
            XDEBUG_TRACE1_1("register IPTVInput %d", i);
        }
    }
    return ms_status;
}

#endif


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleDemuxOutputSetThresholdAndSubEvents(
    _in_  int                                  demux_output_fd,
#ifdef ENABLE_LP64_SUPPORT
    _in_  uintptr_t                        push_threshold,
#else
    _in_  XULONG                               push_threshold,
#endif
    _in_  int                                  requested_events)
/*!<
  \Description: Handles the client request to set the demux output threshold
  and to subscribe to demux output events.
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output device.
  \- push_threshold: the number of bytes that when filled, the demux output
  device shall send a THRESHOLD_CROSSED event.
  \- requested_events: bitmask of the events to subscribe to.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_REMUX_ERROR on error from the remux
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDemuxOutputSetThresholdAndSubEvents");


    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res;

    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a DemuxOutputSetThresholdAndSubEvents request */

    if (demux_output_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid demux output fd (%d)",
		      demux_output_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }

    /* set high threshold */
    res = MS_ioctl(demux_output_fd,
		   DEMUX_SET_HIGH_THRESHOLD,
		   &push_threshold);

    if(res != 0)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to set high threshold on demux output");
        XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* subscribe for demux output events */
    XDEBUG_TRACE3_1("Subscribing for events %d\n",
		    requested_events);

    res = MS_ioctl(demux_output_fd,
		   DEMUX_SUBSCRIBE_EVENTS,
		   requested_events);

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to subscribe events on demux output");
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStartRemux(
    _in_  XCONNECTION connection_handle,
    _in_  int         remux_fd)
/*!<
  \Description: Handles the client request to start the remux.
  \Parameters:
  \- remux_fd: file descriptor of the remux.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_REMUX_ERROR on error from the remux
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartRemux");

    MS_STATUS   ms_status = MS_STATUS_OK;
    int         res;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* start demux remux */
    if (remux_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid remux fd (%d) to start",
		      remux_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    res = MS_CDI_PROXY_RemuxStart(connection_handle,
				  remux_fd);
    if( res != 0)

    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- starting demux remux fd=%d, failed, res = %d",
		      remux_fd, res);
	XERR_RAISE(ms_status,
		   MS_STATUS_DEMUX_REMUX_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- started demux remux %d\n",
			remux_fd);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopRemux(
    _in_  XCONNECTION connection_handle,
    _in_  int         remux_fd)
/*!<
  \Description: Handles the client request to stop the remux.
  \Parameters:
  \- remux_fd: file descriptor of the remux.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_DEMUX_REMUX_ERROR on error from the remux
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopRemux");

    int           res;
    MS_STATUS     ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* stop demux remux */
    if (remux_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid remux fd (%d) to stop",
		      remux_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    res = MS_CDI_PROXY_RemuxStop(connection_handle,
				 remux_fd);
    if( res != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- stopping demux remux fd=%d, failed, res = %d",
		      remux_fd, res);
	XERR_RAISE(ms_status,
		   MS_STATUS_DEMUX_REMUX_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped demux remux %d\n",
			remux_fd);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetDemuxOutputStatus(
    _in_  int     demux_output_fd,
    _out_ int    *p_events,
#ifdef ENABLE_LP64_SUPPORT
    _out_ off_t *p_offset,
    _out_ size_t *p_length,
    _out_ size_t *p_length_aux)
#else
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux)
#endif
/*!<
  \Description: Handles the client request to get the demux output status.
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output device.
  \- p_events : Will store the events that occured on the demux output device.
  \- p_offset : Will store the offset within the buffer of the next chunk.
  \- p_length : Will store the length of the next contiguous chunk.
  \- p_length_aux : Will store the length of another contiguous chunk starting
  at offset 0.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO("HandleGetDemuxOutputStatus");

    MS_STATUS        ms_status = MS_STATUS_OK;
    int              res;
    DemuxBufferChunk chunk_info;


    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a GetDemuxOutputStatus request */
    if (demux_output_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid demux output fd (%d)",
		      demux_output_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }

    /* get events */
    res = MS_ioctl(demux_output_fd,
		   DEMUX_GET_EVENTS,
		   p_events);

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from demux output");
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* get next chunk */
    res = MS_ioctl(demux_output_fd,
		   DEMUX_OUTPUT_NEXT_CHUNK,
		   &chunk_info);
    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk from demux output");
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    *p_offset = chunk_info.offset;
    *p_length = chunk_info.length;
    *p_length_aux = chunk_info.lengthAux;

    XDEBUG_TRACE2_5("Get next chunk: chunk_info: offset=0x%x, length=0x%x, length_aux=0x%x, "
		    "p_length=%lu, p_length_aux=%lu.",
		    chunk_info.offset,
		    chunk_info.length,
		    chunk_info.lengthAux,
		    p_length,
		    p_length_aux);
    /* @todo KTAL: do we want some protective code in this case ? */
    XERR_AB((chunk_info.length >= 0) && (chunk_info.lengthAux >= 0));

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleDemuxOutputReleaseChunk(
    _in_  int     demux_output_fd,
#ifdef ENABLE_LP64_SUPPORT
    _in_  uintptr_t  bytes_to_release,
#else
    _in_  XULONG  bytes_to_release,
#endif
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux)
/*!<
  \Description: Handles the client request to release a chunk from the demux
  output. The function will also get the status of the demux output after
  the release.
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output device.
  \- bytes_to_release: the number of bytes that were read and can be freed
  in the demux output buffer.
  \- p_events : Will store the events that occured on the demux output device.
  \- p_offset : Will store the offset within the buffer of the next chunk.
  \- p_length : Will store the length of the next contiguous chunk.
  \- p_length_aux : Will store the length of another contiguous chunk starting
  at offset 0.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the demux output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDemuxOutputReleaseChunk");

    MS_STATUS             ms_status = MS_STATUS_OK;
    int                   res;
    DemuxBufferChunk      chunk_info;

    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a DemuxOutputReleaseChunk request */

    if (demux_output_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid demux output fd (%d)",
		      demux_output_fd);
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }

    if (bytes_to_release != 0)
    {
	XDEBUG_TRACE1_1("going to release chunk in size %d", bytes_to_release);
	/* release chunk */
	res = MS_ioctl(demux_output_fd,
		       DEMUX_OUTPUT_RELEASE_CHUNK,
		       &bytes_to_release);
	if(res != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not release chunk in demux output buffer!");
	    XERR_RAISE(ms_status,
					   MS_STATUS_OUTPUT_BUFFER_ERROR);
	}
    }

    /* get next chunk */
    res = MS_ioctl(demux_output_fd,
		   DEMUX_OUTPUT_NEXT_CHUNK,
		   &chunk_info);

    *p_offset = chunk_info.offset;
    *p_length = chunk_info.length;
    *p_length_aux = chunk_info.lengthAux;

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk from demux output");
	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* get events */
    /* we do this after the next chunk query, as if we do the opposite,
       the buffer might fill in between these calls, and we will have the events
       left un-read in the device, however the next chunk will show full threshold.
       so we might use the buffer info here, get a "fake" threshold crossed later.
       (it is not the end of the world...)
    */
    res = MS_ioctl(demux_output_fd, DEMUX_GET_EVENTS, p_events);

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from demux output");
 	XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* if the events showed thershold crossed, re-acquire the buffer status, as
       the threshold might have been crossed in between the above two calls.
       (if we don't reacquire buffer status here, we might "miss" this threshold
       crossed event, as the message was consumed, but the buffer ms_status misleads).
    */
    if (((unsigned)*p_events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED) != 0)
    {
	res = MS_ioctl(demux_output_fd,
		       DEMUX_OUTPUT_NEXT_CHUNK,
		       &chunk_info);

 	if(res != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk"
			  " from demux output");
	    XERR_RAISE(ms_status,
					   MS_STATUS_OUTPUT_BUFFER_ERROR);
	}

	*p_offset = chunk_info.offset;
	*p_length = chunk_info.length;
	*p_length_aux = chunk_info.lengthAux;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleCleanDemuxOutputBuffer(
    _in_  int     demux_output_fd)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleCleanDemuxOutputBuffer");


    int 		res 		 = -1;
    XULONG  		bytes_to_release = 0;
    MS_STATUS 		ms_status 	 = MS_STATUS_OK;
    DemuxBufferChunk    chunk_info;

    res = MS_ioctl(demux_output_fd,
		   DEMUX_OUTPUT_NEXT_CHUNK,
		   &chunk_info);

    if(res != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk"
		      " from demux output");
	XERR_RAISE(ms_status,
		   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    bytes_to_release = (chunk_info.length + chunk_info.lengthAux);

    if (bytes_to_release != 0)
    {
	XDEBUG_TRACE1_1("going to release chunk in size %d", bytes_to_release);
	/* release chunk */
	res = MS_ioctl(demux_output_fd,
		       DEMUX_OUTPUT_RELEASE_CHUNK,
		       &bytes_to_release);
	if(res != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not release chunk in demux output buffer!");
	    XERR_RAISE(ms_status,
		       MS_STATUS_OUTPUT_BUFFER_ERROR);
	}
    }
    else
    {
	XDEBUG_TRACE1_0("no data in the demux output buffer to free");
    }

XDEBUG_EXIT_POINT:
    return ms_status;

}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSubscribeVideoDecoderEvents(
    _in_ XCONNECTION         connection_handle,
    _in_ int                 video_decoder_fd,
    _in_ int                 video_decoder_events)
/*!<
  \Description:
  \Parameters:
  \- decoder_fd: file descriptor of the decoder device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSubscribeVideoDecoderEvents");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid decoder fd (%d)",
		      video_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Subscribing to decoder fd %d for events %d",
		    video_decoder_fd,
		    video_decoder_events);

    /* subscribe directly with cdi */
    if (MS_CDI_PROXY_ioctl_wait(
	    connection_handle,
	    video_decoder_fd,
	    VIDEO_DECODER_SUBSCRIBE_EVENTS,
	    (void*)video_decoder_events) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to subscribe to decoder events");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleSubscribeAudioDecoderEvents(
    _in_ XCONNECTION         connection_handle,
    _in_ int                 audio_decoder_fd,
    _in_ int                 audio_decoder_events)
/*!<
  \Description:
  \Parameters:
  \- decoder_fd: file descriptor of the decoder device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSubscribeAudioDecoderEvents");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    if (audio_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid decoder fd (%d)",
		      audio_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Subscribing to decoder fd %d for events %d",
		    audio_decoder_fd,
		    audio_decoder_events);

    /* subscribe directly with cdi */
    if (MS_CDI_PROXY_ioctl_wait(
	    connection_handle,
	    audio_decoder_fd,
	    AUDIO_DECODER_SUBSCRIBE_EVENTS,
	    (void*)audio_decoder_events) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to subscribe to decoder events");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleUpdateVideoDecoderMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        video_decoder_fd,
    _in_ int                        video_decoder_old_events,
    _in_ int                        video_decoder_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data)
/*!<
  \Description:
  \Parameters:
  \- decoder_fd: file descriptor of the decoder device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdateVideoDecoderMonitor");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    if (video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid decoder fd (%d)",
		      video_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Update monitor decoder fd %d for events %d",
		    video_decoder_fd,
		    video_decoder_new_events);

    /* if the events bitmask is not empty, need to
       add monitor. Otherwise - stop the monitoring */
    if (video_decoder_new_events != 0)
    {
	/* susbscribe via cdi proxy */
	if (MS_CDI_PROXY_AddDeviceMonitor(
		connection_handle,
		MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER,
		video_decoder_fd,
		video_decoder_new_events,
		0, /* priority - not used */
		p_user_data,
		p_events_callback) != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to add cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* activate monitor */
	if (MS_CDI_PROXY_ActivateMonitor(video_decoder_fd) != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- activating cdi proxy monitor failed");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }
    else /* event's mask is empty - unsbscribe */
    {
	/* De-activate the cdi proxy device monitor, as it may be active
	   at the time of unsubscribing. The DeActivate function
	   will return a good status even if the monitor was not activated at
	   the time of calling. */
	if(MS_CDI_PROXY_DeActivateMonitor(video_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to de-activate cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* remove the device monitor */
	if (MS_CDI_PROXY_RemoveDeviceMonitor(
		connection_handle,
		MS_CDI_PROXY_DEVICE_TYPE_VIDEO_DECODER,
		video_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to remove cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleUpdateAudioDecoderMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        audio_decoder_fd,
    _in_ int                        audio_decoder_old_events,
    _in_ int                        audio_decoder_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data)
/*!<
  \Description:
  \Parameters:
  \- decoder_fd: file descriptor of the decoder device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdateAudioDecoderMonitor");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    if (audio_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid decoder fd (%d)",
		      audio_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Update monitor decoder fd %d for events %d",
		    audio_decoder_fd,
		    audio_decoder_new_events);

    /* if the events bitmask is not empty, need to
       add monitor. Otherwise - stop the monitoring */
    if (audio_decoder_new_events != 0)
    {
	/* susbscribe via cdi proxy */
	if (MS_CDI_PROXY_AddDeviceMonitor(
		connection_handle,
		MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER,
		audio_decoder_fd,
		audio_decoder_new_events,
		0, /* priority - not used */
		p_user_data,
		p_events_callback) != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to add cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* activate monitor */
	if (MS_CDI_PROXY_ActivateMonitor(audio_decoder_fd) != 0)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- activating cdi proxy monitor failed");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }
    else /* event's mask is empty - unsbscribe */
    {
	/* De-activate the cdi proxy device monitor, as it may be active
	   at the time of unsubscribing. The DeActivate function
	   will return a good status even if the monitor was not activated at
	   the time of calling. */
	if(MS_CDI_PROXY_DeActivateMonitor(audio_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to de-activate cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* remove the device monitor */
	if (MS_CDI_PROXY_RemoveDeviceMonitor(
		connection_handle,
		MS_CDI_PROXY_DEVICE_TYPE_AUDIO_DECODER,
		audio_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to remove cdi proxy device monitor");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleUpdateMuxerMonitor(
    _in_  XCONNECTION               connection_handle,
    _in_ int                        muxer_fd,
    _in_ int                        muxer_old_events,
    _in_ int                        muxer_new_events,
    _in_ MS_CDI_PROXY_EVENT_HANDLER p_events_callback,
    _in_ void                      *p_user_data)
/*!<
  \Description:
  \Parameters:
  \- muxer_fd: file descriptor of the muxer device.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdateVideoMuxerMonitor");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    if (muxer_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid muxer fd (%d)",
					  muxer_fd);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Update monitor muxer fd %d for events %d",
					muxer_fd,
					muxer_new_events);

    /* if the events bitmask is not empty, need to
       add monitor. Otherwise - stop the monitoring */
    if (muxer_new_events != 0)
    {
		/* susbscribe via cdi proxy */
		if (MS_CDI_PROXY_AddDeviceMonitor(
				connection_handle,
				MS_CDI_PROXY_DEVICE_TYPE_MUXER,
				muxer_fd,
				muxer_new_events,
				0, /* priority - not used */
				p_user_data,
				p_events_callback) != 0)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to add cdi proxy device monitor");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		/* activate monitor */
		if (MS_CDI_PROXY_ActivateMonitor(muxer_fd) != 0)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- activating cdi proxy monitor failed");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }
    else /* event's mask is empty - unsbscribe */
    {
		/* De-activate the cdi proxy device monitor, as it may be active
		   at the time of unsubscribing. The DeActivate function
		   will return a good status even if the monitor was not activated at
		   the time of calling. */
		if(MS_CDI_PROXY_DeActivateMonitor(muxer_fd) == -1)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to de-activate cdi proxy device monitor");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		/* remove the device monitor */
		if (MS_CDI_PROXY_RemoveDeviceMonitor(
				connection_handle,
				MS_CDI_PROXY_DEVICE_TYPE_MUXER,
				muxer_fd) == -1)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to remove cdi proxy device monitor");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}


#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleMPMNotifYOffset(
    _in_  XCONNECTION               connection_handle,
    _in_  XI64                      offset)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMPMNotifYOffset");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("Notify offset to MPM, xcon=%d, offset=[%d, %lu]",
		    connection_handle,
		    XI64Hi(&offset),
		    XI64Low(&offset));


    if (MS_ESP_PROXY_MPMNotifyOffset(connection_handle, offset) != 0)
    {
	XDEBUG_ERR1_0("failed to notify mpm about the new offset");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEspSelectSource(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEspSelectSource");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- ESP select source xcon %d. video=%d, audio=%d.",
		    connection_handle,
		    has_video,
		    has_audio);

    if (!has_video && !has_audio)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Cannot select source - no audio, no video!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (MS_ESP_PROXY_ESPSelectSource(connection_handle, has_video, has_audio) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to select esp source");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEspSetProcessUntil(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEspSetProcessUntil");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- ESP Proces Until: xcon %d. video=%d, audio=%d.",
		    connection_handle,
		    has_video,
		    has_audio);

    if (!has_video && !has_audio)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Cannot set process until - no audio, no video!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (MS_ESP_PROXY_ESPProcessUntil(connection_handle, has_video, has_audio, p_trigger_data) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to set ProcessUntil");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEspSetProcessFrom(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEspSetProcessFrom");

    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- ESP Proces From: xcon %d. video=%d, audio=%d.",
		    connection_handle,
		    has_video,
		    has_audio);

    if (!has_video && !has_audio)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Cannot set process from - no audio, no video!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (MS_ESP_PROXY_ESPProcessFrom(connection_handle, has_video, has_audio, p_trigger_data) != 0)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- failed to set ProcessFrom");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleEspReset(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     has_video,
    _in_  XBOOL                     has_audio)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEspSetReset");

    MS_STATUS       ms_status = MS_STATUS_OK;
    XLONG           res = 0;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- ESP Reset: xcon %d. video=%d, audio=%d.",
		    connection_handle,
		    has_video,
		    has_audio);

    if (!has_video && !has_audio)
    {
	XDEBUG_ERR1_0("-MS_CDI_CONTROL- Cannot reset - no audio, no video!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    res = MS_ESP_PROXY_ESPReset(connection_handle, has_video, has_audio);
    if (res != 0)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to reset ESP, res=%d.", res);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleClockSyncSetAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  XI64                        pts,
    _in_  MS_CDI_PROXY_PTS_ALARM_CLBK p_alarm_callback,
    _in_  void                       *p_user_data,
    _out_ XULONG                     *p_handle)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleClockSyncAlarm");

    MS_STATUS       ms_status = MS_STATUS_OK;
    XLONG           res = 0;
	XLONG			high = 0;
    XULONG          low = 0;
    ClockValue      clock_value;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_3("-MS_CDI_CONTROL- Set ClockSync Alarm, xcon=%d, PTS=[%d, %lu].",
		    connection_handle,
		    XI64Hi(&pts),
		    XI64Low(&pts));

    XI64GetLong(&pts, &high, &low);
    clock_value.high = high;
    clock_value.low = low;

    res = MS_CLOCKSYNC_PROXY_SetAlarm(connection_handle,
					 clock_value,
					 (MS_CLOCKSYNC_PROXY_PTS_ALARM_CLBK)p_alarm_callback,
					 p_user_data,
					 (uint32_t *)p_handle);
    if ((res != 0) || (*p_handle == MS_CDI_PROXY_ALARM_HANDLE_INVALID))
    {
	XDEBUG_ERR1_5("-MS_CDI_CONTROL- Failed to set clock sync PTS alarm, con=%d, pts=[%lu, %lu], "
		      "res=%d, handle=0x%x.",
		      connection_handle,
		      clock_value.high,
		      clock_value.low,
		      res,
		      (p_handle ? *p_handle : 0));
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleClockSyncCancelAlarm(
    _in_ XCONNECTION connection_handle,
    _in_ XULONG      alarm_handle)
/*!<
  \Description:
  \Parameters:
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleClockSyncCancelAlarm");

    MS_STATUS       ms_status = MS_STATUS_OK;
    XLONG           res = 0;

    XDEBUG_TRACE3_0("IN\n");

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- Cancel ClockSync Alarm, xcon=%d, handle=%d.",
		    connection_handle,
		    alarm_handle);

    res = MS_CLOCKSYNC_PROXY_CancelAlarm(alarm_handle);
    if (res != 0)
    {
	XDEBUG_ERR1_3("-MS_CDI_CONTROL- Failed to cancel clock sync PTS alarm, con=%d, "
		      "res=%d, handle=0x%x.",
		      connection_handle,
		      res,
		      alarm_handle);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleMPMNotifySubstitutionComplete(
    _in_ XCONNECTION connection_handle)
/*!<
  \Description: a call used for applying Live SCI changes holded back for ad
  \Parameters: main (Live) connection handle
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMPMNotifySubstitutionComplete");
    MS_STATUS       ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_1("Notify MPM, xcon=%d",
		    connection_handle);


    if (MS_ESP_PROXY_MPMNotifySubstitutionComplete(connection_handle) != 0)
    {
	XDEBUG_ERR1_0("failed to notify mpm about being back to the main connection");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleMPMNotifySubstitutionAborted(
    _in_ XCONNECTION connection_handle)
/*!<
  \Description: a call used for letting MPM really stop and flush the decoders
  \Parameters: main (Live) connection handle
  \Return: MS_STATUS_OK on success.
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMPMNotifySubstitutionAborted");
    MS_STATUS       ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("Notify MPM, xcon=%d",
		    connection_handle);


    if (MS_ESP_PROXY_MPMNotifySubstitutionAborted(connection_handle) != 0)
    {
	XDEBUG_ERR1_0("failed to notify mpm about forced back to the main connection");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}

#endif /* ENABLE_DYNAMIC */


PRVFUNC int HandleSetWmaExtraData(
    XCONNECTION   connection_handle,
    void          *p_wma_extra_data,
    uint32_t      p_wma_extra_data_size)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetWmaExtraData");

    MS_STATUS       ms_status = MS_STATUS_OK;
    XLONG           res = 0;

    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- set wma extra data, xcon=%d",
		    connection_handle);

    res = MS_CDI_PROXY_SetWmaExtraData(connection_handle,p_wma_extra_data,p_wma_extra_data_size);

    if (res != 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- Failed to set wma extra data, con=%d, "
		      "res=%d",
		      connection_handle,
		      res);

	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;

}

PRVFUNC MS_STATUS  HandleQueryEndianesSupported(XCONNECTION connection_handle, uint32_t *endianes_supported)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleQueryEndianesSupported");

    MS_STATUS       ms_status = MS_STATUS_OK;
    XLONG           res = 0;

    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- xcon %d query endianes supported", connection_handle);

    res = MS_CDI_PROXY_QueryPcmCodecEndianess(connection_handle, endianes_supported);

    if (res != 0)
    {
	XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to query endianes supported res=%d",res);

	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareTranscoderAndMuxer(
    _in_  const char     *transcoder_dev_name,
    _in_  size_t            transcoder_buffer_size,
    _in_  const char     *muxer_dev_name,
    _out_ int  	   	     *p_transcoder_fd,
    _out_ void 	   	     **p_transcoder_mmaped_buffer,
    _out_ int      	     *p_muxer_fd,
	_out_ DeviceInstance *p_device_instance)
/*!<
  \Description: Handles the client request to prepare the devices required
  for transcoder.
  \Parameters:
  \- transcoder_dev_name: name of the transcoder output device.
  \- transcoder_buffer_size: the size fo the transcoder output device that should
  be allocated by the drivers. ioctl TRANSCODE_OUTPUT_SET_BUFFER_SIZE takes its 3rd
  arguement as pointer to size_t (which is 8 byte in 64bit platform and 4 byte in 32bit platform)
  Declaration of output_buffer_size in PREPARE_OUTPUT_DATA structure is of type uintptr_t in
  64bit platform and uint in 32bit platform. Made the change to size_t.
  \- muxer_dev_name: name of the transcoder muxer device.
  \- p_transcoder_fd : Will store the file descriptor of the transcoder
  output device
  \- p_transcoder_mmaped_buffer : Will store the address of the mmaped
  transcoder output device
  \-p_muxer_fd : Will store the file descriptor of the muxer device
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUXER_ERROR on error from the muxer
  MS_STATUS_TRANSCODER_ERROR on error from the transcoder output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS  			ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareTranscoderAndMuxer");
    XDEBUG_TRACE3_0("IN\n");

	int        			res;
    uint32_t   			caps_versions;
    TranscodeOutputCapsEx   	transcoder_caps_ex;
    TranscodeOutputCapsV0       transcoder_caps_v0;
    TranscodeOutputAttach       transcoder_attach;
	TranscodeOutputMetadataConfigure transcoder_meta_mon_config;

    /* set values to uninitialized */
    *p_transcoder_fd = -1;
    *p_muxer_fd = -1;
    *p_transcoder_mmaped_buffer = NULL;

    /* open transcoder output device */
    *p_transcoder_fd = MS_open(transcoder_dev_name, O_RDWR);
    if (*p_transcoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- transcoder output open failed, res = %d\n",
					  *p_transcoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder output opened, fd = %d\n",
					*p_transcoder_fd);


    /*open transcoder muxer*/
    *p_muxer_fd = MS_CDI_PROXY_open(muxer_dev_name, O_RDWR);
    if(*p_muxer_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- transcoder muxer open failed, open() returned %d\n",
					  *p_muxer_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder muxer opened, fd = %d\n", *p_muxer_fd);
		if (MS_ioctl(*p_transcoder_fd,
					 TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,
					 &caps_versions) != 0)
		{
			XDEBUG_ERR2_0("-MS_CDI_CONTROL- TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS failed");
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder output caps versions = 0x%x\n", caps_versions);
		switch(caps_versions)
		{
		case TRANSCODE_OUTPUT_CAP_V0:
			transcoder_caps_ex.version = TRANSCODE_OUTPUT_CAP_V0;
			transcoder_caps_ex.capability = (void*)&transcoder_caps_v0;
			transcoder_caps_ex.capabilitySize = sizeof(transcoder_caps_v0);
			break;
		default:
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- Unknown TRANSCODE_OUTPUT caps version" );
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
		if((ms_status = MS_ioctl(*p_transcoder_fd,
								 TRANSCODE_OUTPUT_GET_CAPS_EX,
								 &transcoder_caps_ex)) != MS_STATUS_OK)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- TRANSCODE_OUTPUT_GET_CAPS_EX failed" );
			XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
		}

    XDEBUG_TRACE1_5("-MS_CDI_CONTROL- transcode output device capsV0 returned:\n"
		    "features %#x, numSourceConnections %u, lengthMax %u, "
		    "dataTypes %#x, numMetadataDataBlocksMax %u",
		    transcoder_caps_v0.features, transcoder_caps_v0.numSourceConnections,
		    transcoder_caps_v0.lengthMax, transcoder_caps_v0.dataTypes,
		    transcoder_caps_v0.numMetadataDataBlocksMax);

	if (transcoder_caps_v0.lengthMax < transcoder_buffer_size)
	{
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- Transcoder output lengthMax %d, "
					  "is less than transcoder_buffer_size %d",
						  transcoder_caps_v0.lengthMax,
					  transcoder_buffer_size);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

    /* attach transcoder output to muxer */
    transcoder_attach.source.name = (char*)muxer_dev_name;
    transcoder_attach.source.length = strlen(muxer_dev_name);
    transcoder_attach.dataType = TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS;
    if((res = MS_ioctl(*p_transcoder_fd,
					   TRANSCODE_OUTPUT_ATTACH_SOURCE,
					   &transcoder_attach)) < 0)
    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- transcoder output attach to source %s failed, "
					  "for data_type %d",
					  transcoder_attach.source.name,
					  transcoder_attach.dataType);
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- transcoder output attached to %s\n", muxer_dev_name);

    /* set the transcoder output buffer size */
    if((res = MS_ioctl(*p_transcoder_fd,
					   TRANSCODE_OUTPUT_SET_BUFFER_SIZE,
					   &transcoder_buffer_size)) < 0)
    {
		XDEBUG_ERR1_3("-MS_CDI_CONTROL- transcoder output set buffer size to %d failed, fd = %d, "
					  "res = %d",
					  transcoder_buffer_size,
					  *p_transcoder_fd, res);
		XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_2("transcoder output set buffer size fd: %d, size = %d\n",
						*p_transcoder_fd,
						transcoder_buffer_size);
    }

    /* memory map the transcoder output buffer */
    *p_transcoder_mmaped_buffer =
	(uint8_t*) mmap(0,
			transcoder_buffer_size,
			(unsigned)PROT_READ|(unsigned)PROT_WRITE,
			MAP_SHARED,
			*p_transcoder_fd,
			0);

    if(*p_transcoder_mmaped_buffer == MAP_FAILED)
    {
        res = (int)MAP_FAILED;
        XDEBUG_ERR1_3("-MS_CDI_CONTROL- transcoder output buffer mmap failed fd:%d, size %d,"
					  " res = %d\n",
					  *p_transcoder_fd,
					  transcoder_buffer_size, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_3(
			"-MS_CDI_CONTROL- Transcoder output buffer mmaped fd:%d, size %d, "
			"address %p\n",
			*p_transcoder_fd,
			transcoder_buffer_size,
			*p_transcoder_mmaped_buffer);
    }

    /* configure metadata monitor */
	/*should we use config var below? design so far says we don't need this at all*/
        /* NOTE: transcoder_meta_mon_config.metadataDataBlockThreshold is 1 byte, so max is 256 */
    /* According to CDI, TranscodeOutputCapsV0->numMetadataDataBlocksMax is USHORT and
    TranscodeOutputMetadataConfigure->metadataDataBlockThreshold is UBYTE
    which is used as param for invoking ioctl TRANSCODE_OUTPUT_METADATA_CONFIGURE.
	Assigning "transcoder_meta_mon_config.metadataDataBlockThreshold = transcoder_caps_v0.numMetadataDataBlocksMax;"
	is causing data conversion/rotation and leading to undesired behavior.
	Added below code to restrict value within 255 as metadataDataBlockThreshold can hold a max value of 255.*/
	if(transcoder_caps_v0.numMetadataDataBlocksMax > 255)
	{
		transcoder_caps_v0.numMetadataDataBlocksMax = 255;
	}
	transcoder_meta_mon_config.metadataDataBlockThreshold = transcoder_caps_v0.numMetadataDataBlocksMax;
	transcoder_meta_mon_config.dataType = TRANSCODE_OUTPUT_DATA_TYPE_MPEG2TS;
	/*ilya we now don't want the RAI but any first PTS*/
	transcoder_meta_mon_config.u.mpeg2ts.metadataEvents = /*TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_RAI |*/
		TRANSCODE_OUTPUT_METADATA_EVENT_MPEG2TS_PTS;
    if((res = MS_ioctl(*p_transcoder_fd,
					   TRANSCODE_OUTPUT_METADATA_CONFIGURE,
					   &transcoder_meta_mon_config)) < 0)
    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- transcoder output fd %d - metadata monitor configure failed"
					  "res = %d",
					  *p_transcoder_fd, res);
		XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- transcoder output fd %d - monitor metadata for RAI configured, threshold %d",
						*p_transcoder_fd,
						transcoder_meta_mon_config.metadataDataBlockThreshold);
    }


    /* get the vtranscoder output device instance */
    if((res = MS_ioctl(*p_transcoder_fd,
		       TRANSCODE_OUTPUT_GET_DEVICE_INSTANCE,
		       p_device_instance)) < 0)
    {
	XDEBUG_ERR1_2("-MS_CDI_CONTROL- transcoder output get device instance failed, fd=%d, res=%d",
		      *p_transcoder_fd,
		      res);

	XERR_RAISE(ms_status, MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_2("-MS_CDI_CONTROL- transcoder output get device instance fd: %d, p_device_instance=0x%x",
			*p_transcoder_fd,
			*p_device_instance);
    }



XDEBUG_EXIT_POINT:

    /* if a device opening failed, close all opened devices,
       as on failure the TerminateOutputDevices won't be called. */
    if (ms_status != MS_STATUS_OK)
    {
		/* close transcoder muxer */
		if (*p_muxer_fd != -1)
		{
			if (MS_CDI_PROXY_close(*p_muxer_fd) == -1)
			{
				XDEBUG_ERR1_1("-MS_CDI_CONTROL- failed to close muxer, fd = %d",
							  *p_muxer_fd);
			}
		}

		/* memory unmap the transcoder output buffer */
		if (((*p_transcoder_mmaped_buffer) != NULL) &&
			((*p_transcoder_mmaped_buffer) != MAP_FAILED))
		{
			munmap(*p_transcoder_mmaped_buffer,
				   transcoder_buffer_size);
		}

		/* close transcoder output buffer */
		if (*p_transcoder_fd != -1)
		{
			MS_close(*p_transcoder_fd);
		}
    }
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandlePrepareTranscodingDevices(
    _in_  const char     *audio_encoder_dev_name,
    _in_  const char     *video_encoder_dev_name,

    _out_ int      	     *p_audio_encoder_fd,
    _out_ int      	     *p_video_encoder_fd)
/*!<
  \Description: Handles the client request to prepare the devices required
  for transcoder.
  \Parameters:
  \- audio_encoder_dev_name: name of the audio encoder
  \- video_encoder_dev_name: name of the video encoder
  \- p_audio_encoder_fd : Will store the file descriptor of the audio encoder device
  \- p_video_encoder_fd : Will store the file descriptor of the video encoder device
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the devices
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePrepareTranscodingDevices");
    MS_STATUS  			ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("IN\n");

    /*open audio encoder*/
    *p_audio_encoder_fd = MS_CDI_PROXY_open(audio_encoder_dev_name, O_RDWR);
    if(*p_audio_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- audio encoder open failed, open() returned %d\n",
					  *p_audio_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- audio encoder opened, fd = %d\n", *p_audio_encoder_fd);

    /*open video encoder*/
    *p_video_encoder_fd = MS_CDI_PROXY_open(video_encoder_dev_name, O_RDWR);
    if(*p_video_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- video encoder open failed, open() returned %d\n",
					  *p_video_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- video encoder opened, fd = %d\n", *p_video_encoder_fd);
XDEBUG_EXIT_POINT:
	return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetTranscoderOutputStatus(
    _in_  int     transcoder_fd,
    _in_  bool    perform_eof_check,
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux,
	_out_ CDISERVER_TRANSCODER_METADATA *p_tx_metadata)
/*!<
  \Description: Handles the client request to get the transcoder output status.
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder output device.
  \- p_events : Will store the events that occured on the transcoder output device.
  \- p_offset : Will store the offset within the buffer of the next chunk.
  \- p_length : Will store the length of the next contiguous chunk.
  \- p_length_aux : Will store the length of another contiguous chunk starting
  at offset 0.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the transcoder output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS        ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleGetTranscoderOutputStatus");
    int              res;
    TranscodeOutputBufferChunk chunk_info;


    XDEBUG_TRACE3_0("IN");

    /* actual processing of a Get OutputStatus request */
    if (transcoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid transcoder output fd (%d)",
					  transcoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }

    /* get events */
    res = MS_ioctl(transcoder_fd,
				   TRANSCODE_OUTPUT_GET_EVENTS,
				   p_events);

    if(res != 0)
    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from transcoder output");
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

	if (*p_events & TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED)
	{
		XDEBUG_WARN1_1("TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED"
						"in the events %d", *p_events);
	}
	/*ilya here we can skip reading next chunk if it's just the metadata event
	  depends which option we choose in the design; meanwhile reading next chunk anyway (option 1)
	  in the internal WP2442 design doc
	 */

    /* get next chunk */
	memset(&chunk_info, 0, sizeof(chunk_info));
    res = MS_ioctl(transcoder_fd,
				   TRANSCODE_OUTPUT_NEXT_CHUNK,
				   &chunk_info);
    if(res != 0)
    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk from transcoder output");
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    *p_offset = chunk_info.offset;
    *p_length = chunk_info.length;
    *p_length_aux = chunk_info.lengthAux;

    HandleReadTranscoderMetadata(
        transcoder_fd,
        perform_eof_check,
        &(p_tx_metadata->read_blocks),
        &(p_tx_metadata->rx_PTS),
        &(p_tx_metadata->tx_PTS),
        &(p_tx_metadata->offset),
        &(p_tx_metadata->is_pts_same));

    if (0 == p_tx_metadata->read_blocks)
    {
        p_tx_metadata = NULL; /**/
    }

    XDEBUG_TRACE1_5("Get next chunk: chunk_info: offset=0x%x, length=0x%x, length_aux=0x%x, "
					"p_length=%lu, p_length_aux=%lu.",
					chunk_info.offset,
					chunk_info.length,
					chunk_info.lengthAux,
					p_length,
					p_length_aux);
    /* @todo KTAL: do we want some protective code in this case ? */
    XERR_AB((chunk_info.length >= 0) && (chunk_info.lengthAux >= 0));

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTranscodeOutputReleaseChunk(
    _in_  int     transcoder_fd,
    _in_  XULONG  bytes_to_release,
    _out_ int    *p_events,
    _out_ XULONG *p_offset,
    _out_ XULONG *p_length,
    _out_ XULONG *p_length_aux)
/*!<
  \Description: Handles the client request to release a chunk from the transcoder
  output. The function will also get the status of the transcoder output after
  the release.
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder output device.
  \- bytes_to_release: the number of bytes that were read and can be freed
  in the transcoder output buffer.
  \- p_events : Will store the events that occured on the transcoder output device.
  \- p_offset : Will store the offset within the buffer of the next chunk.
  \- p_length : Will store the length of the next contiguous chunk.
  \- p_length_aux : Will store the length of another contiguous chunk starting
  at offset 0.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the transcoder output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS             	ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleTranscodeOutputReleaseChunk");
    int                   	res;
    TranscodeOutputBufferChunk  chunk_info;

    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a TranscoderOutputReleaseChunk request */

    if (transcoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid transcoder output fd (%d)",
					  transcoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }

    if (bytes_to_release != 0)
    {
		XDEBUG_TRACE1_1("going to release chunk in size %d", bytes_to_release);

		/* release chunk */
		res = MS_ioctl(transcoder_fd,
					   TRANSCODE_OUTPUT_RELEASE_CHUNK,
					   &bytes_to_release);
		if(res != 0)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not release chunk in transcoder output buffer!");
			XERR_RAISE(ms_status,
					   MS_STATUS_OUTPUT_BUFFER_ERROR);
		}
    }

    /* get next chunk */
	memset(&chunk_info, 0, sizeof(chunk_info));
    res = MS_ioctl(transcoder_fd,
				   TRANSCODE_OUTPUT_NEXT_CHUNK,
				   &chunk_info);

    *p_offset = chunk_info.offset;
    *p_length = chunk_info.length;
    *p_length_aux = chunk_info.lengthAux;

    if(res != 0)
    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk from transcoder output");
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* get events */
    /* we do this after the next chunk query, as if we do the opposite,
       the buffer might fill in between these calls, and we will have the events
       left un-read in the device, however the next chunk will show full threshold.
       so we might use the buffer info here, get a "fake" threshold crossed later.
       (it is not the end of the world...)
    */
    res = MS_ioctl(transcoder_fd, TRANSCODE_OUTPUT_GET_EVENTS, p_events);

    if(res != 0)
    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get events from transcoder output");
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* if the events showed thershold crossed, re-acquire the buffer status, as
       the threshold might have been crossed in between the above two calls.
       (if we don't reacquire buffer status here, we might "miss" this threshold
       crossed event, as the message was consumed, but the buffer ms_status misleads).
    */
    if (((unsigned)*p_events & TRANSCODE_OUTPUT_EVENT_HIGH_THRESHOLD_CROSSED) != 0)
    {
		memset(&chunk_info, 0, sizeof(chunk_info));
		res = MS_ioctl(transcoder_fd,
					   TRANSCODE_OUTPUT_NEXT_CHUNK,
					   &chunk_info);

		if(res != 0)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to get next chunk"
						  " from transcoder output");
			XERR_RAISE(ms_status,
					   MS_STATUS_OUTPUT_BUFFER_ERROR);
		}

		*p_offset = chunk_info.offset;
		*p_length = chunk_info.length;
		*p_length_aux = chunk_info.lengthAux;
    }

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStartTranscodingDevices(
    _in_  XCONNECTION connection_handle,
    _in_  int         audio_encoder_fd,
    _in_  int         video_encoder_fd)

/*!<
  \Description: Handles the client request to start the transcoder devices.
  \Parameters:
  \- audio_encoder_fd: file descriptor of the audio encoder
  \- video_encoder_fd: file descriptor of the video encoder
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the remux
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS   ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleStartTranscodingDevices");

    int         res;
    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");
    if (audio_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio encoder fd (%d) to start",
					  audio_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }
    if (video_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video encoder fd (%d) to start",
					  video_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }

    res = MS_CDI_PROXY_TranscodingStart(connection_handle,
										audio_encoder_fd,
										video_encoder_fd);
    if( res != 0)
    {
		XDEBUG_ERR1_3("-MS_CDI_CONTROL- starting encoders fd=%d,%d failed, res = %d",
					  audio_encoder_fd,
										video_encoder_fd, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- started encoders %d,%d\n",
						audio_encoder_fd,
										video_encoder_fd);
    }


    return ms_status;

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStartTranscoder(
    _in_  XCONNECTION connection_handle,
    _in_  int         transcoder_fd,
    _in_  int         muxer_fd)
/*!<
  \Description: Handles the client request to start the transcoder devices.
  \Parameters:
  \- muxer_fd: file descriptor of the muxer
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the remux
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS   ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleStartTranscoder");
    int         res;
    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");
    if (muxer_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid muxer fd (%d) to start",
					  muxer_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }
    res = MS_CDI_PROXY_MuxerStart(connection_handle,
										muxer_fd);
    if( res != 0)
    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- starting muxer fd=%d, failed, res = %d",
					  muxer_fd, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- started muxer %d\n",
						muxer_fd);
    }


    return ms_status;

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopTranscodingDevices(
    _in_  XCONNECTION connection_handle,
    _in_  int         audio_encoder_fd,
    _in_  int         video_encoder_fd)

/*!<
  \Description: Handles the client request to stop the transcoder devices.
  \Parameters:
  \- audio_encoder_fd: file descriptor of the audio encoder
  \- video_encoder_fd: file descriptor of the video encoder
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the remux
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS   ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleStopTranscodingDevices");
    int         res;
    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    if (audio_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid audio encoder fd (%d) to stop",
					  audio_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }
    if (video_encoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid video encoder fd (%d) to stop",
					  video_encoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }

    res = MS_CDI_PROXY_TranscodingStop(connection_handle,

										audio_encoder_fd,
										video_encoder_fd);
    if( res != 0)
    {
		XDEBUG_ERR1_3("-MS_CDI_CONTROL- stoping encoders fd=%d,%d failed, res = %d",
					  audio_encoder_fd,
										video_encoder_fd, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_2("-MS_CDI_CONTROL- stoped encoders %d,%d\n",
						audio_encoder_fd,
										video_encoder_fd);
    }

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

#ifdef MS_WORKAROUND_FOR_IMS682764
PRVFUNC int EmptyTranscoderLoop(
	_in_ int transcoder_fd,
	_in_ int timeout_millis,
	_in_ int zero_chunk_loop_limit)
{
	XDEBUG_DEFINE_FUNC_INFO("EmptyTranscoderLoop");
	int res, empty_buffer_loop = 0, outer_loop = 0;
	XULONG        bytes_to_release; /*below a hack for emptying TOB after Muxer Stop*/
	TranscodeOutputBufferChunk  chunk_info; /*for hack below*/
	unsigned int start_time = MS_PORT_GetTimeInMilli();
	/*ilya hack to release all the chunks while muxer is "stopping" to let it get through in NRT mode*/
    while (outer_loop<1000) //defensive
	{
		++outer_loop;

		memset(&chunk_info, 0, sizeof(chunk_info));
		res = MS_ioctl(transcoder_fd,
					   TRANSCODE_OUTPUT_NEXT_CHUNK,
					   &chunk_info);
		if(res != 0)
		{
			XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not get next chunk data!");
			return res;
		}

		bytes_to_release = chunk_info.lengthAux + chunk_info.length;
		if (bytes_to_release==0)
		{
			++empty_buffer_loop;
			XDEBUG_TRACE1_2("0 next chunk, empty_buffer_loop counter %d of %d", empty_buffer_loop, zero_chunk_loop_limit);
			if (empty_buffer_loop>zero_chunk_loop_limit)
			{
				break;
			}
		}
		else
		{
			empty_buffer_loop = 0;
			XDEBUG_TRACE1_1("MS_WORKAROUND_FOR_IMS682764: going to release chunk in size %d", bytes_to_release);
			/* release chunk */
			res = MS_ioctl(transcoder_fd,
						   TRANSCODE_OUTPUT_RELEASE_CHUNK,
						   &bytes_to_release);
			if(res != 0)
			{
				XDEBUG_ERR1_0("-MS_CDI_CONTROL- Can not release chunk in transcoder output buffer!");
				return res;
			}
		}
		usleep(timeout_millis*1000); /*msec to usec*/
    }
	XDEBUG_WARN1_1("Spent %u milliseconds in the sleep-release workaround!", MS_PORT_GetTimeInMilli()-start_time);
	start_time = 0;
	return res;
}
#endif /*MS_WORKAROUND_FOR_IMS682764*/
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStopTranscoder(
    _in_  XCONNECTION connection_handle,
    _in_ int transcoder_fd,
    _in_ int muxer_fd)
/*!<
  \Description: Handles the client request to stop the transcoding chain and flush the transcoder.
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the transcoder
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS     ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleStopTranscoder");
    int           res;
    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* stop transcoder */
    if (muxer_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid muxer fd (%d) to stop",
					  muxer_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }
    res = MS_CDI_PROXY_MuxerStop(connection_handle,
									   muxer_fd);
    if(res != 0)
    {
		XDEBUG_ERR1_3("-MS_CDI_CONTROL- stopping muxer (fd=%d xconnection=%d) failed, res = %d",
					  muxer_fd, connection_handle, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- stopped muxer  %d\n",
						muxer_fd);
    }
#ifdef MS_WORKAROUND_FOR_IMS682764
	res = EmptyTranscoderLoop(transcoder_fd, 50, 3); /*50 millis loop, 3 times no next chunk to exit*/
    if(res != 0)
    {
		XDEBUG_ERR1_3("-MS_CDI_CONTROL- emptying TOB (fd=%d xconnection=%d) failed, res = %d",
					  transcoder_fd, connection_handle, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }
    else
    {
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- emptied TOB %d\n",
						muxer_fd);
    }
#endif /*MS_WORKAROUND_FOR_IMS682764*/

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

PRVFUNC MS_STATUS HandleTranscoderOutputFlush(_in_ int    xconnection,
											  _in_ int   transcoder_fd)
{
	MS_STATUS     ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
	XDEBUG_DEFINE_FUNC_INFO("HandleTranscoderOutputFlush");
    int           res;
    XDEBUG_TRACE1_0("-MS_CDI_CONTROL- IN");

    /* flush transcoder */
	if ((res=MS_ioctl(transcoder_fd, TRANSCODE_OUTPUT_FLUSH)) != 0)
    {
		XDEBUG_ERR1_2("-MS_CDI_CONTROL- flushing transcoder fd=%d, failed, res = %d",
					  transcoder_fd, res);
		XERR_RAISE(ms_status,
				   MS_STATUS_MUX_ERROR);
    }
    else
	{
		XDEBUG_TRACE1_1("-MS_CDI_CONTROL- flushed transcoder %d\n",
						transcoder_fd);
    }
XDEBUG_EXIT_POINT:

#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleTranscoderOutputSetThresholdAndSubEvents(
    _in_  int                                  transcoder_fd,
    _in_  XULONG                               push_threshold,
    _in_  int                                  requested_events)
/*!<
  \Description: Handles the client request to set the transcoder output threshold
  and to subscribe to transcoder output events.
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder output device.
  \- push_threshold: the number of bytes that when filled, the transcoder output
  device shall send a THRESHOLD_CROSSED event.
  \- requested_events: bitmask of the events to subscribe to.
  \Return: MS_STATUS_OK on success.
  MS_STATUS_MUX_ERROR on error from the remux
  MS_STATUS_OUTPUT_BUFFER_ERROR on error from the transcoder output
  MS_STATUS_ERROR on other errors
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS   ms_status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    XDEBUG_DEFINE_FUNC_INFO("HandleTranscoderOutputSetThresholdAndSubEvents");
    int         res = 0;

    XDEBUG_TRACE3_0("IN\n");

    /* actual processing of a TranscoderOutputSetThresholdAndSubEvents request */

    if (transcoder_fd == -1)
    {
		XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid transcoder output fd (%d)",
					  transcoder_fd);
		XERR_RAISE(ms_status,
				   MS_STATUS_ERROR);
    }

    /* set high threshold : uncomment when PUSH mode is enabled in project*/
/*     res = MS_ioctl(transcoder_fd, */
/* 		   TRANSCODE_OUTPUT_SET_HIGH_THRESHOLD, */
/* 		   &push_threshold); */

    if(res != 0)
    {
        XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to set high threshold on transcoder output");
        XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

    /* subscribe for transcoder output events */
    XDEBUG_TRACE3_1("Subscribing for events %d\n",
					requested_events);

    res = MS_ioctl(transcoder_fd,
				   TRANSCODE_OUTPUT_SUBSCRIBE_EVENTS,
				   requested_events);

    if(res != 0)
    {
		XDEBUG_ERR1_0("-MS_CDI_CONTROL- Failed to subscribe events on transcoder output");
		XERR_RAISE(ms_status,
				   MS_STATUS_OUTPUT_BUFFER_ERROR);
    }

XDEBUG_EXIT_POINT:
#endif /*ENABLE_TRANSCODING*/
    return ms_status;
}

#ifdef MS_ENABLE_USB_CAM_LIVE
PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Open(_in_  XCONNECTION         connection_handle,
                                             _in_  const char          *dvbci_dev_name,
                                             _in_  CDI_SERVER_NFY_FUNC p_func,
                                             _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_Open");

    REQUEST request;
    XDEBUG_TRACE3_0("IN");

    request.type                                    = E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN;
    request.data.dvbci_open_data.connection_handle  = connection_handle;
    request.data.dvbci_open_data.dev_name           = dvbci_dev_name;
    request.p_func                                  = p_func;
    request.p_user_data                             = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Terminate(_in_  int                 dvbci_dev_fd,
                                                  _in_  CDI_SERVER_NFY_FUNC p_func,
                                                  _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_Terminate");

    REQUEST request;
    XDEBUG_TRACE3_0("IN");

    request.type                                        = E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE;
    request.data.dvbci_common_data.dev_fd               = dvbci_dev_fd;
    request.p_func                                      = p_func;
    request.p_user_data                                 = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Configure( _in_ XCONNECTION        connection_handle,
                                                _in_  int                  dvbci_dev_fd,
                                                _in_  CDI_SERVER_NFY_FUNC  p_func,
                                                _in_  void                 *p_demux_output_mmaped_buffer,
                                                _in_  XULONG               demux_output_buffer_size,
                                                _in_  void                 *p_chunk_input_mmaped_buffer,
                                                _in_  XULONG               chunk_input_buffer_size,
                                                _in_  void                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_Configure");

    REQUEST request;
    DVBCIBufferDescriptor *dvbci_buff_desc = &request.data.dvbci_configure_data.buf_desc;
    XDEBUG_TRACE3_0("IN");

    request.type = E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE;

    request.data.dvbci_configure_data.connection_handle = connection_handle;
    request.data.dvbci_configure_data.dev_fd = dvbci_dev_fd;

    /*Demux output mmaped buffer is assigned to DVBCI controller input buffer*/
    dvbci_buff_desc->inputPtr                   =   p_demux_output_mmaped_buffer;
    dvbci_buff_desc->inputBufferSize            = (uint32_t)demux_output_buffer_size;

    /*Chunk input buffer is assigned to DVBCI Controller output buffer*/
    dvbci_buff_desc->outputPtr                  = p_chunk_input_mmaped_buffer;
    dvbci_buff_desc->outputBufferSize           = (uint32_t)chunk_input_buffer_size;

    request.p_func                       = p_func;
    request.p_user_data                  = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_InputChunk_Add(_in_ XCONNECTION      connection_handle,
                                                       _in_ int                   dev_fd,
                                                       _in_ uint32_t              chunklist_id,
                                                       _in_ uint32_t              num_chunks,
                                                       _in_ DVBCIChunkDescriptor* chunks,
                                                       _in_ CDI_SERVER_NFY_FUNC   p_func,
                                                       _in_ void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_InputChunk_Add");
    XDEBUG_TRACE3_0("IN");
    REQUEST request;
    int i ;
    DVBCIChunkDescriptor *ptr = chunks;
    DVBCIChunkListReady *chunk_list  = &request.data.dvbci_add_input_chunk_data.chunk_list;
    XDEBUG_TRACE2_2("DVBCI I/P Chunk add info ms_chunklist_id = %d , num_chunks = %d",
                    chunklist_id, num_chunks);

    for( i = 0; i < num_chunks ; i++){
        XDEBUG_TRACE2_4("index [%d] -> ms_chunkid = %d , length = %d ptr = 0x%x", i,ptr->chunkID, ptr->length,ptr->ptr);
        ptr++;
    }

    request.type                                    = E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD;
    request.data.dvbci_add_input_chunk_data.connection_handle  = connection_handle;
    request.data.dvbci_add_input_chunk_data.dev_fd  = dev_fd;
    chunk_list->chunkListID                         = chunklist_id;
    chunk_list->numChunks                           = num_chunks;
    chunk_list->chunks                              = chunks;
    request.p_func                                  = p_func;
    request.p_user_data                             = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_GetEventsStatus(_in_ XCONNECTION      connection_handle,
                                                        _in_  int                 dev_fd,
                                                        _in_  CDI_SERVER_NFY_FUNC p_func,
                                                        _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_GetEventsStatus");

    REQUEST request;
    XDEBUG_TRACE3_0("IN");

    request.type                                        = E_REQUEST_TYPE_DVBCI_GET_STATUS;
    request.data.dvbci_common_data.dev_fd               = dev_fd;
    request.data.dvbci_common_data.connection_handle    = connection_handle;
    request.p_func                                      = p_func;
    request.p_user_data                                 = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_InputChunk_Abort(_in_  XCONNECTION         connection_handle,
                                                         _in_  int                 dev_fd,
                                                         _in_  CDI_SERVER_NFY_FUNC p_func,
                                                         _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_InputChunk_Abort");

    REQUEST request;
    XDEBUG_TRACE3_0("IN");

    request.type                                        = E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT;
    request.data.dvbci_common_data.connection_handle    = connection_handle;
    request.data.dvbci_common_data.dev_fd               = dev_fd;
    request.p_func                                      = p_func;
    request.p_user_data                                 = p_user_data;

    SendMsgToBgThread(&request);
}

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_OutputChunkList_Release(_in_ XCONNECTION         connection_handle,
                                                                _in_  int                 dev_fd,
                                                                _in_ uint32_t             chunklist_id,
                                                                _in_ uint32_t             num_chunks,
                                                                _in_ DVBCIChunkDescriptor *chunks,
                                                                _in_  CDI_SERVER_NFY_FUNC p_func,
                                                                _in_  void                *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_DVBCI_CONTROLLER_OutputChunkList_Release");

    REQUEST request;
    DVBCIChunkListReady *chunk_list = &request.data.dvbci_output_chunk_list_release.chunk_list;
    chunk_list->chunks = ms_to_dvbci_release_descriptor;
    XDEBUG_TRACE3_0("IN");

    request.type                                                = E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE;
    request.data.dvbci_output_chunk_list_release.connection_handle = connection_handle;
    request.data.dvbci_output_chunk_list_release.dev_fd         = dev_fd;
    chunk_list->chunkListID                                     = chunklist_id;
    chunk_list->numChunks                                       = num_chunks;
    memcpy(chunk_list->chunks, chunks, chunk_list->numChunks * sizeof(DVBCIChunkDescriptor));
    request.p_func                                              = p_func;
    request.p_user_data                                         = p_user_data;

    SendMsgToBgThread(&request);
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_Open(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_Open");
    MS_STATUS                             ms_status = MS_STATUS_OK;
    uint32_t                              dvbci_controller_caps_version = 0;
    DVBCIControllerCapsEx                 dvbci_controller_caps_ex;
    DVBCIControllerCapsV0                 caps_v0;
    DVBCIControllerCapsV1                 caps_v1;
    XCONNECTION connection_handle = req->data.dvbci_open_data.connection_handle;
    CDISERVER_DVBCI_CONTROLLER_OPEN_DATA* pst_open_data = &res->nfy_data.data.dvbci_open_data;

    XDEBUG_TRACE3_0("IN");

    pst_open_data->fd                            = -1;
    pst_open_data->is_usb_support                = XFALSE;
    pst_open_data->no_of_slots                   = 0;
    pst_open_data->no_of_source                  = 0;
    pst_open_data->commands                      = 0;
    pst_open_data->num_max_input_chunk_queue_entries  = 0;
    pst_open_data->chunk_start_alignment           = 0;
    pst_open_data->fd             = MS_CDI_PROXY_open(req->data.dvbci_open_data.dev_name, O_RDWR);

    if (pst_open_data->fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- %s open failed, open() returned -1", req->data.dvbci_open_data.dev_name);
        XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
    }

    XDEBUG_TRACE1_2("-MS_CDI_CONTROL- CDIServer opened DVB USB CI - fd is %d connection_handle %d",
                    pst_open_data->fd,connection_handle);

    if (MS_CDI_PROXY_ioctl_wait(connection_handle,pst_open_data->fd, DVBCICONTROLLER_GET_CAPS_EX_VERSIONS, &dvbci_controller_caps_version) != 0)
    {
        XDEBUG_ERR2_0("-MS_CDI_CONTROL- DVBCICONTROLLER_GET_CAPS_EX_VERSIONS failed");
        XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
    }

    if (dvbci_controller_caps_version & DVBCICONTROLLER_CAP_V1)
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DVBCICONTROLLER_CAP_V1");
        dvbci_controller_caps_ex.version        = DVBCICONTROLLER_CAP_V1;
        dvbci_controller_caps_ex.capability     = &caps_v1;
        dvbci_controller_caps_ex.capabilitySize = sizeof(caps_v1);
    }
    else if (dvbci_controller_caps_version & DVBCICONTROLLER_CAP_V0)
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- chunk input caps is: DVBCICONTROLLER_CAP_V0");
        dvbci_controller_caps_ex.version        = DVBCICONTROLLER_CAP_V0;
        dvbci_controller_caps_ex.capability     = (void*)&caps_v0;
        dvbci_controller_caps_ex.capabilitySize = sizeof(caps_v0);
    }
    else
    {
        MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported dvb usb ci caps version");
    }

    if (MS_CDI_PROXY_ioctl_wait(connection_handle,pst_open_data->fd, DVBCICONTROLLER_GET_CAPS_EX, &dvbci_controller_caps_ex) != 0)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to get dvb usb ci caps fd=%d ", pst_open_data->fd);
        MS_ASSERT_ZERO("-MS_CDI_CONTROL- Failed to get dvb usb ci caps");
        XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
    }

    if (dvbci_controller_caps_version & DVBCICONTROLLER_CAP_V1)
    {
        pst_open_data->no_of_slots                  = caps_v1.numSlots;
        pst_open_data->no_of_source                 = caps_v1.numSourceConnections;
        pst_open_data->commands                     = caps_v1.commands;
        pst_open_data->num_max_input_chunk_queue_entries = caps_v1.numMaxInputChunkQueueEntries;
        pst_open_data->chunk_start_alignment          = caps_v1.chunkStartAlignment;

        if(XBOOLIFY(caps_v1.features & DVBCICONTROLLER_FEATURE_USB_SUPPORT))
        {
            pst_open_data->is_usb_support = XTRUE;
            XDEBUG_TRACE1_0("-MS_CDI_CONTROL- dvb usb ci support usb");
        }
    }
    else if (dvbci_controller_caps_version & DVBCICONTROLLER_CAP_V0)
    {
        if(XBOOLIFY(caps_v1.features & DVBCICONTROLLER_FEATURE_USB_SUPPORT))
        {
            pst_open_data->is_usb_support = XTRUE;
            XDEBUG_TRACE1_0("-MS_CDI_CONTROL- dvb usb ci support usb");
        }
        pst_open_data->no_of_slots  = caps_v0.numSlots;
        pst_open_data->no_of_source = caps_v0.numSourceConnections;
    }
    else {
        MS_ASSERT_ZERO("-MS_CDI_CONTROL- unsupported dvb usb ci caps");
    }

    if(pst_open_data->no_of_source <= 0 || pst_open_data->no_of_slots <= 0 || pst_open_data->is_usb_support == XFALSE)
    {
        XDEBUG_TRACE1_0("-MS_CDI_CONTROL- usb ci support not available");
        XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
    }

#ifdef WRITE_DVBCI_INPUT_CHUNKS_TO_DISK
    if(WCTD_get_index_from_fd(pst_open_data->fd) >= 0)
    {
        MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- file already opened for this DVBCI device .");
    }
    else
    {
        int WCTD_i = WCTD_get_index_from_fd(1);   //need the 2nd empty slot
        if(WCTD_i < 0)
        {
            MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- no Empty slot in the Array.");
        }
        else
        {
            WCTD_fd_2_file_map[WCTD_i].dev_fd = pst_open_data->fd;
            WCTD_filename_counter++;
            sprintf(WCTD_current_filename,"instream%d_%d.ts",pst_open_data->fd,WCTD_filename_counter);
            WCTD_fd_2_file_map[WCTD_i].p_file = fopen(WCTD_current_filename,"w");
            if(WCTD_fd_2_file_map[WCTD_i].p_file != NULL)
            {
                XDEBUG_TRACE1_3("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- opened file %s for dumping chunks to disk. dvbci fd=%d WCTD_i=%d",
                    WCTD_current_filename,
                    pst_open_data->fd,
                    WCTD_i);
            }
            else
            {
                MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- failed to open the file.");
            }
        }
    }
#endif /* WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */
    // HDI SHIM is attaching source, below code may required if MS attaching source
#if 0
    if(pst_open_data->no_of_source > 0)
    {
        connection_name.device.name     = &device_name[0];
        connection_name.device.length   = NDS_MAX_DEV_LENGTH;

        for(loop = 0; loop < pst_open_data->no_of_source; loop++)
        {
            connection_name.connectionIndex = (uint8_t)loop;

            /* Get the demux chunk input capabilities */
            if (MS_CDI_PROXY_ioctl_wait(connection_handle,pst_open_data->fd, (uint32_t)DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME, &connection_name) != 0)
            {
                XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to get dvb usb ci source connection name fd=%d ", pst_open_data->fd);
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Failed to get dvb usb ci source connection name");
                XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
            }

            if (MS_CDI_PROXY_ioctl_wait(connection_handle,pst_open_data->fd, DVBCICONTROLLER_ATTACH_SOURCE, &connection_name.device) != 0)
            {
                XDEBUG_ERR1_1("-MS_CDI_CONTROL- Failed to attach source connection fd=%d ", pst_open_data->fd);
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Failed to attach source connection");
                XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
            }
        }
    }
#endif

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- Open dvb usb ci done - status = %s", MS_COMMON_StatusToString(ms_status));

    if (ms_status != MS_STATUS_OK && pst_open_data->fd != -1)
    {
        MS_CDI_PROXY_close(pst_open_data->fd);
        pst_open_data->fd = -1;
    }
    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_Terminate(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_Terminate");

    MS_STATUS ms_status = MS_STATUS_OK;
    int dev_fd          = req->data.dvbci_common_data.dev_fd;
    int result          = 0;

    XDEBUG_TRACE3_0("IN");

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to close", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
#ifdef WRITE_DVBCI_INPUT_CHUNKS_TO_DISK
        int WCTD_i = WCTD_get_index_from_fd(dev_fd);
        if(WCTD_i < 0)
        {
            MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- no file opened for this dvbci dev_fd.");
        }
        else
        {
            if(fclose(WCTD_fd_2_file_map[WCTD_i].p_file) == 0)
            {
                WCTD_fd_2_file_map[WCTD_i].dev_fd = 0;
                WCTD_fd_2_file_map[WCTD_i].p_file = NULL;
                XDEBUG_TRACE1_1("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- closed file for dev_fd=%d success",dev_fd);
            }
            else
            {
                MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- failed to close the file.");
            }
        }
#endif /* WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */
        result = MS_CDI_PROXY_close(dev_fd);
        if (result != 0)
        {
            XDEBUG_ERR1_2("-MS_CDI_CONTROL- dvb ci close fd=%d, failed, res = %d", dev_fd, result);
            ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
        }
        else
        {
            XDEBUG_TRACE1_1("-MS_CDI_CONTROL- terminated dvb ci %d\n", dev_fd);
        }
    }
    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_Configure(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_Configure");

    MS_STATUS              ms_status    = MS_STATUS_OK;
    int                    events       = 0 ;
    int                    dev_fd       = req->data.dvbci_configure_data.dev_fd;
    XCONNECTION            connection_handle = req->data.dvbci_configure_data.connection_handle;
    DVBCIBufferDescriptor* pst_buf_desc = &req->data.dvbci_configure_data.buf_desc;

    XDEBUG_TRACE3_0("IN");

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to configure", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
        if (MS_CDI_PROXY_ioctl_wait(connection_handle,dev_fd, DVBCICONTROLLER_BUFFER_CONFIGURE, (void*)pst_buf_desc) != 0)
        {
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not buffer configure on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
        }

        events = DVBCICONTROLLER_EVENT_INPUT_CHUNK_LIST_COMPLETED |
            DVBCICONTROLLER_EVENT_OUTPUT_CHUNK_LIST_READY |
            DVBCICONTROLLER_EVENT_INPUT_ABORT_FINISHED;

        if (MS_CDI_PROXY_ioctl_wait(connection_handle,dev_fd, DVBCICONTROLLER_SUBSCRIBE_EVENTS, (void*)events) != 0)
        {
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not subscribe to events on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
        }
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- configure dvb ci done - status = %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_InputChunkAdd(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_InputChunkAdd");

    MS_STATUS  ms_status    = MS_STATUS_OK;
    int        dev_fd       = req->data.dvbci_add_input_chunk_data.dev_fd;
    XCONNECTION  connection_handle = req->data.dvbci_add_input_chunk_data.connection_handle;

    XDEBUG_TRACE3_0("IN");

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to close", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
#ifdef WRITE_DVBCI_INPUT_CHUNKS_TO_DISK
        int i = 0;
        DVBCIChunkDescriptor * ptr;
        ptr = req->data.dvbci_add_input_chunk_data.chunk_list.chunks;
        int WCTD_i = WCTD_get_index_from_fd(dev_fd);
        if(WCTD_i < 0)
        {
            MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- no file opened for this chunk_input_dev_fd.");
        }
        else
        {
            if( WCTD_fd_2_file_map[WCTD_i].p_file != NULL)
            {
                for( i = 0; i < req->data.dvbci_add_input_chunk_data.chunk_list.numChunks ; i++){
                    XDEBUG_TRACE1_2("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- about to write %d bytes to file for chunk_input_fd=%d",ptr->length,dev_fd);
                    fwrite(ptr->ptr ,ptr->length , 1,WCTD_fd_2_file_map[WCTD_i].p_file );
                    ++ptr;
                }
            }
            else
            {
                MS_ASSERT_ZERO("-WRITE_DVBCI_INPUT_CHUNKS_TO_DISK- failed to open the file. can not write to it.");
            }
        }
#endif /* WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */
        if (MS_CDI_PROXY_ioctl_wait(connection_handle,dev_fd, DVBCICONTROLLER_INPUT_CHUNK_LIST_READY, (void*)&req->data.dvbci_add_input_chunk_data.chunk_list) != 0)
        {
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not get input chunk list on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR);
        }
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- input chunk list ready done - status = %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_GetEventsStatus(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_GetEventsStatus");

    MS_STATUS    ms_status    = MS_STATUS_OK;
    int          dev_fd       = req->data.dvbci_common_data.dev_fd;
    XCONNECTION  connection_handle = req->data.dvbci_common_data.connection_handle;
    int i = 0;
    XDEBUG_TRACE3_0("IN");

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to close", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
        int events = 0;
        if (MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd, DVBCICONTROLLER_GET_EVENTS, (void*)&events) != 0)
        {
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not get events on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
        }

        if((events & DVBCICONTROLLER_EVENT_INPUT_CHUNK_LIST_COMPLETED) != 0){
            res->nfy_data.data.dvbci_event_status.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_COMPLETED;
            res->nfy_data.data.dvbci_event_status.dvbci_data.input_chunk_completed_status.fd = dev_fd;

            if (MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd, DVBCICONTROLLER_GET_INPUT_CHUNK_STATUS, (void*)&res->nfy_data.data.dvbci_event_status.dvbci_data.input_chunk_completed_status.no_of_bytes_processed) != 0)
            {
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not get input chunk status on dvb ci");
                XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR);
            }
        } else if((events & DVBCICONTROLLER_EVENT_OUTPUT_CHUNK_LIST_READY) != 0){
            res->nfy_data.data.dvbci_event_status.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_READY;
            res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.fd = dev_fd;
            res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.chunks = dvbci_to_ms_read_descriptor;

            if (MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd, DVBCICONTROLLER_GET_OUTPUT_CHUNK_STATUS, &res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list) != 0)
            {
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not get output chunk status on dvb ci");
                XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_OUTPUT_CHUNK_ERROR);
            }
            else
            {
                XDEBUG_TRACE3_2("Synamedia Get O/P Status dvbci chunk_list id = %d chunk_list count = %d ",
                        res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.chunkListID,
                        res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.numChunks);

                DVBCIChunkDescriptor *ptr = res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.chunks;

                int num_chunks = res->nfy_data.data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.numChunks;
                for( i = 0; i < num_chunks ; i++)
                {
                    XDEBUG_TRACE3_4("dvbci chunkid = %d ,length = %d ,command = %d ptr = %x\n", ptr->chunkID, ptr->length, ptr->command, ptr->ptr);
                    ptr++;
                }
            }
        } else if((events & DVBCICONTROLLER_EVENT_INPUT_ABORT_FINISHED) != 0){
            res->nfy_data.data.dvbci_event_status.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED;
            res->nfy_data.data.dvbci_event_status.dvbci_data.input_abort_status.fd = dev_fd;
        }
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- get event status done - status = %s", MS_COMMON_StatusToString(ms_status));

    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_OutputChunkListRelease(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_OutputChunkListRelease");
    XDEBUG_TRACE3_0("IN");
    MS_STATUS  ms_status    = MS_STATUS_OK;
    int        dev_fd       = req->data.dvbci_output_chunk_list_release.dev_fd;
    XCONNECTION  connection_handle = req->data.dvbci_output_chunk_list_release.connection_handle;
    int i = 0;

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to close", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
        XDEBUG_TRACE3_2("DVBCI_CTRL_OutputChunkListRelease info chunklist_id = %d , num_chunks = %d \n",
                    req->data.dvbci_output_chunk_list_release.chunk_list.chunkListID,
                    req->data.dvbci_output_chunk_list_release.chunk_list.numChunks);

        for( i = 0; i < req->data.dvbci_output_chunk_list_release.chunk_list.numChunks ; i++){
            DVBCIChunkDescriptor *ptr = NULL;

            ptr = req->data.dvbci_output_chunk_list_release.chunk_list.chunks;
            XDEBUG_TRACE3_4("Synamedia Release chunkid = %d ,length = %d ,command = %d ptr = 0x%x",
                        ptr->chunkID, ptr->length, ptr->command, ptr->ptr);
            ptr++;
        }

        if (MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd,  DVBCICONTROLLER_OUTPUT_CHUNK_LIST_RELEASE, &req->data.dvbci_output_chunk_list_release.chunk_list) != 0)
        {
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not release ouput chunk list on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_OUTPUT_CHUNK_ERROR);
        }
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE2_1("-MS_CDI_CONTROL- ouput chunk list release list dvb ci done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}

PRVFUNC MS_STATUS HandleDVBCI_CTRL_InputChunkAbort(REQUEST* req, RESPONSE* res)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDVBCI_CTRL_InputChunkAbort");

    MS_STATUS    ms_status    = MS_STATUS_OK;
    int          dev_fd       = req->data.dvbci_common_data.dev_fd;
    XCONNECTION  connection_handle = req->data.dvbci_common_data.connection_handle;
    int       result;
    XDEBUG_TRACE3_0("IN");

    if (dev_fd == -1)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- invalid dvb ci fd (%d) to close", dev_fd);
        ms_status = MORE_SEVERE_ERROR(ms_status, MS_STATUS_ERROR);
    }
    else
    {
        /* call input process abort and expect 0 when input chunk list is empty */
        result = MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd,  DVBCICONTROLLER_INPUT_PROCESS_ABORT,0);
        if (result == 0)
        {
            XDEBUG_TRACE1_0("Input chunk list empty");
            res->nfy_data.data.dvbci_event_status.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED;
            res->nfy_data.data.dvbci_event_status.dvbci_data.input_abort_status.fd = dev_fd;
        }
        /* OR expect ENXIO If all chunks in the list that are not being processed ,shall be cleared */
        else if(result == ENXIO)
        {
            int events = 0;
            XDEBUG_TRACE1_0("chunk list processing, need to wait for process finished");
            if (MS_CDI_PROXY_ioctl_wait(connection_handle, dev_fd, DVBCICONTROLLER_GET_EVENTS, (void*)&events) != 0)
            {
                MS_ASSERT_ZERO("-MS_CDI_CONTROL- Could not get events on dvb ci");
                XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_ERROR);
            }

            if((events & DVBCICONTROLLER_EVENT_INPUT_ABORT_FINISHED) != 0){
                res->nfy_data.data.dvbci_event_status.type = E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED;
                res->nfy_data.data.dvbci_event_status.dvbci_data.input_abort_status.fd = dev_fd;
            }
            else{
                XDEBUG_ERR1_1("DVBCI events status events = %d", events);
            }
        }
        else
        {
            XDEBUG_ERR1_1("Input  process abort status = %d", result);
            MS_ASSERT_ZERO("-MS_CDI_CONTROL- input chunk abort on dvb ci");
            XERR_RAISE(ms_status, MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR);
        }
    }
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("-MS_CDI_CONTROL- input chunk abort dvb ci done - status = %s", MS_COMMON_StatusToString(ms_status));
    return ms_status;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC void HandlePrintDeviceDebug(void)
/*!<
  \Description: Print device Procfs debug according to device's path
  \Parameters: void
  \Return: void
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    /* Some drivers dumps drivers' debug information to
       linux procfs fds.
       If this is not supported, the Procfs File Path should
       be empty in the config file, so we won't attempt to read
       a non-existing file.
       This code should be replaced by CDI diagnostics functions,
       when available. */
    int i;
    for (i=0; (i<MS_PROCFS_MAX_PATHS) && (ProcfsDevicesPaths[i] != 0); i++)
    {
	PrintProcfsDebug(ProcfsDevicesPaths[i]);
    }


#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    return;
}

#if VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE
/*---------------------------------------------------------------------------*/
PRVFUNC void ValidateMpegTsChunk(
    _in_ uint32_t chunk_id,
    _in_ size_t   length,
    _in_ void    *p_chunk)
/*!<
  \Description: Validate that a given chunk is MPEG TS chunk.
  \Parameters:
  \- length: chunk length
  \- p_chunk: pointer to the chunk
  \Temporal Properties: Synchronous, Long
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ValidateMpegTsChunk");

    int offset = 0;

    if ((length % 188) !=0)
    {
        XDEBUG_ERR1_1("-MS_CDI_CONTROL- -MS_TS_VALIDATION- Chunk %d hasn't an entire number of packets\n", chunk_id);
    }
    else
    {
		for (offset=0; offset < length; offset+=188)
		{
			if (((char*)p_chunk)[offset] != 0x47)
			{
				XDEBUG_ERR1_2("-MS_CDI_CONTROL- -MS_TS_VALIDATION- Chunk %d is invalid at offset %d\n", chunk_id, offset);
				/* In case that there's a synv byte error, print the 188 bytes */

				XDEBUG_TRACE1_0("packet bytes are:\n");
				int i;
				for (i=0 ; i<NUM_BYTES_TO_PRINT ; ++i)
				{
					if (i % 188 == 0)
					{
						XDEBUG_TRACE1_1("**** %d: ", i);
					}
					XDEBUG_TRACE1_1("%x ", ((unsigned char*)p_chunk)[offset+i]);
					if ((i+1) % 188 == 0)
					{
						XDEBUG_TRACE1_0("\n");
					}
				}
				XDEBUG_TRACE1_0("\n");
			}
#ifdef VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER
			/* If I have a sync byte then I look for the Countinuity counter  */
			/* May be it's better to simply write the TS headers to a log and then process that log. May be it's better to move this to c++ code where this should be easier. */
			else
			{
				g_packet_count += 1;

				/* get the pid */
				int pid = 0;
				pid = pid | ((((char*)p_chunk)[offset+2]) & 0xFF);
				pid = pid | ((((char*)p_chunk)[offset+1]) & 0x1F);

				/* XDEBUG_TRACE1_1("-MS_TS_VALIDATION- Looking at a packet with PID = %d", pid);     */
				/* Invalid PIDS or PAT and PMT PIDS - Don't process them. */
				if ((pid == 0x01FFF)||( pid < 33 ))
				{
					continue;
				}
				else
				{
					/* see if it's there in the map */
					bool found_pid = false;
					int pidmap_index = 0;
					for (pidmap_index = 0 ; pidmap_index <  MAX_PIDS_TO_EXPECT_IN_A_TS ; pidmap_index++)
					{
						if (cc_to_pid_map[pidmap_index].in_use == true)
						{
							if (cc_to_pid_map[pidmap_index].pid == pid)
							{
								found_pid = true;
								break;
							}
							else
							{
								continue;
							}
						}
						/* Finished looking at all used up slots, come out of loop */
						else
						{
							break;
						}
					}
					/* If I didn't find this pid: */
					if (!found_pid)
					{
						/* check if I ran out used up spaces in the mapping array */
						if (pidmap_index == MAX_PIDS_TO_EXPECT_IN_A_TS)
						{
							XDEBUG_TRACE1_1("-MS_TS_VALIDATION- We are currently injecting a TS with > %d pids... Need to in\
crease MAX_PIDS_TO_EXPECT_IN_A_TS", MAX_PIDS_TO_EXPECT_IN_A_TS);
						}
						/* We have an empty slot in the array, add this pid */
						else if (pidmap_index < MAX_PIDS_TO_EXPECT_IN_A_TS)
						{
							/* "Contains payload"  bit:*/
							if ((((char*)p_chunk)[offset+3]) & 0x10)
							{
								cc_to_pid_map[pidmap_index].in_use = true;
								cc_to_pid_map[pidmap_index].pid = pid;
								cc_to_pid_map[pidmap_index].cc = ((((char*)p_chunk)[offset+3]) & 0x0F);
								XDEBUG_TRACE1_2("-MS_TS_VALIDATION- Found a new pid=%d, with cc=%d", pid, cc_to_pid_map[pidm\
																														ap_index].cc);
							}
							else
							{
								XDEBUG_TRACE1_0("-MS_TS_VALIDATION- Found a new PID, But Contains-pay-load bit is OFF, not a\
dding to the map");
							}
						}

					}
					/* We have already seen this PID: */
					else
					{
						if ((((char*)p_chunk)[offset+3]) & 0x10)
						{
							int cc  = ((((char*)p_chunk)[offset+3]) & 0x0F);
							int new_cc = cc;
							/* For checking the wrap-around case */
							if (cc == 0)
							{
								cc = 16;
							}
							/* found an error, shout!  */
							if (cc_to_pid_map[pidmap_index].cc + 1 != cc)
							{
								g_cc_err_count += 1;
								/*consider printing only on 100th error or so...*/
								XDEBUG_ERR1_4("-MS_TS_VALIDATION- For packet number = %d CC check failed:  CC stored =  %d n\
ext cc = %d pid is = %d\n", g_packet_count, cc_to_pid_map[pidmap_index].cc, new_cc, cc_to_pid_map[pidmap_index].pid);
								if (g_cc_err_count % 100 == 0)
								{
									XDEBUG_ERR1_1("-MS_TS_VALIDATION-  cc err count = %d\n", g_cc_err_count);
								}
							}
							/* This is the "all O K" case - DO NOTHING */
							else
							{
								;
							}
							cc_to_pid_map[pidmap_index].cc = new_cc;
						}
						else
						{
/*                          XDEBUG_TRACE1_0("-MS_TS_VALIDATION- Found an existing PID, But Contains-pay-load bit is OFF, not\
							adding to the map");    */
						}
					}/* end of else - PID that we have seen before  */
				}/* end of else - check for valid PID  */
			}/* end of else - check for valid sync byte  */
#endif /* VALIDATE_MPEG2_TS_HEADER_CONTINUITY_COUNTER */
		} /* end of for loop on TS packets, jumping by 188 bytes */
    }
    return;
}
#endif /* VALIDATE_MPEG2_TS_CHUNK_BEFORE_RELEASE */

/*---------------------------------------------------------------------------*/
PRVFUNC void SendMsgToBgThread(_in_ REQUEST  *p_request)
/*!<
  \Description: Send a request to the background thread, via the thread
  message queue.
  \Parameters:
  \- p_request: Pointer to the request
  \Temporal Properties: Synchronous, Long
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendMsgToBgThread");
    XDEBUG_TRACE3_0("Sending message to background thread");

    MS_PORT_SendMessage(BgThreadMsgQhandle, p_request, sizeof(*p_request));
}


/*---------------------------------------------------------------------------*/
PRVFUNC const char* CdiServerRequestToString(REQUEST_TYPE request)
/*!<
  \Description: returns a string representation of the given request
  \Parameters:
  \- requst : The cdi server request
  \Returns: a string matching the given request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CdiServerRequestToString");

    switch (request)
    {
	case E_REQUEST_TYPE_INVALID:
	    return "E_REQUEST_TYPE_INVALID";
	case E_REQUEST_TYPE_CALL_ME_NOW:
	    return "E_REQUEST_TYPE_CALL_ME_NOW";
	case E_REQUEST_TYPE_PREPARE_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_PREPARE_CHUNK_INPUT";
	case E_REQUEST_TYPE_MMAP_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_MMAP_CHUNK_INPUT";
	case E_REQUEST_TYPE_UNMAP_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_UNMAP_CHUNK_INPUT";
	case E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_TERMINATE_CHUNK_INPUT";
	case E_REQUEST_TYPE_PREPARE_VIDEO_DECODER:
	    return "E_REQUEST_TYPE_PREPARE_VIDEO_DECODER";
	case E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER:
	    return "E_REQUEST_TYPE_TERMINATE_VIDEO_DECODER";
	case E_REQUEST_TYPE_PREPARE_AUDIO_DECODER:
	    return "E_REQUEST_TYPE_PREPARE_AUDIO_DECODER";
	case E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER:
	    return "E_REQUEST_TYPE_TERMINATE_AUDIO_DECODER";
	case E_REQUEST_TYPE_PREPARE_CLOCK_SYNC:
	    return "E_REQUEST_TYPE_PREPARE_CLOCK_SYNC";
	case E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC:
	    return "E_REQUEST_TYPE_TERMINATE_CLOCK_SYNC";
	case E_REQUEST_TYPE_EMPTY_BUFFERS:
	    return "E_REQUEST_TYPE_EMPTY_BUFFERS";
	case E_REQUEST_TYPE_START_VIDEO_ES_FILTER:
	    return "E_REQUEST_TYPE_START_VIDEO_ES_FILTER";
	case E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER:
	    return "E_REQUEST_TYPE_STOP_VIDEO_ES_FILTER";
	case E_REQUEST_TYPE_START_AUDIO_ES_FILTER:
	    return "E_REQUEST_TYPE_START_AUDIO_ES_FILTER";
	case E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER:
	    return "E_REQUEST_TYPE_STOP_AUDIO_ES_FILTER";
	case E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED:
	    return "E_REQUEST_TYPE_SET_VIDEO_DECODER_SPEED";
	case E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE:
	    return "E_REQUEST_TYPE_SET_VIDEO_DECODING_MODE";
	case E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC:
	    return "E_REQUEST_TYPE_VIDEO_DECODER_CONFIGURE_CODEC";
	case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE:
	    return "E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE";
	case E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER:
	    return "E_REQUEST_TYPE_SET_CLOCK_SYNC_PCR_MODE_WITHOUT_RESET_ES_FILTER";
	case E_REQUEST_TYPE_START_DECODERS:
	    return "E_REQUEST_TYPE_START_DECODERS";
	case E_REQUEST_TYPE_STOP_DECODERS:
	    return "E_REQUEST_TYPE_STOP_DECODERS";
	case E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS:
	    return "E_REQUEST_TYPE_GET_VIDEO_DECODER_EVENTS";
	case E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS:
	    return "E_REQUEST_TYPE_GET_AUDIO_DECODER_EVENTS";
	case E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY:
	    return "E_REQUEST_TYPE_VIDEO_DECODER_INJECT_DISCONTINUITY";
	case E_REQUEST_TYPE_INJECT_DISCONTINUITY:
	    return "E_REQUEST_TYPE_INJECT_DISCONTINUITY";
	case E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR:
	    return "E_REQUEST_TYPE_CHUNK_INPUT_CONFIG_TPID_MONITOR";
	case E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_ADD_CHUNK_TO_CHUNK_INPUT";
	case E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT:
	    return "E_REQUEST_TYPE_ADD_CHUNK_LIST_TO_CHUNK_INPUT";
	case E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q:
	    return "E_REQUEST_TYPE_EMPTY_CHUNK_INPUT_Q";
	case E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS:
	    return "E_REQUEST_TYPE_GET_CHUNK_INPUT_EVENTS";
	case E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL:
	    return "E_REQUEST_TYPE_QUERY_RATE_BUFFERS_LEVEL";
	case E_REQUEST_TYPE_GET_PTS:
	    return "E_REQUEST_TYPE_GET_PTS";
	case E_REQUEST_TYPE_PREPARE_OUTPUT:
	    return "E_REQUEST_TYPE_PREPARE_OUTPUT";
	case E_REQUEST_TYPE_PREPARE_TRANSCODING:
	    return "E_REQUEST_TYPE_PREPARE_TRANSCODING";
	case E_REQUEST_TYPE_GET_TRANSCODER_STATUS:
	    return "E_REQUEST_TYPE_GET_TRANSCODER_STATUS";
	case E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK:
	    return "E_REQUEST_TYPE_TRANSCODER_RELEASE_CHUNK";
	case E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS:
	    return "E_REQUEST_TYPE_OUTPUT_SET_THRESHOLD_AND_EVENTS";
	case E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS:
	    return "E_REQUEST_TYPE_GET_DEMUX_OUTPUT_STATUS";
	case E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK:
	    return "E_REQUEST_TYPE_DEMUX_OUTPUT_RELEASE_CHUNK";
	case E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER:
	    return "E_REQUEST_TYPE_DEMUX_OUTPUT_CLEAN_BUFFER";
	case E_REQUEST_TYPE_TERMINATE_OUTPUT:
	    return "E_REQUEST_TYPE_TERMINATE_OUTPUT";
	case E_REQUEST_TYPE_TERMINATE_TRANSCODING:
	    return "E_REQUEST_TYPE_TERMINATE_TRANSCODING";
	case E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS:
	    return "E_REQUEST_TYPE_SUBSCRIBE_VIDEO_DECODER_EVENTS";
	case E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS:
	    return "E_REQUEST_TYPE_SUBSCRIBE_AUDIO_DECODER_EVENTS";
	case E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR:
	    return "E_REQUEST_TYPE_UPDATE_VIDEO_DECODER_MONITOR";
	case E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR:
	    return "E_REQUEST_TYPE_UPDATE_AUDIO_DECODER_MONITOR";
	case E_REQUEST_TYPE_UPDATE_MUXER_MONITOR:
        return "E_REQUEST_TYPE_UPDATE_MUXER_MONITOR";
    case E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER:
        return "E_REQUEST_TYPE_PREPARE_SUBTITLES_DECODER";
    case E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER:
        return "E_REQUEST_TYPE_TERMINATE_SUBTITLES_DECODER";
    case E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD:
        return "E_REQUEST_TYPE_ENABLE_DECODERS_DISCARD";
    case E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD:
        return "E_REQUEST_TYPE_DISABLE_DECODERS_DISCARD";
    case E_REQUEST_TYPE_GPDMA_REGISTER:
        return "E_REQUEST_TYPE_GPDMA_REGISTER";
	case E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER:
		return "E_REQUEST_TYPE_TRANSCODING_DEVICES_REGISTER";
    case E_REQUEST_TYPE_CMD_REGISTER:
        return "E_REQUEST_TYPE_CMD_REGISTER";
    case E_REQUEST_TYPE_PREPARE_GPDMA:
        return "E_REQUEST_TYPE_PREPARE_GPDMA";
    case E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS:
        return "E_REQUEST_TYPE_GPDMA_SUBSCRIBE_EVENTS";
    case E_REQUEST_TYPE_TERMINATE_GPDMA:
        return "E_REQUEST_TYPE_TERMINATE_GPDMA";
    case E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST:
        return "E_REQUEST_TYPE_GPDMA_ADD_CHANNEL_LIST";
    case E_REQUEST_TYPE_GPDMA_GET_EVENTS:
        return "E_REQUEST_TYPE_GPDMA_CHANNEL_LIST_COMPLETE_EVENT";
    case E_REQUEST_TYPE_ALLOCATE_CMD:
        return "E_REQUEST_TYPE_ALLOCATE_CMD";
    case E_REQUEST_TYPE_DEALLOCATE_CMD:
        return "E_REQUEST_TYPE_DEALLOCATE_CMD";
	case E_REQUEST_TYPE_IPTV_INPUT_REGISTER:
        return "E_REQUEST_TYPE_IPTV_INPUT_REGISTER";
	case E_REQUEST_TYPE_PRINT_DEVICE_DEBUG:
	    return "E_REQUEST_TYPE_PRINT_DEVICE_DEBUG";
	case E_REQUEST_TYPE_TERMINATE_SERVER:
	    return "E_REQUEST_TYPE_TERMINATE_SERVER";
#ifdef ENABLE_DYNAMIC
	case E_REQUEST_TYPE_MPM_NOTIFY_OFFSET:
	    return "E_REQUEST_TYPE_MPM_NOTIFY_OFFSET";
	case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE:
	    return "E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_COMPLETE";
	case E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED:
	    return "E_REQUEST_TYPE_MPM_NOTIFY_SUBSTITUTION_ABORTED";
	case E_REQUEST_TYPE_ESP_SELECT_SOURCE:
	    return "E_REQUEST_TYPE_ESP_SELECT_SOURCE";
	case E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL:
	    return "E_REQUEST_TYPE_ESP_SET_PROCESS_UNTIL";
	case E_REQUEST_TYPE_ESP_SET_PROCESS_FROM:
	    return "E_REQUEST_TYPE_ESP_SET_PROCESS_FROM";
	case E_REQUEST_TYPE_ESP_RESET:
	    return "E_REQUEST_TYPE_ESP_RESET";
	case E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM:
	    return "E_REQUEST_TYPE_CLOCKSYNC_SET_ALARM";
	case E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM:
	    return "E_REQUEST_TYPE_CLOCKSYNC_CANCEL_ALARM";
#endif /* ENABLE_DYNAMIC */
	case E_REQUEST_TYPE_SET_WMA_EXTRA_DATA:
	    return "E_REQUEST_TYPE_SET_WMA_EXTRA_DATA";
	case E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED:
	    return "E_REQUEST_TYPE_QUERY_ENDIANES_SUPPORTED";
	case E_REQUEST_TYPE_START_OUTPUT:
		return "E_REQUEST_TYPE_START_OUTPUT";
	case E_REQUEST_TYPE_STOP_OUTPUT:
		return "E_REQUEST_TYPE_STOP_OUTPUT";
	case E_REQUEST_TYPE_FLUSH_OUTPUT:
		return "E_REQUEST_TYPE_FLUSH_OUTPUT";
	case E_REQUEST_TYPE_START_TRANSCODING_DEVICES:
		return "E_REQUEST_TYPE_START_TRANSCODING_DEVICES";
	case E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES:
		return "E_REQUEST_TYPE_STOP_TRANSCODING_DEVICES";
#ifdef ENABLE_TRANSCODING
	case E_REQUEST_TYPE_TRANSCODER_READ_METADATA:
		return "E_REQUEST_TYPE_TRANSCODER_READ_METADATA";
#endif /*ENABLE_TRANSCODING*/
#ifdef MS_ENABLE_USB_CAM_LIVE
    case E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN:
        return "E_REQUEST_TYPE_DVBCI_CONTROLLER_OPEN";
    case E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE:
        return "E_REQUEST_TYPE_DVBCI_CONTROLLER_CLOSE";
    case E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE:
        return "E_REQUEST_TYPE_DVBCI_CONTROLLER_CONFIGURE";
    case  E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD:
        return "E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ADD";
    case E_REQUEST_TYPE_DVBCI_GET_STATUS:
        return "E_REQUEST_TYPE_DVBCI_GET_STATUS";
    case E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT:
        return "E_REQUEST_TYPE_DVBCI_INPUT_CHUNK_ABORT";
    case E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE:
        return "E_REQUEST_TYPE_DVBCI_OUTPUT_CHUNK_LIST_RELEASE";
#endif
	case E_REQUEST_TYPE_LAST:
	    return "E_REQUEST_TYPE_LAST";
    }

    MS_ASSERT_ZERO("-MS_CDI_CONTROL- Invalid REQUEST_TYPE");
    return "Unknown request";
}



#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
PRVFUNC void PrintProcfsDebug(
    _in_ char *p_device_path)
/*!<
  \Description: Print device Procfs debug according to device's path
  \Parameters: void
  \Return: void
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
/* lint does not recognize fopen, fclose and stdio */
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
    XDEBUG_DEFINE_FUNC_INFO("PrintProcfsDebug");

    FILE   *procfs_fd = NULL;
    char    line[MS_MAX_DEBUG_LINE];
    XBOOL   found = XFALSE;

    XDEBUG_TRACE3_0("IN\n");

    procfs_fd = (FILE*)fopen(p_device_path, "r");

    if (procfs_fd == NULL)
    {
	XDEBUG_TRACE1_1("Failed to open file %s", p_device_path);
    }
    else
    {
	while (((char *)fgets(line, MS_MAX_DEBUG_LINE, procfs_fd)) != NULL)
	{
	    XDEBUG_TRACE1_1("-MS_PROCFS- %s", line);
	    found = XTRUE;
	}

	if (found == XFALSE)
	{
	    XDEBUG_TRACE1_1("Failed to read from %s", p_device_path);
	}

	fclose(procfs_fd);
    }
#endif /* EXCLUDE_WELL_KNOWN_LINT */
    return;
}
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


#ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
/*---------------------------------------------------------------------------*/
PRVFUNC void PrintKernelDebug()
/*!<
  \Description: Print kernel debug by forking another process that will
  run dmesg and read its standard output. Debug is printed with xdebug.
  \Parameters: void
  \Return: void
  \Temporal Properties : synchronous, long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrintKernelDebug");
    static char Kernel_Debug_Dump_Buf[Kernel_Debug_Dump_BufSize];
    pid_t child;
    int num_bytes, i, n, next_exit;
    int pipefds[2];
    pipe(pipefds);

    /* Fork new process */
    child = fork();
    if (child == 0)
    {
        /* Redirect standard output */
	close(STDOUT_FILENO);
	dup2(pipefds[1], STDOUT_FILENO);

	/* Redirect standard error */
	close(STDERR_FILENO);
	dup2(pipefds[1], STDERR_FILENO);

	char *args[] = { "/bin/dmesg", NULL };
	execv("/bin/dmesg", args);
	perror("");

    }
    else
    {
	XDEBUG_ERR1_0("!!!!!!!!!!Dumping kernel debug!!!!!!!!!\n");
    	num_bytes = read(pipefds[0], Kernel_Debug_Dump_Buf, Kernel_Debug_Dump_BufSize-1);
	Kernel_Debug_Dump_Buf[num_bytes] = 0;
        Kernel_Debug_Dump_Buf[Kernel_Debug_Dump_BufSize-1]= '\0';
	fcntl(pipefds[0], F_SETFL, O_NONBLOCK); /* unblocks subsequent  reads so it does not wait forever
                                                   if there is no more data to be read */
        next_exit = 0;
        while (num_bytes > 0)
	{
            i = 0; /* counts through all the bytes read into the buffer */
            n = 0; /* start of string to be sent to XDEBUG */
            while ( i < num_bytes )
            {
                if ((Kernel_Debug_Dump_Buf[i] =='\n') || (Kernel_Debug_Dump_Buf[i] == 0))
                {
                    Kernel_Debug_Dump_Buf[i] = 0; /* replace \n with \0 for XDEBUG */
                    XDEBUG_ERR1_1("%s\n", &Kernel_Debug_Dump_Buf[n]);
                    n = i + 1; /* start of next line to be sent to XEBUG */
                }
                i++;
            }
            if ( n == 0) /* line read into the buffer but has no  \n so line is sent to XDEBUG */
            {
                XDEBUG_ERR1_1("%s\n", Kernel_Debug_Dump_Buf);
                n = i;
            }
            if ( next_exit ) /* this is set when we read less than the number of bytes requested */
	    {
                break;
	    }
            if (  n < i )
            {
                memmove(Kernel_Debug_Dump_Buf,&Kernel_Debug_Dump_Buf[n],Kernel_Debug_Dump_BufSize - n);
               	num_bytes = read(pipefds[0], &Kernel_Debug_Dump_Buf[Kernel_Debug_Dump_BufSize - n -1], n);
                if (num_bytes < n) /* read less than the number of bytes requested */
                {
		    Kernel_Debug_Dump_Buf[num_bytes + (Kernel_Debug_Dump_BufSize - n -1)]= 0;
		    next_exit = 1;
                }
                else
		{
                    Kernel_Debug_Dump_Buf[Kernel_Debug_Dump_BufSize-1]= 0;
		}
            }
            else
            {
                n = 0;
               	num_bytes = read(pipefds[0], Kernel_Debug_Dump_Buf, Kernel_Debug_Dump_BufSize-1);
                Kernel_Debug_Dump_Buf[num_bytes] = 0;
		if ( num_bytes < (Kernel_Debug_Dump_BufSize-1)) /* read less than the number of bytes requested */
                {
                    next_exit = 1;
                }
            }
            num_bytes = strlen(Kernel_Debug_Dump_Buf); /* not really needed read seems always to read at least 1 */
	}
    }
    return;
}
#endif /* #ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR */

#if defined(WRITE_CHUNK_INPUT_CHUNKS_TO_DISK) || defined(WRITE_DVBCI_INPUT_CHUNKS_TO_DISK)

int WCTD_get_index_from_fd(int device_fd)
{
    int WCTD_i;
    for(WCTD_i=0; WCTD_i < WCTD_MAP_LEN; WCTD_i++)
    {
        if(WCTD_fd_2_file_map[WCTD_i].dev_fd == device_fd) // chunk input dev fd
	{
	    return WCTD_i;
	}
        if(1 == device_fd) // dvbci device fd
        {
            return 1;
        }
    }
    return -1;
}

#endif /* WRITE_CHUNK_INPUT_CHUNKS_TO_DISK || WRITE_DVBCI_INPUT_CHUNKS_TO_DISK */
