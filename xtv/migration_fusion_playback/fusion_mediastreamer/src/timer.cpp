/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
/* #include <sys/time.h>  */


/* project include files */
extern "C"
{
#include "ms_xdebug.h"
#include "ms_types.h"
}
#include "event_mgr.hpp"
#include "timer.hpp"
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_timer_FILE_ID, "TIMER");

/* convert state and event to string macros */
#define TIMER_FSM_STATE_TO_STRING(state) TimerFsmStateStrings[(int)(state) - \
    (int)E_TIMER_FSM_STATE_INVALID]
#define TIMER_FSM_EVENT_TO_STRING(event) TimerFsmEventStrings[(int)(event) - \
    (int)E_TIMER_FSM_EVENT_TYPE_INVALID]


/*****************************************************************************\
  \Constants
\*****************************************************************************/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1

char* TIMER::TimerFsmStateStrings[] =
{
    "E_TIMER_FSM_STATE_INVALID",
    "E_TIMER_FSM_STATE_TIMER_IDLE",
    "E_TIMER_FSM_STATE_TIMER_SET",
    "E_TIMER_FSM_STATE_CANCELLING",
    "E_TIMER_FSM_STATE_CANCELLING_SET_PENDING",
    "E_TIMER_FSM_STATE_DESTRUCTED",
    "E_TIMER_FSM_STATE_LAST"
};

char* TIMER::TimerFsmEventStrings[] =
{
    "E_TIMER_FSM_EVENT_TYPE_INVALID",
    "E_TIMER_FSM_EVENT_TYPE_SET",
    "E_TIMER_FSM_EVENT_TYPE_CANCEL",
    "E_TIMER_FSM_EVENT_TYPE_TICKED",
    "E_TIMER_FSM_EVENT_TYPE_CANCELLED",
    "E_TIMER_FSM_EVENT_TYPE_DESTRUCT",
    "E_TIMER_FSM_EVENT_TYPE_LAST"
};

#endif


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void TIMER::Construct(
    _in_ TIMER_CALLBACK        callback,
    _in_ void                  *p_owner)
{
    m_callback = callback;
    m_p_timer_owner = p_owner;
    m_fsm_state = E_TIMER_FSM_STATE_IDLE;
    m_is_set = XFALSE;
    return;
}

/*===========================================================================*/
void TIMER::Set(
    _in_ XULONG time_in_miliseconds)
{
    XDEBUG_DEFINE_FUNC_INFO("TIMER_Set");

    TIMER_FSM_EVENT event;

    MS_ASSERT(time_in_miliseconds > 0);

    event.type = E_TIMER_FSM_EVENT_TYPE_SET;
    event.data.time = time_in_miliseconds;
    TimerFsm(event);
    return;
}

/*===========================================================================*/
void TIMER::Cancel()
{
    TIMER_FSM_EVENT event;
    event.type = E_TIMER_FSM_EVENT_TYPE_CANCEL;
    TimerFsm(event);
    return;
}

/*===========================================================================*/
XBOOL TIMER::IsSet()
{
    return m_is_set;
}

TIMER::TIMER()
{
    m_is_set = XFALSE;
    m_fsm_state = E_TIMER_FSM_STATE_IDLE;
    m_pending_timer_request = 0;
    m_callback = NULL;
    m_p_timer_owner = NULL;
    m_event_mgr_handle = 0;
}

