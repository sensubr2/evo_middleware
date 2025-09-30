/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-SDK
*  Task/Module Name   : IRIS-MPL
*  File Name          : iris-mpl-infra-ext.c
*  Originated         :
*  Description        : This file contains the interface layer between MPL EXT FS
*                       and FFS 
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <utime.h>
#include <dirent.h>

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV Includes */
#include "x37_ctlg.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"

#undef S_IRUSR 
#undef S_IWUSR 
#undef S_IXUSR 
#undef S_IRWXU 

#include "api_ffs.h"

/* Storage Includes */
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#else
#include "type.h"
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

#include "iris-mpl-ext-fs-impl.h"
#include "iris-mpl-ext-fs.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-thread.h"
#include "systemtime.h"
#include "string.h" /*for strlen*/
#include "safe_lib.h"
#include "fusionsafec.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_EXT_FS_IMPL_logging_id

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_EXT_FS_IMPL_logging_id;

#define IRIS_FLASH_MAX_USAGE_SIZE 536870912U /* 512 MB*/
#define IRIS_FFS_DEFAULT_MAX_FILE_SIZE (10 * 1024 * 1024)
#define IRIS_FFS_DEFAULT_MAX_AD_FILE_COUNT 50

/* AD cout 50, version file 1, db file 1, db journal 1 remaining reserved */
#define IRIS_FLASH_MAX_FILE_COUNT 100
#define IRIS_FLASH_MAX_FILE_NAME_LENTGH 255
#ifdef COMPONENT_TEST_ENABLED
#define IRIS_FLASH_MOUNT_PATH realpath("./", NULL)
#else
#define IRIS_FLASH_MOUNT_PATH "/mnt/flash/"
#endif /* COMPONENT_TEST_ENABLED */

#define IRIS_TOTAL_FFS_DB_FILES_IN_FFS 2
#define IRIS_FFS_DB_FILE_NAME "iris"
#define IRIS_FFS_DB_JL_FILE_NAME "iris-journal"

#define IRIS_FFS_WRITE_BUFFER_SIZE (128 * 1024)      // 128KB
#define IRIS_FFS_MAX_FILE_SIZE f_iris_asset_max_size
#define IRIS_FFS_INVALID_FILE_HANDLE -1

#define IRIS_FLASH_FILE_HANDLE(_X_) (((IRIS_MPL_FFS_OPERATION_HANDLE*)(_X_))->file_handle)
#define IRIS_FLASH_FILE_SIZE(_X_) (((IRIS_MPL_FFS_OPERATION_HANDLE*)(_X_))->file_size)

static uint64_t f_iris_flash_used_size = 0U;
static uint32_t f_iris_asset_max_size = 0U;
static uint32_t f_iris_asset_max_Ad_File_count = 0U;

typedef struct _IRIS_MPL_FFS_OPERATION_HANDLE
{
    ULONG  file_handle;
    ULONG  file_size;
    IRIS_MPL_EXT_FS_DATE    st_x_mtime;
}IRIS_MPL_FFS_OPERATION_HANDLE;

static IRIS_MPL_FFS_OPERATION_HANDLE f_iris_ffs_handle_list[IRIS_FLASH_MAX_FILE_COUNT] = {{0}};

static char * iris_ffs_debugStatusStr(FFS_ERROR ffs_status);
static void iris_ffs_convert_timespec_date_and_time(struct timespec ts, IRIS_MPL_EXT_FS_DATE *date_time);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_getDBFilesSize (uint64_t* db_files_size);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_set_FileDetails(int index,ULONG file_handle,ULONG file_size);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_set_FileHandle(int index,ULONG file_handle );
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_reset_FileDetails(int index);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_get_FileIndex( const char* file_path, int* pindex);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_StorageAllocationFileCreation(void);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_UpdateStorageUsedSize (void);
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_CloseIfAlreadyOpen(int index);
static void iris_flash_fs_UpdateFileTimeProperty(IRIS_MPL_EXT_FS_FileHandle   file_handle);
static void iris_flash_fs_set_defalut_FileDetails(void);
static IRIS_IMPL_STATUS iris_flash_Post_Storage_Suspend(void);
static uint64_t iris_flash_Ad_Asset_Max_Quota_Size(void);
void iris_flash_Remove_All_Ad_Files_and_Backup_Version_File(void);
static void iris_flash_fs_UpdateMaxFileSizeAndMaxFileCount(void);
static int iris_flash_fs_fallocate(int fd, int mode, off_t offset, off_t len);

