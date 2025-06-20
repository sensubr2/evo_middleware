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
*  File Name           :  pvr.cpp
*  Author              :  mrochkin
*  Originated          :  2005/04/12 15:02:53 GMT
*
******************************************************************************/
#include <string.h>

extern "C"
{
  #include "xt_t048.h"
  #include "ucos.h"
  #include "debuglog.h"
  #include "dbgtracecwrapper.h"
}

#include "pvr.hpp"
#include "pvrconnection.hpp"
#include "fsm.hpp"
#include "tmanager.hpp"
#include "client.hpp"
//#include "CatalogEngine.hpp"
#include "ndsos.hpp"
//#include "CatalogDbTable.hpp"

extern "C" STATUS CORE_SelectAVService(XCONNECTION	xconnection, XLOCATOR      *src_cfg);
extern "C" STATUS APISetVideoStopMode(VIDEO_STOP_MODES stop_mode, XCONNECTION xconn);


COMPONENT_TYPE(TRACE_PVR)

//******************************************************************************
//  Definitions
//******************************************************************************
typedef struct
{
  XCONNECTION             connection;
  XCONN_CONNECT_RESULT    reason;
} PSC_PL_NOTIFY_CONNECTED;

typedef struct
{
  XCONNECTION             connection;
  XCONN_RUN_RESULT        reason;
} PSC_PL_NOTIFY_RUNNING;

typedef struct
{
  XCONNECTION             connection;
  XCONN_STOP_RESULT       reason;
} PSC_PL_NOTIFY_STOPPED;

typedef struct
{
  XCONNECTION             connection;
  XCONN_DISCONNECT_RESULT reason;
} PSC_PL_NOTIFY_DISCONNECTED;

typedef struct
{
    bool allowRun;
    XLOCATOR *pSrc;
    XLOCATOR *pDest;
    tPvrConnection *conEntry;
    XCONNECTION *xconn;
} PSC_PL_CONFIG_LIVE;

typedef struct
{
    tPvrEngine* pvrObj;
    XCONNECTION xconn;
} PSC_PL_STOP_ALL_LIVE;

static XCONNECTION f_CurrentXconnection = XCONNECTION_INVALID;

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: Instance
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tPvrEngine* tPvrEngine::Instance()
{
  static tPvrEngine imp;
  return &imp;
}//Instance


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetNextEntry
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tPvrConnection* tPvrEngine::GetNextEntry()
{
  unsigned short i;
  for( i = 0; i < MAX_XCONNECTIONS; i++ )
  {
    if( !cons_[i].inUse_ )
    {
      return &cons_[i];
    }
  }

  PSC_TRACE_ERROR(("tPvrEngine::GetNextEntry: failed to allocate entry"))
  return (tPvrConnection *)NULL;
}//GetNextEntry

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetEntryByXCon
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tPvrConnection*	tPvrEngine::GetEntryByXCon(_in_ XCONNECTION xcon)
{
  for (unsigned short i=0; i < MAX_XCONNECTIONS; i++)
  {
    if( cons_[i].inUse_  && cons_[i].xcon_ == xcon)
    {
      return &cons_[i];
    }
  }

  PSC_TRACE_WARNING(("tPvrEngine::GetEntryByXCon: xcon not found"));
  return (tPvrConnection *)NULL;
}//GetEntryByXCon

#ifdef XTV_2_5_SUPPORTED
//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetCurrentStream
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetCurrentStream (_in_  XCONNECTION    connection,
                                      _out_ XPVR_STREAM_STATUS *pStream )
{
  PSC_TRACE_INFO(("tPvrEngine::GetCurrentStream xcon %d", connection))

  if (!enabled_)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetCurrentStream: PVR is disabled"), XSTATUS_PVR_NOT_ENABLED)

  if( !pStream )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetCurrentStream: NULL output param"), XSTATUS_PARAM_ERROR);

  XSTATUS stat = XSTATUS_OK;
  tPvrConnection* conEntry = GetEntryByXCon(connection);
  if (!conEntry)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetCurrentStream: GetEntryByXCon failed"), XSTATUS_ERROR)

  tXconStatus conState;
  stat = conEntry->GetXConStatus(&conState);
  PSC_TRACE_IF_ERROR_RETURN(("tPvrEngine::GetCurrentStream: GetXConStatus failed"), stat)

  // set whether the connection is active or not according to panel status of the connection
  switch (conState)
  {
	  case XCON_STATUS_ACTIVE :
    case XCON_STATUS_STOPPING :
      *pStream = E_XPVR_STREAM_STATUS_LIVE_ACTIVE;
      break;
    default:
      *pStream = E_XPVR_STREAM_STATUS_LIVE_CONFIG_ONLY;
      break;
  }

  return XSTATUS_OK;
}//GetCurrentStream
#endif

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetConnId
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetConnId(_in_  XCONNECTION connection, _out_ XCONNID     *pConnId )
{
  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

  if( !pConnId )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetConnId: Output param is NULL"), XSTATUS_PARAM_ERROR)

  tPvrConnection* conEntry = GetEntryByXCon(connection);
  if (!conEntry)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetConnId: GetEntryByXCon failed"), XSTATUS_ERROR)

#ifdef XCONN_ID_CHANGES
	XMW_CONN_GetConnID(connection,  pConnId);
#else
  *pConnId = XCONNID_T1_LIVE;
#endif /* XCONN_ID_CHANGES */

  return XSTATUS_OK;
}//GetConnId


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetXconnConnId
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetXconnConnId(_in_ XCONNID conId,
                                   _out_ XCONNECTION *pActiveXconn,
                                   _out_ XCONNECTION *pPendingXconn)
{
  //PSC_TRACE_INFO(("tPvrEngine::GetXconnConnId xconid %d", conId))

  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

  if(conId != XCONNID_T1_LIVE)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetXconnConnId: Invalid IN param conId %d", conId), XSTATUS_PARAM_ERROR)

  if( !pActiveXconn || !pPendingXconn)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetXconnConnId: NULL OUT param"), XSTATUS_PARAM_ERROR)

  *pActiveXconn = XCONNECTION_INVALID;
  *pPendingXconn = XCONNECTION_INVALID;

  int i;

  // Loop through the xconnection and find the ones that have the same con_id
  for( i=0; i < MAX_XCONNECTIONS; i++ )
  {
    if (cons_[i].inUse_)
    {
      if (cons_[i].hasBeenConnected_)
      {
        *pActiveXconn = cons_[i].xcon_;
      }
      else
      {
        if (cons_[i].state_ == PVR_STATE_PENDING)
        {
          *pPendingXconn = cons_[i].xcon_;
        }
      }
    }
  }

  return XSTATUS_OK;
}//GetXconnConnId

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetXconnectionInfo
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetXconnectionInfo(_in_ XCONNECTION connection
                                      ,_out_ XPVR_XCON_INFO *pXconInfo)
{
  PSC_TRACE_INFO(("tPvrEngine::GetXconnectionInfo xcon %d", connection))

  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }


  if( !pXconInfo )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetXconnectionInfo: NULL OUT param"), XSTATUS_PARAM_ERROR)

  tPvrConnection* conEntry = GetEntryByXCon(connection);
  if (!conEntry)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetXconnectionInfo: GetEntryByXCon returned NULL"), XSTATUS_ERROR)
