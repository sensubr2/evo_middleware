/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: The Panel FSM

  ===========================================================================
  VSS file:    $Workfile: PvP_fsm.c $    $Revision: 22 $
  VSS last change:    $Author: Ymirsky $    $Date: 8/26/04 5:05p $    $Modtime: 8/25/04 5:56p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvp_common.h"
#include "pvp_fsm.h"
#include "pvp_gen.h"
#include "pvp_play.h"
#include "pvp_vodplay.h"
#include "pvr_utils.h"
#include "pvp_rec.h"

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
#include "pvp_transcode.h"
#endif

#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PVP_FSM", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"               */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS PANEL_FsmIdleState(_in_ unsigned short con_entry,
                                         _in_ PANEL_EVENT event,
                                         _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmConnectingState(_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmSuspendedConfigureState (_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmSuspendedRunState (_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmPendingState(_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmConnectedState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmActivatingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmActiveState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmActivatingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmActiveState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmStoppingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmWaitUserReleaseState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmDisconnectingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

PRVFUNC XSTATUS PANEL_FsmResetingState     (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data);

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
PRVFUNC XSTATUS PANEL_FsmReConfigureState(_in_ unsigned short con_entry,
                                             _in_ PANEL_EVENT event,
                                             _in_ PANEL_EVENT_DATA *data);
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

PRVFUNC void PANEL_FsmOnEntry(_in_ unsigned short con_entry,
    _in_ PANEL_STATE state);

PRVFUNC void PANEL_FsmOnExit(_in_ unsigned short con_entry,
    _in_ PANEL_STATE state);

PRVFUNC void PANEL_SetState(_in_ unsigned short con_entry, _in_ PANEL_STATE state);

PRVFUNC char *PANEL_EVENT_2_STR(_in_ PANEL_EVENT event);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/




/*
**
**  T   H   E
**
**  F   S   M
**
**  Notes:
**
**  1. The notification to the users should be done always before the SetState call.
**     Why??
**       SetState invokes the OnEntry & OnExit functions and they may send the user
**       messages, so to prevent messages arriving at the wrong order, SetState is called
**       AFTER the user notification.
**       There is no problem of consistency (i.e, what if the user calls us before we
**       managed to change the state..) because the all our API's and notifications are
**       semaphored.
**
**  2. The following functions check or change the state outside of this module.
**
**     If you change ANY state machine logic, PLEASE, go over these functions and check
**     that they are still consistent.
**
**     PANEL_InitEntry
**     PANEL_IsStateTuned
**     PANEL_GetXConStatus
**     PANEL_GetXconByConId
**     PANEL_DebugDisplay
**     PANEL_HandleInternalPlayAlarm
**
*/


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Fsm(_in_ XUSHORT con_entry,
                                _in_ PANEL_EVENT event,
                                _in_ PANEL_EVENT_DATA* data)
{
    XDEBUG_DEFINE_FUNC("PANEL_Fsm")
    XSTATUS stat = X_OK;

    /* Debug printout : XCon, Current State & Event */
    XDEBUG_HIGH_REPORT_3(0u,"XCon %d got %s (in %s)", cons[con_entry].xcon, PANEL_EVENT_2_STR(event), PANEL_STATE_2_STR(cons[con_entry].state) );

    switch (cons[con_entry].state)
    {
        case PANEL_STATE_IDLE:
            PANEL_FsmIdleState(con_entry,event,data);
            break;

        case PANEL_STATE_CONNECTING:
            PANEL_FsmConnectingState (con_entry,event,data);
            break;

        case PANEL_STATE_PENDING:
            PANEL_FsmPendingState (con_entry, event, data);
            break;

        case PANEL_STATE_SUSPENDED_CONFIGURE:
            PANEL_FsmSuspendedConfigureState (con_entry,event,data);
            break;

        case PANEL_STATE_SUSPENDED_RUN:
            PANEL_FsmSuspendedRunState (con_entry,event,data);
            break;

        case PANEL_STATE_CONNECTED:
            PANEL_FsmConnectedState (con_entry,event,data);
            break;

        case PANEL_STATE_ACTIVATING:
            PANEL_FsmActivatingState (con_entry, event,data);
            break;

        case PANEL_STATE_ACTIVE:
            PANEL_FsmActiveState (con_entry, event,data);
            break;

        case PANEL_STATE_STOPPING:
            PANEL_FsmStoppingState (con_entry, event,data);
            break;

        case PANEL_STATE_WAIT_USER_RELEASE:
            PANEL_FsmWaitUserReleaseState (con_entry, event,data);
            break;

        case PANEL_STATE_DISCONNECTING:
            PANEL_FsmDisconnectingState (con_entry, event,data);
            break;

        case PANEL_STATE_RESETING:
            PANEL_FsmResetingState (con_entry, event,data);
            break;

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_STATE_RECONFIGURE:
            PANEL_FsmReConfigureState (con_entry, event,data);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"XCON in unknown state");
            break;
    }
    /* NOTE: Not allowed to use con_entry after this, it may be dead */
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmIdleState(_in_ unsigned short con_entry,
                                         _in_ PANEL_EVENT event,
                                         _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the IDLE state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmIdleState")

    XSTATUS stat = X_OK;

    UNUSED_ARG(data)

    switch (event)
    {
        case PANEL_EVENT_USER_CONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTING);
            break;

        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
        case PANEL_EVENT_USER_STOP:
        case PANEL_EVENT_USER_ALLOW_RELEASE:
        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_WARN:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:
        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_RUN_OKAY_TO_RESUME:


        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"FsmIdleState : Unexpected event");
        break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmConnectingState(_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the CONNECTING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmConnectingState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch (event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            /* no change of state */
            break;

        case PANEL_EVENT_USER_STOP:
            PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
            break;

        case PANEL_EVENT_CONNECTED_OK:
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_CONNECTED_PENDING:
            PANEL_SetState(con_entry,PANEL_STATE_PENDING);
            break;

        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"FsmConnectingState : Unexpected event 1");
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"FsmConnectingState : Unexpected event 2");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"FsmConnectingState : Unexpected event");
            break;
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmSuspendedConfigureState (_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events of SUSPENDED_CONFIGURE state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmSuspendedConfigureState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            /* no change of state */
            break;

        case PANEL_EVENT_USER_STOP:
            /* No need to stop the connection because we are waiting for the configure
               stage .. */
            PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
            break;

        case PANEL_EVENT_CONNECTED_OK:
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD)
            {
                XDEBUG_HIGH_REPORT_2(0u,"Record xcon(%d) got an PANEL_EVENT_CONNECTED_OK is_mdi_closed %d ",cons[con_entry].xcon,cons[con_entry].specific.record.is_mdi_closed);
                if(XTRUE == cons[con_entry].specific.record.is_mdi_closed)
                {
                    PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                }

            }
            else{
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
            }
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            /* Do Nothing */
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            /* Do nothing */
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmSuspendedState : Unexpected event 1");
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmSuspendedState : Unexpected event 2");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
            /* do nothing */
            break;
        case PANEL_EVENT_MDI_CLOSED:
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
                XDEBUG_HIGH_REPORT_2(0u,"Record xcon(%d) got an PANEL_EVNET_MDI_CLOSED is_connct_recvd %d ",cons[con_entry].xcon,cons[con_entry].specific.record.is_connct_recvd);
                if(XTRUE == cons[con_entry].specific.record.is_connct_recvd){
                    PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                }
            }
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmSuspendedState : Unexpected event");
            break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmSuspendedRunState (_in_ unsigned short con_entry,
                                               _in_ PANEL_EVENT event,
                                               _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events of SUSPENDED_RUN state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmSuspendedRunState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            /* no change of state */
            break;

        case PANEL_EVENT_USER_STOP:
            PANEL_SetState(con_entry,PANEL_STATE_STOPPING);
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            break;

        case PANEL_EVENT_CONNECTED_OK:
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD)
            {
                if(XTRUE == cons[con_entry].specific.record.is_mdi_closed)
                {
                    PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                }
            }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            else if(cons[con_entry].con_type == PANEL_XCON_TYPE_PLAY && cons[con_entry].con_id == E_XCONNID_ABR_VOD_PLAY)
#else
            else if(cons[con_entry].con_type == PANEL_XCON_TYPE_UPLAY && cons[con_entry].con_id == E_XCONNID_ABR_VOD_PLAY)
#endif
            {
                /* Need update the request position with current position to aviod playing back from start of the file */
                cons[con_entry].specific.play.requested_offset = cons[con_entry].specific.play.current_offset;
                PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);

            }
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                        else if(cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT)
                        {
                                /* Need update the request position with current position to aviod playing back from start of the file */
                                cons[con_entry].specific.abrcontent.requested_offset = cons[con_entry].specific.abrcontent.current_offset;
                                PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                        }
#endif
            else
                        {
                PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
            }
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            /* Do nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
            /* do nothing */
            break;
        case PANEL_EVENT_MDI_CLOSED:
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD){
                XDEBUG_HIGH_REPORT_2(0u,"Record xcon(%d) got an PANEL_EVNET_MDI_CLOSED is_connct_recvd %d ",cons[con_entry].xcon,cons[con_entry].specific.record.is_connct_recvd);
                if(XTRUE == cons[con_entry].specific.record.is_connct_recvd){
                    PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                }
            }

            break;

        case PANEL_EVENT_RUN_OK:
            cons[con_entry].specific.record.is_mdi_closed = XFALSE;
            PANEL_SetState(con_entry,PANEL_STATE_ACTIVE);
            break;


        /* 48 defensive programming, we are afraid that someone will stop the program with
           opentv behind the panel's back.. thus, we will received a STOP_OK without asking
           for a stop */
        case PANEL_EVENT_STOP_OK:
            XDEBUG_WARNING_1(0u,"xcon(%d) got an unexpected STOP_OK event, notifying new PANEL_MSG_XCON_STOPPED state and acting as if a stop was requested",cons[con_entry].xcon);
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
            XDEBUG_LOW_REPORT_0(0u, "Got NEED_RESET on suspended state" );
            PANEL_SetState(con_entry,PANEL_STATE_RESETING);
            break;

        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmSuspendedState : Unexpected event");
            break;
    }
    return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmPendingState(_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the PENDING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmPendingState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            /* no change of state */
            break;

        case PANEL_EVENT_USER_STOP:
            PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
            break;

        case PANEL_EVENT_CONNECTED_OK:
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_CONNECTED_PENDING:
            /* Do Nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_RUN_WARN:
            /* Do Nothing  - err - 48 get to this stat on live xcons (Reuven.N) */
            XDEBUG_WARNING_1(0u,"xcon(%d) got an unexpected RUN_WARN event, ignoring",cons[con_entry].xcon);
            break;

        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmPendingState : Unexpected event 1");
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmPendingState : Unexpected event 2");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;


        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmPendingState : Unexpected event");
            break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmConnectedState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the CONNECTED state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmConnectedState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
            break;

        case PANEL_EVENT_USER_STOP:
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry, PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            PANEL_SetState(con_entry, PANEL_STATE_ACTIVATING);
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;


        /* 48 defensive programming - The EPG may invoke STREAM ON directly
            (in Opentv environment) without calling the panel, this will cause a RUN_OK
            from 48 even though PANEL_AllowRun has not been called */
        case PANEL_EVENT_RUN_OK:
            XDEBUG_WARNING_1(0u,"Unexpected RUN_OK message received. EPG is bypassing panel on xcon(%d)", cons[con_entry].xcon);
            PANEL_SetAllowRun(con_entry);
            cons[con_entry].specific.record.is_mdi_closed = XFALSE;
            PANEL_SetState(con_entry, PANEL_STATE_ACTIVE);
            break;


        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActiveState : Unexpected event 1");
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;


        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
        case PANEL_EVENT_RUN_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActiveState : Unexpected event 2");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:
        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmConnectedState : Unexpected event");
            break;
    }
    return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmActivatingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the ACTIVATING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmActivatingState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_RUN_OK:
            cons[con_entry].specific.record.is_mdi_closed = XFALSE;
            PANEL_SetState(con_entry,PANEL_STATE_ACTIVE);
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_RUN);
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_STOP:
            PANEL_SetState(con_entry,PANEL_STATE_STOPPING);
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
            /* Do Nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        /* 48 defensive programming, we are afraid that someone will stop the program with
           opentv behind the panel's back.. thus, we will received a STOP_OK without asking
           for a stop */

        case PANEL_EVENT_STOP_OK:
            XDEBUG_WARNING_1(0u,"xcon(%d) got an unexpected STOP_OK event, handling it",cons[con_entry].xcon);
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_STOP_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActivatingState : Unexpected event 1");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
            XDEBUG_WARNING_0(0u,"Received PANEL_EVENT_STOP_NEED_RESET event. Changing state to PANEL_STATE_RESETING");
            PANEL_SetState(con_entry,PANEL_STATE_RESETING);
            break;
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActivatingState : Unexpected event");
            break;
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmActiveState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the ACTIVE state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmActiveState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            PANEL_SetState(con_entry,PANEL_STATE_RECONFIGURE);
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            break;


        case PANEL_EVENT_USER_STOP:
            PANEL_SetState(con_entry,PANEL_STATE_STOPPING);
            break;


        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_CONNECTED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
            /* Do NOthing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_RUN);
            break;

        /* 48 defensive programming - When 48 layer decides to conform to the 48 api document
           these can be changed back to asserts only */

        case PANEL_EVENT_STOP_FATAL:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActiveState : Unexpected event 1");
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        /* Yair: This is a patch at barak's request, trec for some reason sends RUN_OK
           twice. So no ASSERT, and just ignore the second time.. (This is the second time) */
        case PANEL_EVENT_RUN_OK:
            /* Do Nothing */
            break;

        /* 48 defensive programming, we are afraid that someone will stop the program with
           opentv behind the panel's back.. thus, we will received a STOP_OK without asking
           for a stop */

        case PANEL_EVENT_STOP_OK:
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
            PANEL_SetState(con_entry,PANEL_STATE_RESETING);
            break;

        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:
        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmActiveState : Unexpected event");
            break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmStoppingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the STOPPING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmStoppingState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            break;

        case PANEL_EVENT_STOP_OK:
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
        case PANEL_EVENT_USER_ALLOW_RUN:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_USER_STOP:
        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_WARN:
            /* Do Nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
        case PANEL_EVENT_STOP_NEED_RESET:
            /* do nothing */
            break;

        case PANEL_EVENT_STOP_FATAL:
            stat = X_ERROR;
            XDEBUG_ASSERT_ZERO("XMW_CONN_STOP has failed fatally. The XCon is now stuck");
            break;

        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmStoppingState : Unexpected event");
            break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmWaitUserReleaseState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the WAIT_RELEASE state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmWaitUserReleaseState")
    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch (event)
    {
        case PANEL_EVENT_USER_ALLOW_RELEASE:

            PANEL_SetAllowRelease(con_entry);
            PANEL_SetState(con_entry, PANEL_STATE_DISCONNECTING);
            /* NOTE: Not allowed to use con_entry anymore, it may be dead already */
            break;

        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_STOP_FATAL:
        /* ignore */
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmWaitReleaseState: Unexpected event");
#endif
            break;

        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_WARN:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_USER_STOP:
        case PANEL_EVENT_USER_ALLOW_RUN:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            /* Do Nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:
            /* do nothing */
            break;

        case PANEL_EVENT_USER_CONFIGURE:
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP /* if not defined it is a fall through */
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTING);
            break;
