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
#include "avcu_common.h"
#include "avcu_config.h"
#ifdef FEATURE_OPEN_APP_SUPPORT
#include "type.h"
#include "apitype.h"
#include "common_utils.h"

static BOOLEAN f_is_user_agent_updated = FALSE;
#endif

#ifndef HTTP_REQUEST_BUFFER_SIZE
#define HTTP_REQUEST_BUFFER_SIZE            (16384U)
#endif

#ifndef HTTP_DASH_REQUEST_TIMEOUT
#define HTTP_DASH_REQUEST_TIMEOUT           (30)
#endif

#ifndef HTTP_DASH_DOWNLOAD_REQUEST_TIMEOUT
#define HTTP_DASH_DOWNLOAD_REQUEST_TIMEOUT  (60)
#endif

#ifndef NETWORK_DOWNLOAD_BUFFER_SIZE
#define NETWORK_DOWNLOAD_BUFFER_SIZE        (30000U)
#endif


#define AVCU_CONFIG_POOL_SIZE                                   (2097152U)       /* 2MB pool size */
#define AVCU_CONFIG_EOF_THRESHOLD                               (2000U)          /* 2 seconds of EOF threshold */
#define AVCU_CONFIG_MAIN_CONTEXT_CHUNK_SIZE                     (66560U)         /* 65 Kb chunk size for main container */
#define AVCU_CONFIG_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE          (16384U)         /* 16 Kb chunk size for main audio only container */
#define AVCU_CONFIG_SECONDARY_CONTEXT_CHUNK_SIZE                (32768U)         /* 32 Kb chunk size for main container */
#define AVCU_CONFIG_HTTP_MAX_CONNECTION_RETRIES                 (5U)             /* Try to reconnect 5 times till raising the error */
#define AVCU_CONFIG_HTTP_MAX_URL_LENGTH                         (4096U)         /* 4KB Http Size */
#define AVCU_CONFIG_HTTP_STREAMING_REQUEST_BUFFER_SIZE          HTTP_REQUEST_BUFFER_SIZE
#define AVCU_CONFIG_HTTP_STREAMING_REQUEST_TIMEOUT              HTTP_DASH_REQUEST_TIMEOUT
#define AVCU_CONFIG_HTTP_DLD_STREAMING_REQUEST_TIMEOUT          HTTP_DASH_DOWNLOAD_REQUEST_TIMEOUT

#define AVCU_MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH              (255U)         /* Max abr session data storage path length */

/* Defines the name for the session default value if the CFG is provided this data */
#define AVCU_CONFIG_ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP   (4U)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_RATE_UPDATES_GAP         (6000)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_BITRATE_RESET            (2)

#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BPS                 (0)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BUFFERED_MS         (1)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS         (2500)
    
#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BPS                 (0)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BUFFERED_MS         (1)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_DEADLINE_MS         (2500)
    
#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BPS            (0)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS    (1)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS    (2500)

#define AVCU_CONFIG_ABR_SESSION_CONFIG_DASH_TRICK_MODE_TYPE_REGULAR  (1)
#define AVCU_CONFIG_ABR_SESSION_CONFIG_DASH_TRICK_MODE_TYPE_IFRAME   (2)

#define AVCU_CONFIG_ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS   NETWORK_DOWNLOAD_BUFFER_SIZE


/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_MEMORY_POOL             ("AVCU_MEM_POOL")

/* Defines the name for the key of the pool name in the config file */
#define AVCU_MEMMAN_MEMORY_POOL_NAME_KEY            ("AVCU_POOL_NAME")

/* Defines the maximum lenght for the pool name */
#define AVCU_MEMMAN_MAX_POOL_NAME_LENGTH            (64U)

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY           ("AVCU_POOL_FLAGS")

#define    AVCU_MEMORY_POOL_DEFAULT_FLAGS           (0U)

/** @brief Defines the name for the key of the pool size in the config file*/
#define AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY            ("AVCU_POOL_SIZE")

/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_GENERAL                 ("AVCU_GENERAL")

/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY       ("AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE")

/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE_KEY    ("AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE")

/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY          ("AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE")

/** @brief Defines the name for the key of avcu eof threshold in the config file*/
#define AVCU_EOF_THRESHOLD_KEY                              ("AVCU_EOF_THRESHOLD")

/** @brief Defines the name for the key of avcu http thread priority in the config file*/
#define AVCU_HTTP_THREAD_PRIORITY_KEY                       ("AVCU_HTTP_THREAD_PRIORITY")

/** @brief Defines the name for the key of avcu http request buffer size in the config file*/
#define AVCU_HTTP_STREAMING_REQUEST_BUFFER_SIZE_KEY         ("AVCU_HTTP_STREAMING_REQUEST_BUFFER_SIZE")

#define AVCU_BUFFER_PROGRESS_CONFIG_KEY                     ("AVCU_BUFFER_PROGRESS_CONFIGURATION")

#define AVCU_SUBCHANNEL_FILTER_CONFIG_KEY                   ("AVCU_SUBCHANNEL_FILTER")

