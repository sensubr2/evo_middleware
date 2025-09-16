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
#include <stdlib.h>

extern "C"
{
#include "ms_xdebug.h"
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

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USER_CONTENT_TRANSCONT_FILE_ID, "USER_CONTENT_TRNASCONT_ID");

/*****************************************************************************\
  \Definition
\*****************************************************************************/
/* #define ENABLE_I_TMS */

#define UC_I_FRAMES_MAX_FPS 1
#define UC_I_FRAMES_MODE_DECODER_SPEED 40
#define UC_I_FRAMES_MODE_MIN_FRAMES_TO_READ 3
#define UC_FRAME_PRESENTED_TIMEOUT_MILLI 1000U


/*****************************************************************************\
\ function implementation
\*****************************************************************************/


/*===========================================================================*/
USER_CONTENT_TRANSITION_CONTROLLER::USER_CONTENT_TRANSITION_CONTROLLER(   
    ITEM  				*p_item,
    UC_PARSER_FILTER                  *p_uc_parser,
    BUFFERPUMP_FILTER 			*p_vid_buffer_pump,
    BUFFERPUMP_FILTER 			*p_aud_buffer_pump,
    BUFFERPUMP_FILTER 			*p_sub_buffer_pump,
    DECODER_WRITER_FILTER 		*p_vid_decoder_writer,
    DECODER_WRITER_FILTER 		*p_aud_decoder_writer, 
    DECODER_WRITER_FILTER 		*p_sub_decoder_writer) 
    : m_p_item(p_item),
      m_set_position_complete(NULL),
      m_set_speed_complete(NULL),
      m_get_position_complete(NULL),
      m_job_complete(NULL),
      m_last_saved_position(INVALID_SAVED_POSITION),
      m_last_position_anchor_time(INVALID_SAVED_TIME),
      m_track_position_time_paused(false),
      m_track_position_time_enabled(false)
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
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    XDEBUG_TRACE1_0("IN");
    /* here we'll load configuration from config file . 
       currently , as we use only one method for get postion no need to have 
       additional parameters in config file
    */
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
    
    UC_TRANSITION_DATA transition_data;

    m_job_complete = callback;
	
    transition_data.transition=E_TRANSITION_TYPE_START;
    
    ResolveSpeedParams(m_current_speed, &transition_data);
    /* start could be called if the user just started the connection or if he changed a component in the connection 
     so we need to check again what are the working devices*/
    UpdateWorkingChains();

    RegisterStartTimeCallback();

    DoTransition(&transition_data);
}

void USER_CONTENT_TRANSITION_CONTROLLER::Stop(USER_CONTENT_TRANSCONT_JOB_COMPLETE    callback)
{
    XDEBUG_DEFINE_FUNC_INFO("Stop");
    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data;

    m_job_complete = callback;

    transition_data.transition=E_TRANSITION_TYPE_STOP;

    DoTransition(&transition_data);
}

void USER_CONTENT_TRANSITION_CONTROLLER::GetPosition(USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE   callback)
{
    XI64 current_pos_64 = ms_zero64;
    XULONG current_pos = 0U;
    UC_TRANSITION_DATA transition_data;

    if(m_track_position_time_enabled == false)
    {
        /* tracking position disabled, the common case where
        Video is active, so we will Get PTS from video decoder */
        m_get_position_complete = callback;

        /* Current speed, required for state machine for using the correct get position method  */
        transition_data.requested_speed = m_current_speed;
        transition_data.transition=E_TRANSITION_TYPE_GET_POSITION;

        DoTransition(&transition_data);	
    }
    else
    {
        /* tracking position mechanism enabled, Audio only file
        extract position from anchors, as audio decoder doesn't have get PTS API */
        CalculateCurrentPositionByTimeSinceAnchor(m_current_speed, &current_pos);
    	XI64SetLong(&current_pos_64, 0, current_pos);
    	callback(m_p_item, current_pos_64, MS_STATUS_OK);
    }
}


