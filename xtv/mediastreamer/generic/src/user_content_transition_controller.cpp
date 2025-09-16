/*****************************************************************************  \
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: USER_CONTENT_TRANSITION_CONTROLLER will handle transitions in  
            user content chain. 

\*****************************************************************************/

extern "C"
{
#include "ms_xdebug.h"
#include "config_mgr.h"
};

#include "memory_mgr.hpp"
#include "item.hpp"
#include "filter.hpp"
#include "buffer_pump.hpp"
#include "decoder_writer.hpp"
#include "user_content_transition_controller.hpp"
#include "user_content_state_machine.hpp"
#include "uc_parser.hpp"

using namespace MSCPP;

XLONG USER_CONTENT_TRANSITION_CONTROLLER::trick_decoder_speed;


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USER_CONTENT_TRANSCONT_FILE_ID, "USER_CONTENT_TRNASCONT_ID");

/*****************************************************************************\
  \Definition
\*****************************************************************************/
/* #define ENABLE_I_TMS */

#define UC_I_FRAMES_MAX_FPS 1
#define UC_I_FRAMES_MODE_DECODER_SPEED 40
#define UC_I_FRAMES_MODE_MIN_FRAMES_TO_READ 3

/* Modified wait timeout value from 1 second to 0 since it is causing No AV in
 * Browser VOD content playback. If new frame is not presented within 1 sec,
 * current PTS is coming as 0, so application progress bar (position) is not
 * updated and stops the playback and no AV. this patch commit id is
 * https://gerrit-bgl01.synamedia.com/#/c/66292/ which has to be enhanced to
 * handle all the Evoconnect and evolution scenario. At present modified this
 * value to fix browser issue.*/
#define UC_FRAME_PRESENTED_TIMEOUT_MILLI 0U

/*****************************************************************************\
\ function implementation
\*****************************************************************************/

/*===========================================================================*/
USER_CONTENT_TRANSITION_CONTROLLER::USER_CONTENT_TRANSITION_CONTROLLER(   
    ITEM                *p_item,
    UC_PARSER_FILTER                  *p_uc_parser,
    BUFFERPUMP_FILTER           *p_vid_buffer_pump,
    BUFFERPUMP_FILTER           *p_aud_buffer_pump,
    BUFFERPUMP_FILTER           *p_sub_buffer_pump,
    DECODER_WRITER_FILTER       *p_vid_decoder_writer,
    DECODER_WRITER_FILTER       *p_aud_decoder_writer,
    DECODER_WRITER_FILTER       *p_sub_decoder_writer)
    : m_p_item(p_item),
      m_last_saved_position(INVALID_SAVED_POSITION),
      m_last_saved_time(INVALID_SAVED_TIME)
{
    XDEBUG_DEFINE_FUNC_INFO("CTOR");
    XDEBUG_TRACE1_1("CTOR is called , item = %#p", p_item);

    m_state_machines[E_INDEX_VIDEO_CHAIN].state_machine.initialize(p_item,
                                   p_vid_buffer_pump,
                                   p_vid_decoder_writer,
                                   p_uc_parser,
                                   E_STATE_MACHINE_TYPE_VIDEO,
                                   this,
                                   DoNextStepCallback);

    m_state_machines[E_INDEX_AUDIO_CHAIN].state_machine.initialize(p_item,
                                   p_aud_buffer_pump,
                                   p_aud_decoder_writer,
                                   p_uc_parser,
                                   E_STATE_MACHINE_TYPE_AUDIO,
                                   this,
                                   DoNextStepCallback);


    m_state_machines[E_INDEX_SUBTITLES_CHAIN].state_machine.initialize(p_item,
                                    p_sub_buffer_pump,
                                    p_sub_decoder_writer,
                                    p_uc_parser,
                                    E_STATE_MACHINE_TYPE_SUBTITLES,
                                    this,
                                    DoNextStepCallback);

    for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
    {
        m_state_machines[i].is_working              = XFALSE;
        m_state_machines[i].is_active               = XFALSE;
        m_state_machines[i].has_finished_transition = XFALSE;
    }

    m_p_vid_decoder_writer = p_vid_decoder_writer;
    m_p_aud_decoder_writer = p_aud_decoder_writer;
    m_p_sub_decoder_writer = p_sub_decoder_writer;
    m_frame_presented_notify_to_client = false;

    m_current_speed = 0;
    m_transition_type_working = E_TRANSITION_TYPE_NONE;

    /* Initialise array of queued transitions */
    for (uint32_t i = 0UL; i < MAX_QUEUED_TRANSITIONS; i++)
    {
        m_queued_transitions[i].transition = E_TRANSITION_TYPE_NONE;
    }
    m_pending_speed.requested_speed = INVALID_PENDING_SPEED;
    // initialize m_frame_presented_arrived to false
    m_frame_presented_arrived = false;
}

