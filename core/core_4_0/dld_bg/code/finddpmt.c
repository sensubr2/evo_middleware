/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : finddpmt.c
*  Author              : Mike Ertl
*  Originated          :
*
*  Description         : Acquisition of download pmt
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   COXD  $$Date:   Oct 28 1996 13:16:18  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"

#include "coretask.h"
#include "dldevent.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dlddca.h"
#include "dlderror.h"
#include "dldstate.h"
#include "dldserv.h"
#include "dldtimer.h"

#include "finddpmt.h"

static STATUS PendNewDldPmt(void);
static STATUS PendUserPermission(void);
static STATUS UserInitiatedDld(void);
static STATUS EmmInitiatedDownload(void);
static STATUS InitiationServiced(void);
static STATUS DownloadAccepted(void);

static BOOLEAN UserAcceptanceRequired(void);
static STATUS InitiateDownload(void);

/*******************  State Machine Transitions  ************************/
/* Condition            Transition                      State           */
/************************************************************************/

extern const DLD_STATE Initiating_Download[];
extern const DLD_STATE Requesting_User_Acceptance[];
extern const DLD_STATE Waiting_For_Pmt[];

const DLD_STATE Initial_Finddpmt_State[] = /*FindDldService()*/
{
 {ACTIVATE_DLD,             EmmInitiatedDownload, (DLD_STATE *)Initiating_Download},
 {USER_ACCEPTANCE_REQUIRED, UserInitiatedDld,     (DLD_STATE *)Requesting_User_Acceptance},
 {NULL_EVENT,               NULL,                 (DLD_STATE *)No_New_State}
};

/* !! NOTE This state MUST be entered once a new dld is required !!*/
const DLD_STATE Initiating_Download[] =
{
 {DLD_INITIATED,        InitiationServiced,     (DLD_STATE *)Waiting_For_Pmt},      
 {DLD_ALREADY_ACQUIRED, NULL,                   (DLD_STATE *)Exiting_State_Machine},
 {NULL_EVENT,           NULL,                   (DLD_STATE *)No_New_State}
};

const DLD_STATE Requesting_User_Acceptance[] =
{
 {USER_ACCEPTANCE_GRANTED, DownloadAccepted, (DLD_STATE *)Initiating_Download},
 {NEW_START_DLD_EMM,       NULL,             (DLD_STATE *)Exiting_State_Machine},
 {NULL_EVENT,              NULL,             (DLD_STATE *)No_New_State}
};

const DLD_STATE Waiting_For_Pmt[] = 
{
 {DLD_PMT_RECEIVED,     NULL,                (DLD_STATE *)Exiting_State_Machine},
 {DLD_PMT_NOT_RECEIVED, NULL,                (DLD_STATE *)Exiting_State_Machine},
 {NEW_START_DLD_EMM,    NULL,                (DLD_STATE *)Exiting_State_Machine},
 {DLD_TIMEDOUT,         NULL,                (DLD_STATE *)Exiting_State_Machine},
 {NULL_EVENT,           NULL,                (DLD_STATE *)No_New_State}
};

/***************************************************************************
 Function Name  : InitState
 Description    : Initialise State Machine for Find Download Service
                  The State machine can go in one of two directions
                  depending on user acceptance being required.
 Pre            : 
 Post           : 
 Parameters:    : pointer to the initial condition
 Global Effects :
 Returns:       : Pointer to the initial state
 ***************************************************************************/

static DLD_STATE *InitState(STATUS *ptr_initial_condition)
{
  if (UserAcceptanceRequired() == TRUE)
  {
    *ptr_initial_condition = USER_ACCEPTANCE_REQUIRED;
  } 
  else 
  {
    *ptr_initial_condition = ACTIVATE_DLD;
  }
  return ((DLD_STATE *)&Initial_Finddpmt_State[0]);
}

