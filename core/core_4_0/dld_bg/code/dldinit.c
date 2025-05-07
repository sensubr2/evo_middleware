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
*  File Name           : dldinit.c
*  Author              : Mike Ertl
*  Originated          : dldset
*
*  Description         : download task initialisation
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   Oct 28 1996 13:16:02  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h" /* dldstore.h includes dld_emm.h which has ucos definitions */

#include "hditype.h"

#include "apitype.h"

#include "coreid.h"
#include "coretask.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dlddca.h"
#include "dldflash.h"
#include "dlderror.h"
#include "dldmpeg.h"

#include "dldinit.h"

/***************************************************************************
 Function Name  : InitDldTask
 Description    : Initialise the download task
 Pre            : Micro-controller initialised
 Post           : dld_config initialised
 Parameters:    : pointer download task configuration
 Global Effects :
 Returns:       : None
 ***************************************************************************/

void InitDldTask(void)
{
  FLASH_HDR active_flash_hdr, inactive_flash_hdr;
  DTC *ptr_dtc;
  START_EMM_STORE      *ptr_start_emm_store ;
  SWITCH_EMM_STORE     *ptr_switch_emm_store;
  BOOLEAN permission_granted;
  UBYTE *active_header_addr;
  UBYTE *inactive_header_addr;

  ptr_dtc              = AccessDtc();
  ptr_start_emm_store  = AccessStartEmm();
  ptr_switch_emm_store = AccessSwitchEmm();

  GetFlashMainCodeAddr(&active_header_addr);                        
  GetFlashWriteAreaAddr(&inactive_header_addr);                        

  ReadFlashHeader(active_header_addr, &active_flash_hdr); 
  ReadFlashHeader(inactive_header_addr, &inactive_flash_hdr);

  /* Info from flash headers */
  ptr_dtc->flash_ver.active_dld      = active_flash_hdr.download_version_id;
  ptr_dtc->flash_ver.inactive_dld    = inactive_flash_hdr.download_version_id;
  ptr_dtc->flash_ver.active_sw       = active_flash_hdr.software_version_id;

  if (ptr_dtc->flash_ver.inactive_dld > MAX_DLD_VERSION) /* Check not invalid */
  { 
    ptr_dtc->flash_ver.inactive_sw     = (USHORT)INVALID_SW_VERSION;
    ptr_dtc->flash_ver.inactive_dld    = (UBYTE)INVALID_DLD_VERSION;
  }
  else 
  {
    ptr_dtc->flash_ver.inactive_sw     = inactive_flash_hdr.software_version_id;
  }

  /* Info from dca */
  GetDcaActiveFlashChip(&ptr_dtc->active_chip); 
  GetDcaUserPermissionGranted(&permission_granted);
  ptr_dtc->permission_not_granted    = (BOOLEAN)(!permission_granted);

  GetIrdType(&ptr_dtc->rx_type);

  ResetProgramFlowControl();               /* Initialise program flow control */

  ptr_start_emm_store->exists  = FALSE;            /* Inititialise EMM stores */
  ptr_switch_emm_store->exists = FALSE;

  /* ptr_dtc->download_timeout          = Filled in by ProcessPMT */
}

/***************************************************************************
 Function Name  : SyncTask
 Description    : Synchronises the download task
 Pre            : Operating System running
 Post           : Task synchronised
 Parameters:    : None
 Global Effects : Semaphore 'task_sync_sem'
 Returns:       : None
 ***************************************************************************/

void SyncTask(void)
{
   UBYTE os_err;

   OSSemPend(task_sync_sem, NO_OS_TIMEOUT, &os_err); 

   if (os_err != OS_NO_ERR)
   {
      DldError(DLD_UNRECOVERABLE_ERROR, 
               DLD_GENERAL_ERROR, 
               DLD_UNEXPECTED_OS_MESSAGE, 
               "SyncTask");
   }

   OSSemPost(task_sync_sem);
}
