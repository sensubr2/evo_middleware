/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :SDLM
*  File Name           :sdlm_mhc_task.c
*  Author              :SHIV KEDIA
*  Originated          :19/08/2016
*
*  Description         :This file manages all the SDLM task related activities
*                       Creation of task
*                       Creation Of Event Queue
*                       Posting and Reading the events
*                       Event Handling
*
******************************************************************************/

#include <stdbool.h>
/* CMCF Inc */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

/* General Includes */
#include "type.h"
#include "device.h"
#include "apimhc.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xtvfsapi.h"

#include "ucos.h"
#include "coretask.h"
#include "apisvm.h"
/* SDLM API Includes  */
#include "apisdlm.h"
#include "sam.h"
/* Inter Module */
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_cc_internal.h"
#include "sdlm_memman.h"
#include "sdlm_mhch_if.h"
#include "sdlm_appinfo.h"
#include "sdlm_dbus_init.h"
#include "sdlm_vsCVT.h"
#include "sdlm_sam.h"
#include "sdlm_log.h"
#include "sdlm_module_handler.h"

#ifdef SDLM_FLASH
#include "sdlm_flash.h"
#endif
#include "systemutil_xml.h"
#include "systemutil_json.h"
#include "systemutil_common.h"


/*!
 *  SDLM stack Initialization
 */
void* f_sdlm_task_stack;

/*!
 *  SDLM Thread Initialization
 */

SYSTEMUTIL_THR_Thread_t g_sdlm_thread;
/*!
 *  SDLM stack Queue
 */
SYSTEMUTIL_CTX_Context g_sdlm_thread_context;

/*!
 * \brief  Mutex
 */
SYSTEMUTIL_THR_Mutex_t g_sdlm_cc_file_access_mutex;
SYSTEMUTIL_THR_Mutex_t g_sdlm_cc_mem_calc_mutex;

/*!
 * SDLM Event Queue
 */
SYSTEMITC_API_QUEUE f_sdlm_event_queue;

/*!
 *  SDLM DBUS stack Initialization
 */
void* f_sdlm_dbus_task_stack;

/*!
 *  SDLM DBUS Thread Initialization
 */

SYSTEMUTIL_THR_Thread_t g_sdlm_dbus_thread;
/*!
 *  SDLM DBUS stack Queue
 */
SYSTEMUTIL_CTX_Context g_sdlm_dbus_thread_context;

static SDLM_INT_CLIENT_INFO f_int_client_info[SDLM_INT_MAX_CLIENTS];

/*!
 * Internal Prototypes
 */
static void* SDLM_Task(void *p);
static SDLM_INT_STATUS MHC_SDLM_CLIENT_DbusInit(void);

static void HandleNewClientCreatedEvent(void);
static bool isClientRegistered(void);

static void HandleHDDFormatNotification(void);
static void NotifyVsCVTForAppInfoList(APP_INFO_LIST** list);

#ifdef XTVSER_FEATURE_SAM
static void HandleXtvModeChangedEvent(void *payload);
#endif

/*!
 *  \brief  Check if HDD is ready && cleint is registered ?
 *          If yes proceed with vsCTV notifications to client, by
 *          Consolidating packages from pait & hdd
 */
static void AttemptClientInit(void);

#ifdef SDLM_FLASH
/*!
 *  \brief  Flash partition would be ready on bootup and once
 *          client is registered, proceed with vsCVT notifications to client,
 *          by reading package from flash
 */
static void AttemptFlashFSInit(void);
#endif

/*!
 *  \brief  Create Application Info, to handle hard disk format request
 */
static bool createHDDFormatReqAppInfo(APPLICATION_INFO *app_info, APP_EDITORIAL_NAME *editorial_name);

/******************************************************************************
*  Function Name : SDLM_Task_Create
*****************************************************************************/
/*!
*  \brief          Creation of SDLM Task. This is an client task between MHC and CMAF SDLM service
*
*  \post           SDLM task is created.
*
*****************************************************************************/
SDLM_INT_STATUS SDLM_Task_Create(void)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_OK;
    SDLM_INT_STATUS         return_status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_Task_Create");
    SDLM_LOG_FN_ENTRY();

    if (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                            &g_sdlm_thread,
                                                            SDLM_CONFIG_FILE,
                                                            SDLM_TASK_NAME))
    {
        /* allocate the memory for the stack */
        f_sdlm_task_stack = SDLM_MemMalloc(g_sdlm_thread.stacksize);
        if (f_sdlm_task_stack != NULL)
        {
            /* Assign Stack Base Addr to the Thread Stack Base */
            status = SYSTEMUTIL_THR_SetStack(&g_sdlm_thread,
                                              g_sdlm_thread.stacksize,
                                              f_sdlm_task_stack);

            if (status == SYSTEMUTIL_STATUS_OK)
            {
                /* Create the Thread */
                status = SYSTEMUTIL_THR_Create(&g_sdlm_thread,
                                                SDLM_TASK_NAME,
                                                SDLM_Task,
                                                NULL,
                                                g_sdlm_thread_context);
                if (status == SYSTEMUTIL_STATUS_OK)
                {
                    return_status = SDLM_INT_STATUS_OK;
                }
                else
                {
                    SDLM_LOG_ERROR(("SYSTEMUTIL_THR_Create failed status 0x%X", status));
                    SDLM_MemFree(f_sdlm_task_stack);
                }
            }
            else
            {
                SDLM_LOG_ERROR(("SYSTEMUTIL_THR_SetStack failed status 0x%X", status));
                SDLM_MemFree(f_sdlm_task_stack);
            }
        }
        else
        {
            SDLM_LOG_ERROR(("SDLM_MemMalloc failed f_sdlm_task_stack 0x%X", f_sdlm_task_stack));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed"));
    }

    SDLM_LOG_FN_EXIT(return_status);

    return(return_status);
}