#endif
        case PANEL_EVENT_STOP_NEED_RESET:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:
        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmWaitReleaseState: Unexpected event");
            break;
    }
    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmDisconnectingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the DISCONNECTING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmDisconnectingState")

    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    switch(event)
    {
        case PANEL_EVENT_DISCONNECTED_OK:
            /*
             * If the xconnection is for RECORDING and
             * it entered in to RUN state (than only MDI file is opened)
            */
            #ifdef XTV_WAIT_FOR_MDI_CLOSE_CALLBACK

            if((cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD)\
                  &&(cons[con_entry].has_been_active==XTRUE))
            {
                cons[con_entry].specific.record.is_free_cb_received = XTRUE;

                if(((cons[con_entry].specific.record.is_mdi_closed)\
                      &&(cons[con_entry].specific.record.is_free_cb_received))\

                #ifdef XTVSER_FEATURE_BDL
                      || (cons[con_entry].specific.record.is_BDL)

                #endif
                      )
                {
                      PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
                      PANEL_FreeXConEntry(con_entry);
                }
            }
            else
            #endif
            {
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
                PANEL_FreeXConEntry(con_entry);
            }
           break;

        case PANEL_EVENT_CONNECTED_OK:
        case PANEL_EVENT_CONNECTED_WARN:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_USER_ALLOW_RELEASE:
        case PANEL_EVENT_USER_ALLOW_RUN:
        case PANEL_EVENT_USER_STOP:
        case PANEL_EVENT_RUN_OK:
        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_STOP_OK:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
        case PANEL_EVENT_STOP_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            /* Do Nothing */
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_STOP_NEED_RESET:
            /* do nothing */
            break;

        case PANEL_EVENT_MDI_CLOSED:
        #ifdef XTV_WAIT_FOR_MDI_CLOSE_CALLBACK
            if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD)
            {
                cons[con_entry].specific.record.is_mdi_closed = XTRUE;

                if(((cons[con_entry].specific.record.is_mdi_closed)\
                      &&(cons[con_entry].specific.record.is_free_cb_received))\

                #ifdef XTVSER_FEATURE_BDL
                    || (cons[con_entry].specific.record.is_BDL)\

                #endif
                      )
                {
                      PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
                      PANEL_FreeXConEntry(con_entry);
                }
        }
        #endif
            break;

        case PANEL_EVENT_DISCONNECTED_FATAL:
            stat = X_ERROR;
            XDEBUG_ASSERT_ZERO("Diconnect has failed fatally. The XCon is now stuck");
            break;

        case PANEL_EVENT_USER_CONFIGURE:
        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmDisconnectingState : Unexpected event");
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmResetingState (_in_ unsigned short con_entry,
                                            _in_ PANEL_EVENT event,
                                            _in_ PANEL_EVENT_DATA *data)
