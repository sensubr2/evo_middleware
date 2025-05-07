/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Manager to process all MHC events
*  File Name           : mhc_mgr.c
*  Author              : Ramesh Babu P
*  Originated          : 10/11/2008
*
*  Description         : MHC Manager to process all MHC events
*
******************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"

#define MHC_UTIL_SECTION_THREAD    "SYSTEMUTIL_THREAD"
#define MHC_KEYWORD_THREAD_NAME    "MHC_THREAD_NAME"

#define MHC_UTIL_SECTION_MEMPOOL   "MHC_UTIL_MEMPOOL"
#define MHC_KEYWORD_POOL_SIZE      "MHC_MEM_POOL_SIZE"
#define MHC_KEYWORD_POOL_NAME      "MHC_MEM_POOL_NAME"

#define MHC_MAX_CONFIG_LENGTH      (25)
#define MHC_TASK_PEND_FOREVER      (SYSTEMITC_API_PEND_FOREVER)
#define MHC_MAX_PAYLOAD_SIZE       (255)

static SYSTEMITC_API_QUEUE              f_mhc_queue_handle;
static uint32_t *                       f_mhc_stack_addr;
static MEMMAN_API_MemoryPoolHandle *    f_mem_pool_handle;
static void *                           f_mhc_context_alloc;
SYSTEMUTIL_CTX_Context                  f_mhc_sytemutil_ctx;
SYSTEMUTIL_THR_Thread_t                 f_mhc_thread;

SYSTEM_STATUS MHC_MEM_POOL_CtxFreeMem(void *ptBuffer);
void* MHC_MEM_POOL_CtxAllocMem(uint32_t size);
int MHC_CtxPrintError(char *msg);
int MHC_CtxPrintLog(char *msg);

/******************************************************************************
 *  Function Name : MHC_EventHandler
 *****************************************************************************/
 /*!
 *  \brief        : Event handler for MHC.
 *
 *  \param[in]    : event - Event value.
 *  \param[in]    : event_payload - Event payload.
 *  \param[in]    : payload_size - Event payload size.
 *
 *  \changes      : None
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_EventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_EventHandler");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);
    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("Event: 0x%08X Payload: "
        "0x%08X PayloadSize: 0x%08X",
        event, event_payload, payload_size));

    switch(event & MHC_INT_SUB_MASK)
    {
        case MHC_INT_EV_MODULE_BASE:
            return_status = MHC_MODULE_ActionHandler (
                                event,
                                event_payload,
                                payload_size );
            break;

        case MHC_INT_EV_SESSION_BASE:
            return_status = MHC_SESSION_ActionHandler (
                                event,
                                event_payload,
                                payload_size );
            break;

        case MHC_INT_EV_CLIENT_BASE:
            return_status = MHC_CLIENT_ActionHandler (
                                event,
                                event_payload,
                                payload_size );
            break;

        default:
            break;
    }
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

#if DIAG_DEBUG_LEVEL >= 2
static char * f_session_state[] = {
    "INVALID",
    "IDLE",
    "CREATED",
    "SUSPEND_REQUEST_IN_PROGRESS",
    "SUSPENDED",
    "RESUME_REQUEST_IN_PROGRESS",
    "DESTROY_REQUEST_IN_PROGRESS",
    "PURGING_IN_PROGRESS"
};

static char * f_module_state[] = {
    "INVALID",
    "IDLE",
    "REQUESTED",
    "PENDING",
    "SCHEDULED",
    "UPDATING",
    "OPENED",
    "CLOSED",
    "DELETING",
    "PURGING",
    "SUSPENDED"
};
/******************************************************************************
 *  Function Name : MHC_DEBUG_UpdateState
 *****************************************************************************/
 /*!
 *  \brief        : Debug function to print the state transition of MHC.
 *
 *****************************************************************************/
