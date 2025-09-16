/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
    The transition controller is responsible of managing the buffering and pumping of data.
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

#ifndef UDP_TRANSITION_CONTROLLER_HPP
#define UDP_TRANSITION_CONTROLLER_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "filter.hpp" 
#include "streaming_sync.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{


typedef void (*UDP_TRANSCONT_UPDATE_MULTICAST_COMPLETE)(ITEM 	    *p_item,
							  MS_STATUS  result);

typedef void (*UDP_TRANSCONT_JOB_COMPLETE)(void *p_user_data,
					      MS_STATUS  result);

/* request handler fsm state */
typedef enum _BTC_UPDATE_MULTICAST_FSM_STATE
{
    E_BTC_UPDATE_MULTICAST_FSM_ST_INVALID,
    E_BTC_UPDATE_MULTICAST_FSM_ST_IDLE,
    E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_HALTED,
    E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_MULTICAST_UPDATED,
    E_BTC_UPDATE_MULTICAST_FSM_ST_WAITING_BUFFERING_RESUMED,
    E_BTC_UPDATE_MULTICAST_FSM_ST_LAST
} BTC_UPDATE_MULTICAST_FSM_STATE;

/*
   Request Handler FSM events
*/
typedef enum _BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE
{
    E_BTC_UPDATE_MULTICAST_EV_INVALID,
    E_BTC_UPDATE_MULTICAST_EV_HALT_BUFFERING,
    E_BTC_UPDATE_MULTICAST_EV_BUFFERING_HALTED,
    E_BTC_UPDATE_MULTICAST_EV_MULTICAST_UPDATED,
    E_BTC_UPDATE_MULTICAST_EV_BUFFERING_RESUMED,
    E_BTC_UPDATE_MULTICAST_EV_LAST
} BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE;

typedef struct _BTC_UPDATE_MULTICAST_FSM_EVENT
{
    BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE type;	/* type of event */
    MS_STATUS                           ms_status;
} BTC_UPDATE_MULTICAST_FSM_EVENT;

/* the object members */
class UDP_TRANSITION_CONTROLLER
{
public:
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
    static MS_STATUS Init(void);
/*!<
  \Description: Inits the udp transition controller type
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
    UDP_TRANSITION_CONTROLLER();

    MS_STATUS Construct(
	_in_ ITEM  			*p_item,
	_in_ BUFFERPUMP_FILTER 		*p_buffer_pump,
	_in_ MS_FILTER          	*p_source_filter,
	_in_ MS_FILTER          	*p_sink_filter);
/*!<
  \Description: Constructs the udp transition controller object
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
    ~UDP_TRANSITION_CONTROLLER();
/*!<
  \Description: Destructs the transition controller.
  \Parameters:
  \- p_this : Pointer to this object
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
    void HandleBufferingJob(
	_in_  XBOOL                  	 is_buffering_enabled,
	_in_  UDP_TRANSCONT_JOB_COMPLETE  callback);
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
	_in_  XBOOL                  	    is_pumping_enabled,
	_in_  UDP_TRANSCONT_JOB_COMPLETE  callback);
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
    void UpdateMulticastAddrs(
	_in_ UDP_TRANSCONT_UPDATE_MULTICAST_COMPLETE  callback);
/*!<
  \Description: Asks the transition controller to change the multicast addresses this connection is registered to.
  \
  \Parameters:
  \- callback : which will be called when the operation completes
  \*===========================================================================*/

/*===========================================================================*/
    static void Term(void);
/*!<
  \Description: Terminates the Udp Transition Controller class.
\*===========================================================================*/

private:

    ITEM        			*m_p_item;	/* pointer the item that uses this controller */
    /*
      pointers to filters that the client transition controller uses to make
      the transitions
    */
    BUFFERPUMP_FILTER   	*m_p_buffer_pump;
    MS_FILTER           	*m_p_source_filter;
    MS_FILTER           	*m_p_sink_filter;

    /* two flags that note whether the item allowed buffering and pumping */
    XBOOL       	 	 m_is_buffering_enabled;
    XBOOL       	 	 m_is_pumping_enabled;

    BTC_UPDATE_MULTICAST_FSM_STATE 	 m_multicast_update_state;

    /* current operation callback (set speed, control buffering, etc) */
    union
    {
	UDP_TRANSCONT_JOB_COMPLETE    	  job_complete;
	UDP_TRANSCONT_UPDATE_MULTICAST_COMPLETE update_multicast_complete;
    } m_callback;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* flushing state machine functions */
    void UpdatingMulticastFsm(_in_ const BTC_UPDATE_MULTICAST_FSM_EVENT  *p_event);

    void UpdatingMulticastFsmSetState(_in_ BTC_UPDATE_MULTICAST_FSM_STATE 	 new_state);

    void HandleUpdatingMulticastEventHaltBuffering();

    void HandleUpdatingMulticastEventBufferingHalted();

    void HandleUpdatingMulticastEventMulticastUpdated();

    void HandleUpdatingMulticastEventBufferingResumed();

/* internal functions */
    void NotifyOperationComplete(_in_ MS_STATUS result);

    static void BufferPumpJobComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS       result);

    static void BufferingHaltComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS       result);

    static void MulticastUpdateComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS       result);

    static void BufferingResumeComplete(
	_in_ void           *p_user_data,
	_in_ MS_STATUS       result);

    /* printing functions are not compiled in non_debug version */
    static const char *UpdatingMulticastFsmEventToString(
	_in_ BTC_UPDATE_MULTICAST_FSM_EVENT_TYPE event_type );

    static const char *UpdatingMulticastFsmStateToString(
	_in_ BTC_UPDATE_MULTICAST_FSM_STATE updating_multicast_fsm_state);

};
};
#endif /* cplusplus  */
#endif /* _UDP_TRANSITION_CONTROLLER_HPP */
