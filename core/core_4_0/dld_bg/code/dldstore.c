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
*  File Name           : dldstore.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : access to download stores
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   COXD  $$Date:   Jul 31 1997 11:55:42  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"

#ifdef CANTATA
#include "dldtype.h" /* included for CANTATA */
#endif /* #ifdef CANTATA */
#include "dldmpeg.h"

#include "dldstore.h"

static SOFTWARE_DESCRIPTOR sw_descriptor_store;
static SUBTABLE_INFO subtable_info_store;
static CURRENT_SECTION_INFO current_section_info_store;
static DTC dtc_store;
static START_DLD_INFO start_dld_info_store; 
static PROGRAM_FLOW_CONTROL program_flow_control_store;
static START_EMM_STORE  start_emm_store ;
static SWITCH_EMM_STORE switch_emm_store;

/***************************************************************************
 Function Name	: AccessSwDesc
 Description	: Return a pointer to the software descriptor store to enable
                  reading and writing of data
 Pre         	: None
 Post           : Pointer returned to software descriptor store
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to software descriptor store
 ***************************************************************************/

SOFTWARE_DESCRIPTOR *AccessSwDesc(void)
{
  return (&sw_descriptor_store);
}

/***************************************************************************
 Function Name	: AccessSubTable
 Description	: Return a pointer to the sub table info store to enable
                  reading and writing of data
 Pre         	: None
 Post           : Pointer returned to sub table info store
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to sub table info store
 ***************************************************************************/

SUBTABLE_INFO *AccessSubTable(void)
{
  return (&subtable_info_store);
}

/***************************************************************************
 Function Name	: AccessCurrentSection
 Description	: Return a pointer to the current section info store to enable
                  reading and writing of data
 Pre         	: None
 Post           : Pointer returned to current section info store
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to current section info store
 ***************************************************************************/

CURRENT_SECTION_INFO *AccessCurrentSection(void)
{
  return (&current_section_info_store);
}

/***************************************************************************
 Function Name	: AccessDtc
 Description	: Return a pointer to the DTC store to enable
                  reading and writing of data
 Pre         	: None
 Post           : Pointer returned to DTC store
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to DTC store
 ***************************************************************************/

DTC *AccessDtc(void)
{
  return (&dtc_store);
}


/***************************************************************************
 Function Name	: AccessDldInfo
 Description	: Return a pointer to the download information store to enable
                  reading and writing of data
 Pre         	: None
 Post           : Pointer returned to download information store
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to  download information store
 ***************************************************************************/

START_DLD_INFO *AccessStartDldInfo(void)
{
  return (&start_dld_info_store);
}

/***************************************************************************
 Function Name	: AccessProgramFlowControl
 Description	: Return a pointer to the Program Flow Control store
 Pre         	: None
 Post           : Pointer returned 
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to ProgramFlowControl 
 ***************************************************************************/

PROGRAM_FLOW_CONTROL *AccessProgramFlowControl(void)
{
  return (&program_flow_control_store);
}

/***************************************************************************
 Function Name	: AccessStartEmmStore
 Description	: Return a pointer to the Start Emm store
 Pre         	: None
 Post           : Pointer returned 
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to ProgramFlowControl 
 ***************************************************************************/

START_EMM_STORE  *AccessStartEmm(void)
{
  return (&start_emm_store);
}

/***************************************************************************
 Function Name	: AccessSwitchEmmStore
 Description	: Return a pointer to the Start Emm store
 Pre         	: None
 Post           : Pointer returned 
 Parameters:    : None
 Global Effects : None
 Returns:       : Pointer to ProgramFlowControl 
 ***************************************************************************/

SWITCH_EMM_STORE *AccessSwitchEmm(void)
{
  return (&switch_emm_store);
}

/***************************************************************************
 Function Name	: StoreStartEmm
 Description	: Store start dld emm in start dld emm store
 Pre         	: None
 Post           : start dld emm stored if valid
 Parameters:    : start_payload is start dld emm to be stored
 Global Effects : start dld emm stored if valid
 Returns:       : TRUE if start dld emm was stored (valid), FALSE otherwise
 ***************************************************************************/