/***************************************************************************
 Function Name  : FindDldService
 Description    : State Machine for Find Download Service


 Pre            : The download task is running
 Post           : The download PMT has been searched for.
 Parameters:    :
 Global Effects :
 Returns:       : See state machine definitions at top of this file
 ***************************************************************************/

STATUS FindDldService(void)
{
  STATUS status;
  STATUS initial_condition;
  DLD_STATE  *initial_state;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control = AccessProgramFlowControl();

  initial_state = InitState( &initial_condition);
  status = TraverseState(initial_state, initial_condition);

  if ((status != DLD_PMT_RECEIVED) && (status != DLD_PMT_NOT_RECEIVED))
  {
    ptr_flow_control->dld_in_progress = FALSE;
  }

  return (status);
}

/***************************************************************************
 Function Name  : UserInitiatedDld
 Description    : Calls PendUserPermission
 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects :
 Returns:       : USER_ACCEPTANCE_NOT_REQUIRED or USER_ACCEPTANCE_GRANTED 
 ***************************************************************************/

static STATUS UserInitiatedDld(void)
{
  STATUS status; 

  SetDiagnosticStatus(DLD_WAIT_USER);
  status = PendUserPermission();
  SetDiagnosticStatus(DLD_RUNNING);

  return (status);
}

/***************************************************************************
 Function Name  : PendUserPermission
 Description    : Wait for either the user to grant permission OR
                  for a message that user acceptance is no longer required.
 Pre            : The User Acceptance required EMM has been received
 Post           : User has granted permission or permission no longer needed.
 Parameters:    : 
 Global Effects :
 Returns:       : USER_ACCEPTANCE_NOT_REQUIRED or USER_ACCEPTANCE_GRANTED 
 ***************************************************************************/

static STATUS PendUserPermission(void)
{
  OSMsg *dld_msg;
  UBYTE err;
  void *dld_payload;
  ULONG task_event;
  DTC                     *ptr_dtc;
  PROGRAM_FLOW_CONTROL    *ptr_flow_control;
  STATUS status = NULL_EVENT;

  ptr_dtc              = AccessDtc();
  ptr_flow_control     = AccessProgramFlowControl();

  while (status == NULL_EVENT)
  {
    dld_msg = OSQPend(DLD_EV_QUEUE, 0, &err); 

    task_event = dld_msg->msg_ev;
    dld_payload = dld_msg->msg_pl;

    switch (task_event)     /* task event interpreter */
    {
      case DLD_EV_PERMISSION_GRANTED:
        SetDcaUserPermissionGranted(TRUE);
        ptr_dtc->permission_not_granted = FALSE;

        status = USER_ACCEPTANCE_GRANTED;
      break;

      case DLD_EV_SWITCH_CODE:
        StoreSwitchEmm((DLD_PL_SWITCH_CODE *)dld_payload);
        /* Store Emm but do not exit function */
      break;

      case DLD_EV_INSTRUCT_DLD: 
        if (StoreStartEmm((DLD_PL_INSTRUCT_DLD *)dld_payload) == TRUE)
        {
          status = NEW_START_DLD_EMM; /* only act on valid emm */
        }
      break;

      default:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_UNEXPECTED_OS_MESSAGE,
                 "PendUserPermission");
        /* Store error but do not exit function */
      break;
    }
    OSFreeMsgBuffer(dld_msg);
  }

  /* User permission is no longer required once this function exits */
  ptr_flow_control->ui_accept_dld_enabled = FALSE;

  return (status);
}

/***************************************************************************
 Function Name  : EmmInitiatedDownload
 Description    : Calls Initiate Download

 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects :
 Returns:       : DLD_INITIATED or DLD_ALREADY_ACQUIRED
 ***************************************************************************/

static STATUS EmmInitiatedDownload(void)
{
  STATUS status;

  status = InitiateDownload();

  return (status);
}

/***************************************************************************
 Function Name  : DownloadAccepted
 Description    : Calls Initiate Download

 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects :
 Returns:       : DLD_INITIATED or DLD_ALREADY_ACQUIRED
 ***************************************************************************/

