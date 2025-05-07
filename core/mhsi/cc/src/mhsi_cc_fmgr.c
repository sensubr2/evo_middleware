/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : FMGR (File Manager)
*  File Name           : mhsi_cc_fmgr.c
*  Author              : Sairam Guddenti
*  Originated          : 26/04/2010
*
*  Description         : This file provides interface for all memory related
*                      : operations.
*                      : It provides interface for decompressing the files,
*                      : deleting the files and renaming the files.
*                      : And also gives information the memory availability.
*
******************************************************************************/
/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#ifdef MHSI_FS_POSIX_USED
#include<dirent.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<unistd.h>
#include<string.h>
#include<errno.h>
#endif

#include "zlib_util.h"
#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
#include "xz_util.h"
#endif
#include <assert.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"
#include "dbengine_api.h"

/* API Includes */
#include "apimhsi.h"

/* Intermodule includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_memman.h"

#ifdef MHSI_FS_BFS_USED
#include "bfs.h"
#endif

#include "mhsi_log.h"

/* Intramodule includes */
#include "mhsi_cc_fmgr_if.h"

#define MHSI_CC_FM_ROUNDOFFILESIZE_TO_SECTORSIZE(file_size, sector_size) \
                ((((file_size) + (sector_size) - 1)/(sector_size)) * (sector_size))

#ifdef MHSI_FS_POSIX_USED
#define MHSI_CC_FM_DIRECTORY_PERMISSIONS (0x0FFFU)
#define MHSI_CC_FM_CHMOD_PERMISSIONS     ((mode_t)((uint32_t)S_IRWXU | (uint32_t)S_IRWXG))
#endif

#define MHSI_CC_FMGR_CHUNK_SIZE (4096U)

