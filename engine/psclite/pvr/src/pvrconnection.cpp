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
*  File Name           :  pvrconnection.cpp
*  Author              :  aweitman
*  Originated          :  2005/04/12 15:02:53 GMT
*
******************************************************************************/

extern "C"
{
#include "xt_t048.h"
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "pvrconnection.hpp"
#include "tmanager.hpp"
#include "client.hpp"

//COMPONENT_TYPE(TRACE_PVR)
//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: Init
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tPvrConnection::Init()
{
  xcon_ = XCONNECTION_INVALID;
  state_ = PVR_STATE_IDLE;
  type_ = PVR_XCON_TYPE_UNDEFINED;

  inUse_ = false;
  allowRun_ = true;
  allowRelease_ = true;
  hasBeenActive_ = false;
  hasBeenConnected_ = false;
  isStopModeOverriden_ = false;
  stopMode_ = XSTOP_MODE_DEFAULT;
}//Init


//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: GetXConStatus
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::GetXConStatus(tXconStatus *pXconStatus)
{
  XSTATUS stat = XSTATUS_OK;

  if( !pXconStatus )
    return XSTATUS_PARAM_ERROR;

  *pXconStatus = XCON_STATUS_UNDEFINED;

  switch(state_)
  {
  case PVR_STATE_IDLE:
		  *pXconStatus = XCON_STATUS_UNDEFINED;
      stat = XSTATUS_ERROR;
      break;

		case PVR_STATE_CONNECTING:
      *pXconStatus = XCON_STATUS_CONFIGURING;
      break;

    case PVR_STATE_SUSPENDED_CONFIGURE:
      if( hasBeenActive_ )
      {
        *pXconStatus = XCON_STATUS_ACTIVE;
      }
      else
      {
        if( hasBeenConnected_ )
        {
          if( allowRun_ )
          {
            *pXconStatus = XCON_STATUS_ACTIVATING;
          }
          else
          {
            *pXconStatus = XCON_STATUS_CONFIGURED;
          }
        }
        else
        {
          *pXconStatus = XCON_STATUS_CONFIGURING;
        }
      }
      break;

    case PVR_STATE_SUSPENDED_RUN:
      if( hasBeenActive_ )
      {
        *pXconStatus = XCON_STATUS_ACTIVE;
      }
      else
      {
        *pXconStatus = XCON_STATUS_ACTIVATING;
      }
      break;

    case PVR_STATE_PENDING:
      *pXconStatus = XCON_STATUS_CONFIGURING;
      break;

    case PVR_STATE_CONNECTED:
      if( hasBeenActive_ )
      {
        *pXconStatus = XCON_STATUS_ACTIVE;
      }
      else
      {
        *pXconStatus = XCON_STATUS_CONFIGURED;
      }
      break;

    case PVR_STATE_ACTIVATING:
      if( hasBeenActive_ )
      {
        *pXconStatus = XCON_STATUS_ACTIVE;
      }
      else
      {
        *pXconStatus = XCON_STATUS_ACTIVATING;
      }
      break;

    case PVR_STATE_ACTIVE:
      *pXconStatus = XCON_STATUS_ACTIVE;
      break;

    case PVR_STATE_STOPPING:
      *pXconStatus = XCON_STATUS_STOPPING;
      break;

    case PVR_STATE_WAIT_USER_RELEASE:
      *pXconStatus = XCON_STATUS_STOPPED;
      break;

    case PVR_STATE_DISCONNECTING:
      *pXconStatus = XCON_STATUS_RELEASING;
      break;

    default:
      stat = XSTATUS_ERROR;
      break;
  }

  return stat;
}//GetXConStatus

//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: Free
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
void tPvrConnection::Free()
{
  inUse_ = false;
  state_ = PVR_STATE_IDLE ;
}//Free



//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: ConfigureXConnection
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::ConfigureXConnection(tPvrXConType type,XLOCATOR* src,XLOCATOR* dest)
{
  Init();
  inUse_ = true;
  type_ = type;
  xloc_ = *src;

  //only have one destination
  //XMW_LOCATOR_MakeDecoder(0, dest);
  //Make sure we use the destination as passed in from the outside.
//#ifdef XCONN_ID_CHANGES
//	if(src->type.event.tag == XLOCATOR_TYPE_IP_EVENT_DVB_SI)
//	{
//  		return XMW_CONN_Configure(XCONNID_IP1_LIVE,
//                            src,
//                            dest,
//                            &xcon_,
//                            XCONNECTION_INVALID,
//                            XRESOURCE_TYPE_TUNER
//                           );
//	}
//	else
//	{
 // 		return XMW_CONN_Configure(XCONNID_T1_LIVE,
//                            src,
//                            dest,
//                            &xcon_,
//                            XCONNECTION_INVALID,
//                            XRESOURCE_TYPE_TUNER
//                           );
//	}
//
//#else
  return XMW_CONN_Configure(XCONNID_T1_LIVE,
                            src,
                            dest,
                            &xcon_,
                            XCONNECTION_INVALID,
                            XRESOURCE_TYPE_TUNER
                           );
//#endif /* XCONN_ID_CHANGES */
}//ConfigureXConnection

//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: RunXConnection
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::RunXConnection()
{
  return XMW_CONN_Run( xcon_ );
}//RunXConnection

//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: StopXConnection
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::StopXConnection()
{

  XSTATUS stat = XSTATUS_OK;

  //PSC_TRACE_INFO(("tPvrConnection::StopXConnection.  State:  %d", this->state_));
  stat = XMW_CONN_Stop( xcon_, stopMode_ );
  if (isStopModeOverriden_ == true)
  {
  	isStopModeOverriden_ = false;
	stopMode_ = XSTOP_MODE_DEFAULT;
  }
  return stat;

}//StopXConnection

//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: ReleaseXConnection
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::ReleaseXConnection()
{
  return XMW_CONN_FreeConn( xcon_ );
}//ReleaseXConnection


XSTATUS tPvrConnection::SetOverridenVideoMode(_in_ XSTOP_MODE stop_mode)
{
	stopMode_ = stop_mode;
	isStopModeOverriden_ = true;
	return XSTATUS_OK;
}

XSTATUS tPvrConnection::GetOverridenVideoMode(_out_ XSTOP_MODE *pstop_mode)
{
	XSTATUS xstatus = XSTATUS_ERROR;
	if(isStopModeOverriden_ == true)
	{
		*pstop_mode = stopMode_;
		 xstatus = XSTATUS_OK;
	}
	return xstatus;
}

void tPvrConnection::ResetOverridenVideoMode()
{
	isStopModeOverriden_ = false;
	stopMode_ = XSTOP_MODE_DEFAULT;
}


//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: ProcessSignalChange
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::ProcessSignalChange()
{
  //	 Explaination for the logic of this function:
  //
  //		Some definitions:
  //
  //		Each XCON state has at a given time one of the following properties:
  //			"gained", "lost" or "Undefined"
  //			(These properties denote the state of the tuner used by the xcon)
  //
  //		A TUNER has one of two states according to the following rules:
  //
  //		1) "Signal gained" state occurs when :
  //				At least one xconnection using the tuner is in a "Gained" state
  //
  //		2) "Signal lost" state occurs happens when :
  //				At least one xconnection using the tuner is in a "Lost" state AND there
  //				is no xconnection using the tuner in a "Gained" state.
  //
  //		3) If rules 1 & 2 don't apply to the tuner, the previous state is kept (The initial
  //		   state is "Signal lost"
  //
  //	   "Signal state change" happens when a tuner changes its state from "Signal Gained" to
  //			"Signal lost" or vice versa. A notification is sent to the panel clients when this
  //			occures.
  //
  //		The function...is divided in to three parts.
  //			a) Initialize internal variables i.e, set the temporary tuner status to "undefined"
  //			b) Loop through the xconnections, and determine the current state of each tuner.
  //			c) Check if there was a change in state and notify the clients if so
  //

  if( inUse_ )
  {
    tSignalStatus oldSignalStatus = tTuner::Instance()->GetSignalStatus();
    tSignalStatus newSignalStatus = GetSignalStatus();
    if( oldSignalStatus != newSignalStatus )
    {
      // Save the new value
      tTuner::Instance()->SetSignalStatus(newSignalStatus);
    }
  }

  return XSTATUS_OK;
}//ProcessSignalChange

//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: NotifyConnectionState
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
XSTATUS tPvrConnection::NotifyConnectionState(tPvrMsgType msg)
{
#ifdef ENABLE_LP64_SUPPORT
  unsigned short notifyEvent=0;
#else
  unsigned short notifyEvent;
  #endif
  switch(msg)
  {
  case(PVR_MSG_XCON_CONFIGURED):
    notifyEvent = E_XPVR_NOTIFY_CREATED_LIVE;
    break;
  case(PVR_MSG_XCON_ACTIVE):
    notifyEvent = E_XPVR_NOTIFY_START_LIVE;
    break;
  case(PVR_MSG_XCON_STOPPED):
    notifyEvent = E_XPVR_NOTIFY_STOP_LIVE;
    break;
  case(PVR_MSG_XCON_RELEASED):
    notifyEvent = E_XPVR_NOTIFY_DESTROYED_LIVE;
    break;
#ifdef ENABLE_LP64_SUPPORT
  default: //NK
 break;
#endif
  };

  return tClientDBTable::Instance()->NotifyEvent(notifyEvent, xcon_, 0, XCLIENT_ILLEGAL_ID);
}//NotifyConnectionState


//---------------------------------------------------------------------------
// Class: tPvrConnection
// Method: GetSignalStatus
// Purpose:
// Arguments:
// Returns:
//---------------------------------------------------------------------------
tSignalStatus tPvrConnection::GetSignalStatus()
{
  switch( state_ )
  {

		case PVR_STATE_CONNECTED:
    case PVR_STATE_ACTIVATING:
    case PVR_STATE_ACTIVE:
		    return SIGNAL_STATUS_GAINED;

    case PVR_STATE_SUSPENDED_CONFIGURE:
    case PVR_STATE_SUSPENDED_RUN:
      return SIGNAL_STATUS_LOST;

    case PVR_STATE_IDLE:
    case PVR_STATE_CONNECTING:
    case PVR_STATE_PENDING:
    case PVR_STATE_STOPPING:
    case PVR_STATE_WAIT_USER_RELEASE:
    case PVR_STATE_DISCONNECTING:
      return SIGNAL_STATUS_UNDEFINED;
#ifdef ENABLE_LP64_SUPPORT
	default:  //NK
		break;		 
#endif
  }

  return SIGNAL_STATUS_UNDEFINED;
}//GetSignalStatus
