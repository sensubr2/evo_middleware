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
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_task.c
*  Author              :Pooja S
*  Originated          :19/04/2010
*
*  Description         :This file manages all the MHSI task related activities
*                       Creation of task
*                       Creation Of Event Queue
*                       Posting and Reading the events
*                       Event Handling
*
******************************************************************************/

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

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_partition.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_cc_directory_db.h"
#include "mhsi_memman.h"
#include "mhsi_cc_mhch_if.h"
#include "mhsi_log.h"
#include "mhsi_cc_sdal_if.h"
#ifdef ENABLE_IBSI_RMD
#include "rmd_interface.h"
#endif

/*!
 *  MHSI max payload size
 */
#define MHSI_MAX_PAYLOAD_SIZE       (255U)

/*!
 *  MHSI stack Initialization
 */
void* f_mhsi_task_stack;

/*!
 *  MHSI Thread Initialization
 */

SYSTEMUTIL_THR_Thread_t g_mhsi_thread;
/*!
 *  MHSI stack Queue
 */
SYSTEMUTIL_CTX_Context g_mhsi_thread_context;

/*!
 * \brief  Mutex
 */
SYSTEMUTIL_THR_Mutex_t g_mhsi_cc_file_access_mutex;
SYSTEMUTIL_THR_Mutex_t g_mhsi_cc_mem_calc_mutex;
SYSTEMUTIL_THR_Mutex_t g_mhsi_segment_replacement_mutex;

#ifdef MHSI_ENABLE_QC_API_LOCK

extern SYSTEMUTIL_THR_Mutex_t g_mhsi_qc_api_mutex;

#endif

/*!
 * MHSI Event Queue
 */
SYSTEMITC_API_QUEUE f_mhsi_event_queue;

/*!
 * Internal Prototypes
 */
static void* MHSI_Task(void *p);