#ifdef MHSI_FS_POSIX_USED
#define ZLIB_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_NONE, 0))
#define ZLIB_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_WARNING, 0))
#define ZLIB_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_SEVERE, 0))

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#define MHSI_DCMP_MAX_BUFFER 64
#endif

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_GetUsedMemory
 ******************************************************************************/
 /*!
 *  \brief          This function returns the total memory size used by the MHSI
 *                  database files
 *
 *  \param[in]      path – path where the db  where the files are stored.
 *  \param[out]     usedMemory - total memory used for storing the files.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre          : File system should be initialized.
 *
 *  \post         : Total memory used to store the db files will be returned to the CC.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_GetUsedMemory(const char* path,uint32_t* usedMemory)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t        fileSize  = 0U;
    DIR*            dirp;
    struct dirent*  entry;
    struct stat     st;
    int             ret = 0;
    char            temp[MHSI_MAX_FILE_NAME_LENGTH] = "";
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
    uint32_t decompressed_memory_size=0;
    char DCMP_buffer[MHSI_DCMP_MAX_BUFFER] = {0};
#endif
    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_GetUsedMemory");
    MHSI_LOG_FN_ENTRY();
    dirp = opendir(path);
    if (NULL == dirp)
    {
        MHSI_LOG_ERROR(("Failed opening directory"));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        while((entry = readdir(dirp)) != NULL)
        {
            MHSI_LOG_INFO3(("getting the file size of file: %s",entry->d_name));
            if(0 == strcmp(entry->d_name,"."))
            {
                MHSI_LOG_INFO3(("Skipping file: ."));
            }
            else if(0 == strcmp(entry->d_name,".."))
            {
                MHSI_LOG_INFO3(("Skipping file: .."));
            }
            else
            {
                memset(temp,0,(size_t)MHSI_MAX_FILE_NAME_LENGTH);
                strncpy(temp,path,(sizeof(temp) - 1U));
                strncat(temp,entry->d_name,sizeof(temp));
                ret = stat(temp, &st);
                if(ret)
                {
                    MHSI_LOG_ERROR(("Error in getting the file stat : %s",temp));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
                   if( st.st_mode & S_IFDIR )
                {
                        sprintf(DCMP_buffer,"%s%s/",path,entry->d_name);
                        MHSI_CC_FM_GetUsedMemory((char *)DCMP_buffer,&decompressed_memory_size);
                        fileSize  = fileSize + decompressed_memory_size;
                }
            else
            {
                        fileSize  = fileSize + (uint32_t)st.st_size;
            }
#else
                fileSize  = fileSize + (uint32_t)st.st_size;
#endif
                }
            }

        }
        (void)closedir(dirp);
    }
    *usedMemory = fileSize;
    MHSI_LOG_FN_EXIT(status);
    return(status);
}
#endif

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_GetFileSystemStatistics
 ******************************************************************************/
 /*!
 *  \brief          This function returns the total memory size allocated, used
 *                  memory and free memory available at that instant based on
 *                  the memory storage area.
 *
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[out]     total_memory_size - total memory allocated for storing the
 *                      files.
 *  \param[out]     used_memory - memory used for storing the files.
 *  \param[out]     free_memory - total free memory available in the allocated.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre          : File system should be initialized.
 *
 *  \post         : file system statistics will be returned to the CC.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_GetFileSystemStatistics(
                        uint32_t                     file_storage_indx,
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        uint32_t*                    total_memory_size,
                        uint32_t*                    used_memory,
                        uint32_t*                    free_memory)
{
#ifdef MHSI_FS_POSIX_USED
    MHSI_CONFIG_STORAGE_INFO storage_info;
#endif
#ifdef MHSI_FS_BFS_USED
    MHSI_CFG_INFO            information;
    uint32_t                 sector_size;
    uint32_t                 fmgr_overhead;
#endif
    MHSI_INT_STATUS          status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_GetFileSystemStatistics");
    MHSI_LOG_FN_ENTRY();

    switch(storage_file_system)
    {
#ifdef MHSI_FS_POSIX_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            (void)MHSI_CFG_RetrieveScheduleStorageInfo(file_storage_indx, &storage_info);
            *total_memory_size = storage_info.size;
            status = MHSI_CC_FM_GetUsedMemory((char *)&(storage_info.path[0]), used_memory);
            if(MHSI_INT_STATUS_OK == status)
            {
                *free_memory = (*total_memory_size - *used_memory);
            }
        }
        break;
#endif
#ifdef MHSI_FS_BFS_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_STORAGE_PARTITION_TYPE, &information);
            (void)BFS_API_GetMemoryStatistics((BFS_PARTITION_TYPE)information.storage_partition_type,
                                              free_memory,
                                              used_memory,
                                              total_memory_size,
                                              &sector_size,
                                              &fmgr_overhead);

            MHSI_LOG_INFO3(("information.storage_partition_type %d",
                               information.storage_partition_type));

            *total_memory_size = *used_memory + *free_memory - fmgr_overhead;
            status = MHSI_INT_STATUS_OK;
        }
        break;
#endif

        case MHSI_API_STORAGE_FILE_SYSTEM_XTVFS:
        case MHSI_API_STORAGE_FILE_SYSTEM_SAM:
        default:
        {
            status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_FM_RoundOfTheFileSizesInFileList
 ******************************************************************************/
 /*!
 *  \brief          This function rounds of all the file sizes to multiples of
 *                      sector size
 *                  This funtion is dummy for Fusion.
 *                  Currently handling only for RAM FS for Evolution.
 *                  AI: Should be handled for SAM properly in Future
 *
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[in/out]  file_list_info - file list with all information
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *  \pre          : File system should be initialized.
 *
 *  \post         : file sizes will be rounded of to the sector size.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_RoundOfTheFileSizesInFileList(
                                   uint32_t          file_storage_type,
                                   MHSI_API_STORAGE_FILE_SYSTEM   storage_file_system,
                                   MHSI_LIST_INFO*                file_list_info)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
#ifdef MHSI_FS_BFS_USED
    MHSI_CC_FL_FILE_INFO*       temp_file_node = (MHSI_CC_FL_FILE_INFO*)(void *)(file_list_info->mhsi_file_list.head);
    MHSI_CFG_INFO               cfg_info;
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info;
    uint32_t                    total_memory_size = 0U;
    uint32_t                    used_memory = 0U;
    uint32_t                    free_memory = 0U;
    uint32_t                    sector_size;
    uint32_t                    fmgr_overhead;
    bool                        assert_flag = false;
#endif
    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_RoundOfTheFileSizesInFileList");
    MHSI_LOG_FN_ENTRY();

    file_list_info = file_list_info;

    switch(storage_file_system)
    {
#ifdef MHSI_FS_POSIX_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            /* Nothing to Round Off in case of POSIX */
        }
        break;
