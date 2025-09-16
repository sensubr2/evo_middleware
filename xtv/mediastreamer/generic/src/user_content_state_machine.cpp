/*****************************************************************************  \
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: USER_CONTENT_STATE_MACHINE will handle the state machine for
            te transition controller in user content chain.

\*****************************************************************************/

extern "C"
{
#include "ms_xdebug.h"
}
#include "memory_mgr.hpp"
#include "item.hpp"
#include "ms.h"
#include "filter.hpp"
#include "buffer_pump.hpp"
#include "decoder_writer.hpp"
#include "uc_parser.hpp"
#include "user_content_state_machine.hpp"
#include "user_content_transition_controller.hpp"

#define MAX_REF_POS_CACHING_LATENCY_IN_MSEC 1000

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USER_CONTENT_STATE_MACHINE_FILE_ID, "USER_CONTENT_STATE_MACHINE_ID");

USER_CONTENT_STATE_MACHINE::USER_CONTENT_STATE_MACHINE()
{

    XDEBUG_DEFINE_FUNC_INFO("CTOR");
    XDEBUG_TRACE1_0("CTOR - IN");
}

void USER_CONTENT_STATE_MACHINE::initialize(ITEM                                            *p_item,
                           BUFFERPUMP_FILTER                               *p_buffer_pump,
                           DECODER_WRITER_FILTER                           *p_decoder_writer,
                           UC_PARSER_FILTER                                *p_uc_parser,
                           STATE_MACHINE_TYPE                            state_machine_type,
                           void                                            *p_user_data,
                           USER_CONTENT_STATE_MACHINE_STEP_DONE_CALLBACK   p_callback)

{
    XDEBUG_DEFINE_FUNC_INFO("initialize");
    XDEBUG_TRACE1_0("IN");

    m_p_item=p_item;
    m_buffer_pump=p_buffer_pump;
    m_decoder_writer=p_decoder_writer;
    m_uc_parser=p_uc_parser;
    m_state_machine_type=state_machine_type;
    m_p_user_data=p_user_data;
    m_step_done_callback=p_callback;
    m_current_state=E_UC_TRANS_ST_IDLE;
    m_is_main = XFALSE;
    m_calculated_position = ms_zero64;
    m_was_position_calculated = XFALSE;
    m_was_buffer_pump_started = XFALSE;
#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
    m_ref_play_pos_updated = XFALSE;
    m_ref_play_pos = ms_zero64;
#endif
}

USER_CONTENT_STATE_MACHINE::~USER_CONTENT_STATE_MACHINE()
{
    XDEBUG_DEFINE_FUNC_INFO("~USER_CONTENT_STATE_MACHINE");
    XDEBUG_TRACE1_0("IN");
    /* Release
       MEMORY_MGR_free(this); */
}

void USER_CONTENT_STATE_MACHINE::updateIsMain(XBOOL is_main)
{
    m_is_main = is_main;
}

void USER_CONTENT_STATE_MACHINE::DoTransition(UC_TRANSITION_DATA          *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("DoTransition");

    /*state must be E_UC_TRANS_ST_NOT_WORKING otherwise it means that we are in the
      middle of another chain, what's not suppose to happen*/
    MS_ASSERT(m_current_state==E_UC_TRANS_ST_IDLE);

    m_requested_transition_data=*p_data;

    switch(m_requested_transition_data.transition)
    {
        case E_TRANSITION_TYPE_SET_SPEED:
        case E_TRANSITION_TYPE_SET_POSITION:
            PrepareRestart();
        break;

        case E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM:
            PrepareRefreshStream();
            break;

        case E_TRANSITION_TYPE_STOP:
            PrepareStop();
            break;

        case E_TRANSITION_TYPE_START:
            PrepareStart();
            break;

        case E_TRANSITION_TYPE_GET_POSITION:
            PrepareGetPosition();
            break;

        case E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING:
            PrepareSetSpeedWithoutStopping();
            break;
        case E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY:
            PreapreSetInitialStrategy();
            m_calculated_position = p_data->position;
            break;
        default:
            MS_ASSERT_ZERO("transition not supported");
            break;
    }

    /*we start the transition by doing the next step*/
    DoNextStep();
}