/******************************************************************************
*  Function Name : SDLM_Task_Delete
*****************************************************************************/
/*!
*  \brief          Deletion of SDLM Task
*
*  \post           SDLM task is destroyed.
*
*****************************************************************************/
SDLM_INT_STATUS SDLM_Task_Delete(void)
{
    SDLM_INT_STATUS         status = SDLM_INT_STATUS_NOT_OK;
    void *p_thread_return = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_Task_Delete");
    SDLM_LOG_FN_ENTRY();

    /* Delete the Thread */
    status = SDLM_PostEventToSDLMTask( SDLM_CC_EV_TERMINATE, NULL, 0U);
    if ( status == SDLM_INT_STATUS_OK )
    {
        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(&g_sdlm_thread,
                                                         &p_thread_return) )
        {
            SDLM_LOG_FATAL(("SYSTEMUTIL_THR_Join Failed: CC Thread"));
            status = SDLM_INT_STATUS_NOT_OK;
        }
        else
        {
            SDLM_LOG_INFO(("Thread Joined"));
            status = SDLM_INT_STATUS_OK;
        }
    }
    SDLM_LOG_FN_EXIT(status);
    return(status);
}


/******************************************************************************
*  Function Name : SDLM_PostEventToMhsiTask
*****************************************************************************/
/*!
*  \brief          Handling of Event posting to SDLM task
*
*  \param[in]      event   - event
*  \param[in]      payload - payload data
*  \param[in]      payload_length  - payload length
*
*****************************************************************************/
SDLM_INT_STATUS SDLM_PostEventToSDLMTask(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length)
{
    SYSTEM_STATUS status;
    SDLM_INT_STATUS return_status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_PostEventToSDLMTask");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("event 0x%X, payload_length %d,payload 0x%X",
                      event,
                      payload_length,
                      payload));

    /* Post the event to SDLM Task */
    status = SYSTEMITC_API_PostEvent( &f_sdlm_event_queue,
                                      event,
                                      payload,
                                      payload_length);

    if(status == SYSTEMITC_OK)
    {
        return_status = SDLM_INT_STATUS_OK;
    }
    else
    {
        SDLM_LOG_FATAL(("Posting of event 0x%X to SDLM task failed with status 0x%X",
            event,
            status));
    }

    SDLM_LOG_FN_EXIT(status);

    return(return_status);
}

