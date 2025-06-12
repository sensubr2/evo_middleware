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

#ifndef _AVCU_CONFIG_H_
#define _AVCU_CONFIG_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum AVCU_HTTP_CONTEXT_TYPE_Tag
{
    AVCU_HTTP_CONTEXT_TYPE_MAIN,
    AVCU_HTTP_CONTEXT_TYPE_SECONDARY
}AVCU_HTTP_CONTEXT_TYPE;

/* Defines the maximum length for the pool name */
#define AVCU_MEMMAN_MAX_POOL_NAME_LENGTH        (64U)

/** @brief Defines the maximum length of the http user agent string*/
#define AVCU_HTTP_MAX_USER_AGENT_LENGTH         (64)

/** @brief Defines the maximum length of the CM device name string*/
#define AVCU_CM_MAX_DEVICE_NAME_LENGTH          (31)

#define AVCU_SERVICE_CERT_PATH_NAME_LENGTH      (100)

/** @brief Defines the maximum lenght of the http user agent string*/
#define AVCU_HTTPS_SSL_CA_INFO_LENGTH           (128)

/** @brief Defines the maximum lenght of the http user agent string*/
#define AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH       (128)

/** @brief Max abr session data storage path length */
#define AVCU_MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH          (255u)

typedef enum AVCU_CONFIG_ARBITER_PRIORITY_Tag {
    AVCU_CONFIG_ARBITER_PRIORITY_STREAMING,
    AVCU_CONFIG_ARBITER_PRIORITY_DOWNLOAD
}AVCU_CONFIG_ARBITER_PRIORITY;

typedef enum AVCU_CONFIG_THROTTLER_STREAM_TYPE_Tag {
    AVCU_CONFIG_THROTTLER_STREAM_TYPE_AUDIO,
    AVCU_CONFIG_THROTTLER_STREAM_TYPE_VIDEO,
    AVCU_CONFIG_THROTTLER_STREAM_TYPE_SUBTITLE,
} AVCU_CONFIG_THROTTLER_STREAM_TYPE;

typedef struct AVCU_CONFIG_ABR_SESSION_CONFIG_Tag {
    uint32_t iframe_trick_delivery_cap;
    uint32_t rate_updates_gap;
    uint32_t bitrate_reset;
    
    uint32_t tune_bps;
    uint32_t tune_buffered_ms;
    uint32_t tune_deadline_ms;

    uint32_t seek_bps;
    uint32_t seek_buffered_ms;
    uint32_t seek_deadline_ms;

    uint32_t underflow_bps;
    uint32_t underflow_buffered_ms;
    uint32_t underflow_deadline_ms;

    uint32_t transition_buffered_ms;
    ABR_DASH_TRICKMODE_TYPE trick_mode_type;
} AVCU_CONFIG_ABR_SESSION_CONFIG;

/**
 * Bit field to make the filter expression to use
 * when subchannel selection is driven by upstream
 * parameters.
 */
typedef enum {
    AVCU_SUBCHANNEL_FILTER_NONE  = 0, /**< Nothing wll be selected */
    AVCU_SUBCHANNEL_FILTER_RES   = 1, /**< Resolution alone will be used for filter */
    AVCU_SUBCHANNEL_FILTER_BR    = 2, /**< Bitrate alone will be used for filter */
    AVCU_SUBCHANNEL_FILTER_BOTH  = 3, /**< Resolution and bitrate should compare favourably */

    /** Bits used to compare the upstream param to available subchannels
     * LHS is the available subchannel and RHS is the param.
     * AVCU_SUBCHANNEL_FILTER_LT | AVCU_SUBCHANNEL_FILTER_EQ | AVCU_SUBCHANNEL_FILTER_RES
     * will select a subchannel if the subchannel's resolution (both h and v)
     * is less than or equal to that of capping parameter.
     */
    AVCU_SUBCHANNEL_FILTER_EQ    = 4, /**< attribs of subch == attribs of cap param */
    AVCU_SUBCHANNEL_FILTER_LT    = 8, /**< attribs of subch < attribs of cap param */
    AVCU_SUBCHANNEL_FILTER_GT    = 16, /**< attribs of subch > attribs of cap param */
} AVCU_CONFIG_ABR_SUBCHANNEL_FILTER;

