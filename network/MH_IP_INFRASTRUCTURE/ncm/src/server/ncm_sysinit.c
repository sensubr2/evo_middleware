/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#include <string.h>
#include <semaphore.h>

#include <systemutil_thread.h>
#include <systemconfig.h>
#include <nds/xnet.h>


#include <ncm.h>
#include <ncm_dhcp_protocol.h>
#include <ncm_ppp_protocol.h>

#include <ncm_sysinit.h>
#include <ncm_init.h>
#include <ncm_itc.h>
#include <ncm_config.h>
#include <ncm_server_util.h>
#include <ncm_server_main.h>
#include <ncm_network_config.h>
#include <ncm_server_address.h>
#include <ncm_server_route.h>
#include <ncm_server_event.h>
#include <ncm_server_conf_portmapping.h>
#include <ncm_server_dhcp.h>
#ifdef NCM_NGI_HELPER
#include <ncm_server_ngi_main.h>
#endif /* NCM_NGI_HELPER */

/*
 * LOCAL STRUCTURE DEFINITIONS
 */
typedef struct {
    char main_memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t main_memory_pool_size;
    uint32_t main_memory_pool_flags;
    char systemutil_memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t systemutil_memory_pool_size;
    uint32_t systemutil_memory_pool_flags;
    char thread_memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t thread_memory_pool_size;
    uint32_t thread_memory_pool_flags;
    uint32_t max_net_conf_nb;
    uint32_t max_interface_nb;
    uint32_t max_address_nb;
    uint32_t max_route_nb;
    uint32_t max_event_nb;
    uint32_t max_portmapping_nb;
} ncm_sysinit_config_file_parameters_t;

/*
 * GLOBAL VARIABLE DECLARATIONS
 */
/* DIAG LOG */
DIAG_LOG_uiSegmentId_t NCM_DiagID;
/* MEMMAN POOL */
MEMMAN_API_MemoryPoolHandle * NCM_SERVER_MAIN_MemoryPool;
MEMMAN_API_MemoryPoolHandle * NCM_SERVER_SYSTEMUTIL_MemoryPool;
MEMMAN_API_MemoryPoolHandle * NCM_SERVER_THREAD_MemoryPool;

/*
 * STATIC VARIABLE DECLARATIONS
 */
static NcmRunLevelNotification NCM_SERVER_RLN_current = NcmRunLevelNotificationUndef;
static NcmRunLevelNotification NCM_SERVER_RLN_next = NcmRunLevelNotificationUndef;
static NcmRunLevelRequest NCM_SERVER_Init_level_next = NcmRunLevelRequestUndef;

/* Shutdown */
static sem_t s_ncm_pre_shutdown;

/* MAIN THREAD */
static ncm_server_main_t    *g_thr;

static STATUS NCM_RunLevelRequest(NcmRunLevelRequest newstate,
                                  uint32_t handle);