/******************************************************************************
*  Function Name : SDLM_CreateEventQueue
*****************************************************************************/
/*!
*  \brief          Creating Event Queue for SDLM task
*
*****************************************************************************/
SDLM_INT_STATUS SDLM_CreateEventQueue(void)
{
    SYSTEM_STATUS   status;
    SDLM_INT_STATUS return_status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_CreateEventQueue");
    SDLM_LOG_FN_ENTRY();

    status = SYSTEMITC_API_CreateEventQueue(&f_sdlm_event_queue );
    if (status == SYSTEMITC_OK)
    {
        return_status = SDLM_INT_STATUS_OK;
    }
    else
    {
        SDLM_LOG_ERROR(("Create Queue failed Status 0x%X", status));
    }

    SDLM_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
*  Function Name : SDLM_Task
*****************************************************************************/
/*!
*  \brief          SDLM task to process all the SDLM events.
*
*****************************************************************************/
static void* SDLM_Task(void *p)
{
/*lint -e(550)*/
    SDLM_INT_STATUS     return_status = SDLM_INT_STATUS_OK;
    SYSTEM_STATUS       status;
    static int8_t       event_payload_data[SDLM_MAX_PAYLOAD_SIZE];
    uint32_t            event_int_data = 0;
    int8_t*             event_payload;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            event;
    size_t            payload_length;
#else
    uint32_t            event;
    uint32_t            payload_length;
#endif /*ENABLE_LP64_SUPPORT*/
    uint32_t            index;
    bool                flag = true;
    uint8_t err = 0;

    SDLM_DECLARE_FUNCTION("SDLM_Task");
    SDLM_LOG_FN_ENTRY();

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    /* Iinitializes the internal data structures  of the MHC SDLM Client component.*/

    if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Init()))
    {
        SDLM_LOG_ERROR(("Diag Init failed system_status 0x%X", status));
    }
    else if (DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)SDLM_COMPONENT_NAME_CC,
                                            (uint32_t)strlen((const char*)SDLM_COMPONENT_NAME_CC) + 1,
                                            NULL, &g_sdlm_cc_logging_id)))
    {
        SDLM_LOG_ERROR(("Diag Registration for CC failed system_status 0x%X", status));
    }
    else if (SYSTEMITC_OK != (status = SYSTEMITC_API_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMITC_API_Init Failed system_status 0x%X", status));
    }
    else if (SYSTEMTIME_STATUS_OK != (status = SYSTEMTIME_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMTIME_Init Failed status 0x%X", status));
    }
#ifdef SDLM_ENABLE_SYSTEMALARM
    else if (SYSTEMALARM_STATUS_OK != (status = SYSTEMALARM_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMALARM_Init Failed system_status 0x%X", status));
    }
#endif
    else if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_JSON_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMUTIL_JSON_Init Failed system_status 0x%X", status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_XML_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMUTIL_XML_Init Failed system_status 0x%X", status));
    }
    else if (SDLM_INT_STATUS_OK != SDLM_CFG_ReadConfigValues())
    {
        SDLM_LOG_ERROR(("SDLM_CFG_ReadConfigValues Failed"));
    }
    else if (SDLM_INT_STATUS_OK != SDLM_MHCH_Init())
    {
        SDLM_LOG_ERROR(("SDLM_MHCH_Init  Failed at SDLM_Task:"));
    }
#if !defined(BUILD_UNIT_TEST) && defined(FEATURE_CMAF_2_0)
    else if (SDLM_INT_STATUS_OK != (status = MHC_SDLM_CLIENT_DbusInit()))
    {
        SDLM_LOG_ERROR(("SDLM_MHCH_Init  Failed at MHC_SDLM_CLIENT_DbusInit:"));
    }
#endif
    else if (SDLM_INT_STATUS_OK != SDLM_MHCH_RegisterWaitingRoomStatusHandler())
    {
        SDLM_LOG_ERROR(("SDLM_MHCH_Init  Failed at SDLM_MHCH_RegisterWaitingRoomStatusHandler"));
    }
    else if (SDLM_INT_STATUS_OK != SDLM_Module_Handler_Init())
    {
        SDLM_LOG_ERROR(("SDLM_MHCH_Init  Failed at SDLM_Module_Handler_Init"));
    }
    else
    {
        memset(&f_int_client_info, 0, sizeof(f_int_client_info));
        for(index=0; index < SDLM_INT_MAX_CLIENTS; index++)
        {
            f_int_client_info[index].state = SDLM_CLIENT_STATE_IDLE;
        }
        SDLM_LOG_INFO(("SDLM_MHCH_Init  Sucess at SDLM_Task"));
    }

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    (void) p;

    p = p;

#ifdef XTVSER_FEATURE_SAM
    SDLM_SAM_Init();