/*!<
  \Description: Part of the Record State Machine, handles events on the DISCONNECTING state
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- event :    The FSM event
      \- data       Additional data attached to the event
  \Returns: X_OK on success, other values indicate errors
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmResetingState")

    XSTATUS stat = X_OK;
    UNUSED_ARG(data)

    /* state actions similar to suspended run state */
    switch(event)
    {
        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
        case PANEL_EVENT_MDI_CLOSED:

            XDEBUG_LOW_REPORT_6 (
                        0u,
                        "xconn:(%d) xconnType(%d) event(%s) received is_mdi_closed:%d is_remux_resolved:%d is_stop_requested:%d",cons[con_entry].xcon,cons[con_entry].con_type,
                        (event==PANEL_EVENT_RUN_OKAY_TO_RESUME)?"PANEL_EVENT_RUN_OKAY_TO_RESUME":"PANEL_EVENT_MDI_CLOSED",
                        cons[con_entry].specific.record.is_mdi_closed,
                        cons[con_entry].specific.record.is_remux_solved,
                        cons[con_entry].specific.record.is_stop_requested );

            if ((XTRUE == cons[con_entry].specific.record.is_mdi_closed) &&
                (XTRUE == cons[con_entry].specific.record.is_remux_solved))
                {
                    if(cons[con_entry].specific.record.is_stop_requested == XTRUE)
                    {
                        XDEBUG_LOW_REPORT_0(0u, "SetState(PANEL_STATE_STOPPING)" );
                        PANEL_SetState(con_entry,PANEL_STATE_STOPPING);
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_0(0u, "SetState(PANEL_STATE_ACTVATING)" );
                        PANEL_SetState(con_entry, PANEL_STATE_ACTIVATING);
                    }
                }
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
            PANEL_SetAllowRun(con_entry);
            /* no change of state */
            break;

        case PANEL_EVENT_USER_STOP:

            XDEBUG_LOW_REPORT_3 (
                        0u,
                        "event(PANEL_EVENT_USER_STOP) received is_mdi_closed:%d is_remux_resolved:%d is_stop_requested:%d",
                        cons[con_entry].specific.record.is_mdi_closed,
                        cons[con_entry].specific.record.is_remux_solved,
                        cons[con_entry].specific.record.is_stop_requested );


            if (((XTRUE == cons[con_entry].specific.record.is_mdi_closed) &&
                (XTRUE == cons[con_entry].specific.record.is_remux_solved))
                #ifdef XTVSER_FEATURE_BDL
                    || (cons[con_entry].specific.record.is_BDL)\

                #endif
                )
            {
                XDEBUG_LOW_REPORT_0(0u, "SetState(PANEL_STATE_STOPPING)" );
                PANEL_SetState(con_entry,PANEL_STATE_STOPPING);
            }
            else
            {
                cons[con_entry].specific.record.is_stop_requested = XTRUE;
            }
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            PANEL_SetAllowRelease(con_entry);
            /* no disconnect as in suspended run.*/
            break;

        case PANEL_EVENT_CONNECTED_WARN: /* "forgetting" about the reset */
            PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

        case PANEL_EVENT_RUN_FATAL:
        case PANEL_EVENT_CONNECTED_FATAL:
        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_RUN_WARN:
        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            /* Do nothing */
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
            XDEBUG_WARNING_1(0u,"xcon:%u. redundant reset request", cons[con_entry].xcon);
            break;

        case PANEL_EVENT_CONNECTED_OK: /* "forgeting" about the reset */
            PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
            break;

        case PANEL_EVENT_RUN_OK: /* "forgeting" about the reset */
            cons[con_entry].specific.record.is_mdi_closed = XFALSE;
            PANEL_SetState(con_entry,PANEL_STATE_ACTIVE);
            break;

        /* 48 defensive programming, we are afraid that someone will stop the program with
           opentv behind the panel's back.. thus, we will received a STOP_OK without asking
           for a stop */
        case PANEL_EVENT_STOP_OK:
            XDEBUG_WARNING_1(0u,"xcon(%d) got an unexpected STOP_OK event, notifying new PANEL_MSG_XCON_STOPPED state and acting as if a stop was requested",cons[con_entry].xcon);
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
            PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            break;

        case PANEL_EVENT_CONNECTED_PENDING:
        case PANEL_EVENT_USER_CONFIGURE:
        case PANEL_EVENT_DISCONNECTED_OK:
        case PANEL_EVENT_DISCONNECTED_WARN:
        case PANEL_EVENT_DISCONNECTED_FATAL:

        default:
            stat = X_ERROR;
            XDEBUG_ERROR_0(0u,"PANEL_FsmDisconnectingState : Unexpected event");
    }

    return stat;
}

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_FsmReConfigureState(_in_ unsigned short con_entry,
                                             _in_ PANEL_EVENT event,
                                             _in_ PANEL_EVENT_DATA *data)
    /*!<
      \Description: Part of the Record State Machine, handles events on the RECONFIGURE state
      \Parameters:
          \- con_entry : The relavent xconnnection entry in the cons array
          \- event :    The FSM event
          \- data       Additional data attached to the event
      \Returns: X_OK on success, other values indicate errors
    \*---------------------------------------------------------------------------*/

