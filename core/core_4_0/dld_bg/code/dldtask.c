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
*  File Name           : dldtask.c
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : download task
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   COXD  $$Date:   Nov 22 1996 10:29:28  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"

#include "coretask.h"

#include "dldtype.h"
#include "dldstate.h"
#include "dldstore.h"
#include "dlderror.h"
#include "dldinit.h"
#include "finddpmt.h"
#include "procdpmt.h"
#include "dldacq.h"
#include "dldtimer.h"
#include "procdemm.h"
#include "dldcompl.h"
#include "dldserv.h"

/* globals */
OS_EVENT *DLD_EV_QUEUE;

/* Functions used by state machine */
static STATUS PmtSiError(void);
static STATUS InvalidDldPmt(void);
static STATUS CodeIdChanged(void);
static STATUS DownloadNotListed(void);
static STATUS DownloadFound(void);
static STATUS ProgrammingFailure(void);
static STATUS IncorrectSwDldPresent(void);
static STATUS PmtChanged(void);
static STATUS ServiceFound(void);
static STATUS CodeInFlash(void);
static STATUS FlashValidationFailure(void);
static STATUS FlashValidationSuccess(void);
static STATUS SwitchEmmReceived(void);
static STATUS DldTimedOut(void);
static STATUS PmtLost(void);
static STATUS ChangedStartDldEmm(void);
static STATUS DldAlreadyAcquired(void);
static STATUS TaskInitialised(void);
static STATUS StartEmmReceived(void);
static STATUS DldTimerUnavailable(void);

/* States used by state machine */
extern const DLD_STATE Download_Task_Init_State[];
extern const DLD_STATE Processing_Emms[];
extern const DLD_STATE Finding_Dld_Service[];
extern const DLD_STATE Finding_Dld_Code[];
extern const DLD_STATE Acquiring_Dld_Code[];
extern const DLD_STATE Download_Completing[];

/*******************  State Machine Transitions  ************************/
/* Condition            Transition                      State           */
/************************************************************************/

const DLD_STATE Download_Task_Init_State[] = /* */
{
   {TASK_INITIALISED,      TaskInitialised,  (DLD_STATE *)Processing_Emms},
   {NULL_EVENT,            NULL,             (DLD_STATE *)No_New_State}
};

const DLD_STATE Processing_Emms[] =
{
   {NEW_START_DLD_EMM,     StartEmmReceived,      (DLD_STATE *)Finding_Dld_Service},
   {SWITCH_CODE_EMM,       SwitchEmmReceived,     (DLD_STATE *)Processing_Emms},
#ifdef CANTATA
   {FAILURE_STATUS,        NULL,                  (DLD_STATE *)Exiting_State_Machine},
#endif /* CANTATA */
   {NULL_EVENT,            NULL,                  (DLD_STATE *)No_New_State}
};

const DLD_STATE Finding_Dld_Service[] =
{
   {DLD_PMT_RECEIVED,       ServiceFound,       (DLD_STATE *)Finding_Dld_Code},
   {DLD_PMT_NOT_RECEIVED,   PmtSiError,         (DLD_STATE *)Finding_Dld_Service},
   {DLD_ALREADY_ACQUIRED,   DldAlreadyAcquired, (DLD_STATE *)Processing_Emms},
   {NEW_START_DLD_EMM,      ChangedStartDldEmm, (DLD_STATE *)Processing_Emms},
   {DLD_TIMEDOUT,           DldTimedOut,        (DLD_STATE *)Processing_Emms},
   {NULL_EVENT,             NULL,               (DLD_STATE *)No_New_State}
};

const DLD_STATE Finding_Dld_Code[] =
{
   {DLD_LISTED,                DownloadFound,       (DLD_STATE *)Acquiring_Dld_Code},
   {DLD_NOT_LISTED,            DownloadNotListed,   (DLD_STATE *)Finding_Dld_Service},
   {DLD_PMT_HEADER_NOT_VALID,  InvalidDldPmt,       (DLD_STATE *)Finding_Dld_Service},
   {NEW_CODE_ID,               CodeIdChanged,       (DLD_STATE *)Finding_Dld_Service},
   {DLD_TIMER_UNAVAILABLE,     DldTimerUnavailable, (DLD_STATE *)Finding_Dld_Service},
   {DBM_TABLE_LOST,            PmtLost,             (DLD_STATE *)Finding_Dld_Service},
   {NULL_EVENT,                NULL,                (DLD_STATE *)No_New_State}
};