/******************************************************************************
*  Function Name : MHSI_CC_HandlePartitionStateUpdate
*****************************************************************************/
/*!
*  \brief          Handles updates to state of any partition
*
*  \param[in]      event_payload - partition state update info
*
*  \post           Appropriate action has been taken.
*
*****************************************************************************/
static void MHSI_CC_HandlePartitionStateUpdate(void *event_payload)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_PARTITION_STATE_NOTIFICATION_PL *partition_info =
                        (MHSI_CC_PARTITION_STATE_NOTIFICATION_PL*)event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_HandlePartitionStateUpdate");
    MHSI_LOG_FN_ENTRY();


    status = MHSI_CC_PARTITION_UpdateInfo(partition_info->partition_indx,
                                          partition_info->partition_state);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_LOG_ERROR(("MHSI_CC_PARTITION_UpdateInfo() FAILED"));
    }
    else
    {
        MHSI_CC_PARTITION_DumpDetails();

        MHSI_LOG_WARN(("Partition %d has now moved to state %d", partition_info->partition_indx,
                                                                 partition_info->partition_state));

        switch(partition_info->partition_state)
        {
            case MHSI_API_PARTITION_STATE_AVAILABLE:
            {
                MHSI_CC_Collection_MM_HandlePartitionAvailable(partition_info->partition_indx);
            }
            break;

            case MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE:
            {
                MHSI_CC_Collection_MM_HandlePartitionForcedUnavailable(partition_info->partition_indx);
            }
            break;

            case MHSI_API_PARTITION_STATE_UNAVAILABLE:
            {
                MHSI_CC_Collection_MM_HandlePartitionUnavailable(partition_info->partition_indx);
            }
            break;

            default:
                 MHSI_LOG_ERROR(("Unexpected partition state notification %d",
                                partition_info->partition_state));
            break;
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
*  Function Name : MHSI_Task_Create
*****************************************************************************/
/*!
*  \brief          Creation of MHSI Task
*
*  \post           MHSI task is created.
*
*****************************************************************************/
MHSI_INT_STATUS MHSI_Task_Create(void)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_OK;
    MHSI_INT_STATUS         return_status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_Task_Create");
    MHSI_LOG_FN_ENTRY();

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                            &g_mhsi_thread,
                                                            MHSI_CONFIG_FILE,
                                                            MHSI_TASK_NAME))
    {
        /* allocate the memory for the stack */
        f_mhsi_task_stack = MHSI_MemMalloc(g_mhsi_thread.stacksize);
        if(f_mhsi_task_stack != NULL)
        {
            /* Assign Stack Base Addr to the Thread Stack Base */
            status = SYSTEMUTIL_THR_SetStack(&g_mhsi_thread,
                                              g_mhsi_thread.stacksize,
                                              f_mhsi_task_stack);

            if(status == SYSTEMUTIL_STATUS_OK)
            {
                /* Create the Thread */
                status = SYSTEMUTIL_THR_Create(&g_mhsi_thread,
                                                MHSI_TASK_NAME,
                                                MHSI_Task,
                                                NULL,
                                                g_mhsi_thread_context);
                if(status == SYSTEMUTIL_STATUS_OK)
                {
                    return_status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    MHSI_LOG_ERROR(("SYSTEMUTIL_THR_Create failed status 0x%X", status));
                }
            }
            else
            {
                MHSI_LOG_ERROR(("SYSTEMUTIL_THR_SetStack failed status 0x%X", status));
            }
        }
        else
        {
            MHSI_LOG_ERROR(("MHSI_MemMalloc failed f_mhsi_task_stack 0x%X", f_mhsi_task_stack));
        }
    }
    else
    {
        MHSI_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed"));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
*  Function Name : MHSI_Task_Delete
*****************************************************************************/
/*!
*  \brief          Deletion of MHSI Task
*
*  \post           MHSI task is created.
*
*****************************************************************************/
MHSI_INT_STATUS MHSI_Task_Delete(void)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    void *p_thread_return = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_Task_Delete");
    MHSI_LOG_FN_ENTRY();

    /* Delete the Thread */
    status = MHSI_PostEventToMhsiTask(
                                MHSI_CC_EV_TERMINATE,
                                NULL,
                                0U);

    if ( status == MHSI_INT_STATUS_OK )
    {
        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(&g_mhsi_thread,
                                                         &p_thread_return) )
        {
            MHSI_LOG_FATAL(("SYSTEMUTIL_THR_Join Failed: CC Thread"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            MHSI_LOG_INFO1(("Thread Joined"));
            status = MHSI_INT_STATUS_OK;
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
*  Function Name : MHSI_PostEventToMhsiTask
*****************************************************************************/
/*!
*  \brief          Handling of Event posting to MHSI task
*
*  \param[in]      event   - event
*  \param[in]      payload - payload data
*  \param[in]      payload_length  - payload length
*
*****************************************************************************/
MHSI_INT_STATUS MHSI_PostEventToMhsiTask(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length)
{
    SYSTEM_STATUS status;
    MHSI_INT_STATUS return_status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_PostEventToMhsiTask");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("event 0x%X, payload_length %d,payload 0x%X",
                      event,
                      payload_length,
                      payload));

    /* Post the event to MHSI Task */
#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent (
                                      &f_mhsi_event_queue,
                                      (uintptr_t)event,
                                      payload,
                                      (size_t)payload_length);
#else
    status = SYSTEMITC_API_PostEvent (
                                      &f_mhsi_event_queue,
                                      event,
                                      payload,
                                      payload_length);
#endif

    if(status == SYSTEMITC_OK)
    {
        return_status = MHSI_INT_STATUS_OK;
    }
    else
    {
        MHSI_LOG_FATAL(("Posting of event 0x%X to MHSI task failed with status 0x%X",
            event,
            status));
    }

    MHSI_LOG_FN_EXIT(status);

    return(return_status);
}

/******************************************************************************
*  Function Name : MHSI_CreateEventQueue
*****************************************************************************/
/*!
*  \brief          Creating Event Queue for MHSI task
*
*****************************************************************************/
MHSI_INT_STATUS MHSI_CreateEventQueue(void)
{
    SYSTEM_STATUS   status;
    MHSI_INT_STATUS return_status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_CreateEventQueue");
    MHSI_LOG_FN_ENTRY();

    status = SYSTEMITC_API_CreateEventQueue(&f_mhsi_event_queue );
    if(status == SYSTEMITC_OK)
    {
        return_status = MHSI_INT_STATUS_OK;
    }
    else
    {
        MHSI_LOG_ERROR(("Create Queue failed Status 0x%X", status));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
*  Function Name : MHSI_Task
*****************************************************************************/
/*!
*  \brief          MHSI task to process all the MHSI events.
*
*****************************************************************************/
static void* MHSI_Task(void *p)
{
/*lint -e(550)*/
    MHSI_INT_STATUS     return_status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS       status;
    static int8_t       event_payload_data[MHSI_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t            event;
    size_t            payload_length;
#else
    uint32_t            event;
    uint32_t            payload_length;
#endif
    int8_t*             event_payload;
    bool                flag = true;

    MHSI_DECLARE_FUNCTION("MHSI_Task");
    MHSI_LOG_FN_ENTRY();

    (void) p;

    p = p;

    while (flag)
    {
        event_payload = event_payload_data;
        status = SYSTEMITC_API_PendEvent(&f_mhsi_event_queue, SYSTEMITC_API_PEND_FOREVER);
        if(status == SYSTEMITC_OK)
        {
            payload_length = MHSI_MAX_PAYLOAD_SIZE;

            status  = SYSTEMITC_API_ReadEvent(
                                          &f_mhsi_event_queue,
                                          &event,
                                          event_payload,
                                          &payload_length);

            MHSI_LOG_INFO3(("event -  0x%X",event));

            if(status == SYSTEMITC_OK)
            {
                switch(event)
                {
                    /* Start MHSI */
                    case MHSI_CC_EV_REQUEST_START:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_REQUEST_START"));
                        return_status = MHSI_CC_Start();
                    }
                    break;

                    /* Stop MHSI */
                    case MHSI_CC_EV_REQUEST_STOP:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_REQUEST_STOP"));
                        return_status = MHSI_CC_Stop();
                    }
                    break;

                    /* Inform modified Connection details to SDAL */
                    case MHSI_CC_EV_ASSIGN_CONNECTION:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_ASSIGN_CONNECTION"));
                        return_status = MHSI_CC_AssignConnection();
                    }
                    break;

                    /* Suspend MHSI */
                    case MHSI_CC_EV_SUSPEND_MHSI:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_Suspend"));
                        return_status = MHSI_CC_Suspend();
                    }
                    break;

                    /* Resume MHSI */
                    case MHSI_CC_EV_RESUME_MHSI:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_Resume"));
                        return_status = MHSI_CC_Resume();
                    }
                    break;

                    /* Source State Change */
                    case MHSI_CC_EV_SDAL_STATE_STATUS:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_SDAL_STATE_STATUS"));
                        return_status = MHSI_CC_HandleInternalState(event_payload);
                    }
                    break;

                    /* Event Notifying File Collected */
                    case MHSI_CC_EV_FILE_COLLECTED:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_FILE_COLLECTED for file 0x%X",
                            ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle));

                        /* check if the file collected is  directory.db file */
                        if(true == (MHSI_CC_IsDirectoryDbFileHandle(
                                ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle)))
                        {
                            /* first Time Collection */
                            return_status = MHSI_CC_DirectoryFileAcquired(event_payload);
                        }
                        else
                        {
                            return_status = MHSI_CC_fileloader_FileAcquired(event_payload);
                        }
                    }
                    break;

                    /* Event Notifying File Collection Failed */
                    case MHSI_CC_EV_FILE_COLLECTION_FAILED:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_FILE_COLLECTION_FAILED for file 0x%X",
                            ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle));

                        /* Collection failure should not happen, it may happen only if
                         * the file is removed in that case directory database should be
                         * updated. So from here keep trying to collect the file.
                         * Do not move further untill the file is collected.
                         */
                        /* check if the file collection failed for directory.db file */
                        if(true == (MHSI_CC_IsDirectoryDbFileHandle(
                                ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle)))
                        {
                            return_status = MHSI_CC_DirectoryFileAcquisitionFailed(
                                                event_payload);
                        }
                        else
                        {
                            return_status = MHSI_CC_fileloader_FileAcquisitionFailed(event_payload);
                        }
                    }
                    break;

                    /* Event Notifying Change In File Version */
                    case MHSI_CC_EV_FILE_VERSION_CHANGED:
                    {
                        /* Version changed only for directory db */
                        return_status = MHSI_CC_DirectoryFileAcquired(event_payload);
                    }
                    break;

                    /* Event Notifying File Collection Cancellation */
                    case MHSI_CC_EV_FILE_COLLECTION_CANCELLED:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_FILE_COLLECTION_CANCELLED for file 0x%X",
                            ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle));

                        /* check if the file collection cancelled for directory.db file */
                        if(true == (MHSI_CC_IsDirectoryDbFileHandle(
                                ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle)))
                        {
                            return_status = MHSI_CC_DirectoryFileAcquisitionCancelled(
                                                event_payload);
                        }
                        else
                        {
                            return_status = MHSI_CC_fileloader_FileAcquisitionCancelled(event_payload);
                        }
                    }
                    break;

                    /* QC Stopped Notification */
                    case MHSI_CC_EV_QC_STOPPED:
                    {
                        /* The QC has released all the files */
                        return_status = MHSI_CC_Collection_QCAccessStopped();
                    }
                    break;

                    /* Event Notifying Change In FileLoader State */
                    case MHSI_CC_EV_FILE_LOADER_STATE_CHANGED:
                    {
                        /* The QC has released all the files */
                        MHSI_CC_Collection_FileLoaderStateUpdated(event_payload);
                    }
                    break;

                    case MHSI_CC_EV_PARTITION_STATE_SET:
                    {
                        MHSI_LOG_WARN(("Partition state updated"));
                        MHSI_CC_HandlePartitionStateUpdate(event_payload);
                    }
                    break;

                    case MHSI_CC_EV_TERMINATE:
                    {
                        /* TERMINATE the cc thread */
                        MHSI_LOG_INFO1(("Thread is terminating"));

                        status = SYSTEMITC_API_DeleteEventQueue(&f_mhsi_event_queue);
                        if(status != SYSTEMITC_OK)
                        {
                            MHSI_LOG_ERROR(("Deletion Queue failed Status 0x%X", status));
                        }
                        flag = false;
                    }
                    break;

                    case MHSI_CC_EV_SDAL_HANDLE_EVENT:
                    {
                        MHSI_LOG_INFO3(("SDAL Handle Event"));
                        MHSI_CC_SDAL_HandleEvents(event_payload);
                    }
                    break;

                    case MHSI_CC_MHCH_EV_HANDLE_LISTENER:
                    {
                        MHSI_LOG_INFO3(("event - MHSI_CC_EV_SDAL_STATE_STATUS"));
                        MHSI_CC_MHCH_EventHandler(event_payload);
                    }
                    break;

                    case MHSI_CC_MHCH_EV_APP_ACQUISITION_ALARM:
                    {
                        MHSI_API_SERVICE_ACQUISITION_INFO svc_acq_info = {MHSI_INVALID_VERSION_NUMBER};

                        MHSI_CC_ServiceAcquisitionNotifyListeners(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_SOURCE_STARTUP_TIME_OUT,
                                                                  &svc_acq_info);
                    }
                    break;

                    case MHSI_CC_EV_SI_CHECK_PENDING_TASKS:
                    {
                        /* perform pending update/lang-change */
                        MHSI_LOG_INFO1(("event - MHSI_CC_EV_SI_CHECK_PENDING_TASKS"));
                        return_status = MHSI_CC_TriggerFakeUpdate();
                    }
                    break;