#endif
#ifdef MHSI_FS_BFS_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_STORAGE_PARTITION_TYPE, &cfg_info);

            MHSI_LOG_INFO3((" cfg_info.bfs_partition_type %d",
                                    cfg_info.storage_partition_type));

            (void)BFS_API_GetMemoryStatistics((BFS_PARTITION_TYPE)cfg_info.storage_partition_type,
                                              &free_memory,
                                              &used_memory,
                                              &total_memory_size,
                                              &sector_size,
                                              &fmgr_overhead);

            MHSI_CFG_RetrieveScheduleStorageInfo(file_storage_type, &storage_cfg_info);

            if(storage_cfg_info.size > total_memory_size)
            {
                /* This is an invalid Config */
                MHSI_LOG_FATAL(("Cfg Mem fro RAM %u FileSystem Mem %u",
                                 storage_cfg_info.size,
                                 total_memory_size));

                MHSI_LOG_FATAL(("***************************************************"));
                MHSI_LOG_FATAL(("Assert: CFG Memory is Greater than the File System memory allocated"));
                MHSI_LOG_FATAL(("***************************************************"));
                assert_flag = assert_flag;/* This is just to solve misra warning */
            }

            /* All the file sizes to be in sector size boundaries */
            while(temp_file_node)
            {
                MHSI_LOG_INFO3((" File %s Comp_size %u Decomp_size %u Sec_size %u",
                                temp_file_node->filename,
                                temp_file_node->compressed_size,
                                temp_file_node->decompressed_size,
                                sector_size));
                temp_file_node->compressed_size =
                    MHSI_CC_FM_ROUNDOFFILESIZE_TO_SECTORSIZE(temp_file_node->compressed_size,
                                                             sector_size);
                temp_file_node->decompressed_size =
                    MHSI_CC_FM_ROUNDOFFILESIZE_TO_SECTORSIZE(temp_file_node->decompressed_size,
                                                             sector_size);
                MHSI_LOG_INFO3(("Comp_size %u Decomp_size %u Sec_size %u",
                                temp_file_node->compressed_size,
                                temp_file_node->decompressed_size,
                                sector_size));
                temp_file_node = temp_file_node->next;
            }
        }
        break;
#endif

        case MHSI_API_STORAGE_FILE_SYSTEM_XTVFS:
        case MHSI_API_STORAGE_FILE_SYSTEM_SAM:
        default:
        {
            status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
        }
        break;
    }
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_FM_DecompressFile
 ******************************************************************************/
 /*!
 *  \brief          This function decompresses the file given in source to
 *                  destination
 *
 *  \param[in]      decomp_type - tells which decompression technique to use
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[in]      source_file_name - Source file name
 *  \param[in]      destination_file_name - fine name to be used for the
 *                  decompressed file.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre            1. File system should be initialized.
 *                  2. file should be present in BFS already with the source
 *                      file name
 *
 *  \post           decompresses the file returns the status.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_DecompressFile(
                        MHSI_INT_DECOMPRESSION_MANAGER_TYPE decomp_type,
                        MHSI_API_STORAGE_FILE_SYSTEM        storage_file_system,
                        const char*                         source_file_name,
                        const char*                         destination_file_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SOURCE_FILE_NOT_FOUND;
    SYSTEM_STATUS         decomp_status;
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    DBENGINE_API_DbContext* db_hdl = NULL;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info;
    char dcmp_file_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
#else
    char *dcmp_file_name = destination_file_name;
#endif
#ifdef MHSI_FS_POSIX_USED
    struct stat   src_st = {0};
    struct stat   des_st = {0};
    int           ret = 0;
#endif

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_DecompressFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("decomp_type 0x%X storage 0x%X filename %s dest_filename %s",
                   decomp_type,
                   storage_file_system,
                   source_file_name,
                   destination_file_name));

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    /*While file being decompressed, dCTAP may attach the file and cause node/dCTAP crash,
    so decompress with temporary file name (dcmp_filename) and rename to destination file name once decompression completed */
    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
    strcat((char *)storage_cfg_info.path, (const char *)storage_cfg_info.dcmp_path);    /*Find decompression path*/
    snprintf(dcmp_file_name, (size_t)MHSI_MAX_FILE_NAME_LENGTH, "%s%s%s", (char *)&(storage_cfg_info.path[0]), TEMP_DECOMPRESSION_PREFIX,
            (destination_file_name + strlen((char *)storage_cfg_info.path)));
    MHSI_LOG_INFO1(("dcmp_file_name %s destination_file_name %s", dcmp_file_name, destination_file_name));
