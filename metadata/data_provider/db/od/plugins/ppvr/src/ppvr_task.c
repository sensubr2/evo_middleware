/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : pvr_task.c
*  Author               :
*  Originated           :
*
*  Description          : PVR Interface
*
******************************************************************************/

/* Std includes */
#include "type.h"
#include "stdint.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "sqlite3.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "memman.h"

/* API includes */
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "pcdbif_rmd.h"
#include "memcfg.h"
#include "gsa.h"
#include "gs_common.h"

#include "system_common.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "cmdc_api_common.h"
#include "dbo_cfg.h"

/* PVR includes */
#include "pvr_log.h"
#include "ppvr_if.h"
#include "pvrwrap_ctlg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrnvctlg.h"
#include "pvrxctlg.h"
#include "dvrctlg.h"



/*============================================================================*/
/*=================     Global Defines     ===================================*/
/*============================================================================*/

#define  PPVR_TASK_NAME         "PPVR_TASK"
#define SYSTEMUTIL_THREAD       "SYSTEMUTIL_THREAD"
#define PPVR_TASK_STACKSIZE     "PPVR_TASK_STACKSIZE"
#define PPVR_TASK_PRIO          "PPVR_TASK_PRIO"

/*============================================================================*/
/*=================     Static Variables     =================================*/
/*============================================================================*/

SYSTEMITC_API_QUEUE             g_ppvr_queue_handle;

DBO_PLUGIN_CLASS g_plugin_class_ppvr = {&g_ppvr_queue_handle,
                                           PPVR_StartSearch,
                                           PPVR_RetrieveResults,
                                           PPVR_Destroy,
                                           PPVR_AC_StartSearch,
                                           PPVR_AC_StopSearch,
                                           PPVR_AC_DestroySearch
                                          };

/*============================================================================*/
/*=================     Function Prototype   =================================*/
/*============================================================================*/

static void *PPVR_Task(void *args);

static SYSTEM_STATUS PPVR_Task_Init(void);

static SYSTEM_STATUS PPVR_Task_Create(void);

SYSTEM_STATUS PVRTASK_PostEvent(
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size);

/*============================================================================*/
/*=================     Function Prototype   =================================*/
/*============================================================================*/


/******************************************************************************
 *  Function Name : PPVR_Init
 *****************************************************************************/
 /*!
 * @Brief          This API will initialize the PPVR Plugin task.
 *
 * @Params:        void.
 *
 * @return:
 *          DP_API_STATUS_OK        - For success
 *          DP_API_STATUS_NOT_OK    - For any failures.
 *
 *****************************************************************************/
SYSTEM_STATUS PPVR_Init(void)
{
    SYSTEM_STATUS     ret_status  = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PPVR_Init");
    PVR_LOG_FN_ENTRY();

    if(DP_API_STATUS_OK != PPVR_Task_Init())
    {
        PVR_LOG_FATAL(("PPVR_Task_Init Failed"));
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : PVRTASK_PostEvent
 *****************************************************************************/
 /*!
 *  \brief          To post event to PVR Task
 *
 *  \param          args - event, payload and its size
 *
 *  \return         Returns SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS PVRTASK_PostEvent(
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    BOOLEAN notify = TRUE;
    ULONG api = 0;

    switch (event)
    {
        case DP_EVENT_APP_INITIALIZED:
            api = (ULONG) PVR_WRAP_CTLG_Synchronize;
            break;

        default:
            notify = FALSE;
            break;
    }

    if (notify && SYSTEMITC_API_PostEvent(&g_ppvr_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                (uintptr_t)api,
#else
                               (ULONG)api,
#endif
                                payload,
#ifdef ENABLE_LP64_SUPPORT
                                (size_t)payload_size) == SYSTEMITC_OK)
#else
                                payload_size) == SYSTEMITC_OK)
#endif
    {
        sstatus = DP_API_STATUS_OK;
    }

    return sstatus;
}

/******************************************************************************
 *  Function Name : PPVR_Task
 *****************************************************************************/
 /*!
 *  \brief          PVR Task, recieves event from DBO PluginManager and handle
 *                  search functionalities.
 *
 *  \param          args - Task argumnets.
 *
 *  \return         Returns NULL.
 *
 *****************************************************************************/
static void* PPVR_Task(void *args)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t             event;
    size_t                 payload_size = 0U;
#else
    ULONG               event;
    ULONG               payload_size = 0U;
#endif

    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    DBO_ThreadHandler   handler = NULL;

    PVR_DECLARE_FUNCTION("PPVR_Task");
    PVR_LOG_FN_ENTRY();

    while(true)
    {
        itc_status = SYSTEMITC_API_PendEvent(&g_ppvr_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&g_ppvr_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                 &event,
                                                 payload,
                                                 &payload_size);
#else
                                                 (uint32_t *)&event,
                                                 payload,
                                                 (uint32_t *)&payload_size);
#endif

            if(SYSTEMITC_OK == itc_status)
            {
                PVR_LOG_INFO1(("PPVR_Task Got an event from dbo manager"));
                handler = (DBO_ThreadHandler)event;
                (*handler)(payload);
            }
            else
            {
                PVR_LOG_FATAL(("SYSTEMITC_API_ReadEvent failed, itc_status = 0x%X",
                                   itc_status));
            }
        }
        else
        {
            PVR_LOG_FATAL(("SYSTEMITC_API_PendEvent failed, itc_status = 0x%X",
                               itc_status));
        }
    }

    SYSTEMUTIL_THR_Exit(0);

    PVR_LOG_FN_EXIT(NULL);
    return NULL;
}


