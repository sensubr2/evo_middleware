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

#ifdef AVCU_STANDALONE
#include "avcu_wrapper.h"
#else
#include "systemconfig.h"
#endif

#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_config.h"



/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_MEMORY_POOL			("AVCU_MEM_POOL")

/* Defines the name for the key of the pool name in the config file */
#define AVCU_MEMMAN_MEMORY_POOL_NAME_KEY		("AVCU_POOL_NAME")

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY		("AVCU_POOL_FLAGS")

#define	AVCU_MEMORY_POOL_DEFAULT_FLAGS			(0U)

/** @brief Defines the name for the key of the pool size in the config file*/
#define AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY		("AVCU_POOL_SIZE")


/* Defines the name for the configuration section in the config file */
#define AVCU_CONFIG_SECTION_GENERAL				("AVCU_GENERAL")


/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY		("AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE")

/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE_KEY		("AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE")


/** @brief Defines the name for the key of avcu chunk size in the config file*/
#define AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY	("AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE")

/** @brief Defines the name for the key of avcu eof threshold in the config file*/
#define AVCU_EOF_THRESHOLD_KEY			("AVCU_EOF_THRESHOLD")

#define AVCU_HTTP_THREAD_PRIORITY_KEY	("AVCU_HTTP_THREAD_PRIORITY")

#define AVCU_MAX_URL_LENGTH_KEY   ("AVCU_MAX_URL_LENGTH")

/** @brief Defines the names for the keys of avcu frame injection settings in the config file*/
#define AVCU_FI_CM_SIZE_KEY					   ("AVCU_FI_CM_SIZE")
#define AVCU_FI_CM_DEVICE_NAME_KEY 			   ("AVCU_FI_CM_DEVICE_NAME")
#define AVCU_FI_CM_NUM_BUFFERS_KEY             ("AVCU_FI_CM_NUM_BUFFERS")
#define AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY  ("AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER")

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
/** @brief Defines the names for the keys of avcu settings of CM device in which encrypted content is shared with VGDRM and CDI for decryption in the config file*/
#define AVCU_ENCRYPTED_CM_SIZE_KEY					   ("AVCU_ENCRYPTED_CM_SIZE")
#define AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY 			   ("AVCU_ENCRYPTED_CM_DEVICE_NAME")
#endif

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION  ("HTTPS_SSL_OPTIONS")
#define SYSTEMCOMMON_HTTPS_USER_AGENT_KEY       ("HTTPS_SSL_USER_AGENT")

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY      ("HTTPS_SSL_CA_INFO")

/** @brief Defines the name for the key of http user agent string to be set in the config file */
#define SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY  ("HTTPS_SSL_CIPHER_LIST")

/** @brief Defines the name for the key of PDM data partition name */
#define AVCU_ABR_SESSION_DATA_PARTITION_NAME_KEY ("AVCU_ABR_SESSION_DATA_PARTITION_NAME")

#define AVCU_CONFIG_FILE_NAME					"avcu.cfg"
#define SYSTEM_COMMON_CONFIG_FILENAME			"systemcommon.cfg"

static uint32_t isInitialized = 0U;

