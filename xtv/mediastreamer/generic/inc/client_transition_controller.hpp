/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
    The transition controller is responsible of managing the transition
    between speed and positions. It is also responsible of setting the
    initial speed and position.
    Durint a transition - the controller performs a sequence of actions
    which are required for that transition. Some of the actions are
    asynchronous and therefore the controller will change state and wait
    for the action to complete. 

    When the transition needs to perform some action it can:
    (a) Send a command to the first/last filter in the chain.
    (b) Ask a filter to perform some action and wait for the callback.


  ===========================================================================
  VSS file:           $Workfile:  $    $Revision: 5 $
  VSS last change:    $Author:  $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef CLIENT_TRANSITION_CONTROLLER_HPP
#define CLIENT_TRANSITION_CONTROLLER_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"
#include "filter.hpp" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{


/* @tbd most of typdef are copied from transition_controller - should be moved to a commin place 
 flush_cb is new one, and get_pos_cb return XI64 instead of pos in milli */
typedef void (*CLIENT_TRANSCONT_SET_SPEED_COMPLETE)(ITEM 	*p_item,
						    uint32_t 	 speed,
						    MS_STATUS 	 result);

typedef void (*CLIENT_TRANSCONT_GET_POSITION_COMPLETE)(ITEM 		*p_item,
						       XI64  		 position_pts,
						       MS_STATUS 	 result);

typedef void (*CLIENT_TRANSCONT_JOB_COMPLETE)(void *p_user_data,
					      MS_STATUS  result);

typedef void (*CLIENT_TRANSCONT_FLUSH_COMPLETE)(ITEM 		*p_item, 
						MS_STATUS 	 result); 

typedef void (*CLIENT_TRANSCONT_SET_STREAMING_MODE_COMPLETE)(ITEM 	*p_item, 
							     MS_STATUS 	 result);
typedef void (*CLIENT_TRANSCONT_UPDATE_SELECTION_COMPLETE)(ITEM 	*p_item, 
							   MS_STATUS 	 result); 

/* request handler fsm state */
typedef enum _CTC_FLUSHING_FSM_STATE
{
    E_CTC_FLUSHING_FSM_ST_INVALID,
    E_CTC_FLUSHING_FSM_ST_IDLE,
    E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_HALTED,
    E_CTC_FLUSHING_FSM_ST_WAITING_BUFFER_EMPTY,
    E_CTC_FLUSHING_FSM_ST_WAITING_PUMPING_RESUMED,
    E_CTC_FLUSHING_FSM_ST_LAST
} CTC_FLUSHING_FSM_STATE;


/*
   Request Handler FSM events
*/
typedef enum _CTC_FLUSHING_FSM_EVENT_TYPE
{
    E_CTC_FLUSHING_EV_INVALID,
    E_CTC_FLUSHING_EV_HALT_PUMPING,
    E_CTC_FLUSHING_EV_PUMPING_HALTED,
    E_CTC_FLUSHING_EV_BUFFER_EMPTIED,
    E_CTC_FLUSHING_EV_PUMPING_RESUMED,
    E_CTC_FLUSHING_EV_LAST
} CTC_FLUSHING_FSM_EVENT_TYPE;

typedef struct _CTC_FLUSHING_FSM_EVENT
{
    CTC_FLUSHING_FSM_EVENT_TYPE type;	/* type of event */
    MS_STATUS                   ms_status;
} CTC_FLUSHING_FSM_EVENT;