{
        XDEBUG_DEFINE_FUNC("PANEL_FsmReConfigureState")
        XSTATUS stat = X_OK;

        UNUSED_ARG(data)
        switch (event)
        {
            case PANEL_EVENT_CONNECTED_OK:
            {

                if(cons[con_entry].con_type == PANEL_XCON_TYPE_RECORD)
                {
                    XDEBUG_HIGH_REPORT_2(0u,"Record xcon(%d) got an PANEL_EVENT_CONNECTED_OK is_mdi_closed %d ",cons[con_entry].xcon,cons[con_entry].specific.record.is_mdi_closed);
                    if(XTRUE == cons[con_entry].specific.record.is_mdi_closed)
                    {
                        PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);
                    }

                }
                else
                {
                    PANEL_SetState(con_entry,PANEL_STATE_CONNECTED);

                }

            }
            break;

#if 0
            case PANEL_EVENT_RECONFIGURE:
            {
                PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            }
            break;
#endif
            case PANEL_EVENT_CONNECTED_PENDING:
            {
                PANEL_SetState(con_entry,PANEL_STATE_PENDING);
            }
            break;

            case PANEL_EVENT_CONNECTED_WARN:
            case PANEL_EVENT_STOP_UNSOLICITED_WARN:
                PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
            break;

            case PANEL_EVENT_USER_ALLOW_RELEASE:
                PANEL_SetAllowRelease(con_entry);
                PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
                break;


            case PANEL_EVENT_USER_STOP:
            {
                PANEL_NotifyConState( con_entry, PANEL_MSG_XCON_STOPPED);
                PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            }
            break;


            default:
                stat = X_ERROR;
                XDEBUG_ERROR_0(0u,"FsmIdleState : Unexpected event");
            break;
        }
        return stat;

    }
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_FsmOnEntry(_in_ unsigned short con_entry,
                                    _in_ PANEL_STATE state)
