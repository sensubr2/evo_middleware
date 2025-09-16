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

/** @addtogroup udp_transition_controller udp_transition_controller
 * @{
 */
/**
 * 
 * @file   udp_transition_controller.c 
 * @author Dafna Kidron
 * @date   Dec 22 17:08:56 2011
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
#include "udp_transition_controller.hpp"
#include "buffer_pump.hpp"
#include "pull_netsrc.hpp"
extern "C"
{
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
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UDP_TRANSITION_CONTROLLER_FILE_ID, "UDP_TRANSCONT");

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
UDP_TRANSITION_CONTROLLER::UDP_TRANSITION_CONTROLLER()
{
    m_multicast_update_state = E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE;
    m_is_buffering_enabled = XFALSE;
    m_is_pumping_enabled   = XFALSE;
    m_p_source_filter = (MS_FILTER*)XNULL;
    m_p_sink_filter      = (MS_FILTER*)XNULL;  
    m_p_buffer_pump = (BUFFERPUMP_FILTER*)XNULL;
    m_p_item = NULL;

}

MS_STATUS UDP_TRANSITION_CONTROLLER::Construct(_in_ ITEM  			*p_item,
						 _in_ BUFFERPUMP_FILTER 		*p_buffer_pump,
						 _in_ MS_FILTER          		*p_source_filter,
						 _in_ MS_FILTER          		*p_sink_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("Constructor");
    XDEBUG_TRACE1_0("in");
    
    m_p_item 	       	 = p_item;
    m_p_buffer_pump      = p_buffer_pump;
    m_p_source_filter    = p_source_filter;
    m_p_sink_filter      = p_sink_filter;

    m_is_buffering_enabled = XFALSE;
    m_is_pumping_enabled   = XFALSE;

    m_multicast_update_state = E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE;

    return MS_STATUS_OK;
}

/*===========================================================================*/
UDP_TRANSITION_CONTROLLER::~UDP_TRANSITION_CONTROLLER()
{}

/*===========================================================================*/
void UDP_TRANSITION_CONTROLLER::HandleBufferingJob(
    _in_  XBOOL                  	 is_buffering_enabled,
    _in_  UDP_TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UDP_TRANSITION_CONTROLLER::HandleBufferingJob");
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
void UDP_TRANSITION_CONTROLLER::HandlePumpingJob(
    _in_  XBOOL                  	 is_pumping_enabled,
    _in_  UDP_TRANSCONT_JOB_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UDP_TRANSITION_CONTROLLER::HandlePumpingJob");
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
	/* save callback */
	m_callback.job_complete = callback;
	m_is_pumping_enabled = is_pumping_enabled;

	m_p_buffer_pump->ControlPumping(	   
	    is_pumping_enabled,
	    BufferPumpJobComplete,
	    this);
    }
}


