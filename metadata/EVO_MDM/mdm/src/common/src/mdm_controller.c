/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM - Controller Module
*  File Name            : mdm_controller.c
*  Author               : Shruthi G M
*  Originated           : 5/12/11
*
*  Description          : This file will create a task, initlializes the memory
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_handle.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "memman_api.h"
#include "memman.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "dbengine_api.h"

#include "ucos.h"

/* MDM API Includes  */
#include "apimdm.h"
#include "apiofs.h"
/* MDM External Includes */
#include "content_util.h"


/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_log.h"
#include "mdm_client_interface.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_utils.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/
SYSTEMUTIL_THR_Mutex_t  g_mdm_if_mutex;
static bool             f_mdm_init_status = false;

/*!
 * \brief
 */
static SYSTEMITC_API_QUEUE          f_mdm_high_priority_q;
static SYSTEMITC_API_QUEUE          f_mdm_low_priority_q;
static SYSTEMUTIL_THR_Thread_t      f_mdm_thread;
static MEMMAN_API_MemoryPoolHandle* f_mdm_mem_pool;
static uint32_t *                   f_mdm_stack_addr;
static SYSTEMUTIL_THR_Mutex_t       f_request_info_mutex;

static bool MDM_CTRL_GetInitStatus(void);

static void* MDM_Task( void *payload);


/******************************************************************************
 *  Function Name : MDM_CTRL_SetInitStatus
 *****************************************************************************/
 /*!
 *  \brief            This function set the MDM Init Status.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_SetInitStatus(void)
{
    f_mdm_init_status = true;

    return MDM_INT_STATUS_OK;
}


/******************************************************************************
 *  Function Name : MDM_CTRL_GetInitStatus
 *****************************************************************************/
 /*!
 *  \brief            This function returns the MDM Init Status.
 *
 *  \param[in]        None
 *
 *  \return           f_mdm_init_status
 *
 *****************************************************************************/
static bool MDM_CTRL_GetInitStatus(void)
{
    return  f_mdm_init_status;
}


/******************************************************************************
 *  Function Name : MDM_CTRL_Init
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_Init()
{
    MDM_INT_STATUS mdm_status;

    MDM_DECLARE_FUNCTION("MDM_CTRL_Init");
    MDM_LOG_FN_ENTRY();

    if( true == MDM_CTRL_GetInitStatus())
    {
        mdm_status = MDM_INT_STATUS_OK;
    }
    else
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_ERROR(("mdm task creation has failed.status 0x%X",mdm_status));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}



/******************************************************************************
 *  Function Name : MDM_CTRL_CreateMutex
 *****************************************************************************/
 /*!
 *  \brief            This function Initialized all MDM Mutex.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_CreateMutex(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  sys_status = SYSTEMUTIL_STATUS_NULL_POINTER;

    MDM_DECLARE_FUNCTION("MDM_CTRL_CreateMutex");
    MDM_LOG_FN_ENTRY();

    sys_status = sys_status;
    if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                              &g_mdm_if_mutex,
                                              NULL,
                                              NULL)))
    {
        MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit g_mdm_if_mutex failed sys_status 0x%X",
                                        sys_status));
        status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_CTRL_CreateRMDMutex
 *****************************************************************************/
 /*!
 *  \brief          This function create mutex for MDM
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_CreateRMDMutex(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  sys_status = SYSTEMUTIL_STATUS_NULL_POINTER;

    MDM_DECLARE_FUNCTION("MDM_CTRL_CreateRMDMutex");
    MDM_LOG_FN_ENTRY();

    sys_status = sys_status;
    if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                              &f_request_info_mutex,
                                              NULL,
                                              NULL)))
    {
        MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X",
                                        sys_status));
        status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_CTRL_LockRMDRequestInfoMutex
 *****************************************************************************/
 /*!
 *  \brief          This function Locks Request Info Mutex
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_LockRMDRequestInfoMutex(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CTRL_LockRMDRequestInfoMutex");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&f_request_info_mutex))
    {
        status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
 *  Function Name : MDM_CTRL_UnlockRMDRequestInfoMutex
 *****************************************************************************/
 /*!
 *  \brief          This function UnLocks Request Info Mutex
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_UnlockRMDRequestInfoMutex(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CTRL_UnlockRMDRequestInfoMutex");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&f_request_info_mutex))
    {
        status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}



/******************************************************************************
 *  Function Name : MDM_Task
 *****************************************************************************/
 /*!
 *  \brief            This is to create task,queue and memory required for MDM.
 *                    To be initialized in svmtask.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void* MDM_Task( void *payload)
{
    SYSTEM_STATUS           system_status;
    MDM_INT_STATUS          mdm_ret_status = MDM_INT_STATUS_OK;
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t                event;
    size_t                payload_size = MDM_MAX_PAYLOAD_SIZE;
#else
    uint32_t                event;
    uint32_t                payload_size = MDM_MAX_PAYLOAD_SIZE;
#endif
    uint8_t                 event_payload[MDM_MAX_PAYLOAD_SIZE];
    SYSTEMITC_API_QUEUE*    queue_handle = NULL;
    uint32_t                client_type = 0;

    MDM_DECLARE_FUNCTION("MDM_Task");
    MDM_LOG_FN_ENTRY();


   /* To Avoid PC Lint Warning */
    payload = payload;

