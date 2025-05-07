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
*  File Name           :  trgpsc.c
*  Author              :  Richard Mckee
*  Originated          :  01/12/03
*
*  Description         :  Event Trigger interface for PSC
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:15:00  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "coredbg.h"

/* Intramodule includes */
#include "trgevent.h"

/******************************************************************************
 * Function Name : XMW_XCONN_EVENT_Monitor
 * Description   : Called from PSC
 *                 Start monitoring for events on the xconnection
 *
 * Parameters    : IN : xconnection  - xconnection to start monitoring on
 *               :
 * Returns       : XSTATUS_OK          on successful completion
 *               : XSTATUS_PARAM_ERROR if one of the parameters was incorrect
 *               : XSTATUS_ERROR       otherwise
 *
 *****************************************************************************/
XSTATUS XMW_XCONN_EVENT_Monitor(XCONNECTION xconnection)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status;
    TRG_PL_START_MONITORING payload;
    TRG_PL_SYNC_RETURN return_payload;
    ULONG return_event;

    payload.xconnection = xconnection;

#ifndef ENABLE_MOCK_FULL_STACK_IBSI
    if (OSQEasyPostSyncTimeout(&payload,
                               sizeof(payload),
                               TRG_EV_QUEUE,
                               OSGetTaskID(),
                               TRG_TASK,
                               TRG_EV_START_MONITORING,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               50) == OK)
    {
        status = return_payload.status;
        if (status == OK)
        {
            xstatus = XSTATUS_OK;
        }
        else
        {
            if (status == ILLEGAL_PARAMETER)
            {
                xstatus = XSTATUS_PARAM_ERROR;
            }
        }
    }
    TRIGGERS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XMW_XCONN_EVENT_Monitor", "xconn %d xstatus %d ",
              xconnection,
              xstatus));
#else
    xstatus = XSTATUS_OK;
#endif

    return (xstatus);
}