#ifdef ENABLE_IBSI_RMD
                    case MHSI_RMD_EV_INITIALISE:
                    return_status = Action_RMD_Initialise();
                    break;

                    case MHSI_RMD_EV_SIGNAL_CHANGE:
                    Action_RMD_SignalStatusChange(event_payload);
                    return_status = MHSI_INT_STATUS_OK; 
                    break;

                    case MHSI_RMD_EV_CONNECTION_CHANGE:
                    Action_RMD_Connection_Change(event_payload);
                    return_status = MHSI_INT_STATUS_OK; 
                    break;

                    case MHSI_RMD_EV_MHC_CLIENT_EVENTS:
                    Action_RMD_MHC_Client_Events(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;

                    case MHSI_RMD_EV_MHC_SESSION_EVENTS:
                    Action_RMD_MHC_Session_Events(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;

                    case MHSI_RMD_EV_MHC_MODULE_EVENTS:
                    Action_RMD_MHC_Module_Events(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;

                    case MHSI_RMD_EV_CLIENT_ACKNOWLEDGEMENT:
                    Action_RMD_ProcessCloseAcknowledgement(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;

                    case MHSI_RMD_EV_LANGUAGE_CHANGE:
                    Action_RMD_ProcessLanguageChange(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;
#endif
                    case MHSI_CC_EV_DEFAULT_LANG_CHANGE:
                    MHSI_CC_SetDefaultLanguage(event_payload);
                    return_status = MHSI_INT_STATUS_OK;
                    break;

                    default:
                    {
                        MHSI_LOG_WARN(("Event Not Expected"));
                        return_status = MHSI_INT_STATUS_NOT_OK;
                    }
                    break;
                }
            }
        }
    }

/* MHSI_FS_POSIX_USED should be removed once CMCF has Thread Exit interface  */
#ifdef MHSI_FS_POSIX_USED
    /* kill the task */
    SYSTEMUTIL_THR_Exit((void *)0);
#endif

    MHSI_LOG_FN_EXIT(return_status);

    return NULL;
/*lint -save -e(550)*/
}


