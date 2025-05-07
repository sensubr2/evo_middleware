
/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"

#include "apisvm.h"

#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "ssm_upnp_client.h"
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "memman_api.h"
#include "memman.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "svmdiags.h"
#include "coredbg.h"

/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_log.h"
#include "hnsm_xml.h"

/*TO*/
#define HNSM_TASK_PRIORITY       (232)
/*TO*/ /* MOD */
#ifdef ENABLE_MEDIA_GATEWAY
#define HNSM_TASK_THREAD_NAME    "HNSM_GATEWAY_TASK"
#elif ENABLE_MEDIA_GATEWAY_CLIENT
#define HNSM_TASK_THREAD_NAME   "HNSM_CLIENT_TASK"
#endif

/*TO*/
#define HNSM_TASK_STACK_SIZE     (16*1024)
/*TO*/
#define HNSM_MESSAGE_QUEUE_SIZE  (100)

/*
*  ! global variables
*
*/
OS_EVENT *HNSM_EV_QUEUE;

/*
*  ! extern variables.
*
*/
extern OS_EVENT *task_sync_sem;
extern void HNSMC_ReceiveMessage(ULONG event, void *payload);
extern DIAG_HANDLER_STATUS HnsmDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/*
*  ! static variables
*/
/*TODO*/
//static ULONG HNSMStack[HNSM_TASK_STACK_SIZE / 4];

static void* hnsm_queue[HNSM_MESSAGE_QUEUE_SIZE];

/*
*  ! static function declarations.
*/
static void* HNSM_Task( void *pl_data);

/****************************************************************************
*
*  Function Name : HNSM_TaskInit
*
******************************************************************************/
/*!
*  \brief   : This function is the initialisation function for hnsm task. hnsm event queue
*                and the hnsm task are created in this function.
*
*  \param[in]    void
*  \param[out]  param_bag - unique handle for the param bag created.
*  \return         STATUS_OK - If succesful in creating the hnsm task.
*                     STATUS_NOT_OK - if failed to create the hnsm task.
*
******************************************************************************/
HNSM_INT_STATUS HNSM_TaskInit(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t  hnsm_thread = {0};
    const char* thread_name = HNSM_TASK_THREAD_NAME;

    HNSM_DECLARE_FUNCTION("HNSM_TaskInit");
    HNSM_LOG_FN_ENTRY();

    /*Create the HNSM queue*/
    HNSM_EV_QUEUE = OSQCreate(hnsm_queue, HNSM_MESSAGE_QUEUE_SIZE);

    /*Create the HNSM task  Fill thread setting parameters */
    hnsm_thread.prio = HNSM_TASK_PRIORITY;
    hnsm_thread.stacksize = HNSM_TASK_STACK_SIZE;
    hnsm_thread.stackbase = NULL;
    hnsm_thread.oThreadId = 0;

    sys_status = SYSTEMUTIL_THR_Create(&hnsm_thread, thread_name, HNSM_Task,
                                       NULL, HNSM_Mem_GetContextHandle());


    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
       status = HNSM_INT_STATUS_NOT_OK;
       HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_TaskInit failed!!!!!!!!!!!"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," status  %d", status));
    HNSM_LOG_FN_EXIT();
    return status;

}

