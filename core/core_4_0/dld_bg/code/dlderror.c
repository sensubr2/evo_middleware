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
*  File Name           : dlderror.c
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : download errors and diagnostics
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CoxD  $$Date:   Dec 18 1997 15:37:42  $
*
******************************************************************************/

#include <string.h>

#ifdef DLD_MTH
#include "common.h"
#endif /* #ifdef DLD_MTH */

#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apidlddg.h"
#include "apirtc.h"

#include "rtc.h"

#include "dldtype.h"
#include "dldstore.h"

#include "dlderror.h"

#define SECONDS_IN_MINUTE       (60)

#ifdef DLD_MTH
extern void DldErrorReportStub(DLD_DIAGNOSTIC *, char *);
#endif /* #ifdef DLD_MTH */

static DLD_DIAGNOSTIC dld_diag_store;
static SEMAPHORE_STRUCT dlderror_dlddiag_sem_struct = {NULL, FALSE};
static struct tm dlderror_dmv_birth;

static void CreateDate011195(struct tm *tm_time);
static STATUS LockDldDiagnostics(USHORT timeout);
static void UnlockDldDiagnostics(void);

/***************************************************************************
 Function Name  : CreateDate011195   (for future ref, mjd = 50022, mutc = 0)
 Description    : Create date 1/11/95 used as an initialisation date
 Pre            : None
 Post           : tm_time holds date 1/11/95
 Parameters:    : tm_time date returned
 Global Effects : None
 Returns:       : None 
 ***************************************************************************/

static void CreateDate011195(struct tm *tm_time)
{
  time_t temp_time;

  tm_time->tm_year   = 95;
  tm_time->tm_mon    = 10;
  tm_time->tm_mday   = 1;
  tm_time->tm_hour   = 0;
  tm_time->tm_min    = 0;
  tm_time->tm_sec    = 0;
  tm_time->tm_wday   = 0;
  tm_time->tm_yday   = 0;
  tm_time->tm_isdst  = 0;

  temp_time = mktime(tm_time);

  if (temp_time == (time_t)-1) /* error if unable to create time */
  {
    memset(tm_time, 0, sizeof(struct tm));
  }   
}

/***************************************************************************
 Function Name  : LockDldDiagnostics
 Description    : Get exclusive access to the download diagnostics
 Pre            : None
 Post           : may have exclusive access to diagnostics
 Parameters:    : timeout, time to wait for diagnostics
 Global Effects : None
 Returns:       : DLD_DIAG_LOCKED if diagnostics accessed 
                  DLD_DIAG_TIMEDOUT otherwise
 ***************************************************************************/

static STATUS LockDldDiagnostics(USHORT timeout)
{
  UBYTE os_err;
  STATUS status = DLD_DIAG_TIMEDOUT;

  OSSemPend(dlderror_dlddiag_sem_struct.semaphore, timeout, &os_err);
  if (os_err == OS_NO_ERR)
  {
    status = DLD_DIAG_LOCKED;
  }

  return (status);
}

/***************************************************************************
 Function Name  : UnlockDldDiagnostics
 Description    : Release exclusive access to the download diagnostics
 Pre            : Exclusive access to download diagnostics
 Post           : Exclusive access to download diagnostics released
 Parameters:    : None
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void UnlockDldDiagnostics(void)
{
  OSSemPost(dlderror_dlddiag_sem_struct.semaphore);
}

/***************************************************************************
 Function Name  : DldError
 Description    : Report an error to download diagnostics
 Pre            : None
 Post           : Error stored in download diagnostics
 Parameters:    : error_level is the seriousness of the error
                  error_type is the type of error that occured
                  error_number is the error number that occured
                  error_comment is a comment about the error. This is usually 
                    the function name where the error occured
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void DldError(DLD_ERROR_LEVEL  error_level,
              DLD_ERROR_TYPE   error_type, 
              DLD_ERROR_NUMBER error_number,
              char*            error_comment)
{

  LockDldDiagnostics(NO_OS_TIMEOUT);

  dld_diag_store.last_dld_error.error_level  = error_level;
  dld_diag_store.last_dld_error.error_type   = error_type;
  dld_diag_store.last_dld_error.error_number = error_number;
  dld_diag_store.last_dld_error.error_count++;
  strncpy(dld_diag_store.last_dld_error.error_comment, error_comment, DLD_MAX_ERR_COMMENT);
  /* Ensure the last character is a null terminator */
  dld_diag_store.last_dld_error.error_comment[DLD_MAX_ERR_COMMENT] = '\0';
  
#ifdef DLD_MTH  
  DldErrorReportStub(&dld_diag_store, "DldError");
#endif /* #ifdef DLD_MTH */

  UnlockDldDiagnostics();
}

/***************************************************************************
 Function Name  : SetDiagnosticStatus
 Description    : Report download current status to download diagnostics
 Pre            : None
 Post           : current status stored in download diagnostic
 Parameters:    : current_status is the status of the download
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void SetDiagnosticStatus(DLD_CURRENT_STATUS current_status)
{
  dld_diag_store.current_status = current_status;
  
#ifdef DLD_MTH
  DldErrorReportStub(&dld_diag_store, "SetDiagnosticStatus");
#endif /* #ifdef DLD_MTH */
}

