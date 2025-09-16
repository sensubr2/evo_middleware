/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup decoder_writer decoder_writer
 * @{
 */
/**
 *
 * @file   decoder_writer.c
 * @author Yigal Reiss
 * @date   Sun Jan 16 11:46:10 2011
 *
 * @brief  Implementation of decoder writer filter
 *
 *
 */
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
extern "C"
{
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "graphs.h"

/* project include files */
#include "ms_types.h"
#include "ms_xdebug.h"
#include "device_resolver.h"
#include "ms_cdi_proxy.h"
#include "thread_pool.h"
#include "cdi_server.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "config_mgr.h"
#include "ms_pes_utils.h"
};

#include "memory_mgr.hpp"  /* for memory allocation */
#include "event_mgr.hpp"
#include "item.hpp"
#include "decoder_writer.hpp"
#include "filter.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DecoderWriter_FILE_ID, "DECODER_WRITER");

#define SUBTITLE_SYNC_OFFSET (180000) /* Subtitle sync offset value unit in PTS */

#define DELAY_BETWEEN_WRITES (100000) /* 100 milli */ /* TBD: decide size */

#define MAX_FILE_NAME (64)

#define MS_MSG_START "MS_MSG_START"
#define MS_MSG_END "MS_MSG_END"

#define UNACCOUNTED_FOR_PES_BYTES    (6) /* bytes before and including pes length */

#define FRAME_DECODED_TIMEOUT_MILLI 200  /* taking the worst case of 8 Iframes per second */

#define INVALID_STEP_IFRAME_MONITOR_ID (0xFFFFFFFFu)

/*
Earlier this value was 100 but now moved to 40 because 40 MS is good enough to "decode and present" 1 frame in 25 frame/sec system.
It will help subtitle to sync faster in case of change of period in DASH.
*/
#define CACHE_LAST_DISPLAYED_PTS_TIMEOUT_MILLI 40

#define VIDEO_PROFILE_CHECK_TIMEOUT_MILLI 5

#define INVALID_POSITION   (4294967295)

/* #define INCLUDE_DEBUG_TEXT_IN_CONTENT_DUMP */

static char diagnostics_video_es_file_name[MAX_FILE_NAME];
static char diagnostics_audio_es_file_name[MAX_FILE_NAME];
static char diagnostics_subtitles_es_file_name[MAX_FILE_NAME];

static XULONG diagnostics_video_parse_pes_frequency = 0;
static XULONG diagnostics_audio_parse_pes_frequency = 0;
static XULONG diagnostics_subs_parse_pes_frequency = 0;
static XBOOL DecoderOldModesetForce = XFALSE;
static XBOOL DiscardEOSMarker = XFALSE;
static XBOOL DashPeriodChangeAVSyncHandling = XFALSE;

/*@tbd, when we have trickmode implementation, we will need to propegate the information here...*/
#define NORMAL_SPEED  (1000)
/**
 * @brief Data passed to worker thread with the request to write to the decoder.
 */
struct DECODER_WRITE_DATA
{
    void                       *p_private_data;     /* user data retreurned through the event manager notification mechanism*/

    XBOOL                      *p_stop_sign;        /* This pointer is passed to the worker thread.
                               When set to TRUE, the worker thread should stop the write operation if possible. */

    DEST_PUSH_READ_NEEDED_INFO read_needed_info;    /* Information about the buffers that should be written (read from the source) */

    int                        decoder_fd;          /* file descriptor of the decoder to write into. */

    XCONNECTION                xcon;                /* xconnection to which the request belong */

    FILTER_ROLE                decoder_type;        /* audio, video or subtitles */

    int                        diagnostics_fd;


};

struct DECODER_SERVER_RESPONSE
{
    MS_STATUS   status;        /* MS_STATUS_OK if write completed,
                  MS_STATUS_ERROR if not all bytes were written (except if stop sign was set) */
    XULONG      bytes_written; /* bytes written. May be a positive number even if status is error.  */

    XBOOL       request_was_stopped; /* request was stopped by requestor */

    XBOOL       rate_buffers_are_full; /* used to report that that buffers are full. The decoder writer will still continue to write, but we need to report that buffers are full to allow starting the decoders. */
};

struct HANDLE_PREPARE_REQUEST
{
    char            decoder_dev_name[NDS_MAX_DEV_LENGTH]; /* String containing path to the device */
    int             fd;
    XCONNECTION     xcon;
    int             cdi_encoding_type;
    JOB_OPERATION   operation;     /* operation to perform */
    int32_t         job_id;        /* job to perform */
    FILTER_ROLE     role;
    void           *p_private_data;     /* user data returned through the event manager notification mechanism */
};

struct HANDLE_PREPARE_RESPONSE
{
    int             fd;
    MS_STATUS       status;        /* status of request */
    JOB_OPERATION   operation;     /* operation performed */
    int32_t         job_id;        /* job done or undone */
    uint32_t        generic_features;  /* the generic features received from the decoder capabilities*/
    uint32_t        format_decoding_Modes; /* the format decoding modes received from the decoder capabilities*/
    int             encoding_type;  /* Media codec type */
    uint32_t        caps_version;      /* capability version received from decoder */
    uint32_t        parameter_version; /* parameter version received from decoder */
};

struct STEP_IFRAME_REQUEST
{
    int          video_dcecoder_fd;
    XCONNECTION  xcon;
    void        *p_private_data;    /* user data returned through the event manager notification mechanism */
};

struct DECODER_EVENT_INFO
{
    int event ;
    uint32_t step_monitor_handle;
} VIDEO_DECODER_EVENT_INFO;

/* DecoderRateBufferState structure */
typedef struct DecoderRateBufferState_cdi
{
    size_t  size;
    size_t  currentLevel;
}DecoderRateBufferState;

/* placeholder data struct to hold packets before pushing it to decoders*/
#define MAX_PACKETS  100
VideoDecoderPacketDescriptor g_vid_packet_desc[MAX_PACKETS];
VideoDecoderPacketList g_vid_packet_list;

AudioDecoderPacketDescriptor g_aud_packet_desc[MAX_PACKETS];
AudioDecoderPacketList g_aud_packet_list;
/* 8k buffer to hold 1 Subtitle frame - stitching pes header & data */
static char subtitleDecoderMemory[8 *1024];

/* proc FS debug */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
TIMER  DECODER_WRITER_FILTER::DriverDebugTimer;
XBOOL  DECODER_WRITER_FILTER::DriverDebugIsStarted = XFALSE;
XULONG DECODER_WRITER_FILTER::DriverDebugFrequency = 0;
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

DecoderRateBufferState  g_decoder_buffer_state;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
MS_STATUS DECODER_WRITER_FILTER::Init()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DECODER_WRITER_Init");
    MS_STATUS status = MS_STATUS_OK;
    XULONG    unused_string_length = 0 ;

    XDEBUG_TRACE1_0("Enter");

    diagnostics_video_es_file_name[0]=0;
    diagnostics_audio_es_file_name[0]=0;
    diagnostics_subtitles_es_file_name[0]=0;

    CONFIG_MGR_GetValueStr("DiagnosticsVideoEsFileName",
               MAX_FILE_NAME,
               diagnostics_video_es_file_name,
               &unused_string_length);

    CONFIG_MGR_GetValueStr("DiagnosticsAudioEsFileName",
               MAX_FILE_NAME,
               diagnostics_audio_es_file_name,
               &unused_string_length);

    CONFIG_MGR_GetValueStr("DiagnosticsSubtitlesEsFileName",
               MAX_FILE_NAME,
               diagnostics_subtitles_es_file_name,
               &unused_string_length);


    status = CONFIG_MGR_GetValueUnsignedInt32("DiagnosticsWritePesHeadersVideoFrequency",
                          &diagnostics_video_parse_pes_frequency);
    MS_XERR_AB(status == MS_STATUS_OK);

    status = CONFIG_MGR_GetValueUnsignedInt32("DiagnosticsWritePesHeadersAudioFrequency",
                          &diagnostics_audio_parse_pes_frequency);
    MS_XERR_AB(status == MS_STATUS_OK);

    status = CONFIG_MGR_GetValueUnsignedInt32("DiagnosticsWritePesHeadersSubsFrequency",
                          &diagnostics_subs_parse_pes_frequency);
    MS_XERR_AB(status == MS_STATUS_OK);

    status = CONFIG_MGR_GetValueBool("DecoderOldModesetForce",
                            &DecoderOldModesetForce);

    XDEBUG_TRACE3_1("DecoderOldModesetForce=%s",
            XBOOL_TO_STRING(DecoderOldModesetForce));

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    status = CONFIG_MGR_GetValueUnsignedInt32("DriverDebugFrequency",
                            &DriverDebugFrequency);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE2_1("DriverDebugFrequency=%u",
            DriverDebugFrequency);
#endif /* if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* reading DiscardEOSMarker platform specific config */
    status = CONFIG_MGR_GetValueBool("DiscardEOSMarker",
                            &DiscardEOSMarker);

    XDEBUG_TRACE3_1("DiscardEOSMarker=%s",
            XBOOL_TO_STRING(DiscardEOSMarker));

    /* reading DashPeriodChangeAVSyncHandling platform specific config */
    status = CONFIG_MGR_GetValueBool("DashPeriodChangeAVSyncHandling",
                            &DashPeriodChangeAVSyncHandling);

    XDEBUG_TRACE3_1("DashPeriodChangeAVSyncHandling=%s",
            XBOOL_TO_STRING(DashPeriodChangeAVSyncHandling));

    XDEBUG_TRACE1_0("Exit");

XDEBUG_EXIT_POINT:
    return status;
}

void DECODER_WRITER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DECODER_WRITER_Term");

    XDEBUG_TRACE1_0("Called");
}

/*---------------------------------------------------------------------------*/
MS_STATUS DECODER_WRITER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

DECODER_WRITER_FILTER::DECODER_WRITER_FILTER(ITEM  *p_item,FILTER_ROLE role) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DECODER_WRITER_Construct");

    XDEBUG_TRACE1_3("Enter: this=0x%p item=0x%p role=%s", this, p_item, GetFilterRoleToString(role));

    m_type = E_MS_FILTER_TYPE_DECODER_WRITER;
    m_num_items = 0;

    m_p_item = p_item;
    m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;
    m_p_attached_src = NULL;
    m_role = role;
    m_stop_sign = XFALSE;
    m_decoder_dev_name[0] = 0;
    m_clock_sync_dev_name[0] = 0;
    m_decoder_fd = -1;
    m_diagnostics_fd = -1;
    m_subtitle_is_sync = XFALSE;
    XI64SetLong(&m_subtitle_sync_pts, 0x80000000, 0);

    m_clock_sync_fd = -1;
    m_decoder_speed = 0;
    m_decoder_is_support_enhanced_modes = XFALSE;
    m_decoder_is_codec_configurable = XFALSE;
    m_decoder_skipMode = VIDEO_DECODER_SKIP_NONE;
    m_decoder_stream_mode = 0;
    m_user_speed = 1000;
    m_decoder_enabled = XFALSE;
    m_is_in_iframe_tm = XFALSE;
    m_is_underflow_notify_needed = XFALSE;
    m_video_decoder_registered_events = 0;

    m_should_register_events = true;

    m_bytes_of_reported_pes_packet = 0;
    m_stored_bytes_in_pes_header_buffer = 0;

    m_diagnostics_print_pes_header_counter = 0;

    DecoderOldModesetForce = XFALSE;

    DiscardEOSMarker = XFALSE;

    /* To Identifty the Invlaid PTS.We keep 0x80000000 */
    XI64SetLong(&m_last_written_chunk_time, 0x80000000, 0);
    XI64SetLong(&m_last_displayed_pts, 0x80000000, 0);
    XI64SetLong(&m_last_profile_checked_pts, 0x80000000, 0);
    m_cache_last_displayed_pts_timer.Construct(CacheLastDisplayedPtsTimerCallback, this);
    m_video_profile_check_timer.Construct(CheckVideoProfileChangeTimerCallback, this);

    XI64SetLong(&m_last_written_pts, 0x80000000, 0);

    m_step_timer.Construct(TimerExpired, this);

    /* recovery timer for I-TM */
    m_frame_decoded_timer.Construct(FrameDecodedTimerCallback, this);

    /* recover for frame presented event */
    m_frame_presented_timer.Construct(FramePresentedTimerCallback, this);

    m_p_buffer_full_callback = NULL;
    m_p_buffer_full_callback_user_data = NULL;
    m_frame_presented_callback                    = NULL;
    m_frame_presented_callback_user_data          = NULL;
    m_diagnostics_print_pes_header_frequency = 0;
    m_p_get_position_user_data = NULL;
    m_get_position_callback = NULL;
    m_is_decoder_flushed = XFALSE;
    m_p_data_written_callback = NULL;
    m_p_data_written_callback_user_data = NULL;
    m_audio_decoder_registered_events = 0;
    m_step_iframe_monitor_id = 0;
    m_last_cancelled_step_monitor_id = 0;
    m_decoder_fake_started =  XFALSE;
    m_frame_presented = XFALSE;
    m_encoding_type = 0;
    m_caps_version = 0;
    m_parameter_version = 0;

    memset(&m_stalled_read_needed_info, 0, sizeof(m_stalled_read_needed_info));

    switch (role)
    {
        case E_FILTER_ROLE_VIDEO_DECODER_WRITER:

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_VIDEO_DECODER,
                                (MS_FILTER*)(this),
                                 p_item,
                                 HandleResolveDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_VIDEO_DECODER,
                                   (MS_FILTER*)(this),
                                   p_item,
                                   HandlePrepareDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_START_VIDEO_DECODER,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandleStartDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_QUERY_VIDEO_DECODER_CAPABILITIES,
                                                        (MS_FILTER*)(this),
                                                        p_item,
                                                        HandleQueryVideoDecoderCapabilities);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_REGISTER_DECODERS_EVENTS,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandleRegisterDecodersEventsJob);


            if (diagnostics_video_es_file_name[0] != 0)
            {
            m_diagnostics_fd = open(diagnostics_video_es_file_name, O_WRONLY | O_CREAT | O_TRUNC , (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH));
            XDEBUG_TRACE1_2("opened %s file for video diagnostics. FD=%d",
                    diagnostics_video_es_file_name,
                    m_diagnostics_fd);
            }

            m_diagnostics_print_pes_header_frequency = diagnostics_video_parse_pes_frequency;
            m_user_decoder_enabled = XFALSE;
            break;
        case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_AUDIO_DECODER,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandleResolveDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_AUDIO_DECODER,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandlePrepareDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_START_AUDIO_DECODER,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandleStartDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_CLOCK_SYNC,
                                   (MS_FILTER*)(this),
                                   p_item,
                                   HandleResolveClockSyncJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_CLOCK_SYNC,
                                 (MS_FILTER*)(this),
                                 p_item,
                                 HandlePrepareClockSyncJob);

            if (diagnostics_audio_es_file_name[0] != 0)
            {
                m_diagnostics_fd = open(diagnostics_audio_es_file_name, O_WRONLY | O_CREAT | O_TRUNC, (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH));
                XDEBUG_TRACE1_2("opened %s file for audio diagnostics. FD=%d",
                        diagnostics_audio_es_file_name,
                        m_diagnostics_fd);
            }

            m_diagnostics_print_pes_header_frequency = diagnostics_audio_parse_pes_frequency;
            m_user_decoder_enabled = XFALSE;
            break;

        case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_SUBTITLES_DECODER,
                                (MS_FILTER*)(this),
                                p_item,
                                HandleResolveDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_SUBTITLES_DECODER,
                                (MS_FILTER*)(this),
                                p_item,
                                HandlePrepareDecoderJob);

            ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_START_SUBTITLES_DECODER,
                                (MS_FILTER*)(this),
                                p_item,
                                HandleStartDecoderJob);


            if (diagnostics_subtitles_es_file_name[0] != 0)
            {
                m_diagnostics_fd = open(diagnostics_subtitles_es_file_name, O_WRONLY | O_CREAT | O_TRUNC, (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH));
                XDEBUG_TRACE1_2("opened %s file for subtitles diagnostics. FD=%d",
                        diagnostics_subtitles_es_file_name,
                        m_diagnostics_fd);
            }

            m_diagnostics_print_pes_header_frequency = diagnostics_subs_parse_pes_frequency;
            //NON-TS Subtitle component does not support control component action and HandleStartDecoderJob is not called for subtitle
            //So m_user_decoder_enabled should initialize to True otherwise subtitle decoder will not start.
            m_user_decoder_enabled = XTRUE;
            break;

        default:
            MS_ASSERT_ZERO("unexpected role");
            break;
    }

    return;
}

DECODER_WRITER_FILTER::~DECODER_WRITER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DECODER_WRITER_Destruct");

    XDEBUG_TRACE1_1("Enter: this=0x%p", this);

    switch(m_role)
    {
        case E_FILTER_ROLE_VIDEO_DECODER_WRITER:

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_VIDEO_DECODER,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_VIDEO_DECODER,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_START_VIDEO_DECODER,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_QUERY_VIDEO_DECODER_CAPABILITIES,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_REGISTER_DECODERS_EVENTS,
                                   (MS_FILTER*)(this));

            break;
        case E_FILTER_ROLE_AUDIO_DECODER_WRITER:

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_AUDIO_DECODER,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_AUDIO_DECODER,
                                  (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_START_AUDIO_DECODER,
                                  (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_CLOCK_SYNC,
                                   (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_CLOCK_SYNC,
                                   (MS_FILTER*)(this));

            break;
        case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_PREPARE_SUBTITLES_DECODER,
                                  (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_RESOLVE_SUBTITLES_DECODER,
                                  (MS_FILTER*)(this));

            ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_START_SUBTITLES_DECODER,
                                  (MS_FILTER*)(this));
            break;
        default:
            MS_ASSERT_ZERO("unexpected role");
            break;
    }

    m_step_timer.~TIMER();
    m_cache_last_displayed_pts_timer.~TIMER();
    m_video_profile_check_timer.~TIMER();

    return;
}

void DECODER_WRITER_FILTER::SetSpeed(XLONG  new_decoder_speed,
                     XLONG  new_user_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("DECODER_WRITER_SetSpeed");

    XDEBUG_TRACE1_5("Changing: decoder %s speed %d --> %d, user speed %d --> %d",
            GetShortRoleName(),
            m_decoder_speed,
            new_decoder_speed,
            m_user_speed,
            new_user_speed);

    m_user_speed = new_user_speed;

    // Identifying the trick to play scenario underflow events needed or not.
    if( (new_user_speed == 1000) && (m_is_in_iframe_tm == XTRUE) && (m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) )
    {
        m_is_underflow_notify_needed = XTRUE;
        XDEBUG_TRACE1_0("Underflow Needs to be triggered, on Trick to smooth play.");
    }

    ConfigureDecoder(new_decoder_speed, m_decoder_enabled);
}

void DECODER_WRITER_FILTER::ResetStepFsm(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ResetStepFsm");
    DECODER_WRITER_STEP_EVENT event;

    XDEBUG_TRACE1_0("In");

    event.type = E_DW_STEP_EVENT_TYPE_RESET_FSM;

    DecoderWriterStepFsm(&event);
}

void MSCPP::DECODER_WRITER_FILTER::RegisterRateBufferStateCallback(RATE_BUFFER_STATE_CALLBACK callback, void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterRateBufferStateCallback");

    XDEBUG_TRACE3_0("in");

    MS_ASSERT(m_p_data_written_callback == NULL);

    m_p_data_written_callback = callback;
    m_p_data_written_callback_user_data = p_user_data;
}

void MSCPP::DECODER_WRITER_FILTER::UnregisterDataWrittenCallback()
{
    m_p_data_written_callback = NULL;
    m_p_data_written_callback_user_data = NULL;
}

void MSCPP::DECODER_WRITER_FILTER::RegisterRateBufferFullEvent(RATE_BUFFER_FULL_CALLBACK callback, void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterRateBufferFullEvent");

    XDEBUG_TRACE1_0("in");

    MS_ASSERT(callback != NULL);

    m_p_buffer_full_callback = callback;
    m_p_buffer_full_callback_user_data = p_user_data;

    return;
}

void MSCPP::DECODER_WRITER_FILTER::UnregisterBufferFullCallback()
{
    XDEBUG_DEFINE_FUNC_INFO("UnregisterBufferFullCallback");

    XDEBUG_TRACE1_0("in");

    m_p_buffer_full_callback = NULL;
    m_p_buffer_full_callback_user_data = NULL;

    return;
}

void MSCPP::DECODER_WRITER_FILTER::RegisterFramePresentedEvent(FRAME_PRESENTED_CALLBACK callback, void *p_user_data, XULONG timeout_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterFramePresentedEvent");

    MS_ASSERT(callback != NULL);

    m_frame_presented_callback = callback;
    m_frame_presented_callback_user_data = p_user_data;

    if(timeout_in_milli > 0)
    {
        /* set timer in order to avoid system deadlock,
        in case frame_presented event will not arrived */
        m_frame_presented_timer.Set(timeout_in_milli);
    }
    return;
}

void MSCPP::DECODER_WRITER_FILTER::UnregisterFramePresentedCallback()
{
    m_frame_presented_callback = NULL;
    m_frame_presented_callback_user_data = NULL;

    return;
}

