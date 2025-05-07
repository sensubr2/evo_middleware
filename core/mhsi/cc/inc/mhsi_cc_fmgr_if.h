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
*  Task/Module Name    : FMGR (File Manager
*  File Name           : mhsi_cc_fmgr_if.h
*  Author              : Sairam Guddenti
*  Originated          : 27/04/2010
*
*  Description         : This file provides prototype for all memory related
*                      : interfaces.
*                      : It provides prototype for interface for decompressing the files,
*                      : deleting the files and renaming the files.
*                      : And also gives information the memory availability.
*
******************************************************************************/

#ifndef __INC_MHSI_CC_FMGR_H__
#define __INC_MHSI_CC_FMGR_H__

#define MHSI_FMGR_OK (0)

#define MHSI_CC_FILE_SIZE_NOT_AVAILABLE (0)

#ifdef MHSI_FS_POSIX_USED
/* This function returns the total memory size used by the MHSI database files */
MHSI_INT_STATUS MHSI_CC_FM_GetUsedMemory(const char* path,uint32_t* usedMemory);
#endif

MHSI_INT_STATUS MHSI_CC_FM_GetFileSystemStatistics(
                        uint32_t      file_storage_type,
                        MHSI_API_STORAGE_FILE_SYSTEM   storage_file_system,
                        uint32_t*                  total_memory_size,
                        uint32_t*                  used_memory,
                        uint32_t*                  free_memory);

MHSI_INT_STATUS MHSI_CC_FM_RoundOfTheFileSizesInFileList(
                        uint32_t          file_storage_type,
                        MHSI_API_STORAGE_FILE_SYSTEM   storage_file_system,
                        MHSI_LIST_INFO*                file_list_info);

MHSI_INT_STATUS MHSI_CC_FM_DecompressFile(
                        MHSI_INT_DECOMPRESSION_MANAGER_TYPE decomp_type,
                        MHSI_API_STORAGE_FILE_SYSTEM        storage_file_system,
                        const char*                         source_file_name,
                        const char*                         destination_file_name);

MHSI_INT_STATUS MHSI_CC_FM_DeleteFile(
                        MHSI_API_STORAGE_FILE_SYSTEM  storage_file_system,
                        const char*                   source_file_name);

MHSI_INT_STATUS MHSI_CC_FM_RenameFile(
                        MHSI_API_STORAGE_FILE_SYSTEM    storage_file_system,
                        const char*                     source_file_name,
                        const char*                     new_file_name);

MHSI_INT_STATUS MHSI_CC_FM_CopyFileToBuffer(
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        const char* source_file_name,
                        uint32_t file_size,
                        uint8_t* pointer);

MHSI_INT_STATUS MHSI_CC_FM_ClearFilesFromDirectory(
                        MHSI_API_STORAGE_FILE_SYSTEM file_system,
                        const char * path);

MHSI_INT_STATUS MHSI_CC_FM_CreateNewDirectory(const char* new_dir_path);


MHSI_INT_STATUS MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM file_system,
                                    const uint8_t *src_file_name,
                                    const uint8_t *dst_file_name,
                                    uint32_t file_size);

MHSI_INT_STATUS MHSI_CC_FM_IsFileExists(MHSI_API_STORAGE_FILE_SYSTEM file_system,
                                    const uint8_t *src_file_name );

#endif /* __INC_MHSI_CC_FMGR_H__ */