/*!<
  \Description: Handles The FSM's OnEntry funcionality (called whenever a SetState is called)
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- state :    The new state
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmOnEntry")

    XSTATUS status;
    PANEL_XCON_TYPE xcontype;

#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    DSM_FileName dsm_filename;
#endif

    switch (state)
    {
        case PANEL_STATE_CONNECTED:
    #ifdef XTVSER_FEATURE_XADS
    #ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (PANEL_GetXConTypeInternal(con_entry) == PANEL_XCON_TYPE_PLAY)
    #else
    if (PANEL_GetXConTypeInternal(con_entry) == PANEL_XCON_TYPE_UPLAY)
    #endif
    {
        strncpy ((char *)dsm_filename.file_name, (char *)cons[con_entry].specific.play.file_name, PSC_MAX_FILE_NAME);
        DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                DSM_EVENT_TYPE_PLAYBACK_CONFIG,
                                XNULL,
                                &dsm_filename,
                                (DSM_Connection_Id)cons[con_entry].xcon,
                                &playlist_id);


            XDEBUG_HIGH_REPORT_2 (0u,"DSM_NotifyEvent called for PLAY DSM_EVENT_TYPE_PLAYBACK_CONFIG xconn:%d, playlist_handle:%d ",cons[con_entry].xcon, playlist_id);
    }
#endif
            /* Notify users */
            PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_CONFIGURED);

            /* Series of operations to perform on the first time
               we are connected */
            if (!cons[con_entry].has_been_connected)
            {
                cons[con_entry].has_been_connected = XTRUE;

                /* For record xconnections, start monitoring EVENT INFO (In DVB : EIT) */
                if (PANEL_GetXConTypeInternal(con_entry) == PANEL_XCON_TYPE_RECORD)
                {
                    /* Call 48 to enable EIT messages */
                    XDEBUG_EXTBEFORE_1(0u, "XMW_XCONN_EVENT_Monitor. xcon:%u", cons[con_entry].xcon);

                    status = XMW_XCONN_EVENT_Monitor(cons[con_entry].xcon);

                    XDEBUG_EXTAFTER_1(0u, "XMW_XCONN_EVENT_Monitor. status:%d", status);

                    if (status != X_OK)
                    {
                        XDEBUG_HIGH_REPORT_2(0u,"ERROR: No EVENT monitoring for XCON %d. Status %d\n",
                            cons[con_entry].xcon, status);
                    }
                }
            }

            /*
               If the user allowed running -> To to activating
               else -> wait in PANEL_STATE_CONNECTED for the user to run the xcon
            */
            if (PANEL_IsRunAllowed(con_entry))
            {
                PANEL_SetState(con_entry,PANEL_STATE_ACTIVATING);
            }
            break;

        case PANEL_STATE_ACTIVATING:
            status = PANEL_RunCon(con_entry);

            if (status == X_OK)
            {
                cons[con_entry].specific.record.is_mdi_closed = XFALSE;
                PANEL_SetState(con_entry, PANEL_STATE_ACTIVE);
            }
            else if (status != XSTATUS_ASYNCHRONOUS) /* There was an error */
            {
                /* Notify the users of the error */
                PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, E_XREC_ERR_REASON_XCONN_RUN_FAILED);
                PANEL_SetState(con_entry, PANEL_STATE_WAIT_USER_RELEASE);
            }
            break;


        case PANEL_STATE_ACTIVE:
            /* Reset actual_end_time, this is done in case we return from suspended,
               and an end time is already set. Importent NOTE: The PSC queries the
               actual_end_time to know if we are in a suspended state. If the time
               is invalid, the PSC knows that the xcon is in active */
            cons[con_entry].actual_end_time     =   invalid_time;


            /* if this is the first time that we are ACTIVE jot down
               the time */
            if (!cons[con_entry].has_been_active)
            {
                /* Notify users */
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_ACTIVE);
                TDATE_GetCurrent(&cons[con_entry].actual_start_time);
                xcontype = PANEL_GetXConTypeInternal(con_entry);
                XDEBUG_HIGH_REPORT_2(0u,"xcontype=%d,state=%d",xcontype,state);
                /* Specific hook for playbacks - need to check the sync/async get position */
                switch (xcontype) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_PLAY:
