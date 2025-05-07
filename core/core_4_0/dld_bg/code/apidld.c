/*****************************************************************************
*  Copyright (c) 1996-99 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : apidld.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : API functionality for download
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   Jun 18 1999 15:17:20  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"
#include "apidld.h"
#include "apidlddg.h"

#include "coretask.h"

#include "dldevent.h"
#include "dldtype.h"
#include "dldstore.h"
#include "dlderror.h"

#define API_DLD_TIMEOUT OS_SECONDS /* 1 sec timeout for DLD/API Interaction */
#define API_POST_RETRIES        (5)

#ifndef CANTATA /* CANTATA cannot handle the ANSI C __DATE__ field */
static const char DownloadRcsId[] =
  "@@Download@ObjectVer@0.1.0@@$PRODUCT@" __DATE__ "@";
#endif /* #ifndef CANTATA */
/***************************************************************************
 Function Name  : APIDownloadAcceptanceRequired
 Description    : Check whether user's acceptance is required for a download
 Pre            : start_dld_info store has been initialised
 Post           : acceptance == TRUE if user's acceptance is required
                             == FALSE otherwise
 Parameters:    : acceptance is a BOOLEAN indicating user acceptance necessary
 Global Effects : None
 Returns:       : STATUS = OK
 ***************************************************************************/

STATUS APIDownloadAcceptanceRequired(BOOLEAN *acceptance)
{
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control = AccessProgramFlowControl();
  *acceptance = ptr_flow_control->ui_accept_dld_enabled;

  return (OK);
}

/***************************************************************************
 Function Name  : APIDownloadAcceptanceGranted
 Description    : Inform the core that permission has been granted
                  for the download by posting a message.
 Pre            : 
 Post           : 
                  
 Parameters:    : 
 Global Effects : 
 Returns:       : STATUS = OK if core informed 
                         = ERROR otherwise
 ***************************************************************************/

STATUS APIDownloadAcceptanceGranted(void)
{
  STATUS status = ERROR;
        
  if (OK == OSQEasyPostDlyLoop(NULL, 0, DLD_EV_QUEUE, APP_TASK, DLD_TASK, 
                               DLD_EV_PERMISSION_GRANTED, OS_MSG_DELAY,
                               API_POST_RETRIES))
  {
    status = OK;
  }

  return (status);
}

/***************************************************************************
 Function Name  : APIGetDownloadDiagnostic
 Description    : Get a 'snapshot' of the current download diagnostics
 Pre            : Diagnostics have been initialised
 Post           : Snapshot of current download diagnostics returned
 Parameters:    : dld_diagnostic will contain the download diagnostics
 Global Effects : None
 Returns:       : OK if diagnostics were available
                  DLD_DIAGNOSTICS_UNAVAILABLE otherwise
 ***************************************************************************/

STATUS APIGetDownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic)
{
  STATUS status;

  status = GetDldDiagnostics(dld_diagnostic, API_DLD_TIMEOUT);

  return (status);
}

BOOLEAN ForegroundDownloadMode(void)
{
  return (FALSE);
}

STATUS APIGetDownloadMode(BOOLEAN *foreground)
{
  *foreground = ForegroundDownloadMode();
  return OK;
}

STATUS APIGetDownloadDeliveryDesc(DELIVERY_DESC *delivery)
{
  return (ERROR);
}

STATUS APISetDownloadDeliveryDesc(DELIVERY_DESC *delivery)
{
  return (ERROR);
}