#endif


    while (flag)
    {
        event_payload = event_payload_data;
        status = SYSTEMITC_API_PendEvent(&f_sdlm_event_queue, SYSTEMITC_API_PEND_FOREVER);
        if(status == SYSTEMITC_OK)
        {
            payload_length = SDLM_MAX_PAYLOAD_SIZE;

            status  = SYSTEMITC_API_ReadEvent(
                                          &f_sdlm_event_queue,
                                          &event,
                                          event_payload,
                                          &payload_length);

            SDLM_LOG_INFO(("SDLM_Task event -->  0x%X  payload_length %d ",event, payload_length));

            if (status == SYSTEMITC_OK)
            {
                switch (event)
                {
                    /* Start SDLM */
                    case SDLM_CC_EV_REQUEST_START:
                    {
                        if(event_payload != NULL)
                        {
                            event_int_data =  *((uint32_t*)event_payload);
                        }
                        SDLM_LOG_INFO(("event - SDLM_CC_EV_REQUEST_START event_int_data %d", event_int_data));

                        return_status = SDLM_MHCH_Start(event_int_data);
                    }
                    break;

                    /* Stop SDLM */
                    case SDLM_CC_EV_REQUEST_STOP:
                    {
                        SDLM_LOG_INFO(("event - SDLM_CC_EV_REQUEST_STOP"));
                        return_status = SDLM_MHCH_Stop();
                    }
                    break;

                    /* Inform modified Connection details to SDAL */
                    case SDLM_CC_EV_ASSIGN_CONNECTION:
                    {
                        if(event_payload != NULL)
                        {
                            event_int_data =  *((uint32_t*)event_payload);
                        }

                        SDLM_LOG_INFO(("event - SDLM_CC_EV_ASSIGN_CONNECTION event_int_data %d", event_int_data));

                        return_status = SDLM_MHCH_AssignConnection(event_int_data);
                    }
                    break;

                    /* Suspend SDLM */
                    case SDLM_CC_EV_SUSPEND_SDLM:
                    {
                        SDLM_LOG_INFO(("event - SDLM_CC_Suspend"));
                        return_status = SDLM_MHCH_Suspend();
                    }
                    break;

                    /* Resume SDLM */
                    case SDLM_CC_EV_RESUME_SDLM:
                    {
                        SDLM_LOG_INFO(("event - SDLM_CC_Resume"));
                        return_status = SDLM_MHCH_Resume();
                    }
                    break;
                    case SDLM_CC_MHCH_EV_HANDLE_LISTENER:
                    {
                        SDLM_LOG_INFO(("event - SDLM_CC_MHCH_EV_HANDLE_LISTENER"));
                        SDLM_MHCH_EventHandler(event_payload);
                    }
                    break;

                    case SDLM_CC_EV_TERMINATE:
                    {
                        /* TERMINATE the cc thread */
                        SDLM_LOG_INFO(("SDLM_TASK Thread is terminating"));

                        status = SYSTEMITC_API_DeleteEventQueue(&f_sdlm_event_queue);
                        if (status != SYSTEMITC_OK)
                        {
                            SDLM_LOG_ERROR(("Deletion Queue failed Status 0x%X", status));
                        }
                        flag = false;
                    }
                    break;
                    case SDLM_CC_EV_NEW_CLIENT_CREATED:
                    {
                        /* Handle registered clients */
                        SDLM_LOG_INFO(("SDLM_TASK Received SDLM_CC_EV_NEW_CLIENT_CREATED"));
                        AttemptClientInit();
#ifdef SDLM_FLASH
                        AttemptFlashFSInit();
#endif
                        if (isClientRegistered())
                        {
#ifndef SDLM_FLASH
                            /* currently we send installation status ok for non-flash based use cases*/
                            SDLM_API_Update_App_Installation_Complete(SDLM_APP_INSTALLATION_STATUS_OK);
#endif
                            SDLM_API_Notify_Sac_Status();
                            if(ENGAPIStorageIsSetupDone() == TRUE)
                            {
                                /* send the notification to all deployment modes */
                                SDLM_API_Update_Deployment_Mode(ENGAPIStorageGetDeploymentMode());
                            }
                            SDLM_MHCH_NotifyWaitingRoomStatus();
                        }
                    }
                    break;
#ifdef XTVSER_FEATURE_SAM
                    case SDLM_CC_MHCH_EV_XTV_MODE_CHANGED:
                    {
                        /* Handle registered clients */
                        SDLM_LOG_INFO(("SDLM_TASK Received SDLM_CC_MHCH_EV_XTV_MODE_CHANGED"));
                        HandleXtvModeChangedEvent(event_payload);
                    }
#endif
                    break;
                    case SDLM_CC_MHCH_EV_HDD_FORMAT_STARTED:
                   {
                        SDLM_LOG_INFO(("SDLM_TASK Received SDLM_CC_MHCH_EV_HDD_FORMAT_STARTED"));
                        HandleHDDFormatNotification();
                   }
                    break;
                    case SDLM_CC_MHCH_EV_BACKUP_INSTALLER:
                    {
                        SDLM_LOG_INFO(("SDLM_CC_MHCH_EV_BACKUP_INSTALLER received with length[%d]",payload_length));
                        if ( event_payload != NULL )
                        {
                            SDLM_LOG_INFO(("package url:[%s]",event_payload));
                            SDLM_SAM_HandleBackupInstallerEvent(event_payload);
                        }
                    }
                    break;
                    default:
                    {
                        SDLM_LOG_WARN(("Event Not Expected"));
                        return_status = SDLM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
            }
        }
    }


    SDLM_LOG_FN_EXIT(return_status);

    return NULL;
/*lint -save -e(550)*/
}


SDLM_API_STATUS  SDLM_API_TaskInit(void)
{
/*lint -e(550)*/
    SYSTEM_STATUS   sys_status;
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_API_TaskInit");
    SDLM_LOG_FN_ENTRY();

    do
    {
        if (SDLM_INT_STATUS_OK != SDLM_CreateMemPool())
        {
            SDLM_LOG_ERROR(("Memory pool creation failed"));
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_CTX_ContextCreate(
                                                   &g_sdlm_thread_context,
                                                   SDLM_MallocCallback,
                                                   SDLM_FreeCallback,
                                                   NULL,
                                                   NULL)))
        {
            SDLM_LOG_ERROR(("Context creation failed sys_status 0x%X", sys_status));
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_sdlm_cc_file_access_mutex,
                                                  NULL,
                                                  g_sdlm_thread_context)))
        {
            SDLM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_sdlm_cc_mem_calc_mutex,
                                                  NULL,
                                                  g_sdlm_thread_context)))
        {
            SDLM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }

        if (SDLM_INT_STATUS_OK != SDLM_CreateEventQueue())
        {
            SDLM_LOG_ERROR(("Event Queue creation failed"));
            break;
        }

        if(SDLM_INT_STATUS_OK != SDLM_Task_Create())
        {
            SDLM_LOG_ERROR(("Task creation failed"));
            break;
        }
        status = SDLM_API_STATUS_OK;
    }while(false);

    SDLM_LOG_FN_EXIT(status);
    return (status);
