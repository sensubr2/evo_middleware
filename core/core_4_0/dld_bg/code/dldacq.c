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
*  File Name           : dldacq.c
*  Author              : David Cox
*  Originated          : acqdld.c
*
*  Description         : acquisition of downloaded code
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   COXD  $$Date:   Oct 01 1997 11:44:58  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"

#include "database.h"

#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dldevent.h"

#include "dldtype.h"
#include "dlddbm.h"
#include "dldstore.h"
#include "dldacq.h"
#include "dlderror.h"
#include "dldstate.h"
#include "dldtimer.h"
#include "proccds.h"

static STATUS DetermineDldRequired(void);
static STATUS AcquireDldSections(void);
static void RequestCds(CURRENT_SECTION_INFO *current_section_info,
                       SUBTABLE_INFO *subtable_info, 
                       BOOLEAN high_priority);
static void CancelCds(CURRENT_SECTION_INFO *current_section_info,
                      SUBTABLE_INFO *subtable_info);
static STATUS AcquireCdsSection(CURRENT_SECTION_INFO *current_section_info, 
                                SUBTABLE_INFO *subtable_info);
static DLD_STATE *InitAcqdldFsm(STATUS *init_event);
static void IncrementSection(CURRENT_SECTION_INFO *current_section_info);

extern const DLD_STATE Initial_Acqdld_State[];
extern const DLD_STATE Determining_Applicable_Dld[];
extern const DLD_STATE Acquiring_Dld[];

static STATUS SubTableFound(void);
static STATUS NewPmtProcessed(void);
static STATUS NewDldInService(void);
static STATUS RetryFirstCds(void);
static STATUS RetryCds(void);

/* Condition            Transition              State           */

