/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Provides asynchrnous work with CDI devices. Handles requests
            sequentially - must work with only one thread.

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 1.1 $
  VSS last change:    $Author: ybarros $    $Date: 2006/06/20 07:18:43 $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef CDISERVER_H
#define CDISERVER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "demuxchunkinput.h" /* for TPID monitor structs */
#ifdef MS_ENABLE_USB_CAM_LIVE
#include "dvbcicontroller.h"
#endif

#if defined(MS_ENABLE_DRM)  || defined(DRM_MS_PLAYREADY)
#include "contiguousmemory.h"
#endif

#ifdef ENABLE_SECONDARY_SCRAMBLING
/* this heaer was added to support the GPDMA filter*/
#include "gpdmachannel.h"
#endif /*ENABLE_SECONDARY_SCRAMBLING*/

/* project include files */
#include "ms_types.h"
#include "ms_cdi_proxy.h"
#include "ms_port.h"

#ifdef ENABLE_DYNAMIC
#include "ms_esp_proxy.h" /* for MS_ESP_PROXY_TRIGGER_DATA */
#endif /* ENABLE_DYNAMIC */
#include "videodecoder.h" /* for VideoDecoderMode*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* types of notifications from the CDI server */
typedef enum _CDISERVER_NFY_TYPE
{
    E_CDISERVER_NFY_TYPE_INVALID,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_PREPARED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_TERMINATED,
    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_PREPARED,
    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_TERMINATED,
    E_CDISERVER_NFY_TYPE_SUBTITLES_DECODER_PREPARED,
    E_CDISERVER_NFY_TYPE_SUBTITLES_DECODER_TERMINATED,
    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PREPARED,
    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_TERMINATED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODING_MODE_SET,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_CODEC_CONFIGURED,
    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET,
    E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET_WITHOUT_RESET_ES_FILTER,
    E_CDISERVER_NFY_TYPE_DECODERS_STARTED,
    E_CDISERVER_NFY_TYPE_DECODERS_STOPPED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TPMONITOR_CONFIGURED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_SPEED_SET,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT,
    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_DISCONT_INJECTED,
    E_CDISERVER_NFY_TYPE_DISCONT_INJECTED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT,
    E_CDISERVER_NFY_TYPE_CHUNK_ADDED_TO_CHUNK_INPUT,
    E_CDISERVER_NFY_TYPE_CHUNK_LIST_ADDED_TO_CHUNK_INPUT,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_QUEUE_EMPTIED,
    E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TPID_DATA_RETRIEVED,
    E_CDISERVER_NFY_TYPE_BUFFERS_EMPTIED,
    E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STARTED,
    E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STOPPED,
    E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STARTED,
    E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STOPPED,
    E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_ENABLED,
    E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_DISABLED,
    E_CDISERVER_NFY_TYPE_RATE_BUFFER_QUERIED,
    E_CDISERVER_NFY_TYPE_PTS_RETRIEVED,
    E_CDISERVER_NFY_TYPE_OUTPUT_READY,
	E_CDISERVER_NFY_TYPE_TRANSCODING_READY,
    E_CDISERVER_NFY_TYPE_OUTPUT_STARTED,
    E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED,
    E_CDISERVER_NFY_TYPE_OUTPUT_FLUSHED,
    E_CDISERVER_NFY_TYPE_TRANSCODING_STARTED,
    E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET,

    E_CDISERVER_NFY_TYPE_TRANSCODER_STATUS,
    E_CDISERVER_NFY_TYPE_TRANSCODER_CHUNK_RELEASED,
	E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STARTED,
	E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_STOPPED,

    E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS,
    E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED,
    E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_BUFFER_CLEANED,
    E_CDISERVER_NFY_TYPE_OUTPUT_TERMINATED,
    E_CDISERVER_NFY_TYPE_TRANSCODING_TERMINATED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT_SUBSCRIBED,
    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT_SUBSCRIBED,
    E_CDISERVER_NFY_TYPE_VIDEO_DECODER_MONITOR_UPDATED,
    E_CDISERVER_NFY_TYPE_AUDIO_DECODER_MONITOR_UPDATED,
    E_CDISERVER_NFY_TYPE_MUXER_MONITOR_UPDATED,
#ifdef ENABLE_TRANSCODING
    E_CDISERVER_NFY_TYPE_TRANSCODER_METADATA_READ,
#endif
#ifdef ENABLE_DYNAMIC
    E_CDISERVER_NFY_TYPE_MPM_OFFSET_NOTIFIED,
    E_CDISERVER_NFY_TYPE_ESP_SOURCE_SELECTED,
    E_CDISERVER_NFY_TYPE_ESP_PROCESS_UNTIL_SET,
    E_CDISERVER_NFY_TYPE_ESP_PROCESS_FROM_SET,
    E_CDISERVER_NFY_TYPE_ESP_RESET,
    E_CDISERVER_NFY_TYPE_CLOCKSYNC_SET_ALARM,
    E_CDISERVER_NFY_TYPE_CLOCKSYNC_CANCEL_ALARM,
    E_CDISERVER_NFY_TYPE_MPM_SUBST_COMPLETE_NOTIFIED,
    E_CDISERVER_NFY_TYPE_MPM_SUBST_ABORT_NOTIFIED,
#endif /* ENABLE_DYNAMIC */

    E_CDISERVER_NFY_TYPE_GPDMA_EVENT_SUBSCRIBED,
    E_CDISERVER_NFY_TYPE_GPDMA_TERMINATED,
    E_CDISERVER_NFY_TYPE_GPDMA_EVENTS,
    E_CDISERVER_NFY_TYPE_GPDMA_LIST_STARTED,
    E_CDISERVER_NFY_TYPE_GPDMA_PREPARED,
    E_CDISERVER_NFY_TYPE_CMD_ALLOCATED,
    E_CDISERVER_NFY_TYPE_CMD_DEALLOCATED,
    E_CDISERVER_NFY_TYPE_GPDMA_REGISTER,
    E_CDISERVER_NFY_TYPE_TRANSCODING_DEVICES_REGISTER,
    E_CDISERVER_NFY_TYPE_CMD_REGISTER,
    E_CDISERVER_NFY_TYPE_IPTV_INPUT_REGISTER,
    E_CDISERVER_NFY_TYPE_QUERY_ENDIANES_SUPPORTED,

#ifdef MS_ENABLE_USB_CAM_LIVE
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OPENED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_CONFIGURED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_TERMINATED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_EVENTS_STATUS,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_CHUNK_ADDED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_COMPLETED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_ABORT_RESP,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_READY,
   E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED,
#endif
   E_CDISERVER_NFY_TYPE_LAST
}
CDISERVER_NFY_TYPE;

#ifdef MS_ENABLE_USB_CAM_LIVE
typedef struct CDISERVER_DVBCI_CONTROLLER_OPEN_DATA_
{
    int      fd;
    XBOOL    is_usb_support;
    uint8_t  no_of_slots;
    uint8_t  no_of_source;
    uint32_t commands;
    uint32_t num_max_input_chunk_queue_entries;
    uint32_t chunk_start_alignment;
} CDISERVER_DVBCI_CONTROLLER_OPEN_DATA;

typedef struct CDISERVER_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED_DATA_
{
    int                  fd;
    DVBCIChunkListReady* chunk_list;
} CDISERVER_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED_DATA;

typedef struct CDISERVER_DVBCI_CONTROLLER_OUTPUT_CHUNK_STATUS_
{
    int                  fd;
    DVBCIChunkListReady chunk_list;
} CDISERVER_DVBCI_CONTROLLER_OUTPUT_CHUNK_STATUS;

typedef struct CDISERVER_DVBCI_CONTROLLER_INPUT_ABORT_STATUS_
{
    int fd;
} CDISERVER_DVBCI_CONTROLLER_INPUT_ABORT_STATUS;