void DECODER_WRITER_FILTER::FramePresentedTimerCallback(_in_ TIMER_EVENT  event,
                              _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FramePresentedTimerCallback");

    DECODER_WRITER_FILTER       *p_decoder_writer = (DECODER_WRITER_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
        if(p_decoder_writer->m_frame_presented_callback != NULL)
        {
            /* unsubscribe presented event - we must unregister and register for all other events in order to do so */
            p_decoder_writer->StopDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_PRESENTED | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to remove from monitoring*/,
                                AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to remove from monitoring*/);

            if(p_decoder_writer->m_should_register_events == true)
            {
                p_decoder_writer->StartDecoderMonitoring(VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to add to monitoring*/,
                                AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to add to monitoring*/);
            }

            XDEBUG_WARN1_0("frame presented didn't arrived on time, recovering...");
            p_decoder_writer->m_frame_presented_callback(p_decoder_writer->m_frame_presented_callback_user_data, E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_TIMEOUT);
        }
        else
        {
            XDEBUG_WARN1_0("frame presented event hanlded already, race between timer callback and frame presented was hanlded");
        }
    }

    return;
}

void DECODER_WRITER_FILTER::ConfigureDecoder(
    XLONG decoder_speed,
    XBOOL decoder_enabled)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureDecoder");
    XBOOL is_video_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);
    XBOOL is_audio_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER);
    XBOOL is_subtitles_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER);

    int video_decoder_fd = (is_video_decoder) ? m_decoder_fd : -1;
    int audio_decoder_fd = (is_audio_decoder) ? m_decoder_fd : -1;
    int subtitles_decoder_fd = (is_subtitles_decoder) ? m_decoder_fd : -1;

    XBOOL was_decoder_running = XBOOLIFY(m_decoder_enabled && m_decoder_speed != 0);
    XBOOL should_decoder_be_running = XBOOLIFY(decoder_enabled && decoder_speed != 0);

    ITEM_VARIABLE                    item_var;
    int                              i = 0;
    uint32_t                         frame_rate = 0;
    MS_CDI_PROXY_VIDEO_DECODER_CODEC_CONFIGURE    codec_configure;

    /* TBD: move set speed to before start decoder */
    /* Handle video decoder speed if it has changed or if this method is called while we are configured in I frame mode
     * (since this method is called to push us out of I frame mode).*/
    if ( ((m_decoder_speed != decoder_speed) || (m_is_in_iframe_tm == XTRUE))
         && is_video_decoder)
    {
        CDISERVER_DECODING_MODE decoding_mode;
        decoding_mode.video_decoder_mode.streamMode = (m_decoder_speed>=0)?VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD:VIDEO_DECODER_STREAM_MODE_SMOOTH_REVERSE;

        /*ilya added this for WP1874*/
        if (!DecoderOldModesetForce && m_decoder_is_support_enhanced_modes && /*if we don't have enhanced modes, there won't be any set mode here*/
                (m_decoder_stream_mode != decoding_mode.video_decoder_mode.streamMode)) /*direction change OR speed 0 after RW or going back to normal play speed*/
        {
            if (m_step_state == E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME)
            {
                /* Stop the decoder before making a call to CDISERVER_SetVideoDecodingMode(). Failures will be ignored.*/
                (void) MS_CDI_PROXY_AbortStep(m_p_item->GetXconnection(), video_decoder_fd, NULL);
                m_step_iframe_monitor_id = INVALID_STEP_IFRAME_MONITOR_ID;
                /* cancel the timer since we are aborting the step call now */
                if (m_frame_decoded_timer.IsSet() == XTRUE)
                {
                    m_frame_decoded_timer.Cancel();
                }

                /* this Iframe cycle is done move back to idle state */
                m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;
            }

            decoding_mode.video_decoder_mode.u.skipMode = m_decoder_skipMode;
            /*AFAIU there is only smooth mode in decoder writer, i.e. only SMOOTH_FORWARD or BACKWARD so we do the same as in */
            decoding_mode.is_video_decoder_support_enhanced_modes = m_decoder_is_support_enhanced_modes;
            XDEBUG_TRACE1_2("Going to CDISERVER_SetVideoDecodingMode due to speed / direction change: from %d to %d", m_decoder_speed, decoder_speed);

            m_decoder_stream_mode = decoding_mode.video_decoder_mode.streamMode;
            CDISERVER_SetVideoDecodingMode(m_p_item->GetXconnection(), /* connection handle */
                           m_decoder_fd,
                           &decoding_mode,
                           CdiServerStubCb,
                           this);
        }

        if (decoder_speed != 0)
        {
            CDISERVER_SetSpeed(m_p_item->GetXconnection(), /* connection handle */
                       m_decoder_fd,
                       decoder_speed,
                        CdiServerStubCb,
                           this);
        }
    }/* discard audio if required */
    else if (is_audio_decoder || is_subtitles_decoder)
    {
        if ((m_decoder_speed == 1000 || m_decoder_speed == 0)  &&
            (decoder_speed != 0 && decoder_speed != 1000))
        {
            CDISERVER_EnableDecodersDiscard(
            m_p_item->GetXconnection(),
            audio_decoder_fd,
            subtitles_decoder_fd,
            CdiServerStubCb,
            this);
        }
        else if ((m_decoder_speed != 0 && m_decoder_speed != 1000) &&
             (decoder_speed == 1000 || decoder_speed == 0))
        {
            CDISERVER_DisableDecodersDiscard(
            m_p_item->GetXconnection(),
            audio_decoder_fd,
            subtitles_decoder_fd,
            CdiServerStubCb,
            this);
        }
        else
        {
            /* comment to suppress MISRA.IF.NO_ELSE */
        }
    }
    else
    {
        /* comment to suppress MISRA.IF.NO_ELSE */
    }

    if (was_decoder_running && !should_decoder_be_running)
    {
        StopDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_PRESENTED | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to remove from monitoring*/,
                      AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to remove from monitoring*/);

        CDISERVER_StopDecoders(m_p_item->GetXconnection(),
                                   is_video_decoder,
                                   video_decoder_fd,
                                   XTRUE, /* ignore failure.  TBD: decide */
                                   is_audio_decoder,
                                   audio_decoder_fd,
                                   XTRUE, /* ignore failure TBD: decide */
                                   is_subtitles_decoder,
                                   subtitles_decoder_fd,
                                   XTRUE, /* ignore failure TBD: decide */
                                   StopDecodersCb,
                                   this);
    }
    if (!was_decoder_running && should_decoder_be_running)
    {
        if (is_video_decoder && m_decoder_is_codec_configurable)
        {
            m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_NON_TS_COMPONENTS,
            &item_var);

            for(i=0; i<item_var.u.uc_components.p_uc_components->num_components; i++)
            {
                if (item_var.u.uc_components.p_uc_components->components[i].m_type == MS_COMPONENT_VIDEO)
                {
                    frame_rate = (uint32_t)item_var.u.uc_components.p_uc_components->components[i].m_frame_rate;
                    break;
                }
            }

            memset(&codec_configure, 0, sizeof(codec_configure));
            codec_configure.frame_rate = ConvertMsFrameRateToDecoderFrameRate(frame_rate);
            XDEBUG_TRACE1_1("Calling to CDISERVER_VideoDecoderConfigureCodec with frame rate %lu", codec_configure.frame_rate);
            CDISERVER_VideoDecoderConfigureCodec(m_p_item->GetXconnection(), /* connection handle */
                             video_decoder_fd,
                             &codec_configure,
                             CdiServerStubCb,
                             this);
        }

        CDISERVER_StartDecoders(m_p_item->GetXconnection(), /* connection handle */
                            is_video_decoder,
                            video_decoder_fd,
                            is_audio_decoder,
                            audio_decoder_fd,
                            is_subtitles_decoder,
                            subtitles_decoder_fd,
                            StartDecodersCb,
                            this);

        if(m_should_register_events == true)
        {
            int frame_presented_event = 0;
            if(m_frame_presented_callback != NULL)
            {
                /* callback has been registered, we should register for frame presented as well */
                frame_presented_event = VIDEO_DECODER_EVENT_FRAME_PRESENTED;
            }
            StartDecoderMonitoring(frame_presented_event | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to add to monitoring*/,
            AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to add to monitoring*/);
        }
        else
        {
            MS_ASSERT_ZERO("decoder events rergistration  should be allowed now");
        }
    }else {
        /* m_decoder_fake_started as false since decoder is already running */
        m_decoder_fake_started= XFALSE;
    }

    m_decoder_speed = decoder_speed;
    m_decoder_enabled = decoder_enabled;
}

void DECODER_WRITER_FILTER::PrepareForIframeTrickModes()
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForIframeTrickModes");

    XBOOL   is_video_decoder     = XBOOLIFY(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);
    XBOOL   is_audio_decoder     = XBOOLIFY(m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER);
    XBOOL   is_subtitles_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER);

    int     video_decoder_fd     = (is_video_decoder) ? m_decoder_fd : -1;
    int     audio_decoder_fd     = (is_audio_decoder) ? m_decoder_fd : -1;
    int     subtitles_decoder_fd = (is_subtitles_decoder) ? m_decoder_fd : -1;

    XBOOL   is_decoder_running   = XBOOLIFY(m_decoder_enabled);

    CDISERVER_DECODING_MODE decoding_mode;

    XDEBUG_TRACE1_0("configuring the CDI devices for Iframe Step mode");

    if(is_decoder_running == XTRUE)/* if the decoder is already stopped no need to stop it again */
    {
        m_decoder_enabled = XFALSE; /* signal that the decoder is stopped */

        XDEBUG_TRACE1_0("stopping the decoders for Ifarem trikmodes");
        CDISERVER_StopDecoders(m_p_item->GetXconnection(),
                       is_video_decoder,
                       video_decoder_fd,
                       XTRUE, /* ignore failure.  TBD: decide */
                       is_audio_decoder,
                       audio_decoder_fd,
                       XTRUE, /* ignore failure TBD: decide */
                       is_subtitles_decoder,
                       subtitles_decoder_fd,
                       XTRUE, /* ignore failure TBD: decide */
                       StopDecodersCb,
                       this);
    }
    else
    {
        XDEBUG_TRACE1_0("we're not stopping the decoders, ok if we were in Iframe TM before already");
    }

    /* set the decoding mode and register for FRAME_DECODED event only if we're in video decoder */
    if(is_video_decoder)
    {
        decoding_mode.is_video_decoder_support_enhanced_modes = m_decoder_is_support_enhanced_modes;

        decoding_mode.video_decoder_mode.streamMode = VIDEO_DECODER_STREAM_MODE_IFRAME;
        /* I-frames only - set to SKIP_P */
        decoding_mode.video_decoder_mode.u.skipMode = VIDEO_DECODER_SKIP_NONE;

        if (decoding_mode.is_video_decoder_support_enhanced_modes)
        {
            decoding_mode.video_decoder_mode.u.iFrameMode = VIDEO_DECODER_IFRAME_INJECTION_MODE_EXACT;
        }

        XDEBUG_TRACE1_0("going to set video decoding mode for I-TM");

        m_decoder_stream_mode = decoding_mode.video_decoder_mode.streamMode;
        CDISERVER_SetVideoDecodingMode(m_p_item->GetXconnection(), /* connection handle */
                           video_decoder_fd,
                           &decoding_mode,
                           CdiServerStubCb,
                           this);
    }

    return;
}

/***************************************************************************** \
\Filter interface implementation
\*****************************************************************************/