/* the object members */
class CLIENT_TRANSITION_CONTROLLER
{
public:


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
    static MS_STATUS Init(void);
/*!<
  \Description: Inits the client transition controller type
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
    CLIENT_TRANSITION_CONTROLLER();

    void Construct(
	_in_ ITEM  			*p_item,
	_in_ BUFFERPUMP_FILTER 		*p_buffer_pump,
	_in_ STREAMING_SYNC_FILTER                   *p_sync_filter,
	_in_ MS_FILTER          		*p_sink_filter);
/*!<
  \Description: Constructs the client transition controller object
  \Parameters:
  \- p_this : Pointer to this object
  \- p_item : Pointer to the item which owns this controller.
  \- p_buffer_pump : pointer to the buffer pump filter. The transition
  controller uses this filter to control the streaming (buffering and pumping)
  and in order to empty the buffers.
  \- p_sink_filter : pointer to the sink filter. The transition controler uses
  this filter to query the viewing position.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
    ~CLIENT_TRANSITION_CONTROLLER();
/*!<
  \Description: Destructs the transition controller.
  \Parameters:
  \- p_this : Pointer to this object
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
/* @tbd AKATZ do I need this???? */
/* PUBFUNC void TRANSCONT_PrepareInitialStrategy( */
/*     _in_  TRANSITION_CONTROLLER      			*p_this, */
/*     _in_  int32_t                     			 initial_speed, */
/*     _in_  XI64                        			 start_time, */
/*     _in_  MS_REF_POINT                			 ref_point, */
/*     _in_  TRANSCONT_PREPARE_INITIAL_STRATEGY_COMPLETE  	 callback); */
/*!<
  \Description: Asks the transition controller to prepare the initial
  positioner configuration.
  strategy for the playback.
  \Parameters:
  \- p_this : Pointer to this object
  \- initial_speed : The initial speed for the item.
  \- start_time64 : The initial start position measured in time from the
  specified reference point.
  \- ref_point : Reference point from which the specified time offset will
  \- callback : which will be called when the operation completes
  be calculated.
  \*===========================================================================*/

/*===========================================================================*/
    void HandleBufferingJob(
	_in_  XBOOL                  	 is_buffering_enabled,
	_in_  CLIENT_TRANSCONT_JOB_COMPLETE  callback);
/*!<
  \Description: Tells the transition controller whether to enable or disable
  buffering. The transition controller will call item when it finished
  making the change.
  \Pre: If buffering is enabled, it cannot be enabled again. If buffering
  is disabled it cannot be disabled again.
  \Parameters:
  \- p_this : Pointer to this object
  \- is_buffering_enabled : If true, the transition controller will start
  \- callback : which will be called whent he operation completes
  buffering. If false, the transition controller will stop buffering.
  \*===========================================================================*/

/*===========================================================================*/
    void HandlePumpingJob(
	_in_  XBOOL                  	 is_pumping_enabled,
	_in_  CLIENT_TRANSCONT_JOB_COMPLETE  callback);
/*!<
  \Description: Tells the transition controller whether to enable or disable
  pumping. The transition controller will call item when it finished
  making the change.
  \Pre: If pumping is enabled, it cannot be enabled again. If pumping
  is disabled it cannot be disabled again.
  \Parameters:
  \- p_this : Pointer to this object
  \- is_pumping_enabled : If true, the transition controller will start
  pumping. If false, the transition controller will stop pumping.
  \- callback : which will be called when the operation completes
  \*===========================================================================*/

/*===========================================================================*/
    void Flush(
	_in_  int                              sync_num,
	_in_  CLIENT_TRANSCONT_FLUSH_COMPLETE  callback);
/*!<
  \Description: Asks the client transition controller to flush the content 
  \Parameters:
  \- p_this : Pointer to this object
  be calculated.
  \- callback : which will be called when the operation completes
\*===========================================================================*/

/*===========================================================================*/
void SetStreamingMode(
    _in_  STREAMING_MODE 				 streaming_mode,
    _in_  CLIENT_TRANSCONT_SET_STREAMING_MODE_COMPLETE   callback);
/*!<
  \Description: calls DC to set streaming type 
  \Parameters:
  \- p_this : Pointer to this object
  be calculated.
  \- callback : which will be called when the operation completes
\*===========================================================================*/






/*===========================================================================*/
    void SetSpeed(
	_in_ int32_t            	 	 	 new_speed,
	_in_ XBOOL 	 			 	 should_flush,
	_in_ XBOOL 	 			 	 is_key_frame,
	_in_ int 	 			 	 key_frame_display_interval,
	_in_ int                             	         sync_num,
	_in_ CLIENT_TRANSCONT_SET_SPEED_COMPLETE 	 callback);
/*!<
  \Description: Asks the transition controller to change the playback speed to
 the specified speed.
  \Parameters:
  \- p_this : Pointer to this object
  \- new_speed : The new playback speed
  \- callback : which will be called when the operation completes
  \*===========================================================================*/



/*===========================================================================*/
    void GetPosition(
	_in_ GET_POSITION_METHOD 				 method,
	_in_ CLIENT_TRANSCONT_GET_POSITION_COMPLETE  	         callback);
    
    void UpdateSelection(
	_in_  CLIENT_TRANSCONT_UPDATE_SELECTION_COMPLETE   callback);

/*!<
  \Description: Gets the current position.
  \Parameters:
  \- p_this : Pointer to this object
  \- callback : which will be called when the operation completes
  \*===========================================================================*/

/*===========================================================================*/
    static void Term(void);
/*!<
  \Description: Terminates the Client Transition Controller class.
\*===========================================================================*/


private:

   ITEM        			*m_p_item;	/* pointer the item that uses this controller */
    /*
      pointers to filters that the client transition controller uses to make
      the transitions
    */
    BUFFERPUMP_FILTER   	*m_p_buffer_pump;
    MS_FILTER           	*m_p_sink_filter;
    STREAMING_SYNC_FILTER                 *m_p_sync_filter;

    /* two flags that note whether the item allowed buffering and pumping */
    XBOOL       	 	 m_is_buffering_enabled;
    XBOOL       	 	 m_is_pumping_enabled;

    /* parameters on current strategy */
    int32_t     		 m_current_speed;
    XBOOL 			 m_current_is_key_frame;

    CTC_FLUSHING_FSM_STATE 	 m_flushing_state;
    /* flag to indictae if the state machine is currently used for set speed or flush */
    XBOOL 		m_is_setting_speed;	
    int32_t     	m_pending_speed;
    XBOOL 		m_pending_is_key_frame;
    int 		m_pending_key_frame_display_interval;
    int         	m_current_sync_num;
    XBOOL 		m_is_flush_cmd_recieved_after_stop;
    GET_POSITION_METHOD m_last_get_pos_method ; 
    XI64                m_last_valid_position; 
    /* current operation callback (set speed, control buffering, etc) */
    union
    {
	CLIENT_TRANSCONT_SET_SPEED_COMPLETE    	set_speed_complete;
	CLIENT_TRANSCONT_FLUSH_COMPLETE    	flush_complete;
	CLIENT_TRANSCONT_GET_POSITION_COMPLETE 	get_position_complete;
	CLIENT_TRANSCONT_JOB_COMPLETE    	job_complete;
	CLIENT_TRANSCONT_SET_STREAMING_MODE_COMPLETE set_streaming_mode_callback;
	CLIENT_TRANSCONT_UPDATE_SELECTION_COMPLETE update_selection_complete; 

    } m_callback;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* flushing state machine functions */
    void FlushingFsm(_in_ const CTC_FLUSHING_FSM_EVENT 	*p_event);
    
    void FlushingFsmSetState(_in_ CTC_FLUSHING_FSM_STATE 		 new_state);

    void HandleFlushingEventHaltPumping();
    
    void HandleFlushingEventPumpingHalted();

    void HandleFlushingEventBufferEmptied();

    void HandleFlushingEventPumpingResumed();


    void SendSetSpeedCommand(
	_in_ int32_t        		 speed,
	_in_ XBOOL 	 			 is_key_frame,
	_in_ int 	 			 key_frame_display_interval);

    void NotifyOperationComplete(_in_ MS_STATUS 			 result);

    static void BufferPumpJobComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS result);
    
    static void FilterGetPositionCallback(
	_in_ void                    	*p_user_data,
	_in_ XBOOL     	          	 has_advanced,
	_in_ FILTER_GET_POSITION_DATA 	 pos_data,
	_in_ MS_STATUS 	          	 ms_status);

    static void UpdateSelectionGetPositionCallback(
	_in_ void                    *p_user_data,
	_in_ XBOOL                    has_advanced,
	_in_ FILTER_GET_POSITION_DATA pos_data,
	_in_ MS_STATUS                ms_status);
	
	static void UpdateSelectionEmptyBuffersComplete(
	_in_ void 			*p_user_data,
	_in_ MS_STATUS 	 		 result); 

    static void PumingHaltComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS 	 result);
    
    static void PumingResumeComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS 	 result);
    
    static void BuffersEmptiedCallback(
	_in_ void           *p_user_data,
	_in_ MS_STATUS       ms_status);
    
    static void NotifySetStreamingModeComplete(
	_in_ void 	        *p_user_content,
	_in_ MS_STATUS 	 result,
	_in_ uint32_t       jitter_set_in_clocksync);

/* printing functions are not compiled in non_debug version */
//#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *FlushingFsmEventToString(
	_in_ CTC_FLUSHING_FSM_EVENT_TYPE event_type );
    
    static const char *FlushingFsmStateToString(
	_in_ CTC_FLUSHING_FSM_STATE flushing_fsm_state);
//#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};
#endif /* cplusplus  */
#endif /* CLIENT_TRANSITION_CONTROLLER_HPP */
