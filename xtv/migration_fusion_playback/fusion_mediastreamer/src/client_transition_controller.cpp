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

/** @addtogroup client_transition_controller client_transition_controller
 * @{
 */
/**
 * 
 * @file   client_transition_controller.c 
 * @author Adi Katz
 * @date   Sun Feb 13 17:08:56 2011
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "item.hpp"
#include "client_transition_controller.hpp"
#include "streaming_sync.hpp"
#include "transition_controller.hpp"
#include "buffer_pump.hpp"
#include "display_chunk.hpp"
#include "ms_common.hpp"
extern "C"
{
#include "ms_utils.hpp"
#include "ms_xdebug.h"
#include "ms_types.h"
}

using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/** @} end addtogroup command_handler
 */


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CLIENT_TRANSITION_CONTROLLER_FILE_ID, "CLIENT_TRANSCONT");



/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
CLIENT_TRANSITION_CONTROLLER::CLIENT_TRANSITION_CONTROLLER()
{}

void CLIENT_TRANSITION_CONTROLLER::Construct(
    _in_ ITEM  			*p_item,
    _in_ BUFFERPUMP_FILTER 		*p_buffer_pump,
    _in_ STREAMING_SYNC_FILTER                   *p_sync_filter,
    _in_ MS_FILTER          		*p_sink_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("Constructor");
    XDEBUG_TRACE1_0("in");
    
    m_p_item 	    = p_item;
    m_p_buffer_pump = p_buffer_pump;
    m_p_sink_filter = p_sink_filter;
    m_p_sync_filter = p_sync_filter;

    m_is_buffering_enabled = XFALSE;
    m_is_pumping_enabled   = XFALSE;
    m_is_flush_cmd_recieved_after_stop = XFALSE;
    m_last_get_pos_method = E_GET_POS_METHOD_INVALID;

    m_current_is_key_frame = XFALSE;
    m_current_speed 	   = 1000;
    m_flushing_state 	   = E_CTC_FLUSHING_FSM_ST_IDLE;
    m_current_sync_num     = INITIAL_COMMAND_SYNC_NUMBER; 
    /* set the last position to invalid */
    XI64Set(&m_last_valid_position,&ms_minus_one64);
}

/*===========================================================================*/
CLIENT_TRANSITION_CONTROLLER::~CLIENT_TRANSITION_CONTROLLER()
{}