SYSTEM_STATUS ncm_update_run_level(uint32_t handle,
        bool success)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_sysinit_update_run_level");

    if (success)
    {
        NCM_SERVER_RLN_current = NCM_SERVER_RLN_next;
        NCM_LOG_MILESTONE(("NCM Run Level changed to %s.",
                 NCM_SYSINIT_NOTIFICATION_2_STRING(NCM_SERVER_RLN_current)));

        /* FOR NCM */
        if (NCM_SERVER_Init_level_next <= NcmRunLevelRequestActive)
        {
            l_status = NCM_RunLevelRequest(NCM_SERVER_Init_level_next, 0u);
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }
    else
    {
        NCM_SERVER_RLN_next = NCM_SERVER_RLN_current;
        NCM_LOG_ERROR(("NCM stays in Run Level %s.",
                 NCM_SYSINIT_NOTIFICATION_2_STRING(NCM_SERVER_RLN_current)));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* Read the first part of the ncm.cfg file */
static SYSTEM_STATUS NCM_SERVER_ReadConfigFile(ncm_sysinit_config_file_parameters_t *param)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK, l_ret = NCM_STATUS_OK;

    SYSTEMCONFIG_HANDLE l_configHandle;
    uint32_t l_memoryPoolNameLength = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t l_ncm_sysinit_trace_level = NCM_LOG_ALL;

    NCM_LOG_FN_ENTRY("NCM_SERVER_ReadConfigFile");

    /* Read the config file */
    l_status = SYSTEMCONFIG_OpenFile(NCM_COMPONENT_CONFIG_FILE_NAME,
                                   &l_configHandle);
    if (l_status == SYSTEMCONFIG_STATUS_OK)
    {
        /* Get the NCM trave level */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_TRACE_LEVEL_SECTION_NAME,
                NCM_SERVER_TRACE_LEVEL,
                &l_ncm_sysinit_trace_level);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM trace level: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_TRACE_LEVEL, NCM_TRACE_LEVEL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER TRACE LEVEL : 0x%x.",
                    l_ncm_sysinit_trace_level));
            l_ret = DIAG_LOG_SetTraceSettings(NCM_DiagID, l_ncm_sysinit_trace_level);
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_FATAL(("Failed to update the log trace level: %#x.",
                            l_ret));
                l_ret = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_INFO(("Update the log trace to the level: %#x."));
                l_ret = NCM_STATUS_OK;
            }
        }

        /* Get the name of NCM memory pool */
        l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_MEMORY_POOL_NAME,
                &l_memoryPoolNameLength, param->main_memory_pool_name);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM memory pool name: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_MEMORY_POOL_NAME, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER MEMORY POOL NAME : %s.",
                    param->main_memory_pool_name));
        }

        /* Get the size of NCM memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_MEMORY_POOL_SIZE,
                &param->main_memory_pool_size);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM memory pool size: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_MEMORY_POOL_SIZE, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER MEMORY POOL SIZE : %d.",
                    param->main_memory_pool_size));
        }

        /* Get the flags of NCM memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_MEMORY_POOL_FLAGS,
                &param->main_memory_pool_flags);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM memory pool flags: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_MEMORY_POOL_FLAGS, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER MEMORY POOL FLAGS : %#x.",
                    param->main_memory_pool_flags));
        }


        /* Get the name of NCM SYSTEMUTIL memory pool */
        l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SYSTEMUTIL_MEMORY_POOL_NAME,
                &l_memoryPoolNameLength, param->systemutil_memory_pool_name);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SYSTEMUTIL memory pool name: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SYSTEMUTIL_MEMORY_POOL_NAME, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SYSTEMUTIL MEMORY POOL NAME : %s.",
                    param->systemutil_memory_pool_name));
        }

        /* Get the size of NCM SYSTEMUTIL memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SYSTEMUTIL_MEMORY_POOL_SIZE,
                &param->systemutil_memory_pool_size);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SYSTEMUTIL memory pool size: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SYSTEMUTIL_MEMORY_POOL_SIZE, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SYSTEMUTIL MEMORY POOL SIZE : %d.",
                    param->systemutil_memory_pool_size));
        }

        /* Get the flags of NCM SYSTEMUTIL memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SYSTEMUTIL_MEMORY_POOL_FLAGS,
                &param->systemutil_memory_pool_flags);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SYSTEMUTIL memory pool flags: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SYSTEMUTIL_MEMORY_POOL_FLAGS, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SYSTEMUTIL MEMORY POOL FLAGS : %#x.",
                    param->systemutil_memory_pool_flags));
        }

        /* Get the name of NCM THREAD memory pool */
        l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_THREAD_MEMORY_POOL_NAME,
                &l_memoryPoolNameLength, param->thread_memory_pool_name);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM THREAD memory pool name: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_THREAD_MEMORY_POOL_NAME, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM THREAD MEMORY POOL NAME : %s.",
                    param->thread_memory_pool_name));
        }

        /* Get the size of NCM THREAD memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_THREAD_MEMORY_POOL_SIZE,
                &param->thread_memory_pool_size);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM THREAD memory pool size: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_THREAD_MEMORY_POOL_SIZE, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM THREAD MEMORY POOL SIZE : %d.",
                    param->thread_memory_pool_size));
        }

        /* Get the flags of NCM THREAD memory pool */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_THREAD_MEMORY_POOL_FLAGS,
                &param->thread_memory_pool_flags);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM THREAD memory pool flags: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_THREAD_MEMORY_POOL_FLAGS, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM THREAD MEMORY POOL FLAGS : %#x.",
                    param->thread_memory_pool_flags));
        }


        /* Get the max number of network configurations */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_NETWORK_CONF_MAX_NB,
                &param->max_net_conf_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER NETWORK CONFIGURATION MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_NETWORK_CONF_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER NETWORK CONFIGURATION MAX NUMBER: %u.",
                    param->max_net_conf_nb));
        }

        /* Get the max number of interfaces */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_INTERFACE_MAX_NB,
                &param->max_interface_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER INTERFACE MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_INTERFACE_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER INTERFACE MAX NUMBER: %u.",
                    param->max_interface_nb));
        }

        /* Get the max number of addresses */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_ADDRESS_MAX_NB,
                &param->max_address_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER ADDRESS MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_ADDRESS_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER ADDRESS MAX NUMBER: %u.",
                    param->max_address_nb));
        }

        /* Get the max number of routes */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_ROUTE_MAX_NB,
                &param->max_route_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER ROUTE MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_ROUTE_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER ROUTE MAX NUMBER: %u.",
                    param->max_route_nb));
        }

        /* Get the max number of events */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_EVENT_MAX_NB,
                &param->max_event_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER EVENT MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_EVENT_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER EVENT MAX NUMBER: %u.",
                    param->max_event_nb));
        }

        /* Get the max number of port mapping */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_MEMORY_POOL_SECTION_NAME,
                NCM_SERVER_PORT_MAPPING_MAX_NB,
                &param->max_portmapping_nb);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to get NCM SERVER PORT MAPPING MAX NUMBER: %#lx.",
                        l_status));
            NCM_LOG_FATAL(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                    NCM_SERVER_PORT_MAPPING_MAX_NB, NCM_MEMORY_POOL_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER PORT MAPPING NUMBER: %u.",
                    param->max_portmapping_nb));
        }

        /* Close the file NCM_COMPONENT_CONFIG_FILE_NAME */
        l_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_FATAL(("Failed to close NCM config file %s.",
                        NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("Success to close NCM config file \"%s\".", NCM_COMPONENT_CONFIG_FILE_NAME));
            l_ret = NCM_STATUS_OK;
        }
    }
    else
    {
        NCM_LOG_FATAL(("Failed to open NCM config file %s.",
                    NCM_COMPONENT_CONFIG_FILE_NAME));
        l_ret = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static SYSTEM_STATUS NCM_MemInit(ncm_sysinit_config_file_parameters_t *param)
{
    /* Initialisation of the memory pool system MEMMAN */
    SYSTEM_STATUS l_ret;

    l_ret = MEMMAN_API_Init();
    if (l_ret == MEMMAN_API_STATUS_OK)
    {
        l_ret = MEMMAN_API_MemoryPoolCreateP(
                        &NCM_SERVER_MAIN_MemoryPool,
                        param->main_memory_pool_name,
                        param->main_memory_pool_flags,
                        NULL,
                        param->main_memory_pool_size,
                        MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                        (uint32_t)0UL);
        if (l_ret == MEMMAN_API_STATUS_OK)
        {
            l_ret = MEMMAN_API_MemoryPoolCreateP(
                            &NCM_SERVER_SYSTEMUTIL_MemoryPool,
                            param->systemutil_memory_pool_name,
                            param->systemutil_memory_pool_flags,
                            NULL,
                            param->systemutil_memory_pool_size,
                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                            (uint32_t)0UL);
            if (l_ret == MEMMAN_API_STATUS_OK)
            {
                l_ret = MEMMAN_API_MemoryPoolCreateP(
                                &NCM_SERVER_THREAD_MemoryPool,
                                param->thread_memory_pool_name,
                                param->thread_memory_pool_flags,
                                NULL,
                                param->thread_memory_pool_size,
                                MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                (uint32_t)0UL);
            }
        }
    }
    if (l_ret == MEMMAN_API_STATUS_OK)
    {
        l_ret = ncm_server_network_conf_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_net_conf_nb);
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = ncm_server_interface_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_interface_nb);
        }
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = ncm_server_address_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_address_nb);
        }
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = ncm_server_route_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_route_nb);
        }
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = ncm_server_event_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_event_nb);
        }
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = ncm_server_portmapping_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_portmapping_nb);
        }