typedef struct CDISERVER_DVBCI_CONTROLLER_INPUT_CHUNK_COMPLETED_STATUS_
{
    int       fd; /* file descriptor of the output device */
    uint32_t  no_of_bytes_processed;
} CDISERVER_DVBCI_CONTROLLER_INPUT_CHUNK_COMPLETED_STATUS;

typedef struct CDISERVER_DVBCI_CONTROLLER_EVENT_STATUS_{
    CDISERVER_NFY_TYPE type; /* type of notification */

    union
    {
        CDISERVER_DVBCI_CONTROLLER_INPUT_CHUNK_COMPLETED_STATUS input_chunk_completed_status;
        CDISERVER_DVBCI_CONTROLLER_INPUT_ABORT_STATUS         input_abort_status;
        CDISERVER_DVBCI_CONTROLLER_OUTPUT_CHUNK_STATUS        output_chunk_status;
    }dvbci_data;
    
} CDISERVER_DVBCI_CONTROLLER_EVENTS_STATUS;

#endif

typedef struct _CDISERVER_CHUNK_INPUT_PREPARED_DATA
{
    int       fd;                    /* file descriptor of the input device. */
    uint32_t  max_q_size;            /* Max queue size of the chunk
					input from get caps of the
					chunk input */
    uint32_t  req_align;             /* required alignment of the chunk
					input returned from get caps of
					the chunk input */
    uint32_t  req_reserved_chunk_size;/*in case we need to use seperate buffer as the
				        chunk is not aligned. the size of the buffer
				        for each chunks depends on the alignement.*/
    uint32_t  max_reverse_injection; /* max size of data injection
                                        (bytes) between a reverse
                                        discontinuity command and
                                        end of data injection. 0
                                        if reverse discontinuity
                                        is not supported */
    uint32_t max_pids_to_monitor; /* maximum PIDs that can be monitored
				     (for PTSs). */
    XBOOL    is_tpid_monitor_supported; /* true if tpid monitoring is enabled by the drivers.
					   if false, max_pids_to_monitor=0 */
    XBOOL    is_get_device_instance_supported;
}
CDISERVER_CHUNK_INPUT_PREPARED_DATA;

typedef struct _CDISERVER_CHUNK_INPUT_MMAPED_DATA
{
    char     *mmaped_buffer_address; /* Address of the memory mapped buffer -
					relevant only if mmap was requested */
    DeviceInstance device_instance;
}
CDISERVER_CHUNK_INPUT_MMAPED_DATA;

typedef struct _CDISERVER_VIDEO_DECODER_PREPARED_DATA
{
    int  fd; /* file descriptor of the video decoder */
    SMOOTH_REVERSE_OVERLAP  smooth_reverse_overlap; /* required overlap
						       for smooth rewind */
    uint32_t                video_decoding_modes; /* supported video
						     decoding modes */
    XBOOL                   is_video_decoder_support_pts;
    XBOOL                   is_video_decoder_support_enhanced_modes;
}
CDISERVER_VIDEO_DECODER_PREPARED_DATA;

typedef struct _CDISERVER_AUDIO_DECODER_PREPARED_DATA
{
    int  fd; /* file descriptor of the audio decoder */
}
CDISERVER_AUDIO_DECODER_PREPARED_DATA;

typedef struct _CDISERVER_SUBTITLES_DECODER_PREPARED_DATA
{
    int  fd; /* file descriptor of the subtitles decoder */
}
CDISERVER_SUBTITLES_DECODER_PREPARED_DATA;

typedef struct _CDISERVER_CLOCK_SYNC_PREPARED_DATA
{
    int  fd; /* file descriptor of the clock sync */

    uint32_t   features;

    uint32_t   pcr_modes;

    uint32_t   max_jitter_tolerance;
}
CDISERVER_CLOCK_SYNC_PREPARED_DATA;

/* struct that holds video decoder configuration.
   currently, this struct contains only frame rate, but it can be expanded later */
typedef struct _CDISERVER_VIDEO_DECODER_CODEC_CONFIGURE
{
    uint32_t     frame_rate;
}
CDISERVER_VIDEO_DECODER_CODEC_CONFIGURE;

typedef struct _CDISERVER_DECODER_EVENTS_DATA
{
    int    events;
}CDISERVER_DECODER_EVENTS_DATA;

#ifndef CDI_ISSUE_10_SUPPORT /* old CDI - define missing struct here. will not use it. */

/* KTAL @tbd not sure why we need to define it here. We could just remove the use
   of it by using ifndef CDI_ISSUE_10_SUPPORT */

#define DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR            (0x00000001U)
#define DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR    (0x00000002U)
#define DEMUX_CHUNKINPUT_FEATURE_TPID_MONITORING              (0x00000002U)
#define DEMUX_CHUNKINPUT_TPIDMONITOR_CONFIGURE                (int)(0)
#define DEMUX_CHUNKINPUT_TPIDMONITOR_READ                     (int)(0)
#define DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED             (0x00000100U)
#define DEMUX_EVENT_TPIDMONITOR_OVERFLOW                      (0x00000200U)


/* DemuxTPIDMonitorConfigure structure */
typedef struct DemuxTPIDMonitorConfigure_cdi
{
    uint8_t   tpidMonitorEvents;
    uint8_t   dataBlockThreshold;
    uint8_t   numTpids;
    uint32_t  *tpids;
} DemuxTPIDMonitorConfigure;

/* DemuxTPIDMonitorDataBlock structure */
typedef struct DemuxTPIDMonitorDataBlock_cdi
{
    uint32_t  eventDescriptor;
    uint32_t  tpid;
    uint32_t  chunkListID;
    uint32_t  data[2];
} DemuxTPIDMonitorDataBlock;

/* DemuxTPIDMonitorRead structure */
typedef struct DemuxTPIDMonitorRead_cdi
{
    uint32_t                   numDataBlocksToRead;
    DemuxTPIDMonitorDataBlock  *dataBlocks;
    uint32_t                   numDataBlocksReturned;
} DemuxTPIDMonitorRead;

#endif /* CDI_ISSUE_10_SUPPORT */


#define CDISERVER_MAX_TPID_DATA_BLOCKS 32

typedef struct _CDISERVER_TPID_DATA
{
    uint32_t                  num_blocks_read;
    DemuxTPIDMonitorDataBlock data_blocks_array[CDISERVER_MAX_TPID_DATA_BLOCKS];
} CDISERVER_TPID_DATA;

typedef struct _CDISERVER_CHUNK_INPUT_EVENTS_DATA
{
    int      events;  /* events that occured on the chunk input */
    uint32_t chunk_id; /* id of the last completed chunk by the chunk input */
    CDISERVER_TPID_DATA         tpid_data; /* TPID monitoring data from chunk input */
} CDISERVER_CHUNK_INPUT_EVENTS_DATA;

typedef struct _CDISERVER_EMPTY_CHUNK_INPUT_Q_DATA
{
    int        flush_res; /* 0 = already empty, -1 = chunk is being processed */
    uint32_t   chunk_id; /* id of the last completed chunk by the chunk input */
} CDISERVER_EMPTY_CHUNK_INPUT_Q_DATA;

#ifndef CDI_ISSUE_10_SUPPORT /* old CDI - define missing struct here. will not use it. */

#define DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR            (0x00000001U)
#define DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR    (0x00000002U)
#define DEMUX_CHUNKINPUT_FEATURE_TPID_MONITORING              (0x00000002U)
#define DEMUX_CHUNKINPUT_TPIDMONITOR_CONFIGURE                (int)(0)
#define DEMUX_CHUNKINPUT_TPIDMONITOR_READ                     (int)(0)
#define DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED             (0x00000100U)
#define DEMUX_EVENT_TPIDMONITOR_OVERFLOW                      (0x00000200U)