/*===========================================================================*/
void CLIENT_TRANSITION_CONTROLLER::HandleBufferingJob(
    _in_  XBOOL                  	 is_buffering_enabled,
    _in_  CLIENT_TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("CLIENT_TRANSCONT_HandleBufferingJob");
    XDEBUG_TRACE1_1("In is_buffering_enabled=%s", XBOOL_TO_STRING(is_buffering_enabled));
    
    if (m_callback.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else if (m_is_buffering_enabled == is_buffering_enabled) /* already in required state */
    {
	XDEBUG_ASSERT_ZERO("Buffering is already in the required mode");
	callback(m_p_item, MS_STATUS_OK);
    }
    else
    {
	/* save callback */
	m_callback.job_complete = callback;
	m_is_buffering_enabled = is_buffering_enabled;

	m_p_buffer_pump->ControlBuffering(	    
	    is_buffering_enabled,
	    BufferPumpJobComplete,
	    this);
    }

}

/*===========================================================================*/
void CLIENT_TRANSITION_CONTROLLER::HandlePumpingJob(
    _in_  XBOOL                  	 is_pumping_enabled,
    _in_  CLIENT_TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("CLIENT_TRANSCONT_HandlePumpingJob");
    XDEBUG_TRACE1_1("In is_pumping_enabled=%s", XBOOL_TO_STRING(is_pumping_enabled));
    
    if (m_callback.job_complete != NULL)
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    else if (m_is_pumping_enabled == is_pumping_enabled) /* already in required state */
    {
	XDEBUG_ASSERT_ZERO("Pumping is already in the required mode");
	callback(m_p_item, MS_STATUS_OK);
    }
    else
    {
	/* on stop-pumping - update flag which is required for PMT change scenario:
	 we want to know if a flush command is already received from server since we stopped pumping (here).
	 This flag is referred in CLIENT_TRANSCONT_UpdateSelection (PMT change) */
	if (is_pumping_enabled == XFALSE)
	{
	    m_is_flush_cmd_recieved_after_stop = XFALSE;
	}

	/* save callback */
	m_callback.job_complete = callback;
	m_is_pumping_enabled = is_pumping_enabled;

	m_p_buffer_pump->ControlPumping(	   
	    is_pumping_enabled,
	    BufferPumpJobComplete,
	    this);
    }
}


/*===========================================================================*/
/*
currently this function tells display chunk to set the maximum jitter possible [by passing 0]
it is possible to change this mechanism in the future and let CTC/client item/server item to decide on this value
*/
void CLIENT_TRANSITION_CONTROLLER::SetStreamingMode(
    _in_  STREAMING_MODE streaming_mode,
    _in_  CLIENT_TRANSCONT_SET_STREAMING_MODE_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetStreamingMode");
    CMD command; /* the command will be sent to the src filter */
    DISPLAY_FILTER *p_display = (DISPLAY_FILTER*)m_p_sink_filter;
    XDEBUG_TRACE1_0("IN");
    
    /* fire the command to the src filter */
    command.type = E_CMD_TYPE_DEST;
    command.data.dest_cmd.tag = E_DEST_CMD_STREAMING_MODE;
    command.data.dest_cmd.data.streaming_mode.mode = streaming_mode;
    m_p_item->GetFirstFilter()->Command(&command);

    /* Set the display filter to the proper mode */
    if (m_callback.set_streaming_mode_callback == NULL)
    {
	m_callback.set_streaming_mode_callback = callback;
	
	/*call Display Chunk to set the streaming type  */  
	p_display->ConfigureClockSyncJitterWithESFilterReset(
	    m_p_item->GetXconnection(),
	    streaming_mode,
	    this,
	    NotifySetStreamingModeComplete);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Client transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
}

/*===========================================================================*/
/* 
   flush should do:
   1. buffer_pump_halt_pumping
   2. buffer_pump_empty_buffers
   3. set sync filter number
   4. buffer_pump_resume_pumping
   5. call cb
*/
void CLIENT_TRANSITION_CONTROLLER::Flush(
    _in_  int                             	 sync_num,
    _in_  CLIENT_TRANSCONT_FLUSH_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("Flush");
    CTC_FLUSHING_FSM_EVENT event;
    XDEBUG_TRACE1_0("In");

    /* update current_sync_num locally (will be refered in FlushingFsm) */
    m_current_sync_num = sync_num;

    if (m_callback.flush_complete == NULL)
    {
	/* update the below flag to indicate that flush command has been received 
	 (referred in CLIENT_TRANSCONT_UpdateSelection) */
	m_is_flush_cmd_recieved_after_stop = XTRUE;

	/* save callback */	
	m_callback.flush_complete = callback;
	m_is_setting_speed = XFALSE;

	/* save flush information for latter usage*/
	/* @todo pending_sync_num */

	event.type = E_CTC_FLUSHING_EV_HALT_PUMPING;
	event.ms_status = MS_STATUS_OK;
	FlushingFsm(&event);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Client transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
    }
    
}

/*===========================================================================*/
/* 
if should_flush = false
  1. SendSpeedCmd
  2. call cb
else 
  1. buffer_pump_halt_pumping
  2. buffer_pump_empty_buffers
  3. SendSpeedCmd
  4. set sync filter number
  5. buffer_pump_resume_pumping
  6. call cb

save the new speed as current speed

*/
void CLIENT_TRANSITION_CONTROLLER::SetSpeed(
    _in_ int32_t            	 	 	 new_speed,
    _in_ XBOOL 	 			 	 should_flush,
    _in_ XBOOL 	 			 	 is_key_frame,
    _in_ int 	 			 	 key_frame_display_interval,
    _in_ int                             	 sync_num,
    _in_ CLIENT_TRANSCONT_SET_SPEED_COMPLETE 	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");
    MS_STATUS ms_status;
    CTC_FLUSHING_FSM_EVENT event;

    XDEBUG_TRACE1_6("-MS_STREAM- xcon=0x%x - new_speed=%d, should_flush=%s, is_key_frame=%s, key_frame_display_interval=%d, sync_num=%d",
			m_p_item->GetXconnection(),
			new_speed,
		    XBOOL_TO_STRING(should_flush),
		    XBOOL_TO_STRING(is_key_frame),
		    key_frame_display_interval,
		    sync_num);
    if (m_p_item->IsAtEdgeOfFile()) 
    {
	/* if moving from edge of file, lower eof flag */
	if (new_speed !=  0 )
	{
	    XDEBUG_WARN1_0("LOWER EOF flag "); 
	    /* lower the eof flag in the Item, since we have moved to
	       a position away from eof */
	    m_p_item->SetEofStatus(XFALSE, XFALSE);
	    
	}
	
    }
    m_current_speed = new_speed; 
	/* sanity check */
    if (m_callback.set_speed_complete == NULL)
    {
	if (should_flush == XTRUE)  /* discard content */
	{
	    /* save callback */
	    m_callback.set_speed_complete = callback;
	    m_is_setting_speed = XTRUE;
	    
	    /* save speed information for latter usage*/
	    m_pending_speed = new_speed;
	    m_pending_is_key_frame = is_key_frame;
	    m_pending_key_frame_display_interval = key_frame_display_interval;

	    /* update current_sync_num locally (will be refered in FlushingFsm) */
	    m_current_sync_num = sync_num;
	    /*AKATZ  @todo pending_sync_num */
	    
	    event.type = E_CTC_FLUSHING_EV_HALT_PUMPING;
	    event.ms_status = MS_STATUS_OK;
	    FlushingFsm(&event);
	}
	else
	{
	    /* keep content */
	    if ((sync_num == m_current_sync_num) || 
		(sync_num == INITIAL_COMMAND_SYNC_NUMBER) ||
                (m_current_sync_num == INITIAL_COMMAND_SYNC_NUMBER) ||
                (m_current_sync_num == DISCARD_DATA_SYNC_NUMBER) ||
                (m_current_sync_num == FORCE_STALLING_SYCN_NUMBER))
	    {
		SendSetSpeedCommand(new_speed, is_key_frame, key_frame_display_interval);

                if (sync_num != m_current_sync_num)
                {
		    m_current_sync_num = sync_num;
		    /* update sync filter with the new sync number */
		    XDEBUG_TRACE1_1("Calling sync filter with sync num = %d", m_current_sync_num);
		    ms_status = m_p_sync_filter->SetSyncNumber(m_current_sync_num);
		    MS_ASSERT(ms_status == MS_STATUS_OK);
                }

                callback(m_p_item, new_speed, MS_STATUS_OK);
            }
	    else
	    {
		XDEBUG_ASSERT_ZERO("m_current_sync_num is incorrect! return MS_STATUS_ERROR");
		callback(m_p_item, new_speed, MS_STATUS_ERROR);
	    }
	}
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Client transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, new_speed, MS_STATUS_ERROR);
    }
    
    
}

/*===========================================================================*/
void CLIENT_TRANSITION_CONTROLLER::GetPosition(
    _in_ GET_POSITION_METHOD 				 method,
    _in_ CLIENT_TRANSCONT_GET_POSITION_COMPLETE  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPosition");
    XDEBUG_TRACE1_0("In");

    if (m_callback.get_position_complete == NULL)
    {
	/* save callback */
	m_callback.get_position_complete = callback;

	/* save last method used */
	m_last_get_pos_method = method;

	/* AKATZ - do we need to check transition state ?? or we truct in item*/
	m_p_sink_filter->GetPosition(
			   method,
			   FilterGetPositionCallback,
	    this);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, ms_max64, MS_STATUS_ERROR);
    }

}