AVCU_CONFIG_MANAGER g_avcu_cfg_mgr;

 
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_Init(void)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
	SYSTEM_STATUS       tmp_stat = AVCU_API_STATUS_FAILURE;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEMCONFIG_HANDLE syscommon_fileHandle  = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            poolNameLen           = AVCU_MEMMAN_MAX_POOL_NAME_LENGTH + 1U;
    uint32_t            httpUserAgentLen      = AVCU_HTTP_MAX_USER_AGENT_LENGTH +1U;
    uint32_t            cmDeviceNameLen       = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
    uint32_t            data_partition_len    = AVCU_MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH;
    char               *configFileSectionName = AVCU_CONFIG_SECTION_MEMORY_POOL; 

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_Init");

	if(isInitialized == 0U)
	{
		memset((void*)(&g_avcu_cfg_mgr), 0, sizeof(g_avcu_cfg_mgr));
		
		/* Open config file */
		stat =	SYSTEMCONFIG_OpenFile(AVCU_CONFIG_FILE_NAME, &fileHandle);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to open config file=%s, stat=%#x", AVCU_CONFIG_FILE_NAME, stat));

		/* Open config file */
		stat =	SYSTEMCONFIG_OpenFile(SYSTEM_COMMON_CONFIG_FILENAME, &syscommon_fileHandle);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to open config file=%s, stat=%#x", SYSTEM_COMMON_CONFIG_FILENAME, stat));

		/* Get memory pool parameters */
		stat = SYSTEMCONFIG_GetStringValue(fileHandle, 
			configFileSectionName, 
			AVCU_MEMMAN_MEMORY_POOL_NAME_KEY,
			&poolNameLen,
			g_avcu_cfg_mgr.pool_name);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_NAME_KEY value, stat=%#x", stat));
		
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY,
			&g_avcu_cfg_mgr.pool_flags);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_FLAGS_KEY value, stat=%#x", stat));
		
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY,
			&g_avcu_cfg_mgr.pool_size);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_MEMMAN_MEMORY_POOL_SIZE_KEY value, stat=%#x", stat));

		
		/* Read general parameters */
		configFileSectionName = AVCU_CONFIG_SECTION_GENERAL;
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY,
			&g_avcu_cfg_mgr.main_ctx_http_chunk_size);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));

		
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_HTTP_MAIN_AUDIO_ONLY_CONTEXT_CHUNK_SIZE_KEY,
			&g_avcu_cfg_mgr.main_audio_only_ctx_http_chunk_size);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));

		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY,
			&g_avcu_cfg_mgr.seconary_ctx_http_chunk_size);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE_KEY value, stat=%#x", stat));		
		
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_EOF_THRESHOLD_KEY,
			&g_avcu_cfg_mgr.eof_threshold);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_EOF_THRESHOLD_KEY value, stat=%#x", stat));

		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_HTTP_THREAD_PRIORITY_KEY,
			&g_avcu_cfg_mgr.http_thread_priority);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_THREAD_PRIORITY_KEY value, stat=%#x", stat));

		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName, 
			AVCU_MAX_URL_LENGTH_KEY,
			&g_avcu_cfg_mgr.max_url_len);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_MAX_URL_LENGTH value, stat=%#x", stat));
        
                stat = SYSTEMCONFIG_GetStringValue(fileHandle,
		       	configFileSectionName, 
			AVCU_ABR_SESSION_DATA_PARTITION_NAME_KEY,
                        &data_partition_len,
			g_avcu_cfg_mgr.avcu_abr_session_data_partition_name);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ABR_SESSION_DATA_PARTITION_NAME_KEY value, stat=%#x", stat));
                
		stat = SYSTEMCONFIG_GetStringValue(syscommon_fileHandle, 
			SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION, 
			SYSTEMCOMMON_HTTPS_USER_AGENT_KEY,
			&httpUserAgentLen,
			g_avcu_cfg_mgr.http_user_agent);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_HTTP_USER_AGENT_KEY value, stat=%#x", stat));

#ifdef IP_SECURE_SOCKETS
   		stat = SYSTEMCONFIG_GetStringValue(syscommon_fileHandle, 
			SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION, 
			SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY,
			&httpUserAgentLen,
			g_avcu_cfg_mgr.ssl_ca_info);
		STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTPS_SSL_CAINFO value, stat=%#x", stat));

   		stat = SYSTEMCONFIG_GetStringValue(syscommon_fileHandle, 
			SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION, 
			SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY,
			&httpUserAgentLen,
			g_avcu_cfg_mgr.ssl_cipher_list);
		STAT_CHECK_REPORT_WRN(stat, ("failed to get AVCU_HTTPS_CIPHER_LIST value, stat=%#x", stat));