#ifdef XCONN_ID_CHANGES
	XMW_CONN_GetConnID(connection,  &(pXconInfo->conn_id));
#else
  pXconInfo->conn_id = XCONNID_T1_LIVE;
#endif /* XCONN_ID_CHANGES */

  pXconInfo->file_cut_position = 0; // not relevant but set just to make sure not problems
  pXconInfo->file_duration = 0;
  pXconInfo->prog_id = XPROGRAM_ID_ILLEGAL; // TBD - at the moment we don't have integration with catalog
  if ((f_CurrentXconnection == connection) && (f_CurrentXconnection != XCONNECTION_INVALID))
  {
	  pXconInfo->xcon_type = XPVR_XCON_TYPE_LIVE;
	  pXconInfo->stream_status = XPVR_XCON_STATUS_ACTIVE;
  }
  else
  {
	  pXconInfo->xcon_type = XPVR_XCON_TYPE_UNDEFINED;
	  pXconInfo->stream_status = XPVR_XCON_STATUS_STOPPED;
  }
  QueryMWInfo(connection, &pXconInfo->mw_xconn_info);

  pXconInfo->stream_status = XPVR_XCON_STATUS_ACTIVE;
  pXconInfo->xcon_type = XPVR_XCON_TYPE_LIVE;

  return XSTATUS_OK;
}//GetXconnectionInfo

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetXconnectionInfoEx
// Purpose: there is a difference in behaviour between the interface GetXconnectionInfo
//	and this interface. GetXconnectionInfo is used in AppEngine to validate the Xconn. 
//	Whereas GetXconnectionInfoEx will also give valid value for the destroyed xconn.
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetXconnectionInfoEx(
				_in_ XCONNECTION 			connection,
				_in_ XPVR_XCON_INFO_TYPE	info_type,
				_out_ void 					*pXconInfo)
{
  PSC_TRACE_INFO(("tPvrEngine::GetXconnectionInfoEx xcon %d", connection))

  if( !pXconInfo )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetXconnectionInfoEx: NULL OUT param"), XSTATUS_PARAM_ERROR)

	switch (info_type)
	{
		case XPVR_XCON_INFO_TYPE_CONEXT_ID:
		{
			*((USHORT*)pXconInfo) = 0;
		}
		break;
		default:
			PSC_TRACE_INFO(("tPvrEngine::GetXconnectionInfoEx Invalid Info Type"))
			break;
	}
  return XSTATUS_OK;
}//GetXconnectionInfoEx

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: QueryMWInfo
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::QueryMWInfo(_in_  XCONNECTION  xcon,
                                _out_ MW_XCONN_INFO *pMWXconnInfo)
{
  PSC_TRACE_INFO(("tPvrEngine::QueryMWInfo xcon %d", xcon))
  UNUSED_ARG(xcon)

  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

  if( !pMWXconnInfo )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::QueryMWInfo: NULL output param"), XSTATUS_PARAM_ERROR)

//TBD - replace this by call to Core
  //XMW_CONN_GetMWInfo(connection, &pMWXconnInfo);
#ifdef METRO
  pMWXconnInfo->pr_handle = 0;
#elif defined DTV
  pMWXconnInfo->unused = 0;
#endif

  return XSTATUS_OK;
}//QueryMWInfo


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: StopLiveViewing
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::StopLiveViewing( _in_ XCONNECTION liveXcon )
{
  PSC_TRACE_INFO(("tPvrEngine::StopLiveViewing xcon %d", liveXcon))
  UNUSED_ARG(liveXcon)
    XSTATUS xstatus = XSTATUS_ERROR;

  // Note: XTV does not relate to the live XConnection that is passed into this function.
  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

//Fix for Dogan
  if(f_CurrentXconnection != XCONNECTION_INVALID)
  {
  	f_CurrentXconnection = XCONNECTION_INVALID;
  }
  // disregards the XCONNECTION that is passed in as per implementation
  //  of XTV.  This needs to be checked.
  xstatus = SyncPostForStopLive();
  PSC_TRACE_INFO(("StopLiveViewing::SyncPostForStopLive xstatus %d", xstatus))
  return XSTATUS_OK;
}//StopLiveViewing

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetLiveXconnection
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetLiveXconnection( _in_ XLOCATOR *pDest, _out_ XCONNECTION *pLiveXcon)
{
  PSC_TRACE_INFO(("tPvrEngine::GetLiveXconnection"))
  UNUSED_ARG(pDest)

  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

  if( !pLiveXcon )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetLiveXconnection: NULL output param"), XSTATUS_PARAM_ERROR)

  *pLiveXcon = XCONNECTION_INVALID;

  if (tTuner::Instance()->HasLiveXConnection())
  {
    *pLiveXcon = tTuner::Instance()->GetXConnection();
  }

  return XSTATUS_OK;
}//GetLiveXconnection

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetLiveTuner
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetLiveTuner( _in_ XLOCATOR * /*pDest*/, _out_ unsigned long *pTunerNum)
{
  PSC_TRACE_INFO(("tPvrEngine::GetLiveTuner"))

  if( !enabled_ )
  {
    PSC_TRACE_INFO(("tPvrEngine::GetConnId: Pvr not enabled"))
    return XSTATUS_PVR_NOT_ENABLED;
  }

  if( !pTunerNum )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetLiveTuner: NULL output param"),XSTATUS_PARAM_ERROR)

  if (tTuner::Instance()->HasLiveXConnection())
  {
    *pTunerNum = tTuner::Instance()->GetTunerNumber();
    return XSTATUS_OK;
  }

  PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetLiveTuner: there is not live Xconnection"), XSTATUS_ERROR)
}//GetLiveTuner