#ifdef COMPONENT_TEST_ENABLED
extern int posix_fallocate(int fd, off_t offset, off_t len);
#endif /* COMPONENT_TEST_ENABLED */
/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_MkDir
 *****************************************************************************/
 /*!
 *  \brief      creates a directory.
 *
 *  \param[in]  dir_name        - directory name
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_MkDir(_in_ const char *dir_name)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;
    IRIS_MPL_EXT_FS_FileStatus file_stat = {0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_MkDir");

    if (dir_name != NULL)
    {
        fs_status = IRIS_MPL_EXT_FS_Stat(dir_name,&file_stat);
        if(!(file_stat.st_mode & IRIS_MPL_EXT_FS_S_IFDIR))
        {
            status =  STORAGE_API_CreateDirectory((UBYTE *)dir_name);
            if (status == FFS_ERR_OK)
            {
                IRIS_LOG_MIL((" Directory created successfully[%s]",dir_name));
                fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
            }
            else
            {
                IRIS_LOG_ERROR((" Creating directory [%s] failed[%s]",dir_name,iris_ffs_debugStatusStr(status)));
                fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            }
         }
         else
         {
                IRIS_LOG_MIL((" Directory already present [%s]",dir_name));
                fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
         }
    }
    else
    {
            IRIS_LOG_ERROR((" Creating directory Failed IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_RmDir
 *****************************************************************************/
 /*!
 *  \brief      deletes a directory and all files within the directory.
 *
 *  \param[in]  dir_name        - directory name
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_RmDir(_in_ const char *dir_name)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_RmDir");

    if (dir_name != NULL)
    {
        status =  STORAGE_API_DeleteDirectory((UBYTE *)dir_name);
        if (status == FFS_ERR_OK)
        {
            IRIS_LOG_MIL((" Directory delete successfully[%s]",dir_name));
        }
        else
        {
            IRIS_LOG_ERROR((" Delete directory [%s] failed[%s]",dir_name,iris_ffs_debugStatusStr(status)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
            IRIS_LOG_ERROR((" Delete directory Failed IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Stat
 *****************************************************************************/
 /*!
 *  \brief      gets the current file fs_status.
 *
 *  \param[in]  file_name       - file name
 *  \param[out] file_stat       - file fs_status
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Stat(_in_ const char *inp_file_name,
                            _out_ IRIS_MPL_EXT_FS_FileStatus *p_file_stat)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    struct stat statbuf;
    char file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Stat");

    if ( inp_file_name && p_file_stat)
    {
        snprintf(file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_FLASH_MOUNT_PATH,inp_file_name);

        if (stat(file_name, &statbuf) != -1)
        {
            if (S_ISREG(statbuf.st_mode))
            {
                IRIS_LOG_MIL(("%s is a regular file, Size[%u]", file_name,statbuf.st_size));
                p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
                p_file_stat->st_size = (uint64_t)statbuf.st_size;
            }
            else if (S_ISDIR(statbuf.st_mode))
            {
                IRIS_LOG_MIL(("%s is a directory", file_name));
                p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFDIR | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
            }
            // Handle other file types, if needed
            else
            {
                IRIS_LOG_WARN(("%s is neither a regular file nor a directory", file_name));
            }
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST;
            IRIS_LOG_MIL(("%s is a file/directory not present", file_name));
        }
    }
    else
    {
            IRIS_LOG_ERROR((" Delete directory Failed IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Rename
 *****************************************************************************/
 /*!
 *  \brief      renames a file.
 *
 *  \param[in]  file_name       - file name
 *  \param[in]  new_file_name   - new file name
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Rename(_in_ const char *inp_file_name,
                            _in_ const char *inp_new_file_name)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH]={0};
    char new_file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Rename");

    if ( inp_file_name && inp_new_file_name)
    {
        snprintf(file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_FLASH_MOUNT_PATH,inp_file_name);
        snprintf(new_file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_FLASH_MOUNT_PATH,inp_new_file_name);

        if (0 == rename(file_name,new_file_name))
        {
             IRIS_LOG_MIL((" renamed successfully[%s]",new_file_name));
        }
        else
        {
            IRIS_LOG_ERROR((" Renameing [%s] failed reason[%u]",file_name));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
            IRIS_LOG_ERROR((" Rename directory Failed IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Delete
 *****************************************************************************/
 /*!
 *  \brief      deletes a file.
 *
 *  \param[in]  file_name       - file name
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Delete(_in_ const char *file_name)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    int file_index= 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Delete");

    if (file_name != NULL)
    {
        fs_status =iris_flash_fs_get_FileIndex (file_name,&file_index);
        if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
        {
            fs_status=iris_flash_fs_reset_FileDetails(file_index);
        }
        else
        {
            IRIS_LOG_ERROR((" Deleting File IRIS_MPL_EXT_FS_Stat Failed"));
        }
    }
    else
    {
            IRIS_LOG_ERROR((" Deleting File Failed IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_DeleteAll
 *****************************************************************************/
 /*!
 *  \brief      deletes a file.
 *
 *  \param[in]  file_name       - file name
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_DeleteAll(void)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DeleteAll");

    fs_status=IRIS_MPL_EXT_FS_RmDir(IRIS_FLASH_BASE_PATH_WITH_SLASH);
    if (fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
    {
        IRIS_LOG_MIL(("iris directory deleted successfully"));
        /* create iris directory to store further all iris contents and update used size*/
        fs_status = IRIS_MPL_EXT_FS_MkDir(IRIS_FLASH_BASE_PATH_WITH_IRIS_BASE);
        if( fs_status == IRIS_MPL_EXT_FS_STATUS_OK )
        {
            if (IRIS_MPL_EXT_FS_STATUS_OK != iris_flash_fs_CheckAndCreateAllocationFiles())
            {
               IRIS_LOG_ERROR((" iris_flash_fs_CheckAndCreateAllocationFiles failed"));
            }
        }
        else
        {
            IRIS_LOG_ERROR(("iris IRIS_MPL_EXT_FS_MkDir failed"));
        }
    }
    else
    {
        IRIS_LOG_ERROR((" Remove iris directory failed"));
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Open
 *****************************************************************************/
 /*!
 *  \brief      opens a file for read or write operation
 *
 *  \param[in]  file_name       - path of the file to be opened
 *  \param[in]  flags           - file open flags
 *  \param[in]  size_in_bytes   - Max file size for the file which will be allocated in the filesystem
 *                                use IRIS_MPL_EXT_FS_FILE_SIZE_IGNORE if file is not opened in create mode
 *  \param[out] file_handle     - file handle
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Open(_in_ const char *file_path,
                            _in_ uint32_t flags,
                            _in_ uint64_t size,
                            _out_ IRIS_MPL_EXT_FS_FileHandle * p_file_handle)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;
    ULONG file_id=IRIS_FFS_INVALID_FILE_HANDLE;
    ULONG file_size = (ULONG)size;
    BOOLEAN create = FALSE;
    OPEN_MODE file_open_mode = O_NONE;
    int file_index= 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Open");

    if(file_path != NULL && p_file_handle != NULL)
    {
        if( size <= IRIS_FFS_MAX_FILE_SIZE)
        {
            if(flags & IRIS_MPL_EXT_FS_FILE_MODE_CREATE)
            {
                create = TRUE;
            }

            if(flags & IRIS_MPL_EXT_FS_FILE_MODE_RDWR)
            {
                file_open_mode = O_RDWR;
            }
            else if(flags & IRIS_MPL_EXT_FS_FILE_MODE_WR_ONLY)
            {
                file_open_mode = O_WRONLY;
            }
            else if(flags & IRIS_MPL_EXT_FS_FILE_MODE_RD_ONLY)
            {
                file_open_mode = O_RDONLY;
            }

            fs_status = iris_flash_fs_get_FileIndex (file_path,&file_index);
            if ( fs_status == IRIS_MPL_EXT_FS_STATUS_OK )
            {
                (void)iris_flash_fs_CloseIfAlreadyOpen(file_index);

                 status =  STORAGE_API_GetFile ((UBYTE *)file_path, file_open_mode,file_size, create, &file_id);
                 if ((status == FFS_ERR_OK) && (file_id != IRIS_FFS_INVALID_FILE_HANDLE))
                 {
                     if( file_size )
                     {
                         fs_status=iris_flash_fs_set_FileDetails(file_index,file_id,file_size);
                         iris_flash_fs_UpdateFileTimeProperty(&f_iris_ffs_handle_list[file_index]);
                     }
                     else
                     {
                         fs_status=iris_flash_fs_set_FileHandle(file_index,file_id);
                     }

                     if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
                     {
                         *p_file_handle = (IRIS_MPL_EXT_FS_FileHandle)&f_iris_ffs_handle_list[file_index];
                         IRIS_LOG_MIL(("File opened [%s] successfull file handle[%u] size[%lu] fileid[%d]",file_path,*p_file_handle,file_size,file_id));
                     }
                     else
                     {
                        STORAGE_API_CloseFile(file_id);
                        IRIS_LOG_ERROR(("open file [%s] FFS handle preperation failed[%s]",file_path));
                     }
                 }
                 else
                 {
                     IRIS_LOG_ERROR(("Open  file [%s] failed[%s]",file_path,iris_ffs_debugStatusStr(status)));
                     fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                 }
            }
            else
            {
               IRIS_LOG_ERROR(("[%s] Get File Index by filename failed",file_path));
            }
        }
        else
        {
            IRIS_LOG_ERROR((" Open  file [%s] requested file size [%u] > [%u] max size ",file_path,size,IRIS_FFS_MAX_FILE_SIZE));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
        IRIS_LOG_ERROR((" open file [%s] failed invalid param",file_path));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }

    return fs_status;
}


/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Close
 *****************************************************************************/
 /*!
 *  \brief      closes a file
 *
 *  \param[in]  file_handle     - file handle
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Close(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;
    IRIS_MPL_FFS_OPERATION_HANDLE* ffs_handle = NULL;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Close");

    if (file_handle != NULL)
    {
        ffs_handle = (IRIS_MPL_FFS_OPERATION_HANDLE*)file_handle;
        if(ffs_handle && (ffs_handle->file_handle != IRIS_FFS_INVALID_FILE_HANDLE))
        {
            IRIS_LOG_INFO(("Close file_handle Fid[%d]",ffs_handle->file_handle));

            status = STORAGE_API_CloseFile(ffs_handle->file_handle);
            if (status == FFS_ERR_OK)
            {
                IRIS_LOG_MIL(("File closed successfully[%u][%d]",ffs_handle,ffs_handle->file_handle));
                ffs_handle->file_handle=IRIS_FFS_INVALID_FILE_HANDLE;
            }
            else
            {
                IRIS_LOG_ERROR(("FFS file handle[%u] Close failed [%s]",ffs_handle->file_handle,iris_ffs_debugStatusStr(status)));
                fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            }
            file_handle = NULL;
        }
        else
        {
            IRIS_LOG_ERROR(("FFS file handle null "));
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        IRIS_LOG_ERROR((" Close file null handle "));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_WriteEx
 *****************************************************************************/
 /*!
 *  \brief      seek to an offset and write to an open file synchronously
 *
 *  \param[in]  file_handle     - file handle
 *  \param[in]  offset          - offset for seek
 *  \param[in]  seek_mode       - seek mode
 *  \param[in]  write_buffer    - pointer to the buffer containing data.
 *  \param[in]  buffer_length   - bytes to write
 *  \param[out] bytes_written   - amount of bytes sucessfully written to file
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_WriteEx(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                             _in_ int64_t offset_64bit,
                             _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                             _in_ const uint8_t *p_write_buffer,
                             _in_ uint32_t buffer_length,
                             _out_ uint32_t *p_bytes_written)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;
    uintptr_t fileinx = IRIS_FFS_INVALID_FILE_HANDLE;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_WriteEx");

    if ( file_handle != NULL && p_bytes_written != NULL )
    {
        fileinx = (uintptr_t)IRIS_FLASH_FILE_HANDLE(file_handle);
        if( (fileinx != IRIS_FFS_INVALID_FILE_HANDLE) && ((offset_64bit + buffer_length ) <= IRIS_FFS_MAX_FILE_SIZE))
        {
             status =  STORAGE_API_WriteFile(fileinx,(ULONG)offset_64bit, (UBYTE*)p_write_buffer, (ULONG)buffer_length);
             if (status != FFS_ERR_OK && status != FFS_ERR_END_OF_FILE)
             {
                 fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                 IRIS_LOG_ERROR((" Error in writing ln[%u][%s]",buffer_length,iris_ffs_debugStatusStr(status)));
             }
             *p_bytes_written = (uint32_t)buffer_length;
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("File handle Invalid[%d] or Write vlaue [%u] > [%u] max size ",fileinx,(offset_64bit + buffer_length), IRIS_FFS_MAX_FILE_SIZE));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Write failed with invalid param"));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }


    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_ReadEx
 *****************************************************************************/
 /*!
 *  \brief      seek to an offset and read to an open file synchronously
 *
 *  \param[in]  file_handle     - file handle
 *  \param[in]  offset          - offset for seek
 *  \param[in]  seek_mode       - seek mode
 *  \param[out] p_read_buffer    - pointer to the buffer containing data.
 *  \param[in]  buffer_length   - bytes to write
 *  \param[out] p_bytes_read      - amount of bytes sucessfully read from file
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_ReadEx(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                            _in_ int64_t offset_64bit,
                            _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                            _in_ uint8_t *p_read_buffer,
                            _in_ uint32_t buffer_length,
                            _out_ uint32_t *p_bytes_read)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_ReadEx");

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;
    ULONG  length = (ULONG)buffer_length;
    ULONG  adjusted_length = length;
    ULONG  file_size = 0;
    ULONG  offset = 0;
    uintptr_t fileinx = IRIS_FFS_INVALID_FILE_HANDLE;

    if ( file_handle != NULL )
    {
        if ( p_bytes_read )
        {
            if( (offset_64bit == 0LL) && (seek_mode == IRIS_MPL_EXT_FS_SEEK_MODE_CUR))
            {
                 fs_status = IRIS_MPL_EXT_FS_Seek(file_handle,(int64_t)0, IRIS_MPL_EXT_FS_SEEK_MODE_CUR, &offset_64bit);
                 if (fs_status != IRIS_MPL_EXT_FS_STATUS_OK)
                 {
                     IRIS_LOG_ERROR(("ReadEX Fseek Failed [%u]",fs_status));
                 }
            }

            if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
            {
                offset = (ULONG)offset_64bit;
                file_size = IRIS_FLASH_FILE_SIZE(file_handle);

                if((offset + length) > file_size)
                {
                    /* adjust the size, since we should not read beyond written size */
                    adjusted_length = (file_size - offset);
                    IRIS_LOG_INFO(("offset[%u]length[%u]file_size[%u](offset + length)[%u]",offset,length,file_size,(offset + length)));
                }
                else
                {
                    adjusted_length = length;
                }

                fileinx = (uintptr_t)IRIS_FLASH_FILE_HANDLE(file_handle);
                if(fileinx != IRIS_FFS_INVALID_FILE_HANDLE)
                {
                    status =  STORAGE_API_ReadFile(fileinx,offset, (UBYTE*)p_read_buffer,&adjusted_length);
                    if((status != FFS_ERR_OK ) && (status != FFS_ERR_END_OF_FILE ))
                    {
                        IRIS_LOG_ERROR((" Error in reading ln[%u][%s]",adjusted_length,iris_ffs_debugStatusStr(status)));
                    }
                    *p_bytes_read = (uint32_t)adjusted_length;
                    IRIS_LOG_INFO(("offset [%llu] Bytes read done [%u]",offset,*p_bytes_read));
                }
                else
                {
                    fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                    IRIS_LOG_ERROR(("Bytes read buffer failed [%u]",fs_status));
                }
            }
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("Bytes read buffer invalid [%u]",fs_status));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("Read file handle invalid"));
    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Seek
 *****************************************************************************/
 /*!
 *  \brief      changes the file pointer to the requested offset.
 *              The client can seek beyond the EOF, but not beyond the max allocated file size.
 *
 *  \param[in]  file_handle     - file handle
 *  \param[in]  offset          - offset for seek
 *  \param[in]  seek_mode       - seek mode
 *  \param[out] new_offset      - The actual applied offset
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Seek(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                            _in_ int64_t offset_64bit,
                            _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                            _out_ int64_t *p_new_offset)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    uintptr_t fileinx = IRIS_FFS_INVALID_FILE_HANDLE;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Seek");

    if ( file_handle != NULL )
    {
        fileinx = (uintptr_t)IRIS_FLASH_FILE_HANDLE(file_handle);
        if ( p_new_offset && (fileinx != IRIS_FFS_INVALID_FILE_HANDLE) )
        {
            *p_new_offset = (int64_t)lseek(fileinx,offset_64bit,(int)seek_mode);
            if(*p_new_offset == -1 )
            {
               fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
               IRIS_LOG_ERROR(("Error[%s]offset[%llu]newoffset[%llu]hndl[%d]",strerror(errno),offset_64bit,*p_new_offset,fileinx));
            }
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("seek invalid arg ",fs_status));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("seek invalid handle arg"));
    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_DiskTotalSize
 *****************************************************************************/
 /*!
 *  \brief      Disk Total Size
 *
 *  \param[out]  pSize     - size
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_DiskTotalSize(_out_ uint64_t *pSize)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskTotalSize");

    if(pSize)
    {
        *pSize = IRIS_FLASH_MAX_USAGE_SIZE;
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received pSize NULL "));
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_DiskUsedSize
 *****************************************************************************/
 /*!
 *  \brief      Disk Used Size
 *
 *  \param[out]  pSize     - size
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_DiskUsedSize(_out_ uint64_t *pSize)
{

    uint64_t  db_files_size = 0;

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskUsedSize");

    if(pSize)
    {
        fs_status=iris_flash_fs_getDBFilesSize(&db_files_size);
        if(fs_status==IRIS_MPL_EXT_FS_STATUS_OK)
        {
            *pSize = f_iris_flash_used_size+db_files_size;
        }
        else
        {
            IRIS_LOG_ERROR(("iris_flash_fs_getDBFilesSize failed"));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received pSize NULL "));
    }

    return fs_status;
}


/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_DiskFreeSize
 *****************************************************************************/
 /*!
 *  \brief      Remaining Disk Free Size
 *
 *  \param[out]  pSize     - size
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_DiskFreeSize(_out_ uint64_t *pSize)
{
    uint64_t free_size = 0;
    uint64_t UsedSize = 0;

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskFreeSize");

    if(pSize)
    {
        fs_status=IRIS_MPL_EXT_FS_DiskUsedSize(&UsedSize);
        if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
        {
            free_size = (IRIS_FLASH_MAX_USAGE_SIZE>UsedSize)?(IRIS_FLASH_MAX_USAGE_SIZE - UsedSize):0;
            *pSize = free_size;
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received pSize NULL "));
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_MaxAllocatableFileSize
 *****************************************************************************/
 /*!
 *  \brief      Max Allocatable Disk Size
 *
 *  \param[out]  pSize     - size
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_MaxAllocatableFileSize(_out_ uint64_t *pSize)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_MaxAllocatableFileSize");

    fs_status = IRIS_MPL_EXT_FS_DiskFreeSize(pSize);

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_SetSize
 *****************************************************************************/
 /*!
 *  \brief      Changes the written size of the file.
 *
 *  \param[out]  pSize     - size
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_SetSize (_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                                                _in_ uint64_t new_size)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_MPL_FFS_OPERATION_HANDLE* file_oper_hdl = NULL;
    uint64_t AssetQuotaSize = iris_flash_Ad_Asset_Max_Quota_Size();

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_SetSize");

    if( new_size > f_iris_asset_max_size )
    {
        if(new_size < AssetQuotaSize)
        {
            f_iris_asset_max_size = new_size;
            f_iris_asset_max_Ad_File_count = (AssetQuotaSize/f_iris_asset_max_size);

            IRIS_LOG_MIL(("New Max ad count[%d] Max file size[%u] Ad Quota size[%u]",f_iris_asset_max_Ad_File_count,f_iris_asset_max_size,AssetQuotaSize));

           if ( IRIS_IMPL_STATUS_OK != iris_flash_Post_Storage_Suspend())
            {
                fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                IRIS_LOG_ERROR((" IRIS_MPL_EXT_FS_SetSize failed"));
            }
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR((" Single file max size more the total size"));
        }
    }
    else if ( file_handle != NULL && new_size != 0)
    {
        file_oper_hdl = (IRIS_MPL_FFS_OPERATION_HANDLE*)file_handle;
        if ( file_oper_hdl != NULL && new_size != 0)
        {
            file_oper_hdl->file_size= new_size;
            IRIS_LOG_INFO(("file_handle[%u]file_size[%u]",file_oper_hdl->file_handle,file_oper_hdl->file_size));
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Set size ffs file handle failed"));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("Set size file handle invalid arg"));
    }

    return fs_status;

}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_GetNoOfFiles
 *****************************************************************************/
 /*!
 *  \brief       get the number of files stored in filesystem
 *
 *  \param[_out_]  p_NoOfFiles       -  file count value
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_GetNoOfFiles (_out_ uint32_t* p_NoOfFiles)
{
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    uint32_t inx = 0;
    uint32_t file_count = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetNoOfFiles");

    if ( p_NoOfFiles != NULL )
    {
        for(inx =1;inx<IRIS_FLASH_MAX_FILE_COUNT;inx++)
        {
            if(f_iris_ffs_handle_list[inx].file_size != 0)
            {
                file_count++;
            }
        }
        *p_NoOfFiles = file_count;
        IRIS_LOG_MIL((" Number Of Files available in flash file system storage[%u]",*p_NoOfFiles));
    }
    else
    {
        mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received p_NoOfFiles NULL "));
    }

    return mpl_fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_GetFileDetails
 *****************************************************************************/
 /*!
 *  \brief      Retriving available asset details from file system.
 *
 *  \param[_in_]  NoOfFiles     -  allocated memoey size of asset count
 *  \param[out] file_stat       -  files details
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_GetFileDetails (_in_ uint32_t NoOfFiles,
                                                       _out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail)

{
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    int loop =0;
    uint32_t file_count = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetFileDetails");

    if( p_files_detail &&\
       ( NoOfFiles > 0) &&\
       (NoOfFiles <= IRIS_FLASH_MAX_FILE_COUNT))
    {
        for(loop =1;loop<IRIS_FLASH_MAX_FILE_COUNT;loop++)
        {
            if(f_iris_ffs_handle_list[loop].file_size != 0)
            {
                if (file_count<NoOfFiles)
                {
                    snprintf(p_files_detail[file_count].FileName,IRIS_MPL_EXT_FS_MAX_FILE_NAME_LEN,"%08d",loop);
                    p_files_detail[file_count].file_stat.st_size = f_iris_ffs_handle_list[loop].file_size;
                    p_files_detail[file_count].file_stat.st_x_mtime = f_iris_ffs_handle_list[loop].st_x_mtime;
                    file_count++;
                    if(file_count>=NoOfFiles)
                    {
                        break;
                    }
                }
            }
        }
    }
    else
    {
        mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received p_NoOfFiles NULL "));
    }

    return mpl_fs_status;
}

static void iris_ffs_convert_timespec_date_and_time(struct timespec ts, IRIS_MPL_EXT_FS_DATE *date_time)
{
    time_t current_time = time(NULL);
    struct tm *tm_info;
    uint16_t year =0,month =0,day =0,hour = 0,minute =0,second=0;

    if(ts.tv_sec)
    {
        current_time = ts.tv_sec;
        IRIS_LOG_INFO((" ts.tv_sec %u  current_time %u",ts.tv_sec,current_time));
    }

    if ( date_time &&(current_time != -1))
    {
        date_time->time = 0;
        date_time->date = 0;

        tm_info = gmtime(&current_time);
        if(tm_info )
        {
            // Pack date
            year = (uint16_t)((tm_info->tm_year + 1900) - 1980);
            month =(uint16_t) (tm_info->tm_mon + 1);
            day = (uint16_t)tm_info->tm_mday;
            date_time->date = (uint16_t)((year << 9) | (month << 5) | day);

            // Pack time
             hour = (uint16_t)tm_info->tm_hour;
             minute =(uint16_t)tm_info->tm_min;
             second = (uint16_t)(tm_info->tm_sec / 2);  // Divide seconds by 2
             date_time->time = (uint16_t)((hour << 11) | (minute << 5) | second);
        }
    }
}

static char * iris_ffs_debugStatusStr(FFS_ERROR status)
{
    char * ffs_status = "FFS_ERR_DEFAULT";

    switch(status)
    {
        case FFS_ERR_OK:
        ffs_status= "FFS_ERR_OK";
        break;

        case FFS_ERR_END_OF_FILE:
        ffs_status= "FFS_ERR_END_OF_FILE";
        break;

        case FFS_ERR_FILE:
        ffs_status= "FFS_ERR_FILE";
        break;

        case FFS_ERR_OUT_OF_SPACE:
        ffs_status= "FFS_ERR_OUT_OF_SPACE";
        break;

        case FFS_ERR_FILE_NOT_FOUND:
        ffs_status= "FFS_ERR_FILE_NOT_FOUND";
        break;

        case FFS_ERR_FLASH_FAILED:
        ffs_status= "FFS_ERR_FLASH_FAILED";
        break;

        case FFS_ERR_PARAMETER:
        ffs_status= "FFS_ERR_PARAMETER";
        break;

        case FFS_ERR_FILE_EXISTS:
        ffs_status= "FFS_ERR_FILE_EXISTS";
        break;

        case FFS_ERR_NOT_REQUIRED:
        ffs_status= "FFS_ERR_NOT_REQUIRED";
        break;

        case FFS_ERR_TIMEOUT:
        ffs_status= "FFS_ERR_TIMEOUT";
        break;

        case FFS_ERR_OK_CONSOLIDATED:
        ffs_status= "FFS_ERR_OK_CONSOLIDATED";
        break;

        case FFS_ERR_OPEN_MODE:
        ffs_status= "FFS_ERR_OPEN_MODE";
        break;

        case FFS_ERR_NOT_SUPPORTED:
        ffs_status= "FFS_ERR_NOT_SUPPORTED";
        break;

        case FFS_ERR_MAX_OPEN_FILES_REACHED:
        ffs_status= "FFS_ERR_MAX_OPEN_FILES_REACHED";
        break;

        case FFS_ERR_FILE_ALLREADY_OPENED:
        ffs_status= "FFS_ERR_FILE_ALLREADY_OPENED";
        break;

        case FFS_ERR_DIR_ALREADY_EXISTS:
        ffs_status= "FFS_ERR_DIR_ALREADY_EXISTS";
        break;

        case FFS_ERR_ACCESS_DENIED:
        ffs_status= "FFS_ERR_ACCESS_DENIED";
        break;

        case FFS_ERR_DIR_PATH_NOT_FOUND:
        ffs_status= "FFS_ERR_DIR_PATH_NOT_FOUND";
        break;

        case FFS_ERR_NOT_A_DIR:
        ffs_status= "FFS_ERR_NOT_A_DIR";
        break;

        case FFS_ERR_DIR_IS_NOT_EMPTY:
        ffs_status= "FFS_ERR_DIR_IS_NOT_EMPTY";
        break;

        case FFS_ERR_DIR_BUSY:
        ffs_status= "FFS_ERR_DIR_BUSY";
        break;

    }
    return ffs_status;
}

/******************************************************************************
 *  Function Name : iris_flash_fs_UpdateStorageUsedSize
 *****************************************************************************/
 /*!
 *  \brief       Update flash storage all files size in used
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_UpdateStorageUsedSize (void)
{
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH] = {0};
    struct stat statbuf;
    struct timespec ts = {0};
    int loop =0;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_UpdateStoragaeUsedSize");
    /* Reset previous used size to zero*/
    f_iris_flash_used_size = 0;

    for (loop = 0;loop<f_iris_asset_max_Ad_File_count;loop++)
    {
        snprintf(file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s%08d",IRIS_FLASH_MOUNT_PATH,IRIS_FLASH_BASE_PATH_WITH_SLASH,loop+1);
        if (stat(file_name, &statbuf) != -1)
        {
            if (S_ISREG(statbuf.st_mode))
            {
                IRIS_LOG_INFO(("%s is a regular file, Size[%u]", file_name,statbuf.st_size));
                if (loop == 0 && statbuf.st_size < f_iris_asset_max_size )
                {
                    IRIS_LOG_MIL(("Asset Max file changed [%u]",f_iris_asset_max_size));
                    iris_flash_Remove_All_Ad_Files_and_Backup_Version_File();
                    mpl_fs_status=IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST;

                    break;
                }
                else
                {
                    f_iris_flash_used_size += (uint64_t)statbuf.st_size;
                    ts = statbuf.st_mtim;
                    iris_ffs_convert_timespec_date_and_time(ts,&f_iris_ffs_handle_list[loop+1].st_x_mtime);
                }
            }
            else
            {
                IRIS_LOG_WARN(("Ad files is not correct type [%s]",file_name));
                mpl_fs_status=IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST;
                break;
            }
        }
        else
        {
           IRIS_LOG_ERROR(("Ad files Missing[%s]",file_name));
           mpl_fs_status=IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST;
           break;
        }
    }
    IRIS_LOG_MIL(("Ad files Total Size[%llu]",f_iris_flash_used_size));

    return mpl_fs_status;
}

