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

#include <string.h>

#include "systemconfig.h"

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_config.h"

/* AVCU CDM segment ID for DIAG */
extern uint32_t                 gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

#define AVCU_CDM_CONFIG_FILE_NAME   "avcu_cdm.cfg"

/* Defines the name for the configuration section in the config file */
#define AVCU_CDM_CONFIG_SECTION_MEMORY_POOL            ("AVCU_CDM_MEM_POOL")

/* Defines the name for the configuration section in the config file */
#define AVCU_CDM_CONFIG_SECTION_GENERAL            ("AVCU_CDM_GENERAL")

/* Defines the name for the key of the pool name in the config file */
#define AVCU_CDM_MEMMAN_MEMORY_POOL_NAME_KEY        ("AVCU_CDM_POOL_NAME")

/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define AVCU_CDM_MEMMAN_MEMORY_POOL_FLAGS_KEY        ("AVCU_CDM_POOL_FLAGS")

#define    AVCU_CDM_MEMORY_POOL_DEFAULT_FLAGS            (0U)

/** @brief Defines the name for the key of the pool size in the config file*/
#define AVCU_CDM_MEMMAN_MEMORY_POOL_SIZE_KEY        ("AVCU_CDM_POOL_SIZE")

/** @brief Defines the name for the key of the DRM partition name in the config file*/
#define AVCU_CDM_PLAYREADY_DRM_PARTITION_NAME_KEY        ("AVCU_CDM_PLAYREADY_DRM_PARTITION_NAME")

/** @brief Defines the name for the key of the DRM partition name in the config file*/
#define AVCU_CDM_PLAYREADY_DRM_PATH_NAME_KEY        ("AVCU_CDM_PLAYREADY_DRM_PATH")

/** @brief Defines the name for the configuration section for key system in the config file */
#define AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED               ("AVCU_CDM_KEY_SYSTEM_SUPPORTED")

/** @brief Defines the name for the key systems supported count in the config file */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT                        ("KEY_SYSTEM_SUPPORTED_COUNT")

/** @brief Defines the name for the key system supported type in the config file */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE                         ("KEY_SYSTEM_SUPPORTED_TYPE_0")

/** @brief Defines the name for the key system supported name in the config file */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME                         ("KEY_SYSTEM_SUPPORTED_NAME_0")


/* Read config file only once and store the parameters in global variable */
static uint32_t isInitialized = 0U;

AVCU_CDM_CONFIG_MANAGER g_avcu_cdm_cfg_mgr;