/*===========================================================================*/
USER_CONTENT_TRANSITION_CONTROLLER::~USER_CONTENT_TRANSITION_CONTROLLER()
{
    XDEBUG_DEFINE_FUNC_INFO("DTOR");
    XDEBUG_TRACE1_0("IN");
    /* Release */
    MEMORY_MGR::free(this);
}

/*===========================================================================*/
MS_STATUS USER_CONTENT_TRANSITION_CONTROLLER::Init()
{
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    XDEBUG_TRACE1_0("IN");

    /* here we'll load configuration from config file .
       currently , as we use only one method for get postion no need to have
       additional parameters in config file
    */
    ms_status = LoadConfiguration();

    XDEBUG_EXIT_POINT:
    return MS_STATUS_OK;
}

/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    XDEBUG_TRACE1_0("IN");
}

/*===========================================================================*/
MS_STATUS USER_CONTENT_TRANSITION_CONTROLLER::DeclareMemory(int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeclareMemory");
    XDEBUG_TRACE1_0("IN");

    MS_STATUS ms_status= MS_STATUS_OK;

    /* This filter has no additional allocations */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
    sizeof(USER_CONTENT_TRANSITION_CONTROLLER), num_instances);

    return ms_status;
}

void USER_CONTENT_TRANSITION_CONTROLLER::Start(USER_CONTENT_TRANSCONT_JOB_COMPLETE    callback)
{
    XDEBUG_DEFINE_FUNC_INFO("Start");
    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data = {};

    transition_data.requested_speed = m_current_speed; // send current_speed in transition data
    transition_data.transition=E_TRANSITION_TYPE_START;
    transition_data.callback.job_complete = callback;

    /* In case of network issues, when it takes time to present the first frame, on timeout, the callback gets
     * de-registered and the event is never propgated to Application even if the frame is actually presented to the Application
     * Moreover there is no need of setting a timeout as no action will be taken on expiry of the timer other than de-regestering the callback
     */
    m_p_vid_decoder_writer->RegisterFramePresentedEvent(FirstFramePresentedCallback, (void *)this, 0);
    m_frame_presented_notify_to_client = true;

    QueueTransition(&transition_data);
}

void USER_CONTENT_TRANSITION_CONTROLLER::Stop(USER_CONTENT_TRANSCONT_STOP_COMPLETE    callback)
{
    XDEBUG_DEFINE_FUNC_INFO("Stop");
    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data = {};

    transition_data.transition=E_TRANSITION_TYPE_STOP;
    transition_data.callback.stop_complete = callback;

    QueueTransition(&transition_data);
}

void USER_CONTENT_TRANSITION_CONTROLLER::GetPosition(USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data;


    transition_data.transition=E_TRANSITION_TYPE_GET_POSITION;
    transition_data.callback.get_position_complete = callback;

    QueueTransition(&transition_data);
}

/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::SetPosition(
    XI64                             time64,
    MS_REF_POINT                     ref_point,
    USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_TRANSITION_CONTROLLER::SetPosition");

    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data = {};

    /* set the position we want to set on the params that are going to the state machine */
    transition_data.position=time64;
    transition_data.ref_point=ref_point;
    transition_data.requested_speed = m_current_speed; // send current_speed in transition data
    transition_data.transition=E_TRANSITION_TYPE_SET_POSITION;
    transition_data.callback.set_position_complete = callback;

    QueueTransition(&transition_data);

}

