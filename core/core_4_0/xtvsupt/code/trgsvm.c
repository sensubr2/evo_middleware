/******************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  trgtask
*  File Name           :  trgsvm.c
*  Author              :  Richard Mckee
*  Originated          :  02/12/03
*
*  Description         :  Event Trigger interface for Service Monitor
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:15:00  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include "trgsvm.h"
#include "trgevent.h"

/******************************************************************************
 *
 *  Function Name : TrgXconnDestroyed
 *  Description   : Called from the Service Monitor task.
 *                  Posts an event to the TRG task to stop monitoring event
 *                  triggers on an xconnection
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 *****************************************************************************/
void TrgXconnDestroyed(XCONNECTION xconnection)
{
    TRG_PL_STOP_MONITORING payload;

    payload.xconnection = xconnection;

    OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       TRG_EV_QUEUE,
                       OSGetTaskID(),
                       TRG_TASK,
                       TRG_EV_STOP_MONITORING, 1, 0);
}