void DECODER_WRITER_FILTER::AttachFilter(_in_ ITEM   *p_item,
                        _in_ ATTACH_FILTER_TYPE   type,
                        _in_ void                 *p_other)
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
            p_other_src_push->AttachDest(p_item,
                     this);
            break;
        case E_ATTACH_DEST_FILTER:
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
void DECODER_WRITER_FILTER::DetachFilter(ITEM                *p_item,
                        ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    MS_ASSERT_ZERO("Detach not expected for DECODER_WRITER");
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DECODER_WRITER_FILTER::GetSource(ITEM       *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DECODER_WRITER_FILTER::GetDest(ITEM       *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest");
    XDEBUG_TRACE3_0("IN FilterGetDest");

    return (MS_FILTER*)XNULL;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");
    MS_ASSERT_ZERO("Command not expected for DECODER_WRITER");
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/

void DECODER_WRITER_FILTER::AttachSource(ITEM            *p_item,
                        MS_SRC_PUSH     *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");

    /* make sure no filter is currently attached */
    MS_ASSERT(m_p_attached_src == 0);

    m_p_attached_src = p_src;

    return;
}

/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::DetachSource(ITEM            *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DECODER_WRITER_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::Command(MS_SRC_PUSH        *p_caller,
                    const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    SRC_CMD     cmd;
    DECODER_WRITER_STEP_EVENT fsm_event;
    MS_STATUS ms_status = MS_STATUS_OK;
    XBOOL is_decoder_running = XBOOLIFY(m_decoder_speed != 0);

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
          (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {

        case E_DEST_CMD_UNDERFLOW_RAISE_CHECK:
            if( (m_is_underflow_notify_needed == XTRUE) && (m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) )
            {
                SRC_CMD  cmd;
                MS_MIL_DBG_0("Simulating underflow in MS to Show buffering");

                /* Sending Underflow events, when trick to play scenario. */
                cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
                m_p_attached_src->Command(this, &cmd);
                m_is_underflow_notify_needed = XFALSE;
            }
            break;

        case E_DEST_CMD_SET_SPEED_TAG:
            XDEBUG_TRACE1_1("got set speed filter comamnd, speed=%d", p_command->data.set_speed_data.speed);

            /*if is_key_frame is true, we should set the decoders to Iframes mode*/
            if(p_command->data.set_speed_data.is_key_frame == XTRUE)
            {
                PrepareForIframeTrickModes();
                /* unregister the no_frame and no_sumple events and register the FRAME_DECODED event only if we ddin't do it yet.
                   so if we already were in TM no need to redo it */
                if(m_is_in_iframe_tm == XFALSE)
                {
                    m_is_in_iframe_tm = XTRUE;
                    /* stop listen to NO_FRAME_TO_PRESENT and NO_SAMPLE_TO_PLAY abd start listen to FRAME_DECODED event */
                    StopDecoderMonitoring(VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to remove from monitoring*/,
                              AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to remove from monitoring*/);
                }

                ms_status = StartDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_DECODED,0 /*no new audio event to listen to*/);

                MS_ASSERT( ms_status == MS_STATUS_OK);

                m_decoder_speed = 0; /* decoders during I-TM are stopped, this '0' signal that when we want to move back to normal speed we should restart the decoders */
            }
            else
            {
                if((p_command->data.set_speed_data.speed != 0) && (m_decoder_enabled == XFALSE) && (m_user_decoder_enabled == XTRUE))
                {
                    m_decoder_enabled = XTRUE;
                }

                if(m_is_in_iframe_tm == XTRUE) /* if we were in I-TM we should perform some cleanup.
                                the main actions against the decoders will be done by the SetSpeed function */
                {
                    /* in transition from I-TM to smooth stop listen to FRAME_DECODED event */
                    StopDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_DECODED,
                              0 /* no audio events to rtemove*/);
                }

                SetSpeed(p_command->data.set_speed_data.speed, p_command->data.set_speed_data.speed);

                m_is_in_iframe_tm = XFALSE;
            }
        break;
        case E_DEST_CMD_STEP_IFRAME:
            /* raising an event to the STEP FSM to handle the STEP_IFRAME command*/
            fsm_event.type = E_DW_STEP_EVENT_TYPE_STEP_IFRAME;
            DecoderWriterStepFsm(&fsm_event);
            break;

        case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
            if((m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) && (is_decoder_running == XFALSE))
            {
                /* In case REW has been pressed immediately after start playback from BOF
                  left side of the chain (uc_parser.cpp for example, may raised BOF without buffering any data,
                  In this case it's expected from us to raise BOF immediately without waiting for decoder for raising
                  NO_FRAME_TO_PRESENT event, since data has not been buffered, thus decoder has not been started)*/
                XDEBUG_WARN1_3("Got E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE commnd, m_decoder_enabled=%d, m_decoder_speed=%d, m_role=%s"
                               "raise E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG",
                               m_decoder_enabled, m_decoder_speed, GetFilterRoleToString(m_role));
                cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
                m_p_attached_src->Command(this, &cmd);
            }
            else
            {
                /* This command may occurs during trick mode for audio ES,
                   so just raise warning indicating the decoder role ignores the command */
                XDEBUG_WARN1_1("decoder_role=%s ignore E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE command, as it's not expected", GetFilterRoleToString(m_role));
            }
            break;

        case E_DEST_CMD_STREAMING_MODE:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
        case E_DEST_CMD_SEND_PMT_DATA:
        case E_DEST_CMD_SEEK_WRITE_TAG:
        case E_DEST_CMD_UPDATE_FILE_TAG:
        case E_DEST_CMD_UPDATE_BUFFER_INFO:
        case E_DEST_CMD_ERROR_NOTIFICATION:
                MS_ASSERT_ZERO("Not expected");
                break;

        case E_DEST_CMD_UNDEF_TAG:
        case E_DEST_CMD_LAST_TAG:
                MS_ASSERT_ZERO("invalid Command in decoder_writer");
                break;
    }
    return;
}

/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::GetPosition(GET_POSITION_METHOD           method,
                           FILTER_GET_POSITION_CALLBACK  callback,
                           void                          *p_user_data)
{
    CDISERVER_NFY_DATA *p_data;
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    FILTER_GET_POSITION_DATA    pos_data;

    MS_ASSERT((method == E_GET_POS_METHOD_DISPLAYED_PTS) ||
              (method == E_GET_POS_METHOD_LAST_WRITTEN_PTS) ||
              (method == E_GET_POS_METHOD_INJECTED_CHUNK_TIME));
    MS_ASSERT((m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER) ||
              (m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER));

    if(method == E_GET_POS_METHOD_INJECTED_CHUNK_TIME)
    {
        XBOOL    has_advanced = XTRUE;
        FILTER_GET_POSITION_DATA    pos_data;

        XDEBUG_TRACE1_0("Get position called using E_GET_POS_METHOD_INJECTED_CHUNK_TIME");

        pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
        GetLastChunkTime(this, &has_advanced, &pos_data.u.pts);

        callback(p_user_data,
                            has_advanced,
                            pos_data,
                            MS_STATUS_OK);
    }
    else if (method == E_GET_POS_METHOD_LAST_WRITTEN_PTS)
    {
        XBOOL has_advanced = XTRUE;
        FILTER_GET_POSITION_DATA pos_data;

        XDEBUG_TRACE1_0("Get position called using E_GET_POS_METHOD_LAST_WRITTEN_PTS");

        pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;

        GetLastWrittenPts(this, &has_advanced, &pos_data.u.pts);

        callback(p_user_data,
                            has_advanced,
                            pos_data,
                            MS_STATUS_OK);
    }
    else
    {
        if(m_decoder_fake_started == XTRUE)
        {
            XDEBUG_TRACE1_0("Enter into m_decoder_fake_started");
            XI64SetLong(&pos_data.u.pts,
                    0,
                    0);

             callback(p_user_data,
                        XFALSE,
                        pos_data,
                        MS_STATUS_OK);
        }
        else
        {
            /*supports only retrieval by PTS..*/
            m_get_position_callback = callback;

            m_p_get_position_user_data = p_user_data;

            if (m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
            {
                if (m_frame_presented == XFALSE)
                {
                    XI64SetLong(&pos_data.u.pts,
                        0,
                        0);

                     callback(p_user_data,
                            XFALSE,
                            pos_data,
                            MS_STATUS_OK);
                }
                else
                {
                    /* retrieve PTS from clock sync. this is until MPM will release a new version which
                    supports retrieving the PTS from the video decoder.
                    In audio only , we'll query from the clock sync until new CDI will be issued which
                    will enable us to query the audio decoders*/
                    CDISERVER_GetPts(m_p_item->GetXconnection(),
                         -1,
                         m_decoder_fd,
                         E_CDISERVER_PTS_SOURCE_VIDEO_DECODER,
                         GetPtsCallbackForUserPosByPts,
                         this);
                }
            }
            else /* m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER */
            {
                XDEBUG_WARN1_0("Get position on audio decoder writer . is this audio only stream ? ");

                CDISERVER_GetPts(m_p_item->GetXconnection(),
                         m_clock_sync_fd,
                         -1,
                         E_CDISERVER_PTS_SOURCE_CLOCK_SYNC,
                         GetPtsCallbackForUserPosByPts,
                         this);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::GetPtsCallbackForUserPosByPts(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPtsCallbackForUserPosByPts");

    DECODER_WRITER_FILTER  *p_decoder_writer = (DECODER_WRITER_FILTER*)p_data->p_user_data;
    XBOOL    has_advanced = XTRUE;
    FILTER_GET_POSITION_DATA    pos_data;
    XLONG  high = 0;
    XULONG time_in_milli = 0;

    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
    if (p_data->ms_status != MS_STATUS_OK)
    {
        XDEBUG_ERR1_1("get pts failed!!! status=%d.", p_data->ms_status);
        XDEBUG_ASSERT_ZERO("get pts failed");
        p_data->data.pts_data.high = 0;
        p_data->data.pts_data.low = 0;
        has_advanced = XFALSE;
    }

    /* up to the CDI spec if the MSB of the PTS.high is set the
       PTS is not availible. In this case we can't use it and will use the latest
       known position details.
       Note that it is the drivers' responsibility to set invalid PTS value
       after flush or reconfigure, if no new frame was presented. */
    if((p_data->data.pts_data.high & 0x80000000)

#ifdef PTS_HACK_USER_CONTENT
       ||
       ((p_data->data.pts_data.high == 0x00000001) && (p_data->data.pts_data.low == 0xFFFFFFFF))
#endif
    )
    {
        GetLastChunkTime(p_decoder_writer, &has_advanced, &pos_data.u.pts);
        XDEBUG_WARN1_1("Got invalid PTS, Using cached value %d", XI64Low(&pos_data.u.pts));
    }
    else
    {
        /* return to the caller */
        XI64SetLong(&pos_data.u.pts,
                p_data->data.pts_data.high,
                p_data->data.pts_data.low);
        XDEBUG_TRACE1_2("Activating PTS position callback, PTS=[%ld, %lu]",
                p_data->data.pts_data.high,
                p_data->data.pts_data.low);
    }

    p_decoder_writer->m_get_position_callback(p_decoder_writer->m_p_get_position_user_data,
                          has_advanced,
                          pos_data,
                          p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::GetLastChunkTime(DECODER_WRITER_FILTER  *p_this, XBOOL *p_has_advanced, XI64 *p_last_chunk_pts)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetLastChunkTime");
    XLONG  high = 0;
    XULONG time_in_milli = 0;

    /* has_advanced = XFALSE; */
    XI64GetLong(&(p_this->m_last_written_chunk_time), &high, &time_in_milli);


    if (high == (XLONG)0x80000000L)
    {
        *p_has_advanced = XFALSE;
        XDEBUG_TRACE1_0("Invalid cache");
    }
    else
    {
        XDEBUG_TRACE1_1("Using last chunk value %d", time_in_milli);

        XI64SetLong(p_last_chunk_pts,
            high,
            (time_in_milli * 90));
    }
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::GetLastWrittenPts(DECODER_WRITER_FILTER *p_this, XBOOL *p_has_advanced, XI64 *p_last_written_pts)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetLastWrittenPts");
    XLONG  high = 0;
    XULONG pts = 0;

    /* has_advanced = XFALSE; */
    XI64GetLong(&(p_this->m_last_written_pts), &high, &pts);

    if (high == (XLONG)0x80000000L)
    {
        *p_has_advanced = XFALSE;
        XDEBUG_TRACE1_0("Invalid cache");
    }
    else
    {
        XDEBUG_TRACE1_1("Using last written PTS value %d", pts);
        XI64SetLong(p_last_written_pts, high, pts);
    }
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::SetLastWrittenPts(XI64 decoded_pts)
{
    XLONG  high = 0;
    XULONG pts = 0;
    uint64_t pts_in_64 = 0;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetLastWrittenPts");

    XI64GetLong(&decoded_pts, &high, &pts);

    pts_in_64 = (uint64_t)pts * (uint64_t)90;
    if (high == (XLONG)0x80000000L)
    {
        XDEBUG_TRACE1_0("Invalid cache");
    }
    else
    {
        XDEBUG_TRACE1_1("Using last written PTS value %d", pts);
        XI64SetLong(&m_last_written_pts, (uint32_t)((pts_in_64 & 0xFFFFFFFF00000000ULL) >> 32), ((uint32_t)(pts_in_64 & 0xFFFFFFFF)));
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS DECODER_WRITER_FILTER::StartDecoderMonitoring(int new_video_events_to_register, int new_audio_events_to_register)
{
    XDEBUG_DEFINE_FUNC_INFO("StartDecoderMonitoring");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    if (m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
    {
        if (m_cache_last_displayed_pts_timer.IsSet() == XFALSE)
        {
            XDEBUG_TRACE1_0("starting m_cache_last_displayed_pts_timer");
            m_cache_last_displayed_pts_timer.Set(CACHE_LAST_DISPLAYED_PTS_TIMEOUT_MILLI);
        }

        if((m_video_decoder_registered_events & new_video_events_to_register) == 0)
        {
            m_video_decoder_registered_events |= new_video_events_to_register;

            XDEBUG_TRACE1_1("Has Video , register to events=0x%x", m_video_decoder_registered_events);

            CDISERVER_UpdateVideoDecoderMonitor(
            m_p_item->GetXconnection(),
            m_decoder_fd,
            0,
            m_video_decoder_registered_events,  /* new */
            CdiProxyMonitorCallback,    /* CDI Proxy callback */
            RegisterDecoderEventsCallback,           /* CDI Server callback */
            this);
        }
        else /* event is already marked as registered in the event bitmask */
        {
            XDEBUG_TRACE1_1("request to register video events=%d when already registered. ignoring!!",
                    new_video_events_to_register);
        }
    }
    else if (m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER)
    {
        if(IsAudioOnly() == XTRUE)
        {
            if((m_audio_decoder_registered_events & new_audio_events_to_register) == 0)
            {
                m_audio_decoder_registered_events |= new_audio_events_to_register;

                XDEBUG_TRACE1_1("Audio only stream , register to events=0x%x", m_audio_decoder_registered_events);
                CDISERVER_UpdateAudioDecoderMonitor(
                m_p_item->GetXconnection(),
                m_decoder_fd,
                0,
                m_audio_decoder_registered_events,   /* new */
                CdiProxyMonitorCallback,    /* CDI Proxy callback */
                RegisterDecoderEventsCallback,           /* CDI Server callback */
                this);
            }
            else /* event is already marked as registered in the event bitmask */
            {
                XDEBUG_TRACE1_1("request to register audio events=%d when already registered. ignoring!!",
                new_audio_events_to_register);
            }
        } /* IsAudioOnly */
    }
    else if (m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
    {
        XDEBUG_TRACE1_0("no need for subtitles decoder monitoring");
    }
    else
    {
        MS_ASSERT_ZERO("no audio /video ? Subtitles not yet passing through decoder writer");
        ms_status = MS_STATUS_ERROR ;
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DECODER_WRITER_FILTER::StopDecoderMonitoring(int video_events_to_stop_listen, int audio_events_to_stop_listen)
{
    XDEBUG_DEFINE_FUNC_INFO("StopDecoderMonitoring");

    MS_STATUS ms_status = MS_STATUS_OK;

    int old_video_events = m_video_decoder_registered_events;
    int old_audio_events = m_audio_decoder_registered_events;

    XBOOL is_needed_to_remove_video_events = XTRUE;
    XBOOL is_needed_to_remove_audio_events = XTRUE;

    /* ******************** Firstly verifyingh that the event to remove are really registered *********************************
       shold not unregister events if one of the both is the case:
       1) client asked to remove all of the events, but there are not registered events at all
       2) cleints asked to remove a specific event that is not registered
    */
    if(((video_events_to_stop_listen == (int)0xffffffff) && (m_video_decoder_registered_events == 0))
       ||
       ((video_events_to_stop_listen != (int)0xffffffff) && (m_video_decoder_registered_events & video_events_to_stop_listen) == 0))
    {
        XDEBUG_TRACE1_1("request to unregister video events=%d when already unregistered. ignoring!!",
            video_events_to_stop_listen);

        is_needed_to_remove_video_events = XFALSE;
    }
    else  /*events are indeed registered, need to remove them */
    {
        is_needed_to_remove_video_events = XTRUE;

        if(video_events_to_stop_listen == (int)0xffffffff)
        {
            m_video_decoder_registered_events = 0; /* 0xffffffff signals to remove all of the listened events*/
        }
        else
        {
        /* removing the events we want to stop listen to from the bitmask */
            m_video_decoder_registered_events  = ((~(unsigned)video_events_to_stop_listen) &
                          (unsigned)(m_video_decoder_registered_events));
        }
    }

    if(((audio_events_to_stop_listen == (int)0xffffffff) && (m_audio_decoder_registered_events == 0))
       ||
       ((audio_events_to_stop_listen != (int)0xffffffff) && (m_audio_decoder_registered_events & video_events_to_stop_listen) == 0))
    {
        XDEBUG_TRACE1_1("request to unregister audio events=%d when already unregistered. ignoring!!",
            audio_events_to_stop_listen);

        is_needed_to_remove_audio_events = XFALSE;
    }
    else  /*events are registered need to remove them */
    {
        is_needed_to_remove_audio_events = XTRUE;

        if(audio_events_to_stop_listen == (int)0xffffffff)
        {
            m_audio_decoder_registered_events = 0; /* 0xffffffff signals to remove all of the listened events*/
        }
        else
        {
            m_audio_decoder_registered_events  = ((~(unsigned)audio_events_to_stop_listen) &
                              (unsigned)(m_audio_decoder_registered_events));
        }
    }

    if((m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER))
    {
        if (m_cache_last_displayed_pts_timer.IsSet() == XTRUE)
        {
            XDEBUG_TRACE1_0("cancelling m_cache_last_displayed_pts_timer");

            m_cache_last_displayed_pts_timer.Cancel();
        }

        if (m_video_profile_check_timer.IsSet() == XTRUE)
        {
            XDEBUG_TRACE1_0("cancelling m_video_profile_check_timer");
            m_video_profile_check_timer.Cancel();
        }

        if(is_needed_to_remove_video_events == XTRUE)
        {
            XDEBUG_TRACE1_2("Has Video , UN register events=0x%x, remaining events=0x%x",video_events_to_stop_listen, m_video_decoder_registered_events);

            CDISERVER_UpdateVideoDecoderMonitor(
                m_p_item->GetXconnection(),
                m_decoder_fd,
                old_video_events, /* old */
                m_video_decoder_registered_events,                          /* new */
                CdiProxyMonitorCallback,    /* CDI Proxy callback */
                RegisterDecoderEventsCallback,
                this);
        }
    }
    else if(m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER)
    {
        if( (IsAudioOnly() == XTRUE)  && (is_needed_to_remove_audio_events == XTRUE))
        {
            XDEBUG_TRACE1_2("Audio only stream , UN register events=0x%x, remaining events=0x%x",audio_events_to_stop_listen, m_audio_decoder_registered_events);
            CDISERVER_UpdateAudioDecoderMonitor(
            m_p_item->GetXconnection(),
            m_decoder_fd,
            old_audio_events, /* old */
            m_audio_decoder_registered_events,    /* new */
            CdiProxyMonitorCallback,    /* CDI Proxy callback */
            RegisterDecoderEventsCallback,
            this);
        }
    }
    else if (m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
    {
        XDEBUG_TRACE1_0("no need for subtitles decoder monitoring");
    }
    else
    {
        MS_ASSERT_ZERO("no audio /video ? Subtitles not yet passing through decoder writer");
        ms_status = MS_STATUS_ERROR ;
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::RegisterDecoderEventsCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RegisterDecoderEventsCallback");
    XDEBUG_ASSERT((p_data->type == E_CDISERVER_NFY_TYPE_VIDEO_DECODER_MONITOR_UPDATED ) ||
          (p_data->type == E_CDISERVER_NFY_TYPE_AUDIO_DECODER_MONITOR_UPDATED));
    XDEBUG_ASSERT(p_data->ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_0("Monitor registration against cdi completed");
    return;
}
/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::CdiProxyMonitorCallback(
    int    fd,
    void  *p_user_data,
    int    events,
    int    monitor_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CdiProxyMonitorCallback");

    DECODER_EVENT_INFO decoder_event_info;

    decoder_event_info.event = events;
    decoder_event_info.step_monitor_handle = monitor_handle;

    /*
       NOTE: This function is being called from the CDI PROXY
       context.
    */
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;
    /* Since there is only one registered on the event , and not both decoders , if the fd doesn't suite then
       we should assert */
    XDEBUG_ASSERT(p_decoder_writer->m_decoder_fd == fd);

    XDEBUG_TRACE1_5("decoder events fd=%d, m_decoder_fd=%d, events=%d, decoder is %s time = %u",
            fd,
            p_decoder_writer->m_decoder_fd,
            events,
            p_decoder_writer->GetShortRoleName(),
            MS_PORT_GetTimeInMilli());

    EVENTMGR::CallNfyFunc(DecoderEventHandler,
              p_decoder_writer,
              &decoder_event_info,
              sizeof(decoder_event_info));
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::DecoderEventHandler(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderEventHandler");
    int                      events;
    SRC_CMD                      cmd;
    DECODER_WRITER_FILTER       *p_decoder_writer;
    uint32_t                 step_monitor_handle;
    DECODER_WRITER_STEP_EVENT   fsm_event;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(DECODER_EVENT_INFO));

    events = (*(DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).event;

    p_decoder_writer = (DECODER_WRITER_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;

    /* ========== handle NO_FRAME_TO_PRESENT and _NO_SAMPLE_TO_PLAY events ===========*/
    if (((p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) &&
     ((unsigned)events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT))
    ||((p_decoder_writer->m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER) &&
         ((unsigned)events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)))
    {
        if(p_decoder_writer->m_step_state != E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME)
        {
            if (p_decoder_writer->m_decoder_speed == 0)
            {
                XDEBUG_WARN1_0("got NO_FRAME_TO_PRESENT event in m_decoder_speed == 0, ignoring!!");
            }
            else
            {
                XDEBUG_TRACE1_1("recieved %s event",
                    (p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) ?
                    "NO_FRAME_TO_PRESENT" : "NO_SAMPLES_TO_PLAY");

                cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
                p_decoder_writer->m_p_attached_src->Command(p_decoder_writer, &cmd);

            /* stop the events monitoring and then start again since in display chunk every time we get an event we unregister
               for the event and register event it's expected (especially in mor) to unregister and register again. even though cdi
               doesn't require it we want to be consistant with the behavior of normal playback.*/

                p_decoder_writer->StopDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_PRESENTED | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to remove from monitoring*/,
                    AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to remove from monitoring*/);

                if(p_decoder_writer->m_should_register_events == true)
                {
                    int frame_presented_event = 0;
                    if(p_decoder_writer->m_frame_presented_callback != NULL)
                    {
                        /* callback has been registered, we should register for frame presented as well */
                        frame_presented_event = VIDEO_DECODER_EVENT_FRAME_PRESENTED;
                    }
                    p_decoder_writer->StartDecoderMonitoring(frame_presented_event | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to add to monitoring*/,
                                AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to add to monitoring*/);
                }
            }
        }
        else
        {
            /* can happen as a result of raise conditon in the first step call aftre starting I-TM */
            XDEBUG_WARN1_0("got NO_FRAME_TO_PRESENT event in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME, ignoring!!");
        }
    }

    /* ======================== handle FRAME_DECODED event ========================*/
    if ((p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) && ((unsigned)events & VIDEO_DECODER_EVENT_FRAME_DECODED))
    {
        XDEBUG_TRACE1_0("got FRAME_DECODED event from the video decoder");

#ifdef CDI_PROXY_STEP_MONITOR_HACK
        /* ifdefs due to CQ1055551 */
        step_monitor_handle = HACK_STEP_MONITOR_HANDLE_FOR_MOR_AND_FOSH;
        XDEBUG_WARN1_1("HACK for MOR/FOSH setting step monitor handle received in frame decoded event to to %u",
               (*(DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).step_monitor_handle);
#else
        step_monitor_handle =
        (*(DECODER_EVENT_INFO*)nfy_data.data.nfy_requested_data.p_arg).step_monitor_handle ;
#endif

        XDEBUG_TRACE2_2("returned monitor id (%d) existing id : (%d)",
            step_monitor_handle,
            p_decoder_writer->m_step_iframe_monitor_id);

        if (step_monitor_handle!= p_decoder_writer->m_step_iframe_monitor_id)
        {
            XDEBUG_TRACE1_2("returned monitor differs from cached one: "
                    "returned (%d) new (%d)",
                    step_monitor_handle,
                    p_decoder_writer->m_step_iframe_monitor_id);
        }
        /* catch a race condition: this frame decode has already been aborted due to
           an expired timer, but the frame decoded event arrived just before the abort
           actually took effect; ignore this event. */
        else if (step_monitor_handle == p_decoder_writer->m_last_cancelled_step_monitor_id)
        {
            XDEBUG_TRACE1_1("returned monitor (%d) has already been aborted - "
                    "ignoring frame decoded event",
                    step_monitor_handle);
        }
        else /* frame decoded ok - fire a frame decoded event to fsm */
        {
            fsm_event.type = E_DW_STEP_EVENT_TYPE_FRAME_DECODED;
            p_decoder_writer->DecoderWriterStepFsm(&fsm_event);
        }
    }

    /* ======================== handle FRAME_PRESENTED event ========================*/
    if ((p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) && ((unsigned)events & VIDEO_DECODER_EVENT_FRAME_PRESENTED))
    {
        XDEBUG_TRACE1_0("received FRAME_PRESENTED event");

        if(p_decoder_writer->m_frame_presented_callback != NULL)
        {
            /* firstly unsubscribe frame presented event - we must unregister and register for all other events in order to do so */
            p_decoder_writer->StopDecoderMonitoring(VIDEO_DECODER_EVENT_FRAME_PRESENTED | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to remove from monitoring*/,
                            AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to remove from monitoring*/);

            if(p_decoder_writer->m_should_register_events == true)
            {
                p_decoder_writer->StartDecoderMonitoring(VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to add to monitoring*/,
                                AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to add to monitoring*/);
            }

            /* cancel the timer in case of frame_decoded event from the decoder got as expected */
            if (p_decoder_writer->m_frame_presented_timer.IsSet() == XTRUE)
            {
                p_decoder_writer->m_frame_presented_timer.Cancel();
            }

            p_decoder_writer->m_frame_presented_callback(p_decoder_writer->m_frame_presented_callback_user_data, E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_DECODER);
            p_decoder_writer->m_frame_presented = XTRUE;
            // m_last_displayed_pts is not yet if frame not presented, do it now
            p_decoder_writer->UpdateLastDisplayedPtsOnFramePresented();
        }
    }

    /* ======================== handle UNRECOVERABLE_ERROR event ========================*/
    if (((p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) &&
         ((unsigned)events & VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR))
        ||
        ((p_decoder_writer->m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER) &&
         ((unsigned)events & AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR)))
    {
        XDEBUG_ERR1_1("%s decoder recieved UNRECOVERABLE_ERROR event",
              (p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) ?
              "VIDEO" : "AUDIO");

        p_decoder_writer->m_p_item->FatalError(MS_STATUS_DECODERS_ERROR);
    }
}
/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
                         DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT(p_query->tag == E_DEST_QUERY_TAG_READ_REQUIREMENTS);

    p_query->data.read_requirements_data.quantum_size_bytes = 1;
    p_query->data.read_requirements_data.alignment_bytes = 1;

}
/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::ReadNeeded(MS_SRC_PUSH  *p_caller,
                          const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");
    DECODER_WRITER_STEP_EVENT event;

    XDEBUG_TRACE3_1("Enter this=0x%p", this);

    event.data.p_read_needed_info = p_info;
    event.type = (p_info->header.is_discontinuity) ?
    E_DW_STEP_EVENT_TYPE_NEW_CHUNK :
    E_DW_STEP_EVENT_TYPE_SAME_CHUNK;

    DecoderWriterStepFsm(&event);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");

    DECODER_WRITER_STEP_EVENT event;

    XDEBUG_TRACE1_1("Called for %s", GetShortRoleName());

    event.type = E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED;

    DecoderWriterStepFsm(&event);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffers");
    XDEBUG_TRACE1_1("IN m_role=%s",GetFilterRoleToString(m_role));

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    /* Reset m_subtitle_is_sync flag when video or subtitle decoders empty its buffers.*/
    if(m_role==E_FILTER_ROLE_VIDEO_DECODER_WRITER || m_role==E_FILTER_ROLE_SUBTITLES_DECODER_WRITER){
        m_p_item->m_p_vid_decoder_writer->m_subtitle_is_sync = XFALSE;
        XI64SetLong(&m_p_item->m_p_vid_decoder_writer->m_subtitle_sync_pts, 0x80000000, 0);
    }
#endif

    EmptyBuffersInternal(EmptyBufferCallback);
}

/*****************************************************************************\
\private internal functions bodies
\*****************************************************************************/
void DECODER_WRITER_FILTER::SetAnchors(const XI64 *p_chunk_time, const XI64 *p_current_time)
{
    XI64Set(&m_chunk_time_anchor, p_chunk_time);
    XI64Set(&m_actual_time_anchor, p_current_time);
}

void DECODER_WRITER_FILTER::EmptyBuffersInternalX(CDI_SERVER_NFY_FUNC p_func)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersInternalX");
    XBOOL is_decoder_running = XBOOLIFY(m_decoder_speed != 0);

    XBOOL is_video_decoder = XTRUE;
    XBOOL is_audio_decoder = XTRUE;
    XBOOL is_subtitles_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER);

    XBOOL stop_video_decoder = XBOOLIFY(is_decoder_running && is_video_decoder);
    XBOOL stop_audio_decoder = XBOOLIFY(is_decoder_running && is_audio_decoder);
    XBOOL stop_subtitles_decoder = XBOOLIFY(is_decoder_running && is_subtitles_decoder);

    int video_decoder_fd = (is_video_decoder) ? m_p_item->m_p_vid_decoder_writer->m_decoder_fd : -1;
    int audio_decoder_fd = (is_audio_decoder) ? m_p_item->m_p_aud_decoder_writer->m_decoder_fd : -1;
    int subtitles_decoder_fd = (is_subtitles_decoder) ? m_decoder_fd : -1;
    int ignored_res = -1;

    m_bytes_of_reported_pes_packet=0;
    m_stored_bytes_in_pes_header_buffer=0;
    m_diagnostics_print_pes_header_counter=0;

    /* NOTE: the message and length are allowed to be static because the string is const. */
    static int length_flush_message = 0;
    static char flush_message[] = MS_MSG_START " **************************** FLUSH ************************* " MS_MSG_END;
    if (length_flush_message == 0)
    {
        length_flush_message=strlen(flush_message);
    }
    XDEBUG_WARN1_4("EmptyBuffersInternalX is_video_decoder=%d,stop_video_decoder=%d,is_audio_decoder=%d,stop_audio_decoder=%d",
                   is_video_decoder,stop_video_decoder,is_audio_decoder,stop_audio_decoder);
    /* flush the buffers */
    CDISERVER_EmptyBuffers(
    m_p_item->GetXconnection(),
    is_video_decoder, /* clear video if exists */
    stop_video_decoder, /* stop video decoder if running */
    video_decoder_fd, /*video decoder fd*/
    is_audio_decoder, /* clear audio if exists */
    stop_audio_decoder, /* stop audio decoder if running */
    audio_decoder_fd, /*audio decoder fd*/
    is_subtitles_decoder, /* clear subtitles if exists */
    stop_subtitles_decoder, /* stop subtitles decoder if running */
    subtitles_decoder_fd, /*subtitles decoder fd*/
    p_func,
    this);

    if( m_diagnostics_fd != -1 )
    {
        ignored_res = write(m_diagnostics_fd,flush_message,length_flush_message);
    }

    m_is_decoder_flushed = XTRUE;
}

void DECODER_WRITER_FILTER::EmptyBuffersInternal(CDI_SERVER_NFY_FUNC p_func)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersInternal");
    XBOOL is_decoder_running = XBOOLIFY(m_decoder_speed != 0);

    XBOOL is_video_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);
    XBOOL is_audio_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER);
    XBOOL is_subtitles_decoder = XBOOLIFY(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER);

    XBOOL stop_video_decoder = XBOOLIFY(is_decoder_running && is_video_decoder);
    XBOOL stop_audio_decoder = XBOOLIFY(is_decoder_running && is_audio_decoder);
    XBOOL stop_subtitles_decoder = XBOOLIFY(is_decoder_running && is_subtitles_decoder);

    int video_decoder_fd = (is_video_decoder) ? m_decoder_fd : -1;
    int audio_decoder_fd = (is_audio_decoder) ? m_decoder_fd : -1;
    int subtitles_decoder_fd = (is_subtitles_decoder) ? m_decoder_fd : -1;
    int ignored_res = -1;

    m_bytes_of_reported_pes_packet=0;
    m_stored_bytes_in_pes_header_buffer=0;
    m_diagnostics_print_pes_header_counter=0;

    /* NOTE: the message and length are allowed to be static because the string is const. */
    static int length_flush_message = 0;
    static char flush_message[] = MS_MSG_START " **************************** FLUSH ************************* " MS_MSG_END;
    if (length_flush_message == 0)
    {
        length_flush_message=strlen(flush_message);
    }

    /* flush the buffers */
    CDISERVER_EmptyBuffers(
    m_p_item->GetXconnection(),
    is_video_decoder, /* clear video if exists */
    stop_video_decoder, /* stop video decoder if running */
    video_decoder_fd, /*video decoder fd*/
    is_audio_decoder, /* clear audio if exists */
    stop_audio_decoder, /* stop audio decoder if running */
    audio_decoder_fd, /*audio decoder fd*/
    is_subtitles_decoder, /* clear subtitles if exists */
    stop_subtitles_decoder, /* stop subtitles decoder if running */
    subtitles_decoder_fd, /*subtitles decoder fd*/
    p_func,
    this);

    if( m_diagnostics_fd != -1 )
    {
        ignored_res = write(m_diagnostics_fd,flush_message,length_flush_message);
    }

    m_is_decoder_flushed = XTRUE;
}

void DECODER_WRITER_FILTER::FlushAndWriteStalledInfo(void)
{
    EmptyBuffersInternal(FlushBeforeWriteCompleted);
}

void DECODER_WRITER_FILTER::FlushAndWriteStalledInfoX(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FlushAndWriteStalledInfoX");
    EmptyBuffersInternalX(FlushBeforeWriteCompletedX);
    XDEBUG_WARN1_0("FlushAndWriteStalledInfoX");
}

void DECODER_WRITER_FILTER::WriteToDecoder(const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    DECODER_WRITE_DATA write_data;
    SRC_PUSH_DATA_WAS_READ_INFO  data_was_read_info;
    const DEST_CONTENT_HEADER     *p_header = &p_info->header;
    XI64 last_written_video_pts_as_xi64, last_written_audio_pts_as_xi64;
    uint64_t last_written_video_pts_in_64 = 0, last_written_audio_pts_in_64 = 0;
    XULONG   last_written_video_pos_in_milli = 0, last_written_audio_pos_in_milli = 0;

    XDEBUG_DEFINE_FUNC_INFO("WriteToDecoder");

    write_data.p_private_data = this;

    /* If the PTS value in the header is valid then store for later retrieval. */
    if ((XULONG) MSUTILS::XI64Hi(&p_info->header.pes_data_info.pts) != 0x80000000)
    {
        XDEBUG_TRACE1_3("Storing m_last_written_pts %lld m_role=%s cop=%u",
                        (int64_t) MSUTILS::XI64Hi(&p_info->header.pes_data_info.pts) << 32 |
                        MSUTILS::XI64Low(&p_info->header.pes_data_info.pts),GetFilterRoleToString(m_role),p_info->header.is_change_in_period);
        XI64Set(&m_last_written_pts, &p_info->header.pes_data_info.pts);
        if(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
        {
            last_written_video_pts_as_xi64 = m_last_written_pts;

            /* convert the PTS to time. time is in MILL so need to divide in 90 */
            last_written_video_pts_in_64 = (uint64_t)((uint64_t)MSUTILS::XI64Hi(&last_written_video_pts_as_xi64) << 32 | MSUTILS::XI64Low(&last_written_video_pts_as_xi64));
            last_written_video_pos_in_milli = (uint32_t)(last_written_video_pts_in_64 / 90ULL);

            ms_video_decoder_buffer.lastWrittenPosition = last_written_video_pos_in_milli;
        }
        else if(m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER)
        {
            last_written_audio_pts_as_xi64 = m_last_written_pts;

            /* convert the PTS to time. time is in MILL so need to divide in 90 */
            last_written_audio_pts_in_64 = (uint64_t)((uint64_t)MSUTILS::XI64Hi(&last_written_audio_pts_as_xi64) << 32 | MSUTILS::XI64Low(&last_written_audio_pts_as_xi64));
            last_written_audio_pos_in_milli = (uint32_t)(last_written_audio_pts_in_64 / 90ULL);

            ms_audio_decoder_buffer.lastWrittenPosition = last_written_audio_pos_in_milli;
        }

        /*is_change_in_period is false incase of trick play(rewind/forward) so subtitle sync flow not applicable to trick play. */
        if((XTRUE==p_info->header.is_change_in_period) &&
            (m_role==E_FILTER_ROLE_VIDEO_DECODER_WRITER) )
        {
            xint64_t subtitle_sync_pts = 0;
            m_subtitle_is_sync = XTRUE;
            XI64Set(&m_subtitle_sync_pts, &p_info->header.pes_data_info.pts);
            MSUTILS::XI64_to_xint64_t(&m_subtitle_sync_pts,&subtitle_sync_pts);
            XDEBUG_TRACE1_1("[multiperiod_dbg:]Subtitle needs to synchronized. Because period_change triggered here.subtitle_sync_pts[%lld]",subtitle_sync_pts);
        }
        else if (m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER && m_p_item->m_p_vid_decoder_writer->m_subtitle_is_sync == XTRUE)
        {   /* Need to reset subtitle sync flag if BufferPump pumping fsm state is COP for A/V/S
                and user do the subtitle lang change, in this case resume of subtitle delivery
                wont be setting pumping fsm to COP so sync flag is not required.*/
            XDEBUG_TRACE1_0("[multiperiod_dbg:]Subtitle getting delivered so reset sync flag");
            m_p_item->m_p_vid_decoder_writer->m_subtitle_is_sync = XFALSE;
            XI64SetLong(&m_p_item->m_p_vid_decoder_writer->m_subtitle_sync_pts, 0x80000000, 0);
        }
    }

    /* Initialize the stop sign to false and pass a pointer to the worker thread */
    m_stop_sign = XFALSE;
    write_data.p_stop_sign = &m_stop_sign;

    write_data.read_needed_info = *p_info;
    write_data.decoder_fd = m_decoder_fd;
    write_data.xcon = m_p_item->GetXconnection();
    write_data.decoder_type = m_role;
    write_data.diagnostics_fd = m_diagnostics_fd;

    m_is_decoder_flushed = XFALSE;

    if (m_diagnostics_print_pes_header_frequency != 0)
    {
        PrintPesHeadersToLog(&p_info->header);
    }

    THREAD_POOL_SwitchToThread(DecoderServerWriteToDecoder,
                   E_THREAD_POOL_TYPE_DECODER_WRITER,
                   0, /* user data */
                   (void*)&write_data,
                   sizeof(write_data),
                   DecoderWriterOperationToString(E_DECODER_WRITER_OP_WRITE_TO_DECODER));
}

void DECODER_WRITER_FILTER::StepIframe()
{
    XDEBUG_DEFINE_FUNC_INFO("StepIframe");

    STEP_IFRAME_REQUEST step_request;

    /* Step iframe is relevant only for video decoder */
    MS_ASSERT(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);

    step_request.p_private_data = this;
    step_request.video_dcecoder_fd = m_decoder_fd;
    step_request.xcon = m_p_item->GetXconnection();

    /* set an internal timer in case we'll not get the FRAME_DECODED notification from the driver (in general shouldn't happen) */
    m_frame_decoded_timer.Set(FRAME_DECODED_TIMEOUT_MILLI);

    THREAD_POOL_SwitchToThread(DecoderServerStepIframe,
                   E_THREAD_POOL_TYPE_DECODER_WRITER,
                   0, /* user data */
                   (void*)&step_request,
                   sizeof(step_request),
                   DecoderWriterOperationToString(E_DECODER_WRITER_OP_STEP_IFRAME));
}

void DECODER_WRITER_FILTER::FrameDecodedTimerCallback(_in_ TIMER_EVENT  event,
                              _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FrameDecodedTimerCallback");

    DECODER_WRITER_FILTER       *p_decoder_writer = (DECODER_WRITER_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
        XDEBUG_WARN1_0("frame decoded timer was expired, recovering...");
        /*aborting the step*/
        p_decoder_writer->AbortStep();
    }

    return;
}

void DECODER_WRITER_FILTER::AbortStep()
{
    XDEBUG_DEFINE_FUNC_INFO("AbortStep");

    STEP_IFRAME_REQUEST step_request;

    /* Abort Step iframe is relevant only for video decoder */
    MS_ASSERT(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);

    step_request.p_private_data = this;
    step_request.video_dcecoder_fd = m_decoder_fd;
    step_request.xcon = m_p_item->GetXconnection();

#ifndef CDI_PROXY_STEP_MONITOR_HACK
    m_last_cancelled_step_monitor_id = m_step_iframe_monitor_id;
#else
    XDEBUG_WARN1_0("Not setting m_last_cancelled_step_monitor_id in MOR/FOSH/MHA due to CDI_PROXY_STEP_MONITOR_HACK");
#endif

    THREAD_POOL_SwitchToThread(DecoderServerAbortStepIframe,
                   E_THREAD_POOL_TYPE_DECODER_WRITER,
                   this, /* user data */
                   (void*)&step_request,
                   sizeof(step_request),
                   DecoderWriterOperationToString(E_DECODER_WRITER_OP_ABORT_STEP_IFRAME));
    return;
}

void DECODER_WRITER_FILTER::DecoderWriterStepAborted(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderWriterStepAborted");

    DECODER_WRITER_FILTER     *p_decoder_writer = (DECODER_WRITER_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    DECODER_WRITER_STEP_EVENT    fsm_event;

    XDEBUG_TRACE1_0("step iframe was aborted");

    fsm_event.type = E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED;
    p_decoder_writer->DecoderWriterStepFsm(&fsm_event);

    return;
}

XULONG DECODER_WRITER_FILTER::GetTimeLeftForChunk(const XI64 *p_current_chunk, const XI64 *p_current_time, XLONG speed)
{
    XDEBUG_DEFINE_FUNC_INFO("GetTimeLeftForChunk");

    XULONG time_left = 0;
    XLONG  zero = 0;

    XI64 xi64_1000;
    XI64 abs_speed64;
    XI64 relative_chunk_time; /* chunk time relative to chunks anchor */
    XI64 relative_clock_time;  /* clock time relative to clock anchor */
    XI64 time_to_play;

    XI64 time_left64;

    XDEBUG_ASSERT(speed != 0);

    XI64SetLong(&xi64_1000, 0, 1000);
    XI64SetLong(&abs_speed64, 0, (speed > 0) ? (XULONG)speed : (XULONG)(-1*speed));

    if (speed > 0)
    {
        XI64Sub(&relative_chunk_time, p_current_chunk, &m_chunk_time_anchor); /* relative_chunk_time = p_current_chunk - chunk_anchor */
    }
    else
    {
        XI64Sub(&relative_chunk_time, &m_chunk_time_anchor, p_current_chunk); /* relative_chunk_time = chunk_anchor - p_current_chunk */
    }

    XI64Mul(&time_to_play, &relative_chunk_time, &xi64_1000); /* time_to_play = relative_chunk_time * 1000 */
    XI64Div(&time_to_play, &time_to_play, &abs_speed64); /* time_to_play = time_to_play / speed64 */

    XI64Sub(&relative_clock_time, p_current_time, &m_actual_time_anchor);

    if (XI64GE(&relative_clock_time, &time_to_play))
    {
        time_left = 0;
    }
    else
    {
        XI64Sub(&time_left64, &time_to_play, &relative_clock_time);
        XI64GetLong(&time_left64, &zero, &time_left);
        MS_ASSERT(zero == 0);
    }

    return time_left;
}

XBOOL DECODER_WRITER_FILTER::IsAudioOnly(void)
{
    XDEBUG_DEFINE_FUNC_INFO("IsAudioOnly");
    ITEM_VARIABLE       item_var;
    XBOOL               audio_only = XFALSE;
    XBOOL               has_audio = XFALSE , has_video = XFALSE;

    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_VIDEO,
    &item_var);

    has_video = item_var.u.has_video.result;

    /* check whether there are audio and video in the stream */
    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_AUDIO,
    &item_var);

    has_audio = item_var.u.has_audio.result;

    if(has_video == XFALSE)
    {
        MS_ASSERT(has_audio == XTRUE);
        audio_only = XTRUE;
    }

    return audio_only;
}

XBOOL DECODER_WRITER_FILTER::IsInterlacedScanType()
{
    int res = -1;
    XBOOL is_interlaced = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("IsInterlacedScanType");

    res = MS_CDI_PROXY_VideoDecoderGetScanType(m_p_item->GetXconnection(), m_decoder_fd, m_caps_version, m_parameter_version, &is_interlaced);

    XDEBUG_TRACE1_2("DECODER_WRITER_FILTER::GetScanType: is_interlaced scan_type = %d, res = %d", is_interlaced, res);

    MS_ASSERT(res == 0);

   return is_interlaced;
}

void DECODER_WRITER_FILTER::CheckVideoProfileChangeTimerCallback(TIMER_EVENT timer_event, void *p_timer_owner)
{
    XLONG  high = 0;
    XULONG pts = 0;
    XI64 pts_to_be_used;
    xint64_t pts_to_be_used_xint64 = 0;
    xint64_t pts_last_profile_checked = 0;

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_timer_owner;

    XDEBUG_DEFINE_FUNC_INFO("CheckVideoProfileChangeTimerCallback");

    if (timer_event == E_TIMER_EVENT_TICKED)
    {

        if(p_decoder_writer->m_is_in_iframe_tm == XTRUE)
        {
            XDEBUG_TRACE1_1("I_FRAME MODE : pts_to_be_used = %llu", p_decoder_writer->m_last_written_pts);
            pts_to_be_used = p_decoder_writer->m_last_written_pts;
        }
        else
        {
            /* Normal play mode */
            XI64GetLong(&(p_decoder_writer->m_last_profile_checked_pts), &high, &pts);

            if( (p_decoder_writer->m_frame_presented != XTRUE) && ((high & 0x80000000) == 0x80000000) )
            {
                pts_to_be_used = p_decoder_writer->m_last_written_pts;
            }
            else
            {
                pts_to_be_used = p_decoder_writer->m_last_displayed_pts;
            }

            high = 0;
            pts = 0;

            XDEBUG_TRACE2_3("NORMAL PLAY MODE : pts_to_be_used = %llu, p_decoder_writer->m_last_written_pts = %llu, p_decoder_writer->m_last_displayed_pts = %llu", p_decoder_writer->m_last_displayed_pts, p_decoder_writer->m_last_written_pts, p_decoder_writer->m_last_displayed_pts);
        }

        XI64GetLong(&pts_to_be_used, &high, &pts);

        MSUTILS::XI64_to_xint64_t(&(pts_to_be_used), &pts_to_be_used_xint64);
        MSUTILS::XI64_to_xint64_t(&(p_decoder_writer->m_last_profile_checked_pts), &pts_last_profile_checked);

        if( ((high & 0x80000000) != 0x80000000) && (pts_to_be_used_xint64 != pts_last_profile_checked) )
        {
            /* Check for profile change if pts is valid and first frame is presented and not already checked profile change for this pts */
            XDEBUG_TRACE2_1("Using pts value %llu for checking VIDEO PROFILE change", pts_to_be_used);

            p_decoder_writer->m_last_profile_checked_pts = pts_to_be_used;

            p_decoder_writer->m_p_item->CheckStreamProfileChange(pts_to_be_used);
        }
        else
        {
             XDEBUG_TRACE2_1("Invalid last displayed PTS/same PTS for which profile change already checked, p_decoder_writer->m_last_profile_checked_pts = %llu", p_decoder_writer->m_last_profile_checked_pts);
        }
    }
}

void DECODER_WRITER_FILTER::CacheLastDisplayedPts(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CacheLastDisplayedPts");
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER *) p_data->p_user_data;
    XI64 last_displayed_video_pts_as_xi64;
    uint64_t last_displayed_video_pts_in_64 = 0;
    XULONG   last_displayed_video_pos_in_milli = 0;

    /* Make sure we do not attempt to cache invalid PTS.
     */
    if(p_data->ms_status == MS_STATUS_OK)
    {
        /* Cache the decoder PTS in m_last_displayed_pts only after the first frame is presented to have valid data */
        if (((p_data->data.pts_data.high & 0x80000000) != 0x80000000) && (p_decoder_writer->m_frame_presented == XTRUE))
        {
            XI64SetLong(&(p_decoder_writer->m_last_displayed_pts), p_data->data.pts_data.high, p_data->data.pts_data.low);
            XDEBUG_TRACE2_2("Cache ld_pts high:0x%08x low:0x%08x",p_data->data.pts_data.high,p_data->data.pts_data.low);
            last_displayed_video_pts_as_xi64 = p_decoder_writer->m_last_displayed_pts;
            /* convert the PTS to time. time is in MILL so need to devide in 90 */
            last_displayed_video_pts_in_64 = (uint64_t)((uint64_t)MSUTILS::XI64Hi(&last_displayed_video_pts_as_xi64) << 32 | MSUTILS::XI64Low(&last_displayed_video_pts_as_xi64));
            last_displayed_video_pos_in_milli = (uint32_t)(last_displayed_video_pts_in_64 / 90ULL);
        }
        else{
            XDEBUG_TRACE1_0("Either PTS is Invalid or Frame presented is not True");
            if((p_data->data.pts_data.high & 0x80000000) == 0x80000000)
            {
                last_displayed_video_pos_in_milli = INVALID_POSITION;
            }
            else if (((p_data->data.pts_data.high & 0x80000000) != 0x80000000) && (p_decoder_writer->m_frame_presented == XFALSE))
            {
                last_displayed_video_pos_in_milli = 0;
            }
        }
        p_decoder_writer->ms_video_decoder_buffer.lastDisplayedPosition = last_displayed_video_pos_in_milli;
    }

    if(p_decoder_writer->m_cache_last_displayed_pts_timer.IsSet() == XFALSE)
        p_decoder_writer->m_cache_last_displayed_pts_timer.Set(CACHE_LAST_DISPLAYED_PTS_TIMEOUT_MILLI);

    if(p_decoder_writer->m_video_profile_check_timer.IsSet() == XFALSE)
        p_decoder_writer->m_video_profile_check_timer.Set(VIDEO_PROFILE_CHECK_TIMEOUT_MILLI);
}

XI64 DECODER_WRITER_FILTER::GetLastDisplayedPts(void)
{
    XLONG phigh; XULONG plow;

    XI64GetLong(&m_last_displayed_pts,&phigh,&plow);
    return m_last_displayed_pts;
}

void DECODER_WRITER_FILTER::UpdateLastDisplayedPtsOnFramePresented(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateLastDisplayedPtsOnFramePresented");
    CDISERVER_GetPts(m_p_item->GetXconnection(),
                     -1,
                     m_decoder_fd,
                     E_CDISERVER_PTS_SOURCE_VIDEO_DECODER,
                     CacheLastDisplayedPts,
                     this);
}

void DECODER_WRITER_FILTER::PollLastDisplayedPts(void)
{
    XDEBUG_DEFINE_FUNC_INFO("PollLastDisplayedPts");
    CDISERVER_GetPts(m_p_item->GetXconnection(),
                     -1,
                     m_decoder_fd,
                     E_CDISERVER_PTS_SOURCE_VIDEO_DECODER,
                     CacheLastDisplayedPts,
                     this);
    if((XTRUE==m_subtitle_is_sync) &&
        (m_role==E_FILTER_ROLE_VIDEO_DECODER_WRITER) &&
        ((XULONG) MSUTILS::XI64Hi(&m_subtitle_sync_pts) != 0x80000000)&&
        ((XULONG) MSUTILS::XI64Hi(&m_last_displayed_pts) != 0x80000000))
    {
        xint64_t subtitle_sync_pts = 0;
        xint64_t last_displayed_pts = 0;
        MSUTILS::XI64_to_xint64_t(&m_subtitle_sync_pts,&subtitle_sync_pts);
        MSUTILS::XI64_to_xint64_t(&m_last_displayed_pts,&last_displayed_pts);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
        /* subtitle sync for multi period dash content.
        if last displayed pts matches with upcoming period video start pts (subtitle_sync_pts) then resume
        subtitle delivery.
        SUBTITLE_SYNC_OFFSET is required to consider case when pollLastDisplayedPts is not called during period change.
        Below possible PTS values are validated,
        Continiuous PTS usecases: (i.e Both Period1 and Period2 are same content)
        1.P1_end 29th PTS, P2_start 30thPTS => subtitle_sync_pts =30
        Discontiniuous PTS usecases: (i.e Both Period1 and Period2 are different content)
        1.P1_end 29th PTS, P2_start 0thPTS => subtitle_sync_pts =0
        2.P1_end 59th PTS, P2_start 30thPTS => subtitle_sync_pts =30
        1.P1_end 29th PTS, P2_start 120thPTS => subtitle_sync_pts =120
        */
        if((subtitle_sync_pts<=last_displayed_pts)&&(subtitle_sync_pts+SUBTITLE_SYNC_OFFSET >= last_displayed_pts))
        {
            SRC_CMD            cmd;
            MS_MIL_DBG_3("[multiperiod_dbg:]Resume subtitle command sent to bufferpump. lastdisplay_pts:%lld subtitle_sync_pts:%lld m_subtitle_is_sync=%u"
                ,last_displayed_pts,subtitle_sync_pts,m_subtitle_is_sync);
            cmd.tag = E_SRC_CMD_RESUME_SUBTITLE;
            m_p_attached_src->Command(this, &cmd);
            m_subtitle_is_sync = XFALSE;
            XI64SetLong(&m_subtitle_sync_pts, 0x80000000, 0);
        }
        else
        {
            XDEBUG_WARN1_3("[multiperiod_dbg:]Failed to resume subtitle. Because lastdisplay_pts:%lld not match with subtitle_sync_pts:%lld m_subtitle_is_sync=%u"
                ,last_displayed_pts,subtitle_sync_pts,m_subtitle_is_sync);
        }
#endif
    }
}

void DECODER_WRITER_FILTER::CacheLastDisplayedPtsTimerCallback(TIMER_EVENT timer_event, void *p_timer_owner)
{
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_timer_owner;

    if (timer_event == E_TIMER_EVENT_TICKED)
    {
        p_decoder_writer->PollLastDisplayedPts();
    }
}

void DECODER_WRITER_FILTER::DecoderWriterStepFsm(DECODER_WRITER_STEP_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("DecoderWriterStepFsm");

    const XI64                  *p_chunk_time;
    XI64                         current_time64;
    XLONG                        time_left;
    SRC_PUSH_DATA_WAS_READ_INFO  data_was_read_info;
    SRC_CMD                      cmd;

    XDEBUG_TRACE1_4("%s 0x%p received event %s at state %s",
            GetShortRoleName(),
            this,
            StepEventTypeToString(p_event->type),
            StepStateToString());

    XI64SetLong(&current_time64, 0, MS_PORT_GetTimeInMilli());

    switch (p_event->type)
    {
        case E_DW_STEP_EVENT_TYPE_NEW_CHUNK:
            p_chunk_time = &p_event->data.p_read_needed_info->header.first_packet_time_stamp;
            if (XI64Low(p_chunk_time)!=0xFFFFFFFF)
            {
                m_last_written_chunk_time = *p_chunk_time;
            }
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    m_step_state = E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY;
                    SetAnchors(p_chunk_time, &current_time64);
                    /* When DASH(multiperiod) period chage usecases.
                    Playback again will resume from 0th PTS for new period,during this scenario audio loss happened.
                    Because of PTS discontinuity this issue happened,after flush its works fine.
                    */
                    if(XTRUE == p_event->data.p_read_needed_info->header.is_change_in_period)
                    {
                        /* save the chunk as we need to flush and possibly wait before writing the data */
                        m_stalled_read_needed_info = *p_event->data.p_read_needed_info;
                        XDEBUG_TRACE1_1("[multiperiod_dbg:]Flushing the [%s] decoder. Due to period changed", GetFilterRoleToString(m_role));
                        /*
                        * On Subtitle lang change decoder state will set to idle due to reset fsm.
                        * FlushAndWriteStalledInfoX() is called only for Video decoder because it will take care of stop-flush-start for both audio & Video.
                        * Audio loss issue seen on DAI period transition with earlier sequece of calling stop-flush-start for respective decoders.
                        * Broadcom asked to do stop - flush - start for both deocders together intead of independently.
                        */
                        if(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER){
                            FlushAndWriteStalledInfoX();
                        }
                        else if(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
                        {
                            FlushAndWriteStalledInfo();
                        }
                    }
                    else
                    {
                        WriteToDecoder(p_event->data.p_read_needed_info);
                    }
                    break;
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                    /* save the chunk as we need to flush and possibly wait before writing the data */
                    m_stalled_read_needed_info = *p_event->data.p_read_needed_info;
                    time_left = GetTimeLeftForChunk(p_chunk_time, &current_time64, m_user_speed);
                    /* time_left is not zero when DASH(multiperiod) period chage usecases.
                    Once midroll-ad period completes, playback will resume from previous period last PTS.
                    In this case time_left is not Zero. So now additional condition added if period_changed
                    also lets do the flush jobs.
                    */
                    if(( time_left == 0 )||( XTRUE == p_event->data.p_read_needed_info->header.is_change_in_period ))
                    {
                        XDEBUG_WARN1_1("[multiperiod_dbg:]Late in receiving new TM chunk (starvation) - re anchoring the decoder[%s]", GetFilterRoleToString(m_role));
                        SetAnchors(p_chunk_time, &current_time64);
                        /*
                        * FlushAndWriteStalledInfoX() is called only for Video decoder because it will take care of stop-flush-start for both audio & Video.
                        * Audio loss issue seen on DAI period transition with earlier sequece of calling stop-flush-start for respective decoders.
                        * Broadcom asked to do stop - flush - start for both deocders together intead of independently.
                        */
                        if( XTRUE == DashPeriodChangeAVSyncHandling )
                        {
                            if(m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
                            {
                                FlushAndWriteStalledInfoX();
                            }
                            else if(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
                            {
                                FlushAndWriteStalledInfo();
                            }
                            else
                            {
                                XDEBUG_WARN1_0("[multiperiod_dbg:] No need to handle Audio decoder During COP");
                            }
                        }
                        else
                        {
                            FlushAndWriteStalledInfo();
                        }
                    }
                    else
                    {
                        m_step_state = E_DECODER_WRITER_STEP_STATE_STALLING;
                        m_step_timer.Set(time_left);
                    }
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_NEW_CHUNK not expected while in E_DECODER_WRITER_STEP_STATE_STALLING");
                    break;
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_NEW_CHUNK not expected in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME");
                    break;
                }
            break;
        case E_DW_STEP_EVENT_TYPE_SAME_CHUNK:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                    /* stay at same state */
                    WriteToDecoder(p_event->data.p_read_needed_info);
                    break;
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    m_step_state = E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY;
                    WriteToDecoder(p_event->data.p_read_needed_info);
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_SAME_CHUNK not expected while in E_DECODER_WRITER_STEP_STATE_STALLING");
                    break;
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_SAME_CHUNK not expected in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME");
                    break;
            }
            break;
        case E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                    m_step_state = E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY;
                    FlushAndWriteStalledInfo();
                    break;
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED not expected while in E_DECODER_WRITER_STEP_STATE_IDLE");
                    break;
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED not expected while in E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY");
                    break;
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED not expected in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME");
                    break;
            }
            break;
        case E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                    XDEBUG_TRACE1_1("CancelReadNeeded m_role=%s",GetFilterRoleToString(m_role));
                    m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;
                    m_stop_sign = XTRUE; /* not sure this will help. datwasread does not change fsm's state */
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                    m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;
                    m_step_timer.Cancel();

                    data_was_read_info.bytes_read = 0;
                    data_was_read_info.processing_done = XTRUE;
                    m_p_attached_src->DataWasRead(this,
                                  MS_STATUS_OK,
                                  &data_was_read_info);
                    break;
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED not expected while in E_DECODER_WRITER_STEP_STATE_IDLE");
                    break;
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED not expected in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME");
                    break;
            }
            break;
        case E_DW_STEP_EVENT_TYPE_RESET_FSM:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    XI64SetLong(&m_last_written_chunk_time, 0x80000000, 0);
                    m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_RESET_FSM not expected while in E_DECODER_WRITER_STEP_STATE_STALLING");
                    break;
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_RESET_FSM not expected in E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME");
                    break;
            }
            break;
        case E_DW_STEP_EVENT_TYPE_STEP_IFRAME:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                    m_step_state = E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME;
                    StepIframe();
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_STEP_IFRAME is not expected in this state");
                    break;
            }
            break;
        case E_DW_STEP_EVENT_TYPE_FRAME_DECODED:
        case E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED:
            switch(m_step_state)
            {
                case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
                    XDEBUG_TRACE1_0("Iframe was successfully decoded");
                    /* cancel the timer in case of frame_decoded event from the decoder got as expected */
                    if (m_frame_decoded_timer.IsSet() == XTRUE)
                    {
                        m_frame_decoded_timer.Cancel();
                    }

                    /* this Iframe cycle is done move back to idle state */
                    m_step_state = E_DECODER_WRITER_STEP_STATE_IDLE;

                    cmd.tag = E_SRC_CMD_FRAME_DECODED;
                    m_p_attached_src->Command(this, &cmd);
                    break;
                case E_DECODER_WRITER_STEP_STATE_STALLING:
                case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
                case E_DECODER_WRITER_STEP_STATE_IDLE:
                    MS_ASSERT_ZERO("E_DW_STEP_EVENT_TYPE_FRAME_DECODED or E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED is not expected in this state");
                    break;
            }
            break;
        default:
            XDEBUG_ERR1_1("Unknown event %d", p_event->type);
            MS_ASSERT_ZERO("Unknown event");
            break;
    }
}

void DECODER_WRITER_FILTER::TimerExpired(TIMER_EVENT   timer_event,
                        void         *p_timer_owner)
{
    DECODER_WRITER_STEP_EVENT event;
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_timer_owner;

    if (timer_event == E_TIMER_EVENT_TICKED)
    {
        event.type = E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED;
        p_decoder_writer->DecoderWriterStepFsm(&event);
    }
}

void DECODER_WRITER_FILTER::HandlePrepareDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareDecoderJob");

    HANDLE_PREPARE_REQUEST request;
    int cdi_encoding_type = 0;
    ITEM_VARIABLE item_var;
    XBOOL         has_video = XFALSE;
    ITEM_VIDEO_ENCODING_TYPE    enc_type;

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

    XDEBUG_TRACE1_0("Enter");

    MS_ASSERT((job_id == MS_JOB_ID_PREPARE_VIDEO_DECODER) ||
          (job_id == MS_JOB_ID_PREPARE_AUDIO_DECODER) ||
          (job_id == MS_JOB_ID_PREPARE_SUBTITLES_DECODER));

    MS_ASSERT(operation == E_JOB_OPERATION_DO ||
          operation == E_JOB_OPERATION_UNDO);

    request.operation = operation;
    request.job_id = job_id;
    request.p_private_data = p_decoder_writer;
    request.xcon = p_decoder_writer->m_p_item->GetXconnection();
    request.role = p_decoder_writer->m_role;

    /* we need to know the video encoding type so we can later query the decoder capabilities*/
    p_decoder_writer->m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_VIDEO,
    &item_var);

    has_video = item_var.u.has_video.result;

    if (p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER && has_video)
    {
        p_decoder_writer->m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
            &item_var);

        enc_type = item_var.u.video_encoding.type;

        if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
        }
        else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
        }
        else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG1)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
        }
        else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_P2;
        }
        else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_VC1)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_VC1;
        }
        else if (enc_type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC)
        {
            cdi_encoding_type = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
        }
        else
        {
            /* comment to suppress MISRA.IF.NO_ELSE */
            MS_ASSERT_ZERO("no video encoding type...");
        }
    }

    /* we put the encoding type on the request so when we switch the context we'll do the CDI call*/
    request.cdi_encoding_type = cdi_encoding_type;

    if((operation == E_JOB_OPERATION_DO))
    {
        memcpy(request.decoder_dev_name, p_decoder_writer->m_decoder_dev_name, NDS_MAX_DEV_LENGTH);
        request.fd = -1;
    }
    else
    {
        request.decoder_dev_name[0] = 0;
        request.fd = p_decoder_writer->m_decoder_fd;
    }

    THREAD_POOL_SwitchToThread(DecoderServerOpenDecoder,
                   E_THREAD_POOL_TYPE_DECODER_WRITER,
                   0, /* user data */
                   (void*)&request,
                   sizeof(request),
                   DecoderWriterOperationToString(E_DECODER_WRITER_OP_PREPARE_DECODER_JOB));
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::HandleResolveDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveDecoderJob");

    MS_DEVICE_TYPE        devs[1];

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

    MS_ASSERT((job_id == MS_JOB_ID_RESOLVE_VIDEO_DECODER) ||
          (job_id == MS_JOB_ID_RESOLVE_AUDIO_DECODER) ||
          (job_id == MS_JOB_ID_RESOLVE_SUBTITLES_DECODER));
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    if (job_id == MS_JOB_ID_RESOLVE_VIDEO_DECODER)
    {
        devs[0] = E_MS_DEV_TYPE_VIDEO_DECODER;
    }
    else if (job_id == MS_JOB_ID_RESOLVE_AUDIO_DECODER)
    {
        devs[0] = E_MS_DEV_TYPE_AUDIO_DECODER;
    }
    else
    {
        MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_SUBTITLES_DECODER);
        devs[0] = E_MS_DEV_TYPE_SUBTITLES_DECODER;
    }

    DEVRESOLVER_ResolveDevice(p_decoder_writer->m_p_item->GetXconnection(),
                  devs,
                  1,
                  p_decoder_writer,
                  ResolveDecoderCallback);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::ResolveDecoderCallback(void                  *p_user_data,
                              XCONNECTION            xconn,
                              RESOLVE_DEVICE_RESULT *p_results,
                              int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveDecoderCallback");

    DECODER_WRITER_FILTER     *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;
    MS_STATUS                 status = MS_STATUS_OK;

    MS_ASSERT((num_results == 1) &&
          (p_results[0].resolve_status == MS_STATUS_OK) &&
          ((p_results[0].dev_type == E_MS_DEV_TYPE_VIDEO_DECODER) ||
           (p_results[0].dev_type == E_MS_DEV_TYPE_AUDIO_DECODER)  ||
           (p_results[0].dev_type == E_MS_DEV_TYPE_SUBTITLES_DECODER)) );

    if((num_results != 1) ||
       (p_results[0].resolve_status != MS_STATUS_OK))
    {
        status = MS_STATUS_ERROR;
    }
    else
    {
        status = MS_STATUS_OK;
        strncpy(p_decoder_writer->m_decoder_dev_name, p_results[0].dev_path, NDS_MAX_DEV_LENGTH);
        MS_ASSERT(p_decoder_writer->m_decoder_dev_name[NDS_MAX_DEV_LENGTH-1] == '\0');

        XDEBUG_TRACE1_2("Resolved decoder for decoder writer 0x%p is %s",
                p_decoder_writer,
                p_decoder_writer->m_decoder_dev_name);
    }

    if (p_results[0].dev_type == E_MS_DEV_TYPE_VIDEO_DECODER)
    {
        p_decoder_writer->m_p_item->JobDone(
            MS_JOB_ID_RESOLVE_VIDEO_DECODER,
            status);
    }
    else if(p_results[0].dev_type == E_MS_DEV_TYPE_AUDIO_DECODER)
    {
        p_decoder_writer->m_p_item->JobDone(
            MS_JOB_ID_RESOLVE_AUDIO_DECODER,
            status);
    }
    else
    {
        MS_ASSERT(p_results[0].dev_type == E_MS_DEV_TYPE_SUBTITLES_DECODER);
        p_decoder_writer->m_p_item->JobDone(
            MS_JOB_ID_RESOLVE_SUBTITLES_DECODER,
            status);
    }
}

void MSCPP::DECODER_WRITER_FILTER::HandleQueryVideoDecoderCapabilities(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    MSCPP::DECODER_WRITER_FILTER *p_decoder_writer = (MSCPP::DECODER_WRITER_FILTER*)p_user_data;

    CDISERVER_QueryVideoDecoderPcmEndianess(p_decoder_writer->m_p_item->GetXconnection(),QueryDecoderCallback,p_decoder_writer);
}

void MSCPP::DECODER_WRITER_FILTER::HandleRegisterDecodersEventsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterDecodersEventsJob");

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

    MS_ASSERT(p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_0("do MS_JOB_ID_REGISTER_DECODER_EVENTS. registering decoders events");

            if(p_decoder_writer->m_decoder_speed == 1000) /* want to start monitoring only if the speed is 1000 */
            {
                /* the function StartDecoderMonitoring protects against a case of registering to event that we're alrteady registered to */
                p_decoder_writer->StartDecoderMonitoring(VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR /* video events to add to monitoring*/,
                                 AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR /* audio events to add to monitoring*/);
            }

            p_decoder_writer->m_should_register_events = true;

            p_decoder_writer->m_p_item->JobDone(job_id,MS_STATUS_OK);
            break;
        case E_JOB_OPERATION_UNDO:
            XDEBUG_TRACE1_0("undoing MS_JOB_ID_REGISTER_DECODER_EVENTS. unregistering decoders events");
            p_decoder_writer->StopDecoderMonitoring(0xffffffff, 0xffffffff);
            p_decoder_writer->m_should_register_events = false;
            p_decoder_writer->m_p_item->JobUndone(job_id);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
    return;
}

void MSCPP::DECODER_WRITER_FILTER::QueryDecoderCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryDecoderCallback");

    MSCPP::DECODER_WRITER_FILTER *p_decoder_writer = (MSCPP::DECODER_WRITER_FILTER*)p_data->p_user_data;
    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

    ITEM_VARIABLE item_var;

    uint32_t pcm_endinaness = p_data->data.query_endianes_supported_data.endianes_supported;

    item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA;

    item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_PCM;
    item_var.u.uc_extra_data.is_set = XTRUE;

    item_var.u.uc_extra_data.u.pcm_extra_data.is_pcm = XTRUE;
    item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands = pcm_endinaness;

    p_decoder_writer->m_p_item->SetVariable(&item_var);

    p_decoder_writer->m_p_item->JobDone(MS_JOB_ID_QUERY_VIDEO_DECODER_CAPABILITIES,MS_STATUS_OK);

}
/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::HandleStartDecoderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartDecoderJob");

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XBOOL is_video_decoder = XBOOLIFY(p_decoder_writer->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER);
    XBOOL is_audio_decoder = XBOOLIFY(p_decoder_writer->m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER);

    /* initiate decoder procfs debug */
    p_decoder_writer->HandleDecoderProcfsDebug(operation, is_video_decoder, is_audio_decoder);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    if (operation == E_JOB_OPERATION_DO)
    {
        p_decoder_writer->m_decoder_fake_started= XTRUE;
        p_decoder_writer->m_user_decoder_enabled = XTRUE;
        p_decoder_writer->ConfigureDecoder(p_decoder_writer->m_decoder_speed, XTRUE);
        /* Hack - should be done asynchronously */
        p_decoder_writer->m_p_item->JobDone(job_id,MS_STATUS_OK);
    }
    else /* E_JOB_OPERATION_UNDO */
    {
        p_decoder_writer->m_user_decoder_enabled = XFALSE;
        p_decoder_writer->ConfigureDecoder(p_decoder_writer->m_decoder_speed, XFALSE);

        /* TBD: Hack - should be done asynchronously */

        p_decoder_writer->m_p_item ->JobUndone(job_id);
    }
    XDEBUG_TRACE1_3("role=%s operation=%d dec_enable=%u",p_decoder_writer->GetFilterRoleToString(p_decoder_writer->m_role),operation,p_decoder_writer->m_user_decoder_enabled);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::HandleResolveClockSyncJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveClockSyncJob");
    MS_DEVICE_TYPE        devs[1];

    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_CLOCK_SYNC) ;

    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    devs[0] = E_MS_DEV_TYPE_CLOCK_SYNC ;

    DEVRESOLVER_ResolveDevice(p_decoder_writer->m_p_item->GetXconnection(),
                  devs,
                  1,
                  p_decoder_writer,
                  ResolveClockSyncCallback);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::ResolveClockSyncCallback(void       *p_user_data,
                                XCONNECTION             xconn,
                                RESOLVE_DEVICE_RESULT *p_results,
                                int                     num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveClockSyncCallback");

    DECODER_WRITER_FILTER     *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;
    MS_STATUS            status   = MS_STATUS_OK;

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
    memcpy(p_decoder_writer->m_clock_sync_dev_name,
       p_results[0].dev_path,
       strlen(p_results[0].dev_path));
    XDEBUG_TRACE2_1("Resolved clock sync is %s",
            p_decoder_writer->m_clock_sync_dev_name);

XDEBUG_EXIT_POINT:
    p_decoder_writer->m_p_item->JobDone(
    MS_JOB_ID_RESOLVE_CLOCK_SYNC,
    status);
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::HandlePrepareClockSyncJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareClockSyncJob");
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_CLOCK_SYNC);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE2_0("Requesting CDIServer to prepare the clock sync");
            CDISERVER_PrepareClockSync(
            p_decoder_writer->m_p_item->GetXconnection(),
            p_decoder_writer->m_clock_sync_dev_name,
            PrepareClockSyncCallback,
            p_decoder_writer);
            break;
        case E_JOB_OPERATION_UNDO:
            XDEBUG_TRACE2_0("Asking CDIServer to terminate clock sync");
            CDISERVER_TerminateClockSync(
            p_decoder_writer->m_p_item->GetXconnection(),
            p_decoder_writer->m_clock_sync_fd,
            TerminateClockSyncCallback,
            p_decoder_writer);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