const DLD_STATE Initial_Acqdld_State[] =
{
  {START_ACQ_DLD_CODE,  SubTableFound,          (DLD_STATE *)Determining_Applicable_Dld},
  {RESUME_ACQ_DLD_CODE, NewPmtProcessed,        (DLD_STATE *)Acquiring_Dld},
  {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
};

const DLD_STATE Determining_Applicable_Dld[] =
{
  {DLD_REQUIRED,        NewDldInService,        (DLD_STATE *)Acquiring_Dld},
  {CDS_NOT_VALID,       RetryFirstCds,          (DLD_STATE *)Determining_Applicable_Dld},
  {DBM_TABLE_LOST,      RetryFirstCds,          (DLD_STATE *)Determining_Applicable_Dld},
  {NEW_DLD_PMT,         NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {DLD_NOT_ACQUIRED,    NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {CDB_PROGRAMMING_FAILURE,    NULL,            (DLD_STATE *)Exiting_State_Machine},
  {DLD_TIMEDOUT,        NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NEW_START_DLD_EMM,   NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
};

const DLD_STATE Acquiring_Dld[] =
{
  {CDS_NOT_VALID,       RetryCds,               (DLD_STATE *)Acquiring_Dld},
  {DBM_TABLE_LOST,      RetryCds,               (DLD_STATE *)Acquiring_Dld},
  {DLD_ACQUIRED,        NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NEW_DLD_PMT,         NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {DLD_NOT_ACQUIRED,    NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {CDB_PROGRAMMING_FAILURE,    NULL,            (DLD_STATE *)Exiting_State_Machine},
  {DLD_TIMEDOUT,        NULL,                   (DLD_STATE *)Exiting_State_Machine},
  {NULL_EVENT,          NULL,                   (DLD_STATE *)No_New_State}
};

/***************************************************************************
 Function Name  : InitAcqdldFsm
 Description    : Initialise Acqdld Finite State Machine
 Pre            : Current section info valid
 Post           : State machine and first event initialised
 Parameters:    : init_event is the first event to be processed
 Global Effects : None
 Returns:       : First state of state machine
 ***************************************************************************/

static DLD_STATE *InitAcqdldFsm(STATUS *init_event)
{
  CURRENT_SECTION_INFO *current_section_info;

  current_section_info = AccessCurrentSection();

  if ((current_section_info->section_num == 0) &&
      (current_section_info->cdt_subtable_id == 0))
  {
    *init_event = START_ACQ_DLD_CODE;
  }
  else
  {
    *init_event = RESUME_ACQ_DLD_CODE;
  }

  return ((DLD_STATE *)&Initial_Acqdld_State[0]);
}

/***************************************************************************
 Function Name  : SubTableFound
 Description    : Calls DetermineDldRequired
 Pre            : PMT processed
 Post           : See DetermineDldRequired
 Parameters:    : None
 Global Effects : See DetermineDldRequired
 Returns:       : See DetermineDldRequired
 ***************************************************************************/

static STATUS SubTableFound(void)
{
  STATUS status;

  SetDiagnosticPercentage(0); /* Set Download 0% complete */

  status = DetermineDldRequired();

  return (status);
}

/***************************************************************************
 Function Name  : NewPmtProcessed
 Description    : Calls AcquireDldSections
 Pre            : NEW_DLD_PMT processed, download can be resumed
 Post           : See AcquireDldSections
 Parameters:    : None
 Global Effects : See AcquireDldSections
 Returns:       : See AcquireDldSections
 ***************************************************************************/

static STATUS NewPmtProcessed(void)
{
  STATUS status;

  status = AcquireDldSections();

  return (status);
}

/***************************************************************************
 Function Name  : NewDldInService
 Description    : Process CDS sections 1-N, calls AcquireDldSections
 Pre            : CDS0 processed
 Post           : See AcquireDldSections
 Parameters:    : None
 Global Effects : See AcquireDldSections
 Returns:       : See AcquireDldSections
 ***************************************************************************/

static STATUS NewDldInService(void)
{
  STATUS status;

  status = AcquireDldSections();

  return (status);
}

/***************************************************************************
 Function Name  : RetryFirstCds
 Description    : Calls DetermineDldRequired
 Pre            : Previous CDS0 was not valid
 Post           : See DetermineDldRequired
 Parameters:    : None
 Global Effects : See DetermineDldRequired
 Returns:       : See DetermineDldRequired
 ***************************************************************************/

static STATUS RetryFirstCds(void)
{
  STATUS status;

  status = DetermineDldRequired();

  return (status);
}

/***************************************************************************
 Function Name  : RetryCds
 Description    : Calls AcquireDldSections
 Pre            : Previous CDSn was not valid
 Post           : See AcquireDldSections
 Parameters:    : None
 Global Effects : See AcquireDldSections
 Returns:       : See AcquireDldSections
 ***************************************************************************/

static STATUS RetryCds(void)
{
  STATUS status;

  status = AcquireDldSections();

  return (status);
}

/***************************************************************************
 Function Name  : RequestCds
 Description    : Post a message to the DBM task requesting a CDS section
 Pre            : None
 Post           : Message posted to DBM task requesting CDS section
 Parameters:    : current_section_info is the current section wanted
                  subtable_info contains the sub table info
                  high_priority is the priority of the download
 Global Effects : Message stored in DBM task event queue
 Returns:       : CDS_REQUESTED
 ***************************************************************************/

static void RequestCds(CURRENT_SECTION_INFO *current_section_info, 
                       SUBTABLE_INFO *subtable_info, 
                       BOOLEAN high_priority)
{
  DBM_PL_ENABLE_CDT_SECTION enable_cdt_pl;

  enable_cdt_pl.section_number = current_section_info->section_num;
  enable_cdt_pl.code_id = (USHORT)((subtable_info->extended_code_id << 4) |
                           (USHORT)(current_section_info->cdt_subtable_id));
  enable_cdt_pl.pid = subtable_info->elementary_pid;
  enable_cdt_pl.cds_time_period = subtable_info->cds_timeout + CDS_LATENCY;

  if (high_priority)
  {
    enable_cdt_pl.priority = DLD_HIGH_PRIORITY;
  }
  else
  {
    enable_cdt_pl.priority = DLD_LOW_PRIORITY;
  }

  /* Send until success message to DBM task to acquire a CDS section */
  OSQEasyPostDlyLoop(&enable_cdt_pl, sizeof(DBM_PL_ENABLE_CDT_SECTION), 
                     DBM_EV_QUEUE, DLD_TASK, DBM_TASK, 
                     DBM_EV_ENABLE_CDT_SECTION, OS_MSG_DELAY, 0);
}

/***************************************************************************
 Function Name  : CancelCds
 Description    : Post a message to the DBM task cancelling a CDS section
 Pre            : None
 Post           : Message posted to DBM task cancelling CDS section
 Parameters:    : current_section_info contains current section info
                  subtable_info contains the sub table info
 Global Effects : Message stored in DBM task event queue
 Returns:       : CDS_CANCELLED
 ***************************************************************************/

static void CancelCds(CURRENT_SECTION_INFO *current_section_info,
                      SUBTABLE_INFO *subtable_info)
{
  DBM_PL_DISABLE_CDT_SECTION disable_cdt_pl;

  disable_cdt_pl.code_id = (USHORT)((subtable_info->extended_code_id << 4) |
                            (USHORT)(current_section_info->cdt_subtable_id));

  /* Send until success message to DBM task to disable a CDS section */
  OSQEasyPostDlyLoop(&disable_cdt_pl, sizeof(DBM_PL_DISABLE_CDT_SECTION), 
                     DBM_EV_QUEUE, DLD_TASK, DBM_TASK,
                     DBM_EV_DISABLE_CDT_SECTION, OS_MSG_DELAY, 0);
}

/***************************************************************************
 Function Name  : AcquireCdsSection
 Description    : Continually request and process a CDS section from the update 
                  task until sucessfully processed
 Pre            : Download PMT processed
 Post           : If successful CDS section is processed and the CDBs are 
                  programmed into flash
 Parameters:    : None
 Global Effects : CDBs programmed into flash
 Returns:       : CDS_PROCESSED if cds section was acquired and processed
                   successfully.
                  DLD_NOT_ACQUIRED if download was not acquired because the
                   download or software version in CDS(0) do not match the
                   versions in start_dld_info
                  NEW_DLD_PMT if a new download pmt was received
                  CDS_NOT_VALID if the CDS is wrong (for any reason)
                  DLD_TIMEDOUT if download timer expired
                  CDB_PROGRAMMING_FAILURE if unable to program section into 
                    flash
                  NEW_START_DLD_EMM if waiting for CDS0 and a new start
                    download emm is received
 ***************************************************************************/

static STATUS AcquireCdsSection(CURRENT_SECTION_INFO *current_section_info, SUBTABLE_INFO *subtable_info)
{
  STATUS status, timer_status;
  OSMsg *dld_msg;
  ULONG dld_event;
  UBYTE *ptr_cds, err;
  void *dld_payload;
  DLD_PL_CDT_SECTION_STATUS *cdt_section_payload;
  DLD_PL_DLD_SERVICE_STATUS *dld_service_payload;
  DB_ACCESS_CONTROL access;

  SetDiagnosticStatus(DLD_WAIT_SECTION);

  status = DldTimerState(); 

  while ((status == DLD_TIMER_RUNNING) || (status == DLD_TIMER_UNAVAILABLE)) 
  {
    dld_msg = OSQPend(DLD_EV_QUEUE, DLD_QUEUE_TIMEOUT, &err);
    
    if (OS_NO_ERR == err)
    {
      dld_event = dld_msg->msg_ev;
      dld_payload = dld_msg->msg_pl;

      switch (dld_event)
      {
        case DLD_EV_CDT_SECTION_STATUS:
          cdt_section_payload = (DLD_PL_CDT_SECTION_STATUS *)dld_payload;
          if (cdt_section_payload->cds_status == CDS_NEW_VERSION)
          {
            SetDiagnosticStatus(DLD_RUNNING);
            status = LockDbmTable(CDT, cdt_section_payload->code_id, 
                                  cdt_section_payload->section_number, 
                                  &access, &ptr_cds);
            if (status == DBM_TABLE_LOCKED)
            {
              status = ProcessCds(ptr_cds, current_section_info, subtable_info);
              UnlockDbmTable(&access);
            }
            else
            {
              DldError(DLD_RECOVERABLE_ERROR, 
                       DLD_CDS_ERROR, 
                       DLD_CANNOT_LOCK_SECTION, 
                       "AcquireCdsSection");
            }
          }
          else /* CDS_UNAVAILABLE */
          { /* new CDS automatically, timeout catches no new CDS */
            DldError(DLD_RECOVERABLE_ERROR, 
                     DLD_CDS_ERROR, 
                     DLD_SECTION_UNAVAILABLE, 
                     "AcquireCdsSection");
          }
          break;

        case DLD_EV_DLD_SERVICE_STATUS:
          dld_service_payload = (DLD_PL_DLD_SERVICE_STATUS *)dld_payload;
          if (dld_service_payload->dld_status == DLD_SERVICE_NEW_VERSION)
          {
            status = NEW_DLD_PMT;
          }
          else /* DLD_SERVICE_UNAVAILABLE */
          { /* new PMT automatically, timeout catches no new PMT */
            DldError(DLD_RECOVERABLE_ERROR, 
                     DLD_PMT_ERROR, 
                     DLD_SECTION_UNAVAILABLE, 
                     "AcquireCdsSection");
          }
          break;

        case DLD_EV_SWITCH_CODE:
          StoreSwitchEmm((DLD_PL_SWITCH_CODE *)dld_payload);
          break;

        case DLD_EV_INSTRUCT_DLD:
          if ((StoreStartEmm((DLD_PL_INSTRUCT_DLD *)dld_payload) == TRUE) &&
              (current_section_info->section_num == 0) &&
              (current_section_info->cdt_subtable_id == 0))
          {
            status = NEW_START_DLD_EMM; /* action only if CDS0 and emm valid */
          }
          break;

        default:
          DldError(DLD_RECOVERABLE_ERROR, 
                   DLD_GENERAL_ERROR, 
                   DLD_UNEXPECTED_OS_MESSAGE, 
                   "AcquireCdsSection");
          break;
      }
      OSFreeMsgBuffer(dld_msg);
    }
    timer_status = DldTimerState();
    if ((timer_status == DLD_TIMEDOUT) || (timer_status == DLD_TIMER_NOT_SET))
    {
      status = timer_status;
    }
  }

  if (status == DLD_TIMER_NOT_SET) /* deal with the 'impossible' case */
  {
    status = DLD_TIMEDOUT;
  }

  if (status == DLD_TIMEDOUT)
  {
    DldError(DLD_UNRECOVERABLE_ERROR,
             DLD_GENERAL_ERROR,
             DLD_TIMED_OUT,
             "AcquireCdsSection");
  }

  SetDiagnosticStatus(DLD_RUNNING);

  return (status);
}

/***************************************************************************
 Function Name  : IncrementSection
 Description    : Increments the section number variable and updates the
                  download complete percentage.
 Pre            : section number has been initialised
 Post           : section number and percentage updated
 Parameters:    : current_section_info
 Global Effects : 
 Returns:       : 
 ***************************************************************************/

static void IncrementSection(CURRENT_SECTION_INFO *current_section_info)
{
  UBYTE percentage = 0;
  SOFTWARE_DESCRIPTOR *sw_descriptor;

  sw_descriptor = AccessSwDesc();

  if (current_section_info->section_num == 
      current_section_info->last_section_number)
  {
    current_section_info->section_num = 0;
    current_section_info->cdt_subtable_id++;
    /* first CDS of subtable sets current_section_info->last_section_number */
    /* use existing value for % calculation, the next section will adjust % */
  }
  else
  {
    current_section_info->section_num++; /* inc after check prevents overflow */
  }

  if (sw_descriptor->size != 0) /* ensure software length is non-zero */
  {
    percentage = (UBYTE)(((GetCdsBytesProgrammed()) * 100) / 
                           sw_descriptor->size);
  }

  SetDiagnosticPercentage(percentage); /* Download % complete */
}

/***************************************************************************
 Function Name  : DetermineDldRequired
 Description    : Acquire CDS(0) to determine whether a download is required
                  and process it if necessary
 Pre            : Download PMT has been processed successfully
 Post           : If download is required CDS(0) has been processed and CDBs of
                  CDS(0) have been programmed into flash
 Parameters:    : None
 Global Effects : Code for the Inactive flash chip has been erased and CDBs of
                  CDS(0) have been programmed into the inactive flash chip
 Returns:       : DLD_REQUIRED if a download is required and CDS(0) has been
                   processed successfully
                  DLD_NOT_ACQUIRED if download was not acquired because the
                   download or software version in CDS(0) do not match the
                   versions in start_dld_info
                  NEW_DLD_PMT if a new download pmt was received
                  CDS_NOT_VALID if the CDS is wrong (for any reason)
                  DLD_TIMEDOUT if download timer expired
                  CDB_PROGRAMMING_FAILURE if unable to program section into 
                    flash
                  NEW_START_DLD_EMM if a new start download emm is received
 ***************************************************************************/

static STATUS DetermineDldRequired(void)
{
  STATUS status;
  CURRENT_SECTION_INFO *current_section_info;
  SUBTABLE_INFO *subtable_info;
  START_DLD_INFO *start_dld_info;

  current_section_info = AccessCurrentSection();
  subtable_info = AccessSubTable();
  start_dld_info = AccessStartDldInfo();

  RequestCds(current_section_info, subtable_info, 
             start_dld_info->high_priority); 

  status = AcquireCdsSection(current_section_info, subtable_info);

  CancelCds(current_section_info, subtable_info);

  if (status == CDS_PROCESSED)
  {
    IncrementSection(current_section_info);
    status = DLD_REQUIRED;
  } 

  return (status);
}

/***************************************************************************
 Function Name  : AcquireDldSections
 Description    : Acquire and process CDS sections 1..last_section_number and
                  program CDBs into flash. 
                  Allows last_section_number of 0 for state machine logic
 Pre            : CDS(0) has been processed successfully
 Post           : CDS(0)..CDS(last_section_number) have been successfully
                  acquired and processed and their CDB sections have been
                  programmed into flash
 Parameters:    : None 
 Global Effects : Inactive flash chip has been programmed with the complete
                  CDB for the download
 Returns:       : DLD_ACQUIRED if all sections processed
                  DLD_NOT_ACQUIRED if download was not acquired because the
                   download or software version in CDS(0) do not match the
                   versions in start_dld_info
                  NEW_DLD_PMT if a new download pmt was received
                  CDS_NOT_VALID if the CDS is wrong (for any reason)
                  DLD_TIMEDOUT if download timer expired
                  CDB_PROGRAMMING_FAILURE if unable to program section into flash
 ***************************************************************************/

static STATUS AcquireDldSections(void)
{
  STATUS status = CDS_PROCESSED;
  SUBTABLE_INFO *subtable_info;
  CURRENT_SECTION_INFO *current_section_info;
  START_DLD_INFO *start_dld_info;

  current_section_info = AccessCurrentSection();
  subtable_info = AccessSubTable();
  start_dld_info = AccessStartDldInfo();

  while ((status == CDS_PROCESSED) && 
         (current_section_info->cdt_subtable_id <= 
          subtable_info->last_cdt_subtable_id))
  {
    RequestCds(current_section_info, subtable_info, 
               start_dld_info->high_priority); 

    status = AcquireCdsSection(current_section_info, subtable_info);

    CancelCds(current_section_info, subtable_info);

    if (status == CDS_PROCESSED)
    {
      IncrementSection(current_section_info);  
    }
  }

  if (status == CDS_PROCESSED)
  {
    status = DLD_ACQUIRED;
  }

  return (status);
}

/***************************************************************************
 Function Name  : AcquireDLDCode
 Description    : Determine whether a download is required and if so acquire
                  and process CDS(0)..CDS(last_section_number) and program
                  CDBs into inactive flash chip
 Pre            : Download PMT has been successfully processed
 Post           : If a download was required it has been acquired and
                  programmed into flash
 Parameters:    : None
 Global Effects : Download programmed into Inactive flash chip
 Returns:       : TRUE if download was required and acquired
                  FALSE otherwise
 ***************************************************************************/

STATUS AcquireDldCode(void)
{
  DLD_STATE *init_state;
  STATUS status, init_event;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control = AccessProgramFlowControl();

  init_state = InitAcqdldFsm(&init_event);
  status = TraverseState(init_state, init_event);

  if (status != NEW_DLD_PMT)   /* reset dld_in_progress unless new pmt */
  {
    ptr_flow_control->dld_in_progress = FALSE;
  }

  return (status);
}
