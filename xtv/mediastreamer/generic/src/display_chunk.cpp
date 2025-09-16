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

  prepare stages:

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL
   #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <errno.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>  /*In case free is used */

#if (!defined SPINTO_PROBLEMS && !defined SYSTEM_TYPE_MHA)
#include <stropts.h> /* ioctl, TODO: Remove when all calls are through CDISERVER */
#else
#include <sys/ioctl.h> /* ioctl, TODO: Remove when all calls are through CDISERVER */
#endif

/* project include files */
extern "C" {
#include "mdi_server.h"
#include "meta_def.h"
#include "meta_rpl.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "cdi_server.h"
#include "config_mgr.h"
#include "device_resolver.h"
#include "graphs.h"
#include "ms_cdi_proxy.h"
/* CDI includes */ /* TODO: Remove when all calls are through CDISERVER */
#include "demuxcommon.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "ioctl_debug.h"
#include "clocksync.h"
} // extern "C"

#include "filter.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "display_chunk.hpp"
#include "event_mgr.hpp"
#include "item.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
  If we can use ES filter, we will stop them for:
  1. Stop both ES fitlers for the duration of flush of the chunk input
  2. Stop only audio ES filter during I-frame trick modes
  3. Stop only audio ES filter for smooth trick modes if the drivers do
  not support audio decoder discard feature.

  If we cannot use ES filters, we would:
  1. Flush rate buffers before flushing chunk input
  2. If audio discard is not supported, we would not try to stop
  the audio es filter and therefore playback will get stuck.
  3. Not stop audio ES filter during I-frame trick modes which might
  cause playback to get stuck.

  To enable this feature either uncomment the define below or enable it
  from src.mk
*/
/* #define MS_USES_ES_FILTERS */


/*
  If the drivers support AUDIO_DECODER_DISCARD_CONTROL, use
  it. Otherwise, stop audio ES filter during smooth trick modes

  To enable this feature either uncomment the define below or enable it
  from src.mk
*/
/* #define MS_USE_AUDIO_DECODER_DISCARD_CONTROL */

/* max chunks to be used when resolving alignment */
#define MAX_CHUNKS 5

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DISPLAY_FILE_ID, "DISPLAY");

/*
  when the video/audio decoder is prepared the fd receives a value -1 there
  we know that we have video/audio according to the fd
*/
#define HAS_VIDEO_COMPONENT(p_display) (XBOOLIFY((p_display)->m_video_decoder_fd != -1))
#define HAS_AUDIO_COMPONENT(p_display) (XBOOLIFY((p_display)->m_audio_decoder_fd != -1))

/*WP1874 shortcut:
  If we have set stream mode feature, we need to set the mode (and stop-start the decoder)
  in the case when:
  1) changing speed from smooth to I-frame or vice versa (this case was there always)
  2) changing direction when both speed are smooth, including from RW to 0 as 0 is smooth forward mode (this is the actually added case, except the subcase)
*/

#define SHOULD_RESET_STREAM_MODE(enhanced, prevSpeed, nextSpeed, prevK, nextK) ( (!DecoderOldModesetForce) && ((enhanced) && !(nextK) && ( ( (prevSpeed) * (nextSpeed) < 0) || ((prevSpeed) < 0 && (nextSpeed) == 0)  )))


/* @tbd pass it to config file? */
/* MAX_ACCEPTED_PTS_JUMP - we don't expected more than 5 seconds without PTS */
#define MAX_ACCEPTED_PTS_JUMP     (90000*5) /* 5 seconds */
/* pts_diff > MAX_PTS_DIFF_FOR_INTERPOLATION will not be used for interpolation */
#define MAX_PTS_DIFF_FOR_INTERPOLATION     (90000*60) /* 60 seconds */

/* INVALID_CHUNK_INDEX */
#define INVALID_CHUNK_INDEX (-1)
#define INVALID_CHUNK_ID    (0)

/* MS_INVALID_STEP_MONITOR_ID */
#define MS_INVALID_STEP_MONITOR_ID (0xFFFFFFFFu)

/* CDI demux works in 188 bytes packets */
#define DEMUX_PACKET_SIZE 188

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* 0xFFFFFFFF, 0xFFFFFFFF */
extern XI64 ms_max64;
extern XI64 ms_zero64;

#ifdef CDI_ISSUE8_SIMULATOR
#include "cdi_issue8_simulator.h"
extern int HackVideoDecoderFd; /* needed for old inject discontinuity on decoder */
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XLONG DISPLAY_FILTER::ClientDemuxInputBufferSize130;
XLONG DISPLAY_FILTER::ClientDemuxInputBufferSize188;
XLONG DISPLAY_FILTER::LocalDemuxInputBufferSize130;
XLONG DISPLAY_FILTER::LocalDemuxInputBufferSize188;
XLONG DISPLAY_FILTER::AbrLiveDemuxInputBufferSize;
XULONG DISPLAY_FILTER::MaxClockSyncJitter;

XLONG DISPLAY_FILTER::DemuxInputBufferMaxQueueSize;
XLONG DISPLAY_FILTER::VideoDecoderCriticalBufferLevel;
XLONG DISPLAY_FILTER::AudioDecoderCriticalBufferLevel;
XLONG DISPLAY_FILTER::DisplayStepTimeoutPercentage;
XLONG DISPLAY_FILTER::DisplayStepTimeoutAudio;
XLONG DISPLAY_FILTER::DisplayIFrameDelayForRecovery;
XLONG DISPLAY_FILTER::DisplayMaxIFramesReleasedToDemux;
XLONG DISPLAY_FILTER::DemuxSrcThreshold;
XLONG DISPLAY_FILTER::DisplayJitterInitialBufferTime;
XLONG DISPLAY_FILTER::DecoderLevelMonitorDelay;
XLONG DISPLAY_FILTER::DecoderEventMonitorDelay;
XBOOL DISPLAY_FILTER::QueryRBLevelInForwardHeuristic; /* flag to detemine if smooth forward heurisitc
								works with dynamic query of the rate buffers
								level, or with a static estimate */
XLONG DISPLAY_FILTER::VideoDecoderEstimatedRateBufferSizeMpeg2;
XLONG DISPLAY_FILTER::VideoDecoderEstimatedRateBufferSizeMpeg4;
XLONG DISPLAY_FILTER::AudioDecoderEstimatedRateBufferSize;
XLONG DISPLAY_FILTER::MaxAcceptedPTSDisorder;

/* Turning on/off unstable features */
XBOOL DISPLAY_FILTER::MSFeatureUseVideoDecoderEvents;

XBOOL DISPLAY_FILTER::UseVideoDecoderPTS;

XBOOL DISPLAY_FILTER::UseAudioDecoderEventForEOF;

#ifdef CDI_ISSUE_10_SUPPORT
XBOOL  DISPLAY_FILTER::MSFeatureCdiIssue8Support     = XTRUE;
#else /* !CDI_ISSUE_10_SUPPORT */
XBOOL  DISPLAY_FILTER::MSFeatureCdiIssue8Support     = XFALSE;
#endif /* CDI_ISSUE_10_SUPPORT */

XBOOL  	DISPLAY_FILTER::MSFeatureUseEofDecodersEvents = XFALSE;
XBOOL  	DISPLAY_FILTER::DecoderOldModesetForce = XFALSE;

XBOOL   DISPLAY_FILTER::NoESFilterStopStartInChunkInputFlush = XFALSE;

/* proc FS debug */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
TIMER       	DISPLAY_FILTER::DriverDebugTimer;
XULONG      	DISPLAY_FILTER::DriverDebugFrequency         = 0;
uint32_t    	DISPLAY_FILTER::DriverDebugTimerUsersCounter = 0;
XBOOL       	DISPLAY_FILTER::ReleaseHistoryDebugEnabled   = XFALSE;
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<< Display interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS DISPLAY_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DISPLAY_Init");

    XDEBUG_TRACE3_0("IN");

    /* register general job handlers. */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_NET,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_ABR_LIVE,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleDetermineBufSizeForAbrLiveJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_PUSH_THRESHOLD,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    /* chunk input related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_CHUNK_INPUT,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    /* video decoder related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_VIDEO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_VIDEO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_VIDEO_ES_FILTER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_UPDATE_TPID_MONITORING,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_VIDEO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    /* audio decoder related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_AUDIO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_AUDIO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_AUDIO_ES_FILTER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_AUDIO_DECODER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    /* clock sync related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_CLOCK_SYNC,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_CLOCK_SYNC,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    /* jitter buffer related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ENABLE_DISPLAY_JITTER_BUFFFER,
				  E_MS_FILTER_TYPE_DISPLAY,
				  HandleJob);

    return LoadConfiguration();
}



/*===========================================================================*/
DISPLAY_FILTER::DISPLAY_FILTER(_in_ ITEM *p_item):
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DISPLAY_Construct");
    XCONNECTION xcon = p_item->GetXconnection();

    XDEBUG_TRACE3_0("IN");

    /* init filter members */
    m_type = E_MS_FILTER_TYPE_DISPLAY;
    m_num_items = 0;
    m_current_xcon = xcon ;
    m_displayed_xcon = xcon ;
    m_primary_xcon = xcon ;
    m_jitter_set_in_clocksync = 0;
    /* insert null values */
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    m_p_attached_dest = (MS_FILTER*)XNULL;
    m_demux_chunk_event_reg_handle = 0;
    m_video_decoder_event_reg_handle = 0;
    m_audio_decoder_event_reg_handle = 0;
    m_register_demux_input_events = XTRUE;
    m_register_video_decoder_events = XFALSE;
    m_register_audio_decoder_events = XFALSE;
    m_should_inject_first_reverse_discontinuity = XFALSE;
    m_audio_registration_required_by_connection = XTRUE;


    /* CDI info */
    m_is_video_enabled = XFALSE; /* false by default - will change to
				    true if ENABLE_VIDEO_DECODER job is
				    called */
    m_is_audio_enabled = XFALSE; /* false by default - will change to
				    true if ENABLE_AUDIO_DECODER job is
				    called */
    m_video_decoder_fd = -1;
    m_audio_decoder_fd = -1;
    m_clock_sync_fd = -1;
    m_chunk_input_fd = -1;
    m_p_buffer = NULL;
    m_max_pids_to_monitor = 0;
    m_is_tpid_monitor_supported = XFALSE; /* feature not supported by default */
    m_selected_tpid_monitor_pid = MS_INVALID_PID;
    m_was_video_decoding_mode_set = XFALSE;
    m_delayed_data_was_read_bytes = 0 ;
    m_smooth_rewind_heuristic_info.found_stream_start_time = XFALSE;
    m_video_encoding_type = E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
    m_configure_tpid_cb = NULL;
    m_p_get_pos_callback = NULL;
    m_p_get_pos_user_data = XNULL;

    m_p_get_pts_callback = NULL;
    m_p_get_pts_user_data = NULL;

    m_flush_rate_buffer_caller_info.callback 	= NULL;
    m_flush_rate_buffer_caller_info.p_user_data = NULL;

    m_is_edge_of_file_injected = false;
    memset(m_demux_chunk_input_dev_name,
	   '\0',
	   NDS_MAX_DEV_LENGTH);

    m_sleep_timer.Construct(
		    SleepTimerCallback,
		    this);
    m_frame_decoded_timeout_timer.Construct(
		    FrameDecodedTimeoutTimer,
		    this);
    m_missing_I_frame_starvation_timer.Construct(
		    MissingIFrameTimerCallback,
		    this);
    m_initial_buffering_timer.Construct(
		    InitialBufferingTimer,
		    this);
    m_decoder_monitor_timer.Construct(
		    DecoderMonitorSleepTimerTick,
		    this);
    m_monitor_level_timer.Construct(
		    DecoderMonitorRateBuffersLevelTimerTick,
		    this);

    /* TODO: get values from the configuraion manager */
    m_p_buffer = 0;
    m_current_speed.is_key_frame = XFALSE;
    m_current_speed.is_reverse_blocks = XFALSE;
    m_current_speed.decoding_speed = 0;
    m_state = E_DISPLAY_ST_WAIT_READ_Q_EMPTY;
    m_step_state = E_DISPLAY_STEP_ST_IDLE;
    m_jitter_state = E_DISPLAY_JITTER_ST_IDLE;

    /*
      this initial state of the monitoring fsm is queue empty
      but decoder not start yet
    */
    m_decoder_monitor_state =
	E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY;
    m_video_decoder_registered_events = 0;
    m_audio_decoder_registered_events = 0;

    m_max_chunks = 0;
    m_num_chunks_in_q = 0;
    m_chunks_counter = 1; /* start giving chunk ids from 1 */
    m_reserved_chunks_bitmask = 0 ;
    m_reserved_chunk_size = 0 ;
    MS_ASSERT(m_chunks_counter != INVALID_CHUNK_ID);
    m_num_i_frames_released = 0;

    ClearReleaseHistory();

    m_chunk_input_required_alignment = 0;

    /* jitter buffer related members */
    m_should_video_decoder_be_started = XFALSE;
    m_should_audio_decoder_be_started = XFALSE;
    m_initial_buffering_time_left =
	(uint32_t) DisplayJitterInitialBufferTime;

    /* reset the jobs status to mark that no jobs were done */
    for (uint32_t i=0; i<DISPLAY_FILTER_MAX_JOBS ; ++i)
    {
	m_jobs_status[i].job_id = MS_JOB_ID_INVALID;
	m_jobs_status[i].ref_count = 0;
    }

    m_clock_sync_features = 0;
    m_clock_sync_pcr_modes = 0;
    m_clock_sync_max_jitter = 0;
    /*set it to the default valu  */
    m_buffer_size_to_set = LocalDemuxInputBufferSize188;

    m_is_video_decoder_support_enhanced_modes_initialized = XFALSE ;
    m_is_video_decoder_support_enhanced_modes = XFALSE ;

    /* this flag indicates if display chunk is part of a live chain,
     which requires specific behavior in handling the decoders*/
    m_is_in_live_chain = XFALSE ;


    m_last_audio_decoder_buffer_level = 0;
    m_last_video_decoder_buffer_level = 0;
    m_is_flushing_Q = XFALSE;
    m_step_monitor_id = MS_INVALID_STEP_MONITOR_ID;
    m_is_get_device_instance_supported = XFALSE;
    m_last_i_frame_id = 0;
    m_smooth_rewind_heuristic_info.initial_system_time = 0;
    m_pending_read_needed_info.should_consume_all_data = XFALSE;
    m_configeure_tpid_p_user_data = NULL;
    m_video_decoding_modes = 0;
    m_step_interval = 0;
    m_max_smooth_reverse_injection = 0;
    m_initial_buffering_begin_time = 0;
    m_last_completed_chunk_id = 0;
    m_is_video_decoder_support_pts = XFALSE;
    m_p_item_running_jobs = (ITEM*)XNULL;
    m_device_instance = DEVICE_INSTANCE_INVALID;
    m_last_rate_buffers_level = 0;
    m_audio_pid = 0;
    m_smooth_reverse_overlap_mode = SMOOTH_REVERSE_OVERLAP_INVALID;
    m_chunk_input_buffer_size = 0;
    m_is_first_i_frame = XFALSE;
    m_audio_event_registration_required_by_connection = XFALSE;
    m_steps_start_time = 0;
    m_configure_clock_cb = NULL;
    m_enable_jitter_buffer = XFALSE;
    m_current_speed.step_interval = 0;
    m_configure_clock_user_data = NULL;
    m_is_decoding = XFALSE;
    m_steps_counter = 0;
    m_last_cancelled_step_monitor_id = 0;
    m_video_pid = 0;
    m_last_i_frame_was_dvb = XFALSE;
	m_was_EOF_sent_to_dest = false;
	m_is_slave_iframe_mode = false;
	m_is_injection_done_in_slave_mode = false;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    if (DriverDebugFrequency > 0)
    {
	if (DriverDebugTimerUsersCounter == 0)
	{
	    DriverDebugTimer.Construct(
		DriverDebugTimerTick,
		NULL);

	    DriverDebugTimer.Set(DriverDebugFrequency);
	}
        /* count the timer users */
	DriverDebugTimerUsersCounter++;
    }
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

}

/*===========================================================================*/
MS_STATUS DISPLAY_FILTER::AdvanceSingleFrame()
{
    XDEBUG_DEFINE_FUNC_INFO("DISPLAY_AdvanceSingleFrame");

    MS_ASSERT_ZERO("Advance single frame not implemented");
    return MS_STATUS_ERROR;
}


/*===========================================================================*/
DISPLAY_FILTER::~DISPLAY_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DISPLAY_Destruct");

    XDEBUG_TRACE3_0("IN");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    if (DriverDebugFrequency > 0)
    {
	DriverDebugTimerUsersCounter--;
	if (DriverDebugTimerUsersCounter == 0)
        {
	    if (DriverDebugTimer.IsSet() == XTRUE)
	    {
		DriverDebugTimer.Cancel();
	    }
	}
    }
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    return;
}

/*===========================================================================*/
void DISPLAY_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS DISPLAY_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
void DISPLAY_FILTER::SetDisplayedXcon(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("SetDisplayedXcon");

    XDEBUG_TRACE1_2("Changing displayed xcon from 0x%x to 0x%x",
		    m_displayed_xcon, xcon);

    m_displayed_xcon = xcon ;
}

/*===========================================================================*/
XBOOL DISPLAY_FILTER::IsEnhancedCapabilities(void)
{
    XDEBUG_DEFINE_FUNC_INFO("IsEnhancedCapabilities");

    MS_ASSERT(XTRUE == m_is_video_decoder_support_enhanced_modes_initialized);

    return m_is_video_decoder_support_enhanced_modes ;
}


/*===========================================================================*/
void DISPLAY_FILTER::SetItemRunningJobs(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemRunningJobs");

    XDEBUG_TRACE1_1("Item with xcon=%d, is now about to start doing/undoing jobs",
		    p_item->GetXconnection());

    m_p_item_running_jobs = p_item;
}

/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::AttachFilter(ITEM                *p_item,
					 ATTACH_FILTER_TYPE  type,
					 void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_SRC_PUSH *p_other_src_push;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
					 E_ATTACH_DEST_PUSH,
					 (MS_DEST_PUSH*)this);
            break;
       case E_ATTACH_SOURCE_PUSH:
            p_other_src_push = (MS_SRC_PUSH*)p_other;
            p_other_src_push->AttachDest(p_item, this);
            break;

	case E_ATTACH_DEST_FILTER:
	    XDEBUG_TRACE1_1("attaching filter in address %p as dest to display filter",p_other);
	    m_p_attached_dest = (MS_FILTER*)p_other;
            break;
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DetachFilter(ITEM                *p_item,
					 ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
	case E_ATTACH_DEST_FILTER:
            m_p_attached_dest = (MS_FILTER*)XNULL;
            break;
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid detach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DISPLAY_FILTER::GetSource(ITEM       *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DISPLAY_FILTER::GetDest(ITEM       *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest");
    XDEBUG_TRACE3_0("IN FilterGetDest");
    return (MS_FILTER*)m_p_attached_dest;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    m_p_attached_src->Command(this, &p_cmd->data.src_cmd);
	    break;

	case E_CMD_TYPE_DEST:
	    Command(NULL, &p_cmd->data.dest_cmd);
	    break;

	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid command type");
    }
    return;
}

/*---------------------------------------------------------------------------*/
/* The below functions are required as GetPosition function supports only one request at a time
   this is due to the data members that are kept in display chunk to return an answer.
   MS guarentees that only one client calls GetPosition, using the item queue.

   As in Dynamic, ITEM is polling for the PTS from the video decoder, it can not use
   GetPosition, as it might call GetPosition when another request is being handled.

    The GetPtsFromVideoDecoder function also supports only one client. The client now is
    the polling in item, so do not use this unless you add support for multiple clients.

    The GetPtsFromClockSync function also needs to be called in sync with GetPtsFromVideoDecoder
 */
void DISPLAY_FILTER::GetPtsFromVideoDecoder(_in_ FILTER_GET_POSITION_CALLBACK  	callback,
					    _in_ void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPtsFromVideoDecoder");

    XDEBUG_TRACE1_0("get PTS from video decoder");

    /* remember the callback and user data*/
    MS_ASSERT(NULL == m_p_get_pts_callback);
    MS_ASSERT(NULL == m_p_get_pts_user_data);

    m_p_get_pts_callback = callback;
    m_p_get_pts_user_data = p_user_data;

    CDISERVER_GetPts(m_current_xcon,
		     m_clock_sync_fd,
		     m_video_decoder_fd,
		     E_CDISERVER_PTS_SOURCE_VIDEO_DECODER,
		     GetPtsFromDeviceCallback,
		     this);
}

void DISPLAY_FILTER::GetPtsFromClockSync(_in_ FILTER_GET_POSITION_CALLBACK  	callback,
					 _in_ void                          *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPtsFromClockSync");

    XDEBUG_TRACE1_0("get value of the clock synch");

    /* remember the callback and user data*/
    MS_ASSERT(NULL == m_p_get_pts_callback);
    MS_ASSERT(NULL == m_p_get_pts_user_data);

    m_p_get_pts_callback = callback;
    m_p_get_pts_user_data = p_user_data;

    CDISERVER_GetPts(m_current_xcon,
		     m_clock_sync_fd,
		     m_video_decoder_fd,
		     E_CDISERVER_PTS_SOURCE_CLOCK_SYNC,
		     GetPtsFromDeviceCallback,
		     this);
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetPosition (_in_ GET_POSITION_METHOD      		method,
				  _in_ FILTER_GET_POSITION_CALLBACK  	callback,
				  _in_ void                             *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");

    PTS_SOURCE    pts_source = GetPTSSource();

    XDEBUG_TRACE3_0("IN");

    /* remember the callback */
    m_p_get_pos_callback = callback;

    m_p_get_pos_user_data = p_user_data;
    XDEBUG_TRACE1_1("get position using method %d", method);
    switch (method)
    {
	case E_GET_POS_METHOD_DISPLAYED_PTS:
	    /* get pos by pts only */
	    CDISERVER_GetPts(m_current_xcon,
			     m_clock_sync_fd,
			     m_video_decoder_fd,
			     pts_source,
			     GetPtsCallbackForUserPosByPts,
			     this);
	    break;
	case E_GET_POS_METHOD_TPID_MONITORING:
	    CDISERVER_GetPts(m_current_xcon,
			     m_clock_sync_fd,
			     m_video_decoder_fd,
			     pts_source,
			     GetPtsCallbackForUserPosByPacket,
			     this);
	    break;
	case E_GET_POS_METHOD_HEURISTIC:
#ifdef ENABLE_PVR
	    /* in smooth */
	    if (!m_current_speed.is_key_frame)
	    {
		XDEBUG_TRACE1_0("E_GET_POS_METHOD_HEURISTIC in NON IFRAME mode. ");
		ReportSmoothHeuristicTime();
	    }
	    else /* in iframe */
	    {
		XDEBUG_TRACE1_0("E_GET_POS_METHOD_HEURISTIC in IFRAME mode. ");
		ReportIFrameEndTime();
	    }
#else
	    MS_ASSERT_ZERO("not supported in a non-pvr mode");
#endif
	    break;
	case E_GET_POS_METHOD_INJECTED_PACKET:
	case E_GET_POS_METHOD_INVALID:
	case E_GET_POS_METHOD_LAST:
	    MS_ASSERT_ZERO("shouldn't happened");
    }
    return;
}


/*<<<<<<<<<<<<<<<<<<<< DestPush interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::AttachSource(ITEM            *p_item,
    MS_SRC_PUSH     *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");

    /* make sure that either no filter is currently attached, or the filter that
       is currently attached is the same as previous attached. */
    MS_ASSERT((m_p_attached_src == 0) || (m_p_attached_src == p_src));

    m_p_attached_src = p_src;

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DetachSource(ITEM            *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushDetachSource");

    /* Dynamic: should not detach source while one item is being destructed.
       must be done only when the last item is destructed. */
    if (m_num_items == 0)
    {
	m_p_attached_src = (MS_SRC_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("detach source 0x%x, num_items=%d, do nothing... ",
			m_p_attached_src,
			m_num_items);
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DISPLAY_FILTER::DestPushCast2Filter()
{
    return this;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::Command(MS_SRC_PUSH        *p_caller,
				    const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    DISPLAY_READ_EVENT   event;
    XI64 		 new_stream_time;
    DISPLAY_STEP_EVENT  step_event;
	CMD					eof_handling_cmd;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            /* IGNORE - Should this arrive here?*/
            break;

	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_STREAMING_MODE:
           break;

	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
		   XDEBUG_TRACE1_0("SRC reached EOF cmd is received by this filter, passing it on if required.");
		   SendEofCmdToDestIfNeeded();
		   break;

        case E_DEST_CMD_SET_SPEED_TAG:
	    /* if
	       1. we are switching to smooth rewind from smooth rewind
	       2. the heuristic was already found start time
	       calculate current stream position using the heuristic itself,
	       for latter use of the heuristic for get position. (because the heuristic doesn't
	       remember how much time it was on each smooth rewind speed)

	       Otherwise, when switching from other speed to smooth rewind the transition controller
	       does discard content which will call empty buffers.
	       this will turn the flag found_stream_start_time, and will take the time from the dest header. */

	    if ((p_command->data.set_speed_data.is_reverse_blocks == XTRUE) &&
		(m_current_speed.is_reverse_blocks == XTRUE) &&
		(m_smooth_rewind_heuristic_info.found_stream_start_time == XTRUE))
	    {
		/* calculate stream new position and save it */
		CalculateStreamNewPosition(&new_stream_time);
		SaveInitialInfo(new_stream_time);
	    }

	    /*
	      send set speed command to fsm - if both audio and video are disabled, this
	      will not have any effect until one of them is enabled
	    */
	    event.type = E_DISPLAY_READ_EV_SET_SPEED_COMMAND;
	    event.status = MS_STATUS_OK;
	    event.u.p_set_speed_command = &p_command->data.set_speed_data;
	    ReadFsm(event);
            break;
	case E_DEST_CMD_STEP_IFRAME:
		if (!m_is_slave_iframe_mode)
		{
			MS_ASSERT_ZERO("Not expected as not in slave mode.");
		}
		else
		{
			XDEBUG_TRACE1_0("in slave mode, got perform step from source filter, continuing the sequence");
			step_event.type = E_DISPLAY_STEP_EV_I_FRAME_RELEASED;
			StepFsm(step_event);

		}
		break;
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
            MS_ASSERT_ZERO("Not expected");
            break;

	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("invalid Command in DISPLAY");
            break;
    }
    return;
}



/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
				      DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
	    /* return the required alignment we got in the PrepareChunkInputCallback */
	    MS_ASSERT(m_chunk_input_required_alignment > 0);
            p_query->data.read_requirements_data.alignment_bytes =
		m_chunk_input_required_alignment;
            p_query->data.read_requirements_data.quantum_size_bytes = MSUTILS::Lcm(DEMUX_PACKET_SIZE, m_chunk_input_required_alignment);
	    /* verifying that the chunk input size is in quantum of the 'quantum_size_bytes' we're requesting the src to push data at, otherwise we'll not met the alignment reqiuerments also
	     normally this reqiuerment should meet (based on the assumption that teh alignment is 16/32/64, sector size is 512/4096 and packet size is 188)*/
	    MS_ASSERT((m_chunk_input_buffer_size % p_query->data.read_requirements_data.quantum_size_bytes) == 0);
	    break;

	case E_DEST_QUERY_TAG_LAST_FILTER_POS:
	    MS_ASSERT_ZERO("Not supported");
            break;

        case E_DEST_QUERY_TAG_MAX_SPEED:
	    MS_ASSERT_ZERO("Obsolete - speed is not queried from filters. "
			   "Use Trick Modes matrix");
	    break;

	case E_DEST_QUERY_TAG_FILE_SIZE:
	case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
            MS_ASSERT_ZERO("Unexpected query in DISPLAY");
	    break;

	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid Query in DISPLAY");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadNeeded(MS_SRC_PUSH                      *p_caller,
				       const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    DISPLAY_READ_EVENT   read_event;

    read_event.type = E_DISPLAY_READ_EV_READ;
    read_event.status = MS_STATUS_OK;
    read_event.u.p_read_needed_info = p_info;
    ReadFsm(read_event);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    DISPLAY_READ_EVENT            read_event;

    /* send event to read fsm */
    read_event.type = E_DISPLAY_READ_EV_CANCEL_READ;
    read_event.status = MS_STATUS_OK;
    ReadFsm(read_event);
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{

    DISPLAY_READ_EVENT  read_event;

    read_event.type = E_DISPLAY_READ_EV_EMPTY_BUFFERS_COMMAND;
    read_event.status = MS_STATUS_OK;
    ReadFsm(read_event);
}



/*<<<<<<<<<<<<<<<<<<<< finite state machine functions >>>>>>>>>>>>>>>>>>>>>>>*/

/*<<<<<<<<<<<<<<<<<< state machine of the display filter >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm(_in_  DISPLAY_READ_EVENT    event)
/*!<
  \Description: FSM of the display filter
  \Parameters:
  \- event : the event that occured.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s",
		    this,
		    DisplayReadEventTypeToString(event.type),
		    DisplayStateToString(m_state));

    MS_ASSERT((event.type > E_DISPLAY_READ_EV_INVALID) &&
	      (event.type < E_DISPLAY_READ_EV_LAST));

    /* dispatch the event to the event handler */
    switch (event.type)
    {
	case E_DISPLAY_READ_EV_INVALID:
	case E_DISPLAY_READ_EV_LAST:
            MS_ASSERT_ZERO("Illegal event");
	    break;

	case E_DISPLAY_READ_EV_READ:
	    ReadFsm_HandleReadNeededEvent(
		event.u.p_read_needed_info);
	    break;

	case E_DISPLAY_READ_EV_ADD_CHUNK_FAILED:
	    ReadFsm_HandleAddChunkFailedEvent(
		event.status);
	    break;

	case E_DISPLAY_READ_EV_COMPLETED:
	    ReadFsm_HandleChunkCompletedEvent(
		event.u.last_completed_chunk_id);
	    break;

	case E_DISPLAY_READ_EV_CANCEL_READ:
	    ReadFsm_HandleCancelReadNeededEvent();
	    break;

	case E_DISPLAY_READ_EV_Q_EMPTY:
	    ReadFsm_HandleQueueEmptyEvent(
		event.status, event.u.last_completed_chunk_id);
	    break;

	case E_DISPLAY_READ_EV_EMPTY_BUFFERS_COMMAND:
	    ReadFsm_HandleEmptyBuffersCommand();
	    break;

	case E_DISPLAY_READ_EV_EMPTY_BUFFERS_DONE:
	    ReadFsm_HandleEmptyBuffersDoneEvent(
		event.status);
	    break;

        case E_DISPLAY_READ_EV_SET_SPEED_COMMAND:
            ReadFsm_HandleSetSpeedCommand(
		event.u.p_set_speed_command);
            break;

	case E_DISPLAY_READ_EV_STEP_COMPLETED:
	    ReadFsm_HandleStepCompleted();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_SetState(_in_ DISPLAY_STATE   new_state)
/*!<
  \Description: Changes state in the reading fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE2_2("Changing state in display filter FSM from %s to %s",
		    DisplayStateToString(m_state),
		    DisplayStateToString(new_state));
    m_state = new_state;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handles a ReadNeeded event.
  If the chunk input queue is not full, this handler will add this chunk to the
  queue and ask the source for more data by calling datawasread.
  If the queue is full, the handle will wait for chunks to be completed
  and only then will add this read needed chunk to the queue.
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleReadNeededEvent");

    MS_STATUS                   status = MS_STATUS_OK;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XI64 			last_packet_number; /* needed for release history */
    XI64 			num_packets64;

    XDEBUG_TRACE3_1("IN this=%#x", this);

	/* If running as slave I frame mode, then mark that injection started */
	if (m_is_slave_iframe_mode)
	{
		m_is_injection_done_in_slave_mode = false;
	}

    /* sanity check of the read needed info */
    MS_ASSERT((p_info->header.num_bytes + p_info->header.num_bytes_aux) ==
	      (p_info->header.packet_bytes_data +
	       p_info->header.garbage_bytes_before +
	       p_info->header.garbage_bytes_after));

    if ((p_info->header.packet_bytes_data % DEMUX_PACKET_SIZE) > 0)
    {
	MS_ASSERT_ZERO("Non packet aligned data pushed to display\n");
    }

    /* store the current read needed info */
    m_pending_read_needed_info = *p_info;

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:

	    /* process the read */
	    ProcessReadNeeded(p_info);

	    break;

	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    /* We shall respond to the readNeeded! */
            XERR_RAISE(status, MS_STATUS_ERROR);
            break;


	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:

	    /* we are not supposed to receive next i-frame while still flushing previous */
	    MS_ASSERT(p_info->header.i_frame_id == m_last_i_frame_id);

	    /* calculate last packet number */
	    XI64SetLong(&num_packets64, 0,
			(p_info->header.packet_bytes_data /
			 DEMUX_PACKET_SIZE));
	    XI64Add(&last_packet_number,
		    &p_info->header.first_packet_number,
		    &num_packets64);

	    /* Billy TODO: here we have to find a better solution,
	       we cannot release the chunks, but we cannot call DataWasRead,
	       so maybe we'll add to history only? */
	    AddReleaseToHistory(
		&p_info->header.first_packet_number,
		&last_packet_number,
		&p_info->header.first_packet_time_stamp,
		&p_info->header.last_packet_time_stamp,
		(const XI64*)XNULL, /* PTS unknown yet */
		p_info->header.packet_bytes_data,
		p_info->header.garbage_bytes_before + p_info->header.garbage_bytes_after,
		XFALSE, /* is_discontinuity */
		XFALSE /* not really released to demux */);
	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
	    if (p_info->header.i_frame_id != m_last_i_frame_id)
	    {
		/* process the read */
		ProcessReadNeeded(p_info);
	    }
	    else
	    {
		/* we are not going to use these bytes, so free them */
		data_was_read_info.processing_done = XFALSE;
		data_was_read_info.bytes_read = p_info->header.num_bytes + p_info->header.num_bytes_aux;
		MS_ASSERT(m_delayed_data_was_read_bytes == 0);
		m_p_attached_src->DataWasRead(this, MS_STATUS_OK,
					      &data_was_read_info);
	    }
	    break;

	case E_DISPLAY_ST_ERROR:
	    /* We shall respond to the readNeeded! */
            XERR_RAISE(status, MS_STATUS_ERROR);
	    break;
    }


XDEBUG_EXIT_POINT:

    if (status != MS_STATUS_OK)
    {
	data_was_read_info.processing_done = XTRUE;
	data_was_read_info.bytes_read = 0;
	MS_ASSERT(m_delayed_data_was_read_bytes == 0);
	m_p_attached_src->DataWasRead(this, status,
				      &data_was_read_info);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleAddChunkFailedEvent(_in_ MS_STATUS 	 cdi_stat)
/*!<
  \Description: Handles the event where adding a chunk to the chunk input
  queue failed (adding chunk is the result of ReadNeeded).
  The filter will notify the source of the chunks that they were consumed,
  with failure state, and go to an error state.
  \Parameters:
  \- cdi_stat : MS_STATUS_OK only if the CDI calls succeeded.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleAddChunkFailedEvent");

    SRC_PUSH_DATA_WAS_READ_INFO          data_was_read_info;

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:

	    /* goto error state, so that we don't reply with "DataWasRead"
	       twice in case the driver sends a
	       CHUNK_COMPLETED / CHUNK_LIST_COMPLETD notification, in spite
	       of the failure.
	       We shall also know not to go on with any data processing, as we
	       don't know for sure the queue status (streaming? emptied?).
	       TODO: the demux might, in fact, be still processing prev data.*/
	    ReadFsm_SetState(E_DISPLAY_ST_ERROR);

	    /* buffer pump shall call ITEM_FatalError. */
	    data_was_read_info.processing_done = XTRUE;
	    data_was_read_info.bytes_read = 0;
	    MS_ASSERT(m_delayed_data_was_read_bytes == 0);
	    m_p_attached_src->DataWasRead(this, cdi_stat,
					  &data_was_read_info);
	    break;

	case E_DISPLAY_ST_ERROR:
	    /* we might already be in error state, in case we issued some
	       "chunk ready" and then got the failures one after the other.
	       However, we already called DataWasRead, so ignore. */
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    /* in these states we know the Q is empty, no chunks added lately. */
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleChunkCompletedEvent(_in_ const XULONG   last_completed_chunk_id)
/*!<
  \Description: Handles the event where CDI informs us that one or more chunks
  were completely processed. If the handler has a pending read request (which
  was delayed since the queue was full) it will now proceess it. In any case
  it will notify the source that data was read and will wait for more data
  from the source.
  \Parameters:
  \- last_completed_chunk_id : id of the last chunk completed.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleChunkCompletedEvent");

    XBOOL       send_data_was_read = XTRUE; /* default is to send the data was read */

    XDEBUG_TRACE3_1("last completed chunk id is %d", last_completed_chunk_id);

    /* store the last completed chunk, only if message expected according
       to FSM (otherwise, do not save. If it is a real message and there's
       an FSM bug, we'll anyway receive a Q empty afterwards..*/

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:

            m_last_completed_chunk_id = last_completed_chunk_id;
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:

            m_last_completed_chunk_id = last_completed_chunk_id;
	    /* send data was read, below */
	    break;

	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:

            m_last_completed_chunk_id = last_completed_chunk_id;
	    /*
	      ignore the event and not send data was read
	      (wait for queue empty)
	    */
	    send_data_was_read = XFALSE;
	    break;

	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:

		m_last_completed_chunk_id = last_completed_chunk_id;
		if (!m_is_slave_iframe_mode)
		{
			/* set state */
			ReadFsm_SetState(E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED);
		}
	    /* do not send data was read */
	    XDEBUG_TRACE3_0("max i frames, postponing DataWasRead");
	    send_data_was_read = XFALSE;
	    break;

	case E_DISPLAY_ST_ERROR:

            m_last_completed_chunk_id = last_completed_chunk_id;
	    /* we assume the error was due to empty Q (or add chunk).
	       so we already replied with DataWasRead when the error happened,
	       and with processing_done. No need to re-report now. */
	    send_data_was_read = XFALSE;
	    XDEBUG_TRACE1_0("Too late, chunk was completed, but we're in error state!");
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
            /*
	      do not send data was read - we do not have any unreported
	      chunks in history. Probably driver's bug
            */
            send_data_was_read = XFALSE;
	    XDEBUG_WARN1_1("Chunk Completed Event occured at unexpected state %s",
                           DisplayStateToString(m_state));
	    break;
    }

    /* send data was read for the chunks that were read */
    if (send_data_was_read)
    {
	SendDataWasRead(XFALSE, /* NOT discard uncompleted chunks */
			XFALSE, /* NOT consider all data as completed */
			XTRUE   /* modify fsm state */);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleCancelReadNeededEvent()
/*!<
  \Description: Handles a cancel request. Will ask the chunk input to empty
  the queue and will wait for the quque to empty.
  \Parameters:
  Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleCancelReadNeededEvent");

    XBOOL              flush_queue = XTRUE;

    XDEBUG_TRACE3_1("IN this=%#x", this);


    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	    /* continue to flush the queue */
	    break;

	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	    /*
	      we have in history some completed, unreported chunks, but we
	      shall check whether the Q is really empty or there are also
	      released but NOT completed chunks.
	    */
	    if (IsDemuxInputQEmpty())
	    {
		/* Q empty already */
		flush_queue = XFALSE;

		/*
		  Q empty, but there are unreported chunks. Report them.
		  State is set in SendDataWasRead
		*/
		SendDataWasRead (XTRUE,  /* discard uncompleted chunks */
				 XFALSE, /* do not consider all data as completed */
				 XTRUE   /* modify fsm state */);
	    }

	    /* else, continue to flush the queue */
	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:

	    /* Set State. Forget about IFrames stuff. */
	    ReadFsm_SetState(E_DISPLAY_ST_EMPTYING_Q);

	    /* Q being flushed at the moment already */
	    flush_queue = XFALSE;

	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:

	    /* Set State. wait for empty rate buffers done before we continue with cancel */
	    ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING);

	    /* Q empty already */
	    flush_queue = XFALSE;
	    break;

	case E_DISPLAY_ST_ERROR:
	    /* we assume we were not delaying chunk completed, so we don't have
	       to call SendDataWasRead.
	       However, we will exit the error state and try to flush the Q.*/
	    XDEBUG_TRACE1_0("On error state, but trying to flush Q");
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
            /* event occured at unexpected state - report an error.
	       ( ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME means Q is empty) */
            MS_ASSERT_ZERO("Event occured at unexpected state");
            break;
    }

    if (flush_queue)
    {
	/* Set State */
	ReadFsm_SetState(E_DISPLAY_ST_EMPTYING_Q);
	FlushChunkInputQ();
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleQueueEmptyEvent(_in_ MS_STATUS 	 cdi_status,
							  _in_ const XULONG   last_completed_chunk_id)
/*!<
  \Description: Handles the event where the chunk input emptied its queue.
  The filter will notify the source of the chunks that they were consumed,
  and return to queue empty state.
  Only if the filter was cancelling and emptying the chunks in the queue,
  then it is ok that the last_completed_chunk_id will
  not be the last chunk released.
  \Parameters:
  \- cdi_status : MS_STATUS_OK only if the CDI calls succeeded.
  \- last_completed_chunk_id : id of the last chunk completed by chunk input.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleQueueEmptyEvent");

    XBOOL                                discard_uncompleted_chunks = XFALSE;
    XBOOL                                send_data_was_read = XTRUE;
    SRC_PUSH_DATA_WAS_READ_INFO          data_was_read_info;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /*
      store the last completed chunk.
      It might be no longer relevant, but this is not risky as chunk ids
      are ever incrementing (till XULONG warp-around..)
    */
    m_last_completed_chunk_id = last_completed_chunk_id;


    if ((cdi_status != MS_STATUS_OK) &&
        (m_state != E_DISPLAY_ST_ERROR))
    {
        /* goto error state, so that we don't reply with "DataWasRead"
           twice in case the driver will send a "QUEUE_EMPTY" notification,
           in spite of this failure.
           We shall also know not to go on with any data processing, as we don't
           know for sure the queue status (streaming? emptied?)
           TODO: the demux might, in fact, be still processing the data. */
        ReadFsm_SetState(E_DISPLAY_ST_ERROR);

        /* buffer pump shall call ITEM_FatalError. */
        data_was_read_info.processing_done = XTRUE;
        data_was_read_info.bytes_read = 0;
        MS_ASSERT(m_delayed_data_was_read_bytes == 0);
        m_p_attached_src->DataWasRead(this, cdi_status,
                                      &data_was_read_info);

    }
    /* do not go on processing the event */
    XERR_GO(cdi_status == MS_STATUS_OK);

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
              (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
    case E_DISPLAY_ST_INVALID:
    case E_DISPLAY_ST_LAST:
        MS_ASSERT_ZERO("Event occured at illegal state");
        break;

    case E_DISPLAY_ST_EMPTYING_Q:
        if (m_is_flushing_Q)
        {
            /* the "flush Q" callback from CDI didn't return yet, so it means
               this event arrived before the flushing. So it may be the Q is
               really empty, but it may also be that this is "fake", and we
               still have chunks in process.
               SCENARIO:
               1) poll arrived, we called CDISERVER_GetEvents.
               2) we called CDISERVER_EmptyChunksQ.
               3) events arrived, with "empty"=true, but an old chunk ID
               (it may happen if we released a tiny chunk).
               4) we shall wait for another poll, the result of the flush.
            */
            /* do not send data was read, wait for the real event. */
            send_data_was_read = XFALSE;
            XDEBUG_TRACE1_0("got a FAKE Q empty event!!");
        }
        else
        {
            /* clear info about all the chunk that will not be processed. */
            discard_uncompleted_chunks = XTRUE;

#if defined(MS_USES_ES_FILTERS)
            /* On the BRCM 7356 there seems to be a drivers' bug which causes kernel panic(!)
               if MS tries to start ES filters after chunk input flush, after transcoding has finished.
               So there's a work around in display chunk to avoid ES filter stop and start for transcoding chain.
               The IF condition below is workaround for this. IMS #[CASE#752549]:
               Updated - [7356-TataSkyHDPVR] Kernel panic during transcoding with debug build.
               If this WA will stay in MS then there should be some thought about the design and call sequences. */

            if (((m_p_item_running_jobs->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) ||
                 (m_p_item_running_jobs->GetXconType() == MS_XCON_TYPE_TRANSCODE_TO_DISK)) &&
                (NoESFilterStopStartInChunkInputFlush == XTRUE))
            {
                XDEBUG_WARN1_0("Transcoding to network on 7356 STB - avoiding ES filter start after chunk input flush!!!");
            }
            else
            {
                if(!(m_current_speed.is_key_frame))
                {
                    ResumeESFiltersAfterChunkInputFlush();
                }
            }
#endif
        }
        break;

    case E_DISPLAY_ST_Q_FULL:
    case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
        /* send data was read, below */
        break;

    case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
    case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
    case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
    case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
    case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
        /* according to CDI spec, when calling ioctl FLUSH_QUEUE and queue
           is already empty, chunk_input should NOT raise a queue empty
           event. i.e. - we shouldn't arrive here. Despite that,
           we prefer to ignore this event, and not raise an error. */
        XDEBUG_WARN1_0("Queue empty event arrived for the second time. ignored.");
        send_data_was_read = XFALSE;
        break;

    case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
        if (!m_is_slave_iframe_mode)
        {
            /* set state */
            ReadFsm_SetState(E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED);
            /*do not send data was read*/
            XDEBUG_TRACE2_0("max i frames, postponing DataWasRead");
            send_data_was_read = XFALSE;
        }
        else /* in slave mode: Send DWR only when demux queue is empty and if not already sent  */
        {
            if (IsDemuxInputQEmpty() == XTRUE)
            {
                if (!m_is_injection_done_in_slave_mode)
                {
                    XDEBUG_TRACE2_0("sending DataWasRead in slave mode");
                    data_was_read_info.processing_done = XTRUE;
                    data_was_read_info.bytes_read = 0;
                    send_data_was_read = XFALSE; /* DWR should not be sent later */
                    m_is_injection_done_in_slave_mode = true;
                    m_p_attached_src->DataWasRead(this, MS_STATUS_OK,
                                                  &data_was_read_info);
                }
                else
                {
                    XDEBUG_TRACE2_0("Got queue empty event. Not sending DataWasRead in slave mode as it was sent already");
                    send_data_was_read = XFALSE; /* DWR should not be sent later */
                }
            }
            else
            {
                XDEBUG_TRACE2_0("Got queue empty event but last injected chunk ID is not yet reported!");
                send_data_was_read = XFALSE;
            }
        }
        break;
    case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
        /* do not send data was read */
        XDEBUG_TRACE2_0("max i frames, postponing DataWasRead");
        send_data_was_read = XFALSE;

        break;

    case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:

        if (m_is_flushing_Q)
        {
            /*
              the "flush Q" callback from CDI didn't return yet, so it means
              this event arrived before the flushing. So it may be the Q is
              really empty, but it may also be that this is "fake", and we
              still have chunks in process.
              SCENARIO:
              1) poll arrived, we called CDISERVER_GetEvents.
              2) we called CDISERVER_EmptyChunksQ.
              3) events arrived, with "empty"=true, but an old chunk ID
              (it may happen if we released a tiny chunk).
              4) we shall wait for another poll, the result of the flush.
            */
            /* do not send data was read, wait for the real event. */
            send_data_was_read = XFALSE;
            XDEBUG_TRACE1_0("got a FAKE Q empty event!!");
        }
        else
        {
            /* Set state */
            ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS);
#if defined(MS_USES_ES_FILTERS)
            if(!(m_current_speed.is_key_frame))
            {
                ResumeESFiltersAfterChunkInputFlush();
            }
#endif
            /* do not send data was read, wait after the "empty buffers".  */
            send_data_was_read = XFALSE;
            /* next cleanup stage */
            EmptyVideoDecoderRateBufferAfterStep();
        }
        break;

    case E_DISPLAY_ST_ERROR:
        /* we assume the error was due to empty Q (or add chunk).
           so we already replied with DataWasRead when the error happened,
           and with processing_done. No need to re-report now. */
        send_data_was_read = XFALSE;
        XDEBUG_TRACE1_0("Too late, Q is empty, but we're in error state!");
        break;
    }

    if (send_data_was_read)
    {
        /* send data was read for the chunks that were read */
        SendDataWasRead(discard_uncompleted_chunks,
                        XFALSE, /* do not consider all data as completed */
                        XTRUE   /* modify fsm state */);
    }

XDEBUG_EXIT_POINT:

    return;

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleEmptyBuffersCommand()
/*!<
  \Description: Handles an empty buffers command event.
  This event handler will ensure that the queue is empty and will ask the cdi
  server to empty the rate buffers.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleEmptyBuffersCommand");

    DISPLAY_STEP_EVENT step_event;
    XBOOL       is_video_decoder_running;
    XBOOL       is_video_ES_filter_running;
    XBOOL       is_audio_decoder_running;
    XBOOL       is_audio_ES_filter_running;
    XBOOL       is_audio_discard_enabled;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    /* reset the step fsm so that it will wait for an initial i-frame */
    step_event.type = E_DISPLAY_STEP_EV_RESET;
    StepFsm(step_event);


    /* reset the found_stream_start_time flag, becasue we empty the buffer,
       the next injcetion will be the first */
    if (m_current_speed.is_reverse_blocks == XTRUE)
    {
	XDEBUG_TRACE1_1("setting m_smooth_rewind_heuristic_info.found_stream_start_time"
			" to false, from %s",
			XBOOL_TO_STRING(m_smooth_rewind_heuristic_info.found_stream_start_time));
	m_smooth_rewind_heuristic_info.found_stream_start_time = XFALSE;
    }

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;


	    /* E_DISPLAY_ST_ERROR: assuming we had a problem emptying the Q,
	       we'll  anyway try to empty rate buffers. TODO: shall we? */
	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_ERROR:

	    /* Clearing the history means we lose the current position. */
	    ClearReleaseHistory();

	    if (!HAS_VIDEO_COMPONENT(this) && !HAS_AUDIO_COMPONENT(this))
	    {
		/* no audio video - nothing to do - return empty buffers done  */
		/* no need to change state */
		m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_OK);
	    }
	    else /* emptying them video and/or audio */
	    {
		/* change state */
		ReadFsm_SetState(E_DISPLAY_ST_EMPTYING_RATE_BUFFERS);

		/* check which decoders are running */
		ResolveAvDevicesStatus(
		    HAS_VIDEO_COMPONENT(this),
		    HAS_AUDIO_COMPONENT(this),
		    m_current_speed.is_key_frame,
		    m_current_speed.decoding_speed,
		    m_current_speed.step_interval,
		    m_is_video_enabled,
		    m_is_audio_enabled,
		    &is_video_decoder_running,
		    &is_video_ES_filter_running,
		    &is_audio_decoder_running,
		    &is_audio_ES_filter_running,
		    &is_audio_discard_enabled);

		/* issue the empty buffesr command to the cdi server */
		EmptyBuffers(HAS_VIDEO_COMPONENT(this), /* clear video if exists */
			     is_video_decoder_running,
			     HAS_AUDIO_COMPONENT(this), /* clear audio if exists */
			     is_audio_decoder_running,
			     EmptyBuffersCallback);
	    }
	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:

	    /* Clearing the history means we loose the current position. */
	    ClearReleaseHistory();

	    /* in this state there is no data waiting for DataWasRead, so we may
	       be required to EmptyBuffers (without CancelRead before). */
	    ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);

	    m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_OK);
	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
	    /*
	      We are already emptying the buffers - just move to
	      E_DISPLAY_ST_EMPTYING_RATE_BUFFERS so that we will
	      return notification when empty is done
	    */
	    XDEBUG_WARN1_0("state=E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS, "
			   "SHOULD CLEAR RELEASE HISTORY!!!!");

            /* KTAL:
	       need to clear the release history here,
	       since there was speed/position change.
	       This state already cleaning only the rate buffers (after step)
	       but do not relate to the release history.
	    */
	    ClearReleaseHistory();

	    ReadFsm_SetState(E_DISPLAY_ST_EMPTYING_RATE_BUFFERS);
	    break;

 	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	    MS_ASSERT_ZERO("We are already emptying... - ingnoring");
	    break;

	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:

		/* This can happen if an I frame is injected but the command to render it has not come yet... */
		if (m_is_slave_iframe_mode)
		{

			/* Clearing the history means we lose the current position. */
			ClearReleaseHistory();

			if (!HAS_VIDEO_COMPONENT(this) && !HAS_AUDIO_COMPONENT(this))
			{
				/* no audio video - nothing to do - return empty buffers done  */
				/* no need to change state */
				m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_OK);
			}
			else /* emptying them video and/or audio */
			{
				/* change state */
				ReadFsm_SetState(E_DISPLAY_ST_EMPTYING_RATE_BUFFERS);

				/* check which decoders are running */
				ResolveAvDevicesStatus(
					HAS_VIDEO_COMPONENT(this),
					HAS_AUDIO_COMPONENT(this),
					m_current_speed.is_key_frame,
					m_current_speed.decoding_speed,
					m_current_speed.step_interval,
					m_is_video_enabled,
					m_is_audio_enabled,
					&is_video_decoder_running,
					&is_video_ES_filter_running,
					&is_audio_decoder_running,
					&is_audio_ES_filter_running,
					&is_audio_discard_enabled);

				/* issue the empty buffesr command to the cdi server */
				EmptyBuffers(HAS_VIDEO_COMPONENT(this), /* clear video if exists */
							 is_video_decoder_running,
							 HAS_AUDIO_COMPONENT(this), /* clear audio if exists */
							 is_audio_decoder_running,
							 EmptyBuffersCallback);
			}
		}
		else /* if not in slave mode then this command is not expected  */
		{
			/* event occured at unexpected state - report an error */
            MS_ASSERT_ZERO("Event occured at unexpected state");
		}

		break;
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
            /* event occured at unexpected state - report an error */
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_ERROR);
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleEmptyBuffersDoneEvent(_in_ MS_STATUS 	 cdi_status)
/*!<
  \Description: Handles an empty buffers done event.
  This event handler will inform the source that the buffers are not empty.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleEmptyBuffersDoneEvent");

    XBOOL        report_to_src = XFALSE;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /* on cdi error - report it (below), but get out of "emptying" state */
    MS_ASSERT(cdi_status == MS_STATUS_OK);

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

        case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:

            /* change state */
            ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);

	    /* send empty buffers done response to source */
	    report_to_src = XTRUE;
            break;

	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:

            /* change state */
            ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME);

	    /* Billy TODO this "if" comes instead of duplicating states, as we
	       do not know according to the state whether we have a delayed
	       "chunk completed", or we only emptied rate buffers, while Q was
	       already empty, AND NO CC delayed (FP arrived before the chunk
	       marked with EOKF, where we get into "MAX_RELEASED.." state */
	    if (m_num_chunks_in_q > 0)
	    {
		/*
		  we can finally clear old i-frame data and request the next one.

		  We may have uncompleted chunks in history, (due to ReadNeeded that
		  came while we were emptying Q or buffers) however, discard them.
		*/
		SendDataWasRead(XFALSE, /* discard uncompleted chunks */
				XTRUE,  /* consider all data as completed */
				XFALSE  /* NOT modify fsm state */);
	    }
	    break;

	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
            /* change state */
            ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);

	    /*
	      Send data was read for all chunks even those that were
	      flushed. This is what we do in DVB I-frames once we
	      finished flushing the rate buffers.
	    */
	    SendDataWasRead( XTRUE,  /* discard uncompleted chunks */
			     XTRUE,  /* do not consider all data as completed */
			     XFALSE  /* NOT modify fsm state */);
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
            MS_ASSERT_ZERO("Event occured at unexpected state");
            break;

	case E_DISPLAY_ST_ERROR:
	    /* we do not flush rate buffers after an error. */
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    break;
    }

    if (report_to_src)
    {
	/* inform the source that the buffers are now empty. */
	m_p_attached_src->EmptyBuffersDone(this, cdi_status);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleSetSpeedCommand(_in_  const DEST_CMD_SET_SPEED_DATA *p_data)
/*!<
  \Description: Handles a set speed event.
  This event handler will change the speed of the decoder regardless of
  the current state.
  \Parameters:
  \- p_data : pointer to the set speed data.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleSetSpeedCommand");

    DISPLAY_STEP_EVENT   step_event;

	XDEBUG_TRACE1_3("IN this=%#x handling set speed cmd, I frame time out = %d, is slave mode = %d",
					this, p_data->key_frame_display_interval, p_data->display_slave_mode) ;

    if (p_data->display_slave_mode)
    {
        m_is_slave_iframe_mode = true;
        /* Wait for decoder to start to turn on the monitor again */
        DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH);
        /* Don't want to monitor decoder events as we're not interested in */
        StopDecoderMonitoring();
    }
    else
    {
        m_is_slave_iframe_mode = false;
    }

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

    /* update the current speed */
    switch (m_state)
    {
	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_Q_FULL:
	case E_DISPLAY_ST_EMPTYING_Q:
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:

	    /* if we are currently in I-frame trick modes or in audio trick modes then
	       stop the step fsm. Stopping the step FSM must be issued before we start
	       devices in order to exit the video decoder "step decoding" state in
	       case we are still stepping. */
	    if (m_current_speed.is_key_frame &&
		(m_is_video_enabled ||
		 (m_is_audio_enabled && !HAS_VIDEO_COMPONENT(this))))
	    {
		XDEBUG_TRACE1_0("stopping step FSM");
		step_event.type = E_DISPLAY_STEP_EV_STOP;
		StepFsm(step_event);
	    }

	    /* change the speed to the given speed */
	    UpdateAvDevicesStatus(
		p_data->p_item->GetXconnection(),
		p_data->is_key_frame,
				  p_data->is_reverse_blocks,
				  p_data->speed,
				  p_data->key_frame_display_interval,
				  m_is_video_enabled,
				  m_is_audio_enabled);

	    /* if we are going into I-frame trick modes or
	       if we are going into audio trick modes then
	       start the step fsm */
	    if (p_data->is_key_frame &&
		(m_is_video_enabled ||
		 (m_is_audio_enabled && !HAS_VIDEO_COMPONENT(this))))

	    {
		XDEBUG_TRACE1_0("starting step FSM");
		/* if we are going into I-frame trick modes - start the step fsm */
		step_event.type = E_DISPLAY_STEP_EV_START;
		step_event.u.step_start_data.step_interval = p_data->key_frame_display_interval;
		StepFsm(step_event);
	    }
	    break;

	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
	    /*
	      the transition controller takes care of sending speed command
	      when the display is ready, i.e. we expect "halt streaming"
	      (= cancel read + empty buffers) first when switching from
	      i-frames to smooth. TODO: need to reply with error.
	    */
	    MS_ASSERT_ZERO("Not changing Speed while running in i-frames mode!! ");
	    break;

	case E_DISPLAY_ST_ERROR:
	    /* ignore - we are waiting to be closed! */
	    MS_ASSERT_ZERO("Not changing Speed after a fatal error!! ");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReadFsm_HandleStepCompleted()
/*!<
  \Description: Informs the source of that the i-frame was proccessed if
  by now it has been processed.
  In any case leaves the MAX_I_FRAMES_RELEASED state.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleStepCompleted");

    XBOOL                dvb = XFALSE;
    SRC_CMD              frame_processed_cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    dvb = m_last_i_frame_was_dvb;

    /* if no decoders, we should not be here */
    MS_XERR_AB(m_is_video_enabled || m_is_audio_enabled);

    /* if in i-frame mode, send frame decoded command to previuos filters */
    if (m_current_speed.is_key_frame)
    {
	frame_processed_cmd.tag = E_SRC_CMD_FRAME_PROCESSED_TAG;
	frame_processed_cmd.data.frame_processed_data.i_frame_id =
	    m_last_i_frame_id;

	m_p_attached_src->Command(this, &frame_processed_cmd);
    }

    MS_ASSERT((m_state > E_DISPLAY_ST_INVALID) &&
	      (m_state < E_DISPLAY_ST_LAST));

	/* TBD: think of handling for slave mode entirely differently here, outside of the switch case.  */

    switch (m_state)
    {
 	case E_DISPLAY_ST_INVALID:
	case E_DISPLAY_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	    /* DVB - we have to cleanup the rest of data of old i-frame */
	    if (dvb)
	    {
			/* change state */
			ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS);

			EmptyVideoDecoderRateBufferAfterStep();
	    }
	    /* non-dvb (i.e. I-Frame data alone is passed): nothing to do. */
	    break;

	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DISPLAY_ST_Q_FULL:
	    /* DVB - we have to cleanup the rest of data of old i-frame */
	    if (dvb)
	    {
			/* change state */
			ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q);
			FlushChunkInputQ();
	    }
	    /* non-dvb (i.e. I-Frame data alone is passed): nothing to do. */
	    break;

	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:

	    /* DVB - we have to cleanup the rest of data, it is unnecessary. */
	    if (dvb)
	    {
			/* change state */
			ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q);
			FlushChunkInputQ();
	    }

	    /* non DVB: determine what state we go to, depending on Q status */
	    else
	    {
			if (IsChunkInputQFull())
			{
				/* change state */
				ReadFsm_SetState(E_DISPLAY_ST_Q_FULL);
			}
			else
			{
				if (!m_is_slave_iframe_mode)
				{
					/* change state */
					ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q);
					/* Request more data from the source. If we are in slave I frame mode then
					   the upstream filter will push data when it is available and this filter need
					   not request for more data */
					RequestMoreDataFromSource();
				}
				else
				{
					if (IsDemuxInputQEmpty())
					{
						m_num_chunks_in_q = 0;
						ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);
					}
					else
					{
						ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q);
					}
				}
			}
			break;

		case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
			/* we have in history some completed, unreported chunks, but we
			   shall check whether the Q is really empty or there are also
			   released and NOT completed chunks.*/
			if (dvb)
			{
				/* Q empty - we can empty rate buffers */
				if (IsDemuxInputQEmpty())
				{
					/* change state */
					ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS);

					EmptyVideoDecoderRateBufferAfterStep();

				}
				/* Q not empty - empty Q. */
				else
				{
					/* change state */
					ReadFsm_SetState(E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q);
					FlushChunkInputQ();
				}
			}
			/* non DVB: we are done with this IFrame. We can report chunks,
			   and receive next Frame. IFrames counter was decreased before. */
			else
			{
				if (!m_is_slave_iframe_mode)
				{
					/* we can report the completed chunks. State changed in there */
					SendDataWasRead (XFALSE, /* NOT discard uncompleted chunks */
									 XFALSE, /* do not consider all data as completed */
									 XTRUE   /* modify fsm state */);
				}
				else
				{
					XDEBUG_TRACE1_0("IN slave mode, received step completed event, going to wait read state");

					m_num_chunks_in_q = 0;
					ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);
				}
			}
			break;


		case E_DISPLAY_ST_EMPTYING_Q:
		case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
		case E_DISPLAY_ST_ERROR:
		case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
			/* ignore, "cancel read" arrived before FP, no need for FP
			   anymore  (or on error, DataWasRead was already issued) */
			break;

		case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
		case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
		case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
            /* event occured at unexpected state */
            MS_ASSERT_ZERO("Event occured at unexpected state");
            break;
		}
	}
XDEBUG_EXIT_POINT:

    return;
}


/*<<<<<<<<<<<<<<<< state machine of the stepping mechanism >>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm(_in_ DISPLAY_STEP_EVENT    event)
/*!<
  \Description: Change the speed by starting/stopping/stepping as needed.
  \Parameters:
  \- event : The event for the state machine.
  Returns: None.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm");

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s",
		    this,
		    DisplayStepEventTypeToString(event.type),
		    DisplayStepStateToString(m_step_state));

    MS_ASSERT((event.type > E_DISPLAY_STEP_EV_INVALID) &&
	      (event.type < E_DISPLAY_STEP_EV_LAST));

    /* dispatch the event to the event handler */
    switch (event.type)
    {
	case E_DISPLAY_STEP_EV_START:
	    StepFsm_HandleStartEvent(event.u.step_start_data.step_interval);
	    break;

	case E_DISPLAY_STEP_EV_RESET:
	    StepFsm_HandleResetEvent();
	    break;

	case E_DISPLAY_STEP_EV_STOP:
	    StepFsm_HandleStopEvent();
	    break;

	case E_DISPLAY_STEP_EV_I_FRAME_RELEASED:
	    StepFsm_HandleIFrameReleasedEvent();
	    break;

	case E_DISPLAY_STEP_EV_FRAME_DECODED:
	    StepFsm_HandleFrameDecodedEvent();
	    break;

	case E_DISPLAY_STEP_EV_FRAME_DECODED_TIMEOUT:
	    StepFsm_HandleFrameDecodedTimeoutEvent();
	    break;

	case E_DISPLAY_STEP_EV_SLEEP_DONE:
	    StepFsm_HandleSleepDoneEvent();
	    break;

	case E_DISPLAY_STEP_EV_MISSING_I_FRAME_TIMER_TICK:
	    StepFsm_HandleMissingIFrameTimerTick();
	    break;

	case E_DISPLAY_STEP_EV_INVALID:
	case E_DISPLAY_STEP_EV_LAST:
	    MS_ASSERT_ZERO("Illegal event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_SetState(_in_ DISPLAY_STEP_STATE     new_state)
/*!<
  \Description: Change the speed by starting/stopping/stepping as needed.
  \Parameters:
  \- new_state : The new state of the step fsm
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_SetState");

    XDEBUG_TRACE2_2("Changing state in step fsm from %s to %s",
		    DisplayStepStateToString(m_step_state),
		    DisplayStepStateToString(new_state));

    m_step_state = new_state;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleStartEvent(_in_ XULONG          step_interval)
/*!<
  \Description: Start the stepping mechanism. Is started when entering
  I-frame trick modes. In case we go from I-frame to different I-frame trick
  modes, the fsm should recieve stop for the previous mode and start for the
  new mode
  \Parameters:
  \- step_interval : The required time differene between two I-frames.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleStartEvent");

    MS_STATUS  ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_1("IN this=%#x", this);

    /* if running with no decoders - we should not be here */
    MS_XERR_AB(m_is_video_enabled ||  m_is_audio_enabled);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_IDLE:
	    /* remember the step interval */
	    m_step_interval = step_interval;

	    /* if we want to wait for frame decoded events, poll on the device */
	    if ((MSFeatureUseVideoDecoderEvents == XTRUE) && HAS_VIDEO_COMPONENT(this))
	    {
		/* susbsribe to video decoder frame decoded event */
		ms_status = RegisterVideoDecoderEvents(VIDEO_DECODER_EVENT_FRAME_DECODED);

		if (ms_status != MS_STATUS_OK)
		{
		    MS_ASSERT_ZERO("Failed to register video decoder event "
				   "FRAME_DECODED!");
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		}

	    } /* MSFeatureUseVideoDecoderEvents == XTRUE */

        /* if we can step - otherwise wait for first I-frame */
        if (m_num_i_frames_released > 0)
        {
            StepFsm_SetState(E_DISPLAY_STEP_ST_STEPPING);
            PerformStep(XTRUE);
        }
        else
        {
            if  (!m_is_slave_iframe_mode)
            {
                /* CQ661261: consider this case similar to missing I-frame.
                   set a timer, so that if the first I-frame never arrives, or
                   it arrives too late, DEST_FINISHED_CONSUMING_DATA will be raised. */
                XDEBUG_TRACE2_0("Start StepFsm when no I-frames released.");

                m_missing_I_frame_starvation_timer.Set(DecoderEventMonitorDelay);
            }
            /* set the first I-frame flag, so when I-frames arrives
               we know to reset the frames clock */
            m_is_first_i_frame = XTRUE;

            StepFsm_SetState(E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME);
        }
	    break;

	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	case E_DISPLAY_STEP_ST_SLEEPING:
	case E_DISPLAY_STEP_ST_STEPPING:
	    MS_ASSERT_ZERO("We already started the step machine - ignoring");
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleResetEvent()
/*!<
  \Description: Resets the stepping mechanism. Should be called whenever we
  interrupt the current i-frame streaming (for example, changing position
  during i-frame trick modes or before switching to smooth
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleResetEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_STEPPING:
	case E_DISPLAY_STEP_ST_SLEEPING:
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
        if (m_step_state == E_DISPLAY_STEP_ST_STEPPING)
        {
            /* Recover, as we are stepping and no reply (FD) was received yet.*/
            FinishStep(XFALSE);

            /* FD timeout is running too */
            m_frame_decoded_timeout_timer.Cancel();
        }
        if (m_step_state == E_DISPLAY_STEP_ST_SLEEPING)
        {
            /* cancel the timer */
            m_sleep_timer.Cancel();
        }
        if (m_step_state == E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME)
        {
            /* cancel the timer if it's set */
            if (m_missing_I_frame_starvation_timer.IsSet() == XTRUE)
            {
                m_missing_I_frame_starvation_timer.Cancel();
            }
        }

        /* clear num i-frames released */
        m_num_i_frames_released = 0;

        m_is_first_i_frame = XTRUE;

        /* CQ661261: set missing I-frame timer, so that if the first
           I-frame never arrives, DEST_FINISHED_CONSUMING_DATA will be
           raised. */
        if (!m_is_slave_iframe_mode)
        {
            m_missing_I_frame_starvation_timer.Set(DecoderEventMonitorDelay);
        }
        /* wait for initial i-frame before we continue */
        StepFsm_SetState( E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME);
        break;

	case E_DISPLAY_STEP_ST_IDLE:
	    /* ignore */
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleStopEvent()
/*!<
  \Description: Stops the stepping mechanism. Should be called whenever we
  stop the current i-frame trick modes, even if going to a different i-frame
  trick mode speed.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleStopEvent");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_STEPPING:
	case E_DISPLAY_STEP_ST_SLEEPING:
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
        if (m_step_state == E_DISPLAY_STEP_ST_STEPPING)
        {
            /* Recover, as we are stepping and no reply (FD) was received yet.*/
            FinishStep(XFALSE);

            /* FP timeout is running too */

            if (m_frame_decoded_timeout_timer.IsSet() == XTRUE)
            {
                m_frame_decoded_timeout_timer.Cancel();
            }
        }
        if (m_step_state == E_DISPLAY_STEP_ST_SLEEPING)
        {
            /* cancel the timer */
            m_sleep_timer.Cancel();
        }
        if (m_step_state == E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME)
        {
            /* cancel the timer */
            if (m_missing_I_frame_starvation_timer.IsSet() == XTRUE)
            {
                m_missing_I_frame_starvation_timer.Cancel();
            }
        }

        /* clear num i-frames released */
        m_num_i_frames_released = 0;
        m_is_first_i_frame = XFALSE;

        /* if we were waiting for frame decoded events, cancel it*/
        if ((MSFeatureUseVideoDecoderEvents == XTRUE) && HAS_VIDEO_COMPONENT(this))
        {

            /* unsubscribe to frame decoded event */
            ms_status = UnregisterVideoDecoderEvents(VIDEO_DECODER_EVENT_FRAME_DECODED);

            if (ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Failed to unregister video decoder event "
                               "VIDEO_DECODER_EVENT_FRAME_DECODED!");
            }

        } /* MSFeatureUseVideoDecoderEvents == XTRUE */

        StepFsm_SetState(E_DISPLAY_STEP_ST_IDLE);

        break;

	case E_DISPLAY_STEP_ST_IDLE:
	    /*
	      KTAL:
	      @hack
	      We can have a scenario where we stop the Step FSM twice,
	      if we stopped playback on I-frame TM scenario. The MW is
	      calling:
	      - stop video
	      cause the first stop to the step fsm.
	      - disable video
	      close the video decoder, so HAS_VIDEO_COMPONENT is false
	      - stop audio
	      cause the second stop to the step FSM, cause we do not know if
	      we're stopping audio I-frame TM or we just stopping the audio
	      after stopping the video.

	      Note: the correct fix is to call UpdateAvDevices function also
	      at ConfigComponent(), and do assert here if stop was called twice.
	    */
	    XDEBUG_WARN1_0("Step machine is already stopped - ignoring");
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleIFrameReleasedEvent()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleIFrameReleasedEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:

        /* cancel the starvaction timer */
        if (m_missing_I_frame_starvation_timer.IsSet() == XTRUE)
        {
            m_missing_I_frame_starvation_timer.Cancel();
        }

        if ((m_is_first_i_frame == XTRUE) || (m_is_slave_iframe_mode == XTRUE))
        {
            m_is_first_i_frame = XFALSE;

            /* perform the step */
            StepFsm_SetState(E_DISPLAY_STEP_ST_STEPPING);

            PerformStep(XTRUE);
        }
        else
        {
            /* will either try to recover or try to catch up */
            ContinueToNextStep();
        }
	    break;

 	case E_DISPLAY_STEP_ST_IDLE:
	case E_DISPLAY_STEP_ST_STEPPING:
	case E_DISPLAY_STEP_ST_SLEEPING:
	    /* event ignored in all other states, as i-frames may be
	       released to demux while stepping or even before. */
            break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleFrameDecodedEvent()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleFrameDecodedEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_STEPPING:

	    /* No timeout - cancel timeout timer */
	    m_frame_decoded_timeout_timer.Cancel();

	    /*
	      cleanup after frame decoded -
	      decrement num_i_frames_released, report to read FSM...
	    */
	    FinishStep(XTRUE);

	    /*
	      Continue to next step - will either step or sleep until next step
	    */
		if (!m_is_slave_iframe_mode)
		{
			ContinueToNextStep();
		}
		else
		{
			XDEBUG_TRACE1_0("IN slave I frame mode not continuing the sequence");
			StepFsm_SetState(E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME);
		}
 	    break;

 	case E_DISPLAY_STEP_ST_IDLE:
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	case E_DISPLAY_STEP_ST_SLEEPING:
	    /*
	      we exit stepping state when FP is received, and otherwise,
	      we recover by stopping decoder. However, the FP might have been
	      on its way when we changed states. So we might receive it now.
	    */
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;

    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleFrameDecodedTimeoutEvent()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleFrameDecodedTimeoutEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_STEPPING:
	    XDEBUG_WARN1_0("No frame decoded event - recovering");

	    /*
	      no frame decoded event - RECOVER, decrement
	      num_i_frames_released, report to read FSM...
	    */
	    FinishStep(XFALSE);


	    /*
	      Continue to next step - will either step or wait for next step
	    */
		if (!m_is_slave_iframe_mode)
		{
			ContinueToNextStep();
		}
		else
		{
			XDEBUG_TRACE1_0("IN slave I frame mode not continuing the sequence");
			StepFsm_SetState(E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME);
		}

	    break;

 	case E_DISPLAY_STEP_ST_IDLE:
        case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	case E_DISPLAY_STEP_ST_SLEEPING:
	    MS_ASSERT_ZERO("Timeout event should only arrive in "
			   "stepping state");
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;

    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleSleepDoneEvent()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleSleepDoneEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_SLEEPING:
        if (!m_is_slave_iframe_mode)
        {
            ContinueToNextStep();
        }
        else
        {
            XDEBUG_TRACE1_0("IN slave I frame mode not continuing the sequence");
        }
        break;

	case E_DISPLAY_STEP_ST_STEPPING:
	case E_DISPLAY_STEP_ST_IDLE:
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	    MS_ASSERT_ZERO("Sleep done event in an unexpected state!");
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;

    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StepFsm_HandleMissingIFrameTimerTick()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StepFsm_HandleMissingIFrameTimerTick");

    SRC_CMD cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_step_state > E_DISPLAY_STEP_ST_INVALID) &&
	      (m_step_state < E_DISPLAY_STEP_ST_LAST));

    switch (m_step_state)
    {
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	    /* start starvation timer again */
	    m_missing_I_frame_starvation_timer.Set(DecoderEventMonitorDelay);

	    XDEBUG_WARN1_0(
		"-MS_DISPLAY- Timer ticked - Still missing I-frame in trick modes. "
		"Raise DEST_FINISHED_CONSUMING_DATA.");

	    /*
	      send the the finished consuming data evebt again - this may
	      trigger EOF notification to client
	    */
	    cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
	    m_p_attached_src->Command(this, &cmd);
	    break;

        case E_DISPLAY_STEP_ST_STEPPING:
	case E_DISPLAY_STEP_ST_IDLE:
	case E_DISPLAY_STEP_ST_SLEEPING:
	    MS_ASSERT_ZERO("Sleep done event in an unexpected state!");
	    break;

	case E_DISPLAY_STEP_ST_INVALID:
 	case E_DISPLAY_STEP_ST_LAST:
	    MS_ASSERT_ZERO("Step event occured at illegal state");
	    break;

    }
}

/* state machine of the jitter buffer mechanism */
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm(_in_ DISPLAY_JITTER_EVENT   *p_event)
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_event: Pointer to event.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm");

    XDEBUG_TRACE1_3("IN this= %p received event %s at state %s",
		    this,
		    DisplayJitterEventTypeToString(p_event->type),
		    DisplayJitterStateToString(m_jitter_state));

    MS_ASSERT((p_event->type > E_DISPLAY_JITTER_EV_INVALID) &&
	      (p_event->type < E_DISPLAY_JITTER_EV_LAST));

    /* dispatch the event to the event handler */
    switch (p_event->type)
    {
	case E_DISPLAY_JITTER_EV_START_DECODER:
	    JitterFsm_HandleStartDecoderEvent(&p_event->u.start_decoder_data);
	    break;

	case E_DISPLAY_JITTER_EV_STOP_DECODER:
	    JitterFsm_HandleStopDecoderEvent(&p_event->u.stop_decoder_data);
	    break;

	case E_DISPLAY_JITTER_EV_TIMER_EXPIRED:
	    JitterFsm_HandleTimerExpiredEvent();
	    break;

	case E_DISPLAY_JITTER_EV_EMPTY_BUFFERS:
	    JitterFsm_HandleEmptyBuffersEvent(&p_event->u.empty_buffers_data);
	    break;

	case E_DISPLAY_JITTER_EV_INVALID:
	case E_DISPLAY_JITTER_EV_LAST:
	    MS_ASSERT_ZERO("Illegal Event");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm_SetState(_in_ DISPLAY_JITTER_STATE   new_state)
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_event: Pointer to event.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm_SetState");

    XDEBUG_TRACE1_2("Changing state in jitter fsm from %s to %s",
		    DisplayJitterStateToString(m_jitter_state),
		    DisplayJitterStateToString(new_state));
    m_jitter_state = new_state;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm_HandleStartDecoderEvent(_in_ const START_DECODER_DATA 	*p_start_data)
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_start_data: Pointer to event data
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm_HandleStartDecoderEvent");

    XDEBUG_TRACE1_1("received event at state %s",
		    DisplayJitterStateToString(m_jitter_state));

    switch(m_jitter_state)
    {
	case E_DISPLAY_JITTER_ST_IDLE:
	    if (m_initial_buffering_time_left > 0)
		/* need to buffer up more time */
	    {
		JitterFsm_SetState(E_DISPLAY_JITTER_ST_INITIAL_BUFFERING);
		/* raise flags for each decoder so that we remember which have
		   need to be started */
		RaiseDecoderStartedFlags(
		    p_start_data->is_video, p_start_data->is_audio);
		/* setup timer */
		SetInitialBufferingTimer();
	    }
	    else   /* buffering time is up, can start decoder */
	    {
		JitterFsm_SetState(E_DISPLAY_JITTER_ST_DECODER_RUNNING);
		/* starts video and/or audio decoders */
		StartDecodersInternal(
		    m_current_xcon,
		    p_start_data->is_video,
		    p_start_data->is_audio);
		/* raise flags for each decoder so that we remember which have
		   been started */
		RaiseDecoderStartedFlags(
		    p_start_data->is_video, p_start_data->is_audio);
	    }
	    break;

	case E_DISPLAY_JITTER_ST_INITIAL_BUFFERING:
	    /* raise flags for each decoder that should be running, but don't
	       start them yet */
	    RaiseDecoderStartedFlags(
		p_start_data->is_video, p_start_data->is_audio);
	    break;

	case E_DISPLAY_JITTER_ST_DECODER_RUNNING:
	    /* starts video and/or audio decoders */
	    StartDecodersInternal(
		m_current_xcon,
		p_start_data->is_video,
		p_start_data->is_audio);
	    /* raise flags for each decoder so that we remember which have
	       been started */
	    RaiseDecoderStartedFlags(
		p_start_data->is_video, p_start_data->is_audio);
	    break;

	case E_DISPLAY_JITTER_ST_INVALID:
	case E_DISPLAY_JITTER_ST_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SetInitialBufferingTimer()
/*!<
  \Description: sets the timer object to tick when the initial buffering
  time is up.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetInitialBufferingTimer");
    /* keep record of time that timer was set */
    m_initial_buffering_begin_time = MS_PORT_GetTimeInMilli();

    XDEBUG_TRACE1_1("setting timer for %u milliseconds",
		    m_initial_buffering_time_left);

    /* set timer for time left */
    m_initial_buffering_timer.Set(m_initial_buffering_time_left);
}

/*---------------------------------------------------------------------------*/
void MSCPP::DISPLAY_FILTER::StartDecoders(
    _in_ XCONNECTION     xcon,
    _in_ XBOOL 		 start_video_decoder,
    _in_ XBOOL 		 start_audio_decoder)
/*!<
  \Description: Sends event to jitter fsm to start decoders.
  \Parameters:
  \- xcon               : The xconnection that identifies the device
  \- start_video_decoder: XTRUE if video should be started
  \- start_audio_decoder: XTRUE if audio should be started
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StartDecoders");
    DISPLAY_JITTER_EVENT jitter_event;

    XDEBUG_TRACE1_2("start_video_decoder = %s, "
		    "start_audio_decoder = %s",
		    XBOOL_TO_STRING(start_video_decoder),
		    XBOOL_TO_STRING(start_audio_decoder));

    if (m_enable_jitter_buffer == XTRUE)
    {
	/* send event to fsm */
	jitter_event.type = E_DISPLAY_JITTER_EV_START_DECODER;
	jitter_event.u.start_decoder_data.is_video = start_video_decoder;
	jitter_event.u.start_decoder_data.is_audio = start_audio_decoder;
	JitterFsm(&jitter_event);
    }
    else /* bypass jitter fsm, call the function directly */
    {
	StartDecodersInternal(
	    xcon,
	    start_video_decoder,
	    start_audio_decoder);
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::DISPLAY_FILTER::StartDecodersInternal(
    _in_ XCONNECTION     xcon,
    _in_ XBOOL 		 start_video_decoder,
						  _in_ XBOOL 		 start_audio_decoder)
/*!<
  \Description: start the video and/or audio decoders
  \Parameters:
  \- start_video_decoder: XTRUE if video should be started
  \- start_audio_decoder: XTRUE if audio should be started
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StartDecodersInternal");

    XDEBUG_TRACE1_3(
	"xcon = %d, "
	"start_video_decoder = %s, "
		    "start_audio_decoder = %s",
	xcon,
		    XBOOL_TO_STRING(start_video_decoder),
		    XBOOL_TO_STRING(start_audio_decoder));

    /* start the decoders via cdi server */
    CDISERVER_StartDecoders(
	xcon,
	start_video_decoder, /* start video decoder */
	m_video_decoder_fd,
	start_audio_decoder, /* do not start audio decoder */
	m_audio_decoder_fd,
	XFALSE, /* subtitles in normal playback are not handled by MS */
	-1,     /* N/A */
	StartDecodersCallback,
	this);
}

/*---------------------------------------------------------------------------*/
void MSCPP::DISPLAY_FILTER::StopDecoders(
    _in_ XCONNECTION xcon,
    _in_ XBOOL stop_video_decoder,
					 _in_ XBOOL ignore_video_failure,
					 _in_ XBOOL stop_audio_decoder,
					 _in_ XBOOL ignore_audio_failure)

/*!<
  \Description: Sends event to jitter fsm to stop decoders.
  \Parameters:
  \- xcon: the xcon that identifies the device
  \- stop_video_decoder: XTRUE if video should be started
  \- ignore_video_failure: XTRUE if failure to stop decoder should not be allowed
  \- stop_audio_decoder: XTRUE if audio should be started
  \- ignore_audio_failure: XTRUE if failure to stop decoder should not be allowed
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopDecoders");
    DISPLAY_JITTER_EVENT jitter_event;

    XDEBUG_TRACE1_2("stop_video_decoder = %s, "
		    "stop_audio_decoder = %s",
		    XBOOL_TO_STRING(stop_video_decoder),
		    XBOOL_TO_STRING(stop_audio_decoder));

    if (m_enable_jitter_buffer == XTRUE) /* go via jitter fsm */
    {
	/* send event to fsm */
	jitter_event.type = E_DISPLAY_JITTER_EV_STOP_DECODER;
	jitter_event.u.stop_decoder_data.is_video = stop_video_decoder;
	jitter_event.u.stop_decoder_data.ignore_video_failure = ignore_video_failure;
	jitter_event.u.stop_decoder_data.is_audio = stop_audio_decoder;
	jitter_event.u.stop_decoder_data.ignore_audio_failure = ignore_audio_failure;
	JitterFsm(&jitter_event);
    }
    else /* bypass jitter fsm, call the function directly */
    {
	StopDecodersInternal(
	    xcon,
	    stop_video_decoder, ignore_video_failure,
			     stop_audio_decoder, ignore_audio_failure);
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::DISPLAY_FILTER::StopDecodersInternal(
    _in_ XCONNECTION xcon,
    _in_ XBOOL stop_video_decoder,
						 _in_ XBOOL ignore_video_failure,
						 _in_ XBOOL stop_audio_decoder,
						 _in_ XBOOL ignore_audio_failure)

/*!<
  \Description: stop the video and/or audio decoders
  \Parameters:
  \- xcon: the xconnection on which to perform stop
  \- stop_video_decoder: XTRUE if video should be started
  \- ignore_video_failure: XTRUE if failure to stop decoder should not be allowed
  \- stop_audio_decoder: XTRUE if audio should be started
  \- ignore_audio_failure: XTRUE if failure to stop decoder should not be allowed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopDecodersInternal");

    XDEBUG_TRACE1_3(
	"xcon = %d, "
	"stop_video_decoder = %s, "
		    "stop_audio_decoder = %s",
	xcon,
		    XBOOL_TO_STRING(stop_video_decoder),
		    XBOOL_TO_STRING(stop_audio_decoder));

    /* stop the decoders */
    CDISERVER_StopDecoders(
	xcon,
	stop_video_decoder,
	m_video_decoder_fd,
	ignore_video_failure,	 /* ignore failure */
	stop_audio_decoder,          /* stop audio dec */
	m_audio_decoder_fd,	 /* audio dec fd   */
	ignore_audio_failure,	 /* ignore failure */
	XFALSE, /* subtitles in normal playback are not handled by MS */
	-1,     /* N/A */
	XTRUE,  /* N/A */
	StopDecodersCallback,
	this);
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyBuffers(
    _in_  XBOOL                 empty_video_rate_buffer,
    _in_  XBOOL                 stop_video_decoder,
    _in_  XBOOL                 empty_audio_rate_buffer,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  CDI_SERVER_NFY_FUNC   p_func)

/*!<
  \Description: Sends event to jitter fsm to empty buffers.
  \Parameters:
  \- empty_video_rate_buffer: XTRUE if video buffer should be emptied
  \- stop_video_decoder: XTRUE if video decoder is currently running,
  this is only used when jitter fsm is not.
  \- empty_audio_rate_buffer: XTRUE if audio buffer should be emptied
  \- stop_audio_decoder: XTRUE if audio decoder is currently running,
  this is only used when jitter fsm is not.
  \- p_func: callback function to be called when operation has completed
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffers");
    DISPLAY_JITTER_EVENT jitter_event;

    XDEBUG_TRACE1_2("empty_video_rate_buffer = %s, "
		    "empty_audio_rate_buffer = %s",
		    XBOOL_TO_STRING(empty_video_rate_buffer),
		    XBOOL_TO_STRING(empty_audio_rate_buffer));

    if (m_enable_jitter_buffer == XTRUE)
    {
	/* send event to fsm */
	jitter_event.type = E_DISPLAY_JITTER_EV_EMPTY_BUFFERS;
	jitter_event.u.empty_buffers_data.empty_video_rate_buffer =
	    empty_video_rate_buffer;
	jitter_event.u.empty_buffers_data.empty_audio_rate_buffer =
	    empty_audio_rate_buffer;
	jitter_event.u.empty_buffers_data.p_func = p_func;
	JitterFsm(&jitter_event);
    }
    else /* bypass jitter fsm, call the function directly */
    {
	EmptyBuffersInternal(empty_video_rate_buffer,
			     stop_video_decoder,
			     empty_audio_rate_buffer,
			     stop_audio_decoder,
			     p_func);
    }

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyBuffersInternal(
    _in_  XBOOL                 empty_video_rate_buffer,
    _in_  XBOOL                 stop_video_decoder,
    _in_  XBOOL                 empty_audio_rate_buffer,
    _in_  XBOOL                 stop_audio_decoder,
    _in_  CDI_SERVER_NFY_FUNC   p_func)

/*!<
  \Description: empties the video and/or audio rate buffers, stopping/starting
  decoders if needed.
  \Parameters:
  \- empty_video_rate_buffer: XTRUE if video buffer should be emptied
  \- stop_video_decoder: XTRUE if video decoder needs to be stopped for flush
  \- empty_audio_rate_buffer: XTRUE if audio buffer should be emptied
  \- stop_audio_decoder: XTRUE if audio decoder needs to be stopped for flush
  \- p_func: callback function to be called when operation has completed
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersInternal");

    XDEBUG_TRACE1_4("empty_video_rate_buffer = %s, "
		    "stop_video_decoder = %s, "
		    "empty_audio_rate_buffer = %s, "
		    "stop_audio_decoder = %s",
		    XBOOL_TO_STRING(empty_video_rate_buffer),
		    XBOOL_TO_STRING(stop_video_decoder),
		    XBOOL_TO_STRING(empty_audio_rate_buffer),
		    XBOOL_TO_STRING(stop_audio_decoder));

    /* reset num_i_frames_released counter */
    m_num_i_frames_released = 0;

    /* flush the buffers */
    CDISERVER_EmptyBuffers(
	m_current_xcon,
	empty_video_rate_buffer, /* clear video if exists */
	stop_video_decoder, /* stop video decoder if running */
	m_video_decoder_fd,
	empty_audio_rate_buffer, /* clear audio if exists */
	stop_audio_decoder, /* stop audio decoder if running */
	m_audio_decoder_fd,
	XFALSE, /* subtitles in normal playback are not handled by MS */
	XFALSE, /* N/A */
	-1,     /* N/A */
	p_func,
	this);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::RaiseDecoderStartedFlags(_in_ XBOOL is_video,
						     _in_ XBOOL is_audio)
/*!<
  \Description: raises the video and/or audio started flags
  \Parameters:
  \- is_video: XTRUE if video should be started
  \- is_audio: XTRUE if audio should be started
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseDecoderStartedFlags");

    XDEBUG_TRACE1_2("is_video = %s, "
		    "is_audio = %s",
		    XBOOL_TO_STRING(is_video),
		    XBOOL_TO_STRING(is_audio));

    /* raise video flag if needed */
    if (is_video == XTRUE)
    {
	MS_ASSERT(m_should_video_decoder_be_started == XFALSE);
	m_should_video_decoder_be_started = XTRUE;
    }

    /* raise audio flag if needed */
    if (is_audio == XTRUE)
    {
	MS_ASSERT(m_should_audio_decoder_be_started == XFALSE);
	m_should_audio_decoder_be_started = XTRUE;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm_HandleStopDecoderEvent(_in_ const STOP_DECODER_DATA 	*p_stop_data)
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_stop: Pointer to event data.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm_HandleStopDecoderEvent");

    uint32_t decoder_running_time;
    uint32_t current_time = MS_PORT_GetTimeInMilli();

    XDEBUG_TRACE1_1("received event at state %s",
		    DisplayJitterStateToString(m_jitter_state));

    switch(m_jitter_state)
    {
	case E_DISPLAY_JITTER_ST_IDLE:
	    if ((p_stop_data->is_video &&
		 (p_stop_data->ignore_video_failure == XFALSE)) ||
		(p_stop_data->is_audio &&
		 (p_stop_data->ignore_audio_failure == XFALSE)))
	    {
		MS_ASSERT_ZERO("didn't expect this event in idle state");
	    }
	    break;

	case E_DISPLAY_JITTER_ST_INITIAL_BUFFERING:
	    /* lower the decoder flag */
	    LowerDecoderStartedFlags(
		p_stop_data->is_video,
		p_stop_data->is_audio);
	    /* if both decoders are stopped, go back to idle state */
	    if ((m_should_video_decoder_be_started == XFALSE) &&
		(m_should_audio_decoder_be_started == XFALSE))
	    {
		JitterFsm_SetState(E_DISPLAY_JITTER_ST_IDLE);
	    }
	    /* update time left for timer */
	    if (current_time <
		m_initial_buffering_begin_time) /* wraparound */
	    {
		decoder_running_time = (uint32_t)
		    ((UINT32_MAX - m_initial_buffering_begin_time) +
		     current_time);
	    }
	    else
	    {
		decoder_running_time =
		    current_time - m_initial_buffering_begin_time;
	    }
	    /* assert that time wasn't supposed to expire */
	    MS_ASSERT(decoder_running_time <=
		      m_initial_buffering_time_left);

	    m_initial_buffering_time_left -= decoder_running_time;
	    break;

	case E_DISPLAY_JITTER_ST_DECODER_RUNNING:
	    /* stop the video and/or audio decoders */
	    StopDecodersInternal(
		m_current_xcon,
		p_stop_data->is_video, p_stop_data->ignore_video_failure,
				 p_stop_data->is_audio, p_stop_data->ignore_audio_failure);
	    /* lower the decoder flag */
	    LowerDecoderStartedFlags(
		p_stop_data->is_video, p_stop_data->is_audio);
	    /* if both decoders are stopped, go back to idle state */
	    if ((m_should_video_decoder_be_started == XFALSE) &&
		(m_should_audio_decoder_be_started == XFALSE))
	    {
		JitterFsm_SetState(E_DISPLAY_JITTER_ST_IDLE);
	    }
	    break;

	case E_DISPLAY_JITTER_ST_INVALID:
	case E_DISPLAY_JITTER_ST_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::LowerDecoderStartedFlags(_in_ XBOOL is_video,
						     _in_ XBOOL is_audio)
/*!<
  \Description: lowers the video and/or audio started flags
  \Parameters:
  \- is_video: XTRUE if video should be started
  \- is_audio: XTRUE if audio should be started
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("LowerDecoderStartedFlags");

    XDEBUG_TRACE1_2("is_video = %s, "
		    "is_audio = %s",
		    XBOOL_TO_STRING(is_video),
		    XBOOL_TO_STRING(is_audio));

    /* lower video flag if needed */
    if (is_video == XTRUE)
    {
	MS_ASSERT(m_should_video_decoder_be_started == XTRUE);
	m_should_video_decoder_be_started = XFALSE;
    }

    /* lower audio flag if needed */
    if (is_audio == XTRUE)
    {
	MS_ASSERT(m_should_audio_decoder_be_started == XTRUE);
	m_should_audio_decoder_be_started = XFALSE;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm_HandleTimerExpiredEvent()
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_event: Pointer to event.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm_HandleTimerExpiredEvent");

    XDEBUG_TRACE1_2("received event at state %s, time elapsed = %u",
		    DisplayJitterStateToString(m_jitter_state),
		    (MS_PORT_GetTimeInMilli() -
		     m_initial_buffering_begin_time));

    switch(m_jitter_state)
    {
	case E_DISPLAY_JITTER_ST_IDLE:
	    MS_ASSERT_ZERO("event not expected at state idle");
	    break;

	case E_DISPLAY_JITTER_ST_INITIAL_BUFFERING:
	    /* change state */
	    JitterFsm_SetState(E_DISPLAY_JITTER_ST_DECODER_RUNNING);
	    /* start the decoders, according to the flags */
	    StartDecodersInternal(
		m_current_xcon,
		m_should_video_decoder_be_started,
				  m_should_audio_decoder_be_started);
	    break;

	case E_DISPLAY_JITTER_ST_DECODER_RUNNING:
	    MS_ASSERT_ZERO("event not expected at state decoder running");
	    break;

	case E_DISPLAY_JITTER_ST_INVALID:
	case E_DISPLAY_JITTER_ST_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::JitterFsm_HandleEmptyBuffersEvent(_in_ const EMPTY_BUFFERS_DATA             *p_empty_buffers_data)
/*!<
  \Description: The jitter buffer fsm. In charge of filling up buffer to required
  level before starting the decoders.
  \Parameters:
  \- p_empty_buffers: Pointer to event data.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("JitterFsm_HandleEmptyBuffersEvent");

    XDEBUG_TRACE1_1("received event at state %s",
		    DisplayJitterStateToString(m_jitter_state));

    switch(m_jitter_state)
    {
	case E_DISPLAY_JITTER_ST_IDLE:
	    /* empty the buffers */
	    EmptyBuffersInternal(
		p_empty_buffers_data->empty_video_rate_buffer,
		XFALSE, /* no need to stop video decoder */
		p_empty_buffers_data->empty_audio_rate_buffer,
		XFALSE, /* no need to stop audio decoder */
		p_empty_buffers_data->p_func);
	    /* reset timer to full buffering time */
	    m_initial_buffering_time_left =
		(uint32_t)DisplayJitterInitialBufferTime;
	    break;

	case E_DISPLAY_JITTER_ST_INITIAL_BUFFERING:
	    /* stop the running decoders, but don't forget which is supposed
	       to be running so that we can restart them when timer expires */
	    StopDecodersInternal(
		m_current_xcon,
		m_should_video_decoder_be_started,
		XFALSE, /* don't ignore video flush errors */
		m_should_audio_decoder_be_started,
		XFALSE /* don't ignore audio flush errors */
		);
	    /* empty the buffers */
	    EmptyBuffersInternal(
		p_empty_buffers_data->empty_video_rate_buffer,
		XFALSE, /* we just stopped the video decoder */
		p_empty_buffers_data->empty_audio_rate_buffer,
		XFALSE, /* we just stopped the audio decoder */
		p_empty_buffers_data->p_func);
	    /* cancel current timer, before resetting it */
	    m_initial_buffering_timer.Cancel();
	    /* reset time left to full buffering time */
	    m_initial_buffering_time_left =
		(uint32_t)DisplayJitterInitialBufferTime;
	    /* set timer */
	    SetInitialBufferingTimer();
	    break;

	case E_DISPLAY_JITTER_ST_DECODER_RUNNING:
	    /* go back to initial buffering state */
	    JitterFsm_SetState(E_DISPLAY_JITTER_ST_INITIAL_BUFFERING);
	    /* stop the running decoders, but don't forget which is supposed
	       to be running so that we can restart them when timer expires */
	    StopDecodersInternal(
		m_current_xcon,
		m_should_video_decoder_be_started,
		XFALSE, /* don't ignore video flush errors */
		m_should_audio_decoder_be_started,
		XFALSE /* don't ignore audio flush errors */
		);
	    /* empty the buffers */
	    EmptyBuffersInternal(
		p_empty_buffers_data->empty_video_rate_buffer,
		XFALSE, /* we just stopped the video decoder */
		p_empty_buffers_data->empty_audio_rate_buffer,
		XFALSE, /* we just stopped the audio decoder */
		p_empty_buffers_data->p_func);
	    /* reset time left to full buffering time */
	    m_initial_buffering_time_left =
		(uint32_t)DisplayJitterInitialBufferTime;
	    /* set timer */
	    SetInitialBufferingTimer();
	    break;

	case E_DISPLAY_JITTER_ST_INVALID:
	case E_DISPLAY_JITTER_ST_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*<<< state machine of the monitoring of rate buffers mechanism >>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm(_in_ const DISPLAY_DECODER_MONITOR_EVENT *p_event)
/*!<
  \Description: In charge of stopping/starting monitoring of the rate buffers
  and raising "DEST_FINISHED_CONSUMING_DATA" upstream if the rate buffer level
  is low or finished consuming data.
  \Parameters:
  \- p_event : Pointer to the event that occured.
  Returns: None.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm");

    if (!m_is_slave_iframe_mode)
	{
		XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s",
						this,
						DisplayDecoderMonitorEventTypeToString(p_event->type),
						DisplayDecoderMonitorStateToString(
							m_decoder_monitor_state));

		MS_ASSERT((p_event->type > E_DISPLAY_DECODER_MONITOR_EV_INVALID) &&
				  (p_event->type < E_DISPLAY_DECODER_MONITOR_EV_LAST));

		/* dispatch the event to the event handler */
		switch (p_event->type)
		{
		case E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STARTED:
			DecoderMonitorFsm_HandleSmoothStartedEvent();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_CHUNKS_RELEASED:
			DecoderMonitorFsm_HandleChunksReleasedEvent();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_Q_EMPTIED:
			DecoderMonitorFsm_HandleQueueEmptiedEvent();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED:
			DecoderMonitorFsm_HandleDecoderEventArrived();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_TIMER_TICKED:
			DecoderMonitorFsm_HandleTimerTicked();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_QUREY_LEVEL_TIMER_TICKED:
			DecoderMonitorFsm_HandleQueryLevelTimerTicked();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED:
			DecoderMonitorFsm_HandleLevelQueried(p_event->u.level_queried_data.level);
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STOPPED:
			DecoderMonitorFsm_HandleSmoothStoppedEvent();
			break;

		case E_DISPLAY_DECODER_MONITOR_EV_INVALID:
		case E_DISPLAY_DECODER_MONITOR_EV_LAST:
			MS_ASSERT_ZERO("Illegal event");
			break;
		}
	}
	else
	{
		XDEBUG_WARN1_0("Running in slave mode, decoder monitoring not required");
	}
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_SetState(_in_ DISPLAY_DECODER_MONITOR_STATE  new_state)
/*!<
  \Description: Changes the state in the monitoring state machine
  \Parameters:
  \- new_state : The new state of the monitoring fsm
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_SetState");

    XDEBUG_TRACE2_2("Changing state in monitoring fsm from %s to %s",
		    DisplayDecoderMonitorStateToString(
			m_decoder_monitor_state),
		    DisplayDecoderMonitorStateToString(new_state));

    m_decoder_monitor_state = new_state;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleSmoothStartedEvent()
/*!<
  \Description: Notifies the fsm that a decoder has started, The fsm will
  start monitoring if the queue is also empty at this time.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleSmoothStartedEvent");

    SRC_CMD cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	    /*
	      If the decoder was started and moved to smooth mode
	      before any chunk was released, this mean that there
	      is no data to consume, so we raise FINISHED_CONSUMING
	      event and move to timer state (and not to monitor_on state)
	      - in order not to get the decoder's event every ~40 milli
	      - in order not to query the rate buffer levels in older drivers

	      For new drivers (CDI Issue 8 or more, BCM M6):
	      According to CDI, the event should be raised by the
	      decoder even if no data was ever pushed. since we're
	      not sure it is implemented in drivers, it is more robust
	      to handle this case in our state machine.
	    */
	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER);

	    if (m_p_attached_dest)
	    {
		/* if dest is attached - not sending DEST_FINISHED to src */
		XDEBUG_WARN1_0("-MS_DISPLAY- Move to smooth mode "
			       "when there are no chunks to display. "
			       "NOT raising DEST_FINISHED_CONSUMING_DATA since dest is attached.");
	    }
	    else
	    {
		XDEBUG_WARN1_0("-MS_DISPLAY- Move to smooth mode "
			       "when there are no chunks to display. "
			       "Raise DEST_FINISHED_CONSUMING_DATA.");

		cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
		m_p_attached_src->Command(this, &cmd);
	    }
	    /* set timer of the next check */
	    m_decoder_monitor_timer.Set(DecoderEventMonitorDelay);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	    /* Wait for queue empty to turn on the monitor. */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON);

	    /* KTAL: @todo Can it be that we register too late ?

	       1. First the decoder is being started.
	       2. The decoder finishes consuming the minimum amount
	       of data that was pushed
	       3. Only then, Register decoders event

	       The only way to recover from this case is to wait for
	       the next event from the decoder. Since according to CDI
	       the event should be raised repeatedly, it should work,
	       but it is not robust enough...
	    */

	    StartDecoderMonitoring();
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	    /* Wait for queue empty to turn on the monitor. */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    /* Queue was already not empty - assert and ignore */
	    MS_ASSERT_ZERO("not expected - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleChunksReleasedEvent()
/*!<
  \Description: Once a chunk is released, there's no point in monitoring the
  data consumption since new data is coming in. This event will therefore stop the
  monitor if it was running.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleChunksReleasedEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	    /* We now also have to wait for the queue to empty */
	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    /* We now also have to wait for the queue to empty */
	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY);
	    StopDecoderMonitoring();
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    /* cancel the finished consume timer */
	    m_decoder_monitor_timer.Cancel();

	    /* Wait for queue empty to turn on the monitor again */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /* Queue was already not empty - assert and ignore */
	    MS_ASSERT_ZERO("not expected - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleQueueEmptiedEvent()
/*!<
  \Description: Notifies the monitoring fsm that the queue has emptied.
  The fsm will starting monitoring the levels only if also at least one
  decoder is started.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleQueueEmptiedEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	    /*
	      We still need to wait for one decoder to start before monitoring
	      the level
	    */
 	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /* wait for decoder event that the data pushed
	       to queue was consumed */
 	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON);
	    StartDecoderMonitoring();
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    MS_ASSERT_ZERO("Not expecting queue empty - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleDecoderEventArrived()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleDecoderEventArrived");

    SRC_CMD cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    /* Unegister decoders event */
	    MS_ASSERT(MSFeatureUseEofDecodersEvents == XTRUE);

	    StopDecoderMonitoring();

	    if (m_p_attached_dest)
	    {
		/* raised finished consume data event */
		XDEBUG_WARN1_0("-MS_DISPLAY- Got decoder event ! "
			       "Not raising DEST_FINISHED_CONSUMING_DATA, since dest is attached");
	    }
	    else
	    {
		/* raised finished consume data event */
		XDEBUG_WARN1_0("-MS_DISPLAY- Got decoder event ! "
			       "Raise DEST_FINISHED_CONSUMING_DATA.");

		cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
		m_p_attached_src->Command(this, &cmd);
	    }

	    /* set timer in order to keep raise the "finished" event
	       as long as we're on smooth and no new chunks were released */
 	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER);

	    m_decoder_monitor_timer.Set(DecoderEventMonitorDelay);

	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /*
	      Event from the decoder can arrive even when the state is
	      queue not empty, if the queue was actually empty, but we
	      didn't handle the "queue_emptied" event yet - there is
	      race condition between the "queue emptied" event and moving
	      to state "wait event", and the decoder event.
	    */
	    XDEBUG_WARN1_0("-MS_DISPLAY- Got decoder event on state "
			   "E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY "
			   "- hiccup ?");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	    /*
	      not sure if we need to warn in this case -
	      the decoder should raise the event if the decoder
	      is empty (but we are not suppose to be registered
	      to the event).
	    */
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    XDEBUG_WARN1_1("Not expecting decoder event on state %s, ignoring",
			   DisplayDecoderMonitorStateToString(
			       m_decoder_monitor_state));
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleTimerTicked()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleTimerTicked");

    SRC_CMD cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    if (m_p_attached_dest)
	    {
		XDEBUG_WARN1_0("-MS_DISPLAY- Timer ticked ! "
			       "NOT raising DEST_FINISHED_CONSUMING_DATA, since dest is attached");
	    }
	    else
	    {
		XDEBUG_WARN1_0("-MS_DISPLAY- Timer ticked ! "
			       "Raise DEST_FINISHED_CONSUMING_DATA.");

		cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
		m_p_attached_src->Command(this, &cmd);
	    }

	    /* reset the timer */
	    m_decoder_monitor_timer.Set(DecoderEventMonitorDelay);
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    /* Timer should only be set while monitor is on - assert & ignore */
	    MS_ASSERT_ZERO("not expected - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleQueryLevelTimerTicked()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleQueryLevelTimerTicked");

    XDEBUG_TRACE3_1("IN this=%#x", this);
    /* sanity: working with rate buffer levels and not decoders' eof events */
    MS_ASSERT(MSFeatureUseEofDecodersEvents == XFALSE);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    /* Checks the level again */
	    CDISERVER_QueryRateBuffersLevel(
		m_current_xcon,
		m_video_decoder_fd,
		m_audio_decoder_fd,
		QueryRateBufferForMonitoringLevel,
		this);

	    /* reset the query level timer */
	    m_monitor_level_timer.Set(DecoderLevelMonitorDelay);

	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /* Timer should only be set while monitor is on - assert & ignore */
	    MS_ASSERT_ZERO("not expected - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleLevelQueried(_in_ XLONG                      buffer_level)
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleLevelQueried");

    SRC_CMD cmd;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    XDEBUG_TRACE1_2("previous level=%d, current level=%d",
			    m_last_rate_buffers_level,
			    buffer_level);

	    if (m_last_rate_buffers_level == buffer_level)
	    {
		if (m_p_attached_dest)
		{
		    XDEBUG_TRACE1_0("-MS_DISPLAY- Monitor rate buffer level "
				    "not raising FINISHED_CONSUMING_DATA since dest is attached");
		}
		else
		{
		    XDEBUG_TRACE1_0("-MS_DISPLAY- Monitor rate buffer level "
				    "reached FINISHED_CONSUMING_DATA!");

		    cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;

		    m_p_attached_src->Command(this, &cmd);
		}
	    }
	    else
	    {
		/* store the current level */
		m_last_rate_buffers_level = buffer_level;
	    }

	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /* Level retrieved but we already stopped the monitor - ignore */
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Query level occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorFsm_HandleSmoothStoppedEvent()
/*!<
  \Description: Notifies the fsm that the decoders are stopped. This
  will stop the monitoring if it was running at that time.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderMonitorFsm_HandleSmoothStoppedEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT(
	(m_decoder_monitor_state > E_DISPLAY_DECODER_MONITOR_ST_INVALID) &&
	(m_decoder_monitor_state < E_DISPLAY_DECODER_MONITOR_ST_LAST));

    switch (m_decoder_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    /* Wait for decoder to start to turn on the monitor again */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH);

	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    /* Wait for decoder to start to turn on the monitor again */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH);
	    StopDecoderMonitoring();
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    /* cancel the timer */
	    m_decoder_monitor_timer.Cancel();

	    /* Wait for decoder to start to turn on the monitor again */
  	    DecoderMonitorFsm_SetState(E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY);

	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	    /* Speed was already smooth! - assert and ignore */
	    MS_ASSERT_ZERO("not expected - ignoring");
	    break;

	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
 	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    MS_ASSERT_ZERO("Monitor event occured at illegal state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::StartDecoderMonitoring()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StartDecoderMonitoring");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    if (MSFeatureUseEofDecodersEvents == XTRUE)
    {
	/* decoders' EOF events, NO_FRAME and NO_SAMPLES are
	   supported. Register to the events */
	ms_status = AddDecodersFinishedConsumeDataEvents();
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
	/* no decoders' events. Start timer to query the rate buffer
	   level in order to detect EOF */
	XDEBUG_TRACE1_0("Start monitoring rate buffers level");

	/* Set initial level to invalid and check levels */
	m_last_rate_buffers_level = -1;

	/* check the level of the running decoders */
	CDISERVER_QueryRateBuffersLevel(m_current_xcon,
					m_video_decoder_fd,
					m_audio_decoder_fd,
					QueryRateBufferForMonitoringLevel,
					this);

	/* set timer of the next check */
	m_monitor_level_timer.Set(DecoderLevelMonitorDelay);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::StopDecoderMonitoring()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopDecoderMonitoring");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    if (MSFeatureUseEofDecodersEvents == XTRUE)
    {
	/* decoders' EOF events, NO_FRAME and NO_SAMPLES are
	   supported. unregister to the events */
	ms_status = RemoveDecodersFinishedConsumeDataEvents();
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    else
    {
	/* no decoders' events. handle timer to query the rate buffer
	   level in order to detect EOF */
	XDEBUG_TRACE1_0("Stop monitoring rate buffers level");

	/* cancel timer  */
	m_monitor_level_timer.Cancel();
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::AddDecodersFinishedConsumeDataEvents()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddDecodersFinishedConsumeDataEvents");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    if (HAS_VIDEO_COMPONENT(this) && HAS_AUDIO_COMPONENT(this))
    {
	ms_status = RegisterVideoDecoderEvents(
	    VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT);

	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to register video decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	if (UseAudioDecoderEventForEOF && m_audio_registration_required_by_connection)
	{
	    ms_status = RegisterAudioDecoderEvents(
		AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);

	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to register audio decoder event.");
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	}

    }
    else if(HAS_VIDEO_COMPONENT(this) )
    {
	ms_status = RegisterVideoDecoderEvents(
	    VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT);

	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to register video decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    else if (HAS_AUDIO_COMPONENT(this))
    {
	ms_status = RegisterAudioDecoderEvents(
	    AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);

	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to register audio decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    else
    {
	MS_ASSERT_ZERO("Cannot register decoders' events! "
		       "No video or audio is enabled. ");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::RemoveDecodersFinishedConsumeDataEvents()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveDecodersFinishedConsumeDataEvents");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    if (HAS_VIDEO_COMPONENT(this) && HAS_AUDIO_COMPONENT(this))
    {
	ms_status = UnregisterVideoDecoderEvents(VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT);
	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to unregister video decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	if (UseAudioDecoderEventForEOF && m_audio_registration_required_by_connection)
	{
	    ms_status = UnregisterAudioDecoderEvents(
		AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);

	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to unregister audio decoder event.");
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	}
    }
    else if(HAS_VIDEO_COMPONENT(this) )
    {
	ms_status = UnregisterVideoDecoderEvents(
	    VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT);

	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to unregister video decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    else if (HAS_AUDIO_COMPONENT(this))
    {
	ms_status = UnregisterAudioDecoderEvents(
	    AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);

	if (ms_status != MS_STATUS_OK)
	{
	    MS_ASSERT_ZERO("Failed to unregister audio decoder event.");
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    else
    {
	MS_ASSERT_ZERO("Cannot unregister decoders' events! "
		       "No video or audio is enabled. ");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::RegisterVideoDecoderEvents(_in_ int             events)
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterVideoDecoderEvents");

#ifdef MS_POLLING_VIDEO_DECODER
    int       real_video_decoder_fd;
#endif /* MS_POLLING_VIDEO_DECODER */
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /* first verify that we have a valid video decoder fd */
    if (m_video_decoder_fd == -1)
    {
	MS_ASSERT_ZERO("Failed to register video decoder event, "
		       "video_decoder_fd is invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("required events 0x%x, already registered to 0x%x",
		    events,
		    m_video_decoder_registered_events);

#ifdef MS_POLLING_VIDEO_DECODER
    /* *** Working without a CDI Proxy *** */

    /* if we're not registered yet to POLLPRI at the EventMgr, with
       the video decoder fd, then register now.
       Otherwise, skip this stage and just subscribe to CDI video
       decoder's events */
    /* @todo ? move the register to EventMgr to the jobs at prepare
       playback ? Since both the Monitor and Step FSMs needs it! */
    if (m_video_decoder_event_reg_handle == 0)
    {
	/* translating the video decoder fd received from cdi proxy to real fd */
	if (MS_CDI_PROXY_GetRealFD(m_video_decoder_fd,
				   &real_video_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_1("getFD for video decoder (fd=%d) failed",
			  m_video_decoder_fd);
	    MS_ASSERT_ZERO("Error from the cdi proxy");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE1_2("registering to polls on video decoder fd=%d, cdip_fd=%d",
			real_video_decoder_fd,
			m_video_decoder_fd);

	m_register_video_decoder_events = XTRUE;

	/* register with event manager to poll the decoder */
	EVENTMGR::RegisterEventNfyFunc(
	    no_cdiproxy_VideoDecoderEventHandler,
	    real_video_decoder_fd,
	    MS_PORT_POLLPRI,
	    -1,
	    this,
	    &m_video_decoder_event_reg_handle);
    }

    /* either it was already registered, or we just registered
       in the current function call */
    MS_ASSERT(m_register_video_decoder_events == XTRUE);

    /* if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */
    if (m_video_decoder_registered_events != events)
    {
	/* unify the new events to register with the
	   existing events. */
	events |=  m_video_decoder_registered_events;

	CDISERVER_SubscribeVideoDecoderEvents(
	    m_current_xcon,
	    m_video_decoder_fd,
	    events,
	    RegisterDecoderEventsCallback,
	    this);
    }

#else /* MS_POLLING_VIDEO_DECODER */

    /* if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */
    if (m_video_decoder_registered_events != events)
    {
	/* unify the new events to register with the
	   existing events. */
	events = (unsigned)events |
	    (unsigned)m_video_decoder_registered_events;

	/* update events monitor with the new events required */
	CDISERVER_UpdateVideoDecoderMonitor(
	    m_current_xcon,
	    m_video_decoder_fd,
	    m_video_decoder_registered_events, /* old */
	    events,                                  /* new */
	    cdiproxy_ctx_CdiProxyMonitorCallback,    /* CDI Proxy callback */
	    RegisterDecoderEventsCallback,           /* CDI Server callback */
	    this);
    }
#endif /* MS_POLLING_VIDEO_DECODER */

    /* update the registered events */
    m_video_decoder_registered_events = events;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::RegisterAudioDecoderEvents(_in_ int             events)
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterAudioDecoderEvents");

#ifdef MS_POLLING_VIDEO_DECODER
    int       real_audio_decoder_fd;
#endif /* MS_POLLING_VIDEO_DECODER */
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /* first verify that we have a valid audio decoder fd */
    if (m_audio_decoder_fd == -1)
    {
	MS_ASSERT_ZERO("Failed to register audio decoder event, "
		       "audio_decoder_fd is invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("required events 0x%x, already registered to 0x%x",
		    events,
		    m_audio_decoder_registered_events);

#ifdef MS_POLLING_VIDEO_DECODER
    /* *** Working without a CDI Proxy *** */

    /* if we're not registered yet to POLLPRI at the EventMgr, with
       the audio decoder fd, then register now.
       Otherwise, skip this stage and just subscribe to CDI audio
       decoder's events */
    /* @todo ? move the register to EventMgr to the jobs at prepare
       playback ? Since both the Monitor and Step FSMs needs it! */
    if (m_audio_decoder_event_reg_handle == 0)
    {
	/* translating the video decoder fd received from cdi proxy to real fd */
	if (MS_CDI_PROXY_GetRealFD(m_audio_decoder_fd,
				   &real_audio_decoder_fd) == -1)
	{
	    XDEBUG_ERR1_1("getFD for audio decoder (fd=%d) failed",
			  m_audio_decoder_fd);
	    MS_ASSERT_ZERO("Error from the cdi proxy");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE1_2("registering to polls on audio decoder fd=%d, cdip_fd=%d",
			real_audio_decoder_fd,
			m_audio_decoder_fd);

	m_register_audio_decoder_events = XTRUE;

	/* register with event manager to poll the decoder */
	EVENTMGR::RegisterEventNfyFunc(
	    no_cdiproxy_AudioDecoderEventHandler,
	    real_audio_decoder_fd,
	    MS_PORT_POLLPRI,
	    -1,
	    this,
	    &m_audio_decoder_event_reg_handle);
    }

    /* either it was already registered, or we just registered
       in the current function call */
    MS_ASSERT(m_register_audio_decoder_events == XTRUE);

    /* if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */
    if (m_audio_decoder_registered_events != events)
    {
	/* unify the new events to register with the
	   existing events. */
	events |= m_audio_decoder_registered_events;

	CDISERVER_SubscribeAudioDecoderEvents(
            m_current_xcon,
	    m_audio_decoder_fd,
	    events,
	    RegisterDecoderEventsCallback,
	    this);
    }

#else /* MS_POLLING_VIDEO_DECODER */

    /* if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */
    if (m_audio_decoder_registered_events != events)
    {
	/* unify the new events to register with the
	   existing events. */
	events = (unsigned)events |
	    (unsigned)m_audio_decoder_registered_events;

	CDISERVER_UpdateAudioDecoderMonitor(
	    m_current_xcon,
	    m_audio_decoder_fd,
	    m_audio_decoder_registered_events,
	    events,
	    cdiproxy_ctx_CdiProxyMonitorCallback,
	    RegisterDecoderEventsCallback,
	    this);
    }

#endif /* MS_POLLING_VIDEO_DECODER */

    /* update the registered events */
    m_audio_decoder_registered_events = events;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::UnregisterVideoDecoderEvents(_in_ int             events)
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UnregisterVideoDecoderEvents");

    MS_STATUS ms_status = MS_STATUS_OK;
    int       events_to_keep = 0;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    XDEBUG_TRACE1_2("required cancel events 0x%x, current registered to 0x%x",
		    events,
		    m_video_decoder_registered_events);

    /* @todo if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */

    /*
      unify the new events to unregister with the
      existing events.
      events_to_keep == the event mask to KEEP.
    */
    events_to_keep = ((~(unsigned)events) &
		      (unsigned)(m_video_decoder_registered_events));
    MS_XERR_AB(events_to_keep >= 0);

    /* first verify that we have a valid video decoder fd */
    if (m_video_decoder_fd == -1)
    {
	MS_ASSERT_ZERO("Failed to unregister video decoder event, "
		       "video_decoder_fd is invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

#ifdef MS_POLLING_VIDEO_DECODER
    /* *** Working without a CDI Proxy *** */

    /* unregister for the eventmgr:
       a - only if we are registered, so we won't poll on it again
       b - only if we are not subscribed anymore to any decoder event */
    /* @todo ? move the register to EventMgr to the jobs at prepare
       playback ? Since both the Monitor and Step FSMs needs it! */
    if (events_to_keep == 0)
    {
	m_register_video_decoder_events = XFALSE;

	if (m_video_decoder_event_reg_handle != 0)
	{
	    EVENTMGR::UnregisterEventNfyFunc(
		m_video_decoder_event_reg_handle);

	    /* mark we are unregistered */
	    m_video_decoder_event_reg_handle = 0;
	}
    }

    /* call CDI server to unsbscribe */
    CDISERVER_SubscribeVideoDecoderEvents(
	m_current_xcon,
	m_video_decoder_fd,
	events_to_keep,
	RegisterDecoderEventsCallback,
	this);

#else /* if defined(MS_POLLING_VIDEO_DECODER) */

    /* only update the monitor */
    CDISERVER_UpdateVideoDecoderMonitor(
	m_current_xcon,
	m_video_decoder_fd,
	m_video_decoder_registered_events, /* old */
	events_to_keep,                          /* new */
	cdiproxy_ctx_CdiProxyMonitorCallback,
	RegisterDecoderEventsCallback,
	this);

#endif /* if defined(MS_POLLING_VIDEO_DECODER) */

    /* update the registered events */
    m_video_decoder_registered_events = events_to_keep;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::UnregisterAudioDecoderEvents(_in_ int             events)
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UnregisterAudioDecoderEvents");

    MS_STATUS ms_status = MS_STATUS_OK;
    int       events_to_keep = 0;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    XDEBUG_TRACE1_2("required cancel events 0x%x, current registered to 0x%x",
		    events,
		    m_audio_decoder_registered_events);

    /* @todo if the events given mask is similar to the current
       mask, no need to call CDISERVER to subscribe */

    /*
      unify the new events to unregister with the
      existing events.
      events_to_keep == the event mask to KEEP.
    */
    events_to_keep  = ((~(unsigned)events) &
		       (unsigned)(m_audio_decoder_registered_events));
    MS_XERR_AB(events_to_keep >= 0);

    /* first verify that we have a valid audio decoder fd */
    if (m_audio_decoder_fd == -1)
    {
	MS_ASSERT_ZERO("Failed to unregister audio decoder event, "
		       "audio_decoder_fd is invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

#ifdef MS_POLLING_VIDEO_DECODER
    /* *** Working without a CDI Proxy *** */

    /* unregister for the eventmgr:
       a - only if we are registered, so we won't poll on it again
       b - only if we are not subscribed anymore to any decoder event */
    /* @todo ? move the register to EventMgr to the jobs at prepare
       playback ? Since both the Monitor and Step FSMs need it! */
    if (events_to_keep == 0)
    {
	m_register_audio_decoder_events = XFALSE;

	if (m_audio_decoder_event_reg_handle != 0)
	{
	    EVENTMGR::UnregisterEventNfyFunc(
		m_audio_decoder_event_reg_handle);

	    /* mark we are unregistered */
	    m_audio_decoder_event_reg_handle = 0;
	}
    }

    /* call CDI server to unsbscribe */
    CDISERVER_SubscribeAudioDecoderEvents(
        m_current_xcon,
	m_audio_decoder_fd,
	events_to_keep,
	RegisterDecoderEventsCallback,
	this);

#else /* if defined(MS_POLLING_VIDEO_DECODER) */

    /* only update the monitor */
    CDISERVER_UpdateAudioDecoderMonitor(
	m_current_xcon,
	m_audio_decoder_fd,
	m_audio_decoder_registered_events, /* old */
	events_to_keep,                          /* new */
	cdiproxy_ctx_CdiProxyMonitorCallback,
	RegisterDecoderEventsCallback,
	this);

#endif /* if defined(MS_POLLING_VIDEO_DECODER) */

    /* update the registered events */
    m_audio_decoder_registered_events = events_to_keep;

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<< callback functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DemuxEventHandler (EVENTMGR_NFY_DATA data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DemuxEventHandler");

    MS_STATUS        status = MS_STATUS_OK;
    DISPLAY_FILTER   *p_display = (DISPLAY_FILTER*)XNULL;

    XDEBUG_TRACE3_0("");

    if (data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
	/* chunk completed or queue empty events occured */
        MS_XERR_AB(data.data.event_occured_data.fd != -1);
	if (data.data.event_occured_data.fd == -1)
	{
	    /* do we really want a FatalError on this one? */
	    XERR_RAISE(status,MS_STATUS_ERROR);
	}

	/* get a pointer to this display */
        p_display = (DISPLAY_FILTER*)data.data.event_occured_data.p_user_data;

	/* Mark that we are unregistered, in case cancel job is requested
	   before we re-register */
	p_display->m_demux_chunk_event_reg_handle = 0;

	/* problem is: we might have already started the Unregister Cancel Job,
	   and then a notification arrived (this is more likely to happen if we
	   reported FatalError and started to be cancelled, in the middle of streaming).
	   In this case we might go on and re-register incorrectly here,
	   on an event arriving instead of unregistration event.
	   So we have to refer to an event as Unregistration after we
	   started the CancelJob.*/
	if (p_display->m_register_demux_input_events == XFALSE)
 	{
	    XDEBUG_TRACE2_0("display chunk is unregistered to demux events");
	    p_display->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
 	}
	else
 	{
	    CDISERVER_GetChunkInputEvents(p_display->m_chunk_input_fd,
				          GetChunkInputEventsCallback,
				          p_display);
        }
    }
    else
    {
	MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
	/* get a pointer to this display */
	p_display = (DISPLAY_FILTER*)data.data.registration_cancel_data.p_user_data;

	XDEBUG_TRACE2_0("display chunk canceled registration to demux events");
	p_display->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
    }
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyBuffersCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EmptyBuffersCallback");

    DISPLAY_FILTER        *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    DISPLAY_READ_EVENT    read_event;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_BUFFERS_EMPTIED:

            read_event.type = E_DISPLAY_READ_EV_EMPTY_BUFFERS_DONE;
	    read_event.status = p_data->ms_status;
            p_display->ReadFsm(read_event);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareChunkInputCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_display->m_chunk_input_fd =
		p_data->data.chunk_input_prepared_data.fd;

	    p_display->m_chunk_input_required_alignment =
		p_data->data.chunk_input_prepared_data.req_align;
	    p_display->m_reserved_chunk_size =
		p_data->data.chunk_input_prepared_data.req_reserved_chunk_size;
	    p_display->m_max_chunks =
		p_data->data.chunk_input_prepared_data.max_q_size;
	    XDEBUG_TRACE1_5("Max queue is %d, required alignment is %d, "
			    "max_smooth_reverse_injection is %d, is_tpid_monitor_supported = %s, "
			    "max_pids_to_monitor is %d.",
			    p_display->m_max_chunks,
			    p_display->m_chunk_input_required_alignment,
			    p_data->data.chunk_input_prepared_data.max_reverse_injection,
			    XBOOL_TO_STRING(p_data->data.chunk_input_prepared_data.is_tpid_monitor_supported),
			    p_data->data.chunk_input_prepared_data.max_pids_to_monitor);
	    MS_ASSERT((p_display->m_max_chunks <= MAX_RELEASE_HISTORY) &&
		      (p_display->m_max_chunks >= 4));

	    /* remember whether tpid monitoring is supported, to return in DISPLAY_FILTER::GetCaps */
	    p_display->m_is_tpid_monitor_supported = p_data->data.chunk_input_prepared_data.is_tpid_monitor_supported;

	    /* if tpid monitoring isn't supprted, then max_pids_to_monitor will be 0 from cdi server*/
	    p_display->m_max_pids_to_monitor =
		p_data->data.chunk_input_prepared_data.max_pids_to_monitor;

	    /* remember max reverse injection to return in DISPLAY_FILTER::GetCaps */
	    p_display->m_max_smooth_reverse_injection =
		p_data->data.chunk_input_prepared_data.max_reverse_injection;

	    p_display->m_is_get_device_instance_supported =
		p_data->data.chunk_input_prepared_data.is_get_device_instance_supported;
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT,
			     p_data->ms_status);
}



/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MmapChunkInputCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    ITEM_VARIABLE item_var;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

	    p_display->m_p_buffer =
		p_data->data.chunk_input_mmaped_data.mmaped_buffer_address;
	    MS_ASSERT(p_display->m_p_buffer != 0);

	    item_var.type = E_ITEM_VAR_TYPE_BUFFER;
	    item_var.u.buffer.address = (char*)p_display->m_p_buffer;
	    item_var.u.buffer.size = p_display->m_chunk_input_buffer_size;
	    p_display->m_p_item_running_jobs->SetVariable(&item_var);


	    /* if clock sync was not queried yet for jitter, set default value */
	    if ((p_display->m_clock_sync_pcr_modes & CLOCK_SYNC_PCRMODE_HIGH_JITTER) == 0)
 	    {
		item_var.type = E_ITEM_VAR_TYPE_MAX_STREAM_JITTER;
		item_var.u.max_jitter.max_jitter = DISPLAY_CHUNK_DEMUX_DEFAULT_JITTER / 2;
		p_display->m_p_item_running_jobs->SetVariable(&item_var);
	    }

	    p_display->m_device_instance =
		p_data->data.chunk_input_mmaped_data.device_instance;
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION,
			     p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnmapChunkInputCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    p_display->NotifyJobUndone(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}



/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareVideoDecoderCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareVideoDecoderCallback");
    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_display->m_video_decoder_fd =
		p_data->data.video_decoder_prepared_data.fd;

	    p_display->m_video_decoding_modes =
		p_data->data.video_decoder_prepared_data.video_decoding_modes;

	    p_display->m_was_video_decoding_mode_set = XFALSE;

	    if (UseVideoDecoderPTS == XTRUE)
	    {
		p_display->m_is_video_decoder_support_pts =
		    p_data->data.video_decoder_prepared_data.is_video_decoder_support_pts;
	    }
	    else
	    {
		p_display->m_is_video_decoder_support_pts = XFALSE;
	    }

	    p_display->m_is_video_decoder_support_enhanced_modes =
		p_data->data.video_decoder_prepared_data.is_video_decoder_support_enhanced_modes;
	    XDEBUG_TRACE2_1("Video decoder reported enhanced modes in caps: %s",
			    XBOOL_TO_STRING(p_data->data.video_decoder_prepared_data.is_video_decoder_support_enhanced_modes));
	    if (DecoderOldModesetForce) {
		XDEBUG_WARN1_0("NOTE THIS HAS BEEN OVERWRITTEN BY CONFIG FILE DecoderOldModesetForce variable so the old modes will be applied");
		p_display->m_is_video_decoder_support_enhanced_modes = XFALSE;
	    }
	    p_display->m_is_video_decoder_support_enhanced_modes_initialized = XTRUE ;
	    MS_MIL_DBG_2("Got %s from video decoder. This connection will use %s for PTS",
			   XBOOL_TO_STRING(p_data->data.video_decoder_prepared_data.is_video_decoder_support_pts),
			   (p_display->m_is_video_decoder_support_pts == XTRUE) ? "decoder" : "clock sync");

	    XDEBUG_TRACE2_1("Supported video decoding modes are %d",
			    p_display->m_video_decoding_modes);

	    p_display->m_smooth_reverse_overlap_mode =
		p_data->data.video_decoder_prepared_data.smooth_reverse_overlap;

	    XDEBUG_TRACE1_1("-MS_SMOOTH_REWIND- Supported smooth reverse overlap"
			    " is: %d", p_display->m_smooth_reverse_overlap_mode);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_PREPARE_VIDEO_DECODER,
			     p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareAudioDecoderCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareAudioDecoderCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_AUDIO_DECODER_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_display->m_audio_decoder_fd =
		p_data->data.audio_decoder_prepared_data.fd;
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_PREPARE_AUDIO_DECODER,
			     p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareClockSyncCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareClockSyncCallback");
    ITEM_VARIABLE    	    item_var;
    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_display->m_clock_sync_fd =
		p_data->data.clock_sync_prepared_data.fd;

            p_display->m_clock_sync_features =
		p_data->data.clock_sync_prepared_data.features;

            p_display->m_clock_sync_pcr_modes =
		p_data->data.clock_sync_prepared_data.pcr_modes;

            p_display->m_clock_sync_max_jitter =
		p_data->data.clock_sync_prepared_data.max_jitter_tolerance;

	    XDEBUG_TRACE1_3(
		"Got clock-sync capabilities: features=0x%x, pcr_modes=0x%x, "
		"max_jitter_tolerance=0x%x",
		p_display->m_clock_sync_features,
		p_display->m_clock_sync_pcr_modes,
		p_display->m_clock_sync_max_jitter);

	    if (p_display->m_clock_sync_pcr_modes & CLOCK_SYNC_PCRMODE_HIGH_JITTER)
	    {
		/* set max_jitter value in item */
		XDEBUG_ASSERT(p_display->m_clock_sync_max_jitter > 0);
		item_var.type = E_ITEM_VAR_TYPE_MAX_STREAM_JITTER;
		item_var.u.max_jitter.max_jitter = p_display->m_clock_sync_max_jitter / 2;
		p_display->m_p_item_running_jobs->SetVariable(&item_var);
	    }
	    else
 	    {
		/* if clock sync was not queried yet for jitter, set default value */
		item_var.type = E_ITEM_VAR_TYPE_MAX_STREAM_JITTER;
		item_var.u.max_jitter.max_jitter = DISPLAY_CHUNK_DEMUX_DEFAULT_JITTER / 2;
		p_display->m_p_item_running_jobs->SetVariable(&item_var);
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_PREPARE_CLOCK_SYNC,
			     p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareVideoESFilterCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of starting the video ES filter
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareVideoESFilterCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STARTED:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* send job done */
	    p_display->NotifyJobDone(MS_JOB_ID_START_VIDEO_ES_FILTER,
				     p_data->ms_status);

	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TermVideoESFilterCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of stoping the video ES filter
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TermVideoESFilterCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STOPPED:
	    /* make sure CDI did not return error status. Report otherwise. */
            MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* send job done */
	    p_display->NotifyJobUndone(MS_JOB_ID_START_VIDEO_ES_FILTER);
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrepareAudioESFilterCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of starting the audio ES filter
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareAudioESFilterCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STARTED:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* send job done */
	    p_display->NotifyJobDone(MS_JOB_ID_START_AUDIO_ES_FILTER,
				     p_data->ms_status);
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TermAudioESFilterCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of stoping the audio ES filter
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TermAudioESFilterCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STOPPED:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* send job undone */
	    p_display->NotifyJobUndone(MS_JOB_ID_START_AUDIO_ES_FILTER);
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SetVideoDecodingModeCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of set the video decoder decoding mode
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetVideoDecodingModeCallback");

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_DECODING_MODE_SET:
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on setting the "
			       "video decoder decoding mode");
		/* ignore since this is not fatal */
            }
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StartDecodersCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of starting the deocders.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartDecodersCallback");

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DECODERS_STARTED:
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on starting decoders");
		/* @todo - this is not really expected (never seen in practice).
		   If we want to handle this error case, we should move the
		   job to start the decoders to be finished only on the callback
		   and then fail the job on error.
		   For now just raise assert. */
/* 		ITEM_FatalError(p_display->m_p_item_running_jobs, p_data->ms_status); */
            }

	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StopDecodersCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of stopping the deocders.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopDecodersCallback");

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DECODERS_STOPPED:
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on stopping decoders");
		/* @todo - see callback of start decoders */
            }

	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server for an action which does not
  require any further action from the filter. The purpose of this callback
  is just to catch error from the CDI server.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STARTED:
        case E_CDISERVER_NFY_TYPE_VIDEO_ES_FILTER_STOPPED:
        case E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STARTED:
        case E_CDISERVER_NFY_TYPE_AUDIO_ES_FILTER_STOPPED:
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on controlling ES filters");
		/* @todo see callback of start decoders */
            }
	    break;

	case E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_ENABLED:
	case E_CDISERVER_NFY_TYPE_DECODERS_DISCARD_DISABLED:
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on contrlling "
			       "discard feature");
		/*
		  best thing is just to ignore - which may lead to a worse
		  user experience
		*/
	    }
	    break;

	case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_DISCONT_INJECTED:
	    /* raise assert - but best we can do is just ignore the error */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer when injecting"
			       " discontinuity");
	    }
	    break;

	case E_CDISERVER_NFY_TYPE_DISCONT_INJECTED:
	    /* raise assert - but best we can do is just ignore the error */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer when injecting"
			       " discontinuity");
	    }
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SetSpeedCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of setting the video decoder speed.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetSpeedCallback");

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_SPEED_SET:
	    XDEBUG_TRACE1_0("Video decoder speed was set!!");
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on setting decoder speed");
		/* @todo error is not expected.
		   If we want to handle it we should fail the set speed call
		   rather than just raise fatal error */
            }

	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}

#if ! defined(MS_USES_ES_FILTERS)
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::cdiserver_ctx_StopDecoderAfterStepCallback(
    _in_ void   *p_user_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of stopping the video decoder.
  Failures are ignored, as it might be that step succeeded in the same time
  we called this, and the decoder was already stopped.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("cdiserver_ctx_StopDecoderAfterStepCallback");
    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0;

    if (p_display->m_video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("invalid video decoder fd (%d)",
		      p_display->m_video_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	res = MS_CDI_PROXY_VideoDecoderStop(m_current_xcon,
					    p_display->m_video_decoder_fd);
	if(res != 0)
	{
	    /* STOP is allowed to fail, since the decoder might have
	       transitioned to STOPPED state by itself, before we called
	       the STOP command (due to FRAME_DECODED) */
	    XDEBUG_WARN2_1("stopping video_decoder %d failed",
			   p_display->m_video_decoder_fd);
	}
	else
	{
	    XDEBUG_TRACE2_1("stopped video decoder %d\n",
			    p_display->m_video_decoder_fd);
	}
    }

#if !defined (MS_POLLING_VIDEO_DECODER)
    /* de-activate the cdi proxy device monitor. The DeActivate function
       will return a good status even if the monitor was not activated at
       the time of calling. */
    if(MS_CDI_PROXY_DeActivateMonitor(p_display->m_video_decoder_fd) == -1)
    {
	XDEBUG_ERR1_0("failed to de-activate cdi proxy device monitor");
	XDEBUG_ASSERT_ZERO("TMs will get stuck");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
#endif

XDEBUG_EXIT_POINT:
}
#endif

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::cdiserver_ctx_AbortDecoderAfterStepCallback(
    _in_ void   *p_user_data)
/*!<
  \Description: Callback from the cdi server with the success status
  of stopping the video decoder.
  Failures are ignored, as it might be that step succeeded in the same time
  we called this, and the decoder was already stopped.
  \Parameters:
  \- p_data :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("cdiserver_ctx_AbortDecoderAfterStepCallback");
    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
    int res = 0 ;

    if (p_display->m_video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("invalid video decoder fd (%d)",
		      p_display->m_video_decoder_fd);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	res = MS_CDI_PROXY_AbortStep(
	    p_display->m_current_xcon,
	    p_display->m_video_decoder_fd,
	    p_display) ;
	/* after abort , set to zero the monitor handle */
	p_display->m_step_monitor_id = MS_INVALID_STEP_MONITOR_ID ;

	if (res != 0)
	{
	    /* STOP is allowed to fail, since the decoder might have
	       transitioned to STOPPED state by itself, before we called
	       the STOP command (due to FRAME_DECODED) */
	    XDEBUG_WARN2_1("aborting video_decoder %d failed",
			   p_display->m_video_decoder_fd);
	}
	else
	{
	    XDEBUG_TRACE2_1("aborted video decoder %d\n",
			    p_display->m_video_decoder_fd);
	}
    }
#if !defined (MS_POLLING_VIDEO_DECODER)
    /* de-activate the cdi proxy device monitor. The DeActivate function
       will return a good status even if the monitor was not activated at
       the time of calling. */
    if(MS_CDI_PROXY_DeActivateMonitor(p_display->m_video_decoder_fd) == -1)
    {
	XDEBUG_ERR1_0("failed to de-activate cdi proxy device monitor");
	XDEBUG_ASSERT_ZERO("TMs may not work properly");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
XDEBUG_EXIT_POINT:
    return;
#endif
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the demux chunk input device
  \Parameters:
  \- p_data : results of the event the occured on the demux chunk input device.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetChunkInputEventsCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    int                  events;
    DISPLAY_READ_EVENT   read_event;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT:

	    /* register for events again */
	    if ((p_display->m_register_demux_input_events == XTRUE) &&
		(p_display->m_demux_chunk_event_reg_handle == 0))
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_display->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_display,
		    &p_display->m_demux_chunk_event_reg_handle);
	    }

	    /* make sure CDI did not return error status */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		/* we need an error state, or we're forever waiting for events.
		   we chose to send Q_EMPTY, as this is handled both when
		   emptying queue or after adding a chunk to Q. */
		read_event.type = E_DISPLAY_READ_EV_Q_EMPTY;
		read_event.status = p_data->ms_status;
		read_event.u.last_completed_chunk_id =
		    p_data->data.chunk_input_events_data.chunk_id;
		p_display->ReadFsm(read_event);

		/* exit. buffer_pump will call ITEM_FatalError on DataWasRead. */
		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

	    /* get the events that occured */
	    events = p_data->data.chunk_input_events_data.events;

	    /* Billy TODO: TRACE3 validate that the event that we expected arrived */
	    XDEBUG_TRACE2_6(
		"events=%x, queue empty=%s, chunk list completed=%s, "
		"TPID monitor threshold=%s, TPID monitor overflow=%s "
		"last completed chunk id %d",
		events,
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_OVERFLOW)),
		p_data->data.chunk_input_events_data.chunk_id);

	    /* if we got a queue empty event - raise it to the fsm */
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY))
	    {
		read_event.type = E_DISPLAY_READ_EV_Q_EMPTY;
		read_event.status = MS_STATUS_OK;
		read_event.u.last_completed_chunk_id =
		    p_data->data.chunk_input_events_data.chunk_id;
		p_display->ReadFsm(read_event);
	    }
	    else
	    {
		if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED))
		{
		    /*
		      If we did not get queue empty but got a chunk completed
		      event - raise it to the fsm
		    */
		    read_event.type = E_DISPLAY_READ_EV_COMPLETED;
		    read_event.status = MS_STATUS_OK;
		    read_event.u.last_completed_chunk_id =
			p_data->data.chunk_input_events_data.chunk_id;
		    p_display->ReadFsm(read_event);
		}
	    }
	    /* if we got TPID monitor data, fetch it - to be saved in release history */
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED))
	    {
		XDEBUG_TRACE2_0("going to retrieve TPID monitor data");
		p_display->HandleChunkInputTPIDMonitorData(&p_data->data.chunk_input_events_data.tpid_data);

	    }
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_OVERFLOW))
	    {
		XDEBUG_WARN1_0("TPID monitor data overflow! we lost some PTSs!");
	    }
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }

XDEBUG_EXIT_POINT:

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleChunkInputTPIDMonitorData(const CDISERVER_TPID_DATA *p_tpid_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get tpid data of the demux chunk input device
  \Parameters:
  \- p_data : contains the received tpid monitor data blocks.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChunkInputTPIDMonitorData");

    int            i;
    int            j;
    int            history_i = -1;
    XI64           received_pts;

    XDEBUG_TRACE1_1("num blocks read %d", p_tpid_data->num_blocks_read);

    if (p_tpid_data->num_blocks_read == 0)
    {
	XDEBUG_WARN1_0("no TPID data read!!");
    }

    for (i = 0; i < (int)p_tpid_data->num_blocks_read; i++)
    {
	/* don't break the next macro on more than 10 lines - st compiler doesn't like it */
	XDEBUG_TRACE1_6(
	    "FIRST_PTS=%s, DISCONTINUITY=%s pid %d, chunklist ID %d, PTS (%ld,%lu)",
	    (((unsigned)p_tpid_data->data_blocks_array[i].eventDescriptor &
	      DEMUX_CHUNKINPUT_CHUNK_FIRST_PTS_INDICATOR) ? "true" : "false"),
	    (((unsigned)p_tpid_data->data_blocks_array[i].eventDescriptor &
	      DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR) ? "true" : "false"),
	    p_tpid_data->data_blocks_array[i].tpid,
	    p_tpid_data->data_blocks_array[i].chunkListID,
	    p_tpid_data->data_blocks_array[i].data[0],
	    p_tpid_data->data_blocks_array[i].data[1]);

	if (XBOOLIFY((unsigned)p_tpid_data->data_blocks_array[i].eventDescriptor &
		     DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR))
	{
	    XDEBUG_WARN1_1("Got PTS Discontinuity chunk ID %d",
			   p_tpid_data->data_blocks_array[i].chunkListID);
	}

	/* if the TPID data is not on the video or audio PID's, do not save it */
	/* KTAL @todo should we discard also PTS's that we got on audio PID when
	   we have video component? - seems not, since anyway this should be similar
	   PTS's... */
	if ((p_tpid_data->data_blocks_array[i].tpid != m_audio_pid) &&
	    (p_tpid_data->data_blocks_array[i].tpid != m_video_pid))
	{
	    XDEBUG_WARN1_3("Got PTS on pid=%d, not exist! video_pid=%d, audio_pid=%d. "
			   "Driver bug ? wrong Video PID change sequence ? ",
			   p_tpid_data->data_blocks_array[i].tpid,
			   m_video_pid,
			   m_audio_pid);
	    continue;
	}

	/* search for the chunk ID in history, start from last-released entry.
	   Note that chunkListID is equal to chunk ID,
	   we use only one chunk in each chunk list */
	for (j = 0; j < MAX_RELEASE_HISTORY; j++)
	{
	    history_i = (m_next_release_index - j) - 1;
	    if (history_i < 0)
	    {
		history_i += MAX_RELEASE_HISTORY;
	    }

	    if (m_release_history[history_i].chunk_id ==
		p_tpid_data->data_blocks_array[i].chunkListID)
	    {
		break;
	    }
	    history_i = -1;
	}

	if (history_i != -1)
	{
	    /* either this is the first PTS for this chunk,
	       or we got another PTS due to PTS Discontinuity */
	    if(!XI64Equal(&m_release_history[history_i].pts, &ms_max64) &&
	       !(XBOOLIFY((unsigned)p_tpid_data->data_blocks_array[i].eventDescriptor &
			  DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR)))
	    {
		XDEBUG_WARN1_4(
		        "Already received non discontinuity PTS at index %d, "
			"chunkID %d PTS [%ld,%lu] - driver bug",
			history_i,
			m_release_history[history_i].chunk_id,
			MSUTILS::XI64Hi(&m_release_history[history_i].pts),
			MSUTILS::XI64Low(&m_release_history[history_i].pts));
		/* Don't set this PTS , move to next chunk.*/
		continue;
	    }
	    XI64SetLong(&received_pts,
			p_tpid_data->data_blocks_array[i].data[0],
			p_tpid_data->data_blocks_array[i].data[1]);

	    /* If it is discontinuity - put discontinuity flag in release_history
	       but do not save the PTS itself (to make code simpler - our Find functions
	       do not search for PTS on discontinuity chunks) */
	    if (XBOOLIFY((unsigned)p_tpid_data->data_blocks_array[i].eventDescriptor &
			 DEMUX_CHUNKINPUT_CHUNK_PTS_DISCONTINUITY_INDICATOR))
	    {
		m_release_history[history_i].is_discontinuity = XTRUE;
		XDEBUG_TRACE1_4(
		    "Not Saving Discont PTS: index %d, chunkID %d PTS [%ld,%lu] !!!!",
		    history_i,
		    m_release_history[history_i].chunk_id,
                            MSUTILS::XI64Hi(&received_pts),
                            MSUTILS::XI64Low(&received_pts));
	    }
	    else /* otherwise check PTS and Only if it is ok - put it in release history */
	    {
		if (CheckPTSFromDrivers(&received_pts, history_i) == XTRUE)
		{
		    m_release_history[history_i].pts = received_pts;

		    XDEBUG_TRACE1_4(
			"Saving PTS at index %d, chunkID %lu PTS [%ld,%lu]",
			history_i,
			m_release_history[history_i].chunk_id,
			MSUTILS::XI64Hi(&m_release_history[history_i].pts),
			MSUTILS::XI64Low(&m_release_history[history_i].pts));
		}
	    }
	}
	else
	{
	    XDEBUG_WARN1_3("PTS [%u,%u] NOT saved, chunkListID %d not found",
			   p_tpid_data->data_blocks_array[i].data[0],
			   p_tpid_data->data_blocks_array[i].data[1],
			   p_tpid_data->data_blocks_array[i].chunkListID);
	}

    } /* for */

    return;
}

/*---------------------------------------------------------------------------*/
XBOOL DISPLAY_FILTER::CheckPTSFromDrivers(
    _in_  const XI64           *p_pts,
    _in_  int                   pts_index)
/*!<
  \Description: Check whether the PTS we just received from the TPID monitoring
  should be put in release history.
  If PTS has "jumped" (increased) in a unexpected way - just print a warning.
  If PTS has gone backward (and there wasn't a discontinuity) - it is erroneus
  It should not be put into rel history. UNLESS we manage to discover that
  the erroneous PTS was the previous one, and not the received one.
  Print warnings/errors for the different cases/
  \Parameters:
  \- p_pts : PTS received from the TPID Monitoring.
  \- pts_index : The chunk index in the release history whose PTS was received
  \Return: true if PTS should be put in release history or not.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckPTSFromDrivers");
    RELEASE_INFO *p_history = m_release_history;
    XBOOL put_pts_in_rel_history = XTRUE; /* pts is ok, unless we found a problem */
    XI64 pts_diff; /* diff between pts and previous one */
    XI64 pts_diff_with_prev_prev; /* diff between pts and the pts before the prev one */
    XI64 max_accepted_pts_disorder_diff;
    XI64 max_tolerated_positive_diff;
    int prev_pts_chunk = INVALID_CHUNK_INDEX;
    int prev_prev_pts_chunk = INVALID_CHUNK_INDEX;
    int i;
    int cur_index;

    XDEBUG_TRACE3_3("Check PTS [%ld,%lu] at index=%d).",
		    MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts), pts_index);

    /* search for an earlier continuous chunk with PTS.
       avoid edge case of selecting same entry for both start and end */
    for (i=1 ; i < MAX_RELEASE_HISTORY ; ++i)
    {
	cur_index = pts_index - i;
	if (cur_index < 0)
	{
	    cur_index += MAX_RELEASE_HISTORY;
	}

	/*
	  reached
	  1) end of the history
	  2) discontinuity
	  3) wraparound point (no earlier chunks)

	  (re. #3 -
	  if a newer chunk has a PTS, it was selected as "p_end_chunk_index"
	  and we shouldn't have gotten into this "if".
	  However it might have later been ommited due to discontinuity.
	  So we must take care of this case and stop the loop).
	*/
	if ((XI64Equal(&p_history[cur_index].first_packet_number, &ms_max64)) ||
	    (p_history[cur_index].is_discontinuity) ||
	    (p_history[cur_index].chunk_id > p_history[pts_index].chunk_id))
	{
	    break;
	}

	/* found continuous chunk with PTS - save it */
	if (!XI64Equal(&p_history[cur_index].pts, &ms_max64))
	{
	    if(prev_pts_chunk == INVALID_CHUNK_INDEX)
	    {
		prev_pts_chunk = cur_index;
		XDEBUG_TRACE1_4("found prev_pts (pts=[%ld,%lu],chunk_id=%d, index=%d).",
				MSUTILS::XI64Hi(&p_history[prev_pts_chunk].pts),
				MSUTILS::XI64Low(&p_history[prev_pts_chunk].pts),
				m_release_history[prev_pts_chunk].chunk_id,
				prev_pts_chunk);

	    }
	    else
	    {
		/* found continuous chunk with prev PTS - save it too */
		prev_prev_pts_chunk = cur_index;
		XDEBUG_TRACE1_4("found prev_prev_pts (pts=[%ld,%lu],chunk_id=%d, index=%d).",
				MSUTILS::XI64Hi(&p_history[prev_prev_pts_chunk].pts),
				MSUTILS::XI64Low(&p_history[prev_prev_pts_chunk].pts),
				m_release_history[prev_prev_pts_chunk].chunk_id,
				prev_prev_pts_chunk);

		break;
	    }
	}
    }

    /* set the maximum expected "jump" in PTS */
    XI64SetLong(&max_tolerated_positive_diff, 0, MAX_ACCEPTED_PTS_JUMP); /* 5 seconds */

    if(prev_pts_chunk == INVALID_CHUNK_INDEX)
    {
	/* if there was no PTS prior to this one, add it to rel history */
	put_pts_in_rel_history = XTRUE;
    }
    else
    {
	/* pts_diff = pts - prev_pts */
	XI64Sub(&pts_diff, p_pts, &p_history[prev_pts_chunk].pts);

	if (XI64GR(&pts_diff, &ms_zero64))
	{
	    /* if PTS has advanced - add it anyway to rel history */
	    put_pts_in_rel_history = XTRUE;
	    /* if PTS has jumped much more than expected - print warning */
	    if (XI64GR(&pts_diff, &max_tolerated_positive_diff))
	    {
		/* NOTE: Adding PTS to history, although value has jumped.
		   We have to do that as we don't know which of the PTS
		   is the erroneous one. Wrong one will be ignored
		   during interpolation */
		XDEBUG_WARN1_7("Warning: received PTS [%ld,%lu] jumps %lu secs diff from "
			       "previous one (pts=[%ld,%lu],chunk_id=%lu, index=%d). ",
			       MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts),
			       ((MSUTILS::XI64Low(&pts_diff)) / 90000),
			       MSUTILS::XI64Hi(&p_history[prev_pts_chunk].pts),
			       MSUTILS::XI64Low(&p_history[prev_pts_chunk].pts),
			       m_release_history[prev_pts_chunk].chunk_id,
			       prev_pts_chunk);
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
		if (ReleaseHistoryDebugEnabled == XTRUE)
		{
		    PrintReleaseHistory();
		}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	    }
	}
	else /* case: (pts_diff <= 0) */
	{
	    if(XI64Equal0(&pts_diff))
	    {
		XDEBUG_ERR2_4("Error in received PTS [%ld,%lu]. It is identical to "
			      "previous one (chunk_id=%lu,index=%d). ignoring it.",
			      MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts),
			      m_release_history[prev_pts_chunk].chunk_id,
			      prev_pts_chunk);
		/* if PTS has not advanced - we will not add it to release history */
		put_pts_in_rel_history = XFALSE;
	    }
	    else /* case (pts_diff < 0) */
	    {
		/* PTS has gone backward -
		   check if it is just presentation-decoding disorder,
		   or a real error */
		XI64SetLong(&max_accepted_pts_disorder_diff,
			    0,
			    MaxAcceptedPTSDisorder);

		XI64Mul(&pts_diff, &pts_diff, &ms_minus_one64);

		/* check if: abs(pts_diff) < max_accepted_pts_disorder_diff */
		if(!XI64GR(&pts_diff, &max_accepted_pts_disorder_diff))
                {
		    /* this is just presentation-decoding disorder,
                       so just don't put in release history */
                    XDEBUG_TRACE1_0("presentation-decoding disorder. Not a problem"
				    ", but do not enter it to release history.");
                    put_pts_in_rel_history = XFALSE;
                }
		else /* PTS received has gone backward by an unreasonable value */
		{
		    /* extra check - if has gone backward, check if maybe it was the
		       PREVIOUS one that was problematic, and not the received one.
		       Can be checked only if a prev-prev was found */
		    if(prev_prev_pts_chunk != INVALID_CHUNK_INDEX)
		    {
			/* pts_diff_with_prev_prev = p_pts - prev_prev_pts */
			XI64Sub(&pts_diff_with_prev_prev, p_pts,
				&p_history[prev_prev_pts_chunk].pts);

			if(! XI64GR(&pts_diff_with_prev_prev, &max_tolerated_positive_diff))
			{
			    /* PTS has gone backward from prev PTS, but it has advanced ok
			       compared to prev-prev. means that PREV pts was the erroneous one */
			    put_pts_in_rel_history = XTRUE;
			    XDEBUG_ERR2_4("Error: previous received PTS (pts=[%ld,%lu],"
					  "chunk_id=%lu,index=%d) was erroneous - removed.",
					  MSUTILS::XI64Hi(&p_history[prev_pts_chunk].pts),
					  MSUTILS::XI64Low(&p_history[prev_pts_chunk].pts),
					  m_release_history[prev_pts_chunk].chunk_id,
					  prev_pts_chunk);
			    /* REMOVE previous PTS from history - was erroneous */
			    p_history[prev_pts_chunk].pts = ms_max64;

			}
		    }
		    else
		    {
			XDEBUG_ERR2_7("Error in received PTS [%ld,%lu]. It has gone backward "
				      "from previous one (pts=[%ld,%lu],chunk_id=%lu, index=%d) "
				      "diff %lu frames!",
				      MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts),
				      MSUTILS::XI64Hi(&p_history[prev_pts_chunk].pts),
				      MSUTILS::XI64Low(&p_history[prev_pts_chunk].pts),
				      m_release_history[prev_pts_chunk].chunk_id,
				      prev_pts_chunk, ((MSUTILS::XI64Low(&pts_diff))/(90000/25)));
			put_pts_in_rel_history = XFALSE;
		    }
		}
	    }
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    if (ReleaseHistoryDebugEnabled == XTRUE)
	    {
		PrintReleaseHistory();
	    }
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	}
    }

    return put_pts_in_rel_history;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ClockSyncConfigPcrCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that clock-sync
  was configured to the required PCR mode and jitter tolerance.
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClockSyncConfigPcrCallback");

    DISPLAY_FILTER              *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET:
	case E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PCR_MODE_SET_WITHOUT_RESET_ES_FILTER:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
	    if (p_display->m_configure_clock_cb != 0)
	    {
		XDEBUG_TRACE1_1("returning OK status with jitter = %u",p_display->m_jitter_set_in_clocksync);
		p_display->m_configure_clock_cb(p_display->m_configure_clock_user_data,
						p_data->ms_status,
						p_display->m_jitter_set_in_clocksync);
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ChunkInputTPMonitorConfigCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that chunk input
  was configured to monitor PTSs on the given TPID.
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ChunkInputTPMonitorConfigCallback");

    DISPLAY_FILTER              *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TPMONITOR_CONFIGURED:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
	    p_display->m_configure_tpid_cb((ITEM*)p_display->m_configeure_tpid_p_user_data,
					   p_data->ms_status);
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ChunkInputTPMonitorUpdateCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that chunk input
  was updated to monitor PTSs on the given TPID.
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ChunkInputTPMonitorUpdateCallback");

    DISPLAY_FILTER              *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
	case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TPMONITOR_CONFIGURED:
	    /* make sure CDI did not return error status. Report otherwise. */
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
	    p_display->NotifyJobDone(MS_JOB_ID_UPDATE_TPID_MONITORING,
				     p_data->ms_status);
	    break;

	default:
	    MS_ASSERT_ZERO("Unknown notification from CDI Server");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::AddChunkToChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that a chunk
  was added to queue
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunkToChunkInputCallback");

    DISPLAY_FILTER              *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    DISPLAY_READ_EVENT          read_event;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_ADDED_TO_CHUNK_INPUT:
	    /* make sure CDI did not return error status. Report otherwise. */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
                MS_ASSERT_ZERO("Error from CDIServer on adding chunk to Q");
		/* generate an fsm event and return with DataWasRead with
		   error+proccessing done, and goto error state.
		   We do not generate a CHUNK_COMPLETED event, as we might have
		   expected a Q_EMPTY - in case this was the last chunk. */
		read_event.type = E_DISPLAY_READ_EV_ADD_CHUNK_FAILED;
		read_event.status = p_data->ms_status;
		p_display->ReadFsm(read_event);
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that chunk input
  queue was emptied (hopefully..)
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EmptyChunkInputQueueCallback");

    DISPLAY_FILTER              *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    DISPLAY_READ_EVENT          read_event;

    XDEBUG_TRACE1_0("");

    p_display->m_is_flushing_Q = XFALSE;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_QUEUE_EMPTIED:

	    XDEBUG_TRACE2_2("Flush Q done, status=%s, result=%d",
			    MS_COMMON::StatusToString(p_data->ms_status),
			    p_data->data.empty_chunk_input_q_data.flush_res);

	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on emptying chunks queue");

		/* send this error to the FSM.
		   We cannot rely upon the driver to send us a "real" Q empty
		   event, as the flush failed.

		   So we simulate it here, and will ignore the next one if it
		   arrives, as we enter an error state. */
		read_event.type = E_DISPLAY_READ_EV_Q_EMPTY;
		read_event.status = p_data->ms_status;
		read_event.u.last_completed_chunk_id = 0;
		p_display->ReadFsm(read_event);
            }

	    /* Q was emptied and no chunks */
	    else
	    {
		if (p_data->data.empty_chunk_input_q_data.flush_res == 0)
		{
		    read_event.type = E_DISPLAY_READ_EV_Q_EMPTY;
		    read_event.status = p_data->ms_status;
		    read_event.u.last_completed_chunk_id =
			p_data->data.empty_chunk_input_q_data.chunk_id;
		    p_display->ReadFsm(read_event);
		}
	    }

	    /* re-register to demux events - we do not re-register if poll
	       arrives while we are flushing (and we also ignore the poll). */
	    if ((p_display->m_register_demux_input_events == XTRUE) &&
		(p_display->m_demux_chunk_event_reg_handle == 0))
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_display->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_display,
		    &p_display->m_demux_chunk_event_reg_handle);
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::QueryRBsCallbackForUserPos(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies the number of bytes
  in rate buffers.
  \Parameters:
  \- p_data : Data containing the number of bytes in the rate buffers.
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryRBsCallbackForUserPos");
    DISPLAY_FILTER   *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    FILTER_GET_POSITION_DATA pos_data;

    MS_ASSERT (p_data->type == E_CDISERVER_NFY_TYPE_RATE_BUFFER_QUERIED);

    XERR_GO(p_data->ms_status == MS_STATUS_OK);

    /* if video decoder is not configured (p_display->m_video_fd == -1) we will
       get capacity = 0 in the reply from cdi_server */
    if (p_data->data.rate_buffers_level_data.video_capacity > 0)
    {
	XDEBUG_TRACE1_2(
	    "-MS_RATE_BUFFER- Video rate buffers status: "
	    "video level=%d (%d percent )",
	    p_data->data.rate_buffers_level_data.video_num_bytes,
	    ((p_data->data.rate_buffers_level_data.video_num_bytes*100)/
	     p_data->data.rate_buffers_level_data.video_capacity));
    }
    else
    {
	XDEBUG_TRACE1_0("-MS_RATE_BUFFER- Video decoder is not configured");
    }

    /* if audio decoder is not configured (p_display->m_audio_fd == -1) we will
       get capacity = 0 in the reply from cdi_server */
    if (p_data->data.rate_buffers_level_data.audio_capacity > 0)
    {
	XDEBUG_TRACE1_2(
	    "-MS_RATE_BUFFER- Audio rate buffers status: "
	    "audio level=%d (%d percent )",
	    p_data->data.rate_buffers_level_data.audio_num_bytes,
	    ((p_data->data.rate_buffers_level_data.audio_num_bytes*100)/
	     p_data->data.rate_buffers_level_data.audio_capacity));
    }
    else
    {
	XDEBUG_TRACE1_0("-MS_RATE_BUFFER- Audio decoder is not configured");
    }

    p_display->CalcUserPosBySizeAndNotifyItem(
	p_data->data.rate_buffers_level_data.video_num_bytes +
	p_data->data.rate_buffers_level_data.audio_num_bytes,
	XTRUE /* notify item. the XFALSE is for testing, and this callback is
		 not currently in use, so OK to send here TRUE only - no effect */);

XDEBUG_EXIT_POINT:
    if (p_data->ms_status != MS_STATUS_OK)
    {
	pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_INVALID;
	p_display->m_p_get_pos_callback(p_display->m_p_get_pos_user_data,
					XFALSE,
					pos_data,
					p_data->ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetPtsCallbackForUserPosByPacket(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies currently viewed PTS.
  \Parameters:
  \- p_data : Data containing the pts.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPtsCallbackForUserPosByPacket");

    DISPLAY_FILTER   *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_PTS_RETRIEVED);

    if (p_data->ms_status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_0("get pts failed !!!");
	p_data->data.pts_data.high = 0;
	p_data->data.pts_data.low = 0;
    }
    /* up to the CDI spec if the MSB of the PTS.high is set the
       PTS is not availible. In this case we can't use it and will use the latest
       known position details */

    if(p_data->data.pts_data.high & 0x80000000)
    {
	FILTER_GET_POSITION_DATA 	 pos_data;

	pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
	pos_data.u.pts  = ms_zero64 ;

	p_display->m_p_get_pos_callback(p_display->m_p_get_pos_user_data,
					XFALSE, /* has_advanced */
					pos_data,
					MS_STATUS_OK);


    }
    else
    {

	p_display->CalcUserPosByPtsAndNotifyItem(p_data->data.pts_data.high,
						 p_data->data.pts_data.low);

    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetPtsFromDeviceCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies currently
                video decoder PTS
  \Parameters:
  \- p_data : Data containing the pts.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPtsFromVideoDecoderCallback");

    DISPLAY_FILTER   	         *p_display    = (DISPLAY_FILTER*)p_data->p_user_data;
    XBOOL 			  has_advanced = XTRUE;
    FILTER_GET_POSITION_DATA 	  pos_data;
    FILTER_GET_POSITION_CALLBACK  cur_callback;
    void                         *p_user_data;

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_PTS_RETRIEVED);

    if ((p_data->data.pts_data.low == 0) ||
	(p_data->ms_status != MS_STATUS_OK))
    {
	XDEBUG_WARN1_0("bad PTS returned from video decoder!!!");
	has_advanced = XFALSE;
    }

    /* return to the caller */
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
    XI64SetLong(&pos_data.u.pts, p_data->data.pts_data.high, p_data->data.pts_data.low);

    cur_callback = p_display->m_p_get_pts_callback;
    p_user_data = p_display->m_p_get_pts_user_data;

    p_display->m_p_get_pts_callback = NULL ;
    p_display->m_p_get_pts_user_data = NULL ;

    cur_callback(p_user_data,
		 has_advanced,
		 pos_data,
		 p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetPtsCallbackForUserPosByPts(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies currently viewed PTS.
  \Parameters:
  \- p_data : Data containing the pts.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPtsCallbackForUserPosByPts");

    DISPLAY_FILTER   	         *p_display   = (DISPLAY_FILTER*)p_data->p_user_data;
    XBOOL 			 has_advanced = XTRUE;
    FILTER_GET_POSITION_DATA 	 pos_data;

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_PTS_RETRIEVED);

    if(p_data->data.pts_data.low == 0 )
    {
	XDEBUG_WARN1_0("PTS returned with zero value!!!");
	has_advanced = XFALSE;
	p_data->data.pts_data.high = 0;
	p_data->data.pts_data.low = 0;
    }
    if (p_data->ms_status != MS_STATUS_OK  )
    {
	XDEBUG_WARN1_0("get pts failed!!!");
	p_data->data.pts_data.high = 0;
	p_data->data.pts_data.low = 0;
	has_advanced = XFALSE;
    }


    if(p_data->data.pts_data.high & 0x80000000)
    {
	XDEBUG_WARN1_0("Got invalid PTS. Setting has_advanced to XFALSE");
	p_data->data.pts_data.high = 0;
	p_data->data.pts_data.low = 0;
	has_advanced = XFALSE;
    }


    /* return to the caller */
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
    XI64SetLong(&pos_data.u.pts, p_data->data.pts_data.high, p_data->data.pts_data.low);

    p_display->m_p_get_pos_callback(p_display->m_p_get_pos_user_data,
				    has_advanced,
				    pos_data,
				    p_data->ms_status);

}
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::QueryRateBufferForMonitoringLevel(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies the number of bytes
  in rate buffers.
  \Parameters:
  \- p_data : Data containing the number of bytes in the rate buffers.
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryRateBufferForMonitoringLevel");

    DISPLAY_FILTER                *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    DISPLAY_DECODER_MONITOR_EVENT  decoder_event;

    if (p_data->ms_status == MS_STATUS_OK)
    {
	/* send the information to the monitoring fsm */
	decoder_event.type = E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED;
	decoder_event.u.level_queried_data.level =
	    p_data->data.rate_buffers_level_data.video_num_bytes +
	    p_data->data.rate_buffers_level_data.audio_num_bytes;
	p_display->DecoderMonitorFsm(&decoder_event);
    }
    else
    {
	MS_ASSERT_ZERO("-MS_RATE_BUFFER- Failed to monitor rate "
		       "buffer level - "
		       "this can cause us to not raise EOF");

	/*
	  ignoring the rate buffers level could cause us not to
	  raise EOF to client.
	  trying to recover - assume rate buffers are empty
	*/
	decoder_event.type = E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED;
	decoder_event.u.level_queried_data.level = 0;
	p_display->DecoderMonitorFsm(&decoder_event);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateChunkInputCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    /* set fd back to invalid */
	    p_display->m_chunk_input_fd = -1;

	    p_display->NotifyJobUndone(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TerminateVideoDecoderCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateVideoDecoderCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    DISPLAY_STEP_EVENT   step_event;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    /* set fd back to invalid */
	    p_display->m_video_decoder_fd = -1;
	    p_display->m_was_video_decoding_mode_set = XFALSE;

	    /* removing video moves to audio only playback.
	       if we are doing trick modes, move to audio trick modes
	       as above, this is an usual case but has happened with SHIM */
	    if (p_display->m_current_speed.is_key_frame && p_display->m_is_audio_enabled)
	    {
		XDEBUG_TRACE1_0("starting step FSM");
		XDEBUG_WARN1_0("This is strange. Is the high level sequence OK?");
		step_event.type = E_DISPLAY_STEP_EV_START;
		step_event.u.step_start_data.step_interval = p_display->m_current_speed.step_interval;
		p_display->StepFsm(step_event);
	    }

	    p_display->NotifyJobUndone(MS_JOB_ID_PREPARE_VIDEO_DECODER);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TerminateAudioDecoderCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateAudioDecoderCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_AUDIO_DECODER_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    p_display->NotifyJobUndone(MS_JOB_ID_PREPARE_AUDIO_DECODER);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::TerminateClockSyncCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateClockSyncCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CLOCK_SYNC_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    /* set fd back to invalid */
	    p_display->m_clock_sync_fd = -1;

	    p_display->NotifyJobUndone(MS_JOB_ID_PREPARE_CLOCK_SYNC);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::RegisterDecoderEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parametersy:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterDecoderEventsCallback");

    switch (p_data->type)
    {
	case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT_SUBSCRIBED:
	case E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT_SUBSCRIBED:
	case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_MONITOR_UPDATED:
	case E_CDISERVER_NFY_TYPE_AUDIO_DECODER_MONITOR_UPDATED:
	    /*
	      we just got a notification that the registration to the
	      decoder's monitor was finished successfully -
	      check the status and do nothing.
	      @note if the status is not ok, the events in
	      m_video_decoder_registered_events and
	      m_audio_decoder_registered_events may
	      not be updated to the real events registered!
	    */
	    MS_XERR_AB(p_data->ms_status == MS_STATUS_OK);
	    break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SleepTimerCallback (_in_ TIMER_EVENT event,
						_in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_FILTER        *p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_STEP_EVENT    step_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	step_event.type = E_DISPLAY_STEP_EV_SLEEP_DONE;
	p_display->StepFsm(step_event);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::MissingIFrameTimerCallback (_in_ TIMER_EVENT       event,
							_in_ void              *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_FILTER        *p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_STEP_EVENT    step_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	step_event.type = E_DISPLAY_STEP_EV_MISSING_I_FRAME_TIMER_TICK;
	p_display->StepFsm(step_event);
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FrameDecodedTimeoutTimer (_in_ TIMER_EVENT event,
						      _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_FILTER        *p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_STEP_EVENT    step_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	step_event.type = E_DISPLAY_STEP_EV_FRAME_DECODED_TIMEOUT;
	p_display->StepFsm(step_event);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::InitialBufferingTimer (_in_ TIMER_EVENT event,
						   _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitialBufferingTimer");

    DISPLAY_FILTER        	*p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_JITTER_EVENT   	 jitter_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	/* make sure that enough time elapsed */
	MS_ASSERT((MS_PORT_GetTimeInMilli() -
		   p_display->m_initial_buffering_begin_time) >=
		  p_display->m_initial_buffering_time_left);
	/* send event to fsm */
	jitter_event.type = E_DISPLAY_JITTER_EV_TIMER_EXPIRED;
	p_display->JitterFsm(&jitter_event);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorSleepTimerTick (_in_ TIMER_EVENT event,
							  _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_FILTER                *p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_DECODER_MONITOR_EVENT  decoder_monitor_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	/* send tick event to the monitoring fsm */
	decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_TIMER_TICKED;
	p_display->DecoderMonitorFsm(&decoder_monitor_event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DecoderMonitorRateBuffersLevelTimerTick(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Returns: unique id for the chunk
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_FILTER        *p_display = (DISPLAY_FILTER*)p_timer_owner;
    DISPLAY_DECODER_MONITOR_EVENT  decoder_monitor_event;

    if (event == E_TIMER_EVENT_TICKED)
    {
	/* send tick event to the monitoring fsm */
	decoder_monitor_event.type =
	    E_DISPLAY_DECODER_MONITOR_EV_QUREY_LEVEL_TIMER_TICKED;
	p_display->DecoderMonitorFsm(&decoder_monitor_event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveChunkInputCallback(void                  *p_user_data,
						      XCONNECTION            xconn,
						      RESOLVE_DEVICE_RESULT *p_results,
						      int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveChunkInputCallback");

    DISPLAY_FILTER     *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS           status = MS_STATUS_OK;

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }

    memcpy(p_display->m_demux_chunk_input_dev_name,
	   p_results[0].dev_path,
	   strlen(p_results[0].dev_path));
    XDEBUG_TRACE2_1("Resolved demux chunk input is %s",
		    p_display->m_demux_chunk_input_dev_name);

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_RESOLVE_CHUNK_INPUT, status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveClockSyncCallback(void                  *p_user_data,
						     XCONNECTION            xconn,
						     RESOLVE_DEVICE_RESULT *p_results,
						     int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveClockSyncCallback");

    DISPLAY_FILTER     *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS           status = MS_STATUS_OK;

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CLOCK_SYNC));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CLOCK_SYNC))
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }

    memcpy(p_display->m_clock_sync_dev_name,
	   p_results[0].dev_path,
	   strlen(p_results[0].dev_path));
    XDEBUG_TRACE2_1("Resolved clock sync is %s",
		    p_display->m_clock_sync_dev_name);

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_RESOLVE_CLOCK_SYNC, status);
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveVideoDecoderCallback(void                  *p_user_data,
							XCONNECTION            xconn,
							RESOLVE_DEVICE_RESULT *p_results,
							int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveVideoDecoderCallback");

    DISPLAY_FILTER     *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS           status = MS_STATUS_OK;

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_VIDEO_DECODER));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_VIDEO_DECODER))
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }

    memcpy(p_display->m_video_decoder_dev_name,
	   p_results[0].dev_path,
	   strlen(p_results[0].dev_path));
    XDEBUG_TRACE2_1("Resolved video decoder is %s",
		    p_display->m_video_decoder_dev_name);

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_RESOLVE_VIDEO_DECODER, status);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveAudioDecoderCallback(void                  *p_user_data,
							XCONNECTION            xconn,
							RESOLVE_DEVICE_RESULT *p_results,
							int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveAudioDecoderCallback");

    DISPLAY_FILTER     *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS           status = MS_STATUS_OK;

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_AUDIO_DECODER));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_AUDIO_DECODER))
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }

    memcpy(p_display->m_audio_decoder_dev_name,
	   p_results[0].dev_path,
	   strlen(p_results[0].dev_path));
    XDEBUG_TRACE2_1("Resolved audio decoder is %s",
		    p_display->m_audio_decoder_dev_name);

XDEBUG_EXIT_POINT:
    p_display->NotifyJobDone(MS_JOB_ID_RESOLVE_AUDIO_DECODER, status);
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS status;

    /* Load LocalDemuxInputBufferSize130 */
    status = CONFIG_MGR_GetValueSignedInt32("LocalDemuxInputBufferSize130",
					    &LocalDemuxInputBufferSize130);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE2_1("LocalDemuxInputBufferSize130=%d",
		    LocalDemuxInputBufferSize130);

    /* Load LocalDemuxInputBufferSize188 */
    status = CONFIG_MGR_GetValueSignedInt32("LocalDemuxInputBufferSize188",
					    &LocalDemuxInputBufferSize188);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("LocalDemuxInputBufferSize188=%d",
		    LocalDemuxInputBufferSize188);

    /* Load ClientDemuxInputBufferSize130 */
    status = CONFIG_MGR_GetValueSignedInt32("ClientDemuxInputBufferSize130",
					    &ClientDemuxInputBufferSize130);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE2_1("ClientDemuxInputBufferSize130=%d",
		    ClientDemuxInputBufferSize130);

    /* Load ClientDemuxInputBufferSize188 */
    status = CONFIG_MGR_GetValueSignedInt32("ClientDemuxInputBufferSize188",
					    &ClientDemuxInputBufferSize188);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("ClientDemuxInputBufferSize188=%d",
		    ClientDemuxInputBufferSize188);

    /* Load AbrLiveDemuxInputBufferSize */
    status = CONFIG_MGR_GetValueSignedInt32("AbrLiveDemuxInputBufferSize",
					    &AbrLiveDemuxInputBufferSize);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("AbrLiveDemuxInputBufferSize=%d",
		    AbrLiveDemuxInputBufferSize);

    /* Load MaxClockSyncJitter */
    status = CONFIG_MGR_GetValueUnsignedInt32("MaxClockSyncJitter",
                                            &MaxClockSyncJitter);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("MaxClockSyncJitter=%d",
                    MaxClockSyncJitter);

    /* value must be positive - this is a timeout.. */
    MS_ASSERT(MaxClockSyncJitter >= 0);

#if defined(STBS_RECVMSG_PROBLEMS)
    ClientDemuxInputBufferSize188 = 1347584; /* lcm(188*7, 4096) */
    XDEBUG_WARN1_1("Overriden demux chunk input size to %d, due to bug in "
		   "recvmsg in STBS\n",
		   ClientDemuxInputBufferSize188);
#endif


/* Load DemuxInputBufferMaxQueueSize */
    status = CONFIG_MGR_GetValueSignedInt32("DemuxInputBufferMaxQueueSize",
					    &DemuxInputBufferMaxQueueSize);
    MS_XERR_AB(status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DemuxInputBufferMaxQueueSize=%d",
		    DemuxInputBufferMaxQueueSize);

    /* Load VideoDecoderCriticalBufferLevel */
    status = CONFIG_MGR_GetValueSignedInt32("VideoDecoderCriticalBufferLevel",
					    &VideoDecoderCriticalBufferLevel);
    MS_XERR_AB(status == MS_STATUS_OK);

    /* Load AudioDecoderCriticalBufferLevel */
    status = CONFIG_MGR_GetValueSignedInt32("AudioDecoderCriticalBufferLevel",
					    &AudioDecoderCriticalBufferLevel);
    MS_XERR_AB(status == MS_STATUS_OK);

    /* Load DisplayMaxIFramesReleasedToDemux */
    status = CONFIG_MGR_GetValueSignedInt32("DisplayMaxIFramesReleasedToDemux",
					    &DisplayMaxIFramesReleasedToDemux);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DisplayMaxIFramesReleasedToDemux=%d",
		    DisplayMaxIFramesReleasedToDemux);

    /*
      value should be 1
      Note: if we want to release more than 1 at a time,
      we should consider the impact on the security filter.

      During rewind I-frame trick modes, the logic of the security filter
      should be carefully examined in order not to cause MDI to override
      the CW which is currently required.

      Because in rewind if we request range for both pushed data,
      and stalled read_needed, MDI can return a range that doesn't include
      both, only the stalled read_needed, REMOVING THE CWs of data that
      13741was already pushed
    */

    MS_ASSERT(DisplayMaxIFramesReleasedToDemux == 1);


    /* Load DisplayStepTimeoutPercentage  */
    status = CONFIG_MGR_GetValueSignedInt32("DisplayStepTimeoutPercentage",
					    &DisplayStepTimeoutPercentage);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DisplayStepTimeoutPercentage=%d",
		    DisplayStepTimeoutPercentage);

    /* value must be positive - this is a timeout.. */
    MS_ASSERT(DisplayStepTimeoutPercentage > 0);

    /* Load DisplayStepTimeout for audio streams*/
    status = CONFIG_MGR_GetValueSignedInt32("DisplayStepTimeoutAudio",
					    &DisplayStepTimeoutAudio);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DisplayStepTimeoutAudio=%d",
		    DisplayStepTimeoutAudio);

    /* value must be positive - this is a timeout.. */
    MS_ASSERT(DisplayStepTimeoutAudio > 0);

    /* Load DisplayIFrameDelayForRecovery */
    status = CONFIG_MGR_GetValueSignedInt32("DisplayIFrameDelayForRecovery",
					    &DisplayIFrameDelayForRecovery);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DisplayIFrameDelayForRecovery=%d",
		    DisplayIFrameDelayForRecovery);


    /* Load DemuxSrcThreshold */
    status = CONFIG_MGR_GetValueSignedInt32("DemuxSrcThreshold",
					    &DemuxSrcThreshold);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DemuxSrcThreshold=%d",
		    DemuxSrcThreshold);


    /* load jitter buffer initial buffering time */
    status = CONFIG_MGR_GetValueSignedInt32("DisplayJitterInitialBufferTime",
					    &DisplayJitterInitialBufferTime);
    MS_XERR_AB(status == MS_STATUS_OK);
    XDEBUG_TRACE3_1("DisplayJitterInitialBufferTime = %d",
		    DisplayJitterInitialBufferTime);
    /* value must be positive - this is a timeout.. */
    MS_ASSERT(DisplayJitterInitialBufferTime >= 0);

    /* Load DecoderLevelMonitorDelay */
    status = CONFIG_MGR_GetValueSignedInt32("DecoderLevelMonitorDelay",
					    &DecoderLevelMonitorDelay);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE2_1("DecoderLevelMonitorDelay=%d",
		    DecoderLevelMonitorDelay);

    status = CONFIG_MGR_GetValueSignedInt32(
	"DecoderEventMonitorDelay",
	&DecoderEventMonitorDelay);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("DecoderEventMonitorDelay=%d",
		    DecoderEventMonitorDelay);

    /* load decoder features */
    status = CONFIG_MGR_GetValueBool("MSFeatureUseVideoDecoderEvents",
				     &MSFeatureUseVideoDecoderEvents);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("MSFeatureUseVideoDecoderEvents = %s",
		    XBOOL_TO_STRING(MSFeatureUseVideoDecoderEvents));

    MS_TEST_HOOKS_NOTIFY_VALUE(E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED,
			       MSFeatureUseVideoDecoderEvents);

    /* load PTS from video decoder support */
    status = CONFIG_MGR_GetValueBool("UseVideoDecoderPTS",
				     &UseVideoDecoderPTS);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_WARN1_1("UseVideoDecoderPTS = %s",
		   XBOOL_TO_STRING(UseVideoDecoderPTS));

    /* load audio decoder support for EOF event */
    status = CONFIG_MGR_GetValueBool("UseAudioDecoderEventForEOF",
				     &UseAudioDecoderEventForEOF);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("UseAudioDecoderEventForEOF = %s",
		    XBOOL_TO_STRING(UseAudioDecoderEventForEOF));


    /* load QueryRBLevelInForwardHeuristic */
    status = CONFIG_MGR_GetValueBool("QueryRBLevelInForwardHeuristic",
				     &QueryRBLevelInForwardHeuristic);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("QueryRBLevelInForwardHeuristic = %s",
		    XBOOL_TO_STRING(QueryRBLevelInForwardHeuristic));


    /* load estimated hidden rate buffer sizes, for mpeg2 and mpeg4 */
    status = CONFIG_MGR_GetValueSignedInt32(
	"VideoDecoderEstimatedRateBufferSizeMpeg2",
	&VideoDecoderEstimatedRateBufferSizeMpeg2);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("VideoDecoderEstimatedRateBufferSizeMpeg2=%d",
		    VideoDecoderEstimatedRateBufferSizeMpeg2);

    if (VideoDecoderEstimatedRateBufferSizeMpeg2 != 0)
    {
	XDEBUG_TRACE1_1("using estimated size %d for Mpeg2 video rate buffer,"
			" instead of really querying buffer occupancy",
			VideoDecoderEstimatedRateBufferSizeMpeg2);
    }

    status = CONFIG_MGR_GetValueSignedInt32(
	"VideoDecoderEstimatedRateBufferSizeMpeg4",
	&VideoDecoderEstimatedRateBufferSizeMpeg4);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("VideoDecoderEstimatedRateBufferSizeMpeg4=%d",
		    VideoDecoderEstimatedRateBufferSizeMpeg4);

    if (VideoDecoderEstimatedRateBufferSizeMpeg4 != 0)
    {
	XDEBUG_TRACE1_1("using estimated size %d for Mpeg4 video rate buffer,"
			" instead of really querying buffer occupancy",
			VideoDecoderEstimatedRateBufferSizeMpeg4);
    }

    status = CONFIG_MGR_GetValueSignedInt32(
	"AudioDecoderEstimatedRateBufferSize",
	&AudioDecoderEstimatedRateBufferSize);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("AudioDecoderEstimatedRateBufferSize=%d",
		    AudioDecoderEstimatedRateBufferSize);

    if (AudioDecoderEstimatedRateBufferSize != 0)
    {
	XDEBUG_TRACE1_1("using estimated size %d for audio rate buffer,"
			" instead of really querying buffer occupancy",
			AudioDecoderEstimatedRateBufferSize);
    }

    status = CONFIG_MGR_GetValueSignedInt32(
	"MaxAcceptedPTSDisorder",
	&MaxAcceptedPTSDisorder);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("MaxAcceptedPTSDisorder=%lu.",
		    MaxAcceptedPTSDisorder);
    MS_XERR_AB(MaxAcceptedPTSDisorder >= 0);

    XDEBUG_TRACE1_2("MSFeatureCdiIssue8Support=%s (%d)",
		    XBOOL_TO_STRING(MSFeatureCdiIssue8Support),
		    MSFeatureCdiIssue8Support);

    status = CONFIG_MGR_GetValueBool("MSFeatureUseEofDecodersEvents",
				     &MSFeatureUseEofDecodersEvents);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_2("MSFeatureUseEofDecodersEvents=%s (%d)",
		    XBOOL_TO_STRING(MSFeatureUseEofDecodersEvents),
		    MSFeatureUseEofDecodersEvents);

    /* Eof decoders events can be used only is CdiIssue8 is supported */
    MS_ASSERT((MSFeatureUseEofDecodersEvents == XFALSE) ||
	      ((MSFeatureUseEofDecodersEvents == XTRUE) &&
	       (MSFeatureCdiIssue8Support == XTRUE)));

	status = CONFIG_MGR_GetValueBool("NoESFilterStopStartInChunkInputFlush",
									 &NoESFilterStopStartInChunkInputFlush);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_2("NoESFilterStopStartInChunkInputFlush=%s (%d)",
					XBOOL_TO_STRING(NoESFilterStopStartInChunkInputFlush),
					NoESFilterStopStartInChunkInputFlush);


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    status = CONFIG_MGR_GetValueBool("ReleaseHistoryDebugEnabled",
				     &ReleaseHistoryDebugEnabled);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("ReleaseHistoryDebugEnabled=%s",
		    XBOOL_TO_STRING(ReleaseHistoryDebugEnabled));

    status = CONFIG_MGR_GetValueUnsignedInt32(
	"DriverDebugFrequency",
	&DriverDebugFrequency);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_1("DriverDebugFrequency=%u",
		    DriverDebugFrequency);

    status = CONFIG_MGR_GetValueBool(
	"DecoderOldModesetForce",
	&DecoderOldModesetForce);

    XDEBUG_TRACE3_1("DecoderOldModesetForce=%s",
		    XBOOL_TO_STRING(DecoderOldModesetForce));

#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

XDEBUG_EXIT_POINT:
    return status;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::UpdateAvDevicesStatus(
    _in_ XCONNECTION     xcon,
    _in_ XBOOL           is_key_frame,
    _in_ XBOOL           is_reverse_blocks,
    _in_ XLONG           speed,
    _in_ XUSHORT         step_interval,
    _in_ XBOOL           enable_video,
    _in_ XBOOL           enable_audio)
/*!<
  \Description: Update the speed the whether video and audio are enabled or
  dislabled. If needed update decoders status accordingly
  Note that the filters remembers the current speed and if current video and
  audio are enabled or disabled. This functions checks the differences and
  updates the decoders accordingly.
  \Parameters:
  \- xcon : the xconnection the identifies the devices
  \- is_key_frame : if true speed should be i-frames otherwise smooth
  \- speed : if speed should be smooth - defines the speed
  \- step_interval : if i-frames mode - interval in ms between steps
  \- enable_video : If true video should be enabled, otherwise disabled
  \- enable_audio : If true audio should be enabled, otherwise disabled.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateAvDevicesStatus");

    XBOOL                 is_video_decoder_running;
    XBOOL                 is_video_ES_filter_running;
    XBOOL                 is_audio_decoder_running;
    XBOOL                 is_audio_ES_filter_running;
    XBOOL                 is_audio_discard_enabled;
    XBOOL                 should_video_decoder_run;
    XBOOL                 should_video_ES_filter_run;
    XBOOL                 should_audio_decoder_run;
    XBOOL                 should_audio_ES_filter_run;
    XBOOL                 should_audio_discard_be_enabled;
    CDISERVER_DECODING_MODE decoding_mode;
    ITEM_VARIABLE         item_var;
    DISPLAY_DECODER_MONITOR_EVENT decoder_monitor_event;

    /* no need to remember from previous speed, for the case we lit the flag,
       didn't inject any data and then set speed to smooth forward-
       which should have result in inject reverse discont before smooth forward data */
    m_should_inject_first_reverse_discontinuity = XFALSE;

    XDEBUG_TRACE1_6(
	"xcon=%d speed=%d is_key_frame=%d step_interval=%d enable_video=%s enable_audio=%s",
	xcon,
	speed,
	is_key_frame,
	step_interval,
	XBOOL_TO_STRING(enable_video),
	XBOOL_TO_STRING(enable_audio));

    /* resolve the current status of the decoders */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);

    /* resolve the future status of the decoders */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	is_key_frame,
	speed,
	step_interval,
	enable_video,
	enable_audio,
	&should_video_decoder_run,
	&should_video_ES_filter_run,
	&should_audio_decoder_run,
	&should_audio_ES_filter_run,
	&should_audio_discard_be_enabled);

    /* stop video decoder if needed */
    if (	(is_video_decoder_running && !should_video_decoder_run)
		|| 	SHOULD_RESET_STREAM_MODE(m_is_video_decoder_support_enhanced_modes, m_current_speed.decoding_speed, speed, m_current_speed.is_key_frame, is_key_frame)
	)
    {
	XDEBUG_TRACE1_0("stop video decoder");
	StopDecoders(
	    xcon,
	    XTRUE, /* stop video decoder */
	    XFALSE, /* do NOT ignore errors */
	    XFALSE, /* Do not stop audio decoder */
	    XFALSE /* do NOT ignore errors */
	    );
    }

    /* stop audio decoder if needed */
    if (is_audio_decoder_running && !should_audio_decoder_run)
    {
	XDEBUG_TRACE1_0("stop audio decoder");
	StopDecoders(
	    xcon,
	    XFALSE, /* do not stop video decoder */
	    XFALSE, /* do NOT ignore errors */
	    XTRUE, /* stop audio decoder */
	    XFALSE /* do NOT ignore errors */
	    );
    }

    /* stop video ES filter if needed */
    if (is_video_ES_filter_running && !should_video_ES_filter_run)
    {
	CDISERVER_StopVideoESFilter(
	    xcon,
	    CDIServerCallback,
	    this);
    }

    /* stop audio ES filter if needed */
    if (is_audio_ES_filter_running && !should_audio_ES_filter_run)
    {
	CDISERVER_StopAudioESFilter(
	    xcon,
	    CDIServerCallback,
	    this);
    }

    /* start video ES filter if needed */
    if (!is_video_ES_filter_running && should_video_ES_filter_run)
    {
	CDISERVER_StartVideoESFilter(
	    xcon,
	    CDIServerCallback,
	    this);
    }

    /* start audio ES filter if needed */
    if (!is_audio_ES_filter_running && should_audio_ES_filter_run)
    {
	CDISERVER_StartAudioESFilter(
	    xcon,
	    CDIServerCallback,
	    this);
    }

    /*
      if there's video - set decoding mode
      this must be done only when the deocders are stopped. This is ensured
      at this point, since we stopped the step fsm and did not yet start the
      decoders.

      We only set mode first time after opening decoder or when it changes.

      (we do it even if video is disabled.
      necessary for the sequence: disable video, set speed, enable video.
      Othwerwise, we would have set the decoding mode in this sequence only
      when the video is enabled. In this stage, some buffering has already been
      done. In BCM, setting the decoding mode causes flushing rate buffers,
      i.e. content loss. As a result there would have been an AV sync jamming.
    */
    if (HAS_VIDEO_COMPONENT(this) &&

	((m_current_speed.is_key_frame != is_key_frame) ||
	 (!m_was_video_decoding_mode_set) || /*all the conditioning above is before WP1874 in which a new case was added: change of direction in smooth mode*/
	 SHOULD_RESET_STREAM_MODE(m_is_video_decoder_support_enhanced_modes, m_current_speed.decoding_speed, speed, m_current_speed.is_key_frame, is_key_frame)))
    {
	/*
	  set the video decoding mode
	  Smooth - set the decoding mode to SKIP_AUTO if the drivers support
	  it. Otherwise set to SKIP_NONE
	  I-frames - Set the decoding mode to SKIP_P which means I-frames
	  only

	  IMPORTANT NOTE:
	  For I-frame trick modes we set the video decoding mode to I-frames
	  only, due to a problem in the mapping from CDI to the drivers` low
	  level API.
	  The problem is that the first call to step is the first time that
	  the drives understand that we are entering I-frame trick modes and
	  can only then configure the decoder. However this may be too late
	  since we started injecting data.
	  To work around this problem, before starting to inject data we
	  set the video decoding mode to I-frames only so that the driver
	  can configure the decoder in advance.

	  In the future we might want change CDI to set the video decoder
	  to step mode, and then just call step when we want to decode and
	  display the next frame
	*/
	decoding_mode.is_video_decoder_support_enhanced_modes = m_is_video_decoder_support_enhanced_modes;
	XDEBUG_TRACE1_1("About to set decoding mode. Note according to VD Caps && config file enhanced mode is%s supported", (m_is_video_decoder_support_enhanced_modes)?"":" not");
	if (is_key_frame == XFALSE)
	{
	    if (speed >= 0)
	    {
		XDEBUG_TRACE1_0("Smooth forward mode");
		decoding_mode.video_decoder_mode.streamMode = VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD;
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Smooth backward mode");
		decoding_mode.video_decoder_mode.streamMode = VIDEO_DECODER_STREAM_MODE_SMOOTH_REVERSE;
	    }
	    /* smooth */
	    if ((unsigned)m_video_decoding_modes & VIDEO_DECODER_SKIP_AUTO)
	    {
		/* driver support skip_auto, so we will set to this decoding mode */
		XDEBUG_TRACE1_0("Skip auto mode");
		decoding_mode.video_decoder_mode.u.skipMode = VIDEO_DECODER_SKIP_AUTO;
	    }
	    else
	    {
		/* driver does not support SKIP_AUTO - set to SKIP_NONE */
		XDEBUG_TRACE1_0("Skip none mode");
		decoding_mode.video_decoder_mode.u.skipMode = VIDEO_DECODER_SKIP_NONE;
	    }
	}
	else
	{
	    decoding_mode.video_decoder_mode.streamMode = VIDEO_DECODER_STREAM_MODE_IFRAME;
	    /* I-frames only - set to SKIP_P */
	    decoding_mode.video_decoder_mode.u.skipMode = VIDEO_DECODER_SKIP_P;
	    XDEBUG_TRACE1_0("Iframe mode");
	    if (decoding_mode.is_video_decoder_support_enhanced_modes) {
		m_p_item_running_jobs->GetVariableMDSupportedFeaturesAccordingToDecoderCaps(&item_var);
		if (item_var.u.metadata_features.features_bitmask & ((XULONG) MS_META_FEATURE_IFRAME_INDEXING))
		{
		    XDEBUG_TRACE1_0("Metadata reported exact indexing on this item!");
		    decoding_mode.video_decoder_mode.u.iFrameMode = VIDEO_DECODER_IFRAME_INJECTION_MODE_EXACT;
		}
		else
		{
		    XDEBUG_TRACE1_0("Metadata did not report exact indexing on this item!");
		    decoding_mode.video_decoder_mode.u.iFrameMode = VIDEO_DECODER_IFRAME_INJECTION_MODE_NON_EXACT;
		}
	    }
	}

	CDISERVER_SetVideoDecodingMode(
	    m_current_xcon,
	    m_video_decoder_fd,
	    &decoding_mode,
	    SetVideoDecodingModeCallback,
	    this);

	m_was_video_decoding_mode_set = XTRUE;
    }
    /* Needed by broadcom: if we are passing to smooth reverse,
       inject a reverse discontinuity. CDI spec is a bit ambiguous
       if it is required or not.  */
    if(is_reverse_blocks &&
       (m_current_speed.is_reverse_blocks == XFALSE))
    {
	/* we inject it only before the data injection - to avoid injection
	   of discontinuity only, in case we are already in BOF (which result in not raising EOCI)
	   and to keep the coherency of the read & monitor FSM */
	m_should_inject_first_reverse_discontinuity = XTRUE;
	XDEBUG_TRACE1_1("-MS_SMOOTH_REWIND- mark we need to inject 1st reverse discontinuity,"
			" on chunk_counter %d.", m_chunks_counter);
    }


    /* enable audio discard if needed */
    if (!is_audio_discard_enabled && should_audio_discard_be_enabled)
    {
	CDISERVER_EnableDecodersDiscard(
	    m_current_xcon,
	    m_audio_decoder_fd,
	    -1, /* subtitles in normal playback are not handled by MS */
	    CDIServerCallback,
	    this);
    }

    /* if going to smooth mode */
    if (HAS_VIDEO_COMPONENT(this) && (is_key_frame == XFALSE))
    {
	/* Sanity check - either we are in pause or fast forward or smooth rewind is supported */
	MS_ASSERT((speed >= 0) || (MSFeatureCdiIssue8Support == XTRUE));

	/* avoid setting the speed to negative value if drivers do not support it */
	if ((speed >= 0) || (MSFeatureCdiIssue8Support == XTRUE))
	{
	    int previous_speed = m_current_speed.decoding_speed;
	    int speed_to_set = (int)speed;

	    /* On pause, we set the speed to 1000.
	       This is since the typical use case after pause is normal playback.
	       Also In pause, some drivers need to be signaled in advance that
	       the new data being injected is not discontinous. For that the
	       speed should be set to 1000 before the injection
	       Note that by default the construct set the decoding speed to 0, but
	       also the video decoder default speed is 1000. Also cdi server
	       makes sure the initial video decoder speed is 1000 when preparing the
	       video decoder.
	    */
	    if (m_current_speed.decoding_speed == 0)
	    {
		previous_speed = 1000;
	    }
	    if (speed == 0)
	    {
		speed_to_set = 1000;
	    }

	    /* if
	       we enabled video for the first time (we are in smooth speed) OR
	       we moved from I-frames to smooth OR
	       need to change the decoder speed that we previoulsy set
	       then set the video decoder speed.
	    */
	    if ((!m_is_video_enabled && enable_video)  ||
		m_current_speed.is_key_frame ||
		(previous_speed != speed_to_set))
	    {
		/* set the video decoder speed */
		CDISERVER_SetSpeed(xcon,
				   m_video_decoder_fd,
				   (int)speed_to_set,
				   SetSpeedCallback,
				   this);
	    }
	}

    }

    /*
      Disable audio discard if needed
      Important to call that after setting the speed back to 1000!
    */
    if (is_audio_discard_enabled && !should_audio_discard_be_enabled)
    {
	CDISERVER_DisableDecodersDiscard(
	    xcon,
	    m_audio_decoder_fd,
	    -1, /* subtitles in normal playback are not handled by MS */
	    CDIServerCallback,
	    this);
    }

    /* start video decoder if needed */
    if ((!is_video_decoder_running && should_video_decoder_run) || (SHOULD_RESET_STREAM_MODE(m_is_video_decoder_support_enhanced_modes, m_current_speed.decoding_speed, speed, m_current_speed.is_key_frame, is_key_frame)&&speed))
    {
	StartDecoders(
	    xcon,
	    XTRUE, /* start video decoder */
	    XFALSE /* do not start audio decoder */
	    );
    }

    /* start audio decoder if needed */
    if (!is_audio_decoder_running && should_audio_decoder_run)
    {
	StartDecoders(
	    xcon,
	    XFALSE, /* do not start video decoder */
	    XTRUE /* start audio decoder */
	    );
    }

    /*
      store the new speed and video/audio status

      Note: Values must be set after stopping the step fsm since otherwise
      the step fsm may find itself in smooth playback before it stopped stepping.

      Note: Similary, values must be set before starting the step fsm, otherwise
      the step fsm will find itself trying to start stepping but the filter
      is not yet in I-frame trick modes.
    */
    m_current_speed.is_key_frame = is_key_frame;
    m_current_speed.decoding_speed = speed;
    m_current_speed.step_interval = step_interval;
    m_current_speed.is_reverse_blocks = is_reverse_blocks;
    m_is_video_enabled = enable_video;
    m_is_audio_enabled = enable_audio;

    /*
      if both decoders were stopped and at least one is now running,
      notify the monitoring fsm.
    */
    if ((!is_video_decoder_running && !is_audio_decoder_running) &&
	(should_video_decoder_run || should_audio_decoder_run))
    {
	decoder_monitor_event.type =
	    E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STARTED;
	DecoderMonitorFsm(&decoder_monitor_event);
    }

    /*
      if at least one decoder was running and now both are stopped,
      we should notify the monitoring fsm so it will stop monitoring
    */
    if ((is_video_decoder_running || is_audio_decoder_running) &&
	(!should_video_decoder_run && !should_audio_decoder_run))
    {
	decoder_monitor_event.type =
	    E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STOPPED;
	DecoderMonitorFsm(&decoder_monitor_event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SendDataWasRead(
    _in_ XBOOL           discard_uncompleted_chunks,
    _in_ XBOOL           consider_all_data_completed,
    _in_ XBOOL           modify_fsm_state)
/*!<
  \Description: Send data was read for from the most previous chunk released
  and not reported to the last one completed
  \Parameters:
  \- discard_uncompleted_chunks : discard all the data that was not read.
  \- modify_fsm_state : if TRUE modify the display fsm state accoring to Q state.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");

    int                           last_completed_chunk_index;
    uint32_t                      num_uncompleted_chunks;
    int                           i;
    uint32_t                      reserved_chunk_id_mask = 0 ;
    SRC_PUSH_DATA_WAS_READ_INFO   data_was_read_info;
    DISPLAY_DECODER_MONITOR_EVENT decoder_monitor_event;

    XDEBUG_TRACE2_5("last_completed_chunk_id=%d, discard_uncompleted_chunks=%s "
		    "consider_all_data_completed %s, next_release_index=%d, "
		    "num_chunks_in_q=%d",
		    m_last_completed_chunk_id,
		    XBOOL_TO_STRING(discard_uncompleted_chunks),
		    XBOOL_TO_STRING(consider_all_data_completed),
		    m_next_release_index,
		    m_num_chunks_in_q);

    /* Queue must have some chunks before reporting data was read */
    MS_ASSERT(m_num_chunks_in_q > 0);

    /* search for the index of the completed chunk */
    for (num_uncompleted_chunks = 0 ;
	 num_uncompleted_chunks < m_num_chunks_in_q ;
	 ++num_uncompleted_chunks)
    {
	i = (m_next_release_index - num_uncompleted_chunks) - 1;
	if (i < 0)
	{
	    i += MAX_RELEASE_HISTORY;
	}

	/* if the BP is stuck with some data, but not all data was really eaten
	   (on DVB-Iframes cleanup), consider all chunks as completed. */
	if (consider_all_data_completed)
	{
	    break;
	}


	XDEBUG_TRACE2_2("Looking at chunk %d chunk id %d\n",
			i,
			m_release_history[i].chunk_id);
	if (m_release_history[i].chunk_id ==
	    m_last_completed_chunk_id)
	{
	    break;
	}
    }

    /* make sure some chunks were completed */
    if (num_uncompleted_chunks == m_num_chunks_in_q)
    {
	/* Could be because drivers have sent another QUEUE EMPTY event,
	   although CDI spec states this event shouldn't be sent twice.
	   We are ignoring this event, and not sending data was read. */
	XDEBUG_WARN1_2("Could not find completed chunk in release history: "
		       "num_chunks_in_q=%d, last_completed_chunk_id=%d.",
		       m_num_chunks_in_q,
		       m_last_completed_chunk_id);
    }

    /* calculate the index of the last completed chunk */
    last_completed_chunk_index =
	(m_next_release_index- num_uncompleted_chunks) - 1;
    if (last_completed_chunk_index < 0)
    {
	last_completed_chunk_index += MAX_RELEASE_HISTORY;
    }

    /* set i to the first chunk that was not yet reported,
       in order to loop and accumulate bytes to report. */
    i = m_next_release_index - m_num_chunks_in_q;
    if (i < 0)
    {
	i += MAX_RELEASE_HISTORY;
    }

    /* update the number of bytes the were read, decrement num_chunks_in_q */
    data_was_read_info.bytes_read = 0;
    while (m_num_chunks_in_q > num_uncompleted_chunks)
    {
	XDEBUG_TRACE3_3("Gathering DataWasRead info. Current chunk index %d, "
			"size %d, garbage %d",
			i,
			m_release_history[i].size,
			m_release_history[i].garbage_bytes);
	reserved_chunk_id_mask = ((uint32_t)1 << (m_release_history[i].chunk_id % m_max_chunks));
	if(m_reserved_chunks_bitmask & reserved_chunk_id_mask  )
	{
	    XDEBUG_TRACE1_2("free reserved %d for chunk %lu ",
			    m_release_history[i].chunk_id % m_max_chunks,
			    m_release_history[i].chunk_id);
	    /* turn off the bit indicates reserved area was used. */
	    m_reserved_chunks_bitmask &=
		~(uint32_t)(reserved_chunk_id_mask);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    PrintReservedBitmask(m_reserved_chunks_bitmask ,
				 m_max_chunks);
#endif
	}

	data_was_read_info.bytes_read +=
	    m_release_history[i].size +
	    m_release_history[i].garbage_bytes;
	--m_num_chunks_in_q;
	++i;
	if (i == MAX_RELEASE_HISTORY)
	{
	    i = 0;
	}
    }

    /* if requested - discard all the chunks that were not complete */
    if (discard_uncompleted_chunks)
    {
	/* we could have asserted if the num_chunks_in_q != 0 now, but
	   maybe we have "uncompleted" chunks that were not released at all. */
	m_num_chunks_in_q = 0;
    }

    /* raise a flag that we are done processing if queue is empty */
    if (m_num_chunks_in_q == 0)
    {
	/* Raise the processing_done flag */
	data_was_read_info.processing_done = XTRUE;

	/* set state */
	if (modify_fsm_state)
	{
	    ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_Q_EMPTY);
	}

	/* notify monitor fsm that the chunk input queue has emptied */
	decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_Q_EMPTIED;
 	DecoderMonitorFsm(&decoder_monitor_event);
    }
    else
    {
	/* Clear the processing_done flag */
	data_was_read_info.processing_done = XFALSE;

	/* set state */
	if (modify_fsm_state)
	{
	    ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q);
	}
    }

    /* @todo the handling of delayed_data_was_read_bytes should be done in the FSM itself
       and should be remove from here */
    if (IsChunkInputQFull()== XFALSE)
    {
        /* send the info to the source */
	if(m_delayed_data_was_read_bytes !=0)
	{
	    data_was_read_info.bytes_read += m_delayed_data_was_read_bytes ;
	    m_delayed_data_was_read_bytes = 0 ;
	}
	/* send the info to the source */
	m_p_attached_src->DataWasRead(this,
				      MS_STATUS_OK,
				      &data_was_read_info);
    }
    else
    {
	m_delayed_data_was_read_bytes += data_was_read_info.bytes_read;
	XDEBUG_TRACE1_0("don't send data was read as we don't want to trigger RN");
    }
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
void DISPLAY_FILTER::PrintReservedBitmask(_in_ uint32_t chunks_bitmask,
						 _in_ uint32_t bitmask_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintReservedBitmask");
    uint32_t base = 1;
    uint32_t counter;
    char mask_in_string[50]= {'\0'} ;
    char temp_string[5] = {'\0'};

    base <<= bitmask_size ;
    XDEBUG_TRACE1_0("reserved chunks bitmask is ");
    XDEBUG_TRACE1_0("-----------------------");
    for(counter=0 ; counter < bitmask_size ; ++counter)
    {
	sprintf(temp_string ,"%d-" , ( base & chunks_bitmask) ? 1 : 0);
	strcat(mask_in_string , temp_string ) ;
	base >>=1 ;
    }
    XDEBUG_TRACE1_1("%s " ,mask_in_string);
    XDEBUG_TRACE1_0("-----------------------");

}
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::RequestMoreDataFromSource()
/*!<
  \Description: Request more data from the source by Sending an empty data
  read to the source. This will inform the source that no bytes were read
  yet but this filter is ready to accept more data.
  \Parameters:
  \Returns: True if the buffer is below threshold; Otherwise false.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestMoreDataFromSource");

    /* send data was read for zero bytes */
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE3_0("");

    /*
      inform that no data was read and previous
      data is still being processed
    */
    data_was_read_info.processing_done = XFALSE;
    data_was_read_info.bytes_read = 0;
    MS_ASSERT(m_delayed_data_was_read_bytes == 0);
    m_p_attached_src->DataWasRead(this, MS_STATUS_OK,
				  &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PerformStep(_in_ XBOOL          reset_clock)
/*!<
  \Description:
  \Parameters:
  and reset stepping start time.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PerformStep");

    uint32_t step_timeout;
    if (reset_clock)
    {
	m_steps_start_time = MS_PORT_GetTimeInMilli();
	m_steps_counter = 0;
    }

    /* increment the number of steps performed */
    m_steps_counter++;


    /* set appropriate timeout according to stream type */
    if(HAS_VIDEO_COMPONENT(this))
    {
	/* timeout to wait is calculated according to a percentage of the
	   step interval (step interval itself was calculated according to
	   the number of IFrames in the stream)

	   e.g. for percentage = 80 %
 	   in case we have 8 i_frames per second: step_interval will be 125 ms
	   and thus timeout will be 100 mili
 	   in case we have 4 i_frames per second: step_interval will be 250 ms
	   and thus timeout will be 200 mili
	*/

	step_timeout =
	    ((uint32_t)DisplayStepTimeoutPercentage * m_current_speed.step_interval) /
	    ((uint32_t)100);

	XDEBUG_TRACE1_3("step interval=%d, counter=%d timeout=%d",
			m_step_interval,
			m_steps_counter,
			step_timeout);

	/* Set timeout timer. In general should not occur */
	m_frame_decoded_timeout_timer.Set(step_timeout);

	/* step to next i-frame */
	CDISERVER_CallMeNow(cdiserver_ctx_StepToNextIframe, this);
    }
    /* Maybe in the future we'll have audio encoding type , thus this logic will be changed */
    else if(HAS_AUDIO_COMPONENT(this))
    {
	/*don't have I-Frames per second . so can't use percentage. */
	step_timeout = (uint32_t)DisplayStepTimeoutAudio;

	XDEBUG_TRACE1_3("step interval=%d, counter=%d timeout=%d",
			m_step_interval,
			m_steps_counter,
			step_timeout);
	/* Set timeout timer */
	m_frame_decoded_timeout_timer.Set(step_timeout);
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; trace is out in release */
	XDEBUG_TRACE1_0("No Audio/Video ???? ");
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ContinueToNextStep()
/*!<
  \Description:
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ContinueToNextStep");

    XULONG               current_time_diff;
    XULONG               expected_time_diff; /* expected time diff when next
						step is required */
    int                  sleep_time;
    SRC_CMD              cmd;

    /* calculate the sleep time */
    current_time_diff = MS_PORT_GetTimeInMilli() - m_steps_start_time;
    expected_time_diff = m_step_interval * m_steps_counter;
    sleep_time = (int)(expected_time_diff - current_time_diff);

    /*
      In the good case we can sleep until next step
    */
    if (sleep_time > 0)
    {
	StepFsm_SetState(E_DISPLAY_STEP_ST_SLEEPING);

	/* sleep until next step */
	m_sleep_timer.Set(sleep_time);

	XDEBUG_TRACE1_5("Sleeping till next display time step interval=%d, "
			"counter=%d, expected_time_diff=%d, "
			"current_time_diff=%d, sleep=%d",
			m_step_interval,
			m_steps_counter,
			expected_time_diff,
			current_time_diff,
			sleep_time);
    }
    else /* time has arrived */
    {
	/* we need to step - check if again */
	if (m_num_i_frames_released > 0)
	{
	    /* Change state */
	    StepFsm_SetState(E_DISPLAY_STEP_ST_STEPPING);

	    /*
	      check if absolute time is larger then max delay for recovery
	      Note that sleep_time is negative. If it is possitive, then
	      we would have entered the first if, and changed to sleeping state
	    */
	    if ((-1*sleep_time) > (int) DisplayIFrameDelayForRecovery)
	    {
		XDEBUG_WARN1_1("I-frame display is delayed by %d - recovering",
			       (-1*sleep_time));

		/* step & recover clock */
		PerformStep(XTRUE);

	    }
	    else /* still not too late */
	    {
		XDEBUG_TRACE2_1("I-frame display is delayed by %d - trying to catch up",
				(-1*sleep_time));

		/* step */
		PerformStep(XFALSE);
	    }
	}
	else
	{
	    XDEBUG_WARN1_0("Delayed - need to step, BUT NO I-FRAME RELEASED!");

	    /* Change state */
	    StepFsm_SetState(E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME);

	    /* start starvation timer - use the timeout used for smooth playback */
	    m_missing_I_frame_starvation_timer.Set(DecoderEventMonitorDelay);

	    XDEBUG_WARN1_0("-MS_DISPLAY- Missing I-frame in trick modes. "
			   "Raise DEST_FINISHED_CONSUMING_DATA.");
	    /*
	      decoder finished consuming data. send command - this may
	      trigger EOF notification to client
	    */
	    cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
	    m_p_attached_src->Command(this, &cmd);
	}
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FlushChunkInputQ()
/*!<
  \Description : request CDI server to flush the chunk input Q.
  Before this, determine if video decoder is stopped, and if yes, pass its fd
  to the cdi server to empty buffers, to avoid dead lock (in case the rate
  buffer is full, decoder stopped, and a DMA of more data cannot finish).
  \Parameters :
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlushChunkInputQ");

#if defined(MS_USES_ES_FILTERS)
    /* Spare stoping ES filters between steps. this is big
       overhead for BCM as they close/open decoders due to this operation.
       Note: when transition is made from smooth to I-Frame then we'll stop
       the ES-Filters (is_key_frame = false) .
       the parameter 'is_key_frame' will stay 'false' till after we
       resume the ES-Filters.    */


	/* On the BRCM 7356 there seems to be a drivers' bug which causes kernel panic(!) if MS tries to start ES filters after chunk input flush, after transcoding has finished. So there's a work around in display chunk to avoid ES filter stop and start for transcoding chain. The IF condition below is workaround for this. IMS #[CASE#752549]:  Updated - [7356-TataSkyHDPVR] Kernel panic during transcoding with debug build. If this WA will stay in MS then there should be some thought about the design and call sequences. */
	if (((m_p_item_running_jobs->GetXconType() == MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET) ||
		 (m_p_item_running_jobs->GetXconType() == MS_XCON_TYPE_TRANSCODE_TO_DISK)) &&
		(NoESFilterStopStartInChunkInputFlush == XTRUE))
	{
		XDEBUG_WARN1_0("Transcoding to network on 7356 STB - avoiding ES filter stop before chunk input flush as ES filter should be in stopped state aready!!!");
	}
	else
	{
		if(!(m_current_speed.is_key_frame))
		{
			StopESFiltersBeforeChunkInputFlush();
		}
	}
#else

    XBOOL              is_video_decoder_running;
    XBOOL              is_video_ES_filter_running;
    XBOOL              is_audio_decoder_running;
    XBOOL              is_audio_ES_filter_running;
    XBOOL              is_audio_discard_enabled;

    /* check the AV devices status */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);

    /* if during step, video decoder might be in STEP_DECODING mode and should
       be stopped. However, we cannot know its state, so the "stop" might be
       unnecessary and fail. So we should mark the cdi server to ignore it */
    if (m_step_state == E_DISPLAY_STEP_ST_STEPPING)
    {
	CDISERVER_CallMeNow(cdiserver_ctx_StopDecoderAfterStepCallback,
			    this);
    }

    /* As a workaround issue the empty buffesr command to the cdi server */
    XDEBUG_TRACE3_0("Emptying Rate buffer hack to make sure queue empty");
    EmptyBuffers(HAS_VIDEO_COMPONENT(this), /* clear video if exists */
		 is_video_decoder_running,
		 HAS_AUDIO_COMPONENT(this), /* clear audio if exists */
		 is_audio_decoder_running,
		 XNULL);
#endif

    /*
      ask the cdi server to call empty chunk input queue
      the response will arrive via an event on the chunk input fd.
      if decoders are stopped, empty rate buffers first,
      to avoid deadlock in case the rate buffers are almost full,
      and an ongoing chunk DMA cannot finish because of that.
    */
    m_is_flushing_Q = XTRUE;

    XDEBUG_TRACE1_0("requesting cdi server to flush Q");
    CDISERVER_EmptyChunkInputQueue(m_current_xcon,
				   m_chunk_input_fd,
				   -1,
				   EmptyChunkInputQueueCallback,
				   this);

}

#if defined(MS_USES_ES_FILTERS)
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResumeESFiltersAfterChunkInputFlush()
/*!<
  \Description : Starts the ES filters which were stopped for the duration of
  flushing the chunk input queue.
  \Parameters :
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XBOOL              is_video_decoder_running;
    XBOOL              is_video_ES_filter_running;
    XBOOL              is_audio_decoder_running;
    XBOOL              is_audio_ES_filter_running;
    XBOOL              is_audio_discard_enabled;
    XDEBUG_DEFINE_FUNC_INFO("ResumeESFiltersAfterChunkInputFlush");
	XDEBUG_TRACE1_0("IN");

    /* check the AV devices status */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);
    /*
      restart the ES filter that were stopped for the duration of the
      flush chunk input
    */
    if (is_video_ES_filter_running)
    {
	/* call the start video ES filter via the CDI server */
	CDISERVER_StartVideoESFilter(
	    m_current_xcon,
	    CDIServerCallback,
	    this);
    }
    if (is_audio_ES_filter_running)
    {
	/* call the start audio ES filter via the CDI server */
	CDISERVER_StartAudioESFilter(
	    m_current_xcon,
	    CDIServerCallback,
	    this);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::StopESFiltersBeforeChunkInputFlush()
/*!<
  \Description : Starts the ES filters which were stopped for the duration of
  flushing the chunk input queue.
  \Parameters :
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XBOOL              is_video_decoder_running;
    XBOOL              is_video_ES_filter_running;
    XBOOL              is_audio_decoder_running;
    XBOOL              is_audio_ES_filter_running;
    XBOOL              is_audio_discard_enabled;
    XDEBUG_DEFINE_FUNC_INFO("StopESFiltersBeforeChunkInputFlush");
	XDEBUG_TRACE1_0("IN");

    /* check the AV devices status */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);

    /*
      stop the ES filters
      This will quickly cause the injected packets to be quickly discraded
      instead of sending them to the relevant rate buffer. It is especially
      important if the rate buffer is full, in which case without this call
      the DMA may get stuck forever
    */
    if (is_video_ES_filter_running)
    {
	/* call the stop video ES filter via the CDI server */
	CDISERVER_StopVideoESFilter(
	    m_current_xcon,
	    CDIServerCallback,
	    this);
    }
    if (is_audio_ES_filter_running)
    {
	/* call the stop audio ES filter via the CDI server */
	CDISERVER_StopAudioESFilter(
	    m_current_xcon,
	    CDIServerCallback,
	    this);
    }
}

#endif

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::AddChunksToChunkInput(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Add the first chunk and the aux chunk to the chunk input queue
  Also updates the filter's release history with the new releases. History
  must be kept to be able to correctly report about the data that was read
  when chunks are completed and in order to be able to estimate the user
  position according to the amount of data in the rate buffers.
  \Parameters:
  \- p_info : The read needed info that arrived from the source.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddChunksToChunkInput");

    int                         i;
    uint32_t                    chunk_id;
    CHUNK_RELEASE_INFO          chunks[MAX_CHUNKS];

    /* data received is supposed to be whole packets only */
    MS_ASSERT(p_info->header.offset_into_first_packet == 0);

    /* when there is auxiliary, a packet might be cut at the buffer end */
    MS_ASSERT(((p_info->header.num_bytes_aux == 0) &&
	       ((((p_info->header.num_bytes -
		   p_info->header.garbage_bytes_before) -
		  p_info->header.garbage_bytes_after) %
		 DEMUX_PACKET_SIZE) == 0))
	      ||
	      ( p_info->header.num_bytes_aux != 0));

    /* initialize the chunks */
    memset(chunks, 0, sizeof(chunks));

    /* setup the 4 chunks according to alignment requirements */
    ResolveChunksAlignments(p_info, chunks);

    /* loop over chunks and add them to release history */
    for (i=0; i<MAX_CHUNKS ; i++)
    {
	if (chunks[i].num_bytes != 0)
	{
	    /* verify start address meets chunk input alignment */
#ifdef ENABLE_LP64_SUPPORT
        MS_ASSERT(((uintptr_t)chunks[i].start_address %
		       m_chunk_input_required_alignment) == 0);
#else
	    MS_ASSERT(((uint32_t)chunks[i].start_address %
		       m_chunk_input_required_alignment) == 0);
#endif /*ENABLE_LP64_SUPPORT*/
	    chunk_id = AddReleaseToHistory(
		&chunks[i].first_packet_number,
		&chunks[i].last_packet_number,
		&chunks[i].first_packet_time_stamp,
		&chunks[i].last_packet_time_stamp,
		(const XI64*)XNULL, /* PTS unknown yet */
		chunks[i].num_bytes,
		chunks[i].garbage_bytes,
		XFALSE, /* is_discontinuity */
		XTRUE /* really released */);

	    XDEBUG_TRACE3_2("Added chunk to chunk input queue of size %d, ID %d",
			    chunks[i].num_bytes, chunk_id);

            DoPageAlignedMemSync(chunks[i].start_address, chunks[i].num_bytes);

	    /* Ask the cdi server to add the chunk to the chunk input's queue */
	    CDISERVER_AddChunkToChunkInput(
		m_chunk_input_fd,
		chunks[i].start_address,
		(unsigned int)chunks[i].num_bytes,
		chunk_id,
		MSFeatureCdiIssue8Support,
		AddChunkToChunkInputCallback,
		this);

	}
    }
}

void DISPLAY_FILTER::DoPageAlignedMemSync(char *p_chunk_start_addr, XULONG chunk_size)
{
/*!<
  \Description: Doing Page alignment with chunk start address before memsync
  \Parameters:
  \- p_chunk_start_addr : Start address of the chunk
  \- chunk_size : Size of the chunk
  \Returns: None
  \*---------------------------------------------------------------------------*/
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t    memsync_start_address ;
    uintptr_t    memsync_end_address ;
#else
    uint32_t    memsync_start_address ;
    uint32_t    memsync_end_address ;
#endif /*ENABLE_LP64_SUPPORT*/
    XDEBUG_DEFINE_FUNC_INFO("DoPageAlignedMemSync");

#ifdef ENABLE_LP64_SUPPORT
        memsync_start_address =
            (uintptr_t)ROUND_DOWN((uintptr_t)p_chunk_start_addr,
                            MS_PORT_GetPageSize());
        memsync_end_address =
            (uintptr_t)ROUND_UP(((uintptr_t)p_chunk_start_addr + (int)chunk_size),
                          MS_PORT_GetPageSize()) ;
#else
        memsync_start_address =
            (uint32_t)ROUND_DOWN((uint32_t)p_chunk_start_addr,
                            MS_PORT_GetPageSize());
        memsync_end_address =
            (int)ROUND_UP(((uint32_t)p_chunk_start_addr + (uint32_t)chunk_size),
                          MS_PORT_GetPageSize()) ;
#endif /*ENABLE_LP64_SUPPORT*/
        XDEBUG_TRACE1_5("memsync to chunk_start_addr %p , chunk_size %lu , "
                        "sync start address %p , sync end address %p , pagesize %u" ,
                        p_chunk_start_addr ,
                        chunk_size,
                        memsync_start_address,
                        memsync_end_address,
                        MS_PORT_GetPageSize());

        if((memsync_start_address + (uint32_t)MS_PORT_GetPageSize()) >
           memsync_end_address)
        {
            XDEBUG_ASSERT_ZERO("Sync addresses are not reasonable");
        }
        /*
          when calling msync address must be aligned to PAGEISZE.
          if start adress is between two pages , then we have to round down and check if the
          end address ends before the rounded page size.
        */
#ifdef ENABLE_LP64_SUPPORT
        MS_PORT_MemSync((uintptr_t*)memsync_start_address,
                        (uintptr_t)memsync_end_address-(uintptr_t)memsync_start_address);
#else
        MS_PORT_MemSync((uint32_t*)memsync_start_address,
                        (uint32_t)memsync_end_address-(uint32_t)memsync_start_address);
#endif
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveChunksAlignments(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info,
						    _in_ CHUNK_RELEASE_INFO               *chunks)
/*!<
  \Description: Add the first chunk and the aux chunk to the chunk input queue
  Also updates the filter's release history with the new releases. History
  must bekep to be able to correctly report about the data that was read
  when chunks are completed and in order to be able to estimate the user
  position according to the amount of data in the rate buffers.
  \Parameters:
  \- p_info : The read needed info that arrived from the source
  \- chunks : chunks info array, to fill with calculated chunks
  \- chunks_num : number of chunks in array
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveChunksAlignments");

    /*
      in non-smooth modes, we might be pushing data which is not whole
      packets or whose address is not aligned. Why?
      We requested whole packets from disk, but disk moved back to section
      start and added some bytes, non-whole packets.

      The problem might happen when:
      1) if when skipping the garbage bytes, we arrive at an address which is
      not 16 aligned.
      2) if we have auxilliary, and the wrap-around was in mid-packet.

      Solution: release problematic packets from a separate chunk in reserved memory
    */
    int i;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t alignment_mod;
#else
    int alignment_mod;
#endif /* ENABLE_LP64_SUPPORT */
    int part_packet;
    int 	reserved_chunk_id      = 0 ;
    uint32_t 	reserved_chunk_id_mask = 0 ;
    int      packet_size = DEMUX_PACKET_SIZE;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t    data_start_address = 0 ;
    intptr_t 	memsync_start_address ;
    intptr_t    memsync_end_address ;
#else
    uint32_t    data_start_address = 0 ;
    int 	memsync_start_address ;
    int         memsync_end_address ;
#endif /*ENABLE_LP64_SUPPORT*/
    XI64        chunk_num_packets64 ;

    /* This is chunk's: lcm of chunk input alignment and packet_size */
    int lcm = MSUTILS::Lcm( packet_size,
			   (unsigned int)m_chunk_input_required_alignment);

    /*in this function we're using only 3 chunks. make sure we have atleast 3*/
    MS_ASSERT(MAX_CHUNKS >= 3 ) ;

#ifdef ENABLE_LP64_SUPPORT
    data_start_address = (uintptr_t)(p_info->header.p_src +
				    p_info->header.garbage_bytes_before);

    /* verify that start address is aligned    */
    alignment_mod = (uintptr_t) (((uintptr_t)p_info->header.p_src +
			    p_info->header.garbage_bytes_before) %
			   m_chunk_input_required_alignment);
#else
    data_start_address = (uint32_t)(p_info->header.p_src +
				    p_info->header.garbage_bytes_before);

    /* verify that start address is aligned    */
    alignment_mod = (int) (((uint32_t)p_info->header.p_src +
			    p_info->header.garbage_bytes_before) %
			   m_chunk_input_required_alignment);
#endif /*ENABLE_LP64_SUPPORT*/
    /* verify that we have reserved memory or there is no problem */
    MS_ASSERT((alignment_mod == 0) ||
	      (m_reserved_chunk_size &&
#ifdef ENABLE_LP64_SUPPORT
           ((((uintptr_t)m_p_buffer + (uint32_t)m_chunk_input_buffer_size) %
#else
	       ((((uint32_t)m_p_buffer + (uint32_t)m_chunk_input_buffer_size) %

#endif /*ENABLE_LP64_SUPPORT*/
		 (uint32_t)m_chunk_input_required_alignment) == 0)));

    if (alignment_mod != 0 )
    {
	/* in this case the buffer will look like (the G_before or G_after can be 0:     */
	/* [  G_after |  ....  | G_before  |  Data  | G_after  ] */
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) && /* G_before is all in the src buffer */
	   !((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes) && /* Data is all in the src buffer */
	   (p_info->header.garbage_bytes_after > (p_info->header.num_bytes -  p_info->header.packet_bytes_data - p_info->header.garbage_bytes_before))) /* G_after is spanning on the src and aux buffers */
	{
	    XDEBUG_WARN1_0("the buffer looks like [  G_after |  ....  | G_before  |  Data  | G_after  ] and (alignment_mod != 0 ) . that might be a problem !.");
	}


	/*@hack +  @todo m_chunks_counter will be formally assigned to this
	  chunk only on add to release history. as it points to the
	  next chunk available. we need to assign chunk_ids in this
	  function instead of in add to release history */

	reserved_chunk_id = (uint32_t)(m_chunks_counter % m_max_chunks) ;

	XDEBUG_TRACE1_4("Use reserved %d for chunk ID %d "
			"unaligned data start %d, alignment %d ",
			reserved_chunk_id,
			m_chunks_counter,
#ifdef ENABLE_LP64_SUPPORT
			(uintptr_t)p_info->header.p_src + (uintptr_t)p_info->header.garbage_bytes_before,
#else
			(uint32_t)p_info->header.p_src + (int)p_info->header.garbage_bytes_before,
#endif /*ENABLE_LP64_SUPPORT*/
			m_chunk_input_required_alignment);

	/* check that in the given alignment , non aligned chunk is possible */
	XDEBUG_ASSERT((packet_size % m_chunk_input_required_alignment) != 0 );

	reserved_chunk_id_mask  = (uint32_t)1 << reserved_chunk_id ;

	/* make sure the reserved place is not already occupied */
	XDEBUG_ASSERT((m_reserved_chunks_bitmask & (reserved_chunk_id_mask))==0) ;
	/* mark the reserved as occupied. */
	m_reserved_chunks_bitmask |= reserved_chunk_id_mask ;

	/* start address should be the at the end of the chunk input buffer
	   added to the offset accroding to the chunk ID */

	chunks[0].start_address =
	    (((char *)m_p_buffer +
	      m_chunk_input_buffer_size)) +
	    (reserved_chunk_id * m_reserved_chunk_size);

#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_TRACE1_2("chunk[0] start address is %ld ,p_buffer start is %ld" ,
			chunks[0].start_address, m_p_buffer );
#else
	XDEBUG_TRACE1_2("chunk[0] start address is %d ,p_buffer start is %d" ,
			chunks[0].start_address, m_p_buffer );
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	PrintReservedBitmask(m_reserved_chunks_bitmask ,
			     m_max_chunks);
#endif

	/* start address of reserved chunks should also
           be aligned to chunk_input_required_alignment  */
#ifdef ENABLE_LP64_SUPPORT
    XDEBUG_ASSERT(((uintptr_t)chunks[0].start_address %
#else
	XDEBUG_ASSERT(((uint32_t)chunks[0].start_address %
#endif /*ENABLE_LP64_SUPPORT*/
		       m_chunk_input_required_alignment )
		      == 0 );

       	/*
	  num packets to move to a separate chunk is:
	  alignment mod * lcm / alignment
	  e.g. if addr%16==4, move one packet (188B) to a separate chunk
	  we have two restrictions:
	  1. copied size is multiple of packets.
	  2. address to start the next chunk is aligned.
	*/

        /* make sure the num bytes is smaller then the amount to copy */
	XDEBUG_TRACE1_3("header.num_bytes = %d , header.garbage_bytes_before = %d , header.garbage_bytes_after = %d",
			p_info->header.num_bytes,
			p_info->header.garbage_bytes_before,
			p_info->header.garbage_bytes_after);

	chunks[0].num_bytes = MIN(p_info->header.packet_bytes_data,
				  (uint32_t)(((uint32_t)alignment_mod * (uint32_t)lcm) /
					     (uint32_t)m_chunk_input_required_alignment));

	MS_ASSERT((chunks[0].num_bytes % packet_size) == 0);

	chunks[0].garbage_bytes          =
	    p_info->header.garbage_bytes_before;
	chunks[0].first_packet_number =
	    p_info->header.first_packet_number;


	/* make sure we are not copying more than reserved memory size */
	MS_ASSERT((XLONG)chunks[0].num_bytes <= m_reserved_chunk_size);

	/*sync the start original start address . no need to sync more then
	  PAGE_SIZE as the diff between chunks[1].start_address and the ROUND_DOWN of
	  start address is surely less then PAGE_SIZE*/
#ifdef ENABLE_LP64_SUPPORT
	MS_PORT_MemSync((int*)ROUND_DOWN(data_start_address,  (uintptr_t)MS_PORT_GetPageSize()),
		   (uintptr_t)MS_PORT_GetPageSize());

#else
	MS_PORT_MemSync((int*)ROUND_DOWN(data_start_address,  MS_PORT_GetPageSize()),
		   MS_PORT_GetPageSize());

#endif /* ENABLE_LP64_SUPPORT */

	memcpy(chunks[0].start_address,
	       (char *)p_info->header.p_src + p_info->header.garbage_bytes_before,
	       (int)chunks[0].num_bytes);


	/* make sure are not chopping more than there is in first chunk */
	MS_ASSERT(chunks[0].num_bytes <= p_info->header.num_bytes);

	/* update info for the new "first" chunk (now second..) */
	chunks[1].start_address = (char *)p_info->header.p_src +
	    p_info->header.garbage_bytes_before +
	    chunks[0].num_bytes;
	if(chunks[0].num_bytes != p_info->header.packet_bytes_data)
	{
	    chunks[1].num_bytes = (p_info->header.num_bytes -
				   chunks[0].garbage_bytes) - chunks[0].num_bytes;
	    chunks[1].garbage_bytes = 0;

	    /* first_packet_number = chunk0.first_packet_number +
	       chunk0.num_bytes % pkt size */
	    XI64SetLong(&(chunks[1].first_packet_number), 0,
			(chunks[0].num_bytes / packet_size));

	    XI64Add(&chunks[1].first_packet_number,
		    &chunks[1].first_packet_number,
		    &chunks[0].first_packet_number);


	    /* make sure the new address meets the required alignment */
#ifdef ENABLE_LP64_SUPPORT
        MS_ASSERT((((uintptr_t)chunks[1].start_address) %
#else
	    MS_ASSERT((((uint32_t)chunks[1].start_address) %
#endif /*ENABLE_LP64_SUPPORT*/
		       m_chunk_input_required_alignment) == 0);
	    /* and in both cases: */
	    if (p_info->header.num_bytes_aux == 0)
	    {
		/* no second chunk - garbage after is part of first chunk */
		chunks[1].num_bytes -= p_info->header.garbage_bytes_after;
		chunks[1].garbage_bytes += p_info->header.garbage_bytes_after;
	    }
	}
	else
	{
	    XDEBUG_TRACE1_0("All data was moved to a reserved place . add garbage bytes after to chunk[0]");
	    chunks[0].garbage_bytes += p_info->header.garbage_bytes_after;
	    chunks[1].num_bytes = 0 ;
 	}
#ifdef ENABLE_LP64_SUPPORT
    memsync_start_address =
	    (intptr_t)ROUND_DOWN((uintptr_t)chunks[0].start_address,
			    MS_PORT_GetPageSize());
	memsync_end_address =
	    (intptr_t)ROUND_UP(((uintptr_t)chunks[0].start_address + (int)m_reserved_chunk_size),
			  MS_PORT_GetPageSize()) ;
	XDEBUG_TRACE1_3("memsync to chunks[0].address %ld ,"
			"sync start address %ld  , sync end address %ld" ,
			chunks[0].start_address ,
			memsync_start_address,
			memsync_end_address);
#else
	memsync_start_address =
	    (int)ROUND_DOWN((int)chunks[0].start_address,
			    MS_PORT_GetPageSize());
	memsync_end_address =
	    (int)ROUND_UP(((int)chunks[0].start_address + (int)m_reserved_chunk_size),
			  MS_PORT_GetPageSize()) ;
	XDEBUG_TRACE1_3("memsync to chunks[0].address %d ,"
			"sync start address %d  , sync end address %d" ,
			chunks[0].start_address ,
			memsync_start_address,
			memsync_end_address);
#endif /*ENABLE_LP64_SUPPORT*/

	if((memsync_start_address + (int)MS_PORT_GetPageSize()) >
	   memsync_end_address)
	{
	    XDEBUG_ASSERT_ZERO("sync adresses are not reasonable");
	}
	/*
	  when calling msync address must be aligned to PAGEISZE.
	  if start adress is between two pages , then we have to round down and check if the
	  end address ends before the rounded page size.
	*/
#ifdef ENABLE_LP64_SUPPORT
	MS_PORT_MemSync((uintptr_t*)memsync_start_address,
			(uintptr_t)memsync_end_address-(uintptr_t)memsync_start_address);
#else
	MS_PORT_MemSync((int*)memsync_start_address,
			(uint32_t)memsync_end_address-(uint32_t)memsync_start_address);
#endif
    }
    /* no alignment problems - copy chunk info as is, not using chunk[0] */
    else
    {

/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  Data  |  G_after  | ..... |  G_before  |  Data  ] */
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) &&
	   ((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes))
	{
	chunks[1].start_address = (char *)p_info->header.p_src +
	    p_info->header.garbage_bytes_before;
	chunks[1].num_bytes = p_info->header.num_bytes -
	    p_info->header.garbage_bytes_before;
	chunks[1].garbage_bytes = p_info->header.garbage_bytes_before;
	}
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  .....  | G_before  |  Data  | G_after  |  .....  ] */
/* 	or                                                */
/* 	[  G_after |  ....  | G_before  |  Data  | G_after  ] */
	else if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) && /* G_before is all in the src buffer */
		!((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes)) /* Data is all in the src buffer */
	{
	    /* in this case the buffer will look like (the G_before or G_after can be 0:     */
	    /* [  G_after |  ....  | G_before  |  Data  | G_after  ] */
	    if(p_info->header.garbage_bytes_after > (p_info->header.num_bytes -  p_info->header.packet_bytes_data - p_info->header.garbage_bytes_before)) /* G_after is spanning o nthe src and aux buffers */
	    {
		XDEBUG_WARN1_0("the buffer looks like [  G_after |  ....  | G_before  |  Data  | G_after  ] . No aux Data.");
	    }

	    chunks[1].start_address = (char *)p_info->header.p_src +
                p_info->header.garbage_bytes_before;
            chunks[1].num_bytes = p_info->header.packet_bytes_data;
            chunks[1].garbage_bytes = p_info->header.garbage_bytes_before + p_info->header.garbage_bytes_after;
	}
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  G_before  |  Data  |  G_after  | ..... |  G_before ] */
	else
	{
	    XDEBUG_WARN1_0("the buffer looks like [  G_before  |  Data  |  G_after  | ..... |  G_before ] . No src Data.");
	    chunks[1].start_address = (char *)p_info->header.p_src_aux + (p_info->header.garbage_bytes_before - p_info->header.num_bytes);
            chunks[1].num_bytes = p_info->header.packet_bytes_data;
            chunks[1].garbage_bytes = p_info->header.garbage_bytes_after + (p_info->header.garbage_bytes_before - p_info->header.num_bytes);
	}
	chunks[1].first_packet_number = p_info->header.first_packet_number;

    }

    /*
      Problem #2: verify that "first" chunk has whole packets only
      (this problem may happen only if there is auxiliary
    */
    part_packet = (int)(chunks[1].num_bytes % packet_size);

    MS_ASSERT((part_packet == 0) ||(p_info->header.num_bytes_aux != 0));


    if ((part_packet != 0) && (p_info->header.num_bytes_aux != 0))
    {
	/* @todo Not sure how can this happen. remove it for now and ask GAL/Billy.*/
	XDEBUG_ASSERT_ZERO("both chunk[1] not alligned and we have aux");
    }
    /* whole packets - can copy chunk info as is, not using chunk[2] */
    else
    {
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  Data  |  G_after  | ..... |  G_before  |  Data  ] */
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) &&
	   ((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes))
	{
	    chunks[2].start_address = (char *)p_info->header.p_src_aux;
	    chunks[2].num_bytes = p_info->header.num_bytes_aux - p_info->header.garbage_bytes_after;
	    chunks[2].garbage_bytes = p_info->header.garbage_bytes_after;



	    XI64SetLong(&(chunks[2].first_packet_number), 0,
			(chunks[1].num_bytes / packet_size));
	    XI64Add(&(chunks[2].first_packet_number),
		    &(chunks[2].first_packet_number),
		    &(p_info->header.first_packet_number));
	}
    }

/* now print what we've done. TODO: eliminate this block in non-debug */
    for (i=0; i<3; i++)
    {
	if(chunks[i].num_bytes != 0 )
	{
	    /* calculate number of packets in 64 variable */
	    XI64SetLong(&chunk_num_packets64, 0,
			chunks[i].num_bytes/packet_size);
	    /*make sure bytes in chunks has at least one packet*/
	    XDEBUG_ASSERT(chunks[i].num_bytes/packet_size != 0 );

	    XI64Add(&chunks[i].last_packet_number ,
		    &chunks[i].first_packet_number,
		    &chunk_num_packets64);

	    XI64Sub(&chunks[i].last_packet_number,
		    &chunks[i].last_packet_number ,
		    &ms_one64);
#ifdef ENABLE_LP64_SUPPORT
	    XDEBUG_TRACE2_8("chunk[%d]: address %ld, num bytes %d, "
			    "garbage bytes %d, first pkt num [%ld,%lu] , last pkt num [%ld,%lu]",
			    i, chunks[i].start_address,
			    chunks[i].num_bytes,
			    chunks[i].garbage_bytes,
			    MSUTILS::XI64Hi(&(chunks[i].first_packet_number)),
			    MSUTILS::XI64Low(&(chunks[i].first_packet_number)),
			    MSUTILS::XI64Hi(&(chunks[i].last_packet_number)),
			    MSUTILS::XI64Low(&(chunks[i].last_packet_number)));
#else
	    XDEBUG_TRACE2_8("chunk[%d]: address %d, num bytes %d, "
			    "garbage bytes %d, first pkt num [%ld,%lu] , last pkt num [%ld,%lu]",
			    i, chunks[i].start_address,
			    chunks[i].num_bytes,
			    chunks[i].garbage_bytes,
			    MSUTILS::XI64Hi(&(chunks[i].first_packet_number)),
			    MSUTILS::XI64Low(&(chunks[i].first_packet_number)),
			    MSUTILS::XI64Hi(&(chunks[i].last_packet_number)),
			    MSUTILS::XI64Low(&(chunks[i].last_packet_number)));

#endif
	}
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FinishStep(_in_ XBOOL           was_frame_decoded)
/*!<
  \Description: Called when we need to finish the step as a result of frame
  decoded event, timedout, or if we just want to stop stepping.
  This function will
  1) decrement num_i_frames_released,
  2) Stop video decoder if we haven't received FD event yet (so that we can
  issue the next step, as it can be issued on stopped decoder only)
  3) inform read FSM that a frame is done with (so that it can clean buffers
  if necessary, and request next frame data in case we were at max released st.

  \Parameters:
  \- was_frame_decoded : If true, then frame decoded event was received.
  Otherwise decoder is still stepping and we need to
  stop it.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FinishStep");

    DISPLAY_READ_EVENT   read_event;

    MS_ASSERT(m_num_i_frames_released > 0);

    /* decrement the counter of the IFrames that are in the demux,
       as an IFrame has just been used now */
    XDEBUG_TRACE2_1("Frame Decoded, i_frames_released=%d now",
		    m_num_i_frames_released);
    if (m_num_i_frames_released > 0)
    {
	m_num_i_frames_released--;
    }

    /* Recover on failures. */
    if (!was_frame_decoded && HAS_VIDEO_COMPONENT(this))
    {
	/*
	  we haven't received frame decoded event from video decoder.
	  so we have to stop the decoder ourselves
	*/
	/* ifdefs due to CQ1055551 */
#ifndef CDI_PROXY_STEP_MONITOR_HACK
	m_last_cancelled_step_monitor_id = m_step_monitor_id;
#else
	XDEBUG_WARN1_0("Not setting m_last_cancelled_step_monitor_id in MOR/FOSH due to CDI_PROXY_STEP_MONITOR_HACK");
#endif
	CDISERVER_CallMeNow(cdiserver_ctx_AbortDecoderAfterStepCallback,
			    this);
    }

    /*
      Tell the read FSM that we finished stepping, so that it cleans up demux
      chunk input and rate buffers (DVB), and requests next I-Frame.
    */
    read_event.type = E_DISPLAY_READ_EV_STEP_COMPLETED;
    ReadFsm(read_event);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::EmptyVideoDecoderRateBufferAfterStep()
/*!<
  \Description: when the i-frames are not indexed but instead a block
  is fed into decoder to step on, we have to flush the rate buffers after the
  step to cleanup leftovers.

  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyVideoDecoderRateBufferAfterStep");

    XBOOL              is_video_decoder_running;
    XBOOL              is_video_ES_filter_running;
    XBOOL              is_audio_decoder_running;
    XBOOL              is_audio_ES_filter_running;
    XBOOL              is_audio_discard_enabled;

    XDEBUG_TRACE3_0("IN");

    /* check which decoders are running. None should be!! */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);

    MS_ASSERT(is_video_decoder_running == XFALSE);
    if(HAS_VIDEO_COMPONENT(this))
    {
	MS_ASSERT(is_video_ES_filter_running == XTRUE);
	MS_ASSERT(is_audio_decoder_running == XFALSE);
    }

#if defined(MS_USES_ES_FILTERS)
    /* issue the empty buffers command to the cdi server */
    EmptyBuffers(HAS_VIDEO_COMPONENT(this), /* clear video if exists */
		 is_video_decoder_running,
		 XFALSE, /* no need to empty audio rate buffer -
			    audio ES should be stopped */
		 XFALSE, /* no need to stop audio */
		 EmptyBuffersCallback);
#else

    /*
      since the audio ES is still running, we have to also flush the audio rate buffer
      so that playback would not get stuck
    */
    EmptyBuffers(HAS_VIDEO_COMPONENT(this), /* clear video if exists */
		 is_video_decoder_running,
		 HAS_AUDIO_COMPONENT(this), /* clear audio if exists */
		 is_audio_decoder_running,
		 EmptyBuffersCallback);
#endif

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SetVideoEncodingType(_in_ ITEM_VIDEO_ENCODING_TYPE video_encoding)
{
    XDEBUG_DEFINE_FUNC_INFO("SetVideoEncodingType");
    XDEBUG_TRACE1_2("Setting video encoding type old=%s,new=%s",
		    (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2 ?
		     "E_ITEM_VIDEO_ENCODING_TYPE_MPEG2" :
		     (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4 ?
		      "E_ITEM_VIDEO_ENCODING_TYPE_MPEG4" :
		      (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC ?
		      "E_ITEM_VIDEO_ENCODING_TYPE_HEVC" :
		      "E_ITEM_VIDEO_ENCODING_TYPE_INVALID"))),
		    (video_encoding == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2 ?
		     "E_ITEM_VIDEO_ENCODING_TYPE_MPEG2" :
		     (video_encoding == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4 ?
		      "E_ITEM_VIDEO_ENCODING_TYPE_MPEG4" :
		      (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC ?
		      "E_ITEM_VIDEO_ENCODING_TYPE_HEVC" :
		      "E_ITEM_VIDEO_ENCODING_TYPE_INVALID"))));
    /* video encoding can not change after it was first set.*/
    if (m_video_encoding_type != E_ITEM_VIDEO_ENCODING_TYPE_INVALID)
    {
	MS_ASSERT(video_encoding == m_video_encoding_type);
    }

    m_video_encoding_type = video_encoding ;
}
/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ConfigureComponents(
    _in_ XCONNECTION xcon,
    _in_ uint32_t    video_pid,
    _in_ uint32_t    audio_pid)

{
    m_current_xcon = xcon;
    m_video_pid = video_pid;
    m_audio_pid = audio_pid;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetCaps(_in_ XBOOL    		*p_is_tpid_monitor_supported,
				    _in_ uint32_t 		*p_max_smooth_reverse_injection,
				    _in_ SMOOTH_REVERSE_OVERLAP *p_smooth_reverse_overlap_mode)
{
    *p_is_tpid_monitor_supported = m_is_tpid_monitor_supported;
    *p_max_smooth_reverse_injection = m_max_smooth_reverse_injection;
    *p_smooth_reverse_overlap_mode = m_smooth_reverse_overlap_mode;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetBufferParams(_in_ char **p_p_address,
				     _in_ uint32_t *p_size,
				     _out_ DeviceInstance *p_device_instance)
{
    *p_p_address = m_p_buffer;
    *p_size = m_chunk_input_buffer_size;
    *p_device_instance = m_device_instance;
}

void MSCPP::DISPLAY_FILTER::GetDecodersFds(_out_ int           *p_video_decoder_fd,
					   _out_ int           *p_audio_decoder_fd)
{
    *p_video_decoder_fd = m_video_decoder_fd;
    *p_audio_decoder_fd = m_audio_decoder_fd;
}


/*---------------------------------------------------------------------------*/
void MSCPP::DISPLAY_FILTER::GetChunkInputName(_in_ char **p_chunk_input_name)
{
    XDEBUG_DEFINE_FUNC_INFO("GetChunkInputName");
    *p_chunk_input_name = m_demux_chunk_input_dev_name;
    XDEBUG_TRACE1_1("returning chunk input name %s", m_demux_chunk_input_dev_name);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleInBandCommand(
    _in_ const DEST_IN_BAND_CMD      *p_in_band_command,
    _in_ DEST_IN_BAND_CMD_ACTION_TIME current_time)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInBandCommand");

    switch(p_in_band_command->type)
    {
	case DEST_IN_BAND_CMD_TYPE_INVALID:
	    /* ignore - nothing to do */
	    break;
	case DEST_IN_BAND_CMD_TYPE_STREAM_DISCONT:
#ifdef ENABLE_DYNAMIC
	    if ((p_in_band_command->time_bitmask & current_time) != 0)
	    {
		InjectStreamDiscontinuity();
		/* if in-band command is splice discontinuity, avoid injecting also
		   reverse discontinuity. This is an edge-case that speed is changed
		   to smooth rewind exactly at splice point. */
		m_should_inject_first_reverse_discontinuity = XFALSE;
	    }
	    break;
#endif /* ENABLE_DYNAMIC */
	case DEST_IN_BAND_CMD_TYPE_SPLICE_DISCONT:
#ifdef ENABLE_DYNAMIC
	    if ((p_in_band_command->time_bitmask & current_time) != 0)
	    {
		InjectSpliceDiscontinuity(
		    &(p_in_band_command->data.splice_discont_data));
		/* if in-band command is splice discontinuity, avoid injecting also
		   reverse discontinuity. This is an edge-case that speed is changed
		   to smooth rewind exactly at splice point. */
		m_should_inject_first_reverse_discontinuity = XFALSE;
	    }
	    break;
#endif /* ENABLE_DYNAMIC */
	case DEST_IN_BAND_CMD_TYPE_LAST:
            XDEBUG_ERR1_0("Invalid Dest content header in-band command! type is last!");
            MS_ASSERT_ZERO("Invalid Dest content header in-band command! type is last!");
	    break;
    }

    return;
}

#ifdef ENABLE_DYNAMIC
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::InjectSpliceDiscontinuity(
    _in_ const DemuxChunkSpliceInfo *p_splice_discont_data)
{
    XDEBUG_DEFINE_FUNC_INFO("InjectSpliceDiscontinuity");
    uint32_t            chunk_id;

    XDEBUG_TRACE1_1("-MS_SPLICE- injecting splice discontinuity,"
		    " on chunk_counter %d.", m_chunks_counter);

    chunk_id = AddReleaseToHistory(
	&ms_zero64,   /* first packet */
	&ms_zero64,   /* last packet */
	&ms_zero64,   /* first time */
	&ms_zero64,   /* last time */
	(const XI64*)XNULL, /* no PTS */
	0, /* num bytes */
	0, /* garbage bytes */
	XTRUE, /* is_discontinuity */
	XTRUE /* really released */);

    CDISERVER_InjectDiscontinuity(
	m_current_xcon,
	m_chunk_input_fd,
	chunk_id,
	E_CDISERVER_DISCONT_TYPE_SPLICE, /* splice discontinuity */
	m_video_pid, /* video pid on which to inject discont */
	m_audio_pid, /* audio pid on which to inject discont */
	const_cast<DemuxChunkSpliceInfo*>(p_splice_discont_data), /* discontinuity extra data */
	CDIServerCallback,
	this);

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::InjectStreamDiscontinuity(void)
{
    XDEBUG_DEFINE_FUNC_INFO("InjectStreamDiscontinuity");
    uint32_t            chunk_id;

    XDEBUG_TRACE1_1("-MS_SPLICE- injecting splice discontinuity,"
		    " on chunk_counter %d.", m_chunks_counter);

    chunk_id = AddReleaseToHistory(
	&ms_zero64,   /* first packet */
	&ms_zero64,   /* last packet */
	&ms_zero64,   /* first time */
	&ms_zero64,   /* last time */
	(const XI64*)XNULL, /* no PTS */
	0, /* num bytes */
	0, /* garbage bytes */
	XTRUE, /* is_discontinuity */
	XTRUE /* really released */);

    CDISERVER_InjectDiscontinuity(
	m_current_xcon,
	m_chunk_input_fd,
	chunk_id,
	E_CDISERVER_DISCONT_TYPE_STREAM, /* splice discontinuity */
	m_video_pid, /* video pid on which to inject discont */
	m_audio_pid, /* audio pid on which to inject discont */
	NULL,
	CDIServerCallback,
	this);

    return;
}
#endif /* ENABLE_DYNAMIC */
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ProcessReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO  *p_info)
/*!<
  \Description: Process the pending read needed and switches state.
  \Parameters:
  \- p_info : The read needed info that arrived from the source
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadNeeded");

    DISPLAY_STEP_EVENT  step_event;
    XBOOL               request_more                = XFALSE;
    XULONG              num_i_frames_fully_released = 0;
    XBOOL               max_I_frames_reached        = XFALSE;
    uint32_t            chunk_id;
#ifdef ENABLE_STREAM_FROM_NETWORK
    ITEM_VARIABLE       item_var;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
#endif
    XBOOL            Has_Video = XFALSE;
    XBOOL            Has_Audio = XFALSE;
    STREAMING_MODE   streamtype;
    XDEBUG_TRACE3_0("IN");

    /* sanity check - make sure read needed is valid */
    MS_ASSERT((p_info->header.num_bytes + p_info->header.num_bytes_aux) ==
	      DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

    /* chunk input can only receive packet aligned data */
    MS_ASSERT((p_info->header.packet_bytes_data % DEMUX_PACKET_SIZE) == 0);



    /* read needed is not expected when Q is full
       (1 free slot is considered "full" as one read may require 2-4 chunks) */
    if (IsChunkInputQFull() == XTRUE)
    {
	XDEBUG_WARN1_3("Chunk input Q full! num_chunks_in_q=%d, max_chunks=%d, current_state=%s.",
		       m_num_chunks_in_q,
		       m_max_chunks,
		       DisplayStateToString(m_state));
	MS_ASSERT_ZERO("Got read needed when chunk input full");
    }

#ifdef ENABLE_STREAM_FROM_NETWORK
    m_p_item_running_jobs->GetVariable(E_ITEM_VAR_TYPE_STREAMING_MODE,&item_var);
    streamtype = item_var.u.streaming_mode.type;
    m_p_item_running_jobs->GetVariable(E_ITEM_VAR_TYPE_HAS_VIDEO,&item_var);
    Has_Video = item_var.u.has_video.result;
    m_p_item_running_jobs->GetVariable(E_ITEM_VAR_TYPE_HAS_AUDIO,&item_var);
    Has_Audio = item_var.u.has_audio.result;
    /*In case of Live stream from network if decoders are stopped discard the incoming data*/
    if( (streamtype == E_STREAMING_MODE_LIVE) &&
        (m_p_item_running_jobs->GetXconType() == MS_XCON_TYPE_STREAM_FROM_NETWORK) &&
        (m_is_video_enabled == XFALSE) &&
        (m_is_audio_enabled == XFALSE) &&
        ((Has_Video == XTRUE) || (Has_Audio == XTRUE)))
    {
        data_was_read_info.processing_done = XTRUE;
        data_was_read_info.bytes_read = DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);
        m_p_attached_src->DataWasRead(this, MS_STATUS_OK, &data_was_read_info);
    }
    else
#endif
    {
        /* handle dest content header in-band command -
           note that it must come before dealing with the data, since
           the command may modify the conditions of the data injections. */
        HandleInBandCommand(&p_info->header.in_band_command,
                DEST_IN_BAND_CMD_ACTION_TIME_BEFORE);

        if (m_should_inject_first_reverse_discontinuity == XTRUE)
        {
        /* set the flag back to false */
        m_should_inject_first_reverse_discontinuity = XFALSE;

        /* smooth rewind is only used when there's video played back */
        MS_ASSERT(m_video_pid != MS_INVALID_PID);

        XDEBUG_TRACE1_1("-MS_SMOOTH_REWIND- injecting 1st reverse discontinuity,"
                " on chunk_counter %d.", m_chunks_counter);

        chunk_id = AddReleaseToHistory(
            &ms_zero64,   /* first packet */
            &ms_zero64,   /* last packet */
            &ms_zero64,   /* first time */
            &ms_zero64,   /* last time */
            (const XI64*)XNULL, /* no PTS */
            0, /* num bytes */
            0, /* garbage bytes */
            XTRUE, /* is_discontinuity */
            XTRUE /* really released */);

        CDISERVER_InjectDiscontinuity(
            m_current_xcon,
            m_chunk_input_fd,
            chunk_id,
            E_CDISERVER_DISCONT_TYPE_REVERSE, /* reverse discontinuity */
            m_video_pid, /* video pid on which to inject discont */
            m_audio_pid,
            NULL, /* no payload data */
            CDIServerCallback,
            this);
        }

        /* inject discontinuity at start of key frame only if the
           CDI version is issue 8 or higher */
        if ((MSFeatureCdiIssue8Support == XTRUE) &&
        (p_info->header.is_begin_of_key_frame) &&
        ((m_video_pid != MS_INVALID_PID) || (m_audio_pid != MS_INVALID_PID)))
        {
#ifdef CDI_ISSUE8_SIMULATOR
        HackVideoDecoderFd = m_video_decoder_fd;
#endif /* CDI_ISSUE8_SIMULATOR */

        XDEBUG_TRACE2_1("begin of key frame: injecting stream discontinuity, "
                "on chunk_counter %d.",
                m_chunks_counter);

        chunk_id = AddReleaseToHistory(
            &ms_zero64,   /* first packet */
            &ms_zero64,   /* last packet */
            &ms_zero64,   /* first time */
            &ms_zero64,   /* last time */
            (const XI64*)XNULL, /* no PTS */
            0, /* num bytes */
            0, /* garbage bytes */
            XTRUE, /* is_discontinuity */
            XTRUE /* really released */);

        CDISERVER_InjectDiscontinuity(
            m_current_xcon,
            m_chunk_input_fd,
            chunk_id,
            E_CDISERVER_DISCONT_TYPE_STREAM, /* iframe discontinuity */
            m_video_pid, /* video pid on which to inject discont */
            m_audio_pid,  /* audio pid on which to inject discont */
            NULL, /* no extra data */
            CDIServerCallback,
            this);
        }

        /* update the smooth rewind heuristic info */
        UpdateSmoothRewindHeuristicInfo(p_info->header);

        /* add the chunks to the chunk input */
        AddChunksToChunkInput(p_info);

        /*
          if we reached end of I-frame, we must inject discontinuity
          to tell the drivers that we do not plan to continue injecting
          the following bytes

          This of course must be done AFTER injecting the I-frame
          which is done in AddChunksToChunkInput above
        */
        if ((p_info->header.is_end_of_key_frame) && (m_is_video_enabled))
        {
        /*
          CDI Issue 8 or higher - inject discontinuity to chunk input
          Earlier versions - inject discontinuity to video decoder
        */
        if ((MSFeatureCdiIssue8Support == XTRUE) &&
            ((m_video_pid != MS_INVALID_PID) || (m_audio_pid != MS_INVALID_PID)))
        {

#ifdef CDI_ISSUE8_SIMULATOR
            HackVideoDecoderFd = m_video_decoder_fd;
#endif /* CDI_ISSUE8_SIMULATOR */

            XDEBUG_TRACE2_1("end of key frame: injecting stream discontinuity, "
                    "on chunk_counter %d.",
                    m_chunks_counter);

            chunk_id = AddReleaseToHistory(
            &ms_zero64,   /* first packet */
            &ms_zero64,   /* last packet */
            &ms_zero64,   /* first time */
            &ms_zero64,   /* last time */
            (const XI64*)XNULL, /* no PTS */
            0, /* num bytes */
            0, /* garbage bytes */
            XTRUE, /* is_discontinuity */
            XTRUE /* really released */);

            CDISERVER_InjectDiscontinuity(
            m_current_xcon,
            m_chunk_input_fd,
            chunk_id,
            E_CDISERVER_DISCONT_TYPE_STREAM, /* iframe discontinuity */
            m_video_pid,  /* video pid on which to inject discont */
            m_audio_pid,  /* audio pid on which to inject discont */
            NULL, /* no extra data */
            CDIServerCallback,
            this);
        }

        /* MSFeatureCdiIssue8Support != XTRUE (or no video pid, edge case..) */
        else
        {
            if (m_is_video_enabled == XTRUE)
            {
            /* support old drivers - inject discontinuity to
               video decoder */
            CDISERVER_VideoDecoderInjectDiscontinuity(
                m_current_xcon,
                m_video_decoder_fd,
                -1,
                CDIServerCallback,
                this);
            }
        }
        }

        if (p_info->header.is_end_of_reverse_block == XTRUE)
        {
            /* no smooth rewind if issue 8 not supported */
            MS_ASSERT(MSFeatureCdiIssue8Support == XTRUE);

        if(m_is_video_enabled == XFALSE)
        {
            /* no smooth rewind in audio only, but can have such a case
               when stopping video before audio */
            XDEBUG_WARN2_0("-MS_SMOOTH_REWIND- video component was removed while in smooth rewind");
        }

        /* if the video pid is invalid, halt the
           function, since we don't want to call the drivers
           to inject discontinuity with invalid pid */
        MS_ASSERT(m_video_pid != MS_INVALID_PID);

        XDEBUG_TRACE1_1("-MS_SMOOTH_REWIND- end_of_reverse_block in header. "
                "injecting reverse discontinuity, on chunk_counter %d.",
                m_chunks_counter);

        chunk_id = AddReleaseToHistory(
            &ms_zero64,   /* first packet */
            &ms_zero64,   /* last packet */
            &ms_zero64,   /* first time */
            &ms_zero64,   /* last time */
            (const XI64*)XNULL, /* no PTS */
            0, /* num bytes */
            0, /* garbage bytes */
            XTRUE, /* is_discontinuity */
            XTRUE /* really released */);

        CDISERVER_InjectDiscontinuity(
            m_current_xcon,
            m_chunk_input_fd,
            chunk_id,
            E_CDISERVER_DISCONT_TYPE_REVERSE, /* reverse discontinuity */
            m_video_pid, /* video pid on which to inject discont */
            m_audio_pid,
            NULL, /* no extra data */
            CDIServerCallback,
            this);
        }

        /* keep i-frame ID and DVB flag. shall be 0 when smooth. */
        m_last_i_frame_id = p_info->header.i_frame_id;
        m_last_i_frame_was_dvb = p_info->header.is_dvb_i_frame;

        /* if we released an i-frame - increment number of released i-frames */
        if (p_info->header.is_begin_of_key_frame)
        {
        m_num_i_frames_released++;
        }

        /* update the number of i-frames that were FULLY (i.e. including
           end_of_key_frame chunk) released.
           This will be used to check if we reached maximum i frames to release. */
        if (p_info->header.is_end_of_key_frame)
        {
        num_i_frames_fully_released = m_num_i_frames_released;
        }
        else
        {
        if (m_num_i_frames_released > 0)
        {
            num_i_frames_fully_released = m_num_i_frames_released - 1;
        }
        }

        /* change state: determine whether to request more data */
        if (m_current_speed.is_key_frame == XTRUE)
        {
        XDEBUG_TRACE2_2("num_i_frames_released=%d, num_i_frames_fully_released=%d",
                m_num_i_frames_released,
                num_i_frames_fully_released);

        if ((num_i_frames_fully_released >=
             (XULONG)DisplayMaxIFramesReleasedToDemux) ||
            (p_info->header.is_dvb_i_frame &&
             (num_i_frames_fully_released >= 1)))
        {
            max_I_frames_reached = XTRUE;
        }
        }

        /* queue is full. stop even when there's one entry left,
           as one header may require two chunks. */
        if (IsChunkInputQFull())
        {
        /* set state and do not request more data */
        ReadFsm_SetState(E_DISPLAY_ST_Q_FULL);
        }
        else /* queue is still not full */
        {
        /* we are in I-Frame mode, and we reached the maximum I-Frames we
           shall release (it is only 1 in DVB I-Frames, as we have to flush
           the Q between Frames). Behave as if Q is full. */
        if (max_I_frames_reached)
        {
            ReadFsm_SetState(E_DISPLAY_ST_MAX_I_FRAMES_RELEASED);
        }
        else
        {
            /* set state and request more chunks  */
            ReadFsm_SetState(E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q);
            request_more = XTRUE;
        }
        }

        if (!m_is_slave_iframe_mode)
        {
            /* if we released an i-frame - notify the step fsm */
            if (p_info->header.is_begin_of_key_frame)
            {
                step_event.type = E_DISPLAY_STEP_EV_I_FRAME_RELEASED;
                StepFsm(step_event);
            }
        }
        else
        {
            XDEBUG_TRACE1_0("in slave mode, I frame display sequence will continue on receiving perform step from source filter.");
        }

        /* In trancoding project, this flag will be set to true when MS injected chunks containing EOF
           to the chunk input/recvd src_reached_eof cmd and sent the src_reached_eof cmd to the destination filters.
           In case there was a seek (or set position) and the transcoding was started from a different position,
           this flag will be turned off over here, when we injected data from a different position to the chunk input.   */
        m_was_EOF_sent_to_dest = false;

        if(DESTINATION_HEADER_IS_FILE_DONE(p_info->header))
        {
            XDEBUG_TRACE1_0("Chunk containing EOF/EOF bit injected to chunk input");
            /* sending the EOF command to the dest is relevant only when playing from a recording
               and not when playing from a RB (where more data is expected after EOF */
            SendEofCmdToDestIfNeeded();
        }
        /* handle dest content header in-band command -
           note that it must come after dealing with the data, since
           the command may modify the conditions of the data injections. */
        HandleInBandCommand(&p_info->header.in_band_command,
                            DEST_IN_BAND_CMD_ACTION_TIME_AFTER);


        if (request_more)
        {
            /* Request more data from the source */
            RequestMoreDataFromSource();
        }

    }

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ResolveAvDevicesStatus(
    _in_  XBOOL                         has_video_component,
    _in_  XBOOL                         has_audio_component,
    _in_  XBOOL           		is_key_frame,
    _in_  XLONG           		speed,
    _in_  XUSHORT         		step_interval,
    _in_  XBOOL                         is_video_enabled,
    _in_  XBOOL                         is_audio_enabled,
    _out_ XBOOL           		*p_is_video_decoder_running,
    _out_ XBOOL           		*p_is_video_ES_filter_running,
    _out_ XBOOL           		*p_is_audio_decoder_running,
    _out_ XBOOL           		*p_is_audio_ES_filter_running,
    _out_ XBOOL                         *p_is_audio_discard_enabled)
/*!<
  \Description: Checks if the video and audio decoder are running for the given
  speed.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveAvDevicesStatus");

    if (has_video_component)
    {
	/*
	  where there's a video component, the video ES filter is always
	  running
	*/
	*p_is_video_ES_filter_running = XTRUE;

	/* determine status for video decoder */
	if (!is_video_enabled)
	{
	    /* video disabled - video not running */
	    *p_is_video_decoder_running = XFALSE;
	}
	else
	{
	    if ((is_key_frame == XFALSE) && (speed != 0))
	    {
		/* smooth not paused - video running */
		*p_is_video_decoder_running = XTRUE;
	    }
	    else
	    {
		/* not smooth or paused - video not running */
		*p_is_video_decoder_running = XFALSE;
	    }
	}
    }
    else
    {
	*p_is_video_ES_filter_running = XFALSE;
	*p_is_video_decoder_running = XFALSE;
    }


    if (has_audio_component)
    {
	/* determine status for audio */
	if (!is_audio_enabled)
	{
	    /* audio disabled - audio not running */
	    *p_is_audio_decoder_running = XFALSE;
	    *p_is_audio_ES_filter_running = XTRUE; /* before enabling audio
						      the ES filter is running
						      if it exists */
	    *p_is_audio_discard_enabled = XFALSE; /* discard mode is
						     by default disabled */
	}
	else /* audio enabled */
	{
	    /* Both in iframe TM and in smooth rewind, audio should be stopped */
	    if ((is_key_frame == XTRUE) ||
		((MSFeatureCdiIssue8Support == XTRUE) && (speed < 0)))
	    {
		/* audio decoder and ES filter should be stopped */
		*p_is_audio_decoder_running = XFALSE;
		*p_is_audio_ES_filter_running = XFALSE;
		*p_is_audio_discard_enabled = XFALSE;
	    }
	    else
	    {
#if defined(MS_USE_AUDIO_DECODER_DISCARD_CONTROL)
		/*
		  In smooth trick modes, when we have the discard
		  feature, we always keep the audio ES filter running
		*/
		*p_is_audio_ES_filter_running = XTRUE;

		/* check speed */
		if (speed == 1000)
		{

		    /* normal playback, decoder running, not discarding */
		    *p_is_audio_decoder_running = XTRUE;
		    *p_is_audio_discard_enabled = XFALSE;
		}
		else if (speed == 0)
		{

		    /* paused - deocder paused, not discarding */
		    *p_is_audio_decoder_running = XFALSE;
		    *p_is_audio_discard_enabled = XFALSE;
		}
		else
		{

		    /*
		      smooth trick modes - deocder not running,
		      discarding content
		    */
		    *p_is_audio_decoder_running = XTRUE;
		    *p_is_audio_discard_enabled = XTRUE;
		}

#else /* smmoth in case we don't have audio discard control feature */

		/*
		  audio discard is always disabled since
		  it is not supported
		*/

		*p_is_audio_discard_enabled = XFALSE;

		/* check speed */
		if (speed == 1000)
		{

		    /* normal speed - both decoder and ES filter running */
		    *p_is_audio_decoder_running = XTRUE;
		    *p_is_audio_ES_filter_running = XTRUE;

		}
		else if (speed == 0) /* pause */
		{

		    /* paused - ES filter running, decoder paused */
		    *p_is_audio_decoder_running = XFALSE;
		    *p_is_audio_ES_filter_running = XTRUE;
		}
		else
		{

		    /* smooth trick modes - Both decoder and ES filter stopped */
		    *p_is_audio_decoder_running = XFALSE;
		    *p_is_audio_ES_filter_running = XFALSE;
		}
#endif
	    }

#if ! defined(MS_USES_ES_FILTERS)
	    /*
	      if drivers do not support ES filters control
	      we can't stop the audio ES filter
	      This may of course cause playback to get stuck
	    */

	    *p_is_audio_ES_filter_running = XTRUE;
#endif

	}
    }
    else
    {

	*p_is_audio_ES_filter_running = XFALSE;
	*p_is_audio_decoder_running = XFALSE;
	*p_is_audio_discard_enabled = XFALSE;
    }

    XDEBUG_TRACE3_5("is video decoder running = %s "
		    "is video ES filter running = %s "
		    "is audio decoder running = %s "
		    "is audio ES filter running = %s "
		    "is audio decoder discard enabled = %s",
		    XBOOL_TO_STRING(*p_is_video_decoder_running),
		    XBOOL_TO_STRING(*p_is_video_ES_filter_running),
		    XBOOL_TO_STRING(*p_is_audio_decoder_running),
		    XBOOL_TO_STRING(*p_is_audio_ES_filter_running),
		    XBOOL_TO_STRING(*p_is_audio_discard_enabled));
}


/*---------------------------------------------------------------------------*/
uint32_t DISPLAY_FILTER::AddReleaseToHistory(
    _in_ const XI64     *p_first_packet_number,
    _in_ const XI64     *p_last_packet_number,
    _in_ const XI64     *p_first_packet_time_stamp,
    _in_ const XI64     *p_last_packet_time_stamp,
    _in_ const XI64     *p_pts,
    _in_ XULONG          size,
    _in_ XULONG          garbage_bytes,
    _in_ XBOOL           is_discontinuity,
    _in_ XBOOL           chunk_released)
/*!<
  \Description: TBD
  \Parameters:
  \Returns: return the counter of newly added chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddReleaseToHistory");

    DISPLAY_DECODER_MONITOR_EVENT decoder_monitor_event;
    XULONG                        used_id = m_chunks_counter;

    /* add a new release history entry */
    m_release_history[m_next_release_index].first_packet_number =
	*p_first_packet_number;
    m_release_history[m_next_release_index].last_packet_number =
	*p_last_packet_number;
    m_release_history[m_next_release_index].first_packet_time_stamp=
	*p_first_packet_time_stamp;
    m_release_history[m_next_release_index].last_packet_time_stamp=
	*p_last_packet_time_stamp;
    if (p_pts)
    {
	m_release_history[m_next_release_index].pts = *p_pts;
    }
    else
    {
	m_release_history[m_next_release_index].pts = ms_max64;
    }
    m_release_history[m_next_release_index].size =
	size;
    m_release_history[m_next_release_index].garbage_bytes =
	garbage_bytes;
    m_release_history[m_next_release_index].chunk_id =
        used_id;
    m_release_history[m_next_release_index].is_discontinuity =
	is_discontinuity;
    m_release_history[m_next_release_index].chunk_released =
	chunk_released;
    m_release_history[m_next_release_index].release_xcon =
	m_current_xcon;


    XDEBUG_TRACE3_7("added new chunk at index %d, first packet num (%ld,%lu), "
		    "first packet time stamp (%ld,%lu), last packet num (%ld,%lu)",
		    m_next_release_index,
		    MSUTILS::XI64Hi(p_first_packet_number),
		    MSUTILS::XI64Low(p_first_packet_number),
		    MSUTILS::XI64Hi(p_first_packet_time_stamp),
		    MSUTILS::XI64Low(p_first_packet_time_stamp),
		    MSUTILS::XI64Hi(p_last_packet_number),
		    MSUTILS::XI64Low(p_last_packet_number));
    XDEBUG_TRACE3_8(", size %d, pts (%ld,%lu), garbage %d, "
		    "chunk_id %d discontinuity %s released %s, xcon=0x%x",
		    size,
		    MSUTILS::XI64Hi(&m_release_history[m_next_release_index].pts),
		    MSUTILS::XI64Low(&m_release_history[m_next_release_index].pts),
		    garbage_bytes,
		    used_id,
		    XBOOL_TO_STRING(is_discontinuity),
		    XBOOL_TO_STRING(chunk_released),
		    m_release_history[m_next_release_index].release_xcon);
    /*
      if queue was empty (we are about to increase the num_chunks_in_q value)
      - notify monitor fsm that new chunks have been released
    */
    if (m_num_chunks_in_q == 0)
    {
		decoder_monitor_event.type =
			E_DISPLAY_DECODER_MONITOR_EV_CHUNKS_RELEASED;
		DecoderMonitorFsm(&decoder_monitor_event);

    }
    /* increament the number of released chunks */
    ++m_num_chunks_in_q;

    MS_ASSERT(m_num_chunks_in_q <= m_max_chunks);

    /* update the index of the next entry */
    ++m_next_release_index;
    if (m_next_release_index == MAX_RELEASE_HISTORY)
    {
	m_next_release_index = 0;
    }

    /* update the chunks counter and return the counter of newly added chunk */
    m_chunks_counter++;
    if (m_chunks_counter == INVALID_CHUNK_ID)
    {
	m_chunks_counter++;
    }
    return (uint32_t)used_id;
}

/*---------------------------------------------------------------------------*/
XBOOL DISPLAY_FILTER::IsChunkInputQFull()
/*!<
  \Description: Returns XTRUE if there is no free place in demux chunk input
  Q (according to maximum returned in GET_CAPs).
  However, one "read needed" may require up to 4 chunks, sue to alignments
  handling, so we consider it full when there are less than 4 empty places.

  The calculation should consider also the discontinuity chunk.
  In maximum case we will expand 1 chunk of data to 4 :
  1 - alignments of the start
  2 - the data itself
  3 - wraparound
  4 - discontinuity chunk.

  Please note that num_chunks_in_q counts all the unreported chunks, even if
  they are no longer in the demux but only in our history.

  \Parameters:
  \Returns: see above.
  \*---------------------------------------------------------------------------*/
{
    return (XBOOLIFY( m_num_chunks_in_q >= (m_max_chunks - 3)) );
}

/*---------------------------------------------------------------------------*/
XBOOL DISPLAY_FILTER::IsDemuxInputQEmpty()
/*!<
  \Description: Returns XTRUE if there are no uncompleted chunks in history
  (there could be unreported chunks in history, though)
  \Parameters:
  \Returns: see above.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsDemuxInputQEmpty");

    int      last_released_chunk_index = 0;
    XBOOL    q_empty = XTRUE;
    uint32_t i;

    if (m_num_chunks_in_q > 0)
    {

	/* go backwards in history, till we find the last released chunk */
	for (i = 0; i < m_num_chunks_in_q; i++)
	{
	    last_released_chunk_index = (m_next_release_index - 1) - i;
	    /* cycle to end of history if needed */
	    if (last_released_chunk_index  < 0)
	    {
		last_released_chunk_index += MAX_RELEASE_HISTORY;
	    }

	    if (m_release_history[last_released_chunk_index].chunk_released)
	    {
		break;
	    }
	}

	XDEBUG_TRACE3_3("last released chunk idx=%d, ID=%d,"
			" last_completed_chunk_id=%d",
			last_released_chunk_index,
			m_release_history[last_released_chunk_index].chunk_id,
			m_last_completed_chunk_id);

	q_empty = XBOOLIFY(m_last_completed_chunk_id ==
			   m_release_history[last_released_chunk_index].chunk_id);
    }

    XDEBUG_TRACE2_1("returning %s", XBOOL_TO_STRING(q_empty));
    return q_empty;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::CalcUserPosBySizeAndNotifyItem(_in_ XULONG 		 buffer_size,
							   _in_ XBOOL                   notify_position)
/**
 * @brief calculate the current user position by going back in the release
 * history the amount of bytes that are still in the buffer.
 *
 * @param buffer_size number of bytes currently in buffer
 *
 * @temporal synchronous, immediate
 */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalcUserPosBySizeAndNotifyItem");

    FILTER_GET_POSITION_DATA 	pos_data;
    XI64             		packet_number = {{0}};
    XI64             		packet_time;
    XBOOL            		has_advanced  = XFALSE;

    GetPacketAndTimeFromHistory_BySize(
	buffer_size,
	&packet_number,
	&packet_time);

    has_advanced = XBOOLIFY(!XI64Equal(&packet_number, &ms_max64));

    if (notify_position)
    {
	pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
	pos_data.u.packet_number = packet_number;

	m_p_get_pos_callback(m_p_get_pos_user_data,
			     has_advanced,
			     pos_data,
			     MS_STATUS_OK);
    }
    else
    {
	XDEBUG_TRACE1_5("USER POSITION using rate buffers level: "
		       "has_advanced %s, packet_number [%ld,%lu], "
		       "packet_time [%ld,%lu]",
		       XBOOL_TO_STRING(has_advanced),
		       MSUTILS::XI64Hi(&packet_number),
		       MSUTILS::XI64Low(&packet_number),
		       MSUTILS::XI64Hi(&packet_time),
		       MSUTILS::XI64Low(&packet_time));
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::CalcUserPosByPtsAndNotifyItem(_in_ uint32_t               pts_high,
							  _in_ uint32_t               pts_low)
/**
 * @brief calculate the current user position by going back in the release
 * history the amount of bytes that are still in the buffer.
 *
 * @param buffer_size number of bytes currently in buffer
 *
 * @temporal synchronous, immediate
 */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalcUserPosByPtsAndNotifyItem");

    FILTER_GET_POSITION_DATA 	pos_data;
    XI64             		pts64;
    XI64             		packet_number 		 = {{0}};
    XI64             		packet_time;
    XBOOL            		found_pts_in_rel_history = XFALSE;

    XI64SetLong(&pts64, (signed)pts_high, pts_low);

    if (XI64Equal0(&pts64))
    {
	pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_INVALID;
	XDEBUG_WARN1_0("got PTS zero!!! return OK with has advacne FALSE");
	/* return to the caller with error  */
	m_p_get_pos_callback(m_p_get_pos_user_data,
			     XFALSE, /* has_advanced */
			     pos_data,
			     MS_STATUS_ERROR);

    }
    else
    {
	XDEBUG_TRACE1_3("Using PTS [%ld,%lu] to calc position, Audio only=%s",
                        MSUTILS::XI64Hi(&pts64), MSUTILS::XI64Low(&pts64),
                        XBOOL_TO_STRING(XBOOLIFY(!HAS_VIDEO_COMPONENT(this))));
	found_pts_in_rel_history = GetPacketAndTimeFromHistory_ByPts(
	    &pts64,
	    &packet_number,
	    &packet_time);
        /* Bug fix: the drivers do not supply PTS values for the
           first injected chunk(s). So after starting playback /
           changing speed/position, we will have no result.
           Solution: use rate buffers method instead.

           Note: in case of "real" state where has_advanced = FALSE,
           both methods will give the same result.
           In case of PTS not being reliable, as above, rate buffers help us.
        */

        if (found_pts_in_rel_history == XTRUE)
        {
            XDEBUG_TRACE1_4("USER POSITION using ***PTS***: "
			    "has_advanced XTRUE, packet_number [%ld,%lu], "
			    "packet_time [%ld,%lu]",
			    MSUTILS::XI64Hi(&packet_number),
			    MSUTILS::XI64Low(&packet_number),
			    MSUTILS::XI64Hi(&packet_time),
			    MSUTILS::XI64Low(&packet_time));

	    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
	    pos_data.u.packet_number = packet_number;
	    m_p_get_pos_callback(m_p_get_pos_user_data,
				 XTRUE,
				 pos_data,
				 MS_STATUS_OK);
        }
        else
        {
	    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_INVALID;
	    XDEBUG_WARN1_0("Didn't find pts in release history (maybe legitimate at beginning of playback), probably a driver bug");
	    /* return to the caller with error */
	    m_p_get_pos_callback(m_p_get_pos_user_data,
				 XFALSE, /* has_advanced */
				 pos_data,
				 MS_STATUS_ERROR);
	}

    }
}

#ifdef ENABLE_PVR
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReportSmoothHeuristicTime()
/*!<
  \Description:
  \Parameters:
  \-
  \*---------------------------------------------------------------------------*/
{

    if (m_current_speed.is_reverse_blocks == XFALSE)
    {
	ReportSmoothForwardHeuristicTime();
    }
    else
    {
	ReportSmoothRewindHeuristicTime();
    }

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReportSmoothForwardHeuristicTime()
/*!<
  \Description: queries rate buffers levels (if playing smooth).
  if QueryRBLevelInForwardHeuristic is false, use the estimated values from config file.
  The result is used to calculate position -
  rate buffers level is reduced from latest history position.

  \Parameters:
  \- notify_position: temporary, for testing position received using PTSs.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReportSmoothForwardHeuristicTime");
    XULONG 		estimated_buffer_size = 0;


    /* this function should only be called in smooth forward */
    XDEBUG_ASSERT(m_current_speed.is_key_frame == XFALSE);
    XDEBUG_ASSERT(m_current_speed.is_reverse_blocks == XFALSE);

    /*
      during i-frames we are not considering rate buffers info
      (as we don't stream smooth data),
      and if we don't have decoders opened, we can't use it either..
    */
    if (HAS_VIDEO_COMPONENT(this) || HAS_AUDIO_COMPONENT(this))
    {

	/* check if we should make dynamic query of the rate buffers' level
	   or use static estimation */
 	if (QueryRBLevelInForwardHeuristic)
	{
	    CDISERVER_QueryRateBuffersLevel(m_current_xcon,
					    m_video_decoder_fd,
					    m_audio_decoder_fd,
					    QueryRBsCallbackForUserPos,
					    this);
	}
	else
	{
	    if (HAS_VIDEO_COMPONENT(this))
	    {
		if(m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)
		{
		    estimated_buffer_size += VideoDecoderEstimatedRateBufferSizeMpeg4;
		}
		else if(m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC)
		{
		    estimated_buffer_size += VideoDecoderEstimatedRateBufferSizeMpeg4;
		}
		else
		{
		    estimated_buffer_size += VideoDecoderEstimatedRateBufferSizeMpeg2;
		}
		XDEBUG_TRACE1_1("estimated video buffer = %lu", estimated_buffer_size);
	    }

	    if (HAS_AUDIO_COMPONENT(this))
	    {
		/* add estimated audio rate buffer size */
		estimated_buffer_size += AudioDecoderEstimatedRateBufferSize;

		XDEBUG_TRACE1_1("estimated audio buffer = %lu",
				AudioDecoderEstimatedRateBufferSize);
	    }

	    /* used estimated size */
	    XDEBUG_TRACE1_1("estimated rate buffers (video + audio) = %lu",
			    estimated_buffer_size);

	    CalcUserPosBySizeAndNotifyItem(estimated_buffer_size, XTRUE);
	}
    }
    else /* both decoders detached */
    {
	/* report last chunk released, without taking into account buffer size */
	CalcUserPosBySizeAndNotifyItem(0, XTRUE);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReportSmoothRewindHeuristicTime()
/*!<
  \Description: Get the current played position in reverse block speed, while tpid monitoring isn't supported,
  and reports it to Item as current time.
  finding the played position is done using a new heuristic :
  currrent time = stream time -
  ((GetTimeInMilli(now) - GetTimeInMilli(when set speed/pos))  * decoding_speed/1000)

  for example, if stream time = 60,000 and we played in smooth rewind for 1 second in speed -2000
  the current time = 60,000 - (1 * 2000/1000) = 58,000

  while stream time is either the mdi time stamp (from dest header) when we switch to reverse block speed,
  or the result of this calculation if the previous speed was also reverse block.

  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReportSmoothRewindHeuristicTime");

    XI64                        new_stream_time;
    FILTER_GET_POSITION_DATA    pos_data;

    if(m_smooth_rewind_heuristic_info.found_stream_start_time == XFALSE)
    {
        XDEBUG_WARN1_0("didn't found stream start time yet, return has_advanced=false");
        /* display chunk didn't found stream time to report, therefore set has_advanced
           to false and send false time and packet, because transition controller ignore
           these value while has_advanced=false */

        /*indicate that the pos data given is not valid*/
        pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_INVALID;

        /* return to the caller with has_advanced=false  */
        m_p_get_pos_callback(m_p_get_pos_user_data,
                             XFALSE, /* has_advanced */
                             pos_data,
                             MS_STATUS_OK);
    }
    else
    {

        /* calculate the new stream position in time */
        CalculateStreamNewPosition(&new_stream_time);
        XDEBUG_TRACE1_2("USER POSITION using smooth rewind heuristic : "
                        " has_advanced XTRUE, time [%ld, %lu]",
                        XI64Hi(&new_stream_time),
                        XI64Low(&new_stream_time));

        /* return to the caller */
        pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_TIME;
        pos_data.u.time = new_stream_time;
        m_p_get_pos_callback(m_p_get_pos_user_data,
                             XTRUE, /* has_advanced */
                             pos_data,
                             MS_STATUS_OK);
    }
}

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ReportIFrameEndTime()
/*!<
  \Description: Gets the end time of the last injected I-frame and reports
  it to Item as current time.
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReportIFrameEndTime");

    FILTER_GET_POSITION_DATA pos_data;
    XBOOL has_advanced = XFALSE; /* default is false, when we find the
				    time in history, we'll change to true */
    XI64  packet_number = ms_zero64;
    XI64  packet_time = ms_zero64;
    int   cur_index;
    int   i;

    /*
      this function should only be used if we only have 1 I-frame injected at
      a time. This is what happens and is not planed to be changed have an
      assert in any case
    */
    XDEBUG_TRACE2_1("num_i_frames_released=%d must be <= 1!",
		    m_num_i_frames_released);
    MS_ASSERT(m_num_i_frames_released <= 1);

    /* go backwards through history to find pts */
    for (i=1 ; i<=MAX_RELEASE_HISTORY ; ++i)
    {
	cur_index = m_next_release_index - i;
	if (cur_index < 0)
	{
	    cur_index += MAX_RELEASE_HISTORY;
	}

	/* Stop if we reached unused entry - this is the end of the history */
	if (XI64Equal(&m_release_history[cur_index].first_packet_number,
		      &ms_max64))
	{
	    break;
	}

	/* use first found chunk, if it is not a discotinuity chunk */
	if ((m_release_history[cur_index].chunk_id != INVALID_CHUNK_ID) &&
	    (m_release_history[cur_index].is_discontinuity == XFALSE))
	{
	    packet_number = m_release_history[cur_index].last_packet_number;
	    packet_time = m_release_history[cur_index].last_packet_time_stamp;
	    has_advanced = XTRUE;
	    break;
	}
    }
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
    pos_data.u.packet_number = packet_number;
    m_p_get_pos_callback(m_p_get_pos_user_data,
			 has_advanced,
			 pos_data,
			 MS_STATUS_OK);
}

#endif /* ENABLE_PVR */

/*---------------------------------------------------------------------------*/
XBOOL DISPLAY_FILTER::GetPacketAndTimeFromHistory_ByPts(
    _in_  XI64                  *p_pts,
    _out_ XI64            	*p_packet_number,
    _out_ XI64                  *p_packet_time)
/*!<
  \Description: Translates a given PTS, to the time from begining of recording.
  In IP-VOD this is "NPT". In playback this is MDI time stamp.
  The given PTS is searched for in the release history. When found, the exact
  returned timeg stamp may be interpolated using some history entries.

  Result when we only have one PTS in history, smaller than the searched one:
  select the entry we have.
  Result when we have more than one entry, but all are smaller than searched one:
  Interpolate using packet/time ratio in prevous chunks.

  Packet number will match.
  \Parameters:
  \- p_pts : PTS currently viewed, retrieved from decoder or clock sync,
  to be translated to recording time.
  \- p_packet_number : the packet number corresponding to the current position
  \- p_packet_time : the resulting time (= current position)
  \Return: true if we managed to find packet number and time. false otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetPacketAndTimeFromHistory_ByPts");

    int start_chunk_index;
    int end_chunk_index;
    RELEASE_INFO *p_history = m_release_history;

    /* initially set to infinity */
    XI64Set(p_packet_number, &ms_max64);
    XI64Set(p_packet_time, &ms_max64);

    XDEBUG_TRACE2_2("PTS is (%ld,%lu)", MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts));

    /* find chunks for PTS interpolation */
    FindChunksForPTSInterpolation(p_pts,
				  &start_chunk_index,
				  &end_chunk_index);

    if ((start_chunk_index != INVALID_CHUNK_INDEX) &&
	(end_chunk_index != INVALID_CHUNK_INDEX))
    {
	XDEBUG_TRACE1_0("Interpolate/extrapolating packet num and time");

	/* interpolate packet num */
	MSUTILS::Interpolate(&p_history[start_chunk_index].pts,
			    &p_history[start_chunk_index].first_packet_number,
			    &p_history[end_chunk_index].pts,
			    &p_history[end_chunk_index].first_packet_number,
			    p_pts,
			    p_packet_number);
    }
    else if ((start_chunk_index != INVALID_CHUNK_INDEX) &&
	     (end_chunk_index == INVALID_CHUNK_INDEX))
    {
	XDEBUG_TRACE1_0("We only have start chunk, "
			"returning packet num and time of that chunk");

	*p_packet_number = p_history[start_chunk_index].first_packet_number;
	*p_packet_time = p_history[start_chunk_index].first_packet_time_stamp;
    }
    else if ((start_chunk_index == INVALID_CHUNK_INDEX) &&
	     (end_chunk_index != INVALID_CHUNK_INDEX))
    {
	XDEBUG_TRACE1_0("We only have end chunk, "
			"returning packet num and time of that chunk");

	*p_packet_number = p_history[end_chunk_index].first_packet_number;
	*p_packet_time = p_history[end_chunk_index].first_packet_time_stamp;
    }
    else
    {
        /* when starting playback, it might be that there are no PTSs yet */
	XDEBUG_WARN1_0("Did not find any chunks to interpolate the PTS. "
                       "This shouldn't happen since the drivers should "
                       "return TPID monitoring events before decoding any picture "
                       "Therefore if we got a PTS, which should have also got "
                       "TPID monitoring events.... "
                       "returning failure");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        /* when already streaming some chunks, it is not notmal to have no PTSs, so FATAL */
        if (!XI64Equal(&p_history[m_next_release_index].first_packet_number,
                       &ms_max64))
        {
            XDEBUG_ERR2_0("History Full but did not find any chunks to interpolate the PTS!!!");
        }
#endif
	return XFALSE;
    }

    /* if packet_time or packet_number were interpolated to negative values - set to 0 */
    if(XI64GR(&ms_zero64, p_packet_time))
    {
	XDEBUG_TRACE1_2("packet_time (%ld,%lu) interpolation got negative value."
			" setting to 0.",
			MSUTILS::XI64Hi(p_packet_time),
			MSUTILS::XI64Low(p_packet_time));
	*p_packet_time = ms_zero64;
    }

    if(XI64GR(&ms_zero64, p_packet_number))
    {
	XDEBUG_TRACE1_2("packet_number (%ld,%lu) interpolation got negative value."
			" setting to 0.",
			MSUTILS::XI64Hi(p_packet_number),
			MSUTILS::XI64Low(p_packet_number));
	*p_packet_number = ms_zero64;
    }

    XDEBUG_TRACE1_6("pts is (%ld,%lu), time stamp (%ld,%lu), packet num (%ld,%lu)",
		    MSUTILS::XI64Hi(p_pts),
		    MSUTILS::XI64Low(p_pts),
		    MSUTILS::XI64Hi(p_packet_time),
		    MSUTILS::XI64Low(p_packet_time),
		    MSUTILS::XI64Hi(p_packet_number),
		    MSUTILS::XI64Low(p_packet_number));

    return XTRUE;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FindChunksForPTSInterpolation(
    _in_  XI64                  *p_pts,
    _out_ int              	*p_start_chunk_index,
    _out_ int              	*p_end_chunk_index)
/*!<
  \Description: Returns the packet number of packet that was released before
  the specified number of bytes.
  In case the PTS is between two successive chunks with PTS info, the function
  will return the indices of these two chunks.
  In case the PTS is after the last chunk, the function will return that
  chunk as end point and will return the first chunk which is continuous to
  the end chunk as a start point. This will ensure that the extrapolation will
  be as accurate as possible.
  Similarly, if the PTS is before the first chunk, the function will return
  the first chunk as start point and will return the last chunk which is
  contiguous to the first chunk as and end point.

  \Parameters:
  \- p_pts : Pointer to the given PTS.
  \- p_start_chunk_index : will store the index of the chunk that can
  be best used as start point for PTS interpolation.
  \- p_end_chunk_index : will store the index of the chunk that can
  be best used as end point for PTS interpolation.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FindChunksForPTSInterpolation");

    int           i;
    int           cur_index;
    XBOOL         discontinuity_between = XFALSE;
    XI64          min_diff_up_64 = ms_max64;
    XI64          min_diff_down_64 = ms_max64;
    XI64          cur_diff_64;
    RELEASE_INFO *p_history = m_release_history;
    XBOOL         extrapolated_flag;

    /* Start will INVALID_CHUNK_INDEX, if we manage to find something we'll update */
    *p_start_chunk_index = INVALID_CHUNK_INDEX;
    *p_end_chunk_index = INVALID_CHUNK_INDEX;

    /* go backwards through history to find pts */
    for (i=1 ; i <= MAX_RELEASE_HISTORY ; ++i)
    {
	cur_index = m_next_release_index - i;
	if (cur_index < 0)
	{
	    cur_index += MAX_RELEASE_HISTORY;
	}

	/* Stop if we reached unused entry - this is the end of the history */
	if (XI64Equal(&p_history[cur_index].first_packet_number, &ms_max64))
	{
	    break;
	}

	/*
	  skip history entries with no matching PTS available (may happen on
	  regular playback where coded PTSs are received, but not in IP-VOD
	*/
	if (XI64Equal(&p_history[cur_index].pts, &ms_max64))
	{
	    XDEBUG_TRACE2_3("Iterating: index %d, chunk_id is %d - no PTS%s",
			    cur_index, p_history[cur_index].chunk_id,
			    (p_history[cur_index].is_discontinuity == XTRUE ? " (discontinuity)" : ""));
	    continue;
	}
	if ( p_history[cur_index].release_xcon != m_displayed_xcon )
	{
	    XDEBUG_TRACE2_4("Iterating: index %d, chunk_id is %d, release_xcon=0x%x, m_displayed_xcon=0x%x",
			    cur_index,
			    p_history[cur_index].chunk_id,
			    p_history[cur_index].release_xcon,
			    m_displayed_xcon);
	    continue;
	}

	XDEBUG_TRACE2_6(
	    "Iterating: index %d, chunk_id is %d, chunk pts is (%ld, %lu),"
	    " chunk time stamp is (%ld, %lu).",
	    cur_index,
	    p_history[cur_index].chunk_id,
	    MSUTILS::XI64Hi(&p_history[cur_index].pts),
	    MSUTILS::XI64Low(&p_history[cur_index].pts),
	    MSUTILS::XI64Hi(&p_history[cur_index].first_packet_time_stamp),
	    MSUTILS::XI64Low(&p_history[cur_index].first_packet_time_stamp));

	/* check if the PTS of the current chunk is higher or lower than our PTS */
	if (XI64GR(&p_history[cur_index].pts, p_pts))
	{
	    /* our PTS is smaller - calculate diff up */
	    XI64Sub(&cur_diff_64, &p_history[cur_index].pts, p_pts);

	    /* if we found a smaller dif, take it as minimum */
	    if (XI64GR(&min_diff_up_64, &cur_diff_64))
	    {
		XDEBUG_TRACE2_2("Found new closer end chunk. PTS diff is (%ld, %lu)",
				MSUTILS::XI64Hi(&cur_diff_64),
				MSUTILS::XI64Low(&cur_diff_64));
		min_diff_up_64 = cur_diff_64;

		/* store the index as end chunk index */
		*p_end_chunk_index = cur_index;
	    }
	}
	else
	{
	    /* our PTS is bigger - calculate diff down */
	    XI64Sub(&cur_diff_64, p_pts, &p_history[cur_index].pts);

	    /* if we found a smaller dif, take it as minimum */
	    if (XI64GR(&min_diff_down_64, &cur_diff_64))
	    {
		min_diff_down_64 = cur_diff_64;

		/* store the index as start chunk index */
		*p_start_chunk_index = cur_index;
	    }
	}
    }

    /* Now we have found the chunks with the closest PTS
       before and after the given PTS (if existed) */
    /* invalidate them if the gap from PTS is not reasonable
       (indicates that a wrong value was receieved from the drivers) */
    if (*p_start_chunk_index != INVALID_CHUNK_INDEX)
    {
	/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
	if (! IsPtsDiffReasonable(&p_history[*p_start_chunk_index].pts, p_pts))
	{
	    XDEBUG_WARN2_5("ignoring start_chunk_index (index=%d,pts=[%ld,%lu]),"
			   " not reasonable for pts=[%ld,%lu]",
			   *p_start_chunk_index,
			   MSUTILS::XI64Hi(&p_history[*p_start_chunk_index].pts),
			   MSUTILS::XI64Low(&p_history[*p_start_chunk_index].pts),
			   MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts));
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    if (ReleaseHistoryDebugEnabled == XTRUE)
	    {
		PrintReleaseHistory();
	    }
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	    *p_start_chunk_index = INVALID_CHUNK_INDEX;
	}
    }

    if (*p_end_chunk_index != INVALID_CHUNK_INDEX)
    {
	/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
	if(! IsPtsDiffReasonable(p_pts, &p_history[*p_end_chunk_index].pts))
	{
	    XDEBUG_WARN2_5("ignoring end_chunk_index (index=%d,pts=[%ld,%lu]),"
			   " not reasonable for pts=[%ld,%lu]",
			   *p_end_chunk_index,
			   MSUTILS::XI64Hi(&p_history[*p_end_chunk_index].pts),
			   MSUTILS::XI64Low(&p_history[*p_end_chunk_index].pts),
			   MSUTILS::XI64Hi(p_pts), MSUTILS::XI64Low(p_pts));
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    if (ReleaseHistoryDebugEnabled == XTRUE)
	    {
		PrintReleaseHistory();
	    }
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	    *p_end_chunk_index = INVALID_CHUNK_INDEX;
	}
    }

    /* if found chunk before and after our PTS */
    if ((*p_start_chunk_index != INVALID_CHUNK_INDEX) &&
	(*p_end_chunk_index != INVALID_CHUNK_INDEX))
    {
	/* search for discontinuities between found chunks */
	for (i=1 ; i<=MAX_RELEASE_HISTORY ; ++i)
	{
	    cur_index = (*p_end_chunk_index) - i;
	    if (cur_index < 0)
	    {
		cur_index += MAX_RELEASE_HISTORY;
	    }

	    /* reached end of the history: end chunk is OLDER than start chunk */
	    if (XI64Equal(&p_history[cur_index].first_packet_number, &ms_max64))
	    {
		discontinuity_between = XTRUE;
		break;
	    }

	    /* discontinuity found between chunks */
	    if (p_history[cur_index].is_discontinuity)
	    {
		discontinuity_between = XTRUE;
		break;
	    }

	    /* got to our end chunk - break, no discontinuity */
	    if (cur_index == *p_start_chunk_index)
	    {
		discontinuity_between = XFALSE;
                /* end chunk must be NEWER than start chunk,
                   otherwise it means drivers bug or discontinuity
                   inside a chunk (we do not save this in history) */
                MS_ASSERT(p_history[*p_start_chunk_index].chunk_id <
                          p_history[*p_end_chunk_index].chunk_id);
		break;
	    }

	    /* didn't find the start chunk but this is the oldest entry in the buffer - it's a discontinuity */
	    if (cur_index == m_next_release_index)
	    {
		discontinuity_between = XTRUE;
		break;
	    }
	}

	/*
	  If there was a discontinuity between selected entries (or they are
	  opposite order), we would like to rely on the more recent one.
	*/
	if (discontinuity_between)
	{
	    XDEBUG_TRACE2_8("Discontinuity between start and end chunks. Start (index=%d,chunk_id=%d,pts=[%ld,%lu]) "
			    "End (index=%d,chunk_id=%d,pts=[%ld,%lu])",
			    *p_start_chunk_index,
			    p_history[*p_start_chunk_index].chunk_id,
			    MSUTILS::XI64Hi(&p_history[*p_start_chunk_index].pts), MSUTILS::XI64Low(&p_history[*p_start_chunk_index].pts),
			    *p_end_chunk_index,
			    p_history[*p_end_chunk_index].chunk_id,
			    MSUTILS::XI64Hi(&p_history[*p_end_chunk_index].pts), MSUTILS::XI64Low(&p_history[*p_end_chunk_index].pts));

	    if (p_history[*p_start_chunk_index].chunk_id >
		p_history[*p_end_chunk_index].chunk_id)
	    {
		/* forget we found the end chunk */
		*p_end_chunk_index = INVALID_CHUNK_INDEX;
	    }
	    else
	    {
		/* forget we found the start chunk */
		*p_start_chunk_index = INVALID_CHUNK_INDEX;
	    }
	}
    }

    /*
      if we only found a start index, try to go back to the previous injection
      so that we will have two points for extrapolation of our PTS.
    */
    if ((*p_start_chunk_index != INVALID_CHUNK_INDEX) &&
	(*p_end_chunk_index == INVALID_CHUNK_INDEX))
    {
	/* will try to extrapolate. First take the start point as end point */
	*p_end_chunk_index = *p_start_chunk_index;
	*p_start_chunk_index = INVALID_CHUNK_INDEX;

	/* search for an earlier continuous chunk with PTS.
           avoid edge case of selecting same entry for both start and end */
	for (i=1 ; i < MAX_RELEASE_HISTORY ; ++i)
	{
	    cur_index = (*p_end_chunk_index) - i;
	    if (cur_index < 0)
	    {
		cur_index += MAX_RELEASE_HISTORY;
	    }

	    /*
	      reached
	      1) end of the history
	      2) discontinuity
	      3) wraparound point (no earlier chunks)

	      (re. #3 -
	      if a newer chunk has a PTS, it was selected as "p_end_chunk_index"
	      and we shouldn't have gotten into this "if".
	      However it might have later been ommited due to discontinuity.
	      So we must take care of this case and stop the loop).
            */
	    if ((XI64Equal(&p_history[cur_index].first_packet_number, &ms_max64)) ||
		(p_history[cur_index].is_discontinuity) ||
                (p_history[cur_index].chunk_id > p_history[*p_end_chunk_index].chunk_id))
	    {
		break;
	    }

	    /* if found continuous chunk with PTS with reasonable diff - save & break.
	       Otherwise - ignore it and continue */
	    if (!XI64Equal(&p_history[cur_index].pts, &ms_max64))
	    {
		/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
		if (IsPtsDiffReasonable(&p_history[cur_index].pts, p_pts))
		{
		    *p_start_chunk_index = cur_index;
		    break;
		}
	    }
	}
    }

    /*
      if we only found an end index, try to go forward to the next injection
      so that we will have two points for extrapolation of our PTS.
    */
    if ((*p_start_chunk_index == INVALID_CHUNK_INDEX) &&
	(*p_end_chunk_index != INVALID_CHUNK_INDEX))
    {
	/* take the point that we have as start point instead of end point */
	*p_start_chunk_index = *p_end_chunk_index;
	*p_end_chunk_index = INVALID_CHUNK_INDEX;

	/* warn: unlikely that the viewed PTS is earlier than all history entries */
	XDEBUG_WARN1_7("PTS [%ld,%lu] is older than all history. Closest"
		       " history PTS [%ld,%lu], time [%ld,%lu], idx %d",
		       MSUTILS::XI64Hi(p_pts),
		       MSUTILS::XI64Low(p_pts),
		       MSUTILS::XI64Hi(&p_history[*p_start_chunk_index].pts),
		       MSUTILS::XI64Low(&p_history[*p_start_chunk_index].pts),
		       MSUTILS::XI64Hi(&p_history[*p_start_chunk_index].first_packet_time_stamp),
		       MSUTILS::XI64Low(&p_history[*p_start_chunk_index].first_packet_time_stamp),
		       *p_start_chunk_index);

	/* search for a newer continuous chunk with PTS.
           avoid edge case of selecting same entry for both start and end */
	for (i=1 ; i < MAX_RELEASE_HISTORY ; ++i)
	{
	    cur_index = (*p_start_chunk_index) + i;
	    if (cur_index >= MAX_RELEASE_HISTORY)
	    {
		cur_index -= MAX_RELEASE_HISTORY;
	    }

	    /*
	      reached
	      1) end of the history
	      2) discontinuity
	      3) wraparound point (no newer chunks)

	      (re. #3 -
	      if an earlier chunk has a PTS, it was selected as "p_start_chunk_index"
	      and we shouldn't have gotten into this "if".
	      However it might have later been omitted due to discontinuity.
	      So we must take care of this case and stop the loop).
	    */
	    if ((XI64Equal(&p_history[cur_index].first_packet_number, &ms_max64)) ||
		(p_history[cur_index].is_discontinuity) ||
                (p_history[cur_index].chunk_id < p_history[*p_start_chunk_index].chunk_id))
	    {
		break;
	    }

	    /* if found continuous chunk with PTS with reasonable diff - save & break.
	       Otherwise - ignore it and continue */
	    if (!XI64Equal(&p_history[cur_index].pts, &ms_max64))
	    {
		/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
		if (IsPtsDiffReasonable(p_pts, &p_history[cur_index].pts))
		{
		    *p_end_chunk_index = cur_index;
		    break;
		}
	    }
	}
    }

    if ((*p_start_chunk_index == INVALID_CHUNK_INDEX) || (*p_end_chunk_index == INVALID_CHUNK_INDEX))
    {
	XDEBUG_TRACE1_2("returning entries %d, %d", *p_start_chunk_index, *p_end_chunk_index);
    }
    else
    {
	/* Test if returned table entries really enclose the requested PTS */
	extrapolated_flag = ((XI64GE(p_pts, &p_history[*p_start_chunk_index].pts) &&
			      XI64GE(&p_history[*p_end_chunk_index].pts, p_pts)) ? XFALSE : XTRUE);

	XDEBUG_TRACE1_7("returning entries %d (PTS [%ld,%lu]), %d (PTS [%ld,%lu])%s",
			*p_start_chunk_index,
			MSUTILS::XI64Hi(&p_history[*p_start_chunk_index].pts), MSUTILS::XI64Low(&p_history[*p_start_chunk_index].pts),
			*p_end_chunk_index,
			MSUTILS::XI64Hi(&p_history[*p_end_chunk_index].pts), MSUTILS::XI64Low(&p_history[*p_end_chunk_index].pts),
			(extrapolated_flag ? " - Extrapolation used, release history buffer may be too small." : ""));
    }
}


/*---------------------------------------------------------------------------*/
XBOOL DISPLAY_FILTER::IsPtsDiffReasonable(_in_ const XI64   *p_low_pts,
						 _in_ const XI64   *p_high_pts)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsPtsDiffReasonable");
    XBOOL is_pts_diff_reasonable = XTRUE;
    XI64  max_tolerated_positive_diff;
    XI64  secs_64, ticks_per_sec; /* for debug only */
    XI64  pts_diff64; /* we will ignore PTS with pts diff too large */

    /* low pts should always be lower that high pts  */
    if(XI64GR(p_low_pts, p_high_pts))
    {
	XDEBUG_WARN2_4("pts diff unreasonable (inversed). "
		       "low=[%ld,%lu], pts_high=[%ld,%lu]",
		       MSUTILS::XI64Hi(p_low_pts), MSUTILS::XI64Low(p_low_pts),
		       MSUTILS::XI64Hi(p_high_pts), MSUTILS::XI64Hi(p_high_pts));
	is_pts_diff_reasonable = XFALSE;
    }
    else
    {
	/* max accepted pts diff for the pts is 60 seconds */
	/* (not reasonable to interpolate according to a pts that far away) */
	XI64SetLong(&max_tolerated_positive_diff, 0, MAX_PTS_DIFF_FOR_INTERPOLATION);

	XI64Sub(&pts_diff64, p_high_pts, p_low_pts);
	MS_ASSERT(XI64GE(&pts_diff64, &ms_zero64));

	if(XI64GR(&pts_diff64, &max_tolerated_positive_diff))
	{
	    XI64SetLong(&ticks_per_sec, 0, 90000);
	    XI64Div(&secs_64, &pts_diff64, &ticks_per_sec);
	    XDEBUG_WARN2_7("pts diff unreasonable (gap too big). low=[%ld,%lu],"
			   "high=[%ld,%lu]. diff=[%ld,%lu]. (%lu secs)!",
			   MSUTILS::XI64Hi(p_low_pts), MSUTILS::XI64Low(p_low_pts),
			   MSUTILS::XI64Hi(p_high_pts), MSUTILS::XI64Low(p_high_pts),
			   MSUTILS::XI64Hi(&pts_diff64), MSUTILS::XI64Low(&pts_diff64),
			   MSUTILS::XI64Low(&secs_64));

	    is_pts_diff_reasonable = XFALSE;
	}
    }

    return is_pts_diff_reasonable;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::GetPacketAndTimeFromHistory_BySize(
    _in_  XULONG          size,
    _out_ XI64           *p_packet_number,
    _out_ XI64           *p_packet_time)
/*!<
  \Description: Returns the packet number of packet that was released before
  the specified number of bytes.
  \Parameters:
  \- size : number of bytes to go backwards in history (rate buffers level)
  \- p_packet_number : result packet number (=current position)
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetPacketAndTimeFromHistory_BySize");

    int    		i;
    int    		cur_index;
    XI64   		temp64;

    /* initially set to infinity */
    XI64Set(p_packet_number, &ms_max64);

    XDEBUG_TRACE2_1("size is %d", size);

    /* go through history to find correct packet number */
    for (i=1 ; i<=MAX_RELEASE_HISTORY ; ++i)
    {
	cur_index = m_next_release_index - i;
	if (cur_index < 0)
	{
	    cur_index += MAX_RELEASE_HISTORY;
	}

	/*
	  skip chunks that the chunk input didn't consume yet (but of course already
	  released, since only released chunks appear in the hisotry) and therefore
	  are not part of the rate buffers
	*/
	if (m_release_history[cur_index].chunk_id >
	    m_last_completed_chunk_id)
	{
	    XDEBUG_TRACE2_1("chunk id=%d was not yet consumed - continuing",
			    m_release_history[cur_index].chunk_id);
	    continue;
	}

	/*
	  skip chunks that are only discontiunity, they do not carry any timing info
	*/
	if (m_release_history[cur_index].is_discontinuity)
	{
	    XDEBUG_TRACE2_1("chunk id=%d is_discontinuity - continuing",
			    m_release_history[cur_index].chunk_id);
	    continue;
	}

	/* if our point (in bytes) is in the last chunk,
	   add the packets that are between the first packet and our point. */
	if (size < m_release_history[cur_index].size)
	{
	    XDEBUG_TRACE2_3("Found chunk in which position is. "
			    "chunk_id is %d size is %d chunk size is %d",
			    m_release_history[cur_index].chunk_id,
			    size,
			    m_release_history[cur_index].size);
	    /* calculate packet number in 64 bit variable */
	    *p_packet_number =
		m_release_history[cur_index].first_packet_number;
	    XI64SetLong(&temp64, 0,
			(m_release_history[cur_index].size - size)
			/ DEMUX_PACKET_SIZE);
	    XI64Add(p_packet_number, p_packet_number, &temp64);

	    /* we can now reduce size to zero since we found our packet */
	    size = 0;
	    break;
	}

	/* otherwise, keep the first packet number of the latest chunk,
	   decrease the bytes of this chunk, and go back to previous chunk.  */
	else if (m_release_history[cur_index].size > 0)
	{
	    XDEBUG_TRACE2_2("Found chunk after user position. "
			    "chunk_id is %d size is %d",
			    m_release_history[cur_index].chunk_id,
			    size);
	    size -= m_release_history[cur_index].size;
	    *p_packet_number =
		m_release_history[cur_index].first_packet_number;
	    *p_packet_time =
		m_release_history[cur_index].first_packet_time_stamp;
	}
	else /* invalid chunk - stop search */
	{
	    break;
	}
    }

    if (size > 0)
    {
	XDEBUG_WARN2_1("History not long enough, could not calculate position "
		       "accurately, %d bytes have been forgotten", size);
    }

    XDEBUG_TRACE2_4("packet number is (%ld,%lu), packet time is (%ld, %lu)",
		    MSUTILS::XI64Hi(p_packet_number), MSUTILS::XI64Low(p_packet_number),
		    MSUTILS::XI64Hi(p_packet_time), MSUTILS::XI64Low(p_packet_time));
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ClearReleaseHistory()
/*!<
  \Description: Clear the entries in the release history and set the next
  history entry back to 0
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ClearReleaseHistory");

    int i;

    XDEBUG_TRACE1_2("Clearing history, size %d %d",
		    sizeof(m_release_history),
		    sizeof(RELEASE_INFO)*MAX_RELEASE_HISTORY);

    /* set all fields to null. Chunk ID invalid value is 0 too. */
    memset(m_release_history, 0, sizeof(m_release_history));
    MS_ASSERT(INVALID_CHUNK_ID == 0);

    for (i=0 ; i<MAX_RELEASE_HISTORY; ++i)
    {
	m_release_history[i].first_packet_number = ms_max64;
	m_release_history[i].pts = ms_max64;
    }
    m_next_release_index = 0;
    /*
      Do NOT reset the chunk id counter, as drivers events
      referring to recently used chunks might arrive AFTER this
      reset, and confuse the newly released chunks.
    */
    MS_ASSERT(m_chunks_counter != INVALID_CHUNK_ID);
}
/*---------------------------------------------------------------------------*/

XLONG DISPLAY_FILTER::CalcBufSizeWithReserved()
/*!<
  \Description: Calculate the chunk input buffer size including the reserved
  \Parameters:
  \- p_this : Pointer to this display filter.
  \Returns: return the calculate buffer size
  \*---------------------------------------------------------------------------*/
{

    /* The buffer allocated for demux chunk input includes a reserved region,
       not in use by previous filters, but only used internally here. */
    return (m_chunk_input_buffer_size +
	    ROUND_UP((m_max_chunks * m_reserved_chunk_size),
		     (int)MS_PORT_GetPageSize()));
}

/*---------------------------------------------------------------------------*/
/*                 jobs                                                      */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
uint32_t DISPLAY_FILTER::GetJobRefCount(uint32_t job_id)
/*!<
  \Description: Returns the number of times the give job_id was done
  \Parameters:
  \- job_id : ID of the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetJobRefCount");

    for (uint32_t i=0; i<DISPLAY_FILTER_MAX_JOBS; ++i)
    {
	if (m_jobs_status[i].job_id == job_id)
	{
	    XDEBUG_TRACE2_2("Job: %s has ref count of %d",
			    MS_JobIDToString(job_id),
			    m_jobs_status[i].ref_count);
	    return m_jobs_status[i].ref_count;
 	}
    }

    XDEBUG_TRACE2_1("Job %s was never done, it has therefore ref count 0",
		    MS_JobIDToString(job_id));
    return 0;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::NotifyJobDone(
    uint32_t        job_id,
    MS_STATUS       result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobDone");

    if (result == MS_STATUS_OK)
    {
	uint32_t i;
	/* on success increment the job ref count */
	for (i=0; i<DISPLAY_FILTER_MAX_JOBS; ++i)
	{
	    if (m_jobs_status[i].job_id == job_id)
	    {
		++m_jobs_status[i].ref_count;
		XDEBUG_TRACE2_2("Job: %s was incremented to ref count of %d",
				MS_JobIDToString(job_id),
				m_jobs_status[i].ref_count);
		break;
	    }
	}

	/* if job was not found, register it now and set ref count to 1 */
	if (i == DISPLAY_FILTER_MAX_JOBS)
	{
	    /* Job was never registered in the jobs_status array - register it now */
	    for (i=0; i<DISPLAY_FILTER_MAX_JOBS; ++i)
	    {
		/* look for an empty slot */
		if (m_jobs_status[i].job_id == MS_JOB_ID_INVALID)
		{
		    m_jobs_status[i].job_id = job_id;
		    m_jobs_status[i].ref_count = 1;
		    XDEBUG_TRACE2_1("Job: %s was registered and ref count set to 1",
				    MS_JobIDToString(job_id));
		    break;
		}
	    }
	}
    }
    m_p_item_running_jobs->JobDone(job_id, result);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::NotifyJobUndone(
    uint32_t        job_id)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobUndone");

    /* decrement job ref count */
    for (uint32_t i=0; i<DISPLAY_FILTER_MAX_JOBS; ++i)
    {
	if (m_jobs_status[i].job_id == job_id)
	{
	    --m_jobs_status[i].ref_count;
	    XDEBUG_TRACE2_2("Job: %s was incremented to ref count of %d",
			    MS_JobIDToString(job_id),
			    m_jobs_status[i].ref_count);

	    XDEBUG_ASSERT(m_jobs_status[i].ref_count >= 0);
	    break;
 	}
    }

    m_p_item_running_jobs->JobUndone(job_id);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    bool handle_job = false;


    /* some jobs of display chunk require ref count, and other do not
       if it does not require ref count, we do it always, or conditionaly, otherwise, we
       do it according to the ref count
     */
    if ((MS_JOB_ID_START_VIDEO_DECODER == job_id) ||
	(MS_JOB_ID_START_AUDIO_DECODER == job_id))
    {
	if ((p_display->m_p_item_running_jobs->GetXconnection() == p_display->m_primary_xcon) ||
	    (XTRUE == p_display->m_is_in_live_chain))
	{
	    handle_job = true;
	}
	else
	{
	    if (E_JOB_OPERATION_DO == operation)
	    {
		p_display->NotifyJobDone(job_id, MS_STATUS_OK);
	    }
	    else if (E_JOB_OPERATION_UNDO == operation)
	    {
		    p_display->NotifyJobUndone(job_id);
	    } else
	    {
		/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
		MS_ASSERT_ZERO("Invalid type of operation");
	    }
	}
    }
    else
    {
	switch (operation)
	{
	    case E_JOB_OPERATION_DO:
		if (p_display->GetJobRefCount(job_id) == 0)
		{
		    handle_job = true;
		}
		else
		{
		    p_display->NotifyJobDone(job_id, MS_STATUS_OK);
		}
		break;
	    case E_JOB_OPERATION_UNDO:
		if (p_display->GetJobRefCount(job_id) == 1)
		{
		    handle_job = true;
		}
		else
		{
		    p_display->NotifyJobUndone(job_id);
		}
		break;
	    case E_JOB_OPERATION_INVALID:
	    case E_JOB_OPERATION_LAST:
		MS_ASSERT_ZERO("Invalid type of operation");
		break;
	}
    }

    if (handle_job)
    {
	switch (job_id)
	{
	    case MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK:
		HandleDetermineBufSizeForPlaybackJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_NET:
		HandleDetermineBufSizeForNetJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_SET_PUSH_THRESHOLD:
		HandleSetPushThresholdJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_RESOLVE_CHUNK_INPUT:
		HandleResolveChunkInputJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT:
		HandleOpenAndConfigureChunkInputJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION:
		HandlePrepareChunkInputForInjectionJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS:
		HandleRegisterForChunkInputEventsJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_RESOLVE_VIDEO_DECODER:
		HandleResolveVideoDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_PREPARE_VIDEO_DECODER:
		HandlePrepareVideoDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_START_VIDEO_ES_FILTER:
		HandleStartVideoESFilterJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_UPDATE_TPID_MONITORING:
		HandleUpdateTpidMonitoringJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_START_VIDEO_DECODER:
		HandleStartVideoDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_RESOLVE_AUDIO_DECODER:
		HandleResolveAudioDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_PREPARE_AUDIO_DECODER:
		HandlePrepareAudioDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_START_AUDIO_ES_FILTER:
		HandleStartAudioESFilterJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_START_AUDIO_DECODER:
		HandleStartAudioDecoderJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_RESOLVE_CLOCK_SYNC:
		HandleResolveClockSyncJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_PREPARE_CLOCK_SYNC:
		HandlePrepareClockSyncJob(job_id, operation, p_user_data);
		break;
	    case MS_JOB_ID_ENABLE_DISPLAY_JITTER_BUFFFER:
		HandleEnableJitterBufferJob(job_id, operation, p_user_data);
		break;
	    default:
		XDEBUG_ASSERT_ZERO("Unexptected job");
		break;
	}
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleDetermineBufSizeForPlaybackJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineBufSizeForPlaybackJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* m_buffer_size_to_set is initialized to local demux bufer size 188
	     and can be updated using the SetChunkInputBufferSize function - currently used in mediashare*/
	    p_display->m_chunk_input_buffer_size =
		    p_display->m_buffer_size_to_set;
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not support undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    p_display->NotifyJobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleDetermineBufSizeForNetJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_NET job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineBufSizeForNetJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_NET);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_display->m_chunk_input_buffer_size =
		(unsigned int) ClientDemuxInputBufferSize188;
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not support undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    p_display->NotifyJobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleDetermineBufSizeForAbrLiveJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineBufSizeForAbrLiveJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_ABR_LIVE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_display->m_chunk_input_buffer_size =
		(unsigned int)AbrLiveDemuxInputBufferSize;
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not support undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    p_display->m_p_item_running_jobs->JobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleSetPushThresholdJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_PUSH_THRESHOLD job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPushThresholdJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_PUSH_THRESHOLD);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /*TODO: use a configurable minimum threshold */

	    p_display->m_p_attached_src->SetThreshold(
		p_display,
		(XULONG)DemuxSrcThreshold);

	    p_display->NotifyJobDone(MS_JOB_ID_SET_PUSH_THRESHOLD,
				     MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("Set source threshold job does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleResolveChunkInputJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveChunkInputJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CHUNK_INPUT };

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_CHUNK_INPUT);

    switch (operation)
    {

	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		p_display->m_p_item_running_jobs->GetXconnection(),
		devs,
		1,
		p_display,
		ResolveChunkInputCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    memset(p_display->m_demux_chunk_input_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    p_display->NotifyJobUndone(job_id);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleOpenAndConfigureChunkInputJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenAndConfigureChunkInputJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    XLONG buffer_size;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* The buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    buffer_size = p_display->m_chunk_input_buffer_size ;

	    /* no SMP assume hard coded devices */
	    XDEBUG_TRACE2_0("Requesting CDIServer to prepare the chunk input");
	    CDISERVER_PrepareChunkInput(
		p_display->m_demux_chunk_input_dev_name,
		(int)buffer_size,
		DEMUX_PACKET_SIZE,
		(int)DemuxInputBufferMaxQueueSize,
		PrepareChunkInputCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* close chunk input */
	    XDEBUG_TRACE2_0("Asking CDIServer to terminate the chunk input");
	    CDISERVER_TerminateChunkInput(
		p_display->m_chunk_input_fd,
		TerminateChunkInputCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandlePrepareChunkInputForInjectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_MMAP_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareChunkInputForInjectionJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    XLONG buffer_size;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* The buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    buffer_size = p_display->CalcBufSizeWithReserved();

	    /* no SMP assume hard coded devices */
	    XDEBUG_TRACE2_0("Requesting CDIServer to mmap the chunk input");
	    CDISERVER_MmapChunkInput(
		p_display->m_chunk_input_fd,
		(int)buffer_size,
		p_display->m_is_get_device_instance_supported,
		MmapChunkInputCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* The buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    buffer_size = p_display->CalcBufSizeWithReserved();

	    /* close chunk input */
	    XDEBUG_TRACE2_0("Asking CDIServer to unmap the chunk input");
	    CDISERVER_UnmapChunkInput(
		p_display->m_chunk_input_fd,
		p_display->m_p_buffer,
		(int)buffer_size,
		UnmapChunkInputCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleRegisterForChunkInputEventsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForChunkInputEventsJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* Make initial registration for demux input events */
	    if (p_display->m_chunk_input_fd != -1)
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_display->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_display,
		    &p_display->m_demux_chunk_event_reg_handle);
		p_display->m_register_demux_input_events = XTRUE;
		p_display->NotifyJobDone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
					 MS_STATUS_OK);
	    }
	    else
	    {
		p_display->NotifyJobDone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
					 MS_STATUS_ERROR);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* Mark we are waiting for unregister ack, in order to ignore
	       events if they arrive in this state, and to finish the job */
	    p_display->m_register_demux_input_events = XFALSE;

	    /* Send unregister request to the event manager (unless we're unregistered!) */
	    if (p_display->m_demux_chunk_event_reg_handle == 0)
	    {
		XDEBUG_WARN1_0("display chunk is already unregistered to demux events");
		p_display->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
	    }
	    else
	    {
		EVENTMGR::UnregisterEventNfyFunc(p_display->m_demux_chunk_event_reg_handle);

		/* Mark we are unregistered */
		p_display->m_demux_chunk_event_reg_handle = 0;
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::ConfigureTpidMonitor(TRANSITION_JOB_COMPLETE callback,
						 void *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_TPID_MONITOR job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureTpidMonitor");
    MS_STATUS           ms_status      = MS_STATUS_OK;


    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(m_chunk_input_fd != -1);
    if(m_max_pids_to_monitor == 0)	/* is_tpid_monitor_supported == true*/
    {
	XDEBUG_WARN1_0("TPID MONITORING IS SUPPORTED IN DRIVERS, but max pids=0!");
	/* error is raised because tpid monitor is supported but max pid to monitor = 0,
	   there is inconsistency from cdi server which return these values.*/
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/*save the cb */
	m_configure_tpid_cb = callback;
	m_configeure_tpid_p_user_data = p_user_data;

	/* select PID. If video available, use it, otherwise use audio PID */
	if (m_video_pid != MS_INVALID_PID)
	{
	    m_selected_tpid_monitor_pid = m_video_pid;
	}
	else
	{
	    m_selected_tpid_monitor_pid = m_audio_pid;
	}

	if (m_selected_tpid_monitor_pid == MS_INVALID_PID)
	{
	    XDEBUG_ERR1_2("No Video or Audio PIDs (%d,%d), "
			  "cannot configure TPID monitor",
			  m_video_pid,
			  m_audio_pid);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	XDEBUG_TRACE1_2("Configuring TPID monitoring, "
			"chunk input fd %d, pid %d",
			m_chunk_input_fd,
			m_selected_tpid_monitor_pid);
	CDISERVER_ConfigChunkInputTpidMonitor(
	    m_chunk_input_fd,
	    m_selected_tpid_monitor_pid,
	    ChunkInputTPMonitorConfigCallback,
	    this);
    }


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	callback((ITEM*)p_user_data,
		 ms_status);
    }
}

void DISPLAY_FILTER::ConfigureClockSyncJitterWithoutESFilterReset(
    XCONNECTION                     connection,
    STREAMING_MODE                  streaming_mode,
    void*                           user_data,
    CONFIGURE_JITTER_CALLBACK       callback)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureClockSyncJitterWithoutESFilterReset");
    XDEBUG_TRACE1_0("In");
    MS_STATUS           ms_status      = MS_STATUS_OK;

    ms_status = PrepareForClockSyncSet(streaming_mode,
				       user_data,
                                       callback);
    if(ms_status == MS_STATUS_OK)
    {
/* Call CDI to configure clock sync's mode and jitter */
	CDISERVER_ClockSyncConfigurePcrModeWithoutResetESFilter(connection,
								m_clock_sync_fd,
								CLOCK_SYNC_PCRMODE_HIGH_JITTER,
								m_jitter_set_in_clocksync,
								streaming_mode,
								ClockSyncConfigPcrCallback,
								this);
    }
    else
    {
        /*@hack: return OK anyway */
        ms_status = MS_STATUS_OK;
        if (callback != 0)
        {
            callback(user_data,
                     ms_status,m_jitter_set_in_clocksync);
        }
    }

}


void DISPLAY_FILTER::ConfigureClockSyncJitterWithESFilterReset(
    XCONNECTION connection,
    STREAMING_MODE  streaming_mode,
    void*           user_data,
    CONFIGURE_JITTER_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureClockSyncJitterWithESFilterReset");
    STREAMING_TYPE 	streaming_type = 0x0;
    MS_STATUS           ms_status      = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");


    if (HAS_VIDEO_COMPONENT(this) == XTRUE)
    {
	XDEBUG_TRACE1_0("The stream includes video. Stop-start the relevant ES filter");
	streaming_type |= STREAMING_TYPE_VIDEO;
    }

    /* Note: The AUDIO ES filter will be disabled in trickmode speeds */
    if ((HAS_AUDIO_COMPONENT(this) == XTRUE) &&
	((m_current_speed.is_key_frame == XFALSE) && (m_current_speed.is_reverse_blocks == XFALSE)))
    {
	XDEBUG_TRACE1_0("The stream includes audio. Stop-start the relevant ES filter");
	streaming_type |= STREAMING_TYPE_AUDIO;
    }

    ms_status = PrepareForClockSyncSet(streaming_mode,
				       user_data,
				       callback);
    if(ms_status == MS_STATUS_OK)
    {
	/* Call CDI to configure clock sync's mode and jitter */
	CDISERVER_ClockSyncConfigurePcrMode(connection,
					    m_clock_sync_fd,
					    CLOCK_SYNC_PCRMODE_HIGH_JITTER,
					    m_jitter_set_in_clocksync,
					    streaming_mode,
					    streaming_type,
					    ClockSyncConfigPcrCallback,
					    this);
    }
    else
    {
	/*@hack: return OK anyway */
	ms_status = MS_STATUS_OK;
	if (callback != 0)
	{
	    callback(user_data,
		     ms_status,m_jitter_set_in_clocksync);
	}
    }


}

/*---------------------------------------------------------------------------*/
MS_STATUS DISPLAY_FILTER::PrepareForClockSyncSet(
    _in_ STREAMING_MODE                  streaming_mode,
    _in_ void*                           user_data,
    _in_ CONFIGURE_JITTER_CALLBACK       callback)


/*!<
  \Description: Configure the clock-sync jitter tolerance
  \Parameters:
  \- jitter_tolerance : the jitter value in milliseconds. If this value is greater than JitterToleranceMax value,
  which is part of clock-sync capabilities, that JitterToleranceMax will be used instead.
  If the pcr-mode is not HIGH_JITTER, the jitter_tolerance will be ignored.
  \- callback : to be called when the operation is done.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForClockSyncSet");

    MS_STATUS           ms_status      = MS_STATUS_OK;
    uint32_t jitter_to_set = 0;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(m_clock_sync_fd != -1);

    m_configure_clock_cb = 0;
    /* check if PCR HIGH_JITTER mode is supported */
    if (m_clock_sync_pcr_modes & CLOCK_SYNC_PCRMODE_HIGH_JITTER)
    {
	/* save the caller's callback */
	m_configure_clock_cb = callback;
	m_configure_clock_user_data = user_data;
	/*@hack if the given tollerance is 0 it meens infinity  */
	if(MaxClockSyncJitter == 0)
	{
	    XDEBUG_TRACE1_1("setting clock sync jitter to the maximum allowed by the device = %d",m_clock_sync_max_jitter);
	    jitter_to_set = m_clock_sync_max_jitter;
	}
	/* If the requested jitter is greater than max jitter allowed - set max jitter instead */
	else if (MaxClockSyncJitter > m_clock_sync_max_jitter)
	{
	    XDEBUG_TRACE1_2("the requested jitter %d is greater than max_jitter allowed %d, setting max jitter",
			    MaxClockSyncJitter,
			    m_clock_sync_max_jitter);

	    jitter_to_set = m_clock_sync_max_jitter;
	}
	else
	{
	    jitter_to_set = MaxClockSyncJitter;
	}

        if (streaming_mode == E_STREAMING_MODE_PLAYBACK)
        {
            XDEBUG_TRACE1_0("In playback mode, overriding jitter to zero");
            jitter_to_set = 0;
        }

	/*set the jitter we are about to set in order to use later [send to the server]  */
	m_jitter_set_in_clocksync = jitter_to_set;
    }
    else
    {
	XDEBUG_WARN1_0("HIGH-JITTER PCR MODE IS NOT SUPPORTED IN DRIVERS!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleResolveVideoDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_VIDEO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveVideoDecoderJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_VIDEO_DECODER };

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_VIDEO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		p_display->m_p_item_running_jobs->GetXconnection(),
		devs,
		1,
		p_display,
		ResolveVideoDecoderCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("Resolve devices does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandlePrepareVideoDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_VIDEO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareVideoDecoderJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    int fd;
    DISPLAY_STEP_EVENT   step_event;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_VIDEO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* if we are in audio trick modes, then adding video moves to I-frame trick modes.
	       in that case we should wait for video to be enabled before starting the step fsm
	       this is an unsual case but happened in the past with old SHIM */
	    if (p_display->m_current_speed.is_key_frame && p_display->m_is_audio_enabled)
	    {
		XDEBUG_TRACE1_0("stopping step FSM");
		XDEBUG_WARN1_0("This is strange. Is the high level sequence OK?");
		step_event.type = E_DISPLAY_STEP_EV_STOP;
		p_display->StepFsm(step_event);
	    }

	    XDEBUG_TRACE2_1(
		"Requesting CDIServer to prepare the video decoder, "
		"with encoding: %s.",
		(p_display->m_video_encoding_type ==
		 E_ITEM_VIDEO_ENCODING_TYPE_MPEG2) ?
		"MPEG2" : "MPEG4");

	    CDISERVER_PrepareVideoDecoder(
		p_display->m_p_item_running_jobs->GetXconnection() ,
		p_display->m_video_decoder_dev_name,
		p_display->m_video_encoding_type,
		MSFeatureCdiIssue8Support,
		PrepareVideoDecoderCallback,
		p_display);
	    break;

	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_0("Asking CDIServer to terminate video decoder");

	    /* store the video decoder fd since we are about to invalidate it */
	    fd = p_display->m_video_decoder_fd;

	    /*
	      invalidate the video decoder fd to mark that video decoder
	      is no longer avaiable. This will make sure that display chunk
	      will not issue calls to the video decoder any more.
	      For example, as long as the video decoder fd is valid, the
	      monitor fsm may issues calls to the video decoder to check its
	      rate buffer level. Since we terminate the video decoder, we must
	      not issue such a call to the video decoder
	    */
	    p_display->m_video_decoder_fd = -1;

	    /* ask video decoder to terminate the video decoder */
	    CDISERVER_TerminateVideoDecoder(
		p_display->m_p_item_running_jobs->GetXconnection() ,
		XFALSE, /* video decoder should have been stopped already */
		fd,
		p_display->m_is_video_decoder_support_enhanced_modes,
		TerminateVideoDecoderCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleStartVideoESFilterJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_VIDEO_ES_FILTER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartVideoESFilterJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_VIDEO_ES_FILTER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* call the start video ES filter via the CDI server */
	    CDISERVER_StartVideoESFilter(
		p_display->m_p_item_running_jobs->GetXconnection(),
		PrepareVideoESFilterCallback,
		p_display);
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* call the start video ES filter via the CDI server */
	    CDISERVER_StopVideoESFilter(
		p_display->m_p_item_running_jobs->GetXconnection(),
		TermVideoESFilterCallback,
		p_display);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleUpdateTpidMonitoringJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_UPDATE_TPID_MONITORING job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateTpidMonitoringJob");

    DISPLAY_FILTER      *p_display          = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS           ms_status        = MS_STATUS_OK;
    uint32_t            new_selected_pid = MS_INVALID_PID;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(job_id == MS_JOB_ID_UPDATE_TPID_MONITORING);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_display->m_selected_tpid_monitor_pid == MS_INVALID_PID)
	    {
		/* It is normal for this job to occur when Configure is called before Run,
		 * but we have nothing to do in this case */
		XDEBUG_TRACE1_0("Got UPDATE_TPID_MONITORING before CONFIGURE_TPID_MONITOR, ignoring");
		p_display->NotifyJobDone(job_id, MS_STATUS_OK);
	    }
	    else
	    {
		/* select new PID for TPID monitoring */
		if (p_display->m_video_pid != MS_INVALID_PID)
		{
		    new_selected_pid = p_display->m_video_pid;
		}
		else
		{
		    new_selected_pid = p_display->m_audio_pid;
		}

		if (new_selected_pid == MS_INVALID_PID)
		{
		    XDEBUG_ERR1_3("Invalid PID (%d,%d, selected %d), "
				  "cannot update TPID monitor",
				  p_display->m_video_pid,
				  p_display->m_audio_pid,
				  new_selected_pid);
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}

		/* Do we have a new TPID to monitor? */
		if (new_selected_pid != p_display->m_selected_tpid_monitor_pid)
		{
		    /* Update TPID monitoring */
		    XDEBUG_TRACE1_3("Updating TPID monitoring, "
				    "chunk input fd %d, old pid %d new pid %d",
				    p_display->m_chunk_input_fd,
				    p_display->m_selected_tpid_monitor_pid,
				    new_selected_pid);

		    p_display->m_selected_tpid_monitor_pid = new_selected_pid;

		    CDISERVER_ConfigChunkInputTpidMonitor(
                        p_display->m_chunk_input_fd,
			p_display->m_selected_tpid_monitor_pid,
                        ChunkInputTPMonitorUpdateCallback,
                        p_display);
		}
		else
		{
		    XDEBUG_WARN1_0("Nothing to update.");
		    p_display->NotifyJobDone(job_id, MS_STATUS_OK);
		}
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("Unexpected UNDO on UPDATE_TPID_MONITORING!!");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        p_display->NotifyJobDone(job_id, ms_status);
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleStartVideoDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_VIDEO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartVideoDecoderJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    DISPLAY_STEP_EVENT   step_event;

    MS_ASSERT(job_id == MS_JOB_ID_START_VIDEO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_display->m_video_decoder_fd != -1)
	    {
		/* same speed - enable video */
		p_display->UpdateAvDevicesStatus(
		    p_display->m_p_item_running_jobs->GetXconnection(),
		    p_display->m_current_speed.is_key_frame,
						 p_display->m_current_speed.is_reverse_blocks,
						 p_display->m_current_speed.decoding_speed,
						 p_display->m_current_speed.step_interval,
						 XTRUE,
						 p_display->m_is_audio_enabled);

		/* if we are in trick modes - then enabling video should start the step fsm */
		if (p_display->m_current_speed.is_key_frame)
		{
		    XDEBUG_TRACE1_0("starting step FSM");
		    step_event.type = E_DISPLAY_STEP_EV_START;
		    step_event.u.step_start_data.step_interval =
			p_display->m_current_speed.step_interval;
		    p_display->StepFsm(step_event);
		}

		/* send job done */
		p_display->NotifyJobDone(MS_JOB_ID_START_VIDEO_DECODER,
					 MS_STATUS_OK);
	    }
	    else
	    {
		/* send job error */
		MS_ASSERT_ZERO("Does not have a valid video decoder handle yet");

		p_display->NotifyJobDone(MS_JOB_ID_START_VIDEO_DECODER,
					 MS_STATUS_NOT_ALLOWED);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* if we are in I-frame trick modes, then disabling the video should stop the step fsm */
	    if (p_display->m_current_speed.is_key_frame)
	    {
		XDEBUG_TRACE1_0("stopping step FSM");
		step_event.type = E_DISPLAY_STEP_EV_STOP;
		p_display->StepFsm(step_event);
	    }

	    /* same speed - disable video */
	    p_display->UpdateAvDevicesStatus(
		p_display->m_p_item_running_jobs->GetXconnection(),
		p_display->m_current_speed.is_key_frame,
					     p_display->m_current_speed.is_reverse_blocks,
					     p_display->m_current_speed.decoding_speed,
					     p_display->m_current_speed.step_interval,
					     XFALSE,
					     p_display->m_is_audio_enabled);

	    /* send job undone */
	    p_display->NotifyJobUndone(MS_JOB_ID_START_VIDEO_DECODER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleResolveAudioDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_AUDIO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveAudioDecoderJob");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_AUDIO_DECODER };

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_AUDIO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		p_display->m_p_item_running_jobs->GetXconnection(),
		devs,
		1,
		p_display,
		ResolveAudioDecoderCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("Resolve devices does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandlePrepareAudioDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_AUDIO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareAudioDecoderJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    int fd;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_AUDIO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE2_0("Requesting CDIServer to prepare the audio decoder");
	    CDISERVER_PrepareAudioDecoder(
		p_display->m_p_item_running_jobs->GetXconnection(),
		p_display->m_audio_decoder_dev_name,
		PrepareAudioDecoderCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE2_0("Asking CDIServer to terminate audio decoder");

	    /* store the audio decoder fd since we are about to invalidate it */
	    fd = p_display->m_audio_decoder_fd;

	    /*
	      invalidate the audio decoder fd to mark that audio decoder
	      is no longer avaiable. This will make sure that display chunk
	      will not issue calls to the audio decoder any more.
	      For example, as long as the audio decoder fd is valid, the
	      monitor fsm may issues calls to the audio decoder to check its
	      rate buffer level. Since we terminate the audio decoder, we must
	      not issue such a call to the audio decoder
	    */
	    p_display->m_audio_decoder_fd = -1;

	    CDISERVER_TerminateAudioDecoder(
		p_display->m_p_item_running_jobs->GetXconnection(),
		XFALSE, /* audio decoder should not be running -
			   TODO: remove this flag from prototype */
		fd,
		TerminateAudioDecoderCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FlushRateBuffers(void           		*p_user_data,
				      FLUSH_RATE_BUFFERS_CB 	 cb_func)
/*!<`
  \Description: Flushing the rate buffers
  \Parameters:
  \- p_user_data : Pointer to user data of the caller to be return in the 'done' callback.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FlushRateBuffers");

    XDEBUG_TRACE1_0("flushing the rate buffer");

    XBOOL 	is_video_decoder_running   = XFALSE;
    XBOOL 	is_video_ES_filter_running = XFALSE;
    XBOOL 	is_audio_decoder_running   = XFALSE;
    XBOOL 	is_audio_ES_filter_running = XFALSE;
    XBOOL 	is_audio_discard_enabled   = XFALSE;

    if (m_flush_rate_buffer_caller_info.callback != NULL)
    {
	MS_ASSERT_ZERO("more then one active flush rate buffers request is not expected");
    }

    /* sanity check that the given CB is not null */
    MS_ASSERT(cb_func != NULL);

    /* saving the caller data to be used once 'done CB' is called by cdi_server */
    m_flush_rate_buffer_caller_info.p_user_data = p_user_data;
    m_flush_rate_buffer_caller_info.callback = cb_func;

    /* flush rate buffer is not allowed if the decoder is not in Stop mode
       so before flushing the rate buffers we're checking what is the status of the decoders
       to let the CDI serever know if it needs to stop the decoder before flushing */
    ResolveAvDevicesStatus(
	HAS_VIDEO_COMPONENT(this),
	HAS_AUDIO_COMPONENT(this),
	m_current_speed.is_key_frame,
	m_current_speed.decoding_speed,
	m_current_speed.step_interval,
	m_is_video_enabled,
	m_is_audio_enabled,
	&is_video_decoder_running,
	&is_video_ES_filter_running,
	&is_audio_decoder_running,
	&is_audio_ES_filter_running,
	&is_audio_discard_enabled);

    XDEBUG_TRACE1_0("calling cdi server to flush rate buffers");
    CDISERVER_EmptyBuffers(m_p_item_running_jobs->GetXconnection(),
			   HAS_VIDEO_COMPONENT(this),
			   is_video_decoder_running,
			   m_video_decoder_fd,
			   HAS_AUDIO_COMPONENT(this),
			   is_audio_decoder_running,
			   m_audio_decoder_fd,
			   XFALSE, /* empty subtitles rate buffer*/
			   XFALSE /* stop_subtitles_decoder  */,
			   -1, /* subtitles_decoder_fd  */
			   FlushRateBuffersCallback,
			   this);
    return;

}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::FlushRateBuffersCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlushRateBuffersCallback");

    DISPLAY_FILTER  *p_display = (DISPLAY_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_BUFFERS_EMPTIED:
	    if(p_display->m_flush_rate_buffer_caller_info.callback != NULL)
	    {
		p_display->m_flush_rate_buffer_caller_info.callback(p_display->m_flush_rate_buffer_caller_info.p_user_data,
								    p_data->ms_status);
	    }
	    else
	    {
		MS_ASSERT_ZERO("flush rate buffers callback is nul!!!");
	    }
	    break;
        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

    /* clearing the CB and user data for next use*/
    p_display->m_flush_rate_buffer_caller_info.callback    = NULL;
    p_display->m_flush_rate_buffer_caller_info.p_user_data = NULL;

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleStartAudioESFilterJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_AUDIO_ES_FILTER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartAudioESFilterJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_AUDIO_ES_FILTER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* call the start audio ES filter via the CDI server */
	    CDISERVER_StartAudioESFilter(
		p_display->m_p_item_running_jobs->GetXconnection(),
		PrepareAudioESFilterCallback,
		p_display);
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* call the start audio ES filter via the CDI server */
	    CDISERVER_StopAudioESFilter(
		p_display->m_p_item_running_jobs->GetXconnection(),
		TermAudioESFilterCallback,
		p_display);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleStartAudioDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_START_AUDIO_DECODER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartAudioDecoderJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    DISPLAY_STEP_EVENT   step_event;

    MS_ASSERT(job_id == MS_JOB_ID_START_AUDIO_DECODER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_display->m_audio_decoder_fd != -1)
	    {
		/* same speed - enable audio */
		p_display->UpdateAvDevicesStatus(
		p_display->m_p_item_running_jobs->GetXconnection(),
		    p_display->m_current_speed.is_key_frame,
						 p_display->m_current_speed.is_reverse_blocks,
						 p_display->m_current_speed.decoding_speed,
						 p_display->m_current_speed.step_interval,
						 p_display->m_is_video_enabled,
						 XTRUE);

		/* if we are in audio trick modes, then enabling audio shouls start ths step fsm */
		if (p_display->m_current_speed.is_key_frame && !HAS_VIDEO_COMPONENT(p_display))
		{
		    XDEBUG_TRACE1_0("starting step FSM");
		    step_event.type = E_DISPLAY_STEP_EV_START;
		    step_event.u.step_start_data.step_interval =
			p_display->m_current_speed.step_interval;
		    p_display->StepFsm(step_event);
		}

		/* send job done */
		p_display->NotifyJobDone(MS_JOB_ID_START_AUDIO_DECODER,
					 MS_STATUS_OK);
	    }
	    else
	    {
		/* send job error */
		MS_ASSERT_ZERO("Does not have a valid audio decoder handle yet");

		p_display->NotifyJobDone(MS_JOB_ID_START_AUDIO_DECODER,
					 MS_STATUS_NOT_ALLOWED);
	    }
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* if we are in audio trick modes, then disabling audio should stop the step fsm */
	    if (p_display->m_current_speed.is_key_frame && !HAS_VIDEO_COMPONENT(p_display))
	    {
		XDEBUG_TRACE1_0("stopping step FSM");
		step_event.type = E_DISPLAY_STEP_EV_STOP;
		p_display->StepFsm(step_event);
	    }

	    /* disable audio - no change in speed or video*/
	    p_display->UpdateAvDevicesStatus(
		p_display->m_p_item_running_jobs->GetXconnection(),
		p_display->m_current_speed.is_key_frame,
					     p_display->m_current_speed.is_reverse_blocks,
					     p_display->m_current_speed.decoding_speed,
					     p_display->m_current_speed.step_interval,
					     p_display->m_is_video_enabled,
					     XFALSE);
	    p_display->NotifyJobUndone(MS_JOB_ID_START_AUDIO_DECODER);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleResolveClockSyncJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_CLOCK_SYNC job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveClockSyncJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CLOCK_SYNC };

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_CLOCK_SYNC);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		p_display->m_p_item_running_jobs->GetXconnection(),
		devs,
		1,
		p_display,
		ResolveClockSyncCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("Resolve devices does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandlePrepareClockSyncJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_CLOCK_SYNC job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareClockSyncJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_CLOCK_SYNC);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE2_0("Requesting CDIServer to prepare the clock sync");
	    CDISERVER_PrepareClockSync(
		p_display->m_p_item_running_jobs->GetXconnection(),
		p_display->m_clock_sync_dev_name,
		PrepareClockSyncCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE2_0("Asking CDIServer to terminate clock sync");
	    CDISERVER_TerminateClockSync(
		p_display->m_p_item_running_jobs->GetXconnection(),
		p_display->m_clock_sync_fd,
		TerminateClockSyncCallback,
		p_display);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::HandleEnableJitterBufferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_ENABLE_DISPLAY_JITTER_BUFFFER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEnableJitterBufferJob");
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_ENABLE_DISPLAY_JITTER_BUFFFER);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    XDEBUG_TRACE1_0("enabled display jitter buffer (used for client_vod)");
    /* raise flag, so jitter bufferig will be done */
    p_display->m_enable_jitter_buffer = XTRUE;

    /* send job done */
    p_display->NotifyJobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::cdiserver_ctx_StepToNextIframe(
    _in_ void   *p_user_data)
/*!<
  \Description: Called for each step
  NOTE: This function is called from the cdiserver context.
  \Parameters:
  \- p_user_data : Pointer to this display filter (needs casting).
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("cdiserver_ctx_StepToNextIframe");

    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
    int res;
    int events;

    if (p_display->m_video_decoder_fd == -1)
    {
	XDEBUG_ERR1_1("invalid video decoder fd (%d)",
		      p_display->m_video_decoder_fd);
	MS_ASSERT_ZERO("cdi server: StepToNextIframe: invalid video decoder fd");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }


    /* if we want to wait for frame decoded events, poll on the device */
    if (MSFeatureUseVideoDecoderEvents == XTRUE)
    {

#if defined (MS_POLLING_VIDEO_DECODER)
	/* get decoder events, to clean frame-presented from previous steps */
	XDEBUG_TRACE2_0("getting decoder events, to clean them");
	if (((res = MS_CDI_PROXY_ioctl_wait(m_current_xcon,
					    p_display->m_video_decoder_fd,
					    VIDEO_DECODER_GET_EVENTS,
					    &events)) == 0))
	{
	    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED))
	    {
		XDEBUG_TRACE1_0("before step, got OLD frame decoded event\n");
	    }
	}
#else /* we poll via cdi proxy */
	/* clean the events via CDI_proxy */
	XDEBUG_TRACE1_0("asking cdi_proxy to clean events");
	if ((res = MS_CDI_PROXY_CleanEvents(p_display->m_video_decoder_fd, &events)) != 0)
	{
	    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED))
	    {
		XDEBUG_TRACE1_0("before step, got OLD frame decoded event\n");
	    }
	}

	/* request cdi_proxy to poll on events.
	   NOTE: EVENTMGR::Register (the equivalent call) is not
	   done from this function as it has to be done on the eventmgr
	   context */
	XDEBUG_TRACE1_0("asking cdi_proxy to activate monitor");
	if ((res = MS_CDI_PROXY_ActivateMonitor(p_display->m_video_decoder_fd)) != 0)
	{
	    XDEBUG_ERR1_1("activating cdi proxy monitor failed, res = %d", res);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
#endif /* defined (MS_POLLING_VIDEO_DECODER) */

    } /* MSFeatureUseVideoDecoderEvents == XTRUE */

    XDEBUG_TRACE1_1("Stepping at time %u", MS_PORT_GetTimeInMilli());
    res =  MS_CDI_PROXY_Step(p_display->m_current_xcon,
			     p_display->m_video_decoder_fd,
			     (void*)VIDEO_DECODER_NEXT_I_FRAME,
			     p_display,
	                     &p_display->m_step_monitor_id);
    if(res != 0 )
    {
        XDEBUG_ERR1_3("stepping video_decoder %d failed, res = %d errno string = %s",
                      p_display->m_video_decoder_fd, res, strerror(errno));
        XERR_RAISE(ms_status,
                   MS_STATUS_DECODERS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_2("stepped video decoder %d m_monitor_handle = %d",
			p_display->m_video_decoder_fd,
			p_display->m_step_monitor_id);
    }
XDEBUG_EXIT_POINT:
    return;
}


/* if we are running in an environment where the cdi_proxy can't poll on events
   for us, we do it ourselves */
#if defined (MS_POLLING_VIDEO_DECODER)
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::no_cdiproxy_VideoDecoderEventHandler (EVENTMGR::NFY_DATA data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("no_cdiproxy_VideoDecoderEventHandler ");

    MS_STATUS        status = MS_STATUS_OK;
    DISPLAY_FILTER   *p_display = XNULL;

    XDEBUG_TRACE3_0("IN");

    if (data.type == E_EVENTMGR::NFY_TYPE_EVENT_OCCURED)
    {
	/* verify that indeed an event occured */
        MS_XERR_AB(data.data.event_occured_data.fd != -1);
	if (data.data.event_occured_data.fd == -1)
	{
	    /* do we really want a FatalError on this one? */
	    XERR_RAISE(status,MS_STATUS_ERROR);
	}

	/* get a pointer to this display */
        p_display = (DISPLAY_FILTER*)data.data.event_occured_data.p_user_data;

	/* Mark that we are unregistered, in case cancel job is requested
	   before we re-register */
	p_display->m_video_decoder_event_reg_handle = 0;

	/* problem is: we might have already started the Unregister,
	   and then a notification arrived (this is more likely to happen if we
	   reported FatalError and started to be cancelled, in the middle of streaming).
	   In this case we might go on and re-register incorrectly here,
	   on an event arriving instead of unregistration event.
	   So we have to refer to an event as Unregistration after we
	   started the Unregister. */
	if (p_display->m_register_video_decoder_events == XFALSE)
	{
	    XDEBUG_TRACE2_0("display chunk is unregistered to decoder events");
	}
	else
	{
	    CDISERVER_GetVideoDecoderEvents(m_current_xcon,
					    p_display->m_video_decoder_fd,
					    no_cdiproxy_GetVideoDecoderEventsCallback,
					    p_display);
	}
    }
    else
    {
	MS_ASSERT(data.type == E_EVENTMGR::NFY_TYPE_REGISTRATION_CANCELED);
	/* get a pointer to this display */
	p_display = (DISPLAY_FILTER*)data.data.registration_cancel_data.p_user_data;

	XDEBUG_TRACE1_0("display chunk canceled registration to video decoder events");
    }


XDEBUG_EXIT_POINT:
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::no_cdiproxy_GetVideoDecoderEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the video decoder device
  \Parameters:
  \- p_data : results of the event the occured on the video decoder device.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("no_cdiproxy_GetVideoDecoderEventsCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    int                  events;
    DISPLAY_STEP_EVENT   step_event;
    DISPLAY_DECODER_MONITOR_EVENT decoder_monitor_event;
    int real_video_decoder_fd = p_display->m_video_decoder_fd;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_VIDEO_DECODER_EVENT:

	    /* register for events again */
	    if ((p_display->m_register_video_decoder_events == XTRUE) &&
		(p_display->m_video_decoder_event_reg_handle == 0))
	    {
		/* translating the video decoder fd received from cdi proxy to real fd */
		if (MS_CDI_PROXY_GetRealFD (p_display->m_video_decoder_fd,
					    &real_video_decoder_fd) == -1)
		{
		    XDEBUG_ERR1_1("getFD for video decoder (fd=%d) failed",
				  p_display->m_video_decoder_fd);
		    MS_XERR_AB(XFALSE);
		}
		else
		{
		    XDEBUG_TRACE1_2("video decoder getFD for cdip_fd=%d successfull, "
				    "fd = %d\n",p_display->m_video_decoder_fd, real_video_decoder_fd);
		}

		/* reregister for the events */
		XDEBUG_TRACE1_1("Re-Registering for video decoder events on "
				"video decoder %d", real_video_decoder_fd);

		/* register to poll again.
		   NOTE: cdi_proxy ActivateMonitor (the equivalent call) is not
		   done from this function as it has to be done on the cdiserver
		   context */
		EVENTMGR::RegisterEventNfyFunc(
		    no_cdiproxy_VideoDecoderEventHandler,
		    real_video_decoder_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_display,
		    &p_display->m_video_decoder_event_reg_handle);
	    }

	    /* make sure CDI did not return error status. no error handling,
	       as we can run without FP event (step timeout instead). */
	    XERR_GO(p_data->ms_status == MS_STATUS_OK);

	    /* get the events that occured */
	    events = p_data->data.decoder_events_data.events;

	    /* validate that the event that we expected arrived */
	    XDEBUG_TRACE1_3("events=%x, frame decoded=%s, no frame to present=%s",
			    events,
			    XBOOL_TO_STRING(
				XBOOLIFY(events &
					 VIDEO_DECODER_EVENT_FRAME_DECODED)),
			    XBOOL_TO_STRING(
				XBOOLIFY(events &
					 VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT)));

	    /* if we got a frame decoded event, raise it to the STEP fsm */
	    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED))
	    {
		/* fire a frame decoded event to step fsm */
		step_event.type = E_DISPLAY_STEP_EV_FRAME_DECODED;
		p_display->StepFsm(step_event);
	    }

	    /* if we got a no frame to present event */
	    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT))
	    {
		XDEBUG_TRACE1_0("got NO_FRAME_TO_PRESENT event from the drivers");
		/* fire a finished consume data event to the decoder monitor fsm */
		decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED;
		p_display->DecoderMonitorFsm(&decoder_monitor_event);
	    }

	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }

XDEBUG_EXIT_POINT:

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::no_cdiproxy_AudioDecoderEventHandler (EVENTMGR::NFY_DATA data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("no_cdiproxy_AudioDecoderEventHandler");

    MS_STATUS        status = MS_STATUS_OK;
    DISPLAY_FILTER   *p_display = XNULL;

    XDEBUG_TRACE3_0("IN");

    if (data.type == E_EVENTMGR::NFY_TYPE_EVENT_OCCURED)
    {
	/* verify that indeed an event occured */
        MS_XERR_AB(data.data.event_occured_data.fd != -1);
	if (data.data.event_occured_data.fd == -1)
	{
	    /* do we really want a FatalError on this one? */
	    XERR_RAISE(status,MS_STATUS_ERROR);
	}

	/* get a pointer to this display */
        p_display = (DISPLAY_FILTER*)data.data.event_occured_data.p_user_data;

	/* Mark that we are unregistered, in case cancel job is requested
	   before we re-register */
	p_display->m_audio_decoder_event_reg_handle = 0;

	/* problem is: we might have already started the Unregister,
	   and then a notification arrived (this is more likely to happen if we
	   reported FatalError and started to be cancelled, in the middle of streaming).
	   In this case we might go on and re-register incorrectly here,
	   on an event arriving instead of unregistration event.
	   So we have to refer to an event as Unregistration after we
	   started the Unregister. */
	if (p_display->m_register_audio_decoder_events == XFALSE)
	{
	    XDEBUG_TRACE2_0("display chunk is unregistered to audio decoder events");
	}
	else
	{
	    CDISERVER_GetAudioDecoderEvents(m_current_xcon,
					    p_display->m_audio_decoder_fd,
					    no_cdiproxy_GetAudioDecoderEventsCallback,
					    p_display);
	}
    }
    else
    {
	MS_ASSERT(data.type == E_EVENTMGR::NFY_TYPE_REGISTRATION_CANCELED);
	/* get a pointer to this display */
	p_display = (DISPLAY_FILTER*)data.data.registration_cancel_data.p_user_data;

	XDEBUG_TRACE1_0("display chunk canceled registration to audio decoder events");
    }
XDEBUG_EXIT_POINT:
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::no_cdiproxy_GetAudioDecoderEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the video decoder device
  \Parameters:
  \- p_data : results of the event the occured on the video decoder device.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("no_cdiproxy_GetAudioDecoderEventsCallback");

    DISPLAY_FILTER       *p_display = (DISPLAY_FILTER*)p_data->p_user_data;
    int                  events;
    DISPLAY_DECODER_MONITOR_EVENT decoder_monitor_event;
    int real_audio_decoder_fd = p_display->m_audio_decoder_fd;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_AUDIO_DECODER_EVENT:

	    /* register for events again */
	    if ((p_display->m_register_audio_decoder_events == XTRUE) &&
		(p_display->m_audio_decoder_event_reg_handle == 0))
	    {
		/* translating the video decoder fd received from cdi proxy to real fd */
		if (MS_CDI_PROXY_GetRealFD (p_display->m_audio_decoder_fd,
					    &real_audio_decoder_fd) == -1)
		{
		    XDEBUG_ERR1_1("getFD for audio decoder (fd=%d) failed",
				  p_display->m_audio_decoder_fd);
		    MS_XERR_AB(XFALSE);
		}
		else
		{
		    XDEBUG_TRACE1_2("audio decoder getFD for cdip_fd=%d successfull, "
				    "fd = %d\n",
				    p_display->m_audio_decoder_fd,
				    real_audio_decoder_fd);
		}

		/* reregister for the events */
		XDEBUG_TRACE1_1("Re-Registering for audio decoder events on "
				"audio decoder %d",
				real_audio_decoder_fd);

		/* register to poll again.
		   NOTE: cdi_proxy ActivateMonitor (the equivalent call) is not
		   done from this function as it has to be done on the cdiserver
		   context */
		EVENTMGR::RegisterEventNfyFunc(
		    no_cdiproxy_AudioDecoderEventHandler,
		    real_audio_decoder_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_display,
		    &p_display->m_audio_decoder_event_reg_handle);
	    }

	    /* make sure CDI did not return error status. no error handling,
	       as we can run without FP event (step timeout instead). */
	    XERR_GO(p_data->ms_status == MS_STATUS_OK);

	    /* get the events that occured */
	    events = p_data->data.decoder_events_data.events;

	    /* validate that the event that we expected arrived */
	    XDEBUG_TRACE1_2("-MS_DISPLAY- events=%x, no_samples_to_play=%s.",
			    events,
			    XBOOL_TO_STRING(
				XBOOLIFY(events &
					 AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)));

	    /* if we got a no frame to present event */
	    if (XBOOLIFY((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY))

		XDEBUG_TRACE1_0("got NO_SAMPLED_TO_PLAY event from the drivers");
	    /* fire a finished consume data event to the decoder monitor fsm */
	    decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED;
	    p_display->DecoderMonitorFsm(&decoder_monitor_event);
    }

    break;

    default:
	MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	break;

XDEBUG_EXIT_POINT:

	return;
}

#else  /* #if defined (MS_POLLING_VIDEO_DECODER) */

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::cdiproxy_ctx_CdiProxyMonitorCallback(
    int    fd,
    void  *p_user_data,
    int    events,
    int    monitor_handle)
/*!<
  \Description:
  Callback from the cdi proxy when an event has occured on an
  activated monitor
  NOTE: This function is called from the cdiproxy context.
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("cdiproxy_ctx_CdiProxyMonitorCallback");

    /*
      NOTE: This function is being called from the CDI PROXY
      context.
    */
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)p_user_data;

    if (p_display->m_video_decoder_fd == fd)
    {
	VIDEO_DECODER_EVENT_INFO decoder_event_info ;

	decoder_event_info.event = events ;
#ifdef CDI_PROXY_STEP_MONITOR_HACK
	/* ifdefs due to CQ1055551 */
	decoder_event_info.step_monitor_handle = HACK_STEP_MONITOR_HANDLE_FOR_MOR_AND_FOSH;
	XDEBUG_WARN1_1("HACK for MOR/FOSH setting step monitor handle received in frame decoded event to to %u",decoder_event_info.step_monitor_handle);
#else
	decoder_event_info.step_monitor_handle = monitor_handle ;
#endif

	XDEBUG_TRACE1_3("Video decoder events fd = %d, events = %d, "
			"time = %u",
			fd,
			events,
			MS_PORT_GetTimeInMilli());

	EVENTMGR::CallNfyFunc(with_cdiproxy_VideoDecoderEventHandler,
			     p_display,
			     &decoder_event_info,
			     sizeof(decoder_event_info));
    }
    else if (p_display->m_audio_decoder_fd == fd)
    {
	AUDIO_DECODER_EVENT_INFO decoder_event_info ;

	decoder_event_info.event = events ;

	XDEBUG_TRACE1_3("Audio decoder events: fd = %d, "
			"events = %d, time = %u",
			fd,
			events,
			MS_PORT_GetTimeInMilli());

	EVENTMGR::CallNfyFunc(with_cdiproxy_AudioDecoderEventHandler,
			     p_display,
			     &decoder_event_info,
			     sizeof(decoder_event_info));
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	MS_ASSERT_ZERO("Bad user data from cdi proxy - ignoring event");
    }
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::with_cdiproxy_VideoDecoderEventHandler(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: Called by the event manager which continues to process the
  video decoder event on the event manager thread.
  \Parameters:
  \- nfy_data : Contains information passed from the CDI server thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("with_cdiproxy_VideoDecoderEventHandler");

    int                  events;
    uint32_t             step_monitor_handle;
    DISPLAY_STEP_EVENT   step_event;
    DISPLAY_FILTER       *p_display;
    DISPLAY_DECODER_MONITOR_EVENT  decoder_monitor_event;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(VIDEO_DECODER_EVENT_INFO));

    events = (*(VIDEO_DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).event;
    step_monitor_handle =
	(*(VIDEO_DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).step_monitor_handle ;

    /* validate that the event that we expected arrived */
    MS_ASSERT(((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED) ||
	      ((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT));

    XDEBUG_TRACE1_3("events=%x, frame decoded=%s, no_frame_to_present=%s.",
		    events,
		    XBOOL_TO_STRING(
			XBOOLIFY(events &
				 VIDEO_DECODER_EVENT_FRAME_DECODED)),
		    XBOOL_TO_STRING(
			XBOOLIFY(events &
				 VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT)));

    p_display = (DISPLAY_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;

    XDEBUG_TRACE2_2("returned monitor id (%d) existing id : (%d)",
		    step_monitor_handle,
		    p_display->m_step_monitor_id);

    /* if we got a frame decoded event, raise it to the STEP fsm */
    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED))
    {
	if (step_monitor_handle!= p_display->m_step_monitor_id)
	{
	    XDEBUG_TRACE1_2("returned monitor differs from cached one: "
			    "returned (%d) new (%d)",
			    step_monitor_handle,
			    p_display->m_step_monitor_id);
	}
	/* catch a race condition: this frame decode has already been aborted due to
	   an expired timer, but the frame decoded event arrived just before the abort
	   actually took effect; ignore this event. */
	else if (step_monitor_handle == p_display->m_last_cancelled_step_monitor_id)
	{
	    XDEBUG_TRACE1_1("returned monitor (%d) has already been aborted - "
			    "ignoring frame decoded event",
			    step_monitor_handle);
	}
	else /* frame decoded ok - fire a frame decoded event to step fsm */
	{
	    step_event.type = E_DISPLAY_STEP_EV_FRAME_DECODED;
	    p_display->StepFsm(step_event);
	}
    }

    /* if we got a no frame to present event */
    if (XBOOLIFY((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT))
    {
	XDEBUG_TRACE1_0("got NO_FRAME_TO_PRESENT event from the drivers");
	/* fire a finished consume data event to the decoder monitor fsm */
	decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED;
	p_display->DecoderMonitorFsm(&decoder_monitor_event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::with_cdiproxy_AudioDecoderEventHandler(EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: Called by the event manager which continues to process the
  video decoder event on the event manager thread.
  \Parameters:
  \- nfy_data : Contains information passed from the CDI server thread.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("with_cdiproxy_AudioDecoderEventHandler");

    int                  events;
    DISPLAY_FILTER       *p_display;
    DISPLAY_DECODER_MONITOR_EVENT  decoder_monitor_event;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(AUDIO_DECODER_EVENT_INFO));

    events = (*(AUDIO_DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).event;

    /* validate that the event that we expected arrived */
    MS_ASSERT((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);

    XDEBUG_TRACE1_2("events=%x, no_samples_to_play=%s.",
		    events,
		    XBOOL_TO_STRING(
			XBOOLIFY(events &
				 AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)));

    p_display = (DISPLAY_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;

    /* if we got a no frame to present event */
    if (XBOOLIFY((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY))
    {
	XDEBUG_TRACE1_0("got NO_SAMPLES_TO_PLAY event from the drivers");
	/* fire a finished consume data event to the decoder monitor fsm */
	decoder_monitor_event.type = E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED;
	p_display->DecoderMonitorFsm(&decoder_monitor_event);
    }

    return;
}

#endif /* not MS_POLLING_VIDEO_DECODER */


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::UpdateSmoothRewindHeuristicInfo(_in_ DEST_CONTENT_HEADER	 header )
/*!<
  \Description: check if there a need to update the smooth rewind heuristic information.
  according to the conditions below. if so - call SaveInitialInfo.
  \Parameters:
  \- header : dest content header that is being process now.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateSmoothRewindHeuristicInfo");
    XDEBUG_TRACE2_0("-IN-");

    /* if
       1. speed is smooth rewind
       2. haven't found yet the stream start time (from last empty buffer)
       3. the given header contain the end of reverse block
       then -> save info for smooth rewind heuristic. (which always works in background) */
    if ((m_current_speed.is_reverse_blocks == XTRUE) &&
	(m_smooth_rewind_heuristic_info.found_stream_start_time == XFALSE) &&
	(header.is_end_of_reverse_block == XTRUE ))
    {
	XDEBUG_TRACE1_0("found stream start time - save it to initial info");
	SaveInitialInfo(header.last_packet_time_stamp);

	XDEBUG_TRACE1_1("setting m_smooth_rewind_heuristic_info.found_stream_start_time"
			" to true, from %s",
			XBOOL_TO_STRING(m_smooth_rewind_heuristic_info.found_stream_start_time));
	m_smooth_rewind_heuristic_info.found_stream_start_time = XTRUE;
    }
}

/*---------------------------------------------------------------------------*/
inline PTS_SOURCE DISPLAY_FILTER::GetPTSSource()const
{
    PTS_SOURCE    pts_source;
    /* pts from the audio decoder is not supported yet, in future when it will be supported it should be added here */
    if ((m_is_video_decoder_support_pts == XTRUE) &&
	(   (m_is_video_enabled) ||
	    (XTRUE == m_is_in_live_chain))
	)
    {
	pts_source = E_CDISERVER_PTS_SOURCE_VIDEO_DECODER;
    }
    else
    {
	pts_source = E_CDISERVER_PTS_SOURCE_CLOCK_SYNC;
    }
    return  pts_source;


}
/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::SaveInitialInfo(_in_ XI64  		 initial_stream_time64 )
/*!<
  \Description: save the needed information that will be used to the get position heuristic
  for smooth rewind  - system time and stream time.
  stream time is saved from the given time and system time is saved from MS_PORT_GetTimeInMilli.
  \Parameters:
  \- initial_stream_time64 : the time to save as initial_stream_time
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SaveInitialInfo");

    /* save stream initial time */
    m_smooth_rewind_heuristic_info.initial_stream_time = initial_stream_time64;

    /* save system initial time, (must be set after CalculateStreamNewPosition
       becasue it is used in the function) */
    m_smooth_rewind_heuristic_info.initial_system_time = MS_PORT_GetTimeInMilli();

    XDEBUG_TRACE1_3("saved initial info for smooth rewind heuristic: systeam time = %d , stream_time = [%ld,%lu] ",
		   m_smooth_rewind_heuristic_info.initial_system_time,
		   MSUTILS::XI64Hi(&m_smooth_rewind_heuristic_info.initial_stream_time),
		   MSUTILS::XI64Low(&m_smooth_rewind_heuristic_info.initial_stream_time));

    return;
}


/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::CalculateStreamNewPosition(_out_ XI64 			*p_new_time)
/*!<
  \Description: do the actual calculation of the new time position according to the new heuristic
  \Parameters:
  \- p_new_time : will strore the new time position (the result of the calculation).
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateStreamNewPosition");

    int32_t 	rewind_play_time_diff;
    int32_t 	rewind_content_time_diff;
    XI64 	rewind_content_time_diff_64;

    /* calculate new time
       new_time = stream_time - ((MS_PORT_GetTimeInMilli() - initial_system_time) * decoding_speed/1000)
    */

    /* calculate how long we where in smooth rewind */
    rewind_play_time_diff = MS_PORT_GetTimeInMilli() - m_smooth_rewind_heuristic_info.initial_system_time;

    /* calculate the content time of this play time period */
    rewind_content_time_diff = rewind_play_time_diff *
	( ( (-1) * m_current_speed.decoding_speed) / 1000 );

    /* set to XI64 */
    XI64SetLong(&rewind_content_time_diff_64,0, rewind_content_time_diff);

    if (XI64GE(&m_smooth_rewind_heuristic_info.initial_stream_time, &rewind_content_time_diff_64 ))
    {
	/* if (stream time > rewind_content_time_diff_64)  ==> new time is positive */
	/* new_time = stream_time - rewind_content_time_diff */
	XI64Sub(p_new_time, &m_smooth_rewind_heuristic_info.initial_stream_time, &rewind_content_time_diff_64);
    }
    else
    {
	/* if we will do the sub we will get a negative value, instead - set zero */
	*p_new_time = ms_zero64;
	XDEBUG_WARN1_0("stream time is smaller then rewind_content_time_64");
    }

    XDEBUG_TRACE1_8("calculating : system_time = %d, stream_time = [%ld,%lu]"
		   " rewind_play_time_diff = %d, rewind_content_time_diff = %d, speed = %d"
		   " new_time = [%ld,%lu]",
		   m_smooth_rewind_heuristic_info.initial_system_time,
		   MSUTILS::XI64Hi(&m_smooth_rewind_heuristic_info.initial_stream_time),
		   MSUTILS::XI64Low(&m_smooth_rewind_heuristic_info.initial_stream_time),
		   rewind_play_time_diff,
		   rewind_content_time_diff,
		   m_current_speed.decoding_speed,
		   MSUTILS::XI64Hi(p_new_time),
		   MSUTILS::XI64Low(p_new_time) );

    return;
}

void DISPLAY_FILTER::ShouldSetAudioEventsOn(XBOOL should_turn_events_on)
{
    XDEBUG_DEFINE_FUNC_INFO("ShouldSetAudioEventsOn");

    XDEBUG_TRACE1_1("Audio Events should be set %d",should_turn_events_on );
    m_audio_registration_required_by_connection = should_turn_events_on;
}


void DISPLAY_FILTER::SetChunkInputBufferSize(XULONG buffer_size)
{
    XDEBUG_DEFINE_FUNC_INFO("SetChunkInputBufferSize");
    XDEBUG_TRACE1_1("setting m_buffer_size_to_set = %d",buffer_size);
    m_buffer_size_to_set = buffer_size;
}

void DISPLAY_FILTER::SetPartOfLiveChain()
{
    XDEBUG_DEFINE_FUNC_INFO("SetPartOfLiveChain");
    XDEBUG_TRACE1_0("This display filter is going to be a part of Live chain");
    m_is_in_live_chain = XTRUE;
}

void DISPLAY_FILTER::SendEofCmdToDestIfNeeded()
{
	XDEBUG_DEFINE_FUNC_INFO("SendEofCmdToDestIfNeeded");

	/* sending the EOF command to the dest is relevant only when playing from a recording
	   and not when playing from a RB (where more data is expected after EOF */
	if (m_p_attached_dest)
    {

		if(m_was_EOF_sent_to_dest == false)
		{
			CMD eof_cmd;

			eof_cmd.type = E_CMD_TYPE_DEST;

			XDEBUG_WARN1_0("MS_EOF_SRC-Sending SRC_EDGE_OF_FILE command to the dest filter");

			eof_cmd.data.dest_cmd.tag = E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE;
			eof_cmd.data.dest_cmd.data.edge_of_file_info.reset_previous_state = false; /* reset-after-eof is not relevant here */

			m_p_attached_dest->Command( &eof_cmd);
			m_was_EOF_sent_to_dest = true;
		}
		else
		{
			XDEBUG_WARN1_0("MS_EOF_SRC- NOT Sending SRC_EDGE_OF_FILE command to the dest filter as it was sent already");
		}
    }
}

/*---------------------------------------------------------------------------*/
/*                 ToString functions                                        */
/*---------------------------------------------------------------------------*/

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayStateToString(
    _in_ DISPLAY_STATE display_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- display_state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayStateToString");

    switch (display_state)
    {
	case E_DISPLAY_ST_INVALID:
	    return "E_DISPLAY_ST_INVALID";
	case E_DISPLAY_ST_WAIT_READ_Q_EMPTY:
	    return "E_DISPLAY_ST_WAIT_READ_Q_EMPTY";
	case E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q:
	    return "E_DISPLAY_ST_WAIT_READ_CHUNKS_IN_Q";
	case E_DISPLAY_ST_Q_FULL:
	    return "E_DISPLAY_ST_Q_FULL";
	case E_DISPLAY_ST_EMPTYING_Q:
	    return "E_DISPLAY_ST_EMPTYING_Q";
	case E_DISPLAY_ST_EMPTYING_RATE_BUFFERS:
	    return "E_DISPLAY_ST_EMPTYING_RATE_BUFFERS";
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED:
	    return "E_DISPLAY_ST_MAX_I_FRAMES_RELEASED";
	case E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED:
	    return "E_DISPLAY_ST_MAX_I_FRAMES_RELEASED_CC_DELAYED";
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q:
	    return "E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_Q";
	case E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS:
	    return "E_DISPLAY_ST_DVB_I_FRAMES_CLEANUP_EMPTYING_BUFFERS";
	case E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING:
	    return "E_DISPLAY_ST_DVB_I_FRAMES_EMPTYING_BUFFERS_CANCEL_PENDING";
	case E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME:
	    return "E_DISPLAY_ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME";
	case E_DISPLAY_ST_ERROR:
	    return "E_DISPLAY_ST_ERROR";
	case E_DISPLAY_ST_LAST:
	    return "E_DISPLAY_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_STATE to print");
    return "Illegal DISPLAY_STATE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayReadEventTypeToString(
    _in_ DISPLAY_READ_EVENT_TYPE display_read_event_type)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- display_read_event_type
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayReadEventTypeToString");

    switch (display_read_event_type)
    {
	case E_DISPLAY_READ_EV_INVALID:
	    return "E_DISPLAY_READ_EV_INVALID";
	case E_DISPLAY_READ_EV_READ:
	    return "E_DISPLAY_READ_EV_READ";
	case E_DISPLAY_READ_EV_ADD_CHUNK_FAILED:
	    return "E_DISPLAY_READ_EV_ADD_CHUNK_FAILED";
	case E_DISPLAY_READ_EV_COMPLETED:
	    return "E_DISPLAY_READ_EV_COMPLETED";
	case E_DISPLAY_READ_EV_CANCEL_READ:
	    return "E_DISPLAY_READ_EV_CANCEL_READ";
	case E_DISPLAY_READ_EV_Q_EMPTY:
	    return "E_DISPLAY_READ_EV_Q_EMPTY";
	case E_DISPLAY_READ_EV_EMPTY_BUFFERS_COMMAND:
	    return "E_DISPLAY_READ_EV_EMPTY_BUFFERS_COMMAND";
	case E_DISPLAY_READ_EV_EMPTY_BUFFERS_DONE:
	    return "E_DISPLAY_READ_EV_EMPTY_BUFFERS_DONE";
	case E_DISPLAY_READ_EV_SET_SPEED_COMMAND:
	    return "E_DISPLAY_READ_EV_SET_SPEED_COMMAND";
	case E_DISPLAY_READ_EV_STEP_COMPLETED:
	    return "E_DISPLAY_READ_EV_STEP_COMPLETED";
	case E_DISPLAY_READ_EV_LAST:
	    return "E_DISPLAY_READ_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_READ_EVENT_TYPE to print");
    return "Illegal DISPLAY_READ_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayStepStateToString(
    _in_ DISPLAY_STEP_STATE display_step_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- display__state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayStepStateToString");

    switch (display_step_state)
    {
	case E_DISPLAY_STEP_ST_INVALID:
	    return "E_DISPLAY_STEP_ST_INVALID";
	case E_DISPLAY_STEP_ST_IDLE:
	    return "E_DISPLAY_STEP_ST_IDLE";
	case E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME:
	    return "E_DISPLAY_STEP_ST_WAIT_FOR_I_FRAME";
	case E_DISPLAY_STEP_ST_STEPPING:
	    return "E_DISPLAY_STEP_ST_STEPPING";
	case E_DISPLAY_STEP_ST_SLEEPING:
	    return "E_DISPLAY_STEP_ST_SLEEPING";
	case E_DISPLAY_STEP_ST_LAST:
	    return "E_DISPLAY_STEP_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_STATE to print");
    return "Illegal DISPLAY_STATE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayStepEventTypeToString(
    _in_ DISPLAY_STEP_EVENT_TYPE display_step_event_type)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- display_step_event_type
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayStepEventTypeToString");

    switch (display_step_event_type)
    {
	case E_DISPLAY_STEP_EV_INVALID:
	    return "E_DISPLAY_STEP_EV_INVALID";
	case E_DISPLAY_STEP_EV_START:
	    return "E_DISPLAY_STEP_EV_START";
	case E_DISPLAY_STEP_EV_RESET:
	    return "E_DISPLAY_STEP_EV_RESET";
	case E_DISPLAY_STEP_EV_STOP:
	    return "E_DISPLAY_STEP_EV_STOP";
	case E_DISPLAY_STEP_EV_I_FRAME_RELEASED:
	    return "E_DISPLAY_STEP_EV_I_FRAME_RELEASED";
	case E_DISPLAY_STEP_EV_FRAME_DECODED:
	    return "E_DISPLAY_STEP_EV_FRAME_DECODED";
	case E_DISPLAY_STEP_EV_FRAME_DECODED_TIMEOUT:
	    return "E_DISPLAY_STEP_EV_FRAME_DECODED_TIMEOUT";
	case E_DISPLAY_STEP_EV_SLEEP_DONE:
	    return "E_DISPLAY_STEP_EV_SLEEP_DONE";
	case E_DISPLAY_STEP_EV_MISSING_I_FRAME_TIMER_TICK:
	    return "E_DISPLAY_STEP_EV_MISSING_I_FRAME_TIMER_TICK";
	case E_DISPLAY_STEP_EV_LAST:
	    return "E_DISPLAY_STEP_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_STEP_EVENT_TYPE to print");
    return "Illegal DISPLAY_STEP_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayDecoderMonitorStateToString(
    _in_ DISPLAY_DECODER_MONITOR_STATE display_monitor_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- display__state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayDecoderMonitorStateToString");

    switch (display_monitor_state)
    {
	case E_DISPLAY_DECODER_MONITOR_ST_INVALID:
	    return "E_DISPLAY_DECODER_MONITOR_ST_INVALID";
	case E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY:
	    return "E_DISPLAY_DECODER_MONITOR_ST_DECODER_EMPTY";
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH:
	    return "E_DISPLAY_DECODER_MONITOR_ST_WAIT_FOR_SMOOTH";
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH:
	    return "E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH";
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY:
	    return "E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY";
	case E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON:
	    return "E_DISPLAY_DECODER_MONITOR_ST_MONITOR_ON";
	case E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER:
	    return "E_DISPLAY_DECODER_MONITOR_ST_WAIT_TIMER";
	case E_DISPLAY_DECODER_MONITOR_ST_LAST:
	    return "E_DISPLAY_DECODER_MONITOR_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_DECODER_MONITOR_STATE to print");
    return "Illegal DISPLAY_DECODER_MONITOR_STATE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayDecoderMonitorEventTypeToString(
    _in_ DISPLAY_DECODER_MONITOR_EVENT_TYPE display_monitor_event_type)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- display_monitor_event_type
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayDecoderMonitorEventTypeToString");

    switch (display_monitor_event_type)
    {
	case E_DISPLAY_DECODER_MONITOR_EV_INVALID:
	    return "E_DISPLAY_DECODER_MONITOR_EV_INVALID";
	case E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STARTED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STARTED";
	case E_DISPLAY_DECODER_MONITOR_EV_CHUNKS_RELEASED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_CHUNKS_RELEASED";
	case E_DISPLAY_DECODER_MONITOR_EV_Q_EMPTIED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_Q_EMPTIED";
	case E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_EVENT_ARRIVED";
	case E_DISPLAY_DECODER_MONITOR_EV_TIMER_TICKED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_TIMER_TICKED";
	case E_DISPLAY_DECODER_MONITOR_EV_QUREY_LEVEL_TIMER_TICKED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_QUREY_LEVEL_TIMER_TICKED";
	case E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_LEVEL_QUERIED";
	case E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STOPPED:
	    return "E_DISPLAY_DECODER_MONITOR_EV_SMOOTH_STOPPED";
	case E_DISPLAY_DECODER_MONITOR_EV_LAST:
	    return "E_DISPLAY_DECODER_MONITOR_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_DECODER_MONITOR_EVENT_TYPE to print");
    return "Illegal DISPLAY_DECODER_MONITOR_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayJitterEventTypeToString(
    _in_ DISPLAY_JITTER_EVENT_TYPE display_jitter_event_type)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- display_jitter_event_type
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayJitterEventTypeToString");

    switch (display_jitter_event_type)
    {
	case E_DISPLAY_JITTER_EV_INVALID:
	    return "E_DISPLAY_JITTER_EV_INVALID";
	case E_DISPLAY_JITTER_EV_START_DECODER:
	    return "E_DISPLAY_JITTER_EV_START_DECODER";
	case E_DISPLAY_JITTER_EV_STOP_DECODER:
	    return "E_DISPLAY_JITTER_EV_STOP_DECODER";
	case E_DISPLAY_JITTER_EV_TIMER_EXPIRED:
	    return "E_DISPLAY_JITTER_EV_TIMER_EXPIRED";
	case E_DISPLAY_JITTER_EV_EMPTY_BUFFERS:
	    return "E_DISPLAY_JITTER_EV_EMPTY_BUFFERS";
	case E_DISPLAY_JITTER_EV_LAST:
	    return "E_DISPLAY_JITTER_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_JITTER_EVENT_TYPE to print");
    return "Illegal DISPLAY_JITTER_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *DISPLAY_FILTER::DisplayJitterStateToString(
    _in_ DISPLAY_JITTER_STATE display_jitter_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- display__state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayJitterStateToString");

    switch (display_jitter_state)
    {
	case E_DISPLAY_JITTER_ST_INVALID:
	    return "E_DISPLAY_JITTER_ST_INVALID";
	case E_DISPLAY_JITTER_ST_IDLE:
	    return "E_DISPLAY_JITTER_ST_IDLE";
	case E_DISPLAY_JITTER_ST_INITIAL_BUFFERING:
	    return "E_DISPLAY_JITTER_ST_INITIAL_BUFFERING";
	case E_DISPLAY_JITTER_ST_DECODER_RUNNING:
	    return "E_DISPLAY_JITTER_ST_DECODER_RUNNING";
	case E_DISPLAY_JITTER_ST_LAST:
	    return "E_DISPLAY_JITTER_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid JITTER_STATE to print");
    return "Illegal JITTER_STATE";
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::DriverDebugTimerTick(_in_ TIMER_EVENT event,
						 _in_ void *p_timer_owner)
/*!<
  \Description:
  \Parameters:
  \Temporal Properties: Synchronous, short
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    if (event == E_TIMER_EVENT_TICKED)
    {
	CDISERVER_PrintDeviceDebug();

	DriverDebugTimer.Set(DriverDebugFrequency);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DISPLAY_FILTER::PrintReleaseHistory()
{
    XDEBUG_DEFINE_FUNC_INFO("PrintReleaseHistory");

    int i = 0;

    XDEBUG_TRACE1_2("Release History: (speed=%s%d)",
		    (m_current_speed.decoding_speed < 0) ? "REW" : "FF",
		    m_current_speed.decoding_speed);
    XDEBUG_TRACE1_0("--------------------------------------------------------------");
    for (i=0 ; i<MAX_RELEASE_HISTORY; ++i)
    {
	/* print only valid entries */
	if (!XI64Equal(&m_release_history[i].first_packet_number,
		       &ms_max64))
	{
	    XDEBUG_TRACE1_8("i=%d, first_packet_num=[%d, %lu], pts=[%d, %lu], "
			    "chunk_id=%d, discont=%s, xcon=0x%x",
			    i,
			    MSUTILS::XI64Hi(&m_release_history[i].first_packet_number),
			    MSUTILS::XI64Low(&m_release_history[i].first_packet_number),
			    MSUTILS::XI64Hi(&m_release_history[i].pts),
			    MSUTILS::XI64Low(&m_release_history[i].pts),
			    m_release_history[i].chunk_id,
			    XBOOL_TO_STRING(m_release_history[i].is_discontinuity),
			    m_release_history[i].release_xcon);
	}
    }
    XDEBUG_TRACE1_0("--------------------------------------------------------------");

    return;
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