const DLD_STATE Acquiring_Dld_Code[] =
{
   {DLD_ACQUIRED,             CodeInFlash,           (DLD_STATE *)Download_Completing},
   {DLD_NOT_ACQUIRED,         IncorrectSwDldPresent, (DLD_STATE *)Finding_Dld_Service},
   {NEW_DLD_PMT,              PmtChanged,            (DLD_STATE *)Finding_Dld_Code},
   {DLD_TIMEDOUT,             DldTimedOut,           (DLD_STATE *)Processing_Emms},
   {CDB_PROGRAMMING_FAILURE,  ProgrammingFailure,    (DLD_STATE *)Acquiring_Dld_Code},
   {NEW_START_DLD_EMM,        ChangedStartDldEmm,    (DLD_STATE *)Processing_Emms},
   {NULL_EVENT,               NULL,                  (DLD_STATE *)No_New_State}
};

const DLD_STATE Download_Completing[] =
{
 {DLD_SW_VALID,            FlashValidationSuccess, (DLD_STATE *)Processing_Emms},
 {DLD_SW_NOT_VALID,        FlashValidationFailure, (DLD_STATE *)Finding_Dld_Service},
 {NULL_EVENT,              NULL,                   (DLD_STATE *)No_New_State}
};

/***************************************************************************
 Function Name  : InitState
 Description    : Initialise State Machine for Download Task
 Pre            : 
 Post           : 
 Parameters:    : pointer to the initial condition
 Global Effects :
 Returns:       : Pointer to the initial state
 ***************************************************************************/

static DLD_STATE *InitState(STATUS *ptr_initial_condition)
{
  *ptr_initial_condition = TASK_INITIALISED;
  return ((DLD_STATE *)&Download_Task_Init_State[0]);
}

/***************************************************************************
 Function Name  : DownloadTask
 Description    : Executive for the task. Controls calls to the main 
                  stages of a software download.
 Pre            : None
 Post           : None
 Parameters:    : None
 Global Effects : Unknown
 Returns:       : None
 ***************************************************************************/

void DownloadTask(void *pdata) 
{
  STATUS initial_condition;
  DLD_STATE  *initial_state;
 
  InitDldDiagnostics();               /* Initialise and clear all diagnostics */

  SyncTask();          /* Start the Download OS Task in a synchronised manner */

  InitDldTask();  /* Initialise Dldstore vars from flash and Non Volatile Mem */

  for (;;)          /* Once the download task starts, it is there forever */
  {
    initial_state = InitState( &initial_condition);
    TraverseState(initial_state, initial_condition);
    /* Note TraverseState should not exit, restart state machine if it does */

#ifdef CANTATA
   break;                                   /* cannot unit test without this! */
#endif
  }
} 

/***************************************************************************
 Function Name  : TaskInitialised
 Description    : Calls ProcessEmms
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessEmms
 ***************************************************************************/

static STATUS TaskInitialised(void)
{
  STATUS status;

  status = ProcessEmms();

  return (status);
}

/***************************************************************************
 Function Name  : DldAlreadyAcquired
 Description    : Calls ProcessEmms
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessEmms
 ***************************************************************************/

static STATUS DldAlreadyAcquired(void)
{
  STATUS status;

  SetDiagnosticStatus(DLD_ABORTED);
  status = ProcessEmms();

  return (status);
}

/***************************************************************************
 Function Name  : ChangedStartDldEmm
 Description    : Calls ProcessEmms
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessEmms
 ***************************************************************************/

static STATUS ChangedStartDldEmm(void)
{
  STATUS status;

  status = ProcessEmms();

  return (status);
}

/***************************************************************************
 Function Name  : PmtLost
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       :  See FindDldService state machine
 ***************************************************************************/

