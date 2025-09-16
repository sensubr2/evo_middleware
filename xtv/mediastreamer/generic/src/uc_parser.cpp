/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:


\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
extern "C" {
    /* system include files */
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

    /* project include files */
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "graphs.h"
}
#include "ms_utils.hpp"

#include "memory_mgr.hpp"  /* for memory allocation */
#include "item.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "uc_parser.hpp"

#define IFRAME_MONITOR_TIMEOUT_BASE_MS (15000000U)

#define EXTRA_DATA_SIZE (2048)

using namespace MSCPP;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XULONG UC_PARSER_FILTER::m_audio_only_first_burst_timeout_in_milli;
XULONG UC_PARSER_FILTER::m_audio_only_continuous_burst_timeout_in_milli;
XULONG UC_PARSER_FILTER::m_duration_limit_for_iframe_trickmode;

/*****************************************************************************\
\Filter interface implementation
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UcParser_FILE_ID, "UC_PARSER");
//#define DASH_PERIOD_ID_PRINT 1

void UC_PARSER_FILTER::AttachFilter(_in_ ITEM    *p_item,
                       _in_ ATTACH_FILTER_TYPE  type,
                       _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachFilter");

    MS_DEST_PULL *p_other_dest_pull;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("Invalid attach filter type");
            break;

        case E_ATTACH_DEST_FILTER:
            MS_ASSERT_ZERO("ATTACH_DEST_FILTER is not expected. "
                   "UC_PARSER_AttachVideoDest or UC_PARSER_AttachAudioDest or UC_PARSER_AttachSubtitlesDest should be used.");
            break;

        case E_ATTACH_DEST_PULL:

            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(p_item, this);
            break;
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::DetachFilter(_in_ ITEM    *p_item,
                       _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::DetachFilter");

    MS_ASSERT_ZERO("Detach not expected for UC_PARSER");
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *UC_PARSER_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *UC_PARSER_FILTER::GetDest(ITEM  *p_item)
{
    return (MS_FILTER *)XNULL;
}

MS_FILTER *UC_PARSER_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Command");
    MS_ASSERT_ZERO("Command not expected for UC_PARSER");
    return;
}

/*****************************************************************************\
\SrcPull interface implementation
\*****************************************************************************/
void UC_PARSER_FILTER::AttachDest(_in_ ITEM     *p_item,
                     _in_ MS_DEST_PULL *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachDest");
    MS_ASSERT_ZERO("call not expected");
    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::DetachDest");
    MS_ASSERT_ZERO("call not expected");
    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
                      _in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");
    MS_ASSERT_ZERO("call not expected");
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
                    _in_out_ SRC_PULL_QUERY *p_query)
{

    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::QueryPro");
    MS_ASSERT_ZERO("call not expected");

    return;
}

/*---------------------------------------------------------------------------*/
/*
  - Update that a new caller (sub-chain) has issues a read request.
  - If all active components made a request do following:
  -
*/
void UC_PARSER_FILTER::Read(_in_ MS_DEST_PULL *p_caller,
                   _in_ const SRC_PULL_READ_INFO    *p_params)
{
    m_is_after_seek = XFALSE;

    /*
       This function is called by the different destination filters.
       It stores the requests until all the components are currently "playing" have issued their requests.
    */
    StoreReadRequest(p_caller, p_params);

    if(AllActiveComponentsRequested())
    {
        EventsFsm(E_UC_PARSER_EV_READ,NULL);
    }
}

void MSCPP::UC_PARSER_FILTER::HandleRead()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRead");
    UCSRV_READ_REQUEST   request;
    int                               num_streams = 0;
    XBOOL is_bof;
    BuildRequestAndUpdateTmInfo(&request, &is_bof);

    /* if we reach negative position return BOF immediately without going to AVCU server */
    if (is_bof)
    {
        DEST_PULL_READ_DONE_INFO    read_done_info;

        XDEBUG_TRACE1_1("Reached read BOF, hMC=0x%x",
                p_m_item->GetXconnection());

        memset(&read_done_info, 0, sizeof(read_done_info));
        read_done_info.header.is_begin_of_file = XTRUE;
        if(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
        {
            XDEBUG_TRACE1_0("bof - returning read done immediately for video");
            m_is_pending_video_request = XFALSE;
            p_m_video_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
        }

        if(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
        {
            XDEBUG_TRACE1_0("bof - returning read done immediately for audio");
            m_is_pending_audio_request = XFALSE;
            p_m_audio_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
        }
        if(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
        {
            XDEBUG_TRACE1_0("bof - returning read done immediately for subtitles");
            m_is_pending_subtitles_request = XFALSE;
            p_m_subtitles_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
        }
        EventsFsm_SetState(E_UC_PARSER_ST_IDLE);
    }
    else
    {
        /* go ahead and issue the request to the server */
        if(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
        {
            BuildVideoRequest(&request.requests[num_streams]);
            m_is_pending_video_request = XFALSE;
            num_streams++;
        }

        if (m_current_strategy != E_UC_PLAY_STRATEGY_I_FRAME)
        {
            if(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
            {
                BuildAudioRequest(&request.requests[num_streams]);
                m_is_pending_audio_request = XFALSE;
                num_streams++;
/*
MS_ENABLE_DASH_ADAPTATION_SET_ORDER_CHANGE_SUPPORT this FD used to enable adaptation set order change feature in DASH
nonts playback. If this FD not enabled below mentioned usecase won't work in DASH multiperiod playback.
Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle.
*/
#ifndef MS_ENABLE_DASH_ADAPTATION_SET_ORDER_CHANGE_SUPPORT
            }
            if(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
            {
#endif
                /*
                * if audio present, now by default we activate subtitle request also.
                * Because in dash multiperiod we have below usecase
                * Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle
                * subtitle pid will be AVCU_API_STREAM_ID_ILLEGAL if subtitle is not present in 1st period.
                */
                BuildSubtitlesRequest(&request.requests[num_streams]);
                m_is_pending_subtitles_request = XFALSE;
                num_streams++;
            }
        }

        request.num_requests = num_streams;

        m_is_right_after_continuity = XFALSE;

        m_cancel_token = XFALSE;
        request.p_cancel_token = &m_cancel_token;

        UCSRV_Read(&request, UcSrvCb, (void*)this);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::CancelRead(_in_ MS_DEST_PULL  *p_caller)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleCancelRead");
    DEST_PULL_READ_DONE_INFO    read_done_info;
    XBOOL                       call_read_done = XFALSE;

    InitDestContentHeader(&read_done_info.header);

    m_cancel_token = XTRUE;

    if(p_caller == p_m_video_dest)
    {
        XDEBUG_TRACE1_2("Read Cancelled for VIDEO component of hMC=0x%x. %s",
                p_m_item->GetXconnection(),
                (m_is_pending_video_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");

        if (m_is_pending_video_request == XTRUE)
        {
            m_is_pending_video_request = XFALSE;
            call_read_done = XTRUE;
        }
    }

    if(p_caller == p_m_audio_dest)
    {
        XDEBUG_TRACE1_2("Read Cancelled for AUDIO component of hMC=0x%x. %s",
                            p_m_item->GetXconnection(),
                            (m_is_pending_audio_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");

        if ( m_is_pending_audio_request == XTRUE )
        {
            m_is_pending_audio_request = XFALSE;
            call_read_done = XTRUE;
        }
    }

    if(p_caller == p_m_subtitles_dest)
    {
        XDEBUG_TRACE1_2("Read Cancelled for SUBTITLES component of hMC=0x%x. %s",
                            p_m_item->GetXconnection(),
                            (m_is_pending_subtitles_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");

        if (m_is_pending_subtitles_request == XTRUE)
        {
            m_is_pending_subtitles_request = XFALSE;
            call_read_done = XTRUE;
        }
    }

    if (call_read_done == XTRUE)
    {
        p_caller->ReadDone(this,
               MS_STATUS_OK,
               &read_done_info);
    }
    /* TBD: currently cancellation of one component cancels all of them. Requires design. */
    EventsFsm(E_UC_PARSER_EV_CANCEL,NULL);
}

/*****************************************************************************\
\Public Functions Bodies
\*****************************************************************************/
MS_STATUS UC_PARSER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UC_PARSER_FILTER::Init");
    MS_STATUS status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UC_PARSER_FILTER::Term");

    XDEBUG_TRACE1_0("In (and out)");
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::DeclareMemory(int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UC_PARSER_FILTER::DeclareMemory");
    MS_STATUS ms_status = MS_STATUS_OK;

    /*Two times memory declared, Because of DASH multiperiod usecase temporary
     structure we have maintained to store new period data.*/
    ms_status = MEMORY_MGR::DeclareNeededMemory(EXTRA_DATA_SIZE,num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = MEMORY_MGR::DeclareNeededMemory(EXTRA_DATA_SIZE,num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(AVCU_API_STREAM_INFO),num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(AVCU_API_STREAM_INFO),num_instances);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
UC_PARSER_FILTER::UC_PARSER_FILTER(_in_ ITEM                *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Construct");

    XDEBUG_TRACE3_2("Enter this=0x%p, p_item=0x%p\n", this, p_item);

    /* init super classes */
    /* init super classes */
    m_type = E_MS_FILTER_TYPE_UC_PARSER;
    m_num_items = 0;

    p_m_item = p_item;
    p_m_item->is_stream_updated = XFALSE;

    m_lastperiod_length = 0;
    m_periodLength[UC_STREAM_VIDEO]=0;
    m_periodLength[UC_STREAM_AUDIO]=0;
    m_periodLength[UC_STREAM_SUBTITLES]=0;
    m_is_eop_download_triggered = XFALSE;

    memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
    memset(m_periodID[UC_STREAM_VIDEO],0,DASH_PERIOD_ID_SIZE);
    memset(m_periodID[UC_STREAM_AUDIO],0,DASH_PERIOD_ID_SIZE);
    memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);
    m_should_swap_endianes_new_period =XFALSE;

    p_m_video_dest = (MS_DEST_PULL*)XNULL;
    p_m_audio_dest = (MS_DEST_PULL*)XNULL;
    p_m_subtitles_dest = (MS_DEST_PULL*)XNULL;

    m_video_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_audio_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_subs_stream_id = AVCU_API_STREAM_ID_ILLEGAL;

    m_new_period_video_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_new_period_audio_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_new_period_subs_stream_id = AVCU_API_STREAM_ID_ILLEGAL;

    memset(&m_last_video_request, 0, sizeof(m_last_video_request));
    memset(&m_last_audio_request, 0, sizeof(m_last_audio_request));
    memset(&m_last_subtitles_request, 0, sizeof(m_last_subtitles_request));

    m_is_pending_video_request = XFALSE;
    m_is_pending_audio_request = XFALSE;
    m_is_pending_subtitles_request = XFALSE;

    m_avcu_context = AVCU_API_CONTEXT_HANDLE_ILLEGAL;

    m_is_right_after_continuity = XTRUE;

    m_cancel_token = XFALSE;

    p_m_streams_info = (AVCU_API_STREAM_INFO*)XNULL;
    p_m_new_period_streams_info = (AVCU_API_STREAM_INFO*)XNULL;

    InitFrameRateMatrixEntry(&m_frame_rate_matrix[0], 7.493,    E_MS_DECODER_FRAME_RATE_VALUE_7_493);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[1], 10,       E_MS_DECODER_FRAME_RATE_VALUE_10);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[2], 11.988,   E_MS_DECODER_FRAME_RATE_VALUE_11_988);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[3], 12,       E_MS_DECODER_FRAME_RATE_VALUE_12);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[4], 12.5,     E_MS_DECODER_FRAME_RATE_VALUE_12_5);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[5], 14.985,   E_MS_DECODER_FRAME_RATE_VALUE_14_985);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[6], 15,       E_MS_DECODER_FRAME_RATE_VALUE_15);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[7], 20,       E_MS_DECODER_FRAME_RATE_VALUE_20);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[8], 23.976,   E_MS_DECODER_FRAME_RATE_VALUE_23_976);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[9], 24,       E_MS_DECODER_FRAME_RATE_VALUE_24);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[10], 25,      E_MS_DECODER_FRAME_RATE_VALUE_25);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[11], 29.97,   E_MS_DECODER_FRAME_RATE_VALUE_29_97);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[12], 30,      E_MS_DECODER_FRAME_RATE_VALUE_30);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[13], 50,      E_MS_DECODER_FRAME_RATE_VALUE_50);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[14], 59.94,   E_MS_DECODER_FRAME_RATE_VALUE_59_94);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[15], 60,      E_MS_DECODER_FRAME_RATE_VALUE_60);

    memset(&m_components, 0, sizeof(m_components));
    memset(&m_new_period_components, 0, sizeof(m_new_period_components));

    m_is_after_seek = XFALSE;

    m_position_in_incomplete_frame = 0;

    m_current_strategy = E_UC_PLAY_STRATEGY_NONE;

    m_current_state = E_UC_PARSER_ST_IDLE;

    m_need_to_cancel_avcu = XFALSE;

    m_should_swap_endianes = XFALSE;

    memset(&m_tm_info, 0, sizeof(m_tm_info));
    m_tm_info.m_is_monitoring_current_Iframe     = XFALSE;
    m_tm_info.m_is_Iframe_monitor_timeout_raised = XFALSE;

    ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_OPEN_AVCU_CONTEXT,
                                            (MS_FILTER*)(this),
                                            p_item,
                                            HandleOpenContextJob);

    memset(seg_time_line_enteries_list, 0, sizeof(seg_time_line_enteries_list));
    memset(&m_video_profile_list, 0, sizeof(m_video_profile_list));
    memset(&m_current_video_profile, 0, sizeof(STREAM_PROFILE));
    m_set_speed_in_progress = XFALSE;
    m_set_position_in_progress = XFALSE;

    return;
}