/*===========================================================================*/
void CLIENT_TRANSITION_CONTROLLER::UpdateSelection(
    _in_  CLIENT_TRANSCONT_UPDATE_SELECTION_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("CLIENT_TRANSCONT_UpdateSelection");
    MS_STATUS status;
    XDEBUG_TRACE1_0("In");

    /* on PMT change - pumping is stopped and then flush command should be received from server.
       since the flush command can be recieved before or after CLIENT_TRANSCONT_UpdateSelection is called (due to race conditions),
       we want to flush the buffers and to discard "old" data - only if flush command is NOT received yet, since we last stopped pumping.
       otherwise - we should do nothing here (because buffers were already flushed */

    if (m_is_flush_cmd_recieved_after_stop == XFALSE)
    {
	/* flush buffers and set sync-number to an arbitrary high number - in order to enforce 
	   sync-filter to discard data till flush command will be received from the server */

	if (m_callback.update_selection_complete == NULL)
	{
	    XDEBUG_TRACE1_0("SCSI object was updated and flush command was not yet received from server, so meanwhile - flushing and discarding data");
	    /* save callback */
	    m_callback.update_selection_complete = callback;

	    /* update sync filter with the new sync number */
	    m_current_sync_num = FORCE_STALLING_SYCN_NUMBER;
	    XDEBUG_TRACE1_1("Calling sync filter with sync num = %d", m_current_sync_num);
	    status = m_p_sync_filter->SetSyncNumber(m_current_sync_num);
	    MS_ASSERT(status == MS_STATUS_OK);
	
	    /* assuming pumping is already halted (stop should be called before SCSI is updated), so just emptying buffers */
	    /* but before emptying buffers - save the current displayed-position, 
	       so that next GET_POS command from server (which is expected in PMT-change scenario)
	       will not fail */
	    if (m_last_get_pos_method == E_GET_POS_METHOD_INVALID)
	    {
		/* by default - try displayed-pos method */
		m_last_get_pos_method = E_GET_POS_METHOD_DISPLAYED_PTS;
	    }
	    m_p_sink_filter->GetPosition(m_last_get_pos_method,
					 UpdateSelectionGetPositionCallback,
					 (void*)this);
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("Client transition controller is currently busy doing "
			       "another operation");
	    callback(m_p_item, MS_STATUS_ERROR);
	}
    }
    else
    {
	XDEBUG_TRACE1_0("Already received flush command after halt pumping, so do nothing here...");
	callback(m_p_item, MS_STATUS_OK);
    }
}