#ifdef NCM_NGI_HELPER
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            /* TODO: PVA - retrieve the number of NGI interfaces from config file. */
            l_ret = ncm_server_ngi_interface_ctx_allocator_create(
                    NCM_SERVER_MAIN_MemoryPool,
                    param->max_interface_nb);
        }
#endif /* NCM_NGI_HELPER */
    }
    else
    {
        l_ret = NCM_STATUS_FAILURE;
    }
    return l_ret;
}


/* Terminate the pool memory */
static SYSTEM_STATUS NCM_MemTerm(void)
{
    /* Initialisation of the memory pool system MEMMAN */
    SYSTEM_STATUS l_ret;

    l_ret = ncm_server_route_allocator_destroy();
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_address_allocator_destroy();
    }
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_interface_allocator_destroy();
    }
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_network_conf_allocator_destroy();
    }
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_event_allocator_destroy();
    }
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_portmapping_allocator_destroy(
                NCM_SERVER_MAIN_MemoryPool);
    }
#ifdef NCM_NGI_HELPER
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = ncm_server_ngi_interface_ctx_allocator_destroy();
    }
#endif /* NCM_NGI_HELPER */

    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        l_ret = MEMMAN_API_MemoryPoolDestroyP(NCM_SERVER_MAIN_MemoryPool);
        if (l_ret == MEMMAN_API_STATUS_OK)
        {
            l_ret = MEMMAN_API_Term();
        }
        if (l_ret == MEMMAN_API_STATUS_OK)
        {
            l_ret = NCM_STATUS_OK;
        }
        else
        {
            l_ret = NCM_STATUS_FAILURE;
        }
    }
    return l_ret;
}