SYSTEM_STATUS AVCU_CDM_CONFIG_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_closefile = AVCU_CDM_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;

    uint32_t            poolNameLen           = AVCU_CDM_MEMMAN_MAX_POOL_NAME_LENGTH + 1U;
    char               *configFileSectionName = AVCU_CDM_CONFIG_SECTION_MEMORY_POOL;

    uint32_t partitionNameLen = AVCU_CDM_PLAYREADY_MAX_DRM_PARTITION_NAME_LENGTH + 1U;
    uint32_t drmPathLen = AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN + 1U;


    /* For cleanup if initialisation fails */
    enum
    {
        DONE_OPEN_FILE,
        DONE_RD_CONFIG,
        DONE_CLOSE_FILE
    };
    uint32_t done_init_bmask = 0;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CONFIG_Init");

    if(isInitialized == 0U)
    {
        memset((void*)(&g_avcu_cdm_cfg_mgr), 0, sizeof(g_avcu_cdm_cfg_mgr));

        /* Open config file */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_OpenFile(AVCU_CDM_CONFIG_FILE_NAME, &fileHandle),
            done_init_bmask, DONE_OPEN_FILE,
            ("failed to open config file=%s, stat=%#x", AVCU_CDM_CONFIG_FILE_NAME, status) );

        /* Get memory pool parameters */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_GetStringValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_MEMORY_POOL_NAME_KEY, &poolNameLen, g_avcu_cdm_cfg_mgr.pool_name),
            done_init_bmask, DONE_RD_CONFIG,
            ("failed to get AVCU_CDM_MEMMAN_MEMORY_POOL_NAME_KEY value, stat=%#x", status) );


        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_MEMORY_POOL_FLAGS_KEY, &g_avcu_cdm_cfg_mgr.pool_flags),
            done_init_bmask, DONE_RD_CONFIG,
            ("failed to get AVCU_CDM_MEMMAN_MEMORY_POOL_FLAGS_KEY value, stat=%#x", status) );

        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_GetIntegerValue(fileHandle, configFileSectionName, AVCU_CDM_MEMMAN_MEMORY_POOL_SIZE_KEY, &g_avcu_cdm_cfg_mgr.pool_size),
            done_init_bmask, DONE_RD_CONFIG,
            ("failed to get AVCU_CDM_MEMMAN_MEMORY_POOL_SIZE_KEY value, stat=%#x", status) );

        /* Get key system supported parameters */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            AVCU_CDM_CONFIG_ReadKeySupported(fileHandle),
            done_init_bmask, DONE_RD_CONFIG,
            ("AVCU_CDM_CONFIG_ReadKeySupported failed with status = 0x%x", status) );

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
        /* Get DRM partition name parameter */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_GetStringValue(fileHandle, AVCU_CDM_CONFIG_SECTION_GENERAL, AVCU_CDM_PLAYREADY_DRM_PARTITION_NAME_KEY,
            &partitionNameLen, g_avcu_cdm_cfg_mgr.playready_drm_partition_name),
            done_init_bmask, DONE_RD_CONFIG,
            ("failed to get AVCU_CDM_PLAYREADY_DRM_PARTITION_NAME_KEY value, stat=%#x", status) );

        /* Get DRM path name parameter */
        STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
            SYSTEMCONFIG_GetStringValue(fileHandle, AVCU_CDM_CONFIG_SECTION_GENERAL, AVCU_CDM_PLAYREADY_DRM_PATH_NAME_KEY,
            &drmPathLen, g_avcu_cdm_cfg_mgr.playready_drm_storage_path_name),
            done_init_bmask, DONE_RD_CONFIG,
            ("failed to get AVCU_CDM_PLAYREADY_DRM_PARTITION_NAME_KEY value, stat=%#x", status) );
#endif
        /* Close file handle */
        TERM_IF_INITIALISED(done_init_bmask, DONE_OPEN_FILE,
            EXECFN_SETPASSBIT_REPORT_ERR(status_closefile,
                SYSTEMCONFIG_CloseFile(fileHandle),
                done_init_bmask, DONE_CLOSE_FILE,
                ("failed to close config file, status=%#x", status_closefile) ) );

        if( SYSTEM_STATUS_IS_OK(status) && SYSTEM_STATUS_IS_OK(status_closefile))
        {
            isInitialized = 1U;
            g_avcu_cdm_cfg_mgr.is_config_read = 1;

            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    return status;
}