typedef struct AVCU_CONFIG_MANAGER_Tag
{
    int         is_config_read;

    bool        use_arbiter;
    uint32_t    arbiter_streaming_priority;
    uint32_t    arbiter_download_priority;
    bool        use_throttler;
    uint32_t    throttler_limit_audio;
    uint32_t    throttler_limit_video;
    uint32_t    throttler_limit_subtitle;
    uint32_t    pool_size;
    uint32_t    pool_flags;
    char        pool_name[AVCU_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];

    uint32_t    main_ctx_http_chunk_size;
    uint32_t    main_audio_only_ctx_http_chunk_size;
    uint32_t    seconary_ctx_http_chunk_size;
    uint32_t    eof_threshold;
    uint32_t    num_http_retries;
    uint32_t    http_thread_priority;
    uint32_t    http_streaming_req_buffer_size;
    uint32_t    http_streaming_req_timeout;
    uint32_t    http_streaming_req_transfer_inactive_timeout;
    uint32_t    http_streaming_req_transfer_inactive_speed;
    uint32_t    http_dld_streaming_req_timeout; 
    uint32_t    max_url_len;
    char        http_user_agent[AVCU_HTTP_MAX_USER_AGENT_LENGTH + 1U];

    uint32_t    frame_injection_cm_size;
    char        frame_injection_cm_device[AVCU_CM_MAX_DEVICE_NAME_LENGTH + 1U];
    uint32_t    frame_injection_cm_num_buffers;
    uint32_t    frame_injection_cm_num_samples_per_buffer;
#if defined(AVCU_USES_AUX_BUFFER)
    uint32_t    frame_injection_aux_buf_size;
#endif
#ifdef FEATURE_DASH_WIDEVINE_DRM
    char        service_cert_dir_path[AVCU_SERVICE_CERT_PATH_NAME_LENGTH + 1U];
    char        service_cert_file_path[AVCU_SERVICE_CERT_PATH_NAME_LENGTH + 1U];
#endif
#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
    /* Details of CM device in which encrypted content is shared with VGDRM and CDI for decryption */
    uint32_t    encrypted_cm_size;
    char        encrypted_cm_device[AVCU_CM_MAX_DEVICE_NAME_LENGTH + 1U];
#ifdef FEATURE_DASH_WIDEVINE_DRM
    uint32_t    encrypted_crypto_cm_size;
    char        encrypted_crypto_cm_device[AVCU_CM_MAX_DEVICE_NAME_LENGTH + 1U];
#endif
#endif
#ifdef FEATURE_DASH_WIDEVINE_DRM
    uint32_t    frame_injection_secure_video_cm_size;
    char        frame_injection_secure_video_cm_device[AVCU_CM_MAX_DEVICE_NAME_LENGTH + 1U];
    uint32_t    frame_injection_secure_audio_cm_size;
    char        frame_injection_secure_audio_cm_device[AVCU_CM_MAX_DEVICE_NAME_LENGTH + 1U];
#endif /* FEATURE_DASH_WIDEVINE_DRM */

#ifdef IP_SECURE_SOCKETS
    char        ssl_ca_info[AVCU_HTTPS_SSL_CA_INFO_LENGTH + 1U];
    char        ssl_cipher_list[AVCU_HTTPS_SSL_CIPHER_LIST_LENGTH + 1U];
#endif
    char        avcu_abr_session_data_partition_name[AVCU_MAX_LEN_ABR_SESSION_DATA_STORAGE_PATH];
    bool        buffer_progress_config_enabled;

    AVCU_CONFIG_ABR_SESSION_CONFIG avcu_abr_session_config;

    AVCU_CONFIG_ABR_SUBCHANNEL_FILTER avcu_abr_subchannel_filter;
}AVCU_CONFIG_MANAGER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU config manager module
 *
 * This function initialized AVCU config manager module.
 *  Config file read, parsed, and its variable is cached.
 *
 *   @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_Init(void);


