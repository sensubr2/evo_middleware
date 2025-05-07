/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * provision_init.c
 * ============================
 *
 * @Author - Anto Pradiph
 * @Created date - 18-02-2021
 *
 * @brief This file contains the provision module initialization related interfaces
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "netutils.h"

#include "coredbg.h"

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "memman.h"

#include "xprov_helper.h"

#include "provision_api.h"
#include "provision_init.h"
#include "provision_platform.h"
#include "provision_http.h"
#include "provision_task.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/********************** Global Declarations ***************************************/

/********************** Static Global Declarations ********************************/
static SYSTEMITC_API_QUEUE f_provision_ev_queue = {0};
static SYSTEMUTIL_CTX_Context f_provision_sysutil_context = {0};
static uint32_t *f_provision_stack_addr = NULL;
static SYSTEMUTIL_THR_Thread_t f_provision_thread_hdl = {0};
static MEMMAN_API_MemoryPoolHandle *f_provision_memory_pool = NULL;
static PROVISION_CONFIG f_provision_configuration = {0};

static PROVISION_STATUS ConfigInit(void);
static PROVISION_STATUS MemInit(void);
static PROVISION_STATUS CreateSysutilContext(void);
static PROVISION_STATUS CreateTask(void);
static PROVISION_STATUS AlarmInit(void);
static PROVISION_STATUS ConfigTerm(void);
static PROVISION_STATUS MemTerm(void);
static PROVISION_STATUS DestroySysutilContext(void);
static PROVISION_STATUS AlarmTerm(void);
static PROVISION_STATUS DestroyQueue(void);
static int              PrintContextLog(char *msg);
static int              PrintContextError(char *msg);


