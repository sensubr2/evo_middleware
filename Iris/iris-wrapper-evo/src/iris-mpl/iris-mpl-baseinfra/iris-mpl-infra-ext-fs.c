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
*  File Name          : iris-mpl-sysinfo-stub.c
*  Originated         :
*  Description        :
*
******************************************************************************/

#include <sys/stat.h>
#include "systemtime.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"
#include "iris-mpl-ext-fs.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#define IRIS_MPL_EXT_FS_MAX_NAME_LEN     30
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* testing fix */
uint8_t max_asset_counter = 0;
extern int errno;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static IRIS_MPL_EXT_FS_DATE iris_mpl_convert_to_time_date (SYSTEMTIME_TIMEDATE time_date);
static  void iris_mpl_ext_fs_CreateAbsolutePath ( _in_ const char* actualPath ,_out_ char* AbsPath );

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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_MkDir(_in_ const char *dir_name)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    int ret = 0;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_MkDir");

    /* below counter for /tmp/ testing only, should remove after proper disk usage */
    if ( max_asset_counter < 2)
    {
        max_asset_counter++;
    }
    else
    {
        IRIS_LOG_WARN(("Testing code !! Directory creation avoided [%s]",dir_name));
        return IRIS_MPL_STATUS_FAILURE;
    }

    iris_mpl_ext_fs_CreateAbsolutePath(dir_name,AbsPath);
    ret = mkdir(AbsPath, 0777);
    if (ret == 0)
    {
        IRIS_LOG_MIL(("Directory created successfully[%s]",dir_name));
    }
    else
    {
        IRIS_LOG_ERROR(("Creating directory [%s] failed with[%d]",dir_name,ret));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_RmDir
 *****************************************************************************/
 /*!
 *  \brief      deletes a directory and all files within the directory.
 *
 *  \param[in]  dir_name        - directory name
 *
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_RmDir(_in_ const char *dir_name)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    int ret = 0;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_RmDir");

    iris_mpl_ext_fs_CreateAbsolutePath(dir_name,AbsPath);

    ret = rmdir(AbsPath);
    if (ret == 0)
    {
         IRIS_LOG_MIL(("Directory removed successfully[%s]",AbsPath));
    }
    else
    {
        IRIS_LOG_ERROR(("Removing directory [%s] failed with[%d]",AbsPath,ret));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Stat
 *****************************************************************************/
 /*!
 *  \brief      gets the current file status.
 *
 *  \param[in]  file_name       - file name
 *  \param[out] file_stat       - file status
 *
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Stat(_in_ const char *file_name,
                            _out_ IRIS_MPL_EXT_FS_FileStatus *p_file_stat)
{
    struct stat buff;
    int isFileExist = 0;
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Stat");

    iris_mpl_ext_fs_CreateAbsolutePath(file_name,AbsPath);

    isFileExist = stat(AbsPath,&buff);

    if (isFileExist == 0)
    {
         IRIS_LOG_MIL(("File exists[%s]",file_name));
         if (S_ISREG(buff.st_mode))
         {
             p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
             IRIS_LOG_MIL(("%s is a regular file", file_name));
         }
         else if (S_ISDIR(buff.st_mode))
         {
             p_file_stat->st_mode = IRIS_MPL_EXT_FS_S_IFDIR | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD;
             IRIS_LOG_MIL(("%s is a directory", file_name));
         }
         else
         {
             IRIS_LOG_ERROR(("%s is neither a regular file nor a directory", file_name));
         }
         p_file_stat->st_size = buff.st_size;
         p_file_stat->st_x_mtime = iris_mpl_convert_to_time_date(buff.st_mtime);
    }
    else
    {
        IRIS_LOG_MIL(("File does not exists[%s]",AbsPath));
    }

    return status;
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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Rename(_in_ const char *file_name,
                            _in_ const char *new_file_name)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    int ret = 0;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;
    char AbsPath_new[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Rename");

    iris_mpl_ext_fs_CreateAbsolutePath(file_name,AbsPath);
    iris_mpl_ext_fs_CreateAbsolutePath(new_file_name,AbsPath_new);

    ret = rename(AbsPath, AbsPath_new);
    if (ret == 0)
    {
         IRIS_LOG_MIL(("renamed successfully[%s]",AbsPath_new));
    }
    else
    {
        IRIS_LOG_ERROR(("Renameing [%s] failed with[%d]",AbsPath,ret));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Delete
 *****************************************************************************/
 /*!
 *  \brief      deletes a file.
 *
 *  \param[in]  file_name       - file name
 *
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Delete(_in_ const char *file_name)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    int ret = 0;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Delete");

    iris_mpl_ext_fs_CreateAbsolutePath(file_name,AbsPath);

    ret = remove(AbsPath);
    if (ret == 0)
    {
         IRIS_LOG_MIL(("File deleted successfully[%s]",AbsPath));
    }
    else
    {
        IRIS_LOG_ERROR(("Delete file [%s] failed with[%d]",AbsPath,ret));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Open(_in_ const char *file_path,
                            _in_ uint32_t flags,
                            _in_ uint64_t size,
                            _out_ IRIS_MPL_EXT_FS_FileHandle * p_file_handle)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    char AbsPath[IRIS_MPL_EXT_FS_MAX_NAME_LEN] ={0} ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Open");

    iris_mpl_ext_fs_CreateAbsolutePath(file_path,AbsPath);

    if(p_file_handle!=NULL)
    {
         *p_file_handle = (IRIS_MPL_EXT_FS_FileHandle)fopen(AbsPath,"ab+");
         IRIS_LOG_MIL(("File opened [%s] successfull file handle[%0X]",AbsPath,*p_file_handle));
    }
    else
    {
        IRIS_LOG_ERROR(("open file [%s] failed",AbsPath));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
}


/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Close
 *****************************************************************************/
 /*!
 *  \brief      closes a file
 *
 *  \param[in]  file_handle     - file handle
 *
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Close(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Close");

    if (file_handle != NULL)
    {
        fclose(file_handle);
        IRIS_LOG_MIL(("File closed successfully"));
        file_handle = NULL;
    }
    else
    {
        IRIS_LOG_ERROR(("Close file handle[%0X] failed ",file_handle));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    return status;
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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_WriteEx(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                             _in_ int64_t offset_64bit,
                             _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                             _in_ const uint8_t *p_write_buffer,
                             _in_ uint32_t buffer_length,
                             _out_ uint32_t *p_bytes_written)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_WriteEx");

    if ( file_handle != NULL )
    {
        if ( p_bytes_written )
        {
            *p_bytes_written = 0;
            *p_bytes_written = fwrite(p_write_buffer, sizeof(uint8_t), buffer_length, file_handle);

             if (*p_bytes_written != buffer_length)
             {
                 status = IRIS_MPL_STATUS_FAILURE;
                 IRIS_LOG_ERROR(("Error in writing to file[%0X]",status));
             }
        }
        else
        {
            status = IRIS_MPL_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("Bytes written buffer invalid [%0X]",status));
        }
    }
    else
    {
        status = IRIS_MPL_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("Write file handle invalid [%0X]",file_handle));
    }
    return status;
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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_ReadEx(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                            _in_ int64_t offset_64bit,
                            _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                            _in_ uint8_t *p_read_buffer,
                            _in_ uint32_t buffer_length,
                            _out_ uint32_t *p_bytes_read)
{

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_ReadEx");

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    if ( file_handle != NULL )
    {
        if ( p_bytes_read )
        {
            *p_bytes_read = 0;
            *p_bytes_read = fread(p_read_buffer, sizeof(uint8_t), buffer_length, file_handle);
             if (*p_bytes_read != buffer_length)
             {
                 status = IRIS_MPL_STATUS_FAILURE;
                 IRIS_LOG_ERROR(("Error in reading the file[%0X]",status));
             }
        }
        else
        {
            status = IRIS_MPL_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("Bytes read buffer invalid [%0X]",status));
        }
    }
    else
    {
        status = IRIS_MPL_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("Read file handle invalid [%0X]",file_handle));
    }
    return status;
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
 *  \return     IRIS_MPL_STATUS_OK - if success.
 *              IRIS_MPL_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Seek(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                            _in_ int64_t offset_64bit,
                            _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                            _out_ int64_t *p_new_offset)
{

    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Seek");

    if ( file_handle != NULL )
    {
        if (fseek(file_handle,offset_64bit, seek_mode) != 0)
        {
            status = IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_WARN(("Error in  seeking in the file[%0X]",status));
        }
        else
        {
             IRIS_LOG_MIL(("File close successfully handle[%0X]",file_handle));
             if ( seek_mode == IRIS_MPL_EXT_FS_SEEK_MODE_CUR )
             {
                  *p_new_offset = (int64_t)0;
             }
        }
    }
    return status;
}

/*****************************************************************************
 *  Function Name   : iris_mpl_convert_to_time_date
 *  Description     :
 *****************************************************************************/

static IRIS_MPL_EXT_FS_DATE iris_mpl_convert_to_time_date(SYSTEMTIME_TIMEDATE time_date)
{
    SYSTEM_STATUS       status = SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar;
    IRIS_MPL_EXT_FS_DATE iris_fs_date = {0};

    status = SYSTEMTIME_ConvertTimeDateToClockCalendar(time_date,&clockcalendar);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        iris_fs_date.date = ((clockcalendar.year - 1980) << 9) |
                            (clockcalendar.month << 5) |
                            clockcalendar.day;
        iris_fs_date.time =  (clockcalendar.hour << 11) |
                            (clockcalendar.minute << 5) |
                            clockcalendar.second / 2;
    }
    return iris_fs_date;
}


/*****************************************************************************
 *  Function Name   : iris_external_fs_CreateAbsPath
 *  Description     :
 *****************************************************************************/

static  void iris_mpl_ext_fs_CreateAbsolutePath ( _in_ const char* actualPath ,_out_ char* AbsPath)
{
    IRIS_LOG_INFO(("ActualPath[%s]",actualPath));

   /* Testing purpose /tmp/ path used to verify the functionalites.
      Need to get proper external disk mount path from MW to use below*/
    (void) snprintf(AbsPath,IRIS_MPL_EXT_FS_MAX_NAME_LEN, "/tmp/%s", actualPath);

    IRIS_LOG_INFO(("AbsolutePath[%s]",AbsPath));
}



