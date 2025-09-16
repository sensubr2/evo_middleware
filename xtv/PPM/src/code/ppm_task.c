/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : ppm_task.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

/* API includes */
#include "apitype.h"

#if ((defined FEATURE_REMOTE_BOOKING) || (defined FEATURE_XPUSH))
/* Casm Include*/
#include "apicagen.h"
#endif

#include "ucos.h"
#include "coretask.h"
/* API includes */
#include "apippm.h"
#include "apievent.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_event.h"
#include "ppm_agents.h"
#include "ppm_task.h"
#include "ppm_mem.h"
#include "ppm_request.h"
#include "ppm_timer.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#ifndef PPM_TASK_STACK_SIZE
#define PPM_TASK_STACK_SIZE             (8192U)
#endif /* PPM_TASK_STACK_SIZE */

/* For PDL feature enabled projects, priorities of MSP_Task & PPM_Task is conflicting.
 * So lowering PPM_Task priority from 224 to 225
 */
#define PPM_TASK_PRIORITY               (225U)
#define PPM_MAX_PAYLOAD_SIZE            (SYSTEMITC_API_MAX_PAYLOAD_SIZE)

#define PPM_MAX_EVENT_BASE_HANDLERS     (4U) /* For PPM, XTV Agent, NPVR Agent and MRDVR Agent */


/* Event Base Handler structure */
typedef struct _PPM_EVENT_BASE_HANDLER_INFO
{
    uint32_t                    event_base;
    PPM_EVENT_BASE_HANDLER      handler;
} PPM_EVENT_BASE_HANDLER_INFO;

static PPM_INT_STATUS PPM_EventBaseHandler(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length);

/* @brief : Map enternal event to PPM event */
static bool PPM_Map_ExtEvent(uint32_t                           ext_event,
                             uint32_t                          *ppm_event);

extern SYSTEMUTIL_CTX_Context   g_ppm_sysutil_context;

static SYSTEMITC_API_QUEUE      f_ppm_ev_queue;
static SYSTEMUTIL_THR_Thread_t  f_ppm_task_handle = SYSTEMUTIL_THR_INITIALIZER;


PPM_EVENT_BASE_HANDLER_INFO ppm_ev_base_handler [PPM_MAX_EVENT_BASE_HANDLERS] =
                            {
                                { PPM_EVENT_BASE,               PPM_EventBaseHandler }, /* Register PPM base handler by default */
                                { PPM_LOCAL_AGENT_EVENT_BASE,   NULL },                 /* xtv agent base handler will be registered incase of xtv agent is enabled */
                                { PPM_NPVR_AGENT_EVENT_BASE,    NULL },                 /* NPVR agent base handler will be registered incase of NPVR agent is enabled */
                                { PPM_MRDVR_AGENT_EVENT_BASE,   NULL },                 /* MRDVR agent base handler will be registered incase of MRDVR agent is enabled */
                            };

void* PPM_Task(void *pdata);