/******************************************************************************
 *  Function Name : iris_flash_fs_getDBFilesSize
 *****************************************************************************/
 /*!
 *  \brief       get the db files size count opened from sqlite source.
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_getDBFilesSize (uint64_t* db_files_size)
{

    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_MPL_EXT_FS_FileStatus file_stat = {0};
    char *sql_db_files[]= {IRIS_FFS_DB_FILE_NAME,IRIS_FFS_DB_JL_FILE_NAME};
    int loop_inx = 0;
    char file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("iris_flash_fs_getDBFilesSize");

    if(db_files_size)
    {
        *db_files_size = 0;

        for(loop_inx = 0;loop_inx<IRIS_TOTAL_FFS_DB_FILES_IN_FFS;loop_inx++)
        {
            snprintf(file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_FLASH_BASE_PATH_WITH_SLASH,sql_db_files[loop_inx]);
            fs_status = IRIS_MPL_EXT_FS_Stat(file_name,&file_stat);
            if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
            {
                 IRIS_LOG_MIL((" Fname [%s] Size[%u]",file_name,file_stat.st_size));
                 *db_files_size += file_stat.st_size;
            }
            else if(fs_status == IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST)
            {
                fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
            }
            else
            {
                IRIS_LOG_ERROR(("DB files IRIS_MPL_EXT_FS_Stat Failed"));
            }
        }
        IRIS_LOG_INFO(("Db files Total Size[%llu]",*db_files_size));
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid arg received db_files_size NULL "));
    }
    return fs_status;

}

/******************************************************************************
 *  Function Name : iris_flash_fs_set_FileDetails
 *****************************************************************************/
 /*!
 *  \brief      Set the file details on global array fileindex
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_set_FileDetails(int index,ULONG file_handle,ULONG file_size)
{
    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_set_FileDetails");

    if(index > IRIS_FLASH_MAX_FILE_COUNT && index < 0)
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid index value received "));
    }
    else
    {
        f_iris_ffs_handle_list[index].file_handle= file_handle;
        f_iris_ffs_handle_list[index].file_size= file_size;

        IRIS_LOG_INFO(("fileinx[%d] file_handle[%u]file_size[%u]",index,
                              f_iris_ffs_handle_list[index].file_handle,
                              f_iris_ffs_handle_list[index].file_size));
    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : iris_flash_fs_set_FileHandle
 *****************************************************************************/
 /*!
 *  \brief      Set the file handle on global array fileindex
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_set_FileHandle(int index,ULONG file_handle )
{
    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_set_FileHandle");

    if(index > IRIS_FLASH_MAX_FILE_COUNT && index < 0)
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid index value received "));
    }
    else
    {
        f_iris_ffs_handle_list[index].file_handle= file_handle;
        IRIS_LOG_INFO(("fileinx[%d] file_handle[%u]",index,
                              f_iris_ffs_handle_list[index].file_handle));

    }
    return fs_status;
}

/******************************************************************************
 *  Function Name : iris_flash_fs_reset_FileDetails
 *****************************************************************************/
 /*!
 *  \brief      Reset the file details on global array fileindex
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_reset_FileDetails(int index)
{
    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_reset_FileDetails");

    if(index > IRIS_FLASH_MAX_FILE_COUNT && index < 0)
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid index value received "));
    }
    else
    {
        if(f_iris_ffs_handle_list[index].file_handle != IRIS_FFS_INVALID_FILE_HANDLE)
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FILE_IN_USE;
            IRIS_LOG_ERROR(("File_handle [%u] in use file delete failed",f_iris_ffs_handle_list[index].file_handle));
        }
        else
        {
            f_iris_ffs_handle_list[index].file_handle= IRIS_FFS_INVALID_FILE_HANDLE;
            f_iris_ffs_handle_list[index].file_size= 0;
            f_iris_ffs_handle_list[index].st_x_mtime.time = 0;
            f_iris_ffs_handle_list[index].st_x_mtime.date = 0;
            IRIS_LOG_INFO(("File_handle Removed"));
        }
    }
    return fs_status;
}


/******************************************************************************
 *  Function Name : iris_flash_fs_set_defalut_FileDetails
 *****************************************************************************/
 /*!
 *  \brief      Init default file details on global array fileindex
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

static void iris_flash_fs_set_defalut_FileDetails(void)
{
    int loop_inx = 0;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_reset_FileDetails");

    for(loop_inx = 0;loop_inx<IRIS_FLASH_MAX_FILE_COUNT;loop_inx++)
    {
        f_iris_ffs_handle_list[loop_inx].file_handle= IRIS_FFS_INVALID_FILE_HANDLE;
        f_iris_ffs_handle_list[loop_inx].file_size= 0;
        f_iris_ffs_handle_list[loop_inx].st_x_mtime.time = 0;
        f_iris_ffs_handle_list[loop_inx].st_x_mtime.date = 0;
    }

}

/******************************************************************************
 *  Function Name : iris_flash_fs_get_FileIndex
 *****************************************************************************/
 /*!
 *  \brief      Retriving fileindex by file name
 *
 *  \param[_in_] file_path  - file path
 *  \param[out] pindex     - index
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_get_FileIndex(const char* file_path, int* pindex)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char *filename_start = NULL;
    char *temp_verfilename = NULL;
    long file_index = 0;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_get_FileIndex");

    IRIS_CHECK_STATUS_E_SET_AB((file_path != NULL), fs_status, IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM,"!! Invalid path Param");
    IRIS_CHECK_STATUS_E_SET_AB((pindex != NULL), fs_status, IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM,"!! output buffer Invalid Param");

    // Confirm "iris/" base folder is present in the file path
    filename_start = strstr(file_path, IRIS_FLASH_BASE_PATH_WITH_SLASH);
    IRIS_CHECK_STATUS_E_SET_AB((filename_start != NULL), fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,\
                                                  "Invalid file path, base path [%s] missing: [%s]", IRIS_FLASH_BASE_PATH_WITH_SLASH, file_path);

    // Move past the base path
    filename_start += strlen(IRIS_FLASH_BASE_PATH_WITH_SLASH);
    IRIS_LOG_INFO(("File name starts [%s]", filename_start));

    // Check for "ver_" prefix
    temp_verfilename = strstr(filename_start, "ver_");
    if (temp_verfilename)
    {
        *pindex = 0;
        IRIS_LOG_MIL(("Versioned file detected, index set to 0"));
    }
    else
    {
        char *endptr = NULL;
        file_index = strtol(filename_start, &endptr, 10);

        // Validate the extracted index
        if (endptr == filename_start || *endptr != '\0' || file_index < 0 || file_index >= IRIS_FLASH_MAX_FILE_COUNT)
        {
            IRIS_LOG_ERROR(("Invalid file index extracted: [%s]", filename_start));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            *pindex = 0; // Reset index to 0 on failure
        }
        else
        {
            *pindex = (int)file_index;
            IRIS_LOG_INFO(("Valid file index extracted: [%d]", *pindex));
        }
    }

    EXIT_POINT:
    return fs_status;
}

/******************************************************************************
 *  Function Name : iris_flash_fs_CheckAndCreateAllocationFiles
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS iris_flash_fs_CheckAndCreateAllocationFiles (void)
{
    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;


    iris_flash_fs_set_defalut_FileDetails();
    iris_flash_fs_UpdateMaxFileSizeAndMaxFileCount();

    fs_status = iris_flash_fs_UpdateStorageUsedSize();
    if(  fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
    {
        IRIS_LOG_MIL(("Falsh Storage Allocation files detail ok"));
    }
    else
    {
        fs_status = iris_flash_fs_StorageAllocationFileCreation();
        if(fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
        {
            fs_status = iris_flash_fs_UpdateStorageUsedSize();
            if( fs_status != IRIS_MPL_EXT_FS_STATUS_OK)
            {
                IRIS_LOG_ERROR(("iris_flash_fs_UpdateStorageUsedSize Failed on retry Also"));
            }
        }
        else
        {
            IRIS_LOG_ERROR(("iris_flash_fs_StorageAllocationFileCreation Failed"));
        }
    }

    return fs_status;
}

/*****************************************************************************
 *  Function Name : iris_flash_fs_StorageAllocationFileCreation
 ****************************************************************************/
 /*!
 *  \brief      Creating storage files to keep the flash memory allocated iris
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_StorageAllocationFileCreation(void)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FILE *file = NULL;
    char file_name_fill_path[IRIS_FLASH_MAX_FILE_NAME_LENTGH] = {0};
    int file_inx = 0;
    int fd = IRIS_FFS_INVALID_FILE_HANDLE;
    struct stat statbuf;

    for (file_inx = 0; file_inx < f_iris_asset_max_Ad_File_count; file_inx++)
    {
        snprintf(file_name_fill_path, IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s%08d",\
                                                  IRIS_FLASH_MOUNT_PATH,
                                                  IRIS_FLASH_BASE_PATH_WITH_SLASH,
                                                  (file_inx + 1));

        if (stat(file_name_fill_path, &statbuf) != IRIS_FFS_INVALID_FILE_HANDLE)
        {
            if (S_ISREG(statbuf.st_mode))
            {
                if (statbuf.st_size == IRIS_FFS_MAX_FILE_SIZE )
                {
                    IRIS_LOG_INFO(("File already presented: %s", file_name_fill_path));
                    continue;
                }
            }
        }

        file = fopen(file_name_fill_path, "w+");
        if (file)
        {
            fd = fileno(file);
            if(fd != IRIS_FFS_INVALID_FILE_HANDLE)
            {
                // Allocate asset max size to the file
                if (iris_flash_fs_fallocate(fd, 0, 0, f_iris_asset_max_size) == IRIS_FFS_INVALID_FILE_HANDLE)
                {
                   fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
                   IRIS_LOG_ERROR(("File allocation failed:[%s] [%s]",strerror(errno),file_name_fill_path));
                   fclose(file);
                   break;
                }
                fclose(file);
            }
            else
            {
                fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
                IRIS_LOG_ERROR(("Get File descriptor failed: [%s][%s]",strerror(errno),file_name_fill_path));
                break;
            }
        }
        else
        {
            fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("File open failed: [%s][%s]",strerror(errno),file_name_fill_path));
            break;
        }
        IRIS_LOG_INFO(("Created: %s", file_name_fill_path));
    }

    return fs_status;
}

static IRIS_MPL_EXT_FS_STATUS iris_flash_fs_CloseIfAlreadyOpen(int index)
{
    IRIS_MPL_EXT_FS_STATUS  fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    FFS_ERROR status = FFS_ERR_OK;

    IRIS_LOG_FN_ENTRY("iris_flash_fs_set_FileHandle");

    if(index > IRIS_FLASH_MAX_FILE_COUNT && index < 0)
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Invalid index value received "));
    }
    else
    {
        if(f_iris_ffs_handle_list[index].file_handle != IRIS_FFS_INVALID_FILE_HANDLE)
        {
            status=STORAGE_API_CloseFile(f_iris_ffs_handle_list[index].file_handle);
            if (status == FFS_ERR_OK)
            {
                IRIS_LOG_INFO((" File closed successfully"));
            }
            f_iris_ffs_handle_list[index].file_handle = IRIS_FFS_INVALID_FILE_HANDLE;
        }
    }
    return fs_status;
}


static void iris_flash_fs_UpdateFileTimeProperty(IRIS_MPL_EXT_FS_FileHandle   file_handle)
{

    struct timespec times[2];
    uintptr_t fileinx = IRIS_FFS_INVALID_FILE_HANDLE;
    IRIS_MPL_FFS_OPERATION_HANDLE* ffs_handle = (IRIS_MPL_FFS_OPERATION_HANDLE*)file_handle;

    times[0].tv_sec = time(NULL); // Access time
    times[0].tv_nsec = 0;
    times[1].tv_sec = time(NULL); // Modification time
    times[1].tv_nsec = 0;

    fileinx = (uintptr_t)IRIS_FLASH_FILE_HANDLE(file_handle);
    IRIS_LOG_INFO((" ts[0].tv_sec %u  ts[1].tv_sec %u",times[0].tv_sec,times[1].tv_sec));

    if((fileinx != IRIS_FFS_INVALID_FILE_HANDLE))
    {
        if (futimens(fileinx, times) == -1)
        {
            IRIS_LOG_ERROR(("Failed to update timestamps[%d][%s]",fileinx,strerror(errno)));
        }
        else
        {
            if(ffs_handle)
            {
                iris_ffs_convert_timespec_date_and_time(times[0],&ffs_handle->st_x_mtime);
            }
            IRIS_LOG_INFO(("Timestamps updated successfully"));
        }
    }
}

static IRIS_IMPL_STATUS iris_flash_Post_Storage_Suspend(void)
{
    IRIS_IMPL_STATUS impl_status = IRIS_IMPL_STATUS_OK;

    impl_status = IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_DISK_SUSPEND, NULL,0);
    if ( impl_status != IRIS_IMPL_STATUS_OK)
    {
        IRIS_LOG_ERROR(("Disk Suspend PostEvent failed"));
    }
    return impl_status;
}

static uint64_t iris_flash_Ad_Asset_Max_Quota_Size(void)
{
    uint64_t AssetQuotaSize = 0;
    AssetQuotaSize = (IRIS_FFS_DEFAULT_MAX_FILE_SIZE * IRIS_FFS_DEFAULT_MAX_AD_FILE_COUNT);
    return AssetQuotaSize;
}

void iris_flash_Remove_All_Ad_Files_and_Backup_Version_File(void)
{
    const char *prefix = "ver_";
    struct dirent *entry;
    DIR *dir = NULL;
    char iris_path[IRIS_FLASH_MAX_FILE_NAME_LENTGH] = {0};
    char version_file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH] = {0};
    FILE *file = NULL;

    snprintf(iris_path,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_FLASH_MOUNT_PATH
                                                               ,IRIS_FLASH_BASE_PATH_WITH_IRIS_BASE);
   IRIS_LOG_INFO(("iris dir path[%s]",iris_path));
   dir = opendir(iris_path);
    if (dir)
    {
        while ((entry = readdir(dir)) != NULL)
        {
            // Check if the filename starts with the prefix
            if(strncmp(entry->d_name, prefix, strlen(prefix)) == 0)
            {
                snprintf(version_file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s%s",IRIS_FLASH_MOUNT_PATH
                                                                                 ,IRIS_FLASH_BASE_PATH_WITH_SLASH
                                                                                 ,entry->d_name);
                IRIS_LOG_MIL(("Version file name[%s]",version_file_name));
                break;
            }
        }
        closedir(dir);
    }
    else
    {
        IRIS_LOG_ERROR(("Iris Dir path invalid [%s]",iris_path));
    }

    /* Clean up previous max asset size files */
    (void)IRIS_MPL_EXT_FS_RmDir(IRIS_FLASH_BASE_PATH_WITH_SLASH);
    /* Create iris base folder */
    (void)IRIS_MPL_EXT_FS_MkDir(IRIS_FLASH_BASE_PATH_WITH_IRIS_BASE);

    file = fopen(version_file_name, "wb");
    if(file)
    {
        IRIS_LOG_MIL(("Version file open success",version_file_name));
        fclose(file);
        file = NULL;
    }
    else
    {
        IRIS_LOG_ERROR(("Version file open failed",version_file_name));
    }
}