/******************************************************************************
 *  Function Name : MHSI_TaskInit
 *****************************************************************************/
 /*!
 *  \brief          This interface will create the MHSI task
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_TaskInit(void)
{
/*lint -e(550)*/
    SYSTEM_STATUS   sys_status;
    MHSI_INT_STATUS status = MHSI_API_STATUS_RESOURCE_CREATION_FAILED;
    bool flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_TaskInit");
    MHSI_LOG_FN_ENTRY();

    do
    {
        if(MHSI_INT_STATUS_OK != MHSI_CreateMemPool())
        {
            MHSI_LOG_ERROR(("Memory pool creation failed"));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_CTX_ContextCreate(
                                                   &g_mhsi_thread_context,
                                                   MHSI_MallocCallback,
                                                   MHSI_FreeCallback,
                                                   NULL,
                                                   NULL)))
        {
            MHSI_LOG_ERROR(("Context creation failed sys_status 0x%X", sys_status));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_mhsi_cc_file_access_mutex,
                                                  NULL,
                                                  g_mhsi_thread_context)))
        {
            MHSI_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_mhsi_segment_replacement_mutex,
                                                  NULL,
                                                  g_mhsi_thread_context)))
        {
            MHSI_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }

#ifdef MHSI_ENABLE_QC_API_LOCK

        if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_mhsi_qc_api_mutex,
                                                  NULL,
                                                  g_mhsi_thread_context)))
        {
            MHSI_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }
#endif

        if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                                  &g_mhsi_cc_mem_calc_mutex,
                                                  NULL,
                                                  g_mhsi_thread_context)))
        {
            MHSI_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X", sys_status));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_CreateEventQueue())
        {
            MHSI_LOG_ERROR(("Event Queue creation failed"));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_Task_Create())
        {
            MHSI_LOG_ERROR(("Task creation failed"));
            break;
        }

        status = MHSI_INT_STATUS_OK;
    }while(flag);

    MHSI_LOG_FN_EXIT(status);
    return (status);
/*lint -save -e(550)*/
}


/******************************************************************************
 *  Function Name : MHSI_TaskTerm
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the task.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_TaskTerm(void)
{
    SYSTEM_STATUS   sys_status;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_TaskTerm");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK != MHSI_Task_Delete())
    {
        MHSI_LOG_ERROR(("Deleting Task failed"));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }

    /* Delete mutexs for file access between CC and QC */
    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_mhsi_cc_file_access_mutex);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        MHSI_LOG_ERROR(("File access Mutex deletion failed state 0x%X", sys_status));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }

    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_mhsi_cc_mem_calc_mutex);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Mem calc Mutex deletion failed state 0x%X", sys_status));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }

    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_mhsi_segment_replacement_mutex);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Segment replacement Mutex deletion failed state 0x%X", sys_status));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }

#ifdef MHSI_ENABLE_QC_API_LOCK
    sys_status = SYSTEMUTIL_THR_MutexDestroy(&g_mhsi_qc_api_mutex);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        MHSI_LOG_ERROR(("QC Api Mutex deletion failed state 0x%X", sys_status));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }
#endif

    if(MHSI_INT_STATUS_OK != MHSI_DestroyMemPool())
    {
        MHSI_LOG_ERROR(("Memory Pool Deletion failed"));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    sys_status = SYSTEMUTIL_CTX_ContextDestroy(g_mhsi_thread_context);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Context Deletion failed"));
        status = MHSI_INT_STATUS_NOT_OK;
        /* no break; */
    }


    MHSI_LOG_FN_EXIT(status);
    return (status);
}