//----------------------------------------------------------------------------
//  Other external functions
//----------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: Init
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::Init(void)
{
  enabled_ = true;
  enabledType_ = XPVR_ENABLED_TYPE_ALL;
  enable_pending_ = false;

  tTuner::Instance()->Init(1);

  tNdsOS::Instance()->CreateSemaphore(&pvrLock_, 1);

  return XSTATUS_OK;
}//Init


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: Term
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::Term(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

  xstatus = SyncPostForStopLive();
  PSC_TRACE_INFO(("Term::SyncPostForStopLive xstatus %d", xstatus))

  return XSTATUS_OK;
}//Term


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: SetEnabled
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::SetEnabled(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *pEnabledInfo)
{
  PSC_TRACE_INFO(("tPvrEngine::SetEnabled"))
    XSTATUS xstatus = XSTATUS_ERROR;

  if( !pEnabledInfo || pEnabledInfo->enabled_type <= XPVR_ENABLED_TYPE_UNDEF || pEnabledInfo->enabled_type >= XPVR_ENABLED_TYPE_LAST )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::SetEnabled: Wrong IN params"), XSTATUS_PARAM_ERROR)

  enabled_ = (enabled == XTRUE);
  enabledType_ = pEnabledInfo->enabled_type;

  if( !enabled_ )
  {
    if(f_CurrentXconnection != XCONNECTION_INVALID)
    {
        f_CurrentXconnection = XCONNECTION_INVALID;
    }

    short i;

    // get live xcons
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
      if (cons_[i].inUse_)
      {
        break;
      }
    }

    if (i < MAX_XCONNECTIONS)
    {
		/* ULive00697111- Scan will not start without signal feed or
		Box hangs when user tries locks to signal with satellite feed disconnected */
		enable_pending_ = true;
        xstatus = SyncPostForStopLive();
        PSC_TRACE_INFO(("SetEnabled::SyncPostForStopLive xstatus %d", xstatus))
       
    }
    else
      tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_DISABLE_PVR, NULL, 0);
  }
  else
  {
    // we can send the PVR_Notification at this stage
     tClientDBTable::Instance()->NotifyEvent(E_XPVR_NOTIFY_ENABLE, 0, XTRUE, XCLIENT_ILLEGAL_ID);
  }

  return XSTATUS_OK;
}//SetEnabled


//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: GetEnabled
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::GetEnabled(_out_ XBOOL * pEnabled, _out_ XPVR_ENABLED_INFO *pEnabledInfo)
{
  PSC_TRACE_INFO(("tPvrEngine::GetEnabled"))

  if( !pEnabled || !pEnabledInfo)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::GetEnabled: wrong IN parameters"), XSTATUS_PARAM_ERROR)

  if( enabled_ )
    *pEnabled = XTRUE;
  else
    *pEnabled = XFALSE;

  pEnabledInfo->enabled_type = enabledType_;

  return XSTATUS_OK;
}//GetEnabled