#endif

    switch(storage_file_system)
    {
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            MHSI_LOG_INFO2(("Open the source file %s",source_file_name));
            switch(decomp_type)
            {
                case MHSI_INT_DECOMPRESSION_MANAGER_TYPE_ZLIB:
                {
                    decomp_status = ZLIB_API_UncompressFile(
                                            (uint8_t *)source_file_name,
                                            (uint8_t *)dcmp_file_name);

                    if (decomp_status != ZLIB_STATUS_OK)
                    {
                        MHSI_CC_FM_DeleteFile(storage_file_system, dcmp_file_name);
                        MHSI_LOG_ERROR(("Decompression Failed status 0x%X",
                                                              decomp_status));
                        status = MHSI_INT_STATUS_DECOMPRESSION_FAILED;
                    }
                    else
                    {
                        MHSI_LOG_INFO2(("Decompression Successful"));
                        status = MHSI_INT_STATUS_OK;
                    }
                }
                break;
#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
                case MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ:
                {
                    decomp_status = XZ_API_UncompressFile(
                                            (uint8_t *)source_file_name,
                                            (uint8_t *)dcmp_file_name);

                    if(decomp_status != XZ_STATUS_OK)
                    {
                        MHSI_CC_FM_DeleteFile(storage_file_system, dcmp_file_name);
                        MHSI_LOG_ERROR(("Decompression Failed status 0x%X",
                                                              decomp_status));
                        status = MHSI_INT_STATUS_DECOMPRESSION_FAILED;
                    }
                    else
                    {
                        MHSI_LOG_INFO2(("Decompression Successful"));
                        status = MHSI_INT_STATUS_OK;
                    }
                }
                break;
#endif
                default:
                    break;
               }

        }
        break;

        default:
        {
            status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
        }
        break;
    }

    if (status == MHSI_INT_STATUS_OK)
    {
#ifdef MHSI_FS_POSIX_USED
        if ((0 != stat(source_file_name, &src_st)) || (0 != stat(dcmp_file_name, &des_st)) ||
                  (MHSI_INT_STATUS_OK != MHSI_CC_ValidateFileData(source_file_name, dcmp_file_name,src_st.st_size,des_st.st_size)))
        {
            MHSI_CC_FM_DeleteFile(storage_file_system, dcmp_file_name);
            MHSI_LOG_ERROR(("Error in file data validation: %d", status));
            status = MHSI_INT_STATUS_NOT_OK;
        }
#endif
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        if (status == MHSI_INT_STATUS_OK)
        {
           if (MHSI_INT_STATUS_OK != MHSI_CC_FM_RenameFile(storage_file_system,dcmp_file_name, destination_file_name))
           {
              MHSI_CC_FM_DeleteFile(storage_file_system, dcmp_file_name);
              MHSI_LOG_ERROR(("Renaming decompressed file to destination file failed"));
              status = MHSI_INT_STATUS_NOT_OK;
           }
           else
           {
               if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open(destination_file_name, &db_hdl)))
               {
                   MHSI_LOG_ERROR(("MHSI_CC_FM_DecompressFile: DBENGINE_API_Open() failed with 0x%X",db_status));
               }
               else
               {
                   DBENGINE_API_Close(db_hdl);
               }
               status = MHSI_INT_STATUS_OK;
            }
        }