/*---------------------------------------------------------------------------*/
UC_PARSER_FILTER::~UC_PARSER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Destruct");

    XDEBUG_TRACE3_1("Enter this= 0x%p", this);
    FreeExtraData(&m_components);
    FreeExtraData(&m_new_period_components);

    if(p_m_streams_info!=NULL)
    {
        MEMORY_MGR::free(p_m_streams_info);
        p_m_streams_info = NULL;
    }

    if(p_m_new_period_streams_info!=NULL)
    {
        MEMORY_MGR::free(p_m_new_period_streams_info);
        p_m_new_period_streams_info = NULL;
    }

    ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_OPEN_AVCU_CONTEXT,
                          (MS_FILTER*)(this));
    return;
}
/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachVideoDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachVideoDest");

    XDEBUG_TRACE3_2("Enter: Attaching video dest %p to UC Parser %p",p_dest_filter, this);

    p_m_video_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachAudioDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachAudioDest");

    XDEBUG_TRACE3_2("Enter: Attaching audio dest %p to UC Parser %p",p_dest_filter, this);

    p_m_audio_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachSubtitlesDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachSubtitlesDest");

    XDEBUG_TRACE3_2("Enter: Attaching subtitles dest %p to UC Parser %p",p_dest_filter, this);

    p_m_subtitles_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::GetStreamTMCaps(uint32_t  *p_stream_caps)
{
    /* Convert the stored stream caps (contained in the AVCU_API_STREAM_INFO struct) into
       a Media Streamer's enum and store it the given out argument */
    *p_stream_caps = m_stream_caps;
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::GetComponents(MS_USER_CONTENT_COMPONENTS  **p_p_components_info)
{
    *p_p_components_info = &m_components;

    /* The assumption here is that the m_components field is initialized
       if p_m_streams_info was retrieved from the AVCU component. */
    return (p_m_streams_info  != XNULL) ? MS_STATUS_OK : MS_STATUS_ERROR;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::SetInitialPosition(XI64 pos_time, XBOOL is_playback_direction_forward)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::SetInitialPosition");

    AVCU_API_SEEK_DIRECTION seek_direction = AVCU_API_SEEK_DIRECTION_NEXT_KEY;

    XDEBUG_TRACE1_1("set position to %d", MSUTILS::XI64Low(&pos_time));

    m_position_in_incomplete_frame = 0;
    m_is_right_after_continuity = XTRUE;

    if(is_playback_direction_forward == XFALSE)
    {
        /* Set seek direction accordingly */
        seek_direction = AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY;
    }
    m_set_position_in_progress = XTRUE;
    UCSRV_SetPosition(m_avcu_context, pos_time, seek_direction, UcSrvCb, (void*)this);
}

void UC_PARSER_FILTER::GetPosition(AVCU_API_POSITION_TYPE position_type)
{
    UCSRV_GetPosition(m_avcu_context,position_type,UcSrvCb, (void*)this);
}

void UC_PARSER_FILTER::GetPosition(AVCU_API_POSITION_TYPE position_type,
                                   FILTER_GET_POSITION_CALLBACK  callback,
                                   void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::GetPosition");
    if(m_set_speed_in_progress || m_set_position_in_progress)
    {
        XDEBUG_TRACE1_0("GetPosition will return ERROR as SetPosition is Ongoing.");
        FILTER_GET_POSITION_DATA data;
        data.type = E_FILTER_GET_POSITION_DATA_TYPE_PTS;
        callback(p_user_data,XFALSE,data,MS_STATUS_ERROR);
    }
    else
    {
        m_position_callback = callback;
        m_user_data = p_user_data;
        UCSRV_GetPosition(m_avcu_context,position_type,UcSrvCb,(void*)this);
    }
}

UC_PLAY_STRATEGY UC_PARSER_FILTER::GetCurrentPlayStrategy(void)
{
    return m_current_strategy;
}

XULONG UC_PARSER_FILTER::GetCurrentTrickSpeed(void)
{
    return m_tm_info.m_Iframe_speed;
}

void UC_PARSER_FILTER::ConfigurePlayStrategy(   UC_PLAY_STRATEGY    strategy,
                        MS_DURATION         duration,
                        XLONG               gap,
                        XI64                pos_time,
                        XLONG               speed,
                        XBOOL               is_smooth_speed_change)
{
    UC_PLAY_STRATEGY prev_strategy = E_UC_PLAY_STRATEGY_NONE;

    XDEBUG_DEFINE_FUNC_INFO("ConfigurePlayStrategy");

    XDEBUG_TRACE1_5("changing strategy from "
            "[strategy=%d duration.type=%d duration.u.time=%lu duration.u.frames=%lu gap=%lu]",
            m_current_strategy,
            m_tm_info.m_requested_duration.type,
            m_tm_info.m_requested_duration.u.time,
            m_tm_info.m_requested_duration.u.frames,
            m_tm_info.m_requested_gap);
    XDEBUG_TRACE1_5("to "
            "[strategy=%d duration.type=%d duration.u.time=%lu duration.u.frames=%lu gap=%lu]",
            strategy,
            duration.type,
            duration.u.time,
            duration.u.frames,
            gap);

    prev_strategy = m_current_strategy;
    m_current_strategy = strategy;

    switch(strategy)
    {
        case E_UC_PLAY_STRATEGY_SMOOTH:
        case E_UC_PLAY_STRATEGY_PAUSED:
            /* Skip SelectStreams for smooth transitions as we do not want to discard current frame */
            if(XFALSE == is_smooth_speed_change)
            {
                /* Update tm_into structure for skip */
                m_tm_info.m_Iframe_speed = speed;
                m_tm_info.m_is_skip_needed = XTRUE;
                m_tm_info.m_requested_seek_time = MSUTILS::XI64Low(&pos_time);

                /* For ABR based DASH/HLS playback, no need to call select_stream as ABR internally handles
                this. For Other playback no need to skip.
                This is allowed for first time of playback_session in DASH/HLS also.
                NOTE:: (1)p_m_item->IsUserContentAbr() is XTRUE, if DASH/HLS. For
                    other content format p_m_item->IsUserContentAbr() is XFALSE. This is set in
                    nwf_prod.c in NwfProdConfigNonTS_delegate API.
                    (2)GetFirstFramePresentedStatus => Used in MS to send firstframe status to upperlayer.
                    This returns "true" when first_frame_presented arrieved.
                */
                if(p_m_item->IsUserContentAbr() == XFALSE || p_m_item->GetFirstFramePresentedStatus() == false)
                {
                    /* UCSRV_SelectStreams (AVCU_API_SelectStreamInfo) will reset the current_frame */
                    /* so we should reset m_position_in_incomplete_frame */
                    m_position_in_incomplete_frame = 0;
                    /* in smooth we need all stream: video, audio and subtitles (if exists) */
                    UCSRV_SelectStreams(m_avcu_context,
                        m_video_stream_id,
                        m_audio_stream_id,
                        m_subs_stream_id);
                }
            }
            /* Set the speed only if we are coming from I-Frame trick mode.*/
            if ((prev_strategy == E_UC_PLAY_STRATEGY_I_FRAME) && ((m_stream_caps & MS_STREAM_TM_CAPS_TM_I_FRAME) == MS_STREAM_TM_CAPS_TM_I_FRAME))
            {
                m_set_speed_in_progress = XTRUE;
                /* Need to ensure we set the speed if we are coming back to smooth
                   from I frame mode */
                UCSRV_SetSpeed(m_avcu_context,
                        speed,
                        UcSrvCb,
                        (void*)this);
                {
                    /* We also want to tell the downstream chain the new speed */
                    DEST_CMD dest_command;

                    m_lastperiod_length = 0;
                    m_periodLength[UC_STREAM_VIDEO]=0;
                    m_periodLength[UC_STREAM_AUDIO]=0;
                    m_periodLength[UC_STREAM_SUBTITLES]=0;
                    memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
                    memset(m_periodID[UC_STREAM_VIDEO],0,DASH_PERIOD_ID_SIZE);
                    memset(m_periodID[UC_STREAM_AUDIO],0,DASH_PERIOD_ID_SIZE);
                    memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);

                    dest_command.tag = E_DEST_CMD_SET_SPEED_TAG;
                    dest_command.data.set_speed_data.p_item = p_m_item;
                    dest_command.data.set_speed_data.speed = speed;
                    dest_command.data.set_speed_data.is_reverse_blocks  = XFALSE;
                    dest_command.data.set_speed_data.is_key_frame = XFALSE;

                    p_m_video_dest->Command(this, &dest_command);
                }
            }
        break;
        case E_UC_PLAY_STRATEGY_JUMP_PLAY:

            XDEBUG_ASSERT(MSUTILS::XI64Hi(&pos_time) == 0);

            m_tm_info.m_requested_duration = duration;
            m_tm_info.m_requested_gap = gap;
            m_tm_info.m_requested_seek_time = MSUTILS::XI64Low(&pos_time);


            m_tm_info.m_prev_requested_seek_time = 0;

            m_tm_info.m_coordinated_start_time = MSUTILS::XI64Low(&pos_time);
            m_tm_info.m_updated_duration = duration;
            m_tm_info.m_updated_gap = gap;
            m_tm_info.m_gaps_counter = 0;
            m_tm_info.m_vid_prev_first_frame_time = MSUTILS::XI64Low(&pos_time);
            m_tm_info.m_vid_prev_last_frame_time = MSUTILS::XI64Low(&pos_time);
            m_tm_info.m_accumulated_chunk_time = 0;
            m_tm_info.m_accumulated_chunk_frames = 0;
            m_tm_info.m_is_skip_needed = XTRUE;

            /* UCSRV_SelectStreams (AVCU_API_SelectStreamInfo) will reset the current_frame */
            /* so we should reset m_position_in_incomplete_frame */
            m_position_in_incomplete_frame = 0;

            /* in jump play we just want to get video. No need to inject audio data.
               This may also improve performance */
            UCSRV_SelectStreams(m_avcu_context,
                    m_video_stream_id,
                    AVCU_API_STREAM_ID_ILLEGAL,
                    AVCU_API_STREAM_ID_ILLEGAL);
        break;
        case E_UC_PLAY_STRATEGY_I_FRAME:
            /* In I frame mode we only select the video stream, and we need
               to set the speed on the UCSERVER filter.*/
            m_set_speed_in_progress = XTRUE;

            m_tm_info.m_Iframe_speed = speed;
            m_tm_info.m_is_monitoring_current_Iframe = XFALSE;
            /* UCSRV_SelectStreams (AVCU_API_SelectStreamInfo) will reset the current_frame */
            /* so we should reset m_position_in_incomplete_frame */
            m_position_in_incomplete_frame = 0;

            if ((prev_strategy == E_UC_PLAY_STRATEGY_SMOOTH) ||
                (prev_strategy == E_UC_PLAY_STRATEGY_PAUSED))
            {
                m_tm_info.m_is_skip_needed = XTRUE;
                m_tm_info.m_requested_seek_time = MSUTILS::XI64Low(&pos_time);
            }

            /* For DASH playback, no need to call select_stream as ABR internally handling
               this. Other than DASH playback no need skip this call as of now.

               NOTE: p_m_item->IsUserContentAbr() is XTRUE if "CONTENT_FORMAT_TYPE_MPEGDASH". For
                     other content format p_m_item->IsUserContentAbr() is XFALSE. This is set in
                     nwf_prod.c in NwfProdConfigNonTS_delegate API.
             */
            if(p_m_item->IsUserContentAbr() == XFALSE)
            {
                if ((prev_strategy == E_UC_PLAY_STRATEGY_SMOOTH) ||
                    (prev_strategy == E_UC_PLAY_STRATEGY_PAUSED))
                {
                    XDEBUG_TRACE1_0("De-select audio and subtitle while Trickmode operation");
                    UCSRV_SelectStreams(m_avcu_context,
                        m_video_stream_id,
                        AVCU_API_STREAM_ID_ILLEGAL,
                        AVCU_API_STREAM_ID_ILLEGAL);
                }
            }

            UCSRV_SetSpeed(m_avcu_context,
                    speed,
                    UcSrvCb,
                    (void*)this);
            {
                /* We also want to tell the downstream chain the new speed */
                DEST_CMD dest_command;

                m_lastperiod_length = 0;
                m_periodLength[UC_STREAM_VIDEO]=0;
                m_periodLength[UC_STREAM_AUDIO]=0;
                m_periodLength[UC_STREAM_SUBTITLES]=0;
                memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
                memset(m_periodID[UC_STREAM_VIDEO],0,DASH_PERIOD_ID_SIZE);
                memset(m_periodID[UC_STREAM_AUDIO],0,DASH_PERIOD_ID_SIZE);
                memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);

                dest_command.tag = E_DEST_CMD_SET_SPEED_TAG;
                dest_command.data.set_speed_data.p_item = p_m_item;
                dest_command.data.set_speed_data.speed = speed;
                dest_command.data.set_speed_data.is_reverse_blocks  = XFALSE;
                dest_command.data.set_speed_data.is_key_frame = XTRUE;

                p_m_video_dest->Command(this, &dest_command);
            }
    break;
    default:
        MS_ASSERT_ZERO("unknown strategy");
    }
}

void UC_PARSER_FILTER::RefreshComponent(MS_COMPONENT_TYPE  comp_type,
                         AVCU_API_STREAM_ID  stream_id)
{
    XDEBUG_DEFINE_FUNC_INFO("RefreshComponent");
    XBOOL stream_id_changed = XFALSE;

    switch(comp_type)
    {
        case MS_COMPONENT_AUDIO:
            if(m_audio_stream_id != stream_id)
            {
                m_periodLength[UC_STREAM_AUDIO]=0;
                memset(m_periodID[UC_STREAM_AUDIO],0,DASH_PERIOD_ID_SIZE);
                stream_id_changed = XTRUE;
                m_audio_stream_id = stream_id;
            }
            break;
        case MS_COMPONENT_SUBTITLES:
            if(m_subs_stream_id != stream_id)
            {
                m_periodLength[UC_STREAM_SUBTITLES]=0;
                memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);
                stream_id_changed = XTRUE;
                m_subs_stream_id = stream_id;
            }
            break;
        default:
            {
                XDEBUG_TRACE1_0("ERROR changing of this comp not supported.");
                break;
            }
    }

    if (stream_id_changed == XTRUE)
    {
        UCSRV_SelectStreams(m_avcu_context,
                    m_video_stream_id,
                    m_audio_stream_id,
                    m_subs_stream_id);
    }
}

void UC_PARSER_FILTER::UpdateNewPeriodStreamID(AVCU_API_STREAM_ID   video_stream_id,
                        AVCU_API_STREAM_ID  audio_stream_id,
                        AVCU_API_STREAM_ID  subs_stream_id,
                        int32_t  audio_offset,
                        int32_t  subs_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateNewPeriodStreamID");

    XDEBUG_TRACE1_10("Stream_selection oldid[v=%d a=%d s=%d]oldoffset[a=%d s=%d] newid[v=%d a=%d s=%d]newoffset[a=%d s=%d]"
        ,m_video_stream_id,m_audio_stream_id,m_subs_stream_id
        ,m_audio_offset,m_subs_offset
        ,video_stream_id,audio_stream_id,subs_stream_id
        ,audio_offset,subs_offset);

    m_video_stream_id=video_stream_id;
    m_audio_stream_id=audio_stream_id;
    m_subs_stream_id=subs_stream_id;
    m_audio_offset=audio_offset;
    m_subs_offset=subs_offset;
}

void UC_PARSER_FILTER::SetNewPeriodStreamSelection(AVCU_API_STREAM_ID           video_id
                        ,AVCU_API_STREAM_ID audio_id,AVCU_API_STREAM_ID subtitle_id)
{
    XDEBUG_DEFINE_FUNC_INFO("SetNewPeriodStreamSelection");

    MS_MIL_DBG_3("multiperiod_dbg: NewPeriodStreamSelection [v=%d a=%d s=%d]"
    ,video_id,audio_id,subtitle_id);

    UCSRV_NewPeriodStreamSelection(m_avcu_context,
                        video_id,
                        audio_id,
                        subtitle_id);
}

void UC_PARSER_FILTER::SetStreamSelection(AVCU_API_STREAM_ID  video_stream_id,
                         AVCU_API_STREAM_ID  audio_stream_id,
                         AVCU_API_STREAM_ID  subs_stream_id,
                         int32_t             audio_offset,
                         int32_t             subs_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("SetStreamSelection");
    XBOOL stream_id_changed = XFALSE;
    XBOOL subs_offset_changed = XFALSE;
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE1_5("OLD selection: video [%d] audio [%d] subtitles [%d] aud_offset [%d] subs_offset [%d]",
            m_video_stream_id,
            m_audio_stream_id,
            m_subs_stream_id,
            m_audio_offset,
            m_subs_offset);

    XDEBUG_TRACE1_5("NEW selection: video [%d] audio [%d] subtitles [%d] aud_offset [%d] subs_offset [%d]",
            video_stream_id,
            audio_stream_id,
            subs_stream_id,
            audio_offset,
            subs_offset);


    if ( (m_video_stream_id != video_stream_id) ||
     (m_audio_stream_id != audio_stream_id) ||
     (m_subs_stream_id != subs_stream_id) )
    {
        stream_id_changed = XTRUE;
    }

    if (m_subs_offset != subs_offset)
    {
        XDEBUG_ASSERT(subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
        subs_offset_changed = XTRUE;
    }

    m_video_stream_id=video_stream_id;
    m_audio_stream_id=audio_stream_id;
    m_subs_stream_id=subs_stream_id;
    m_audio_offset=audio_offset;
    m_subs_offset=subs_offset;

    if (stream_id_changed == XTRUE)
    {
        /* Initial StreamSelection will be done via CONFIGURE_INITIAL, only language changes
        handled here. Applicable only for ABR Based DASH/HLS.
        Rest all NONTS we can allow UCSRV_SelectStreams anytime.
        */
        if(p_m_item->IsUserContentAbr() == XFALSE || p_m_item->GetFirstFramePresentedStatus() == true)
        {
            UCSRV_SelectStreams(m_avcu_context,
                m_video_stream_id,
                m_audio_stream_id,
                m_subs_stream_id);
        }
        /* duration may be updates as a result of user stream selection, update item for future use */
        UCSRV_GetDuration(m_avcu_context, &(item_var.u.uc_content_duration.duration));
        item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_CONTENT_DURATION;
        p_m_item->SetVariable(&item_var);
    }

    if (subs_offset_changed == XTRUE)
    {
        UCSRV_SetSubtitlesOffset(m_avcu_context,
                 m_subs_stream_id,
                 m_subs_offset);
    }
}

/*****************************************************************************\
\ Private Internal Functions
\*****************************************************************************/
MS_STATUS UC_PARSER_FILTER::LoadConfiguration()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS status;

    status = CONFIG_MGR_GetValueUnsignedInt32("UCParserAudioOnlyFirstBurstTimeoutInMilli",
        &m_audio_only_first_burst_timeout_in_milli);

    MS_XERR_AB(status == MS_STATUS_OK);

    status = CONFIG_MGR_GetValueUnsignedInt32("UCParserAudioOnlyContinuousBurstTimeoutInMilli",
        &m_audio_only_continuous_burst_timeout_in_milli);

    MS_XERR_AB(status == MS_STATUS_OK);
    MS_XERR_AB(m_audio_only_continuous_burst_timeout_in_milli < m_audio_only_first_burst_timeout_in_milli);

    status = CONFIG_MGR_GetValueUnsignedInt32("UCParserDurationLimitForIframeTrickmode",
        &m_duration_limit_for_iframe_trickmode);

    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_3("m_audio_only_first_burst_timeout_in_milli=%d, m_audio_only_continuous_burst_timeout_in_milli=%d m_duration_limit_for_iframe_trickmode=%d",
            m_audio_only_first_burst_timeout_in_milli, m_audio_only_continuous_burst_timeout_in_milli,m_duration_limit_for_iframe_trickmode);

    XDEBUG_EXIT_POINT:

    return status;
}

SYSTEM_STATUS UC_PARSER_FILTER::UcSrvGetLastDisplayedPtsCb(void *p_data, xint64_t *pts)
{
    ITEM *item = (ITEM *)p_data;
    SYSTEM_STATUS status = MS_STATUS_ERROR;

    if (item != NULL)
    {
        status = item->GetLastDisplayedPtsFromVideoDecoder(pts);
    }

    return status;
}

void UC_PARSER_FILTER::SendNewPeriodUpdatedStreamToItem()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendNewPeriodUpdatedStreamToItem");
    MS_USER_CONTENT_COMPONENTS uc_components={0};
    ITEM_EVENT item_event;

    /*We have to clear all old period stream_component details. Because all old period data consumed by decoder.*/
    FreeExtraData(&m_components);
    memset(&m_components, 0, sizeof(MS_USER_CONTENT_COMPONENTS));

    if(p_m_streams_info!=NULL)
    {
        MEMORY_MGR::free(p_m_streams_info);
        p_m_streams_info = NULL;
    }

    /*Copy the new period stream_component details to MS main struct.*/
    p_m_streams_info = p_m_new_period_streams_info;
    p_m_new_period_streams_info = NULL;
    m_components = m_new_period_components;
    UpdateExtraDataToItem(&m_components);
    m_should_swap_endianes = m_should_swap_endianes_new_period;
    memset(&m_new_period_components, 0, sizeof(m_new_period_components));
    m_should_swap_endianes_new_period =XFALSE;

    /*notify new stream components update to item.*/
    item_event.type = E_ITEM_EVENT_TYPE_ABR_NEW_STREAM_COMPONENT_UPDATE;
    item_event.u.ucstream_info.uc_components = m_components;
    /*
     * Reset the pids before swithcing to new period.
     */
    p_m_item->ResetParamPidsOnPeriodChange();

    XDEBUG_TRACE1_0("multiperiod_dbg: Send E_ITEM_EVENT_TYPE_ABR_NEW_STREAM_COMPONENT_UPDATE");
    p_m_item->RaiseEvent(&item_event);

    /* New period stream details delivered to the core for update request.*/
    p_m_item->is_stream_updated = XFALSE;
}

void UC_PARSER_FILTER::StoreNewPeriodStreams(AVCU_API_STREAM_INFO* p_stream_info,AVCU_API_SELECTED_STREAM *new_period_stream_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StoreNewPeriodStreams");
    MS_USER_CONTENT_COMPONENTS *stream_component_info=NULL;

    /* Stored m_new_period_components and m_should_swap_endianes_new_period will be
    * processed once NO_FRAMES_TO_PRESENT received from decoder.
    */
    BuildMsUserContentComponentsFromAvcuStreamsEx(p_stream_info,&m_new_period_components,&m_should_swap_endianes_new_period);
    m_new_period_video_stream_id = new_period_stream_info->videoStreamId;
    m_new_period_audio_stream_id = new_period_stream_info->audioStreamId;
    m_new_period_subs_stream_id = new_period_stream_info->subtitleStreamId;

    XDEBUG_TRACE1_4("multiperiod_dbg: Storing new period stream components info. total_es_number=%d new_period_selected_items[v=%d, a=%d, sub=%d",
        p_stream_info->esNumber, m_new_period_video_stream_id, m_new_period_audio_stream_id, m_new_period_subs_stream_id);

    p_m_new_period_streams_info = (AVCU_API_STREAM_INFO*)MEMORY_MGR::malloc(sizeof(AVCU_API_STREAM_INFO));

    MS_ASSERT(p_m_new_period_streams_info != XNULL);

    if(p_m_new_period_streams_info != XNULL){
        memset(p_m_new_period_streams_info, 0, sizeof(AVCU_API_STREAM_INFO));
        p_m_new_period_streams_info->contextCaps = p_stream_info->contextCaps;
        p_m_new_period_streams_info->esNumber = p_stream_info->esNumber;

        for(int i=0;i<p_m_new_period_streams_info->esNumber;i++)
        {
            memcpy(&p_m_new_period_streams_info->esArray[i],&p_stream_info->esArray[i],sizeof(AVCU_API_ES_PARAMS));
        }

        /* New period stream details received.*/
        p_m_item->is_stream_updated = XTRUE;
    }
    else
    {
        p_m_item->is_stream_updated = XFALSE;
        MS_ASSERT_ZERO("multiperiod_dbg: memory not allocated");
    }
}