SYSTEM_STATUS AVCU_CDM_CONFIG_GetMemPoolParams(char **p_pool_name, uint32_t *p_pool_flages, uint32_t    *p_pool_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CONFIG_GetMemPoolParams");

    if( (p_pool_name == NULL) || (p_pool_flages == NULL) || (p_pool_size == NULL) || (isInitialized == 0U) || (g_avcu_cdm_cfg_mgr.is_config_read == 0) )
    {
        DIAG_LOG_ERROR( AVCU_CDM_DIAG_SEG_ID, ("Invalid params/Config param not loaded from file: 0x%x, 0x%x, 0x%x, %d, %d",
            p_pool_name, p_pool_flages, p_pool_size, isInitialized, g_avcu_cdm_cfg_mgr.is_config_read) );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        *p_pool_name    = g_avcu_cdm_cfg_mgr.pool_name;
        *p_pool_flages  = g_avcu_cdm_cfg_mgr.pool_flags;
        *p_pool_size    = g_avcu_cdm_cfg_mgr.pool_size;
    }

    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_GetDrmPartitionName(char **p_drm_partition)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CONFIG_GetDrmPartitionName");

    if( (p_drm_partition == NULL) || (isInitialized == 0U) || (g_avcu_cdm_cfg_mgr.is_config_read == 0) )
    {
        DIAG_LOG_ERROR( AVCU_CDM_DIAG_SEG_ID, ("Invalid params/Config param not loaded from file: 0x%x, %d, %d",
            p_drm_partition, isInitialized, g_avcu_cdm_cfg_mgr.is_config_read) );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        *p_drm_partition = g_avcu_cdm_cfg_mgr.playready_drm_partition_name;
    }

    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_GetDrmStorePathName(char **p_drm_path)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_CONFIG_GetDrmPartitionName");

    if( (p_drm_path == NULL) || (isInitialized == 0U) || (g_avcu_cdm_cfg_mgr.is_config_read == 0) )
    {
        DIAG_LOG_ERROR( AVCU_CDM_DIAG_SEG_ID, ("Invalid params/Config param not loaded from file: 0x%x, %d, %d",
            p_drm_path, isInitialized, g_avcu_cdm_cfg_mgr.is_config_read) );

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        *p_drm_path = g_avcu_cdm_cfg_mgr.playready_drm_storage_path_name;
    }

    return status;
}