void DECODER_WRITER_FILTER::TerminateClockSyncCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateClockSyncCallback");

    DECODER_WRITER_FILTER  *p_decoder_writer = (DECODER_WRITER_FILTER*)p_data->p_user_data;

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
            p_decoder_writer->m_clock_sync_fd = -1;

            p_decoder_writer->m_p_item->JobUndone(MS_JOB_ID_PREPARE_CLOCK_SYNC);
                break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/

void DECODER_WRITER_FILTER::PrepareClockSyncCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareClockSyncCallback");

    DECODER_WRITER_FILTER  *p_decoder_writer = (DECODER_WRITER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CLOCK_SYNC_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
                XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_decoder_writer->m_clock_sync_fd =
            p_data->data.clock_sync_prepared_data.fd;
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_decoder_writer->m_p_item->JobDone(
    MS_JOB_ID_PREPARE_CLOCK_SYNC,
    p_data->ms_status);
}

void DECODER_WRITER_FILTER::EmptyBufferCallback(CDISERVER_NFY_DATA *p_data)
{
    DECODER_WRITER_FILTER *p_decoder_writer =
    (DECODER_WRITER_FILTER*)p_data->p_user_data;
    p_decoder_writer->HandleEmptyBufferCallback(p_data->ms_status);
}