#else
                    case PANEL_XCON_TYPE_UPLAY:
#endif
                    status = PANEL_PlayOnActive(con_entry);
                        break;
                    case PANEL_XCON_TYPE_VOD_PLAY:
                        status = PANEL_VODPlayOnActive(con_entry);
                        break;
                    case PANEL_XCON_TYPE_LIVE :
                        status = PANEL_LiveOnActive(con_entry);
                        break;
                        case PANEL_XCON_TYPE_RECORD :
                        status = PANEL_RecOnActive(con_entry);
                        break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        status = PANEL_TranscodeOnActive(con_entry);
                        break;
#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        status = PANEL_AbrcontOnActive(con_entry);
#endif
                    default: /* do nothing */
                        break;
                }
                cons[con_entry].has_been_active = XTRUE;
            }

            else
            {
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_ACTIVE);
                TDATE_GetCurrent(&cons[con_entry].actual_start_time);
                xcontype = PANEL_GetXConTypeInternal(con_entry);
                XDEBUG_HIGH_REPORT_2(0u,"xcontype=%d,state=%d",xcontype,state);
                switch (xcontype)
                {
                    case PANEL_XCON_TYPE_RECORD :
                        status = PANEL_RecOnActive(con_entry);
                        break;
                    default: /* do nothing */
                        break;
                }
            }

            break;

        case PANEL_STATE_STOPPING:

            status = PANEL_StopCon(con_entry, cons[con_entry].stop_mode);
            if (status == X_OK)
            {
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
                PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            }
            else if (status != XSTATUS_ASYNCHRONOUS) /* Assume the connection is stopped */
            {
                XDEBUG_ERROR_1(0u,"PANEL_StopCon returned invalid status %d", status);
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_STOPPED);
                PANEL_SetState(con_entry,PANEL_STATE_WAIT_USER_RELEASE);
            }
            break;

        case PANEL_STATE_WAIT_USER_RELEASE:

            if (PANEL_IsReleaseAllowed(con_entry))
            {
                PANEL_SetState(con_entry,PANEL_STATE_DISCONNECTING);
            }
            break;

        case PANEL_STATE_DISCONNECTING:
            status = PANEL_ReleaseCon(con_entry);
            if (status == X_OK)
            {
                /* The death of the XCON in cons */
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
                PANEL_FreeXConEntry(con_entry);
            }
            else if (status != XSTATUS_ASYNCHRONOUS)
            {
                XDEBUG_ASSERT_ZERO("PANEL_ReleaseCon failed. The xconnection may be stuck");
                /* Assume that the XCON is dead in 48. Kill it in the panel, too*/
                PANEL_NotifyConState(con_entry, PANEL_MSG_XCON_RELEASED);
                PANEL_FreeXConEntry(con_entry);
            }
            break;

            case PANEL_STATE_RESETING:
                        PANEL_CheckMdiFilesState(con_entry);
            break;

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
            case PANEL_STATE_RECONFIGURE:
            {
                /* For record xconnections, start monitoring EVENT INFO (In DVB : EIT) */
                if (PANEL_GetXConTypeInternal(con_entry) == PANEL_XCON_TYPE_RECORD)
                {
                    cons[con_entry].has_been_connected = XFALSE;
                }
                status = PANEL_ReConfigResources(con_entry);
                if(status != XSTATUS_ASYNCHRONOUS)
                {
                    PANEL_SetState(con_entry,PANEL_STATE_SUSPENDED_CONFIGURE);
                }
            }
            break;
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            case PANEL_STATE_SUSPENDED_RUN:
            {
                /*  has_been_active should be set to XFALSE On suspend_run. So that on PANEL_STATE_ACTIVE state
                    user can be notified with PANEL_MSG_XCON_ACTIVE. CQ: ULive02397749 */
                xcontype = PANEL_GetXConTypeInternal(con_entry);
                if (PANEL_XCON_TYPE_ABRCONTENT == xcontype)
                {
                    cons[con_entry].has_been_active = XFALSE;
                }
            }
            break;