/**
 * @brief Callback from buffer pump when the it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void CLIENT_TRANSITION_CONTROLLER::BufferPumpJobComplete(
    _in_ void           *p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferPumpJobComplete");
    CLIENT_TRANSITION_CONTROLLER *p_client_transition_controller = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;

    /* restore callback */
    TRANSCONT_JOB_COMPLETE callback =
	p_client_transition_controller->m_callback.job_complete;
    XDEBUG_TRACE1_1("In , result = %d", result);
    p_client_transition_controller->m_callback.job_complete = NULL;

    /* get back to item */
    callback(p_client_transition_controller->m_p_item, result);
}

/**
 * @brief Callback from buffer pump when the it finished performing EmptyBuffers call
 * from the transition controller, during UpdateSelection.
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void CLIENT_TRANSITION_CONTROLLER::UpdateSelectionEmptyBuffersComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateSelectionEmptyBuffersComplete");
    CLIENT_TRANSITION_CONTROLLER *p_client_transition_controller =
	(CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    /* restore callback */
    CLIENT_TRANSCONT_UPDATE_SELECTION_COMPLETE callback =
        p_client_transition_controller->m_callback.update_selection_complete;

    XDEBUG_TRACE1_1("In , result = %d", result);
    p_client_transition_controller->m_callback.update_selection_complete = NULL;

    /* get back to item */
    callback(p_client_transition_controller->m_p_item, result);
}

/**
 * @brief Callback from buffer pump when the it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void CLIENT_TRANSITION_CONTROLLER::PumingHaltComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PumingHaltComplete");
    CTC_FLUSHING_FSM_EVENT event;
    CLIENT_TRANSITION_CONTROLLER *p_client_transition_controller = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %d", result);

    event.type = E_CTC_FLUSHING_EV_PUMPING_HALTED;
    event.ms_status = result;
    p_client_transition_controller->FlushingFsm(&event);
}

/**
 * @brief Callback from buffer pump when the it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void CLIENT_TRANSITION_CONTROLLER::PumingResumeComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PumingResumeComplete");
    CTC_FLUSHING_FSM_EVENT event;
    CLIENT_TRANSITION_CONTROLLER *p_this = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %d", result);

    event.type = E_CTC_FLUSHING_EV_PUMPING_RESUMED;
    event.ms_status = result;
    p_this->FlushingFsm(&event);
}

/*===========================================================================*/
/**
 * @brief Callback from buffer pump that buffers are empty.
 *
 * @param p_item Pointer to the item
 * @param ms_status Result of resuming pumping
 *
 */
void CLIENT_TRANSITION_CONTROLLER::BuffersEmptiedCallback(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS       ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BuffersEmptiedCallback");
    CTC_FLUSHING_FSM_EVENT event;
    CLIENT_TRANSITION_CONTROLLER *p_this = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %s", MS_COMMON::StatusToString(ms_status));

    event.type = E_CTC_FLUSHING_EV_BUFFER_EMPTIED;
    event.ms_status = ms_status;
    p_this->FlushingFsm(&event);
}

