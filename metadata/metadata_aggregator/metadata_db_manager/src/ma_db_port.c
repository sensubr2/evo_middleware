/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include "string.h"
#include "stdlib.h"

/*DB Helper includes */
#include "ma_db_api.h"
#include "ma_db_diag.h"
#include "ma_db.h"
#include "ma_db_port.h"

#ifndef WIN32
#include "apiofs.h"
#if defined (MA_DB_ENABLE_TMPFS_MOUNT)
#include "systemstring.h"
#include "systemutil_handle.h"
#include "systemconfig.h"
#endif /* MA_DB_ENABLE_TMPFS_MOUNT */
#endif

#ifdef WIN32

MA_DB_STATUS Ma_Db_Create_Db_Dir()
{
    uint8_t temp_buffer[MA_DB_MAX_DIR_PATH_LENGTH] = {0};

    sprintf((char *)temp_buffer,"%s%s",MA_DB_FS_IDENTIFIER,
             MA_DB_DIR_NAME);

    mkdir(temp_buffer, 0777);

    return MA_DB_STATUS_OK;
}

#else

#if defined (MA_DB_ENABLE_TMPFS_MOUNT)

MA_DB_STORAGE_INFO_CONFIG g_ma_db_storage_info;

static uint32_t ExtractIntValue(uint8_t *ptrStr)
{
    uint8_t tempStr[MAX_FS_MEM_VALUE_LENGTH] = {0}; /* Assuming g_ma_db_storage_info.mem_size value will not cross (999 * 1024 *1024)*/
    uint32_t value = 0;
    uint8_t lastchar = 0;
    uint8_t size = 0;

    ptrStr += 5; /* skip 5 chars to point to Integer value */
    size = strlen((char *)ptrStr);
    lastchar = ptrStr[size - 1];
    if(lastchar >= '0' && lastchar <= '9') {
        strncpy((char *)tempStr,(char *)ptrStr,size);
    } else {
        strncpy((char *)tempStr,(char *)ptrStr, size - 1);
    }
    value = atoi(tempStr);
    if(lastchar == 'm' || lastchar == 'M')
    {
        value = value * 1024 * 1024;
    } else if (lastchar == 'k' || lastchar == 'K') {
        value = value * 1024;
    }

    return value;
}


static STATUS MA_Db_ReadConfigFile(void)
{
    STATUS                          status = NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = 0;
    uint32_t                           storage_type_len = MA_DB_FILE_SYSTEM_PATH_LENGTH;
    uint32_t                           mem_size_len = MA_DB_MAX_MOUNT_OPTION_LENGTH;

    MA_DB_DECLARE_FN();

    memset(g_ma_db_storage_info.path_name, '\0', MA_DB_FILE_SYSTEM_PATH_LENGTH);
    memset(g_ma_db_storage_info.mem_size, '\0', MA_DB_MAX_MOUNT_OPTION_LENGTH);
    g_ma_db_storage_info.max_mem_size=0;

    if (SYSTEMCONFIG_OpenFile(MA_DB_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        MA_DB_LOG_INFO(("SYSTEMCONFIG_OpenFile [%s] failed",MA_DB_CONFIG_FILE_NAME));
        strcpy((char*)g_ma_db_storage_info.path_name, (char*)MA_DB_DEFAULT_TMPFS_PATH);
        strcpy((char*)g_ma_db_storage_info.mem_size, (char*)MA_DB_DEFAULT_MEM_SIZE); /* Default value set is 6MB*/
        g_ma_db_storage_info.max_mem_size = ExtractIntValue(g_ma_db_storage_info.mem_size);
    }
    else
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)MA_DB_STORAGE_INFO,
                                                            (const char *)MA_DB_MOUNT_PATH,
                                                            (uint32_t *)&storage_type_len,
                                                            (char *)g_ma_db_storage_info.path_name))
        {
            MA_DB_LOG_INFO(("Failed to get storage path [%s]",MA_DB_CONFIG_FILE_NAME));
            strcpy((char *)g_ma_db_storage_info.path_name, (char*)MA_DB_DEFAULT_TMPFS_PATH);
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)MA_DB_STORAGE_INFO,
                                                            (const char *)MA_DB_MEM_SIZE,
                                                            (uint32_t *)&mem_size_len,
                                                            (char *)g_ma_db_storage_info.mem_size))
        {
            MA_DB_LOG_INFO(("SYSTEMCONFIG_GetStringValue failed while reading max size"));
            strcpy((char *)g_ma_db_storage_info.mem_size, (char *)MA_DB_DEFAULT_MEM_SIZE); /* Default value set is 6MB*/
        }

        g_ma_db_storage_info.max_mem_size = ExtractIntValue(g_ma_db_storage_info.mem_size);

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            MA_DB_LOG_INFO(("Inside SYSTEMCONFIG_CloseFile"));
            status = NOT_OK;
        }
    }
    MA_DB_LOG_INFO(("InitializeGlobals, mount path = [%s] : max_mem_size: [%d] memory size = [%s] status = [%d]",g_ma_db_storage_info.path_name, g_ma_db_storage_info.max_mem_size,g_ma_db_storage_info.mem_size, status));

    MA_DB_FN_EXIT(status);
    return(status);
}