#endif

		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName,
			AVCU_FI_CM_SIZE_KEY,
			&g_avcu_cfg_mgr.frame_injection_cm_size);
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
            &g_avcu_cfg_mgr.frame_injection_cm_num_buffers);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_NUM_BUFFERS_KEY value, stat=%#x", stat));

        stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
            configFileSectionName,
            AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY,
            &g_avcu_cfg_mgr.frame_injection_cm_num_samples_per_buffer);
        STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_FI_CM_NUM_SAMPLES_PER_BUFFER_KEY value, stat=%#x", stat));

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
		stat = SYSTEMCONFIG_GetIntegerValue(fileHandle,
			configFileSectionName,
			AVCU_ENCRYPTED_CM_SIZE_KEY,
			&g_avcu_cfg_mgr.encrypted_cm_size);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CM_SIZE_KEY value, stat=%#x", stat));

		cmDeviceNameLen = AVCU_CM_MAX_DEVICE_NAME_LENGTH +1U;
		stat = SYSTEMCONFIG_GetStringValue(fileHandle,
			configFileSectionName,
			AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY,
			&cmDeviceNameLen,
			g_avcu_cfg_mgr.encrypted_cm_device);
		STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get AVCU_ENCRYPTED_CM_DEVICE_NAME_KEY value, stat=%#x", stat));
#endif

		isInitialized = 1U;
		g_avcu_cfg_mgr.is_config_read = 1;
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;

	if(fileHandle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmp_stat = SYSTEMCONFIG_CloseFile(fileHandle);
		STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to close config file, stat=%#x", stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}
	}
	if(syscommon_fileHandle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmp_stat = SYSTEMCONFIG_CloseFile(syscommon_fileHandle);
		STAT_CHECK_REPORT_WRN(tmp_stat, ("failed to close config file, stat=%#x", stat));
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			stat = tmp_stat;
		}
	}
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetMemPoolParams(char **p_pool_name, uint32_t *p_pool_flages, uint32_t	*p_pool_size)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetMemPoolParams");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_pool_name	= g_avcu_cfg_mgr.pool_name;
	*p_pool_flages	= g_avcu_cfg_mgr.pool_flags;
	*p_pool_size	= g_avcu_cfg_mgr.pool_size;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPChunkSize(uint32_t	*p_chunk_size, AVCU_HTTP_CONTEXT_TYPE context_type)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPChunkSize");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	if(context_type == AVCU_HTTP_CONTEXT_TYPE_MAIN)
	{
		*p_chunk_size = g_avcu_cfg_mgr.main_ctx_http_chunk_size;	
	}
	else /* if(context_type == AVCU_HTTP_CONTEXT_TYPE_SECONDARY)*/
	{
		*p_chunk_size = g_avcu_cfg_mgr.seconary_ctx_http_chunk_size;
	}

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPAudioOnlyChunkSize(uint32_t	*p_chunk_size)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPAudioOnlyChunkSize");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_chunk_size = g_avcu_cfg_mgr.main_audio_only_ctx_http_chunk_size;	

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}


/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEOFThreshold(uint32_t	*p_eof_threshold)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEOFThreshold");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_eof_threshold = g_avcu_cfg_mgr.eof_threshold;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPThreadPriority(uint32_t	*p_http_thread_priority)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetHTTPThreadPriority");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0U) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_http_thread_priority = g_avcu_cfg_mgr.http_thread_priority;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetURLMaxLength(uint32_t	*p_max_url_len)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetURLMaxLength");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_max_url_len = g_avcu_cfg_mgr.max_url_len;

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
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMSize(uint32_t	*p_cm_length)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetFrameInjectionCMSize");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_cm_length = g_avcu_cfg_mgr.frame_injection_cm_size;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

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

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMSize(uint32_t	*p_cm_length)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEncryptedCMSize");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_cm_length = g_avcu_cfg_mgr.encrypted_cm_size;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMDeviceName(char **p_cm_name)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetEncryptedCMDeviceName");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_cm_name = g_avcu_cfg_mgr.encrypted_cm_device;

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}
#endif

/*=========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetPartitionName(char	**p_data_partition)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AVCU_CONFIG_GetPartitionName");

	COND_CHECK_ABORT_SET_ERR_REPORT_ERR(((isInitialized != 0) && (g_avcu_cfg_mgr.is_config_read != 0)), stat, AVCU_API_STATUS_FAILURE, ("Try to get config param before loaded from file, stat=%#x", stat));

	*p_data_partition = g_avcu_cfg_mgr.avcu_abr_session_data_partition_name;

	EXCEPTION_HANDLER;
	return stat;
}