XSTATUS tPvrEngine::SetOverridenVideoMode(XSTOP_MODE stop_mode)
{
	XSTATUS xstatus = XSTATUS_ERROR;

	tPvrConnection *currPvrConnection = GetEntryByXCon(f_CurrentXconnection);
	if (currPvrConnection)
	{
		xstatus = currPvrConnection->SetOverridenVideoMode(stop_mode);
	}
	return xstatus;
}
//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: IsEnablePending
// Purpose: Disabling all XConnections is pending to be completed
// Arguments:
//---------------------------------------------------------------------------
bool tPvrEngine::IsEnablePending()
{
  return enable_pending_;
}

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: ResetEnablePending
// Purpose: Reset pending flag once All XConnections (Live) are destroyed
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::ResetEnablePending()
{
  enable_pending_ = false;
  return XSTATUS_OK;
}

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: ConfigLiveViewing
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::ConfigLiveViewing(_in_ XLOCATOR *pSrc,
                                _in_ XLOCATOR *pDest,
                                _in_ unsigned long action,
                                _in_ unsigned long strategy,
                                _in_ XPRIORITY priority,
                                _out_ XCONNECTION *pLiveXconn,
                                _out_ XPROGRAM_ID *pConflictProgId )
{
  PSC_TRACE_INFO(("tPvrEngine::ConfigLiveViewing action %d priority %d", action, priority))

  UNUSED_ARG(strategy)
  XSTATUS status = XSTATUS_OK;
#ifndef  PSCLITE_CONFIG_CREATE_XCONN_ON_CHANNEL_CHANGE
  XSTOP_MODE videoMode = XSTOP_MODE_DEFAULT;
  VIDEO_STOP_MODES videoStopMode = FZ_DEFAULT;
#endif
  if( !enabled_ )
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::ConfigLiveViewing: Pvr is not enabled"), XSTATUS_PVR_NOT_ENABLED)

  if(!pConflictProgId || !pLiveXconn)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::ConfigLiveViewing: Invalid Params"), XSTATUS_PARAM_ERROR)

  // initialize the return values
  *pConflictProgId  = XPROGRAM_ID_ILLEGAL;
  *pLiveXconn = XCONNECTION_INVALID;

  //return STATUS_OK for QUERY_ONLY request if no auto-tune is running, otherwise return XSTATUS_TUNER_CONFLICT
#ifdef XTV_2_5_SUPPORTED
  if( (action & F_XPVR_LIVE_TUNER_QUERY_ONLY) != 0)
  {
#if 0
  	//check if current event is auto-tune
	  status = tCatalogEngine::Instance()->IsAutotuneRunning(pConflictProgId);
	  PSC_TRACE_IF_ERROR_RETURN(("tPvrEngine::ConfigLiveViewing: IsAutotuneRunning failed"), status)
    PSC_TRACE_INFO(("ConfigLiveViewing:  IsAutotuneRunning returned prog_id=%d",*pConflictProgId))

    status  = (*pConflictProgId != XPROGRAM_ID_ILLEGAL) ? XSTATUS_TUNER_CONFLICT : XSTATUS_OK;
    if (status != XSTATUS_OK)
      PSC_TRACE_INFO(("ConfigLiveViewing returns tuner conflict status"))
#endif
    return status;
  }
#endif

  bool allowRunAfterConfig = false;				// allow run after config

  // if this is not query only request we clean the tuner lock
  if (tTuner::Instance()->HasLiveXConnection())
    tTuner::Instance()->SetIsLocked(false);


  // Check if we are at the same channel and need retune
  bool isNoRetune = (action & F_XPVR_LIVE_TUNER_NO_RETUNE) != 0;
  if((action & F_XPVR_LIVE_TUNER_ALLOCATE) != 0)
  {
    status = tTuner::Instance()->CheckAllocate(*pSrc, F_XPVR_LIVE_STRATEGY_NONE, false, isNoRetune, priority);
    PSC_TRACE_IF_ERROR_RETURN(("tPvrEngine::ConfigLiveViewing: CheckAllocate failed"), status)
  }

  // it could be that we don't actually need to return as the tuner is already
  // tuned to the same service
  if( !tTuner::Instance()->GetNeedsRetune() && isNoRetune)
  {
    // we just return here as don't need to stop the current live connections
    // TBD - do we need to send notifications?
    *pLiveXconn = tTuner::Instance()->GetXConnection();
    PSC_TRACE_INFO(("ConfigLiveViewing returns XSTATUS_OK_NO_RETUNE status"))
    return XSTATUS_OK_NO_RETUNE;
  }

  if((action & F_XPVR_LIVE_TUNER_CONFIGURE) != 0 && (action & F_XPVR_LIVE_TUNER_RUN) != 0)
  {
      //This Fix is done for SBB project Dual Tuner support and for IP Projects for NIT/BAT updates during VOD playback.
      //If this macro is not defined ,Configuring xconnection will be done for each tune request.
      //If not single instance is created once,that will be used for further tune request.
      //ULive00789867 - CLONE of 687943:[Porting to Main] NDS-Bouquet update not happening during VOD playback
#ifndef  PSCLITE_CONFIG_CREATE_XCONN_ON_CHANNEL_CHANGE
      if ((f_CurrentXconnection != XCONNECTION_INVALID) && (tTuner::Instance()->IsFrontendTypeChanged(pSrc) == XFALSE))
      {
	  	//The old connection is used for further tune request
	  	PSC_TRACE_INFO(("tPvrEngine::ConfigLiveViewing:ConfigLiveConnection OldLiveXconn=%d",*pLiveXconn));
	  	*pLiveXconn = f_CurrentXconnection;

		tPvrConnection *currPvrConnection = GetEntryByXCon(f_CurrentXconnection);
		if(currPvrConnection)
		{
			status = currPvrConnection->GetOverridenVideoMode(&videoMode);
			if(status == OK)
			{
				switch(videoMode)
				{
				    case XSTOP_MODE_FREEZE:
						videoStopMode = FZ_FRAME ;
						break;

				    case XSTOP_MODE_BLACK:
						videoStopMode = FZ_BLACK;
						break;

					case XSTOP_MODE_DEFAULT:
					default:
						videoStopMode = FZ_DEFAULT;
						break;
				}
				APISetVideoStopMode(videoStopMode, f_CurrentXconnection);
				currPvrConnection->ResetOverridenVideoMode();
			}
		}
        status = CORE_SelectAVService(f_CurrentXconnection, pSrc);

		if(status == OK)
		{
			tPvrConnection *currPvrConnection = GetEntryByXCon(f_CurrentXconnection);
			/*
				This is to simulate the behaviour of PVR box as we are calling CORE_SelectAVService(),core does not send notifications like
				E_XPVR_NOTIFY_CREATED_LIVE, E_XPVR_NOTIFY_START_LIVE,E_XPVR_NOTIFY_STOP_LIVE,E_XPVR_NOTIFY_DESTROYED_LIVE to Engine
				on each channel change.As CORE_SelectAVService is a synchronous call its safe to do.
				*/
			if(currPvrConnection)
			{
				currPvrConnection->NotifyConnectionState(PVR_MSG_XCON_STOPPED);
				currPvrConnection->NotifyConnectionState(PVR_MSG_XCON_RELEASED);
				currPvrConnection->NotifyConnectionState(PVR_MSG_XCON_CONFIGURED);
				currPvrConnection->NotifyConnectionState(PVR_MSG_XCON_ACTIVE);
			}
		}
		 PSC_TRACE_IF_ERROR_RETURN(("tPvrEngine::ConfigLiveViewing: CORE_SelectAVService failed"), status)
      }
      else
#endif
      {
         // Stop all live connections only if we are going to run the new one
         // TBD - we have to save the old connection so we can retune
         XSTATUS status = SyncPostForStopLive();
         
         PSC_TRACE_IF_ERROR_RETURN(("tPvrEngine::ConfigLiveViewing: SyncPostForStopLive failed"), status)
         allowRunAfterConfig = true;
         //ask for live connection
         *pLiveXconn = ConfigLiveConnection(allowRunAfterConfig, pSrc,   pDest);
		 PSC_TRACE_INFO(("tPvrEngine::ConfigLiveViewing:ConfigLiveConnection NewLiveXconn=%d",*pLiveXconn));
         if( *pLiveXconn != XCONNECTION_INVALID)
         {
             f_CurrentXconnection =  *pLiveXconn;
             tTuner::Instance()->SetXConnection(*pLiveXconn);
             /* ULive01254866 - Starting the TSTV with Speed Zero, Core won't start the stream.
              * No further notification from core to set locator, So XLocater is set after xconn configured
              */
             tTuner::Instance()->SetXLocator(*pSrc);
         }
      }
  }

  if(*pLiveXconn == XCONNECTION_INVALID)
    PSC_TRACE_RETURN_ERROR(("tPvrEngine::ConfigLiveViewing: Live Connection is invalidCheckAllocate failed"), XSTATUS_ERROR)

  return status;
}//ConfigLiveViewing