void UC_PARSER_FILTER::UcSrvCb(UCSRV_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UcSrvCb");
    XI64 pos;

    MS_STATUS ms_status;

    UC_PARSER_FILTER *p_uc_parser = (UC_PARSER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case UCSRV_NFY_TYPE_CREATE_CONTEXT_COMPLETED:
            MS_ASSERT(p_data->status != AVCU_API_STATUS_EOF_REACHED);

            if(p_data->status == AVCU_API_STATUS_OK)
            {
                XDEBUG_TRACE1_2("Context %d created for UC Parser 0x%p", p_data->data.create_context_data.ctx, p_uc_parser);
                AVCU_API_STREAM_INFO *p_stream_info = (AVCU_API_STREAM_INFO*)p_data->data.create_context_data.p_streams_info;
                p_uc_parser->m_avcu_context = p_data->data.create_context_data.ctx;

                p_uc_parser->p_m_streams_info = (AVCU_API_STREAM_INFO*)MEMORY_MGR::malloc(sizeof(AVCU_API_STREAM_INFO));

                MS_ASSERT(p_uc_parser->p_m_streams_info != XNULL);

                if(p_uc_parser->p_m_streams_info!=NULL)
                {
                    memset(p_uc_parser->p_m_streams_info, 0, sizeof(AVCU_API_STREAM_INFO));
                    p_uc_parser->p_m_streams_info->contextCaps = p_stream_info->contextCaps;
                    p_uc_parser->p_m_streams_info->esNumber = p_stream_info->esNumber;
                    for(int i=0;i<p_uc_parser->p_m_streams_info->esNumber;i++)
                    {
                        memcpy(&p_uc_parser->p_m_streams_info->esArray[i],&p_stream_info->esArray[i],sizeof(AVCU_API_ES_PARAMS));
                    }
    #if defined(SYSTEM_TYPE_FUSION) || defined(MS_ENABLE_MPEG_DASH)
                    AVCUStreamCapsToMSStreamCaps(&(p_uc_parser->p_m_streams_info->contextCaps),
                                 &(p_uc_parser->m_stream_caps));
    #endif
                    p_uc_parser->BuildMsUserContentComponentsFromAvcuStreams(p_uc_parser->p_m_streams_info);
                    ms_status = MS_STATUS_OK;
                }
                else
                {
                    ms_status = MS_STATUS_ERROR;
                    XDEBUG_ERR1_1("Allocation Failed = %u",sizeof(AVCU_API_STREAM_INFO));
                }
            }
            else
            {
                XDEBUG_ERR2_1("Failed to create context for AVCU Reader 0x%p", p_uc_parser);
                p_uc_parser->m_avcu_context = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
                p_uc_parser->p_m_streams_info = 0;
                ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status, p_data->type);
                if(ms_status == MS_STATUS_AVCU_IO_ERROR )
                {
                    /*Incase of IRE(Index reterival error) the Destroy context will be called when playback stop is requested. Hence the avcu context handle should be valid*/
                    if(p_data->data.create_context_data.ctx != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
                    {
                        p_uc_parser->m_avcu_context = p_data->data.create_context_data.ctx;
                    }
                    /*IRE will be notified via UCSRV_NFY_TYPE_UNSOLICITED_ERROR and session will be destroyed by application*/
                    ms_status = MS_STATUS_OK;
                    p_data->status = AVCU_API_STATUS_OK;
                }
            }
            p_uc_parser->p_m_item->JobDone(
            MS_JOB_ID_OPEN_AVCU_CONTEXT,
            ms_status);
        break;
        case UCSRV_NFY_TYPE_FREE_CONTEXT_COMPLETED:
            /* Freeing a context should always be possible and also there is nothing to do if ti fails,
               so assert and don't raise error. */
            XDEBUG_ASSERT(p_data->status == AVCU_API_STATUS_OK);

            XDEBUG_TRACE1_2("Context %d free completed for UC Parser 0x%p",
                    p_data->data.create_context_data.ctx, p_uc_parser);
            p_uc_parser->p_m_item->JobUndone(MS_JOB_ID_OPEN_AVCU_CONTEXT);
            break;

        case UCSRV_NFY_TYPE_READ_REQUEST_COMPLETED:

            EVENT_EXTRA_DATA event_data;
            event_data.status = MS_STATUS_OK;

            if (p_data->status == AVCU_API_STATUS_OPERATION_HALTED)
            {
                XDEBUG_WARN2_0("Request Completed With Halted status");
            }
            else if((p_data->status != AVCU_API_STATUS_OK) && (p_data->status !=  AVCU_API_STATUS_EOF_REACHED))
            {
                event_data.status = UCSRV_ConvertAvcuError2MsError(p_data->status, p_data->type);
            }

            event_data.u.read_respone_data = &p_data->data.read_response_data;
            p_uc_parser->EventsFsm(E_UC_PARSER_EV_READ_DONE,&event_data);

            break;
        case  UCSRV_NFY_TYPE_SEEK_REQUEST_COMPLETED:
            if(p_data->status == AVCU_API_STATUS_EOF_REACHED)
            {
                XDEBUG_TRACE1_0("EOF reached in set Position ..");
                ITEM_EVENT item_event;
                item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
                item_event.u.edge_reached.is_end_of_file = XTRUE;
                p_uc_parser->p_m_item->RaiseEvent(&item_event);
            }
            else
            {
                XDEBUG_TRACE1_1("set position returned with status: %d",p_data->status);
            }
            p_uc_parser->m_set_position_in_progress = XFALSE;
            break;
        case UCSRV_NFY_TYPE_SET_SPEED_REQUEST_COMPLETED:
            XDEBUG_TRACE1_1("set speed returned with status: %d",p_data->status);
            p_uc_parser->m_set_speed_in_progress = XFALSE;
            break;
        case UCSRV_NFY_TYPE_UNSOLICITED_ERROR:
            XDEBUG_ERR2_0("received unsolicited error");

            /* the context we get from AVCU is the valid context. but if we didn't populate it yet in the uc_parser
             it means that we are still in the middle of the context creation - this is our indication*/
            if(p_uc_parser->m_avcu_context == AVCU_API_CONTEXT_HANDLE_ILLEGAL)
            {
                if(p_data->data.unsolicited_error_data.avcu_context != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
                {
                    ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status, p_data->type);
                    XDEBUG_WARN1_1("Unsolicited error received - %d raising event or fatal error to item ..",ms_status);
                    if(MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR == ms_status)
                    {
                        ITEM_EVENT item_event;
                        item_event.type = E_ITEM_EVENT_TYPE_ABR_INDEX_RETRIEVAL_ERROR;
                        item_event.u.error_status_buffer.ms_status = ms_status;
                        item_event.u.error_status_buffer.error_code = (uint32_t*)p_data->data.unsolicited_error_data.error_code;
                        p_uc_parser->p_m_item->RaiseEvent(&item_event);
                    }
                    else
                    {
                        /*Decryption and Copy protection errors need to be handled here in case of encrypted HLS TS content
                        where Decryption happens before Read stream info is completed. Hence the AVCU context will be invalid.*/
                        if((MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM == ms_status) ||
                           (MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE == ms_status)||
                           (MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR == ms_status)||
                           (MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR == ms_status))
                        {
                            p_uc_parser->m_need_to_cancel_avcu = XTRUE;
                            p_uc_parser->p_m_item->FatalError(ms_status);
                        }
                    }
                    UCSRV_CancelCurrentAvcuOperation(p_data->data.unsolicited_error_data.avcu_context);
                }
            }
            else
            {
                if(p_uc_parser->m_need_to_cancel_avcu)
                {
                    p_uc_parser->m_need_to_cancel_avcu = XFALSE;
                    UCSRV_CancelCurrentAvcuOperation(p_data->data.unsolicited_error_data.avcu_context);
                }
                else
                {
                    p_uc_parser->m_need_to_cancel_avcu = XTRUE;
                }

                ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status, p_data->type);
                if((MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR == ms_status) ||
                   (MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR == ms_status) ||
                   (MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM == ms_status) ||
                   (MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE == ms_status) ||
                   (MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED == ms_status))
                {
                    p_uc_parser->p_m_item->FatalError(ms_status);
                    XDEBUG_TRACE1_1("Unsolicited error received - %d raising fatal error to item ..",ms_status);
                }
                else
                {
                    ITEM_EVENT item_event;
                    switch(ms_status)
                    {
                        case MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR:
                            item_event.type = E_ITEM_EVENT_TYPE_ABR_DISK_ERROR;
                            break;
                        case MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR:
                            item_event.type = E_ITEM_EVENT_TYPE_ABR_INDEX_RETRIEVAL_ERROR;
                            break;
                        default:
                            item_event.type = E_ITEM_EVENT_TYPE_ABR_NETWORK_ERROR;
                            break;
                    }
                    item_event.u.error_status_buffer.ms_status = ms_status;
                    item_event.u.error_status_buffer.error_code = (uint32_t*)p_data->data.unsolicited_error_data.error_code;
                    p_uc_parser->p_m_item->RaiseEvent(&item_event);
                    XDEBUG_ERR1_0("Unsolicited error received - Error raising event to item ..");
                }
            }
            break;
        case UCSRV_NFY_TYPE_SET_STREAMING_REQUEST_COMPLETED:
            if(p_data->status == MS_STATUS_OK)
            {
                XDEBUG_TRACE1_0("stall call retured status ok..");
            }
            else
            {
                XDEBUG_TRACE1_0("stall call returned error...");
            }
            break;
        case UCSRV_NFY_TYPE_GET_DURATION_REQUEST_COMPLETED:
            XDEBUG_TRACE1_1("duration retrieved from AVCU is: %d",p_data->data.get_duration_data.duration);
            p_uc_parser->p_m_item->NotifyDuration(p_data->data.get_duration_data.duration);
        break;
        case UCSRV_NFY_TYPE_GET_POSITION_REQUEST_COMPLETED:
            XDEBUG_TRACE2_1("UC_PARSER:position retrieved from AVCU is: %d",p_data->data.get_position_data.position);
            XI64SetLong(&pos,0,(XULONG)p_data->data.get_position_data.position);
            if (ITEM::UserContentGetPositionFromABRC == XFALSE){
                p_uc_parser->p_m_item->GetPositionDoneCallback(p_uc_parser->p_m_item,pos,MS_STATUS_OK);
            }else{
                if(p_uc_parser->m_position_callback)
                {
                    FILTER_GET_POSITION_DATA data;
                    data.type = E_FILTER_GET_POSITION_DATA_TYPE_TIME;
                    data.u.time = pos;
                    if(p_data->status == AVCU_API_STATUS_INVALID_POSITION)
                    {
                        p_uc_parser->m_position_callback(p_uc_parser->m_user_data,XFALSE,data,MS_STATUS_ERROR);
                    }
                    else
                    {
                        p_uc_parser->m_position_callback(p_uc_parser->m_user_data,XTRUE,data,MS_STATUS_OK);
                    }
                }
            }
        break;
        case UCSRV_NFY_TYPE_STATISTICS_UPDATE:
            {
                XDEBUG_TRACE2_0("statistics update received from AVCU");
                ITEM_EVENT item_event;
                item_event.type = E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC;
                item_event.u.abr_diagnostic.buffer_level_in_bytes              = p_data->data.stats_updata_data.bufferLevelBytes;
                item_event.u.abr_diagnostic.buffer_duration_in_milli           = p_data->data.stats_updata_data.bufferDuration;
                item_event.u.abr_diagnostic.observed_bitrate                   = p_data->data.stats_updata_data.observedBitrate;
                item_event.u.abr_diagnostic.downloaded_chunk_no                = p_data->data.stats_updata_data.downloadedChunkNo;
                item_event.u.abr_diagnostic.decoded_chunk_no                   = p_data->data.stats_updata_data.decoderChunkNo;
                item_event.u.abr_diagnostic.downloaded_chunk_size              = p_data->data.stats_updata_data.downloadedChunkSize;
                item_event.u.abr_diagnostic.decoded_chunk_size                 = p_data->data.stats_updata_data.decoderChunkSize;
                item_event.u.abr_diagnostic.downloaded_chunk_bitrate           = p_data->data.stats_updata_data.downloadedChunkBitrate;
                item_event.u.abr_diagnostic.decoded_chunk_bitrate              = p_data->data.stats_updata_data.decoderChunkBitrate;
                item_event.u.abr_diagnostic.buffer_fullness_percentage         = p_data->data.stats_updata_data.bufferFullnessPercentage;
                item_event.u.abr_diagnostic.downloaded_chunk_observed_bitrate  = p_data->data.stats_updata_data.downloadedChunkObservedBitrate;
                item_event.u.abr_diagnostic.decoder_chunk_observed_bitrate     = p_data->data.stats_updata_data.decoderChunkObservedBitrate;
                item_event.u.abr_diagnostic.initial_buffering_amounts_ms       = p_data->data.stats_updata_data.initialBufferingAmountMs;
                item_event.u.abr_diagnostic.acquired_byte_count                = p_data->data.stats_updata_data.acquiredByteCount;
                item_event.u.abr_diagnostic.num_sub_channels                   = p_data->data.stats_updata_data.nSubChannels;
                item_event.u.abr_diagnostic.abr_asset_type                     = p_uc_parser->ConvertAVCUAssetTypeToMS(p_data->data.stats_updata_data.assetType);
                item_event.u.abr_diagnostic.playlist_elapsed_time              = p_data->data.stats_updata_data.playlistElapsedTime;
                item_event.u.abr_diagnostic.playlist_publish_time              = p_data->data.stats_updata_data.playlistPublishTime;

                for( int  streamType = 0 ; streamType < MAX_ABR_STREAM_TYPE ; streamType++){
                    item_event.u.abr_diagnostic.download_elapsed_time[streamType] = p_data->data.stats_updata_data.downloadElapsedTime[streamType];
                    item_event.u.abr_diagnostic.segment_ranges[streamType].start = p_data->data.stats_updata_data.segmentRanges[streamType].start;
                    item_event.u.abr_diagnostic.segment_ranges[streamType].end = p_data->data.stats_updata_data.segmentRanges[streamType].end;
                    item_event.u.abr_diagnostic.segment_ranges[streamType].valid = (XBOOL)p_data->data.stats_updata_data.segmentRanges[streamType].valid;
                }

                for (uint32_t i = 0u; i < p_data->data.stats_updata_data.nSubChannels; i++)
                {
                    item_event.u.abr_diagnostic.p_sub_chunnel_list[i] = p_data->data.stats_updata_data.subChannels_bitrate[i];

                    item_event.u.abr_diagnostic.subchannel_names[i] = p_data->data.stats_updata_data.subChannels_name[i];
                }

                p_uc_parser->p_m_item->RaiseEvent(&item_event);
            }
        break;
        case UCSRV_NFY_TYPE_ASSET_INFO_UPDATE:
            {
                XDEBUG_TRACE1_0("asset info update received from AVCU");
                /* First, store the CONTENT_DURATION variable. */
                ITEM_VARIABLE item_var;

                item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_CONTENT_DURATION;
                item_var.u.uc_content_duration.duration = p_data->data.asset_info_update_data.assetDurationMs;
                p_uc_parser->p_m_item->SetVariable(&item_var);

                /* Now raise the ABR_ABRI event. */
                ITEM_EVENT item_event;

                item_event.type = E_ITEM_EVENT_TYPE_ABR_ASSET_INFO;

                switch (p_data->data.asset_info_update_data.assetType)
                {
                    case AVCU_API_ABR_ASSET_TYPE_LIVE:
                        item_event.u.abr_asset_info.asset_type = MS_ABR_ASSET_TYPE_LIVE;
                    break;
                    case AVCU_API_ABR_ASSET_TYPE_VOD:
                        item_event.u.abr_asset_info.asset_type = MS_ABR_ASSET_TYPE_VOD;
                    break;
                    case AVCU_API_ABR_ASSET_TYPE_GROWING_VOD:
                        item_event.u.abr_asset_info.asset_type = MS_ABR_ASSET_TYPE_GROWING_VOD;
                    break;
                    default:
                    {
                        XDEBUG_WARN1_1("invalid assetType: %d", p_data->data.asset_info_update_data.assetType);
                        item_event.u.abr_asset_info.asset_type = MS_ABR_ASSET_TYPE_LIVE;
                    }
                }
                item_event.u.abr_asset_info.asset_duration_ms = p_data->data.asset_info_update_data.assetDurationMs;
                item_event.u.abr_asset_info.is_tm_available = p_data->data.asset_info_update_data.trickModeAvailable;
                p_uc_parser->p_m_item->RaiseEvent(&item_event);
            }
        break;
        case UCSRV_NFY_TYPE_NEW_PERIOD_STREAM_SELECTION:
            XDEBUG_TRACE1_0("stream id info after pmt update received from AVCU");
            {
                MS_USER_CONTENT_COMPONENTS uc_components={0};
                AVCU_API_STREAM_INFO*  p_avcu_stream_info = &p_data->data.new_period_stream_selection.avcu_streams_info;
                uint32_t i=0;
                MS_MIL_DBG_0("multiperiod_dbg: stream_info received from AVCU for new selection");

                p_uc_parser->ConvertMsUserContentComponentsFromAvcuStreams(&p_data->data.new_period_stream_selection.avcu_streams_info, &uc_components);
                ITEM_EVENT item_event;
                item_event.type = E_ITEM_EVENT_TYPE_ABR_NEW_STREAM_COMPONENT_REQUEST;
                item_event.u.ucstream_info.uc_components = uc_components;
                p_uc_parser->p_m_item->RaiseEvent(&item_event);
            }
        break;
        case UCSRV_NFY_TYPE_NEW_PERIOD_STREAM_UPDATE:
            XDEBUG_TRACE1_0("multiperiod_dbg: new period stream_info received after data consumption completed in AVCU");
            {
                p_uc_parser->StoreNewPeriodStreams(&p_data->data.new_period_stream_update.avcu_streams_info,&p_data->data.new_period_stream_update.selected_streams);
            }
        break;
        case UCSRV_NFY_TYPE_INVALID:
        case UCSRV_NFY_TYPE_LAST:
            MS_ASSERT_ZERO("unexpected notification type");
        break;
    }
}

MS_STATUS UC_PARSER_FILTER::StoreStreamProfile(UCSRV_STREAM_PROFILE_LIST *video_profile)
{
    uint32_t idx = 0;
    uint32_t loop = 0;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("StoreStreamProfile");

    if (NULL == video_profile)
    {
        ms_status = MS_STATUS_ERROR;
    } else {
        for (idx = 0; idx < video_profile->num_of_enteries; idx++) {

            if(m_video_profile_list.num_of_enteries < MAX_STREAM_PROFILE_ENTRIES)
            {
                if(m_video_profile_list.num_of_enteries == 0)
                {
                    memcpy(&(m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries]), &(video_profile->profile_with_position[idx]), sizeof(STREAM_PROFILE_WITH_POSITION) );
                    XDEBUG_TRACE1_3("VIDEO PROFILE ENTRY: FIRST ENTRY. seg start time = %llu, start_time = %u, end time = %u ", m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].seg_start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].end_time);

                    m_video_profile_list.num_of_enteries++;

                    XDEBUG_TRACE1_1("m_video_profile_list.num_of_enteries = %u", m_video_profile_list.num_of_enteries);
                }
                else
                {
                    /* Compare and store the video profile info if required. */
                    if( ( (m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].seg_start_time) != video_profile->profile_with_position[idx].seg_start_time) && ( (m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].video_profile.horizontal_res != video_profile->profile_with_position[idx].video_profile.horizontal_res) || (m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].video_profile.vertical_res != video_profile->profile_with_position[idx].video_profile.vertical_res) || (m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].video_profile.bitrate != video_profile->profile_with_position[idx].video_profile.bitrate) ) )
                    {
                        /* New entry to be added in m_video_profile_list. copy now. */
                        memcpy(&(m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries]), &(video_profile->profile_with_position[idx]), sizeof(STREAM_PROFILE_WITH_POSITION) );
                        XDEBUG_TRACE1_3("VIDEO PROFILE ENTRY:NEW ENTRY. SEG start time = %llu, start_time = %u, end time = %u ", m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].seg_start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].end_time);

                        if(m_current_strategy != E_UC_PLAY_STRATEGY_I_FRAME)
                        {
                            /* Set the end time of previous entry equals to start time of new entry. This is to avoid PTS gap in case of Normal play*/
                            m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].end_time = m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].start_time;
                            XDEBUG_TRACE2_1("After adding new Entry, Corrected end_time of previous ENTRY = %u", m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].end_time);
                        }

                        m_video_profile_list.num_of_enteries++;
                        XDEBUG_TRACE2_1("After adding new Entry,. stream_profile_list.num_of_enteries = %u", m_video_profile_list.num_of_enteries);
                    }
                    else
                    {
                        /* Update start/end time of the current entry based on PLAY/REWIND/FORWARD */

                        if( (m_current_strategy == E_UC_PLAY_STRATEGY_I_FRAME) && (m_tm_info.m_Iframe_speed < 0) )
                        {
                            /* REWIND Case. */
                            XDEBUG_TRACE1_3("REWIND : maintain end time and update Seg start time: start_time = %u, end time = %u, seg start time = %llu", video_profile->profile_with_position[idx].start_time, video_profile->profile_with_position[idx].end_time,  video_profile->profile_with_position[idx].seg_start_time);

                            m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].seg_start_time = video_profile->profile_with_position[idx].seg_start_time;
                            /* update start time apropriately*/
                            m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].start_time = video_profile->profile_with_position[idx].start_time;

                        }
                        else
                        {
                            /* Normal Play Or TRICK forward Case. */
                            if(video_profile->profile_with_position[idx].end_time > m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].end_time)
                            {
                                XDEBUG_TRACE1_2("Normal Play/Forward Trick:just updating end time = %u, seg start time = %llu", video_profile->profile_with_position[idx].end_time,  video_profile->profile_with_position[idx].seg_start_time);

                                m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries - 1].end_time = video_profile->profile_with_position[idx].end_time;
                            }
                            else
                            {
                                XDEBUG_TRACE1_0("end time is less. Not updating.");
                            }
                        }

                        XDEBUG_TRACE1_3("VIDEO PROFILE ENTRY:UPDATE EXISTING ENTRY. SEG start time = %llu, start_time = %u, end time = %u", m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries-1].seg_start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries-1].start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries-1].end_time);
                        XDEBUG_TRACE2_1("After updating existing entry, m_video_profile_list.num_of_enteries = %u", m_video_profile_list.num_of_enteries);
                    }
                }
            }
            else
            {
                /* If we are hitting this condition then we need dynamic storage/increament the storage. */
                XDEBUG_ERR1_0("m_video_profile_list is full, we should not come here...!! \n");

                // all the slots are full, free all the slots.
                memset(&m_video_profile_list, 0, sizeof(m_video_profile_list));

                // store entries at first slot.
                memcpy(&(m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries]), &(video_profile->profile_with_position[idx]), sizeof(STREAM_PROFILE_WITH_POSITION) );
                XDEBUG_TRACE1_3("VIDEO PROFILE ENTRY: FULL LIST IS CLEARED AND STARTING NEW: SEG start time = %llu, start_time = %u, end time = %u", m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].seg_start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].start_time, m_video_profile_list.profile_with_position[m_video_profile_list.num_of_enteries].end_time);

                m_video_profile_list.num_of_enteries++;

                XDEBUG_TRACE1_1("New entries added after clearing full list: m_video_profile_list.num_of_enteries = %u", m_video_profile_list.num_of_enteries);
            }
        }
    }

    XDEBUG_TRACE2_1("status %d", ms_status);
    return (ms_status);
}