/* DemuxTPIDMonitorConfigure structure */
typedef struct DemuxTPIDMonitorConfigure_cdi
{
    uint8_t   tpidMonitorEvents;
    uint8_t   dataBlockThreshold;
    uint8_t   numTpids;
    uint32_t  *tpids;
} DemuxTPIDMonitorConfigure;

/* DemuxTPIDMonitorDataBlock structure */
typedef struct DemuxTPIDMonitorDataBlock_cdi
{
    uint32_t  eventDescriptor;
    uint32_t  tpid;
    uint32_t  chunkListID;
    uint32_t  data[2];
} DemuxTPIDMonitorDataBlock;

/* DemuxTPIDMonitorRead structure */
typedef struct DemuxTPIDMonitorRead_cdi
{
    uint32_t                   numDataBlocksToRead;
    DemuxTPIDMonitorDataBlock  *dataBlocks;
    uint32_t                   numDataBlocksReturned;
} DemuxTPIDMonitorRead;

#endif /* CDI_ISSUE_10_SUPPORT */

typedef struct _CDISERVER_GET_CHUNK_INPUT_TPMONITOR_DATA
{
    uint32_t                  num_blocks_read;
    DemuxTPIDMonitorDataBlock data_blocks_array[4];
}
CDISERVER_GET_CHUNK_INPUT_TPMONITOR_DATA;


typedef struct _CDISERVER_RATE_BUFFERS_LEVEL_DATA
{
    XLONG  video_num_bytes; /* number of bytes in the video rate buffer */
    XLONG  video_capacity; /* capacity of the video rate buffer */
    XLONG  audio_num_bytes; /* number of bytes in the audio rate buffer */
    XLONG  audio_capacity; /* capacity of the audio rate buffer */
}CDISERVER_RATE_BUFFERS_LEVEL_DATA;

typedef struct _CDISERVER_PTS_RETRIEVED_DATA
{
    uint32_t high;
    uint32_t low;
} CDISERVER_PTS_RETRIEVED_DATA;

typedef struct _CDISERVER_OUTPUT_READY_DATA
{
    int            output_fd; /* file descriptor of the output device */
    void           *output_mmaped_buffer; /* Address of the mmaped output
					 buffer - relevant only if mmap
					 requested */
    int            mux_fd; /* file descriptor of the mux or remux device */
    DeviceInstance device_instance; /* The mux/remux device instance */
}
CDISERVER_OUTPUT_READY_DATA;

typedef struct _CDISERVER_TRANSCODING_READY_DATA
{
    int audio_encoder_fd; /* file descriptor of the audio encoder */
    int video_encoder_fd; /* file descriptor of the video encoder */
}
CDISERVER_TRANSCODING_READY_DATA;

typedef struct _CDISERVER_DEMUX_OUTPUT_STATUS_DATA
{
    int    events; /* events that occured on the demux output device */
#ifdef ENABLE_LP64_SUPPORT
    off_t offset; /* offset within the buffer of the next chunk */
    size_t length; /* the length of the next contiguous chunk */
    size_t length_aux; /* the length of another contiguous chunk starting at
			  offset 0 */
#else
    XULONG offset; /* offset within the buffer of the next chunk */
    XULONG length; /* the length of the next contiguous chunk */
    XULONG length_aux; /* the length of another contiguous chunk starting at
			  offset 0 */
#endif
} CDISERVER_DEMUX_OUTPUT_STATUS_DATA;


typedef struct _CDISERVER_TRANSCODER_METADATA
{
	int read_blocks; /*blocks actually read from TOB metadata monitor*/
	XI64 rx_PTS;     /*decoded PTS*/
	XI64 tx_PTS;     /*newly encoded PTS*/
	XI64 offset;	 /*byte offset in TOB at which the metadata event occured*/
	int RAI_flag;
    XBOOL is_pts_same;
} CDISERVER_TRANSCODER_METADATA;


typedef struct _CDISERVER_TRANSCODER_STATUS_DATA
{
    int    events; /* events that occured on the demux output device */
    XULONG offset; /* offset within the buffer of the next chunk */
    XULONG length; /* the length of the next contiguous chunk */
    XULONG length_aux; /* the length of another contiguous chunk starting at
			  offset 0 */
	CDISERVER_TRANSCODER_METADATA tx_metadata;
} CDISERVER_TRANSCODER_STATUS_DATA;


typedef struct _CDISERVER_DEMUX_OUTPUT_CHUNK_RELEASED_DATA{
    int    events; /* events that occured on the demux output device */
 #ifdef ENABLE_LP64_SUPPORT
    off_t offset; /* offset within the buffer of the next chunk */
    size_t length; /* the length of the chunk released */
    size_t length_aux; /* the length of another chunk released starting at
			  offset 0 */
 #else
    XULONG offset; /* offset within the buffer of the next chunk */
    XULONG length; /* the length of the chunk released */
    XULONG length_aux; /* the length of another chunk released starting at
			  offset 0 */
#endif
} CDISERVER_DEMUX_OUTPUT_CHUNK_RELEASED_DATA;

typedef struct _CDISERVER_TRANSCODER_CHUNK_RELEASED_DATA{
    int    events; /* events that occured on the demux output device */
    XULONG offset; /* offset within the buffer of the next chunk */
    XULONG length; /* the length of the chunk released */
    XULONG length_aux; /* the length of another chunk released starting at
			  offset 0 */
} CDISERVER_TRANSCODER_CHUNK_RELEASED_DATA;

typedef struct _CDISERVER_CLOCKSYNC_SET_ALARM_DATA
{
    XULONG alarm_handle;
} CDISERVER_CLOCKSYNC_SET_ALARM_DATA;


typedef struct _CDISERVER_GPDMA_PREPARED_DATA{
    int gpdma_fd;  /* file descriptor for the gpdma device */
    uint8_t gpdma_num_block_list_max;
    uint8_t gpdma_num_block_in_block_list_max;
    uint32_t gpdma_required_alignment;
    uint32_t gpdma_step_size;
    size_t  gpdma_block_length_max;
    size_t  gpdma_block_length_min;
    size_t  gpdma_block_length_step;
}CDISERVER_GPDMA_PREPARED_DATA;


typedef struct _CDISERVER_GPDMA_EVENTS{
    int events;
}CDISERVER_GPDMA_EVENTS;

typedef struct _CDISERVER_ALLOCATE_CMD_DATA
{
    void           *base;
    int            cmd_fd;
    uint32_t       alignment;
    const char     *cmd_dev_name;
    uint32_t       buffer_lenght;
    uint32_t       dev_name_length;
    DeviceInstance device_instance;
    uint32_t       memory_type;
}CDISERVER_ALLOCATE_CMD_DATA;

typedef struct _CDI_SERVER_QUERY_ENDIANES_SUPPORTED_DATA
{
    uint32_t endianes_supported;
}CDISERVER_QUERY_ENDIANES_SUPPORTED_DATA;