#ifdef SHIM_CPU_TASK_AFFINITY_MODEL
    OSThreadSetAffinity(UCOS_AUTO_AFFINITY);
#endif /* SHIM_CPU_TASK_AFFINITY_MODEL */

    for(;;)
    {
        MDM_LOG_INFO1(("MDM task pends on event"));

        queue_handle = &f_mdm_high_priority_q;

        /* pend on high priority Q at first */
        system_status = SYSTEMITC_API_PendEvent(queue_handle, MDM_TASK_PEND_10_MS);

        if (SYSTEMITC_OK != system_status)
        {
            queue_handle = &f_mdm_low_priority_q;

            /* pend on low priority Q if no message present in high priority Q */
            system_status = SYSTEMITC_API_PendEvent(
                                    queue_handle, MDM_TASK_PEND_FOREVER);

            MDM_LOG_INFO1(("info got in LOW Q"));
        }
        else
        {
            MDM_LOG_INFO1(("info got in HI Q"));
        }

        if(SYSTEMITC_OK == system_status)
        {
            payload_size = MDM_MAX_PAYLOAD_SIZE;

            system_status = SYSTEMITC_API_ReadEvent(queue_handle,
                                                    &event,
                                                    &event_payload[0],
                                                    &payload_size);
            if ( (SYSTEMITC_OK == system_status) &&
                 (MDM_INT_EV_DUMMY_MESSAGE != MDM_GET_EVENT(event)))

            {
                client_type = MDM_GET_CLIENT_TYPE_FROM_EVENT(event);
            
                MDM_LOG_INFO1(("client type:%u event:0x%X", client_type, event));
            
                if (client_type == (uint32_t)MDM_CM_CLIENT_TYPE_METADATA )
                {
                    /* Since mdm_mdxcim_interface is not compiled if richui alone is taken this
                     * logic is to be cehcked here*/
                    mdm_ret_status = MDM_RMD_ProcessMsg(event,
                                                      &event_payload[0],
                                                      (uint16_t)payload_size);;
                }
#ifdef ENABLE_ENC_SUPPORT
                else if ( client_type == (uint32_t)MDM_CM_CLIENT_TYPE_ENC)
                {
                    mdm_ret_status = MDM_ENC_ProcessMsg(event, &event_payload[0], (uint16_t)payload_size);
                }
#endif
                else
                {
                    mdm_ret_status = MDM_MDXCIM_ProcessMsg(event,
                                                  &event_payload[0],
                                                  (uint16_t)payload_size);
                }
                
            }
        }
    }

    /*lint -e527 -e550*/ /* To avoid PC Lint as, A portion of the program
                         cannot be reached.*/
    MDM_LOG_FN_EXIT(mdm_ret_status);
    return NULL;
}
/*lint +e527 +e550*/