void UC_PARSER_FILTER::ClearStreamProfileInfoCache(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ClearStreamProfileInfoCache");

    memset(&m_video_profile_list, 0, sizeof(m_video_profile_list));

    XDEBUG_TRACE1_0("Cleared DASH video stream profile cache");
}

void UC_PARSER_FILTER::UpdateIfVideoProfileChanged(uint16_t indx, XBOOL *is_profile_changed, STREAM_PROFILE* video_profile)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateIfVideoProfileChanged");

    if(  (m_current_video_profile.horizontal_res != m_video_profile_list.profile_with_position[indx].video_profile.horizontal_res) || (m_current_video_profile.vertical_res != m_video_profile_list.profile_with_position[indx].video_profile.vertical_res) || (m_current_video_profile.bitrate != m_video_profile_list.profile_with_position[indx].video_profile.bitrate) )
    {
        /* There is a change in video profile for this last_displayed pts, update  m_current_video_profile.*/
        memcpy(&m_current_video_profile, &m_video_profile_list.profile_with_position[indx].video_profile, sizeof(m_current_video_profile) );

        memcpy(video_profile, &m_video_profile_list.profile_with_position[indx].video_profile, sizeof(STREAM_PROFILE) );
       *is_profile_changed = XTRUE;
        XDEBUG_TRACE1_0("***** VIDEO PROFILE CHANGED ******");
    }
}

void UC_PARSER_FILTER::CheckVideoProfileChange(XI64 last_displayed_pts_as_xi64, XBOOL *is_profile_changed, STREAM_PROFILE* video_profile)
{
    uint16_t index = 0;
    xint64_t pts = 0;
    xint64_t time_pos = 0;

    XDEBUG_DEFINE_FUNC_INFO("CheckVideoProfileChange");

    XDEBUG_TRACE2_3("CheckVideoProfileChange: m_current_video_profile.w x h = %u x %u, BR = %llu", m_current_video_profile.horizontal_res, m_current_video_profile.vertical_res, m_current_video_profile.bitrate);

    MSUTILS::XI64_to_xint64_t(&last_displayed_pts_as_xi64, &pts);

    time_pos = (xint64_t) (pts/(xint64_t)90);

    XDEBUG_TRACE2_4("CheckVideoProfileChange:last_displayed_pts = %llu, time_pos = %llu,  m_current_strategy = %d, m_tm_info.m_Iframe_speed = %ld", pts, time_pos, m_current_strategy, m_tm_info.m_Iframe_speed);

    if( (NULL != is_profile_changed) && (NULL != video_profile) )
    {
        XLONG  pts_high = 0;
        XULONG pts_low = 0;

        *is_profile_changed = XFALSE;

        XI64GetLong(&last_displayed_pts_as_xi64, &pts_high, &pts_low);

        if((pts_high & 0x80000000) != 0x80000000)
        {
            if( m_current_strategy == E_UC_PLAY_STRATEGY_I_FRAME)
            {
                XDEBUG_TRACE1_0("VIDEO PROFILE CHECK DURING IFRAME  PLAY");
                for(index = 0; index < m_video_profile_list.num_of_enteries; index++)
                {
                    if( (time_pos >= m_video_profile_list.profile_with_position[index].start_time) && ( time_pos <= m_video_profile_list.profile_with_position[index].end_time) )
                    {
                        UpdateIfVideoProfileChanged(index, is_profile_changed, video_profile);

                        /* last displayed pts is within in this range of pts. No need to check further in the list */
                        break;
                    }
                    else
                    {
                        /* This entry in m_video_profile_list is invalid with respect to
                        last displayed PTS. Remove it from the list */
                        XDEBUG_TRACE1_1("TRICK: video pofile list entry %d can be removed", index);
                    }
                }
            }
            else
            {
                XDEBUG_TRACE2_0("VIDEO PROFILE CHECK DURING NORMAL PLAY");

                if( time_pos > m_video_profile_list.profile_with_position[0].start_time)
                {
                    for(index = 0; index < m_video_profile_list.num_of_enteries; index++)
                    {
                        if( (time_pos >= m_video_profile_list.profile_with_position[index].start_time) && ( time_pos < m_video_profile_list.profile_with_position[index].end_time) )
                        {
                            UpdateIfVideoProfileChanged(index, is_profile_changed, video_profile);

                            /* last displayed pts is within in this range of pts. No need to check further in the list */
                            break;
                        }
                        else
                        {
                          /* This entry in m_video_profile_list is invalid with respect to
                          last displayed PTS. Remove it from the list */
                          XDEBUG_TRACE2_1("video pofile list entry %d can be removed", index);
                        }
                    }
                }
                else
                {
                    XDEBUG_TRACE2_0("time position is less than the start time of first entry in the list. It shouldn't happen!");
                }
            }
            /* If index > 0, there are entries in m_video_profile_list which are not relevant with respect to
            last displayed PTS. Remove it from the list */
            if(index > 0)
            {
                m_video_profile_list.num_of_enteries = m_video_profile_list.num_of_enteries - index;

                memmove(&m_video_profile_list.profile_with_position[0], &m_video_profile_list.profile_with_position[index], (m_video_profile_list.num_of_enteries * sizeof(STREAM_PROFILE_WITH_POSITION)) );
                XDEBUG_TRACE2_1("Removed invalid entries from m_video_profile_list. Now m_video_profile_list.num_of_enteries = %u", m_video_profile_list.num_of_enteries);
                for(index = 0; index < m_video_profile_list.num_of_enteries; index++)
                {
                    XDEBUG_TRACE1_2("%d: SEG START  = %llu", index, m_video_profile_list.profile_with_position[index].seg_start_time);
                    XDEBUG_TRACE1_2("%d: START POS = %u", index, m_video_profile_list.profile_with_position[index].start_time);
                    XDEBUG_TRACE1_2("%d: END POS = %u", index, m_video_profile_list.profile_with_position[index].end_time);
                    XDEBUG_TRACE1_2("%d: w = %llu", index, m_video_profile_list.profile_with_position[index].video_profile.horizontal_res);
                    XDEBUG_TRACE1_2("%d: h = %llu", index, m_video_profile_list.profile_with_position[index].video_profile.vertical_res);
                    XDEBUG_TRACE1_2("%d: BR = %llu", index, m_video_profile_list.profile_with_position[index].video_profile.bitrate);
                }
            }
        }
        else
        {
            XDEBUG_TRACE1_0("Invalid last displayed pts. Returning from function");
        }
    }
}

void UC_PARSER_FILTER::StoreSegmentPeriodInfo(UCSRV_SINGLE_STREAM_RESPONSE   *p_response,UC_SERVER_STREAM stream_type)
{
    char *stream_data[UC_STREAM_MAX]={"Video","Audio","Subtitle"};
    XDEBUG_DEFINE_FUNC_INFO("StoreSegmentPeriodInfo");
    UCSRV_DASH_PERIOD_INFO *periodInfo = &p_response->dash_period_info;

    p_response->is_cop = XFALSE;
    p_response->is_eop_download_triggered = XFALSE;

    /*To store subtitle related period information, If subtitle language change triggered
    * when pumping_FSM halted state,all period_information will be
    * cleared during language change(m_is_eop_download_triggered == XTRUE) request.
    * So we have to do fresh period comparision when we are in this state.
    */
    if(UC_STREAM_SUBTITLES == stream_type && XTRUE == m_is_eop_download_triggered)
    {
        // Store current period data for subtitle stream
        if(m_periodLength[stream_type] == 0)
        {
            m_periodLength[stream_type] = periodInfo->period_Length;
            memset(m_periodID[stream_type],0,DASH_PERIOD_ID_SIZE);
            memcpy(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length);
        }
    #ifdef DASH_PERIOD_ID_PRINT
        /*
            * period id is non-null terminated string so to print it, printf("%. *s", length, string) is used but
            * xdebug does not support this and number of aurguments passed are more than expected error is seen.
            * use printf instead of MS_MIL_DBG_7 or it will work fine when logs redirect to file through fprintf macro.
            * Same applicable to remaining instances of MS_MIL_DBG_7 in this function.
        */
        MS_MIL_DBG_4("multiperiod_dbg: ap_len=%u ap_id=%.*s vp_len=%u vp_id=%.*s",
                        m_periodLength[UC_STREAM_AUDIO] , m_periodLength[UC_STREAM_AUDIO] , m_periodID[UC_STREAM_AUDIO],
                        m_periodLength[UC_STREAM_VIDEO] , m_periodLength[UC_STREAM_VIDEO] , m_periodID[UC_STREAM_VIDEO]);

        MS_MIL_DBG_7("multiperiod_dbg: [%s] np_len=%u cp_len=%u lp_len=%u np_id=%.*s cp_id=%.*s lp_id=%.*s"
                        ,stream_data[stream_type], periodInfo->period_Length, m_periodLength[stream_type], m_lastperiod_length
                        ,periodInfo->period_Length, periodInfo->period_ID
                        ,m_periodLength[stream_type] , m_periodID[stream_type]
                        ,m_lastperiod_length, m_lastperiodID );
    #endif
        /*
            Subtitle data period moved to next one after language change and same as Video/Audio data period.
            so reset m_is_eop_download_triggered to move out of subtile flow to all stream flow and write data to subtitle decoder
        */
        if(((m_periodLength[UC_STREAM_AUDIO] == periodInfo->period_Length) || (0 == memcmp(m_periodID[UC_STREAM_AUDIO],periodInfo->period_ID,periodInfo->period_Length)))
            && ((m_periodLength[UC_STREAM_VIDEO] == periodInfo->period_Length) || (0 == memcmp(m_periodID[UC_STREAM_VIDEO],periodInfo->period_ID,periodInfo->period_Length))))
        {
            MS_MIL_DBG_1("multiperiod_dbg: Period id is same as A/V after redownload for component - %s",stream_data[stream_type]);

            XBOOL v_cop = p_m_item->IsPumpingStateSetToChangeInPeriodVideo();
            XBOOL a_cop = p_m_item->IsPumpingStateSetToChangeInPeriodAudio();
            MS_MIL_DBG_2("multiperiod_dbg: audio_cop = %d, video_cop= %d", a_cop, v_cop);

            if(v_cop == XTRUE && a_cop == XTRUE)
            {
                p_response->is_cop = XTRUE;
                MS_MIL_DBG_0("multiperiod_dbg: A/V BP pumping state is COP so mark subtitle as well for COP");
            }

            // Store current period data for subtitle stream
            m_periodLength[stream_type] = periodInfo->period_Length;
            memset(m_periodID[stream_type],0,DASH_PERIOD_ID_SIZE);
            memcpy(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length);
            /*New period arrived for subtitle after edge of period redownload.*/
            m_is_eop_download_triggered = XFALSE;
        }
        else if((m_periodLength[stream_type] != periodInfo->period_Length) || (0 != memcmp(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length)))
        {
            // This is the case when subtitle redownload moved to next period but period still not same as Audio/Video

            // Store current period data for subtitle stream
            m_periodLength[stream_type] = periodInfo->period_Length;
            memset(m_periodID[stream_type],0,DASH_PERIOD_ID_SIZE);
            memcpy(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length);

            MS_MIL_DBG_1("multiperiod_dbg: Period_ID Changed. PeriodId is getting changed after redownload. - %s",stream_data[stream_type]);

            /*New period arrived for subtitle after edge of period redownload.*/
            m_is_eop_download_triggered = XFALSE;
        }
        else
        {
            MS_MIL_DBG_0("multiperiod_dbg: Subtitle redownload is from past period but A/V moved to latest period");
            //Need to discard subtitle data as subtilte period is not same as Audio/Video period
            p_response->is_eop_download_triggered = XTRUE;
        }
    }
    /*
        Storing period information for the first time response came to uc_parser for every stream_types (video,audio and subtitle)
        or after language change for audio or subtitle.
    */
    else if(m_periodLength[stream_type] == 0 && periodInfo->period_Length != 0 )
    {
        // subtitle language change
        if((m_lastperiod_length != 0) && ((periodInfo->period_Length != m_lastperiod_length) || (0 != memcmp(m_lastperiodID,periodInfo->period_ID,m_lastperiod_length))))
        {
            MS_MIL_DBG_1("multiperiod_dbg: %s component Period_ID is not same as other components",stream_data[stream_type]);

#ifdef DASH_PERIOD_ID_PRINT
            MS_MIL_DBG_7("multiperiod_dbg: [%s] np_len=%u cp_len=%u lp_len=%u np_id=%.*s cp_id=%.*s lp_id=%.*s"
            ,stream_data[stream_type], periodInfo->period_Length, m_periodLength[stream_type], m_lastperiod_length
            ,periodInfo->period_Length, periodInfo->period_ID
            ,m_periodLength[stream_type], m_periodID[stream_type]
            ,m_lastperiod_length, m_lastperiodID );
#endif
            p_response->is_cop = XTRUE;
        }
        else if(m_lastperiod_length != 0 && stream_type == UC_STREAM_SUBTITLES)
        {
            /*
                This is added to update cop status. When Dash multiperiod P1 not have subtitle and P2 have subtitle usecase.
                Audio will be first delivered in second period. So first if will be failed.
                Any way for subtitle sync purpose we have to Halt subtitle pumping.So added this new case.
            */
            if(p_m_item->is_stream_updated == XTRUE)
            {
                MS_MIL_DBG_1("multiperiod_dbg: Period_ID Changed. PeriodId coming first time for this component - %s",stream_data[stream_type]);
#ifdef DASH_PERIOD_ID_PRINT
                MS_MIL_DBG_7("multiperiod_dbg: Period_ID Changed But this is first time coming [%s] np_len=%u cp_len=%u lp_len=%u np_id=%.*s cp_id=%.*s lp_id=%.*s"
                ,stream_data[stream_type], periodInfo->period_Length, m_periodLength[stream_type], m_lastperiod_length
                ,periodInfo->period_Length, periodInfo->period_ID
                ,m_periodLength[stream_type], m_periodID[stream_type]
                ,m_lastperiod_length, m_lastperiodID );
#endif
                p_response->is_cop=XTRUE;
            }else{
                MS_MIL_DBG_1("multiperiod_dbg: [%s] Period_ID is not changed",stream_data[stream_type]);
            }
        }
        else
        {   //Audio language change or first time response
            MS_MIL_DBG_1("multiperiod_dbg: Period_ID Not Changed. PeriodId received first time for this component - %s",stream_data[stream_type]);

#ifdef DASH_PERIOD_ID_PRINT
            MS_MIL_DBG_7("multiperiod_dbg: [%s] np_len=%u cp_len=%u lp_len=%u np_id=%.*s cp_id=%.*s lp_id=%.*s"
            ,stream_data[stream_type], periodInfo->period_Length, m_periodLength[stream_type], m_lastperiod_length
            ,periodInfo->period_Length, periodInfo->period_ID
            ,m_periodLength[stream_type], m_periodID[stream_type]
            ,m_lastperiod_length, m_lastperiodID );
#endif
        }

        // Store current period data for respective stream type
        m_periodLength[stream_type] = periodInfo->period_Length;
        memset(m_periodID[stream_type],0,DASH_PERIOD_ID_SIZE);
        memcpy(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length);

        // Overwrite m_lastperiodID data with recently received period data for any stream type
        m_lastperiod_length = periodInfo->period_Length;
        memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
        memcpy(m_lastperiodID,periodInfo->period_ID,periodInfo->period_Length);
    }
    /* Store period information when period changed for every stream_types(regular flow) [video,audio and subtitle] */
    else if((m_periodLength[stream_type] != periodInfo->period_Length) || (0 != memcmp(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length)))
    {
        p_response->is_cop = XTRUE;

        MS_MIL_DBG_1("multiperiod_dbg: Period_ID Changed for component - %s",stream_data[stream_type]);

#ifdef DASH_PERIOD_ID_PRINT
        MS_MIL_DBG_7("multiperiod_dbg: [%s] np_len=%u cp_len=%u lp_len=%u np_id=%.*s cp_id=%.*s lp_id=%.*s"
            ,stream_data[stream_type], periodInfo->period_Length, m_periodLength[stream_type], m_lastperiod_length
            ,periodInfo->period_Length, periodInfo->period_ID
            ,m_periodLength[stream_type], m_periodID[stream_type]
            ,m_lastperiod_length, m_lastperiodID );
#endif

        // Store current period data for respective stream type
        m_periodLength[stream_type] = periodInfo->period_Length;
        memset(m_periodID[stream_type],0,DASH_PERIOD_ID_SIZE);
        memcpy(m_periodID[stream_type],periodInfo->period_ID,periodInfo->period_Length);

        // Overwrite m_lastperiodID data with recently received period data for any stream type
        m_lastperiod_length = periodInfo->period_Length;
        memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
        memcpy(m_lastperiodID,m_periodID[stream_type],periodInfo->period_Length);
    }
}

void UC_PARSER_FILTER::ClearSegmentPeriodInfo(UC_SERVER_STREAM uc_clearstream)
{
    XDEBUG_DEFINE_FUNC_INFO("ClearSegmentPeriodInfo");

    if(uc_clearstream == UC_STREAM_MAX)
    {
        m_lastperiod_length = 0;
        m_periodLength[UC_STREAM_VIDEO]=0;
        m_periodLength[UC_STREAM_AUDIO]=0;
        m_periodLength[UC_STREAM_SUBTITLES]=0;

        memset(m_lastperiodID,0,DASH_PERIOD_ID_SIZE);
        memset(m_periodID[UC_STREAM_VIDEO],0,DASH_PERIOD_ID_SIZE);
        memset(m_periodID[UC_STREAM_AUDIO],0,DASH_PERIOD_ID_SIZE);
        memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);
        m_is_eop_download_triggered = XFALSE;
    }
    else if(uc_clearstream == UC_STREAM_SUBTITLES)
    {
        m_periodLength[UC_STREAM_SUBTITLES] = 0;
        memset(m_periodID[UC_STREAM_SUBTITLES],0,DASH_PERIOD_ID_SIZE);
        m_is_eop_download_triggered = XTRUE;
    }
    XDEBUG_TRACE1_1("multiperiod_dbg: Cleared DASH segment period info. Request received for = %d",uc_clearstream);
}