void USER_CONTENT_STATE_MACHINE::DoNextStep()
{
    XDEBUG_DEFINE_FUNC_INFO("DoNextStep");

    XDEBUG_TRACE1_1("about to do step: %s", TranslateStepToString(m_current_state));

    switch(m_current_state)
    {
        case E_UC_TRANS_ST_GET_POSITION:
            HandleGetPosition();
            break;
        case E_UC_TRANS_ST_HALT_PUMPING:
            HandleHaltPumping();
            break;
        case E_UC_TRANS_ST_HALT_BUFFERING:
            HandleHaltBuffering();
            break;
        case E_UC_TRANS_ST_STOP_DECODER:
            HandleStopDecoder();
            break;
        case E_UC_TRANS_ST_FLUSH_DECODER:
            HandleFlushDecoder();
            break;
        case E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY:
            HandleSetUcParserStrategy();
            break;
        case E_UC_TRANS_ST_SET_STREAMING_STATUS:
            HandleSetStreamingStatus();
            break;
        case E_UC_TRANS_ST_RESUME_BUFFERING:
            HandleResumeBuffering();
            break;
        case E_UC_TRANS_ST_RESUME_PUMPING:
            HandleResumePumping();
            break;
        case E_UC_TRANS_ST_IDLE:
        case E_UC_TRANS_ST_INVALID:
        default:
            XDEBUG_ERR1_0("can't call to DoNextStep before initializing the chain.");
            MS_ASSERT_ZERO("need to initialize the state machine before calling to DoNextStep");
            break;
    }
}

void USER_CONTENT_STATE_MACHINE::GetPositionCallback(
    void                *p_user_data,
    XBOOL                    has_advanced,
    FILTER_GET_POSITION_DATA     data,
    MS_STATUS                ms_status)
{
    ((USER_CONTENT_STATE_MACHINE*)p_user_data)->HandleGetPositionCallback(has_advanced, &data, ms_status);
}

void USER_CONTENT_STATE_MACHINE::HandleGetPositionCallback(
    XBOOL                    has_advanced,
    FILTER_GET_POSITION_DATA     *p_data,
    MS_STATUS                ms_status)
{
    CalculatePositionToBeSet(p_data , has_advanced);

    NotifyTransitionControlerOfStepCompleted();
}

void USER_CONTENT_STATE_MACHINE::BufferPumpJobComplete(void           *p_user_data,
                                  MS_STATUS      ms_status)
{
    ((USER_CONTENT_STATE_MACHINE*)p_user_data)->NotifyTransitionControlerOfStepCompleted();
}

void USER_CONTENT_STATE_MACHINE::NotifyTransitionControlerOfStepCompleted()
{
    USER_CONTENT_CALLBACK_DATA data= {};

    data.state_machine_type = m_state_machine_type;

    data.is_finished = XFALSE;

    if(m_current_state == m_end_state)
    {
        if(m_was_position_calculated == XTRUE)
        {
            data.position = m_calculated_position;
            data.is_position_valid = XTRUE;
            m_was_position_calculated = XFALSE;
        }
        data.speed=m_requested_transition_data.requested_speed;

        data.is_finished=XTRUE;

        data.component_type = m_requested_transition_data.comp_type;

        m_current_state=E_UC_TRANS_ST_IDLE;
    }

    m_step_done_callback(m_p_user_data,&data);
}

/* ********************* PRIVATE ***********************/

void USER_CONTENT_STATE_MACHINE::PrepareRestart()
{
    m_current_state=E_UC_TRANS_ST_GET_POSITION;
    m_end_state=E_UC_TRANS_ST_IDLE;
}

void USER_CONTENT_STATE_MACHINE::PrepareStop()
{
    m_current_state=E_UC_TRANS_ST_GET_POSITION;
    m_end_state=E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY;
}

void USER_CONTENT_STATE_MACHINE::PrepareStart()
{
    m_current_state=E_UC_TRANS_ST_RESUME_BUFFERING;
    m_end_state=E_UC_TRANS_ST_IDLE;
}

void USER_CONTENT_STATE_MACHINE::PrepareSetSpeedWithoutStopping()
{
    m_current_state=E_UC_TRANS_ST_SET_STREAMING_STATUS;
    m_end_state=E_UC_TRANS_ST_RESUME_BUFFERING;
}

