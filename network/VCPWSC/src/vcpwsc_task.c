/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(Voice command parsing web server)
*  File Name         : vcpwsc_task.c
*  Author            : vasundhara kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "memman.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"

/*Defines*/
#define VCPWSC_DBG(params) //printf("vcpwsc_task.c %d> ", __LINE__); printf params; printf("\n");
#define VALID_VCPWSC_EVENT(event)           ((event > VCPWSC_EV_INVALID) && (event < VCPWSC_EV_MAX))

/* static declarations */
static BOOLEAN IsPayloadValid(PL_VCPWSC_TASK_MSG *msg);
static SYSTEMITC_API_QUEUE f_vcpwsc_ev_queue;

static VCPWSC_EV_HANDLER f_vcpwsc_event_handler[] =
{
    {VCPWSC_EV_SET_SERVER_INFO, VCPWSC_SetServerInfo},
    {VCPWSC_EV_SEND_REQUEST, VCPWSC_SendRequest},
    {VCPWSC_EV_CANCEL_REQUEST, VCPWSC_CancelRequest},
    {VCPWSC_EV_DESTROY_REQUEST, VCPWSC_DestroyRequest},
    {VCPWSC_EV_HTTP_WRITE_CB, VCPWSC_HTTPDataReceived},
    {VCPWSC_EV_HTTP_ASYNC_RESP_CB, VCPWSC_HTTPAsyncCallback},
    {VCPWSC_EV_INVALID,NULL}
};

/*******************************************************************************
 *  Function Name : VCPWSC_CreateQueue
 *  Description   : Creates the VCPWSC Queue
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_NOT_OK/ SYSTEM_STATUS_OK
 ******************************************************************************/
SYSTEM_STATUS VCPWSC_CreateQueue(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMITC_API_Init();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /*Create the event queue for VCPWSC*/
        status = SYSTEMITC_API_CreateEventQueue(&f_vcpwsc_ev_queue);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            SYSTEMITC_API_Term();
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_DestroyQueue
 *  Description   : Destroys the queue created for VCPWSC task
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void VCPWSC_DestroyQueue(void)
{
    /*Destroy the memory pool created for VCPWSC*/
    SYSTEMITC_API_DeleteEventQueue(&f_vcpwsc_ev_queue);

    /*Term memman instance cretaes for VCPWSC*/
    SYSTEMITC_API_Term();
}

/******************************************************************************
 *  Function Name :VCPWSC_PostEvent
 *****************************************************************************/
 /*!
 *  \brief        : Post events to VCPWSC queue.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS VCPWSC_PostEvent(PL_VCPWSC_TASK_MSG *msg)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    VCPWSC_DBG(("VCPWSC_PostEvent: Posting msg for event:%d, payload: 0x%x",
                                                                 msg->event, msg->payload));

    status = SYSTEMITC_API_PostEvent(&f_vcpwsc_ev_queue, (ULONG)msg->event, (void *)msg, sizeof(*msg));
    return status;
}


static BOOLEAN IsPayloadValid(PL_VCPWSC_TASK_MSG *msg)
{
    BOOLEAN is_valid = FALSE;
    switch (msg->event)
    {
        case VCPWSC_EV_SET_SERVER_INFO:
        case VCPWSC_EV_SEND_REQUEST:
        case VCPWSC_EV_CANCEL_REQUEST:
        case VCPWSC_EV_DESTROY_REQUEST:
        case VCPWSC_EV_HTTP_WRITE_CB:
        case VCPWSC_EV_HTTP_ASYNC_RESP_CB:
            if(msg->payload != NULL)
            {
                is_valid = TRUE;
            }
            break;
        default:
            break;
    }
    return is_valid;
}

void *VCPWSC_Task(void *data)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg = {VCPWSC_EV_INVALID, NULL};
    uint32_t read_msg_size = 0;
    VCPWSC_TASK_EVENT event = VCPWSC_EV_INVALID;
    VCPWSC_EV_HANDLER *handler = f_vcpwsc_event_handler;
    UBYTE handler_idx = 0;

    status = VCPWSC_ResponseDListInit();
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        VCPWSC_DBG(("VCPWSC_Task","VCPWSC_ResponseDListInit failed"));
        return NULL;
    }
    status = VCPWSC_InitialiseHTTP();
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        VCPWSC_ResponseDListTerm();
        VCPWSC_DBG(("VCPWSC_Task","VCPWSC_InitialiseHTTP failed"));
        return NULL;
    }
    VCPWSC_SessionInit();

    /*Run the thread pending on the VCPWSC queue*/
    for (;;)
    {
        VCPWSC_DBG(("VCPWSC_Task: Pending on VCPWSC Queue"));
        /*Pend on the vcpwsc queue*/
        status = SYSTEMITC_API_PendEvent(&f_vcpwsc_ev_queue,SYSTEMITC_API_PEND_FOREVER);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            VCPWSC_DBG(("VCPWSC_Task: Received a msg on VCPWSC Queue"));
            /*Initialize the msg structure before reading messages*/
            read_msg_size = sizeof(msg);
            msg.event = VCPWSC_EV_INVALID;
            msg.payload = NULL;
            handler_idx = 0;
            /*Some event received in VCPWSC queue. So read it*/
            status = SYSTEMITC_API_ReadEvent(&f_vcpwsc_ev_queue, (uint32_t *)&event, &msg, &read_msg_size);
        }

        if (SYSTEM_STATUS_IS_OK(status) && VALID_VCPWSC_EVENT(event))
        {
            VCPWSC_DBG(("VCPWSC_Task: Received msg for event:%d", event));
            while ((handler[handler_idx].event != event)&&(handler[handler_idx].event != VCPWSC_EV_INVALID)){handler_idx++;}
            if ((handler[handler_idx].event != VCPWSC_EV_INVALID)&&(IsPayloadValid(&msg)))
            {
                VCPWSC_DBG(("VCPWSC_Task: Found Handler. Calling handler..."));
                handler[handler_idx].event_handler(&msg);
            }
            else
            {
                VCPWSC_DBG(("VCPWSC_Task: No handler found. Ignoring "));
            }
        }
    }
}