MS_STATUS UC_PARSER_FILTER::StoreSegmentTimeline(UCSRV_DASH_SEG_TIMELINE *segment_time_line)
{
    uint32_t idx = 0;
    uint32_t entriesloop = 0,segloop = 0;
    XBOOL match_not_found = XFALSE;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("StoreSegmentTimeline");

    if (NULL == segment_time_line)
    {
        ms_status = MS_STATUS_ERROR;
    }
    else
    {
        for(segloop=0;segloop<segment_time_line->num_of_enteries;segloop++)
        {
            XDEBUG_TRACE2_4("SegmentReceived entries:%u index:%u pts:%llu seg_time:%llu ",
            segment_time_line->num_of_enteries,segloop,
            segment_time_line->dash_seg_timeline[segloop].segment_pts,
            segment_time_line->dash_seg_timeline[segloop].segment_starttime);
        }

        for (; idx < MAX_DASH_SEG_TIMELINE_ENTRIES_LIST; idx++)
        {
            // check for free slot
            if (seg_time_line_enteries_list[idx].num_of_enteries == 0U)
            {
                //Earlier "segment_starttime" is compared only with the zeroth entry of "dash_seg_timeline" from
                //"seg_time_line_enteries_list" & "segment_time_line". The comparision should be done with the
                //entire list among both lists("seg_time_line_enteries_list" & "segment_time_line"). After that only
                //we need to come with the conclusion that we need to skip or store the new income PTS & corresponding start_time.
                for(entriesloop = 0; entriesloop<=seg_time_line_enteries_list[idx].num_of_enteries;++entriesloop)
                {
#ifdef DEBUG_DASH_SEG_TIMELINE
                    XDEBUG_TRACE2_4("Storing slot_number %d loop:%d pts %llu seg_time %llu", idx,loop,
                        seg_time_line_enteries_list[idx].dash_seg_timeline[entriesloop].segment_pts,
                        seg_time_line_enteries_list[idx].dash_seg_timeline[entriesloop].segment_starttime);
#endif
                    for(segloop = 0; segloop<segment_time_line->num_of_enteries;++segloop)
                    {
                        // if new_seg_time_line_entry same as previous seg_time_line_entry, no need to store again in the slot.
                        // Because its lead duplicate slot entries, when subtitle pumping_fsm is in halted state.
                        if ((idx==0) || (seg_time_line_enteries_list[idx-1].dash_seg_timeline[entriesloop].segment_starttime != segment_time_line->dash_seg_timeline[segloop].segment_starttime) )
                        {
                            seg_time_line_enteries_list[idx] = *segment_time_line;
                            match_not_found = XTRUE;
                            break;
                        }
                    }
                    if(XTRUE == match_not_found)
                    {
                        break;
                    }
                }
                break;
            }
        }

        if (idx == MAX_DASH_SEG_TIMELINE_ENTRIES_LIST) {
           /* If we are facing any issue due to reset of complete list, then we should fallback to last displayed PTS?*/
            XDEBUG_ERR1_0("segment timeline list is full, we should not come here...!! \n");
            // all the slots are full, free all the slots.
            memset(&seg_time_line_enteries_list[0], 0, sizeof(seg_time_line_enteries_list));
            // store entries at first slot.
            seg_time_line_enteries_list[0] = *segment_time_line;
        }
    }

    XDEBUG_TRACE1_1("status %d", ms_status);
    return (ms_status);
}

void UC_PARSER_FILTER::DiscardSegmentTimeline(XI64 segment_pts_to_discard)
{
    uint16_t idx = 0;
    uint16_t last_entry = 0;
    xint64_t pts;

    XDEBUG_DEFINE_FUNC_INFO("DiscardSegmentTimeline");
    MSUTILS::XI64_to_xint64_t(&segment_pts_to_discard,&pts);

#ifdef DEBUG_DASH_SEG_TIMELINE
    for (; idx < MAX_DASH_SEG_TIMELINE_ENTRIES_LIST; idx++)
    {
        if(seg_time_line_enteries_list[idx].num_of_enteries != 0)
        {
            XDEBUG_TRACE2_8("AvailableEntries pts_to_discard:%llu pos:%llu slot:%u total_entries:%u pts:%llu pts_end:%llu stime:%llu stime_end:%llu",
            pts,pts/90LL,idx,seg_time_line_enteries_list[idx].num_of_enteries,
            seg_time_line_enteries_list[idx].dash_seg_timeline[0].segment_pts,
            seg_time_line_enteries_list[idx].dash_seg_timeline[seg_time_line_enteries_list[idx].num_of_enteries -1].segment_pts,
            seg_time_line_enteries_list[idx].dash_seg_timeline[0].segment_starttime,
            seg_time_line_enteries_list[idx].dash_seg_timeline[seg_time_line_enteries_list[idx].num_of_enteries -1].segment_starttime);
        }
    }
#endif

    for (idx = 0; idx < MAX_DASH_SEG_TIMELINE_ENTRIES_LIST; idx++)
    {
        // free all the slots for which "PTS" is less than requested discard_PTS.
        if (seg_time_line_enteries_list[idx].num_of_enteries != 0) {
            last_entry = (seg_time_line_enteries_list[idx].num_of_enteries - 1);
            if (seg_time_line_enteries_list[idx].dash_seg_timeline[last_entry].segment_pts <= pts)
            {
                XDEBUG_TRACE1_8("DiscardingSlot:%u req_pts:%llu pos:%llu slot_entries:%u slot_start_pts:%llu pts_end:%llu starttim:%llu starttim_end:%llu",
                idx,pts,pts/90LL,seg_time_line_enteries_list[idx].num_of_enteries,
                seg_time_line_enteries_list[idx].dash_seg_timeline[0].segment_pts,
                seg_time_line_enteries_list[idx].dash_seg_timeline[last_entry].segment_pts,
                seg_time_line_enteries_list[idx].dash_seg_timeline[0].segment_starttime,
                seg_time_line_enteries_list[idx].dash_seg_timeline[last_entry].segment_starttime);
                memset(&seg_time_line_enteries_list[idx], 0, sizeof(UCSRV_DASH_SEG_TIMELINE));
            }
        }
    }
}

MS_STATUS UC_PARSER_FILTER::GetSegmentTimeline(MS_DASH_SEGMENT_TIMELINE *segment_time_line)
{
    MS_STATUS ms_status = MS_STATUS_ERROR;
    uint16_t idx = 0;
    XBOOL match_found = XFALSE;
    uint16_t match_idx = 0;
    uint16_t last_entry = 0;
    xint64_t pts;

    XDEBUG_DEFINE_FUNC_INFO("GetSegmentTimeline");
    MSUTILS::XI64_to_xint64_t(&segment_time_line->segment_pts,&pts);

    for (; idx < MAX_DASH_SEG_TIMELINE_ENTRIES_LIST; idx++) {
        // find the slot for the requested pts.
        if ((seg_time_line_enteries_list[idx].num_of_enteries != 0U) &&
            (pts >= seg_time_line_enteries_list[idx].dash_seg_timeline[0].segment_pts) &&
            (pts <= seg_time_line_enteries_list[idx].dash_seg_timeline[seg_time_line_enteries_list[idx].num_of_enteries -1].segment_pts)) {
            match_found = XTRUE;
            match_idx = idx;
            break;
        }
    }

    if (match_found) {
        // match_found, loop through all the entries of the found slot to return segment time line.
        for (idx = 0; idx < seg_time_line_enteries_list[match_idx].num_of_enteries; idx++) {
            if (seg_time_line_enteries_list[match_idx].dash_seg_timeline[idx].segment_pts == pts) {
                ms_status = MS_STATUS_OK;
                XI64SetLong(&segment_time_line->segment_pts,
                               (seg_time_line_enteries_list[match_idx].dash_seg_timeline[idx].segment_pts >> 32),
                               (seg_time_line_enteries_list[match_idx].dash_seg_timeline[idx].segment_pts & 0xFFFFFFFF));
                XI64SetLong(&segment_time_line->segment_starttime,
                               (seg_time_line_enteries_list[match_idx].dash_seg_timeline[idx].segment_starttime >> 32),
                               (seg_time_line_enteries_list[match_idx].dash_seg_timeline[idx].segment_starttime & 0xFFFFFFFF));

                segment_time_line->ms_status = ms_status;

                XDEBUG_TRACE2_4("Found pts.hi 0x%X pts.lo 0x%X seg_time.hi %lu seg_time.lo %lu ",
                                 MSUTILS::XI64Hi(&segment_time_line->segment_pts),
                                 MSUTILS::XI64Low(&segment_time_line->segment_pts),
                                 MSUTILS::XI64Hi(&segment_time_line->segment_starttime),
                                 MSUTILS::XI64Low(&segment_time_line->segment_starttime));
                break;
            }
        }
    }
    else {
        segment_time_line->ms_status = MS_STATUS_ERROR;
        XDEBUG_ERR1_2("NOT FOUND FOR pts.hi 0x%X pts.lo 0x%X ",
                         MSUTILS::XI64Hi(&segment_time_line->segment_pts),
                         MSUTILS::XI64Low(&segment_time_line->segment_pts));
    }

    for (idx = 0; idx < MAX_DASH_SEG_TIMELINE_ENTRIES_LIST; idx++) {
        // free all the slots for which "last entry PTS" is less than requested PTS.
        if (seg_time_line_enteries_list[idx].num_of_enteries != 0) {
            last_entry = (seg_time_line_enteries_list[idx].num_of_enteries - 1);
            if (seg_time_line_enteries_list[idx].dash_seg_timeline[last_entry].segment_pts < pts) {
                memset(&seg_time_line_enteries_list[idx], 0, sizeof(UCSRV_DASH_SEG_TIMELINE));
            }
        }
    }

    XDEBUG_TRACE2_1("status %d", ms_status);
    return (ms_status);
}

void UC_PARSER_FILTER::ClearSegmentTimelineCache(void)
{
    XDEBUG_DEFINE_FUNC_INFO("ClearSegmentTimelineCache");

    memset(&seg_time_line_enteries_list[0], 0, sizeof(seg_time_line_enteries_list));

    XDEBUG_TRACE1_0("Cleared DASH segment timeline cache");
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleOpenContextJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenContextJob");
    UC_PARSER_FILTER *p_this = (UC_PARSER_FILTER*)p_user_data;

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_2("Reader 0x%p creating context for %s",
            p_this,
            p_this->p_m_item->GetParams()->source.user_content_src.p_uri);

            p_this->m_ctx_configuration.notifications.cb = UcSrvCb;
            p_this->m_ctx_configuration.notifications.p_user_data = p_this;
            p_this->m_ctx_configuration.get_ld_pts.cb = UcSrvGetLastDisplayedPtsCb;
            p_this->m_ctx_configuration.get_ld_pts.p_user_data = p_this->p_m_item;
            p_this->m_ctx_configuration.is_content_secure = IS_SECURE(p_this->p_m_item);
            p_this->m_ctx_configuration.position_offset = p_this->p_m_item->GetPositionOffset();
            p_this->m_ctx_configuration.abr_asset_type = \
                (AVCU_API_ABR_ASSET_TYPE)p_this->p_m_item->GetParams()->source.user_content_src.content_type;

            UCSRV_CreateContext(p_this->p_m_item->GetParams()->source.user_content_src.p_uri,
            p_this->p_m_item->GetParams()->uc_params.p_dlna_content_format,
            UcSrvCb,
            (void*)p_this,
            &(p_this->m_ctx_configuration));
        break;

        case E_JOB_OPERATION_UNDO:
            XDEBUG_TRACE1_2("Reader 0x%p freeing context %d",
            p_this,
            p_this->m_avcu_context);
            UCSRV_FreeContext(p_this->m_avcu_context, p_this->p_m_streams_info, UcSrvCb, (void*)p_this);
        break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
        break;
        }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleRequestCompleted(UCSRV_READ_RESPONSE_NFY_DATA *p_response , MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRequestCompleted");
    int i;
    ITEM_EVENT  item_event;

    MS_ASSERT(m_avcu_context == p_response->ctx);

    m_position_in_incomplete_frame = 0;
    if (p_response->is_frame_complete == XFALSE)
    {
        m_position_in_incomplete_frame = p_response->position_in_last_frame;
    }

    XDEBUG_TRACE3_8("newperiod_arrived_status=%u num_response=%d activestreams[v:%d a:%d s:%d] newperiod[v:%d a:%d s:%d]"
        ,p_m_item->is_stream_updated,p_response->num_streams
        ,m_video_stream_id,m_audio_stream_id,m_subs_stream_id
        ,m_new_period_video_stream_id,m_new_period_audio_stream_id,m_new_period_subs_stream_id);

    for(i=0; i < p_response->num_streams; i++)
    {
        XDEBUG_TRACE3_6("i=%d res[st:%d id:%d nid:%d pc:%u dp:%u]"
            ,i,p_response->responses[i].stream_type,p_response->responses[i].id
            ,p_response->responses[i].new_stream_id,p_response->responses[i].period_changed,p_response->responses[i].is_data_present);
        if ((p_response->responses[i].id == m_video_stream_id)||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].new_stream_id == m_new_period_video_stream_id && p_response->responses[i].stream_type == UC_STREAM_VIDEO) ||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].stream_type == UC_STREAM_VIDEO) )
        {
                /* For IFrame trick modes we need to tell the downstream
                filter (buffer pump) to step before we give it the
                data so that it knows it has to push it straight down
                the chain*/
                if ((m_current_strategy == E_UC_PLAY_STRATEGY_I_FRAME) && (p_response->responses[i].num_bytes != 0))
                {
                    DEST_CMD dest_command;

                    m_tm_info.m_is_monitoring_current_Iframe = XFALSE;
                    if (XTRUE == m_tm_info.m_is_Iframe_monitor_timeout_raised)
                    {
                        XDEBUG_TRACE1_0("Iframe received send the underflow recovered event.");

                        item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED;
                        p_m_item->RaiseEvent(&item_event);

                        m_tm_info.m_is_Iframe_monitor_timeout_raised = XFALSE;
                    }
                    dest_command.tag = E_DEST_CMD_STEP_IFRAME;
                    p_m_video_dest->Command(this, &dest_command);
                }

            UpdateTmInfoByResponse(&p_response->responses[i]);
    #ifdef MS_ENABLE_MPEG_DASH
                /* For now storing only video stream profile for every frame */
                if (p_response->responses[i].dash_video_profile.num_of_enteries != 0U) {
                    StoreStreamProfile(&p_response->responses[i].dash_video_profile);
                }
                if(p_response->responses[i].num_bytes != 0 || p_response->responses[i].num_bytes_aux!=0)
                {
                    StoreSegmentPeriodInfo(&p_response->responses[i], UC_STREAM_VIDEO);
                }
    #endif
                HandleReadDone(&m_last_video_request, &p_response->responses[i], p_m_video_dest, p_response->is_eof, m_is_after_seek, UC_STREAM_VIDEO, ms_status);
        }
        else if ((p_response->responses[i].id == m_audio_stream_id)  ||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].new_stream_id == m_new_period_audio_stream_id && p_response->responses[i].stream_type == UC_STREAM_AUDIO)||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].stream_type == UC_STREAM_AUDIO) )
        {
    #ifdef MS_ENABLE_MPEG_DASH
                if(p_response->responses[i].num_bytes != 0 || p_response->responses[i].num_bytes_aux!=0)
                {
                    StoreSegmentPeriodInfo(&p_response->responses[i], UC_STREAM_AUDIO);
                }
    #endif
                HandleReadDone(&m_last_audio_request, &p_response->responses[i], p_m_audio_dest, p_response->is_eof, m_is_after_seek, UC_STREAM_AUDIO, ms_status);
        }
        else if ((p_response->responses[i].id == m_subs_stream_id) ||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].new_stream_id == m_new_period_subs_stream_id && p_response->responses[i].stream_type == UC_STREAM_SUBTITLES) ||
            (p_response->responses[i].period_changed==XTRUE && p_response->responses[i].stream_type == UC_STREAM_SUBTITLES) ||
            (p_response->responses[i].is_data_present==XTRUE))
            {
            /* For now storing only subs seg timeline for every frame */
    #ifdef MS_ENABLE_MPEG_DASH
                if (p_response->responses[i].dash_seg_timeline.num_of_enteries != 0U)
                {
                    StoreSegmentTimeline(&p_response->responses[i].dash_seg_timeline);
                }
                if(p_response->responses[i].num_bytes != 0 || p_response->responses[i].num_bytes_aux!=0)
                {
                    StoreSegmentPeriodInfo(&p_response->responses[i], UC_STREAM_SUBTITLES);
                }
    #endif
                HandleReadDone(&m_last_subtitles_request, &p_response->responses[i], p_m_subtitles_dest, p_response->is_eof, m_is_after_seek, UC_STREAM_SUBTITLES, ms_status);
            }
        else
        {
            MS_ASSERT_ZERO("not video,audio or subtitles");
        }
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleReadDone(  SRC_PULL_READ_INFO                  *p_last_request,
                    UCSRV_SINGLE_STREAM_RESPONSE    *p_response,
                    MS_DEST_PULL                    *p_dest,
                    int                              is_edge_of_file,
                    XBOOL                            is_discontinuous,
                    const int                        stream_type,
                    MS_STATUS                        ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDone");
    DEST_PULL_READ_DONE_INFO    read_done_info;
    char *stream_data[UC_STREAM_MAX]={"Video","Audio","Subtitle"};

    InitDestContentHeader(&read_done_info.header);

    read_done_info.header.p_src = p_response->p_buffer;
    read_done_info.header.num_bytes = p_response->num_bytes;
    read_done_info.header.p_src_aux = p_response->p_buffer_aux;
    read_done_info.header.num_bytes_aux = p_response->num_bytes_aux;
    read_done_info.header.packet_bytes_data = p_response->num_bytes + p_response->num_bytes_aux;

    if(stream_type == UC_STREAM_SUBTITLES)
    {
        read_done_info.header.is_eop_download_triggered = p_response->is_eop_download_triggered;
    }

    if(m_current_strategy != E_UC_PLAY_STRATEGY_I_FRAME)
    {
        read_done_info.header.is_change_in_period = p_response->is_cop;
    }
    /* When period changed we faced a audio loss, because of clock sync not done properly. So during period
    change we send discontinuity flag to decoder, so that clock sync will be reconfigured. */
    read_done_info.header.is_discontinuity = (XBOOL)(is_discontinuous|p_response->is_cop);
    if(XTRUE == IS_SECURE(p_m_item))
    {
        /* In Secure mode, samples/frames are passed instead of raw bytes, below fields hold sample/frame related data */
        read_done_info.header.p_packet = p_response->p_packet;
        read_done_info.header.no_of_packet = p_response->no_of_packet;
        read_done_info.header.packet_bytes_data = p_response->packet_bytes_data;
    }

    if (is_edge_of_file == 1)
    {
        /* m_tm_info.m_requested_gap is calculated by user_content_transition_controller.
        The calculation is done as followed: gap_duration = (chunk_duration.u.time * speed) / decoder_speed.
        Since chunk_duration.u.time and decoder_speed are always positive, the signedness of the calculation
        depends only in the speed. */
        if ((m_current_strategy == E_UC_PLAY_STRATEGY_JUMP_PLAY) && (m_tm_info.m_requested_gap < 0))
        {
            XDEBUG_TRACE1_0("At beginning of file");
            read_done_info.header.is_end_of_file   = XFALSE;
            read_done_info.header.is_begin_of_file = XTRUE;
        }
        else if ((m_current_strategy == E_UC_PLAY_STRATEGY_I_FRAME) && (m_tm_info.m_Iframe_speed < 0))
        {
            XDEBUG_TRACE1_0("At beginning of file");
            read_done_info.header.is_end_of_file   = XFALSE;
            read_done_info.header.is_begin_of_file = XTRUE;
        }
        else
        {
            XDEBUG_TRACE1_0("At end of file");
            read_done_info.header.is_end_of_file   = XTRUE;
            read_done_info.header.is_begin_of_file = XFALSE;
        }
    }
    read_done_info.header.pes_data_info.is_pes_header_needed = XFALSE; /* no need to generate pes */

    /* Facing compilation issue in Bharthi builds
       i.e integer constant is too large for 'long' type.  int64_t pts assignment 0x8000000000000000 is failing.*/
#ifdef MS_ENABLE_MPEG_DASH
    /* Calculate the PTS bsaed on the first frame time.  This is stored in
       pes_data_info so that decoder_writer can pick it up and record the
       last written PTS value. */
    int64_t pts;
    if (p_response->id == m_video_stream_id)
    {
        pts = 90 * MAX((int64_t)p_response->first_frame_time, 0);
        XDEBUG_TRACE2_1("Set PTS from video: %llu", pts);
    }
    else if (p_response->id == m_audio_stream_id)
    {
        pts = 90 * MAX((int64_t)p_response->first_frame_time + m_audio_offset, 0);
        XDEBUG_TRACE2_1("Set PTS from audio: %llu", pts);
    }
    else if (p_response->id == m_subs_stream_id)
    {
        pts = 90 * MAX((int64_t)p_response->first_frame_time + m_subs_offset, 0);
        XDEBUG_TRACE2_1("Set PTS from subs: %llu", pts);
    }
    else
    {
        /* PTS is invalid. */
        pts = 0x8000000000000000;
        XDEBUG_ERR1_2("Unexpected p_response->id: %x, setting pts to 0x%llu", p_response->id, pts);
    }
    XI64SetLong(&read_done_info.header.pes_data_info.pts, pts >> 32, pts & 0xffffffff);
#endif
    XI64SetLong(&read_done_info.header.first_packet_time_stamp, 0, p_response->first_frame_time);
    XI64SetLong(&read_done_info.header.last_packet_time_stamp, 0, p_response->last_frame_time);

    /* In IFrame mode we expect only to be delivering complete IFrames in each read
     * request, so set a flag so that buffer pump knows to push the data. */
    if (m_current_strategy == E_UC_PLAY_STRATEGY_I_FRAME)
    {
        read_done_info.header.is_end_of_key_frame = XTRUE;
    }

    if(read_done_info.header.packet_bytes_data!=0 ){
    MS_MIL_DBG_8("multiperiod_dbg: Calling ReadDone for %s destination_id=%d. Total bytes [%d], discontinuity [%s], edge of file [%s], new_period_data[%s], first frame [%d], last frame [%d]",
            stream_data[stream_type],p_response->id,
            read_done_info.header.packet_bytes_data,
            XBOOL_TO_STRING(is_discontinuous),
            XBOOL_TO_STRING(is_edge_of_file),
            XBOOL_TO_STRING(p_response->is_cop),
            p_response->first_frame_time,
            p_response->last_frame_time);
    }
    p_dest->ReadDone(this,
             ms_status,
             &read_done_info);
}

