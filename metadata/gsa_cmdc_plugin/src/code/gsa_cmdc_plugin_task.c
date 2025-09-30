/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Task Interfaces implementation
*  File Name           :
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>
#include "time.h"
#include "unistd.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemstring.h"

/* API includes */
#include "cmdc_api_pb.h"
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal Includes */
#include "gsa_cmdc_plugin.h"
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_cfg.h"
#include "gsa_cmdc_plugin_mem.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* --Task Related defines-- */ 
#define GSA_CMDC_PLUGIN_DIAG_SEG_NAME        "GCPL"
#define GSA_CMDC_PLUGIN_MAX_COMP_NAME_LEN    (4U)
#define GSA_CMDC_PLUGIN_TASK_NAME            "GCPL_TASK"


DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
static uint8_t f_gsa_cmdc_plugin_initcount = 0U;

static SYSTEMUTIL_THR_Thread_t f_gsa_cmdc_plugin_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE     f_gsa_cmdc_plugin_ev_queue;

SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

/* --Task Related-- */

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateTask( void );
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateQueue( void );
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyTask( void );
static int GSA_CMDC_Plugin_PrintMsg(char *msg);
static int GSA_CMDC_Plugin_PrintError(char *msg);


/* Function Definitions */
static int GSA_CMDC_Plugin_PrintMsg(char *msg)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_PrintMsg");

    /* Stops lint complaining about const */
    msg = msg;

    GCPL_DBG_ERROR(("%s", msg));
    GCPL_DBG_EXIT(0);
    return 0;
}

static int GSA_CMDC_Plugin_PrintError(char *msg)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_PrintError");

    /* Stops lint complaining about const */
    msg = msg;

    GCPL_DBG_ERROR(("%s", msg));
    GCPL_DBG_EXIT(0);
    return 0;
}

/*******************************************************************************
*
*    Function Name : GSA_CMDC_Plugin_Init
*    Description   : This function will initialise internal modules and system util
*                    modules required for GSA CMDC Plugin.
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_CMDC_PLUGIN_API_STATUS GSA_CMDC_Plugin_Init(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Init");

    do
    {
        if(f_gsa_cmdc_plugin_initcount != 0)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_OK;
            break;
        }

        sys_status = DIAG_LOG_Init();
        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = DIAG_LOG_RegisterTraceSegment(GSA_CMDC_PLUGIN_DIAG_SEG_NAME,
                                               GSA_CMDC_PLUGIN_MAX_COMP_NAME_LEN,
                                               NULL,
                                               &g_gsa_cmdc_plugin_diagsegId);
        if (DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = DIAG_LOG_FormatTraceSegment(g_gsa_cmdc_plugin_diagsegId, "", "", "%p %t %f@%l");
        if (DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        /* Initialize memory manager */
        int_status = GSA_CMDC_Plugin_MemInit();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_MemInit failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_OUT_OF_MEMORY;
            break;
        }

        sys_status  = SYSTEMUTIL_CTX_ContextCreate(&g_gsa_cmdc_plugin_context,
                                                   GSA_CMDC_Plugin_Malloc,
                                                   GSA_CMDC_Plugin_SYSTEMUTIL_CTX_Free,
                                                   GSA_CMDC_Plugin_PrintMsg,
                                                   GSA_CMDC_Plugin_PrintError);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed status = %d",sys_status));
            break;
        }

        sys_status = SYSTEMLOCATOR_Init();
        if (SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMLOCATOR_Init failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        /*Intialise systemutil dlist*/
        sys_status = SYSTEMUTIL_DLIST_Init();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Init failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        /*Intialise systemstring*/
        sys_status = SYSTEMSTRING_Init();
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMSTRING_Init failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        int_status = GSA_CMDC_Plugin_ReadConfigValues();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_ReadConfigValues failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        int_status = GSA_CMDC_Plugin_MutexInit();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_MutexInit failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        int_status = GSA_CMDC_Plugin_SyncSemInit();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_SyncSemInit failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        /* Create Plugin Queue */
        int_status = GSA_CMDC_Plugin_CreateQueue();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_CreateQueue failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_OUT_OF_MEMORY;
            break;
        }

        /* Start GSA Task */
        int_status = GSA_CMDC_Plugin_CreateTask();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_CreateTask failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

    }while(iterator_flag);

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
        f_gsa_cmdc_plugin_initcount++;
    }

    return status;
}

