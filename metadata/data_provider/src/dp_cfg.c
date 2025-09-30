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
*  Project Name        :Data Provider
*  Task/Module Name    :Configuration
*  File Name           :dp_cfg.c
*  Author              :Gururaj Kheni
*  Originated          :07/05/2014
*
*  Description         :Configurations for DP Component.
*
******************************************************************************/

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
#include "dp_cfg.h"
#include "dp_log.h"
#include "dp_internal.h"


/* File Server Related defines */
#define DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME          "DP_FILE_SERVER_CONFIG"
#define DP_CFG_HTTP_SERVER_CONFIG_ALIAS                 "DP_ALIAS_NAME"
#define DP_CFG_HTTP_SERVER_CONFIG_PATH                  "DP_ABS_PATH"
#define DP_CFG_HTTP_SERVER_CONFIG_IP_ADDRESS            "DP_IP_ADDRESS"
#define DP_CFG_HTTP_SERVER_CONFIG_PORT_NUMBER           "DP_PORT_NUMBER"

#define DP_CFG_HTTP_SERVER_CONFIG_ADS_PREFIX            "DP_ADS_PREFIX"
#define DP_CFG_HTTP_SERVER_CONFIG_PVR_POSTER_PREFIX     "DP_ADS_PREFIX"

/******************************************************************************
 *  Function Name : DP_CFG_InitConfigValues
 *****************************************************************************/
 /*!
 *  \brief           This function initializes the configuration
 *                   parameters of from dp_common.cfg file.
 *
 *  \param[in]       void
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
*****************************************************************************/
SYSTEM_STATUS DP_CFG_InitConfigValues()
{
    SYSTEM_STATUS        return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE  config_handle;
    uint32_t             string_format = DP_API_STRING_FORMAT_INVALID;
    uint32_t             str_len = DP_DB_FOLDER_PATH_LEN;
    BOOLEAN              is_file_opened = TRUE;

    DP_DECLARE_FUNCTION("DP_CFG_InitConfigValues");
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                (char *)DP_CONFIG_FILE,
                                &config_handle))))
    {
        DP_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                DP_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
        is_file_opened = FALSE;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "GENERAL",
                                        "DB_STRING_FORMAT",
                                        &string_format))))
    {
        DP_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'db_string_format') " \
            "failed with 0x%08X", DP_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    "GENERAL",
                                                    "DB_RAM_FOLDER_PATH",
                                                    (uint32_t *)&str_len,
                                                    (char *)&g_dp_configurations.folder_path))))
    {
/* Go to default */
#ifdef DB_MOCK_ENABLED
        strcpy((char*)&g_dp_configurations.folder_path, "./objects/");
#else
        strcpy((char*)&g_dp_configurations.folder_path, "/mnt/ram/");
#endif
        DP_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'DB_RAM_FOLDER_PATH') " \
            "failed with 0x%08X. Go default path[%s]",
            DP_CONFIG_FILE, return_status, g_dp_configurations.folder_path));

        return_status = DP_API_STATUS_OK;
    }

    /* reinitialize the str_len with max folder path length */
    str_len = DP_DB_FOLDER_PATH_LEN;

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        config_handle,
                                                        "GENERAL",
                                                        "DB_PRESIST_FOLDER_PATH",
                                                        (uint32_t *)&str_len,
                                                        (char *)&g_dp_configurations.presist_folder_path))))
    {
    /* Go to default */
#ifdef DB_MOCK_ENABLED
         strcpy((char*)&g_dp_configurations.presist_folder_path, "./objects/");
#else
         strcpy((char*)&g_dp_configurations.presist_folder_path, "/mnt/lnxpart/");
#endif
         DP_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'DB_PRESIST_FOLDER_PATH') " \
             "failed with 0x%08X. Go default path[%s]",
              DP_CONFIG_FILE, return_status, g_dp_configurations.presist_folder_path));

         return_status = DP_API_STATUS_OK;
    }

    str_len = DP_JOURNAL_MODE_LEN;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    "GENERAL",
                                                    "DB_SQLITE_JOURNAL_MODE",
                                                    (uint32_t *)&str_len,
                                                    (char *)&g_dp_configurations.pragma_journal_mode)))

    {
        DP_LOG_INFO1(("DB_SQLITE_JOURNAL_MODE not defined, hence taking default value"));
        snprintf(g_dp_configurations.pragma_journal_mode, DP_JOURNAL_MODE_LEN, DP_JOURNAL_MODE_OFF);
    }

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "GENERAL",
                                        "DB_DEFAULT_STRING",
                                        &g_dp_configurations.default_string))))
    {
        DP_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', 'db_string_format') " \
            "failed with 0x%08X", DP_CONFIG_FILE, return_status));

        g_dp_configurations.default_string = 0;

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_OK;
    }

    if ((DP_API_STRING_FORMAT_DEFAULT != string_format) &&
        (DP_API_STRING_FORMAT_UTF8 != string_format) &&
        (DP_API_STRING_FORMAT_ASCII != string_format))
    {
        DP_LOG_FATAL(("g_db_configurations ==> db_string_format: [%u], WRONG Configuration",
            "string format is not supported", string_format));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        g_dp_configurations.db_string_format = string_format;

        DP_LOG_INFO1(("g_db_configurations ==> db_string_format: %u",
                g_dp_configurations.db_string_format));
        return_status = DP_API_STATUS_OK;
    }