static STATUS DownloadAccepted(void)
{
  STATUS status;

  status = InitiateDownload();

  return (status);
}

/***************************************************************************
 Function Name  : InitiateDownload
 Description    : If incoming dld is a different version to either the
                  active or inactive flash then enable the download service
                  reset valid_sw_downloaded

 Pre            : EMM "Start download, user permission not reqd" received 
                  OR event "Permission granted" has been received.
 Post           : If the specified software already exists in flash then
                  return DLD_ALREADY_ACQUIRED, otherwise enable dld service
 Parameters:    : 
 Global Effects : 
 Returns:       : DLD_INITIATED or DLD_ALREADY_ACQUIRED
 ***************************************************************************/

static STATUS InitiateDownload(void)
{
  DTC *ptr_dtc;
  START_DLD_INFO *ptr_start_dld_info;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;
  STATUS status = NULL_EVENT;

  ptr_start_dld_info = AccessStartDldInfo();
  ptr_dtc            = AccessDtc();
  ptr_flow_control   = AccessProgramFlowControl();

  /* new download about to start, invalidate previously downloaded software */
  ptr_flow_control->valid_sw_downloaded = FALSE; 

  /* The following if statement in English:
       "Don't initiate download if it's already in active OR inactive flash." */

  if ( ((ptr_start_dld_info->software_version_number 
                     == ptr_dtc->flash_ver.active_sw) &&    
        (ptr_start_dld_info->dld_version_id 
                     == ptr_dtc->flash_ver.active_dld)) ||

       ((ptr_start_dld_info->software_version_number 
                     == ptr_dtc->flash_ver.inactive_sw) &&
        (ptr_start_dld_info->dld_version_id 
                     == ptr_dtc->flash_ver.inactive_dld)) )

  /* Download is in one of the flash chips already */
  {
    DldError(DLD_RECOVERABLE_ERROR,
             DLD_GENERAL_ERROR,
             DLD_ALREADY_IN_FLASH,
             "InitiateDownload");

    SetDcaUserPermissionGranted(FALSE);  /* permission granted for this dld */
    ptr_dtc->permission_not_granted = TRUE; /* permission no longer granted */

    status = DLD_ALREADY_ACQUIRED;
  }
  else /* This is a new Download */
  {
    EnableDldService();
    status = DLD_INITIATED; 
  }

  return (status);
}

/***************************************************************************
 Function Name  : UserAcceptanceRequired
 Description    : Read the store dld_info to find out if user acceptance
                  is required. 

 Pre            : dld_info has been updated when the emms were processed
 Post           : 
 Parameters:    :
 Global Effects :
 Returns:       : TRUE or FALSE
 ***************************************************************************/

static BOOLEAN UserAcceptanceRequired(void) 
{
  START_DLD_INFO *start_dld_info;
  DTC            *ptr_dtc;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_dtc          = AccessDtc();
  start_dld_info   = AccessStartDldInfo();
  ptr_flow_control = AccessProgramFlowControl();

  ptr_flow_control->ui_accept_dld_enabled = 
                          (BOOLEAN)(start_dld_info->user_acceptance_required && 
                           ptr_dtc->permission_not_granted);

  return (ptr_flow_control->ui_accept_dld_enabled);
}

/***************************************************************************
 Function Name  : InitiationServiced
 Description    : Calls PendOnNewPmt
 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects :
 Returns:       : DLD_PMT_NOT_RECEIVED or DLD_PMT_RECEIVED
 ***************************************************************************/

static STATUS InitiationServiced(void)
{
  STATUS status;

  SetDiagnosticStatus(DLD_WAIT_SERVICE);
  status = PendNewDldPmt();
  SetDiagnosticStatus(DLD_RUNNING);

  return (status);
}