/*******************************************************************************
*
*    Function Name : GSA_CMDC_Plugin_Term
*    Description   : This function will terminate internal modules and system util
*                    modules required for GSA CMDC Plugin.
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_CMDC_PLUGIN_API_STATUS GSA_CMDC_Plugin_Term(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Term");

    do
    {
        if(f_gsa_cmdc_plugin_initcount > 1)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_OK;
            break;
        }

        int_status = GSA_CMDC_Plugin_DestroyTask();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_DestroyTask failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMITC_API_DeleteEventQueue(&f_gsa_cmdc_plugin_ev_queue);
        if(SYSTEMITC_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        int_status = GSA_CMDC_Plugin_MutexDestroy();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_MutexDestroy failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        int_status = GSA_CMDC_Plugin_SyncSemDestroy();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_SyncSemDestroy failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_NOT_OK;
            break;
        }

        sys_status = SYSTEMUTIL_THR_Term();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_THR_Term failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMITC_API_Term();
        if(SYSTEMITC_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMITC_API_Term failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMSTRING_Term();
        if(SYSTEMSTRING_STATUS_OK!= sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMSTRING_Term failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMUTIL_DLIST_Term();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Term failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if (SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMLOCATOR_Term failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = SYSTEMUTIL_CTX_ContextDestroy(g_gsa_cmdc_plugin_context);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        int_status = GSA_CMDC_Plugin_MemTerm();
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_MemTerm failed"));
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = DIAG_LOG_UnregisterTraceSegment(g_gsa_cmdc_plugin_diagsegId);
        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }

        sys_status = DIAG_LOG_Term();
        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            status = GSA_CMDC_PLUGIN_API_STATUS_FAILED;
            break;
        }
    }while(iterator_flag);

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
        f_gsa_cmdc_plugin_initcount--;
    }

    return status;
}

/**********************************************************************************/

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief       GSA_CMDC_Plugin_CreateQueue()
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateQueue(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateQueue");

    do
    {
        sys_status = SYSTEMITC_API_Init();
        if( SYSTEMITC_OK != sys_status )
        {
            
            GCPL_DBG_ERROR(("SYSTEMITC_Init failed status = %d",sys_status));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            break;
        }

        sys_status = SYSTEMITC_API_CreateEventQueue(&f_gsa_cmdc_plugin_ev_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GCPL_DBG_ERROR(("SYSTEMITC_API_CreateEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            break;
        }
    }while(iterator_flag);

    GCPL_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :  GSA_CMDC_Plugin_CreateTask()
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateTask( void )
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS    sys_status;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateTask");

    do
    {
        /*SYSTEMUTIL THR init*/
        sys_status = SYSTEMUTIL_THR_Init();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(( "SYSTEMUTIL Thread Initialisation Failed with status = %d", sys_status ));
            break;
        }

        sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_gsa_cmdc_plugin_task_handle,
                                                                  GSA_CMDC_PLUGIN_CONFIG_FILE,
                                                                  GSA_CMDC_PLUGIN_TASK_NAME);
        if( SYSTEMUTIL_STATUS_OK != sys_status )
        {
            GCPL_DBG_ERROR(( "SetStack Failed with status = %d", sys_status ));
            break;
        }

        sys_status = SYSTEMUTIL_THR_Create( &f_gsa_cmdc_plugin_task_handle,
                                        "GCPL TASK",
                                        GSA_CMDC_Plugin_Task,
                                        NULL,
                                        g_gsa_cmdc_plugin_context);
        if( SYSTEMUTIL_STATUS_OK != sys_status )
        {
            GCPL_DBG_ERROR(("Creating GCPL Task failed. Status = %d", sys_status ));
            break;
        }

        status = GSA_CMDC_PLUGIN_STATUS_OK;
    }while(iterator_flag);

    GCPL_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name :  GSA_CMDC_Plugin_DestroyTask()
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyTask( void )
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_THR_PAYLOAD stop_thread;
    SYSTEM_STATUS sys_status;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_DestroyTask");

    do
    {
        memset(&stop_thread, 0x0, sizeof(GSA_CMDC_PLUGIN_THR_PAYLOAD));

        sys_status = SYSTEMITC_API_PostEvent( &f_gsa_cmdc_plugin_ev_queue,
                                         GSA_CMDC_PLUGIN_EV_STOP_THREAD,
                                         &stop_thread,
                                         sizeof(GSA_CMDC_PLUGIN_THR_PAYLOAD) );
        if(SYSTEMITC_OK != sys_status)
        {
            status = GSA_CMDC_PLUGIN_STATUS_FAILED;
            break;
        }
        
        /* Please wait for the CMDC PLUGIN to kill the thread to delete the event queue*/
        GSA_CMDC_Plugin_SyncSemWait();
    }while(iterator_flag);

    GCPL_DBG_EXIT(status);

    return status;
}