void DECODER_WRITER_FILTER::FlushBeforeWriteCompletedX(CDISERVER_NFY_DATA *p_data)
{
    DECODER_WRITER_FILTER *p_decoder_writer = (DECODER_WRITER_FILTER*)p_data->p_user_data;
    p_decoder_writer->m_p_item->m_p_vid_decoder_writer->WriteToDecoder(&p_decoder_writer->m_p_item->m_p_vid_decoder_writer->m_stalled_read_needed_info);
    p_decoder_writer->m_p_item->m_p_aud_decoder_writer->WriteToDecoder(&p_decoder_writer->m_p_item->m_p_aud_decoder_writer->m_stalled_read_needed_info);
}

void DECODER_WRITER_FILTER::FlushBeforeWriteCompleted(CDISERVER_NFY_DATA *p_data)
{
    DECODER_WRITER_FILTER *p_decoder_writer =
        (DECODER_WRITER_FILTER*)p_data->p_user_data;

    p_decoder_writer->WriteToDecoder(&p_decoder_writer->m_stalled_read_needed_info);
}

void DECODER_WRITER_FILTER::HandleEmptyBufferCallback(MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEmptyBufferCallback");

    if(ms_status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_2("status = %s returned on empty buffers for m_role = %s",
                        MS_COMMON::StatusToString(ms_status),GetFilterRoleToString(m_role));
    }
    else
    {
        XDEBUG_TRACE1_2("Wrong status (%s) returned on empty buffers m_role=%s.Ignore this error,\
when subtitle not available in media description file(eg: .mpd,.m3u8). \
Because even though subtitle component not available, in ms we are activating subtitle state machine. \
Also here subtile decoder wont be in prepared state",
                        MS_COMMON::StatusToString(ms_status),GetFilterRoleToString(m_role));
    }

    m_p_attached_src->EmptyBuffersDone(this,  ms_status);
}

