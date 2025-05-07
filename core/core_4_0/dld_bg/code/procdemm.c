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
*  File Name           : procdemm.c
*  Author              : Mike Ertl
*  Originated          : emm.c
*
*  Description         : process download EMMs
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   jonest  $$Date:   18 Dec 1997 16:11:06  $
*
******************************************************************************/

#include "type.h"

#include "hditype.h"
#include "hdisys.h"

#include "apitype.h"

#include "ucos.h"

#include "coretask.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dlderror.h"
#include "dldflash.h"
#include "dlddca.h"
#include "dldserv.h"

#include "procdemm.h"

#define OS_MAX_TICK_DELAY       (65535)

static STATUS WaitForEmm(void);
static STATUS SwVersionMatch(USHORT version_match);
static void RunNewSoftware(void);

/***************************************************************************
 Function Name  : ProcessEmms
 Description    : Ensure update task is disabled for download si
                  Depending on 'valid_sw_downloaded' the program
                    is in either the state waiting for a switch code emm or
                    waiting for an instruct download Emm.
                  If valid_sw_downloaded==TRUE (a download is waiting in the
                    other flash chip), check the switch Emm store, if there is
                    a switchcode emm there then return SWITCH_CODE_EMM, 
                    otherwise check the instruct download emm store and if one 
                    exists return NEW_START_DLD_EMM.
                  If valid_sw_downloaded==FALSE (task is waiting for dld pmt)
                    check the stores in the opposite order.
                  If both Emm stores are empty pend on download queue for an 
                    Emm message and return with the appropriate status.
 Pre            : None
 Post           : Received a start download Emm message.
 Global Effects : Update task disabled for download si, Emm store(s) updated
 Returns:       : NEW_START_DLD_EMM  or SWITCH_CODE_EMM.
 ***************************************************************************/

STATUS ProcessEmms(void)
{
  STATUS status = NULL_EVENT;
  START_DLD_INFO       *ptr_start_dld_info;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;
  START_EMM_STORE      *ptr_start_emm_store ;
  SWITCH_EMM_STORE     *ptr_switch_emm_store;

  ptr_start_emm_store  = AccessStartEmm();
  ptr_switch_emm_store = AccessSwitchEmm();
  ptr_flow_control     = AccessProgramFlowControl();
  ptr_start_dld_info   = AccessStartDldInfo();

  DisableDldService();

  if (ptr_flow_control->valid_sw_downloaded)
  {

    if (ptr_start_dld_info->sw_on_completion)
    {
      RunNewSoftware();
#ifdef CANTATA
      return (status);
#endif      
    }
    else /* just finished download, check for switch emm first */
    {
      if (ptr_switch_emm_store->exists)
      {
        status = SWITCH_CODE_EMM;
      }
      else 
      {
        if (ptr_start_emm_store->exists)
        {
          StartEmmToStartDld();
          status = NEW_START_DLD_EMM;
        }
      }
    }
  }
  else /* failed dld or no dld processed, check for start emm first */
  {
    if (ptr_start_emm_store->exists)
    {
      StartEmmToStartDld();
      status = NEW_START_DLD_EMM;
    }
    else 
    {
      if (ptr_switch_emm_store->exists)
      {
        status = SWITCH_CODE_EMM;
      }
    }
  }

  if (status == NULL_EVENT) 
  {
    status = WaitForEmm();
  }

  return (status);
}

/***************************************************************************
 Function Name  : WaitForEmm
 Description    : Pend on download queue for either start dld Emm or
                  switch code Emm, store the message once received.
 Pre            :
 Post           :
 Global Effects :
 Returns:       : NEW_START_DLD_EMM or SWITCH_CODE_EMM
 ***************************************************************************/