/*lint -save -e(550)*/
}


SDLM_API_STATUS SDLM_API_TaskTerm(void)
{
    SYSTEM_STATUS   sys_status;
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("SDLM_API_TaskTerm");
    SDLM_LOG_FN_ENTRY();

    if (SDLM_INT_STATUS_OK != SDLM_Task_Delete())
    {
        SDLM_LOG_ERROR(("Deleting Task failed"));
        status = SDLM_API_STATUS_NOT_OK;
        /* no break; */
    }

    /* Delete mutexs for file access between CC and QC */
    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_sdlm_cc_file_access_mutex);
    if (sys_status != SYSTEMUTIL_STATUS_OK)
    {
        SDLM_LOG_ERROR(("File access Mutex deletion failed state 0x%X", sys_status));
        status = SDLM_API_STATUS_NOT_OK;
        /* no break; */
    }

    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_sdlm_cc_mem_calc_mutex);
    if (sys_status != SYSTEMUTIL_STATUS_OK)
    {
        SDLM_LOG_ERROR(("Mem calc Mutex deletion failed state 0x%X", sys_status));
        status = SDLM_API_STATUS_NOT_OK;
        /* no break; */
    }

    if (SDLM_INT_STATUS_OK != SDLM_DestroyMemPool())
    {
        SDLM_LOG_ERROR(("Memory Pool Deletion failed"));
        status = SDLM_API_STATUS_NOT_OK;
    }

    sys_status = SYSTEMUTIL_CTX_ContextDestroy(g_sdlm_thread_context);
    if (sys_status != SYSTEMUTIL_STATUS_OK)
    {
        SDLM_LOG_ERROR(("Context Deletion failed"));
        status = SDLM_API_STATUS_NOT_OK;
        /* no break; */
    }

    SDLM_LOG_FN_EXIT(status);
    return (status);
}

SDLM_API_STATUS SDLM_API_RegisterClient (SDLM_API_CLIENT_INFO *client_info,
                SDLM_API_HANDLE *client_handle )
{
    static uint16_t        sdlm_client_unique_handle = SDLM_UNIQUE_HANDLE_COUNT_MIN_VALUE;
    SDLM_API_STATUS        status                    = SDLM_API_STATUS_NOT_OK;
    SDLM_INT_CLIENT_INFO * new_client_info           = NULL;
    uint16_t               new_array_index;

    SDLM_DECLARE_FUNCTION("SDLM_API_RegisterClient");
    SDLM_LOG_FN_ENTRY();
    /* f_client_info, f_client_handle */
    do
    {
        /* Parameter check */
        if (NULL == client_info || NULL == client_handle)
        {
            SDLM_LOG_ERROR(("Null parameter(s) client Info: 0x%08X Handle: 0x%08X",
                           client_info,
                           client_handle));
            break;
        }
        /* Search for empty client slot */
        for (   new_array_index = 0;
                new_array_index < SDLM_INT_MAX_CLIENTS;
                new_array_index++ )
        {
            if (f_int_client_info[new_array_index].state == SDLM_CLIENT_STATE_IDLE)
            {
                new_client_info = &f_int_client_info[new_array_index];
                break;
            }
        }
        if (NULL == new_client_info)
        {
            status = SDLM_API_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS;
            SDLM_LOG_ERROR(("MAXIMUM CLIENTS CREATED"));
            break;
        }

        memset(new_client_info->info.app_name, 0 ,
            sizeof(new_client_info->info.app_name));
        new_client_info->info = *client_info;

        /* Generate client handle from array index and unique number */
        new_client_info->handle = SDLM_CLIENT_CREATE_HANDLE(
                                        new_array_index,
                                        sdlm_client_unique_handle);

        /* Increment unique number to next level */
        SDLM_GET_NEXT_UNIQUE_HANDLE (sdlm_client_unique_handle);
        *client_handle = new_client_info->handle;

        SDLM_LOG_INFO(("SDLM client_handle: 0x%08X app_name: %s", *client_handle,
            new_client_info->info.app_name));

        new_client_info->state = SDLM_CLIENT_STATE_CREATED;
        new_client_info->version = 0;

        SDLM_PostEventToSDLMTask( SDLM_CC_EV_NEW_CLIENT_CREATED, NULL, 0U );

        status = SDLM_API_STATUS_OK;

    }while(0);

    SDLM_LOG_FN_EXIT(status);
    return (status);
}

