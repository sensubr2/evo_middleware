/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_CONFIG_H_
#define _AVCU_CDM_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "avcu_cdm_common.h"


/* Print debug messages for testing decryption */
#define AVCU_CDM_DBG_KEY_TABLE
#define AVCU_CDM_DBG_ENABLE_KID_KEY_HEX_PRINTS

/* Defines the maximum length for the pool name */
#define AVCU_CDM_MEMMAN_MAX_POOL_NAME_LENGTH        (64U)

/* Defines the maximum length for the partition name */
#define AVCU_CDM_PLAYREADY_MAX_DRM_PARTITION_NAME_LENGTH        (32U)

#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE_LENGTH      (16U)
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_LENGTH      (64U)

#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT         (9)


typedef struct AVCU_CDM_CONFIG_MANAGER_Tag
{
    int         is_config_read;

    uint32_t    pool_size;
    uint32_t    pool_flags;
    char        pool_name[AVCU_CDM_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];
    char        playready_drm_partition_name[AVCU_CDM_PLAYREADY_MAX_DRM_PARTITION_NAME_LENGTH + 1U];
    char        playready_drm_storage_path_name[AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN + 1U];
    uint32_t    keysystem_supported_count;
    char        keysystem_supported_type[AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT][AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE_LENGTH + 1U];
    char        keysystem_supported_name[AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT][AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_LENGTH +1U];
    
}AVCU_CDM_CONFIG_MANAGER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU CDM config manager module
 *
 * This function initialized AVCU CDM config manager module.
 *    Config file read, parsed, and its variable is cached.
 *
 *   @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_Init(void);


/*===========================================================================*/
/** @brief    get AVCU CDM memory pool config parameters
 *
 * This function retrieve memory pool parameters read from config file
 *
 * @param **p_pool_name - p to p for storing  pool name string
             *p_pool_flages - p for storing pool flags
             *p_pool_size    - p for storing pool size
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_GetMemPoolParams(char **p_pool_name, uint32_t *p_pool_flages, uint32_t    *p_pool_size);


/*===========================================================================*/
/** @brief    get AVCU CDM PlayReady DRM partition name
 *
 * This function retrieve PlayReady DRM partition name read from config file
 *
 * @param **p_drm_partition - p to p for storing  partition name string
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_GetDrmPartitionName(char **p_drm_partition);


/*===========================================================================*/
/** @brief    get AVCU CDM PlayReady DRM path name
 *
 * This function retrieve PlayReady DRM path name read from config file
 *
 * @param **p_drm_path - p to p for storing  partition name string
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_GetDrmStorePathName(char **p_drm_path);


/*========================================================================================*/
/** @brief    get AVCU CDM Key System Supported Parameters
 *
 * This function retrieve AVCU CDM Key System Supported info read from config file
 *
 * @param  fileHandle - for storing  keysystem supported params
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*========================================================================================*/
static SYSTEM_STATUS AVCU_CDM_CONFIG_ReadKeySupported(SYSTEMCONFIG_HANDLE fileHandle);


/*========================================================================================*/
/** @brief    get AVCU CDM Key System Supported Parameters Count
 *
 * This function retrieve total numbers of Supported Key Systems read from config file
 *
 * @param  *p_key_system_supported_count - p for storing  keysystem supported count
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*========================================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported(uint32_t *p_key_system_supported_count);


/*==============================================================================================*/
/** @brief    get AVCU CDM Key System Supported Types by Index value
 *
 * This function retrieve Key System Supported type info by Index value
 *
 * @param[input]  KeySystemIndex - index for which will get KeySystem Supported type info
 * @param[output] **p_key_system_supported_name - p to p for storing  keysystem supported type
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===============================================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_type);


/*===============================================================================================*/
/** @brief    get AVCU CDM Key System Supported Names by Index value
 *
 * This function retrieve Key System Supported name info by Index value
 *
 * @param[input]  KeySystemIndex - index for which will get KeySystem Supported type info
 * @param[output] **p_key_system_supported_name - p to p for storing  keysystem supported type
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===============================================================================================*/
SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_name);

#ifdef __cplusplus
}
#endif

#endif /*_AVCU_CDM_CONFIG_H_*/

