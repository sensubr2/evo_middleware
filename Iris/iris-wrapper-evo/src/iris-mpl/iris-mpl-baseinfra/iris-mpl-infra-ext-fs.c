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
*                       and SAM
******************************************************************************/

#include <sys/stat.h>
#include <inttypes.h>
#include "iris-mpl-ext-fs-impl.h"
#include "iris-mpl-ext-fs.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "systemtime.h"
#include "sam.h"
#include "string.h" /*for strlen*/
#include "stdlib.h"
#include "safe_lib.h"
#include <ctype.h>
#if !defined(__linux__)
#include "xtvdisk.h"
#else
#define CHECK_XTVFS_INIT
#define CHECK_PPART_LETTER
#define CHECK_PPART_INIT
#endif
#include "xi64h.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#define IRIS_SAM_CLIENT_ID    16
#define CLEANUP_QUTOA_PERCENTAGE 10

#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_EXT_FS_IMPL_logging_id


#ifdef IRIS_EXT2_SUPPORT
#define DIRECTORY_PATH                                 "/mnt/db/sam/10"
#define ENUMERATION_DEPTH_LIMIT                        6
#else
#define DIRECTORY_PATH                                 "\\SAM\\10\\*"
#endif

#define GET_UNSIGNED64_FROM_XI64(XI64value,US64Value)\
{\
    intptr_t tempHigh = 0;                                         \
    uintptr_t tempLow = 0;                                         \
    uint64_t *tempUS64Value = (US64Value);                         \
    XI64GetLong((XI64value), &tempHigh, &tempLow);                 \
    IRIS_LOG_INFO(("XI64GetLong High [%" PRIuPTR "]\n", (uintptr_t)tempHigh)); \
    IRIS_LOG_INFO(("XI64GetLong Low  [%" PRIuPTR "]\n", (uintptr_t)tempLow));  \
    if (tempHigh) {                                                \
        *tempUS64Value = ((uint64_t)tempHigh << 32) | (unsigned int)tempLow;\
    } else {                                                      \
        *tempUS64Value = (unsigned int)tempLow;                    \
       }\
    IRIS_LOG_INFO(("Size in uint64_t[%" PRIu64 "]\n", *tempUS64Value));     \
}

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_EXT_FS_IMPL_logging_id;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static char * SAM_ApidebugStatusStr(SAM_STATUS ret_status);
static uint64_t find_file_size(char* full_name);
static char * iris_mpl_ext_fs_trim_whitespace(char *str);
static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_HandleNoofFilesforXtvfs(_out_ uint32_t* p_NoOfFiles);
static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_GetXtvfsFileDetails (_in_ uint32_t NoOfFiles,_out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail);
#ifdef IRIS_EXT2_SUPPORT
uint32_t g_file_count=0;
IRIS_MPL_EXT_FS_FileDetails *g_files_detail_ptr = NULL;
static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_HandleNoofFilesforExt2(_out_ uint32_t* p_NoOfFiles);
static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_GetExt2FileDetails(_in_ uint32_t NoOfFiles,_out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail);
static int iris_mpl_ext_fs_enumerate_cb_file_count(SAMSTAT *pstat);
static int iris_mpl_ext_fs_enumerate_cb_file_details(SAMSTAT *pstat);
#endif

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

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
    SAM_STATUS sam_status;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_MkDir");
    sam_status = SAM_MkDir(IRIS_SAM_CLIENT_ID, (XCHAR *)dir_name);
    if (sam_status == SAM_OK)
    {
        IRIS_LOG_MIL((" Directory created successfully[%s]",dir_name));
    }
    else
    {
        IRIS_LOG_ERROR((" Creating directory [%s] failed[%s]",dir_name,SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
    SAM_STATUS sam_status;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_RmDir");

    sam_status = SAM_RmDir(IRIS_SAM_CLIENT_ID,(XCHAR *)dir_name);
    if (sam_status == SAM_OK)
    {
         IRIS_LOG_MIL((" Directory removed successfully[%s]",dir_name));
    }
    else
    {
        IRIS_LOG_ERROR((" Removing directory [%s] failed[%s]",dir_name,SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Stat(_in_ const char *file_name,
                            _out_ IRIS_MPL_EXT_FS_FileStatus *p_file_stat)
{
    SAM_STATUS sam_status;
    SAMXTVFSFileStatus fileStat;
    XBOOL isDir = false;
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Stat");

    sam_status=SAM_IsDir(IRIS_SAM_CLIENT_ID,(XCHAR *)file_name,&isDir);
    if(sam_status != SAM_OK || isDir == false)
    {
        sam_status = SAM_Stat(IRIS_SAM_CLIENT_ID,(XCHAR *)file_name,&fileStat);
        {
            if(sam_status != SAM_OK)
            {
                fs_status= IRIS_MPL_EXT_FS_STATUS_FILE_DOESNOT_EXIST;
                IRIS_LOG_MIL((" %s File not exist", file_name));
            }
            else if (sam_status == XTVFS_SUCCEED)
            {
                p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
                IRIS_LOG_MIL((" %s is a regular file", file_name));
                GET_UNSIGNED64_FROM_XI64(&fileStat.st_size,&p_file_stat->st_size);
                p_file_stat->st_x_mtime.date = fileStat.st_x_mtime.date;
                p_file_stat->st_x_mtime.time = fileStat.st_x_mtime.time;
            }
        }
    }
    else
    {
         if (isDir == XTRUE)
         {
             p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFDIR | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
             IRIS_LOG_MIL((" %s is a directory", file_name));
         }
         else
         {
             fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
             IRIS_LOG_ERROR((" %s FS stat failed [%s]", file_name,SAM_ApidebugStatusStr(sam_status)));
         }
    }
    return fs_status ;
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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Rename(_in_ const char *file_name,
                            _in_ const char *new_file_name)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    SAM_STATUS sam_status;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Rename");

    sam_status = SAM_Rename(IRIS_SAM_CLIENT_ID,(XCHAR *)file_name,(XCHAR *) new_file_name);
    if (sam_status == SAM_OK)
    {
         IRIS_LOG_MIL((" renamed successfully[%s]",new_file_name));
    }
    else
    {
        IRIS_LOG_ERROR((" Renameing [%s] failed[%s]",file_name,SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
    SAM_STATUS sam_status;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Delete");

    sam_status = SAM_Delete(IRIS_SAM_CLIENT_ID,(XCHAR *)file_name);
    if (sam_status == SAM_OK)
    {
         IRIS_LOG_MIL((" File deleted successfully[%s]",file_name));
    }
    else
    {
        IRIS_LOG_ERROR((" Delete file [%s] failed[%s]",file_name,SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
    SAM_STATUS sam_status;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DeleteAll");

    sam_status = SAM_DeleteAll(IRIS_SAM_CLIENT_ID);
    if (sam_status == SAM_OK)
    {
         IRIS_LOG_MIL((" Deleted all files for client[%u]",IRIS_SAM_CLIENT_ID));
    }
    else
    {
        IRIS_LOG_ERROR((" Deleted all files failed for client[%u] Status[%s]",IRIS_SAM_CLIENT_ID,SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
    SAM_STATUS sam_status;
    XLONG  sam_handle;
    XI64 file_size={{0,0}};
    XLONG  tmpHigh = 0;
    XLONG  tmpLow = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Open");

    if(p_file_handle!=NULL)
    {
        tmpHigh = (XLONG)(size >> 32);
        tmpLow = (XLONG) (uint32_t)(size & 0xFFFFFFFF);
        XI64SetLong(&file_size,tmpHigh,tmpLow);

        sam_status=SAM_Open(IRIS_SAM_CLIENT_ID,(XCHAR *)file_path,(XLONG)flags,&file_size,&sam_handle);
        if (sam_status == SAM_OK)
        {
            *p_file_handle = (IRIS_MPL_EXT_FS_FileHandle)sam_handle;
            IRIS_LOG_MIL((" File opened [%s] successfull file handle[%u] size[%llu]",file_path,*p_file_handle,file_size));
        }
        else
        {
            IRIS_LOG_ERROR((" Open  file [%s] failed[%s]",file_path,SAM_ApidebugStatusStr(sam_status)));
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
    SAM_STATUS sam_status;
    XLONG  sam_handle =(XLONG)file_handle;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Close");

    if (file_handle != NULL)
    {
        sam_status = SAM_Close(IRIS_SAM_CLIENT_ID,sam_handle);
        if (sam_status == SAM_OK)
        {
            IRIS_LOG_MIL((" File closed successfully"));
        file_handle = NULL;
    }
    else
    {
            IRIS_LOG_ERROR((" Close file handle[%u] failed [%s]",file_handle,SAM_ApidebugStatusStr(sam_status)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
    SAM_STATUS sam_status;
    XLONG  sam_handle =(XLONG)file_handle;
    XLONG  bytes_written = 0;
    int64_t new_offset = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_WriteEx");

    if ( file_handle != NULL )
    {
        if ( p_bytes_written )
        {
             if (offset_64bit != 0ULL )
             {
                 fs_status = IRIS_MPL_EXT_FS_Seek(file_handle, offset_64bit, seek_mode, &new_offset);
                 if (fs_status != IRIS_MPL_EXT_FS_STATUS_OK)
                 {
                     IRIS_LOG_ERROR((" WriteEX Fseek Failed [%u]",fs_status));
                 }
             }

             if (fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
             {
             sam_status = SAM_Write(IRIS_SAM_CLIENT_ID,sam_handle,( XCHAR *)p_write_buffer,buffer_length,&bytes_written);
             if (sam_status != SAM_OK || bytes_written != buffer_length)
             {
                 fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                 IRIS_LOG_ERROR((" Error in writing wr[%u] ln[%u][%s]",bytes_written,buffer_length,SAM_ApidebugStatusStr(sam_status)));
             }
             *p_bytes_written = (uint32_t)bytes_written;
             }
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR((" Bytes written buffer invalid [%u]",fs_status));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR((" Write file handle invalid [%u]",file_handle));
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

    SAM_STATUS sam_status;
    XLONG  sam_handle =(XLONG)file_handle;
    XLONG bytes_read = 0;
    int64_t new_offset = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_ReadEx");

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    if ( file_handle != NULL )
    {
        if ( p_bytes_read )
        {
             if (offset_64bit != 0ULL )
             {
                 fs_status = IRIS_MPL_EXT_FS_Seek(file_handle, offset_64bit, seek_mode, &new_offset);
                 if (fs_status != IRIS_MPL_EXT_FS_STATUS_OK)
                 {
                     IRIS_LOG_ERROR(("ReadEX Fseek Failed [%u]",fs_status));
                 }
             }

             if (fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
             {
                sam_status = SAM_Read(IRIS_SAM_CLIENT_ID,sam_handle,(XCHAR *)p_read_buffer,buffer_length,&bytes_read);
                 if((sam_status != SAM_EOF ) && (sam_status != SAM_OK ))
                 {
                    fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                    IRIS_LOG_ERROR((" Error in reading rd[%u] ln[%u][%s]",bytes_read,buffer_length,SAM_ApidebugStatusStr(sam_status)));
                 }
                *p_bytes_read = bytes_read;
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
        IRIS_LOG_ERROR(("Read file handle invalid [%u]",file_handle));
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
    SAM_STATUS sam_status;
    XLONG  sam_handle =(XLONG)file_handle;
    XI64 offset = {{0,0}};
    XI64 new_offset = {{0,0}};
    XLONG  tmpHigh = 0;
    XLONG  tmpLow = 0;

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Seek");

    if ( file_handle != NULL && p_new_offset != NULL)
    {
        tmpHigh = (XLONG)(offset_64bit >> 32);
        tmpLow = (XLONG) (uint32_t)(offset_64bit & 0xFFFFFFFF);
        XI64SetLong(&offset,tmpHigh,tmpLow);

        sam_status = SAM_Seek(IRIS_SAM_CLIENT_ID,sam_handle,&offset, seek_mode,&new_offset);
        if (sam_status == SAM_OK)
        {
            GET_UNSIGNED64_FROM_XI64(&new_offset,p_new_offset);
            IRIS_LOG_INFO(("FS SEEK [%llu]",*p_new_offset));
        }
        else
        {
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Error in  seeking in the file[%u]",SAM_ApidebugStatusStr(sam_status)));
        }
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("Invalid param received for seek operation"));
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

    SAM_STATUS sam_status;
    XI64 quota = {{0,0}};
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskTotalSize");

    if (pSize != NULL)
    {
        sam_status = SAM_GetQuota(IRIS_SAM_CLIENT_ID,&quota );
        if (sam_status == SAM_OK)
        {
            GET_UNSIGNED64_FROM_XI64(&quota,pSize);
            IRIS_LOG_MIL(("Disk Total quota Size [%llu]",*pSize));
        }
        else
             {
            IRIS_LOG_ERROR(("Get Disk quota Size failed [%s]",SAM_ApidebugStatusStr(sam_status)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
             }
        }
    else
    {
        IRIS_LOG_ERROR(("null output buffer"));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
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

    SAM_STATUS sam_status;
    XI64 Used = {{0,0}};
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskUsedSize");

    if (pSize != NULL)
    {
        sam_status = SAM_GetUsedSize(IRIS_SAM_CLIENT_ID,&Used );
        if (sam_status == SAM_OK)
        {
            GET_UNSIGNED64_FROM_XI64(&Used,pSize);
            IRIS_LOG_MIL(("Disk Used Size [%llu]",*pSize));
        }
        else
        {
            IRIS_LOG_ERROR(("Get Disk Used Size failed [%s]",SAM_ApidebugStatusStr(sam_status)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("null output buffer"));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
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
    SAM_STATUS sam_status;
    XI64 quota = {{0,0}};
    XI64 used = {{0,0}};
    uint64_t quota_size = 0;
    uint64_t used_size = 0;
    XULONG ul_cleanup_quota_percentage = CLEANUP_QUTOA_PERCENTAGE;
    XI64   xi64_cleanup_quota_percentage = {{0,0}};
    XI64   xi64_percentage = {{0,0}};
    XI64   xi64_limit  = {{0,0}};
    XI64   limit_percentage  = {{0,0}};
    XI64   Usable_LimitSize  = {{0,0}};

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskFreeSize");

    if (pSize != NULL)
    {
        sam_status = SAM_GetUsedSize(IRIS_SAM_CLIENT_ID,&used);
        if (sam_status == SAM_OK)
        {
            sam_status = SAM_GetQuota(IRIS_SAM_CLIENT_ID,&quota);
            if (sam_status == SAM_OK)
            {
                /* CHECKING SAFE MARGIN TO CLEANUP QUOTA PERCENTAGE */
                XI64SetLong(&xi64_cleanup_quota_percentage, 0, ul_cleanup_quota_percentage);
                XI64SetLong(&xi64_percentage, 0, 100);
                XI64Mul(&xi64_limit, &quota,  &xi64_cleanup_quota_percentage );
                XI64Div(&limit_percentage, &xi64_limit, &xi64_percentage);
                XI64Sub(&Usable_LimitSize,&quota,&limit_percentage);

                IRIS_LOG_INFO(("Quota Limit calculation :quota[%llu]used[%llu]limitper[%llu]limit[%llu]per[%llu]perval[%llu]usable[%llu]",quota,used,limit_percentage,xi64_limit,xi64_percentage,xi64_cleanup_quota_percentage,Usable_LimitSize));

                if(XI64GR(&used, &Usable_LimitSize))
                {
                   *pSize = 0ULL;
                    IRIS_LOG_MIL(("Quota usable limitSize exceeds:quota[%llu]used[%llu]Usable_LimitSize[%llu]free[%llu]",quota,used,Usable_LimitSize,*pSize ));
                }
                else
                {
                    GET_UNSIGNED64_FROM_XI64(&quota,&quota_size);
                    GET_UNSIGNED64_FROM_XI64(&used,&used_size);
                    if (quota_size > used_size)
                    {
                        *pSize  = ( quota_size - used_size);
                         IRIS_LOG_MIL(("Disk Size: quota[%llu] used[%llu] free [%llu]",quota_size,used_size,*pSize));
                    }
                    else
                    {
                        *pSize  = 0ULL;
                        IRIS_LOG_ERROR(("Quota exceeded: Quota[%llu] used[%llu] free [%llu]",quota_size,used_size,*pSize ));
                    }
                }
            }
            else
            {
                IRIS_LOG_ERROR((" Get Disk quota Size failed [%s]",SAM_ApidebugStatusStr(sam_status)));
                fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            }
        }
        else
        {
            IRIS_LOG_ERROR((" Get Disk Free Size failed [%s]",SAM_ApidebugStatusStr(sam_status)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
        IRIS_LOG_ERROR((" null output buffer "));
        fs_status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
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
   /* for time being calling disk free api need to analze */
    fs_status = IRIS_MPL_EXT_FS_DiskFreeSize (pSize);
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
    SAM_STATUS sam_status;
    XLONG  sam_handle =(XLONG)file_handle;
    XI64 NewSize = {{0,0}};
    XLONG  tmpHigh = 0;
    XLONG  tmpLow = 0;

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_SetSize");

    tmpHigh = (XLONG)(new_size >> 32);
    tmpLow = (XLONG) (uint32_t)(new_size & 0xFFFFFFFF);
    XI64SetLong(&NewSize,tmpHigh,tmpLow);

    /* NOTE: This function only works with SAM_PVR_CLIENT class others not support*/

    sam_status = SAM_SetSize(IRIS_SAM_CLIENT_ID,sam_handle,&NewSize);
    if (sam_status == SAM_OK)
    {
        IRIS_LOG_MIL(("Set New Size [%llu]",NewSize));
    }
    else
    {
        IRIS_LOG_ERROR(("Set New Size failed [%s]",SAM_ApidebugStatusStr(sam_status)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }

    return fs_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_ReserveStorage
 *****************************************************************************/
 /*!
 *  \brief      Reserve the Storage for the given Size
 *
 *  \param[in]  file_handle   - file handle
 *  \param[in]  reserve_size  - Size in bytes to be reserved
 *
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM - if invalid params
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_ReserveStorage(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                                                      _in_ uint64_t reserve_size)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_ReserveStorage");

    IRIS_LOG_ERROR(("NOT SUPPORTED FOR EXTFS"));

    /* Not supported for EXT FS */
    return IRIS_MPL_EXT_FS_STATUS_FAILURE;
}

static char * SAM_ApidebugStatusStr(SAM_STATUS sam_status)
{
    char * report_status = "SAM_ERROR";

    switch(sam_status)
    {
        case SAM_OK:
        report_status= "SAM_OK";
        break;
        case SAM_ERROR:
        report_status= "SAM_ERROR";
        break;
        case SAM_NOT_INITIALISED:
        report_status= "SAM_NOT_INITIALISED";
        break;
        case SAM_QUOTA_EXCEEDED:
        report_status= "SAM_QUOTA_EXCEEDED";
        break;
        case SAM_OPERATION_EXCEEDS_QUOTA:
        report_status= "SAM_OPERATION_EXCEEDS_QUOTA";
        break;
        case SAM_INVALID_PATH:
        report_status= "SAM_INVALID_PATH";
        break;
        case SAM_NO_FREE_SESSIONS:
        report_status= "SAM_NO_FREE_SESSIONS";
        break;
        case SAM_INIT_FAILED:
        report_status= "SAM_INIT_FAILED";
        break;
        case SAM_OP_NOT_ALLOWED:
        report_status= "SAM_OP_NOT_ALLOWED";
        break;
        case SAM_INVALID_CLIENT:
        report_status= "SAM_INVALID_CLIENT";
        break;
        case SAM_INVALID_MODE:
        report_status= "SAM_INVALID_MODE";
        break;
        case SAM_INVALID_FLAGS:
        report_status= "SAM_INVALID_FLAGS";
        break;
        case SAM_NOT_SUPPORTED:
        report_status= "SAM_NOT_SUPPORTED";
        break;
        case SAM_ACCESS_FORBIDDEN:
        report_status= "SAM_ACCESS_FORBIDDEN";
        break;
        case SAM_MAX_SESSION_REACHED:
        report_status= "SAM_MAX_SESSION_REACHED";
        break;
        case SAM_SERVER_NOT_AVAILAVBLE:
        report_status= "SAM_SERVER_NOT_AVAILAVBLE";
        break;
        case SAM_IP_NETWORK_DOWN:
        report_status= "SAM_IP_NETWORK_DOWN";
        break;
        case SAM_IP_REQUEST_TIMEOUT:
        report_status= "SAM_IP_REQUEST_TIMEOUT";
        break;
        case SAM_IP_CONNECT_REQ_FAILED:
        report_status= "SAM_IP_CONNECT_REQ_FAILED";
        break;
        default:
        report_status= "DEFAULT ERROR";
        break;
    }
    return report_status;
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

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetNoOfFiles");

#ifdef IRIS_EXT2_SUPPORT
    mpl_fs_status = iris_mpl_ext_fs_HandleNoofFilesforExt2(p_NoOfFiles);
#else
    mpl_fs_status = iris_mpl_ext_fs_HandleNoofFilesforXtvfs(p_NoOfFiles);
#endif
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

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetFileDetails");
#ifdef IRIS_EXT2_SUPPORT
    mpl_fs_status = iris_mpl_ext_fs_GetExt2FileDetails(NoOfFiles,p_files_detail);
#else
    mpl_fs_status = iris_mpl_ext_fs_GetXtvfsFileDetails(NoOfFiles,p_files_detail);
#endif
    return mpl_fs_status;
}

static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_HandleNoofFilesforXtvfs(_out_ uint32_t* p_NoOfFiles)
{
    XTVFSSTATUS            status;
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    const char *DirectoryPath = DIRECTORY_PATH;
    xtvfsStatusObject    status_obj;
    int                 ppartno;
    int               context;
    int Asset_count = 0;
    char * dir_name = NULL;

    IRIS_LOG_FN_ENTRY("iris_mpl_ext_fs_HandleNoofFilesforXtvfs");

    IRIS_CHECK_STATUS_E_SET_AB((p_NoOfFiles != NULL), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM,"!! Invalid Param");

    /*Check XTVFS is initialized*/
    CHECK_XTVFS_INIT("iris_mpl_ext_fs_HandleNoofFilesforXtvfs");

    /*Check that the path is OK and extract ppartno*/
    CHECK_PPART_LETTER(ppartno,DirectoryPath,ILLEGAL_CONTEXT,"iris_mpl_ext_fs_HandleNoofFilesforXtvfs");

    /*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("iris_mpl_ext_fs_HandleNoofFilesforXtvfs",ppartno);

    status = XTVFS_OpenContext(&context);
    IRIS_CHECK_STATUS_E_SET_AB((status == X_OK), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"XTVFS_OpenContext failed [%0X]!!",stat);

    /* Get stats on the first file in the directory */
    status = XTVFS_GFirstEx(&status_obj,DirectoryPath,context);
    IRIS_CHECK_STATUS_E_SET_AB((XTVFS_SUCCEED == status), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: XTVFS_GFirstEx Failed[%0X]!!!",status);

    /* While there are more files in the directory */
    while (XTVFS_SUCCEED == status)
    {
        dir_name = iris_mpl_ext_fs_trim_whitespace(status_obj.fname);
    if ( dir_name && strcmp(status_obj.fname, ".") != 0 && strcmp(status_obj.fname, "..") != 0)
    {
        IRIS_LOG_INFO(("Count: pos[%u] name[%s]\n",Asset_count,status_obj.fname));
        Asset_count++;
    }
        status = XTVFS_GNext(&status_obj);
    }

    EXIT_POINT:
    /* Free resources used by XTVFS_GFirst and XTVFS_GNext */
    status = XTVFS_GDone(&status_obj);
    if (status)
    {
        mpl_fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
        IRIS_LOG_ERROR(("XTVFS:: XTVFS_GDone failed \n"));
    }

    XTVFS_CloseContext(context);

    if (mpl_fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
    {
        *p_NoOfFiles = Asset_count;
        IRIS_LOG_MIL((" No Of assets in FS [%u]\n", *p_NoOfFiles));
    }
    return mpl_fs_status;
}

static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_GetXtvfsFileDetails (_in_ uint32_t NoOfFiles,
                                                       _out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail)
{
    XTVFSSTATUS            status;
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    const char *DirectoryPath = DIRECTORY_PATH;
    char     full_name[EMAXPATH + 15 + 2];
    xtvfsStatusObject    status_obj;
    int                 ppartno;
    int               context;
    uint64_t file_size = 0;
    int Asset_count = 0;
    int isDir = 0;
    size_t len = 0;
    errno_t rc;
    char * dir_name = NULL;

    IRIS_LOG_FN_ENTRY("iris_mpl_ext_fs_GetXtvfsFileDetails");

    IRIS_CHECK_STATUS_E_SET_AB((p_files_detail != NULL), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM,"!! Invalid Param");

    /*Check XTVFS is initialized*/
    CHECK_XTVFS_INIT("IRIS_MPL_EXT_FS_GetFileDetails");

    /*Check that the path is OK and extract ppartno*/
    CHECK_PPART_LETTER(ppartno,DirectoryPath,ILLEGAL_CONTEXT,"IRIS_MPL_EXT_FS_GetFileDetails");

    /*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("IRIS_MPL_EXT_FS_GetFileDetails",ppartno);

    status = XTVFS_OpenContext(&context);
    IRIS_CHECK_STATUS_E_SET_AB((status == X_OK), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"XTVFS_OpenContext failed [%0X]!!",stat);

    /* Get stats on the first file in the directory */
    status = XTVFS_GFirstEx(&status_obj,DirectoryPath,context);
    IRIS_CHECK_STATUS_E_SET_AB((XTVFS_SUCCEED == status), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: XTVFS_GFirstEx Failed[%0X]!!!",status);

    /* While there are more files in the directory */
    while (XTVFS_SUCCEED == status && (Asset_count < NoOfFiles))
    {
        len = strlen(status_obj.path);
        if (len && (status_obj.path[len-1]!='\\') )
        {
            /* check added because of MISRA warning.  Since file already exists - it has to be less than EMAXPATH, I think */
            IRIS_CHECK_STATUS_E_SET_AB(((len + strlen(status_obj.filename) + 2) < EMAXPATH), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: EMAXPATH");
            sprintf(full_name, "%s\\%s", status_obj.path, status_obj.filename);
        }
        else
        {
            /* check added because of MISRA warning.  Since file already exists - it has to be less than EMAXPATH, I think */
            IRIS_CHECK_STATUS_E_SET_AB(((len + strlen(status_obj.filename)) < EMAXPATH), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: EMAXPATH");
            sprintf(full_name, "%s%s", status_obj.path, status_obj.filename);
        }

        IRIS_LOG_INFO((" Full:%s path %s file_name: %s",full_name, status_obj.path,status_obj.filename ));

        dir_name = iris_mpl_ext_fs_trim_whitespace(status_obj.fname);
        if ( dir_name && strcmp(status_obj.fname, ".") != 0 && strcmp(status_obj.fname, "..") != 0)
        {
            status = XTVFS_IsDir(full_name, &isDir);
            if (XTVFS_SUCCEED == status)
            {
                if ( isDir == true )
                {
                    file_size = find_file_size(full_name);
                }
                else
                {
                    GET_UNSIGNED64_FROM_XI64(&status_obj.fsize,&file_size);
                    IRIS_LOG_INFO(("File size %llu",file_size));
                }
            }
            else
            {
                GET_UNSIGNED64_FROM_XI64(&status_obj.fsize,&file_size);
                IRIS_LOG_INFO(("File size %llu",file_size));
            }
            rc =strcpy_s(p_files_detail[Asset_count].FileName,IRIS_MPL_EXT_FS_MAX_FILE_NAME_LEN,status_obj.fname);
            IRIS_CHECK_STATUS_E_SET_AB((rc == 0), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: strcpy Failed[%0X]!!!",rc);
            p_files_detail[Asset_count].file_stat.st_size = file_size;
            p_files_detail[Asset_count].file_stat.st_x_mtime.date = status_obj.fdate;
            p_files_detail[Asset_count].file_stat.st_x_mtime.time = status_obj.ftime;
            Asset_count++;
        }

        status = XTVFS_GNext(&status_obj);
    }

    EXIT_POINT:
    /* Free resources used by XTVFS_GFirst and XTVFS_GNext */
    status = XTVFS_GDone(&status_obj);
    if (status)
    {
        mpl_fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
        IRIS_LOG_ERROR(("XTVFS:: XTVFS_GDone failed \n"));
    }

    IRIS_LOG_MIL(("No Of assets browsed in FS [%u] \n",Asset_count));

    XTVFS_CloseContext(context);
    return mpl_fs_status;
}

static uint64_t find_file_size(char* full_name)
{
    size_t len = 0;
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    uint64_t file_size = 0ULL;
    int               context;
    XTVFSSTATUS            status;

    xtvfsStatusObject file_statusobj;

    status = XTVFS_OpenContext(&context);
    IRIS_CHECK_STATUS_E_SET_AB((status == X_OK), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"XTVFS_OpenContext failed [%0X]!!",stat);

    len = strlen(full_name);
    full_name[len] = '\0';

    strcat((char*)full_name,"\\stream.str");
    IRIS_LOG_INFO((" Full Path:%s ",full_name ));

    /* Get stats on the first file in the directory */
    status = XTVFS_GFirstEx(&file_statusobj,full_name,context);
    IRIS_CHECK_STATUS_E_SET_AB((XTVFS_SUCCEED == status), mpl_fs_status, IRIS_MPL_EXT_FS_STATUS_FAILURE,"Error: XTVFS_GFirstEx Failed[%0X]!!!",status);

    /* While there are more files in the directory */
    if (XTVFS_SUCCEED == status)
    {
        GET_UNSIGNED64_FROM_XI64(&file_statusobj.fsize,&file_size);
        IRIS_LOG_INFO(("XTVFS:%20s %10s : %llu %llu\n",file_statusobj.path ,file_statusobj.filename, file_size,file_statusobj.fsize));
    }
    status = XTVFS_GDone(&file_statusobj);
    if (status)
    {
        mpl_fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
        IRIS_LOG_ERROR(("XTVFS:: XTVFS_GDone failed \n",status));
    }

    EXIT_POINT:
    /* Free resources used by XTVFS_GFirst and XTVFS_GNext */

    XTVFS_CloseContext(context);
    return file_size;

}

static char * iris_mpl_ext_fs_trim_whitespace(char *str)
{
    char *end;

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    *(end + 1) = 0;

    // Trim leading space
    while (isspace((unsigned char)*str)) str++;

    return str;
}

#ifdef IRIS_EXT2_SUPPORT
static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_HandleNoofFilesforExt2(_out_ uint32_t* p_NoOfFiles)
    {
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    const char *DirectoryPath = DIRECTORY_PATH;
    int Asset_count = 0;
    char * dir_name = NULL;
    SAM_STATUS sam_status;
    IRIS_LOG_FN_ENTRY("iris_mpl_ext_fs_HandleNoofFilesforExt2");
    if(NULL == p_NoOfFiles)
    {
        return IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }
    else
    {
        /*initialise to 0 before call*/
        g_file_count = 0;
        sam_status = Sam_EnumerateEx(IRIS_SAM_CLIENT_ID,DirectoryPath,SAM_MATCH_FILES,(XCHAR*) "*",ENUMERATION_DEPTH_LIMIT,iris_mpl_ext_fs_enumerate_cb_file_count);
        if (sam_status != SAM_OK)
        {
            mpl_fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Sam_EnumerateEx failed \n"));
        }
    }
    if (mpl_fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
    {
        *p_NoOfFiles = g_file_count;
        IRIS_LOG_MIL((" No Of assets in FS [%u]\n", *p_NoOfFiles));
    }
    g_file_count = 0;
    return mpl_fs_status;
}

static IRIS_MPL_EXT_FS_STATUS iris_mpl_ext_fs_GetExt2FileDetails(_in_ uint32_t NoOfFiles,
                                                       _out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail)
{
    IRIS_MPL_EXT_FS_STATUS  mpl_fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    const char *DirectoryPath = DIRECTORY_PATH;
    int Asset_count = 0;
    char * dir_name = NULL;
    SAM_STATUS sam_status;
    g_files_detail_ptr = p_files_detail;

    IRIS_LOG_FN_ENTRY("iris_mpl_ext_fs_HandleNoofFilesforExt2");
    if(NULL == NoOfFiles)
    {
        return IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
    }
    else
    {
        g_file_count = 0;
        sam_status = Sam_EnumerateEx(IRIS_SAM_CLIENT_ID,DirectoryPath,SAM_MATCH_FILES,(XCHAR*) "*",ENUMERATION_DEPTH_LIMIT,iris_mpl_ext_fs_enumerate_cb_file_details);
        if (sam_status != SAM_OK)
        {
            mpl_fs_status= IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Sam_EnumerateEx failed \n"));
        }
    }
    g_file_count = 0;
    return mpl_fs_status;
}

static int iris_mpl_ext_fs_enumerate_cb_file_count(SAMSTAT *pstat)
{
    char *dir_name = NULL;
    errno_t rc;
    uint64_t file_size = 0;

    if (pstat)
    {
        dir_name = iris_mpl_ext_fs_trim_whitespace(pstat->filename);
        // Ensure dir_name is valid and the file is not '.' or '..'
        if (dir_name && strcmp(pstat->filename, ".") != 0 && strcmp(pstat->filename, "..") != 0)
        {
            IRIS_LOG_INFO(("Count: pos[%d] name[%s]\n", g_file_count, pstat->filename));
            g_file_count++;
        }
        else if (!dir_name)
        {
            IRIS_LOG_ERROR(("dir_name is NULL after trimming\n"));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("pstat is NULL\n"));
    }
    return SAM_OK;
}

static int iris_mpl_ext_fs_enumerate_cb_file_details(SAMSTAT *pstat)
{
    char *dir_name = NULL;
    char *path = NULL;
    errno_t rc;
    uint64_t file_size = 0;

    if (pstat)
    {
        dir_name = iris_mpl_ext_fs_trim_whitespace(pstat->filename);
        // Ensure dir_name is valid and the file is not '.' or '..'
        if (dir_name && strcmp(pstat->filename, ".") != 0 && strcmp(pstat->filename, "..") != 0)
        {
            IRIS_LOG_INFO(("Count: pos[%d] name[%s]\n", g_file_count, pstat->filename));
            GET_UNSIGNED64_FROM_XI64(&pstat->fsize,&file_size);
            rc = strcpy_s(g_files_detail_ptr[g_file_count].FileName, IRIS_MPL_EXT_FS_MAX_FILE_NAME_LEN, pstat->filename);
            g_files_detail_ptr[g_file_count].file_stat.st_size = file_size;
            g_file_count++;
        }
        else if (!dir_name)
        {
            IRIS_LOG_ERROR(("dir_name is NULL after trimming\n"));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("pstat is NULL\n"));
    }
    return SAM_OK;
}
#endif