/***************************************************************************
 Function Name  : PendNewDldPmt
 Description    : Pend on a "New Download PMT" message. Unexpected messages
                  are logged, and the pending continues for either New DLD 
                  PMT or DLD PMT failure.
 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects :
 Returns:       : DLD_PMT_NOT_RECEIVED or DLD_PMT_RECEIVED
 ***************************************************************************/

static STATUS PendNewDldPmt(void)
{
  OSMsg    *dld_msg;
  UBYTE     err;
  void     *dld_payload;
  ULONG    task_event;
  DLD_PL_DLD_SERVICE_STATUS *dld_service_payload;
  STATUS timer_status; 
  STATUS status;

  status = DldTimerState();

  if (status == DLD_TIMER_NOT_SET)
  {
    DldTimerStart(INITIAL_PMT_TIMEOUT); /* try to start timer */
  } 

  while ((status == DLD_TIMER_RUNNING) || 
         (status == DLD_TIMER_UNAVAILABLE) ||
         (status == DLD_TIMER_NOT_SET)) /* continue, try setting it later */
  {
    dld_msg = OSQPend(DLD_EV_QUEUE, DLD_QUEUE_TIMEOUT, &err); 

    if (OS_NO_ERR == err)
    {
      task_event = dld_msg->msg_ev;
      dld_payload = dld_msg->msg_pl;

      switch (task_event)     /* task event interpreter */
      {
        case DLD_EV_DLD_SERVICE_STATUS:
          dld_service_payload = (DLD_PL_DLD_SERVICE_STATUS *)dld_payload;
          if (dld_service_payload->dld_status == DLD_SERVICE_NEW_VERSION)
          {
            status = DLD_PMT_RECEIVED;
          }
          else /* DLD_SERVICE_UNAVAILABLE */
          {
            DldError(DLD_RECOVERABLE_ERROR, 
                     DLD_PMT_ERROR, 
                     DLD_SECTION_UNAVAILABLE, 
                     "PendNewDldPmt");
            status = DLD_PMT_NOT_RECEIVED;
          }
          break;

        case DLD_EV_SWITCH_CODE:
          StoreSwitchEmm((DLD_PL_SWITCH_CODE *)dld_payload);
        break;

        case DLD_EV_INSTRUCT_DLD:
          if (StoreStartEmm((DLD_PL_INSTRUCT_DLD *)dld_payload) == TRUE)
          {
            status = NEW_START_DLD_EMM; /* only act on valid emm */
          }
        break;

        default:
          DldError(DLD_RECOVERABLE_ERROR,
                   DLD_GENERAL_ERROR,
                   DLD_UNEXPECTED_OS_MESSAGE,
                   "PendNewDldPmt");
        break;
      }
      OSFreeMsgBuffer(dld_msg);
    }

    timer_status = DldTimerState();

    if (timer_status == DLD_TIMER_NOT_SET) /* try to start timer */
    {
      DldTimerStart(INITIAL_PMT_TIMEOUT);
    } 

    if (timer_status == DLD_TIMEDOUT)
    {
      status = DLD_TIMEDOUT;
    }
  }

  if (status == DLD_TIMEDOUT)
  {
    DldError(DLD_UNRECOVERABLE_ERROR,
             DLD_GENERAL_ERROR,
             DLD_TIMED_OUT,
             "PendNewDldPmt");
  }

  return (status);
}

/***************************************************************************
 Function Name  : GetSoftwareVersionNumber
 Description    : Return software version number present in the flash
 Pre            : 
 Post           : 
 Parameters:    : none
 Global Effects :
 Returns:       : USHORT  software version number 
 ***************************************************************************/
USHORT GetSoftwareVersionNumber(void)
{
  DTC *ptr_dtc;
  USHORT software_vernum = 0;

  ptr_dtc = AccessDtc();
  if(ptr_dtc != NULL)
  {
      software_vernum = ptr_dtc->flash_ver.active_sw;
  }

  return(software_vernum);
}
