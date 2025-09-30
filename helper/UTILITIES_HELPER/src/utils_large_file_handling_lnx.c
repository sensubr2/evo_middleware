/**
 * @file    utils_large_file_handling_lnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project     $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author      $author $
 * @version     $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *             Convert byte array buffer into request/response objects
 */

/********************************************************************************/
/*** I N C L U D E S *********************************************************/
/********************************************************************************/
/*This file has to be compiled for linux platforms only, 
thats why below macro is introduced. CQ975835*/
#ifdef _STORAGE_UTILITIES_DEBUG
#include <stdio.h>
#endif
#if defined(__linux__)
/*fcntl.h dependency: x86 linux platform needs __USE_LARGEFILE64 for off64_t */
#ifndef __USE_LARGEFILE64
#define __USE_LARGEFILE64
#endif
/*MSCQ1755201 : Compilation errors because of off64_t not defined in utils_large_file_handling_lnx.c*/
#ifndef _LARGEFILE64_SOURCE
#define _LARGEFILE64_SOURCE
#endif
#include <fcntl.h>
#include <unistd.h>
#include <nds/xstd.h>
#include <nds/xstore.h> 
#include <nds/xlarge.h>


/*******************************************************************************/
/*** S T A T I C **************************************************************/
/*******************************************************************************/

/*******************************************************************************/
/*** P U B L I C  I N T E R F A C E ***************************************/
/*******************************************************************************/

/**
 *******************************************************************************************
 *
 *  @brief brief The xseek function repositions the offset of the file descriptor
 *  fd to offset bytes relative to the beginning of the file,
 *  the current position in the file, or the end of the file,
 *  depending on whether whence is SEEK_SET, SEEK_CUR, or SEEK_END,
 *  respectively. Compared to lseek, this function works with
 *  64bit offsets
 *
 * @param[in]  fd The file descriptor for the file whose position indicator is to be
 * changed
 * @param[in]  offset The relative position indicator
 * @param[out]  result The new position indicator.
 * @param[in]  whence Determines how the offset is to be used.
 * @see
 *
 * @return 0/-1.
 * @return 0 indicates success and -1 indicates error with the errno set to one of
 * following error conditions:
 * @return ENODEV: No such Device
 *
 *******************************************************************************************
 */
int xseek(
    const int fd,
    const xoff_t offset,
    xoff_t * result,
    const unsigned int whence
)
{
    int rc;

    *result = (xoff_t) ( lseek64(fd, (off64_t) offset, (int)whence) );

    if (*result < 0)
    {
        rc = -1;
    }
    else
    {
        rc = 0;
    }

    return rc;
}

/**
 *******************************************************************************************
 *
 * @brief brief The xstat() function retrieves the file system information for a file,specified
 * by a filename.
 *
 * @param[in]  path The null terminated path to a file.
 * @param[out]  fileInfo Pointer to a structure containing the file system information for the file.
 * @see
 *
 * @return 0/-1
 * @return 0 indicates success and -1 indicates error with the errno set to one of
 *      following error conditions:
 * @return EACCESS:Search Permission is denied for  a component of the path prefix.
 * @return EIO:An I/O error occured while reading from or writing to a file system.
 * @return ENODEV:The device that holds the file is no longer avaiable.
 * @return ENODEV:The file size, in bytes or the number of blocks allocated to the file,
 * or the file serial number, cannot be represented correctly in the structure pointed to
 * by fileInfo.
 *
 *******************************************************************************************
 */