/**
 * @brief   CreateQueue creates event queue for provision thread
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS CreateQueue(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Initializes the SYSTEMITC's interface APIs */
    status = SYSTEMITC_API_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Create the event queue for provision*/
        status = SYSTEMITC_API_CreateEventQueue(&f_provision_ev_queue);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            /* Terminates SYSTEMITC's interface APIs */
            SYSTEMITC_API_Term();
            ret_status = PROVISION_STATUS_FAILED;
        }
    }
    else
    {
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   ConfigInit initializes configuration module
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS ConfigInit(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE config_file_hdl = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG thread_name_length = PROVISION_MAX_THREAD_NAME_LENGTH;
    ULONG url_length = PROVISION_MAX_URL_LENGTH;
    ULONG ca_cert_path_length = PROVISION_MAX_CA_CERT_PATH_LENGTH;
    UBYTE int_val = 0;
    UBYTE count_index = 0;
    UBYTE field_name[XPROV_NAME_SIZE] = "";

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    do
    {
        /* Initialise the SYSTEMCONFIG interface.*/
        sys_status = SYSTEMCONFIG_Init();
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "SYSTEMCONFIG_Init Failed ..!!"));
            break;
        }

        /*Get the Memory pool details from PROVISION config file*/
        sys_status = SYSTEMCONFIG_OpenFile(PROVISION_CONFIG_FILE, &config_file_hdl);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Failed to open config file ..!!"));
            break;
        }
        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_MEM,
                                                    "PROVISION_MEM_POOL_SIZE",
                                                    (uint32_t*)&f_provision_configuration.mem_pool_size);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read mem pool size from cfg file"));
            break;
        }

        sys_status = SYSTEMCONFIG_GetStringValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_THREAD,
                                                    PROVISION_CFG_FILE_THREAD_NAME,
                                                    (uint32_t *)&thread_name_length,
                                                    (char *)f_provision_configuration.thread_name);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read thread name  from cfg file"));
            break;
        }

        /* Fetching the timeout after which provisioning process will be trigerred */
        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_TIMER,
                                                    "PROVISION_TRIGGER_TIMEOUT",
                                                    (uint32_t*)&f_provision_configuration.provision_trigger_timeout);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read trigger timeout from cfg file, assigning default value"));
            f_provision_configuration.provision_trigger_timeout = DEFAULT_PROV_TRIGGER_TIMER_VALUE;
        }

        /* Fetching the timeout after which provisioning process will be re-trigerred */

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_TIMER,
                                                    "PROVISION_RETRY_TIMEOUT",
                                                    (uint32_t*)&f_provision_configuration.provision_retry_timeout);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read retry timeout from cfg file, assigning default value"));
            f_provision_configuration.provision_retry_timeout = DEFAULT_PROV_TRIGGER_RETRY_TIMER_VALUE;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_TIMER,
                                                    "PROVISION_PLATFORM_ASYNC_CB_TIMEOUT",
                                                    (uint32_t*)&f_provision_configuration.xprov_async_cb_timeout);

        /* Fetching the timeout after which Xprov library callback is considered to be missing */

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read ASYNC callback timeout from cfg file, assigning default value"));
            f_provision_configuration.xprov_async_cb_timeout = DEFAULT_XPROV_ASYNC_CB_TIMER_VALUE;
        }

        sys_status = SYSTEMCONFIG_GetStringValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_SERVER_INO,
                                                    PROVISION_CFG_FILE_PROV_URL,
                                                    (uint32_t *)&url_length,
                                                    (char *)f_provision_configuration.url);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read url from cfg file... "));
            break;
        }

        sys_status = SYSTEMCONFIG_GetStringValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_MISC_CONFIG,
                                                    PROVISION_CFG_FILE_CA_CERT_PATH,
                                                    (uint32_t *)&ca_cert_path_length,
                                                    (char *)f_provision_configuration.ca_cert_path);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read ca cert file path  from cfg file..Going with the default value"));

            if (EOK != strncpy_s(f_provision_configuration.ca_cert_path,
                            PROVISION_MAX_CA_CERT_PATH_LENGTH,
                            DEFAULT_CA_FILE_PATH,
                            strlen(DEFAULT_CA_FILE_PATH)))
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed to copy default ca cert path"));
            }
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_MISC_CONFIG,
                                                    "PROVISION_GET_DRM_RETRY_COUNT",
                                                    (uint32_t*)&f_provision_configuration.get_drm_retry_count_max);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read RETRY COUNT FOR get_drm from cfg file, assigning default value"));
            f_provision_configuration.get_drm_retry_count_max = DEFAULT_GET_DRM_RETRY_COUNT_MAX;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_MISC_CONFIG,
                                                    "PROVISION_SET_PROV_STAT_TO_SRVR_RETRY_COUNT",
                                                    (uint32_t*)&f_provision_configuration.prov_stat_to_srvr_retry_count_max);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read RETRY COUNT FOR 'set prov stat to srvr' from cfg file, assigning default value"));
            f_provision_configuration.prov_stat_to_srvr_retry_count_max = DEFAULT_SEND_PROV_STAT_TO_SRVR_RETRY_COUNT_MAX;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_MISC_CONFIG,
                                                    "PROVISION_XPROV_LIB_THREAD_PRIORITY",
                                                    (uint32_t*)&f_provision_configuration.xprov_lib_thread_priority);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read xprov library thread priority from cfg file, assigning default value"));
            f_provision_configuration.xprov_lib_thread_priority = DEFAULT_XPROV_LIB_THREAD_PRIORITY;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_APP_TO_PROV,
                                                    "APP_TO_PROV_NAME_COUNT",
                                                    (uint32_t*)&int_val);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed to read APP_TO_PROV_NAME_COUNT Count(No Provision Data) from provision cfg file"));
        }
        else if (int_val > MAX_APP_TO_PROV_NAME_MAPPING)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            " Error : APP_TO_PROV_NAME_COUNT configured more than MAX_APP_TO_PROV_NAME_MAPPING"));
        }
        else
        {
            f_provision_configuration.app_to_prov_count = int_val;
            for (count_index=0;count_index < (f_provision_configuration.app_to_prov_count); count_index ++)
            {
                 (void)snprintf(field_name,
                               XPROV_NAME_SIZE,
                               "APP_NAME_%d",
                               count_index);
                 int_val = MAX_APP_NAME_SIZE_FOR_PROVISIONING;
                 sys_status = SYSTEMCONFIG_GetStringValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_APP_TO_PROV,
                                                    field_name,
                                                    (uint32_t *)&int_val,
                                                    (char *)f_provision_configuration.app_prov_mapping[count_index].app_name);

                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                    "Failed to fetch App Name from cfg file "));
                }
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " Fetched App Name at Index %d is : %s",count_index, f_provision_configuration.app_prov_mapping[count_index].app_name));
                (void)snprintf(field_name,
                               XPROV_NAME_SIZE,
                               "PROV_NAME_%d",
                               count_index);
                int_val = XPROV_NAME_SIZE;
                sys_status = SYSTEMCONFIG_GetStringValue(config_file_hdl,
                                                    PROVISION_CFG_FILE_SECTION_APP_TO_PROV,
                                                    field_name,
                                                    (uint32_t *)&int_val,
                                                    (char *)f_provision_configuration.app_prov_mapping[count_index].prov_name);
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " Fetched Prov Name at Index %d is : %s",count_index, f_provision_configuration.app_prov_mapping[count_index].prov_name));
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                    "Failed to fetch Prov Name from cfg file "));
                }
            }
       }

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provision_trigger_timeout %d",f_provision_configuration.provision_trigger_timeout));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provision_retry_timeout %d",f_provision_configuration.provision_retry_timeout));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprov_async_cb_timeout %d",f_provision_configuration.xprov_async_cb_timeout));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov url %s",f_provision_configuration.url));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ca_cert_path  %s",f_provision_configuration.ca_cert_path));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "get_drm_retry_count  %d",f_provision_configuration.get_drm_retry_count_max));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov_stat_to_srvr_retry_counturl %d",f_provision_configuration.prov_stat_to_srvr_retry_count_max));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "xprov_lib_thread_priority %d",f_provision_configuration.xprov_lib_thread_priority));

        ret_status = PROVISION_STATUS_SUCCESS;

        SYSTEMCONFIG_CloseFile(config_file_hdl);
    }while(0);
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   MemInit initializes sub module for memory
 *          creates the memory pool for provision  to use
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS MemInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_file_hdl = SYSTEMCONFIG_HANDLE_INVALID;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /*Initialize the memman module*/
    status = MEMMAN_API_Init();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (f_provision_configuration.mem_pool_size > 0)
        {
            /*Create a memory pool for PROVISION internal use*/
            status = MEMMAN_API_MemoryPoolCreateP(&f_provision_memory_pool, PROVISION_MEM_POOL_NAME, 0,
                                                  NULL, f_provision_configuration.mem_pool_size, MEMMAN_API_MEMORY_POOL_NO_CHUNK,0);
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Mem pool size read from cfg file is invalid ..!!"));
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            MEMMAN_API_Term();
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "MEMMAN_API_Init failed ..!!"));
    }
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   Provision_ReallocateMem - wrapper for memman re-allocate API
 *
 * @param   pointer to the previously allocated memory
 *          size of memory to be re-allocated
 *
 * @return  pointer to the newly allocated memory on success
 *          NULL on failure
 */