void USER_CONTENT_STATE_MACHINE::PreapreSetInitialStrategy()
{
    m_current_state=E_UC_TRANS_ST_STOP_DECODER;
    m_end_state=E_UC_TRANS_ST_SET_STREAMING_STATUS;
}

void USER_CONTENT_STATE_MACHINE::PrepareGetPosition()
{
    m_current_state=E_UC_TRANS_ST_GET_POSITION;
    m_end_state=E_UC_TRANS_ST_HALT_PUMPING;
}

void USER_CONTENT_STATE_MACHINE::PrepareRefreshStream()
{
    m_current_state=E_UC_TRANS_ST_HALT_PUMPING;
    m_end_state=E_UC_TRANS_ST_IDLE;
}

XBOOL USER_CONTENT_STATE_MACHINE::IsSmoothSpeedChange()
{
    XDEBUG_DEFINE_FUNC_INFO("IsSmoothSpeedChange");

    XBOOL is_smooth_speed_change = XFALSE;

    if(m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_SPEED)
    {
        UC_PLAY_STRATEGY current_strategy = m_uc_parser->GetCurrentPlayStrategy();
        UC_PLAY_STRATEGY new_strategy = m_requested_transition_data.strategy;

        if(
            /* Play to Pause */
            ((current_strategy == E_UC_PLAY_STRATEGY_SMOOTH && new_strategy == E_UC_PLAY_STRATEGY_PAUSED) ||
            /* Pause to Pause */
            (current_strategy == E_UC_PLAY_STRATEGY_PAUSED && new_strategy == E_UC_PLAY_STRATEGY_PAUSED) ||
            /* Play to Play */
            (current_strategy == E_UC_PLAY_STRATEGY_SMOOTH && new_strategy == E_UC_PLAY_STRATEGY_SMOOTH) ||
            /* Pause to Play */
            (new_strategy == E_UC_PLAY_STRATEGY_SMOOTH && current_strategy == E_UC_PLAY_STRATEGY_PAUSED)) )
        {
            is_smooth_speed_change = XTRUE;
        }
    }

    return is_smooth_speed_change;
}

void USER_CONTENT_STATE_MACHINE::HandleGetPosition()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetPosition");
    m_current_state=E_UC_TRANS_ST_HALT_PUMPING;

    /* if this is not set position or the ref point we need to set the position from is not the start and this is the
       main chain then we query the curent position first so we can set the uc_parser later with the right position*/
    if(m_is_main)
    {
        if ((m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_POSITION) &&
           (m_requested_transition_data.ref_point == MS_REF_POINT_START))
        {
            m_calculated_position = m_requested_transition_data.position;
            m_was_position_calculated = XTRUE;
            NotifyTransitionControlerOfStepCompleted();
        }
        else if((m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_SPEED) &&
            (m_p_item->IsAtEdgeOfFile() && m_p_item->IsBeginningOfFile()))
        {
            /* if we rewind to the beggining of the file we don't want to get the pts from the decoder we want to start from 0*/
            m_calculated_position = ms_zero64;
            m_was_position_calculated = XTRUE;
            NotifyTransitionControlerOfStepCompleted();
        }
        else
        {
            XDEBUG_TRACE1_2("speed = %d, strategy = %d", m_requested_transition_data.requested_speed, m_requested_transition_data.strategy);

            GET_POSITION_METHOD method = E_GET_POS_METHOD_DISPLAYED_PTS; /* Use decoder PTS by default */

            if (m_uc_parser->GetCurrentPlayStrategy() == E_UC_PLAY_STRATEGY_I_FRAME)
            {
                method = E_GET_POS_METHOD_LAST_WRITTEN_PTS;
            }
            else
            {
                if(m_requested_transition_data.requested_speed < 0)
                {
                    method = E_GET_POS_METHOD_INJECTED_CHUNK_TIME;
                }
            }

            if (m_p_item->IsUserContentAbr() == XFALSE)
            {
                m_decoder_writer->GetPosition(method, GetPositionCallback, this);
            }else{
                if (ITEM::UserContentGetPositionFromABRC == XTRUE){
                    if(m_p_item->GetParams()->source.user_content_src.content_type==AVCU_API_ABR_ASSET_TYPE_LIVE){
                        m_uc_parser->GetPosition(AVCU_API_POSITION_START_POINT,GetPositionCallback,this);
                    } else {
                        m_uc_parser->GetPosition(AVCU_API_POSITION_REVIEW_BUFFER_START,GetPositionCallback,this);
                    }
                }else{
                    m_decoder_writer->GetPosition(method, GetPositionCallback, this);
                }
            }
        }
    }
    else
    {
        NotifyTransitionControlerOfStepCompleted();
    }
}