/** @brief Defines the name for the key of avcu http streaming timeout in the config file*/
#define AVCU_HTTP_STREAMING_REQUEST_TIMEOUT_KEY             ("AVCU_HTTP_STREAMING_REQUEST_TIMEOUT")

/** @brief Defines the name for the key of avcu http download timeout in the config file*/
#define AVCU_HTTP_DLD_STREAMING_REQUEST_TIMEOUT_KEY         ("AVCU_HTTP_DLD_STREAMING_REQUEST_TIMEOUT")

#define AVCU_HTTP_MAX_CONNECTION_RETRIES_KEY                ("AVCU_HTTP_MAX_CONNECTION_RETRIES")

#define AVCU_MAX_URL_LENGTH_KEY                             ("AVCU_MAX_URL_LENGTH")

/** @brief Defines the names for the keys of avcu frame injection settings in the config file*/
#define AVCU_FI_CM_SIZE_KEY                             ("AVCU_FI_CM_SIZE")
#define AVCU_FI_CM_DEVICE_NAME_KEY                      ("AVCU_FI_CM_DEVICE_NAME")
#define AVCU_FI_CM_NUM_BUFFERS_KEY                      ("AVCU_FI_CM_NUM_BUFFERS")
#define AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY           ("AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER")

#if defined(AVCU_USES_AUX_BUFFER)
#define AVCU_FI_AUX_BUF_SIZE_KEY                        ("AVCU_FI_AUX_BUF_SIZE")
#endif
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
/** @brief Defines the names for the keys of avcu settings of CM device in which encrypted content is shared with VGDRM and CDI for decryption in the config file*/
#define AVCU_ENCRYPTED_CM_SIZE_KEY                      ("AVCU_ENCRYPTED_CM_SIZE")
#define AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY               ("AVCU_ENCRYPTED_CM_DEVICE_NAME")
#endif

#define AVCU_ENCRYPTED_CRYPTO_CM_SIZE_KEY               ("AVCU_ENCRYPTED_CRYPTO_CM_SIZE")
#define AVCU_ENCRYPTED_CRYPTO_CM_DEVICE_NAME_KEY        ("AVCU_ENCRYPTED_CRYPTO_CM_DEVICE_NAME")
#define AVCU_SERVICE_CERT_DIR_PATH_NAME_KEY             ("AVCU_SERVICE_CERT_DIR_PATH_NAME")
#define AVCU_SERVICE_CERT_FILE_PATH_NAME_KEY            ("AVCU_SERVICE_CERT_FILE_PATH_NAME")

#ifdef FEATURE_DASH_WIDEVINE_DRM
#define AVCU_FI_SECURE_AUDIO_CM_SIZE_KEY                ("AVCU_FI_SECURE_AUDIO_CM_SIZE")
#define AVCU_FI_SECURE_AUDIO_CM_DEVICE_NAME_KEY         ("AVCU_FI_SECURE_AUDIO_CM_DEVICE_NAME")
#define AVCU_FI_SECURE_VIDEO_CM_SIZE_KEY                ("AVCU_FI_SECURE_VIDEO_CM_SIZE")
#define AVCU_FI_SECURE_VIDEO_CM_DEVICE_NAME_KEY         ("AVCU_FI_SECURE_VIDEO_CM_DEVICE_NAME")
#define AVCU_FI_MEPG_DASH_URL_NAME_KEY                  ("AVCU_FI_MEPG_DASH_URL_NAME")
#endif /* FEATURE_DASH_WIDEVINE_DRM */

/** @brief Defines whether the Arbiter will be active or not. */
#define AVCU_ABR_ENABLE_ARBITER                         ("AVCU_ABR_ENABLE_ARBITER")
/** @brief Defines the priority for requests on ABR streaming. */
#define AVCU_ABR_ARBITER_STREAMING_PRIORITY             ("AVCU_ABR_ARBITER_STREAMING_PRIORITY")
/** @brief Defines the priority for requests on ABR download. */
#define AVCU_ABR_ARBITER_DOWNLOAD_PRIORITY              ("AVCU_ABR_ARBITER_DOWNLOAD_PRIORITY")
/** @brief Defines whether the Throttler will be active or not. */
#define AVCU_ABR_ENABLE_THROTTLER                       ("AVCU_ABR_ENABLE_THROTTLER")

/** @brief Define the write to disk thruput limit in bytes per second. */
#define AVCU_ABR_THROTTLER_LIMIT_AUDIO                  ("AVCU_ABR_THROTTLER_LIMIT_AUDIO")
#define AVCU_ABR_THROTTLER_LIMIT_VIDEO                  ("AVCU_ABR_THROTTLER_LIMIT_VIDEO")
#define AVCU_ABR_THROTTLER_LIMIT_SUBTITLE               ("AVCU_ABR_THROTTLER_LIMIT_SUBTITLE")

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION          ("HTTPS_SSL_OPTIONS")
#define SYSTEMCOMMON_HTTPS_USER_AGENT_KEY               ("HTTPS_SSL_USER_AGENT")

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY              ("HTTPS_SSL_CA_INFO")

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY          ("HTTPS_SSL_CIPHER_LIST")