static SYSTEM_STATUS ncm_log_init(void)
{
    /* Initialisation of the Log system DIAG */
    SYSTEM_STATUS l_ret;

    l_ret = DIAG_LOG_Init();
    if ( SYSTEM_STATUS_IS_OK(l_ret) )
    {
        l_ret = DIAG_LOG_RegisterTraceSegment((char *)"NCM_SERVER",
                (uint32_t)strlen("NCM_SERVER"),
                (DIAG_CMN_tRPCTable_t *)NULL,
                &NCM_DiagID);
        if ( SYSTEM_STATUS_IS_OK(l_ret) )
        {
            l_ret = DIAG_LOG_SetTraceSettings(NCM_DiagID, NCM_LOG_ALL);
        }
    }
    if ( SYSTEM_STATUS_IS_OK(l_ret) )
    {
        l_ret = NCM_STATUS_OK;
    }
    else
    {
        l_ret = NCM_STATUS_FAILURE;
    }
    return l_ret;
}

/* Function to terminate the log */
static SYSTEM_STATUS ncm_log_term(void)
{
    /* Initialisation of the Log system DIAG */
    SYSTEM_STATUS l_ret;

    l_ret = DIAG_LOG_UnregisterTraceSegment(NCM_DiagID);
    if ( SYSTEM_STATUS_IS_OK(l_ret) )
    {
        l_ret = DIAG_LOG_Term();
    }
    if ( SYSTEM_STATUS_IS_OK(l_ret) )
    {
        l_ret = NCM_STATUS_OK;
    }
    else
    {
        l_ret = NCM_STATUS_FAILURE;
    }
    return l_ret;
}