void USER_CONTENT_STATE_MACHINE::HandleHaltPumping()
{
    m_current_state=E_UC_TRANS_ST_HALT_BUFFERING;

    m_buffer_pump->ControlPumping(XFALSE ,BufferPumpJobComplete, this);
    m_was_buffer_pump_started = XFALSE;
}

void USER_CONTENT_STATE_MACHINE::HandleHaltBuffering()
{
    m_current_state=E_UC_TRANS_ST_STOP_DECODER;
    m_buffer_pump->ControlBuffering(XFALSE , BufferPumpJobComplete, this);
}

void USER_CONTENT_STATE_MACHINE::HandleStopDecoder()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopDecoder");
    m_current_state=E_UC_TRANS_ST_FLUSH_DECODER;
    if((m_requested_transition_data.transition == E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM) &&
        (m_requested_transition_data.comp_type == MS_COMPONENT_SUBTITLES))
    {
        if(m_requested_transition_data.transition_stream == TRANSITION_STREAM_SUBTITLES)
        {
            m_decoder_writer->SetSpeed(0,0);
        }
        else
        {
            XDEBUG_TRACE1_1("NOT stopping %d decoder for subs refresh ",m_requested_transition_data.transition_stream);
        }
    }
    else
    {
        /* If we're pausing / resuming the chain rather than stopping it completely
         * we don't want to flush the decoder buffers. */
        if (IsSmoothSpeedChange())
        {
            /* Skip over flushing the buffers for SET_SPEED when it is a smooth transition */
            m_current_state=E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY;
        }
        else
        {
            m_current_state=E_UC_TRANS_ST_FLUSH_DECODER;
        }
        m_decoder_writer->SetSpeed(0,0);
    }

    /* TBD: should be asynchronous */
    NotifyTransitionControlerOfStepCompleted();
}

void USER_CONTENT_STATE_MACHINE::HandleFlushDecoder()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushDecoder");

    m_current_state=E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY;

    if(m_requested_transition_data.transition == E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM)
    {
        XDEBUG_TRACE1_2("E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM - transition_stream %d for comp_type %d",
                        m_requested_transition_data.transition_stream,m_requested_transition_data.comp_type);
        if((m_requested_transition_data.comp_type == MS_COMPONENT_AUDIO) &&
            (m_requested_transition_data.transition_stream == TRANSITION_STREAM_AUDIO))
        {
            m_buffer_pump->SetRefreshStreamFlag();
            XDEBUG_TRACE1_0("Flush data for audio and set async flag");
            m_buffer_pump->EmptyBuffers(XTRUE,BufferPumpJobComplete, this);
            m_buffer_pump->ResetBufferPumpChangeInPeriodFlag();
        }
        else if((m_requested_transition_data.comp_type == MS_COMPONENT_SUBTITLES) &&
                (m_requested_transition_data.transition_stream == TRANSITION_STREAM_SUBTITLES))
        {
            XBOOL cop_state = (XBOOL)(m_buffer_pump->IsPumpingStateSetToChangeInPeriod() || m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod() || m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod());

            XDEBUG_TRACE1_9("[multiperiod_dbg] Before ClearSegmentPeriodInfo comp_type=%d m_state_machine_type=%d strategy=%d transition=%d currentstate=%d cop_state=%u [s=%u v=%u a=%u]",
                            m_requested_transition_data.comp_type , m_state_machine_type , m_requested_transition_data.strategy , m_requested_transition_data.transition , m_current_state,cop_state,
                            m_buffer_pump->IsPumpingStateSetToChangeInPeriod() , m_p_item->m_p_vid_buffer_pump->IsPumpingStateSetToChangeInPeriod() , m_p_item->m_p_aud_buffer_pump->IsPumpingStateSetToChangeInPeriod());

            if(cop_state == XTRUE)
            {
                /* Its added to clear subtitle related period_info, When subtitle
                 * language change triggered.
                */
                m_uc_parser->ClearSegmentPeriodInfo(UC_STREAM_SUBTITLES);
            }
            XDEBUG_TRACE1_0("Flush data for subs ");
            m_buffer_pump->EmptyBuffers(XTRUE,BufferPumpJobComplete, this);
            m_buffer_pump->ResetBufferPumpChangeInPeriodFlag();
        }
        else
        {
            BufferPumpJobComplete(this,MS_STATUS_OK);
        }
    }
    else
    {
        m_buffer_pump->EmptyBuffers(XTRUE,BufferPumpJobComplete, this);
#ifdef MS_ENABLE_MPEG_DASH

        m_buffer_pump->ResetBufferPumpChangeInPeriodFlag();
        /* Clear Period info of all comp, when flushing in case of seek or speed
         * So that false change of period won't be triggered.
         */
        if(m_state_machine_type == E_STATE_MACHINE_TYPE_VIDEO)
        {
            m_uc_parser->ClearSegmentPeriodInfo(UC_STREAM_MAX);
        }
#endif
    }