/******************************************************************************
 *  Function Name : PPVR_Task_Create
 *****************************************************************************/
 /*!
 *  \brief      Creates PPVR Task.
 *
 *  \param      void
 *
 *  \return     DP_API_STATUS_OK if task successfully created DP_API_STATUS_NOT_OK otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPVR_Task_Create(void)
{
    SYSTEM_STATUS               ret_status  = DP_API_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t     ppvr_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSTEM_STATUS               sysutil_status = SYSTEMUTIL_STATUS_FAILED;

    PVR_DECLARE_FUNCTION("PPVR_Task_Create");
    PVR_LOG_FN_ENTRY();

    sysutil_status = SYSTEMUTIL_THR_Init();

    if(SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&ppvr_thread,
                                                                      DBO_CONFIG_FILE,
                                                                      PPVR_TASK_NAME
                                                                     );
        if(SYSTEMUTIL_STATUS_OK == sysutil_status)
        {
            sysutil_status = SYSTEMUTIL_THR_Create(&ppvr_thread,
                                                   PPVR_TASK_NAME,
                                                   PPVR_Task,
                                                   NULL,
                                                   NULL);
            if(SYSTEMUTIL_STATUS_OK == sysutil_status)
            {
                ret_status = DP_API_STATUS_OK;
                PVR_LOG_INFO1(("PPVR Task created succesfully"));
            }
            else
            {
                PVR_LOG_FATAL(("SYSTEMUTIL_THR_Create failed, sysutil_status = 0x%X",
                                    sysutil_status));
            }
        }
        else
        {
            PVR_LOG_INFO1(("PPVR Task not created status[%x] OH GOD !!!!!!!!!!!!!",(sysutil_status&0xFFF)));
            ret_status = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        ret_status = DP_API_STATUS_NOT_OK;
        PVR_LOG_FATAL(("SYSTEMUTIL_THR_Create failed !!!"));
    }
    PVR_LOG_INFO3(("PPVR_Task Create Exit"));

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : PPVR_Task_Init
 *****************************************************************************/
 /*!
 *  \brief          Initializtion of PVR task.
 *
 *  \param          void
 *
 *  \return         DP_API_STATUS_OK for any success DP_API_STATUS_NOT_OK otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPVR_Task_Init(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PPVR_Task_Init");
    PVR_LOG_FN_ENTRY();

    if(SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&g_ppvr_queue_handle)))
        {
            (void)SYSTEMITC_API_Term();
        }
        else if (PPVR_Task_Create()!= DP_API_STATUS_OK)
        {
            (void)SYSTEMITC_API_DeleteEventQueue(&g_ppvr_queue_handle);
            (void)SYSTEMITC_API_Term();
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_INFO3(("PPVR_Task_Init Exit"));
    PVR_LOG_FN_EXIT(status);
    return status;
}