void CLIENT_TRANSITION_CONTROLLER::UpdateSelectionGetPositionCallback(
    _in_ void                    *p_user_data,
    _in_ XBOOL                    has_advanced,
    _in_ FILTER_GET_POSITION_DATA pos_data,
    _in_ MS_STATUS                ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateSelectionGetPositionCallback");

    CLIENT_TRANSITION_CONTROLLER        *p_this = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    XI64                                 pos_value;

    if (ms_status == MS_STATUS_OK)
    {
        if(pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PTS)
        { 
            pos_value = pos_data.u.pts;
        }
        else if (pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER)
        {
            pos_value = pos_data.u.packet_number;
        }
        else
        {
            MS_ASSERT_ZERO("shouldn't reach here");
        }

        XDEBUG_TRACE1_6("xcon = %d, got ms_status = %s data type = %s data value=(%ld, %lu), has_advanced = %s",
                        p_this->m_p_item->GetXconnection(),
                        MS_COMMON::StatusToString(ms_status),
                        (pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PTS ) ? "DATA_TYPE_PTS" : "DATA_TYPE_PACKET_NUMBER",
                        MSUTILS::XI64Hi(&pos_value),
                        MSUTILS::XI64Low(&pos_value),
                        XBOOL_TO_STRING(has_advanced));

        /*only if the result is valid - save it as the last position value */
        if (MSUTILS::XI64Hi(&pos_value) >= 0)
        {
            XDEBUG_TRACE1_0("saved last retrieved position");
	    XI64Set(&p_this->m_last_valid_position, &pos_value);
        }
    }
    else
    {
	XDEBUG_TRACE1_1("got ms_status = %s", MS_COMMON::StatusToString(ms_status));
    }
    
/* After retrieving the position from the decoder, we can call EmptyBuffers */
    p_this->m_p_buffer_pump->EmptyBuffers(XFALSE,
					       UpdateSelectionEmptyBuffersComplete,
					       (void*)p_this);
}

/** 
 * @brief callback from display chunk with current pts
 * @pre 
 * 
 * @param p_item 
 * @param has_advanced 
 * @param pos_data 
 * @param ms_status 
 * 
 * @temporal synchronous, immediate
 */
void CLIENT_TRANSITION_CONTROLLER::FilterGetPositionCallback(
    _in_ void                    *p_user_data,
    _in_ XBOOL     	          has_advanced,
    _in_ FILTER_GET_POSITION_DATA pos_data,
    _in_ MS_STATUS 	          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FilterGetPositionCallback");

    CLIENT_TRANSITION_CONTROLLER        *p_this = (CLIENT_TRANSITION_CONTROLLER*)p_user_data; 
    XI64 				 pos_value = ms_zero64;
    /* restore callback */
    TRANSCONT_GET_POSITION_COMPLETE callback 	= 
	p_this->m_callback.get_position_complete;
    p_this->m_callback.get_position_complete = NULL;

    if (ms_status == MS_STATUS_OK)
    {
        if(pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PTS)
        {
      	    pos_value = pos_data.u.pts;
        }
        else if (pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER)
        {
            pos_value = pos_data.u.packet_number;
        }
        else
        {
            MS_ASSERT_ZERO("shouldn't reach here");
        }
        XDEBUG_TRACE1_6("xcon = %d, got ms_status = %s data type = %s data value=(%ld, %lu), has_advanced = %s",
		        p_this->m_p_item->GetXconnection(),
		        MS_COMMON::StatusToString(ms_status),
		        (pos_data.type == E_FILTER_GET_POSITION_DATA_TYPE_PTS ) ? "DATA_TYPE_PTS" : "DATA_TYPE_PACKET_NUMBER",
		        MSUTILS::XI64Hi(&pos_value),
		        MSUTILS::XI64Low(&pos_value),
		        XBOOL_TO_STRING(has_advanced));
    }    
    else
    {
        XDEBUG_WARN1_2("xcon = %d, got ms_status = %s",
		        p_this->m_p_item->GetXconnection(),
		        MS_COMMON::StatusToString(ms_status));
        has_advanced = XFALSE;
    }

    /* if the returned position is negative (invalid PTS which is returned from the decoder if no frame was decoded since it last flushed)
       or we have some error in PTS retrieve , Then return the last saved position - instead.
       Otherwise - save the returned position as the last retrieved position */
    if (has_advanced == XTRUE)
    {
	XI64Set(&p_this->m_last_valid_position, &pos_value);
	XDEBUG_TRACE1_0("Saved last retrieved position");
    }
    else
    {
	if(XI64Equal(&(p_this->m_last_valid_position),&ms_minus_one64))
	{
	    XDEBUG_TRACE1_0("The retrived position is invalid and no valid last position was saved, return MS_STATUS_ERROR.");
	    ms_status = MS_STATUS_ERROR;
	}
	else
	{
	    XI64Set(&pos_value, &p_this->m_last_valid_position);
	    XDEBUG_TRACE1_2("The retrived position is invalid, return previous retrieved position: (%ld, %lu)",
			    MSUTILS::XI64Hi(&pos_value),
			    MSUTILS::XI64Low(&pos_value));
	    ms_status = MS_STATUS_OK;

	}
	
    }
    
    /* notify item */
    callback(p_this->m_p_item, pos_value, ms_status);
}