XSTATUS tPvrEngine :: SyncPostForStopLive(_in_ XCONNECTION xconn)
{
    PSC_PL_STOP_ALL_LIVE pl = {0};
    XSTATUS stat = XSTATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    pl.pvrObj = this;
    pl.xconn = xconn;

    stat = tNdsOS::Instance()->SendMessageSync(PSC_TASK_NAME, PSC_EV_STOP_ALL_LIVE_CONN, 
                                        (void*)&pl, 
                                        sizeof(PSC_PL_STOP_ALL_LIVE),
                                        &xstatus,
                                        sizeof(xstatus));    
    return xstatus;
}

XSTATUS tPvrEngine :: ReleaseAllLiveXconn(_in_ XCONNECTION xconn)
{ 
    return StopAllLiveConnections(xconn);
}

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: ConfigLiveConnection
// Purpose: Configure a live xconnection
// Arguments:
//---------------------------------------------------------------------------
XCONNECTION tPvrEngine::ConfigLiveConnection(_in_ bool allowRun
                                            ,_in_ XLOCATOR *pSrc
                                            ,_in_ XLOCATOR *pDest)
{
  PSC_TRACE_INFO(("tPvrEngine::ConfigLiveConnection"))

  XSTATUS stat = XSTATUS_OK;

  // get the next free pvr connection
  tPvrConnection* conEntry = GetNextEntry();
  PSC_PL_CONFIG_LIVE pl_create_config_live = {0};
  XSTATUS   xstatus = XSTATUS_ERROR;
  XCONNECTION xconn;

  if( conEntry )
  {
    pl_create_config_live.conEntry = conEntry;
    pl_create_config_live.allowRun = allowRun;
    pl_create_config_live.pSrc = pSrc;
    pl_create_config_live.pDest = pDest;
    pl_create_config_live.xconn = &xconn;

    stat = tNdsOS::Instance()->SendMessageSync(PSC_TASK_NAME, PSC_EV_CONFIG_LIVE_CONN, 
                                        (void*)&pl_create_config_live, 
                                        sizeof(PSC_PL_CONFIG_LIVE),
                                        &xstatus,
                                        sizeof(xstatus));
  }
  return xconn;
}//ConfigLiveConnection

//---------------------------------------------------------------------------
// Class: tPvrEngine
// Method: StopAllLiveConnections
// Purpose: stops all live connections apart from xcon
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tPvrEngine::StopAllLiveConnections(XCONNECTION xcon)
{
  PSC_TRACE_INFO(("tPvrEngine::StopAllLiveConnections"))

  short i;

  // get live xcons
  for (i = 0; i < MAX_XCONNECTIONS; i++)
  {
    if( (cons_[i].inUse_) )
    {
      if((xcon == XCONNECTION_INVALID) || (cons_[i].xcon_ == xcon))
      {
        Fsm(&cons_[i], PVR_EVENT_USER_STOP, 0);
        cons_[i].SetAllowRelease(true);
      }
    }
  }

  return XSTATUS_OK;
}//StopAllLiveConnections


//------------X48 PVR callbacks------------------------------------------
XSTATUS X48_CONN_Notify_Running(XCONNECTION        connection,
                                XCONN_RUN_RESULT   reason)
{
  PSC_PL_NOTIFY_RUNNING pld_notify_running;

  pld_notify_running.connection = connection;
  pld_notify_running.reason = reason;

  return tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_NOTIFY_RUNNING, (void*)&pld_notify_running, sizeof(PSC_PL_NOTIFY_RUNNING));
}


XSTATUS X48_CONN_Notify_Stopped(XCONNECTION       connection,
                                XCONN_STOP_RESULT reason)
{
  PSC_PL_NOTIFY_STOPPED pld_notify_stopped;

  pld_notify_stopped.connection = connection;
  pld_notify_stopped.reason = reason;

  return tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_NOTIFY_STOPPED, (void*)&pld_notify_stopped, sizeof(PSC_PL_NOTIFY_STOPPED));
}


