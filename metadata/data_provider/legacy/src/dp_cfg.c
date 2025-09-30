/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP API
*  File Name           : dp_cfg.c
*  Author              : Naveen
*  Originated          : 22-Apr-2015
*
*  Description         : DP Configuration APIs implementation.
*
******************************************************************************/

/* includes */
#include <stdio.h>

/* System Includes */
#include "type.h"
#include "apitype.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "memman.h"
#include "systemconfig.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* VWS Includes */
#include "vws_json.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_cfg.h"
#include "dp_log.h"
#include "dpa_json.h"
#include "dpa_json_cmdc.h"



/************************internal variables**********************************/
static MEMMAN_API_MemoryPoolHandle*  f_dp_mem_pool = NULL;
THREADPOOL_API_POOLHANDLE g_dp_threadpool_handle = 0U;
DP_LEGACY_GENERIC_CONFIG_PARAM dp_legacy_generic_config = { DP_DEFAULT_CONTENT_RESULT_COUNT,
                                                            DP_DEFAULT_SERVICE_RESULT_COUNT,
                                                            DP_DEFAULT_PPS_RESULT_COUNT,
                                                            DP_MAX_BROADCASTER_NAME_LEN,
                                                            DP_DEFAULT_BROADCASTER_NAME
                                                          };
/******************************************************************************/