/*===========================================================================*/
/** 
 * @brief Send a speed command with the given params to the source
 * 
 * @param p_this Pointer to this object
 * @param speed 
 * @param is_key_frame 
 * @param key_frame_display_interval 
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::SendSetSpeedCommand(
    _in_ int32_t        		 speed,
    _in_ XBOOL 	 			 is_key_frame,
    _in_ int 	 			 key_frame_display_interval)
{
    XDEBUG_DEFINE_FUNC_INFO("SendSetSpeedCommand");

    CMD command;
    XDEBUG_TRACE1_1("Sending spped command, speed=%d", speed);

    /* build the command according to the current strategy */
    command.type = E_CMD_TYPE_DEST;
    command.data.dest_cmd.tag = E_DEST_CMD_SET_SPEED_TAG;
    command.data.dest_cmd.data.set_speed_data.p_item = m_p_item;
    command.data.dest_cmd.data.set_speed_data.speed = speed;

    /* client TM doesn't support smooth rewind for now */
    command.data.dest_cmd.data.set_speed_data.is_reverse_blocks = XFALSE;
    command.data.dest_cmd.data.set_speed_data.is_key_frame = is_key_frame;
    command.data.dest_cmd.data.set_speed_data.key_frame_display_interval = key_frame_display_interval;

    /* fire the command */
    m_p_item->GetFirstFilter()->Command(&command);

    return;
}



/*===========================================================================*/
/* Flushng FSM */
/*===========================================================================*/

/** 
 * @brief This FSM is used to flush the chain buffer 
 * 
 * @param p_this  Pointer to this object
 * @param p_event  Pointer to the event that occured
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::FlushingFsm(_in_ const CTC_FLUSHING_FSM_EVENT 	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FlushingFsm");

    XDEBUG_TRACE1_2(
	"IN received event %s at state %s",
	FlushingFsmEventToString(p_event->type),
	FlushingFsmStateToString(m_flushing_state));

    /* sanity check */
    MS_ASSERT((m_flushing_state > E_CTC_FLUSHING_FSM_ST_INVALID ) &&
	      ( m_flushing_state < E_CTC_FLUSHING_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_CTC_FLUSHING_EV_INVALID ) && 
	      ( p_event->type < E_CTC_FLUSHING_EV_LAST));  

    MS_XERR_AB(p_event->ms_status == MS_STATUS_OK);
    
    switch (p_event->type)
    {
	case E_CTC_FLUSHING_EV_HALT_PUMPING:
	    HandleFlushingEventHaltPumping();
	    break;
	case  E_CTC_FLUSHING_EV_PUMPING_HALTED:
	    HandleFlushingEventPumpingHalted();
	    break;
	case E_CTC_FLUSHING_EV_BUFFER_EMPTIED:
	    HandleFlushingEventBufferEmptied();
	    break;
	case E_CTC_FLUSHING_EV_PUMPING_RESUMED:
	    HandleFlushingEventPumpingResumed();
	    break;
	case E_CTC_FLUSHING_EV_INVALID:
	case E_CTC_FLUSHING_EV_LAST:
	    MS_ASSERT_ZERO("Invalid event");
	    break;
    }    

XDEBUG_EXIT_POINT:
    if(p_event->ms_status != MS_STATUS_OK)
    {
	NotifyOperationComplete(p_event->ms_status);
    }
}
 
