#ifndef _TNL_CONFIG_H_
#define _TNL_CONFIG_H_

#include <stdbool.h>

#define TNL_CONFIG_FILE_NAME  "tnl.cfg"

#define TNL_CONFIG_HTTP_MAX_URL_LENGTH                         (1024U)         /* 1KB Size */

#define TNL_DIR_PATH_NAME_MIN_LEN (2U)
#define TNL_DIR_PATH_NAME_LENGTH      (64)
#define TNL_FILE_NAME_LENGTH 64
#define TNL_FILE_NAME_WITH_PATH_LENGTH      (TNL_DIR_PATH_NAME_LENGTH + TNL_FILE_NAME_LENGTH)
/*dirname/segment_%d.m4s is the filename. */
#define TNL_FILE_NAME_PREFIX_LENGTH (TNL_FILE_NAME_LENGTH/2)
#define TNL_FILE_NAME_SUFFIX_LENGTH 6

#define TNL_HTTPS_SSL_OPTIONS_SECTION          ("HTTPS_SSL_OPTIONS")
#define TNL_HTTPS_SSL_CA_INFO_KEY              ("HTTPS_SSL_CA_INFO")
#define TNL_HTTPS_SSL_CIPHER_LIST_KEY          ("HTTPS_SSL_CIPHER_LIST")

#define TNL_HTTPS_SSL_CA_INFO_LENGTH           (128)
#define TNL_HTTPS_SSL_CIPHER_LIST_LENGTH       (128)

/*Downloaded init file will be stored at iframe_download_dir_path/init_<index>.mp4 */
#define TNL_INIT_SEGMENT_STORAGE_NAME_PREFIX "/init_"
#define TNL_INIT_SEGMENT_STORAGE_NAME_SUFFIX ".mp4"
//Downloaded iframe segments will be stored at segment iframe_download_dir_path/segment_<segmentNum>.m4s
#define TNL_SEGMENT_FILE_STORAGE_NAME_PREFIX "/segment_"
#define TNL_SEGMENT_FILE_STORAGE_NAME_SUFFIX ".m4s"
//Decoded iframes will be stored at iframe_decode_dir_path/img<%04d(segmentNum)>.ppm
#define TNL_DECODED_IFRAME_FILE_STORAGE_NAME_PREFIX "/img"
#define TNL_DECODED_IFRAME_FILE_STORAGE_NAME_SUFFIX ".ppm"


typedef struct TNL_CONFIG_MANAGER_Tag
{
    int         is_config_read;
    uint32_t    num_http_retries;
    uint32_t    http_thread_priority;
    uint32_t    http_iframe_seg_req_buffer_size;
    uint32_t    http_iframe_seg_req_timeout;
    uint32_t    dld_window_size;
    char        iframe_download_dir_path[TNL_DIR_PATH_NAME_LENGTH + 1U];
    char        iframe_decode_dir_path[TNL_DIR_PATH_NAME_LENGTH + 1U];
    char        ssl_ca_info[TNL_HTTPS_SSL_CA_INFO_LENGTH + 1U];
    char        ssl_cipher_list[TNL_HTTPS_SSL_CIPHER_LIST_LENGTH + 1U];
    uint32_t    num_abr_iframe_url_read_retries;
}TNL_CONFIG_MANAGER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize TNL config manager module
 *
 * This function initialized TNL config manager module.
 *  Config file read, parsed, and its variable is cached.
 *
 *   @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_Init(void);

/*===========================================================================*/
/** @brief  get TNL HTTP retires
 *
 * This function retrieve retry count from config file
 *
 * @param *p_num_retries - p for storing HTTP retires
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPConnectionRetries(uint32_t    *p_num_retries);

/*===========================================================================*/
/** @brief  get TNL Iframe segmnet url read retires from abr
 *
 * This function retrieve url read retry count from config file
 *
 * @param *p_num_retries - p for storing iframe segment url retires
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetIframeSegmentUrlReadRetries(uint32_t    *p_num_retries);

/*===========================================================================*/
/** @brief  get TNL HTTP thread priority
 *
 * This function retrieve HTTP thread priority read from config file
 *
 * @param *p_http_thread_priority - p for storing HTTP thread priority
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPThreadPriority(uint32_t    *p_http_thread_priority);

/*===========================================================================*/
/** @brief  get TNL Http streaming buffer size
 *
 * This function retrieve http  streaming buffer size
 *
 * @param *p_buffer_sz - p for storing the http streaming buffer size
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPIframeRequestBufferSize(uint32_t *p_buffer_sz);

/*===========================================================================*/
/** @brief  get TNL Http  streaming timeout
 *
 * This function retrieve http  streaming timeout
 *
 * @param *p_timeout - p for storing the http  streaming timeout
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetHTTPStreamingRequestTimeout(uint32_t *p_timeout);

/*===========================================================================*/
/** @brief  get dir path of the downloaded iframes to be stored.
 *
 * @param *iframe_download_dir_path - pointer to thumbnail download dir name
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetIframeDownloadDirPath(char **iframe_download_dir_path);

/*===========================================================================*/
/** @brief  get dir path of the decoded iframes to be stored.
 *
 * @param *iframe_decode_dir_path - pointer to thumbnail decode dir name
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetIframeDecodeDirPath(char **iframe_decode_dir_path);

/*===========================================================================*/
/** @brief  get download window size, which is max no. of downloaded segments.
 *
 * @param *dld_window_size - pointer to window size
 *
 * @return       TNL_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS TNL_CONFIG_GetDownloadWindowSize(uint32_t *dld_window_size);

#endif /*_TNL_CONFIG_H_*/