void UDP_TRANSITION_CONTROLLER::UpdateMulticastAddrs(
    _in_ UDP_TRANSCONT_UPDATE_MULTICAST_COMPLETE  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UDP_TRANSITION_CONTROLLER::UpdateMulticastAddrs");
    BTC_UPDATE_MULTICAST_FSM_EVENT event;
    XDEBUG_TRACE1_0("In");

    if (m_callback.update_multicast_complete == NULL)
    {
	/* save callback */	
	m_callback.update_multicast_complete = callback;
	if (m_is_buffering_enabled)
	{
	    event.type = E_BTC_UPDATE_MULTICAST_EV_HALT_BUFFERING;
	}
	else
	{
	    UpdatingMulticastFsmSetState(E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED);
	    event.type = E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED;
	}
	event.ms_status = MS_STATUS_OK;
	UpdatingMulticastFsm(&event);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Udp transition controller is currently busy doing "
			   "another operation");
	callback(m_p_item, MS_STATUS_ERROR);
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
void UDP_TRANSITION_CONTROLLER::BufferPumpJobComplete(
    _in_ void           *p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferPumpJobComplete");
    UDP_TRANSITION_CONTROLLER *p_udp_transition_controller = (UDP_TRANSITION_CONTROLLER*)p_user_data;

    /* restore callback */
    UDP_TRANSCONT_JOB_COMPLETE callback =
	p_udp_transition_controller->m_callback.job_complete;
    XDEBUG_TRACE1_1("In , result = %d", result);
    p_udp_transition_controller->m_callback.job_complete = NULL;

    /* get back to item */
    callback(p_udp_transition_controller->m_p_item, result);
}


/**
 * @brief Callback from buffer pump when the it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void UDP_TRANSITION_CONTROLLER::BufferingHaltComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferingHaltComplete");
    BTC_UPDATE_MULTICAST_FSM_EVENT event;
    UDP_TRANSITION_CONTROLLER *p_udp_transition_controller = (UDP_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %d", result);

    event.type = E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED;
    event.ms_status = result;
    p_udp_transition_controller->UpdatingMulticastFsm(&event);
}

/**
 * @brief Callback from pull_netsrc when it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void UDP_TRANSITION_CONTROLLER::MulticastUpdateComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MulticastUpdateComplete");
    BTC_UPDATE_MULTICAST_FSM_EVENT event;
    UDP_TRANSITION_CONTROLLER *p_udp_transition_controller = (UDP_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %d", result);

    event.type = E_BTC_UPDATE_MULTICAST_EV_MULTICAST_UPDATED;
    event.ms_status = result;
    p_udp_transition_controller->UpdatingMulticastFsm(&event);
}

/**
 * @brief Callback from buffer pump when it finished performing the call
 * from the transition controller
 *
 * @param p_item Pointer to the item.
 * @param result Pointer to the result
 *
 */
void UDP_TRANSITION_CONTROLLER::BufferingResumeComplete(
    _in_ void 		*p_user_data,
    _in_ MS_STATUS 	 result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferingResumeComplete");
    BTC_UPDATE_MULTICAST_FSM_EVENT event;
    UDP_TRANSITION_CONTROLLER *p_udp_transition_controller = (UDP_TRANSITION_CONTROLLER*)p_user_data;
    XDEBUG_TRACE1_1("In , result = %d", result);

    event.type = E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED;
    event.ms_status = result;
    p_udp_transition_controller->UpdatingMulticastFsm(&event);
}

/*===========================================================================*/
/* Updating multicast FSM */
/*===========================================================================*/

/** 
 * @brief This FSM is used to update the net-layer's multicast addresses, what should be done when buffering is halted. 
 * 
 * @param p_this  Pointer to this object
 * @param p_event  Pointer to the event that occured
 * 
 * @temporal synchronous, immediate 
 */
void UDP_TRANSITION_CONTROLLER::UpdatingMulticastFsm(_in_ const BTC_UPDATE_MULTICAST_FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdatingMulticastFsm");

    XDEBUG_TRACE1_2(
	"IN received event %s at state %s",
	UpdatingMulticastFsmEventToString(p_event->type),
	UpdatingMulticastFsmStateToString(m_multicast_update_state));

    /* sanity check */
    MS_ASSERT((m_multicast_update_state > E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID) &&
	      ( m_multicast_update_state < E_BTC_UPDATE_MULTICAST_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_BTC_UPDATE_MULTICAST_EV_INVALID ) && 
	      ( p_event->type < E_BTC_UPDATE_MULTICAST_EV_LAST));  

    MS_XERR_AB(p_event->ms_status == MS_STATUS_OK);
    
    switch (p_event->type)
    {
	case E_BTC_UPDATE_MULTICAST_EV_HALT_BUFFERING:
	    HandleUpdatingMulticastEventHaltBuffering();
	    break;
	case  E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED:
	    HandleUpdatingMulticastEventBufferingHalted();
	    break;
	case E_BTC_UPDATE_MULTICAST_EV_MULTICAST_UPDATED:
	    HandleUpdatingMulticastEventMulticastUpdated();
	    break;	    
	case E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED:
	    HandleUpdatingMulticastEventBufferingResumed();
	    break;
	case E_BTC_UPDATE_MULTICAST_EV_INVALID:
	case E_BTC_UPDATE_MULTICAST_EV_LAST:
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
void UDP_TRANSITION_CONTROLLER::UpdatingMulticastFsmSetState(_in_ BTC_UPDATE_MULTICAST_FSM_STATE 	 new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdatingMulticastFsmSetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
		    UpdatingMulticastFsmStateToString( m_multicast_update_state),
                    UpdatingMulticastFsmStateToString(new_state));
    m_multicast_update_state = new_state;
}


/** 
 * @brief Event handler of a halt buffering event in the updating-multicast fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void UDP_TRANSITION_CONTROLLER::HandleUpdatingMulticastEventHaltBuffering()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdatingMulticastEventHaltBuffering");

    XDEBUG_TRACE3_0("");
    
    switch (m_multicast_update_state)
    {
        case E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE:
	    UpdatingMulticastFsmSetState(E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED);
	    m_p_buffer_pump->ControlBuffering(XFALSE,
					      BufferingHaltComplete,
					      (void*)this);
	    break;
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/** 
 * @brief Event handler of a buffering halted event in the updating-multicast fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void UDP_TRANSITION_CONTROLLER::HandleUpdatingMulticastEventBufferingHalted()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdatingMulticastEventBufferingHalted");

    PULL_NETSRC_FILTER* p_netsrc_filter = (PULL_NETSRC_FILTER*)m_p_source_filter;
    XDEBUG_TRACE3_0("");
    
    switch (m_multicast_update_state)
    {
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED:
	    UpdatingMulticastFsmSetState(E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED);

	    p_netsrc_filter->UpdateMulticastAddrs(this, MulticastUpdateComplete);
	    break;

	case E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/** 
 * @brief Event handler of a buffering halted event in the updating-multicast fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void UDP_TRANSITION_CONTROLLER::HandleUpdatingMulticastEventMulticastUpdated()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdatingMulticastEventMulticastUpdated");
    BTC_UPDATE_MULTICAST_FSM_EVENT event;
    XDEBUG_TRACE3_0("");
    
    switch (m_multicast_update_state)
    {
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED:
	    UpdatingMulticastFsmSetState(E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED);
	    if (m_is_buffering_enabled)
	    {
		m_p_buffer_pump->ControlBuffering(XTRUE,
						  BufferingResumeComplete,
						  (void*)this);
	    }
	    else
	    {
		event.type = E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED;
		event.ms_status = MS_STATUS_OK;
		UpdatingMulticastFsm(&event);
	    }
	    break;

	case E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


/** 
 * @brief Event handler of a resume buffering event in the updating-multicast fsm.
 * 
 * @param p_this Pointer to this object
 * 
 * @temporal synchronous, immediate 
 */
void UDP_TRANSITION_CONTROLLER::HandleUpdatingMulticastEventBufferingResumed()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUpdatingMulticastEventBufferingResumed");
    
    XDEBUG_TRACE3_0("");
    
    switch (m_multicast_update_state)
    {
        case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED:
	    UpdatingMulticastFsmSetState(E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE);
	    NotifyOperationComplete(MS_STATUS_OK);
	    break;

        case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED:
        case E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID:
	case E_BTC_UPDATE_MULTICAST_FSM_ST_LAST:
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
void UDP_TRANSITION_CONTROLLER::NotifyOperationComplete(_in_ MS_STATUS  result)
{

    UDP_TRANSCONT_UPDATE_MULTICAST_COMPLETE 	update_multicast_cb;

    update_multicast_cb = m_callback.update_multicast_complete;
    m_callback.update_multicast_complete = NULL;
	
    /* notify item */
    update_multicast_cb(m_p_item, result);
}


/* printing functions are not compiled in non_debug version */

/** 
 * @brief returns a string representation of a BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE
 * 
 * @param event_type a BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE
 * 
 * @return a string matching the event_type
 * 
 * @temporal synchronous, immediate 
 */
const char *UDP_TRANSITION_CONTROLLER::UpdatingMulticastFsmEventToString(
    _in_ BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE event_type )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdatingMulticastFsmEventToString");

    switch(event_type) 
    {
	case E_BTC_UPDATE_MULTICAST_EV_INVALID:
	    return "E_BTC_UPDATE_MULTICAST_EV_INVALID";
	case E_BTC_UPDATE_MULTICAST_EV_HALT_BUFFERING:
	    return "E_BTC_UPDATE_MULTICAST_EV_HALT_BUFFERING";
	case E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED:
	    return "E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED";
	case E_BTC_UPDATE_MULTICAST_EV_MULTICAST_UPDATED:
	    return "E_BTC_UPDATE_MULTICAST_EV_MULTICAST_UPDATED";
	case E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED:
	    return "E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED";
	case E_BTC_UPDATE_MULTICAST_EV_LAST:
	    return "E_BTC_UPDATE_MULTICAST_EV_LAST";
    }


    MS_ASSERT_ZERO("Invalid BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE to print");
    return "Illegal BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE";
}

/** 
 * @brief returns a string representation of a BTC_UPDATE_MULTICAST_FSM_STATE
 * 
 * @param flushing_fsm_state a BTC_UPDATE_MULTICAST_FSM_STATE  
 * 
 * @return a string matching the updating_multicast_fsm_state
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 */
const char *UDP_TRANSITION_CONTROLLER::UpdatingMulticastFsmStateToString(
    _in_ BTC_UPDATE_MULTICAST_FSM_STATE updating_multicast_fsm_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdatingMulticastFsmStateToString");

    switch(updating_multicast_fsm_state) 
    {
	case E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID";
	case E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE";
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED";
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED";
	case E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED";
	case E_BTC_UPDATE_MULTICAST_FSM_ST_LAST:
	    return "E_BTC_UPDATE_MULTICAST_FSM_ST_LAST";
    }


    MS_ASSERT_ZERO("Invalid BTC_UPDATE_MULTICAST_FSM_STATE to print");
    return "Illegal BTC_UPDATE_MULTICAST_FSM_STATE";
}