MAG_STATUS MA_Db_MountTempfsPartition(void)
{
    STATUS status = NOT_OK;
    STORAGE_PARTITIONS_INFO partition_info={0};
    FS_MOUNT_OPTIONS_INFO mount_data={0};
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MA_DB_DECLARE_FN();

   (void)MA_Db_ReadConfigFile();

    /* Initialising all the local variables */
    memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
    memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
    /* Need to intialize the storage path, means to create the path and mount the storage */

    /* as of now only device type is sufficient, so other fields are not updated */
    /* partition_info.dev_name_info.device_name =
            partition_info.dev_name_info.dev_name_len =
            partition_info.features =
            partition_info.power_state =
            partition_info.sector_count =
            partition_info.sector_size = */

    partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
    mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */

    strcpy((char *)mount_data.size, (char *)g_ma_db_storage_info.mem_size);   /* Setting the size to mount data */
    mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */

    status = (STATUS)APIMountStoragePartition(g_ma_db_storage_info.path_name, &partition_info, mount_flag, &mount_data);
    MA_DB_LOG_INFO(("InitializeGlobals, mount path = [%s] : max_mem_size: [%d] memory size = [%s] status = [%d]",g_ma_db_storage_info.path_name, g_ma_db_storage_info.max_mem_size,g_ma_db_storage_info.mem_size, status));

    ret_status = (OK == status)?MAG_STATUS_OK:MAG_STATUS_ERR;

    MA_DB_FN_EXIT(ret_status);
    return(ret_status);
}

#endif /* MA_DB_ENABLE_TMPFS_MOUNT */

#if !defined (MRDVR_ZAPPER_CLIENT)

MA_DB_STATUS Ma_Db_Create_Db_Dir()
{
    uint8_t temp_buffer[MA_DB_MAX_DIR_PATH_LENGTH] = {0};
    OFS_DIRECTORY_PARAMS dir_params;
    OFS_DIRECTORY_PARAMS rm_dir_params;
    MA_DB_STATUS ret_status = MA_DB_STATUS_OK;
    STATUS status = NOT_OK;

    MA_DB_DECLARE_FN();

    memset(&dir_params, 0 ,sizeof(dir_params));
    memset(&rm_dir_params, 0 ,sizeof(rm_dir_params));

    sprintf((char *)temp_buffer,"%s%s",MA_DB_FS_IDENTIFIER,
            MA_DB_DIR_NAME);

    MA_DB_LOG_INFO(("Creating Directory %s\n",temp_buffer));

    dir_params.create_dir.pdir_create_path = temp_buffer;
    rm_dir_params.remove_dir.pdir_delete_path   = temp_buffer;

    status = APIOfsDirectoryAction(REMOVE_DIRECTORY,rm_dir_params);

    status = APIOfsDirectoryAction(CREATE_DIRECTORY,dir_params);

    if(!((OK == status) || (ERR_OFS_SAM_ALREADY_EXIST == status)))
    {
        MA_DB_LOG_ERROR(("Failed to create directory status = %u",status));
        ret_status = MA_DB_STATUS_FAILED;
    }

    MA_DB_FN_EXIT(ret_status);

    return ret_status;
}
#endif /* MRDVR_ZAPPER_CLIENT */

#endif