#ifdef MS_ENABLE_MPEG_DASH
    if(m_state_machine_type == E_STATE_MACHINE_TYPE_SUBTITLES)
    {
        m_uc_parser->ClearSegmentTimelineCache();
    }
    if(m_state_machine_type == E_STATE_MACHINE_TYPE_VIDEO)
    {
        m_uc_parser->ClearStreamProfileInfoCache();
    }
#endif

    /* Till the time ABR delivers, as buffers are flushed
     * it will be sensible maintain both decoded PTS and downloaded PTS at same level
     */
    if(m_requested_transition_data.strategy == E_UC_PLAY_STRATEGY_I_FRAME)
    {
        if ((m_uc_parser->GetCurrentPlayStrategy() == E_UC_PLAY_STRATEGY_SMOOTH) ||
            (m_uc_parser->GetCurrentPlayStrategy() == E_UC_PLAY_STRATEGY_PAUSED))
        {
#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
            XI64 pos_msec64;
            XLONG reference_high = 0;
            XULONG reference_low = 0;
            XLONG calculated_high = 0;
            XULONG calculated_low = 0;

            XI64GetLong(&m_calculated_position, &calculated_high, &calculated_low);
            XI64GetLong(&m_ref_play_pos, &reference_high, &reference_low);

            calculated_low+= reference_low;
            XI64SetLong(&pos_msec64, calculated_high, calculated_low);

            m_decoder_writer->SetLastWrittenPts(pos_msec64);
#else
            m_decoder_writer->SetLastWrittenPts(m_calculated_position);
#endif
        }
    }
}

XI64 USER_CONTENT_STATE_MACHINE::SmoothIFrameTransPosOffset()
{
    XLONG  high = 0;
    XULONG time_in_milli = 0;
    XI64   trans_pos_offset;

    XI64GetLong(&m_calculated_position, &high, &time_in_milli);

    if ((m_requested_transition_data.strategy == E_UC_PLAY_STRATEGY_SMOOTH) ||
        (m_requested_transition_data.strategy == E_UC_PLAY_STRATEGY_PAUSED))
    {
        if(m_uc_parser->GetCurrentPlayStrategy() == E_UC_PLAY_STRATEGY_I_FRAME)
        {
            switch(m_uc_parser->GetCurrentTrickSpeed())
            {
                case 64000:
                case 16000:
                case 4000:
                case 2000:
                    time_in_milli += 4000;
                    break;
                default:
                    break;
            }
        }
    }

    XI64SetLong(&trans_pos_offset, high, time_in_milli);

    return trans_pos_offset;
}

void USER_CONTENT_STATE_MACHINE::HandleSetUcParserStrategy()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetUcParserStrategy");

#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
    XLONG reference_high = 0;
    XULONG reference_low = 0;
    XLONG   seek_high = 0;
    XULONG seek_low = 0;