/***************************************************************************
 Function Name  : SetDiagnosticStartTime
 Description    : Report download start time to download diagnostics
 Pre            : None
 Post           : download start time stored in download diagnostic
 Parameters:    : start_time is the start time of the download
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void SetDiagnosticTimeout(USHORT minute_timeout)
{
  NDS_TIME nds_time;
  LONG add_seconds = (LONG)(minute_timeout) * SECONDS_IN_MINUTE;

  (void)GetUtcNdsCurrentTime(&nds_time); /* don't care if fail */
  (void)ConvertUtcTimeToLocalTime(&nds_time); /* don't care if fail */
  ConvertNdsTimeToAnsiTime(&nds_time, &dld_diag_store.start_time);

  AddSecondsToNdsTime(&nds_time, add_seconds);
  ConvertNdsTimeToAnsiTime(&nds_time, &dld_diag_store.end_time);
}

/***************************************************************************
 Function Name  : SetDiagnosticEndTime
 Description    : Report download end time to download diagnostics
 Pre            : None
 Post           : download end time stored in download diagnostic
 Parameters:    : end_time is the end time of the download (actual or projected)
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void SetDiagnosticTimeCompleted(void)
{
  NDS_TIME nds_time;

  (void)GetUtcNdsCurrentTime(&nds_time); /* don't care if fail */
  (void)ConvertUtcTimeToLocalTime(&nds_time); /* don't care if fail */
  ConvertNdsTimeToAnsiTime(&nds_time, &dld_diag_store.end_time);
}

/***************************************************************************
 Function Name  : SetDiagnosticPercentage
 Description    : Report percentage download complete to download diagnostics
 Pre            : 
 Post           : 
 Parameters:    : 
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void SetDiagnosticPercentage(UBYTE percent)
{
  dld_diag_store.percentage_dld = percent;

#ifdef DLD_MTH  
  DldErrorReportStub(&dld_diag_store, "SetDiagnosticPercentage");
#endif /* #ifdef DLD_MTH */
}

/***************************************************************************
 Function Name  : ResetDldDiagnostics
 Description    : Reset download diagnostics
 Pre            : InitDldDiagnostics called previously
 Post           : diagnostics reset, download current status set
                    to init_status
 Parameters:    : init_status
 Global Effects : Download diagnostics are reset
 Returns:       : None
 ***************************************************************************/

void ResetDldDiagnostics(DLD_CURRENT_STATUS reset_status)
{
  DldError(DLD_NO_ERROR_LEVEL,
           DLD_NO_ERROR_TYPE, 
           DLD_NO_ERROR,
           "");

  LockDldDiagnostics(NO_OS_TIMEOUT);

  dld_diag_store.last_dld_error.error_count = 0;

  memcpy(&dld_diag_store.start_time, &dlderror_dmv_birth, sizeof(struct tm));
  memcpy(&dld_diag_store.end_time, &dlderror_dmv_birth, sizeof(struct tm));

  SetDiagnosticStatus(reset_status);            /* set reset status */
  SetDiagnosticPercentage(0);                   /* set download percentage */

  UnlockDldDiagnostics();
}  

/***************************************************************************
 Function Name  : InitDldDiagnostics
 Description    : Initialise download diagnostics
 Pre            : None
 Post           : diagnostics initialised
 Parameters:    : None
 Global Effects : Download diagnostics are initialised
 Returns:       : None
 ***************************************************************************/

void InitDldDiagnostics(void)
{
  if (dlderror_dlddiag_sem_struct.exists == FALSE) /* create sem if necessary */
  {
    dlderror_dlddiag_sem_struct.exists = TRUE;
    dlderror_dlddiag_sem_struct.semaphore = OSSemCreate(1);
  }

  CreateDate011195(&dlderror_dmv_birth);    /* date of DMV's inception */

  ResetDldDiagnostics(DLD_IDLE);
}  

/***************************************************************************
 Function Name  : GetDldDiagnostics
 Description    : Get a 'snapshot' of the current download diagnostics
 Pre            : Diagnostics have been initialised
 Post           : Snapshot of current download diagnostics returned
 Parameters:    : dld_diagnostic will contain the download diagnostics
                  timeout used for diagnostics availability wait time
 Global Effects : None
 Returns:       : OK if diagnostics were available
                  DLD_DIAGNOSTICS_NOT_AVAILABLE otherwise
 ***************************************************************************/

STATUS GetDldDiagnostics(DLD_DIAGNOSTIC *dld_diagnostic, USHORT timeout)
{
  STATUS status;

  status = LockDldDiagnostics(timeout);
  if (status == DLD_DIAG_LOCKED)
  {
    memcpy(dld_diagnostic, &dld_diag_store, sizeof(DLD_DIAGNOSTIC));
    UnlockDldDiagnostics();
    status = OK;
  
#ifdef DLD_MTH
      DldErrorReportStub(dld_diagnostic, "GetDldDiagnostics");
#endif /* #ifdef DLD_MTH */
  }
  else
  {
    status = DLD_DIAGNOSTICS_NOT_AVAILABLE;
  }

  return (status);
}