static STATUS WaitForEmm(void)
{
  STATUS status = NULL_EVENT;
  OSMsg *dld_msg;
  ULONG dld_event;
  void *dld_payload;
  UBYTE err;

  while (status == NULL_EVENT) 
  {
    dld_msg = OSQPend(DLD_EV_QUEUE, NO_OS_TIMEOUT, &err);
    dld_event = dld_msg->msg_ev;
    dld_payload = dld_msg->msg_pl;

    switch (dld_event)     
    {
      case DLD_EV_SWITCH_CODE:
        StoreSwitchEmm((DLD_PL_SWITCH_CODE *)dld_payload);
        status = SWITCH_CODE_EMM;
      break;

      case DLD_EV_INSTRUCT_DLD:
        if (StoreStartEmm((DLD_PL_INSTRUCT_DLD *)dld_payload) == TRUE)
        {
          StartEmmToStartDld();
          status = NEW_START_DLD_EMM;
        }
      break;

      default:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_UNEXPECTED_OS_MESSAGE,
                 "WaitForEmm");
      break;
    }

    OSFreeMsgBuffer(dld_msg);
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessSwitchEmm
 Description    : If the sw version in the switch code Emm matches the 
                  inactive flash chip then update the DCA (NVM) to 
                  switch flash chips and reset the STB. 
                  otherwise process emms.
 Pre            : A switch code Emm has been received and exists in the store.
 Post           : STB may have reset or a new EMM has been received
 Global Effects : STB may have been reset with new software version.
 Returns:       : NEW_START_DLD_EMM or SWITCH_CODE_EMM or does not return.
 ***************************************************************************/

STATUS ProcessSwitchEmm(void)
{
  SWITCH_EMM_STORE *ptr_switch_emm_store;
  STATUS sw_switch;
  STATUS status = NULL_EVENT;

  ptr_switch_emm_store = AccessSwitchEmm();

  if (ptr_switch_emm_store->exists) /* Double check that the store exists */
  {
    sw_switch = SwVersionMatch(ptr_switch_emm_store->emm.new_ird_core_version); 

    switch (sw_switch)
    {
      case MATCHES_ACTIVE_FLASH:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_ALREADY_IN_FLASH,
                 "ProcessSwitchEmm");
        break;

      case MATCHES_INACTIVE_FLASH:
        RunNewSoftware(); /* never returns */
#ifdef CANTATA
        return (status);
#endif      
        break;

      case NO_FLASH_MATCH:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_SWITCH_NO_VERSION,
                 "ProcessSwitchEmm");
        break;

      case NO_INACTIVE_FLASH:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_NO_INACTIVE_CODE,
                 "ProcessSwitchEmm");
        break;

      default:
        DldError(DLD_RECOVERABLE_ERROR,
                 DLD_GENERAL_ERROR,
                 DLD_UNEXPECTED_RETURN,
                 "ProcessSwitchEmm");
        break;
    }
    ptr_switch_emm_store->exists = FALSE; /* Once used clear the store */
  }

  SetDiagnosticStatus(DLD_ABORTED); /* if reaches this point switch failed */
  status = ProcessEmms();

  return (status);
}

/***************************************************************************
 Function Name  : SwVersionMatch
 Description    : Checks the given software version against both flash chip
                  versions.
                  NOTE - Matching the active flash must take priority
 Pre            : Inactive flash contains validated software
 Post           :
 Global Effects : 
 Returns:       : MATCHES_INACTIVE_FLASH, 
                  MATCHES_ACTIVE_FLASH:
                  NO_FLASH_MATCH:
                  NO_INACTIVE_FLASH:
 ***************************************************************************/

static STATUS SwVersionMatch(USHORT version_match)
{
  FLASH_HDR active_flash_hdr;
  FLASH_HDR inactive_flash_hdr;
  STATUS status = NO_FLASH_MATCH; /* Default */
  DTC *ptr_dtc;
  UBYTE *active_header_addr;
  UBYTE *inactive_header_addr;

  GetFlashMainCodeAddr(&active_header_addr);                        
  GetFlashWriteAreaAddr(&inactive_header_addr);                        

  ReadFlashHeader(active_header_addr, &active_flash_hdr);

  if (active_flash_hdr.software_version_id == version_match)
  {
    status = MATCHES_ACTIVE_FLASH;
  }
  else 
  {
    if (ValidateFlash(inactive_header_addr) == FLASH_VALID)
    {
      ReadFlashHeader(inactive_header_addr, &inactive_flash_hdr);

      if (inactive_flash_hdr.software_version_id == version_match)
      {
        status = MATCHES_INACTIVE_FLASH;
      }
      else
      {
        status = NO_FLASH_MATCH;
      }
    }
    else
    {
      SetDcaValidInactiveFlash(FALSE); /* inactive flash is invalid */
      ptr_dtc = AccessDtc();
      ptr_dtc->flash_ver.inactive_dld = INVALID_DLD_VERSION;
      ptr_dtc->flash_ver.inactive_sw = INVALID_SW_VERSION;    
      status = NO_INACTIVE_FLASH;
    }
  }
  return (status);
}

/***************************************************************************
 Function Name  : RunNewSoftware
 Description    : Updates the DCA (NVM) with the other flash chip as active
                  and reset the STB. No version checks done here.
 Pre            :
 Post           :
 Global Effects : Resets STB which then runs new software.
 Returns:       : Does not return.
 ***************************************************************************/

static void RunNewSoftware(void)
{
  SwitchDcaActiveFlash(); /* Update DCA (NVM) with other flash chip as active */
  (void) HDIResetSTB();
#ifndef DLD_MTH
      for (;;)
      {
        /* allow other tasks to run until STB is reset*/
        OSTimeDly((USHORT)OS_MAX_TICK_DELAY); /* sleep as long as possible */
    #ifdef CANTATA
        break;
    #endif /* #ifdef CANTATA */
      }
#endif /* #ifndef DLD_MTH */
}