#endif
    XBOOL is_playback_direction_forward = XTRUE; /* default is forward, will be set to false later on if needed */
    XI64  seek_position;
    XBOOL is_smooth_speed_change = XFALSE;

    m_current_state = E_UC_TRANS_ST_SET_STREAMING_STATUS;

    /* if this is the main chain then we need to set the uc_parser and update the EOF flags in item*/
    if(m_is_main)
    {
        UpdateEofStatus();

        XDEBUG_TRACE1_0("setting initial position and strategy in uc_parser");
        if(((m_requested_transition_data.strategy  != E_UC_PLAY_STRATEGY_SMOOTH) &&
             (m_requested_transition_data.strategy != E_UC_PLAY_STRATEGY_PAUSED))
             && (m_requested_transition_data.gap_duration < 0))
        {
            /* playback direction is backward - required for seeking to prev key for requested position*/
            is_playback_direction_forward = XFALSE;
        }

        if((m_requested_transition_data.transition == E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM) &&
           (m_requested_transition_data.comp_type == MS_COMPONENT_SUBTITLES))
        {
            XDEBUG_TRACE1_2("refresh the component in uc_parser with stream=%d pid=%d ",m_requested_transition_data.comp_type,m_requested_transition_data.pid);
            m_uc_parser->RefreshComponent(m_requested_transition_data.comp_type,m_requested_transition_data.pid);
        }
        else
        {
            /* If we are doing a smooth transition strategy on SET_SPEED
             * ((PAUSED<->SMOOTH), or (PAUSED<->PAUSED), or (SMOOTH<->SMOOTH)),
             * we do not need to flush the decoder buffers, and do not need to set the position.
             * Setting the position will result in a SEEK being performed, which is
             * not necessary when pausing / resuming.
             * IsSmoothSpeedChange() will determine this.
             */
            is_smooth_speed_change = IsSmoothSpeedChange();
            if(is_smooth_speed_change == XTRUE)
            {
                /* Will come here only when operation is E_TRANSITION_TYPE_SET_SPEED and transition is smooth */
                XDEBUG_TRACE1_1("Skipping SetInitialPosition for transition to / from PAUSED (requested=%u)", m_requested_transition_data.strategy);
            }
            else
            {
                seek_position = m_calculated_position;
#ifdef IFRAME_TRICK_BUG_WRONGPTS
                seek_position = SmoothIFrameTransPosOffset();
#endif
                m_uc_parser->SetInitialPosition(seek_position, is_playback_direction_forward);
#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
                // check if it is play from start. If yes, then don't updating seek_position.
                // As our reference play position is non zero due to latency in caching first frame positon,
                // adding reference position to seek poistion is resulting in streaming of video from non zero position.
                if ((m_requested_transition_data.transition != E_TRANSITION_TYPE_SET_POSITION) ||
                    (!XI64Equal0(&seek_position)))
                {
                   XI64GetLong(&m_ref_play_pos, &reference_high, &reference_low);
                   XI64GetLong(&seek_position, &seek_high, &seek_low);
                   seek_low+= reference_low;
                   XI64SetLong(&seek_position, seek_high, seek_low);
                }
#endif
                m_uc_parser->ConfigurePlayStrategy(m_requested_transition_data.strategy,
                                             m_requested_transition_data.chunk_duration,
                                             m_requested_transition_data.gap_duration,
                                             seek_position,
                                             m_requested_transition_data.requested_speed,
                                             is_smooth_speed_change);
            }
        }
    }
    NotifyTransitionControlerOfStepCompleted();
}

void USER_CONTENT_STATE_MACHINE::HandleSetStreamingStatus()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetStreamingStatus");
    m_current_state = E_UC_TRANS_ST_RESUME_BUFFERING;
    if(m_is_main)
    {
        if((m_requested_transition_data.transition == E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM) &&
            (m_requested_transition_data.comp_type == MS_COMPONENT_SUBTITLES))
        {
            XDEBUG_TRACE1_0("no need of pausing abr for subtitle refresh");
        }
        else
        {
            if(m_requested_transition_data.requested_speed == 0)
            {
                m_uc_parser->SetIsStreaming(XFALSE);
            }
            else
            {
                m_uc_parser->SetIsStreaming(XTRUE);
            }
        }
    }
    NotifyTransitionControlerOfStepCompleted();
}

void USER_CONTENT_STATE_MACHINE::HandleResumeBuffering()
{
    m_current_state=E_UC_TRANS_ST_RESUME_PUMPING;
    m_buffer_pump->ControlBuffering(XTRUE , BufferPumpJobComplete ,this);
}