#endif /* XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT */
        default:
            break;

    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_FsmOnExit(_in_ unsigned short con_entry,
                                   _in_ PANEL_STATE state)
/*!<
  \Description: Handles The FSM's OnExit funcionality (called whenever a SetState is called)
  \Parameters:
      \- con_entry : The relavent xconnnection entry in the cons array
      \- state :    The new state
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_FsmOnExit")

    switch (state)
    {
        case PANEL_STATE_ACTIVE:
            /* Jot down the time we left active */
            TDATE_GetCurrent(&cons[con_entry].actual_end_time);
            break;
        default:
            break;
    }
}


/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_SetState(_in_ unsigned short con_entry, _in_ PANEL_STATE state)
/*!<
  \Description: Sets the state of an XConnection
  \Parameters:
      \- con_entry : The connection entry to change the state for
      \- state : The new state
  \Returns: None
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_SetState")

    PANEL_STATE oldState = cons[con_entry].state ;

    XDEBUG_HIGH_REPORT_3(0u,"XCon %d changing state from %s to %s",
        cons[con_entry].xcon,
        PANEL_STATE_2_STR(oldState),
        PANEL_STATE_2_STR(state));

    PANEL_FsmOnExit(con_entry,  oldState);
    cons[con_entry].state = state;

    /* Hook for signal status changes */
    PANEL_ProcessSignalChange(con_entry);

    PANEL_FsmOnEntry(con_entry, state);

    return;
}