SDLM_API_STATUS SDLM_API_UnRegisterClient (SDLM_API_HANDLE client_handle )
{
    uint8_t               client_index;
    SDLM_API_STATUS       status          = SDLM_API_STATUS_NOT_OK;
    BOOLEAN               validate_status = FALSE ;

    SDLM_DECLARE_FUNCTION("SDLM_API_UnRegisterClient");
    SDLM_LOG_FN_ENTRY();

    validate_status = SDLM_ValidateClientHandle ( client_handle );
    if ( validate_status == TRUE )
    {
        client_index = SDLM_CLIENT_GET_ARRAY_INDEX(client_handle);
        /* Everything is OK, so update the states */
        memset(&f_int_client_info[client_index].info.app_name, 0 ,
        sizeof(f_int_client_info[client_index].info.app_name));
        f_int_client_info[client_index].version = 0;
        f_int_client_info[client_index].state = SDLM_CLIENT_STATE_IDLE;
        f_int_client_info[client_index].handle = 0;
        status = SDLM_API_STATUS_OK;
    }
    else
    {
        SDLM_LOG_ERROR(("Invalid client Handle: 0x%08X",client_handle));
        status = SDLM_API_STATUS_NOT_OK;
    }

    SDLM_LOG_FN_EXIT(status);
    return (status);
}

BOOLEAN SDLM_ValidateClientHandle ( SDLM_API_HANDLE client_handle )
{
    BOOLEAN     validate_status = FALSE;
    uint8_t     client_index;

    SDLM_DECLARE_FUNCTION("SDLM_ValidateClientHandle");
    SDLM_LOG_FN_ENTRY();

    do
    {
        client_index = SDLM_CLIENT_GET_ARRAY_INDEX(client_handle);

        /* Check if array index is out of bound */
        if (client_index >= SDLM_INT_MAX_CLIENTS )
        {
             SDLM_LOG_ERROR(("Invalid client array index: %u for client handle: 0x%08X",client_index,
                              client_handle));
             break;
        }

        /* Check if handle value matches */
        if (f_int_client_info[client_index].handle != client_handle )
        {
             SDLM_LOG_ERROR(("Invalid client array index: %u for client handle: 0x%08X Actual handle is: 0x%08X",
                           client_index,client_handle,f_int_client_info[client_index].handle));
             break;
        }

        /* Check of client state, if valid one is given */
        if ( f_int_client_info[client_index].state != SDLM_CLIENT_STATE_CREATED )
        {
            SDLM_LOG_ERROR(("Client state mismatch for client handle: 0x%08X Requested state: %u Actual state: %u",
                             client_handle,SDLM_CLIENT_STATE_CREATED,f_int_client_info[client_index].state));
            break;
        }
        validate_status = TRUE;

    }while(0);

    SDLM_LOG_FN_EXIT(validate_status);
    return validate_status;
}

static SDLM_INT_STATUS MHC_SDLM_CLIENT_DbusInit(void)
{
    SDLM_INT_STATUS      status     = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_DbusInit");

    SDLM_LOG_INFO(("MHC_SDLM_CLIENT_DbusInit Starting"));

    if (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                            &g_sdlm_dbus_thread,
                                                            SDLM_CONFIG_FILE,
                                                            SDLM_TASK_NAME))
    {
        /* allocate the memory for the stack */
        f_sdlm_dbus_task_stack = SDLM_MemMalloc(g_sdlm_dbus_thread.stacksize);
        if (f_sdlm_dbus_task_stack != NULL)
        {
            /* Assign Stack Base Addr to the Thread Stack Base */
            status = SYSTEMUTIL_THR_SetStack(&g_sdlm_dbus_thread,
                                              g_sdlm_dbus_thread.stacksize,
                                              f_sdlm_dbus_task_stack);

            if (status == SYSTEMUTIL_STATUS_OK)
            {
                /* Create the Thread */
                status = SYSTEMUTIL_THR_Create(&g_sdlm_dbus_thread,
                                                ("SDLM_DBUS_THREAD"),
                                                SDLM_DBusThread,
                                                NULL,
                                                g_sdlm_dbus_thread_context);
                if (status == SYSTEMUTIL_STATUS_OK)
                {
                    status = SDLM_INT_STATUS_OK;
                    SDLM_LOG_INFO(("MHC SDLM CLIENT DBus Thread created"));
                }
                else
                {
                    SDLM_LOG_ERROR(("SYSTEMUTIL_THR_Create failed status 0x%X", status));
                    SDLM_MemFree(f_sdlm_dbus_task_stack);
                }
            }
            else
            {
                SDLM_LOG_ERROR(("SYSTEMUTIL_THR_SetStack failed status 0x%X", status));
                SDLM_MemFree(f_sdlm_dbus_task_stack);
            }
        }
        else
        {
            SDLM_LOG_ERROR(("SDLM_MemMalloc failed f_sdlm_dbus_task_stack 0x%X", f_sdlm_dbus_task_stack));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed"));
    }

    return status ;
}