/*===========================================================================*/
/** @brief  get AVCU memory pool config parameters
 *
 * This function retrieve memory pool parameters read from config file
 *
 * @param **p_pool_name - p to p for storing  pool name string
            *p_pool_flages - p for storing pool flags
            *p_pool_size    - p for storing pool size
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetMemPoolParams(char **p_pool_name, uint32_t *p_pool_flages, uint32_t    *p_pool_size);


/*===========================================================================*/
/** @brief  get AVCU chunk size
 *
 * This function retrieve the http chunk size read from config file
 *
 * @param *p_chunk_size - p for storing chunk size
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPChunkSize(uint32_t *p_chunk_size, AVCU_HTTP_CONTEXT_TYPE context_type);


/*===========================================================================*/
/** @brief  get AVCU chunk size for audio only files
 *
 * This function retrieve the http chunk size for audio only files read from config file
 *
 * @param *p_chunk_size - p for storing chunk size
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPAudioOnlyChunkSize(uint32_t    *p_chunk_size);


/*===========================================================================*/
/** @brief  get AVCU EOF threshold
 *
 * This function retrieve EOF threshold read from config file
 *
 * @param *p_eof_threshold - p for storing EOF threshold
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEOFThreshold(uint32_t  *p_eof_threshold);


/*===========================================================================*/
/** @brief  get AVCU HTTP thread priority
 *
 * This function retrieve HTTP thread priority read from config file
 *
 * @param *p_http_thread_priority - p for storing HTTP thread priority
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPThreadPriority(uint32_t    *p_http_thread_priority);


/*===========================================================================*/
/** @brief  get AVCU max connection retries for recoverable network issues
 *
 * This function retrieve the num of retries for recoverable network issues
 *
 * @param *p_num_retries - p for storing the number of retries
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPConnectionRetries(uint32_t *p_num_retries);

/*===========================================================================*/
/** @brief  get AVCU max URL length
 *
 * This function retrieves the max URL length
 *
 * @param *p_max_url_len - p for storing the max URL length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetURLMaxLength(uint32_t  *p_max_url_len);

/*===========================================================================*/
/** @brief  get AVCU http user agent string
 *
 * This function retrieves the http user agent string
 *
 * @param *p_http_user_agent - p for storing the http user agent string
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPUserAgent(char **p_http_user_agent);

#ifdef IP_SECURE_SOCKETS
/*===========================================================================*/
/** @brief  get AVCU SSL certificate authority information
 *
 * This function retrieves the SSL certificate authority information which
 * is required for https content retrieval.
 *
 * @param *p_ssl_ca_info - p for storing the certificate authoriry info.
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSSLCaInfo(char **p_ssl_ca_info);

/*===========================================================================*/
/** @brief  get AVCU SSL cipher list information
 *
 * This function retrieves the SSL cipher list information (detailing the
 * ciphers that are supported) which is required for https content retrieval.
 *
 * @param *p_ssl_cipher_list - p for storing the cipher list info.
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSSLCipherList(char **p_ssl_cipher_list);
#endif
/*===========================================================================*/
/** @brief  get AVCU frame injection contiguous memory size
 *
 * This function retrieves the frame injection contiguous memory size
 *
 * @param *p_cm_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMSize(uint32_t  *p_cm_length);

/*===========================================================================*/
/** @brief  get AVCU frame injection contiguous memory device name
 *
 * This function retrieves the frame injection contiguous memory device name
 *
 * @param *p_cm_name - p for storing the CM device name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMDeviceName(char    **p_cm_name);

/*===========================================================================*/
/** @brief  get AVCU frame injection contiguous memory number of buffers
 *
 * This function retrieves the frame injection contiguous memory number of
 * buffers which the device is split into
 *
 * @param *p_cm_num_buffers - p for storing the CM number of buffers
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMNumBuffers(uint32_t *p_cm_num_buffers);

/*===========================================================================*/
/** @brief  get AVCU frame injection contiguous memory number of samples per buffer
 *
 * This function retrieves the frame injection contiguous memory number of
 * samples which are requested for each buffer
 *
 * @param *p_cm_num_buffers - p for storing the CM number of samples per buffer
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionCMNumSamplesPerBuffer(uint32_t *p_cm_num_samples_per_buffer);

#if defined(AVCU_USES_AUX_BUFFER)
/*===========================================================================*/
/** @brief  get size of auxillary buffer
 *
 * This function retrieves the memory to be assigned to an auxillary buffer which may be used for audio language change
 *
 * @param *p_aux_buf_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionAuxBufSize(uint32_t  *p_aux_buf_length);
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
/*===========================================================================*/
/** @brief  get dir path of the service certificate to be stored.
 *
 * @param *service_cert_dir_path - pointer to data service certificate dir name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetServiceCertDirPath(char **service_cert_dir_path);

/*===========================================================================*/
/** @brief  get file path of the service certificate to be stored.
 *
 * @param *service_cert_file_path - pointer to data service certificate file name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/

SYSTEM_STATUS AVCU_CONFIG_GetServiceCertFilePath(char **service_cert_file_path);
#endif

#if defined(AVCU_DECRYPTION_USES_CM_DEVICE) || defined(AVCU_DECRYPTION_USES_SHARED_MEMORY)
/*===========================================================================*/
/** @brief  get memory size of CM device in which encrypted content is shared with VGDRM and CDI for decryption
 *
 * This function retrieves the memory size of CM device in which encrypted content is shared with VGDRM and CDI for decryption
 *
 * @param *p_cm_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMSize(uint32_t   *p_cm_length);

/*===========================================================================*/
/** @brief  get device name of CM device in which encrypted content is shared with VGDRM and CDI for decryption
 *
 * This function retrieves the device name of CM device in which encrypted content is shared with VGDRM and CDI for decryption
 *
 * @param *p_cm_name - p for storing the CM device name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetEncryptedCMDeviceName(char **p_cm_name);

#ifdef FEATURE_DASH_WIDEVINE_DRM
/*===========================================================================*/
/** @brief  get memory size of CM device in which decrypted content will be copied by the CryptoDMA
 *
 * This function retrieves the memory size of CM device in which decrypted content will be copied by the CryptoDMA
 *
 * @param *p_cm_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetCryptoEncryptedCMSize(uint32_t *encrypted_cm_length);

/*===========================================================================*/
/** @brief  get device name of CM device in which decrypted content will be copied by the CryptoDMA
 *
 * This function retrieves the device name of CM device in which decrypted content will be copied by the CryptoDMA
 *
 * @param *p_cm_name - p for storing the CM device name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetCryptoEncryptedCMDeviceName(char **encrypted_cm_name);
#endif

#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM

/*===========================================================================*/
/** @brief  get memory size of CM device in which decrypted video data will be copied by the SMP
 *
 * This function retrieves the memory size of CM device in which decrypted video data will be copied by the SMP
 *
 * @param *secure_cm_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureVideoCMSize(uint32_t   *secure_cm_length);

/*===========================================================================*/
/** @brief  get device name of CM device in which decrypted video data will be copied by the SMP
 *
 * This function retrieves the device name of CM device in which decrypted video data will be copied by the SMP
 *
 * @param *secure_cm_name - p for storing the CM device name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureVideoCMDeviceName(char **secure_cm_name);

/*===========================================================================*/
/** @brief  get memory size of CM device in which decrypted audio data will be copied by the SMP
 *
 * This function retrieves the memory size of CM device in which decrypted audio data will be copied by the SMP
 *
 * @param *secure_cm_length - p for storing the CM buffer length
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureAudioCMSize(uint32_t   *secure_cm_length);

/*===========================================================================*/
/** @brief  get device name of CM device in which decrypted audio data will be copied by the SMP
 *
 * This function retrieves the device name of CM device in which decrypted audio data will be copied by the SMP
 *
 * @param *secure_cm_name - p for storing the CM device name
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetFrameInjectionSecureAudioCMDeviceName(char **secure_cm_name);

#endif /* FEATURE_DASH_WIDEVINE_DRM */