/** @brief Defines the name for the key of PDM data partition name */
#define AVCU_ABR_SESSION_DATA_PARTITION_NAME_KEY        ("AVCU_ABR_SESSION_DATA_PARTITION_NAME")

/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_ABR_SESSION                          ("AVCU_ABR_SESSION")

#define AVCU_CONFIG_ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP_KEY ("ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_RATE_UPDATES_GAP_KEY      ("ABR_SESSION_CONFIG_RATE_UPDATES_GAP")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_BITRATE_RESET_KEY         ("ABR_SESSION_CONFIG_BITRATE_RESET")

#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BPS_KEY              ("ABR_SESSION_CONFIG_TUNE_BPS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BUFFERED_MS_KEY      ("ABR_SESSION_CONFIG_TUNE_BUFFERED_MS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS_KEY      ("ABR_SESSION_CONFIG_TUNE_DEADLINE_MS")

#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BPS_KEY              ("ABR_SESSION_CONFIG_SEEK_BPS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BUFFERED_MS_KEY      ("ABR_SESSION_CONFIG_SEEK_BUFFERED_MS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_DEADLINE_MS_KEY      ("ABR_SESSION_CONFIG_SEEK_DEADLINE_MS")

#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BPS_KEY         ("ABR_SESSION_CONFIG_UNDERFLOW_BPS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS_KEY ("ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS_KEY ("ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS")

#define AVCU_CONFIG_ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS_KEY ("ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS")
#define AVCU_CONFIG_ABR_SESSION_CONFIG_TRICK_MODE_TYPE_KEY        ("ABR_SESSION_CONFIG_TRICK_MODE_TYPE")

/** @brief Defines the name for the key of avcu http streaming transfer inactive time in the config file*/
#define AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_TIMEOUT_KEY            ("AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_TIMEOUT")

/** @brief Defines the name for the key of avcu http streaming transfer inactive speed in the config file*/
#define AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_SPEED_KEY            ("AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_SPEED")


#define AVCU_CONFIG_FILE_NAME                   "avcu.cfg"
#define SYSTEM_COMMON_CONFIG_FILENAME           "systemcommon.cfg"

