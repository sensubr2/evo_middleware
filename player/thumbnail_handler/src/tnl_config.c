/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
 * implements memory allocation routines used by AVCU component,
 * for fusion product
 */

#include <string.h>

#include "systemconfig.h"
#include "tnl_common.h"
#include "tnl_config.h"

#ifndef TNL_HTTP_REQUEST_BUFFER_SIZE
#define TNL_HTTP_REQUEST_BUFFER_SIZE            (512 * 1024)
#endif

#ifndef HTTP_DASH_TNL_DOWNLOAD_REQUEST_TIMEOUT
#define HTTP_DASH_TNL_DOWNLOAD_REQUEST_TIMEOUT           (30)
#endif

#define TNL_CONFIG_HTTP_MAX_CONNECTION_RETRIES      (3U)             /* http req. retires */
#define TNL_CONFIG_HTTP_REQUEST_BUFFER_SIZE         TNL_HTTP_REQUEST_BUFFER_SIZE
#define TNL_CONFIG_HTTP_REQUEST_TIMEOUT             HTTP_DASH_TNL_DOWNLOAD_REQUEST_TIMEOUT
#define TNL_CONFIG_DOWNLOAD_WINDOW_SZIE             100

#define TNL_CONFIG_MAX_ABR_URL_READ_RETRIES      (3U)                /* iframe segment url read retires */

/* Defines the name for the configuration section in the config file */
#define TNL_CONFIG_SECTION                      ("TNL_GENERAL")

/** @brief Defines the name for the key of avcu http thread priority in the config file*/
#define TNL_HTTP_THREAD_PRIORITY_KEY             ("TNL_HTTP_THREAD_PRIORITY")

/** @brief Defines the name for the key of avcu http request buffer size in the config file*/
#define TNL_HTTP_REQUEST_BUFFER_SIZE_KEY         ("TNL_HTTP_REQUEST_BUFFER_SIZE")

/** @brief Defines the name for the key of avcu http streaming timeout in the config file*/
#define TNL_HTTP_REQUEST_TIMEOUT_KEY             ("TNL_HTTP_REQUEST_TIMEOUT")
#define TNL_HTTP_MAX_CONNECTION_RETRIES_KEY      ("TNL_HTTP_MAX_CONNECTION_RETRIES")

#define TNL_HTTP_MAX_ABR_URL_READ_RETRIES_KEY      ("TNL_HTTP_MAX_ABR_URL_READ_RETRIES")

#define TNL_DOWNLOAD_DIR_PATH_NAME_KEY             ("TNL_DOWNLOAD_DIR_PATH_NAME")
#define TNL_DECODED_DIR_PATH_NAME_KEY             ("TNL_DECODED_DIR_PATH_NAME")

#define TNL_DOWNLOAD_FILE_PATH_NAME_KEY            ("TNL_DOWNLOAD_FILE_PATH_NAME")

#define TNL_DOWNLOAD_WINDOW_SIZE_KEY            ("TNL_DOWNLOAD_WINDOW_SIZE_KEY")