void USER_CONTENT_TRANSITION_CONTROLLER::SetSpeed(
    int32_t                     new_speed,
    USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");

    UC_TRANSITION_DATA transition_data = {};

    if (new_speed == m_current_speed)
    {
        callback(m_p_item, new_speed, MS_STATUS_OK);
        XDEBUG_TRACE1_1("Already this speed %d has configured", new_speed);
    }
    else
    {
        transition_data.requested_speed = new_speed;
        transition_data.transition=E_TRANSITION_TYPE_SET_SPEED;
        transition_data.callback.set_speed_complete = callback;

        QueueTransition(&transition_data);
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::FirstFramePresentedCallback(void *p_user_data, DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE event_source)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FirstFramePresentedCallback");

    USER_CONTENT_TRANSITION_CONTROLLER *p_this = (USER_CONTENT_TRANSITION_CONTROLLER *)p_user_data;

    p_this->m_p_vid_decoder_writer->UnregisterFramePresentedCallback();

    XDEBUG_WARN1_1("Sending First frame present event, event_source=%d", event_source);

    if((true==p_this->m_frame_presented_notify_to_client) &&
       (E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_DECODER == event_source))
    {
        ITEM_EVENT item_event;
        item_event.type = E_ITEM_EVENT_TYPE_FIRST_FRAME_PRESETNED;
        p_this->m_p_item->RaiseEvent(&item_event);
        p_this->m_frame_presented_notify_to_client = false;
    }
    return;
}

void USER_CONTENT_TRANSITION_CONTROLLER::FramePresentedCallback(void *p_user_data, DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE event_source)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FramePresentedCallback");

    USER_CONTENT_TRANSITION_CONTROLLER *p_this = (USER_CONTENT_TRANSITION_CONTROLLER *)p_user_data;

    p_this->m_p_vid_decoder_writer->UnregisterFramePresentedCallback();

    XDEBUG_WARN1_1("activating pending set speed request, event_source=%d", event_source);

    if((true==p_this->m_frame_presented_notify_to_client) &&
       (E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_DECODER == event_source))
    {
        ITEM_EVENT item_event;
        item_event.type = E_ITEM_EVENT_TYPE_FIRST_FRAME_PRESETNED;
        p_this->m_p_item->RaiseEvent(&item_event);
        p_this->m_frame_presented_notify_to_client = false;
    }
    p_this->m_frame_presented_arrived = true;

    /* only call SetSpeed if m_pending_speed was actually set, otherwise ignore. */
    if(p_this->m_pending_speed.requested_speed != INVALID_PENDING_SPEED)
    {
        p_this->SetSpeed(p_this->m_pending_speed.requested_speed,
                p_this->m_pending_speed.callback.set_speed_complete);

    }
    return;
}

void USER_CONTENT_TRANSITION_CONTROLLER::PrepareInitialStrategy(
    int32_t                              initial_speed,
    XI64                                 start_time64,
    MS_REF_POINT                         ref_point,
    USER_CONTENT_TRANSCONT_JOB_COMPLETE      callback)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareInitialStrategy");
    XDEBUG_TRACE1_2("speed=%d, start_time = %d", initial_speed, MSUTILS::XI64Low(&start_time64));

    UC_TRANSITION_DATA transition_data = {};

    transition_data.requested_speed = initial_speed;
    transition_data.position = start_time64;
    transition_data.ref_point = ref_point;
    transition_data.callback.job_complete = callback;
    transition_data.transition=E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY;

    QueueTransition(&transition_data);
}

/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::TriggerRefreshStream(
                MS_COMPONENT_TYPE   comp_type,
                uint32_t            pid,
                USER_CONTENT_TRANSCONT_REFRESH_STREAM_COMPLETE callback)
{
    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_TRANSITION_CONTROLLER::TriggerRefreshStream");

    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data = {};

    XDEBUG_TRACE1_1("Refresh stream for comp_type %d",comp_type);
    /* With dynamic enabling of components with refresh, we will have to start/stop
     * chains accordingly.
     */
    UpdateWorkingChains();

    /* set the position we want to set on the params that are going to the state machine */
    transition_data.requested_speed = m_current_speed;
    transition_data.comp_type = comp_type;
    transition_data.pid = pid;
    transition_data.callback.refresh_stream_complete = callback;
    transition_data.transition=E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM;

    QueueTransition(&transition_data);
}

/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::UpdateWorkingChains()
{

    XDEBUG_DEFINE_FUNC_INFO("UpdateWorkingChains");
    XDEBUG_TRACE1_0("IN");

    ITEM_VARIABLE       item_var;

    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_VIDEO,
    &item_var);

    m_state_machines[E_INDEX_VIDEO_CHAIN].is_active = item_var.u.has_video.result;

    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_AUDIO,
    &item_var);

    m_state_machines[E_INDEX_AUDIO_CHAIN].is_active = item_var.u.has_audio.result;

/*
MS_ENABLE_DASH_ADAPTATION_SET_ORDER_CHANGE_SUPPORT this FD used to enable adaptation set order change feature in DASH
nonts playback. If this FD not enabled below mentioned usecase won't work in DASH multiperiod playback.
Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle.
*/
#ifdef MS_ENABLE_DASH_ADAPTATION_SET_ORDER_CHANGE_SUPPORT
    /*
    By default we are activating subtitle state machine, if Audio present.
    Because in dash multiperiod we have below usecase
    Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle
    */
    if(XTRUE == m_state_machines[E_INDEX_AUDIO_CHAIN].is_active)
    {
        m_state_machines[E_INDEX_SUBTITLES_CHAIN].is_active = XTRUE;
    }
#else
    m_p_item->GetVariable(
        E_ITEM_VAR_TYPE_HAS_SUBTITLES,
        &item_var);
    m_state_machines[E_INDEX_SUBTITLES_CHAIN].is_active = item_var.u.has_subtitles.result;
