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

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USER_CONTENT_STATE_MACHINE_FILE_ID, "USER_CONTENT_STATE_MACHINE_ID");



USER_CONTENT_STATE_MACHINE::USER_CONTENT_STATE_MACHINE()
{

    XDEBUG_DEFINE_FUNC_INFO("CTOR");
    XDEBUG_TRACE1_0("CTOR - IN");
}

void USER_CONTENT_STATE_MACHINE::initialize(ITEM                                            *p_item,
						   BUFFERPUMP_FILTER 	                           *p_buffer_pump,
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
    void 		        *p_user_data,
    XBOOL     	         	 has_advanced,
    FILTER_GET_POSITION_DATA 	 data,
    MS_STATUS 	         	 ms_status)
{
    ((USER_CONTENT_STATE_MACHINE*)p_user_data)->HandleGetPositionCallback(has_advanced, &data, ms_status);
}

void USER_CONTENT_STATE_MACHINE::HandleGetPositionCallback(
    XBOOL     	         	 has_advanced,
    FILTER_GET_POSITION_DATA 	 *p_data,
    MS_STATUS 	         	 ms_status)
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
    USER_CONTENT_CALLBACK_DATA data;
   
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
    m_current_state=E_UC_TRANS_ST_RESUME_PUMPING;
    m_end_state=E_UC_TRANS_ST_IDLE;

}

void USER_CONTENT_STATE_MACHINE::PrepareSetSpeedWithoutStopping()
{

    m_current_state=E_UC_TRANS_ST_SET_STREAMING_STATUS;
    m_end_state=E_UC_TRANS_ST_RESUME_PUMPING;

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


void USER_CONTENT_STATE_MACHINE::HandleGetPosition()
{
    m_current_state=E_UC_TRANS_ST_HALT_PUMPING;
    
    /* if this is not set position or the ref point we need to set the position from is not the start and this is the 
       main chain then we query the curent position first so we can set the uc_parser later with the right position*/
    if( m_is_main)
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
	    GET_POSITION_METHOD method = E_GET_POS_METHOD_DISPLAYED_PTS; /* Use decoder PTS by default */

	    if(m_requested_transition_data.requested_speed < 0)
	    {
	        method = E_GET_POS_METHOD_INJECTED_CHUNK_TIME;
	    }
	    m_decoder_writer->GetPosition(method,GetPositionCallback, this);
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
    m_current_state=E_UC_TRANS_ST_FLUSH_DECODER;
    m_decoder_writer->SetSpeed(0,0);

    /* TBD: should be asynchronous */
    NotifyTransitionControlerOfStepCompleted();
}


void USER_CONTENT_STATE_MACHINE::HandleFlushDecoder()
{
    m_current_state=E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY;
    m_buffer_pump->EmptyBuffers(XTRUE,BufferPumpJobComplete, this);
}

void USER_CONTENT_STATE_MACHINE::HandleSetUcParserStrategy()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetUcParserStrategy");
    XBOOL is_playback_direction_forward = XTRUE; /* default is forward, will be set to false later on if needed */

    m_current_state=E_UC_TRANS_ST_SET_STREAMING_STATUS;

    /* if this is the main chain then we need to set the uc_parser and update the EOF flags in item*/
    if(m_is_main)
    {
	UpdateEofStatus();
	
	XDEBUG_TRACE1_0("setting initial position and strategy in uc_parser");
	if(    (m_requested_transition_data.strategy != E_UC_PLAY_STRATEGY_SMOOTH)
		&& (m_requested_transition_data.gap_duration < 0))
	{
	    /* playback direction is backward - required for seeking to prev key for requested position*/
	    is_playback_direction_forward = XFALSE;
	}
	m_uc_parser->SetInitialPosition(m_calculated_position, is_playback_direction_forward);
	
	m_uc_parser->ConfigurePlayStrategy(m_requested_transition_data.strategy, 
					   m_requested_transition_data.chunk_duration, 
					   m_requested_transition_data.gap_duration,
					   m_calculated_position);
	
    }

    NotifyTransitionControlerOfStepCompleted();
}



 

void USER_CONTENT_STATE_MACHINE::HandleSetStreamingStatus()
{
    m_current_state=E_UC_TRANS_ST_RESUME_PUMPING;
    if(m_is_main)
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
    NotifyTransitionControlerOfStepCompleted();
}
void USER_CONTENT_STATE_MACHINE::HandleResumeBuffering()
{
    m_current_state=E_UC_TRANS_ST_IDLE;
    m_decoder_writer->ResetStepFsm();

    m_buffer_pump->ControlBuffering(XTRUE , BufferPumpJobComplete ,this);
}

void USER_CONTENT_STATE_MACHINE::HandleResumePumping()
{
    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_STATE_MACHINE::HandleResumePumping");

    m_current_state=E_UC_TRANS_ST_RESUME_BUFFERING;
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


void USER_CONTENT_STATE_MACHINE::CalculatePositionToBeSet(FILTER_GET_POSITION_DATA *p_data, XBOOL has_advanced)
{

    XDEBUG_DEFINE_FUNC_INFO("USER_CONTENT_STATE_MACHINE::CalculatePositionToBeSet");
    XI64 time_in_milli64; 
    XULONG time_in_milli = 0;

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
	time_in_milli = MSUTILS::XI64Low(&(*p_data).u.pts) / PTS_FREQUENCY_IN_MILLI; 
	XI64SetLong(&time_in_milli64, 0 , time_in_milli); 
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
    m_was_position_calculated = XTRUE;
}

/*===========================================================================*/
void USER_CONTENT_STATE_MACHINE::UpdateEofStatus()
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateEofStatus");

    if(m_p_item->IsAtEdgeOfFile())
    {
        XDEBUG_TRACE1_2("Lower EOF flag, transition=%#x, speed=%d",
            m_requested_transition_data.transition,
            m_requested_transition_data.decoder_speed);
        m_p_item->SetEofStatus(XFALSE, XFALSE);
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