/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::SetPosition(
    XI64                   	   		 time64,
    MS_REF_POINT           	   		 ref_point,
    USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_TRANSITION_CONTROLLER::SetPosition");

    XDEBUG_TRACE1_0("IN");

    UC_TRANSITION_DATA transition_data;

    /* set the position we want to set on the params that are going to the state machine */
    transition_data.position=time64;
    transition_data.ref_point=ref_point;

    ResolveSpeedParams(m_current_speed, &transition_data);

    /* save callback */
    m_set_position_complete = callback;

    transition_data.transition=E_TRANSITION_TYPE_SET_POSITION;

    DoTransition(&transition_data);
	
}

void USER_CONTENT_TRANSITION_CONTROLLER::SetSpeed(
    int32_t  	 				new_speed,
    USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE 	callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");    

    UC_TRANSITION_DATA transition_data;

    UC_PLAY_STRATEGY    old_strategy;

    if(((m_current_speed == 1000) && (new_speed == 0)) &&
        (m_start_machine.IsWaiting() == true) &&
        (m_frame_presented_arrived == false))
    {
        /* Switching from 1000 speed to pause may cause a black screen,
        where speed 0 is set, BEFORE decoder starter start the decoders
        in this case, we will pend the set speed, till frame presented will be raised by the decoders*/
        XDEBUG_WARN1_0("Set speed 0 requested, berfore frame presented for x1000 speed"
        ", delaying pause till frame presented will arrived from drivers, in order to eliminate black screen");
		
        m_pending_speed = new_speed;
        m_set_speed_complete = callback;

        m_p_vid_decoder_writer->RegisterFramePresentedEvent(FramePresentedCallback, (void *)this, UC_FRAME_PRESENTED_TIMEOUT_MILLI);
        return;
    }

    XDEBUG_TRACE1_1("IN - changing speed to %d",new_speed);

    ResolveSpeedParams(m_current_speed, &transition_data); 

    old_strategy = transition_data.strategy;

    if(m_track_position_time_enabled == true)
    {
        /* if tracking mechanism enabled, update anchors respectively */
        if(new_speed == 0)
        {
            /* Pause playback requested, re-calculate and set anchor */
            CalculateCurrentPositionByTimeSinceAnchor(m_current_speed,
                    &m_last_saved_position);	
		    SetAnchor(m_last_saved_position);
        }
        else if(m_current_speed == 0)
        {
            /* Resume playback requested, re-calculate and set anchor */
            SetAnchor(m_last_saved_position);
        }
    }
    m_current_speed = new_speed;

    ResolveSpeedParams(new_speed, &transition_data);

    if(transition_data.strategy == E_UC_PLAY_STRATEGY_SMOOTH && old_strategy == E_UC_PLAY_STRATEGY_SMOOTH)
    {
	XDEBUG_TRACE1_1("changing speed to %d , going from smooth to smooth so no need to stop the chain ",new_speed);

	transition_data.transition=E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING;

	DoTransition(&transition_data);

	/* TBD: should be asynchronous */

	callback(m_p_item, new_speed, MS_STATUS_OK);
    }
    else
    {
	XDEBUG_TRACE1_0("set speed forces restarting the chain");

	m_set_speed_complete = callback;

	transition_data.transition=E_TRANSITION_TYPE_SET_SPEED;
   
	DoTransition(&transition_data);
	
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::FramePresentedCallback(void *p_user_data, DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE event_source)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FramePresentedCallback");

    USER_CONTENT_TRANSITION_CONTROLLER *p_this = (USER_CONTENT_TRANSITION_CONTROLLER *)p_user_data;

    p_this->m_p_vid_decoder_writer->UnregisterFramePresentedCallback();

    XDEBUG_WARN1_1("activating pending set speed request, event_source=%d", event_source);

    p_this->m_frame_presented_arrived = true;
    p_this->SetSpeed(p_this->m_pending_speed,
        p_this->m_set_speed_complete);

    return;
}

void USER_CONTENT_TRANSITION_CONTROLLER::StartDecoderStartTimeCallback(void *p_user_data, XI64 start_time)
{
    int32_t start_time_low;
    USER_CONTENT_TRANSITION_CONTROLLER *p_this = (USER_CONTENT_TRANSITION_CONTROLLER *)p_user_data;

    /* user content time units is in milliseconds starts from 0
    in order to simplify it's handling it saved as int32_t */
    start_time_low = MSUTILS::XI64Low(&start_time);

    p_this->SetAnchor(start_time_low);

    p_this->UnRegisterStartTimeCallback();

    return;
}

void USER_CONTENT_TRANSITION_CONTROLLER::PrepareInitialStrategy(
    int32_t                     		 initial_speed,
    XI64                        		 start_time64,
    MS_REF_POINT                		 ref_point,
    USER_CONTENT_TRANSCONT_JOB_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareInitialStrategy");
    XDEBUG_TRACE1_2("speed=%d, start_time = %d", initial_speed, MSUTILS::XI64Low(&start_time64));

    UC_TRANSITION_DATA transition_data;

    UpdateWorkingChains();

    m_current_speed = initial_speed;
    ResolveSpeedParams(initial_speed,&transition_data);

    transition_data.position = start_time64; 
    transition_data.ref_point = ref_point;
    
    m_job_complete = callback;
    transition_data.transition=E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY;

    DoTransition(&transition_data);

    /* TBD: calling the callback from here since the transition is synchronyus when only changing the speed */
}

/*===========================================================================*/
void USER_CONTENT_TRANSITION_CONTROLLER::SetAnchor(int32_t start_time)
{
    XDEBUG_DEFINE_FUNC_INFO("SetAnchor");
    /* update current position and remember new anchor point */
    /* update current position by time */

    XDEBUG_TRACE1_2("pre-updated positions: current %d, anchor %ld",
        m_last_saved_position,
        m_last_position_anchor_time);

	m_last_saved_position = start_time;

    /* and remember current time as anchor */
    m_last_position_anchor_time = MS_PORT_GetTimeInMilli();
	
    XDEBUG_TRACE1_2("post-update positions: current %d, anchor %ld",
        m_last_saved_position,
        m_last_position_anchor_time);
}

void USER_CONTENT_TRANSITION_CONTROLLER::CalculateCurrentPositionByTimeSinceAnchor(int32_t anchor_speed,
						       XULONG *p_current_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateCurrentPositionByTimeSinceAnchor");
    /* calculate current position based on last anchor time position 
       and current speed */
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    uint32_t time_diff = (MSUTILS::CalcualateTimeDiff(m_last_position_anchor_time,
						     current_time) *
			  (abs(anchor_speed)/1000));

    if(m_last_position_anchor_time == INVALID_SAVED_TIME)
    {
        XDEBUG_TRACE1_0("Anchor didn't set yet, returns 0");
    	*p_current_pos = 0U;
    }
    else
    {
        XDEBUG_TRACE1_1("prev position %d", m_last_saved_position);

        XDEBUG_TRACE1_4("anchor %u, current %u, speed %d, diff %u",
            m_last_position_anchor_time,
            current_time, anchor_speed, time_diff);
   
        if(anchor_speed >= 0)
        {
            *p_current_pos = m_last_saved_position + time_diff;
        }
        else /* speed < 0  */
        {
            *p_current_pos = m_last_saved_position - time_diff;
            if (*p_current_pos < 0)
            {
                *p_current_pos = 0;
            }
        }

        XDEBUG_TRACE1_1("new position %d", p_current_pos);	
    }
}

void USER_CONTENT_TRANSITION_CONTROLLER::RegisterStartTimeCallback()
{
    if(m_state_machines[E_INDEX_VIDEO_CHAIN].is_active)
    {
        /* if video ES exists, use video decoder for get position, no need to register start time callback */
        m_track_position_time_enabled = false;
    }
    else
    {
        m_track_position_time_enabled = true; /* enable tracking mechanism in audio only files */
        m_p_aud_decoder_writer->RegisterStartDecoderStartTime(StartDecoderStartTimeCallback, (void *)this);
    }
}


void USER_CONTENT_TRANSITION_CONTROLLER::UnRegisterStartTimeCallback()
{
    if(m_state_machines[E_INDEX_VIDEO_CHAIN].is_active)
    {
        m_p_vid_decoder_writer->UnregisterStartDecoderStartTime();
    }
    else
    {
        m_p_aud_decoder_writer->UnregisterStartDecoderStartTime();
    }
}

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

    m_p_item->GetVariable(
    E_ITEM_VAR_TYPE_HAS_SUBTITLES,
    &item_var);

    m_state_machines[E_INDEX_SUBTITLES_CHAIN].is_active = item_var.u.has_subtitles.result;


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

void USER_CONTENT_TRANSITION_CONTROLLER::DoTransition(UC_TRANSITION_DATA *p_transition_data)
{
    XDEBUG_DEFINE_FUNC_INFO("DoTransition");
    XDEBUG_TRACE1_0("IN");

    m_transition_type_working = p_transition_data->transition;
    if(NeedToStopTheStartMachine())
    {
	m_start_machine.Stop();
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
	    XDEBUG_TRACE1_1("doing transition for chain number: %d",i);
	    m_state_machines[i].state_machine.DoTransition(p_transition_data);
	}
    }

}