static uint32_t isInitialized = 0U;
AVCU_CONFIG_MANAGER g_avcu_cfg_mgr;

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_Init(void)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_OK;
    SYSTEM_STATUS       tmp_stat = AVCU_API_STATUS_FAILURE;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            poolNameLen           = AVCU_MEMMAN_MAX_POOL_NAME_LENGTH + 1U;
    char               *configFileSectionName = AVCU_CONFIG_SECTION_MEMORY_POOL;
    uint32_t            cmDeviceNameLen       = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
    uint32_t            int_data_type         = 0;
    bool                bool_data_type        = false;
    AVCU_CONFIG_ABR_SUBCHANNEL_FILTER subchannel_filter = AVCU_SUBCHANNEL_FILTER_NONE;
    uint32_t            str_param_len = 0;
    char                str_param_value[AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH] = "";

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_Init");

    if(isInitialized == 0U)
    {
        memset((void*)(&g_avcu_cfg_mgr), 0, sizeof(g_avcu_cfg_mgr));

        /* no config manager in mor, so set hardcoded values */
        g_avcu_cfg_mgr.pool_size = AVCU_CONFIG_POOL_SIZE;
        g_avcu_cfg_mgr.pool_flags = AVCU_MEMORY_POOL_DEFAULT_FLAGS;
        g_avcu_cfg_mgr.eof_threshold = AVCU_CONFIG_EOF_THRESHOLD;
        g_avcu_cfg_mgr.main_ctx_http_chunk_size = AVCU_CONFIG_MAIN_CONTEXT_CHUNK_SIZE;
        g_avcu_cfg_mgr.main_audio_only_ctx_http_chunk_size = AVCU_CONFIG_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE;
        g_avcu_cfg_mgr.seconary_ctx_http_chunk_size = AVCU_CONFIG_SECONDARY_CONTEXT_CHUNK_SIZE;
        g_avcu_cfg_mgr.num_http_retries = AVCU_CONFIG_HTTP_MAX_CONNECTION_RETRIES;
        g_avcu_cfg_mgr.max_url_len = AVCU_CONFIG_HTTP_MAX_URL_LENGTH;
        g_avcu_cfg_mgr.use_arbiter = false;
        g_avcu_cfg_mgr.arbiter_streaming_priority = 4;
        g_avcu_cfg_mgr.arbiter_download_priority = 1;
        g_avcu_cfg_mgr.use_throttler = false;
        g_avcu_cfg_mgr.http_streaming_req_buffer_size=AVCU_CONFIG_HTTP_STREAMING_REQUEST_BUFFER_SIZE;
        g_avcu_cfg_mgr.http_streaming_req_timeout=AVCU_CONFIG_HTTP_STREAMING_REQUEST_TIMEOUT;
        g_avcu_cfg_mgr.http_dld_streaming_req_timeout=AVCU_CONFIG_HTTP_DLD_STREAMING_REQUEST_TIMEOUT;
        g_avcu_cfg_mgr.avcu_abr_session_config.iframe_trick_delivery_cap=AVCU_CONFIG_ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP;
        g_avcu_cfg_mgr.avcu_abr_session_config.rate_updates_gap=AVCU_CONFIG_ABR_SESSION_CONFIG_RATE_UPDATES_GAP;
        g_avcu_cfg_mgr.avcu_abr_session_config.bitrate_reset=AVCU_CONFIG_ABR_SESSION_CONFIG_BITRATE_RESET;
        g_avcu_cfg_mgr.avcu_abr_session_config.tune_bps=AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BPS;
        g_avcu_cfg_mgr.avcu_abr_session_config.tune_buffered_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BUFFERED_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.tune_deadline_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.seek_bps=AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BPS;
        g_avcu_cfg_mgr.avcu_abr_session_config.seek_buffered_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BUFFERED_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.seek_deadline_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_DEADLINE_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.underflow_bps=AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BPS;
        g_avcu_cfg_mgr.avcu_abr_session_config.underflow_buffered_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.underflow_deadline_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.transition_buffered_ms=AVCU_CONFIG_ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS;
        g_avcu_cfg_mgr.avcu_abr_session_config.trick_mode_type = ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS;
        g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_timeout=0;
        g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_speed=0;
        g_avcu_cfg_mgr.buffer_progress_config_enabled = false;
        g_avcu_cfg_mgr.avcu_abr_subchannel_filter = AVCU_SUBCHANNEL_FILTER_BR | AVCU_SUBCHANNEL_FILTER_LT | AVCU_SUBCHANNEL_FILTER_EQ;
        /* Default values for https. Can be overridden from avcu.cfg */
        memset((void*)(g_avcu_cfg_mgr.http_user_agent), '\0', sizeof(g_avcu_cfg_mgr.http_user_agent));
        strncpy(g_avcu_cfg_mgr.http_user_agent,"NDS/http_user_agent",AVCU_HTTP_MAX_USER_AGENT_LENGTH);
#ifdef IP_SECURE_SOCKETS
        memset((void*)(g_avcu_cfg_mgr.ssl_ca_info), '\0', sizeof(g_avcu_cfg_mgr.ssl_ca_info));
        strncpy(g_avcu_cfg_mgr.ssl_ca_info,"/NDS/config/certs_epg/cert.pem",AVCU_HTTPS_SSL_CA_INFO_LENGTH);
        /* Update the list of Ciphers as per the requirement
         * For HLS fmp4 content (curosity streams), the HTTPS download needs cipher of ECDHE-RSA-AES128-GCM-SHA256
         */
        memset((void*)(g_avcu_cfg_mgr.ssl_cipher_list), '\0', sizeof(g_avcu_cfg_mgr.ssl_cipher_list));
        strncpy(g_avcu_cfg_mgr.ssl_cipher_list,"AES128-SHA:ECDHE-RSA-AES128-GCM-SHA256:ECDHE-RSA-AES256-GCM-SHA384",AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH);
#endif

        /* Open config file */
        stat =  SYSTEMCONFIG_OpenFile(AVCU_CONFIG_FILE_NAME, &fileHandle);
        /* Currently all Evolution projects may not have this file. Hence we cant abort. In such a case default values are picked */
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to open config file=%s, stat=%#x", AVCU_CONFIG_FILE_NAME, stat));

        /* Get memory pool parameters */
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_MEMMAN_MEMORY_POOL_NAME_KEY,
                                            &poolNameLen,
                                            g_avcu_cfg_mgr.pool_name);
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_NAME_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.pool_flags = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.pool_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY value, stat=%#x", stat));

        /* Read http-ssl parameters */
        configFileSectionName = SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION;
        str_param_len=AVCU_HTTP_MAX_USER_AGENT_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            SYSTEMCOMMON_HTTPS_USER_AGENT_KEY,
                                            &str_param_len,
                                            str_param_value);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            strncpy(g_avcu_cfg_mgr.http_user_agent,str_param_value,AVCU_HTTP_MAX_USER_AGENT_LENGTH);
        }
#ifdef IP_SECURE_SOCKETS
        str_param_len=AVCU_HTTPS_SSL_CA_INFO_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY,
                                            &str_param_len,
                                            str_param_value);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            strncpy(g_avcu_cfg_mgr.ssl_ca_info,str_param_value,AVCU_HTTPS_SSL_CA_INFO_LENGTH);
        }
        str_param_len=AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY,
                                            &str_param_len,
                                            str_param_value);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            strncpy(g_avcu_cfg_mgr.ssl_cipher_list,str_param_value,AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH);
        }