XSTATUS X48_CONN_Notify_Connected(XCONNECTION          connection,
                                  XCONN_CONNECT_RESULT reason)
{
  PSC_PL_NOTIFY_CONNECTED pld_notify_connected;

  pld_notify_connected.connection = connection;
  pld_notify_connected.reason = reason;

  return tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_NOTIFY_CONNECTED, (void*)&pld_notify_connected, sizeof(PSC_PL_NOTIFY_CONNECTED));
}


XSTATUS X48_CONN_Notify_Disconnected(XCONNECTION connection,
                                     XCONN_DISCONNECT_RESULT reason)
{
  PSC_PL_NOTIFY_DISCONNECTED pld_notify_disconnected;

  pld_notify_disconnected.connection = connection;
  pld_notify_disconnected.reason = reason;

  return tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_NOTIFY_DISCONNECTED, (void*)&pld_notify_disconnected, sizeof(PSC_PL_NOTIFY_DISCONNECTED));
}


XSTATUS X48_XCONN_EVENT_Notify_Info(_in_ XCONNECTION conn, _in_ const	XCONN_EVENT_INFO* connInfo)
{
  PSC_TRACE_INFO(("X48_XCONN_EVENT_Notify_Info: sending message to the queue"))

  //check if this XCONNECTION equal to current
  if (conn != tTuner::Instance()->GetXConnection())
  {
    PSC_TRACE_WARNING(("X48_XCONN_EVENT_Notify_Info: this is not current event notification - ignore"))
    return XSTATUS_INVALID_PARAMS;
  }

  return tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_NOTIFY_INFO, (void*)connInfo, sizeof(XCONN_EVENT_INFO));
}

//--------------------- internal callbacks -------------------------------
XSTATUS Action048NotifyConnected(void * payload)
{
  PSC_PL_NOTIFY_CONNECTED *pld = (PSC_PL_NOTIFY_CONNECTED*)payload;

  PSC_TRACE_INFO(("Action048NotifyConnected to %d", pld->connection))

  tPvrConnection* conEntry = tPvrEngine::Instance()->GetEntryByXCon(pld->connection);
  if( conEntry )
  {
    PSC_TRACE_INFO(("Action048NotifyConnected got entry %d.  Connection: %d", conEntry, pld->connection))

    switch( pld->reason )
    {
    case XCONN_CONNECT_RESULT_OKAY:					  // No error
      // now we can update the tuner once we have a valid xconnection.
      if (tTuner::Instance()->GetXConnection() == pld->connection)
      {
        tTuner::Instance()->SetXLocator(conEntry->xloc_);
        tTuner::Instance()->SetIsSnatchAllowed(true);
      }

      Fsm(conEntry, PVR_EVENT_CONNECTED_OK, (tPvrEventData*)payload);

      break;

    case XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE: /* One or more devices was not available. */
    case XCONN_CONNECT_RESULT_ERROR_UNKNOWN:         /* An unknown error was encountered when attempted to configure an xconnection.*/
    case XCONN_CONNECT_RESULT_ERROR_CA:              /* CA error occurred - specific message sent up through CA interface? */

      //PVR_NotifyResult(con_entry, PVR_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
      //cons_[conEntry].NotifyResult
      Fsm(conEntry, PVR_EVENT_CONNECTED_FATAL, (tPvrEventData*)payload);
      break;

    case XCONN_CONNECT_RESULT_WARN_PENDING:          /* The required resources are currently unavailable, but the MW will keep trying to configure this xconnection.*/
      Fsm(conEntry, PVR_EVENT_CONNECTED_PENDING, (tPvrEventData*)payload);
      break;

    case XCONN_CONNECT_RESULT_WARNING:
    case XCONN_CONNECT_RESULT_WARN_TUNE_FAILED:      /* The tuning action has failed.*/
    case XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED:   /* The attempt to configure to this service failed.*/
    case XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE:/*failed to find the specified service*/
    case XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED:   /* Failed to retrieve PMT information for this program.*/
    case XCONN_CONNECT_RESULT_WARN_STREAM_FAILED:    /* Failed to retrieve one of the essential streams.*/
    case XCONN_CONNECT_RESULT_WARN_CA:               /* A CA warning was received */
    case XCONN_CONNECT_RESULT_WARN_SYSTEM_SIGNAL_LOSS: /* Signal was "stolen" by the system for other uses (e.g. PIP acquisition) */
    case XCONN_CONNECT_RESULT_WARN_SVL_FAILURE: 			/* Failed to obtain SVL handle  */
    case XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE: 	/* Failed to obtain index for the service in the SVL */
      if (tTuner::Instance()->GetXConnection() == pld->connection)
      {
        tTuner::Instance()->SetXLocator(conEntry->xloc_);
      }

      //PVR_NotifyResult(con_entry, PVR_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
      Fsm(conEntry, PVR_EVENT_CONNECTED_WARN, (tPvrEventData*)payload);
      break;

    case XCONN_CONNECT_RESULT_WARN_REALIZE_FAILURE:  		/* Failed to allocate resources for the connection */
      Fsm(conEntry, PVR_EVENT_CONNECTED_WARN, (tPvrEventData*)payload);
      break;

    default:
      PSC_TRACE_WARNING(("Action048NotifyConnected: Unexpected reason: %d", pld->reason))
      break;
    }
  }
  else
  {
    PSC_TRACE_WARNING(("Action048NotifyConnected: No entry found.  Connection: %d", pld->connection))
  }

  return XSTATUS_OK;
}