/*---------------------------------------------------------------------------*/
AVCU_API_ES_PARAMS *UC_PARSER_FILTER::FindAvcuStreamById(AVCU_API_STREAM_ID id)
{
    unsigned int stream;
    AVCU_API_ES_PARAMS *p_es_params = 0;

    for(stream = 0; stream < p_m_streams_info->esNumber; stream++)
    {
        if (p_m_streams_info->esArray[stream].streamId == id)
        {
            break;
        }
    }
    if (stream < p_m_streams_info->esNumber)
    {
        p_es_params = &p_m_streams_info->esArray[stream];
    }

    if(p_es_params==NULL && p_m_new_period_streams_info!=NULL)
    {
        for(stream = 0; stream < p_m_new_period_streams_info->esNumber; stream++)
        {
            if (p_m_new_period_streams_info->esArray[stream].streamId == id)
            {
                break;
            }
        }
        if (stream < p_m_new_period_streams_info->esNumber)
        {
            p_es_params = &p_m_new_period_streams_info->esArray[stream];
        }
    }
    return p_es_params;
}

/*---------------------------------------------------------------------------*/
#if defined(SYSTEM_TYPE_FUSION) || defined(MS_ENABLE_MPEG_DASH)
void  UC_PARSER_FILTER::AVCUStreamCapsToMSStreamCaps(AVCU_API_CONTEXT_CAPS *p_avcu_stream_caps,
                                uint32_t *p_ms_stream_tm_caps)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AVCUStreamCapsToMSStreamCaps");
    int i = 0x1;
    AVCU_API_CONTEXT_CAPS avcu_caps_t = *p_avcu_stream_caps;
    *p_ms_stream_tm_caps = MS_STREAM_TM_CAPS_CONTAINER_NONE;
    while(avcu_caps_t)
    {
        switch(i & avcu_caps_t)
        {
            case AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_CONTAINER_SEEK;
            break;
            case AVCU_API_CONTEXT_CAPS_HTTP_RANGE:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_RANGE;
            break;
            case AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_TIME_RANGE;
            break;
            case AVCU_API_CONTEXT_CAPS_HTTP_STALL:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_STALL;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_PAUSE:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_PAUSE;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_FORWARD_SLOW:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_SLOW;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X_SMOOTH;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_UNLIMITED;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_REWIND_FAST_UNLIMITED;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_SEEK_BEFORE_START:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_SEEK_BEFORE_START;
            break;
            case AVCU_API_CONTEXT_CAPS_FREEZE_FRAME_ON_UNDERFLOW:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_FREEZE_FRAME_ON_UNDERFLOW;
            break;
            case AVCU_API_CONTEXT_CAPS_TM_I_FRAME:
                *p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_I_FRAME;
            break;
            default:
                    XDEBUG_TRACE1_0("Invalid Stream capability");
            break;
        }
        /* Clear the bit from the bit mask */
        avcu_caps_t -= (avcu_caps_t & i);
        i = i<<1;
    }
    XDEBUG_TRACE1_1("*p_ms_stream_tm_caps has been set to: %#x", *p_ms_stream_tm_caps);
}
#endif

MS_ABR_ASSET_TYPE UC_PARSER_FILTER::ConvertAVCUAssetTypeToMS(AVCU_API_ABR_ASSET_TYPE avcu_asset_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertAVCUAssetTypeToMS");

    switch (avcu_asset_type)
    {
        case AVCU_API_ABR_ASSET_TYPE_LIVE:
            return MS_ABR_ASSET_TYPE_LIVE;

        case AVCU_API_ABR_ASSET_TYPE_VOD:
            return MS_ABR_ASSET_TYPE_VOD;

        case AVCU_API_ABR_ASSET_TYPE_GROWING_VOD:
           return MS_ABR_ASSET_TYPE_GROWING_VOD;

        default:
            XDEBUG_ERR1_1("Unknown ABR_ASSET_TYPE: %d", avcu_asset_type);
            return MS_ABR_ASSET_TYPE_INVALID;
    }
}

void UC_PARSER_FILTER::ConvertMsUserContentComponentsFromAvcuStreams(
    AVCU_API_STREAM_INFO        *p_avcu_streams_info,
    MS_USER_CONTENT_COMPONENTS *p_components)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertMsUserContentComponentsFromAvcuStreams");
    unsigned int i;
    p_components->num_components = 0;

    for(i=0;
    (i < p_avcu_streams_info->esNumber) && (p_components->num_components < MAX_USER_CONTENT_COMPONENTS_IN_FILE);
    i++)
    {

    if(p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_VIDEO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_AUDIO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_SUBTITLE)
    {
        XDEBUG_WARN1_1("multiperiod_dbg: Received unexpected AVCU stream type %d", p_avcu_streams_info->esArray[i].streamType);
        continue;
    }

    XDEBUG_TRACE1_2("multiperiod_dbg: id=%d, type=%s\n",
        p_avcu_streams_info->esArray[i].streamId,
        (p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_VIDEO) ? "AVCU_API_STREAM_TYPE_VIDEO" :
        ((p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_AUDIO) ? "AVCU_API_STREAM_TYPE_AUDIO" :
        "AVCU_API_STREAM_TYPE_SUBTITLES"));

    /* copy language */
    memcpy(p_components->components[p_components->num_components].m_language,
           p_avcu_streams_info->esArray[i].language, MS_ISO_639_2B_LANG_SIZE);

    /* copy stream id */
    p_components->components[p_components->num_components].m_stream_id =
        p_avcu_streams_info->esArray[i].streamId;

    /* copy mapped component type */
    switch(p_avcu_streams_info->esArray[i].streamType)
    {
        case AVCU_API_STREAM_TYPE_VIDEO:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_VIDEO;
        break;
        case AVCU_API_STREAM_TYPE_AUDIO:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_AUDIO;
        break;
        case AVCU_API_STREAM_TYPE_SUBTITLE:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_SUBTITLES;
        break;
        default:
            MS_ASSERT_ZERO("Unexpected AVCU stream type");
        break;
    }

    p_components->components[p_components->num_components].m_pcm_flags = MS_PCM_FLAGS_NONE;

    p_components->components[p_components->num_components].m_sample_rate = p_avcu_streams_info->esArray[i].sample_rate;
    p_components->components[p_components->num_components].m_sample_size = p_avcu_streams_info->esArray[i].sample_size;
    p_components->components[p_components->num_components].m_channels_num = p_avcu_streams_info->esArray[i].channels_num;

    /* set encoding */
    p_components->components[p_components->num_components].m_encoding = AvcuEncToMsEnc(p_avcu_streams_info->esArray[i].encodingType);

    p_components->num_components++;
    }
    MS_MIL_DBG_2("multiperiod_dbg: stream_info received from AVCU = %d Valid_component MS = %d",p_avcu_streams_info->esNumber,p_components->num_components);
}

/*---------------------------------------------------------------------------*/
/* This New function uses to copy the extraData(codec additional details) to MS memory.
*  Because in dash multiperiod, eachperiod will have different extraData. Previously MS uses
*  AVCU memory address to refer the extraData.
*/
void UC_PARSER_FILTER::BuildMsUserContentComponentsFromAvcuStreamsEx(
    AVCU_API_STREAM_INFO        *p_avcu_streams_info,MS_USER_CONTENT_COMPONENTS *p_components,XBOOL *is_should_swap_endianes)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildMsUserContentComponentsFromAvcuStreamsEx");
    unsigned int i;
    ITEM_VARIABLE item_var;

    p_components->num_components = 0;

    for(i=0;
    (i < p_avcu_streams_info->esNumber) && (p_components->num_components < MAX_USER_CONTENT_COMPONENTS_IN_FILE);
    i++)
    {

    if(p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_VIDEO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_AUDIO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_SUBTITLE)
    {
        XDEBUG_WARN1_1("Received unexpected AVCU stream type %d", p_avcu_streams_info->esArray[i].streamType);
        continue;
    }

    XDEBUG_TRACE1_2("id=%d, type=%s\n",
        p_avcu_streams_info->esArray[i].streamId,
        (p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_VIDEO) ? "AVCU_API_STREAM_TYPE_VIDEO" :
        ((p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_AUDIO) ? "AVCU_API_STREAM_TYPE_AUDIO" :
        "AVCU_API_STREAM_TYPE_SUBTITLES") );

    /* copy language */
    memcpy(p_components->components[p_components->num_components].m_language,
           p_avcu_streams_info->esArray[i].language, MS_ISO_639_2B_LANG_SIZE);

    /* copy stream id */
    p_components->components[p_components->num_components].m_stream_id =
        p_avcu_streams_info->esArray[i].streamId;

    /* copy mapped component type */
    switch(p_avcu_streams_info->esArray[i].streamType)
    {
        case AVCU_API_STREAM_TYPE_VIDEO:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_VIDEO;
        break;
        case AVCU_API_STREAM_TYPE_AUDIO:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_AUDIO;
        break;
        case AVCU_API_STREAM_TYPE_SUBTITLE:
            p_components->components[p_components->num_components].m_type = MS_COMPONENT_SUBTITLES;
        break;
        default:
            MS_ASSERT_ZERO("Unexpected AVCU stream type");
        break;
    }

    p_components->components[p_components->num_components].m_pcm_flags = MS_PCM_FLAGS_NONE;

    if( p_avcu_streams_info->esArray[i].encodingType == AVCU_API_STREAM_ENCODING_TYPE_A_PCM )
    {
        switch (p_avcu_streams_info->esArray[i].sign)
        {
            case AVCU_API_PCM_SIGN_SIGNED:
                p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_SIGNED;
                break;
            case AVCU_API_PCM_SIGN_UNSIGNED:
                p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_UNSIGNED;
                break;
            case AVCU_API_PCM_SIGN_FLOAT:
                p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_FLOAT;
                break;
        }

        p_m_item->GetVariable(
        E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA,
        &item_var);

        switch (p_avcu_streams_info->esArray[i].endian)
        {
            case AVCU_API_PCM_ENDIAN_BIG:
                MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );

                if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
                {
                    p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
                }
                else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
                {
                    *is_should_swap_endianes = XTRUE;
                    p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
                }
                else
                {
                    MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
                }

                break;

            case AVCU_API_PCM_ENDIAN_LITTLE:
                MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );

                if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
                {
                    p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
                }
                else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
                {
                    *is_should_swap_endianes = XTRUE;
                    p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
                }
                else
                {
                    MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
                }
                break;

            case AVCU_API_PCM_ENDIAN_NEUTRAL:
                p_components->components[p_components->num_components].m_pcm_flags |= MS_PCM_FLAGS_NE;
                break;
        }
    }
    p_components->components[p_components->num_components].m_sample_rate = p_avcu_streams_info->esArray[i].sample_rate;
    p_components->components[p_components->num_components].m_sample_size = p_avcu_streams_info->esArray[i].sample_size;
    p_components->components[p_components->num_components].m_channels_num = p_avcu_streams_info->esArray[i].channels_num;

    /* set encoding */
    p_components->components[p_components->num_components].m_encoding = AvcuEncToMsEnc(p_avcu_streams_info->esArray[i].encodingType);
    p_components->components[p_components->num_components].extraDataSize = p_avcu_streams_info->esArray[i].extraDataSize;
    if(p_components->components[p_components->num_components].extraDataSize>0)
    {
        p_components->components[p_components->num_components].pExtraData  = MEMORY_MGR::malloc(EXTRA_DATA_SIZE);

        MS_ASSERT(p_components->components[p_components->num_components].pExtraData != XNULL);

        memcpy(p_components->components[p_components->num_components].pExtraData,p_avcu_streams_info->esArray[i].pExtraData,p_components->components[p_components->num_components].extraDataSize);
    }
    else
    {
        XDEBUG_WARN1_0("There is no extraData present. This is not an issue");
    }

    MS_MIL_DBG_6("multiperiod_dbg: index=%d SRC_AVCU[id:%d type:%d enc:%d size:%u point:%p]",i
    ,p_avcu_streams_info->esArray[i].streamId
    ,p_avcu_streams_info->esArray[i].streamType
    ,p_avcu_streams_info->esArray[i].encodingType
    ,p_avcu_streams_info->esArray[i].extraDataSize
    ,p_avcu_streams_info->esArray[i].pExtraData);
    MS_MIL_DBG_6("multiperiod_dbg: index=%d DEST_MS[id:%d type:%d enc:%d size:%u point:%p]",i
    ,p_components->components[p_components->num_components].m_stream_id
    ,p_components->components[p_components->num_components].m_type
    ,p_components->components[p_components->num_components].m_encoding
    ,p_components->components[p_components->num_components].extraDataSize
    ,p_components->components[p_components->num_components].pExtraData);

    p_components->num_components++;
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::UpdateExtraDataToItem(
    MS_USER_CONTENT_COMPONENTS *p_components)
{
    int i=0;

    for(i=0;i < p_components->num_components ;i++)
    {
        if(p_components->components[i].m_type == MS_COMPONENT_VIDEO)
        {
            /* set encoding type on item */
            ITEM_VARIABLE encoding_type_item_var;

            encoding_type_item_var.type = E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE;
            encoding_type_item_var.u.video_encoding.type = MSEncToItemEnc(p_components->components[i].m_encoding);
            p_m_item->SetVariable(&encoding_type_item_var);
        }
        /* update wma additional params on item so the decoders can get it later*/
        else if(p_components->components[i].m_type == MS_COMPONENT_AUDIO)
        {
            ITEM_VARIABLE extra_data_item_var;

            extra_data_item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA;
            extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_INVALID;
            extra_data_item_var.u.uc_extra_data.is_set = XFALSE;

            if(p_components->components[i].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA9 ||
            p_components->components[i].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA_PRO)
            {
                extra_data_item_var.u.uc_extra_data.u.wma_extra_data.p_wma_extra_data = p_components->components[i].pExtraData;
                extra_data_item_var.u.uc_extra_data.u.wma_extra_data.wma_extra_data_size = p_components->components[i].extraDataSize;
                extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_WMA;
                extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
            }
            else if(p_components->components[i].m_encoding == MS_COMPONENT_ENC_AUDIO_PCM)
            {
                extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_PCM;
                extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
            }
            p_m_item->SetVariable(&extra_data_item_var);
        }
    }

}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::FreeExtraData(
    MS_USER_CONTENT_COMPONENTS *p_components)
{
    int i=0;

    for(i=0;i < p_components->num_components;i++)
    {
        if(p_components->components[i].m_type == MS_COMPONENT_AUDIO)
        {
            if(p_components->components[i].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA9 ||
            p_components->components[i].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA_PRO)
            {
                if(p_components->components[i].pExtraData !=NULL)
                {
                    MEMORY_MGR::free(p_components->components[i].pExtraData);
                    p_components->components[i].pExtraData = NULL;
                }
                p_components->components[i].extraDataSize = 0;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::BuildMsUserContentComponentsFromAvcuStreams(
    AVCU_API_STREAM_INFO        *p_avcu_streams_info)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildMsUserContentComponentsFromAvcuStreams");
    unsigned int i;
    ITEM_VARIABLE item_var;
/* this ifdef exists because the AVCU version that includes the frame_rate doesn't supported in evolution.
   it should be removed in the future, when AVCU will be match to evolution */
#ifdef SYSTEM_TYPE_FUSION
    MS_DECODER_FRAME_RATE_VALUE frame_rate = E_MS_DECODER_FRAME_RATE_VALUE_INVALID;
#endif /*SYSTEM_TYPE_FUSION*/
    m_components.num_components = 0;

    for(i=0;
    (i < p_avcu_streams_info->esNumber) && (m_components.num_components < MAX_USER_CONTENT_COMPONENTS_IN_FILE);
    i++)
    {

    if(p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_VIDEO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_AUDIO &&
       p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_SUBTITLE)
    {
        XDEBUG_WARN1_1("Received unexpected AVCU stream type %d", p_avcu_streams_info->esArray[i].streamType);
        continue;
    }

    XDEBUG_TRACE1_2("id=%d, type=%s\n",
            p_avcu_streams_info->esArray[i].streamId,
            (p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_VIDEO) ? "AVCU_API_STREAM_TYPE_VIDEO" :
            ((p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_AUDIO) ? "AVCU_API_STREAM_TYPE_AUDIO" :
             "AVCU_API_STREAM_TYPE_SUBTITLES") );

    /* copy language */
    memcpy(m_components.components[m_components.num_components].m_language,
           p_avcu_streams_info->esArray[i].language, MS_ISO_639_2B_LANG_SIZE);

    /* copy stream id */
    m_components.components[m_components.num_components].m_stream_id =
        p_avcu_streams_info->esArray[i].streamId;

    /* copy mapped component type */
    switch(p_avcu_streams_info->esArray[i].streamType)
    {
        case AVCU_API_STREAM_TYPE_VIDEO:
        m_components.components[m_components.num_components].m_type = MS_COMPONENT_VIDEO;
        break;
        case AVCU_API_STREAM_TYPE_AUDIO:
        m_components.components[m_components.num_components].m_type = MS_COMPONENT_AUDIO;
        break;
        case AVCU_API_STREAM_TYPE_SUBTITLE:
        m_components.components[m_components.num_components].m_type = MS_COMPONENT_SUBTITLES;
        break;
        default:
        MS_ASSERT_ZERO("Unexpected AVCU stream type");
        break;
    }

    m_components.components[m_components.num_components].m_pcm_flags = MS_PCM_FLAGS_NONE;

    if( p_avcu_streams_info->esArray[i].encodingType == AVCU_API_STREAM_ENCODING_TYPE_A_PCM )
    {
        switch (p_avcu_streams_info->esArray[i].sign)
        {
        case AVCU_API_PCM_SIGN_SIGNED:
            m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_SIGNED;
            break;
        case AVCU_API_PCM_SIGN_UNSIGNED:
            m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_UNSIGNED;
            break;
        case AVCU_API_PCM_SIGN_FLOAT:
            m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_FLOAT;
            break;
        }

        p_m_item->GetVariable(
        E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA,
        &item_var);

        switch (p_avcu_streams_info->esArray[i].endian)
        {
            case AVCU_API_PCM_ENDIAN_BIG:
                MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );

                if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
                {
                    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
                }
                else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
                {
                    m_should_swap_endianes = XTRUE;
                    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
                }
                else
                {
                    MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
                }

                break;

            case AVCU_API_PCM_ENDIAN_LITTLE:
                MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );

                if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
                {
                    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
                }
                else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
                {
                    m_should_swap_endianes = XTRUE;
                    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
                }
                else
                {
                    MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
                }
                break;

            case AVCU_API_PCM_ENDIAN_NEUTRAL:
                m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_NE;
                break;
        }

    }
    m_components.components[m_components.num_components].m_sample_rate = p_avcu_streams_info->esArray[i].sample_rate;
    m_components.components[m_components.num_components].m_sample_size = p_avcu_streams_info->esArray[i].sample_size;
    m_components.components[m_components.num_components].m_channels_num = p_avcu_streams_info->esArray[i].channels_num;

#ifdef SYSTEM_TYPE_FUSION
    XDEBUG_TRACE1_1("Got frame rate from AVCU: %f",p_avcu_streams_info->esArray[i].frame_rate);
    frame_rate = ConvertAvcuFrameRateToMsFrameRate(p_avcu_streams_info->esArray[i].frame_rate);
    m_components.components[m_components.num_components].m_frame_rate = (XULONG)frame_rate;
    XDEBUG_TRACE1_1("Setting frame rate in MS to %lu",(uint32_t)frame_rate);
#endif /*SYSTEM_TYPE_FUSION*/

    /* set encoding */
    m_components.components[m_components.num_components].m_encoding = AvcuEncToMsEnc(p_avcu_streams_info->esArray[i].encodingType);

    if(m_components.components[m_components.num_components].m_type == MS_COMPONENT_VIDEO)
    {
        /* set encoding type on item */
        ITEM_VARIABLE encoding_type_item_var;

        encoding_type_item_var.type = E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE;
        encoding_type_item_var.u.video_encoding.type = AvcuEncToItemEnc(p_avcu_streams_info->esArray[i].encodingType);
        p_m_item->SetVariable(&encoding_type_item_var);
    }
    /* update wma additional params on item so the decoders can get it later*/
    else if(m_components.components[m_components.num_components].m_type == MS_COMPONENT_AUDIO)
    {
        ITEM_VARIABLE extra_data_item_var;

        extra_data_item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA;
        extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_INVALID;
        extra_data_item_var.u.uc_extra_data.is_set = XFALSE;

        if(m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA9 ||
        m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA_PRO)
        {
            m_components.components[m_components.num_components].extraDataSize = p_avcu_streams_info->esArray[i].extraDataSize;
            if(m_components.components[m_components.num_components].extraDataSize>0)
            {
                m_components.components[m_components.num_components].pExtraData = MEMORY_MGR::malloc(EXTRA_DATA_SIZE);

                MS_ASSERT(m_components.components[m_components.num_components].pExtraData != XNULL);

                memcpy(m_components.components[m_components.num_components].pExtraData,p_avcu_streams_info->esArray[i].pExtraData,m_components.components[m_components.num_components].extraDataSize);
            }
            else
            {
                XDEBUG_WARN1_0("There is no extraData present. This is not an issue");
            }
            extra_data_item_var.u.uc_extra_data.u.wma_extra_data.p_wma_extra_data = m_components.components[m_components.num_components].pExtraData;
            extra_data_item_var.u.uc_extra_data.u.wma_extra_data.wma_extra_data_size = m_components.components[m_components.num_components].extraDataSize;
            extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_WMA;
            extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
        }
        else if(m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_PCM)
        {
            extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_PCM;
            extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
        }
        p_m_item->SetVariable(&extra_data_item_var);
    }

    MS_MIL_DBG_6("multiperiod_dbg: index=%d SRC_AVCU[id:%d type:%d enc:%d size:%u point:%p]",i
    ,p_avcu_streams_info->esArray[i].streamId
    ,p_avcu_streams_info->esArray[i].streamType
    ,p_avcu_streams_info->esArray[i].encodingType
    ,p_avcu_streams_info->esArray[i].extraDataSize
    ,p_avcu_streams_info->esArray[i].pExtraData);
    MS_MIL_DBG_6("multiperiod_dbg: index=%d DEST_MS[id:%d type:%d enc:%d size:%u point:%p] AVCU[id:%d type:%d enc:%d size:%u point:%p]",i
    ,m_components.components[m_components.num_components].m_stream_id
    ,m_components.components[m_components.num_components].m_type
    ,m_components.components[m_components.num_components].m_encoding
    ,m_components.components[m_components.num_components].extraDataSize
    ,m_components.components[m_components.num_components].pExtraData);

    m_components.num_components++;
    }
}

ITEM_VIDEO_ENCODING_TYPE UC_PARSER_FILTER::AvcuEncToItemEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AvcuEncToItemEnc");
    switch(avcu_enc_type)
    {
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
            return E_ITEM_VIDEO_ENCODING_TYPE_VC1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_HEVC:
            return E_ITEM_VIDEO_ENCODING_TYPE_HEVC;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
        case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
        case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
        case AVCU_API_STREAM_ENCODING_TYPE_S_SRT:
        case AVCU_API_STREAM_ENCODING_TYPE_S_TTML:
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
        case AVCU_API_STREAM_ENCODING_TYPE_A_PCM:
            XDEBUG_WARN1_1("this function shouldn't be called for audio or subtitle encoding %d", avcu_enc_type);
            break;

        default:
            XDEBUG_WARN1_1("Unknown encoding type %d", avcu_enc_type);
            /* we do not assert - only warn. The file may contain streams we don't know the encoding of.
               It's up to the upper layers to decide what to do.*/
            break;
    }
    return E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
}