#ifdef XTVSER_FEATURE_SAM
static void HandleXtvModeChangedEvent(void *payload)
{
    static uint32_t f_old_state = E_XINIT_MODE_UNDEF;
    SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD *xtv_payload = (SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD *)payload;

    SDLM_DECLARE_FUNCTION("HandleXtvModeChangedEvent");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("HandleXtvModeChangedEvent:old_mode [0x%x], new_mode [0x%x]",
                   f_old_state, xtv_payload->mode));

    do {
        if (f_old_state == xtv_payload->mode)
        {
            SDLM_LOG_INFO(("No mode change, old and new modes are the same"));
            break;
        }

        switch (xtv_payload->mode)
        {
            case XINIT_MODE_LIVE_ONLY:
                SDLM_LOG_INFO(("XINIT_MODE_LIVE_ONLY"));
                SDLM_SAM_setHddMode(XFS_HDD_MODE_DEGRADED);
                f_old_state = xtv_payload->mode;
                break;

            case XINIT_MODE_FULL_PVR:
                SDLM_LOG_INFO(("XINIT_MODE_FULL_PVR"));
                SDLM_SAM_setHddMode(XFS_HDD_MODE_PVR);
                f_old_state = xtv_payload->mode;
                AttemptClientInit();
                break;

            default:
                SDLM_LOG_INFO(("HandleXtvModeChangedEvent, does not handle mode change[0x%x]",
                               xtv_payload->mode));
                break;
        }
    } while (false);
}
#endif

static void HandleNewClientCreatedEvent( void )
{
    uint16_t         new_array_index;
    APP_INFO_LIST**  curr_list        = NULL;
    APP_INFO_LIST**  prev_list        = NULL;

    SDLM_DECLARE_FUNCTION("HandleNewClientCreatedEvent");

    /* compare the stored AppCatlog and Carousel Appcatlog to find any
           Application got removed in carousel */
    SDLM_MarkApplicationsToUnInstall();

    /* Handle  clients */
    for ( new_array_index = 0; new_array_index < SDLM_INT_MAX_CLIENTS; new_array_index++ )
    {
        if ( f_int_client_info[new_array_index].state == SDLM_CLIENT_STATE_CREATED )
        {
/* In case of IB, new client is expected to be sdlm_service and its notified with vscvt message;
    other projects using mhc_sdlm_client can handle it in appropriate way. */
#ifdef FEATURE_CMAF_2_0
           curr_list = SDLM_GetAppInfoList();

           if ( (*curr_list) != NULL )
           {
               if( f_int_client_info[new_array_index].version != (*curr_list)->version )
               {

                   SDLM_LOG_INFO(("client 0x%08X is not yet Notified ",
                       f_int_client_info[new_array_index].handle));

                   NotifyVsCVTForAppInfoList(curr_list);

                   /* Update the version which is notified */
                   f_int_client_info[new_array_index].version = (*curr_list)->version;

                   prev_list = SDLM_GetAppInfoListToUnInstall();
                   NotifyVsCVTForAppInfoList(prev_list);
               }
           }

#endif /* FEATURE_CMAF_2_0 */
        }
    }
}

/*!
 *  \brief  Is a valid cleint registered
 */
static bool isClientRegistered(void)
{
    bool clientRegistered = false;
    int32_t index = 0;

    /* Search for empty client slot */
    for ( index = 0; index < SDLM_INT_MAX_CLIENTS; index++ )
    {
        if (f_int_client_info[index].state == SDLM_CLIENT_STATE_CREATED)
        {
            clientRegistered = true;
            break;
        }
    }

    return clientRegistered;
}

/*!
 *  \brief  Check if HDD is ready && cleint is registered ?
 *          If yes proceed with vsCTV notifications to client, by
 *          Consolidating packages from pait & hdd
 */
static void AttemptClientInit(void)
{
#ifdef XTVSER_FEATURE_SAM
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;
#endif
    SDLM_DECLARE_FUNCTION("AttemptClientInit");

    do
    {
#ifdef XTVSER_FEATURE_SAM
        if (XFS_HDD_MODE_NONE == SDLM_SAM_getHddMode())
        {
            SDLM_LOG_INFO(("HDD is not initialized"));
            break;
        }
#endif

        if (!isClientRegistered())
        {
            SDLM_LOG_INFO(("No client is registered, don't notify vsCVT(s) yet!"));
            break;
        }

#ifdef XTVSER_FEATURE_SAM
        if (XFS_HDD_MODE_PVR == SDLM_SAM_getHddMode())
        {
            status = SDLM_SAM_PvrModeInit();
            SDLM_LOG_INFO(("SDLM_SAM_PvrModeInit, status = %d", status));
        }
#endif

        HandleNewClientCreatedEvent();
    } while (false);
}