#endif
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_FM_CopyFileToBuffer
 ******************************************************************************/
 /*!
 *  \brief          This function copies a file from a given storage type to RAM
 *
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[in]      source_file_name - Source file name
 *  \param[in]      file_size - size of the file
 *                  pointer - pointer to RAM containing the copied file.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre            1. File system should be initialized.
 *                  2. file should be present in BFS already with the source
 *                      file name
 *
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_CopyFileToBuffer(MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                                    const char* source_file_name,
                                    uint32_t file_size,
                                    uint8_t* pointer)
{

    int          read_bytes=0;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef MHSI_FS_BFS_USED
    BFS_FILE*    source_file_ptr=NULL;
    int          bfs_status;
#endif
#ifdef MHSI_FS_POSIX_USED
    int source_file_desc;

#endif


    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_CopyFileToBuffer");
    MHSI_LOG_FN_ENTRY();

    read_bytes = read_bytes; /*PC lint*/

    if ((pointer == NULL) || (0U == file_size) )
    {
        MHSI_LOG_ERROR(("Invalid input params"));

    }
    else
    {
        switch(storage_file_system)
        {
#ifdef MHSI_FS_POSIX_USED
            case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
            {
                MHSI_LOG_INFO2(("Open the source file %s",source_file_name));
                source_file_desc = open(source_file_name,O_RDONLY);

                if(source_file_desc != -1)
                {
                        if ( pointer == NULL )
                        {
                            MHSI_LOG_ERROR(("Memory Not available"));
                        }
                        else
                        {
                            read_bytes = read(source_file_desc, pointer, (size_t)file_size);

                            if(read_bytes < 0)
                            {
                                MHSI_LOG_ERROR(("Error in Reading File %s",
                                                              source_file_name));
                            }
                            else
                            {
                                status = MHSI_INT_STATUS_OK;
                            }
                        }

                    if(close(source_file_desc) != 0)
                    {
                        MHSI_LOG_ERROR(("Closing Source file %s failed",
                                                      source_file_name));
                    }
                }
                else
                {
#ifdef MHSI_FS_POSIX_USED
                    MHSI_LOG_ERROR(("Error in opening source %s, return_status = %d, errno: %d",
                                        source_file_name,source_file_desc, errno));
#else
                    MHSI_LOG_ERROR(("Error in opening source %s, return_status = %d",
                                        source_file_name,source_file_desc));
#endif
                }
            }
            break;

#endif

#ifdef MHSI_FS_BFS_USED
            case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
            {
                /*Open file*/
                source_file_ptr = BFS_API_Open(
                                    (const char *)source_file_name,
                                    READONLY);
                if(source_file_ptr != NULL)
                {
                    /*Read from file*/
                    read_bytes = BFS_API_Read((UBYTE *)pointer, (int)file_size, source_file_ptr);

                    if(read_bytes <= 0)
                    {
                        MHSI_LOG_ERROR(("Error in Reading File %s",
                                                      source_file_name));
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_OK;
                    }

                    /*Close file*/
                    bfs_status = BFS_API_Close(source_file_ptr);

                    if(bfs_status != (int)MHSI_FMGR_OK)
                    {
                        MHSI_LOG_ERROR(("MHSI_CC_FM_CopyFileToBuffer : Closing file failed status=%d",bfs_status));
                    }
                }
                else
                {
                    MHSI_LOG_ERROR(("MHSI_CC_FM_CopyFileToBuffer:  file could not be opened %s",source_file_name));
                }
            }
            break;
#endif

            default:
            {
                status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
            }
            break;
        }
    }

    return (status);

}