void *Provision_ReallocateMem(void* old_ptr, uint32_t size_to_allocate)
{
    void *provision_realloc_ptr = NULL;

    if(f_provision_memory_pool != NULL)
    {
        /* re-allocates requrested memory from provision module memory pool  */
        provision_realloc_ptr = MEMMAN_API_ReallocStaticP(f_provision_memory_pool, old_ptr, size_to_allocate);
    }
    return provision_realloc_ptr;
}


/**
 * @brief   Provision_AllocateMem - wrapper for memman allocate API
 *
 * @param   size fo memory to be allocated
 *
 * @return  pointer to the allocated memory on success
 *          NULL on failure
 */
void *Provision_AllocateMem(uint32_t size_to_allocate)
{
    void *provision_alloc_ptr = NULL;

    if(f_provision_memory_pool != NULL)
    {
        /* allocates requrested memory from provision module memory pool  */
        provision_alloc_ptr = MEMMAN_API_AllocStaticP(f_provision_memory_pool,size_to_allocate);
    }
    return provision_alloc_ptr;
}

/**
 * @brief   Provision_FreeMem - wrapper for memman free API
 *
 * @param   pointer to be freed
 *
 * @return  SYSTEM_STATUS_OK  on Success
 *          SYSTEM_STATUS_NOT_OK  on failure.
 */
SYSTEM_STATUS Provision_FreeMem(void *provision_alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if(f_provision_memory_pool != NULL)
    {
        /* releases the memory to provision module memory pool  */
        status = MEMMAN_API_FreeStaticP(f_provision_memory_pool,provision_alloc_ptr);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to free mem ..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Mem pool is NULL ..!!"));
    }

    return status;
}

/**
 * @brief   dummy API definition for SYSTEMUTIL_CTX_ContextCreate
 * @param   msg to print
 * @return  0 always
 */