/** 
 * @brief Changes state in the flushing fsm.
 * 
 * @param p_this Pointer to this object
 * @param new_state the state to switch to. 
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::FlushingFsmSetState(_in_ CTC_FLUSHING_FSM_STATE 		 new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FlushingFsmSetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
		    FlushingFsmStateToString( m_flushing_state),
                    FlushingFsmStateToString(new_state));
    m_flushing_state = new_state;
}


/** 
 * @brief Event handler of a halt pumping event in the flushing fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::HandleFlushingEventHaltPumping()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushingEventHaltPumping");

    XDEBUG_TRACE3_0("");
    CTC_FLUSHING_FSM_EVENT event;
    
    switch (m_flushing_state)
    {
        case E_CTC_FLUSHING_FSM_ST_IDLE:
	    FlushingFsmSetState(E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED);
	    /* only if pumping is not already halted - halt pumping. otherwise - move immediatelly to PUMPING_HALTED state */
            if (m_is_pumping_enabled)
            {
                m_p_buffer_pump->ControlPumping(XFALSE,
						PumingHaltComplete,
						(void*)this);
            }
            else
            {
                XDEBUG_TRACE1_0("No need to halt pumping since pumping is already halted. moving directly to PUMPING_HALTED state.");
                event.type = E_CTC_FLUSHING_EV_PUMPING_HALTED;
                event.ms_status = MS_STATUS_OK;
                FlushingFsm(&event);
            }
    break;
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED:
        case E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY:
        case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED:

	case E_CTC_FLUSHING_FSM_ST_INVALID:
	case E_CTC_FLUSHING_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/** 
 * @brief Event handler of a pumping halted event in the flushing fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::HandleFlushingEventPumpingHalted()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushingEventPumpingHalted");

    XDEBUG_TRACE3_0("");
    
    switch (m_flushing_state)
    {
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED:
	    FlushingFsmSetState(E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY);
	    XDEBUG_TRACE1_0("flush buffers, reset last saved position"); 
	    XI64Set(&m_last_valid_position,&ms_minus_one64);

	    m_p_buffer_pump->EmptyBuffers( 
				    XFALSE, 
		BuffersEmptiedCallback,
		this);
	    break;
        case E_CTC_FLUSHING_FSM_ST_IDLE:
        case E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY:
        case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED:

	case E_CTC_FLUSHING_FSM_ST_INVALID:
	case E_CTC_FLUSHING_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/** 
 * @brief Event handler of a buffers emptied event in the flushing fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::HandleFlushingEventBufferEmptied()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushingEventBufferEmptied");

    MS_STATUS status;
    XDEBUG_TRACE3_0("");

    switch (m_flushing_state)
    {
        case E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY:
	    if (m_is_setting_speed)
	    {
		SendSetSpeedCommand( 
		    m_pending_speed, 
		    m_pending_is_key_frame,
		    m_pending_key_frame_display_interval);
	    }

	    /* update sync filter with the new sync number */
	    XDEBUG_TRACE1_1("Calling sync filter with sync num = %d", m_current_sync_num);
	    status = m_p_sync_filter->SetSyncNumber(m_current_sync_num);
	    MS_ASSERT(status == MS_STATUS_OK);
            if (m_is_pumping_enabled)
            {
                FlushingFsmSetState(E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED);
                m_p_buffer_pump->ControlPumping(XTRUE,
					      PumingResumeComplete,
					      (void*)this);
            }
	    else
            {
                XDEBUG_TRACE1_0("Not resuming pumping since pumping is currently disabled");
                FlushingFsmSetState(E_CTC_FLUSHING_FSM_ST_IDLE);
                NotifyOperationComplete(MS_STATUS_OK);
            }

	    break;
        case E_CTC_FLUSHING_FSM_ST_IDLE:
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED:
        case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED:

	case E_CTC_FLUSHING_FSM_ST_INVALID:
	case E_CTC_FLUSHING_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/** 
 * @brief Event handler of a resume pumping event in the flushing fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::HandleFlushingEventPumpingResumed()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFlushingEventPumpingResumed");
    
    XDEBUG_TRACE3_0("");
    
    switch (m_flushing_state)
    {
        case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED:
	    FlushingFsmSetState(E_CTC_FLUSHING_FSM_ST_IDLE);
	    
	    NotifyOperationComplete(MS_STATUS_OK);
	    break;
        case E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY:
        case E_CTC_FLUSHING_FSM_ST_IDLE:
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED:

	case E_CTC_FLUSHING_FSM_ST_INVALID:
	case E_CTC_FLUSHING_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/** 
 * @brief notify item the requested operation is complete
 * 
 * @param p_this Pointer to this object
 * @param result result of the completed operation
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::NotifyOperationComplete(_in_ MS_STATUS 			 result)
{
    CLIENT_TRANSCONT_FLUSH_COMPLETE 	flush_cb;
    CLIENT_TRANSCONT_SET_SPEED_COMPLETE set_speed_cb;

    if(m_is_setting_speed == XTRUE)
    {
	set_speed_cb = m_callback.set_speed_complete;
	m_callback.set_speed_complete = NULL;
	
	/* notify item */
	set_speed_cb(m_p_item, m_pending_speed, result);
    }
    else
    {
	flush_cb = m_callback.flush_complete;
	m_callback.flush_complete = NULL;
	
	/* notify item */
	flush_cb(m_p_item, result);
    }
}