static uint32_t isInitialized = 0U;
TNL_CONFIG_MANAGER g_tnl_cfg_mgr;

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_Init(void)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_OK;
    SYSTEM_STATUS       tmp_stat = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    char               *configFileSectionName =  TNL_CONFIG_SECTION;
    uint32_t            int_data_type         = 0;
    uint32_t            str_param_len = 0;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_Init");

    if(isInitialized == 0U)
    {
        memset((void*)(&g_tnl_cfg_mgr), 0, sizeof(g_tnl_cfg_mgr));

        /* set default values. No configs available */
        g_tnl_cfg_mgr.num_http_retries = TNL_CONFIG_HTTP_MAX_CONNECTION_RETRIES;
        g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size = TNL_CONFIG_HTTP_REQUEST_BUFFER_SIZE;
        g_tnl_cfg_mgr.http_iframe_seg_req_timeout = TNL_CONFIG_HTTP_REQUEST_TIMEOUT;
        g_tnl_cfg_mgr.dld_window_size = TNL_CONFIG_DOWNLOAD_WINDOW_SZIE;
        g_tnl_cfg_mgr.num_abr_iframe_url_read_retries = TNL_CONFIG_HTTP_MAX_CONNECTION_RETRIES;


        /* Default values for https. Can be overridden from tnl.cfg */
        /* Open config file */
        stat =  SYSTEMCONFIG_OpenFile(TNL_CONFIG_FILE_NAME, &fileHandle);
        /* Currently all Evolution projects may not have this file. Hence we cant abort. In such a case default values are picked */
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to open config file=%s, stat=%#x", TNL_CONFIG_FILE_NAME, stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTP_MAX_CONNECTION_RETRIES_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.num_http_retries = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get TNL_HTTP_MAX_CONNECTION_RETRIES_KEY value, stat=%#x", stat));
        
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTP_MAX_ABR_URL_READ_RETRIES_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.num_abr_iframe_url_read_retries = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get TNL_HTTP_MAX_ABR_URL_READ_RETRIES_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTP_THREAD_PRIORITY_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.http_thread_priority = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get TNL_HTTP_THREAD_PRIORITY_KEY value, stat=%#x", stat));

        str_param_len = TNL_DIR_PATH_NAME_LENGTH +1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            TNL_DOWNLOAD_DIR_PATH_NAME_KEY,
                                            &str_param_len,
                                            g_tnl_cfg_mgr.iframe_download_dir_path);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get TNL_DOWNLOAD_DIR_PATH_NAME_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            TNL_DECODED_DIR_PATH_NAME_KEY,
                                            &str_param_len,
                                            g_tnl_cfg_mgr.iframe_decode_dir_path);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get TNL_DECODED_DIR_PATH_NAME_KEY value, stat=%#x", stat));


        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTP_REQUEST_BUFFER_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get TNL_HTTP_REQUEST_BUFFER_SIZE_KEY value, stat=%#x, using default value %d", stat, g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTP_REQUEST_TIMEOUT_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.http_iframe_seg_req_timeout = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get TNL_HTTP_REQUEST_TIMEOUT_KEY value, stat=%#x, using default value %d", stat, g_tnl_cfg_mgr.http_iframe_seg_req_timeout));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            TNL_DOWNLOAD_WINDOW_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_tnl_cfg_mgr.dld_window_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get TNL_DOWNLOAD_WINDOW_SIZE_KEY value, stat=%#x, using default value %d", stat, g_tnl_cfg_mgr.dld_window_size));

        configFileSectionName = TNL_HTTPS_SSL_OPTIONS_SECTION;

        /*Store default values here in case config reading fails*/
        memset((void*)(g_tnl_cfg_mgr.ssl_ca_info), '\0', sizeof(g_tnl_cfg_mgr.ssl_ca_info));
        strncpy(g_tnl_cfg_mgr.ssl_ca_info,"/NDS/config/certs_epg/cert.pem", TNL_HTTPS_SSL_CA_INFO_LENGTH);
        memset((void*)(g_tnl_cfg_mgr.ssl_cipher_list), '\0', sizeof(g_tnl_cfg_mgr.ssl_cipher_list));
        strncpy(g_tnl_cfg_mgr.ssl_cipher_list,"AES128-SHA:ECDHE-RSA-AES128-GCM-SHA256:ECDHE-RSA-AES256-GCM-SHA384", TNL_HTTPS_SSL_CIPHER_LIST_LENGTH);

        /* Read http-ssl parameters */
        str_param_len=TNL_HTTPS_SSL_CA_INFO_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTPS_SSL_CA_INFO_KEY,
                                            &str_param_len,
                                            g_tnl_cfg_mgr.ssl_ca_info);

        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get TNL_HTTPS_SSL_CA_INFO_KEY value, stat=%#x", stat));

        str_param_len=TNL_HTTPS_SSL_CIPHER_LIST_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            TNL_HTTPS_SSL_CIPHER_LIST_KEY,
                                            &str_param_len,
                                            g_tnl_cfg_mgr.ssl_cipher_list);

        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get TNL_HTTPS_SSL_CA_INFO_KEY value, stat=%#x", stat));
    }

    EXCEPTION_HANDLER;
    stat = SYSTEM_STATUS_OK;
    isInitialized = 1U;
    g_tnl_cfg_mgr.is_config_read = 1;

    if(fileHandle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        tmp_stat = SYSTEMCONFIG_CloseFile(fileHandle);
        STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to close config file, stat=%#x", stat));
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            stat = tmp_stat;
        }
    }
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPConnectionRetries(uint32_t    *p_num_retries)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetHTTPConnectionRetries");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_num_retries = g_tnl_cfg_mgr.num_http_retries;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetIframeSegmentUrlReadRetries(uint32_t    *p_num_retries)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetIframeSegmentUrlReadRetries");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_num_retries = g_tnl_cfg_mgr.num_abr_iframe_url_read_retries;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPThreadPriority(uint32_t    *p_http_thread_priority)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetHTTPThreadPriority");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_http_thread_priority = g_tnl_cfg_mgr.http_thread_priority;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

SYSTEM_STATUS TNL_CONFIG_GetIframeDownloadDirPath(char **iframe_download_dir_path)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetIframeDownloadDirPath");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *iframe_download_dir_path = g_tnl_cfg_mgr.iframe_download_dir_path;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

SYSTEM_STATUS TNL_CONFIG_GetIframeDecodeDirPath(char **iframe_decode_dir_path)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetIframeDecodeDirPath");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *iframe_decode_dir_path = g_tnl_cfg_mgr.iframe_decode_dir_path;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPIframeRequestBufferSize(uint32_t *p_buffer_sz)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetHTTPIframeRequestBufferSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_buffer_sz = g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size;

    DIAG_LOG_TNL_INFO(gTnlSegmentId, ("g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size = %d", g_tnl_cfg_mgr.http_iframe_seg_req_buffer_size));

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPStreamingRequestTimeout(uint32_t *p_timeout)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetHTTPStreamingRequestTimeout");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_tnl_cfg_mgr.is_config_read != 0)), stat, SYSTEM_STATUS_NOT_OK, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_timeout = g_tnl_cfg_mgr.http_iframe_seg_req_timeout;

    stat = SYSTEM_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetSSLCaInfo(char **p_ssl_ca_info)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetSSLCaInfo");


    *p_ssl_ca_info = g_tnl_cfg_mgr.ssl_ca_info;

    stat = SYSTEM_STATUS_OK;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetSSLCipherList(char **p_ssl_cipher_list)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetSSLCipherList");


    *p_ssl_cipher_list = g_tnl_cfg_mgr.ssl_cipher_list;

    stat = SYSTEM_STATUS_OK;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetDownloadWindowSize(uint32_t *dld_window_size)
{
    SYSTEM_STATUS       stat = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("TNL_CONFIG_GetDownloadWindowSize");


    *dld_window_size = g_tnl_cfg_mgr.dld_window_size;

    stat = SYSTEM_STATUS_OK;
    return stat;
}

