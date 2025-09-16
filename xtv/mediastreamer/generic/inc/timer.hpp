/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Timer object
 
  ===========================================================================
  VSS file:    $Workfile: timer.h $    $Revision: 1 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef TIMER_H
#define TIMER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "event_mgr.hpp"

/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* for sanity checks - no timeout bigger than five hours: */
#define MS_MAX_TIMEOUT (5*60*60*1000)

namespace MSCPP
{

enum TIMER_EVENT
{
    E_TIMER_EVENT_INVALID,
    E_TIMER_EVENT_TICKED,
    E_TIMER_EVENT_CANCELLED,
    E_TIMER_EVENT_LAST
};

class TIMER : private virtual NonCopyable
{
public:

typedef void (*TIMER_CALLBACK)(TIMER_EVENT event, void *p_timer_owner);

/* states of the timer FSM */
enum TIMER_FSM_STATE
{
    E_TIMER_FSM_STATE_INVALID = 100,
    E_TIMER_FSM_STATE_IDLE,
    E_TIMER_FSM_STATE_SET,
    E_TIMER_FSM_STATE_CANCELLING,
    E_TIMER_FSM_STATE_CANCELLING_SET_PENDING,
    E_TIMER_FSM_STATE_DESTRUCTED,
    E_TIMER_FSM_STATE_LAST
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
TIMER();

/*===========================================================================*/
void Construct(
    _in_ TIMER_CALLBACK        callback,
    _in_ void                  *p_owner);
/*!<
  \Description: Initialize a new instance of the timer.
  \Parameters: 
    \- p_this : pointer to the allocated timer.
    \- callback : the callback function which will be called when the timer 
    ticks or when the timer is cancelled.
    \- p_owner : the owner of this timer. This value is one of the paramters
    of the callback function.
    this paramter.
  \Temporal properties: Synchronous, immediate.
\*===========================================================================*/


/*===========================================================================*/
void Set(_in_ XULONG time_in_miliseconds);
/*!<
  \Description: Sets the timer to the specified time.
  The user does not have to wait for a cancellation event before setting the
  timer again.
  \Parameters: 
    \- p_this : pointer to the allocated timer.
    \- time_in_miliseconds : the number of miliseconds after which the timer
    should call the callback with a tick event.
\*===========================================================================*/

/*===========================================================================*/
void Cancel();
/*!<
  \Description: Cancels the timer.
  \Parameters: 
    \- p_this : pointer to the allocated timer.
\*===========================================================================*/

/*===========================================================================*/
XBOOL IsSet();
    
/*!<
  \Description: Checks if the timer is set. 
  The timer is considered set when the user calls the TIMER_Set method (before
  the method returns) and will continue to bet set until a TICK event occurs.
  If the users chooses the cancel the timer, the timer will be set until the
  CANCEL event occurs.
  \Parameters: 
    \- p_this : pointer to the timer.
  \Returns: XTRUE, XFALSE
\*===========================================================================*/

/*===========================================================================*/
~TIMER();
/*!<
  \Description: Destructs the timer instance. This method will fail if the 
  timer is still set.
  \Parameters: 
    \- p_this : pointer to the timer to destruct
\*===========================================================================*/

private:

/* Events of the timer fsm */
typedef enum
{
    E_TIMER_FSM_EVENT_TYPE_INVALID = 350,
    E_TIMER_FSM_EVENT_TYPE_SET,
    E_TIMER_FSM_EVENT_TYPE_CANCEL,
    E_TIMER_FSM_EVENT_TYPE_TICKED,
    E_TIMER_FSM_EVENT_TYPE_CANCELLED,
    E_TIMER_FSM_EVENT_TYPE_DESTRUCT,
    E_TIMER_FSM_EVENT_TYPE_LAST
} TIMER_FSM_EVENT_TYPE;

typedef struct _TIMER_FSM_EVENT
{
    TIMER_FSM_EVENT_TYPE type;
    union
    {
	XULONG time;
    }data;
} TIMER_FSM_EVENT;

/* class members */
int            	 m_pending_timer_request;
TIMER_CALLBACK    	 m_callback;
void              	*m_p_timer_owner;
TIMER_FSM_STATE   	 m_fsm_state;
XULONG            	 m_event_mgr_handle;
XBOOL                    m_is_set;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1
static char *TimerFsmStateStrings[];
static char *TimerFsmEventStrings[];
#endif



/*****************************************************************************\
  \private internal functions
\*****************************************************************************/

/* the timer fsm */
void TimerFsm(_in_ TIMER_FSM_EVENT event);

void TimerFsmSetState(_in_ TIMER_FSM_STATE new_state);

void HandleEventSet(_in_ XULONG time_to_set);

void HandleEventCancel();

void HandleEventTicked();

void HandleEventCancelled();

void HandleEventDestruct();

static void TimerEventMgrCallback(EVENTMGR_NFY_DATA data);


};
};
#endif  /* TIMER_H */