/*---------------------------------------------------------------------------*/

int DECODER_WRITER_FILTER::GetAvailableBytesInRateBuffer(XCONNECTION xcon,
                                int         fd,
                                FILTER_ROLE decoder_type,
                                XBOOL is_secure)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetAvailableBytesInRateBuffer");

    int res = -1;
    /* TBD - update the buffer_state type since for subtitles we are sending to MPM a different object */
    memset(&g_decoder_buffer_state, 0, sizeof(DecoderRateBufferState));

    switch(decoder_type)
    {
        case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
            res = MS_CDI_PROXY_VideoDecoderGetRateBuffer(xcon, fd, (void*)(&g_decoder_buffer_state));
        break;
        case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
            res = MS_CDI_PROXY_AudioDecoderGetRateBuffer(xcon, fd, (void*)(&g_decoder_buffer_state));
        break;
        case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
            res = MS_CDI_PROXY_SubtitlesDecoderGetRateBuffer(xcon, fd, (void*)(&g_decoder_buffer_state));
        break;
        default:
            MS_ASSERT_ZERO("unexpected decoder type");
        break;
    }

    if (res != -1)
    {
        if(XTRUE == is_secure)
        {
            /* In SVP flow, decoder, AVCU & DRM decryter shares same contig memory.
            Rate buffer is considered to be a window sliding across the contig memory
            with 50% of its size fed to decoders */
            if(decoder_type == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
            {
                g_decoder_buffer_state.size = g_decoder_buffer_state.size * 50/100;
                res = g_decoder_buffer_state.size;
            }
            else if ((decoder_type == E_FILTER_ROLE_AUDIO_DECODER_WRITER) || (decoder_type == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER))
            {
                res = g_decoder_buffer_state.size - g_decoder_buffer_state.currentLevel;
            }
        }
        else
        {
            /* TBD - @hack there is a bug that require us to reduce 0x10000 from the rate buffer. this is a temporary hack  */
            if(decoder_type == E_FILTER_ROLE_VIDEO_DECODER_WRITER || decoder_type == E_FILTER_ROLE_AUDIO_DECODER_WRITER)
            {
                g_decoder_buffer_state.size -=0x10000;
            }
            res = g_decoder_buffer_state.size - g_decoder_buffer_state.currentLevel;
        }
    }

    /* TBD - @hack - there is a bug in evolution that sometimes the drivers return
       a wrong rate buffer level - so we'll check if it's wrong we'll simply return 0 */
    if (g_decoder_buffer_state.size < g_decoder_buffer_state.currentLevel)
    {
        return 0;
    }
    return res;
}

