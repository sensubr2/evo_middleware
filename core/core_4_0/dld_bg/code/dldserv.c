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
*  File Name           : dldserv.c
*  Author              : David Cox
*  Originated          : 
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   COXD  $$Date:   Oct 08 1996 09:12:04  $
*
******************************************************************************/

#include "type.h"

#include "apitype.h"

#include "ucos.h"

#include "coretask.h"
#include "svmevent.h"

#include "dldtype.h"
#include "dldstore.h"
#include "dldmpeg.h"
#include "dldserv.h"

/***************************************************************************
 Function Name  : EnableDldService
 Description    : If dld service is disabled post a message to enable it
 Pre            : None
 Post           : dld service enabled
 Parameters:    : None
 Global Effects : dld service enabled
 Returns:       : None
 ***************************************************************************/

STATUS EnableDldService(void)
{
  SVM_PL_ENABLE_DLD_SERVICE start_dld_pl; 
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control  = AccessProgramFlowControl();

  if (!ptr_flow_control->update_task_enabled)
  {
    start_dld_pl.service_id = DOWNLOAD_SERVICE_ID;

    /* Send until success message to DBM task to acquire a CDS section */
    OSQEasyPostDlyLoop(&start_dld_pl, sizeof(SVM_PL_ENABLE_DLD_SERVICE), 
                       SVM_EV_QUEUE, DLD_TASK, SVM_TASK, 
                       SVM_EV_ENABLE_DLD_SERVICE, OS_MSG_DELAY, 0);
    ptr_flow_control->update_task_enabled = TRUE;
  }

  return (DLD_SERVICE_ENABLED);
}

/***************************************************************************
 Function Name  : DisableDldService
 Description    : If dld service is enabled post a message to disable it
 Pre            : None
 Post           : dld service disabled
 Parameters:    : None
 Global Effects : dld service disabled
 Returns:       : None
 ***************************************************************************/

STATUS DisableDldService(void)
{
  SVM_PL_DISABLE_DLD_SERVICE stop_dld_pl; 
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control  = AccessProgramFlowControl();

  if (ptr_flow_control->update_task_enabled)
  {
    stop_dld_pl.service_id = DOWNLOAD_SERVICE_ID;
    OSQEasyPostDlyLoop(&stop_dld_pl, sizeof(SVM_PL_DISABLE_DLD_SERVICE), 
                       SVM_EV_QUEUE, DLD_TASK, SVM_TASK, 
                       SVM_EV_DISABLE_DLD_SERVICE, OS_MSG_DELAY, 0);
    ptr_flow_control->update_task_enabled = FALSE;
  }

  return (DLD_SERVICE_DISABLED);
}
