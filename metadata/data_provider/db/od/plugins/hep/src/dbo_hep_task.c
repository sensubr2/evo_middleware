/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_HEP
*  File Name         : dbo_hep_task.c
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : Task for the HEP on-demand manager
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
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
#include "system_common.h"
#include "sqlite3.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"

#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "cmdc_hep_api.h"
#include "cmdc_hep_api_common.h"

#include "dp_api.h"
#include "dbo_hep_log.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_hep_task.h"
#include "dbo_cfg.h"

/**
 * variables exposed out-side
 */
SYSTEMITC_API_QUEUE g_dbo_hep_queue_handle;
CMDC_HEP_API_ClientHandle_t g_hep_client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;

/**
 *static function prototypes
 */
static void *DBOHEPTask(void *args);
static SYSTEM_STATUS InitialiseHEPPlugin(void);

/*******************************************************************************
 *
 *  Function Name : InitialiseHEPPlugin
 *  Description   : This function initializes and resgisters with CMDC HEP CLIENT
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if initialized successfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS InitialiseHEPPlugin(void)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Init())
    {
        ret_status = DP_API_STATUS_NOT_OK;
    }
    else if( CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_RegisterClient("DBO_HEP_PLUGIN", &g_hep_client_handle) )
    {
        ret_status = DP_API_STATUS_NOT_OK;
    }

    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBOHEPTask
 *  Description   : This is the function handler for DBO-HEP Task.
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
static void *DBOHEPTask(void *args)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            event;
    size_t            payload_size = 0U;
#else
    uint32_t            event;
    uint32_t            payload_size = 0U;
#endif

    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    DBO_ThreadHandler   handler = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    (void)InitialiseHEPPlugin();
    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&g_dbo_hep_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);
        if (SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&g_dbo_hep_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);
            if (SYSTEMITC_OK == itc_status)
            {
                handler = (DBO_ThreadHandler)event;
                (*handler)(payload);
            }
            else
            {
                DBO_HEP_LOG_ERROR(("SYSTEMITC_API_ReadEvent failed, itc_status = 0x%X",
                                    itc_status));
            }
        }
        else
        {
            DBO_HEP_LOG_ERROR(("SYSTEMITC_API_PendEvent failed, itc_status = 0x%X",
                                itc_status));
        }
    }
    /*lint -save -e527 */
    SYSTEMUTIL_THR_Exit(0);
    /*lint -restore */

    DBO_HEP_LOG_FN_EXIT(NULL);
    return NULL;
}

/*******************************************************************************
 *
 *  Function Name : CreateDBOHEPEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with DBO-HEP Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO-HEP Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
SYSTEM_STATUS CreateDBOHEPEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_Init();
    if (SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_CreateEventQueue(&g_dbo_hep_queue_handle);
        if (SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_HEP_LOG_INFO1(("DBO HEP event Queue created"));
        }
        else
        {
            SYSTEMITC_API_Term();
            DBO_HEP_LOG_FATAL(("SYSTEMITC_API_CreateEventQueue failed, "
                                "itc_status = 0x%X", itc_status));
        }
    }
    else
    {
        DBO_HEP_LOG_FATAL(("SYSTEMITC_API_Init failed, itc_status = 0x%X",
                            itc_status));
    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DestroyDBOHEPEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO-HEP Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-HEP Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
SYSTEM_STATUS DestroyDBOHEPEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_DeleteEventQueue(&g_dbo_hep_queue_handle);
    if (SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_Term();
        if (SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
    }

    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CreateDBOHEPTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO-HEP component. Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY are read from
 *                  DBO_CONFIG_FILE. Absence of this config-file(in /NDS/config)
 *                  or absence of mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO-HEP Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
SYSTEM_STATUS CreateDBOHEPTask(void)
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_THR_Thread_t dbo_hep_thread = SYSTEMUTIL_THR_INITIALIZER;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    sysutil_status = SYSTEMUTIL_THR_Init();
    if (SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&dbo_hep_thread,
                                                                      DBO_CONFIG_FILE,
                                                                      DBO_HEP_TASK_NAME);
        if (SYSTEMUTIL_STATUS_OK == sysutil_status)
        {
            sysutil_status = SYSTEMUTIL_THR_Create(&dbo_hep_thread,
                                                   DBO_HEP_TASK_NAME,
                                                   DBOHEPTask,
                                                   NULL,
                                                   NULL);
            if (SYSTEMUTIL_STATUS_OK == sysutil_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_HEP_LOG_INFO1(("DBO HEP Task created succesfully"));
            }
            else
            {
                SYSTEMUTIL_THR_Term();

                DBO_HEP_LOG_FATAL(("SYSTEMUTIL_THR_Create failed, sysutil_status = 0x%X",
                                    sysutil_status));
            }
        }
        else
        {
            SYSTEMUTIL_THR_Term();

            DBO_HEP_LOG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, "
                                "sysutil_status = 0x%X", sysutil_status));		    
        }
    }
    else
    {
        DBO_HEP_LOG_FATAL(("SYSTEMUTIL_THR_Init failed, sysutil_status = 0x%X",
                            sysutil_status));

    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

