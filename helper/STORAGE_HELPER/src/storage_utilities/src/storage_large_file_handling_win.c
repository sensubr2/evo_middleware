/**
 * @file    storage_large_file_handling_win.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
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

#include <nds/xstd.h>
#include <nds/xstore.h>
#include <nds/xlarge.h>
#include <private/private_xstd.h>
#include <fcntl.h>
#include <unistd.h>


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
 * @param[in]  fd The file descriptor for the file whose position indicator is to be changed
 * @param[in]  offset The relative position indicator
 * @param[out]  result The new position indicator.
 * @param[in]  whence determines how the offset is to be used.
 * @see
 *
 * @return 0/-1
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
    int ret;

    ret = stbs_xseek((unsigned int)fd, offset, result, whence);
    return (ret);
}

/**
 *******************************************************************************************
 *
 *  @brief brief The xstat() function gets status information about a specified file
 *  and places it in the area of memory pointed to by the buf argument.
 *  This function works with 64bit offsets
 *
 * @param[in]  path The null terminated path to a file.
 * @param[out]  fileInfo Pointer to a structure containing the file system information for the file.
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xstat(const char * path, XStoreFileInfo * fileInfo)
{
    int ret;
    struct xstat stat64_buf;

    ret = stbs_xstat(path, &stat64_buf);
    if (ret == 0)
    {
        fileInfo->st_mode    = stat64_buf.st_mode;
        fileInfo->st_uid     = stat64_buf.st_uid;
        fileInfo->st_gid     = stat64_buf.st_gid;
        fileInfo->st_rdev    = stat64_buf.st_rdev;
        fileInfo->st_size    = stat64_buf.st_size;
#if 0
        fileInfo->st_ctime   = stat64_buf.st_ctime;
        fileInfo->st_atime   = stat64_buf.st_atime;
#else
        fileInfo->st_ctime   = stat64_buf.ignore_9;
        fileInfo->st_atime   = stat64_buf.ignore_5;
#endif
        fileInfo->st_mtime   = stat64_buf.st_mtime;
        fileInfo->st_blksize = stat64_buf.st_blksize;
        fileInfo->st_blocks  = stat64_buf.st_blocks;
    }
    return (ret);
}

/**
 *******************************************************************************************
 *
 *  @brief brief The xfstat() function gets status information about a specified file
 *  and places it in the area of memory pointed to by the buf argument.
 *  Compared to fstat(), this function works with 64bit offsets.
 *
 * @param[in]  fd The descriptor of the file
 * @param[out]  offset Pointer to the structure containing the file system information for the file
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xfstat(const int fd, XStoreFileInfo * fileInfo)
{
    int ret;
    struct xstat stat64_buf;

    ret = stbs_xfstat(fd, &stat64_buf);
    if (ret == 0)
    {
        fileInfo->st_mode    = stat64_buf.st_mode;
        fileInfo->st_uid     = stat64_buf.st_uid;
        fileInfo->st_gid     = stat64_buf.st_gid;
        fileInfo->st_rdev    = stat64_buf.st_rdev;
        fileInfo->st_size    = stat64_buf.st_size;
#if 0
        fileInfo->st_ctime   = stat64_buf.st_ctime;
        fileInfo->st_atime   = stat64_buf.st_atime;
#else
        fileInfo->st_ctime   = stat64_buf.ignore_9;
        fileInfo->st_atime   = stat64_buf.ignore_5;
#endif
        fileInfo->st_mtime   = stat64_buf.st_mtime;
        fileInfo->st_blksize = stat64_buf.st_blksize;
        fileInfo->st_blocks  = stat64_buf.st_blocks;
    }
    return (ret);
}

/**
 *******************************************************************************************
 *
 * @brief brief xftruncate() - truncate a file to a specified length.
 * It is capable of manipulating files that are larger than 2 gigabytes.
 *
 * @param[in]  fd The file descriptor for the file whose length is to be changed.
 * @param[in]  length The new length of the file.
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xftruncate(const int fd, const xoff_t length)
{
    int ret;

    ret = stbs_xftruncate(fd, length);
    return (ret);
}


