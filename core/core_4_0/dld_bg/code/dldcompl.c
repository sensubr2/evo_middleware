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
*  File Name           : dldcompl.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : validate completed download
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   COXD  $$Date:   May 29 1997 14:19:40  $
*
******************************************************************************/

#include "type.h"

#include "hditype.h"

#include "apitype.h"

#include "ucos.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dldcrc.h"
#include "dlddca.h"
#include "dldflash.h"
#include "dldstate.h"
#include "dlderror.h"

#include "dldcompl.h"

extern const DLD_STATE Initial_Dldcompl_State[];
extern const DLD_STATE Validate_Sw_In_Flash[];

static STATUS AcquisitionComplete(void);
static DLD_STATE *InitDldcomplFsm(STATUS *init_event);
static STATUS ValidateDownloadedSoftware(void);
static void CalculateChecksum(UBYTE *addr, ULONG length, ULONG *checksum);
static STATUS ConstructFlashHeader(SUBTABLE_INFO *subtable_info, 
                                   SOFTWARE_DESCRIPTOR *sw_descriptor);

/* Condition            Transition              State           */

const DLD_STATE Initial_Dldcompl_State[] =
{
  {DLD_CODE_ACQUIRED,   AcquisitionComplete, (DLD_STATE *)Validate_Sw_In_Flash},
  {NULL_EVENT,          NULL,                (DLD_STATE *)No_New_State}
};

const DLD_STATE Validate_Sw_In_Flash[] =
{
  {DLD_SW_VALID,        NULL,   (DLD_STATE *)Exiting_State_Machine},
  {DLD_SW_NOT_VALID,    NULL,   (DLD_STATE *)Exiting_State_Machine},
  {NULL_EVENT,          NULL,   (DLD_STATE *)No_New_State}
};

static STATUS AcquisitionComplete(void)
{
  STATUS status;

  status = ValidateDownloadedSoftware();

  return status;
}

static DLD_STATE *InitDldcomplFsm(STATUS *init_event)
{
  *init_event = DLD_CODE_ACQUIRED;
  return ((DLD_STATE *)&Initial_Dldcompl_State[0]);
}

/***************************************************************************
 Function Name  : DownloadComplete
 Description    : 
 Pre            : A download has been completed and is stored in the in-active
                  flash chip.
 Post           : The IRD has been rebooted following validation of the
                  software, or function returns DLD_NOT_COMPLETED.
 Parameters:    :
 Global Effects : Reboots IRD
 Returns:       : DLD_NOT_COMPLETED or reboots IRD.
 ***************************************************************************/

STATUS DownloadComplete(void)
{
  DLD_STATE *init_state;
  STATUS status, init_event;

  init_state = InitDldcomplFsm(&init_event);
  status = TraverseState(init_state, init_event);

  return (status);
}

/***************************************************************************
 Function Name  : ValidateDownloadedSoftware
 Description    : Check that the software descriptor CRC matches the
                  calculated CRC for the downloaded software programmed. 
                  If identical construct the flash header and update the DCA
                  to indicate there is valid code in the inactive flash chip.
 Pre            : A complete software download must be present in the inactive
                  flash chip
 Post           : DCA and Flash header are updated if the software in the 
                  inactive flash chip passes its CRC check.
 Parameters:    : None
 Global Effects : DCA and flash header for the inactive flash chip may have
                  been updated.
 Returns:       : DLD_SW_VALID if valid software downloaded and flash header 
                  was written successfully
                  DLD_SW_NOT_VALID otherwise
 ***************************************************************************/

static STATUS ValidateDownloadedSoftware(void)
{
  STATUS status = DLD_SW_NOT_VALID, pstatus;
  SUBTABLE_INFO *subtable_info;
  SOFTWARE_DESCRIPTOR *sw_descriptor;
  PROGRAM_FLOW_CONTROL *prog_flow_control;
  DTC *ptr_dtc;
  UBYTE *inactive_header_addr;

  subtable_info = AccessSubTable();
  sw_descriptor = AccessSwDesc();
  prog_flow_control = AccessProgramFlowControl();
  ptr_dtc = AccessDtc();

  prog_flow_control->valid_sw_downloaded = FALSE;

  GetFlashWriteAreaAddr(&inactive_header_addr);                        

  if (ValidateCrc((UBYTE *)((ULONG)inactive_header_addr + FLASH_HEADER_LENGTH), 
                  sw_descriptor->size, 
                  sw_descriptor->crc) == TRUE)
  {
    pstatus = ConstructFlashHeader(subtable_info, sw_descriptor);
    if (pstatus == OK)
    {
      prog_flow_control->valid_sw_downloaded = TRUE;
      SetDcaValidInactiveFlash(TRUE);
      SetDcaUserPermissionGranted(FALSE); /* permission granted for one dld */
      ptr_dtc->permission_not_granted = TRUE;/* set new dtc values after dld */
      ptr_dtc->flash_ver.inactive_dld = subtable_info->download_version_id; 
      ptr_dtc->flash_ver.inactive_sw = sw_descriptor->version_id;      
      status = DLD_SW_VALID;
    }
    else
    {
      DldError(DLD_UNRECOVERABLE_ERROR,
               DLD_GENERAL_ERROR,
               DLD_PROGRAM_FLASH_FAILURE,
               "ValidateDownloadedSoftware");
    }
  }
  else
  {
    DldError(DLD_UNRECOVERABLE_ERROR,
             DLD_GENERAL_ERROR,
             DLD_CODE_VERIFICATION_FAILURE,
             "ValidateDownloadedSoftware");
  }

  return (status);
}

static void CalculateChecksum(UBYTE *addr, ULONG length, ULONG *checksum)
{
  ULONG offset;

  *checksum = 0;

  for (offset = 0; offset < length; offset++)
  {
    *checksum += *addr++;
  }
}

/***************************************************************************
 Function Name  : ConstructFlashHeader
 Description    : Construct flash header for inactive flash chip after valid
                  software has been downloaded
 Pre            : Valid software downloaded into the inactive flash chip
 Post           : Flash header for inactive flash chip constructed from
                  download information
 Parameters:    : software_crc is the valid CRC for the downloaded software
 Global Effects : Flash header for the inactive flash chip is altered
 Returns:       : OK if flash header write succeeded
                  NOT_OK if flash header write failed
 ***************************************************************************/

static STATUS ConstructFlashHeader(SUBTABLE_INFO *subtable_info, 
                                   SOFTWARE_DESCRIPTOR *sw_descriptor)
{
  FLASH_HDR flash_header;
  ULONG authorisation;
  STATUS status;
  UBYTE *active_header_addr;
  UBYTE *inactive_header_addr;

  GetFlashMainCodeAddr(&active_header_addr);                        
  GetFlashWriteAreaAddr(&inactive_header_addr);                        

  flash_header.software_version_id = sw_descriptor->version_id;
  flash_header.download_version_id = subtable_info->download_version_id;
  flash_header.init_addr = (LONG)active_header_addr + FLASH_HEADER_LENGTH;
  flash_header.software_crc = sw_descriptor->crc;
  flash_header.software_length = sw_descriptor->size;
  CalculateChecksum((UBYTE *)((ULONG)inactive_header_addr+FLASH_HEADER_LENGTH), 
                    flash_header.software_length,
                    &flash_header.software_checksum);
  flash_header.driver_version = 1; /* in future will be downloaded */

  R_FlashAuthorise(&authorisation);
  status = WriteFlashHeader(&flash_header, authorisation);

  return status;
}
