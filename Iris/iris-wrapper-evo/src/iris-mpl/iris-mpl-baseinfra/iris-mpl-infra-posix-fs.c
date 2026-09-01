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

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <fcntl.h>      /* For fallocate()*/
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include "systemtime.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"
#include "iris-mpl-ext-fs-impl.h"
#include "iris-mpl-ext-fs.h"


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_EXT_FS_IMPL_logging_id

#define IRIS_MAX_FILE_NAME_LENTGH 255

#ifdef COMPONENT_TEST_ENABLED
#define IRIS_STORAGE_MOUNT_PATH Componant_test_current_path()
#else
#define IRIS_STORAGE_MOUNT_PATH "/mnt/flash/"
#endif /* COMPONENT_TEST_ENABLED */

#ifndef IRIS_MPL_EXT_FS_INVALID_HANDLE
#define IRIS_MPL_EXT_FS_INVALID_HANDLE ((void*)(-1))
#endif

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_EXT_FS_IMPL_logging_id;
extern char* Componant_test_current_path(void);
/* Adding fallocate() prototype specifically for Component test build failure */
extern int fallocate(int fd, int mode, off_t offset, off_t len);
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_MkDir(_in_ const char *inp_dir_name)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_MPL_EXT_FS_FileStatus file_stat = {0};
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    int ret = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_MkDir");

    if (inp_dir_name != NULL)
    {
        fs_status = IRIS_MPL_EXT_FS_Stat(inp_dir_name,&file_stat);
        if(!(file_stat.st_mode & IRIS_MPL_EXT_FS_S_IFDIR))
        {
            snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_dir_name);
            ret =  mkdir(dir_name, 0777);
            if (ret == 0)
            {
                IRIS_LOG_MIL((" Directory created successfully[%s]",dir_name));
                fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
            }
            else
            {
                IRIS_LOG_ERROR((" Creating directory [%s] failed[%s]",dir_name,strerror(errno)));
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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_RmDir(_in_ const char *inp_dir_name)
{
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    int ret = 0;
    struct dirent *entry;
    char full_path[IRIS_MAX_FILE_NAME_LENTGH];
    struct stat statbuf;

    // Open the directory
    DIR *dir ;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_RmDir");

    if (inp_dir_name != NULL)
    {
        snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_dir_name);
        dir = opendir(dir_name);

        /* Iterate through the directory */
        while((entry = readdir(dir)) != NULL)
        {
            /* Skip the current directory (.) and parent directory (..) */
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            {
                continue;
            }

            /* Construct full path of the file */
            snprintf(full_path, sizeof(full_path), "%s/%s", dir_name, entry->d_name);

            /* Get the file information */
            if (stat(full_path, &statbuf) == -1)
            {
                IRIS_LOG_WARN(("stat() failed reason[%s]",strerror(errno)));
                continue;
            }

            /* If it's a regular file, delete it */
            if (S_ISREG(statbuf.st_mode))
            {
                if (remove(full_path) == 0)
                {
                    IRIS_LOG_INFO(("Deleted: %s", full_path));
                }
                else
                {
                    IRIS_LOG_WARN(("Failed to delete file[%s] reason[%s]",full_path, strerror(errno)));
                }
            }
        }

        if (ret == 0)
        {
            IRIS_LOG_MIL((" Directory delete successfully[%s]",dir_name));
        }
        else
        {
            IRIS_LOG_ERROR((" Delete directory [%s] failed[%s]",dir_name,strerror(errno)));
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
 *  \brief      gets the current file status.
 *
 *  \param[in]  file_name       - file name
 *  \param[out] file_stat       - file status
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
    char file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Stat");

    if ( inp_file_name && p_file_stat)
    {
        snprintf(file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_file_name);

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
    char file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    char new_file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Rename");

    if ( inp_file_name && inp_new_file_name)
    {
        snprintf(file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_file_name);
        snprintf(new_file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_new_file_name);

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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Delete(_in_ const char *inp_file_name)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    int ret = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Delete");

    if (inp_file_name != NULL)
    {
        snprintf(file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_file_name);
        ret = remove(file_name);
        if (ret == 0)
        {
            IRIS_LOG_MIL((" file deleted successfully[%s]",file_name));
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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_DeleteAll()
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DeleteAll");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);

    fs_status=IRIS_MPL_EXT_FS_RmDir(IRIS_FS_BASE_PATH_WITH_SLASH);
    if (fs_status == IRIS_MPL_EXT_FS_STATUS_OK)
    {
        IRIS_LOG_MIL(("iris directory deleted successfully"));
        /* create iris directory to store further all iris contents and update used size*/
        fs_status = IRIS_MPL_EXT_FS_MkDir(IRIS_FS_BASE_PATH_WITH_SLASH);
        if( fs_status != IRIS_MPL_EXT_FS_STATUS_OK )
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
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Open(_in_ const char *inp_file_path,
                            _in_ uint32_t flags,
                            _in_ uint64_t size,
                            _out_ IRIS_MPL_EXT_FS_FileHandle * p_file_handle)
{

    IRIS_MPL_EXT_FS_STATUS status = IRIS_MPL_STATUS_OK;
    char file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    char *mode = "r+"; /* read and write with overide mode*/

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Open");

    if(p_file_handle != NULL && inp_file_path != NULL)
    {
        snprintf(file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,inp_file_path);
        if (flags & IRIS_MPL_EXT_FS_FILE_MODE_CREATE)
        {
            mode = "w+";
        }

        *p_file_handle = (IRIS_MPL_EXT_FS_FileHandle)fopen(file_name,mode);
        IRIS_LOG_MIL(("File opened [%s] successfull file handle[%0X]",file_name,*p_file_handle));
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid param to open file "));
        status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Close(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle)
{

    IRIS_MPL_EXT_FS_STATUS status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Close");

    if (file_handle != NULL)
    {
        fclose(file_handle);
        IRIS_LOG_MIL(("File closed successfully"));
        file_handle = NULL;
    }
    else
    {
        IRIS_LOG_ERROR(("Close  failed file handle null "));
        status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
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

    IRIS_MPL_EXT_FS_STATUS status = IRIS_MPL_EXT_FS_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_WriteEx");

    if ( file_handle != NULL )
    {
        if ( p_write_buffer && p_bytes_written != NULL)
        {
            *p_bytes_written = 0;

            if(offset_64bit != 0)
            {
                if(fseek(file_handle,offset_64bit, seek_mode) != 0)
                {
                    status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                    IRIS_LOG_ERROR(("Error in seeking in the file[%0X]",status));
                }
            }

            if(status == IRIS_MPL_EXT_FS_STATUS_OK)
            {
                *p_bytes_written = fwrite(p_write_buffer, sizeof(uint8_t), buffer_length, file_handle);
                 if (*p_bytes_written != buffer_length)
                 {
                     status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                     IRIS_LOG_ERROR(("Error in writing to file[%0X]",status));
                 }
             }
        }
        else
        {
            status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("Bytes written buffer invalid [%0X]",status));
        }
    }
    else
    {
        status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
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

    IRIS_MPL_EXT_FS_STATUS status = IRIS_MPL_EXT_FS_STATUS_OK;

    if ( file_handle != NULL )
    {
        if ( p_read_buffer && p_bytes_read )
        {
            *p_bytes_read = 0;

            if(offset_64bit != 0)
            {
                if (fseek(file_handle,(long)offset_64bit, seek_mode) != 0)
                {
                    status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                    IRIS_LOG_ERROR(("Error in seeking in the file[%0X]",status));
                }
            }

            if(status == IRIS_MPL_EXT_FS_STATUS_OK)
            {
                *p_bytes_read = fread(p_read_buffer, sizeof(uint8_t), buffer_length, file_handle);
                if (*p_bytes_read < buffer_length)
                {
                    if (feof(file_handle))
                    {
                        IRIS_LOG_MIL(("End of file reached."));
                    }
                    else if(ferror(file_handle))
                    {
                        status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
                        IRIS_LOG_ERROR(("Error reading the file [%s]", strerror(errno)));
                    }
                }
            }
        }
        else
        {
            status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
            IRIS_LOG_ERROR(("Bytes read buffer invalid [%0X]",status));
        }
    }
    else
    {
        status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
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
 *  \return     IRIS_MPL_EXT_FS_STATUS_OK - if success.
 *              IRIS_MPL_EXT_FS_STATUS_FAILURE - If error
 *
 *****************************************************************************/

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_Seek(_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                            _in_ int64_t offset_64bit,
                            _in_ IRIS_MPL_EXT_FS_SEEK_MODE seek_mode,
                            _out_ int64_t *p_new_offset)
{

    IRIS_MPL_EXT_FS_STATUS status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_Seek");

    if(file_handle != NULL)
    {
        if(fseek(file_handle,offset_64bit, seek_mode) != 0)
        {
            status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Error in  seeking in the file[%0X]",status));
        }
        else
        {
            *p_new_offset = ftell(file_handle);
            IRIS_LOG_MIL(("File seek success. Cur Pos[%lld]",*p_new_offset));
        }
    }
    else
    {
        status = IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM;
        IRIS_LOG_ERROR(("File handle invalid"));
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
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    struct statvfs stat;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskTotalSize");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);

    /* Get System total/free space */
    if (statvfs((char*)dir_name, &stat) != 0)
    {
        IRIS_LOG_ERROR(("statvfs failed [%s]", strerror(errno)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }
    else
    {
        /* Calculate total and free space in bytes */
        *pSize = (uint64_t)stat.f_blocks * stat.f_frsize;
        IRIS_LOG_MIL(("System Total[%llu]",*pSize));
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
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    uint64_t frSize = 0;
    uint64_t totSize = 0;
    struct statvfs stat;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskUsedSize");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);

    /* Get System total/free space */
    if (statvfs((char*)dir_name, &stat) != 0)
    {
        IRIS_LOG_ERROR(("statvfs failed [%s]", strerror(errno)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }
    else
    {
        /* Calculate total and free space in bytes */
        totSize = (uint64_t)stat.f_blocks * stat.f_frsize;
        frSize = (uint64_t)stat.f_bfree * stat.f_frsize;

        *pSize = (totSize>=frSize)?(totSize-frSize):totSize;
        IRIS_LOG_MIL((" Used size[%llu]",*pSize));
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
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    struct statvfs stat;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_DiskUsedSize");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);

    /* Get System total/free space */
    if (statvfs((char*)dir_name, &stat) != 0)
    {
        IRIS_LOG_ERROR(("statvfs failed [%s]", strerror(errno)));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }
    else
    {
        /* Calculate total and free space in bytes */
        *pSize = (uint64_t)stat.f_bfree * stat.f_frsize;
        IRIS_LOG_MIL(("System free size[%llu]",*pSize));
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

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_SetSize (_in_ IRIS_MPL_EXT_FS_FileHandle file_handle,
                                                _in_ uint64_t new_size)
{

    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_SetSize");

     int fd = -1;

    if(file_handle != NULL)
    {
        fd = fileno(file_handle);
        if( ftruncate(fd, new_size) == -1)
        {
            IRIS_LOG_ERROR(("ftruncate failed [%s]", strerror(errno)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }

    return IRIS_MPL_EXT_FS_STATUS_NOT_IMPLEMENTED;
}

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_GetNoOfFiles (_out_ uint32_t* p_NoOfFiles)
{
    struct dirent *entry;
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    DIR *dir;
    uint32_t file_count =0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetNoOfFiles");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);
    dir = opendir(dir_name);

    if (dir)
    {
        while ((entry = readdir(dir)) != NULL)
        {
            // Skip "." and ".." entries
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            {
               continue;
            }
            file_count++;
        }
        closedir(dir);

        *p_NoOfFiles = file_count;
        IRIS_LOG_MIL(("No of files present[%u]",*p_NoOfFiles));
    }
    else
    {
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }
    return fs_status;
}

IRIS_MPL_EXT_FS_STATUS IRIS_MPL_EXT_FS_GetFileDetails (_in_ uint32_t NoOfFiles,
                                                       _out_ IRIS_MPL_EXT_FS_FileDetails *p_files_detail)
{
    struct dirent *entry;
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    char dir_name[IRIS_MAX_FILE_NAME_LENTGH]={0};
    DIR *dir;
    uint32_t file_count =0;
    struct stat fileStat;
    char file_name[IRIS_MAX_FILE_NAME_LENTGH]={0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_GetNoOfFiles");

    snprintf(dir_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",IRIS_STORAGE_MOUNT_PATH,IRIS_FS_BASE_PATH_WITH_SLASH);
    IRIS_LOG_INFO(("dir_name: [%s]",dir_name ));

    dir = opendir(dir_name);

    if (dir && p_files_detail && NoOfFiles)
    {
        while (((entry = readdir(dir)) != NULL) && file_count < NoOfFiles )
        {
            // Skip "." and ".." entries
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            {
               continue;
            }

            snprintf(file_name,IRIS_MAX_FILE_NAME_LENTGH,"%s%s",dir_name,entry->d_name);

            if (stat(file_name, &fileStat) == -1)
            {
                IRIS_LOG_ERROR(("stat failed [%s] [%s]",file_name ,strerror(errno)));
                continue;
            }

            if(&p_files_detail[file_count])
            {
                snprintf(p_files_detail[file_count].FileName,IRIS_MPL_EXT_FS_MAX_FILE_NAME_LEN,"%8s",entry->d_name);
                p_files_detail[file_count].file_stat.st_size = fileStat.st_size;
                p_files_detail[file_count].file_stat.st_x_mtime = iris_mpl_convert_to_time_date((SYSTEMTIME_TIMEDATE)fileStat.st_mtime);
            }
            IRIS_LOG_INFO(("File: %-20s | Size: %8ld bytes | Modified: %s",
                                                       p_files_detail[file_count].FileName,
                                                       p_files_detail[file_count].file_stat.st_size,
                                                       ctime(&fileStat.st_mtime) ));

            file_count++;
        }
        closedir(dir);
    }
    else
    {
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
    IRIS_MPL_EXT_FS_STATUS fs_status = IRIS_MPL_EXT_FS_STATUS_OK;
    int fd = 0;
    off_t reserve_offset = (off_t)reserve_size;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_EXT_FS_ReserveStorage");

    IRIS_CHECK_STATUS_E_SET_AB(((file_handle != IRIS_MPL_EXT_FS_INVALID_HANDLE) && (reserve_offset > 0)), fs_status, IRIS_MPL_EXT_FS_STATUS_INVALID_PARAM,"Invalid handle/size");

#ifdef IRIS_FLASH_FS_SUPPORT
    fd = fileno((FILE*)file_handle);
    if(fd != -1)
    {
        if(fallocate(fd,0,0,reserve_offset) != 0)
        {
            IRIS_LOG_ERROR(("Error while reserve size[%d] handle[0x%x] Reason[%s]", reserve_offset, file_handle, strerror(errno)));
            fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("File handle not found"));
        fs_status = IRIS_MPL_EXT_FS_STATUS_FAILURE;
    }
#else
    fd = -1;
    fs_status = IRIS_MPL_EXT_FS_STATUS_NOT_IMPLEMENTED;
    IRIS_LOG_ERROR(("NOT SUPPORTED"));
#endif

EXIT_POINT:
    IRIS_LOG_FN_EXIT(fs_status);
    return fs_status;
}