void USER_CONTENT_STATE_MACHINE::HandleResumePumping()
{
    m_current_state=E_UC_TRANS_ST_IDLE;
    m_decoder_writer->ResetStepFsm();
    XDEBUG_DEFINE_FUNC_INFO("HandleResumePumping");

    if(m_buffer_pump->IsPumpingFSMHalted() == XTRUE)
    {
        XDEBUG_TRACE1_0("Resume pumping requested while halted");
        m_buffer_pump->ControlPumping(XTRUE , BufferPumpJobComplete, this);
    }
    /* If speed is 0, go straight to IDLE state as we don't
     * want to be pumping data with the decoders stopped. */
    else if (m_requested_transition_data.requested_speed == 0)
    {
        XDEBUG_TRACE1_0("Resume pumping requested with speed==0");

        NotifyTransitionControlerOfStepCompleted();
    }
    else
    {
        XDEBUG_TRACE1_0("Resume pumping requested");
        if(m_was_buffer_pump_started == XFALSE)
        {
            m_buffer_pump->ControlPumping(XTRUE , BufferPumpJobComplete, this);
            m_was_buffer_pump_started = XTRUE;
        }
        else
        {
            XDEBUG_TRACE1_0("Resume pumping requested while pumping started, ignoring request");
            NotifyTransitionControlerOfStepCompleted();
        }
    }
}

void USER_CONTENT_STATE_MACHINE::CalculatePositionToBeSet(FILTER_GET_POSITION_DATA *p_data, XBOOL has_advanced)
{

    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_STATE_MACHINE::CalculatePositionToBeSet");
    XI64 time_in_milli64;
    XULONG time_in_milli = 0;
    uint64_t pts_in_64 = 0;
#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
    XLONG reference_high = 0;
    XULONG reference_low = 0;
    XLONG calculated_high = 0;
    XULONG calculated_low = 0;
#endif
    XDEBUG_TRACE1_1("Get Position with PTS %d.", MSUTILS::XI64Low(&(*p_data).u.pts));

    /* has advance will be false if the PTS returned from the decoder is invalid.
       this can happen after flushing the decoders' buffers, and before the next
       frame was presented.
       @note in audio only stream, the PTS is taken from the clock sync STC value, rather
       than the decoder. Since the clock sync STC value is not being restarted at flush,
       This may cause sync problems between SetPosition / GetPosition on such streams.
       The solution might be:
       1. add GetPTS API to Audio decoder in CDI.
       2. not to work with clock sync STC at audio only (e.g. use timers). */
    if(has_advanced == XFALSE)
    {
        XDEBUG_WARN1_0("Has advanced is false.");
        time_in_milli64 = m_calculated_position;
    }
    else
    {
        /* convert the PTS to time. time is in MILL so need to devide in 90 */
        if((*p_data).type==E_FILTER_GET_POSITION_DATA_TYPE_TIME)
        {
            time_in_milli = MSUTILS::XI64Low(&(*p_data).u.time);
        }
        else
        {
            /* convert the PTS to time. time is in MILL so need to devide in 90 */
            pts_in_64 = (uint64_t)((uint64_t)MSUTILS::XI64Hi(&(*p_data).u.pts) << 32 | MSUTILS::XI64Low(&(*p_data).u.pts));
            time_in_milli = (uint32_t)(pts_in_64 / PTS_FREQUENCY_IN_MILLI);
        }
        XI64SetLong(&time_in_milli64, 0 , time_in_milli);

#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
      /* Problem: For CDVR, content is encoded with LIVE PTS. During trick modes, MS is using last displayed PTS as position seek position.
         Since PTS is of LIVE, seek position is going out of the content duration and trick modes are not working.
         Adressed the issue by setting the reference play position and using the same for position calculation.
      */
       if (!m_ref_play_pos_updated)
       {
           m_ref_play_pos = time_in_milli64;
           m_ref_play_pos_updated = XTRUE;

           XI64GetLong(&m_calculated_position, &calculated_high, &calculated_low);
           /* In playback from last viewed position, re-calculate the reference play position
              by subtracting the last viewed position*/
           if (calculated_low)
           {
               XI64GetLong(&m_ref_play_pos, &reference_high, &reference_low);
               reference_low-= calculated_low;
               XI64SetLong(&m_ref_play_pos, reference_high , reference_low);
           }
       }
#endif
    }
    if(m_requested_transition_data.ref_point == MS_REF_POINT_CURRENT
       && m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_POSITION)
    {
        /* add requested time to current time, in order to get
           absolute time */
        XDEBUG_TRACE1_2("current time %lu, shifted by %lu time_in_milli",
                            time_in_milli,
                            MSUTILS::XI64Low(&m_requested_transition_data.position));
        XI64Add(&time_in_milli64,
                    &time_in_milli64,
                    &m_requested_transition_data.position);
    }

    m_calculated_position = time_in_milli64;
#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
    if(has_advanced == XTRUE)
    {
        XI64GetLong(&m_calculated_position, &calculated_high, &calculated_low);
        XI64GetLong(&m_ref_play_pos, &reference_high, &reference_low);
        if (calculated_low >= reference_low)
        {
            calculated_low-= reference_low;
            XI64SetLong(&m_calculated_position, calculated_high , calculated_low);
        }
        /* NOTE:: This is the case where first frame presentation event
           came after 1000 msecs. So BOF frame will always be less than
           reference frame.
         */
        else if ((reference_low - calculated_low) <= MAX_REF_POS_CACHING_LATENCY_IN_MSEC)
        {
            calculated_low = 0;
            XI64SetLong(&m_calculated_position, calculated_high , calculated_low);
        }
    }
#endif
    m_was_position_calculated = XTRUE;
}