/*config value to decide whether to handle control characters while storing synopsis to db if VWS is enabled*/
    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "GENERAL",
                                        "DB_HANDLE_CONTROL_CHARACTERS",
                                        &g_dp_configurations. handle_control_chars))))
    {
        DP_LOG_WARN(("SYSTEMCONFIG_GetBooleanValue('%s', 'is_handling_control_characters_required') " \
            "failed with 0x%08X", DP_CONFIG_FILE, return_status));

        g_dp_configurations.handle_control_chars = TRUE;

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_OK;
    }

    /* config value to decide whether to remove control characters while forming json response */
    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetBooleanValue(
                                        config_handle,
                                        "GENERAL",
                                        "DP_REMOVE_CONTROL_CHARACTERS",
                                        &g_dp_configurations.remove_control_chars))))
    {
        DP_LOG_WARN(("SYSTEMCONFIG_GetBooleanValue('%s', 'is_handling_control_characters_required') " \
            "failed with 0x%08X", DP_CONFIG_FILE, return_status));

        g_dp_configurations.remove_control_chars = FALSE;

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_OK;
    }

#ifdef ENABLE_DP_FILE_SERVER

    /* Reading the File Server Related Configuration. */

    /* Set the validity flag to true. And reset it on any failure in reading the server configuration. */
    g_dp_configurations.http_server_config.valid = TRUE;

    /* Reading the Alias Name */
    str_len = DP_HTTP_ALIAS_NAME_LEN;
    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME,
                                                    DP_CFG_HTTP_SERVER_CONFIG_ALIAS,
                                                    (uint32_t *)&str_len,
                                                    (char *)g_dp_configurations.http_server_config.alias)))

    {
        DP_LOG_WARN(("Reading Http Server Config failed. Alias Name Failed"));
        g_dp_configurations.http_server_config.valid = FALSE;
    }

    /* Reading the Abosulte path */
    str_len = DP_DB_FOLDER_PATH_LEN;
    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME,
                                                    DP_CFG_HTTP_SERVER_CONFIG_PATH,
                                                    (uint32_t *)&str_len,
                                                    (char *)g_dp_configurations.http_server_config.abs_path)))

    {
        DP_LOG_WARN(("Reading Http Server Config failed. Abs Path Failed"));
        g_dp_configurations.http_server_config.valid = FALSE;
    }

    /* Reading the IP Address */
    str_len = DP_HTTP_IP_ADDR_MAX_LEN;
    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME,
                                                    DP_CFG_HTTP_SERVER_CONFIG_IP_ADDRESS,
                                                    (uint32_t *)&str_len,
                                                    (char *)g_dp_configurations.http_server_config.ip_address)))

    {
        DP_LOG_WARN(("Reading Http Server Config failed. IP Address Failed"));
        g_dp_configurations.http_server_config.valid = FALSE;
    }

    /* Reading the port Number */
    if (!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME,
                                        DP_CFG_HTTP_SERVER_CONFIG_PORT_NUMBER,
                                        &g_dp_configurations.http_server_config.port_number))))
    {
        DP_LOG_WARN(("Reading Http Server Config failed. Alias Name Failed"));
        g_dp_configurations.http_server_config.valid = FALSE;
    }
#endif /* ENABLE_DP_FILE_SERVER */

#ifdef ENABLE_EPG_ADS_SUPPORT

    /* Reading the Ads prefix */
    str_len = DP_HTTP_ALIAS_NAME_LEN;
    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    DP_CFG_HTTP_SERVER_CONFIG_SECTION_NAME,
                                                    DP_CFG_HTTP_SERVER_CONFIG_ADS_PREFIX,
                                                    (uint32_t *)&str_len,
                                                    (char *)g_dp_configurations.ads_prefix)))

    {
        g_dp_configurations.ads_prefix[0] =0;
        DP_LOG_WARN(("Reading Ads Prefix Failed."));
    }
#endif /*ENABLE_EPG_ADS_SUPPORT*/
    if ((TRUE == is_file_opened) &&
        (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(config_handle))))
    {
        DP_LOG_FATAL(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                DP_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    return (return_status);
}

#ifdef ENABLE_FEATURE_ENC

/******************************************************************************
 *  Function Name : DP_CFG_InitEncConfigValues
 *****************************************************************************/
 /*!
 *  \brief           This function initializes the configuration
 *                   parameters of from enc.cfg file.
 *
 *  \param[in]       void
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
*****************************************************************************/
SYSTEM_STATUS DP_CFG_InitEncConfigValues()
{
    SYSTEM_STATUS        return_status = DP_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE  config_handle;
    uint32_t             string_format = DP_API_STRING_FORMAT_INVALID;
    uint32_t             str_len = ENC_POSTER_PREFIX_URL_LEN;
    BOOLEAN              is_file_opened = TRUE;

    DP_DECLARE_FUNCTION("DP_CFG_InitEncDbConfigValues");
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                (char *)DP_ENC_CONFIG_FILE,
                                &config_handle))))
    {
        DP_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                DP_ENC_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
        is_file_opened = FALSE;
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(
                                                         config_handle,
                                                         "GENERAL",
                                                         "ENC_STORAGE_PATH_1",
                                                         (uint32_t *)&str_len,
                                                         (char *)&g_dp_configurations.enc_poster_prefix_path)))
    {
        DP_LOG_INFO1(("Poster prefix path from ENC db not defined!!!"));
    }

    if ((TRUE == is_file_opened) &&
            (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(config_handle))))
    {
        DP_LOG_FATAL(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                DP_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    return return_status;
}
#endif /* ENABLE_FEATURE_ENC */