int DECODER_WRITER_FILTER::PrintSingleHeader(const char *buf, XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintSingleHeader");

    int         pes_packet_length = 0;
    XBOOL       is_pts_available = XFALSE;
    int64_t     pts = -1;

    if (size >= (XULONG)(MAX_PES_HEADER - m_stored_bytes_in_pes_header_buffer))
    {
        memcpy(m_pes_header_buffer + m_stored_bytes_in_pes_header_buffer, buf, MAX_PES_HEADER - m_stored_bytes_in_pes_header_buffer);

        MS_ASSERT((m_pes_header_buffer[0] == 0x00) && (m_pes_header_buffer[1] == 0x00) && (m_pes_header_buffer[2] == 0x01) );

        pes_packet_length = ((int)m_pes_header_buffer[4] << 8) + m_pes_header_buffer[5] + UNACCOUNTED_FOR_PES_BYTES;

        if (m_pes_header_buffer[7] & 0x80) /* PTS flag is on */
        {
            is_pts_available = XTRUE;

            /* bits [32..30] */
            pts  = (int64_t)(m_pes_header_buffer[9] & 0x1C) << 28;

            /* bits [29..22] */
            pts += (int64_t)(m_pes_header_buffer[10] & 0xFF) << 22;

            /* bits [21..15] */
            pts += (int64_t)(m_pes_header_buffer[11] & 0xFE) << 14;

            /* bits [14..7] */
            pts += (int64_t)(m_pes_header_buffer[12] & 0xFF) << 7;

            /* bits [6..0] */
            pts += (int64_t)(m_pes_header_buffer[13] & 0xFE) >>1;
        }

        if (m_diagnostics_print_pes_header_counter == 0)
        {
            XDEBUG_TRACE1_3("writing packet of size [%d] and time [%d] to %s", pes_packet_length, (int)(pts / 90) ,GetShortRoleName());
            if(m_role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
            {
            XDEBUG_TRACE1_1("subtitles that are written are - %s",buf+(is_pts_available ? 14 : 9)) ;
            }
        }
        m_diagnostics_print_pes_header_counter = (m_diagnostics_print_pes_header_counter+1)%m_diagnostics_print_pes_header_frequency;

    }
    else /* we don't have full pes header */
    {
        /* if we got here and some pes header bytes are already stored,
           it means that the second time we received very small (few bytes) in the header which does not make sense. */
        MS_ASSERT(m_stored_bytes_in_pes_header_buffer == 0);
        XDEBUG_WARN1_1("pes header for %s was cut in the middle", GetShortRoleName());
    }

    return pes_packet_length;
}

void DECODER_WRITER_FILTER::PrintPesHeadersInSingleBuffer(char *buf, XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintPesHeadersInSingleBuffer");

    XULONG total_bytes_processed = m_bytes_of_reported_pes_packet;
    int bytes_processed = 0;

    do {
            bytes_processed = PrintSingleHeader(buf + total_bytes_processed, size - total_bytes_processed);
            total_bytes_processed += bytes_processed;
    } while ((total_bytes_processed < size) && (bytes_processed != 0));

    if (bytes_processed == 0) /* pes header was cut in the middle and not handled by PrintSingleHeader */
    {
        MS_ASSERT(size - total_bytes_processed < MAX_PES_HEADER);
        memcpy(m_pes_header_buffer, buf + total_bytes_processed, size - total_bytes_processed);
        m_stored_bytes_in_pes_header_buffer = size - total_bytes_processed;
        m_bytes_of_reported_pes_packet = 0;
    }
    else
    {
        m_bytes_of_reported_pes_packet = (int)total_bytes_processed - (int)size;
    }
}

void DECODER_WRITER_FILTER::PrintPesHeadersToLog(const DEST_CONTENT_HEADER *p_dest_cont_header)
{
    if (p_dest_cont_header->p_src != NULL)
    {
        PrintPesHeadersInSingleBuffer(p_dest_cont_header->p_src, p_dest_cont_header->num_bytes);
    }
    if (p_dest_cont_header->p_src_aux != NULL)
    {
        PrintPesHeadersInSingleBuffer(p_dest_cont_header->p_src_aux, p_dest_cont_header->num_bytes_aux);
    }
}

int DECODER_WRITER_FILTER::WriteByDecoderType(XCONNECTION xcon,
                          int fd,
                          FILTER_ROLE decoder_type,
                          const void *buf,
                          size_t nbyte,
                          int diagnostics_fd)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WriteByDecoderType");

    int res = -1;
    int ignored_res = -1;
#ifdef INCLUDE_DEBUG_TEXT_IN_CONTENT_DUMP
    int length;
    char message_to_write[100];
#endif
    /* TBD: see if we can move to stack or change to reduce size on stack */

    if (diagnostics_fd != -1)
    {
    #ifdef INCLUDE_DEBUG_TEXT_IN_CONTENT_DUMP
        length=sprintf(message_to_write,MS_MSG_START " started to write to decoder in time : %d " MS_MSG_END,MS_PORT_GetTimeInMilli());
        ignored_res = write(diagnostics_fd,message_to_write,length);
    #endif
        res = write(diagnostics_fd, buf, nbyte);

        MS_ASSERT(res = nbyte);
    }

    switch(decoder_type)
    {
    case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
        XDEBUG_TRACE1_2("VIDEO DECODER Before: fd %d, nbyte %d", fd, nbyte);
        res = MS_CDI_PROXY_VideoDecoderWrite(xcon,
                         fd,
                         buf,
                         nbyte);
        MS_ASSERT(res == (int)nbyte);

        XDEBUG_TRACE1_3("VIDEO DECODER After: fd %d, nbyte %d, res %d", fd, nbyte, res);
        break;
    case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
#ifdef DISCARD_AUDIO
        res = nbyte;
        XDEBUG_TRACE1_0("TEST HOOK: data not written to AUDIO decoder");
#else
        XDEBUG_TRACE1_2("AUDIO DECODER Before: fd %d, nbyte %d", fd, nbyte);
        res = MS_CDI_PROXY_AudioDecoderWrite(xcon,
                         fd,
                         buf,
                         nbyte);
        XDEBUG_TRACE1_3("AUDIO DECODER After: fd %d, nbyte %d, res %d", fd, nbyte, res);
        MS_ASSERT(res == (int)nbyte);
#endif
        break;

    case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
        res = MS_CDI_PROXY_SubtitlesDecoderWrite(xcon,
                             fd,
                             buf,
                             nbyte);
        MS_ASSERT(res == (int)nbyte);

        XDEBUG_TRACE1_3("SUBTITLES DECODER: fd %d, nbyte %d, res %d", fd, nbyte, res);
        break;
    default:
        MS_ASSERT_ZERO("unexpected decoder type");
        break;
    }

#ifdef INCLUDE_DEBUG_TEXT_IN_CONTENT_DUMP
    if (diagnostics_fd != -1)
    {
        length=sprintf(message_to_write,MS_MSG_START " finished writing to decoder in time : %d " MS_MSG_END,MS_PORT_GetTimeInMilli());
        ignored_res = write(diagnostics_fd,message_to_write,length);
    }
#endif

    return res;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::DecoderServerWriteToDecoder(THREAD_POOL_NFY_DATA data)
{
    /*
     * General: This funciton receives data to write which may be split into two buffers, main and auxiliary.
     * The function should write the entire data into the rate buffer of the decoder, but it should not
     * overflow the rate buffer.
     * It therefore queries the available space in the rate buffer, writes as much data as possible to the rate buffer,
     * and if not all of the data was written, sleeps for a while and tries again to write.
     */

    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderServerWriteToDecoder");

    DECODER_SERVER_RESPONSE response;

    /* convenience */
    DECODER_WRITE_DATA      *p_data = (DECODER_WRITE_DATA*)(data.nfy_requested_data.p_arg);
    DEST_CONTENT_HEADER     *p_header = &p_data->read_needed_info.header;

    /* following variables accumulate throughout the while loop */
    unsigned int           bytes_left;                     /* accumulates total number of bytes left to be written for this request */
    unsigned int           bytes_written_from_buf1=0;      /* accumulates number of bytes written so far from buf1. Updated after each round. */
    unsigned int           bytes_written_from_buf2=0;      /* accumulates number of bytes written so far from buf2 (aux). Updated after each round. */

    /* following values are used as intermediate values and recalculated each round. */
    unsigned int           bytes_to_write;                 /* bytes to be written in this round of the while (i.e. before going to sleep) */
    unsigned int           bytes_to_write_from_buf1;       /* bytes to be written from buffer 1 in this round */
    unsigned int           bytes_to_write_from_buf2;       /* bytes to be written from buffer 2 (aux) in this round */
    unsigned int           bytes_written = 0;              /* temporary for write return value. */
    unsigned int           pes_header_size = 0;            /* to accumulate pes header size before subtitle decoder write */
    unsigned int           es_data_size = 0;               /* to accumulate es data size before subtitle decoder write */
    int                    free_space;                     /* number of bytes available in the rate buffers. */

    PES_PREFIX          *p_pes_prefix;  /* needed in case pes header should be added  */
    PES_CONTENT_DESCRIPTION      content_description;
    int64_t              pes_packet_pts      = 0;
    int              num_bytes_in_pes_packet = 0;
    XBOOL                        was_pes_header_writen = XFALSE;
    XBOOL                        is_pts_needed_in_pes_header = XFALSE;
    XBOOL                        is_start_of_frame = XFALSE;
    char                         pes_packet_title[255];

    unsigned int bytes_pushed_so_far = 0;
    PACKET_DESC *p_end;
    unsigned int frame_bytes_to_write;
    unsigned long packet_count = 0;
    DECODER_WRITER_FILTER   *p_this = (DECODER_WRITER_FILTER*) p_data->p_private_data;
    int status = -1;
    char *p_SubtitleDecoderMemory=NULL;
    PACKET_DESC *p_start;

    response.bytes_written  = 0;
    response.request_was_stopped = XFALSE;
    response.rate_buffers_are_full = XFALSE;
    response.status = MS_STATUS_ERROR; /* will be set OK before exit point if all goes well */

    MS_ASSERT(p_header->garbage_bytes_before == 0);
    MS_ASSERT(p_header->garbage_bytes_after == 0);
    MS_ASSERT((p_header->num_bytes + p_header->num_bytes_aux) == p_header->packet_bytes_data);

    bytes_left = p_header->packet_bytes_data;

    /* We don't want to write to the decoders if there is not enough space.
       So while we have not written the entire data we write what we can and then go to sleep. */
    while(bytes_left != 0 && (*p_data->p_stop_sign == XFALSE))
    {
        /* decide how much to write in this round */
        free_space = GetAvailableBytesInRateBuffer(p_data->xcon, p_data->decoder_fd, p_data->decoder_type, p_header->is_secure);
        if(p_data->decoder_type == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
        {
            p_this->ms_video_decoder_buffer.bufferSize = g_decoder_buffer_state.size;
            p_this->ms_video_decoder_buffer.currentUsage = g_decoder_buffer_state.currentLevel;
        }
        else if(p_data->decoder_type == E_FILTER_ROLE_AUDIO_DECODER_WRITER)
        {
            p_this->ms_audio_decoder_buffer.bufferSize = g_decoder_buffer_state.size;
            p_this->ms_audio_decoder_buffer.currentUsage = g_decoder_buffer_state.currentLevel;
        }
        else if(p_data->decoder_type == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER)
        {
            p_this->ms_subtitle_decoder_buffer.bufferSize = g_decoder_buffer_state.size;
            p_this->ms_subtitle_decoder_buffer.currentUsage = g_decoder_buffer_state.currentLevel;
        }
        MS_XERR_AB(free_space != -1);

        XDEBUG_TRACE1_8("[multiperiod_dbg:]free space is %d decodertype=%s PacketInfo[discontinuity:%u eof:%u cop:%u bytes:%u firstpacket_timestamp:%lld lastpacket_timestamp:%lld]", free_space,p_this->GetFilterRoleToString(p_data->decoder_type)
            ,p_header->is_discontinuity,p_header->is_end_of_file,p_header->is_change_in_period,p_header->num_bytes
            ,p_header->first_packet_time_stamp,p_header->last_packet_time_stamp);

        if (free_space == 0)
        {
            /* Rate buffer can go full temporarily as Secure buffers are shared between Decoder & Decrypter, allowing the existing sleep code of 100ms to execute for the rate buffers to recover. */
            if(XFALSE == p_header->is_secure)
            {
                response.rate_buffers_are_full = XTRUE;
                EVENTMGR_CallNfyFunc(DecoderWriterWriteCompleted,
                     p_data->p_private_data,
                     &response,
                     sizeof(response));
            }
        }
        bytes_to_write = MIN(bytes_left, (unsigned int)free_space);

        if(XTRUE == p_header->is_secure)
        {
           /* get the no of frames to be pushed */
           frame_bytes_to_write = bytes_to_write;

           for(p_end = p_header->p_packet; (packet_count < p_header->no_of_packet && p_end != NULL )
                && (bytes_to_write >= (p_end->es_data_size+p_end->pes_header_size)); p_end = p_end->next)
           {
                bytes_to_write = bytes_to_write - (p_end->es_data_size +p_end->pes_header_size);
                packet_count++;
           }

           /* case: where data is left to be pushed, but space in rate buffer cant hold a full packet.
           allow to sleep for existing 100ms timeout period until rate buffers has space */
           if(p_end != p_header->p_packet)  {

               /* Added to send packetlist from contig mem region to packet list ioctl */
               packet_count = 0;
               p_start = p_header->p_packet;
               if(E_FILTER_ROLE_VIDEO_DECODER_WRITER == p_data->decoder_type)
               {
                   memset(g_vid_packet_desc, 0x00, (sizeof(VideoDecoderPacketDescriptor)*MAX_PACKETS));
                   /*
                   copy video data from frames pointing from "p_header->p_packet" upto "p_end".
                   send data to video packet list ioctl.
                   */
                   while(p_start != p_end)
                   {
                       g_vid_packet_desc[packet_count].pesHeaderSize = (size_t)p_start->pes_header_size;
                       g_vid_packet_desc[packet_count].pesHeader = (uint8_t *)p_start->pes_header;
                       g_vid_packet_desc[packet_count].esDataSize = (size_t)p_start->es_data_size;
                       g_vid_packet_desc[packet_count].esInjectionMode = VIDEO_DECODER_INJECTION_MODE_SECURE;
                       g_vid_packet_desc[packet_count].es.esDataHandle = (void*)p_start->es_data_handle;
                       g_vid_packet_desc[packet_count].u.pes.streamId = (uint8_t)p_start->stream_id;
                       g_vid_packet_desc[packet_count].u.pes.flags = (uint32_t)p_start->flags;
                       p_start = p_start->next;
                       ++packet_count;
                   }
                   g_vid_packet_list.packets = &g_vid_packet_desc[0];
                   g_vid_packet_list.numPackets = (uint32_t)packet_count;

                   if (p_this->m_user_decoder_enabled == XTRUE)
                   {
                       status = MS_CDI_PROXY_VideoDecoderPacketListReady(p_data->xcon,p_data->decoder_fd, (void *)&g_vid_packet_list);
                       if(0 != status)
                       {
                           XDEBUG_WARN1_1("VIDEO_DECODER_PACKET_LIST_READY ioctl failed status: %d", status);
                       }
                   }
                   else
                   {
                        XDEBUG_WARN1_0("Skipping write as decoder is not enabled by user");
                   }
               }
               else if(E_FILTER_ROLE_AUDIO_DECODER_WRITER == p_data->decoder_type)
               {
                   memset(g_aud_packet_desc, 0x00, (sizeof(AudioDecoderPacketDescriptor)*MAX_PACKETS ));

                   /*
                   copy audio data from frames pointing from "p_header->p_packet" upto "p_end".
                   send data to audio packet list ioctl.
                   */
                   while(p_start != p_end)
                   {
                       g_aud_packet_desc[packet_count].pesHeaderSize = (size_t)p_start->pes_header_size;
                       g_aud_packet_desc[packet_count].pesHeader = (uint8_t*)p_start->pes_header;
                       g_aud_packet_desc[packet_count].esDataSize = (size_t)p_start->es_data_size;
                       g_aud_packet_desc[packet_count].streamId = (uint8_t)p_start->stream_id;
                       g_aud_packet_desc[packet_count].esInjectionMode = (uint8_t)AUDIO_DECODER_INJECTION_MODE_SECURE;
                       g_aud_packet_desc[packet_count].es.esDataHandle = (void*)p_start->es_data_handle;
                       p_start = p_start->next;
                       ++packet_count;
                   }
                   g_aud_packet_list.packets = &g_aud_packet_desc[0];
                   g_aud_packet_list.numPackets = (uint32_t)packet_count;

                   if (p_this->m_user_decoder_enabled == XTRUE)
                   {
                       status = MS_CDI_PROXY_AudioDecoderPacketListReady(p_data->xcon,p_data->decoder_fd, (void *)&g_aud_packet_list);
                       if(0 != status)
                       {
                           XDEBUG_WARN1_1("AUDIO_DECODER_PACKET_LIST_READY ioctl failed status: %d", status);
                       }
                   }
                   else
                   {
                        XDEBUG_WARN1_0("Skipping write as decoder is not enabled by user");
                   }
               }
               else if(E_FILTER_ROLE_SUBTITLES_DECODER_WRITER == p_data->decoder_type)
               {
                   /* explicitly resetting */
                   bytes_written = 0;
                   pes_header_size = 0;
                   es_data_size = 0;

                   p_SubtitleDecoderMemory = subtitleDecoderMemory;

                   while(p_start != p_end)
                   {
                       memcpy(p_SubtitleDecoderMemory,p_start->pes_header,p_start->pes_header_size);
                       p_SubtitleDecoderMemory = p_SubtitleDecoderMemory + p_start->pes_header_size;
                       memcpy(p_SubtitleDecoderMemory,p_start->es_data_handle,p_start->es_data_size);
                       p_SubtitleDecoderMemory = p_SubtitleDecoderMemory + p_start->es_data_size;
                       pes_header_size += p_start->pes_header_size;
                       es_data_size += p_start->es_data_size;
                       p_start = p_start->next;
                   }

                   if((p_this->m_user_decoder_enabled == XTRUE) && (0 != pes_header_size) && (0 != es_data_size))
                   {
                       bytes_written += WriteByDecoderType(p_data->xcon,
                                               p_data->decoder_fd,
                                               p_data->decoder_type,
                                               (char *)(&subtitleDecoderMemory[0]),
                                               (pes_header_size + es_data_size),
                                               p_data->diagnostics_fd);
                   }
                   else
                   {
                       XDEBUG_WARN1_0("Skipping write as decoder is not enabled by user");
                       bytes_written += (pes_header_size + es_data_size);
                   }

                   MS_XERR_AB(bytes_written == (frame_bytes_to_write - bytes_to_write));
               }

               /* updates bytes pushed and bytes left to be pushed */
               bytes_pushed_so_far = bytes_pushed_so_far + (frame_bytes_to_write - bytes_to_write);
               bytes_left = bytes_left - (frame_bytes_to_write - bytes_to_write);
               /* point to the start of frame yet to be processed */
               p_header->p_packet = p_end;
           }
        }
        /* This condition added to discard the old period subtitle data.
        If edge of the period we are triggering subtitle refresh means, the current period
        and new period PES both will be received as response. If new period started before
        the response of subtitle refresh trigger. Then we have to discard the old period data
        whatever we have receive ,Because now new period started.*/
        else if(p_header->is_eop_download_triggered == XTRUE )
        {
            int64_t pts = 90 * MAX((int64_t)XI64Low((const XI64 *)&p_header->last_packet_time_stamp), 0);
            XI64 pts_to_be_discard;

            XI64SetLong(&pts_to_be_discard, pts >> 32, pts & 0xffffffff);
            p_this->m_p_item->DiscardSegmentTimeline(pts_to_be_discard);
            bytes_to_write = MIN(bytes_to_write, MAX_BYTES_IN_PES_PACKET);
            bytes_left = 0;
            bytes_written_from_buf1 = bytes_to_write;
            bytes_written_from_buf2 = 0;
            XDEBUG_TRACE1_2("[multiperiod_dbg:]pts_to_be_discard:%llu position=%llu",pts,pts/90LL);
        }
        else /* XTRUE != p_header->is_secure */
        {
            /* generate and write PES header before the data if needed  (if free space is 0 don't write even a PES header)*/
            if((p_header->pes_data_info.is_pes_header_needed == XTRUE) && (free_space >0))
            {
                XDEBUG_TRACE1_0("preparing PES header to writen to the decoder");
                /* if pes header is needed we should limit the data block size to the max pes packet size (64KB) */
                bytes_to_write = MIN(bytes_to_write, MAX_BYTES_IN_PES_PACKET);
                /* converting XI64 to int64 */
                pes_packet_pts = 0;
                pes_packet_pts = MSUTILS::XI64Hi(&p_header->pes_data_info.pts);
                pes_packet_pts = pes_packet_pts << 32;  /* shifting the xulong (4 bytes) 32 times to locate it in the upper 32 bits of pts_90_khz */
                pes_packet_pts |= MSUTILS::XI64Low(&p_header->pes_data_info.pts);

                content_description.stream_type                = FilterRole2MSComponentType(p_data->decoder_type);
                content_description.data_length                = bytes_to_write;
                content_description.is_VC1                 = p_header->pes_data_info.is_VC1;
                content_description.should_add_vc1_sequence_header = p_header->pes_data_info.should_add_vc1_sequence_header;
                content_description.video_height               = p_header->pes_data_info.video_height;
                content_description.video_width                = p_header->pes_data_info.video_width;

                /* if a pes header already was writen during this 'write to decoder' operation
                than we already added PTS and it shouldn't be added again */
                if(was_pes_header_writen == XFALSE)
                {
                    was_pes_header_writen = XTRUE;
                    is_start_of_frame             = p_header->pes_data_info.is_start_of_frame;
                    is_pts_needed_in_pes_header           = p_header->pes_data_info.is_pts_needed_in_pes_header;
                    content_description.p_extra_data      = p_header->pes_data_info.p_extra_data;
                    content_description.extra_data_length = p_header->pes_data_info.extra_data_length;
                }
                else
                {
                    XDEBUG_TRACE1_0("if reqiured PTS was already mentioned in this frame, writing pes without PTS");
                    is_start_of_frame             = XFALSE;
                    is_pts_needed_in_pes_header           = XFALSE;
                    content_description.p_extra_data      = NULL;
                    content_description.extra_data_length = 0;
                }

                content_description.is_secure = p_header->is_secure;
                p_pes_prefix = PES_UTILS_GetHeader(&content_description,
                                           pes_packet_pts,
                                           is_pts_needed_in_pes_header,
                                           is_start_of_frame,
                                           p_header->pes_data_info.is_first_frame,
                                           MAX_BYTES_IN_PES_PACKET,
                                           &num_bytes_in_pes_packet);

                sprintf(pes_packet_title, " ---- PES HEADER ----");

                MSUTILS_PrintPacket(pes_packet_title,
                (char*)p_pes_prefix->buffer,
                p_pes_prefix->size);

                if (p_this->m_user_decoder_enabled == XTRUE)
                {
                    /* write the pes header into the decoder */
                    WriteByDecoderType(
                        p_data->xcon,
                        p_data->decoder_fd,
                        p_data->decoder_type,
                        p_pes_prefix->buffer,
                        p_pes_prefix->size,
                        p_data->diagnostics_fd);
                }
                else
                {
                    XDEBUG_WARN1_0("Skipping writing PES header as decoder is not enabled by user");
                }
            }

            /* calculate how many bytes should be written from each buffer, taking available space into consideration */
            bytes_to_write_from_buf1 = MIN((p_header->num_bytes - bytes_written_from_buf1),
                   bytes_to_write);

            bytes_to_write_from_buf2 = 0;
            if (bytes_to_write > bytes_to_write_from_buf1)
            {
                bytes_to_write_from_buf2 = MIN((p_header->num_bytes_aux - bytes_written_from_buf2),
                       (bytes_to_write - bytes_to_write_from_buf1));
            }

            /* if not all of first buffer was written - write it. */
            if (bytes_to_write_from_buf1 > 0)
            {
                if (p_this->m_user_decoder_enabled == XTRUE)
                {
                    bytes_written = WriteByDecoderType(
                        p_data->xcon,
                        p_data->decoder_fd,
                        p_data->decoder_type,
                        p_header->p_src + bytes_written_from_buf1,
                        bytes_to_write_from_buf1,
                        p_data->diagnostics_fd);
                }
                else
                {
                    /* dummy consume as decoder is not user enabled */
                    bytes_written = bytes_to_write_from_buf1;
                }

                MS_XERR_AB(bytes_written == bytes_to_write_from_buf1);

                bytes_written_from_buf1 += bytes_written;
                bytes_left -= bytes_written;
            }

            /* if not all of second buffer was written - write it. */
            if (bytes_to_write_from_buf2 > 0)
            {
                if (p_this->m_user_decoder_enabled == XTRUE)
                {
                    bytes_written = WriteByDecoderType(p_data->xcon,
                                        p_data->decoder_fd,
                                        p_data->decoder_type,
                                        p_header->p_src_aux + bytes_written_from_buf2,
                                        bytes_to_write_from_buf2,
                                        p_data->diagnostics_fd);
                }
                else
                {
                    /* dummy consume as decoder is not user enabled */
                    bytes_written = bytes_to_write_from_buf2;
                }

                MS_XERR_AB(bytes_written == bytes_to_write_from_buf2);

                bytes_written_from_buf2 += bytes_written;
                bytes_left -= bytes_written;
            }
        }

        /* not everything was written -> go to sleep */
        if (bytes_left != 0)
        {
            usleep(DELAY_BETWEEN_WRITES);
        }

    } /* while */

    XDEBUG_TRACE1_3("write completed role=%s buf1=%u buf2=%u",p_this->GetFilterRoleToString(p_this->m_role)
    ,bytes_written_from_buf1,bytes_written_from_buf2);

    if(XTRUE == p_header->is_secure)
    {
        /* bytes_pushed_so_far maintains data fed to decoders */
        response.bytes_written  = bytes_pushed_so_far;
        XDEBUG_TRACE1_2("DecoderServerWriteToDecoder: decoder_type=%s,response.bytes_written=%d",
        p_this->GetFilterRoleToString(p_data->decoder_type),response.bytes_written);
    }
    else
    {
        response.bytes_written  = (bytes_written_from_buf1 + bytes_written_from_buf2);
    }

    /* if we're here buffers are not full....*/
    response.rate_buffers_are_full = XFALSE;

    if( *p_data->p_stop_sign == XTRUE)
    {
        response.request_was_stopped = XTRUE;

        XDEBUG_TRACE1_3("Writing to decoder [xcon=%d, fd=%d] of type %d was stopped by stop sign",
            p_data->xcon, p_data->decoder_fd, p_data->decoder_type);
    }
    else
    {
        if(XTRUE == p_header->is_secure)
        {
            /* bytes_pushed_so_far maintains data fed to decoders */
            MS_ASSERT((bytes_pushed_so_far == p_header->packet_bytes_data));
        }
        else
        {
            MS_ASSERT(((bytes_written_from_buf1 + bytes_written_from_buf2) == p_header->packet_bytes_data));
        }
    }

    response.status = MS_STATUS_OK; /* we got here so no exception was raised. */
XDEBUG_EXIT_POINT:
    EVENTMGR::CallNfyFunc(DecoderWriterWriteCompleted,
             p_data->p_private_data,
             &response,
             sizeof(response));
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::DecoderWriterWriteCompleted(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderWriterWriteCompleted");

    SRC_PUSH_DATA_WAS_READ_INFO       data_was_read_info;
    DECODER_WRITER_FILTER     *p_this = (DECODER_WRITER_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    DECODER_SERVER_RESPONSE          *p_response = (DECODER_SERVER_RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(DECODER_SERVER_RESPONSE));

    if( p_this->m_p_data_written_callback != NULL)
    {
        p_this->m_p_data_written_callback(p_this->m_p_data_written_callback_user_data, p_response->rate_buffers_are_full);
    }
    if (p_response->rate_buffers_are_full == XFALSE)
    {
        data_was_read_info.bytes_read = p_response->bytes_written;
        data_was_read_info.processing_done = XTRUE;

        p_this->m_p_attached_src->DataWasRead(p_this,
                              p_response->status,
                              &data_was_read_info);
    }
    else
    {
        XDEBUG_TRACE1_1("write operation cycle is done. decoder buffer is full role=%s",p_this->GetFilterRoleToString(p_this->m_role));
        if(p_this->m_p_buffer_full_callback != NULL)
        {
            XDEBUG_TRACE1_0("caling m_p_buffer_full_callback");
            p_this->m_p_buffer_full_callback(p_this->m_p_buffer_full_callback_user_data);
        }
    }
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::DecoderServerStepIframe(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderServerStepIframe");

    STEP_IFRAME_REQUEST         *p_request    = (STEP_IFRAME_REQUEST*)(data.nfy_requested_data.p_arg);
    DECODER_WRITER_FILTER   *p_decoder_writer = (DECODER_WRITER_FILTER*)p_request->p_private_data;

    int              res          = -1;

    MS_ASSERT(p_request->video_dcecoder_fd != -1);

    /*
     * Discard writing EOS marker for platforms where Frame decoded event
     * reaches MW on time per I-frame fed to decoders.
     */
    if(XFALSE == DiscardEOSMarker)
    {
        XDEBUG_TRACE1_0("Adding EOS marker into video decoder");

        res = DecoderServerWriteEosMarkerIntoVideoDecoder(p_request->xcon,
                                                          p_request->video_dcecoder_fd,
                                                          p_decoder_writer->m_diagnostics_fd,
                                                          p_decoder_writer->m_encoding_type,
                                                          IS_SECURE(p_decoder_writer->m_p_item));
        if (res != 0)
        {
            MS_ASSERT_ZERO("failed to write EOS marker into the video decoder");
        }
    }

    XDEBUG_TRACE1_0("Stepping Iframe");

    res = MS_CDI_PROXY_Step(p_request->xcon,
                p_request->video_dcecoder_fd,
                (void*)VIDEO_DECODER_NEXT_I_FRAME,
                p_request->p_private_data,
                &p_decoder_writer->m_step_iframe_monitor_id);

    if (res != 0)
    {
        MS_ASSERT_ZERO("step iframe was failed");
    }
    else
    {
        XDEBUG_TRACE1_1("m_step_iframe_monitor_id=%lu", p_decoder_writer->m_step_iframe_monitor_id);
    }

    return;
}

/*---------------------------------------------------------------------------*/
int DECODER_WRITER_FILTER::DecoderServerWriteEosMarkerIntoVideoDecoder(XCONNECTION      xcon,
                                    int             video_dcecoder_fd,
                                    int             diagnostics_fd,
                                    int             cdi_encoding_type,
                                    XBOOL           is_secure)
{
    /* NOTE: this function writes an EOS marker into the video decoder **packed in a PES packet**  */

    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderServerWriteEosMarkerIntoVideoDecoder");

    char             marker[260];
    char                         pes_packet_title[255];
    PES_PREFIX          *p_pes_prefix;
    PES_CONTENT_DESCRIPTION      content_description;
    int              num_bytes_in_pes_packet = 0;
    int              res             = -1;
    int                          bytes_writen            = 0;

    XDEBUG_TRACE1_0("writing 260 bytes of EOS marker packed in PES packet into video decoder");

    memset(marker, 0, 260);

    /* start code */
    marker[0] = 0x0;
    marker[1] = 0x0;
    marker[2] = 0x1;

    if(cdi_encoding_type == VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC)
    { /* For H265 content Broadcom wants EndOfBitstream (NAL unit type 37)
       * to consider current frame as complete.
       */
        marker[3] = 0x4a;
        marker[4] = 0x1;
    }
    else
    { /* For others EndOfSequence is good enough */
        marker[3] = 0xa;
    }

    content_description.stream_type                = MS_COMPONENT_VIDEO;
    content_description.data_length                = 260;
    content_description.is_VC1                 = XFALSE;
    content_description.should_add_vc1_sequence_header = XFALSE;
    content_description.video_height               = 0;
    content_description.video_width                = 0;
    content_description.is_secure = is_secure;

    p_pes_prefix = PES_UTILS_GetHeader(&content_description,
                       0, /*pts value is not important here*/
                       XFALSE,  /*is_pts_needed*/
                       XFALSE,  /*is_start_of_frame*/
                       XFALSE,  /*is_first_frame*/
                       MAX_BYTES_IN_PES_PACKET,
                       &num_bytes_in_pes_packet);

    sprintf(pes_packet_title, " ---- EOS marker PES HEADER ----");

    MSUTILS_PrintPacket(pes_packet_title,
            (char*)p_pes_prefix->buffer,
            p_pes_prefix->size);

    /* write the pes header into the decoder */
    bytes_writen = WriteByDecoderType(xcon,
                      video_dcecoder_fd,
                      E_FILTER_ROLE_VIDEO_DECODER_WRITER,
                      p_pes_prefix->buffer,
                      p_pes_prefix->size,
                      diagnostics_fd);

    if(bytes_writen == p_pes_prefix->size)
    {
        /* writing the marker itself into the video decoder */
        bytes_writen = WriteByDecoderType(xcon,
                      video_dcecoder_fd,
                      E_FILTER_ROLE_VIDEO_DECODER_WRITER,
                      marker,
                      260,
                      diagnostics_fd);

        if(bytes_writen == 260)
        {
            res = 0;
        }
    }
    else
    {
        res = -1;
    }

    return res;
}

void DECODER_WRITER_FILTER::DecoderServerAbortStepIframe(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderServerAbortStepIframe");

    STEP_IFRAME_REQUEST     *p_request    = (STEP_IFRAME_REQUEST*)(data.nfy_requested_data.p_arg);
    DECODER_WRITER_FILTER   *p_decoder_writer = (DECODER_WRITER_FILTER*)p_request->p_private_data;
    int              res          = -1;
    MS_STATUS                    ms_status = MS_STATUS_OK;

    MS_ASSERT(p_request->video_dcecoder_fd != -1);

    res = MS_CDI_PROXY_AbortStep(
    p_request->xcon,
    p_request->video_dcecoder_fd,
    p_request->p_private_data);

    /* after abort , set to zero the monitor handle */
    p_decoder_writer->m_step_iframe_monitor_id = INVALID_STEP_IFRAME_MONITOR_ID;

    if (res != 0)
    {
        /* STOP is allowed to fail, since the decoder might have
           transitioned to STOPPED state by itself, before we called
           the STOP command (due to FRAME_DECODED) */
        XDEBUG_WARN1_1("aborting video_decoder %d failed",
                   p_request->video_dcecoder_fd);
        ms_status = MS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_1("aborted video decoder %d",
                p_request->video_dcecoder_fd);
        ms_status = MS_STATUS_OK;
    }

    EVENTMGR_CallNfyFunc(DecoderWriterStepAborted,
             p_decoder_writer,
             &ms_status,
             sizeof(MS_STATUS));

    return;
}

void DECODER_WRITER_FILTER::DecoderServerOpenDecoder(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderServerOpenDecoder");

    HANDLE_PREPARE_RESPONSE       response;
    HANDLE_PREPARE_REQUEST       *p_request = (HANDLE_PREPARE_REQUEST*)(data.nfy_requested_data.p_arg);
    int                           res;

    /* we don't need this information in these variables but we have to give the CDI call a place to put the information*/
    uint32_t                      format_features;
    uint32_t                      format_reverse_Injection_Overlap;

    response.job_id = p_request->job_id;
    response.operation = p_request->operation;
    response.status = MS_STATUS_OK;

    if((p_request->operation == E_JOB_OPERATION_DO))
    {
        response.fd = MS_CDI_PROXY_Open(p_request->decoder_dev_name, O_RDWR);

        if (response.fd == -1)
        {
            response.status = MS_STATUS_ERROR;
            XDEBUG_ERR1_1("Failed to open device %s", p_request->decoder_dev_name);
            XDEBUG_ASSERT_ZERO("Failed to open device");
        }
        else if (p_request->role == E_FILTER_ROLE_VIDEO_DECODER_WRITER)
        {
            XDEBUG_TRACE1_2("Received fd %d for device %s", response.fd, p_request->decoder_dev_name);
            response.status = MS_STATUS_OK;

            res = MS_CDI_PROXY_VideoDecoderGetCapVersion(p_request->xcon,
                                                       response.fd,
                                                       &response.caps_version,
                                                       &response.parameter_version);
            MS_ASSERT(res == 0);

            res = MS_CDI_PROXY_VideoDecoderGetCaps(p_request->xcon,
                               response.fd,
                               p_request->cdi_encoding_type,
                               &response.generic_features,
                               &format_features,
                               &response.format_decoding_Modes,
                               &format_reverse_Injection_Overlap);
            MS_ASSERT(res == 0);

            response.encoding_type = p_request->cdi_encoding_type;

            /* currently we don't support platforms that do not have PTS from video decoder capability */
            MS_ASSERT ((response.generic_features & VIDEO_DECODER_FEATURE_PTS_AVAILABLE) != 0);

        }
        else
        {
            /* comment to suppress MISRA.IF.NO_ELSE */
        }
    }
    else /* close */
    {
        res = MS_CDI_PROXY_Close(p_request->fd);
        MS_ASSERT(res == 0); /* not much to do if not. */
        response.status = (res==0) ? MS_STATUS_OK : MS_STATUS_ERROR;
    }

    EVENTMGR::CallNfyFunc(DecoderWriterOpenCompleted,
              p_request->p_private_data,
              &response,
              sizeof(response));
}

void DECODER_WRITER_FILTER::DecoderWriterOpenCompleted(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderWriterOpenCompleted");

    ITEM_VARIABLE item_var;
    XBOOL         has_video = XFALSE;
    XBOOL         has_audio = XFALSE;

    CDISERVER_DECODING_MODE    decoding_mode;

    DECODER_WRITER_FILTER   *p_this = (DECODER_WRITER_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    HANDLE_PREPARE_RESPONSE        *p_response = (HANDLE_PREPARE_RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(HANDLE_PREPARE_RESPONSE));


    p_this->m_p_item->GetVariable(
        E_ITEM_VAR_TYPE_HAS_VIDEO,
        &item_var);

    has_video = item_var.u.has_video.result;

    p_this->m_p_item->GetVariable(
        E_ITEM_VAR_TYPE_HAS_AUDIO,
        &item_var);
    has_audio = item_var.u.has_audio.result;

    if ((p_response->operation == E_JOB_OPERATION_DO))
    {
        p_this->m_decoder_fd = p_response->fd;

        if (p_this->m_role == E_FILTER_ROLE_VIDEO_DECODER_WRITER && has_video)
        {

            p_this->m_encoding_type = p_response->encoding_type;

            if(p_response->format_decoding_Modes & VIDEO_DECODER_SKIP_AUTO)
            {
                p_this->m_decoder_skipMode = VIDEO_DECODER_SKIP_AUTO; /*init to NONE by ctor*/
            }

            if(p_response->caps_version != 0)
            {
                p_this->m_caps_version = p_response->caps_version;
                p_this->m_parameter_version = p_response->parameter_version;
            }

            decoding_mode.video_decoder_mode.u.skipMode = p_this->m_decoder_skipMode ;

            XDEBUG_TRACE1_1("Setting video decoding mode to %s",
                    (p_this->m_decoder_skipMode == VIDEO_DECODER_SKIP_AUTO) ? "VIDEO_DECODER_SKIP_AUTO" : "VIDEO_DECODER_SKIP_NONE");

            p_this->m_decoder_is_support_enhanced_modes = decoding_mode.is_video_decoder_support_enhanced_modes = XBOOLIFY(p_response->generic_features & VIDEO_DECODER_FEATURE_SET_STREAM_MODE);
    #ifdef VIDEO_DECODER_FEATURE_CONFIGURE
            p_this->m_decoder_is_codec_configurable = XBOOLIFY(p_response->generic_features & VIDEO_DECODER_FEATURE_CONFIGURE);
    #endif /*VIDEO_DECODER_FEATURE_CONFIGURE*/

            XDEBUG_TRACE1_1("Enhanced set stream mode is%s supported",
                    (p_this->m_decoder_is_support_enhanced_modes) ? "" : " NOT");
            if (DecoderOldModesetForce) {
                XDEBUG_WARN1_0("NOTE THIS HAS BEEN OVERWRITTEN BY CONFIG FILE DecoderOldModesetForce variable so the old modes will be applied");
                p_this->m_decoder_is_support_enhanced_modes =  decoding_mode.is_video_decoder_support_enhanced_modes = XFALSE;
            }

            /*smooth only in decoder writer, no I-frame TM*/
            decoding_mode.video_decoder_mode.streamMode = (p_this->m_decoder_speed>=0)?VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD:VIDEO_DECODER_STREAM_MODE_SMOOTH_REVERSE;

            if (p_this->m_decoder_is_support_enhanced_modes)
            {
                XDEBUG_TRACE1_2("According to current speed %d the enhanced mode would be set to %s",
                        p_this->m_decoder_speed,
                        (p_this->m_decoder_speed>=0)?"VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD":"VIDEO_DECODER_STREAM_MODE_SMOOTH_REVERSE");

                    p_this->m_decoder_stream_mode = decoding_mode.video_decoder_mode.streamMode;
                CDISERVER_SetVideoDecodingMode(p_this->m_p_item->GetXconnection(), /* connection handle */
                               p_this->m_decoder_fd,
                               &decoding_mode,
                               CdiServerStubCb,
                               p_this);
            }
        }
        else if (p_this->m_role == E_FILTER_ROLE_AUDIO_DECODER_WRITER && has_audio)
        {
            p_this->m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA,
            &item_var);

            if(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_WMA )
            {
            /* setting the drivers the wma additional info */
            CDISERVER_SetWmaExtraData(p_this->m_p_item->GetXconnection(), /* connection handle */
                          item_var.u.uc_extra_data.u.wma_extra_data.p_wma_extra_data,
                          item_var.u.uc_extra_data.u.wma_extra_data.wma_extra_data_size,
                          CdiServerStubCb,
                          p_this);
            }
        }
        else
        {
            /* comment to suppress MISRA.IF.NO_ELSE */
        }

        p_this->m_p_item->JobDone(p_response->job_id, p_response->status);

    }
    else
    {
        p_this->m_p_item->JobUndone(
        p_response->job_id);

    }
}

/*---------------------------------------------------------------------------*/
XBOOL MSCPP::DECODER_WRITER_FILTER::ShouldWaitForWrite()
{
    return m_is_decoder_flushed;
}

int DECODER_WRITER_FILTER::ConvertItemEncodingType2CdiEncodingType(ITEM_VIDEO_ENCODING_TYPE item_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertItemEncodingType2CdiEncodingType");

    switch(item_enc_type)
    {
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG1:
            return VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:
            return VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4:
        case E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2:
            return VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
        case E_ITEM_VIDEO_ENCODING_TYPE_VC1:
            return VIDEO_DECODER_ENCODED_FORMAT_VC1;
        case E_ITEM_VIDEO_ENCODING_TYPE_INVALID:
        case E_ITEM_VIDEO_ENCODING_TYPE_LAST:
            MS_ASSERT_ZERO("wrong encoding type");
            return -1;
    }

    return -1;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::CdiServerStubCb(CDISERVER_NFY_DATA *p_data)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("CdiServerStubCb");
    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
    /* TBD: consider raising ITEM_FatalError in case of error.
       Note: in local playback there are separate functions for set speed and for set decoding mode.
       The set speed callback raises fatal error and set decoding mode callback doesn't. Not clear why. */

    /* TBD: are we allowed to ignore callback (which means ignore synchronity ) */

    /* Proper handling requires state machine in the filter. */
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::StartDecodersCb(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartDecodersCb");
    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

    DECODER_WRITER_FILTER *p_this = (DECODER_WRITER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DECODERS_STARTED:
            /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status == MS_STATUS_OK)
            {
                XDEBUG_TRACE1_2("StartDecodersCb: p_this->m_role : %s p_data->ms_status : %s",
                                p_this->GetFilterRoleToString(p_this->m_role), MS_COMMON::StatusToString(p_data->ms_status));
            }else {
                MS_ASSERT_ZERO("Error from CDIServer on starting decoders");
                XDEBUG_TRACE1_2("StartDecodersCb: p_this->m_role : %s p_data->ms_status : %s.Ignore this error,\
                                when subtitle not available in media description file(eg: .mpd,.m3u8).\
                                Because even though subtitle component not available, in ms we are activating subtitle state machine.\
                                Also here subtile decoder wont be in prepared state.",
                                p_this->GetFilterRoleToString(p_this->m_role), MS_COMMON::StatusToString(p_data->ms_status));
            }

            p_this->m_decoder_fake_started = XFALSE;
        break;
        default:
           MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
        break;
    }
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::StopDecodersCb(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StopDecodersCb");
    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
    DECODER_WRITER_FILTER *p_this = (DECODER_WRITER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DECODERS_STOPPED:
            /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status == MS_STATUS_OK)
            {
                XDEBUG_TRACE1_2("StopDecodersCb: p_this->m_role : %s p_data->ms_status : %s",
                                p_this->GetFilterRoleToString(p_this->m_role), MS_COMMON::StatusToString(p_data->ms_status));
            }
            else
            {
                MS_ASSERT_ZERO("Error from CDIServer on stopping decoders");
                XDEBUG_TRACE1_2("StopDecodersCb: p_this->m_role : %s p_data->ms_status : %s. Ignore this error, \
when subtitle not available in media description file(eg: .mpd,.m3u8). \
Because even though subtitle component not available, in ms we are activating subtitle state machine. \
Also here subtile decoder wont be in prepared state.",
                                p_this->GetFilterRoleToString(p_this->m_role), MS_COMMON::StatusToString(p_data->ms_status));
            }
        break;
        default:
          MS_ASSERT(p_data->ms_status == MS_STATUS_OK);
        break;
    }
}

const char * DECODER_WRITER_FILTER::GetShortRoleName(void)
{
    XDEBUG_DEFINE_FUNC_INFO("GetShortRoleName");

    switch(m_role)
    {
    	case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
    	    return "VIDEO_DECODER";
    	case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
    	    return "AUDIO_DECODER";
    	case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
    	    return "SUBTITLES_DECODER";
    	default:
    	    MS_ASSERT_ZERO("unexpected role");
    	    return "UNKNOWN ROLE";
    }
}

const char * DECODER_WRITER_FILTER::StepEventTypeToString(DECODER_WRITER_STEP_EVENT_TYPE event_type)
{
    switch (event_type)
    {
    	case E_DW_STEP_EVENT_TYPE_NEW_CHUNK:
    	    return "E_DW_STEP_EVENT_TYPE_NEW_CHUNK";
    	case E_DW_STEP_EVENT_TYPE_SAME_CHUNK:
    	    return "E_DW_STEP_EVENT_TYPE_SAME_CHUNK";
    	case E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED:
    	    return "E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED";
    	case E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED:
    	    return "E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED";
    	case E_DW_STEP_EVENT_TYPE_RESET_FSM:
    	    return "E_DW_STEP_EVENT_TYPE_RESET_FSM";
    	case E_DW_STEP_EVENT_TYPE_STEP_IFRAME:
    	    return "E_DW_STEP_EVENT_TYPE_STEP_IFRAME";
    	case E_DW_STEP_EVENT_TYPE_FRAME_DECODED:
    	    return "E_DW_STEP_EVENT_TYPE_FRAME_DECODED";
    	case E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED:
    	    return "E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED";
    	default:
    	    return "UNKNOWN EVENT";
    }
}

const char * DECODER_WRITER_FILTER::StepStateToString(void)
{
    switch (m_step_state)
    {
    	case E_DECODER_WRITER_STEP_STATE_IDLE:
    	    return "E_DECODER_WRITER_STEP_STATE_IDLE";

    	case E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY:
    	    return "E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY";

    	case E_DECODER_WRITER_STEP_STATE_STALLING:
    	    return "E_DECODER_WRITER_STEP_STATE_STALLING";

    	case E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME:
    	    return "E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME";

    	default:
    	    return "unknown state";
    }
}

const char* MSCPP::DECODER_WRITER_FILTER::DecoderWriterOperationToString(_in_ DECODER_WRITER_OP_TYPE op)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderWriterOperationToString");

    switch (op)
    {
        case E_DECODER_WRITER_OP_WRITE_TO_DECODER:
            return "E_DECODER_WRITER_OP_WRITE_TO_DECODER";
        case E_DECODER_WRITER_OP_PREPARE_DECODER_JOB:
            return "E_DECODER_WRITER_OP_PREPARE_DECODER_JOB";
        case E_DECODER_WRITER_OP_STEP_IFRAME:
            return "E_DECODER_WRITER_OP_STEP_IFRAME";
        case E_DECODER_WRITER_OP_ABORT_STEP_IFRAME:
            return "E_DECODER_WRITER_OP_ABORT_STEP_IFRAME";
    }

    MS_ASSERT_ZERO("-MS_DECODER_WRITER- Invalid OPERATION_TYPE");
    return "Unknown operation type";
}

const char* DECODER_WRITER_FILTER::GetFilterRoleToString(int filter_role)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetFilterRoleToString");
    switch(filter_role){
        case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
            return "VIDEO_DECODER";
        case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
            return "AUDIO_DECODER";
        case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
            return "SUBTITLES_DECODER";
        case E_FILTER_ROLE_VIDEO_BUFFER_PUMP:
            return "VIDEO_BUFFER_PUMP";
        case E_FILTER_ROLE_AUDIO_BUFFER_PUMP:
            return "AUDIO_BUFFER_PUMP";
        case E_FILTER_ROLE_SUBTITLES_BUFFER_PUMP:
            return "SUBTITLES_BUFFER_PUMP";
        case E_FILTER_ROLE_DEFAULT:
            return "DEFAULT";
        case E_FILTER_ROLE_LAST:
        case E_FILTER_ROLE_UNDEF:
            return "invalide role";
    }
    return "Unknown filter type";
}

MS_COMPONENT_TYPE MSCPP::DECODER_WRITER_FILTER::FilterRole2MSComponentType(FILTER_ROLE filter_role)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FilterRole2MSComponentType");

    MS_COMPONENT_TYPE   ms_component_type = MS_COMPONENT_TYPE_INVALID;

    switch(filter_role)
    {
        case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
            ms_component_type = MS_COMPONENT_VIDEO;
            break;
        case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
            ms_component_type = MS_COMPONENT_AUDIO;
            break;
        case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
            ms_component_type = MS_COMPONENT_SUBTITLES;
            break;

        default:
            MS_ASSERT_ZERO("unexpected role");
            break;
    }
    return ms_component_type;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::HandleDecoderProcfsDebug(
    _in_ JOB_OPERATION operation,
    _in_ XBOOL         is_video_decoder,
    _in_ XBOOL         is_audio_decoder)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDecoderProcfsDebug");

    ITEM_VARIABLE item_var;
    XBOOL         has_video = XFALSE;

    /* first check which decoders are going to be defined in
       this connection */
    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_VIDEO,
    &item_var);
    has_video = item_var.u.has_video.result;

    /* Should handle the decoder procfs debug if:
       1. Currently handling video decoder
       2. OR - there is no video and currently handling audio
       3. driver debug is required according to config file (frequency is not 0) */
    if (((is_video_decoder) ||
     (!has_video && is_audio_decoder)) &&
    (DriverDebugFrequency > 0))
    {
        XDEBUG_TRACE1_5("-MS_PROCFS- handling decoder debug: is_video_decoder=%s, is_audio_decoder=%s, "
                "has_video=%s, DriverDebugIsStarted=%s, operation=%s.",
                XBOOL_TO_STRING(is_video_decoder),
                XBOOL_TO_STRING(is_audio_decoder),
                XBOOL_TO_STRING(has_video),
                XBOOL_TO_STRING(DriverDebugIsStarted),
                ((operation == E_JOB_OPERATION_DO) ? "DO" : "UNDO"));

        /* start debug timer operation - if we are at "do" and
           the debug is not yet started (by another playback connection? */
        if ((operation == E_JOB_OPERATION_DO) &&
            (DriverDebugIsStarted == XFALSE))
        {
            DriverDebugTimer.Construct(
            DriverDebugTimerTick,
            NULL);

            DriverDebugTimer.Set(DriverDebugFrequency);

            DriverDebugIsStarted = XTRUE;
        }

        if ((operation == E_JOB_OPERATION_UNDO) &&
            (DriverDebugIsStarted == XTRUE))
        {
            if (DriverDebugTimer.IsSet() == XTRUE)
            {
                DriverDebugTimer.Cancel();
            }

            DriverDebugTimer.~TIMER();

            DriverDebugIsStarted = XFALSE;
        }
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DECODER_WRITER_FILTER::DriverDebugTimerTick(_in_ TIMER_EVENT event,
                            _in_ void *p_timer_owner)
{
    if (event == E_TIMER_EVENT_TICKED)
    {
        CDISERVER_PrintDeviceDebug();

        DriverDebugTimer.Set(DriverDebugFrequency);
    }

    return;
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

uint32_t DECODER_WRITER_FILTER::ConvertMsFrameRateToDecoderFrameRate(uint32_t frame_rate)
{
#ifdef VIDEO_DECODER_FEATURE_CONFIGURE
    switch(frame_rate)
    {
        case E_MS_DECODER_FRAME_RATE_VALUE_23_976:
            return VIDEO_DECODER_FRAME_RATE_23_976;
        case E_MS_DECODER_FRAME_RATE_VALUE_24:
            return VIDEO_DECODER_FRAME_RATE_24;
        case E_MS_DECODER_FRAME_RATE_VALUE_25:
            return VIDEO_DECODER_FRAME_RATE_25;
        case E_MS_DECODER_FRAME_RATE_VALUE_29_97:
            return VIDEO_DECODER_FRAME_RATE_29_97;
        case E_MS_DECODER_FRAME_RATE_VALUE_30:
            return VIDEO_DECODER_FRAME_RATE_30;
        case E_MS_DECODER_FRAME_RATE_VALUE_50:
            return VIDEO_DECODER_FRAME_RATE_50;
        case E_MS_DECODER_FRAME_RATE_VALUE_59_94:
            return VIDEO_DECODER_FRAME_RATE_59_94;
        case E_MS_DECODER_FRAME_RATE_VALUE_60:
            return VIDEO_DECODER_FRAME_RATE_60;
        case E_MS_DECODER_FRAME_RATE_VALUE_7_493:
            return VIDEO_DECODER_FRAME_RATE_7_493;
        case E_MS_DECODER_FRAME_RATE_VALUE_10:
            return VIDEO_DECODER_FRAME_RATE_10;
        case E_MS_DECODER_FRAME_RATE_VALUE_11_988:
            return VIDEO_DECODER_FRAME_RATE_11_988;
        case E_MS_DECODER_FRAME_RATE_VALUE_12:
            return VIDEO_DECODER_FRAME_RATE_12;
        case E_MS_DECODER_FRAME_RATE_VALUE_12_5:
            return VIDEO_DECODER_FRAME_RATE_12_5;
        case E_MS_DECODER_FRAME_RATE_VALUE_14_985:
            return VIDEO_DECODER_FRAME_RATE_14_985;
        case E_MS_DECODER_FRAME_RATE_VALUE_15:
            return VIDEO_DECODER_FRAME_RATE_15;
        case E_MS_DECODER_FRAME_RATE_VALUE_20:
            return VIDEO_DECODER_FRAME_RATE_20;
    }
#endif
    return 0;
}

MS_STATUS DECODER_WRITER_FILTER::GetVideoDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVideoDecoderInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->decoder_buffer_size_video = ms_video_decoder_buffer.bufferSize;
    ms_diag_info->decoder_buffer_usage_video = ms_video_decoder_buffer.currentUsage;
    ms_diag_info->last_position_written_to_video_decoder = ms_video_decoder_buffer.lastWrittenPosition;
    ms_diag_info->last_position_displayed_by_video_decoder = ms_video_decoder_buffer.lastDisplayedPosition;

    return ms_status;
}

MS_STATUS DECODER_WRITER_FILTER::GetAudioDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO("GetAudioDecoderInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->decoder_buffer_size_audio = ms_audio_decoder_buffer.bufferSize;
    ms_diag_info->decoder_buffer_usage_audio = ms_audio_decoder_buffer.currentUsage;
    ms_diag_info->last_position_written_to_audio_decoder = ms_audio_decoder_buffer.lastWrittenPosition;

    return ms_status;
}

MS_STATUS DECODER_WRITER_FILTER::GetSubtitleDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    XDEBUG_DEFINE_FUNC_INFO("GetSubtitleDecoderInfo");
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_diag_info->decoder_buffer_size_subtitles = ms_subtitle_decoder_buffer.bufferSize;
    ms_diag_info->decoder_buffer_usage_subtitles = ms_subtitle_decoder_buffer.currentUsage;

    return ms_status;
}