static int PrintContextLog(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/**
 * @brief   dummy API definition for SYSTEMUTIL_CTX_ContextCreate
 * @param   none
 * @return  0 always
 */
static int PrintContextError(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/**
 * @brief   AlarmInit initializes the timer module
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS AlarmInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Initializes the System Timer module */
    status = SYSTEMALARM_Init();

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to initialize alarm ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   CreateSysutilContext creates sysutil context
 *          and cache it in global varibale for further use
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS CreateSysutilContext(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /*Create a system util context for provision module*/
    status = SYSTEMUTIL_CTX_ContextCreate(&f_provision_sysutil_context,
                                          Provision_AllocateMem,
                                          Provision_FreeMem,
                                          PrintContextLog,
                                          PrintContextError);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ret_status = PROVISION_STATUS_FAILED;
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to create context ..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   ConfigTerm terminaes the configuration module
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS ConfigTerm(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Terminate the system config interface */
    sys_status = SYSTEMCONFIG_Term();

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "SYSTEMCONFIG_Term Failed ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   MemTerm terminates the memory sub module
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS MemTerm(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /*Destroy the memory pool created for provision module, Null check available in the API*/
    sys_status = MEMMAN_API_MemoryPoolDestroyP(f_provision_memory_pool);

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        /*Term memman instance cretaed for provision module*/
        sys_status = MEMMAN_API_Term();
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            ret_status = PROVISION_STATUS_SUCCESS;
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "MEMMAN_API_Term Failed ..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "MEMMAN_API_MemoryPoolDestroyP Failed ..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   DestroySysutilContext destroys sysutil context
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS DestroySysutilContext(void)
{
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Destroys the sytem util context created for provision module.
       Validation of input context done in the API. */
    sys_status = SYSTEMUTIL_CTX_ContextDestroy(f_provision_sysutil_context);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "SYSTEMUTIL_CTX_ContextDestroy Failed ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   AlarmTerm terminates the timer module
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS AlarmTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Terminates the system timer module */
    status = SYSTEMALARM_Term();

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to terminate alarm ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
 * @brief   DestroyQueue destroys the event queue
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS DestroyQueue(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /*Destroy the event queue created for provision module*/
    status = SYSTEMITC_API_DeleteEventQueue(&f_provision_ev_queue);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Terminate SYSTEMITC's interface API*/
        status = SYSTEMITC_API_Term();

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            ret_status = PROVISION_STATUS_FAILED;
        }
    }
    else
    {
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/**
/**
 * @brief   CreateTask reads thread
 *          configuration from config file,allocate memory
 *          for thread stack and set and creates the thread
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
static PROVISION_STATUS CreateTask(void)
{
    SYSTEM_STATUS cfg_file_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS util_thr_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG string_length = PROVISION_MAX_THREAD_NAME_LENGTH;
    uint32_t **provision_thr_stack = &f_provision_stack_addr;
    SYSTEMUTIL_THR_Thread_t *provision_thread_hdl = &f_provision_thread_hdl;
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /* Read the config file and initialize the thread parameters */
    util_thr_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(provision_thread_hdl,
                                      PROVISION_CONFIG_FILE,(const char *)f_provision_configuration.thread_name);

    if(SYSTEM_STATUS_IS_OK(util_thr_status))
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_CreateTask","Thread init done. Thread prio: %d, Thread stacksize: %u",
                                                                    provision_thread_hdl->prio,provision_thread_hdl->stacksize));
        *provision_thr_stack = Provision_AllocateMem(provision_thread_hdl->stacksize);
        if(*provision_thr_stack != NULL)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_CreateTask","Memory allocated for stack"));

            /* Set the Thread stack */
            SYSTEMUTIL_THR_SetStack(provision_thread_hdl,provision_thread_hdl->stacksize,*provision_thr_stack);

            /* create the provison_task thread */
            util_thr_status = SYSTEMUTIL_THR_Create(provision_thread_hdl,
                        (const char *)f_provision_configuration.thread_name, Provision_Task, NULL, f_provision_sysutil_context);

            if(SYSTEM_STATUS_IS_OK(util_thr_status))
            {
                ret_status = PROVISION_STATUS_SUCCESS;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_CreateTask","Thread creation failed"));
                /*Free the memory allocated for stack size*/
                Provision_FreeMem(*provision_thr_stack);
                *provision_thr_stack = NULL;
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_CreateTask","Memory not allocated for stack"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_CreateTask","Thread handle not intialized"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",ret_status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/**
 * @brief   Provision_GetEventQueue returns the pointer to the event
 *          queue created for Provision module
 * @param   none
 *
 * @return  pointer to the system itc queue
 */
SYSTEMITC_API_QUEUE* Provision_GetEventQueue(void)
{
    return &f_provision_ev_queue;
}

/**
 * @brief   Provision_GetConfigutation returns the pointer to the
 *          configuration created for Provision module
 * @param   none
 *
 * @return  pointer to the provision configuration
 */
PROVISION_CONFIG* Provision_GetConfigutation(void)
{
    return &f_provision_configuration;
}

/**
 * @brief   Provision_GetProvNameByAppName returns the
 *          prov_name mapped to the requested app_name
 *
 * @param   app_name and prov_name
 *
 * @return  PROVISION_STATUS_SUCCESS on success or PROVISION_STATUS_FAILED on failure.
 */
PROVISION_STATUS Provision_GetProvNameByAppName(uint8_t* app_name, uint8_t* prov_name)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    int count=0;
    int diff= 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if((NULL == app_name) || (NULL == prov_name))
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Input arguement(app_name/prov_name) is NULL !!"));
        return status;
    }

    if(0 == f_provision_configuration.app_to_prov_count)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provision Data not configured PROVISION_CFG_FILE_SECTION_APP_TO_PROV  !!"));
        return status;
    }

    for(count=0 ; count < (f_provision_configuration.app_to_prov_count) ; count++)
    {
        if(EOK == strncmp_s(app_name,MAX_APP_NAME_SIZE_FOR_PROVISIONING,f_provision_configuration.app_prov_mapping[count].app_name,strnlen_s(f_provision_configuration.app_prov_mapping[count].app_name, MAX_APP_NAME_SIZE_FOR_PROVISIONING),&diff))
        {
            if (diff == FALSE)
            {
                if (EOK == strncpy_s(prov_name, XPROV_NAME_SIZE, f_provision_configuration.app_prov_mapping[count].prov_name, strnlen_s(f_provision_configuration.app_prov_mapping[count].prov_name, XPROV_NAME_SIZE)))
                {
                    status = PROVISION_STATUS_SUCCESS;
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "output provision name : %s..!!",prov_name));
                    break;
                }
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "string compare fails [safec] ..!!"));
        }

        if(count == (f_provision_configuration.app_to_prov_count-1))
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "INPUT app_name: %s is not Configured in provision config file \n\n",app_name));
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return status;
}