/******************************************************************************
*  Function Name : PPM_CreateQueue
******************************************************************************/
/*!
*  \brief         This function will create PPM Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
******************************************************************************/
PPM_INT_STATUS PPM_CreateQueue(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_CreateQueue"));
    PPM_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_Init();

    if (SYSTEMITC_OK != sys_status )
    {
        PPM_LOG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_CreateEventQueue(&f_ppm_ev_queue)))
    {
        PPM_LOG_ERROR(("Queue creation Failed with sys_status = 0x%x", sys_status));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_DestroyQueue
******************************************************************************/
/*!
*  \brief         This function will destroy PPM Queue.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
******************************************************************************/
PPM_INT_STATUS PPM_DestroyQueue(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_DestroyQueue"));
    PPM_LOG_FN_ENTRY();

    sys_status = SYSTEMITC_API_DeleteEventQueue(&f_ppm_ev_queue);

    if (SYSTEMITC_OK != sys_status )
    {
        PPM_LOG_ERROR(("Failed to delete Queue satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_Term()))
    {
        PPM_LOG_ERROR(("SYSTEMITC_API_Term Failed sys_status = 0xs%x", sys_status));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_CreateTask
******************************************************************************/
/*!
*  \brief         This function will create PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_CreateTask(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    void *ppm_task_stack = NULL;

    PPM_DECLARE_FUNCTION(("PPM_CreateTask"));
    PPM_LOG_FN_ENTRY();

    PPM_SecTimer_CreateSemaphore();

    /*  Set task priority */
    sys_status = SYSTEMUTIL_THR_SetPriority(&f_ppm_task_handle, PPM_TASK_PRIORITY);

    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        PPM_LOG_ERROR(("Failed to Set Task priority sys_status 0x%x", sys_status));
    }
    else if (NULL == (ppm_task_stack = PPM_Malloc(PPM_TASK_STACK_SIZE)))
    {
        PPM_LOG_ERROR(("Failed to allocate stack memory"));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_SetStack(&f_ppm_task_handle,
                                                                           PPM_TASK_STACK_SIZE,
                                                                           ppm_task_stack)))
    {
        PPM_LOG_ERROR(("Failed to Set stack sys_status 0x%x", sys_status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_Create(&f_ppm_task_handle,
                                                                         "PPM_TASK",
                                                                         PPM_Task,
                                                                         NULL,
                                                                         g_ppm_sysutil_context)))
    {
        PPM_LOG_ERROR(("Failed to create task sys_status 0x%x", sys_status));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_DestroyTask
******************************************************************************/
/*!
*  \brief         This function will destroy PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_DestroyTask(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
#if 0
    PPM_INT_WORKER_THREAD_PAYLOAD stop_thread;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_DestroyTask"));
    PPM_LOG_FN_ENTRY();

    memset(&stop_thread, 0x0U, sizeof(PPM_INT_WORKER_THREAD_PAYLOAD));

    sys_status = SYSTEMITC_API_PostEvent(&f_ppm_ev_queue,
                                         PPM_EV_STOP_THREAD,
                                         &stop_thread,
                                         sizeof(PPM_INT_WORKER_THREAD_PAYLOAD));

    if (SYSTEMITC_OK != sys_status)
    {
        PPM_LOG_ERROR(("Posting event Failed with sys_status = %d", sys_status));
        int_status = PPM_INT_STATUS_NOT_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
#endif
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_PostEventToPPMTask
*
******************************************************************************/
/*!
*  \brief         This function will post event to PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_PostEventToPPMTask(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PostEventToPPMTask"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_PARAMS(("event 0x%X, payload_length = %d, payload 0x%p",
                    event, payload_length, payload));

#ifdef ENABLE_LP64_SUPPORT
    sys_status =
        SYSTEMITC_API_PostEvent(&f_ppm_ev_queue, (uintptr_t)event, payload,
                                (size_t)payload_length);
#else
    sys_status =
        SYSTEMITC_API_PostEvent(&f_ppm_ev_queue, event, payload,
                                payload_length);
#endif

    if (SYSTEMITC_OK == sys_status)
    {
        int_status = PPM_INT_STATUS_OK;
    }
    else
    {
        PPM_LOG_ERROR(("Posting event Failed with sys_status = %d",
                       sys_status));
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_PostExtEvent
******************************************************************************/
/*!
*  \brief         This function will post an external event to PPM task.
*
*  \param[in]     event     - External event that is to be posted to PPM task.
*  \param[in]     payload   - Payload for the event.
*  \param[in]     pl_length - Payload length.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_PostExtEvent(uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        pl_length)
{
    PPM_INT_STATUS int_status = PPM_API_STATUS_NOT_OK;
    uint32_t ppm_event = 0;

    PPM_DECLARE_FUNCTION(("PPM_PostExtEvent"));
    PPM_LOG_FN_ENTRY();

    if (PPM_Map_ExtEvent(event, &ppm_event))
    {
        PPM_LOG_INFO(("ppm_event = [%d], payload_length = [%d]",
                      ppm_event, pl_length));

        int_status = PPM_PostEventToPPMTask(ppm_event, payload, pl_length);
    }
    else
    {
        PPM_LOG_ERROR(("Unknown Event [0x%x]", event));
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_Task
*
******************************************************************************/
/*!
*  \brief         This function will create PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void* PPM_Task(void *pdata)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
    uint8_t event_payload[PPM_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT	
    size_t payload_size;
    uintptr_t event = 0U;
#else
    uint32_t payload_size;
    uint32_t event = 0U;
#endif
    uint32_t event_base = 0U;
    uint8_t task_flag = 1U;
    uint8_t indx = 0;
#ifndef UNIT_TEST_BUILD
    uint8_t err = 0;
#endif

    PPM_DECLARE_FUNCTION(("PPM_Task"));
    PPM_LOG_FN_ENTRY();

#ifndef UNIT_TEST_BUILD
    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);
#endif
    /* system util Alarm */
    if (SYSTEMALARM_STATUS_OK != SYSTEMALARM_Init())
    {
        PPM_LOG_ERROR(("SYSTEMALARM_Init failed"));
        int_status = PPM_INT_STATUS_NOT_OK;
    }

    /* Start PPM 1 sec Timer */
    if (PPM_INT_STATUS_OK !=
        (int_status |= PPM_SecTimer_Create()))
    {
        PPM_LOG_ERROR(("Sec timer creation failed"));
    }

    if (PPM_INT_STATUS_OK !=
        (int_status |= PPM_InitialiseAgents()))
    {
        PPM_LOG_ERROR(("Internal intialization failed"));
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        /* PPM Initialization failed, exit */
        return NULL;
    }
#ifndef UNIT_TEST_BUILD
    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);
#endif
    /* To Remove warnings */
    (void) pdata;

    while (task_flag)
    {
        sys_status = SYSTEMITC_API_PendEvent(&f_ppm_ev_queue,
                                             SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != sys_status)
        {
            PPM_LOG_ERROR(("Pending on Event Failed. sys_status = 0x%X",
                           sys_status ));

            (void)sleep(2U);
            continue;
        }

        PPM_LOG_INFO(("GOT some EVENT processing it ......"));

        payload_size = PPM_MAX_PAYLOAD_SIZE;

        sys_status = SYSTEMITC_API_ReadEvent(&f_ppm_ev_queue,
                                             &event,
                                             &event_payload,
                                             &payload_size);

        if (SYSTEMITC_OK == sys_status)
        {
            /* Get the event base value */
            event_base = event & 0xFFFFF000;

            for(indx = 0; indx < PPM_MAX_EVENT_BASE_HANDLERS; indx++)
            {
                if (ppm_ev_base_handler[indx].event_base == event_base)
                {
                    if (ppm_ev_base_handler[indx].handler != NULL)
                    {
                        PPM_LOG_INFO(("GOT Valid Handler for EVENT 0x%X", event));
                        ppm_ev_base_handler[indx].handler(event, event_payload,
                                                          payload_size);
                    }
                    else
                    {
                        PPM_LOG_ERROR(("No base Handlers are registered 0x%X", event));
                    }
                    break;
                }
            }
        }
        else
        {
            PPM_LOG_INFO(("Failed to read event sys_status = 0x%X", sys_status));
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return (void*)NULL;
}

/******************************************************************************
*  Function Name : PPM_MAP_ExtEvent
******************************************************************************/
/*!
*  \brief         This function will map enternal event to PPM event.
*
*  \param[in]     ext_event     - External event from UMS and other components.
*  \param[out]    ppm_event     - PPM Event.
*
*  \return        true - event mapping is successfull.
*                 false - failure in mapping event.
*
******************************************************************************/
static bool PPM_Map_ExtEvent(uint32_t                           ext_event,
                             uint32_t                          *ppm_event)
{
    bool is_valid = true;

    PPM_DECLARE_FUNCTION(("PPM_MAP_ExtEvent"));
    PPM_LOG_FN_ENTRY();

    switch(ext_event)
    {
#ifdef FEATURE_UPNP_MEDIASERVER
     case EV_UMS_SRS_ACTION_REQUEST:
        *ppm_event = PPM_LOCAL_AGENT_SRS_BOOKING_EVENT;
        break;

     case EV_UMS_CDS_ACTION_REQUEST:
        *ppm_event = PPM_LOCAL_AGENT_CDS_PLANNER_EVENT;
        break;
#endif

#if ((defined FEATURE_REMOTE_BOOKING) || (defined FEATURE_XPUSH))
     case EV_CA_RAW_DATA_TO_IRD:
        *ppm_event = PPM_LOCAL_AGENT_DATA2IRD_EVENT;
        break;
#endif

#if ((defined(FEATURE_XPUSH) && !defined(FEATURE_TARGETTED_PUSH))) ||defined (DAI_BDL_DELIVERY)
     case EV_NEW_PUSH_CRID:
        *ppm_event = PPM_LOCAL_AGENT_CRID_EVENT;
        break;
#endif
     default:
        is_valid = false;
        break;
    }

    PPM_LOG_INFO(("ext_event = [%d], ppm_event = [%d], is_valid = [%d]",
                  ext_event, *ppm_event, is_valid));

    PPM_LOG_FN_EXIT(is_valid);
    return is_valid;
}

/******************************************************************************
*  Function Name : PPM_EventBaseHandler
******************************************************************************/
/*!
*  \brief         This function will create PPM task.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_EventBaseHandler(
                                uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        payload_length)
{
    PPM_DECLARE_FUNCTION(("PPM_EventBaseHandler"));
    PPM_LOG_FN_ENTRY();

    switch (event)
    {
        case PPM_EVENT_EXECUTE_REQUEST:
            PPM_ExecuteRequestHandler((void *)payload, payload_length);
            break;

        case PPM_EVENT_TIMER_EXPIRED:
            PPM_SecTimer_ExpiryHandler();
            break;

        case PPM_EVENT_CONFLICT:
            PPM_Agent_ExecuteRequestPostConflictCheck((void *)payload,
                                                      payload_length);
            break;

#ifdef MSP_DOESNOT_DO_DELETION_FROM_DP_XCATALOG
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
        case PPM_EVENT_MSP_SESSION_DESTROYED:
            PPM_MSPSessionDestroyedHandler((void *)payload,
                                           payload_length
                                          );
            break;
#endif
#endif

        default:
            break;
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}

/******************************************************************************
*  Function Name : PPM_RegisterEventBaseHandlers
******************************************************************************/
/*!
*  \brief         This function will register PPM event handlers.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_RegisterEventBaseHandlers(
                                     uint32_t               event_base,
                                     PPM_EVENT_BASE_HANDLER handler)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t indx;

    PPM_DECLARE_FUNCTION(("PPM_RegisterEventBaseHandlers"));
    PPM_LOG_FN_ENTRY();

    for (indx = 1; indx < PPM_MAX_EVENT_BASE_HANDLERS; indx++)
    {
        if (ppm_ev_base_handler[indx].event_base == event_base)
        {
            ppm_ev_base_handler[indx].handler =
                handler;
            int_status = PPM_INT_STATUS_OK;
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

