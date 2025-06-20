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
*  Project Name        :  System                                              *
*  Task/Module Name    :  engine task                                         *
*  File Name           :  engine_task.c                                       *
*  Author              :  Mei, Frank                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  engine task                                         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.36  $$Author:   dipankard  $$Date:   Jun 04 2007 23:22:48  $*
*                                                                             *
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include <string.h>

#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemutil_common.h"

#include "engtask.h"

#if (defined _DEBUG  || defined WIN32)
#define ENG_TASK_LOG(params)
#define ENG_TASK_ERROR_LOG(params)
#else
#define ENG_TASK_LOG(params)
#define ENG_TASK_ERROR_LOG(params)
#endif

/***************************************************************************/

/* Holds the event - handler callback data */
static ENGINE_EVENT_Clbk f_engine_event_handler_list[ENGINE_EVENT_ID_MAX] = {NULL};

/* Pointer to a Engine queue structure */
static SYSTEMITC_API_QUEUE f_engine_queue;

/* holds the current processing event's payload from engine queue */
static uint8_t f_engine_queue_payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];

static void *ClientTask(void *arg);

/*******************************************************************************
 *
 *  Function Name : ENGTASK_Init
 *  Description   : Method for initalization of Engine Task Called during the start up
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ENGTASK_Init(void)
{
    pthread_t pid;

    SYSTEMITC_API_CreateEventQueue(&f_engine_queue);

    pthread_create(&pid, 0, ClientTask, 0);

    memset(f_engine_queue_payload, 0, SYSTEMITC_API_MAX_PAYLOAD_SIZE);
}


/*******************************************************************************
 *
 *  Function Name : ENGTASK_SendAppEventToEngine
 *  Description   : Method to self post the event to the Engine task queue
 *
 *  Parameters    : IN: event - ENGINE_EVENT_ID value
 *                      callback - ENGINE_EVENT_Clbk function handler to be called
 *                      message - Message payload
 *                      message_len - Message payload length
 *  Changes       :
 *  Returns       : SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER, SYSTEMITC_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS ENGTASK_SendAppEventToEngine(uint32_t event,
                                           ENGINE_EVENT_Clbk callback,
                                           void *message,
                                           USHORT message_len)
{
    if ( (event >= ENGINE_EVENT_ID_MAX) || (callback == NULL) || (message_len == 0) )
    {
        return SYSTEMITC_ERR_PARAMETER;
    }

    if (f_engine_event_handler_list[event] == NULL)
    {
        f_engine_event_handler_list[event] = callback;
    }

#ifdef ENABLE_LP64_SUPPORT
    return SYSTEMITC_API_PostEvent(&f_engine_queue,
                                    (uintptr_t)event,
                                    (uint8_t *)message,
                                    (size_t)message_len);
#else
    return SYSTEMITC_API_PostEvent(&f_engine_queue,
                                    (uint32_t)event,
                                    (uint8_t *)message,
                                    (uint16_t)message_len);
#endif

}


/*******************************************************************************
 *
 *  Function Name : Handle_AppEvents
 *  Description   : This method used to handle application related events
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void Handle_AppEvents(void)
{
    SYSTEM_STATUS ipc_status = SYSTEMITC_OK;
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t event;
    size_t payload_size;
#else
    uint32_t event;
    uint32_t payload_size;
#endif

    while (ipc_status == SYSTEMITC_OK)
    {
        /* wait for event */
        ipc_status = SYSTEMITC_API_PendEvent(&f_engine_queue, SYSTEMITC_API_PEND_FOREVER);

        if (ipc_status == SYSTEMITC_OK)
        {
            /* Read event*/
            payload_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            ipc_status = SYSTEMITC_API_ReadEvent(&f_engine_queue, &event, &f_engine_queue_payload[0], &payload_size);

            if (ipc_status == SYSTEMITC_OK)
            {
                /* call handler */
                if (f_engine_event_handler_list[event])
                {
                    (*f_engine_event_handler_list[event])((void *)f_engine_queue_payload);
                }
                else
                {
                    ENG_TASK_ERROR_LOG(("Handle_AppEvents: handler is NULL"));
                }
            }
            else
            {
                ENG_TASK_ERROR_LOG(("Handle_AppEvents:Failed to read the event queue"));
            }
        }
        else
        {
            ENG_TASK_ERROR_LOG(("Handle_AppEvents:Failed to pend the event queue"));
        }
    }
    ENG_TASK_ERROR_LOG(("Handle_AppEvents:Exit"));
}

/*******************************************************************************
 *
 *  Function Name : ClientTask
 *  Description   : run the engine task
 *
 *  Parameters    : IN: input value to engine task
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void *ClientTask(void *arg)
{
    while (1)
    {
        Handle_AppEvents();

        sleep(10);
    }

    /* To make compiler happy */
    return NULL;
}