#endif

        /* Read general parameters */
        configFileSectionName = AVCU_CONFIG_SECTION_GENERAL;
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.main_ctx_http_chunk_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.main_audio_only_ctx_http_chunk_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.seconary_ctx_http_chunk_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_EOF_THRESHOLD_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.eof_threshold = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_EOF_THRESHOLD_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_MAX_CONNECTION_RETRIES_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.num_http_retries = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_MAX_CONNECTION_RETRIES_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_MAX_URL_LENGTH_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.max_url_len = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_MAX_URL_LENGTH_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_THREAD_PRIORITY_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_thread_priority = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_THREAD_PRIORITY_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_CM_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_cm_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_SIZE_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_CM_DEVICE_NAME_KEY,
                                            &cmDeviceNameLen,
                                            g_avcu_cfg_mgr.frame_injection_cm_device);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_DEVICE_NAME_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_CM_NUM_BUFFERS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_cm_num_buffers = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_NUM_BUFFERS_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_cm_num_samples_per_buffer = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY value, stat=%#x", stat));

#if defined(AVCU_USES_AUX_BUFFER)
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_AUX_BUF_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_aux_buf_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_AUX_BUF_SIZE_KEY value, stat=%#x", stat));
#endif

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ENCRYPTED_CM_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.encrypted_cm_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CM_SIZE_KEY value, stat=%#x", stat));

        cmDeviceNameLen = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY,
                                            &cmDeviceNameLen,
                                            g_avcu_cfg_mgr.encrypted_cm_device);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY value, stat=%#x", stat));

#ifdef FEATURE_DASH_WIDEVINE_DRM
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ENCRYPTED_CRYPTO_CM_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.encrypted_crypto_cm_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CRYPTO_CM_SIZE_KEY value, stat=%#x", stat));

        cmDeviceNameLen = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ENCRYPTED_CRYPTO_CM_DEVICE_NAME_KEY,
                                            &cmDeviceNameLen,
                                            g_avcu_cfg_mgr.encrypted_crypto_cm_device);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CRYPTO_CM_DEVICE_NAME_KEY value, stat=%#x", stat));

        cmDeviceNameLen = AVCU_SERVICE_CERT_PATH_NAME_LENGTH + 1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_SERVICE_CERT_DIR_PATH_NAME_KEY,
                                            &cmDeviceNameLen,
                                            g_avcu_cfg_mgr.service_cert_dir_path);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_SERVICE_CERT_PATH_NAME_KEY value, stat=%#x", stat));

        cmDeviceNameLen = AVCU_SERVICE_CERT_PATH_NAME_LENGTH + 1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_SERVICE_CERT_FILE_PATH_NAME_KEY,
                                            &cmDeviceNameLen,
                                            g_avcu_cfg_mgr.service_cert_file_path);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_SERVICE_CERT_PATH_NAME_KEY value, stat=%#x", stat));
#endif
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_SECURE_VIDEO_CM_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_secure_video_cm_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_SECURE_VIDEO_CM_SIZE_KEY value, stat=%#x", stat));

        cmDeviceNameLen = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                           configFileSectionName,
                                           AVCU_FI_SECURE_VIDEO_CM_DEVICE_NAME_KEY,
                                           &cmDeviceNameLen,
                                           g_avcu_cfg_mgr.frame_injection_secure_video_cm_device);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_SECURE_VIDEO_CM_DEVICE_NAME_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_FI_SECURE_AUDIO_CM_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.frame_injection_secure_audio_cm_size = int_data_type;
        }
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_SECURE_AUDIO_CM_SIZE_KEY value, stat=%#x", stat));


        cmDeviceNameLen = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
        stat = SYSTEMCONFIG_GetStringValue(fileHandle,
                                           configFileSectionName,
                                           AVCU_FI_SECURE_AUDIO_CM_DEVICE_NAME_KEY,
                                           &cmDeviceNameLen,
                                           g_avcu_cfg_mgr.frame_injection_secure_audio_cm_device);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_SECURE_AUDIO_CM_DEVICE_NAME_KEY value, stat=%#x", stat));