/*******************************************************************************
 *  Function Name : MHSI_CC_FM_DeleteFile
 ******************************************************************************/
 /*!
 *  \brief          This function decompresses the file given in source to
 *                  destination
 *
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[in]      source_file_name - Source file name
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre            1. File system should be initialized.
 *                  2. file should be present in BFS already with the source
 *                      file name
 *
 *  \post           file will be deleted from BFS
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_DeleteFile(
                        MHSI_API_STORAGE_FILE_SYSTEM  storage_file_system,
                        const char*                   source_file_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    int             bfs_status;

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_DeleteFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("source_file_name = %s, storage_file_system = %d", source_file_name,storage_file_system));

    switch(storage_file_system)
    {
#ifdef MHSI_FS_POSIX_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            bfs_status = unlink(source_file_name);
            if(bfs_status == MHSI_FMGR_OK)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                /* Check if the failure is because of other then "file not present" */
                if (errno != ENOENT)
                {
                    MHSI_LOG_ERROR(("unlink Failed status 0x%X, errno: 0x%x", bfs_status, errno));
                }
                else
                {
                    MHSI_LOG_INFO1(("Unlink Failed because the file is already deleted"));
                    status = MHSI_INT_STATUS_OK;
                }
            }
        }
        break;
#endif
#ifdef MHSI_FS_BFS_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            bfs_status = BFS_API_Delete((char*)source_file_name);
            if(bfs_status == (int)MHSI_FMGR_OK)
            {
                MHSI_LOG_INFO3(("file deleted %s\n", source_file_name));
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_ERROR(("BFS_API_Delete Failed %s status 0x%X",
                            source_file_name,
                            bfs_status));
#ifdef TEST_CODE
                BFS_PrintAllBFSFilesInfo();
#endif
            }
        }
        break;
#endif


        case MHSI_API_STORAGE_FILE_SYSTEM_XTVFS:
        case MHSI_API_STORAGE_FILE_SYSTEM_SAM:
        default:
        {
            status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_FM_RenameFile
 ******************************************************************************/
 /*!
 *  \brief          This function renames the source file name to the new file
 *                  name.
 *
 *  \param[in]      file_storage_type - file storage type tells the storage area
 *                      where the files are stored.
 *  \param[in]      source_file_name - Source file name to be renamed
 *  \param[in]      new_file_name - new file name
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED - the memory
 *                          area type is not supported.
 *
 *  \pre            1. File system should be initialized.
 *                  2. file should be present in BFS already with the source
 *                      file name
 *
 *  \post           source file will be renamed to the new file name
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_RenameFile(
                        MHSI_API_STORAGE_FILE_SYSTEM    storage_file_system,
                        const char*                     source_file_name,
                        const char*                     new_file_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef MHSI_FS_BFS_USED
    int             bfs_status;
#endif

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_RenameFile");
    MHSI_LOG_FN_ENTRY();

    switch(storage_file_system)
    {
#ifdef MHSI_FS_POSIX_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            if (0 != rename(source_file_name, new_file_name))
            {
                /* rename failed */
                MHSI_LOG_ERROR(("rename failed src: %s, dest: %s, %d",
                                source_file_name, new_file_name, errno));
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
            }
        }
        break;
#endif

#ifdef MHSI_FS_BFS_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            bfs_status = BFS_API_Rename(
                                    (const char *)source_file_name,
                                    (const char *) new_file_name);

            if(bfs_status == (int)MHSI_FMGR_OK)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_ERROR(("BFS_API_Rename Failed status 0x%x", bfs_status));
            }
        }
        break;