static SYSTEM_STATUS ncm_treat_req_initialise(void)
{
    SYSTEM_STATUS l_ret = SYSINIT_STATUS_OK;
    ncm_sysinit_config_file_parameters_t l_param;
    DIAG_DECLARE_FUNCTION("ncm_treat_req_initialise");

    if ((NCM_SERVER_RLN_current != NcmRunLevelNotificationUndef) ||
        (NCM_SERVER_RLN_current != NCM_SERVER_RLN_next))
    {
        NCM_LOG_FATAL(("We are not in state Undef "
                 "so we can not change to Initialise run level."));
        l_ret = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_SERVER_RLN_next = NcmRunLevelNotificationInitialised;
        NCM_SERVER_Init_level_next = NcmRunLevelRequestPrepare;
        l_ret = ncm_log_init();
        if (l_ret == NCM_STATUS_OK)
        {
            memset(&l_param, 0, sizeof(l_param));
            l_ret = NCM_SERVER_ReadConfigFile(&l_param);
            if (l_ret != NCM_STATUS_OK)
            {
                NCM_LOG_FATAL(("Failed to read the ncm configuration file: %#lx.",
                            l_ret));
            }
        }
        if (l_ret == NCM_STATUS_OK)
        {
            l_ret = NCM_MemInit(&l_param);
            if (l_ret != NCM_STATUS_OK)
            {
                NCM_LOG_FATAL(("Failed to initialize memory library: %#lx.",
                            l_ret));
            }
        }

        if (l_ret == NCM_STATUS_OK)
        {
            l_ret = ncm_server_main_create( &g_thr );
            if (l_ret != NCM_STATUS_OK)
            {
                NCM_LOG_FATAL(("Failed to initialize thread and "
                               "double list library and to create "
                               "the NCM main thread: %#lx.",
                            l_ret));
            }
        }
    }
    return l_ret;
}

static SYSTEM_STATUS ncm_treat_req_prepare(void)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_treat_req_prepare");

    NCM_SERVER_RLN_next = NcmRunLevelNotificationPrepared;
    NCM_SERVER_Init_level_next = NcmRunLevelRequestActive;

    return l_ret;
}

static SYSTEM_STATUS ncm_treat_req_active(void)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_treat_req_active");

    NCM_SERVER_RLN_next = NcmRunLevelNotificationActive;
    NCM_SERVER_Init_level_next = NcmRunLevelRequestPVR;
    return l_ret;
}

static SYSTEM_STATUS ncm_treat_req_standby(void)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_treat_req_standby");

    NCM_SERVER_RLN_next = NcmRunLevelNotificationStandby;
    return l_ret;
}

#ifndef NO_WP_560_PVR_RUN_LEVEL
static SYSTEM_STATUS ncm_treat_req_pvr(void)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_treat_req_pvr");

    NCM_SERVER_RLN_next = NcmRunLevelNotificationPVR;

    return l_ret;
}
#endif /* NO_WP_560_PVR_RUN_LEVEL */

static SYSTEM_STATUS ncm_treat_req_shutdown(
        uint32_t handle)
{
    SYSTEM_STATUS l_return = NCM_STATUS_FAILURE, l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_treat_req_shutdown");

    if (((NCM_SERVER_RLN_current != NcmRunLevelNotificationStandby) &&
#ifndef NO_WP_560_PVR_RUN_LEVEL
         (NCM_SERVER_RLN_current != NcmRunLevelNotificationPVR) &&
#endif /* NO_WP_560_PVR_RUN_LEVEL */
         (NCM_SERVER_RLN_current != NcmRunLevelNotificationActive)) ||
        (NCM_SERVER_RLN_current != NCM_SERVER_RLN_next))
    {
#ifdef NO_WP_560_PVR_RUN_LEVEL
        NCM_LOG_FATAL(("We are neither Standby nor Active "
                       "so that we can not change to Shutdown run level."));
#else /* NO_WP_560_PVR_RUN_LEVEL  */
        NCM_LOG_FATAL(("We are neither Standby nor Active nor PVR "
                       "so that we can not change to Shutdown run level."));
#endif /* NO_WP_560_PVR_RUN_LEVEL */
        l_return = NCM_STATUS_FAILURE;
    }
    else
    {
        ncm_itc_msg_t   l_msg;
        NCM_SERVER_RLN_next = NcmRunLevelNotificationShutdown;

        (void)sem_init(&s_ncm_pre_shutdown, 0, 0U);
        l_msg.type = ITC_PRE_SHUTDOWN;
        l_msg.data.pre_shutdown.sem = &s_ncm_pre_shutdown;
        NCM_LOG_INFO(("Request the preparation of the Shutdown."));
        l_return = ncm_server_main_send( g_thr, &l_msg );
        if (!SYSTEM_STATUS_IS_OK(l_return))
        {
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            (void)sem_wait(&s_ncm_pre_shutdown);
            l_msg.type = ITC_RUN_LEVEL_REQUEST;
            l_msg.data.msg_rlr.req = NcmRunLevelRequestShutdown;
            memcpy(&(l_msg.data.msg_rlr.hdl), &handle, sizeof(handle));
            NCM_LOG_INFO(("Forward the Run Level Request to Shutdown."));
            l_return = ncm_server_main_send( g_thr, &l_msg );
            if (!SYSTEM_STATUS_IS_OK(l_return))
            {
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                l_return = ncm_server_main_destroy (g_thr);
            }
        }
        (void)sem_destroy(&s_ncm_pre_shutdown);

        if (!SYSTEM_STATUS_IS_OK( l_return ))
        {
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            g_thr = NULL;
            /* Destroy MEMMAN pool */
            l_return = NCM_MemTerm();
            if (l_return != NCM_STATUS_OK)
            {
                NCM_LOG_FATAL(("Failed to terminate memory library."));
                l_status = NCM_STATUS_FAILURE;
            }
            /* Destroy DIAG segment */
            l_return = ncm_log_term();
            if (l_return != NCM_STATUS_OK)
            {
                NCM_LOG_FATAL(("Failed to terminate log library."));
                l_status = NCM_STATUS_FAILURE;
            }
        }
    }
    return l_status;
}

