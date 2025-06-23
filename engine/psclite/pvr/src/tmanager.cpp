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
#include <string.h>

extern "C"
{

#include "xt_t048.h"
/*#include "xtv1_037_old.h"*/
#include "tdate.h"
#include "debuglog.h"
#include "dbgtracecwrapper.h"
}

#include "tmanager.hpp"
#include "pvrconnection.hpp"
#include "pvr.hpp"


COMPONENT_TYPE(TRACE_PVR)
//---------------------------------------------------------------------------
// Class: tTuner
// Method: tTuner
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tTuner::tTuner()
: signalStatus_(SIGNAL_STATUS_UNDEFINED)
,xcon_(XCONNECTION_INVALID)
,needsRetune_(true)
{
  memset (&xloc_, 0, sizeof(XLOCATOR));
}

//---------------------------------------------------------------------------
// Class: tTuner
// Method: Instance
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
tTuner* tTuner::Instance()
{
  static tTuner instance;

  return &instance;
}//Instance

//---------------------------------------------------------------------------
// Class: tTuner
// Method: SetSignalStatus
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
void tTuner::SetSignalStatus(tSignalStatus status)
{
  signalStatus_ = status;
  TDATE_GetCurrent(&lastSignalChange_);

  if( status == SIGNAL_STATUS_UNDEFINED || SIGNAL_STATUS_LOST )
  {
    // we need to indicate that the tuner needs to be retuned.
    needsRetune_ = true;
  }

  // TBD - check what notifications need to be sent.
  // E_XPVR_NOTIFY_TUNING_STATE_CHANGED
}//SetSignalStatus

//---------------------------------------------------------------------------
// Class: tTuner
// Method: IsSameService
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tTuner::IsSameService(XLOCATOR xloc, bool *isSame)
{
  XSTATUS stat = XSTATUS_OK;
  XLOCATOR_EVENT temploc1, temploc2;
  MW_EVENT_REF mwEventRef1,mwEventRef2;
  XBOOL isValidEvent = XFALSE;

  if( !isSame )
    PSC_TRACE_RETURN_ERROR(("tTuner::IsSameService invalid param"), XSTATUS_PARAM_ERROR)

  *isSame = false;

  stat = XMW_LOCATOR_ReadEvent(&xloc_, &isValidEvent, &mwEventRef1);
  PSC_TRACE_IF_ERROR_RETURN(("tTuner::IsSameService XMW_LOCATOR_ReadEvent failed"), stat);

  stat = XMW_LOCATOR_EVENT_Make(isValidEvent, mwEventRef1, &temploc1);
  PSC_TRACE_IF_ERROR_RETURN(("tTuner::IsSameService XMW_LOCATOR_EVENT_Make failed"), stat);

  stat = XMW_LOCATOR_ReadEvent(&xloc, &isValidEvent, &mwEventRef2);
  PSC_TRACE_IF_ERROR_RETURN(("tTuner::IsSameService XMW_LOCATOR_ReadEvent failed"), stat);

  stat = XMW_LOCATOR_EVENT_Make(isValidEvent, mwEventRef2, &temploc2);
  PSC_TRACE_IF_ERROR_RETURN(("tTuner::IsSameService XMW_LOCATOR_EVENT_Make failed"), stat);

  XBOOL isSame_tmp = XFALSE;
  stat = XMW_LOCATOR_IsSameService(&temploc1, &temploc2, &isSame_tmp);
  PSC_TRACE_IF_ERROR_RETURN(("tTuner::IsSameService XMW_LOCATOR_IsSameService failed"), stat);

  *isSame = (isSame_tmp == XTRUE)? true : false;
  return XSTATUS_OK;
}//IsSameService


//---------------------------------------------------------------------------
// Class: tTuner
// Method: Release
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tTuner::Release()
{
  xcon_ = XCONNECTION_INVALID;
  signalStatus_ = SIGNAL_STATUS_UNDEFINED;
  needsRetune_ = true;

  return XSTATUS_OK;
}//Release

//---------------------------------------------------------------------------
// Class: tTuner
// Method: HasLiveXConnection
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
bool tTuner::HasLiveXConnection()
{
  // TBD - check this
  if (xcon_ != XCONNECTION_INVALID)
    return true;

  return false;
}//HasLiveXConnection

//---------------------------------------------------------------------------
// Class: tTuner
// Method: CheckAllocate
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tTuner::CheckAllocate(XLOCATOR xloc, unsigned char tunerStatus,
                              bool isQueryOnly,bool isNoRetune,XPRIORITY priority)
{
  UNUSED_ARG(priority)
  UNUSED_ARG(tunerStatus)
  UNUSED_ARG(isQueryOnly)

  SetNeedsRetune(true);

  tPvrConnection *con = tPvrEngine::Instance()->GetEntryByXCon(xcon_);
  if (con == NULL || con->state_ != PVR_STATE_ACTIVE)
    return XSTATUS_OK;

  //check if we are already tuned to the same service
  bool isSame = false;
  IsSameService(xloc, &isSame);
  PSC_TRACE_WARNING(("tTuner::CheckAllocate IsSameService failed"));

  //if NoRetune flag is set and same service then no need to return
  if (isSame && isNoRetune)
    SetNeedsRetune(false);

  return XSTATUS_OK;
}//CheckAllocate

//---------------------------------------------------------------------------
// Class: tTuner
// Method: GetTunerConnectionState
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
XSTATUS tTuner::GetTunerConnectionState(XPVR_TUNING_STATE *tunersConnState, XDURATION *stateDuration)
{
  PSC_TRACE_INFO(("tTuner::GetTunerConnectionState"))

  if (tunersConnState == NULL || stateDuration == NULL)
    PSC_TRACE_IF_ERROR_RETURN(("tTuner::GetTunerConnectionState invalid param"), XSTATUS_PARAM_ERROR)

  *tunersConnState = E_XPVR_TUNING_STATE_SUCCEEDED;

  // Check tuner status and signal status of the tuner
  if( !GetSignalStatus())
    *tunersConnState = E_XPVR_TUNING_STATE_FAILED;

  XTIME currTime;
  TDATE_GetCurrent(&currTime);
  *stateDuration = TDATE_Diff(currTime, GetLastSignalChange());

  return XSTATUS_OK;
}//GetTunerConnectionState

bool tTuner::IsFrontendTypeChanged(XLOCATOR *xloc)
{
    XSTATUS stat = XSTATUS_OK;
    bool isFrontendChanged = XFALSE;
    const XLOCATOR *xloc_tuned = &xloc_;
    const XLOCATOR *xloc_requested = xloc;
    XFRONTEND_TYPE frontend_type_tuned = XINVALID_FRONTEND;
    XFRONTEND_TYPE frontend_type_requested = XINVALID_FRONTEND;

    stat = XMW_LOCATOR_GetFrontEndType(xloc_tuned,&frontend_type_tuned );
    stat |= XMW_LOCATOR_GetFrontEndType(xloc_requested,&frontend_type_requested);

    if ((stat != XSTATUS_OK) || (frontend_type_tuned != frontend_type_requested))
    {
        isFrontendChanged = XTRUE;
    }
    else
    {
        isFrontendChanged = XFALSE;
    }

    return isFrontendChanged;
}