/*===========================================================================*/
TIMER::~TIMER()
{
    TIMER_FSM_EVENT event;
    event.type = E_TIMER_FSM_EVENT_TYPE_DESTRUCT;
    TimerFsm(event);
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::TimerFsm(_in_ TIMER_FSM_EVENT event)
/*!<
  \Description: The FSM of the timer - handles cancellation and set requests.
  Allow the user to set the timer again before the cancellation arrives.
  Also allows the user to make sure the timer is unset before destruction.
  \Parameters:
  \- event : the event that occured.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TimerFsm");

    XDEBUG_TRACE2_2("IN this= %#x received event %s", this,
                    TIMER_FSM_EVENT_TO_STRING(event.type));

    MS_ASSERT((event.type >= E_TIMER_FSM_EVENT_TYPE_INVALID) &&
		  (event.type <= E_TIMER_FSM_EVENT_TYPE_LAST));

    switch (event.type)
    {
	case E_TIMER_FSM_EVENT_TYPE_INVALID:
	case E_TIMER_FSM_EVENT_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid event");
	    /*ignore*/
	    break;
        case E_TIMER_FSM_EVENT_TYPE_SET:
            HandleEventSet(event.data.time);
            break;
        case E_TIMER_FSM_EVENT_TYPE_CANCEL:
            HandleEventCancel();
            break;
	case E_TIMER_FSM_EVENT_TYPE_TICKED:
	    HandleEventTicked();
	    break;
	case E_TIMER_FSM_EVENT_TYPE_CANCELLED:
	    HandleEventCancelled();
	    break;
	case E_TIMER_FSM_EVENT_TYPE_DESTRUCT:
	    HandleEventDestruct();
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::TimerFsmSetState(_in_ TIMER_FSM_STATE new_state)
/*!<
  \Description: Changes state in the timer fsm.
  \Parameters:
  \- p_this : Pointer to this filter.
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TimerFsmSetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
                    TIMER_FSM_STATE_TO_STRING(m_fsm_state),
                    TIMER_FSM_STATE_TO_STRING(new_state));
    m_fsm_state = new_state;
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::HandleEventSet(_in_ XULONG time_to_set)
/*!<
  \Description: Handles a set timer request. If the fsm is in idle state, the
  handler will register for timeout request. If the fsm is still cancelling
  a previous request, it will store the request and will set the timer after
  the current timer is cancelled.
  \Parameters:
  \- timer : the number of miliseconds to which the timer should be set
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventSet");

    int timeout = time_to_set;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_fsm_state >= E_TIMER_FSM_STATE_INVALID) &&
		  (m_fsm_state <= E_TIMER_FSM_STATE_LAST));

    switch (m_fsm_state)
    {
	case E_TIMER_FSM_STATE_INVALID:
	case E_TIMER_FSM_STATE_SET:
	case E_TIMER_FSM_STATE_DESTRUCTED:
	case E_TIMER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

        case E_TIMER_FSM_STATE_IDLE:
	    XDEBUG_TRACE2_1("sleeping for %d", timeout);

	    /* very long timeouts are not expected (at speed 1/1000 sleep may reach 50000)*/
	    MS_ASSERT((timeout > 0) && (timeout <= MS_MAX_TIMEOUT));
	    m_is_set = XTRUE;
	    /* register for timeout */
	    EVENTMGR::RegisterEventNfyFunc(
		TimerEventMgrCallback, /* callback */
		-1, /* no fd */
		0, /* no events */
		timeout, /* timeout */
		(void*)this, /* user data */
		&m_event_mgr_handle /* registration handle */
		);

	    TimerFsmSetState(E_TIMER_FSM_STATE_SET);
            break;

	case E_TIMER_FSM_STATE_CANCELLING:
	case E_TIMER_FSM_STATE_CANCELLING_SET_PENDING:
	    /*
	       store the request and first wait for the cancellation of the
	       previous timer
	    */
	    m_pending_timer_request = time_to_set;
	    if (m_fsm_state == E_TIMER_FSM_STATE_CANCELLING)

	    {
		TimerFsmSetState(E_TIMER_FSM_STATE_CANCELLING_SET_PENDING);
	    }
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::HandleEventCancel()
/*!<
  \Description: Handles a cancel timer request.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCancel");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_fsm_state >= E_TIMER_FSM_STATE_INVALID) &&
		  (m_fsm_state <= E_TIMER_FSM_STATE_LAST));

    m_is_set = XFALSE;
    
    switch (m_fsm_state)
    {
	case E_TIMER_FSM_STATE_INVALID:
	case E_TIMER_FSM_STATE_IDLE:
	case E_TIMER_FSM_STATE_CANCELLING:
	case E_TIMER_FSM_STATE_DESTRUCTED:
	case E_TIMER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

        case E_TIMER_FSM_STATE_SET:
	    TimerFsmSetState(E_TIMER_FSM_STATE_CANCELLING);
	    /* Cancel the registaration */
	    EVENTMGR::UnregisterEventNfyFunc(m_event_mgr_handle);
            break;

	case E_TIMER_FSM_STATE_CANCELLING_SET_PENDING:
	    /*
	       the user requests to cancel a timer that has been set yet.
	       We are still waiting for cancellation of a previous timer
	       we therefore only need to wait for cancellation of the
	       previous timer
	    */
 	    m_pending_timer_request = 0;
	    TimerFsmSetState(E_TIMER_FSM_STATE_CANCELLING);
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::HandleEventTicked()
/*!<
  \Description: Handles a TimerTicked event. If the fsm is waiting for the
  timer to tick, it will notify the pump fsm that the sleep is done.
  If the fsm is cancelling this timer, the fsm will ignore this event and
  will continue to wait for the cancellation.
  the current timer is cancelled.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventTicked");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_fsm_state >= E_TIMER_FSM_STATE_INVALID) &&
		  (m_fsm_state <= E_TIMER_FSM_STATE_LAST));

    switch (m_fsm_state)
    {
	case E_TIMER_FSM_STATE_INVALID:
	case E_TIMER_FSM_STATE_IDLE:
	case E_TIMER_FSM_STATE_DESTRUCTED:
	case E_TIMER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

        case E_TIMER_FSM_STATE_SET:
	    m_is_set = XFALSE;
	    TimerFsmSetState(E_TIMER_FSM_STATE_IDLE);
	    m_callback(E_TIMER_EVENT_TICKED,m_p_timer_owner);
            break;

        case E_TIMER_FSM_STATE_CANCELLING:
	    m_is_set = XFALSE;
	    TimerFsmSetState(E_TIMER_FSM_STATE_IDLE);
	    m_callback(E_TIMER_EVENT_CANCELLED, m_p_timer_owner);
            break;

	case E_TIMER_FSM_STATE_CANCELLING_SET_PENDING:
	    TimerFsmSetState(E_TIMER_FSM_STATE_SET);
	    m_is_set = XTRUE;
	    /* register for timeout */
	    EVENTMGR::RegisterEventNfyFunc(
		TimerEventMgrCallback, /* callback */
		-1, /* no fd */
		0, /* no events */
		m_pending_timer_request, /* timeout */
		(void*)this, /* user data */
		&m_event_mgr_handle /* registration handle */
		);
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::HandleEventCancelled()
/*!<
  \Description: Handles a TimerCancelled event. If the fsm is cancelling, the
  handler will change to idle state and will notify the user.
  Otherwise the fsm is in CANCELLING_SET_PENDING state and therefore the user
  is cancelling a timer has not been set yet. In this case the handler will
  change state back to CANCELLING.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCancelled");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_fsm_state >= E_TIMER_FSM_STATE_INVALID) &&
		  (m_fsm_state <= E_TIMER_FSM_STATE_LAST));

    switch (m_fsm_state)
    {
	case E_TIMER_FSM_STATE_INVALID:
	case E_TIMER_FSM_STATE_IDLE:
	case E_TIMER_FSM_STATE_SET:
	case E_TIMER_FSM_STATE_DESTRUCTED:
	case E_TIMER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

        case E_TIMER_FSM_STATE_CANCELLING:
	    m_is_set = XFALSE;
	    TimerFsmSetState(E_TIMER_FSM_STATE_IDLE);
	    m_callback(E_TIMER_EVENT_CANCELLED, m_p_timer_owner);
            break;

	case E_TIMER_FSM_STATE_CANCELLING_SET_PENDING:
	    TimerFsmSetState(E_TIMER_FSM_STATE_SET);
	    m_is_set = XTRUE;
	    /* register for timeout */
	    EVENTMGR::RegisterEventNfyFunc(
		TimerEventMgrCallback, /* callback */
		-1, /* no fd */
		0, /* no events */
		m_pending_timer_request, /* timeout */
		(void*)this, /* user data */
		&m_event_mgr_handle /* registration handle */
		);
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::HandleEventDestruct()
/*!<
  \Description: Handles a destruction request. This request will only succeed
  if the timer is in idle. The event handler will also change state to
  destructed and would therefore not allow subsequent requests.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventDestruct");
    
    XDEBUG_TRACE3_0("IN");
    
    TimerFsmSetState(E_TIMER_FSM_STATE_DESTRUCTED);
    return;
}

/*---------------------------------------------------------------------------*/
void TIMER::TimerEventMgrCallback(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Callback function for the registration for timeout at the
  event manager. This callback trigger two events: TimerTicked and
  TimerCancelled.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerEventMgrCallback");
    TIMER_FSM_EVENT event;
    TIMER *p_this;

    MS_ASSERT((data.type > E_EVENTMGR_NFY_TYPE_EVENT_INVALID) &&
		  (data.type < E_EVENTMGR_NFY_TYPE_EVENT_LAST));

    switch (data.type)
    {
	case E_EVENTMGR_NFY_TYPE_EVENT_INVALID:
	case E_EVENTMGR_NFY_TYPE_NFY_REQUESTED:
	case E_EVENTMGR_NFY_TYPE_EVENT_LAST:
	    MS_ASSERT_ZERO("Unexpected event from the event manager");
	    /*ignore*/
	    break;
	case E_EVENTMGR_NFY_TYPE_EVENT_OCCURED:
	    p_this = (TIMER*)data.data.event_occured_data.p_user_data;
	    MS_ASSERT(p_this->m_event_mgr_handle ==
			  data.data.event_occured_data.handle);
	    MS_ASSERT(data.data.event_occured_data.events == 0);
	    event.type = E_TIMER_FSM_EVENT_TYPE_TICKED;
	    p_this->TimerFsm(event);
	    break;
	case E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED:
	    p_this = (TIMER*)data.data.registration_cancel_data.p_user_data;
	    MS_ASSERT(p_this->m_event_mgr_handle ==
			  data.data.event_occured_data.handle);
	    event.type = E_TIMER_FSM_EVENT_TYPE_CANCELLED;
	    p_this->TimerFsm(event);
	    break;
    }
    return;
}