static STATUS NCM_RunLevelRequest(NcmRunLevelRequest newstate,
                                  uint32_t handle)
{
    SYSINIT_STATUS  l_ret = NCM_STATUS_OK;
    ncm_itc_msg_t   l_msg;
    DIAG_DECLARE_FUNCTION("NCM_RunLevelRequest");

    switch (newstate)
    {
        case NcmRunLevelRequestInitialise:
        {
            l_ret = ncm_treat_req_initialise();
            break;
        }
        case NcmRunLevelRequestPrepare:
        {
            l_ret = ncm_treat_req_prepare();
            break;
        }
        case NcmRunLevelRequestActive:
        {
            l_ret = ncm_treat_req_active();
            break;
        }
        case NcmRunLevelRequestStandby:
        {
            l_ret = ncm_treat_req_standby();
            break;
        }
#ifndef NO_WP_560_PVR_RUN_LEVEL
        case NcmRunLevelRequestPVR:
        {
            l_ret = ncm_treat_req_pvr();
            break;
        }
#endif /* NO_WP_560_PVR_RUN_LEVEL  */
        case NcmRunLevelRequestShutdown:
        {
            l_ret = ncm_treat_req_shutdown(handle);
            break;
        }
        case NcmRunLevelRequestUndef:
        default:
        {
            /* Unknown Run Level request */
            l_ret = NCM_STATUS_FAILURE;
            break;
        }
    }
    if ( SYSTEM_STATUS_IS_OK(l_ret) &&
         (newstate != NcmRunLevelRequestShutdown))
    {
        l_msg.type = ITC_RUN_LEVEL_REQUEST;
        l_msg.data.msg_rlr.req = newstate;
        memcpy(&(l_msg.data.msg_rlr.hdl), &handle, sizeof(handle));
#ifdef NO_WP_560_PVR_RUN_LEVEL
        NCM_LOG_INFO(
                ("Forward the Run Level Request to %s.",
                 (newstate==NcmRunLevelRequestShutdown)?"Shutdown":
                 ((newstate==NcmRunLevelRequestActive)?"Active":
                 ((newstate==NcmRunLevelRequestStandby)?"StandBy":
                 ((newstate==NcmRunLevelRequestPrepare)?"Prepare":
                 ((newstate==NcmRunLevelRequestInitialise)?"Initialise":
                 ((newstate==NcmRunLevelRequestUndef)?"UNDEFINED":
                 "UNKNOWN")))))));
#else /* NO_WP_560_PVR_RUN_LEVEL  */
        NCM_LOG_INFO(
                ("Forward the Run Level Request to %s.",
                 (newstate==NcmRunLevelRequestShutdown)?"Shutdown":
                 ((newstate==NcmRunLevelRequestActive)?"Active":
                 ((newstate==NcmRunLevelRequestStandby)?"StandBy":
                 ((newstate==NcmRunLevelRequestPVR)?"PVR":
                 ((newstate==NcmRunLevelRequestPrepare)?"Prepare":
                 ((newstate==NcmRunLevelRequestInitialise)?"Initialise":
                 ((newstate==NcmRunLevelRequestUndef)?"UNDEFINED":
                 "UNKNOWN"))))))));
#endif /* NO_WP_560_PVR_RUN_LEVEL  */
        l_ret = ncm_server_main_send( g_thr, &l_msg );
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            l_ret = NCM_STATUS_OK;
        }
    }
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_SERVER_RLN_next = NCM_SERVER_RLN_current;
    }
    else
    {
        l_ret = NCM_STATUS_OK;
    }
    return l_ret;
}