int xstat(const char * path, XStoreFileInfo * fileInfo)
{
    int rc;
    struct stat64 stat64_buf;
    rc = stat64(path, &stat64_buf);
    if (rc == 0)
    {
        fileInfo->st_mode    = stat64_buf.st_mode;
        fileInfo->st_uid     = stat64_buf.st_uid;
        fileInfo->st_gid     = stat64_buf.st_gid;
        fileInfo->st_rdev    = stat64_buf.st_rdev;
        fileInfo->st_size    = (xoff_t)stat64_buf.st_size;
        /* glibc defines these values in bits/stat.h header file for Nano seconds granularity support.
        This is causing compilation errors.
        Hence this work around, as we are currently not supporting nano seconds in stat */
#ifdef GLIBC_WORKAROUND
        fileInfo->st_ctim   = stat64_buf.st_ctim;
        fileInfo->st_atim   = stat64_buf.st_atim;
        fileInfo->st_mtim   = stat64_buf.st_mtim;	
#else
        fileInfo->st_ctime   = stat64_buf.st_ctime;
        fileInfo->st_atime   = stat64_buf.st_atime;
        fileInfo->st_mtime   = stat64_buf.st_mtime;	
#endif
        fileInfo->st_blksize = stat64_buf.st_blksize;
        fileInfo->st_blocks  = (blkcnt_t)stat64_buf.st_blocks;
    }
    return (rc);
}

/**
 *******************************************************************************************
 *
 *  @brief brief The xfstat() function gets status information about a specified file
 *  and specified by a file descriptor.
 *
 * @param[in]  fd The descriptor of the file
 * @param[out]  offset Pointer to the structure containing the file system information for the file
 * @see
 *
 * @return 0/-1
 * @return 0 indicates success and -1 indicates error with the errono set to one of
 *      following error conditions:
 * @return EACCESS:Search Permission is denied for  a component of the path prefix.
 * @return EIO:An I/O error occured while reading from or writing to a file system.
 * @return ENODEV:The device that holds the file is no longer avaiable.
 * @return EOVERFLOW:The file size, in bytes or the number of blocks allocated to the file,
 * or the file serial number, cannot be represented correctly in the structure pointed to
 * by fileInfo.
 *
 *******************************************************************************************
 */
int xfstat(const int fd, XStoreFileInfo * fileInfo)
{
    int rc;
    struct stat64 stat64_buf;

    rc = fstat64(fd, &stat64_buf);
    if (rc == 0)
    {
        fileInfo->st_mode    = stat64_buf.st_mode;
        fileInfo->st_uid     = stat64_buf.st_uid;
        fileInfo->st_gid     = stat64_buf.st_gid;
        fileInfo->st_rdev    = stat64_buf.st_rdev;
        fileInfo->st_size    = (xoff_t)stat64_buf.st_size;
        /* glibc defines these values in bits/stat.h header file for Nano seconds granularity support.
        This is causing compilation errors.
        Hence this work around, as we are currently not supporting nano seconds in stat */
#ifdef GLIBC_WORKAROUND
        fileInfo->st_ctim   = stat64_buf.st_ctim;
        fileInfo->st_atim   = stat64_buf.st_atim;
        fileInfo->st_mtim   = stat64_buf.st_mtim;	
#else
        fileInfo->st_ctime   = stat64_buf.st_ctime;
        fileInfo->st_atime   = stat64_buf.st_atime;
        fileInfo->st_mtime   = stat64_buf.st_mtime;	
#endif
        fileInfo->st_blksize = stat64_buf.st_blksize;
        fileInfo->st_blocks  = (blkcnt_t)stat64_buf.st_blocks;
    }
    return (rc);
}

/**
 *******************************************************************************************
 *
 * @brief brief xftruncate() - truncate a file to a specified length.
 * It is capable of manipulating files that are larger than 2 gigabytes
 *
 * @param[in]  fd The file descriptor for the file whose length is to be changed.
 * @param[in]  length The new length of the file.
 * @see
 *
 * @return 0/-1
 * @return 0 indicates success and -1 indicates error with the errono set to one of
 *      following error conditions:
 * @return ENOSPC:There is not enough space on the device to complete the operation.
 * @return ENODEV:The device has been removed
 * @return EIO:An I/O error occured while reading from or writing to a file system.
 *
 *******************************************************************************************
 */
int xftruncate(const int fd, const xoff_t length)
{
    int rc;

    rc = ftruncate64(fd, (off64_t) length);
    return(rc);
}

#endif