typedef struct _CDISERVER_NFY_DATA
{
    CDISERVER_NFY_TYPE type; /* type of notification */
    void               *p_user_data; /* user data passed with the initial
					request to the CDI server */
    MS_STATUS          ms_status; /* result of the request */
    union
    {
		CDISERVER_CHUNK_INPUT_PREPARED_DATA        chunk_input_prepared_data;
		CDISERVER_CHUNK_INPUT_MMAPED_DATA          chunk_input_mmaped_data;
		CDISERVER_VIDEO_DECODER_PREPARED_DATA      video_decoder_prepared_data;
		CDISERVER_AUDIO_DECODER_PREPARED_DATA      audio_decoder_prepared_data;
		CDISERVER_SUBTITLES_DECODER_PREPARED_DATA  subtitles_decoder_prepared_data;
		CDISERVER_CLOCK_SYNC_PREPARED_DATA         clock_sync_prepared_data;
		CDISERVER_DECODER_EVENTS_DATA              decoder_events_data;
		CDISERVER_CHUNK_INPUT_EVENTS_DATA          chunk_input_events_data;
		CDISERVER_EMPTY_CHUNK_INPUT_Q_DATA         empty_chunk_input_q_data;
		CDISERVER_GET_CHUNK_INPUT_TPMONITOR_DATA   get_chunk_input_tpid_data;
		CDISERVER_RATE_BUFFERS_LEVEL_DATA          rate_buffers_level_data;
		CDISERVER_PTS_RETRIEVED_DATA               pts_data;
		CDISERVER_OUTPUT_READY_DATA                output_ready_data;
		CDISERVER_TRANSCODING_READY_DATA           transcoding_ready_data;
		CDISERVER_DEMUX_OUTPUT_STATUS_DATA         demux_output_status_data;
		CDISERVER_TRANSCODER_STATUS_DATA           transcoder_status_data;
		CDISERVER_TRANSCODER_METADATA              transcoder_metadata;
		CDISERVER_DEMUX_OUTPUT_CHUNK_RELEASED_DATA demux_output_chunk_released_data;
		CDISERVER_TRANSCODER_CHUNK_RELEASED_DATA   transcoder_chunk_released_data;
		CDISERVER_GPDMA_PREPARED_DATA              gpdma_prepared_data;
		CDISERVER_GPDMA_EVENTS                     gpdma_events;
		CDISERVER_ALLOCATE_CMD_DATA                cmd_prepared_data;
		CDISERVER_CLOCKSYNC_SET_ALARM_DATA         clocksync_set_alarm_data;
		CDISERVER_QUERY_ENDIANES_SUPPORTED_DATA    query_endianes_supported_data;
#ifdef MS_ENABLE_USB_CAM_LIVE
        CDISERVER_DVBCI_CONTROLLER_OPEN_DATA       dvbci_open_data;
        CDISERVER_DVBCI_CONTROLLER_EVENTS_STATUS   dvbci_event_status;
#endif

    } data;
}
CDISERVER_NFY_DATA;


typedef void (*CDI_SERVER_NFY_FUNC)(CDISERVER_NFY_DATA *p_data);

/*
   Function which is used when the client wants to work on the CDI server
   thread context
*/
typedef void (*CDI_SERVER_CALL_ME_NOW_FUNC)(void *p_user_data);

/* type of discontinuity that can be injected using InjectDiscontinuity */
typedef enum _CDISERVER_DISCONT_TYPE
{
    E_CDISERVER_DISCONT_TYPE_INVALID,
    E_CDISERVER_DISCONT_TYPE_STREAM,
    E_CDISERVER_DISCONT_TYPE_REVERSE,
    E_CDISERVER_DISCONT_TYPE_SPLICE,
    E_CDISERVER_DISCONT_TYPE_LAST
} CDISERVER_DISCONT_TYPE;

typedef enum _PTS_SOURCE
{
    E_CDISERVER_PTS_SOURCE_INVALID = 0,
    E_CDISERVER_PTS_SOURCE_VIDEO_DECODER,
    E_CDISERVER_PTS_SOURCE_CLOCK_SYNC,
    E_CDISERVER_PTS_SOURCE_AUDIO_DECODER, /* not supported yet by CDI */
    E_CDISERVER_PTS_SOURCE_LAST
}PTS_SOURCE;