void MHC_DEBUG_UpdateState (
            MHC_API_HANDLE_TYPE     handle_type,
            MHC_API_HANDLE          handle,
            uint32_t                prev_state,
            uint32_t                new_state )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info;

    DIAG_DECLARE_FUNCTION("MHC_DEBUG_UpdateState");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    switch (handle_type)
    {
        case MHC_API_HANDLE_TYPE_MODULE:
            session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                              handle);
            if (NULL == session_info)
            {
                DIAG_LOG_INFO(MHC_TRACE_INFO,
                    ("Mod hndl 0x%X of session 0x%X mod state '%s' -> '%s' "
                    "sess state '%s' FAILED return_stauts:0x%x ",
                    handle,
                    0,
                    f_module_state[prev_state], f_module_state[new_state],
                    f_session_state[MHC_SESSION_STATE_INVALID],
                    return_status));
            }
            else
            {
                DIAG_LOG_INFO(MHC_TRACE_INFO,
                   ( "Mod hndl 0x%X of session 0x%X mod state '%s' -> '%s' "
                    "sess state '%s' ",
                    handle,
                    session_info->handle,
                    f_module_state[prev_state], f_module_state[new_state],
                    f_session_state[session_info->state]));
            }
            break;

        case MHC_API_HANDLE_TYPE_SESSION:
            DIAG_LOG_INFO(MHC_TRACE_INFO,
                ("Sess hndl 0x%X state '%s' -> '%s'",
                handle, f_session_state[prev_state], f_session_state[new_state]));
            break;

        default:
            break;
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, 0);
}
#endif /* DIAG_DEBUG_LEVEL >= 2 */

/******************************************************************************
*  Function Name : MHCMW_Task
*****************************************************************************/
/*!
*  \brief          MHC task to process all the MHC events.
*
*  \param[in]      payload - payload data
*
*
*  \return         None.
*
*  \pre            None.
*
*  \post           None.
*
*****************************************************************************/
static void* MHCMW_Task ( void *payload)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS     ret_system_status;
    uint32_t          event;
    char              event_payload[MHC_MAX_PAYLOAD_SIZE];
    uint32_t          payload_size = MHC_MAX_PAYLOAD_SIZE;

    DIAG_DECLARE_FUNCTION("MHCMW_Task");

    /* To Avoid PC Lint Warning */
    payload = payload;

    for(;;)
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO, ("MHC task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
                                &f_mhc_queue_handle,MHC_TASK_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
             DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC Pend on event failed return status %x",
                ret_system_status));
        }
        else
        {
            payload_size = MHC_MAX_PAYLOAD_SIZE;
            ret_system_status = SYSTEMITC_API_ReadEvent(&f_mhc_queue_handle,
                                                        &event,
                                                        &event_payload[0],
                                                        &payload_size);
            if (SYSTEMITC_OK ==  ret_system_status)
            {
                if (event != MHC_INT_EV_SHUTDOWN_TASK)
                {
                    return_status = MHC_EventHandler(event,
                                                     &event_payload[0],
                                                     (uint16_t)payload_size);
                }
                else
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,
                                ("MHCMW_Task getting returned! Task ends"));
                    break;
                }
            }
            else
            {
                DIAG_LOG_FATAL(MHC_TRACE_INFO,
                    ("MHC Read event failed return status %x",
                    ret_system_status));
            }
        }
    }

    /*lint -e550*/ /* To avoid PC Lint as, A portion of the program
                         cannot be reached.*/
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return NULL;
}
/*lint +e550*/

/******************************************************************************
*  Function Name : MHC_MEM_POOL_CtxAllocMem
*****************************************************************************/
/*!
*  \brief          On contect create.The mem pool handle is specified to allocate memory
*
*  \return
*
*  \pre           Pool ctreate is successfull
*
*  \post
*
*****************************************************************************/
void* MHC_MEM_POOL_CtxAllocMem(uint32_t size)
{
    MHC_MEM_POOL_AllocateMemory(size, &f_mhc_context_alloc);
    return (f_mhc_context_alloc);
}


/******************************************************************************
*  Function Name : MHC_MEM_POOL_CtxFreeMem
*****************************************************************************/
/*!
*  \brief         This function frees the memory
*
*  \return
*
*  \pre          Pool ctreate is successfull
*
*  \post
*
*****************************************************************************/
SYSTEM_STATUS MHC_MEM_POOL_CtxFreeMem(void *ptBuffer)
{
    /* To Avoid PC Lint Warning */
    ptBuffer = ptBuffer;

   MHC_MEM_POOL_FreeMemory(f_mhc_context_alloc);
   return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************
*  Function Name : MHC_CtxPrintError
*****************************************************************************/
/*!
*  \brief      To print error logs which can be used by system utils.
*
*  \return
*
*  \pre        context is successfully created
*
*  \post
*
*****************************************************************************/
int MHC_CtxPrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("MHC_CtxPrintError");

    /* To Avoid PC Lint Warning */
    msg = msg;

    DIAG_LOG_FATAL(MHC_TRACE_INFO,("%s",msg));
    return 0;
}


