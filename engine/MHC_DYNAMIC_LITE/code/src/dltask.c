/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  DL Task                                             *
*  File Name           :  dltask.c                                            *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Dynamic lite Task creation and handling events      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#include "dltypes.h"
#include "dltask.h"
#include "dynamiclite.h"

#include "ucos.h"

/* Hack start */
#define APP_EV_SYNC_RETURN (0x12345678)
typedef struct
{
    STATUS status;
} APP_PL_SYNC_RETURN;
/* Hack end */

extern OS_EVENT *task_sync_sem;

static const EVENTHDL *handler_list;

static OS_EVENT *DL_EV_QUEUE;

static ULONG DLTaskStack[DLSTACK_SIZE];

static void *dl_queue[DLQ_SIZE];


static void TaskDL(void *pdata);

void DLTASK_CreateOSTask()
{
    DL_EV_QUEUE = OSQCreate(dl_queue, DLQ_SIZE);

    OSAddTask(TaskDL, DL_TASK_PRIORITY, DLTaskStack, (USHORT)sizeof(DLTaskStack));
}

void DLTASK_SetHandlerList(_in_ const EVENTHDL *h)
{
    handler_list = h;
}

DL_STATUS DLTASK_HandleEvent(_in_ ULONG event, _in_ void *payload)
{
    const EVENTHDL *h;
    DL_STATUS status;

    status = DL_STATUS_NOT_HANDLED; /* default response if no event handler is found */
    if (handler_list)
    {
        h = handler_list;
        while (h->Handler)
        {
            if ((event & h->event_mask) == h->event)  /* found handler */
            {
                status = (*h->Handler)(event, payload);
                if (status == DL_STATUS_CONTINUE)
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

DL_STATUS DLTASK_SendSelfEvent (ULONG event, void *payload, USHORT payload_length)
{
    DL_STATUS status = DL_ERROR;

    if(DL_EV_QUEUE != NULL)
    {
        /* Validate input parameter */
        if ((payload == NULL) || (payload_length > OS_MAX_PAYLOAD_SIZE))
        {
            status = DL_ILLEGAL_PARAMETER;
        }
        /* Try to post event to Application task */
        else
        {
            status = OSQEasyPost (payload,
                                 (UBYTE)payload_length,
                                  DL_EV_QUEUE,
                                  OSGetTaskID(),
                                  0x32,
                                  event);
            /*
                 * OS_NO_ERR and OK are both defined as 0, but are not dependant
                 * on each other, therefore just map OS_NO_ERR to OK and all other
                 * OS_STATUS values to NOT_OK.
                 */
            status = (status == OS_NO_ERR) ? DL_OK: DL_ERROR;
        }
    }
    return status;
}

static void TaskDL(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    STATUS status;
    APP_PL_SYNC_RETURN payload;

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

    OSSemPend(task_sync_sem, 0, &err);

    DL_Init();

    OSSemPost(task_sync_sem);

    for (;;)
    {
        msg = OSQPend(DL_EV_QUEUE, 0, &err);

        if (msg) /* don't try and use a NULL buffer */
        {
            status = DLTASK_HandleEvent(msg->msg_ev, msg->msg_pl);

            if (msg->mailbox)
            {
                payload.status = status;
                OSSyncResponse(&payload, sizeof(payload), msg->mailbox,
                                0x32, 0, APP_EV_SYNC_RETURN, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
        }
    }
}

