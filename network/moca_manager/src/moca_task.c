/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Task
*  File Name         : moca_task.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This File handles the MOCA network events and parameters from EPG
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <poll.h>
#include <string.h>
#include <errno.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* HDI Headers */
#include "type.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Internal Macro Defines */
#define MOCA_POLL_INFINITE                 -1
#define MOCA_MAX_POLL_FD                    2

/* Static function prototypes */
static void MocaHelperTask(void *pdata);

/*******************************************************************************
 *  Function Name : MOCA_TaskInit
 *  Description   : Intialize moca task and sets the moca Init flag.
 *  Parameters    : NONE
 *  Returns       : SYSTEMCONFIG_STATUS_OK : If Moca Task Init is success
 *                  SYSTEMCONFIG_STATUS_NOT_OK : If Moca Task Init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_TaskInit(void)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    OS_STATUS os_error = OS_NO_ERR;
    MOCA_THREAD_PARAMS thread_params={0};
    MOCA_LOG_FN_ENTRY(("MOCA_TaskInit"));

    memset_s((void *)(&thread_params),(rsize_t)sizeof(MOCA_THREAD_PARAMS),
                    0,(rsize_t)sizeof(MOCA_THREAD_PARAMS));

    if(MOCA_STATUS_OK == MOCA_GetMocaThreadParams(&thread_params))
    {
        os_error = OSAddTask(MocaHelperTask, thread_params.task_priority,
                                NULL, thread_params.task_stack_size);
        if (os_error != OS_NO_ERR)
        {
            MOCA_LOG_ERROR(("MOCA_TaskInit Failed: Could not create MocaHelperTask. retval = %d",os_error));
            status = MOCA_STATUS_TASK_INIT_FAILED;
            MOCA_SetHelperState(MOCA_STATUS_TASK_INIT_FAILED);
        }
        else
        {
            MOCA_SetHelperState(MOCA_STATUS_TASK_INIT_SUCCESS);
            status = MOCA_STATUS_TASK_INIT_SUCCESS;
        }
    }
    else
    {
        status = MOCA_STATUS_TASK_INIT_FAILED;
        MOCA_SetHelperState(MOCA_STATUS_TASK_INIT_FAILED);
        MOCA_LOG_FATAL(("MOCA_TaskInit. Failed moca.cfg missing retval = %d",status));
    }
    MOCA_LOG_FN_EXIT(("status:0x%x",status));

    return status;
}

/*******************************************************************************
 *  Function Name : MocaHelperTask
 *  Description   : Moca Task which is responsible for polling events from drivers/EPG.
 *  Parameters    : INPUT: pdata; Task data
 *  Returns       : NONE
 ******************************************************************************/

static void MocaHelperTask(void *pdata)
{
    UBYTE err = 0;
    int32_t rval = 0;
    int32_t polltimer= MOCA_POLL_INFINITE;
    struct pollfd pollfds[MOCA_MAX_POLL_FD];
    MOCA_FD pollParams;


    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);
    OSSemPost(task_sync_sem);
    memset_s((void *)(&pollParams),(rsize_t)sizeof(MOCA_FD),
                                    0,(rsize_t)sizeof(MOCA_FD));

    MOCA_GetPollParams(&pollParams);

    while(1)
    {
        memset_s((void *)&pollfds[0], (rsize_t)sizeof(pollfds), 0, 
                (rsize_t)sizeof(pollfds));

        /* Meant for MOCA events from drivers*/
        pollfds[0].fd = pollParams.moca_event_fd;
        pollfds[0].events = POLLIN ;
        pollfds[0].revents = 0;

        /* Meant for APP FD*/
        pollfds[1].fd = pollParams.moca_read_fifo_fd;
        pollfds[1].events = POLLIN|POLLNVAL;
        pollfds[1].revents = 0;
        rval = poll(pollfds, MOCA_MAX_POLL_FD, polltimer);
        if(rval == MOCA_RETURN_FAILED)
        {
            /* Poll returned error */
            MOCA_LOG_ERROR(("MOCA POLL() returned failure, errno = %d ",errno));
            continue;
        }

        if(pollfds[1].revents & POLLIN)
        {
            MOCA_LOG_INFO(("Recvd MW/EPG Event for MOCA operation"));
            MOCA_AppEventHandler();
        }

        if(pollfds[0].revents & POLLIN)
        {
            MOCA_LOG_INFO(("Recvd xmoca Event for FD:%d",pollParams.moca_event_fd));
            MOCA_XmocaEventHandler(pollParams.moca_event_fd);
        }
    }
}