/******************************************************************************
*  Function Name : MHC_CtxPrintLog
*****************************************************************************/
/*!
*  \brief          To print logs whose context can be used by system utils
*
*  \return
*
*  \pre           context is successfully created
*
*  \post
*
*****************************************************************************/
int MHC_CtxPrintLog(char *msg)
{
    DIAG_DECLARE_FUNCTION("MHC_CtxPrintLog");

    /* To Avoid PC Lint Warning */
    msg = msg;

    DIAG_LOG_FATAL(MHC_TRACE_INFO,("%s",msg));
    return 0;
}
/******************************************************************************
*  Function Name : MHC_Task_Create
*****************************************************************************/
/*!
*  \brief          This function shall create the task to be used by MHC.
*                  This function is also expected to create a resource like
*                  message queue that can port event/message to the created
*                  task. This will be called by MHC when it enters the run
*                  level prepare.Middleware shall use task priority, task id,
*                  stack size and message queue size as define by
*                  MHC_TASK_PRIORITY, MHC_TASK_ID, MHC_TASK_STACK_SIZE and
*                  MHC_QUE_SIZE respectively.
*                  It is expected that any event posted to the MHC task,
*                  it shall call given event handler function with the event
*                  and payload.
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall create message queue(or similar IPC
*                      mechanism) along with task to be used by MHC.
*
*  \param[in]      event_handler_fnc - Event handler callback function to be
*                  called by MHC task for every event posted to the MHC
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC has been at initial run level..
*
*  \post           MHC task along with message queue resource will be created
*                  by middleware and it is in running state.
*
*****************************************************************************/
MHC_API_STATUS MHC_Task_Create (void)
{
    SYSTEM_STATUS           ret_system_status;
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE     cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                string_length;
    char                    thread_name_buffer[MHC_MAX_CONFIG_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("MHC_Task_Create");

    do
    {
        ret_system_status = SYSTEMITC_API_CreateEventQueue(&f_mhc_queue_handle);

        if (SYSTEMITC_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC create event queue failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_OpenFile(MHC_CONFIG_FILE, &cfg_handle);

        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) && (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC Open Config File failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        string_length = MHC_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                                      MHC_UTIL_SECTION_THREAD,
                                                      MHC_KEYWORD_THREAD_NAME,
                                                      &string_length,
                                                      &thread_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC read thread name from Config File failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);

        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
               ("MHC thread config file close failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                                &f_mhc_thread,
                                MHC_CONFIG_FILE,
                                (const char *)&thread_name_buffer[0]);

        if (SYSTEMUTIL_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC InitThreadParam failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status = MHC_MEM_POOL_AllocateMemory (
                                            f_mhc_thread.stacksize,
                                            (void **)&f_mhc_stack_addr);

        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC MHC_MEM_POOL_AllocateMemory() failed return status %d",
                return_status));
            break;
        }
        else
        {
            if(NULL == f_mhc_stack_addr)
            {
                DIAG_LOG_FATAL(MHC_TRACE_INFO,
                    ("MHC_MEM_POOL_AllocateMemory() failed f_mhc_stack_addr: NULL"));
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }
        }

        ret_system_status = SYSTEMUTIL_THR_SetStack(
                                &f_mhc_thread,
                                f_mhc_thread.stacksize,
                                f_mhc_stack_addr);
        if (SYSTEMUTIL_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC set stack size failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMUTIL_CTX_ContextCreate(
                                 &f_mhc_sytemutil_ctx,
                                 (SYSTEMUTIL_CTX_AllocMemFunc) MHC_MEM_POOL_CtxAllocMem,
                                 (SYSTEMUTIL_CTX_FreeMemFunc)  MHC_MEM_POOL_CtxFreeMem,
                                 (SYSTEMUTIL_CTX_PrintMsgFunc) MHC_CtxPrintLog,
                                 (SYSTEMUTIL_CTX_PrintErrFunc) MHC_CtxPrintError);
        if (SYSTEMUTIL_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC CONTEXT create failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMUTIL_THR_Create (
                                &f_mhc_thread,
                                thread_name_buffer,
                                MHCMW_Task,
                                NULL,
                                f_mhc_sytemutil_ctx);

        if (SYSTEMUTIL_STATUS_OK != ret_system_status)
        {
             DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC thread create failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

    }while(false);
    DIAG_LOG_INFO(MHC_TRACE_INFO,
                ("MHC thread return status cmcf:%x mhc:%x",
                ret_system_status,return_status));
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_Task_Delete
*****************************************************************************/
/*!
*  \brief          This function shall stop and delete the task along with
*                  resources like message queue used by MHC. This will be called
*                  by MHC when it enters the run level shutdown.
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall delete message queue(or similar IPC
*                      mechanism) created for the task during this call.
*
*  \param          None
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC has been at prepare / active run level and MHC task
*                  was created successfully.
*
*  \post           MHC task along with message queue will be removed
*                  by middleware.
*****************************************************************************/
MHC_API_STATUS MHC_Task_Delete (void)
{
    MHC_API_STATUS                      return_status = MHC_API_STATUS_OK;
    MHC_PL_SHUTDOWN_TASK                task_payload;
    MHC_PL_CLIENT_DESTROY_ALL_CLIENT    client_payload;

    DIAG_DECLARE_FUNCTION("MHC_Task_Delete");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* once CMCF fixes NULL payload bug, then this payload parameter can be
       as NULL passed */
    return_status = MHC_PostEventToMHC (
                            MHC_INT_EV_CLIENT_DESTROY_ALL_CLIENT,
                            &client_payload,
                            sizeof(client_payload));

    return_status = MHC_PostEventToMHC (
                            MHC_INT_EV_SHUTDOWN_TASK,
                            &task_payload,
                            sizeof(task_payload));

    if (SYSTEMUTIL_STATUS_OK !=
            SYSTEMUTIL_THR_Join(&f_mhc_thread,NULL))
    {
         return_status = MHC_API_STATUS_NOT_OK;
         DIAG_LOG_ERROR(MHC_TRACE_INFO,
            ("thread join failed"));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_PostEventToMHC
*****************************************************************************/
/*!
*  \brief          This function shall post event to the MHC task, which in turn
*                  would call the event handler registered by MHC during task
*                  create.
*                  This is a synchronous call.
*
*  \param[in]      event - Message event.
*  \param[in]      payload - Payload of the event. This is variable length
*                  parameter size should be specified by payload_size parameter.
*  \param[in]      payload_size - Size of the payload in bytes.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC task was created successfully..
*
*  \post           Middleware shall post event to MHC task along with
*                  given payload.
*
*****************************************************************************/
MHC_API_STATUS MHC_PostEventToMHC (
                    uint32_t    event,
                    void *      payload,
                    uint16_t    payload_size )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    DIAG_DECLARE_FUNCTION("MHC_PostEventToMHC");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);
    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("Event: 0x%08X Payload: "
        "0x%08X PayloadSize: 0x%08X",
        event, payload, payload_size));

    ret_system_status = SYSTEMITC_API_PostEvent(
                            &f_mhc_queue_handle,event,payload,payload_size);

    if (SYSTEMITC_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(MHC_TRACE_INFO,
            ("MHC post to event queue failed return status %d event 0x%x",
            ret_system_status, event));
        return_status = MHC_API_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}


/******************************************************************************
*  Function Name : MHC_MEM_POOL_Create
*****************************************************************************/
/*!
*  \brief          This function shall read the config file from the default location
*                   for the size aand pool name and makes a call to create
*                   a MHC partition in memory  pool
*                    This is a synchronous call.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*
*  \pre            MHC init was successfully..
*
*  \post
*
*****************************************************************************/
MHC_API_STATUS MHC_MEM_POOL_Create (void)
{
    SYSTEM_STATUS                 ret_system_status;
    MHC_API_STATUS                return_status = MHC_API_STATUS_OK;
    MEMMAN_API_MemoryPoolHandle * mhc_mem_pool = NULL;
    SYSTEMCONFIG_HANDLE           cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                      mhc_pool_size;
    uint32_t                      string_length;
    char                          mempool_name_buffer[MHC_MAX_CONFIG_LENGTH];

    DIAG_DECLARE_FUNCTION("MHC_MEM_POOL_Create");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(MHC_CONFIG_FILE, &cfg_handle);

        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC Open Config File failed return status 0x%X %lu",
                ret_system_status,cfg_handle));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                        MHC_UTIL_SECTION_MEMPOOL,
                                                        MHC_KEYWORD_POOL_SIZE,
                                                        &mhc_pool_size);

        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read stack size failed return status 0x%X",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        string_length = MHC_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                                      MHC_UTIL_SECTION_MEMPOOL,
                                                      MHC_KEYWORD_POOL_NAME,
                                                      &string_length,
                                                      &mempool_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC read thread name from Config File failed return status 0x%X",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                    &mhc_mem_pool,
                                    &mempool_name_buffer[0],
                                    NULL,
                                    mhc_pool_size);
        if ((MEMMAN_API_STATUS_OK != ret_system_status) || (NULL == mhc_mem_pool))
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC Create Memory Pool failed return status 0x%X",
                ret_system_status));
            break;
        }
        f_mem_pool_handle = mhc_mem_pool;

    } while(false);

    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_handle)
    {
        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);

        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC thread config file close failed return status 0x%X",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);

}