SYSTEM_STATUS NCM_DynamicProtocolRegister(
    const NCM_DynamicProtocolRegistration_t * registration)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_OK;
    ncm_itc_msg_t       l_msg;
    NCM_DynamicProtocolRegistration_t *l_reg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DynamicProtocolRegister");

    if (registration == NULL)
    {
        NCM_LOG_ERROR(("registration parameter is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (registration->type)
        {
            case NCM_DYNAMIC_PROTOCOL_DHCP:
            {
                if (NCM_SERVER_DHCP_REGISTRATION_IS_VALID(((NCM_DHCP_Registration_t*)registration)))
                {
                    l_reg = NCM_SERVER_ALLOC(
                        sizeof(NCM_DHCP_Registration_t));
                    if (l_reg == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to allocate the DHCP registration structure (%u bytes).",
                                sizeof(NCM_DHCP_Registration_t)));
                        l_st = NCM_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
#ifdef NCM_DEBUG_MEMORY
                        NCM_LOG_INFO(("Allocated DHCP registration structure (sizeof(NCM_DHCP_Registration_t)=%u) at address %#x.",
                                sizeof(NCM_DHCP_Registration_t),
                                l_reg));
#endif
                        memcpy(l_reg,
                               registration,
                               sizeof(NCM_DHCP_Registration_t));
                    }
                }
                else
                {
                    NCM_LOG_ERROR(("Invalid structure!"));
                    l_st = NCM_STATUS_INVALID_PARAMETER;
                }
                break;
            }
            case NCM_DYNAMIC_PROTOCOL_PPP:
            {
                if (NCM_SERVER_PPP_REGISTRATION_IS_VALID(((NCM_PPP_Registration_t*)registration)))
                {
                    l_reg = NCM_SERVER_ALLOC(
                            sizeof(NCM_PPP_Registration_t));
                    if (l_reg == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to allocate the PPP registration structure (%u bytes).",
                                sizeof(NCM_PPP_Registration_t)));
                        l_st = NCM_STATUS_FAILURE;
                    }
                    else
                    {
#ifdef NCM_DEBUG_MEMORY
                        NCM_LOG_INFO(("Allocated PPP registration structure (sizeof(NCM_PPP_Registration_t)=%u) at address %#x.",
                                sizeof(NCM_PPP_Registration_t),
                                l_reg));
#endif
                        memcpy(l_reg,
                               registration,
                               sizeof(NCM_PPP_Registration_t));
                    }
                }
                else
                {
                    NCM_LOG_ERROR(("Invalid PPP registration!"));
                    l_st = NCM_STATUS_INVALID_PARAMETER;
                }
                break;
            }

            default:
            {
                NCM_LOG_ERROR(("UNKNOWN dynamic protocol: %#x.",
                            registration->type));
                l_st = NCM_STATUS_UNSUPPORTED_PROTOCOL;
                break;
            }
        }
        if (SYSTEM_STATUS_IS_OK(l_st))
        {
            l_msg.type = ITC_DYN_PROT_REGISTER;
            l_msg.data.msg_dyn_prot.dyn_prot_reg = l_reg;
            l_st = ncm_server_main_send( g_thr, &l_msg );
            if (SYSTEM_STATUS_IS_OK(l_st))
            {
                NCM_LOG_INFO(("Success to forward registration."));
                l_st = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_INFO(("Failed to forward registration: %#lx.",
                            l_st));
                l_st = NCM_STATUS_FAILURE;
            }
        }
    }

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Server_Evo_Init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    l_status = NCM_RunLevelRequest(NcmRunLevelRequestInitialise , 0u);

    return l_status;
}

SYSTEM_STATUS NCM_Server_Evo_Term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    l_status = NCM_RunLevelRequest(NcmRunLevelRequestShutdown , 0u);

    return l_status;
}


