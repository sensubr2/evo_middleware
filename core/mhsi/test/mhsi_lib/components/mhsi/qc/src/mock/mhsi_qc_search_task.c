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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
}