void USER_CONTENT_TRANSITION_CONTROLLER::ResolveSpeedParams(int32_t       new_speed,
							    UC_TRANSITION_DATA *p_speed_params)
{

    XDEBUG_DEFINE_FUNC_INFO("ResolveSpeedParams");

    p_speed_params->requested_speed = new_speed;

    if(new_speed >= 0 && new_speed <= 2000)
    {
	p_speed_params->decoder_speed = new_speed;
	p_speed_params->strategy = E_UC_PLAY_STRATEGY_SMOOTH;
    }
    else if (new_speed > 2000)
    {
	/* TBD: arrange this code */
	p_speed_params->strategy = E_UC_PLAY_STRATEGY_JUMP_PLAY;
	p_speed_params->decoder_speed = 2000;
	p_speed_params->chunk_duration.type = E_MS_DURATION_TYPE_BY_TIME;
        p_speed_params->chunk_duration.u.time = 2000;
	p_speed_params->gap_duration = (p_speed_params->chunk_duration.u.time * new_speed) / p_speed_params->decoder_speed;	
	p_speed_params->chunk_duration.u.time*=1.25; /* to take some more frames in order to make sure the decoder doesn't get starved*/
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
	p_speed_params->decoder_speed = 2000;
	p_speed_params->chunk_duration.type = E_MS_DURATION_TYPE_BY_TIME;
	p_speed_params->chunk_duration.u.time = 2000;
	p_speed_params->gap_duration = ((XLONG)p_speed_params->chunk_duration.u.time * new_speed) / p_speed_params->decoder_speed;	
	p_speed_params->chunk_duration.u.time*=1.25; /* to take some more frames in order to make sure the decoder doesn't get starved*/
    }
    else
    {
	XDEBUG_WARN1_1("speed %d not supported yet", new_speed);
	XDEBUG_ASSERT_ZERO("speed not supported");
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
	    switch(m_transition_type_working)
	    {
		case E_TRANSITION_TYPE_SET_SPEED:
		    NotifySetSpeedComplete(p_data->speed,MS_STATUS_OK);
		    break;
		case E_TRANSITION_TYPE_SET_POSITION:   
		    NotifySetPositionComplete(m_position_calculated,MS_STATUS_OK);
		    break;
		case E_TRANSITION_TYPE_GET_POSITION:
		    NotifyGetPositionComplete(m_position_calculated,MS_STATUS_OK);
		    break;
		case E_TRANSITION_TYPE_STOP:
		case E_TRANSITION_TYPE_START:
		case E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY:
		    NotifyTransitionComplete(MS_STATUS_OK);
		    break;
		case E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING:
		    /* we simply ignore because this transition is synchronius so no need to call a callback*/
		    break;
	    }
	}
    }
}