BOOLEAN StoreStartEmm(DLD_PL_INSTRUCT_DLD *start_payload)
{
  START_EMM_STORE *ptr_start_emm;
  BOOLEAN start_emm_stored = FALSE;

  ptr_start_emm = AccessStartEmm();
                                        /* check emm is valid before storing */  
  if (start_payload->info.download_version_id <= MAX_DLD_VERSION)
  {
    ptr_start_emm->emm.receiver_id = start_payload->info.receiver_id;
    ptr_start_emm->emm.new_ird_core_version = 
      start_payload->info.new_ird_core_version;
    ptr_start_emm->emm.download_version_id = 
      start_payload->info.download_version_id;

    /* map UBYTEs to BOOLEAN values (UBYTE 0 == FALSE, >0 == TRUE) */
    ptr_start_emm->emm.user_acceptance = 
      (BOOLEAN)((start_payload->info.user_acceptance == 0) ? FALSE : TRUE);
    ptr_start_emm->emm.switch_on_completion = 
      (BOOLEAN)((start_payload->info.switch_on_completion == 0) ? FALSE : TRUE);
    ptr_start_emm->emm.high_priority = 
      (BOOLEAN)((start_payload->info.high_priority == 0) ? FALSE : TRUE);

    start_emm_stored = TRUE;
    ptr_start_emm->exists = TRUE;                /* Ensure only NEW Emms stored */
  }

  return (start_emm_stored);
}

/***************************************************************************
 Function Name	: StoreSwitchEmm
 Description	: Store switch emm in switch emm store
 Pre         	: None
 Post           : switch emm stored
 Parameters:    : switch_payload is switch emm to be stored
 Global Effects : switch emm stored
 Returns:       : TRUE
 ***************************************************************************/

BOOLEAN StoreSwitchEmm(DLD_PL_SWITCH_CODE *switch_payload)
{
  SWITCH_EMM_STORE *ptr_switch_emm;

  ptr_switch_emm = AccessSwitchEmm();
  ptr_switch_emm->exists = TRUE;               /* Ensure only NEW Emms stored */
  ptr_switch_emm->emm = switch_payload->info;

  return (TRUE);
}

/***************************************************************************
 Function Name  : StartEmmToStartDld
 Description    : Copy the contents of the start download emm store into
                  start_dld_info and clear the store.
 Pre            : start emm stored
 Post           : start emm store cleared
 Global Effects : start emm store cleared, start_dld_info initialised
 Returns:       : TRUE if start download emm copied into start_dld_info,
                  FALSE otherwise
 ***************************************************************************/

BOOLEAN StartEmmToStartDld(void)
{
  START_EMM_STORE *ptr_emm;
  START_DLD_INFO  *ptr_info;
  BOOLEAN store_copied = FALSE;

  ptr_emm = AccessStartEmm();
  ptr_info = AccessStartDldInfo();

  if (ptr_emm->exists == TRUE) /* check emm stored */
  {
    ptr_info->dld_version_id = ptr_emm->emm.download_version_id;
    ptr_info->software_version_number = ptr_emm->emm.new_ird_core_version;
    ptr_info->sw_on_completion = ptr_emm->emm.switch_on_completion;
    ptr_info->user_acceptance_required = ptr_emm->emm.user_acceptance;
    ptr_info->high_priority = ptr_emm->emm.high_priority;

    store_copied = TRUE;
    ptr_emm->exists = FALSE; /* Once used, clear the store */
  }

  return (store_copied);
}

/***************************************************************************
 Function Name	: ResetCurrentSection
 Description	: Reset current section values
 Pre         	: None
 Post           : Current section values reset
 Parameters:    : None
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void ResetCurrentSection(void)
{
  CURRENT_SECTION_INFO *ptr_current_section;

  ptr_current_section = AccessCurrentSection();

  ptr_current_section->cdt_subtable_id = 0;
  ptr_current_section->section_num = 0;
  ptr_current_section->last_section_number = 0;
  ptr_current_section->number_attempts = 0;
}

/***************************************************************************
 Function Name	: ResetProgramFlowControl
 Description	: Reset Program Flow Control store values
 Pre         	: None
 Post           : Program Flow Control values reset
 Parameters:    : None
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void ResetProgramFlowControl(void)
{
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control     = AccessProgramFlowControl();

  ptr_flow_control->dld_in_progress       = FALSE;
  ptr_flow_control->update_task_enabled   = FALSE;
  ptr_flow_control->valid_sw_downloaded   = FALSE;
  ptr_flow_control->ui_accept_dld_enabled = FALSE;
}