/**
 * @brief   Provision_Init invokes the initialization of sub modules
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_Init(void)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    do
    {
        status = ConfigInit();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize configuration  ..!!"));
            break;
        }

        status = MemInit();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize memory module  ..!!"));
            break;
        }

        status = CreateSysutilContext();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize system util context  ..!!"));
            break;
        }

        status = Provision_HttpInit();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize htpp module  ..!!"));
            break;
        }

        status = Provision_PlatformInit(f_provision_configuration.xprov_lib_thread_priority);
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize Xprov Helper library ..!!"));
            break;
        }

        status = AlarmInit();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to initialize Timer module  ..!!"));
            break;
        }

        status = CreateQueue();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to create queue for htread  ..!!"));
            break;
        }

        status = CreateTask();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to create provision  thread  ..!!"));
            break;
        }
    }
    while(0);

    status = PROVISION_STATUS_SUCCESS; /* Dummy update for now */

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d",status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return status;
}

/**
 * @brief   Provision_Term releases the resources acquired
 *          during init for graceful termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_Term(void)
{
    PROVISION_STATUS status = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    do
    {
        status = ConfigTerm();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to terminate configuration  ..!!"));
            break;
        }

        status = MemTerm();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to terminate Mem module..!!"));
            break;
        }

        status = DestroySysutilContext();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to destroy sys util context  ..!!"));
            break;
        }

        status = Provision_HttpTerm();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to terminate HTTP module  ..!!"));
            break;
        }

        status = Provision_PlatformTerm();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to release platform  resources ...!!"));
            break;
        }

        status = AlarmTerm();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to terminate timer module  ..!!"));
            break;
        }

        status = DestroyQueue();
        if (status != PROVISION_STATUS_SUCCESS)
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "failed to destroy queue  ..!!"));
            break;
        }
    }while(0);

    status = PROVISION_STATUS_SUCCESS; /* Dummy update for temporary purpose */

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "ret_status %d", status));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return status;
}

