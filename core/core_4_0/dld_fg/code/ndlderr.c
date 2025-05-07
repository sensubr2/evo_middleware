/*****************************************************************************
*  Copyright (c) 1996-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : DLD
*  File Name           : NDLDERR.C
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : Download errors and diagnostics
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   HOWROYDN  $$Date:   Jul 21 1999 15:18:46  $
*
******************************************************************************/

#include <string.h>

#include "type.h"

#include "apitype.h"
#include "apidlddg.h"
#include "apixdbg.h"
#include "coredbg.h"

#include "ndlderr.h"

#ifdef CANTATA
#define static
#endif

static DLD_DIAGNOSTIC f_dld_diag_store[DLD_DIAG_TYPE_MAX];
static struct tm f_init_date;

static void CreateDate010199(struct tm *tm_time);

/***************************************************************************
 Function Name  : CreateDate010199
 Description    : Create date 1/1/99 used as an initialisation date
 Pre            : None
 Post           : tm_time holds date 1/1/99
 Parameters:    : tm_time date returned
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void CreateDate010199(struct tm *tm_time)
{
  tm_time->tm_year   = 99;
  tm_time->tm_mon    = 0;
  tm_time->tm_mday   = 1;
  tm_time->tm_hour   = 0;
  tm_time->tm_min    = 0;
  tm_time->tm_sec    = 0;
  tm_time->tm_wday   = 0;
  tm_time->tm_yday   = 0;
  tm_time->tm_isdst  = 0;
}


/***************************************************************************
 Function Name  : DldError
 Description    : Report an error to download diagnostics
 Pre            : None
 Post           : Error stored in download diagnostics
 Parameters:    : error_number is the error number that occured
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void DldError(DLD_DIAG_TYPE diag_type,DLD_ERROR_NUMBER error_number)
{
  /*NOTE: context switch between next two assignments may
          provide missleading diagnostics                  */
    f_dld_diag_store[diag_type].last_dld_error.error_number = error_number;
    f_dld_diag_store[diag_type].last_dld_error.error_count++;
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

void SetDiagnosticStatus(DLD_DIAG_TYPE diag_type,DLD_CURRENT_STATUS current_status)
{
    f_dld_diag_store[diag_type].current_status = current_status;
}

/***************************************************************************
 Function Name  : SetDiagnosticVersion
 Description    : Report downloaded software/boot loader version to download diagnostics
 Pre            : None
 Post           : downloaded software/boot loader version to download diagnostics
 Parameters:    : new_version is the software/boot loader version of the download
 Global Effects : Download diagnostics are updated
 Returns:       : None
 ***************************************************************************/

void SetDiagnosticVersion(DLD_DIAG_TYPE diag_type,USHORT new_version)
{
    f_dld_diag_store[diag_type].new_version = new_version;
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
  DLD_DIAG_TYPE dld_diag_type;

  CreateDate010199(&f_init_date);

  for(dld_diag_type = DLD_DIAG_MRS;dld_diag_type < DLD_DIAG_TYPE_MAX;dld_diag_type++)
  {
      DldError(dld_diag_type,DLD_NO_ERROR);

      f_dld_diag_store[dld_diag_type].last_dld_error.error_level  = DLD_NO_ERROR_LEVEL;
      f_dld_diag_store[dld_diag_type].last_dld_error.error_type   = DLD_NO_ERROR_TYPE;
      strncpy(f_dld_diag_store[dld_diag_type].last_dld_error.error_comment, "Foreground Download", DLD_MAX_ERR_COMMENT);
      f_dld_diag_store[dld_diag_type].last_dld_error.error_count = 0;

      memcpy((void*)&f_dld_diag_store[dld_diag_type].start_time, (void*)&f_init_date, sizeof(struct tm));
      memcpy((void*)&f_dld_diag_store[dld_diag_type].end_time, (void*)&f_init_date, sizeof(struct tm));

      SetDiagnosticStatus(dld_diag_type,DLD_IDLE);
  }
}

/***************************************************************************
 Function Name  : GetDldDiagnostics
 Description    : Get a 'snapshot' of the current download diagnostics
 Pre            : Diagnostics have been initialised
 Post           : Snapshot of current download diagnostics returned
 Parameters:    : dld_diagnostic will contain the download diagnostics
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/

STATUS GetDldDiagnostics(DLD_DIAG_TYPE diag_type,DLD_DIAGNOSTIC *dld_diagnostic)
{
  memcpy((void*)dld_diagnostic, (void*)&f_dld_diag_store[diag_type], sizeof(DLD_DIAGNOSTIC));

  return (OK);
}

STATUS GetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available)
{
    STATUS status = OK;
    DLD_DIAG_TYPE diag_type = DLD_DIAG_MRS;

    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetSoftwareDownloadScheduleInfo", "Entry\n"));

    *is_available = FALSE;

    for (diag_type = DLD_DIAG_MRS; diag_type < DLD_DIAG_TYPE_MAX; diag_type++)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetSoftwareDownloadScheduleInfo",
            "f_dld_diag_store[%d].current_status = %d\n",
            diag_type,f_dld_diag_store[diag_type].current_status ));
        if (f_dld_diag_store[diag_type].current_status == DLD_WAIT_USER)
        {
            *is_available = TRUE;
            *time_to_start = 0;

            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetSoftwareDownloadScheduleInfo",
                "download type = %d is_available = %d time_to_start = %lu \n",
                diag_type, *is_available, *time_to_start));
            break;
        }
    }

    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetSoftwareDownloadScheduleInfo", "Exit\n"));
    return (status);
}