/*******************************************************************************
*
*    Function Name : GSA_CMDC_Plugin_TaskPostNewWork()
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_TYPE event,
                                                           GSA_CMDC_Plugin_WorkHandler event_handler,
                                                           void *event_payload)
{
    GSA_CMDC_PLUGIN_INT_STATUS ret_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_THR_PAYLOAD new_work;
    SYSTEM_STATUS itc_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_TaskPostNewWork");

    new_work.type = event;
    new_work.handler = event_handler;
    new_work.handler_param = event_payload;

    itc_status = SYSTEMITC_API_PostEvent(&f_gsa_cmdc_plugin_ev_queue,
                                         GSA_CMDC_PLUGIN_EV_NEW_WORK,
                                         &new_work,
                                         sizeof(GSA_CMDC_PLUGIN_THR_PAYLOAD));
    if(SYSTEMITC_OK == itc_status)
    {
        ret_status = GSA_CMDC_PLUGIN_STATUS_OK;
        GCPL_DBG_INFO(("event = %d posted to GSA-CMDC-Plugin task", event));
    }
    else
    {
        GCPL_DBG_ERROR(("SYSTEMITC_API_PostEvent failed with status = 0x%X, event = %d", itc_status, event));
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*    Function Name : GSA_CMDC_Plugin_Task()
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void* GSA_CMDC_Plugin_Task(void *pdata)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    GSA_CMDC_PLUGIN_THR_PAYLOAD payload;
#ifdef ENABLE_LP64_SUPPORT
    size_t payloadsize;
    uintptr_t msg_event;
#else
    uint32_t payloadsize;
    uint32_t msg_event;
#endif /*ENABLE_LP64_SUPPORT*/
    uint32_t task_flag = 1U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Task");

    /*Misra*/
    pdata = pdata;

#ifdef ENABLE_GSA_PURCHASE_HISTORY_SUPPORT
     GSA_HEPC_Plugin_Register();
#endif /* ENABLE_GSA_PURCHASE_HISTORY_SUPPORT */

    GSA_CMDC_Plugin_Register();

    GSA_CMDC_Plugin_CreateGlobalPropertyCollection();

    while(task_flag)
    {
        sys_status = SYSTEMITC_API_PendEvent( &f_gsa_cmdc_plugin_ev_queue,
                                              SYSTEMITC_API_PEND_FOREVER );

        if(SYSTEMITC_OK == sys_status)
        {
            payloadsize = sizeof(GSA_CMDC_PLUGIN_THR_PAYLOAD);

            sys_status = SYSTEMITC_API_ReadEvent( &f_gsa_cmdc_plugin_ev_queue,
                                                  &msg_event,
                                                  &payload,
                                                  &payloadsize );
            if ( SYSTEMITC_OK == sys_status )
            {
                /* handle events if any */
                switch (msg_event)
                {
                    case GSA_CMDC_PLUGIN_EV_NEW_WORK:
                        payload.handler(payload.type, payload.handler_param);
                        break;

                    case GSA_CMDC_PLUGIN_EV_STOP_THREAD:
                        GSA_CMDC_Plugin_UnRegister();
                        task_flag = 0U;
                        break;

                    default:
                        GCPL_DBG_INFO(( "case Default, %d!!!", msg_event));
                        break;
                }
            }
            else
            {
                GCPL_DBG_ERROR(("SYSTEMITC_API_ReadEvent. sys_status = %d", sys_status));
            }
        }
    }

    /* Destroy task waiting on the semphore*/
    GSA_CMDC_Plugin_SyncSemPost();

    status = status;

    GCPL_DBG_EXIT(status);
    return (void*)0;
}