XSTATUS Action048NotifyRunning(void * payload)
{
  PSC_PL_NOTIFY_RUNNING *pld = (PSC_PL_NOTIFY_RUNNING*)payload;

  PSC_TRACE_INFO(("Action048NotifyRunning %d", pld->connection))

  tPvrConnection* conEntry = tPvrEngine::Instance()->GetEntryByXCon(pld->connection);
  if( conEntry )
  {
    PSC_TRACE_INFO(("Action048NotifyRunning got entry %d Connection: %d", conEntry, pld->connection))

    switch (pld->reason)
    {
    case XCONN_RUN_RESULT_OKAY:                   /* No error */
      Fsm(conEntry, PVR_EVENT_RUN_OK, (tPvrEventData*)payload);
      break;

    case XCONN_RUN_RESULT_ERROR_UNKNOWN:             /* An unknown error was encountered when attempted to run an xconnection.*/
    //case XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE:       /* Unable to run, no disk space to record.*/
    case XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED:      /* Failed to retrieve PMT information for this program.*/
    case XCONN_RUN_RESULT_ERROR_STREAM_FAILED:       /* Failed to retrieve one of the essential streams.*/
    case XCONN_RUN_RESULT_ERROR_CA:                  /* A CA error was received. Details sent through normat CA interface.*/
    //case XCONN_RUN_RESULT_ERROR_FILE_FAILED:		 /* The file handling failed (e.g. record cannot start), when attempted to run an xconnection.*/

      //PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
      Fsm(conEntry, PVR_EVENT_RUN_FATAL, (tPvrEventData*)payload);
      break;

    case XCONN_RUN_RESULT_WARNING:
    case XCONN_RUN_RESULT_WARN_CA:                   /* A CA warning was received. */
    case XCONN_RUN_RESULT_WARN_TUNE_FAILED:          /* Signal is not locked when attempted to run an xconnection.*/

      //PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
      Fsm(conEntry, PVR_EVENT_RUN_WARN, (tPvrEventData*)payload);
      break;
    default:
      PSC_TRACE_WARNING(("Action048NotifyRunning: Unexpected reason: %d", pld->reason))
      break;
    }
  }

  else
  {
    PSC_TRACE_WARNING(("Action048NotifyRunning: No entry found.  Connection: %d",pld->connection))
  }

  return XSTATUS_OK;
}

XSTATUS Action048NotifyStopped(void * payload)
{
  PSC_PL_NOTIFY_STOPPED *pld = (PSC_PL_NOTIFY_STOPPED*)payload;

  PSC_TRACE_INFO(("Action048NotifyStopped %d", pld->connection))

  tPvrConnection* conEntry = tPvrEngine::Instance()->GetEntryByXCon(pld->connection);
  if( conEntry )
  {
    PSC_TRACE_INFO(("Action048NotifyStopped got entry %d Connection: %d", conEntry, pld->connection));

    switch (pld->reason)
    {
    case XCONN_STOP_RESULT_OKAY:                  /* No error, streaming has stopped as requested.*/
      Fsm(conEntry, PVR_EVENT_STOP_OK, (tPvrEventData*)payload);
      break;

    case XCONN_STOP_RESULT_ERROR_UNABLE_TO_STOP:     /* The request to stop streaming has failed.*/
      Fsm(conEntry, PVR_EVENT_STOP_FATAL, (tPvrEventData*)payload);
      break;

      /* the following can occur without a stop being requested. */
    case XCONN_STOP_RESULT_ERROR_UNKNOWN:            /* Streaming on an xconnection has fatally stopped due to unknown reason. */
    //case XCONN_STOP_RESULT_ERROR_FILE_FAILED:        /* File System failing to continue working with file (e.g. file corrupted)*/
    //case XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE:      /* While recording, disk space has run out.*/
    case XCONN_STOP_RESULT_ERROR_CA:                 /* A CA error occurred */

      //PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_ERROR, cons[con_entry].last_stream_err);
      Fsm(conEntry, PVR_EVENT_STOP_UNSOLICITED_FATAL, (tPvrEventData*)payload);
      break;

    case XCONN_STOP_RESULT_WARNING:
    case XCONN_STOP_RESULT_WARN_TUNE_FAILED:         /* The tuning action has failed.*/
    case XCONN_STOP_RESULT_WARN_SERVICE_FAILED:      /* The attempt to configure to this service failed.*/
    case XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE:/*failed to find the specified service*/
    case XCONN_STOP_RESULT_WARN_PROGRAM_FAILED:      /* Failed to retrieve PMT information for this program.*/
    case XCONN_STOP_RESULT_WARN_STREAM_FAILED:       /* Failed to retrieve one of the essential streams.*/
    case XCONN_STOP_RESULT_WARN_UNKNOWN:			 /* Streaming on an xconnection has stopped due to unknown reason, Tv Core will attempt to recover.*/
    case XCONN_STOP_RESULT_WARN_CA:                   /* A CA warning was received. */
    case XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS:

      //PANEL_NotifyResult(con_entry, PANEL_MSG_XCON_WARNING, cons[con_entry].last_stream_err);
      Fsm(conEntry, PVR_EVENT_STOP_UNSOLICITED_WARN, (tPvrEventData*)payload);
      break;
    default:
      PSC_TRACE_WARNING(("Action048NotifyStopped: Unexpected reason: %d", pld->reason))
      break;

    }
  }
  else
  {
    PSC_TRACE_WARNING(("Action048NotifyStopped: No entry found. Connection: %d", conEntry, pld->connection))
  }

  return XSTATUS_OK;
}