#endif

        case MHSI_API_STORAGE_FILE_SYSTEM_XTVFS:
        case MHSI_API_STORAGE_FILE_SYSTEM_SAM:
        default:
        {
            status = MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED;
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_ClearFilesFromDirectory
 ******************************************************************************/
 /*!
 *  \brief          This function clears files from the directory
 *
 *  \param[in]      file_system - file system to use
 *  \param[in]      path - The directory path
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_INVALID_PARAMETER - the directory doesn't exist
 *
 *  \pre            The directory should exist
 *
 *  \post           All the files in the directory are deleted.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_ClearFilesFromDirectory(
                            MHSI_API_STORAGE_FILE_SYSTEM file_system,
                            const char * path)
{

    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
#ifdef MHSI_FS_BFS_USED
    MHSI_CFG_INFO   cfg_info;
#endif
    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_ClearFilesFromDirectory");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("FA %u path %s", file_system, path));

    switch(file_system)
    {
#ifdef MHSI_FS_POSIX_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            DIR*            dirp;
            struct dirent*  entry;
            int             ret = 0;
            char            temp[MHSI_MAX_FILE_NAME_LENGTH] = "";

            dirp = opendir(path);
            if(NULL == dirp)
            {
                MHSI_LOG_INFO1(("opendir failed for : %s",path));
                status = MHSI_INT_STATUS_INVALID_PARAMETER;
            }
            else
            {
                while((entry = readdir(dirp)) != NULL)
                {
                    if(0 == strcmp(entry->d_name,"."))
                    {
                        MHSI_LOG_INFO3(("Skipping file: ."));
                    }
                    else if(0 == strcmp(entry->d_name,".."))
                    {
                        MHSI_LOG_INFO3(("Skipping file: .."));
                    }
                    else
                    {
                        MHSI_LOG_INFO3(("Deleting file: %s",entry->d_name));

                        memset(temp,0,(size_t)MHSI_MAX_FILE_NAME_LENGTH);
                        strncpy(temp,path,(sizeof(temp) - 1U));
                        strncat(temp,entry->d_name,sizeof(temp));
                        ret = unlink(temp);
                        if(ret)
                        {
                            MHSI_LOG_ERROR(("Error in unlink : %s",temp));
                        }
                    }
                }
                (void)closedir(dirp);
            }
        }
        break;
#endif
#ifdef MHSI_FS_BFS_USED
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_STORAGE_PARTITION_TYPE, &cfg_info);

            MHSI_LOG_INFO1(("cfg_info.bfs_partition_type %d",
                                    cfg_info.storage_partition_type));

            BFS_API_Format((BFS_PARTITION_TYPE)cfg_info.storage_partition_type);
        }
        break;
#endif
        default:
            break;
    }
    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_CreateNewDirectory
 ******************************************************************************/
 /*!
 *  \brief          This function creates a new directory
 *
 *  \param[in]      path - The directory path.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK - Otherwise
 * \note            Implemented for POSIX only for now.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_CreateNewDirectory(const char* new_dir_path)
{
#ifdef MHSI_FS_POSIX_USED
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    int fd = -1;

    MHSI_QC_DECLARE_FUNCTION("MHSI_CC_FM_CreateNewDirectory");
    MHSI_LOG_FN_ENTRY();

    if(-1 == mkdir(new_dir_path, MHSI_CC_FM_DIRECTORY_PERMISSIONS))
    {
        MHSI_LOG_ERROR(("mkdir FAILED for %s", new_dir_path));
    }
    else
    {
        fd = open(new_dir_path, O_RDONLY);
        if (-1 == fd)
        {
            MHSI_LOG_ERROR(("open FAILED for %s", new_dir_path));
        }
        else if(-1 == fchmod(fd, MHSI_CC_FM_CHMOD_PERMISSIONS))
        {
            MHSI_LOG_ERROR(("fchmod FAILED for %s", new_dir_path));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }

        if(-1 != fd)
        {
            (void)close(fd);
        }
    }
#else
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
#endif

    return(status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_CopyFile
 ******************************************************************************/
 /*!
 *  \brief          This function copies contents of one file to another.
 *
 *  \param[in]      file_system - The storage file system.
 *  \param[in]      src_file_name - The source file name
 *  \param[in]      dst_file_name - The destination file.
 *  \param[in]      file_size - The file size.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK     - File was copied.
 *                      MHSI_INT_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            The destination directory should exist
 *
 *  \post           The file is copied.
 *
 *  \note           Implemented for POSIX only for now.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM file_system,
                                    const uint8_t *src_file_name,
                                    const uint8_t *dst_file_name,
                                    uint32_t file_size)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef MHSI_FS_POSIX_USED
    int src_fd = -1;
    int dst_fd = -1;
    int bytes_read = 0;
    int total_bytes_read = 0;
    int bytes_written = 0;

    uint8_t *chunk = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_CopyFile");
    MHSI_LOG_FN_ENTRY();


    switch(file_system)
    {
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            src_fd = open((char *)src_file_name,O_RDONLY);
            if((-1) == src_fd)
            {
                MHSI_LOG_ERROR(("Failed to open file %s",src_file_name));
            }
            else
            {
                dst_fd = open((char *)dst_file_name,
                              ((uint32_t)O_WRONLY + (uint32_t)O_CREAT),
                              ((uint32_t)S_IRWXU + (uint32_t)S_IRWXG));

                if((-1) == dst_fd)
                {
                    MHSI_LOG_ERROR(("Failed to open file %s",dst_file_name));
                }
                else
                {
                    chunk = (uint8_t *)MHSI_MemMalloc(MHSI_CC_FMGR_CHUNK_SIZE);

                    if(NULL == chunk)
                    {
                        MHSI_LOG_ERROR(("Failed to Malloc %d bytes", MHSI_CC_FMGR_CHUNK_SIZE));
                    }
                    else
                    {
                        while((MHSI_CC_FILE_SIZE_NOT_AVAILABLE == file_size) || (total_bytes_read < file_size))
                        {
                            bytes_read = read(src_fd, chunk, MHSI_CC_FMGR_CHUNK_SIZE);

                            if((-1) == bytes_read)
                            {
                                MHSI_LOG_ERROR(("Failed to read %d bytes", MHSI_CC_FMGR_CHUNK_SIZE));
                                break;
                            }
                            else if(0 == bytes_read)
                            {
                                MHSI_LOG_INFO1(("End of file reached"));
                                break;
                            }
                            else if((-1) == lseek(dst_fd, 0U, SEEK_END))
                            {
                                MHSI_LOG_ERROR(("lseek to end of file failed"));
                                break;
                            }
                            else
                            {
                                bytes_written = write(dst_fd, chunk, MHSI_CC_FMGR_CHUNK_SIZE);

                                if((-1) == bytes_written)
                                {
                                    MHSI_LOG_ERROR(("Failed to write %d bytes", MHSI_CC_FMGR_CHUNK_SIZE));
                                    break;
                                }
                                else
                                {
                                    MHSI_LOG_INFO3(("Copied %d bytes", bytes_read));
                                    total_bytes_read += bytes_read;
                                    bytes_read = 0;
                                }
                            }
                        }

                        MHSI_MemFree(chunk);

                        if((MHSI_CC_FILE_SIZE_NOT_AVAILABLE != file_size) && (total_bytes_read < file_size))
                        {
                            MHSI_LOG_ERROR(("Couldn't copy the whole file"));
                        }
                        else
                        {
                            status = MHSI_INT_STATUS_OK;
                        }
                    }
                }
            }
        }
        break;

        default:
            break;
    }

    /* Closing the FDs if opened */
    if (src_fd != -1)
    {
        (void)close(src_fd);
    }
    if (dst_fd != -1)
    {
        (void)close(dst_fd);
    }

    MHSI_LOG_FN_EXIT(status);
#endif

    return(status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_FM_IsFileExists
 ******************************************************************************/
 /*!
 *  \brief          This function confirms whether a file already exists or not
 *
 *  \param[in]      file_system - The storage file system.
 *  \param[in]      src_file_name - The source file name
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK     - File exists.
 *                      MHSI_INT_STATUS_NOT_OK - File does not exist.
 *
 *  \note           Implemented for POSIX only for now.
 ******************************************************************************/

MHSI_INT_STATUS MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM file_system,
                                    const uint8_t *src_file_name )
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef MHSI_FS_POSIX_USED
    int src_fd = -1;

    MHSI_DECLARE_FUNCTION("MHSI_CC_FM_IsFileExists");
    MHSI_LOG_FN_ENTRY();

    src_fd = open((char *)src_file_name,O_RDONLY);
    if (src_fd != -1)
    {
        status = MHSI_INT_STATUS_OK;
        (void)close(src_fd);
    }

    MHSI_LOG_FN_EXIT(status);
#endif
    return(status);
}