typedef struct _CDISERVER_DECODING_MODE
{
    VideoDecoderMode video_decoder_mode;
    XBOOL is_video_decoder_support_enhanced_modes;
}CDISERVER_DECODING_MODE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS CDISERVER_Init(void);
/*!<
  \Description: Initializes the CDI Server.
  \Temporal Properties : synchronous, long
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareChunkInput(
    _in_  const char                    *chunk_input_dev_name,
    _in_  int                           buffer_size,
    _in_  int                           packet_size,
    _in_  uint32_t                      max_queue_size_supported,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data);
/*!<
  \Description: Opens and configures the chunk input.
  \Parameters:
  \- chunk_input_dev_name - pointer to static variable holding, name of the demux
                      chunk input device.
  \- buffer_size - the size of the demux chunk input buffer that should
                   be allocated by the drivers.
  \- packet_size - the size of the packet to be used to allocate reserved buffer
                   at the end of the chunk_input_buffer
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_MmapChunkInput(
    _in_  int                    chunk_input_dev_fd,
    _in_  int                    buffer_size,
    _in_  XBOOL                  get_device_instance,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: mmap the chunk input and register to event.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- buffer_size - the size of the demux chunk input buffer that should
                   be mmap by the drivers.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/


/*===========================================================================*/
PUBFUNC void CDISERVER_UnmapChunkInput(
    _in_  int                    chunk_input_dev_fd,
    _in_  void                	*mmaped_buffer_address,
    _in_  int                    buffer_size,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: unmap the chunk input.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- mmaped_buffer_address - address of the memory mapped demux chunk
                             input buffer. The memory will be unmmaped.
  \- buffer_size - size of the memory mapped demux input buffer.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/


/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateChunkInput(
    _in_  int                    chunk_input_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Terminates the chunk input.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareVideoDecoder(
    _in_  XCONNECTION                connection_handle,
    _in_  const char                *video_decoder_dev_name,
    _in_  ITEM_VIDEO_ENCODING_TYPE   encoding_type,
    _in_  XBOOL                      is_cdi_issue8_supported,
    _in_  CDI_SERVER_NFY_FUNC        p_func,
    _in_  void                      *p_user_data);
/*!<
  \Description: Prepare the video decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_dev_name - pointer to static variable holding,
                              name of the video decoder device.
  \- encoding_type: get video decoder caps for this encoding type (MPEG2/MPEG4)
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateVideoDecoder(
    _in_  XCONNECTION            connection_handle,
    _in_  XBOOL                  stop_video_decoder,
    _in_  int                    video_decoder_fd,
    _in_  XBOOL                  is_video_decoder_support_enhanced_modes,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Terminates the video decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- stop_video_decoder - whether to stop the video decoder.
  \- video_decoder_fd - file descriptor of the video decoder.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareAudioDecoder(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *audio_decoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data);
/*!<
  \Description: Prepare the audio decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- audio_decoder_dev_name - pointer to static variable holding,
                              name of the audio decoder device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateAudioDecoder(
    _in_  XCONNECTION            connection_handle,
    _in_  XBOOL                  stop_audio_decoder,
    _in_  int                    audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Terminates the audio decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- stop_audio_decoder - whether to stop the audio decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareSubtitlesDecoder(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *subtitles_decoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data);
/*!<
  \Description: Prepare the subtitles decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- subtitles_decoder_dev_name - pointer to static variable holding,
                              name of the subtitles decoder device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateSubtitlesDecoder(
    _in_  XCONNECTION            connection_handle,
    _in_  XBOOL                  stop_subtitles_decoder,
    _in_  int                    subtitles_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Terminates the subtitles decoder.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- stop_audio_decoder - whether to stop the subtitles decoder.
  \- audio_decoder_fd - file descriptor of the subtitles decoder.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareClockSync(
    _in_  XCONNECTION                   connection_handle,
    _in_  const char                    *clock_sync_dev_name,
    _in_  CDI_SERVER_NFY_FUNC           p_func,
    _in_  void                          *p_user_data);
/*!<
  \Description: Opens the clock sync device.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- clock_sync_dev_name - pointer to static variable holding,
                           name of the clock sync device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateClockSync(
    _in_  XCONNECTION            connection_handle,
    _in_  int                    clock_sync_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Terminates the clock sync.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- audio_decoder_fd - file descriptor of the clock sync.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_ConfigChunkInputTpidMonitor(
    _in_  int  	  		 chunk_input_fd,
    _in_  uint32_t               pid,
    _in_  CDI_SERVER_NFY_FUNC 	 p_func,
    _in_  void                	*p_user_data);
/*!<
  \Description: Adds the specified chunk to the chunk input queue.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- pid: pid to monitor for PTSs
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \Returns:
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_AddChunkToChunkInput(
    _in_ int  	  		 chunk_input_fd,
    _in_ void 	  		*p_address,
    _in_ unsigned int  	  	 num_bytes,
    _in_ uint32_t             	 chunk_id,
    _in_ XBOOL                   is_cdi_issue8_supported,
    _in_  CDI_SERVER_NFY_FUNC 	 p_func,
    _in_  void                	*p_user_data);
/*!<
  \Description: Adds the specified chunk to the chunk input queue.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- p_address : address of the beginning of the chunk.
  \- num_bytes : size of chunk in bytes.
  \- chunk_id : identifier of the chunk supplied by the caller.
  \- is_cdi_issue8_supported: if CHUNK_LIST_EX is supported, if not
     the old API for CHUNK_LIST will be used.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \Returns:
  \*===========================================================================*/

PUBFUNC void CDISERVER_AddChunkListToChunkInput(
    _in_ int  	  		 chunk_input_fd,
    _in_ uint32_t  		 chunklist_id,
    _in_ uint32_t  	  	 num_chunks,
    _in_ DemuxChunkDescriptorEx* chunks,
    _in_ CDI_SERVER_NFY_FUNC 	 p_func,
    _in_ void                	*p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_EmptyChunkInputQueue(
    _in_ XCONNECTION          connection_handle,
    _in_ int  	              chunk_input_fd,
    _in_ int                  video_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC p_func,
    _in_  void                *p_user_data);
/*!<
  \Description: Empties the chunk input queue.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- video_decoder_fd - video decoder file descriptor, to flush
                        its rate buffer if necessary (otherwise supply -1).
                        Goal is to avoid deadlock if buffer is full and a chunk's
			DMA is waiting to finish
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \- video_decode_fd - fd of video decoder, to empty rate buffer first.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_GetChunkInputEvents(
    _in_  int		      chunk_input_fd,
    _in_  CDI_SERVER_NFY_FUNC p_func,
    _in_  void                *p_user_data);
/*!<
  \Description: Get the events that occured on the demux chunk input and
  preforms additional queries if needed before returning the caller via
  the callback function.
  \Parameters:
  \- chunk_input_fd - file descriptor of the demux chunk input device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_EmptyBuffers(
    _in_  XCONNECTION           connection_handle,
    _in_  XBOOL                 empty_video_rate_buffer,
    _in_  XBOOL                 stop_video_decoder,
    _in_  int                   video_decoder_fd,
    _in_  XBOOL                 empty_audio_rate_buffer,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  int                   audio_decoder_fd,
    _in_  XBOOL               	empty_subtitles_rate_buffer,
    _in_  XBOOL               	stop_subtitles_decoder,
    _in_  int                 	subtitles_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Empties the decoders' rate buffers. If needed only the video
                or only the audio decoder rate buffer can be emptied. Also if
		needed the decoder can be stopped before emptying the buffer.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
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
                        ignored if empty_audio_rate_buffer is false.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_StartVideoESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Starts the video ES filter
  \Parameters:
  \- connection : ID of the connection
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_StopVideoESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Stops the video ES filter
  \Parameters:
  \- connection : ID of the connection
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_StartAudioESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Starts the audio ES filter
  \Parameters:
  \- connection : ID of the connection
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_StopAudioESFilter(
    _in_  XCONNECTION           connection,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Stops the audio ES filter
  \Parameters:
  \- connection : ID of the connection
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_EnableDecodersDiscard(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   audio_fd,
    _in_  int                   subtitles_fd,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Mutes the audio output
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- audio_fd : fd of the audio decoder
  \- subtitles_fd : fd of the subtitles decoder
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_DisableDecodersDiscard(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   audio_fd,
    _in_  int                   subtitles_fd,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Unmutes the audio output
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- audio_fd : fd of the audio decoder
  \- subtitles_fd : fd of the subtitles decoder
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_SetSpeed(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  int                   speed,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Sets the video decoder speed.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd - file descriptor of the video decoder.
  \- speed - the speed to set. 1000 is normal playback speed.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_SetVideoDecodingMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   video_decoder_fd,
    _in_  const CDISERVER_DECODING_MODE      *p_decoding_mode,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Set the video decoder decoding mode
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd - file descriptor of the video decoder.
  \- p_decoder_mode - A pointer to struct as defined by cdi_server.h. The decoding
                     mode must be supported according the capabilities returned
		     when the playback devices were opened.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/

PUBFUNC void CDISERVER_VideoDecoderConfigureCodec(
    _in_  XCONNECTION                                 connection_handle,
    _in_  int                                         video_decoder_fd,
    _in_  MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE *codec_configure,
    _in_  CDI_SERVER_NFY_FUNC                         p_func,
    _in_  void                                       *p_user_data);
/*!<
  \Description: Set the video decoder frame rate
  \Parameters:
  \- connection_handle - connection number (may be used to indetify the device)
  \- video_decoder_fd - file descriptor of the video decoder.
  \- codec_configure - struct that includes frame rate to configure the video decoder
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

PUBFUNC void CDISERVER_ClockSyncConfigurePcrMode(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_  STREAMING_MODE        streaming_mode,
    _in_  STREAMING_TYPE        streaming_type,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Set the clock-sync's PCR mode and the jitter-tolerance value.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- clock_sync_fd - file descriptor of the clock sync.
  \- pcr_mode - Bitfield where one CLOCK_SYNC_PCRMODE_* bit is set. The pcr
                     mode must be supported according the capabilities returned
		     when the clock sync device was opened.
  \- jitter_tolerance - Teh jitter tolerance value in milliseconds.
                     if pcr_mode is CLOCK_SYNC_PCRMODE_HIGH_JITTER, this value shall be
		     greater than zero and less than or equal to jitterToleranceMax value
		     reported in the device capabilites when clokc sync was opened.
		     This value shall be zero if the pcr_mode is not CLOCK_SYNC_PCRMODE_HIGH_JITTER.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncConfigurePcrModeWithoutResetESFilter(
    _in_  XCONNECTION           connection_handle,
    _in_  int                   clock_sync_fd,
    _in_  uint32_t              pcr_mode,
    _in_  uint32_t              jitter_tolerance,
    _in_  STREAMING_MODE        streaming_mode,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*===========================================================================*/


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
    _in_  void                  *p_user_data);
/*!<
  \Description: Starts the one or both decoders
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- start_video_decoder : if true, the video decoder needs to be started.
  \- video_decoder_fd - file descriptor of the video decoder. This value is
                        ignored if start_video_decoder is false.
  \- start_audio_decoder : if true, the audio decoder needs to be started.
  \- audio_decoder_fd - file descriptor of the audio decoder. This value is
                        ignored if start_audio_decoder is false.
  \- start_subtitles_decoder : if true, the subtitles decoder needs to be started.
  \- subtitles_decoder_fd - file descriptor of the subtitles decoder. This value is
                        ignored if start_subtitles_decoder is false.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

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
    _in_  void                  *p_user_data);
/*!<
  \Description: Stops one or both decoders
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- stop_video_decoder : if true, the video decoder needs to be stopped.
  \- video_decoder_fd : file descriptor of the video decoder. This value is
                        ignored if stop_video_decoder is false.
  \- ignore_error_video : ignore error if stopping failed. Used when stopping
                          decoder after a step without a FRAME DECODED msg.
  \- stop_audio_decoder : if true, the audio decoder needs to be stopped.
  \- audio_decoder_fd : file descriptor of the audio decoder. This value is
                        ignored if stop_audio_decoder is false.
  \- ignore_error_audio : ignore error if stopping failed.
  \- stop_subtitles_decoder : if true, the subtitles decoder needs to be stopped.
  \- subtitles_decoder_fd : file descriptor of the subtitles decoder. This value is
                           ignored if stop_subtitles_decoder is false.
  \- ignore_error_subtitles : ignore error if stopping failed.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_GetVideoDecoderEvents(
    _in_ XCONNECTION                connection_handle,
    _in_ int                        video_decoder_fd,
    _in_ CDI_SERVER_NFY_FUNC        p_func,
    _in_ void                       *p_user_data);
/*!<
  \Description: Get the events that occurred on the video decoder and return
  the caller via the callback function, with events bitmask.

  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd - (virtual) file descriptor of the video decoder.
  \- p_func - callback which will be called
  \- p_user_data - use data (mainly used for object pointer)
  \Temporal Properties : asynchronous, long
  \Returns:
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_GetAudioDecoderEvents(
    _in_ XCONNECTION                connection_handle,
    _in_ int                        audio_decoder_fd,
    _in_ CDI_SERVER_NFY_FUNC        p_func,
    _in_ void                       *p_user_data);
/*!<
  \Description: Get the events that occurred on the audio decoder and return
  the caller via the callback function, with events bitmask.

  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- audio_decoder_fd - (virtual) file descriptor of the audio decoder.
  \- p_func - callback which will be called
  \- p_user_data - use data (mainly used for object pointer)
  \Temporal Properties : asynchronous, long
  \Returns:
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_VideoDecoderInjectDiscontinuity(
    _in_  XCONNECTION          connection_handle,
    _in_  int                  video_decoder_fd,
    _in_  int                  audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                 *p_user_data);
/*!<
  \Description: Signal to the decoder that the next chunk is not continuing
  the last chunk released. This function is used when skipping to a new
  chunk and decoding is in smooth mode.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd - file descriptor of the video decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_InjectDiscontinuity(
    _in_  XCONNECTION             connection_handle,
    _in_  int                     chunk_input_fd,
    _in_  uint32_t                chunk_id,
    _in_  CDISERVER_DISCONT_TYPE  discont_type,
    _in_  uint32_t                video_pid,
    _in_  uint32_t                audio_pid,
    _in_  const void             *p_discontinuity_payload,
    _in_  CDI_SERVER_NFY_FUNC     p_func,
    _in_  void                   *p_user_data);
/*!<
  \Description: Signal to the decoder that the next chunk is not continuing
  the last chunk released. This function is used when skipping to a new
  chunk and decoding is in smooth mode.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- chunk_input_fd : file descriptor of the chunk input.
  \- chunk_id : identifier of the chunk supplied by the caller.
  \- discont_type : which discontinuity command to inject.
  \- video_pid : the video pid on which to inject discontinuity
                    [or MS_INVALID_PID if none]
  \- audio_pid : the audio pid on which to inject discontinuity
                    [or MS_INVALID_PID if none]
  \- p_discontinuity_payload : extra data for discontinuity, as required by CDI.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_QueryRateBuffersLevel(
    _in_  XCONNECTION               connection_handle,
    _in_  int                       video_decoder_fd,
    _in_  int                       audio_decoder_fd,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data);
/*!<
  \Description: Query the number of bytes in the rate buffers and returns
  it via the callback function.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd - file descriptor of the video decoder.
  \- audio_decoder_fd - file descriptor of the audio decoder.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_GetPts(
    _in_  XCONNECTION               connection_handle,
    _in_  int                       clock_sync_fd,
    _in_  int                       video_decoder_fd,
    _in_  PTS_SOURCE                pts_source,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                      *p_user_data);
/*!<
  \Description: Get the currently viewed PTS (presentation time stamp) from
  the clocksync device. On failure use the video deocder PTS.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- clock_sync_fd - file descriptor of the clock_sync.
  \- video_decoder_fd - file descriptor of the video decoder.
  \- is_by_video - if to get the PTS from the video decoder or from the clock sync (in case of audio only playback).
  in the future CDI should support get PTS from teh audio decoder also (and then the clock sync shouldn't be used at all).
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_CallMeNow(
    _in_  CDI_SERVER_CALL_ME_NOW_FUNC    p_func,
    _in_  void                          *p_user_data);
/*!<
  \Description: Asks the CDI Server to call the given function from its
  thread context.
  \Parameters:
  \- p_func : pointer to the function that will be called from the CDI server
              thread.
  \- p_user_data : Pointer to user data that will be given to the client
                   when the given function is called.
  \Temporal Properties : asynchronous, immediate
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareOutputDevices(
	_in_  MS_DEVICE_TYPE                       output_dev_type,
    _in_  const char                           *output_dev_name,
    _in_  int                                  output_buffer_size,
    _in_  const char                           *mux_dev_name,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);
/*!<
  \Description: Opens and configures all the devices required for record/transcoding.
  \Parameters:
  \- device type: demux output or transcode output buffer
  \- demux_output_dev_name: name of either demux or transcode output device.
  \- demux_output_buffer_size: the size fo the demux output buffer that should
                               be allocated by the drivers.
  \- mux_dev_name: name of either the demux remux or the muxer device.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateOutputDevices(
	_in_  MS_DEVICE_TYPE                       device_type,
    _in_  int                               output_fd,
    _in_  void                              *p_output_mmaped_buffer,
    _in_  int                               demux_output_buffer_size,
    _in_  int                               mux_fd,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Terminates all the devices required for record/transcoding.
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output
  \- demux_output_mmaped_buffer: address of the memory mapped demux output buffer.
  \- demux_output_buffer_size: size of the memory mapped demux output buffer.
  \- mux_fd: file descriptor of the demux remux or muxer
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/
//#ifdef _TRANSCODING_SUPPORTED
/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareTranscodingDevices(
    _in_  const char                           *audio_encoder_dev_name,
    _in_  const char                           *video_encoder_dev_name,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);

PUBFUNC void CDISERVER_TerminateTranscodingDevices(
    _in_  int                               audio_encoder_fd,
    _in_  int                               video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Terminates all the devices required for record/transcoding.
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder output
  \- transcoder_mmaped_buffer: address of the memory mapped transcoder output buffer.
  \- transcoder_buffer_size: size of the memory mapped transcoder output buffer.
  \- muxer_fd: file descriptor of the muxer
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/
//#endif /*_TRANSCODING_SUPPORTED*/

PUBFUNC void CDI_SERVER_RegisterTranscodingDevices(
	_in_ CDI_SERVER_NFY_FUNC              p_func,
	_in_ void                            *p_user_data);


#ifdef MS_ENABLE_DRM_WITH_GPDMA
/*===========================================================================*/
PUBFUNC void CDI_SERVER_RegisterGPDMA(
	_in_ CDI_SERVER_NFY_FUNC              p_func,
	_in_ void                            *p_user_data);
/*===========================================================================*/
PUBFUNC void CDISERVER_PrepareGPDMADevices(
    _in_ const char                      *gpdma_dev_name,
    _in_ char                            *gpdma_source_name,
    _in_ char                            *gpdma_dest_name,
    _in_ CDI_SERVER_NFY_FUNC              p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_GPDMASubscribeEvents(
    _in_ int                             gpdma_fd,
    _in_ int                             requested_events,
    _in_ CDI_SERVER_NFY_FUNC              p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_TerminateGPDMADevices(
    _in_ int                             gpdma_fd,
    _in_ CDI_SERVER_NFY_FUNC             p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_StartGPDMAChannelList(
    _in_ int                             gpdma_fd,
    _in_ GPDMAChannelListAddBlock        *channel_list,
    _in_ FLUSH_INFO   			*p_flush_info,
    _in_ CDI_SERVER_NFY_FUNC             p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_GetGPDMAEvent(
    _in_ int                             gpdma_fd,
    _in_ CDI_SERVER_NFY_FUNC             p_func,
    _in_ void                            *p_user_data);
#endif  //MS_ENABLE_DRM_WITH_GPDMA


#if defined(MS_ENABLE_DRM)|| defined(DRM_MS_PLAYREADY)
/*===========================================================================*/
PUBFUNC void CDI_SERVER_RegisterCMD(
	_in_ CDI_SERVER_NFY_FUNC              p_func,
	_in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC	void CDISERVER_AllocateCMD(
	_in_ const char *cmd_dev_name,
#ifdef ENABLE_LP64_SUPPORT
	_in_ size_t length,
#else
	_in_ uint32_t length,
#endif
	_in_ uint32_t alignment,
	_in_ CDI_SERVER_NFY_FUNC              p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC	void CDISERVER_DeallocateCMD(
    _in_ int                     cmd_fd,
    _in_  void                	*mmaped_cmd_buffer_address,
    _in_  int                 	 cmd_buffer_size,
    _in_ CDI_SERVER_NFY_FUNC     p_func,
    _in_ void                   *p_user_data);

#endif
/*===========================================================================*/
PUBFUNC void CDISERVER_RegisterIPTVInput(
    _in_ CDI_SERVER_NFY_FUNC              p_func,
    _in_ void                            *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_DemuxOutputSetThresholdAndSubEvents(
    _in_  int                                  output_fd,
    _in_  XULONG                               push_threshold,
    _in_  int                                  requested_events,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);
#ifdef ENABLE_TRANSCODING

/*!<
  \Description: retrieves metadata monitor blocks from transcode output buffer device
  \Parameters:
  \- transcoder_fd: file descriptor of the output buffer.
  \- blocks: pointer to array of the data blocks (two PTSs and milli offset)
              when the async operation is finished.
  \- num_blocks : [max] number of blocks expected,
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
*/
PUBFUNC void CDISERVER_ReadTOBMetadata(
	_in_ int                                  transcoder_fd,
	_in_ int                                  num_blocks,
	_in_ CDI_SERVER_NFY_FUNC                  p_func,
	_in_ void                                *p_user_data);

#endif /*ENABLE_TRANSCODING*/

/*!<
  \Description: sets threshold and subscribes to the given events on
                demux output
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output buffer.
  \- push_threshold: the number of bytes that when filled, the demux output
                     device shall send a THRESHOLD_CROSSED event.
  \- requested_events: bitmask of the events to subscribe to.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/
//#ifdef _TRANSCODING_SUPPORTED
/*===========================================================================*/
PUBFUNC void CDISERVER_OutputSetThresholdAndSubEvents(
	MS_DEVICE_TYPE                             dev_type,
    _in_  int                                  demux_output_fd,
    _in_  XULONG                               push_threshold,
    _in_  int                                  requested_events,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);


/*===========================================================================*/
PUBFUNC void CDISERVER_StartOutput(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  XCONNECTION                         connection_handle,
    _in_  int                                 output_fd,
    _in_  int                                 mux_fd,
    _in_  CDI_SERVER_NFY_FUNC                 p_func,
    _in_  void                                *p_user_data);
/*!<
  \Description: starts the demux remux or the muxer and transcoder
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- remux_fd: file descriptor of the demux remux.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

PUBFUNC void CDISERVER_StartTranscodingDevices(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         audio_encoder_fd,
    _in_  int                         video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                        *p_user_data);


/*===========================================================================*/
PUBFUNC void CDISERVER_StopOutput(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  XCONNECTION                         connection_handle,
    _in_  int                                 output_fd,
    _in_  int                                 mux_fd,
    _in_  CDI_SERVER_NFY_FUNC                 p_func,
    _in_  void                                *p_user_data);
/*!<
  \Description: stops the demux remux or the muxer and transcoder
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- remux_fd: file descriptor of the demux remux.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_FlushOutput(
	_in_  MS_DEVICE_TYPE                    output_dev_type,
    _in_  XCONNECTION                         connection_handle,
    _in_  int                                 output_fd,
    _in_  CDI_SERVER_NFY_FUNC                 p_func,
    _in_  void                                *p_user_data);
/*!<
  \Description: flushes the [demux remux or] transcoder
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- output_fd: file descriptor of the output buffer device to flush
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

PUBFUNC void CDISERVER_StopTranscodingDevices(
    _in_  XCONNECTION                 connection_handle,
    _in_  int                         audio_encoder_fd,
    _in_  int                         video_encoder_fd,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                        *p_user_data);

/*===========================================================================*/
PUBFUNC void CDISERVER_GetDemuxOutputStatus(
    _in_  int                                  demux_output_fd,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);
/*!<
  \Description: Gets the demux output status and events
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output.
                      will call 2 ioctl's: GET_EVENTS and GET_NEXT_CHUNK.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_GetTranscoderOutputStatus(
    _in_  int                    transcoder_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data,
    _in_ bool                    perform_eof_check);
/*!<
  \Description: Gets the demux output status and events
  \Parameters:
  \- transcoder_fd: file descriptor of the transcoder output.
                      will call 2 ioctl's: GET_EVENTS and GET_NEXT_CHUNK.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_DemuxOutputReleaseChunk(
    _in_  int                                  demux_output_fd,
    _in_  XULONG                               bytes_to_release,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);
/*!<
  \Description: Releases a chunk of given no. of bytes from demux output.
  Also gets the demux output status and events.
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output.
                      will call 3 ioctl's: RELEASE_CHUNK, GET_EVENTS and
		      GET_NEXT_CHUNK.
  \- bytes_to_release: the number of bytes that were read and can be freed
                       in the demux output buffer.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

PUBFUNC void CDISERVER_CleanDemuxOutputBuffer(
    _in_  int     		 demux_output_fd,
    _in_  CDI_SERVER_NFY_FUNC    p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: Releases all of the data that there is currently in the demux output buffer
  \Parameters:
  \- demux_output_fd: file descriptor of the demux output.
                      will call 2 ioctl's: GET_NEXT_CHUNK and RELEASE_CHUNK.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_TranscodeOutputReleaseChunk(
    _in_  int                                  transcoder_fd,
    _in_  XULONG                               bytes_to_release,
    _in_  CDI_SERVER_NFY_FUNC                  p_func,
    _in_  void                                 *p_user_data);
/*!<
  \Description: Releases a chunk of given no. of bytes from transcoder output.
  Also gets the demux output status and events.
  \Parameters:
  \- transcoder_fd: file descriptor of the demux output.
     will call 3 ioctl's: RELEASE_CHUNK, GET_EVENTS and
     GET_NEXT_CHUNK.
  \- bytes_to_release: the number of bytes that were read and can be freed
                       in the demux output buffer.
  \- p_func : pointer to the callback function that will be called
		       when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
		       when the callback function is called.
  \Temporal Properties : asynchronous, long
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_SubscribeVideoDecoderEvents(
    _in_ XCONNECTION                        connection_handle,
    _in_  int                               video_decoder_fd,
    _in_  int                               video_decoder_events,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Register to get video decoder's events.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd: file descriptor of the video decoder.
  \- video_decoder_events: the CDI video decoder's events to register.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_SubscribeAudioDecoderEvents(
    _in_ XCONNECTION                        connection_handle,
    _in_  int                               audio_decoder_fd,
    _in_  int                               audio_decoder_events,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Register to get audio decoder's events.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd: file descriptor of the audio decoder.
  \- video_decoder_events: the CDI audio decoder's events to register.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_UpdateVideoDecoderMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               video_decoder_fd,
    _in_  int                               video_decoder_old_events,
    _in_  int                               video_decoder_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Register to get audio decoder's events.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd: file descriptor of the audio decoder.
  \- video_decoder_events: the CDI audio decoder's events to register.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_UpdateAudioDecoderMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               audio_decoder_fd,
    _in_  int                               audio_decoder_old_events,
    _in_  int                               audio_decoder_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Register to get audio decoder's events.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- video_decoder_fd: file descriptor of the audio decoder.
  \- video_decoder_events: the CDI audio decoder's events to register.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

PUBFUNC void CDISERVER_UpdateTranscoderMuxerMonitor(
    _in_  XCONNECTION                       connection_handle,
    _in_  int                               muxer_fd,
    _in_  int                               muxer_old_events,
    _in_  int                               muxer_new_events,
    _in_  MS_CDI_PROXY_EVENT_HANDLER        p_events_callback,
    _in_  CDI_SERVER_NFY_FUNC               p_func,
    _in_  void                              *p_user_data);
/*!<
  \Description: Register to get muxer's events.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- muxer_fd: file descriptor of the audio decoder.
  \- muxer_events: the CDI muxer's events to register.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long

  \*===========================================================================*/


#ifdef ENABLE_DYNAMIC

/*===========================================================================*/
PUBFUNC void CDISERVER_NotifyMPMOffsetFromMainAsset(
    _in_  XCONNECTION          connection_handle,
    _in_  XI64                 offset_from_main_asset,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data);
/*!<
  \Description: notify MPM about the PTS offset of the displayed content from the
  main asset PTS.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- offset_from_main_asset: offset from the main asset
  (main asset pts + offset = current content pts)
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, short
  \*===========================================================================*/

PUBFUNC void CDISERVER_NotifyMPMSubstitutionComplete(
    _in_  XCONNECTION          connection_handle,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data);



PUBFUNC void CDISERVER_NotifyMPMSubstitutionAborted(
    _in_  XCONNECTION          connection_handle,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data);


/*===========================================================================*/
PUBFUNC void CDISERVER_EspSelectSource(
    _in_  XCONNECTION          connection_handle,
    _in_  XBOOL                has_video,
    _in_  XBOOL                has_audio,
    _in_  CDI_SERVER_NFY_FUNC  p_func,
    _in_  void                *p_user_data);
/*!<
  \Description: Select ESP source for audio and video ESP devices.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- has_video: does the stream contain video ESP
  \- has_audio: does the stream contain audio ESP
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_EspProcessUntil(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     is_video,
    _in_  XBOOL                     is_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA trigger_data,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                     *p_user_data);
/*!<
  \Description: Set a ProcessUntil condition to ESP devices.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- is_video: should set condition on video
  \- is_audio: should set condition on audio
  \- trigger_data: the condition details
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_EspProcessFrom(
    _in_  XCONNECTION               connection_handle,
    _in_  XBOOL                     is_video,
    _in_  XBOOL                     is_audio,
    _in_  MS_ESP_PROXY_TRIGGER_DATA trigger_data,
    _in_  CDI_SERVER_NFY_FUNC       p_func,
    _in_  void                     *p_user_data);
/*!<
  \Description: Set an ESP ProcessFrom condition.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- is_video: should set condition on video
  \- is_audio: should set condition on audio
  \- trigger_data: the condition details
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_EspReset(
    _in_  XCONNECTION              connection_handle,
    _in_  XBOOL                    is_video,
    _in_  XBOOL                    is_audio,
    _in_  CDI_SERVER_NFY_FUNC      p_func,
    _in_  void                    *p_user_data);
/*!<
  \Description: Reset all previous conditions on ES devices.
  \Parameters:
  \- connection_handle - connection number (may be used to identify the device)
  \- is_video: should set condition on video
  \- is_audio: should set condition on audio
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncSetPtsAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  const XI64                 *p_pts,
    _in_  MS_CDI_PROXY_PTS_ALARM_CLBK alarm_callback,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                       *p_user_data);
/*!<
  \Description: Set PTS value for alarm from clock sync
  \Parameters:
  \- connection_handle : connection number (may be used to identify the device)
  \- p_pts : the PTS value to register for alarm.
  \- alarm_callback : pointer to alarm function.
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_ClockSyncCancelAlarm(
    _in_  XCONNECTION                 connection_handle,
    _in_  XULONG                      alarm_handle,
    _in_  CDI_SERVER_NFY_FUNC         p_func,
    _in_  void                       *p_user_data);
/*!<
  \Description: Set PTS value for alarm from clock sync
  \Parameters:
  \- connection_handle : connection number (may be used to identify the device)
  \- alarm_handle : the alarm to cancel
  \- p_func : pointer to the callback function that will be called
              when the async operation is finished.
  \- p_user_data : Pointer to user data that will be returned to the client
                   when the callback function is called.
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
PUBFUNC void CDISERVER_PrintDeviceDebug(void);
/*!<
  \Description: Print debug from the cdi drivers
  \ no callback.
  \Parameters: void
  \Temporal Properties : asynchronous, long
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void CDISERVER_Term(void);
/*!<
  \Description: Terminates the CDI server and deallocates all resources.
  \Temporal Properties : synchronous, long
\*===========================================================================*/

PUBFUNC void CDISERVER_SetWmaExtraData(
    _in_  XCONNECTION           connection_handle,
    _in_  void                  *p_wma_extra_data,
    _in_  uint32_t              p_wma_extra_data_size,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);
/*!<
  \Description: setting the extra data that the drivers need to play wma content
  \Temporal Properties : asynchronous, short
\*===========================================================================*/

PUBFUNC void CDISERVER_QueryVideoDecoderPcmEndianess(
    _in_  XCONNECTION           connection_handle,
    _in_  CDI_SERVER_NFY_FUNC   p_func,
    _in_  void                  *p_user_data);

#ifdef MS_ENABLE_USB_CAM_LIVE

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Open(_in_  XCONNECTION         connection_handle,
                                             _in_  const char          *dvbci_dev_name,
                                             _in_  CDI_SERVER_NFY_FUNC p_func,
                                             _in_  void                *p_user_data);

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Terminate(_in_  int                 dvbci_dev_fd,
                                                  _in_  CDI_SERVER_NFY_FUNC p_func,
                                                  _in_  void                *p_user_data);

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_Configure(_in_ XCONNECTION      connection_handle,
                                                _in_  int                 dvbci_dev_fd,
                                                _in_  CDI_SERVER_NFY_FUNC p_func,
                                                _in_  void                 *p_demux_output_mmaped_buffer,
                                                _in_  XULONG               demux_output_buffer_size,
                                                _in_  void                 *p_chunk_input_mmaped_buffer,
                                                _in_  XULONG               chunk_input_buffer_size,
                                                _in_  void                *p_user_data);

/* this api called from USB CAM filter when data is there in demux0/outputN */
PUBFUNC void CDISERVER_DVBCI_CONTROLLER_InputChunk_Add(_in_ XCONNECTION         connection_handle,
                                                       _in_ int                  dev_fd,
                                                       _in_ uint32_t              chunklist_id,
                                                       _in_ uint32_t              num_chunks,
                                                       _in_ DVBCIChunkDescriptor* chunks,
                                                       _in_ CDI_SERVER_NFY_FUNC  p_func,
                                                       _in_ void                *p_user_data);

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_InputChunk_Abort(_in_  XCONNECTION         connection_handle,
                                                         _in_  int                 dev_fd,
                                                         _in_  CDI_SERVER_NFY_FUNC p_func,
                                                         _in_  void                *p_user_data);

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_GetEventsStatus(_in_  XCONNECTION         connection_handle,
                                                        _in_  int                 dev_fd,
                                                        _in_  CDI_SERVER_NFY_FUNC p_func,
                                                        _in_  void                *p_user_data);

PUBFUNC void CDISERVER_DVBCI_CONTROLLER_OutputChunkList_Release(_in_ XCONNECTION         connection_handle,
                                                                _in_ int                 dev_fd,
                                                                _in_ uint32_t             chunklist_id,
                                                                _in_ uint32_t             num_chunks,
                                                                _in_ DVBCIChunkDescriptor *chunks,
                                                                _in_ CDI_SERVER_NFY_FUNC p_func,
                                                                _in_ void                *p_user_data);
#endif
#endif /* CDISERVER_H */