static STATUS PmtLost(void)
{
  STATUS status;

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : DldTimedOut
 Description    : Calls ProcessEmms
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessEmms
 ***************************************************************************/

static STATUS DldTimedOut(void)
{
  STATUS status;

  SetDiagnosticStatus(DLD_ABORTED);
  status = ProcessEmms();

  return (status);
}

/***************************************************************************
 Function Name  : ServiceFound
 Description    : Call FindDldCode
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldCode state machine
 ***************************************************************************/

static STATUS ServiceFound(void)
{
  STATUS status;

  status = FindDldCode();

  return (status);
}

/***************************************************************************
 Function Name  : PmtSiError
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS PmtSiError(void)
{
  STATUS status;

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : CodeIdChanged
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS CodeIdChanged(void)
{
  STATUS status;

  DisableDldService(); /* FindDldService will re-enable it */
  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : DownloadNotListed
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS DownloadNotListed(void)
{
  STATUS status;

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : InvalidDldPmt
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS InvalidDldPmt(void)
{
  STATUS status;

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : SwitchEmmReceived
 Description    : Calls ProcessSwitchEmm
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessSwitchEmm
 ***************************************************************************/

static STATUS SwitchEmmReceived(void)
{
  STATUS status;

  ResetDldDiagnostics(DLD_RUNNING); /* reset diagnostics */
  status = ProcessSwitchEmm();

  return (status);
}

/***************************************************************************
 Function Name  : StartEmmReceived
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS StartEmmReceived(void)
{
  STATUS status;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control    = AccessProgramFlowControl();
  ptr_flow_control->dld_in_progress = FALSE;

  ResetDldDiagnostics(DLD_RUNNING); /* reset diagnostics */
  DldTimerReset(); /* reset timer */

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : ProgrammingFailure
 Description    : Reacquire CDS sections 0-N and program into flash
 Pre            : Programming code into flash failed during a download
 Post           : Download reacquired completely
 Global Effects :
 Returns:       : See AcquireDldCode state machine 
 ***************************************************************************/

static STATUS ProgrammingFailure(void)
{
  STATUS status;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control    = AccessProgramFlowControl();
  ptr_flow_control->dld_in_progress = TRUE;

  ResetCurrentSection();

  status = AcquireDldCode();

  return (status);
}

/***************************************************************************
 Function Name  : DownloadFound
 Description    : If a download is NOT in progress then reset the section
                  number variables and set dld_in_progress.
                  Call AcquireDldCode
 Pre            : A matching download has been found in the stream.
 Post           : A download has been acquired
 Global Effects :
 Returns:       : See AcquireDldCode state machine
 ***************************************************************************/

static STATUS DownloadFound(void)
{
  STATUS status;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control    = AccessProgramFlowControl();

  if (!ptr_flow_control->dld_in_progress)
  {
    ptr_flow_control->dld_in_progress = TRUE;
    ResetCurrentSection();
  }

  status = AcquireDldCode();

  return (status);
}

/***************************************************************************
 Function Name  : IncorrectSwDldPresent
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS IncorrectSwDldPresent(void)
{
  STATUS status;

  status = FindDldService();

  return (status);
}

/***************************************************************************
 Function Name  : PmtChanged
 Description    : Calls FindDldService
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS PmtChanged(void)
{
  STATUS status;

  status = FindDldCode();

  return (status);
}

/***************************************************************************
 Function Name  : CodeInFlash
 Description    : Calls DownloadComplete
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See DownloadComplete state machine
 ***************************************************************************/

static STATUS CodeInFlash(void)
{
  STATUS status;

  status = DownloadComplete();

  return (status);
}

/***************************************************************************
 Function Name  : FlashValidationFailure
 Description    : Re-obtain the same Pmt by toggling the download service
                  enabled trigger and calling FindDldService again.
 Pre            : A Suitable download Pmt had been found but code verification
                  failed so the same pmt needs finding again. The download needs
                  to start from CDS0 but download is in progress
 Post           : The download service has been looked for.                  
 Returns:       : See FindDldService state machine
 ***************************************************************************/

static STATUS FlashValidationFailure(void)
{
  STATUS status;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control    = AccessProgramFlowControl();
  ptr_flow_control->dld_in_progress = TRUE;

  ResetCurrentSection();
  SetDiagnosticPercentage(0);

  DisableDldService();
  status = FindDldService();      /* This will re-enable the download service */

  return (status);
}

/***************************************************************************
 Function Name  : FlashValidationSuccess
 Description    : Calls ProcessEmms
 Pre            :
 Post           :
 Global Effects :
 Returns:       : See ProcessEmms
 ***************************************************************************/

static STATUS FlashValidationSuccess(void)
{
  STATUS status;

  DldTimerStop();                    /* don't care if dldtimer is unavailable */
  DldError(DLD_NO_ERROR_LEVEL,
           DLD_NO_ERROR_TYPE, 
           DLD_NO_ERROR,
           "");                      /* clear errors only */
  SetDiagnosticStatus(DLD_FINISHED); /* successful completion */
  
  status = ProcessEmms();
  
  return (status);
}

/***************************************************************************
 Function Name  : DldTimerUnavailable
 Description    : Re-obtain the same Pmt by toggling the download service
                  enabled trigger and calling FindDldService again.
 Pre            : A Suitable download Pmt had been found but the dld timer
                  was unavailable so the same pmt needs finding again. 
 Post           : The download service has been looked for.
 Parameters:    : 
 Global Effects : 
 Returns:       : See FindDldService.
 ***************************************************************************/

static STATUS DldTimerUnavailable(void)
{
  STATUS status;

  DisableDldService();
  status = FindDldService(); /* This will re-enable the download service */

  return (status);
}