#endif /* FEATURE_DASH_WIDEVINE_DRM */

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_ARBITER_STREAMING_PRIORITY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.arbiter_streaming_priority = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_ARBITER_STREAMING_PRIORITY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.arbiter_streaming_priority));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_ARBITER_DOWNLOAD_PRIORITY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.arbiter_download_priority = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_ARBITER_DOWNLOAD_PRIORITY value, stat=%#x, using default value %d", stat,g_avcu_cfg_mgr.arbiter_download_priority));

        stat = SYSTEMCONFIG_GetBooleanValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_ENABLE_ARBITER,
                                            &bool_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.use_arbiter = bool_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_ENABLE_ARBITER value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.use_arbiter));


        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_THROTTLER_LIMIT_AUDIO,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.throttler_limit_audio = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_THROTTLER_LIMIT_AUDIO value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.throttler_limit_audio));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_THROTTLER_LIMIT_VIDEO,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.throttler_limit_video = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_THROTTLER_LIMIT_VIDEO value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.throttler_limit_video));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_THROTTLER_LIMIT_SUBTITLE,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.throttler_limit_subtitle = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_THROTTLER_LIMIT_SUBTITLE value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.throttler_limit_subtitle));

        stat = SYSTEMCONFIG_GetBooleanValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_ABR_ENABLE_THROTTLER,
                                            &bool_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.use_throttler = bool_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_ABR_ENABLE_THROTTLER value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.use_throttler));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_STREAMING_REQUEST_BUFFER_SIZE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_streaming_req_buffer_size = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_STREAMING_REQUEST_BUFFER_SIZE_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.http_streaming_req_buffer_size));

        bool_data_type = false;
        stat = SYSTEMCONFIG_GetBooleanValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_BUFFER_PROGRESS_CONFIG_KEY,
                                            &bool_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.buffer_progress_config_enabled = bool_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_BUFFER_PROGRESS_CONFIG_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.buffer_progress_config_enabled));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_SUBCHANNEL_FILTER_CONFIG_KEY,
                                            &subchannel_filter);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_subchannel_filter = subchannel_filter;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_SUBCHANNEL_FILTER_CONFIG_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_subchannel_filter));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_STREAMING_REQUEST_TIMEOUT_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_streaming_req_timeout = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_STREAMING_REQUEST_TIMEOUT_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.http_streaming_req_timeout));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_DLD_STREAMING_REQUEST_TIMEOUT_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_dld_streaming_req_timeout = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_DLD_STREAMING_REQUEST_TIMEOUT_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.http_dld_streaming_req_timeout));

        configFileSectionName = AVCU_CONFIG_SECTION_ABR_SESSION;
        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.iframe_trick_delivery_cap = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_IFRAME_TO_DELIVERY_CAP_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.iframe_trick_delivery_cap));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_RATE_UPDATES_GAP_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.rate_updates_gap = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_RATE_UPDATES_GAP_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.rate_updates_gap));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_BITRATE_RESET_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.bitrate_reset = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_BITRATE_RESET_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.bitrate_reset));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BPS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.tune_bps = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BPS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.tune_bps));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BUFFERED_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.tune_buffered_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_BUFFERED_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.tune_buffered_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.tune_deadline_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.tune_deadline_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BPS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.seek_bps = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BPS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.seek_bps));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BUFFERED_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.seek_buffered_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_SEEK_BUFFERED_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.seek_buffered_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.seek_deadline_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TUNE_DEADLINE_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.seek_deadline_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BPS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.underflow_bps = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BPS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.underflow_bps));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.underflow_buffered_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_BUFFERED_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.underflow_buffered_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.underflow_deadline_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_UNDERFLOW_DEADLINE_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.underflow_deadline_ms));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.avcu_abr_session_config.transition_buffered_ms = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TRANSITION_BUFFERED_MS_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.transition_buffered_ms));


        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_CONFIG_ABR_SESSION_CONFIG_TRICK_MODE_TYPE_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            if(int_data_type == AVCU_CONFIG_ABR_SESSION_CONFIG_DASH_TRICK_MODE_TYPE_IFRAME)
            {
                 g_avcu_cfg_mgr.avcu_abr_session_config.trick_mode_type = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
            }
            else if(int_data_type == AVCU_CONFIG_ABR_SESSION_CONFIG_DASH_TRICK_MODE_TYPE_REGULAR)
            {
                 g_avcu_cfg_mgr.avcu_abr_session_config.trick_mode_type = ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS;
            }
            else
            {
                 g_avcu_cfg_mgr.avcu_abr_session_config.trick_mode_type = ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS;
            }
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_CONFIG_ABR_SESSION_CONFIG_TRICK_MODE_TYPE_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.avcu_abr_session_config.trick_mode_type));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_TIMEOUT_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_timeout = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_TIMEOUT_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_timeout));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                            configFileSectionName,
                                            AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_SPEED_KEY,
                                            &int_data_type);
        if(SYSTEM_STATUS_IS_OK(stat))
        {
            g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_speed = int_data_type;
        }
        STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTP_STREAMING_REQUEST_TRANSFER_INACTIVE_SPEED_KEY value, stat=%#x, using default value %d", stat, g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_speed));

    }


    EXCEPTION_HANDLER;
    stat = AVCU_API_STATUS_OK;
    isInitialized = 1U;
    g_avcu_cfg_mgr.is_config_read = 1;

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
SYSTEM_STATUS AVCU_CONFIG_UpdateUseArbiter(bool arbiterEnabled)
{

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_UpdateUseArbiter");

    g_avcu_cfg_mgr.use_arbiter = arbiterEnabled;

    DIAG_LOG_MIL(gAvcuSegmentId, ("g_avcu_cfg_mgr.use_arbiter:%u", g_avcu_cfg_mgr.use_arbiter));

    return AVCU_API_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetMemPoolParams(char **p_pool_name, uint32_t *p_pool_flages, uint32_t    *p_pool_size)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetMemPoolParams");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_pool_name    = g_avcu_cfg_mgr.pool_name;
    *p_pool_flages    = g_avcu_cfg_mgr.pool_flags;
    *p_pool_size    = g_avcu_cfg_mgr.pool_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPChunkSize(uint32_t    *p_chunk_size, AVCU_HTTP_CONTEXT_TYPE context_type)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPChunkSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    if(context_type == AVCU_HTTP_CONTEXT_TYPE_MAIN)
    {
        *p_chunk_size = g_avcu_cfg_mgr.main_ctx_http_chunk_size;
    }
    else if(context_type == AVCU_HTTP_CONTEXT_TYPE_SECONDARY)
    {
        *p_chunk_size = g_avcu_cfg_mgr.seconary_ctx_http_chunk_size;
    }

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPAudioOnlyChunkSize(uint32_t    *p_chunk_size)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPAudioOnlyChunkSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_chunk_size = g_avcu_cfg_mgr.main_audio_only_ctx_http_chunk_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEOFThreshold(uint32_t    *p_eof_threshold)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEOFThreshold");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_eof_threshold = g_avcu_cfg_mgr.eof_threshold;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPConnectionRetries(uint32_t    *p_num_retries)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEOFThreshold");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_num_retries = g_avcu_cfg_mgr.num_http_retries;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPThreadPriority(uint32_t    *p_http_thread_priority)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPThreadPriority");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_http_thread_priority = g_avcu_cfg_mgr.http_thread_priority;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