/** 
 * @brief notify item the requested operation is complete
 * 
 * @param p_this Pointer to this object
 * @param result result of the completed operation
 * 
 * @temporal synchronous, immediate 
 */
void CLIENT_TRANSITION_CONTROLLER::NotifySetStreamingModeComplete(_in_ void 	        *p_user_data,
								  _in_ MS_STATUS 	 result,
								  _in_ uint32_t       jitter_set_in_clocksync)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NotifySetStreamingModeComplete");
    XDEBUG_TRACE1_0("IN");
    ITEM_VARIABLE item_var;
    ITEM *p_item; 

    CLIENT_TRANSITION_CONTROLLER *p_this = (CLIENT_TRANSITION_CONTROLLER*)p_user_data;
    p_item = p_this->m_p_item;
    /*save the jitter that was set in clock sync  */
    item_var.type = E_ITEM_VAR_TYPE_CLOCKSYNC_JITTER_SET_ON_CLIENT;
    item_var.u.clocksync_jitter_set_on_client.value = jitter_set_in_clocksync;
    p_item->SetVariable(&item_var);
    /*notify item  */
    CLIENT_TRANSCONT_SET_STREAMING_MODE_COMPLETE cb;
    cb = p_this->m_callback.set_streaming_mode_callback;
    p_this->m_callback.set_streaming_mode_callback = NULL;

    cb(p_item,result);    
}


/* printing functions are not compiled in non_debug version */
//#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/** 
 * @brief returns a string representation of a CTC_FLUSHING_FSM_EVENT_TYPE
 * 
 * @param event_type a CTC_FLUSHING_FSM_EVENT_TYPE
 * 
 * @return a string matching the event_type
 * 
 * @temporal synchronous, immediate 
 */
const char* CLIENT_TRANSITION_CONTROLLER::FlushingFsmEventToString(
    _in_ CTC_FLUSHING_FSM_EVENT_TYPE event_type )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlushingFsmEventToString");

    switch(event_type) 
    {
	case E_CTC_FLUSHING_EV_INVALID:
	    return "E_CTC_FLUSHING_EV_INVALID";
	case E_CTC_FLUSHING_EV_HALT_PUMPING:
	    return "E_CTC_FLUSHING_EV_HALT_PUMPING";
	case E_CTC_FLUSHING_EV_PUMPING_HALTED:
	    return "E_CTC_FLUSHING_EV_PUMPING_HALTED";
	case E_CTC_FLUSHING_EV_BUFFER_EMPTIED:
	    return "E_CTC_FLUSHING_EV_BUFFER_EMPTIED";
	case E_CTC_FLUSHING_EV_PUMPING_RESUMED:
	    return "E_CTC_FLUSHING_EV_PUMPING_RESUMED";
	case E_CTC_FLUSHING_EV_LAST:
	    return "E_CTC_FLUSHING_EV_LAST";
    }


    MS_ASSERT_ZERO("Invalid CTC_FLUSHING_FSM_EVENT_TYPE to print");
    return "Illegal CTC_FLUSHING_FSM_EVENT_TYPE";
}

/** 
 * @brief returns a string representation of a CTC_FLUSHING_FSM_STATE
 * 
 * @param flushing_fsm_state a CTC_FLUSHING_FSM_STATE  
 * 
 * @return a string matching the flushing_fsm_state
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 */
const char* CLIENT_TRANSITION_CONTROLLER::FlushingFsmStateToString(
    _in_ CTC_FLUSHING_FSM_STATE flushing_fsm_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlushingFsmStateToString");

    switch(flushing_fsm_state) 
    {
	case E_CTC_FLUSHING_FSM_ST_INVALID:
	    return "E_CTC_FLUSHING_FSM_ST_INVALID";
	case E_CTC_FLUSHING_FSM_ST_IDLE:
	    return "E_CTC_FLUSHING_FSM_ST_IDLE";
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED:
	    return "E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED";
	case E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY:
	    return "E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY";
	case E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED:
	    return "E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED";
	case E_CTC_FLUSHING_FSM_ST_LAST:
	    return "E_CTC_FLUSHING_FSM_ST_LAST";
    }


    MS_ASSERT_ZERO("Invalid CTC_FLUSHING_FSM_STATE to print");
    return "Illegal CTC_FLUSHING_FSM_STATE";
}
//#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