void USER_CONTENT_TRANSITION_CONTROLLER::NotifyTransitionComplete(MS_STATUS ms_status)
{

    /* first set the callback to local variable. there could be a situation in which 
       our object will recieve a call from within the callback...*/
    USER_CONTENT_TRANSCONT_JOB_COMPLETE callback = m_job_complete;

    /*reset state and callback...*/
    m_job_complete = NULL;
    
    /* notify item */
    callback(m_p_item, ms_status);
}

void USER_CONTENT_TRANSITION_CONTROLLER::NotifyGetPositionComplete(
    XI64         		 time_in_milli64,
    MS_STATUS 	 		 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyGetPositionComplete");

    /* first set the callback to local variable. there could be a situation in which 
       our object will recieve a call from within the callback...*/
    USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE callback =
	m_get_position_complete;
    /*reset state and callback...*/
    m_get_position_complete = NULL;
    
    XDEBUG_TRACE1_1("Position returned is %d " , MSUTILS::XI64Low(&time_in_milli64));
    
    /* notify item */
    callback(m_p_item, time_in_milli64, ms_status);
    
 }


void USER_CONTENT_TRANSITION_CONTROLLER::NotifySetPositionComplete(
    XI64         		 time_in_milli64,
    MS_STATUS 	 		 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySetPositionComplete");
    /* first set the callback to local variable. there could be a situation in which 
       our object will recieve a call from within the callback...*/
    USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE callback =
	m_set_position_complete;
    /*reset state and callback...*/
    m_set_position_complete = NULL;
    
    XDEBUG_TRACE1_1("Position that was set is %d " , MSUTILS::XI64Low(&time_in_milli64));
    
    /* notify item */
    callback(m_p_item, time_in_milli64, ms_status);
    
}