/*===========================================================================*/
/** @brief  get data partition name for storing the abr session.
 *
 * This function retrieves the data partion name to store the abr session.
 *
 * @param **p_data_partition - pointer to data partition name.
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetPartitionName(char **p_data_partition);

/*===========================================================================*/
/** @brief  Returns the priority that should be used.
 *
 * This function returns the priority value to use for the given priority type, or 0 on error.
 *
 * @return  The priority read from the config file, or 0.
 */
/*===========================================================================*/
uint32_t AVCU_CONFIG_ArbiterGetPriority(AVCU_CONFIG_ARBITER_PRIORITY priority);

/*===========================================================================*/
/** @brief  Determine if the Arbiter should be used.
 *
 * This function indicates whether the Arbiter should be used.
 *
 * @return  True if the Arbiter should be used, else false.
 */
/*===========================================================================*/
bool AVCU_CONFIG_UseArbiter(void);

/** @brief  Returns the throttling limit that should be used.
 *
 * This function returns the lthrottling limit in Bps for the given stream type, or 0 on error.
 *
 * @return The limit value read from the config file, or 0.
 */
/*===========================================================================*/
uint32_t AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE type);

/*===========================================================================*/
/** @brief  Determine if the Throttler should be used.
 *
 * This function indicates whether the Throttler should be used.
 *
 * @return  True if the Throttler should be used, else false.
 */