SYSTEM_STATUS AVCU_CONFIG_GetURLMaxLength(uint32_t    *p_max_url_len)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetURLMaxLength");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_max_url_len = g_avcu_cfg_mgr.max_url_len;

    DIAG_LOG_MIL(gAvcuSegmentId, ("AVCU_CONFIG_GetURLMaxLength has been called url len = %d", g_avcu_cfg_mgr.max_url_len));

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPUserAgent(char **p_http_user_agent)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPUserAgent");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));
#ifdef FEATURE_OPEN_APP_SUPPORT
    if (f_is_user_agent_updated == FALSE)
    {
        /* Below API will be called for every request till it successfully retrieves
           the data. On failure return, default http user agent ("NDS/http_user_agent")
           will be filled in the output param.
         */
        if(OK == CommonUtilGetHttpUserAgentHeader((UBYTE*)&g_avcu_cfg_mgr.http_user_agent, (USHORT)AVCU_HTTP_MAX_USER_AGENT_LENGTH))
        {
            /* set flag to avoid duplicate updates */
            f_is_user_agent_updated = TRUE;
        }
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    *p_http_user_agent = g_avcu_cfg_mgr.http_user_agent;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

#ifdef IP_SECURE_SOCKETS
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSSLCaInfo(char **p_ssl_ca_info)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetSSLCaInfo");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_ssl_ca_info = g_avcu_cfg_mgr.ssl_ca_info;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSSLCipherList(char **p_ssl_cipher_list)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetSSLCipherList");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_ssl_cipher_list = g_avcu_cfg_mgr.ssl_cipher_list;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}
#endif

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMNumBuffers(uint32_t *p_cm_num_buffers)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_cm_num_buffers = g_avcu_cfg_mgr.frame_injection_cm_num_buffers;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMNumSamplesPerBuffer(uint32_t *p_cm_num_samples_per_buffer)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_cm_num_samples_per_buffer = g_avcu_cfg_mgr.frame_injection_cm_num_samples_per_buffer;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMSize(uint32_t  *p_cm_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_cm_length = g_avcu_cfg_mgr.frame_injection_cm_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

#if defined(AVCU_USES_AUX_BUFFER)
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionAuxBufSize(uint32_t  *p_aux_buf_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionAuxBufSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_aux_buf_length = g_avcu_cfg_mgr.frame_injection_aux_buf_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}
#endif
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMDeviceName(char **p_cm_name)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_cm_name = g_avcu_cfg_mgr.frame_injection_cm_device;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/*=========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetPartitionName(char **p_data_partition)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetPartitionName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_data_partition = g_avcu_cfg_mgr.avcu_abr_session_data_partition_name;

    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
uint32_t AVCU_CONFIG_ArbiterGetPriority(AVCU_CONFIG_ARBITER_PRIORITY priority)
{
    SYSTEM_STATUS       stat    = AVCU_API_STATUS_FAILURE;
    uint32_t            rv      = 0u;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_ArbiterGetPriority");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    switch(priority)
    {
        case AVCU_CONFIG_ARBITER_PRIORITY_STREAMING:
            rv = g_avcu_cfg_mgr.arbiter_streaming_priority;
            break;

        case AVCU_CONFIG_ARBITER_PRIORITY_DOWNLOAD:
            rv = g_avcu_cfg_mgr.arbiter_download_priority;
            break;

        default:
            rv = 0u;
            break;
    }

    EXCEPTION_HANDLER;
    return rv;
}

/*===========================================================================*/
bool AVCU_CONFIG_UseArbiter()
{
    SYSTEM_STATUS   stat = AVCU_API_STATUS_FAILURE;
    bool            rv   = false;

    DIAG_DECLARE_FUNCTION(__FUNCTION__);

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    rv = g_avcu_cfg_mgr.use_arbiter;

    EXCEPTION_HANDLER;
    return rv;
}

#ifdef FEATURE_DASH_WIDEVINE_DRM
SYSTEM_STATUS AVCU_CONFIG_GetServiceCertDirPath(char **service_cert_dir_path)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetCryptoEncryptedCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *service_cert_dir_path = g_avcu_cfg_mgr.service_cert_dir_path;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

SYSTEM_STATUS AVCU_CONFIG_GetServiceCertFilePath(char **service_cert_file_path)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetCryptoEncryptedCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *service_cert_file_path = g_avcu_cfg_mgr.service_cert_file_path;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}
#endif

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMSize(uint32_t   *encrypted_cm_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEncryptedCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *encrypted_cm_length = g_avcu_cfg_mgr.encrypted_cm_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMDeviceName(char **encrypted_cm_name)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEncryptedCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *encrypted_cm_name = g_avcu_cfg_mgr.encrypted_cm_device;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

#ifdef FEATURE_DASH_WIDEVINE_DRM
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetCryptoEncryptedCMSize(uint32_t *encrypted_cm_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetCryptoEncryptedCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *encrypted_cm_length = g_avcu_cfg_mgr.encrypted_crypto_cm_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetCryptoEncryptedCMDeviceName(char **encrypted_cm_name)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetCryptoEncryptedCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *encrypted_cm_name = g_avcu_cfg_mgr.encrypted_crypto_cm_device;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}
#endif
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureVideoCMSize(uint32_t *secure_cm_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionSecureVideoCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *secure_cm_length = g_avcu_cfg_mgr.frame_injection_secure_video_cm_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureVideoCMDeviceName(char **secure_cm_name)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionSecureVideoCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *secure_cm_name = g_avcu_cfg_mgr.frame_injection_secure_video_cm_device;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureAudioCMSize(uint32_t *secure_cm_length)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionSecureAudioCMSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *secure_cm_length = g_avcu_cfg_mgr.frame_injection_secure_audio_cm_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureAudioCMDeviceName(char **secure_cm_name)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionSecureAudioCMDeviceName");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *secure_cm_name = g_avcu_cfg_mgr.frame_injection_secure_audio_cm_device;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}
#endif /* FEATURE_DASH_WIDEVINE_DRM */
/*===========================================================================*/
uint32_t AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE type)
{
    SYSTEM_STATUS       stat    = AVCU_API_STATUS_FAILURE;
    uint32_t            rv      = 0u;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_ThrottlerGetLimit");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    switch(type)
    {
        case AVCU_CONFIG_THROTTLER_STREAM_TYPE_AUDIO:
            rv = g_avcu_cfg_mgr.throttler_limit_audio;
            break;

        case AVCU_CONFIG_THROTTLER_STREAM_TYPE_VIDEO:
            rv = g_avcu_cfg_mgr.throttler_limit_video;
            break;

       case AVCU_CONFIG_THROTTLER_STREAM_TYPE_SUBTITLE:
            rv = g_avcu_cfg_mgr.throttler_limit_subtitle;
            break;

        default:
            rv = 0u;
            break;
    }

    EXCEPTION_HANDLER;
    return rv;
}

/*===========================================================================*/
bool AVCU_CONFIG_UseThrottler(void)
{
    SYSTEM_STATUS   stat = AVCU_API_STATUS_FAILURE;
    bool            rv   = false;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_UseThrottler");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    rv = g_avcu_cfg_mgr.use_throttler;

    EXCEPTION_HANDLER;
    return rv;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestBufferSize(uint32_t *p_buffer_sz)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPStreamingRequestBufferSize");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_buffer_sz = g_avcu_cfg_mgr.http_streaming_req_buffer_size;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetBufferProgressConfiguration(bool *buffer_progress_config)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetBufferProgressConfiguration");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *buffer_progress_config = g_avcu_cfg_mgr.buffer_progress_config_enabled;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSubchannelFilterParamModeConfig(AVCU_CONFIG_ABR_SUBCHANNEL_FILTER *subchannel_filter)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetSubchannelFilterParamModeConfig");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat,
                                        AVCU_API_STATUS_FAILURE,
                                        ("Try to get config param before loaded from file, stat=%#x", stat));

    *subchannel_filter = g_avcu_cfg_mgr.avcu_abr_subchannel_filter;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTimeout(uint32_t *p_timeout)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPStreamingRequestTimeout");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_timeout = g_avcu_cfg_mgr.http_streaming_req_timeout;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPDownloadStreamingRequestTimeout(uint32_t *p_timeout)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPDownloadStreamingRequestTimeout");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_timeout = g_avcu_cfg_mgr.http_dld_streaming_req_timeout;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetABRSessionConfiguration(AVCU_CONFIG_ABR_SESSION_CONFIG *p_session_config)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetABRSessionConfiguration");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_session_config = g_avcu_cfg_mgr.avcu_abr_session_config;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveTimeout(uint32_t *p_timeout)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveTimeout");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_timeout = g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_timeout;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveSpeed(uint32_t *p_speed)
{
    SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveSpeed");

    COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

    *p_speed = g_avcu_cfg_mgr.http_streaming_req_transfer_inactive_speed;

    stat = AVCU_API_STATUS_OK;
    EXCEPTION_HANDLER;
    return stat;
}

