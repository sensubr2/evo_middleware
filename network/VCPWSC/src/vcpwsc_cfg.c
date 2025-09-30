/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWS Client
*  File Name         : vcpwsc_cfg.c
*  Author            : Loganathan Ramdass
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#include "vcpwsc_api.h"
#include "vcpwsc_cfg.h"

#define VCPWSC_DBG(params) //printf("nuance_cfg.c %d> ", __LINE__); printf params; printf("\n");

VCPWSC_CONFIGURATIONS g_vcpwsc_configurations = {0};


static SYSTEM_STATUS ReadVcpwscConfigValues(void);


SYSTEM_STATUS VCPWSC_ConfigInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMCONFIG_Init();

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = ReadVcpwscConfigValues();
    }
    return status;
}

SYSTEM_STATUS VCPWSC_ConfigTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    memset_s((VCPWSC_CONFIGURATIONS*)&g_vcpwsc_configurations,
             (rsize_t)sizeof(VCPWSC_CONFIGURATIONS),
             0,
             (rsize_t)sizeof(VCPWSC_CONFIGURATIONS));

    status = SYSTEMCONFIG_Term();

    return status;
}


static SYSTEM_STATUS ReadVcpwscConfigValues(void)
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG string_length = VCPWSC_MAX_CONFIG_BUFFER_LENGTH;
    ULONG host_name_string_length = VCPWSC_MAX_CONFIG_HOSTNAME_LENGTH;

    if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_OpenFile((const char*)VCPWSC_CONFIG_FILE,
                                                                 &config_handle))))
    {
        VCPWSC_DBG(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%x",
                    VCPWSC_CONFIG_FILE, sys_status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        (const char*)"VCPWSC_MEM_POOL",
                                        (const char*)"VCPWSC_MEM_POOL_SIZE",
                                        (uint32_t*)&g_vcpwsc_configurations.mem_pool_size))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_MEM_POOL_SIZE') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.mem_pool_size = DEFAULT_VCPWSC_MEM_POOL_SIZE;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        (const char*)"VCPWSC_REQUEST",
                                        (const char*)"VCPWSC_REQUEST_TIMEOUT",
                                        (uint32_t*)&g_vcpwsc_configurations.request_timeout))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_REQUEST_TIMEOUT') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.request_timeout = DEFAULT_VCPWSC_REQUEST_TIMEOUT;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        (const char*)"VCPWSC_RESPONSE",
                                        (const char*)"VCPWSC_RESPONSE_TIMEOUT_CLIENT",
                                        (uint32_t*)&g_vcpwsc_configurations.response_timeout_client))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_RESPONSE_TIMEOUT_CLIENT') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.response_timeout_client = DEFAULT_VCPWSC_RESPONSE_TIMEOUT_CLIENT;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        (const char*)"VCPWSC_SESSION_INFO",
                                        (const char*)"VCPWSC_SESSION_INACTIVITY_TIMEOUT",
                                        (uint32_t*)&g_vcpwsc_configurations.inactivity_timeout))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_SESSION_INACTIVITY_TIMEOUT') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.inactivity_timeout = DEFAULT_VCPWSC_SESSION_INACTIVITY_TIMEOUT;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        (const char*)"VCPWSC_REQUEST_PARAM_INFO",
                                        (const char*)"VCPWSC_REQUEST_PARAM_API_VERSION_ID",
                                        (uint32_t*)&g_vcpwsc_configurations.api_version_id))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_REQUEST_PARAM_API_VERSION_ID') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.api_version_id = DEFAULT_VCPWSC_API_VERSION_ID;
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetStringValue(
                                        config_handle,
                                        (const char*)"SYSTEMUTIL_THREAD",
                                        (const char*)"VCPWSC_TASK_NAME",
                                        (uint32_t*)&string_length,
                                        (char *)&g_vcpwsc_configurations.task_name[0]))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetIntegerValue('%s', 'VCPWSC_TASK_NAME') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            memcpy_s((UBYTE*)&g_vcpwsc_configurations.task_name[0],
                     (rsize_t)VCPWSC_MAX_CONFIG_BUFFER_LENGTH,
                     (const UBYTE*)DEFAULT_VCPWSC_TASK_NAME,
                     (rsize_t)VCPWSC_MAX_CONFIG_BUFFER_LENGTH);
        }

        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetStringValue(
                                        config_handle,
                                        (const char*)"VCPWSC_REQUEST",
                                        (const char*)"VCPWSC_HOST_ENTITY_HEADER_VALUE",
                                        (uint32_t*)&host_name_string_length,
                                        (char *)&g_vcpwsc_configurations.host_name[0]))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_GetStringValue('%s', 'VCPWSC_HOST_ENTITY_HEADER_VALUE') " \
                "failed with 0x%08X", VCPWSC_CONFIG_FILE, sys_status));

            /* as reading from config. failed, applying default */
            g_vcpwsc_configurations.host_name[0] = '\0';
        }

        /* close the config file */
        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_CloseFile(config_handle))))
        {
            VCPWSC_DBG(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                         VCPWSC_CONFIG_FILE, sys_status));
        }
    }
    VCPWSC_DBG(("ReadVcpwscConfigValues: sys_status: 0x%x", sys_status));

    return sys_status;
}