#ifdef SDLM_FLASH
static void AttemptFlashFSInit(void)
{
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("AttemptFlashFSInit");
    do
    {
         if (!isClientRegistered())
         {
             SDLM_LOG_INFO(("No client is registered, don't notify vsCVT(s) yet!"));
             break;
          }
          status = SDLM_FLASH_Init();
    } while (false);
}
#endif

static void NotifyVsCVTForAppInfoList(APP_INFO_LIST** list)
{
    char *           cvt_msg          = NULL;
    APP_INFO_NODE*   node             = NULL;

    SDLM_DECLARE_FUNCTION("NotifyVsCVTForAppInfoList");

    if ( ( (*list) != NULL ) && ( (*list)->listSize > 0 ) )
    {
        SDLM_LOG_INFO(("list is size[%d]", (*list)->listSize));

        /* Notfiy the sorted list so that critical package get prority over other packages from PAIT */
        SDLM_SortAppInfoList_CriticalFirst(list);

        node = (*list)->head;
        while ( node )
        {
            cvt_msg = SDLM_Create_vsCVTJSONMsg(node->appInfo);
            SDLM_LOG_INFO(("Notifying for appId[%s] ", node->appInfo->appID));

            /* Notify vscvt msg */
            if ( cvt_msg != NULL )
            {
                MHC_SDLM_CLIENT_NotifyVsCVT(cvt_msg);

                SDLM_FreeCallback( cvt_msg );
                cvt_msg = NULL;
            }

            node = node->next;
        }
    }
    else
    {
        SDLM_LOG_INFO(("list is empty"));
    }

}

static void HandleHDDFormatNotification(void)
{
    char *           cvt_msg          = NULL;
    APPLICATION_INFO app_info         = { 0 };
    APP_EDITORIAL_NAME editorial_name = { 0 };


    SDLM_DECLARE_FUNCTION("HandleHDDFormatNotification");

    memset (&app_info, 0x00, sizeof(app_info));

    if (!createHDDFormatReqAppInfo( &app_info, &editorial_name ))
    {
        SDLM_LOG_ERROR(("Failed to create AppInfo"));
    }
    else
    {
        cvt_msg = SDLM_Create_vsCVTJSONMsg(&app_info);
    }

    if ( cvt_msg != NULL )
    {
        SDLM_LOG_INFO(("Notifying vscvtMsg[%s] ",cvt_msg));
        MHC_SDLM_CLIENT_NotifyHDDFormatStarted(cvt_msg);

        SDLM_FreeCallback( cvt_msg );
        cvt_msg = NULL;
    }
    else
    {
        SDLM_LOG_ERROR(("Failed to create HDD format request message, sdlm service not notified"));
    }
}

/*!
 *  \brief  Create Application Info, to handle hard disk format request
 *   In sdlm_service, During hdd format request, sdlm_service destroys all cmaf packages which are
 *   running from hdd. Once the packages are stopped, it notifies the middleware to proceed with hdd
 *   format. To find the packages running from hdd, sdlm_service uses list, getInfo queries with cmaf.
 */
static bool createHDDFormatReqAppInfo(APPLICATION_INFO *app_info, APP_EDITORIAL_NAME *editorial_name)
{

    SDLM_DECLARE_FUNCTION("createAppInfo");

    if ( !app_info )
    {
        SDLM_LOG_ERROR(("Invalid arg app_info(%p)", app_info));
        return false;
    }
    app_info->signallingData.transportData.protocol = TRANSPORT_PROTOCOL_HDD;
    app_info->signallingData.transportData.URI = (UBYTE *)"NA";
    app_info->action = APP_PACKAGE_ACTION_DESTROY; /*Destroy all apps running from hdd */
    app_info->storageData.location = APP_STORAGE_LOCATION_DISK;
    app_info->downloadType = (UBYTE *)TYPE_BACKGROUND;
    app_info->editorialData.numNameInfos = 1;
    editorial_name->name = (UBYTE *) "NA";
    app_info->editorialData.names = editorial_name;

    /* dummy, we  don't perfrom version check */
    app_info->version = (UBYTE *)"1.0";
    app_info->dependsData.platformVersion = (UBYTE *)"1.0";

    app_info->appID = (UBYTE *) "NA";

    /* In sdlm_service, only softwareType is used as of now, all other above fields are set to pass
    through santiy check of a valid vscvt message */
    app_info->softwareType = (UBYTE *) TYPE_HDD_FORMAT;

    return true;
}