/*===========================================================================*/
void USER_CONTENT_STATE_MACHINE::UpdateEofStatus()
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateEofStatus");

    if (m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_SPEED
    || m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING
      || m_requested_transition_data.transition == E_TRANSITION_TYPE_START)
    {
        /* KTAL: if speed is not 0, need to lower the EOF flag.
              if the play direction did not change, then the chain
              shall raise EOF again. */
        if ((m_requested_transition_data.decoder_speed != 0) &&
            (m_p_item->IsAtEdgeOfFile()))
        {
            XDEBUG_TRACE1_1("Lower EOF flag, speed=%d.", m_requested_transition_data.decoder_speed);
            m_p_item->SetEofStatus(XFALSE, XFALSE);
        }
    }
    else if (m_requested_transition_data.transition == E_TRANSITION_TYPE_SET_POSITION)
    {
        /* Remove EOF flag if:
              1. Position is current + non zero (if zero, we are at the same place as before..).
                    Position is EOF/BOF + offset is not zero.
                2. EOF was set. */
        if ((!XI64Equal0(&m_calculated_position)) &&
            (m_p_item->IsAtEdgeOfFile()))
        {
            XDEBUG_TRACE1_3("Lower EOF flag, pos.ref=%d, time=[%ld, %lu].",
                    m_requested_transition_data.ref_point,
                    MSUTILS::XI64Hi(&m_calculated_position),
                    MSUTILS::XI64Low(&m_calculated_position));
            m_p_item->SetEofStatus(XFALSE, XFALSE);
        }
    }
}

const char* USER_CONTENT_STATE_MACHINE::TranslateStepToString(E_UC_TRANS_ST_TYPE step)
{
    switch(step)
    {
        case E_UC_TRANS_ST_GET_POSITION:
            return "E_UC_TRANS_ST_GET_POSITION";
        case E_UC_TRANS_ST_HALT_PUMPING:
            return "E_UC_TRANS_ST_HALT_PUMPING";
        case E_UC_TRANS_ST_HALT_BUFFERING:
            return "E_UC_TRANS_ST_HALT_BUFFERING";
        case E_UC_TRANS_ST_STOP_DECODER:
            return "E_UC_TRANS_ST_STOP_DECODER";
        case E_UC_TRANS_ST_FLUSH_DECODER:
            return "E_UC_TRANS_ST_FLUSH_DECODER";
        case E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY:
            return "E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY";
        case E_UC_TRANS_ST_RESUME_BUFFERING:
            return "E_UC_TRANS_ST_RESUME_BUFFERING";
        case E_UC_TRANS_ST_RESUME_PUMPING:
            return "E_UC_TRANS_ST_RESUME_PUMPING";
        case E_UC_TRANS_ST_IDLE:
            return "E_UC_TRANS_ST_IDLE";
        case E_UC_TRANS_ST_SET_STREAMING_STATUS:
            return "E_UC_TRANS_ST_SET_STREAMING_STATUS";
        case E_UC_TRANS_ST_INVALID:
        default:
            return "invalid step";
    }

    return "unknown step";
}