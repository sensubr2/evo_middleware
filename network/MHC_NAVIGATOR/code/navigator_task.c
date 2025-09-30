/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Media Extender Navigator
*  Task/Module Name    : Component Initialisation module
*  File Name           : navigaot_task.c
*  Author              : Chandrashekar D kadlajji
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
/* ANSI includes */
#include <stdio.h>

/*General  Include */
/*#include "ucos.h"*/

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intramodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_port.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_xml.h"
#include "navigator_common.h"
#include "systemutil_thread.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/*
*  ! macro definitons
*
*/
/* CQ1256712: Older navigator task priority was 221 */
#define NAV_TASK_PRIORITY       (231)

#define NAV_TASK_THREAD_NAME    "NAVIGATOR_TASK"

#define NAV_TASK_STACK_SIZE     (16*1024)

#define NAV_MESSAGE_QUEUE_SIZE  (100)

/*
*  ! global variables
*
*/

OS_EVENT *NAV_EV_QUEUE;

/*
*  ! extern variables.
*
*/
extern OS_EVENT *task_sync_sem;

/*
*  ! static variables
*/
/*Review@@ no need for such a big static variable*/
static NAV_ULONG NavigatorStack[NAV_TASK_STACK_SIZE / 4];

static void* nav_queue[NAV_MESSAGE_QUEUE_SIZE];

/*
*  ! Function declarations.
*/

NAV_API_STATUS Navigator_TaskInit(void);

NAV_API_STATUS NAV_ConvertOSToNAVStatus(NAV_USHORT os_err);


/*
*  ! static function declarations.
*/
static void* Navigator_Task( void *pl_data);

/*
*  ! extern functions
*
*/
static NAV_API_STATUS NAV_ThreadCreate(SYSTEMUTIL_THR_Thread_t* nav_thread,
                                        const char* thread_name,
                                        void* (*start_routine) (void* arg),
                                        void* thread_arg);


/****************************************************************************
*
*  Function Name : NAV_ConvertOSToNAVStatus
*
******************************************************************************/
/*!
*  \brief   :
*
*
*  \param[in]   os_err - input OS error
*  \param[out]  none
*  \return      respective Navigator API staus errors.
*
******************************************************************************/
NAV_API_STATUS NAV_ConvertOSToNAVStatus(NAV_USHORT os_err)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    switch (os_err)
    {
        case OS_NO_ERR:

            status = NAV_STATUS_OK;
            break;

        default:

            status = NAV_STATUS_NOT_OK;              /* rest other cases are treated as NOT_OK as of now */
            break;
    }

    return status;
}


/****************************************************************************
*
*  Function Name : Navigator_TaskInit
*
******************************************************************************/
/*!
*  \brief   : This function is the initialisation function for navigator task. Navigator event queue
*                and the Navigator task are created in this function.
*
*
*  \param[in]    void
*  \param[out]  param_bag - unique handle for the param bag created.
*  \return         NAV_STATUS_OK - If succesful in creating the Navigator task.
*                     NAV_STATUS_NOT_OK - if failed to create the navigator task.
*
******************************************************************************/
NAV_API_STATUS Navigator_TaskInit(void)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    SYSTEMUTIL_THR_Thread_t  nav_thread = {0};
    const char* thread_name = NAV_TASK_THREAD_NAME;

    NAV_LOG_DECLARE_FUNCTION("Navigator_TaskInit");
    NAV_LOG_ENTRY();

    /*Review@@ check if we can use system itc instead of this*/
    /*Create the NAV queue*/
    NAV_EV_QUEUE = OSQCreate(nav_queue, NAV_MESSAGE_QUEUE_SIZE);

    /*Create the NAV task*/
    /* Fill thread setting parameters */
    nav_thread.prio = NAV_TASK_PRIORITY;
    nav_thread.stacksize = NAV_TASK_STACK_SIZE;
    nav_thread.stackbase = (uint32_t*)NavigatorStack;
    nav_thread.oThreadId = 0;

    status = NAV_ThreadCreate(&nav_thread, thread_name, Navigator_Task, NULL);
    if(NAV_STATUS_OK != status)
    {
        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,"NAV_ThreadCreate failed with OS status 0x%x",status));
    }

    NAV_LOG_EXIT();
    return status;

}


/****************************************************************************
*
*  Function Name : Navigator_Task
*
******************************************************************************/
/*!
*  \brief   : This function entry point function for Navigator task. All the events to the
*               Navigator task is processed here. Depending the event arrived the respective event
*               handler functions are invoked and executed under Navigator task.
*
*
*  \param[in]    pl_data - Input parameter for the task entry point function
*
*  \return   void
*
******************************************************************************/
static void* Navigator_Task( void *pl_data)
{
    OSMsg *msg;
    NAV_UBYTE err;
    NAV_INT_PAYLOAD *pPayload;
    NAV_PL_SYNC_RETURN sync_ret;
    NAV_BOOL loop_cond = NAV_TRUE;

    NAV_LOG_DECLARE_FUNCTION("Navigator_Task");
    NAV_LOG_ENTRY();

    /* Wait for the task synchronisation semaphore */
    NAV_Lock (task_sync_sem, OS_NO_TIMEOUT, &err);

    NAV_DeviceList_Init();  /*Initialises the DLNA device construct*/

    /* Now return the semaphore back to the system */
    (void)NAV_UnLock(task_sync_sem);

    while(loop_cond)
    {
        msg = OSQPend(NAV_EV_QUEUE, 0, &err);
        if (msg)
        {
            /* handle events if any */
            switch (msg->msg_ev)
            {

                case NAV_EV_NEW_WORK:

                    pPayload = (NAV_INT_PAYLOAD *)msg->msg_pl;

                    sync_ret.status = pPayload->handler(pPayload->type, pPayload->pHandler_param,&(sync_ret.handle));
                    break;

                default:

                    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                   "Navigator_Task unrecognised event= %d ", msg->msg_ev));
                    break;
            }

            if (msg->mailbox)
            {
                 OSSyncResponse(&sync_ret, sizeof(sync_ret), msg->mailbox, NAV_TASK_ID, 0, NAV_EV_SYNC_RETURN, msg->mb_count);
            }
            OSFreeMsgBuffer(msg);
        }
    }
    pl_data = (void *)pl_data;  /*To avoid PC Lint warnings*/

    return NULL; /* This statement shall never be hit */
}


/******************************************************************************
*
*  Function Name : NAV_ThreadCreate
*
******************************************************************************/
/*!
*  \brief   This function is used to create Navigator Thread using Systemutil interfaces
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - Thread creation is successful
*                  - NAV_STATUS_NOT_OK - Thread creation failed
*
******************************************************************************/
static NAV_API_STATUS NAV_ThreadCreate(SYSTEMUTIL_THR_Thread_t* nav_thread, const char* thread_name,
                                       void* (*start_routine) (void* arg), void* thread_arg)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_ThreadCreate");
    sys_status = SYSTEMUTIL_THR_Create(nav_thread, thread_name, start_routine,
                                       thread_arg, NAV_XML_GetContextHandle());
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
       NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,"Thread Creation failed [err:0x%x]", sys_status));
       nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}


