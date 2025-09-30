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
*  Project Name        :EMD Service
*  Task/Module Name    :Configuration
*  File Name           :service_cfg.c
*  Author              :Johnson J & D.G.Patel
*  Originated          :17-Sep-2013
*
*  Description         :Configurations for EMD Component.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* Service includes */
#include "dp_api.h"
#include "service_log.h"
#include "service_cfg.h"

/* Global configuration read by all service module */
DBS_CONFIGURATIONS g_dbs_configurations = {0};

static void GetServiceCommitAndCacheSizeConfig(
                                SYSTEMCONFIG_HANDLE config_handle,
                                uint32_t            *num_of_services_to_commit,
                                int32_t             *db_page_cache_size);

SYSTEM_STATUS DBS_CFG_ReadConfigValues(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t            string_length = MAX_SERVER_IP_LENGTH;

    DBS_DECLARE_FUNCTION("DBS_CFG_ReadConfigValues");
    DBS_LOG_FN_ENTRY();

    memset(&g_dbs_configurations, 0x00, sizeof(DBS_CONFIGURATIONS));
    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                (char *)DBS_CONFIG_FILE,
                                &config_handle))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "SCHEMA_VERSION_USED",
                                        &g_dbs_configurations.schema_version))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'SCHEMA_VERSION_USED') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "TOTAL_ALLOWED_DB_SIZE",
                                        &g_dbs_configurations.total_db_space))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'TOTAL_ALLOWED_DB_SIZE') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "ENABLE_BAT_SERVICES",
                                        &g_dbs_configurations.enable_bat_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ENABLE_BAT_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "ENABLE_SDT_SERVICES",
                                        &g_dbs_configurations.enable_sdt_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ENABLE_SDT_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "ENABLE_CMDC_SERVICES",
                                        &g_dbs_configurations.enable_cmdc_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ENABLE_CMDC_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "ENABLE_ONS_SERVICES",
                                        &g_dbs_configurations.enable_ons_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ENABLE_ONS_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "ENABLE_USER_SERVICES",
                                        &g_dbs_configurations.enable_user_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'ENABLE_USER_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "DEFAULT_SOURCE_PREFERENCE",
                                        &g_dbs_configurations.default_source_preference))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'DEFAULT_SOURCE_PREFERENCE') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "DEFAULT_LISTING_PREFERENCE",
                                        &g_dbs_configurations.default_listing_preference))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'DEFAULT_LISTING_PREFERENCE') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_REGION_ID",
                                        &g_dbs_configurations.cmdc_region_id))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_REGION_ID') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_SERVER_IP",
                                        &string_length,
                                        (char*)&(g_dbs_configurations.cmdc_server_ip[0])))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', 'CMDC_SERVER_IP') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_SERVER_PORT",
                                        &g_dbs_configurations.cmdc_server_port))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_SERVER_PORT') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "CMDC_CONFIG",
                                        "CMDC_POLL_TIME",
                                        &g_dbs_configurations.cmdc_poll_time))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'CMDC_POLL_TIME') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef ENABLE_UPDATE_VIEWED_DURATION
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "SERVICE_STATISTICS",
                                        "UPDATE_FREQUENCY",
                                        &g_dbs_configurations.serv_duration_update_frequency))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'UPDATE_FREQUENCY') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "SERVICE_STATISTICS",
                                        "MAX_MOST_VIEWED_SERVICES",
                                        &g_dbs_configurations.max_most_viewed_services))))
    {
        DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'MAX_MOST_VIEWED_SERVICES') " \
            "failed with 0x%08X",
                DBS_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "WAL_CHECK_POINT_SIZE",
                                        &g_dbs_configurations.db_wal_auto_check_point_size)))
        {
            DBS_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'WAL_CHECK_POINT_SIZE') " \
                "failed ", DBS_CONFIG_FILE));

            g_dbs_configurations.db_wal_auto_check_point_size = DEFAULT_DB_AUTO_WAL_CHECKPOINT_SIZE;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                            config_handle,
                                            "PRICE_INFO",
                                            "PRICE_INFO_FROM_SERVICE_NAME",
                                            &g_dbs_configurations.is_price_info_expected_from_service_name))))
        {
            DBS_LOG_FATAL(("SYSTEMCONFIG_GetBooleanValue('%s', 'PRICE_INFO_FROM_SERVICE_NAME') " \
                "failed with 0x%08X",
                    DBS_CONFIG_FILE, return_status));

            g_dbs_configurations.is_price_info_expected_from_service_name = DEFAULT_IS_PRICE_EXPECTED_FROM_SERVICE_NAME;
        }

        string_length = MAX_PRICE_INFO_DELIMITER_LENGTH;
        if ((TRUE == g_dbs_configurations.is_price_info_expected_from_service_name) &&
                (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                            config_handle,
                                            "PRICE_INFO",
                                            "PRICE_INFO_FROM_SERVICE_NAME_PRICE_DELIMITER",
                                            &string_length,
                                            (char*)&(g_dbs_configurations.price_delimiter[0]))))))
        {
            DBS_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', 'PRICE_INFO_FROM_SERVICE_NAME_PRICE_DELIMITER') " \
                "failed with 0x%08X",
                    DBS_CONFIG_FILE, return_status));
        }

        string_length = MAX_PRICE_INFO_DELIMITER_LENGTH;
        if ((TRUE == g_dbs_configurations.is_price_info_expected_from_service_name) &&
                (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                            config_handle,
                                            "PRICE_INFO",
                                            "PRICE_INFO_FROM_SERVICE_NAME_FREE_DELIMITER",
                                            &string_length,
                                            (char*)&(g_dbs_configurations.free_delimiter[0]))))))
        {
            DBS_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', 'PRICE_INFO_FROM_SERVICE_NAME_FREE_DELIMITER') " \
                "failed with 0x%08X",
                    DBS_CONFIG_FILE, return_status));
        }

        GetServiceCommitAndCacheSizeConfig(config_handle,
                        &g_dbs_configurations.max_cache_service_to_commit,
                        &g_dbs_configurations.db_page_cache_size);

        DBS_LOG_INFO1(("g_dbs_configurations ==> schema_version: %d service_bouquet_id: %d [0x%08X] " \
            "service_si_language: [%s] total_db_space: %d [0x%08X] enable_bat_services: %d " \
            "enable_sdt_services: %d enable_cmdc_services: %d " \
            "enable_ons_services: %d enable_user_services: %d " \
            "primary_service_source: %d default_source_preference: %d " \
            "default_listing_preference: %d max_cache_service_to_commit: %d "\
            "db_page_cache_size: %d cmdc_region_id: %d[0x%08X] " \
            "cmdc_server_ip:[%s] cmdc_server_port: %d cmdc_poll_time: %d" \
            "db_wal_auto_check_point_size: %d", \
            "is_price_info_expected_from_service_name : %d", \
            "price_delimiter : [%s] free_delimiter[%s]",
                g_dbs_configurations.schema_version,
                g_dbs_configurations.service_bouquet_id, g_dbs_configurations.service_bouquet_id,
                g_dbs_configurations.service_si_language,
                g_dbs_configurations.total_db_space, g_dbs_configurations.total_db_space,
                g_dbs_configurations.enable_bat_services,
                g_dbs_configurations.enable_sdt_services,
                g_dbs_configurations.enable_cmdc_services,
                g_dbs_configurations.enable_ons_services,
                g_dbs_configurations.enable_user_services,
                g_dbs_configurations.primary_service_source,
                g_dbs_configurations.default_source_preference,
                g_dbs_configurations.default_listing_preference,
                g_dbs_configurations.max_cache_service_to_commit,
                g_dbs_configurations.db_page_cache_size,
                g_dbs_configurations.cmdc_region_id, g_dbs_configurations.cmdc_region_id,
                g_dbs_configurations.cmdc_server_ip,
                g_dbs_configurations.cmdc_server_port,
                g_dbs_configurations.cmdc_poll_time,
                g_dbs_configurations.db_wal_auto_check_point_size,
                g_dbs_configurations.is_price_info_expected_from_service_name,
                g_dbs_configurations.price_delimiter,g_dbs_configurations.free_delimiter));

        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_CloseFile(
                                            config_handle))))
        {
            DBS_LOG_FATAL(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                    DBS_CONFIG_FILE, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static void GetServiceCommitAndCacheSizeConfig(
                                SYSTEMCONFIG_HANDLE config_handle,
                                uint32_t            *num_of_services_to_commit,
                                int32_t             *db_page_cache_size)
{
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("GetServiceCommitAndCacheSizeConfig");

    if (!SYSTEM_STATUS_IS_OK((int_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE",
                                        num_of_services_to_commit))))
    {
        DBS_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', 'COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE') " \
            "failed with 0x%08X", DBS_CONFIG_FILE, int_status));

        /* Assign default value if not overriden */
        *num_of_services_to_commit = DEFAULT_COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE;
    }
    if (!SYSTEM_STATUS_IS_OK((int_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "DBS_GENERAL",
                                        "DB_PAGE_CACHE_SIZE",
                                        (uint32_t *)db_page_cache_size))))
    {
        DBS_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', 'DB_PAGE_CACHE_SIZE') " \
            "failed with 0x%08X", DBS_CONFIG_FILE, int_status));

        /* Assign default value if not overriden */
        *db_page_cache_size = DEFAULT_DB_PAGE_CACHE_SIZE;
    }
}

#ifdef __cplusplus

}

#endif