/*===========================================================================*/
PUBFUNC char *PANEL_STATE_2_STR(_in_ PANEL_STATE state)
{

    switch (state)
    {
        case PANEL_STATE_IDLE:
            return "PANEL_STATE_IDLE";

        case PANEL_STATE_CONNECTING:
            return "PANEL_STATE_CONNECTING";

        case PANEL_STATE_PENDING:
            return "PANEL_STATE_PENDING";

        case PANEL_STATE_SUSPENDED_CONFIGURE:
            return "PANEL_STATE_SUSPENDED_CONFIGURE";

        case PANEL_STATE_SUSPENDED_RUN:
            return "PANEL_STATE_SUSPENDED_RUN";

        case PANEL_STATE_CONNECTED:
            return "PANEL_STATE_CONNECTED";

        case PANEL_STATE_ACTIVATING:
            return "PANEL_STATE_ACTIVATING";

        case PANEL_STATE_ACTIVE:
            return "PANEL_STATE_ACTIVE";

        case PANEL_STATE_STOPPING:
            return "PANEL_STATE_STOPPING";

        case PANEL_STATE_WAIT_USER_RELEASE:
            return "PANEL_STATE_WAIT_USER_RELEASE";

        case PANEL_STATE_DISCONNECTING:
            return "PANEL_STATE_DISCONNECTING";

        case PANEL_STATE_RESETING:
            return "PANEL_STATE_RESETING";

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_STATE_RECONFIGURE:
                    return "PANEL_STATE_RECONFIGURING";
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
        default:
            return "UNKNOWN STATE";
    }
}

PRVFUNC char *PANEL_EVENT_2_STR(_in_ PANEL_EVENT event)
{
    char *result;
    switch (event)
    {
        case PANEL_EVENT_USER_CONFIGURE:
            result = "PANEL_EVENT_USER_CONFIGURE";
            break;

        case PANEL_EVENT_USER_ALLOW_RELEASE:
            result = "PANEL_EVENT_USER_ALLOW_RELEASE";
            break;

        case PANEL_EVENT_USER_STOP:
            result = "PANEL_EVENT_USER_STOP";
            break;

        case PANEL_EVENT_USER_ALLOW_RUN:
            result = "PANEL_EVENT_USER_ALLOW_RUN";
            break;

        case PANEL_EVENT_CONNECTED_OK:
            result = "PANEL_EVENT_CONNECTED_OK";
            break;

        case PANEL_EVENT_CONNECTED_WARN:
            result = "PANEL_EVENT_CONNECTED_WARN";
            break;

        case PANEL_EVENT_CONNECTED_FATAL:
            result = "PANEL_EVENT_CONNECTED_FATAL";
            break;

        case PANEL_EVENT_CONNECTED_PENDING:
            result = "PANEL_EVENT_CONNECTED_PENDING";
            break;

        case PANEL_EVENT_RUN_OK:
            result = "PANEL_EVENT_RUN_OK";
            break;

        case PANEL_EVENT_RUN_WARN:
            result = "PANEL_EVENT_RUN_WARN";
            break;

        case PANEL_EVENT_RUN_FATAL:
            result = "PANEL_EVENT_RUN_FATAL";
            break;

        case PANEL_EVENT_STOP_UNSOLICITED_WARN:
            result = "PANEL_EVENT_STOP_UNSOLICITED_WARN";
            break;

        case PANEL_EVENT_STOP_UNSOLICITED_FATAL:
            result = "PANEL_EVENT_STOP_UNSOLICITED_FATAL";
            break;

        case PANEL_EVENT_STOP_OK:
            result = "PANEL_EVENT_STOP_OK";
            break;

        case PANEL_EVENT_STOP_FATAL:
            result = "PANEL_EVENT_STOP_FATAL";
            break;

        case PANEL_EVENT_DISCONNECTED_OK:
            result = "PANEL_EVENT_DISCONNECTED_OK";
            break;

        case PANEL_EVENT_DISCONNECTED_WARN:
            result = "PANEL_EVENT_DISCONNECTED_WARN";
            break;

        case PANEL_EVENT_DISCONNECTED_FATAL:
            result = "PANEL_EVENT_DISCONNECTED_FATAL";
            break;

        case PANEL_EVENT_RUN_OKAY_TO_RESUME:
            result = "PANEL_EVENT_RUN_OKAY_TO_RESUME";
            break;

        case PANEL_EVENT_STOP_NEED_RESET:
            result = "PANEL_EVENT_STOP_NEED_RESET";
            break;

        case PANEL_EVENT_MDI_CLOSED:
            result = "PANEL_EVNET_MDI_CLOSED";
            break;

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
        case PANEL_EVENT_RECONFIGURE:
            result = "PANEL_EVNET_RECONFIGURE";
            break;

#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/

        default:
            result = "EVENT UNKNOWN";
            break;
    }
    REMOVE_UNUSED_FUNCTION_WARNING(PANEL_EVENT_2_STR);
    return result;
}