/******************************************************************************
*  Function Name : MHC_MEM_POOL_Destroy
*****************************************************************************/
/*!
*  \brief          This function destroys the MHC memory pool
*                  This is a synchronous call.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*
*  \pre            MHC init was successfully..
*
*  \post
*
*****************************************************************************/
MHC_API_STATUS MHC_MEM_POOL_Destroy (void)
{
    SYSTEM_STATUS  system_status;
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_MEM_POOL_Destroy");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    system_status = MEMMAN_API_MemoryPoolDestroyP(f_mem_pool_handle);
    if (MEMMAN_API_STATUS_OK != system_status)
    {
        return_status = MHC_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(MHC_TRACE_INFO, ("MEMMAN_API_MemoryPoolDestroyP() failed "
            "with status: 0x%08X",
            system_status));
    }
    else
    {
        return_status = MHC_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_MEM_POOL_AllocateMemory
*****************************************************************************/
/*!
*  \brief          This function shall create the required memory as requested
*                    by the caller.
*                   This is a synchronous call.
*
*  \param[in]      size_to_allocate - size to allocate block
*  \param[out]     mhc_alloc_ptr - pointer to the allocate memory pool
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                     Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC pool is successfully created.
*
*  \post
*****************************************************************************/
MHC_API_STATUS MHC_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   mhc_alloc_ptr)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_MEM_POOL_AllocateMemory");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (NULL == f_mem_pool_handle)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
               ("mem pool handle failed mhc_alloc_handle:NULL"));
            break;
        }

        *mhc_alloc_ptr = MEMMAN_API_AllocStaticP(
                                f_mem_pool_handle,
                                size_to_allocate);

        if(NULL == *mhc_alloc_ptr)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
               ("MEMMAN_API_AllocStaticP() failed "
               "f_mem_pool_handle: 0x%08X size_to_allocate: 0x%08X",
               f_mem_pool_handle, size_to_allocate));
               break;
        }

        return_status = MHC_API_STATUS_OK;
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_MEM_POOL_FreeMemory
*****************************************************************************/
/*!
*  \brief          This function shall free the given memory pointer.
*                   This is a synchronous call.
*
*  \param[in]      mhc_alloc_ptr - pointer to the allocate memory pool
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                     Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC pool is successfully created.
*
*  \post
*****************************************************************************/
MHC_API_STATUS MHC_MEM_POOL_FreeMemory (void * mhc_alloc_ptr)
{
//    MEMMAN_API_MemoryPoolHandle *   mhc_pool_handle;
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   system_status;

    DIAG_DECLARE_FUNCTION("MHC_MEM_POOL_FreeMemory");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (NULL == f_mem_pool_handle)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
               ("mem pool handle failed mhc_alloc_handle:NULL"));
            break;
        }

        system_status = MEMMAN_API_FreeStaticP(
                                f_mem_pool_handle,
                                mhc_alloc_ptr);

        if(MEMMAN_API_STATUS_OK != system_status)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
               ("MEMMAN_API_FreeStaticP() Failed mhc_alloc_ptr: 0x%08X "
               "system_status: 0x%08X",
               mhc_alloc_ptr, system_status));
        }

        /* ALL IS WELL */
        return_status = MHC_API_STATUS_OK;
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