ITEM_VIDEO_ENCODING_TYPE UC_PARSER_FILTER::MSEncToItemEnc(MS_COMPONENT_ENCODING_TYPE avcu_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSEncToItemEnc");
    switch(avcu_enc_type)
    {
        case MS_COMPONENT_ENC_VIDEO_MPEG1:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG2:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG4:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
            break;
        case MS_COMPONENT_ENC_VIDEO_VC1:
            return E_ITEM_VIDEO_ENCODING_TYPE_VC1;
            break;
        case MS_COMPONENT_ENC_VIDEO_MPEG4_P2:
            return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
            break;
        case MS_COMPONENT_ENC_VIDEO_HEVC:
            return E_ITEM_VIDEO_ENCODING_TYPE_HEVC;
            break;
        case MS_COMPONENT_ENC_AUDIO_MPEG_ISO:
        case MS_COMPONENT_ENC_AUDIO_AAC_LOAS:
        case MS_COMPONENT_ENC_AUDIO_AC3:
        case MS_COMPONENT_ENC_AUDIO_AC3_PLUS:
        case MS_COMPONENT_ENC_AUDIO_AAC_ADTS:
        case MS_COMPONENT_ENC_AUDIO_WMA9:
        case MS_COMPONENT_ENC_AUDIO_WMA_PRO:
        case MS_COMPONENT_ENC_AUDIO_PCM:
        case MS_COMPONENT_ENC_SUBS_TTML:
        case MS_COMPONENT_ENC_SUBS_SRT:
            XDEBUG_WARN1_1("this function shouldn't be called for audio or subtitle encoding %d", avcu_enc_type);
            break;

        default:
            XDEBUG_WARN1_1("Unknown encoding type %d", avcu_enc_type);
            /* we do not assert - only warn. The file may contain streams we don't know the encoding of.
               It's up to the upper layers to decide what to do.*/
            break;
    }
    return E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE UC_PARSER_FILTER::AvcuEncToMsEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AvcuEncToMsEnc");
    switch(avcu_enc_type)
    {
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:
            return MS_COMPONENT_ENC_VIDEO_MPEG1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
            return MS_COMPONENT_ENC_VIDEO_MPEG2;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
            return MS_COMPONENT_ENC_VIDEO_MPEG4;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
            return MS_COMPONENT_ENC_VIDEO_VC1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
            return MS_COMPONENT_ENC_VIDEO_VC1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
            return MS_COMPONENT_ENC_VIDEO_MPEG4_P2;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_HEVC:
            return MS_COMPONENT_ENC_VIDEO_HEVC;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
            return MS_COMPONENT_ENC_AUDIO_MPEG_ISO;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
            return MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
            return MS_COMPONENT_ENC_AUDIO_AC3;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_EAC3:
            return MS_COMPONENT_ENC_AUDIO_AC3_PLUS;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_S_TTML:
            return MS_COMPONENT_ENC_SUBS_TTML;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_S_SRT:
            return MS_COMPONENT_ENC_SUBS_SRT;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
            return MS_COMPONENT_ENC_AUDIO_WMA9;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
            return MS_COMPONENT_ENC_AUDIO_WMA_PRO;
            break;

        case AVCU_API_STREAM_ENCODING_TYPE_A_PCM:
            return MS_COMPONENT_ENC_AUDIO_PCM;
            break;

        default:
            XDEBUG_WARN1_1("Unknown encoding type %d", avcu_enc_type);
            /* we do not assert - only warn. The file may contain streams we don't know the encoding of.
               It's up to the upper layers to decide what to do.*/
            break;
    }
    return MS_COMPONENT_ENC_TYPE_INVALID;
}

void UC_PARSER_FILTER::InitDestContentHeader(DEST_CONTENT_HEADER *p_header)
{
    memset(p_header, 0, sizeof(DEST_CONTENT_HEADER));

    p_header->p_src = NULL;
    p_header->num_bytes = 0;
    p_header->p_src_aux = NULL;
    p_header->num_bytes_aux = 0;
    p_header->packet_bytes_data = 0;
    p_header->is_end_of_file = XFALSE;

    p_header->garbage_bytes_before = 0;
    p_header->is_begin_of_file = XFALSE;
    p_header->is_discontinuity = XFALSE;
    p_header->ssrc = 0;
    p_header->is_change_in_period = XFALSE;
    p_header->is_eop_download_triggered = XFALSE;
    p_header->first_packet_number = ms_zero64;
    p_header->first_packet_time_stamp = ms_zero64;
    p_header->offset_into_first_packet = 0;
    p_header->last_packet_time_stamp = ms_zero64;
    p_header->is_begin_of_reverse_block = XFALSE;
    p_header->is_end_of_reverse_block = XFALSE;
    p_header->is_begin_of_key_frame = XFALSE;
    p_header->is_end_of_key_frame = XFALSE;
    p_header->is_dvb_i_frame = XFALSE;
    p_header->i_frame_id = 0;
    p_header->garbage_bytes_after = 0;
    p_header->space_required_info.is_additional_space_required = XFALSE;
}

void UC_PARSER_FILTER::StoreReadRequest(MS_DEST_PULL *p_caller,
                           const SRC_PULL_READ_INFO      *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("StoreReadRequest");

    if(p_caller == p_m_video_dest)
    {
        XDEBUG_TRACE1_0("Read called for VIDEO");
        MS_ASSERT(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
        MS_ASSERT(m_is_pending_video_request == XFALSE); /* don't expect two requests without a response. */
        m_last_video_request = *p_params;
        m_is_pending_video_request = XTRUE;
    }
    else if(p_caller == p_m_audio_dest)
    {
        XDEBUG_TRACE1_0("Read called for AUDIO");
        MS_ASSERT(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
        MS_ASSERT(m_is_pending_audio_request == XFALSE);  /* don't expect two requests without a response. */

        m_last_audio_request = *p_params;
        m_is_pending_audio_request = XTRUE;
    }
    else if(p_caller == p_m_subtitles_dest)
    {
        XDEBUG_TRACE1_0("Read called for SUBTITLES");
        MS_ASSERT(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
        MS_ASSERT(m_is_pending_subtitles_request == XFALSE);  /* don't expect two requests without a response. */

        m_last_subtitles_request = *p_params;
        m_is_pending_subtitles_request = XTRUE;
    }
    else
    {
        MS_ASSERT_ZERO("Illegal stream id");
    }
}

XBOOL UC_PARSER_FILTER::AllActiveComponentsRequested()
{
    XBOOL ret;

    if((m_is_pending_audio_request || (m_audio_stream_id == AVCU_API_STREAM_ID_ILLEGAL))
       &&
       (m_is_pending_video_request || (m_video_stream_id == AVCU_API_STREAM_ID_ILLEGAL))
       &&
       (m_is_pending_subtitles_request || (m_subs_stream_id == AVCU_API_STREAM_ID_ILLEGAL)) )
    {
        ret = XTRUE;
    }
    else
    {
        ret = XFALSE;
    }

    return ret;
}

void UC_PARSER_FILTER::BuildVideoRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildVideoRequest");

    p_request->p_es_params = FindAvcuStreamById(m_video_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_video_stream_id;
    p_request->new_stream_id = m_new_period_video_stream_id;
    p_request->stream_type = UC_STREAM_VIDEO;
    p_request->is_data_present = XFALSE;

    p_request->processing_flags = 0;
    p_request->p_buffer = m_last_video_request.p_dest;
    if(XTRUE == IS_SECURE(p_m_item))
    {
        /* SRC_PULL_READ_INFO.num_bytes denotes no of bytes rquested */
        p_request->num_bytes  = m_last_video_request.num_bytes;
    }
    else
    {
        p_request->num_bytes = m_last_video_request.max_bytes;
    }
    p_request->p_buffer_aux = m_last_video_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_video_request.max_bytes_aux;
    p_request->display_offset = 0; /* video cannot have offset */

    /* processing flags */
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_VIDEO);

    if(p_request->p_es_params != NULL){
        if(p_request->p_es_params->encodingType == AVCU_API_STREAM_ENCODING_TYPE_V_VC1)
        {
            p_request->processing_flags |= F_PROCESSING_FLAGS_HANDLE_VC1;
            if(m_is_right_after_continuity == XTRUE)
            {
                p_request->processing_flags |= F_PROCESSING_FLAGS_ADD_VC1_SEQUENCE_HEADER;
            }
        }
    }
    else
    {
        MS_ASSERT_ZERO("p_request->p_es_params is NULL");
    }
    p_request->should_swap_endianes = XFALSE;
}

void UC_PARSER_FILTER::BuildAudioRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildAudioRequest");
    p_request->processing_flags = 0;

    p_request->p_es_params = FindAvcuStreamById(m_audio_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_audio_stream_id;
    p_request->new_stream_id = m_new_period_audio_stream_id;
    p_request->stream_type = UC_STREAM_AUDIO;
    p_request->is_data_present = XFALSE;

    p_request->p_buffer = m_last_audio_request.p_dest;
    if(XTRUE == IS_SECURE(p_m_item))
    {
        /* SRC_PULL_READ_INFO.num_bytes denotes no of bytes requested */
        p_request->num_bytes  = m_last_audio_request.num_bytes;
    }
    else
    {
        p_request->num_bytes = m_last_audio_request.max_bytes;
    }
    p_request->p_buffer_aux = m_last_audio_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_audio_request.max_bytes_aux;
    p_request->display_offset = m_audio_offset;
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_AUDIO);
    p_request->should_swap_endianes = m_should_swap_endianes;
}

void UC_PARSER_FILTER::BuildSubtitlesRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildSubtitlesRequest");
    p_request->processing_flags = 0;

    p_request->p_es_params = FindAvcuStreamById(m_subs_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_subs_stream_id;
    p_request->new_stream_id = m_new_period_subs_stream_id;
    p_request->stream_type = UC_STREAM_SUBTITLES;
    p_request->is_data_present = XFALSE;

    p_request->p_buffer = m_last_subtitles_request.p_dest;

    if(XTRUE == IS_SECURE(p_m_item))
    {
        /* SRC_PULL_READ_INFO.num_bytes denotes no of bytes requested */
        p_request->num_bytes  = m_last_subtitles_request.num_bytes;
    }
    else
    {
        p_request->num_bytes = m_last_subtitles_request.max_bytes;
    }
    p_request->p_buffer_aux = m_last_subtitles_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_subtitles_request.max_bytes_aux;
    p_request->display_offset = 0;
    p_request->should_swap_endianes = XFALSE;

    /* processing flags */
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_SUBS);
}

void UC_PARSER_FILTER::UpdateTmInfoByResponse(UCSRV_SINGLE_STREAM_RESPONSE  *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateTmInfoByResponse");

    switch (m_current_strategy)
    {
        case E_UC_PLAY_STRATEGY_SMOOTH:
        case E_UC_PLAY_STRATEGY_PAUSED:
        case E_UC_PLAY_STRATEGY_I_FRAME:
            if(p_response->num_bytes != 0)
                m_tm_info.m_is_skip_needed = XFALSE;
            break;

        case E_UC_PLAY_STRATEGY_JUMP_PLAY:

            if(m_tm_info.m_accumulated_chunk_time == 0)
            {
                m_tm_info.m_vid_prev_first_frame_time = p_response->first_frame_time;
            }
            if (m_tm_info.m_requested_duration.type == E_MS_DURATION_TYPE_BY_TIME)
            {
                m_tm_info.m_accumulated_chunk_time += (p_response->last_frame_time-p_response->first_frame_time);
                if (m_tm_info.m_accumulated_chunk_time >= m_tm_info.m_updated_duration.u.time)
                {
                    m_tm_info.m_is_skip_needed = XTRUE;
                    m_tm_info.m_accumulated_chunk_time = 0; /* indicates that full chunk was received.  */
                    m_tm_info.m_gaps_counter++;
                }
            }
            else
            {
                m_tm_info.m_accumulated_chunk_frames += p_response->num_frames;
                if (m_tm_info.m_accumulated_chunk_frames >= m_tm_info.m_updated_duration.u.frames)
                {
                    m_tm_info.m_is_skip_needed = XTRUE;
                    m_tm_info.m_accumulated_chunk_frames = 0; /* indicates that full chunk was received.  */
                    m_tm_info.m_gaps_counter++;
                }
            }
            m_tm_info.m_vid_prev_last_frame_time = p_response->last_frame_time;
            break;

        default:
            MS_ASSERT_ZERO("unknown strategy");
            break;
    }
}

