/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  fsm.cpp
*  Author              :  aweitman
*  Originated          :  2005/04/12 11:57:07 GMT
*
******************************************************************************/

#include "fsm.hpp"
#include "pvrconnection.hpp"

extern "C"
{
#include "debuglog.h"
}

PRVFUNC XSTATUS FsmIdleState(_in_ tPvrConnection* conEntry,
                             _in_ tPvrEvent event, 
                             _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmConnectingState(_in_ tPvrConnection* conEntry,
                                   _in_ tPvrEvent event, 
                                   _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmSuspendedConfigureState (_in_ tPvrConnection* conEntry,
                                            _in_ tPvrEvent event, 
                                            _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmSuspendedRunState (_in_ tPvrConnection* conEntry,
                                      _in_ tPvrEvent event, 
                                      _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmPendingState(_in_ tPvrConnection* conEntry,
                                _in_ tPvrEvent event, 
                                _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmConnectedState (_in_ tPvrConnection* conEntry,
                                   _in_ tPvrEvent event, 
                                   _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmActivatingState (_in_ tPvrConnection* conEntry,
                                    _in_ tPvrEvent event, 
                                    _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmActiveState (_in_ tPvrConnection* conEntry,
                                _in_ tPvrEvent event, 
                                _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmActivatingState (_in_ tPvrConnection* conEntry,
                                    _in_ tPvrEvent event, 
                                    _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmActiveState (_in_ tPvrConnection* conEntry,
                                _in_ tPvrEvent event, 
                                _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmStoppingState (_in_ tPvrConnection* conEntry,
                                  _in_ tPvrEvent event, 
                                  _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmWaitUserReleaseState (_in_ tPvrConnection* conEntry,
                                         _in_ tPvrEvent event, 
                                         _in_ tPvrEventData *data);

PRVFUNC XSTATUS FsmDisconnectingState (_in_ tPvrConnection* conEntry,
                                       _in_ tPvrEvent event, 
                                       _in_ tPvrEventData *data);

PRVFUNC void FsmOnEntry(_in_ tPvrConnection* conEntry, 
                        _in_ tPvrState state);

PRVFUNC void FsmOnExit(_in_ tPvrConnection* conEntry, 
                       _in_ tPvrState state);

PRVFUNC void SetState(_in_ tPvrConnection* conEntry, _in_ tPvrState state);


//////////////////////////////////////////////////////////////////////////
//  T H E
//
//  F S M
//
//  Notes: 
//
//  1. The notification to the users should be done always before the SetState call.
//     Why??
//       SetState invokes the OnEntry & OnExit functions and they may send the user
//     messages, so to prevent messages arriving at the wrong order, SetState is called
//     AFTER the user notification.
//     There is no problem of consistency (i.e, what if the user calls us before we
//     managed to change the state..) because the all our API's and notifications are 
//     semaphored.
//
//  2. The following functions check or change the state outside of this module.
//     
//     If you change ANY state machine logic, PLEASE, go over these functions and check
//     that they are still consistent.
//
//     PANEL_InitEntry
//     PANEL_IsStateTuned
//     PANEL_GetXConStatus
//     PANEL_GetXconByConId
//     PANEL_DebugDisplay
//     PANEL_HandleInternalPlayAlarm

//------------------------------------------------------------------------
// Function: Fsm
// Purpose: state machine switch
// Arguments:
// Returns:
//------------------------------------------------------------------------
PUBFUNC XSTATUS Fsm(_in_ tPvrConnection* conEntry,
                    _in_ tPvrEvent event,
                    _in_ tPvrEventData* data)
{
  switch (conEntry->state_)
  {
    case PVR_STATE_IDLE:
      FsmIdleState(conEntry, event, data);
      break;
      
    case PVR_STATE_CONNECTING:
      FsmConnectingState(conEntry, event, data);
      break;
      
    case PVR_STATE_PENDING:
      FsmPendingState(conEntry, event, data);
      break;
      
    case PVR_STATE_SUSPENDED_CONFIGURE:
      FsmSuspendedConfigureState(conEntry, event, data);
      break;
      
    case PVR_STATE_SUSPENDED_RUN:
      FsmSuspendedRunState(conEntry, event, data);
      break;
      
    case PVR_STATE_CONNECTED:
      FsmConnectedState(conEntry, event, data);
      break;
      
    case PVR_STATE_ACTIVATING:
      FsmActivatingState(conEntry, event, data);
      break;
      
    case PVR_STATE_ACTIVE:
      FsmActiveState(conEntry, event, data);
      break;
      
    case PVR_STATE_STOPPING:
      FsmStoppingState(conEntry, event, data);
      break;
      
    case PVR_STATE_WAIT_USER_RELEASE:
      FsmWaitUserReleaseState(conEntry, event, data);
      break;
      
    case PVR_STATE_DISCONNECTING:
      FsmDisconnectingState(conEntry, event, data);
      break;
      
    default:
      break;
  }
  
  return XSTATUS_OK;
}


//---------------------------------------------------------------------------
// Function: FsmIdleState
// Purpose: Part of the Record State Machine, handles events on the IDLE state
// Arguments: 
//        con_entry : The relevant xConnnection entry in the cons array
//        event :    The FSM event
//        data    Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmIdleState(_in_ tPvrConnection* conEntry,
                             _in_ tPvrEvent event, 
                             _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)

  switch (event)
  {
    case PVR_EVENT_USER_CONFIGURE:
      SetState(conEntry, PVR_STATE_CONNECTING);
      break;
      
    case PVR_EVENT_USER_ALLOW_RUN:
    case PVR_EVENT_USER_STOP:
    case PVR_EVENT_USER_ALLOW_RELEASE:
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_WARN:
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
      
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmIdleState

//---------------------------------------------------------------------------
// Function: FsmConnectingState
// Purpose: Part of the Record State Machine, handles events on the CONNECTING state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmConnectingState(_in_ tPvrConnection* conEntry,
                                   _in_ tPvrEvent event, 
                                   _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)

  switch (event)
  {   
    case PVR_EVENT_USER_ALLOW_RUN:
      conEntry->allowRun_ = true;
      /* no change of state */
      break;
      
    case PVR_EVENT_USER_STOP:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::ConnectingState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);      
      break;
      
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      SetState(conEntry, PVR_STATE_DISCONNECTING);
      break;
      
    case PVR_EVENT_CONNECTED_OK:
      SetState(conEntry, PVR_STATE_CONNECTED);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_CONNECTED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_CONNECTED_PENDING:
      SetState(conEntry, PVR_STATE_PENDING);
      break;
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //   these can be changed back to asserts only 
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:    
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmConnectingState


//---------------------------------------------------------------------------
// Function: FsmConnectingState
// Purpose: Part of the Record State Machine, handles events of SUSPENDED_CONFIGURE state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmSuspendedConfigureState (_in_ tPvrConnection* conEntry,
                                            _in_ tPvrEvent event, 
                                            _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)

  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RUN:
      conEntry->SetAllowRelease(true);
      /* no change of state */
      break;
      
    case PVR_EVENT_USER_STOP:
    /* No need to stop the connection because we are waiting for the configure
         stage .. */
      //PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::ConfigureState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      SetState(conEntry, PVR_STATE_DISCONNECTING);
      break;
      
    case PVR_EVENT_CONNECTED_OK:
      SetState(conEntry, PVR_STATE_CONNECTED);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      /* Do Nothing */
      break;
      
    case PVR_EVENT_CONNECTED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //   these can be changed back to asserts only 
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      // Do nothing 
      break;
      
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
      
    default:
      break;
  }
  
  return XSTATUS_OK;
} 

//---------------------------------------------------------------------------
// Function: FsmSuspendedRunState
// Purpose: Part of the Record State Machine, handles events of SUSPENDED_RUN state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmSuspendedRunState(_in_ tPvrConnection* conEntry,
                                    _in_ tPvrEvent event, 
                                    _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)
    
  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RUN:
      conEntry->SetAllowRun(true);
      /* no change of state */
      break;
      
    case PVR_EVENT_USER_STOP:
      SetState(conEntry, PVR_STATE_STOPPING);
      break;
      
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      break;
      
    case PVR_EVENT_CONNECTED_OK:
      SetState(conEntry, PVR_STATE_CONNECTED);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      /* Do nothing */
      break;
      
    case PVR_EVENT_RUN_OK:
      SetState(conEntry, PVR_STATE_ACTIVE);
      break;
      
      
      // 48 defensive programming, we are afraid that someone will stop the program with
      //       opentv behind the panel's back.. thus, we will received a STOP_OK without asking
      //       for a stop 
    case PVR_EVENT_STOP_OK:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
      
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmSuspendedRunState 



//---------------------------------------------------------------------------
// Function: FsmPendingState
// Purpose: Part of the Record State Machine, handles events of PENDING state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmPendingState(_in_ tPvrConnection* conEntry,
                                _in_ tPvrEvent event, 
                                _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)
    
  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RUN:
      conEntry->SetAllowRun(true);
      //no change of state
      break;
      
    case PVR_EVENT_USER_STOP:
      //PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::PendingState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      SetState(conEntry, PVR_STATE_DISCONNECTING);
      break;
      
    case PVR_EVENT_CONNECTED_OK:
      SetState(conEntry, PVR_STATE_CONNECTED);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_CONNECTED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_CONNECTED_PENDING:
      // Do Nothing 
      break;
      
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //   these can be changed back to asserts only 
      
    case PVR_EVENT_RUN_WARN:
      // Do Nothing  - err - 48 get to this stat on live xcons (Reuven.N)
      break;
      
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
      
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmPendingState 

//---------------------------------------------------------------------------
// Function: FsmConnectedState
// Purpose: Part of the Record State Machine, handles events of CONNECTED state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmConnectedState (_in_ tPvrConnection* conEntry,
                                   _in_ tPvrEvent event, 
                                   _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)
    
  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      SetState(conEntry, PVR_STATE_DISCONNECTING);
      break;
      
    case PVR_EVENT_USER_STOP:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::ConnectedState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_ALLOW_RUN:
      conEntry->SetAllowRun(true);
      SetState(conEntry, PVR_STATE_ACTIVATING);
      break;
      
    case PVR_EVENT_CONNECTED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
      
      // 48 defensive programming - The EPG may invoke STREAM ON directly 
      //      (in Opentv environment) without calling the panel, this will cause a RUN_OK
      //      from 48 even though PANEL_AllowRun has not been called 
    case PVR_EVENT_RUN_OK:
      conEntry->SetAllowRun(true);
      SetState(conEntry, PVR_STATE_ACTIVE);
      break;
      
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //       these can be changed back to asserts only
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
      
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
    case PVR_EVENT_RUN_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmConnectedState


//---------------------------------------------------------------------------
// Function: FsmActivatingState
// Purpose: Part of the Record State Machine, handles events of ACTIVATING state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmActivatingState(_in_ tPvrConnection* conEntry,
                                  _in_ tPvrEvent event, 
                                  _in_ tPvrEventData *data)
{
  UNUSED_ARG(data)
    
  switch(event)
  {
    
    case PVR_EVENT_RUN_OK:
      SetState(conEntry, PVR_STATE_ACTIVE);
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_RUN);
      break;
      
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_STOP:
      SetState(conEntry, PVR_STATE_STOPPING);
      break;
      
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      break;
      
    case PVR_EVENT_USER_ALLOW_RUN:
      // Do Nothing 
      break;
      
      // 48 defensive programming, we are afraid that someone will stop the program with
      //       opentv behind the panel's back.. thus, we will received a STOP_OK without asking
      //       for a stop
      
    case PVR_EVENT_STOP_OK:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::ActivatingState.  Event PVR_EVENT_STOP_OK"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //       these can be changed back to asserts only
      
    case PVR_EVENT_STOP_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
      
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmActivatingState

//---------------------------------------------------------------------------
// Function: FsmActiveState
// Purpose: Part of the Record State Machine, handles events of SUSPENDED_CONFIGURE state
// Arguments: 
//         con_entry : The relevant xConnnection entry in the cons array
//         event :    The FSM event
//         data  : Additional data attached to the event
//Returns: XSTATUS_OK on success, other values indicate errors 
//---------------------------------------------------------------------------
static XSTATUS FsmActiveState (_in_ tPvrConnection* conEntry,
                                _in_ tPvrEvent event, 
                                _in_ tPvrEventData *data)
                                /*!<
                                \Description: Part of the Record State Machine, handles events on the ACTIVE state
                                \Parameters: 
                                \- con_entry : The relavent xconnnection entry in the cons array
                                \- event :    The FSM event
                                \- data   Additional data attached to the event
                                \Returns: XSTATUS_OK on success, other values indicate errors 
                                \*---------------------------------------------------------------------------*/
{
  UNUSED_ARG(data)

  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      break;
      
      
    case PVR_EVENT_USER_STOP:
      SetState(conEntry, PVR_STATE_STOPPING);
      break;
      
      
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_CONNECTED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_USER_ALLOW_RUN:
      // Do NOthing
      break;
      
    case PVR_EVENT_CONNECTED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_CONFIGURE);
      break;
      
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
      SetState(conEntry, PVR_STATE_SUSPENDED_RUN);
      break;
      
      // 48 defensive programming - When 48 layer decides to conform to the 48 api document
      //       these can be changed back to asserts only
      
    case PVR_EVENT_STOP_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      // Yair: This is a patch at barak's request, trec for some reason sends RUN_OK 
      //       twice. So no ASSERT, and just ignore the second time.. (This is the second time) */
    case PVR_EVENT_RUN_OK:
      // Do Nothing
      break;
      
      // 48 defensive programming, we are afraid that someone will stop the program with
      //       opentv behind the panel's back.. thus, we will received a STOP_OK without asking
      //       for a stop 
      
    case PVR_EVENT_STOP_OK:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::ActiveState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
      
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
    default:
      break;
  }
  
  return XSTATUS_OK;
}//FsmActiveState

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FsmStoppingState (_in_ tPvrConnection* conEntry,
                                  _in_ tPvrEvent event, 
                                  _in_ tPvrEventData *data)
                                  /*!<
                                  \Description: Part of the Record State Machine, handles events on the STOPPING state
                                  \Parameters: 
                                  \- con_entry : The relavent xconnnection entry in the cons array
                                  \- event :    The FSM event
                                  \- data   Additional data attached to the event
                                  \Returns: XSTATUS_OK on success, other values indicate errors 
                                  \*---------------------------------------------------------------------------*/
{
  UNUSED_ARG(data)

  switch(event)
  {
    case PVR_EVENT_USER_ALLOW_RELEASE:
      conEntry->SetAllowRelease(true);
      break;
      
    case PVR_EVENT_STOP_OK:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
      //PSC_DEBUGLOGF(("FSM::StoppingState.  Event PVR_EVENT_USER_STOP"));
      conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      break;
      
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
    case PVR_EVENT_USER_ALLOW_RUN:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_USER_STOP:
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_WARN:
      // Do Nothing
      break;
      
    case PVR_EVENT_STOP_FATAL:
      break;
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
    default:
      break;
  }
  
  return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FsmWaitUserReleaseState (_in_ tPvrConnection* conEntry,
                                         _in_ tPvrEvent event, 
                                         _in_ tPvrEventData *data)
                                         /*!<
                                         \Description: Part of the Record State Machine, handles events on the WAIT_RELEASE state
                                         \Parameters: 
                                         \- con_entry : The relavent xconnnection entry in the cons array
                                         \- event :    The FSM event
                                         \- data    Additional data attached to the event
                                         \Returns: XSTATUS_OK on success, other values indicate errors 
                                         \*---------------------------------------------------------------------------*/
{
  UNUSED_ARG(data)

  switch (event)
  {
    case PVR_EVENT_USER_ALLOW_RELEASE:
      
      conEntry->SetAllowRelease(true);  
      SetState(conEntry, PVR_STATE_DISCONNECTING);
      /* NOTE: Not allowed to use con_entry anymore, it may be dead already */
      break;
      
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_STOP_FATAL:
      /* ignore */
      break;
      
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_WARN:
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_USER_STOP:
    case PVR_EVENT_USER_ALLOW_RUN:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      /* Do Nothing */
      break;
      
    case PVR_EVENT_USER_CONFIGURE:
    case PVR_EVENT_DISCONNECTED_OK:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_DISCONNECTED_FATAL:
    default:
      break;
  }
  
  return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FsmDisconnectingState (_in_ tPvrConnection* conEntry,
                                       _in_ tPvrEvent event, 
                                       _in_ tPvrEventData *data)
                                       /*!<
                                       \Description: Part of the Record State Machine, handles events on the DISCONNECTING state
                                       \Parameters: 
                                       \- con_entry : The relavent xconnnection entry in the cons array
                                       \- event :    The FSM event
                                       \- data    Additional data attached to the event
                                       \Returns: XSTATUS_OK on success, other values indicate errors 
                                       \*---------------------------------------------------------------------------*/
{
  UNUSED_ARG(data)
  switch(event)
  {
    case PVR_EVENT_DISCONNECTED_OK:
      //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
      conEntry->NotifyConnectionState(PVR_MSG_XCON_RELEASED);
      conEntry->Free();
      break;
      
    case PVR_EVENT_CONNECTED_OK:
    case PVR_EVENT_CONNECTED_WARN:
    case PVR_EVENT_CONNECTED_FATAL:
    case PVR_EVENT_CONNECTED_PENDING:
    case PVR_EVENT_DISCONNECTED_WARN:
    case PVR_EVENT_USER_ALLOW_RELEASE:
    case PVR_EVENT_USER_ALLOW_RUN:
    case PVR_EVENT_USER_STOP:
    case PVR_EVENT_RUN_OK:
    case PVR_EVENT_RUN_WARN:
    case PVR_EVENT_RUN_FATAL:
    case PVR_EVENT_STOP_OK:
    case PVR_EVENT_STOP_UNSOLICITED_WARN:
    case PVR_EVENT_STOP_FATAL:
    case PVR_EVENT_STOP_UNSOLICITED_FATAL:
      /* Do Nothing */
      break;
      
      
    case PVR_EVENT_DISCONNECTED_FATAL:
      break;
      
    case PVR_EVENT_USER_CONFIGURE:
    default:
      break;
  }
  
  return XSTATUS_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void FsmOnEntry(_in_ tPvrConnection* conEntry, 
                        _in_ tPvrState state)
                        /*!<
                        \Description: Handles The FSM's OnEntry funcionality (called whenever a SetState is called)
                        \Parameters: 
                        \- con_entry : The relavent xconnnection entry in the cons array
                        \- state :  The new state
                        \Returns: None
                        \*---------------------------------------------------------------------------*/
{
  XSTATUS status;
  
  switch (state)
  {
    case PVR_STATE_CONNECTED:
    /* Series of operations to perform on the first time 
         we are connected */
      if (!conEntry->hasBeenConnected_)
      {
        conEntry->hasBeenConnected_ = true;
        
        // Notify users 
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_CONFIGURED);
        conEntry->NotifyConnectionState(PVR_MSG_XCON_CONFIGURED);
        
      }
      
      //   If the user allowed running -> To to activating
      //   else -> wait in PVR_STATE_CONNECTED for the user to run the xcon
      if( conEntry->allowRun_ )
      {
        SetState(conEntry, PVR_STATE_ACTIVATING);
      }
      break;
      
    case PVR_STATE_ACTIVATING:
      status = conEntry->RunXConnection();
      
      if (status == XSTATUS_OK)
      {
        SetState(conEntry, PVR_STATE_ACTIVE);
      } 
      else if (status != XSTATUS_ASYNCHRONOUS) /* There was an error */
      {
        /* Notify the users of the error */
        //PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, E_REC_ERR_REASON_UNKNOWN);
        //conEntry->NotifyResult();
        SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      }
      break;
      
      
    case PVR_STATE_ACTIVE:
      // Reset acutal_end_time, this is done in case we return from suspended,
      //         and an end time is already set. Importent NOTE: The PSC queries the 
      //         actual_end_time to know if we are in a suspended state. If the time 
      //         is invalid, the PSC knows that the xcon is in active 
      
      //cons[con_entry].actual_end_time     = invalid_time;
      
      
      // if this is the first time that we are ACTIVE jot down
      //   the time
      if( !conEntry->hasBeenActive_ )
      {
        conEntry->hasBeenActive_ = true;
        
        /* Notify users */
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_ACTIVE);
        conEntry->NotifyConnectionState(PVR_MSG_XCON_ACTIVE);
        
        //TDATE_GetCurrent(&cons[con_entry].actual_start_time);
      }
      
      break;
      
    case PVR_STATE_STOPPING:
      
      status = conEntry->StopXConnection();
      if( status == XSTATUS_OK )
      {
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
        //conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
        SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      }
      else if (status != XSTATUS_ASYNCHRONOUS) /* Assume the connection is stopped */
      {
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
        //PSC_DEBUGLOGF(("FSM::OnEntry.  Event PVR_EVENT_USER_STOP"));
        conEntry->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
        SetState(conEntry, PVR_STATE_WAIT_USER_RELEASE);
      }
      break;
      
    case PVR_STATE_WAIT_USER_RELEASE:
      
      if( conEntry->allowRelease_ )
      {
        SetState(conEntry, PVR_STATE_DISCONNECTING);
      }
      break;
      
    case PVR_STATE_DISCONNECTING:
      status = conEntry->ReleaseXConnection();
      if (status == XSTATUS_OK)
      {
        /* The death of the XCON in cons */
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
        conEntry->NotifyConnectionState(PVR_MSG_XCON_RELEASED);
        conEntry->Free();
      }
      else if (status != XSTATUS_ASYNCHRONOUS)
      {
        /* Assume that the XCON is dead in 48. Kill it in the panel, too*/
        //PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
        conEntry->NotifyConnectionState(PVR_MSG_XCON_RELEASED);
        conEntry->Free();
      }
      break;
  #ifdef ENABLE_LP64_SUPPORT // Switch_write causes optimization and result in loop rolling
	  default: //NK
	  	break;
  #endif
  }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FsmOnExit(_in_ tPvrConnection* conEntry, 
                       _in_ tPvrState state)
                       /*!<
                       \Description: Handles The FSM's OnExit funcionality (called whenever a SetState is called)
                       \Parameters: 
                       \- con_entry : The relavent xconnnection entry in the cons array
                       \- state : The new state
                       \Returns: None
                       \*---------------------------------------------------------------------------*/
{
  UNUSED_ARG(conEntry)

  switch (state)
  {
    case PVR_STATE_ACTIVE:
      // Jot down the time we left active 
      // TDATE_GetCurrent(&cons[con_entry].actual_end_time);
      break;
  #ifdef ENABLE_LP64_SUPPORT //Switch_write causes optimization and result in loop rolling
	  default: //NK
	  	break;
  #endif
  }
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SetState(_in_ tPvrConnection* conEntry, _in_ tPvrState state)
/*!<
\Description: Sets the state of an XConnection
\Parameters: 
\- con_entry : The connection entry to change the state for
\- state : The new state
\Returns: None
\*---------------------------------------------------------------------------*/
{
  tPvrState oldState = conEntry->state_;
  
  FsmOnExit(conEntry,  oldState);
  conEntry->state_ = state;
  
  // Hook for signal status changes 
  conEntry->ProcessSignalChange();
  
  //PSC_DEBUGLOGF(("FSM::OnEntry.  Changing state from: %d to: %d", oldState, state));
  FsmOnEntry(conEntry, state);
  
  return;
}