static void iris_flash_fs_UpdateMaxFileSizeAndMaxFileCount(void)
{
    char file_name[IRIS_FLASH_MAX_FILE_NAME_LENTGH] = {0};
    struct stat statbuf;
    uint64_t AssetQuotaSize = iris_flash_Ad_Asset_Max_Quota_Size();

    /* Only bootup case this size and count update need to be set */
    if( f_iris_asset_max_size == 0)
    {
        snprintf(file_name,IRIS_FLASH_MAX_FILE_NAME_LENTGH,"%s%s%08d",IRIS_FLASH_MOUNT_PATH,IRIS_FLASH_BASE_PATH_WITH_SLASH,1);
        if (stat(file_name, &statbuf) != -1)
        {
            if (S_ISREG(statbuf.st_mode) && (statbuf.st_size != 0))
            {
                IRIS_LOG_MIL(("%s is a regular file, Size[%u]", file_name,statbuf.st_size));
                f_iris_asset_max_size = statbuf.st_size;
                f_iris_asset_max_Ad_File_count = (AssetQuotaSize/f_iris_asset_max_size);
            }
            else
            {
                f_iris_asset_max_size = IRIS_FFS_DEFAULT_MAX_FILE_SIZE;
                f_iris_asset_max_Ad_File_count = IRIS_FFS_DEFAULT_MAX_AD_FILE_COUNT;
            }
        }
        else
        {
            f_iris_asset_max_size = IRIS_FFS_DEFAULT_MAX_FILE_SIZE;
            f_iris_asset_max_Ad_File_count = IRIS_FFS_DEFAULT_MAX_AD_FILE_COUNT;
        }
        IRIS_LOG_MIL(("Max asset size[%u] Max Ad Count[%u]",f_iris_asset_max_size,f_iris_asset_max_Ad_File_count));
    }
}

static int iris_flash_fs_fallocate(int fd, int mode, off_t offset, off_t len)
{
    int ret_satus = IRIS_FFS_INVALID_FILE_HANDLE;

#ifdef COMPONENT_TEST_ENABLED
    ret_satus = posix_fallocate(fd, offset, len);
#else
    /* Works on: ext4, xfs, btrfs */
    ret_satus = fallocate(fd, mode, offset, len);
#endif /* COMPONENT_TEST_ENABLED */

    return ret_satus;
}
