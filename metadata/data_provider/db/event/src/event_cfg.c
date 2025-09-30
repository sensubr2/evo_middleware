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
*  Project Name        :EMD Event
*  Task/Module Name    :Configuration
*  File Name           :event_cfg.c
*  Author              :Johnson J
*  Originated          :17/09/2013
*
*  Description         :Configurations for EMD Component.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/*lint -e652 -e830 -e49 -e601 -e652 -e19 */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* Service includes */
#include "dp_api.h"
#include "event_log.h"
#include "event_cfg.h"

DBE_CONFIGURATIONS g_dbe_configurations = {0};

static void GetEventCommitAndCacheSizeConfig(
                            SYSTEMCONFIG_HANDLE config_handle,
                            uint32_t            *num_of_event_to_commit,
                            int32_t             *db_page_cache_size);

/******************************************************************************
 *  Function Name : DBE_CFG_InitConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function initializes the configuration
 *                 parameters of EMD event.
 *
 *  \param[in]     void
 *  \param[out]    void
 *
 *****************************************************************************/
SYSTEM_STATUS DBE_CFG_InitConfigValues()
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t            string_length = MAX_SERVER_IP_LENGTH;
    DBE_DECLARE_FUNCTION("DBE_CFG_InitConfigValues");
    DBE_LOG_FN_ENTRY();

    memset(&g_dbe_configurations, 0x00, sizeof(DBE_CONFIGURATIONS));
    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                (char *)DBE_CONFIG_FILE,
                                &config_handle))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "SCHEMA_VERSION_USED",
                                        &g_dbe_configurations.schema_version))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'SCHEMA_VERSION_USED') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "TOTAL_ALLOWED_DB_SIZE",
                                        &g_dbe_configurations.total_db_space))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'TOTAL_ALLOWED_DB_SIZE') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "ACQUIRE_EIT_SCHEDULE",
                                        &g_dbe_configurations.acquire_eit_schedule))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ACQUIRE_EIT_SCHEDULE') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "ACQUIRE_EIT_PF",
                                        &g_dbe_configurations.acquire_eit_pf))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ACQUIRE_EIT_PF') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "ACQUIRE_EVENT_FROM_CMDC",
                                        &g_dbe_configurations.acquire_events_from_cmdc))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ACQUIRE_EVENT_FROM_CMDC') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "EIT_SCHEDULE_DEPTH",
                                        &g_dbe_configurations.eit_sch_depth))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'EIT_SCHEDULE_DEPTH') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "NO_OF_DAYS_SUPPORTED_IN_REVERSE_EPG",
                                        &g_dbe_configurations.max_no_days_supported_in_repg))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'NO_OF_DAYS_SUPPORTED_IN_REVERSE_EPG') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_REGION_ID",
                                        &g_dbe_configurations.cmdc_region_id))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_REGION_ID') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_SERVER_IP",
                                        &string_length,
                                        (char *)&(g_dbe_configurations.cmdc_server_ip[0])))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', 'CMDC_SERVER_IP') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_SERVER_PORT",
                                        &g_dbe_configurations.cmdc_server_port))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_SERVICE_PORT') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_POLL_TIME",
                                        &g_dbe_configurations.cmdc_poll_time))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_POLL_TIME') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_SCHEDULE_DEPTH",
                                        &g_dbe_configurations.cmdc_sch_depth))))
    {
        DBE_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_SCHEDULE_DEPTH') " \
            "failed with 0x%08X",
                DBE_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        GetEventCommitAndCacheSizeConfig(config_handle,
                    &g_dbe_configurations.max_cache_event_to_commit,
                    &g_dbe_configurations.db_page_cache_size);

        DBE_LOG_INFO1(("g_dbe_configurations ==> schema_version: %d total_db_space: %d [0x%08X] " \
            "service_si_language: [%s] acquire_eit_schedule: %d " \
            "acquire_eit_pf: %d acquire_events_from_cmdc: %d " \
            "eit_sch_depth: %d cmdc_region_id: %d [0x%08X] " \
            "cmdc_server_ip: [%s] cmdc_server_port: %d " \
            "cmdc_poll_time: %d cmdc_sch_depth: %d" \
            "max num of days supported in repg: %d" \
            "max_cache_event_to_commit: %d db_page_cache_size: %d",
                g_dbe_configurations.schema_version,
                g_dbe_configurations.total_db_space, g_dbe_configurations.total_db_space,
                g_dbe_configurations.service_si_language,
                g_dbe_configurations.acquire_eit_schedule,
                g_dbe_configurations.acquire_eit_pf,
                g_dbe_configurations.acquire_events_from_cmdc,
                g_dbe_configurations.eit_sch_depth,
                g_dbe_configurations.cmdc_region_id, g_dbe_configurations.cmdc_region_id,
                g_dbe_configurations.cmdc_server_ip,
                g_dbe_configurations.cmdc_server_port,
                g_dbe_configurations.cmdc_poll_time,
                g_dbe_configurations.cmdc_sch_depth,
                g_dbe_configurations.max_no_days_supported_in_repg,
                g_dbe_configurations.max_cache_event_to_commit,
                g_dbe_configurations.db_page_cache_size));

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_CloseFile(
                                            config_handle))))
        {
            DBE_LOG_FATAL(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                    DBE_CONFIG_FILE, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;
        }
    }

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

static void GetEventCommitAndCacheSizeConfig(
                            SYSTEMCONFIG_HANDLE config_handle,
                            uint32_t            *num_of_event_to_commit,
                            int32_t             *db_page_cache_size)
{
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;

    DBE_DECLARE_FUNCTION("GetEventCommitAndCacheSizeConfig");

    if (!SYSTEM_STATUS_IS_OK((int_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "COMMIT_TRANSACTION_THRESHOLD_FOR_EVENTS",
                                        num_of_event_to_commit))))
    {
        DBE_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', 'COMMIT_TRANSACTION_THRESHOLD_FOR_EVENTS') " \
            "failed with 0x%08X", DBE_CONFIG_FILE, int_status));

        /* Assign default value if not overriden */
        *num_of_event_to_commit = DEFAULT_COMMIT_TRANSACTION_THRESHOLD_FOR_EVENTS;
    }
    if (!SYSTEM_STATUS_IS_OK((int_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBE_GENERAL",
                                        "DB_PAGE_CACHE_SIZE",
                                        (uint32_t *)db_page_cache_size))))
    {
        DBE_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', 'DB_PAGE_CACHE_SIZE') " \
            "failed with 0x%08X", DBE_CONFIG_FILE, int_status));

        /* Assign default value if not overriden */
        *db_page_cache_size = DEFAULT_DB_PAGE_CACHE_SIZE;
    }
}

#ifdef __cplusplus

}

#endif

