/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appevent.c
*  Author              :  Sukhraj Singh
*  Originated          :
*
*  Description         :  Interfaces for Event handling in case of multiple
*                      :  engines active at the same time (like Overlay
*                      :  Application)
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "apiofs.h"
#include "apiinit.h"
#include "api_ieng.h"
#include "applog.h"

#ifdef _ICC
/* For prototype of debugmessage() */
#include <debug.h>
#endif

#define MAX_HANDLER_STACK_SIZE 2

static STATUS ApplicationEventHandler(ULONG event, void *payload);

static const EVENTHDL app_evnt_hndl[] =
{
    {EV_SYSTEM,         EV_SYSTEM,          ApplicationEventHandler},
    {EV_NONE,           EVENT_MASK_NONE,    NULL}
};

/* This array will be used as stack to maintain the Engine's run handler
   Number of elements in the stack will be equal to the number of Engines active
   at a given point of time */
static EVENTHDL*    fHandlerListStack[MAX_HANDLER_STACK_SIZE];
static SHORT        fTopOfStack = -1;

/*****************************************************************************
*
* Function Name :   ApplicationEventHandler
* Description   :   Called for all aplication events.
*
* Parameters    :   event
*                   payload
*
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS ApplicationEventHandler(ULONG event, void *payload)
{
    const EVENTHDL*     h               =   NULL;
    STATUS              status          =   STATUS_DEFER_DEFAULT;
    SHORT               top             =   fTopOfStack;
    APPMGR_CB_SYSTEM_EVENT_INFO data = {0};
    /* This loop is to navigate through the stack elements (multiple Engine's
       handler list) */
    while(top >= 0)
    {
        h = fHandlerListStack[top];

        if (h)
        {
            /* This loop is to navigate through the list of handlers in a
               particular Engine */
            while (h->Handler)
            {
                if ((event & h->event_mask) == h->event)  /* found handler */
                {
                    status = (*h->Handler)(event, payload);
                    if (status == OK)
                    {
                        if((top >= 1) && ((!((event & EV_KEY_MASK ) == EV_KEY))))
                        {
                            /*if event is system event and its handled by other then default application then
                            update the appengine state  through the call back*/
                            data.event = event;
                            data.payload = payload;
                            APPMGRInvokeOperation(APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO, (void *) &data);
                        }

                        /* Consumed by the handler - Do not pass to any other
                           handler */
                        break;
                    }
                    else if (status == STATUS_DEFER_DEFAULT)
                    {
                        /* Handled by the current Engine's handler, needs to be
                           passed on to other Engine's handler in the stack */
                        break;
                    }
                    else if (status == STATUS_CONTINUE)
                    {
                        /* Handled by the current handler, needs to be passed on
                           to the other handlers in the same Engine also, so
                           continue in the same loop */
                        h++;
                    }
                    else
                    {
                        /* UnExpected status exit from the current handler list */
                        break;
                    }
                }
                else
                {
                    /* It is not the handler for the this event, try next
                       handler */
                    h++;
                }
            }
        }
        if (status == OK)
        {
            /* Event is consumed by the Engine, no need to pass it to
               other Engines in the stack */
            break;
        }

        top--;
    }

    return (status);
}

/*****************************************************************************
*
* Function Name :   APPMGRPushRunHandlerList
* Description   :   Called by HTMLEngine/VMEngine to push the corresponding run
*                   handl;er list into the handler list stack
*
* Parameters    :   EVENTHDL*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRPushRunHandlerList(const EVENTHDL* list)
{
    STATUS status = ERROR;

    if(fTopOfStack >= (MAX_HANDLER_STACK_SIZE - 1))
    {
        /* Maximum event handlers registered */
		APPMGR_ERROR_DBG(("App Manager ERROR :STACK FULL"));
    }
    else
    {
        fTopOfStack++;
        fHandlerListStack[fTopOfStack] = (EVENTHDL*)list;
        status = OK;
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   APPMGRPopRunHandlerList
* Description   :   Called by HTMLEngine/VMEngine to pop the corresponding
*                   run handler lsit
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRPopRunHandlerList(void)
{
    STATUS status=ERROR;

    if(fTopOfStack < 0)
    {
        /* No handlers registered */
		APPMGR_ERROR_DBG(("App Manager ERROR :STACK EMPTY"));
    }
    else
    {
        fHandlerListStack[fTopOfStack] = NULL;
        fTopOfStack--;
        status= OK;
    }
    return(status);
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterEventHandler
* Description   :   Registers the run handler with CORE - One time registration
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterEventHandler(void)
{
    return (APPMGR_SetHandlerList(app_evnt_hndl));
}