/****************************************************************************
*
*  Function Name : HNSM_Task
*
******************************************************************************/
/*!
*  \brief   : This function entry point function for HNSM task. All the events to the
*               hnsm task is processed here. Depending the event arrived the respective event
*               handler functions are invoked and executed under hnsm task.
*
*  \param[in]    pl_data - Input parameter for the task entry point function
*  \return   void
*
******************************************************************************/
static void* HNSM_Task( void *pl_data)
{
    OSMsg *msg;
    UBYTE err;
    ULONG task_event;
    void *payload;
    HNSM_PL_SYNC_RETURN sync_ret;

    HNSM_DECLARE_FUNCTION("HNSM_Task");
    HNSM_LOG_FN_ENTRY() ;


    /* Wait for the task synchronisation semaphore */
    OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

    SVM_RegisterDiagnosticHandler(HnsmDiagHandler);

    /* Now return the semaphore back to the system */
    (void)OSSemPost(task_sync_sem);

    for (; ; )
    {

        msg = OSQPend(HNSM_EV_QUEUE, 0, &err);
        if (msg)
        {
            /* handle events if any */
            task_event = msg->msg_ev;
            payload = msg->msg_pl;
            HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO,"event %d ",task_event));

            if (payload)
            {
#ifdef ENABLE_MEDIA_GATEWAY
                if ((task_event >= HNSM_MSG_RANGE_HNSM_SRV_START) &&
                    (task_event <= HNSM_MSG_RANGE_HNSM_SRV_END))
                   {
                        HNSMS_ReceiveMessage(task_event, payload);
                   }
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
                if ((task_event >= HNSM_MSG_RANGE_HNSM_CLIENT_START) &&
                         (task_event <= HNSM_MSG_RANGE_HNSM_CLIENT_END))
                {
                    HNSMC_ReceiveMessage(task_event, payload);
                }
#endif

                HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO,"Event is posted succesfully"));
            }
            else
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM Payoad is NULL !!!!!!!!!!! "));
            }

            if (msg->mailbox)
            {
                 OSSyncResponse(&sync_ret, sizeof(sync_ret), msg->mailbox, HNSM_TASK_ID, 0, HNSM_EV_SYNC_RETURN, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
        }
        else
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN," No MSG is received !!!!!!!!!!! "));
        }
    }/*End of for */
}

HNSM_INT_STATUS HNSM_SendMessage(HNSM_EVENT event, void *payload, UBYTE payloadsize)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION("HNSM_SendMessage");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO,"HNSM_SendMessage:payload[%p],payloadsize[%d]\n",payload,payloadsize));

    if (HNSM_EV_QUEUE != NULL)
    {
        if(OS_NO_ERR == OSQEasyPost(payload, payloadsize, HNSM_EV_QUEUE,
                                    OSGetTaskID(), HNSM_TASK_ID, event))
        {
            status = HNSM_INT_STATUS_ASYNC;
        }
        else
        {
            status = HNSM_INT_STATUS_POST_FAILED;
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"OSQEasyPost failed!!!!!!!!!!!"));
        }
    }
    else
    {
        status = HNSM_INT_STATUS_NOT_INITIALIZED;
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"OSQEasyPost failed since task is not initialized"));
    }

    HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO," status  %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}


HNSM_INT_STATUS HNSM_SendMessageSync(HNSM_EVENT event, void *payload, UBYTE payloadsize,
                                void* ret_pl, UBYTE ret_pl_size)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    ULONG ret_ev;
    ULONG os_status;

    HNSM_DECLARE_FUNCTION("HNSM_SendMessageSync");
    HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO,"payload[%p],payloadsize[%d], ret_pl[%p], ret_pl_size[%d]",
                payload,
                payloadsize,
                ret_pl,
                ret_pl_size));

    if (HNSM_EV_QUEUE != NULL)
    {
        if(OS_NO_ERR == (os_status = OSQEasyPostSyncTimeout(payload, payloadsize, HNSM_EV_QUEUE,
                                    OSGetTaskID(), HNSM_TASK_ID, event,  &ret_ev,
                                    ret_pl,  ret_pl_size, OS_NO_TIMEOUT)))
        {
            status = HNSM_INT_STATUS_OK;
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"OSQEasyPost failed! status[%d]", os_status));
            status = HNSM_INT_STATUS_POST_FAILED;
        }
    }
    else
    {
        status = HNSM_INT_STATUS_NOT_INITIALIZED;
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"OSQEasyPost failed since task is not initialized"));
    }

    HNSM_LOG_TASK_INFO((HNSM_TRACE_INFO_INFO," status  %d", status));
    return status;
}

