/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_task.c
 *  \brief CMDC On Demand Database Manager module.
 *
 *  Task for the CMDC on-demand manager.
 *  \author Nagarjuna Emani
 *
 */
/**
 * include files
 */
#include "type.h"
#include "stdint.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "sqlite3.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "cmdc_api_pb.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "dp_api.h"
#include "dbo_cmdc_log.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cfg.h"
#include "dbo_cmdc_search.h"


/**
 * variables exposed out-side
 */
SYSTEMITC_API_QUEUE g_dbo_cmdc_queue_handle;


/**
 *static function prototypes
 */
static void *DBOCMDCTask(void *args);


/*******************************************************************************
 *
 *  Function Name : DBOCMDCTask
 *  Description   : This is the function handler for DBO-CMDC Task.
 *  Parameters    : [in]args - Task arguments
 *  Changes       :
 *  Returns       : NULL - always
 *  Note          : This function handler is not 64-bit compliant. This code
 *                  has to be changed when moving to 64-bit platform. Currently
 *                  while reading the event from SYSTEMITC_API_ReadEvent()
 *                  we are directly reading eventHandler instead of event
 *                  in-order to avoid event to eventHandler lookup/indexing.
 *                  event being ULONG, eventHandler being function pointer whose
 *                  size varies for 32-bit/64-bit will cause some problems.
 *                  on 32-bit platform, event and eventHandler both being ULONG
 *                  there were no side-affects even if we read eventHandler
 *                  in the place of event.
 *
 ******************************************************************************/
static void *DBOCMDCTask(void *args)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t			event;
    size_t            payload_size = 0U;
#else
    uint32_t            event;
    uint32_t            payload_size = 0U;
#endif
    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    DBO_ThreadHandler   handler = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_UNUSED_VARIABLE(args);

#ifdef ENABLE_CMDC_SUPPORT
    int_status = DBO_CMDC_RegisterWithCMDC();
    if(DP_API_STATUS_OK == int_status)
    {
        DBO_CMDC_CreateSearchPropertyCollection();
        DBO_CMDC_CreateGridPropertyCollection();
    }
#endif

    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&g_dbo_cmdc_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&g_dbo_cmdc_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);
            if(SYSTEMITC_OK == itc_status)
            {
                handler = (DBO_ThreadHandler)event;
                (*handler)(payload);
            }
            else
            {
                DBO_CMDC_LOG_ERROR(("SYSTEMITC_API_ReadEvent failed, itc_status = 0x%X",
                                    itc_status));
            }
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("SYSTEMITC_API_PendEvent failed, itc_status = 0x%X",
                                itc_status));
        }
    }

    /*lint -save -e527 */
    SYSTEMUTIL_THR_Exit(0);
    /*lint -restore */

    DBO_CMDC_LOG_FN_EXIT(NULL);
    return NULL;
}


/*******************************************************************************
 *
 *  Function Name : CreateDBOCMDCEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with DBO-CMDC Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO-CMDC Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
SYSTEM_STATUS CreateDBOCMDCEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_Init();
    if(SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_CreateEventQueue(&g_dbo_cmdc_queue_handle);
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_CMDC_LOG_INFO1(("DBO CMDC event Queue created"));
        }
        else
        {
            SYSTEMITC_API_Term();

            DBO_CMDC_LOG_FATAL(("SYSTEMITC_API_CreateEventQueue failed, "
                                "itc_status = 0x%X", itc_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_FATAL(("SYSTEMITC_API_Init failed, itc_status = 0x%X",
                            itc_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DestroyDBOCMDCEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO-CMDC Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-CMDC Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
SYSTEM_STATUS DestroyDBOCMDCEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_DeleteEventQueue(&g_dbo_cmdc_queue_handle);
    if(SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_Term();
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateDBOCMDCTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO-CMDC component. Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY are read from
 *                  DBO_CONFIG_FILE. Absence of this config-file(in /NDS/config)
 *                  or absence of mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO-CMDC Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
SYSTEM_STATUS CreateDBOCMDCTask(void)
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_THR_Thread_t dbo_cmdc_thread = SYSTEMUTIL_THR_INITIALIZER;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    sysutil_status = SYSTEMUTIL_THR_Init();
    if(SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&dbo_cmdc_thread,
                                                                      DBO_CONFIG_FILE,
                                                                      DBO_CMDC_TASK_NAME);
        if(SYSTEMUTIL_STATUS_OK == sysutil_status)
        {
            sysutil_status = SYSTEMUTIL_THR_Create(&dbo_cmdc_thread,
                                                   DBO_CMDC_TASK_NAME,
                                                   DBOCMDCTask,
                                                   NULL,
                                                   NULL);
            if(SYSTEMUTIL_STATUS_OK == sysutil_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_CMDC_LOG_INFO1(("DBO CMDC Task created succesfully"));
            }
            else
            {
                SYSTEMUTIL_THR_Term();

                DBO_CMDC_LOG_FATAL(("SYSTEMUTIL_THR_Create failed, sysutil_status = 0x%X",
                                    sysutil_status));
            }
        }
        else
        {
            SYSTEMUTIL_THR_Term();

            DBO_CMDC_LOG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, "
                                "sysutil_status = 0x%X", sysutil_status));
        }
    }
    else
    {
        DBO_CMDC_LOG_FATAL(("SYSTEMUTIL_THR_Init failed, sysutil_status = 0x%X",
                            sysutil_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