XSTATUS Action048NotifyDisconnected(void * payload)
{
  UNUSED_ARG(payload)

  PSC_PL_NOTIFY_DISCONNECTED *pld = (PSC_PL_NOTIFY_DISCONNECTED*)payload;

  PSC_TRACE_INFO(("Action048NotifyDisconnected %d", pld->connection))

  tPvrConnection* conEntry = tPvrEngine::Instance()->GetEntryByXCon(pld->connection);
  if( conEntry )
  {
    PSC_TRACE_WARNING(("Action048NotifyDisonnected got entry %d Connection: %d", conEntry, pld->connection))

    switch (pld->reason)
    {

    case XCONN_DISCONNECT_RESULT_OKAY:				/* The request to free the xconnection resources has complete successfully.*/
      Fsm(conEntry, PVR_EVENT_DISCONNECTED_OK, (tPvrEventData*)payload);
      if (tPvrEngine::Instance()->IsEnablePending())
      {
        tNdsOS::Instance()->SendMessageEx(PSC_TASK_NAME, PSC_EV_DISABLE_PVR, NULL, 0);
        tPvrEngine::Instance()->ResetEnablePending();
      }
      break;

    case XCONN_DISCONNECT_RESULT_WARN_UNKNOWN:		/* The request to free the xconnection resources has failed.*/
      Fsm(conEntry, PVR_EVENT_DISCONNECTED_WARN, (tPvrEventData*)payload);
      break;

    case XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN:		/* The request to free the xconnection resources has fatally failed.*/
      Fsm(conEntry, PVR_EVENT_DISCONNECTED_FATAL, (tPvrEventData*)payload);
      break;
    default:
      PSC_TRACE_WARNING(("Action048NotifyDisconnected: Unexpected reason: %d", pld->reason))
      break;

    }
  }
  else
  {
    PSC_TRACE_WARNING(("Action048NotifyDisconnected: No entry found.  Connection: %d", pld->connection))
  }

  return XSTATUS_OK;
}

XSTATUS Action048DisablePvr(void * /*payload*/)
{
  tClientDBTable::Instance()->NotifyEvent(E_XPVR_NOTIFY_ENABLE, 0, XFALSE, XCLIENT_ILLEGAL_ID);
  return XSTATUS_OK;
}

XSTATUS Action048NotifyInfo(void* payload)
{
  XSTATUS result = XSTATUS_OK;
  #if 0
  XPROGRAM_ID currentProgId = XPROGRAM_ID_ILLEGAL;

  XCONN_EVENT_INFO event_info = *((XCONN_EVENT_INFO*)payload);

  // check if current event is auto-tune
	//result = tCatalogEngine::Instance()->IsAutotuneRunning(&currentProgId);
  PSC_TRACE_IF_ERROR_RETURN(("X48_XCONN_EVENT_Notify_Info IsAutotuneRunning failed"), result);

  if (currentProgId == XPROGRAM_ID_ILLEGAL)
  {
    PSC_TRACE_INFO(("X48_XCONN_EVENT_Notify_Info: notification for non booked event - ignore."))
    return XSTATUS_OK;
  }

  unsigned short recordId = (unsigned short)(currentProgId & 0x00FF);
  tRecord* record = tCatalogDBTable::Instance()->GetRecord(recordId);
  if (!record){PSC_TRACE_RETURN_ERROR(("Action048NotifyInfo: record not found, recId %d" , recordId), XSTATUS_ERROR);}

  unsigned long start_time;
  result = record->GetPropLong(E_XCATALOG_PROP_START_TIME, &start_time);
  PSC_TRACE_IF_ERROR_RETURN(("X48_XCONN_EVENT_Notify_Info GetPropLong E_XCATALOG_PROP_START_TIME failed"), result);

  if(start_time != event_info.start_time.time)
  {
    PSC_TRACE_WARNING(("X48_XCONN_EVENT_Notify_Info: start time of notified event is not equal to booked event."))
    return XSTATUS_OK;
  }

  tCatalogEngine::Instance()->PvrNotifyInfo(recordId, &event_info);
#endif
  return XSTATUS_OK;
}

XSTATUS ActionConfigureLiveConnection(void* payload)
{
    XSTATUS stat = XSTATUS_OK;
    PSC_PL_CONFIG_LIVE *config_live = (PSC_PL_CONFIG_LIVE*)payload;
    tPvrConnection* conEntry = config_live->conEntry;

    stat = conEntry->ConfigureXConnection(PVR_XCON_TYPE_LIVE, config_live->pSrc, config_live->pDest);
    if( stat == XSTATUS_OK || stat == XSTATUS_ASYNCHRONOUS )
    {
      Fsm(conEntry,PVR_EVENT_USER_CONFIGURE, 0);

      // If the configure succeeded immediatly, we need to
      //   inform the state machine of this, simulating a configure
      //   success
      if( stat == XSTATUS_OK )
      {
        Fsm(conEntry, PVR_EVENT_CONNECTED_OK, 0);
      }
    }
    else
    {
      // configure failed -> no xconnection has been created,
      // free the xcon entry
      conEntry->Free();
      conEntry = (tPvrConnection *)NULL;
      PSC_TRACE_WARNING(("tPvrEngine::ActionConfigureLiveConnection: ConfigureConnection failed with stat %d", stat))
    }


    if( conEntry && config_live->allowRun) // this means we managed to configure the XConnection
    {
        Fsm(conEntry, PVR_EVENT_USER_ALLOW_RUN, 0);
        *(config_live->xconn) =  conEntry->xcon_;
    }
    else
    {
        *(config_live->xconn) = XCONNECTION_INVALID;
    }
 
    return XSTATUS_OK;
}

XSTATUS ActionStopAllLiveConnections(void* payload)
{
    PSC_PL_STOP_ALL_LIVE* pl = (PSC_PL_STOP_ALL_LIVE*)payload;   

    return pl->pvrObj->ReleaseAllLiveXconn(pl->xconn);
}

#ifdef FEATURE_KAROKE_ZERO_TOLERANCE_FIX
/* Stubbing the new XTV interface for Karaoke Sync Issue */
XSTATUS X48_SetXconnExtendedInfo (XCONNECTION xconnection, XCONN_EXT_INFO_TYPE xcon_type, XCONN_EXT_INFO *xconn_ext_info)
{
    return XSTATUS_OK;
}
#endif /* FEATURE_KAROKE_ZERO_TOLERANCE_FIX */