/*===========================================================================*/
bool AVCU_CONFIG_UseThrottler(void);

/*===========================================================================*/
/** @brief  get AVCU Http streaming buffer size
 *
 * This function retrieve http  streaming buffer size
 *
 * @param *p_buffer_sz - p for storing the http streaming buffer size
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestBufferSize(uint32_t *p_buffer_sz);

/*===========================================================================*/
/** @brief  get AVCU Http  streaming timeout
 *
 * This function retrieve http  streaming timeout
 *
 * @param *p_timeout - p for storing the http  streaming timeout
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTimeout(uint32_t *p_timeout);

/*===========================================================================*/
/** @brief  get AVCU Http download streaming timeout
 *
 * This function retrieve http download streaming timeout
 *
 * @param *p_timeout - p for storing the http download streaming timeout
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPDownloadStreamingRequestTimeout(uint32_t *p_timeout);

/*===========================================================================*/
/** @brief  get AVCU streaming session config default values
 *
 * This function retrieve AVCU streaming session config default values from the CFG
 *
 * @param *p_session_config - p for storing the session config default values
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/

SYSTEM_STATUS AVCU_CONFIG_GetABRSessionConfiguration(AVCU_CONFIG_ABR_SESSION_CONFIG *p_session_config);

/*===========================================================================*/
/** @brief  get AVCU Http  streaming transfer inactive timeout
 *
 * This function retrieve http  streaming transfer inactive timeout
 *
 * @param *p_timeout - p for storing the http  streaming transfer inactive timeout
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveTimeout(uint32_t *p_timeout);

/*===========================================================================*/
/** @brief  get AVCU Http  streaming transfer inactive speed
 *
 * This function retrieve http  streaming transfer inactive speed
 *
 * @param *p_time - p for storing the http  streaming transfer inactive speed
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetHTTPStreamingRequestTransferInactiveSpeed(uint32_t *p_speed);

/*===========================================================================*/
/** @brief  get AVCU buffer progress configuartion enabler flag
 *
 * This function retrieve buffer configuartion enabler flag
 *
 * @param *configuration_enabled - flag for buffer progress config
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetBufferProgressConfiguration(bool *buffer_progress_config);

/*===========================================================================*/
/** @brief get Subchannel filter modality from configuration.
 *
 * @param [out] subchannel_filter Mode to use provided capping param for filtering video subchannel to use.
 *p
 * @return AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CONFIG_GetSubchannelFilterParamModeConfig(AVCU_CONFIG_ABR_SUBCHANNEL_FILTER *subchannel_filter);

#ifdef __cplusplus
}
#endif

#endif /*_AVCU_CONFIG_H_*/