/******************************************************************************
*  Function Name : MDM_CTRL_CreateTask
*****************************************************************************/
/*!
*  \brief           This function creates MDM Task.
*
*  \param[in]        None
*
*  \return           Returns the status of the request as MDM_INT_STATUS.
*                    Possible values are
*                    MDM_INT_STATUS_OK - Request executed successfully.
*                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_INT_STATUS MDM_CTRL_CreateTask(void)
{
    MDM_INT_STATUS      mdm_ret_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS       system_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t            string_length;
    char                thread_name_buffer[MDM_MAX_CONFIG_LENGTH] = {0};


    MDM_DECLARE_FUNCTION("MDM_CTRL_CreateTask");
    MDM_LOG_FN_ENTRY();

    do
    {
        system_status = SYSTEMITC_API_CreateEventQueue(&f_mdm_high_priority_q);

        if (SYSTEMITC_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM create high priority queue failed status 0x%x",
                 system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = SYSTEMITC_API_CreateEventQueue(&f_mdm_low_priority_q);

        if (SYSTEMITC_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM create low priority queue failed status 0x%x",
                 system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = SYSTEMCONFIG_OpenFile(MDM_CONFIG_FILE,
                                           &config_handle);
        if (SYSTEMCONFIG_STATUS_OK != system_status)
        {
            MDM_LOG_FATAL(("Failed to open config file status 0x%X", system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }


        string_length = MDM_MAX_CONFIG_LENGTH;
        system_status = SYSTEMCONFIG_GetStringValue(config_handle,
                                                      MDM_UTIL_SECTION_THREAD,
                                                      MDM_THREAD_NAME,
                                                      &string_length,
                                                      &thread_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM read thread name from Config File failed return status 0x%X",
                system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = SYSTEMCONFIG_CloseFile(config_handle);

        if (SYSTEMCONFIG_STATUS_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM thread config file close failed return status 0x%X",
                system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                                &f_mdm_thread,
                                MDM_CONFIG_FILE,
                                (const char *)&thread_name_buffer[0]);

        if (SYSTEMUTIL_STATUS_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM InitThreadParam failed return status %d",
                system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        mdm_ret_status = MDM_CTRL_AllocateMemory(
                                            f_mdm_thread.stacksize,
                                            (void **)&f_mdm_stack_addr);

        if (MDM_INT_STATUS_OK != mdm_ret_status)
        {
            MDM_LOG_FATAL(("MDM allocatememory() for stack size failed return status %d",
                mdm_ret_status));
            break;
        }

        system_status = SYSTEMUTIL_THR_SetStack(
                                &f_mdm_thread,
                                f_mdm_thread.stacksize,
                                f_mdm_stack_addr);
        if (SYSTEMUTIL_STATUS_OK != system_status)
        {
            MDM_LOG_FATAL(("MDM set stack size failed return status %d",
                system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = SYSTEMUTIL_THR_Create (
                                &f_mdm_thread,
                                thread_name_buffer,
                                MDM_Task,
                                NULL,
                                NULL);

        if (SYSTEMUTIL_STATUS_OK != system_status)
        {
             MDM_LOG_FATAL(("MDM thread create failed return status %d",
                system_status));
             mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    }while(false);

    MDM_LOG_FN_EXIT(mdm_ret_status);
    return (mdm_ret_status);
}



/******************************************************************************
 *  Function Name : MDM_CTRL_CreateMemPool
 *****************************************************************************/
 /*!
 *  \brief            This function creates MDM Internal Memory pool for
 *                    internal Structures.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_CreateMemPool(void)
{
    MDM_INT_STATUS      mdm_ret_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS       system_status = SYSTEM_STATUS_NOT_OK;
    uint8_t             pool_name[MDM_MAX_POOL_NAME_LEN];
    uint32_t            pool_name_len = (uint32_t)MDM_MAX_POOL_NAME_LEN;
    uint32_t            pool_size;
    SYSTEMCONFIG_HANDLE config_handle;

    MDM_DECLARE_FUNCTION("MDM_CTRL_CreateMemPool");
    MDM_LOG_FN_ENTRY();

    do
    {
        system_status = SYSTEMCONFIG_OpenFile(
                                           MDM_CONFIG_FILE,
                                           &config_handle);
        if (system_status != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to open config file status 0x%X", system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                SYSTEMCONFIG_GetStringValue(config_handle,
                                            MDM_MEM_POOL,
                                            MDM_MEM_POOL_NAME,
                                            &pool_name_len,
                                            (char*)pool_name))
        {
            MDM_LOG_FATAL(("Failed to get config string MEMORY_POOL_NAME"));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                             MDM_MEM_POOL,
                                             MDM_MEM_POOL_SIZE,
                                             &pool_size))
        {
            MDM_LOG_FATAL(("Failed to get config integer MEMORY_POOL_SIZE"));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_mdm_mem_pool,
                                                                (char*)pool_name,
                                                                NULL,
                                                                pool_size);

        if(system_status != MEMMAN_API_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to create Memory Pool status 0x%X", system_status));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("created Memory %u Pool 0x%X status 0x%X",
                            pool_size, f_mdm_mem_pool, system_status));

        if(SYSTEMCONFIG_HANDLE_INVALID != config_handle)
        {
            system_status = SYSTEMCONFIG_CloseFile(config_handle);

            if (SYSTEMCONFIG_STATUS_OK != system_status)
            {
                MDM_LOG_FATAL(("MDM thread config file close failed return status 0x%X",
                    system_status));
                mdm_ret_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }

    }while(false);

    MDM_LOG_FN_EXIT(mdm_ret_status);
    return (mdm_ret_status);
}

#ifndef MDM_MEM_STATISTICS
/******************************************************************************
 *  Function Name : MDM_CTRL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief          This function shall create the required memory as requested
 *                    by the caller in MDM Internal Memory Pool.
 *                   This is a synchronous call.
 *
 *  \param[in]      size_to_allocate    - size to allocate block
 *  \param[out]     mdm_alloc_ptr       - pointer to the allocate memory pool
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_AllocateMemory(uint32_t  size_to_allocate,
                                       void **   mdm_alloc_ptr)
{
    MDM_INT_STATUS   mdm_ret_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_CTRL_AllocateMemory");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (NULL == f_mdm_mem_pool)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("mem pool handle failed f_mdm_mem_pool:NULL"));
            break;
        }
        *mdm_alloc_ptr = MEMMAN_API_AllocStaticP(
                        f_mdm_mem_pool,
                        size_to_allocate);

        if(NULL == *mdm_alloc_ptr)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("MEMMAN_API_AllocStaticP() failed "
            "f_mdm_mem_pool: 0x%08X size_to_allocate: 0x%08X",
            f_mdm_mem_pool, size_to_allocate));
            break;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_ret_status);
    return (mdm_ret_status);
}

#else

/******************************************************************************
 *  Function Name : MDM_CTRL_AllocateMemory_Dbg
 *****************************************************************************/
 /*!
 *  \brief          This function shall create the required memory as requested
 *                    by the caller in MDM Internal Memory Pool.
 *                   This is a synchronous call.
 *
 *  \param[in]      size_to_allocate    - size to allocate block
 *  \param[out]     mdm_alloc_ptr       - pointer to the allocate memory pool
 *  \param[in]      filename            - filename
 *  \param[in]     line_no              - line_no
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_AllocateMemory_Dbg(
                            uint32_t  size_to_allocate,
                            void **   mdm_alloc_ptr,
                            uint8_t*  filename,
                            uint32_t  line_no)
{
    MDM_INT_STATUS  mdm_ret_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_CTRL_AllocateMemory_Dbg");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (NULL == f_mdm_mem_pool)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("f_mdm_mem_pool handle is NULL"));
            break;
        }
        *mdm_alloc_ptr = MEMMAN_API_AllocStaticP(
                        f_mdm_mem_pool,
                        size_to_allocate);

        if(NULL == *mdm_alloc_ptr)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("MEMMAN_API_AllocStaticP() failed "
            "f_mdm_mem_pool: 0x%08X size_to_allocate: 0x%08X",
            f_mdm_mem_pool, size_to_allocate));
            break;
        }

        MDM_LOG_WARN(("MEM_LEAK_ALLOC: "
        "Pointer : 0x%08X Size : %08d File_Name : %-50s Line_No. : %04d",
        *mdm_alloc_ptr, size_to_allocate, filename, line_no));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_ret_status);
    return (mdm_ret_status);
}

#endif


/******************************************************************************
 *  Function Name : MDM_CTRL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief          This function shall free the given memory pointer.
 *                   This is a synchronous call.
 *
 *  \param[in]      mdm_alloc_ptr - pointer to the allocate memory pool
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CTRL_FreeMemory(void * mdm_alloc_ptr)
{
    MDM_INT_STATUS   mdm_ret_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS    system_status = SYSTEM_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CTRL_FreeMemory");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == mdm_alloc_ptr)
        {
            break;
        }

        if (NULL == f_mdm_mem_pool)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("f_mdm_mem_pool handle is NULL"));
            break;
        }

        system_status = MEMMAN_API_FreeStaticP(
                                f_mdm_mem_pool,
                                mdm_alloc_ptr);

        if(MEMMAN_API_STATUS_OK != system_status)
        {
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_FATAL(("MEMMAN_API_FreeStaticP() Failed mdm_alloc_ptr: 0x%08X "
               "system_status: 0x%08X",
               mdm_alloc_ptr, system_status));
        }

#ifdef MDM_MEM_STATISTICS
    MDM_LOG_WARN(("MEM_LEAK_FREE: Pointer : 0x%08X", mdm_alloc_ptr));
#endif

    } while(false);

    MDM_LOG_FN_EXIT(mdm_ret_status);
    return (mdm_ret_status);
}


/******************************************************************************
 *  Function Name : MDM_PostEventToMDM
 *****************************************************************************/
 /*!
 *  \brief          This function shall post event to the MDM task, which in turn
 *                  would call the event handler registered by MDM during task
 *                  create.
 *                  This is a synchronous call.
 *
 *  \param[in]      event - Message event.
 *  \param[in]      payload - Payload of the event. This is variable length
 *                  parameter size should be specified by payload_size parameter.
 *  \param[in]      payload_size - Size of the payload in bytes.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MDM task was created successfully..
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_PostEventToMDM (
                    uint32_t    event,
                    void *      payload,
                    uint16_t    payload_size )
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           ret_system_status;
    MDM_EVENT_PRIORITY_TYPE priority_type;
    SYSTEMITC_API_QUEUE     *queue_handle;
    SYSTEMITC_API_QUEUE     *dummy_queue_hadnle;

    MDM_DECLARE_FUNCTION("MDM_PostEventToMDM");
    MDM_LOG_FN_ENTRY();

    priority_type = (MDM_EVENT_PRIORITY_TYPE)MDM_GET_PRIORITY(event);

    MDM_LOG_PARAMS(("Event: 0x%08X Payload:0x%08X PayloadSize: 0x%08X pri:%u",
                                            event, payload, payload_size, priority_type));

    if(MDM_EVENT_PRIORITY_TYPE_HIGH == priority_type)
    {
        queue_handle        = &f_mdm_high_priority_q;
        dummy_queue_hadnle  = &f_mdm_low_priority_q;
    }
    else
    {
        dummy_queue_hadnle  = &f_mdm_high_priority_q;
        queue_handle        = &f_mdm_low_priority_q;
    }

#ifdef ENABLE_LP64_SUPPORT
    ret_system_status = SYSTEMITC_API_PostEvent(
                                        queue_handle,
                                        (uintptr_t)event,
                                        payload,
                                        (size_t)payload_size);
#else
    ret_system_status = SYSTEMITC_API_PostEvent(
                                        queue_handle,
                                        event,
                                        payload,
                                        payload_size);
#endif

    if (SYSTEMITC_OK != ret_system_status)
    {
        MDM_LOG_FATAL(("MDM post to event queue failed return status %d",
                                                        ret_system_status));

        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else /* post dummy event in case of original event message posting success case */
    {
    /* as we are doing priority based queue, post dummy event to other queue
     * so that only we can wake up from infinite pending and process
     * with corresponding message queue
     */
    ret_system_status = SYSTEMITC_API_PostEvent(
                                    dummy_queue_hadnle,
                                    MDM_INT_EV_DUMMY_MESSAGE,
                                    NULL,
                                    0U);

    if (SYSTEMITC_OK != ret_system_status)
    {
        MDM_LOG_FATAL(("MDM post to event queue failed return status %d",
                                                        ret_system_status));

        return_status = MDM_INT_STATUS_NOT_OK;
    }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MDM_CTRL_PostTimerMsg
 *****************************************************************************/
 /*!
 *  \brief          This api will be called from RTC for each min and the same
 *                  api will post message  to Cache manager to monitor
 *                  the activity of each its client.
 *
 *  \pre            MDM task should be created successfully..
 *
 *****************************************************************************/
void MDM_CTRL_PostTimerMsg(void)
{
    uint32_t msg_event;

    MDM_DECLARE_FUNCTION("MDM_CTRL_PostTimerMsg");
    MDM_LOG_FN_ENTRY();

    if(NULL != f_mdm_stack_addr)
    {
        msg_event = MDM_INT_EV_RESCUE_TIMER;
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_LOW);
        MDM_PostEventToMDM(msg_event, NULL, 0U);
    }
    else
    {
        MDM_LOG_ERROR(("MDM msg Q was not created"));
    }
}