static SYSTEM_STATUS AVCU_CDM_CONFIG_ReadKeySupported(SYSTEMCONFIG_HANDLE fileHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t keySystemSupportedCount = 0U,keySystemSupportedIdx = 0U;
    uint32_t keySystemSupportedTypesLen = 0U,keySystemSupportedTypesIdxPos = 0U,keySystemSupportedTypesValueLen = 0U;
    uint32_t keySystemSupportedNamesLen = 0U,keySystemSupportedNamesIdxPos = 0U,keySystemSupportedNamesValueLen = 0U;
    char     keySystemSupportedTypes[] = AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE;
    char     keySystemSupportedNames[] = AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME;


    DIAG_DECLARE_FUNCTION("AVCU_CDM_CONFIG_ReadKeySupported");

    if(!SYSTEM_STATUS_IS_OK(
            status = SYSTEMCONFIG_GetIntegerValue(/* Total number of supported keysystem */
                                                    fileHandle,
                                                    AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED,
                                                    AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT,
                                                    &g_avcu_cdm_cfg_mgr.keysystem_supported_count)) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("failed to read %s from config file, status=%#x",
                                AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT, status));
    }
    else if((g_avcu_cdm_cfg_mgr.keysystem_supported_count == 0U) || (g_avcu_cdm_cfg_mgr.keysystem_supported_count > AVCU_CDM_KEY_SYSTEM_SUPPORTED_MAX_COUNT))
    {
        AVCU_CDM_DIAG_LOG_FATAL(("Invalid KEY_SYSTEM_SUPPORTED_COUNT value: %d", g_avcu_cdm_cfg_mgr.keysystem_supported_count));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        keySystemSupportedCount = g_avcu_cdm_cfg_mgr.keysystem_supported_count;
        
        /* Idx is at the end for keysystem type */
        keySystemSupportedTypesLen = strlen(AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE);
        keySystemSupportedTypesIdxPos = keySystemSupportedTypesLen - 1;

        /* Idx is at the end for keysystem name */
        keySystemSupportedNamesLen = strlen(AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME);
        keySystemSupportedNamesIdxPos = keySystemSupportedNamesLen - 1;

        /* Print key system supported count */
        AVCU_CDM_DIAG_LOG_INFO(("%s: %d", AVCU_CDM_KEY_SYSTEM_SUPPORTED_COUNT, keySystemSupportedCount));

        /* Initialize all system strings, so we know none are allocated */
        for(keySystemSupportedIdx=0 ; (keySystemSupportedIdx < keySystemSupportedCount) ; keySystemSupportedIdx++)
        {
            /* Construct the name such as "KEY_SYSTEM_SUPPORTED_TYPE_0" by just changing the last character */
            keySystemSupportedTypes[keySystemSupportedTypesIdxPos] = keySystemSupportedIdx + '0';
            keySystemSupportedTypesValueLen = AVCU_CDM_KEY_SYSTEM_SUPPORTED_TYPE_LENGTH + 1U;

            /* Construct the name such as "KEY_SYSTEM_SUPPORTED_NAME_0" by just changing the last character */
            keySystemSupportedNames[keySystemSupportedNamesIdxPos] = keySystemSupportedIdx + '0';
            keySystemSupportedNamesValueLen = AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_LENGTH + 1U;

            /* Read from config file */
            if(!SYSTEM_STATUS_IS_OK(
                status = SYSTEMCONFIG_GetStringValue( /* Supported keysystem types */
                                                    fileHandle,
                                                    AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED,
                                                    keySystemSupportedTypes,
                                                    &keySystemSupportedTypesValueLen,
                                                    &g_avcu_cdm_cfg_mgr.keysystem_supported_type[keySystemSupportedIdx])) )
            {
                /* Config file read failed for keysystem_type */
                AVCU_CDM_DIAG_LOG_ERROR(("Read from config file failed for keysystemtype: %s,  at index=%u,  with status=%#x", keySystemSupportedTypes, keySystemSupportedIdx, status));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(
                status = SYSTEMCONFIG_GetStringValue( /* Supported keysystem names */
                                                    fileHandle,
                                                    AVCU_CDM_CONFIG_SECTION_KEY_SYSTEM_SUPPORTED,
                                                    keySystemSupportedNames,
                                                    &keySystemSupportedNamesValueLen,
                                                    &g_avcu_cdm_cfg_mgr.keysystem_supported_name[keySystemSupportedIdx])) )
            {
                /* Config file read failed for keysystem_name */
                AVCU_CDM_DIAG_LOG_ERROR(("Read from config file failed for keysystemname: %s,  at index=%u,  with status=%#x", keySystemSupportedNames, keySystemSupportedIdx, status));
                break;
            }
            else
            {
                /* Print key system supported info (type and name) */
                AVCU_CDM_DIAG_LOG_INFO(("%s: %s",keySystemSupportedTypes, g_avcu_cdm_cfg_mgr.keysystem_supported_type[keySystemSupportedIdx]));
                AVCU_CDM_DIAG_LOG_INFO(("%s: %s",keySystemSupportedNames, g_avcu_cdm_cfg_mgr.keysystem_supported_name[keySystemSupportedIdx]));             
            } 
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported(uint32_t* p_key_system_supported_count)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetNumberOfKeySystemsSupported");

    if(p_key_system_supported_count == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        *p_key_system_supported_count = g_avcu_cdm_cfg_mgr.keysystem_supported_count;
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_type)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetKeySystemTypeByIndex");

    if(g_avcu_cdm_cfg_mgr.keysystem_supported_count == 0)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("keySystemSupportedCount is 0"));
    }
    if( (KeySystemIndex >= g_avcu_cdm_cfg_mgr.keysystem_supported_count) || (p_key_system_supported_type == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        *p_key_system_supported_type  = g_avcu_cdm_cfg_mgr.keysystem_supported_type[KeySystemIndex];
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex(uint32_t KeySystemIndex, char **p_key_system_supported_name)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_CONFIG_API_GetKeySystemNameByIndex");

    if(g_avcu_cdm_cfg_mgr.keysystem_supported_count == 0)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("keySystemSupportedCount is 0"));
    }
    if( (KeySystemIndex >= g_avcu_cdm_cfg_mgr.keysystem_supported_count) || (p_key_system_supported_name == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        *p_key_system_supported_name  = g_avcu_cdm_cfg_mgr.keysystem_supported_name[KeySystemIndex];
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

