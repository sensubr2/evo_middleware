/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Search Task / Query Controller
*  File Name                   : mhsi_qc_search_task.c
*  Author                      : LokeshB
*  Originated                  : 17/05/2010
*
*  Description                 : This source file contains the search task
*                                related information.
*
******************************************************************************/
/* ANSI Includes */

/* CMCF Inc */
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_memman.h"
#include "mhsi_log.h"


/**
 * Search Task Management structure
 */
MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

/**
 * Array of mutexes that must be initialised at startup and destroyed at shutdown.
 */
static SYSTEMUTIL_THR_Mutex_t *f_mhsi_qc_res_mgmt_mutexes[] =
{
    &(g_mhsi_qc_resource_mgmt.seg_state_mutex),
    &(g_mhsi_qc_resource_mgmt.crt_slot_mutex),
    &(g_mhsi_qc_resource_mgmt.chk_var_mutex),
    &(g_mhsi_qc_resource_mgmt.list_mutex),
    &(g_mhsi_qc_resource_mgmt.binxml_mutex),
    &(g_mhsi_qc_resource_mgmt.cont_schema_mutex),
    &(g_mhsi_qc_resource_mgmt.grp_schema_mutex),
    &(g_mhsi_qc_resource_mgmt.event_schema_mutex),
    &(g_mhsi_qc_resource_mgmt.grid_cache_mutex),
    &(g_mhsi_qc_resource_mgmt.event_seg_data_mutex),
    &(g_mhsi_qc_resource_mgmt.svc_schema_mutex),
    &(g_mhsi_qc_resource_mgmt.svc_group_schema_mutex),
    NULL
};

/**
 * Local Function Prototypes
 */
static void* MHSI_QC_SearchTask(void *pdata);