SYSTEM_STATUS DPA_CFG_ThreadPoolInit(void)
{
    SYSTEM_STATUS ret = DP_API_STATUS_NOT_OK;
    uint32_t string_len = 0U;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    THREADPOOL_API_POOLPARAMS pool_params;
    THREADPOOL_ATTR_t pool_attr;

    DP_DECLARE_FUNCTION (("DPA_CFG_ThreadPoolInit"));
    DP_LOG_FN_ENTRY();

    do
    {
        memset(&pool_params, 0, sizeof(THREADPOOL_API_POOLPARAMS));
        memset(&pool_attr, 0, sizeof(THREADPOOL_ATTR_t));

        string_len = sizeof(pool_params.pool_name);

        /* Read config file */
        if (!SYSTEM_STATUS_IS_OK( ret = SYSTEMCONFIG_Init() ))
        {
            DP_LOG_FATAL(("Cannot init SYSTEMCONFIG"));
            break;
        }

        if( !SYSTEM_STATUS_IS_OK( ret = SYSTEMCONFIG_OpenFile( CONFIG_FILE, &cfg_file_handle) ) )
        {
            DP_LOG_ERROR(("Cannot open config file"));
            cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            break;
        }

        if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                    "SYSTEMUTIL_THREAD",
                                                                    "VWS_DP_THREAD_STACKSIZE",
                                                                    &pool_attr.stackSize)))
        {
            DP_LOG_ERROR(("Failed to get thread stack size flags"));
            break;
        }

        if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                    "SYSTEMUTIL_THREAD",
                                                                    "VWS_DP_THREAD_PRIO",
                                                                    (uint32_t *) &pool_attr.threadprio)))
        {
            DP_LOG_ERROR(("Failed to get thread priority flags"));
            break;
        }
        if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetStringValue(  cfg_file_handle,
                                                                     "SYSTEMUTIL_THREAD",
                                                                     "VWS_DP_THREAD_NAME",
                                                                     &string_len,
                                                                     pool_params.pool_name)))
        {
            DP_LOG_ERROR(("Failed to get thread name"));
            break;
        }
        if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                     "SYSTEMUTIL_THREAD",
                                                                     "VWS_DP_JOBS_PER_THREAD",
                                                                     (uint32_t *)&pool_attr.jobsPerThread)))
        {
            DP_LOG_ERROR(("Failed to get jobs_per_threads value"));
            break;
        }
        if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(  cfg_file_handle,
                                                                      "SYSTEMUTIL_THREAD",
                                                                      "VWS_DP_SENDPOOL_THREAD_NUMBER",
                                                                      (uint32_t *)&pool_attr.maxThreads)))
        {
            DP_LOG_ERROR(("Failed to get the number of threads"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
        {
            DP_LOG_ERROR(("Failed to close config file"));
            break;
        }

        pool_attr.params = THREADPOOL_ATTR_THREADPRIO |
                           THREADPOOL_ATTR_MAXTHREADS |
                           THREADPOOL_ATTR_STACKSIZE |
                           THREADPOOL_ATTR_JOBSPERTHREAD;
        pool_params.mem_alloc = DPA_Malloc;
        pool_params.mem_free = DPA_Free;
        pool_params.pool_attr = &pool_attr;
        if (!SYSTEM_STATUS_IS_OK(ret = THREADPOOL_API_CreatePool(&pool_params, &g_dp_threadpool_handle)))
        {
            DP_LOG_ERROR(("THREADPOOL_API_CreatePool failed"));
            break;
        }
        else
        {
            DP_LOG_INFO1(("THREADPOOL_API_CreatePool Success"));
            ret = DP_API_STATUS_OK;
        }
    } while (0);

    DP_LOG_FN_EXIT(ret);
    return ret;
}

SYSTEM_STATUS DPA_CFG_MemPoolInit(void)
{
    char pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t pool_name_len = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t pool_size = 0U;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    DP_DECLARE_FUNCTION (("DPA_CFG_MemPoolInit"));
    DP_LOG_FN_ENTRY();

    /* Read config file */
    if (!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_Init() ))
    {
        DP_LOG_FATAL(("Cannot init SYSTEMCONFIG"));
    }
    else if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( CONFIG_FILE, &cfg_file_handle) ) )
    {
        DP_LOG_ERROR(("Cannot open config file"));
        cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(  cfg_file_handle,
                                                                  "MEMORY_CONFIGURATION",
                                                                  "POOL_NAME",
                                                                  &pool_name_len,
                                                                  pool_name ) ) )
    {
        DP_LOG_ERROR(("Failed to get memory configuration pool name"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                  "MEMORY_CONFIGURATION",
                                                                  "POOL_SIZE",
                                                                  &pool_size ) ) )
    {
        DP_LOG_ERROR(("Failed to get memory configuration pool size"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
    {
        DP_LOG_ERROR(("Failed to close config file"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_Init() ) )
    {
        DP_LOG_ERROR(("Failed to init memman api"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_MemoryPoolCreateFixedSizeP( &f_dp_mem_pool,
                                                                           &pool_name[0],
                                                                           NULL,
                                                                           pool_size ) ) )
    {
        DP_LOG_ERROR(("Failed to init memory pool size[%d]", pool_size));
    }
    else
    {
        DP_LOG_INFO1(("Created heap pool"));
        status = DP_API_STATUS_OK;
    }

    /*if an error happened in the sequence */
    if(status == DP_API_STATUS_NOT_OK)
    {
        (void) MEMMAN_API_MemoryPoolDestroyP(f_dp_mem_pool);
        (void) MEMMAN_API_Term();
        if(cfg_file_handle != SYSTEMCONFIG_HANDLE_INVALID)
        {
            (void)SYSTEMCONFIG_CloseFile( cfg_file_handle);
        }
        (void) SYSTEMCONFIG_Term();
    }

    DP_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS DPA_CFG_MemPoolDestroy(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION (("DPA_CFG_MemPoolDestroy"));
    DP_LOG_FN_ENTRY();

    if( MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(f_dp_mem_pool) )
    {
        DP_LOG_ERROR(("Cannot destroy the memory pool"));
    }
    else if( MEMMAN_API_STATUS_OK != MEMMAN_API_Term() )
    {
        DP_LOG_ERROR(("Cannot open config file"));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPA_CFG_ClientConfigInit(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    DP_DECLARE_FUNCTION (("DPA_CFG_ClientConfigInit"));
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_Init()))
    {
        DP_LOG_FATAL(("Cannot init SYSTEMCONFIG"));
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(DP_CONFIG_FILE, &cfg_file_handle)))
    {
        DP_LOG_ERROR(("Cannot open config file"));
        cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                  "DP_GENERIC_CONFIG",
                                                                  "DEFAULT_CONTENT_RESULT_COUNT",
                                                                  &dp_legacy_generic_config.default_content_res_count)))
    {
        DP_LOG_ERROR(("Failed to get default content result count"));
        SYSTEMCONFIG_CloseFile(cfg_file_handle);
        /* If not defined in the config file, defaults to hard-coded value */
        dp_legacy_generic_config.default_content_res_count = DP_DEFAULT_CONTENT_RESULT_COUNT;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                  "DP_GENERIC_CONFIG",
                                                                  "DEFAULT_SERVICE_RESULT_COUNT",
                                                                  &dp_legacy_generic_config.default_service_res_count)))
    {
        DP_LOG_ERROR(("Failed to get default service result count"));
        SYSTEMCONFIG_CloseFile(cfg_file_handle);
        /* If not defined in the config file, defaults to hard-coded value */
        dp_legacy_generic_config.default_service_res_count = DP_DEFAULT_SERVICE_RESULT_COUNT;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                  "DP_GENERIC_CONFIG",
                                                                  "DEFAULT_PPS_RESULT_COUNT",
                                                                  &dp_legacy_generic_config.default_pps_res_count)))
    {
        DP_LOG_ERROR(("Failed to get default pps result count"));
        SYSTEMCONFIG_CloseFile(cfg_file_handle);
        /* If not defined in the config file, defaults to hard-coded value */
        dp_legacy_generic_config.default_pps_res_count = DP_DEFAULT_PPS_RESULT_COUNT;
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue(  cfg_file_handle,
                                                                  "DP_GENERIC_CONFIG",
                                                                  "BROADCASTER_NAME",
                                                                  &dp_legacy_generic_config.broadcaster_name_len,
                                                                  dp_legacy_generic_config.broadcaster_name) ) )
    {
        DP_LOG_ERROR(("Failed to get broadcaster name"));
        SYSTEMCONFIG_CloseFile(cfg_file_handle);
        /* If not defined in the config file, defaults to hard-coded value */
        sprintf(dp_legacy_generic_config.broadcaster_name, DP_DEFAULT_BROADCASTER_NAME);
        dp_legacy_generic_config.broadcaster_name_len = strlen(DP_DEFAULT_BROADCASTER_NAME);
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile(cfg_file_handle)))
    {
        DP_LOG_ERROR(("Failed to close config file"));
    }
    else
    {
        DP_LOG_INFO1(("Client configuration success"));
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

void * DPA_Malloc(size_t size)
{
    void * new_memory = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION (("DP_Malloc"));
    DP_LOG_FN_ENTRY();

    if(NULL == (new_memory = MEMMAN_API_AllocStaticP(
                                f_dp_mem_pool, (uint32_t)size)))
    {
        DP_LOG_FATAL(("FATAL !!!! Malloc FAILED for %d Bytes",size));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DP_LOG_INFO1(("Malloc for %d Bytes, Pointer: 0x%x",size, new_memory));
    }

    DP_LOG_FN_EXIT (status);
    return new_memory;
}

void DPA_Free(void * ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DP_DECLARE_FUNCTION(("DP_Free"));
    DP_LOG_FN_ENTRY();

    if(ptr != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK( status = MEMMAN_API_FreeStaticP(f_dp_mem_pool, ptr)))
        {
            DP_LOG_FATAL(("MEMMAN_API_FreeStaticP failed with return_status 0x%08X", status));
        }
    }

    DP_LOG_INFO1(("Free for pointer: 0x%x Status: 0x%08X", ptr, status));

    DP_LOG_FN_EXIT (status);
}
