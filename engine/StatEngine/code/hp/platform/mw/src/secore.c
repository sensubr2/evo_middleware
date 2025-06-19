/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  secore.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Core module of SE				  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <string.h>
#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "apiinit.h"
#include "ucos.h"

#include "setypes.h"
#include "setask.h"
#include "seinit.h"
#include "hp.h"
#include "selog.h"

/* Hack start */
#define APP_EV_SYNC_RETURN (0x12345678)
typedef struct
{
    STATUS status;
} APP_PL_SYNC_RETURN;
/* Hack end */

extern OS_EVENT *task_sync_sem;

_PRIVATE_ const SEEVENTHDL *handler_list;

_PRIVATE_ ULONG SeTaskStack[SESTACK_SIZE];

_PRIVATE_ void *se_queue[SEQ_SIZE];

_PRIVATE_ OS_EVENT *SE_EV_QUEUE;

_PRIVATE_ void TaskSE(void *pdata);


_PUBLIC_ int SE_OS_CreateProcess()
{
       SE_ERROR_DBG(("SE_OS_CreateProcess() is called. :) "));
	SE_EV_QUEUE = OSQCreate(se_queue, SEQ_SIZE);
	OSAddTask(TaskSE, SE_TASK_PRIORITY, SeTaskStack, (USHORT)sizeof(SeTaskStack));

	return (0);
}

_PUBLIC_ SESTATUS 
	SEAPI_SetHandlerList(const SEEVENTHDL *h)
	{
	    handler_list = h;
	    return (SESTATUS_OK);
	}

_PUBLIC_ SESTATUS 
    SEAPI_SendSelfEvent (SEULONG event, void *payload, SEUSHORT payload_length)
    {
        SESTATUS status = SESTATUS_ERROR;

        if(SE_EV_QUEUE != NULL)
        {
            /* Validate input parameter */
            if (((payload == NULL)) || (payload_length > OS_MAX_PAYLOAD_SIZE))
            {
                status = SESTATUS_ILLEGAL_PARAMETER;
            }
            /* Try to post event to Application task */
            else
            {
                
                status = OSQEasyPost (payload,
                                     (UBYTE)payload_length,
                                      SE_EV_QUEUE,
                                      OSGetTaskID(),
                                      0x32,
                                      event);    
                /*
                     * OS_NO_ERR and OK are both defined as 0, but are not dependant 
                     * on each other, therefore just map OS_NO_ERR to OK and all other
                     * OS_STATUS values to NOT_OK.
                     */
                status = (status == OS_NO_ERR) ? SESTATUS_OK: SESTATUS_ERROR;
            }
        }
        return status;
    }


_PRIVATE_ void 
    TaskSE(void *pdata)
    {
        OSMsg *msg;
        UBYTE err;
        STATUS status;
        APP_PL_SYNC_RETURN payload;

        SE_ERROR_DBG(("TaskSE() is called. :) ")); 
        /*Remove warnings as parameter pdata is only required for uniform signature*/
        pdata = pdata;

        /* Wait for the task synchronisation semaphore */
        OSSemPend (task_sync_sem, 0,  &err);

        /* SE initialization is being done as part of Aplication Initialization, as SE Task priority is more than AppTask.
            This is done due to non-avilability of free Task priorities lower to Application. Currently Task priority 220  is used
            for SE Task, and 226 for AppTask.
            SEINIT_InitSe() is called in AUTOFAVOURITES_Init(). This has to be moved here, once SE Task gets a lower priority 
            compared to AppTask.
        */
        /* Initialise SE */
        /* SEINIT_InitSe(); */

        /* Now return the semaphore back to the system */
        OSSemPost(task_sync_sem);

        for (;;)
        {
            msg = OSQPend(SE_EV_QUEUE, 0, &err);

            if (msg) /* don't try and use a NULL buffer */
            {
                status = SEAPI_HandleSEEvent(msg->msg_ev, msg->msg_pl);

                if (msg->mailbox)
                {
                    payload.status = status;
                    OSSyncResponse(&payload, sizeof(payload), msg->mailbox, 0x32, 0, APP_EV_SYNC_RETURN, msg->mb_count);
                }

                OSFreeMsgBuffer(msg);
            }
        }
    }

/* Core will call this event from task rutine */
_PUBLIC_ SESTATUS 
    SEAPI_HandleSEEvent(SEULONG event, void *payload)
    {
        const SEEVENTHDL *h;
        SESTATUS status;

        status = SESTATUS_NOT_HANDLED; /* default response if no event handler is found */
        if (handler_list)
        {
            h = handler_list;
            while (h->Handler)
            {
                if ((event & h->event_mask) == h->event)  /* found handler */
                {
                    status = (*h->Handler)(event, payload);
                    if (status == SESTATUS_CONTINUE)
                    {
                        h++;
                        /* continue in loop */
                    }
                    else
                    {
                        break; /* from while loop */
                    }
                }
                else
                {
                    h++; /* try next handler */
                }
            }
        }
        
        return (status);
    }