void UC_PARSER_FILTER::BuildRequestAndUpdateTmInfo(UCSRV_READ_REQUEST *p_request, XBOOL *p_is_jump_to_bof)
{
    ITEM_EVENT  item_event;

    XDEBUG_DEFINE_FUNC_INFO("BuildRequestAndUpdateTmInfo");

    p_request->context = m_avcu_context;

    m_is_after_seek = XFALSE;
    *p_is_jump_to_bof = XFALSE;

    p_request->set_duration_limit = XFALSE;
    p_request->do_seek = XFALSE;
    p_request->set_min_position = XFALSE;
    p_request->set_max_position = XFALSE;
    p_request->timeout = UCSRV_REQUEST_TIMEOUT_INVALID;

    /* by default direction is forward, it will be updated later in case of rewind, based on tm_info params */
    p_request->seek_direction = AVCU_API_SEEK_DIRECTION_NEXT_KEY;

    /* we set this value even if we intend to perform seek.
       The uc server will decide what to do with it. E.g., it may use it if the seek fails. */
    p_request->position_in_incomplete_frame = m_position_in_incomplete_frame;

    switch (m_current_strategy)
    {
        case E_UC_PLAY_STRATEGY_SMOOTH:
        case E_UC_PLAY_STRATEGY_PAUSED:
            if(m_video_stream_id == AVCU_API_STREAM_ID_ILLEGAL)
            {
                /* Audio only events, in smooth playback, set request timeout
                so buffering will be interrupted by the timeout, otherwise radio widgets buffering of first burst
                will be delayed few tens of seconds */
                if(m_is_right_after_continuity == XTRUE)
                {
                    p_request->timeout = m_audio_only_first_burst_timeout_in_milli;
                    XDEBUG_TRACE1_1("First burst of audio asset, timeout has been set to %d", p_request->timeout);
                }
                else
                {
                    p_request->timeout = m_audio_only_continuous_burst_timeout_in_milli;
                    XDEBUG_TRACE1_1("Continuous burst of audio asset, timeout has been set to %d", p_request->timeout);
                }
            }
            else
            {
                /* video asset, just keep reading without timeout */
            }
            break;

        case E_UC_PLAY_STRATEGY_JUMP_PLAY:
            /* limit request to end of chunk */
            p_request->set_duration_limit = XTRUE;
            p_request->duration_limit.type = m_tm_info.m_requested_duration.type;
            if (m_tm_info.m_requested_duration.type == E_MS_DURATION_TYPE_BY_TIME)
            {
                p_request->duration_limit.u.time =
                    m_tm_info.m_updated_duration.u.time - m_tm_info.m_accumulated_chunk_time;
            }
            else
            {
                p_request->duration_limit.u.frames =
                    m_tm_info.m_updated_duration.u.frames - m_tm_info.m_accumulated_chunk_frames;
            }
                    /* skip if needed */
            if (m_tm_info.m_is_skip_needed)
            {
                if ((((XLONG)m_tm_info.m_coordinated_start_time) +
                     m_tm_info.m_updated_gap*((XLONG)m_tm_info.m_gaps_counter) >= 0)
                    && ((m_tm_info.m_updated_gap>0) || (m_tm_info.m_vid_prev_first_frame_time != 0)))
                {
                    p_request->do_seek = XTRUE;
                    p_request->seek_position =
                    m_tm_info.m_coordinated_start_time +
                    m_tm_info.m_updated_gap*m_tm_info.m_gaps_counter;

                    m_tm_info.m_prev_requested_seek_time = p_request->seek_position;

                    m_is_after_seek = XTRUE;
                    m_is_right_after_continuity = XTRUE;

                    if (m_tm_info.m_updated_gap > 0)
                    {
                        p_request->set_min_position = XTRUE;
                        p_request->minimum_position = m_tm_info.m_vid_prev_last_frame_time;
                        p_request->set_max_position = XFALSE;
                    }
                    else
                    {
                        p_request->set_max_position = XTRUE;
                        p_request->maximum_position = m_tm_info.m_vid_prev_first_frame_time;
                        p_request->set_min_position = XFALSE;
                    }
                    m_tm_info.m_is_skip_needed = XFALSE;
                }
                else if ((m_tm_info.m_updated_gap < 0)
                    && (((XLONG)m_tm_info.m_coordinated_start_time) +
                    m_tm_info.m_updated_gap*((XLONG)m_tm_info.m_gaps_counter) >= m_tm_info.m_updated_gap)
                    && (m_tm_info.m_vid_prev_first_frame_time != 0))
                {
                    /* This is a special case for rewind, to reach to 0th second when the time to reach is less than the gap */
                    p_request->do_seek = XTRUE;
                    p_request->seek_position = 0;

                    m_tm_info.m_prev_requested_seek_time = p_request->seek_position;

                    m_is_after_seek = XTRUE;
                    m_is_right_after_continuity = XTRUE;

                    if (m_tm_info.m_updated_gap > 0)
                    {
                        p_request->set_min_position = XTRUE;
                        p_request->minimum_position = m_tm_info.m_vid_prev_last_frame_time;
                        p_request->set_max_position = XFALSE;
                    }
                    else
                    {
                        p_request->set_max_position = XTRUE;
                        p_request->maximum_position = m_tm_info.m_vid_prev_first_frame_time;
                        p_request->set_min_position = XFALSE;
                    }
                    m_tm_info.m_is_skip_needed = XFALSE;
                }
                else /* jump to BOF */
                {
                    *p_is_jump_to_bof = XTRUE;
                }
            }

            if(m_tm_info.m_updated_gap < 0)
            {
                p_request->seek_direction = AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY;
            }
            break;

        case E_UC_PLAY_STRATEGY_I_FRAME:
            /* We want a limit of 1 frame for IFrame trickmodes
            for I-frame playback */
            p_request->duration_limit.type = E_MS_DURATION_TYPE_BY_FRAMES;
            p_request->duration_limit.u.frames = m_duration_limit_for_iframe_trickmode;

            if (0U != IFRAME_MONITOR_TIMEOUT_BASE_MS)
            {
                if (XFALSE == m_tm_info.m_is_monitoring_current_Iframe)
                {
                    m_tm_info.m_is_monitoring_current_Iframe     = XTRUE;
                    m_tm_info.m_Iframe_monitor_start_time        = MS_PORT_GetTimeInMilli();
                    m_tm_info.m_Iframe_monitor_timeout           = (IFRAME_MONITOR_TIMEOUT_BASE_MS / abs(m_tm_info.m_Iframe_speed));
                    m_tm_info.m_is_Iframe_monitor_timeout_raised = XFALSE;

                    XDEBUG_TRACE1_1("Setting relative timeout for I-Frame = %u ms", m_tm_info.m_Iframe_monitor_timeout);
                }
                else
                {
                    if (XFALSE == m_tm_info.m_is_Iframe_monitor_timeout_raised)
                    {
                        uint32_t step_time = MSUTILS_CalcualateTimeDiff(m_tm_info.m_Iframe_monitor_start_time, MS_PORT_GetTimeInMilli());

                        if (step_time > m_tm_info.m_Iframe_monitor_timeout)
                        {
                            XDEBUG_ERR2_1("I-Frame timeout (%u ms) exceeded. Raising underflow", m_tm_info.m_Iframe_monitor_timeout);

                            item_event.type = E_ITEM_EVENT_TYPE_UNDERFLOW;
                            p_m_item->RaiseEvent(&item_event);

                            m_tm_info.m_is_Iframe_monitor_timeout_raised = XTRUE;
                        }
                    }
                }
            }
            break;
        default:
            MS_ASSERT_ZERO("unknown strategy");
            break;
    }
}

void MSCPP::UC_PARSER_FILTER::SetIsStreaming(XBOOL is_streaming)
{
    if(is_streaming)
    {
        EventsFsm(E_UC_PARSER_EV_RESUME,NULL);
    }
    else
    {
        EventsFsm(E_UC_PARSER_EV_STALL,NULL);
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm(UC_PARSER_FSM_EVENTS event,EVENT_EXTRA_DATA *extra_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm");
    MS_ASSERT(E_UC_PARSER_EV_INVALID < event && event < E_UC_PARSER_EV_LAST);
    XDEBUG_TRACE2_2("EventsFsm - received event:%s while in state:%s",EventsFsm_EventToString(event),EventsFsm_StateToString(m_current_state));
    switch(event)
    {
        case E_UC_PARSER_EV_READ:
            EventsFsm_HandleRead(extra_data);
            break;
        case E_UC_PARSER_EV_READ_DONE:
            EventsFsm_HandleReadDone(extra_data);
            break;
        case E_UC_PARSER_EV_STALL:
            EventsFsm_HandleStall(extra_data);
            break;
        case E_UC_PARSER_EV_RESUME:
            EventsFsm_HandleResume(extra_data);
            break;
        case E_UC_PARSER_EV_CANCEL:
            EventsFsm_HandleCancel(extra_data);
            break;
        case E_UC_PARSER_EV_INVALID:
        case E_UC_PARSER_EV_LAST:
            MS_ASSERT_ZERO("invalid event");
            break;
    };
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleRead(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleRead");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
        case E_UC_PARSER_ST_IDLE:
            EventsFsm_SetState(E_UC_PARSER_ST_READING);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
            break;
        case E_UC_PARSER_ST_CANCELED:
            EventsFsm_SetState(E_UC_PARSER_ST_READING);
            EventsFsm_DoAction(E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT,event_data);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
            break;
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
            EventsFsm_SetState(E_UC_PARSER_ST_STALLING);
            EventsFsm_DoAction(E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT,event_data);
            break;
        case E_UC_PARSER_ST_STALLED:
            EventsFsm_SetState(E_UC_PARSER_ST_STALLING);
            break;
        case E_UC_PARSER_ST_READING:
        case E_UC_PARSER_ST_READING_AND_STALLED:
        case E_UC_PARSER_ST_STALLING:
            MS_ASSERT_ZERO("this event shouldn't arrive while in this state");
            break;
        case E_UC_PARSER_ST_LAST:
        case E_UC_PARSER_ST_INVALID:
            MS_ASSERT_ZERO("unrecognized state");
            break;
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleReadDone(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleReadDone");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
        case E_UC_PARSER_ST_READING:
            EventsFsm_SetState(E_UC_PARSER_ST_IDLE);
            EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
            break;
        case E_UC_PARSER_ST_READING_AND_STALLED:
            EventsFsm_SetState(E_UC_PARSER_ST_STALLED);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
            EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
            break;
        case E_UC_PARSER_ST_CANCELED:
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
            EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
            break;
        case E_UC_PARSER_ST_STALLING:
        case E_UC_PARSER_ST_STALLED:
        case E_UC_PARSER_ST_IDLE:
            MS_ASSERT_ZERO("this event shouldn't arrive while in this state");
            break;
        case E_UC_PARSER_ST_LAST:
        case E_UC_PARSER_ST_INVALID:
            MS_ASSERT_ZERO("unrecognized state");
            break;
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleStall(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleStall");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
        case E_UC_PARSER_ST_IDLE:
            EventsFsm_SetState(E_UC_PARSER_ST_STALLED);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
            break;
        case E_UC_PARSER_ST_READING:
            EventsFsm_SetState(E_UC_PARSER_ST_READING_AND_STALLED);
            break;
        case E_UC_PARSER_ST_CANCELED:
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
            EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
            break;
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
        case E_UC_PARSER_ST_READING_AND_STALLED:
        case E_UC_PARSER_ST_STALLING:
        case E_UC_PARSER_ST_STALLED:
            break;
        case E_UC_PARSER_ST_LAST:
        case E_UC_PARSER_ST_INVALID:
            MS_ASSERT_ZERO("unrecognized state");
            break;
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleResume(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleResume");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
        case E_UC_PARSER_ST_STALLING:
            EventsFsm_SetState(E_UC_PARSER_ST_READING);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
            break;
        case E_UC_PARSER_ST_STALLED:
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
            EventsFsm_SetState(E_UC_PARSER_ST_IDLE);
            break;
        case E_UC_PARSER_ST_READING_AND_STALLED:
            EventsFsm_SetState(E_UC_PARSER_ST_READING);
            break;
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
            EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
            EventsFsm_SetState(E_UC_PARSER_ST_CANCELED);
            break;
        case E_UC_PARSER_ST_READING:
        case E_UC_PARSER_ST_IDLE:
        case E_UC_PARSER_ST_CANCELED:
            break;
        case E_UC_PARSER_ST_LAST:
        case E_UC_PARSER_ST_INVALID:
            MS_ASSERT_ZERO("unrecognized state");
            break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleCancel(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleCancel");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
        case E_UC_PARSER_ST_READING:
            EventsFsm_DoAction(E_UC_PARSER_ACT_HALT_AVCU_CONTEXT,event_data);
            EventsFsm_SetState(E_UC_PARSER_ST_CANCELED);
            break;
        case E_UC_PARSER_ST_READING_AND_STALLED:
            EventsFsm_DoAction(E_UC_PARSER_ACT_HALT_AVCU_CONTEXT,event_data);
            EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
            break;
        case E_UC_PARSER_ST_CANCELED:
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
        case E_UC_PARSER_ST_IDLE:
        case E_UC_PARSER_ST_STALLED:
            break;
        case E_UC_PARSER_ST_STALLING:
            EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
            break;

        case E_UC_PARSER_ST_LAST:
        case E_UC_PARSER_ST_INVALID:
            MS_ASSERT_ZERO("unrecognized state");
            break;
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_SetState(UC_PARSER_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_SetState");
    XDEBUG_TRACE2_2("Changing state from %s to %s",
            EventsFsm_StateToString(m_current_state),
                    EventsFsm_StateToString(new_state));
    m_current_state = new_state;
}

void MSCPP::UC_PARSER_FILTER::EventsFsm_DoAction(UC_PARSER_FSM_ACTION action,EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_DoAction");
    XDEBUG_TRACE2_1("about to do action - %s",EventsFsm_ActionToString(action));
    switch(action)
    {
        case E_UC_PARSER_ACT_AVCU_READ:
            HandleRead();
            break;
        case E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE:
            HandleRequestCompleted(event_data->u.read_respone_data, event_data->status);
            break;
        case E_UC_PARSER_ACT_AVCU_STALL:
            UCSRV_SetStreamingStatus(m_avcu_context,XFALSE,UcSrvCb,(void*)this);
            break;
        case E_UC_PARSER_ACT_AVCU_RESUME:
            UCSRV_SetStreamingStatus(m_avcu_context,XTRUE,UcSrvCb,(void*)this);
            break;
        case E_UC_PARSER_ACT_HALT_AVCU_CONTEXT:
            if(m_need_to_cancel_avcu)
            {
                UCSRV_CancelCurrentAvcuOperation(m_avcu_context);
                m_need_to_cancel_avcu = XFALSE;
            }
            else
            {
                m_need_to_cancel_avcu = XTRUE;
            }
            break;
        case E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT:
            m_need_to_cancel_avcu = XFALSE;
            UCSRV_ResumeAvcu(m_avcu_context);
            break;
        case E_UC_PARSER_ACT_INVALID:
        case E_UC_PARSER_ACT_LAST:
            MS_ASSERT_ZERO("invalid action");
            break;
    }
}

const char* MSCPP::UC_PARSER_FILTER::EventsFsm_EventToString(UC_PARSER_FSM_EVENTS event)
{
    switch(event)
    {
        case E_UC_PARSER_EV_READ:
            return "E_UC_PARSER_EV_READ";
        case E_UC_PARSER_EV_READ_DONE:
            return "E_UC_PARSER_EV_READ_DONE";
        case E_UC_PARSER_EV_STALL:
            return "E_UC_PARSER_EV_STALL";
        case E_UC_PARSER_EV_RESUME:
            return "E_UC_PARSER_EV_RESUME";
        case E_UC_PARSER_EV_CANCEL:
            return "E_UC_PARSER_EV_CANCEL";
        case E_UC_PARSER_EV_LAST:
            return "E_UC_PARSER_EV_LAST";
        case E_UC_PARSER_EV_INVALID:
            return "E_UC_PARSER_EV_INVALID";
    }
    return "unknown state";
}

const char* MSCPP::UC_PARSER_FILTER::EventsFsm_StateToString(UC_PARSER_FSM_STATE state)
{
    switch(state)
    {
        case E_UC_PARSER_ST_IDLE:
            return "E_UC_PARSER_ST_IDLE";
        case E_UC_PARSER_ST_READING:
            return "E_UC_PARSER_ST_READING";
        case E_UC_PARSER_ST_READING_AND_STALLED:
            return "E_UC_PARSER_ST_READING_AND_STALLED";
        case E_UC_PARSER_ST_STALLED:
            return "E_UC_PARSER_ST_STALLED";
        case E_UC_PARSER_ST_STALLING:
            return "E_UC_PARSER_ST_STALLING";
        case E_UC_PARSER_ST_CANCELED_AND_STALLED:
            return "E_UC_PARSER_ST_CANCELED_AND_STALLED";
        case E_UC_PARSER_ST_LAST:
            return "E_UC_PARSER_ST_LAST";
        case E_UC_PARSER_ST_INVALID:
            return "E_UC_PARSER_ST_INVALID";
        case E_UC_PARSER_ST_CANCELED:
            return "E_UC_PARSER_ST_CANCELED";
    }
    return "unknown state";
}

const char* MSCPP::UC_PARSER_FILTER::EventsFsm_ActionToString(UC_PARSER_FSM_ACTION action)
{
    switch(action)
    {
        case E_UC_PARSER_ACT_AVCU_READ:
            return "E_UC_PARSER_ACT_AVCU_READ";
        case E_UC_PARSER_ACT_AVCU_STALL:
            return "E_UC_PARSER_ACT_AVCU_STALL";
        case E_UC_PARSER_ACT_AVCU_RESUME:
            return "E_UC_PARSER_ACT_AVCU_RESUME";
        case E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE:
            return "E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE";
        case E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT:
            return "E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT";
        case E_UC_PARSER_ACT_HALT_AVCU_CONTEXT:
            return "E_UC_PARSER_ACT_HALT_AVCU_CONTEXT";
        case E_UC_PARSER_ACT_INVALID:
            return "E_UC_PARSER_ACT_INVALID";
        case E_UC_PARSER_ACT_LAST:
            return "E_UC_PARSER_ACT_LAST";
    }
    return "unknown action";
}

void MSCPP::UC_PARSER_FILTER::InitFrameRateMatrixEntry(MS_FRAME_RATE *p_fr_entry, float frame_rate_val, MS_DECODER_FRAME_RATE_VALUE decoder_frame_rate)
{
    p_fr_entry->frame_rate_val = frame_rate_val;
    p_fr_entry->decoder_frame_rate = decoder_frame_rate;
}

MS_DECODER_FRAME_RATE_VALUE MSCPP::UC_PARSER_FILTER::ConvertAvcuFrameRateToMsFrameRate(float frame_rate)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertAvcuFrameRateToMsFrameRate");

    int i=0;
    float diff_to_prev=0.0, diff_to_current=0.0;
    MS_DECODER_FRAME_RATE_VALUE ret_frame_rate = E_MS_DECODER_FRAME_RATE_VALUE_INVALID;

    if(frame_rate != 0.0)
    {
        for(i=0; i<UC_PARSER_NUM_FRAME_RATE_VALUES; i++)
        {
            if(frame_rate == m_frame_rate_matrix[i].frame_rate_val)
            {
                /* accurate frame rate handling */
                ret_frame_rate = m_frame_rate_matrix[i].decoder_frame_rate;
                XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i].frame_rate_val);
                break;
            }
            else if(frame_rate < m_frame_rate_matrix[i].frame_rate_val)
            {
                /* non accurate frame rate */
                if(i == 0)
                {
                    /* frame rate smaller than first one, set as first and exit */
                    ret_frame_rate = m_frame_rate_matrix[0].decoder_frame_rate;
                    XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[0].frame_rate_val);
                    break;
                }
                else
                {
                    /* given frame rate in between two frame rates, choose nearset value */
                    diff_to_prev = (frame_rate - m_frame_rate_matrix[i-1].frame_rate_val);
                    diff_to_current = (m_frame_rate_matrix[i].frame_rate_val - frame_rate);
                    if(diff_to_prev > diff_to_current)
                    {
                        ret_frame_rate = m_frame_rate_matrix[i].decoder_frame_rate;
                        XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i].frame_rate_val);
                    }
                    else
                    {
                        ret_frame_rate = m_frame_rate_matrix[i-1].decoder_frame_rate;
                        XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i-1].frame_rate_val);
                    }
                    break;
                }
            }
            else /*if(frame_rate > m_frame_rate_matrix[i].frame_rate_val)*/
            {
                if(i == (UC_PARSER_NUM_FRAME_RATE_VALUES - 1))
                {
                    /* given frame rate is begger than bigest frame rate value, set it to bigest frame rate value */
                    ret_frame_rate = m_frame_rate_matrix[(UC_PARSER_NUM_FRAME_RATE_VALUES - 1)].decoder_frame_rate;
                    XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[(UC_PARSER_NUM_FRAME_RATE_VALUES - 1)].frame_rate_val);
                    break;
                }
            }
        }
    }
    return ret_frame_rate;
}

XBOOL MSCPP::UC_PARSER_FILTER::IsContentSecure(void *p_uc_parser)
{
    UC_PARSER_FILTER *p_this = (UC_PARSER_FILTER *)p_uc_parser;

    return IS_SECURE(p_this->p_m_item);
}

AVCU_API_ES_PARAMS *MSCPP::UC_PARSER_FILTER::GetEsParams(void *p_uc_parser,AVCU_API_STREAM_ID stream_id)
{
    UC_PARSER_FILTER *p_this = (UC_PARSER_FILTER *)p_uc_parser;

    return p_this->FindAvcuStreamById(stream_id);
}

extern "C"
{
    XBOOL UCPARSER_IsContentSecure(void *p_uc_parser)
    {
        return MSCPP::UC_PARSER_FILTER::IsContentSecure(p_uc_parser);
    }

    AVCU_API_ES_PARAMS *UCPARSER_GetEsParams(void *p_uc_parser,AVCU_API_STREAM_ID stream_id)
    {
        return MSCPP::UC_PARSER_FILTER::GetEsParams(p_uc_parser,stream_id);
    }
}