#endif

    XDEBUG_TRACE1_3("Active StateMachines V:%u A:%u S:%u",m_state_machines[E_INDEX_VIDEO_CHAIN].is_active,m_state_machines[E_INDEX_AUDIO_CHAIN].is_active,m_state_machines[E_INDEX_SUBTITLES_CHAIN].is_active);

    if(m_state_machines[E_INDEX_VIDEO_CHAIN].is_active)
    {
        m_state_machines[E_INDEX_VIDEO_CHAIN].state_machine.updateIsMain(XTRUE);
        m_state_machines[E_INDEX_AUDIO_CHAIN].state_machine.updateIsMain(XFALSE);
    }
    else
    {
        m_state_machines[E_INDEX_VIDEO_CHAIN].state_machine.updateIsMain(XFALSE);
        m_state_machines[E_INDEX_AUDIO_CHAIN].state_machine.updateIsMain(XTRUE);
    }
}

/*===========================================================================*/

void USER_CONTENT_TRANSITION_CONTROLLER::QueueTransition(UC_TRANSITION_DATA *p_transition_data)
{
    uint32_t insertion_point;

    XDEBUG_DEFINE_FUNC_INFO("QueueTransition");

    /* push the transition to the end of the list */
    for (insertion_point = 0UL; insertion_point < MAX_QUEUED_TRANSITIONS; insertion_point++)
    {
        if (m_queued_transitions[insertion_point].transition == E_TRANSITION_TYPE_NONE)
        {
            m_queued_transitions[insertion_point] = *p_transition_data;
            break;
        }
    }

    if (insertion_point == MAX_QUEUED_TRANSITIONS)
    {
        /* Unable to queue this transition - return a failure
         * immediately for it. */
        NotifyTransitionComplete(p_transition_data, MS_STATUS_NO_MEMORY);
    }
    else
    {
        /* If we're not doing a transition and we inserted our transition to
         * the start of the list then we are ok to start the transition now. */
        if ((m_transition_type_working == E_TRANSITION_TYPE_NONE) &&
                (insertion_point == 0))
        {
            DoTransition(&m_queued_transitions[0]);
        }
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::DoTransition(UC_TRANSITION_DATA *p_transition_data)
{
    XDEBUG_DEFINE_FUNC_INFO("DoTransition");
    XDEBUG_TRACE1_0("IN");

    m_transition_type_working = p_transition_data->transition;
    switch (m_transition_type_working)
    {
        case E_TRANSITION_TYPE_START:
            {
                ResolveSpeedParams(m_current_speed, p_transition_data);
                /* start could be called if the user just started the connection or if he changed a component in the connection
                   so we need to check again what are the working devices*/
                UpdateWorkingChains();
            } break;
        case E_TRANSITION_TYPE_SET_POSITION:
            {
                ResolveSpeedParams(m_current_speed, p_transition_data);
                // If we're playing in I-Frame trick modes and we get asked to jump to a different
                // position we will revert back to x1 playback
                if (p_transition_data->strategy == E_UC_PLAY_STRATEGY_I_FRAME)
                {

                    m_current_speed = 1000;
                }
                ResolveSpeedParams(m_current_speed, p_transition_data);
            } break;
        case E_TRANSITION_TYPE_SET_SPEED:
            {
                /* Requested speed gets overwritten in ResolveSpeedParams so we
                 * stash a copy here */
                int32_t new_speed = p_transition_data->requested_speed;
                if (new_speed == m_current_speed)
                {
                    PopQueuedTransition(XTRUE);
                }
                else
                {
                    m_pending_speed.requested_speed = INVALID_PENDING_SPEED;

                    ResolveSpeedParams(m_current_speed, p_transition_data);

                    m_current_speed = new_speed;

                    ResolveSpeedParams(new_speed, p_transition_data);

                    if (p_transition_data->callback.set_speed_complete == NULL)
                    {
                        m_transition_type_working = E_TRANSITION_TYPE_NONE;
                        XDEBUG_TRACE1_1("\n No callback set so not actioning change of speed to %d , storing speed until chain is next started / stopped \n",p_transition_data->requested_speed);
                    }
                    else
                    {
                        XDEBUG_TRACE1_0("set speed forces restarting the chain");
                    }
                }
            } break;
        case E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY:
            {
                UpdateWorkingChains();

                m_current_speed = p_transition_data->requested_speed;
                ResolveSpeedParams(p_transition_data->requested_speed,p_transition_data);

            } break;
        case E_TRANSITION_TYPE_GET_POSITION:
            {
                /* Current speed and startegy, required for state machine for using the correct get position method  */
                ResolveSpeedParams(m_current_speed, p_transition_data);

            } break;
        case E_TRANSITION_TYPE_STOP:
        case E_TRANSITION_TYPE_NONE:
        case E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING:
        default :
            break;
    }

    if (m_transition_type_working != E_TRANSITION_TYPE_NONE)
    {
        if(NeedToStopTheStartMachine())
        {
            m_start_machine.Stop();
        }
    }

    /* first we need to set all 3 state machines to be working so
       if the first comes back it doesn't think it's the only one*/
    for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
    {
        if(m_state_machines[i].is_active == XTRUE)
        {
            m_state_machines[i].is_working = XTRUE;
        }
    }

    for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
    {
        if(m_state_machines[i].is_active == XTRUE)
        {
            XDEBUG_TRACE1_2("doing transition for chain number: %d transition=%d",i,p_transition_data->transition);
            if (E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM == p_transition_data->transition)
            {
                switch(i)
                {
                    case E_INDEX_VIDEO_CHAIN:
                        p_transition_data->transition_stream = TRANSITION_STREAM_VIDEO;
                    break;

                    case E_INDEX_AUDIO_CHAIN:
                        p_transition_data->transition_stream = TRANSITION_STREAM_AUDIO;
                    break;

                    case E_INDEX_SUBTITLES_CHAIN:
                        p_transition_data->transition_stream = TRANSITION_STREAM_SUBTITLES;
                    break;

                    default:
                    break;
                }
            }
            m_state_machines[i].state_machine.DoTransition(p_transition_data);
        }
    }
}

MS_STATUS USER_CONTENT_TRANSITION_CONTROLLER ::LoadConfiguration()
{
    MS_STATUS ms_status;
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    /* trick_decoder_speed will be assigned to zero if DefaultDecoderSpeedForNonTs
    is not defined in the config file
    */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DefaultDecoderSpeedForNonTs", &trick_decoder_speed);

    XDEBUG_EXIT_POINT:
    return MS_STATUS_OK;
}

void USER_CONTENT_TRANSITION_CONTROLLER::ResolveSpeedParams(int32_t       new_speed,
                                UC_TRANSITION_DATA *p_speed_params)
{

    XDEBUG_DEFINE_FUNC_INFO("ResolveSpeedParams");

    uint32_t stream_caps = 0U;
    SYSTEM_STATUS status = MS_STATUS_ERROR;
    UC_PARSER_FILTER* p_uc_parser = (UC_PARSER_FILTER*) m_p_item->GetFilter(E_MS_FILTER_TYPE_UC_PARSER);

    p_speed_params->requested_speed = new_speed;

    if (p_uc_parser != NULL)
    {
        status = p_uc_parser->GetStreamTMCaps(&stream_caps);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!(stream_caps & MS_STREAM_TM_CAPS_TM_I_FRAME))
        {
            if (new_speed == 0)
            {
                /* Set the strategy to PAUSED so that pumping is stopped
                 * when going to speed 0 */
                p_speed_params->decoder_speed = new_speed;
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_PAUSED;
            }
            else if(new_speed > 0 && new_speed <= 2000)
            {
                p_speed_params->decoder_speed = new_speed;
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_SMOOTH;
            }
            else if (new_speed > 2000)
            {
                /* TBD: arrange this code */
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_JUMP_PLAY;
                p_speed_params->chunk_duration.type = E_MS_DURATION_TYPE_BY_TIME;
                /* if projects have not defined the config "DefaultDecoderSpeedForNonTs" then default
                trick_decoder_speed will be zero */
                if(trick_decoder_speed == 0)
                {
                    p_speed_params->decoder_speed = 2000;
                    p_speed_params->chunk_duration.u.time = 2000;
                    p_speed_params->chunk_duration.u.time*=1.25;
                }
                else
                {
                    p_speed_params->decoder_speed = trick_decoder_speed;
                    p_speed_params->chunk_duration.u.time = trick_decoder_speed;
                }
                p_speed_params->gap_duration = (p_speed_params->chunk_duration.u.time * new_speed) / p_speed_params->decoder_speed;
            }
            else if(new_speed < 0 && new_speed >= -2000)
            {
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_JUMP_PLAY;
                p_speed_params->decoder_speed = 1500;
                p_speed_params->chunk_duration.type = E_MS_DURATION_TYPE_BY_TIME;
                p_speed_params->chunk_duration.u.time = 2000;
                p_speed_params->gap_duration = ((XLONG)p_speed_params->chunk_duration.u.time * new_speed) / p_speed_params->decoder_speed;
                p_speed_params->chunk_duration.u.time*=1.5; /* to take some more frames in order to make sure the decoder doesn't get starved*/
            }
            else if (new_speed < -2000 && new_speed >= -32000)
            {
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_JUMP_PLAY;
                p_speed_params->chunk_duration.type = E_MS_DURATION_TYPE_BY_TIME;
                /* if projects have not defined the config "DefaultDecoderSpeedForNonTs" then default
                    trick_decoder_speed will be zero */
                if(trick_decoder_speed == 0)
                {
                    p_speed_params->decoder_speed = 2000;
                    p_speed_params->chunk_duration.u.time = 2000;
                    p_speed_params->chunk_duration.u.time*=1.25;
                }
                else
                {
                    p_speed_params->decoder_speed = trick_decoder_speed;
                    p_speed_params->chunk_duration.u.time = trick_decoder_speed;
                }
                p_speed_params->gap_duration = ((XLONG)p_speed_params->chunk_duration.u.time * new_speed) / p_speed_params->decoder_speed;
            }
            else
            {
                XDEBUG_WARN1_1("speed %d not supported yet", new_speed);
                XDEBUG_ASSERT_ZERO("speed not supported");
            }
        }
        else
        {
            p_speed_params->decoder_speed = new_speed;
            if (new_speed == 0)
            {
                /* Set the strategy to PAUSED so that pumping is stopped
                 * when going to speed 0 */

                p_speed_params->strategy = E_UC_PLAY_STRATEGY_PAUSED;
            }
            else if(new_speed > 0 && new_speed < 2000)
            {
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_SMOOTH;
            }
            else
            {
                /* If I-frame trick modes are supported, use them even for x2. */
                p_speed_params->strategy = E_UC_PLAY_STRATEGY_I_FRAME;
            }
        }
    }
    else
    {
       MS_ASSERT_ZERO("GetStreamTMCaps failed");
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::DoNextStepCallback(void                                     *p_user_data,
                                   USER_CONTENT_CALLBACK_DATA               *p_data)
{
    ((USER_CONTENT_TRANSITION_CONTROLLER*)p_user_data)->HandleDoNextStepCallback(p_data);
}

void USER_CONTENT_TRANSITION_CONTROLLER::HandleDoNextStepCallback(USER_CONTENT_CALLBACK_DATA    *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDoNextStepCallback");

    int index = convertStateMachineTypeToIndex(p_data->state_machine_type);

    if (index >= 0)
    {
        XDEBUG_TRACE1_1("current state machine that finished: %d" ,   index);

        /* can't return twice and must be active if returning*/
        MS_ASSERT( m_state_machines[index].is_working == XTRUE && m_state_machines[index].is_active == XTRUE );

        m_state_machines[index].is_working = XFALSE;

        m_state_machines[index].has_finished_transition = p_data->is_finished;

        if(p_data->is_position_valid == XTRUE)
        {
            m_position_calculated = p_data->position;
        }

        if ( AllStateMachinesFinished() )
        {
            XDEBUG_TRACE1_0("all state machines finished working");

            if(!IsTansitionFinished())
            {
                XDEBUG_TRACE1_0("didn't finish the chain yet - progressing to the next step");

                /* first we need to set all 3 state machines to be working so
                   if the first comes back it doesn't think it's the only one*/
                for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
                {
                    if(m_state_machines[i].is_active == XTRUE)
                    {
                        m_state_machines[i].is_working = XTRUE;
                    }
                }

                for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
                {
                    if(m_state_machines[i].is_active == XTRUE)
                    {
                        XDEBUG_TRACE1_1("calling state machine: %d, to do it's next step",i);

                        m_state_machines[i].state_machine.DoNextStep();
                    }
                }
            }
            else
            {
                XDEBUG_TRACE1_1("finished the transition %d",m_transition_type_working);

                /* first we clear the is finished flag because the transition is over*/
                for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
                {
                    m_state_machines[i].has_finished_transition = XFALSE;
                }

                if(NeedToCallStartMachine())
                {
                    DW_START_PARAMS start_machine_input[3];
                    int size = PrepareStartMachineInput(start_machine_input);
                    m_start_machine.Start(start_machine_input,size);
                }

                PopQueuedTransition();
            }
        }
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::NotifyTransitionComplete(UC_TRANSITION_DATA *p_transition_data, MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyTransitionComplete");

    switch (p_transition_data->transition)
    {
        case E_TRANSITION_TYPE_SET_SPEED:
            XDEBUG_TRACE1_1("speed that was set is %d " , p_transition_data->requested_speed);
            if (p_transition_data->callback.set_speed_complete == NULL)
            {
                XDEBUG_TRACE1_0("No callback set for set speed operation - may be change of speed before starting");
            }
            else
            {
                p_transition_data->callback.set_speed_complete(m_p_item, p_transition_data->requested_speed, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_SET_POSITION:
            XDEBUG_TRACE1_1("Position that was set is %d " , MSUTILS::XI64Low(&m_position_calculated));
            if (p_transition_data->callback.set_position_complete == NULL)
            {
                XDEBUG_WARN1_0("No callback set for set position operation!");
            }
            else
            {
                p_transition_data->callback.set_position_complete(m_p_item, m_position_calculated, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_GET_POSITION:
            XDEBUG_TRACE1_1("Position returned is %d " , MSUTILS::XI64Low(&m_position_calculated));
            if (p_transition_data->callback.get_position_complete == NULL)
            {
                XDEBUG_WARN1_0("No callback set for get position operation!");
            }
            else
            {
                p_transition_data->callback.get_position_complete(m_p_item, m_position_calculated, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_STOP:
            if (p_transition_data->callback.stop_complete == NULL)
            {
                XDEBUG_WARN1_0("No callback set for stop operation!");
            }
            else
            {
                p_transition_data->callback.stop_complete(m_p_item, m_position_calculated, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_START:
        case E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY:
            if (p_transition_data->callback.job_complete == NULL)
            {
                XDEBUG_WARN1_0("No callback set for operation!");
            }
            else
            {
                p_transition_data->callback.job_complete(m_p_item, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM:
            if (p_transition_data->callback.refresh_stream_complete == NULL)
            {
                XDEBUG_WARN1_0("No callback set for trigger stream refresh operation!");
            }
            else
            {
                p_transition_data->callback.refresh_stream_complete(m_p_item, p_transition_data->comp_type, ms_status);
            }
            break;
        case E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING:
            /* we simply ignore because this transition is synchronius so no need to call a callback*/
        default:
            break;
    }
}

XBOOL USER_CONTENT_TRANSITION_CONTROLLER::AllStateMachinesFinished()
{
    XBOOL res = XTRUE;

    for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
    {
        if(m_state_machines[i].is_active == XTRUE && m_state_machines[i].is_working == XTRUE)
        {
            res = XFALSE;
        }
    }

    return res;
}

int  USER_CONTENT_TRANSITION_CONTROLLER::convertStateMachineTypeToIndex(STATE_MACHINE_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("convertStateMachineTypeToIndex");

    switch(type)
    {
        case E_STATE_MACHINE_TYPE_VIDEO:
            return E_INDEX_VIDEO_CHAIN;
        case E_STATE_MACHINE_TYPE_AUDIO:
            return E_INDEX_AUDIO_CHAIN;
        case E_STATE_MACHINE_TYPE_SUBTITLES:
            return E_INDEX_SUBTITLES_CHAIN;
        case E_STATE_MACHINE_TYPE_NONE:
        default:
            MS_ASSERT_ZERO("not supported state machine type");
    }

    return -1;
}

XBOOL USER_CONTENT_TRANSITION_CONTROLLER::IsTansitionFinished()
{
    XBOOL res = XTRUE;

    for(int i=0;i<NUM_OF_STATE_MACHINES;i++)
    {
        if(m_state_machines[i].is_active == XTRUE && m_state_machines[i].has_finished_transition == XFALSE)
        {
            res = XFALSE;
        }
    }

    return res;
}

void USER_CONTENT_TRANSITION_CONTROLLER::PopQueuedTransition(XBOOL isComplete)
{
    int i;
    UC_TRANSITION_DATA finished_transition = m_queued_transitions[0];
    /* Shift down all queued transitions */
    for (i = 1UL; i < MAX_QUEUED_TRANSITIONS; i++)
    {
        m_queued_transitions[i-1] = m_queued_transitions[i];
    }
    /* Insert an empty transition at the end */
    m_queued_transitions[i-1].transition = E_TRANSITION_TYPE_NONE;

    m_transition_type_working = E_TRANSITION_TYPE_NONE;

    if (isComplete == XTRUE)
    {
        /* Notify that transition is complete */
        NotifyTransitionComplete(&finished_transition, MS_STATUS_OK);
    }

    /* Check if another transition needs to be started. The notify could have started another
     * transition (in this thread context) so need to check that we are not currently performing
     * a transition as well as checking that one is queued up to go. */
    if ((m_transition_type_working == E_TRANSITION_TYPE_NONE) &&
         (m_queued_transitions[0].transition != E_TRANSITION_TYPE_NONE))
    {
        DoTransition(&m_queued_transitions[0]);
    }
}

XBOOL MSCPP::USER_CONTENT_TRANSITION_CONTROLLER::NeedToCallStartMachine()
{
    if(
    (m_transition_type_working == E_TRANSITION_TYPE_SET_SPEED)
    ||
    (m_transition_type_working == E_TRANSITION_TYPE_SET_POSITION)
    ||
    (m_transition_type_working == E_TRANSITION_TYPE_START)
    ||
    (m_transition_type_working == E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING)
       )
    {
        return XTRUE;
    }
    return XFALSE;
}

XBOOL MSCPP::USER_CONTENT_TRANSITION_CONTROLLER::NeedToStopTheStartMachine()
{
    if (
     (m_transition_type_working == E_TRANSITION_TYPE_SET_SPEED)
     ||
     (m_transition_type_working == E_TRANSITION_TYPE_SET_POSITION)
     ||
     (m_transition_type_working == E_TRANSITION_TYPE_STOP)
     ||
     (m_transition_type_working == E_TRANSITION_TYPE_START)
     ||
     (m_transition_type_working == E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY)
     ||
     (m_transition_type_working == E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING)
       )
    {
        return XTRUE;
    }
    return XFALSE;
}

int MSCPP::USER_CONTENT_TRANSITION_CONTROLLER::PrepareStartMachineInput(DW_START_PARAMS *start_machine_input)
{
    XBOOL has_video = m_state_machines[E_INDEX_VIDEO_CHAIN].is_active;
    XBOOL has_audio = m_state_machines[E_INDEX_AUDIO_CHAIN].is_active;
    XBOOL has_subtitles = m_state_machines[E_INDEX_SUBTITLES_CHAIN].is_active;

    int num_of_active_machines = 0;

    UC_TRANSITION_DATA speed_params;

    ResolveSpeedParams(m_current_speed,&speed_params);

    if(has_video)
    {
        start_machine_input[num_of_active_machines].p_item                =   m_p_item;
        start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_vid_decoder_writer;
        start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_VIDEO;
        start_machine_input[num_of_active_machines].requested_speed       =   speed_params.requested_speed;
        start_machine_input[num_of_active_machines].decoder_speed         =   speed_params.decoder_speed;

        if (speed_params.strategy == E_UC_PLAY_STRATEGY_I_FRAME)
        {
            start_machine_input[num_of_active_machines].is_I_frame_mode = XTRUE;
        }
        else
        {
            start_machine_input[num_of_active_machines].is_I_frame_mode = XFALSE;
        }

        if((m_p_vid_decoder_writer->ShouldWaitForWrite()) &&
           (speed_params.requested_speed != 0))
        {
            start_machine_input[num_of_active_machines].should_wait_for_write =   XTRUE;
        }
        else
        {
            start_machine_input[num_of_active_machines].should_wait_for_write =   XFALSE;
        }
        num_of_active_machines++;
    }
    if(has_audio)
    {
        start_machine_input[num_of_active_machines].p_item                =   m_p_item;
        start_machine_input[num_of_active_machines].is_I_frame_mode       =   XFALSE;
        start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_aud_decoder_writer;
        start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_AUDIO;

        if ((speed_params.strategy != E_UC_PLAY_STRATEGY_SMOOTH) &&
                (speed_params.strategy != E_UC_PLAY_STRATEGY_PAUSED))
        {
            start_machine_input[num_of_active_machines].should_wait_for_write =   XFALSE;
            start_machine_input[num_of_active_machines].decoder_speed         =   0;
            start_machine_input[num_of_active_machines].requested_speed       =   0;
        }
        else
        {
            if((m_p_aud_decoder_writer->ShouldWaitForWrite()) &&
               (speed_params.requested_speed != 0))
            {
                start_machine_input[num_of_active_machines].should_wait_for_write =   XTRUE;
            }
            else
            {
                start_machine_input[num_of_active_machines].should_wait_for_write =   XFALSE;
            }

            start_machine_input[num_of_active_machines].decoder_speed         =   speed_params.decoder_speed;
            start_machine_input[num_of_active_machines].requested_speed       =   speed_params.requested_speed;
        }

        num_of_active_machines++;
    }

    if(has_subtitles)
    {
        start_machine_input[num_of_active_machines].p_item                =   m_p_item;
        start_machine_input[num_of_active_machines].is_I_frame_mode       =   XFALSE;
        start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_sub_decoder_writer;
        start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_SUBTITLES;

        /* In case of Changing Subtitle in Pause mode: Only Subtitle data is flushed, in such cases
         * there is no need to wait for starting the decoders till the Subtitle data is made available.
         * Since Audio/Video data is available, the decoders will be started and Subtitle diplay will catch up
         * as and when it is available
         */
        start_machine_input[num_of_active_machines].should_wait_for_write =   XFALSE;

        if ((speed_params.strategy != E_UC_PLAY_STRATEGY_SMOOTH) &&
            (speed_params.strategy != E_UC_PLAY_STRATEGY_PAUSED))
        {
            start_machine_input[num_of_active_machines].decoder_speed         =   0;
            start_machine_input[num_of_active_machines].requested_speed       =   0;
        }
        else
        {
            start_machine_input[num_of_active_machines].decoder_speed         =   speed_params.decoder_speed;
            start_machine_input[num_of_active_machines].requested_speed       =   speed_params.requested_speed;
        }

        num_of_active_machines++;
    }

    return num_of_active_machines;
}