void USER_CONTENT_TRANSITION_CONTROLLER::NotifySetSpeedComplete(
    int32_t         		 speed,
    MS_STATUS 	 		 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySetSpeedComplete");
    /* first set the callback to local variable. there could be a situation in which 
       our object will recieve a call from within the callback...*/
    USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE callback =
	m_set_speed_complete;
    /*reset state and callback...*/
    m_set_speed_complete = NULL;
    XDEBUG_TRACE1_1("speed that was set is %d " , speed);
    
    /* notify item */
    callback(m_p_item, speed, ms_status);
    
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
	start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_vid_decoder_writer;
	start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_VIDEO;
	start_machine_input[num_of_active_machines].requested_speed       =   speed_params.requested_speed;
	start_machine_input[num_of_active_machines].decoder_speed         =   speed_params.decoder_speed;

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
	start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_aud_decoder_writer;
	start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_AUDIO;

	if(speed_params.strategy != E_UC_PLAY_STRATEGY_SMOOTH)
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
	start_machine_input[num_of_active_machines].p_decoder_writer      =   m_p_sub_decoder_writer;
	start_machine_input[num_of_active_machines].type                  =   MS_COMPONENT_SUBTITLES;

	if(speed_params.strategy != E_UC_PLAY_STRATEGY_SMOOTH)
	{
	    start_machine_input[num_of_active_machines].should_wait_for_write =   XFALSE;
	    start_machine_input[num_of_active_machines].decoder_speed         =   0;
	    start_machine_input[num_of_active_machines].requested_speed       =   0;
	}
	else
	{
	    if((m_p_sub_decoder_writer->ShouldWaitForWrite()) &&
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

    return num_of_active_machines;
}