/*******************************************************************************
 *  Function Name : MHSI_QC_InitSearchTask
 ******************************************************************************/
 /*!
 *  @brief          This function tries to initialises required resources for
 *                  creating task, like Queues, Semaphores, etc.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_InitSearchTask(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
    uint32_t mutex_index = 0U;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitSearchTask");
    MHSI_QC_LOG_FN_ENTRY();

    if ( g_mhsi_qc_resource_mgmt.init_flag == false )
    {
        do
        {
            g_mhsi_qc_resource_mgmt.init_flag = true;

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                    &(g_mhsi_qc_resource_mgmt.thread_info),
                                                    MHSI_CONFIG_FILE,
                                                    MHSI_SEARCH_TASK_NAME))
            {
                MHSI_QC_LOG_FATAL(("MHSI QC config read failure"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            g_mhsi_qc_resource_mgmt.pstack = MHSI_MemMalloc(
                                                g_mhsi_qc_resource_mgmt.thread_info.stacksize);
            if ( g_mhsi_qc_resource_mgmt.pstack == NULL)
            {
                MHSI_QC_LOG_FATAL(("MHSI QC thread Stack Memory allocation failure"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            sys_status = SYSTEMUTIL_THR_SetStack(&g_mhsi_qc_resource_mgmt.thread_info,
                                                  g_mhsi_qc_resource_mgmt.thread_info.stacksize,
                                                  g_mhsi_qc_resource_mgmt.pstack);

            if (SYSTEMUTIL_STATUS_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI QC Set Stack Failed: %d", sys_status));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Create the context */
            if(SYSTEMUTIL_STATUS_OK !=
                        SYSTEMUTIL_CTX_ContextCreate(&(g_mhsi_qc_resource_mgmt.thread_context),
                                                      MHSI_MallocCallback,
                                                      MHSI_FreeCallback,
                                                      NULL,
                                                      NULL))
            {
                MHSI_QC_LOG_ERROR(("MHSI QC Context creation failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            sys_status = SYSTEMITC_API_CreateEventQueue(&g_mhsi_qc_resource_mgmt.eventq_info);
            if (SYSTEMITC_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI QC Create Queue Failed: %d", sys_status));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            sys_status = SYSTEMUTIL_THR_Create(&(g_mhsi_qc_resource_mgmt.thread_info),
                                                MHSI_SEARCH_TASK_NAME,
                                                MHSI_QC_SearchTask,
                                                NULL,
                                                (g_mhsi_qc_resource_mgmt.thread_context));
            if (SYSTEMUTIL_STATUS_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI QC Create Thread Failed: %d", sys_status));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Initialise all mutexes */
            for (mutex_index = 0U; f_mhsi_qc_res_mgmt_mutexes[mutex_index] != NULL; mutex_index++)
            {
                if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(
                                                  f_mhsi_qc_res_mgmt_mutexes[mutex_index],
                                                  NULL,
                                                  g_mhsi_qc_resource_mgmt.thread_context))
                {
                    MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_MutexInit Failed - f_mhsi_qc_res_mgmt_mutexes[%u]", mutex_index));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
        }while(flag);

        if ( status != MHSI_INT_STATUS_OK )
        {
            g_mhsi_qc_resource_mgmt.init_flag = false;
        }
    }
    else
    {
        MHSI_QC_LOG_INFO1(("MHSI QC Search Already initialized"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_TermSearchTask
 ******************************************************************************/
 /*!
 *  @brief          This function tries to terminate required resources
 *                   like Queues, task,Semaphores, etc.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_TermSearchTask(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
    void *p_thread_return = NULL;
    uint32_t mutex_index = 0U;
    bool flag = false;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TermSearchTask");
    MHSI_QC_LOG_FN_ENTRY();

    if ( g_mhsi_qc_resource_mgmt.init_flag == true )
    {
        do
        {
            /* Try to destory the task. */
#ifdef ENABLE_LP64_SUPPORT
            sys_status = SYSTEMITC_API_PostEvent(&g_mhsi_qc_resource_mgmt.eventq_info,
                                                 (uintptr_t)MHSI_QC_EVENT_TERMINATE,
                                                 NULL,
                                                 0UL );
#else
            sys_status = SYSTEMITC_API_PostEvent(&g_mhsi_qc_resource_mgmt.eventq_info,
                                                 (uint32_t)MHSI_QC_EVENT_TERMINATE,
                                                 NULL,
                                                 0UL );
#endif

            if (SYSTEMITC_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("SYSTEMITC_API_PostEvent Failed %d",
                    sys_status));
                status = MHSI_INT_STATUS_NOT_OK;
                /* no break */
            }

            if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(&g_mhsi_qc_resource_mgmt.thread_info,
                                                             &p_thread_return) )
            {
                MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_Join Failed:"
                                   "QC Thread"));
                status = MHSI_INT_STATUS_NOT_OK;
                /* no break */
            }

            /* Destroy all mutexes */
            for (mutex_index = 0U; f_mhsi_qc_res_mgmt_mutexes[mutex_index] != NULL; mutex_index++)
            {
                if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(
                                                  f_mhsi_qc_res_mgmt_mutexes[mutex_index]))
                {
                    MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_MutexDestroy Failed - f_mhsi_qc_res_mgmt_mutexes[%u]", mutex_index));
                    status = MHSI_INT_STATUS_NOT_OK;
                    /* no break */
                }
            }

            /* Destory the context */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy (
                                         g_mhsi_qc_resource_mgmt.thread_context) )
            {
                MHSI_QC_LOG_ERROR(("Context deletion failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                /* no break */
            }
            /* Free the search task stack */
            MHSI_MemFree( g_mhsi_qc_resource_mgmt.pstack );

        }while(flag);

        /* kill the module irrespective of termination status */
        g_mhsi_qc_resource_mgmt.init_flag = false;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_SearchTask
 ******************************************************************************/
 /*!
 *  @brief          This function is the actual search task that will be run
 *                  forever and monitor for any new jobs.
 *
 *  @param[in]      pdata - input data that is passed while creating task.
 *
 ******************************************************************************/
static void* MHSI_QC_SearchTask(void *pdata)
/******************************************************************************/
{
    MHSI_INT_STATUS     return_status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status = (uint32_t)SYSTEMITC_NOT_OK;
    char payload_buffer[128] = {0};
#ifdef ENABLE_LP64_SUPPORT	
    size_t payload_size = sizeof(payload_buffer);
    uintptr_t event = 0;
#else
    uint32_t payload_size = sizeof(payload_buffer);
    uint32_t event = (uint32_t)0;
#endif
    bool run_flag = true;
    MHSI_QC_NEW_JOB_PAYLOAD *payload = NULL;
    void* l_temp_ptr = payload_buffer;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchTask");
    MHSI_QC_LOG_FN_ENTRY();

    pdata = pdata;
    /**
     * No solution yet in CMC-F - But necessary
     */
    /*OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);*/

    while(run_flag)
    {
        do
        {
            sys_status = SYSTEMITC_API_PendEvent(&g_mhsi_qc_resource_mgmt.eventq_info, SYSTEMITC_API_PEND_FOREVER);

            if (SYSTEMITC_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("SYSTEMITC_API_PendEvent Failed %d",
                    sys_status));
                break;
            }
            sys_status = SYSTEMITC_API_ReadEvent(&g_mhsi_qc_resource_mgmt.eventq_info, &event,
                        payload_buffer, &payload_size);

            if (SYSTEMITC_OK != sys_status)
            {
                MHSI_QC_LOG_FATAL(("SYSTEMITC_API_ReadEvent Failed %d",
                    sys_status));
                break;
            }

            /* handle events if any */
            switch (event)
            {
                case MHSI_QC_EVENT_NEW_JOB:
                    payload = (MHSI_QC_NEW_JOB_PAYLOAD*)l_temp_ptr;
                    (void)payload->job_handler(payload);
                    break;

                case MHSI_QC_EVENT_TERMINATE:
                {
                    sys_status = SYSTEMITC_API_DeleteEventQueue(
                                                &g_mhsi_qc_resource_mgmt.eventq_info);
                    if (SYSTEMITC_OK != sys_status)
                    {
                        MHSI_QC_LOG_FATAL(("Delete Queue Failed: %d", sys_status));
                        return_status = MHSI_INT_STATUS_NOT_OK;
                        /* no break */
                    }
                    run_flag = false;
                }
                    break;

                default:
                    break;
            }
        }while(flag);
    }

    return_status = return_status;

/* MHSI_FS_POSIX_USED should be removed once CMCF has Thread Exit interface  */
#ifdef MHSI_FS_POSIX_USED
    /* kill the task */
    SYSTEMUTIL_THR_Exit((void *)0);
#endif
    MHSI_QC_LOG_FN_EXIT(return_status);
    return NULL;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_PostNewJobToSearchTask
 ******************************************************************************/
 /*!
 *  @brief          This function does the job of posting events to search task.
 *
 *  @param[in]      payload -   user defined payload that is posted, so that at
 *                              the receiver side appropriate action can be
 *                              taken.
 *
 *  @param[in]      payload_size - size of the payload.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PostNewJobToSearchTask(
                                    const MHSI_QC_NEW_JOB_PAYLOAD *payload,
                                    uint32_t payload_size)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = (uint32_t)SYSTEMITC_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PostNewJobToSearchTask");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        sys_status = SYSTEMITC_API_PostEvent(&g_mhsi_qc_resource_mgmt.eventq_info,
                                             (uint32_t)MHSI_QC_EVENT_NEW_JOB,
                                             payload,
                                             payload_size);
        if (SYSTEMITC_OK != sys_status)
        {
            MHSI_QC_LOG_FATAL(("SYSTEMITC_API_PostEvent Failed %d",
                sys_status));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        status = MHSI_INT_STATUS_OK;
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

