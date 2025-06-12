/**
 * @file    storage_large_file_handling_bsd.c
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
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

/*******************************************************************************/
/*** S T A T I C *************************************************************/
/*******************************************************************************/

/*******************************************************************************/
/*** P U B L I C  I N T E R F A C E ***************************************/
/*******************************************************************************/

/**
 ******************************************************************************************
 *
 *  @brief brief The xseek function repositions the offset of the file descriptor
 *  fd to offset bytes relative to the beginning of the file,
 *  the current position in the file, or the end of the file,
 *  depending on whether whence is SEEK_SET, SEEK_CUR, or SEEK_END,
 *  respectively.
 *  It works with 32bit-lseek until 64bit-lseek will be supplied.
 *
 * @param fd
 * @param offset
 * @param result
 * @param whence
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
    off_t ret = -1;
    off_t offset32 = 0;

    if (offset.high || ((int32_t)offset.low < 0))
    {
        errno = EOVERFLOW;
        return (-1);
    }

    offset32 = (off_t)offset.low;
    ret = lseek(fd, offset32, whence);

    if (ret == (off_t)-1)
    {
        return (-1);
    }

    *result = (xoff_t)i32_to_xint64_t(0, (uint32_t)ret);
    return (0);
}

/**
 *******************************************************************************************
 *
 *  @brief brief The xstat() function gets status information about a specified file
 *  and places it in the area of memory pointed to by the buf argument.
 *  Compared to xstat, this function works with 64bit offsets.
 *  xstat() works with 32bit-stat() until 64bit_stat() will be supplied.
 *
 * @param *path
 * @param *buf
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xstat(const char * path, XStoreFileInfo * fileInfo)
{
    int ret;
    struct stat statBuf;

    ret = stat(path, &statBuf);
    if (ret == 0)
    {
        fileInfo->st_mode    = statBuf.st_mode;
        fileInfo->st_uid     = statBuf.st_uid;
        fileInfo->st_gid     = statBuf.st_gid;
        fileInfo->st_rdev    = statBuf.st_rdev;
        fileInfo->st_size    = (xoff_t)i32_to_xint64_t(0, (uint32_t)statBuf.st_size);
        fileInfo->st_ctime   = statBuf.st_ctime;
        fileInfo->st_atime   = statBuf.st_atime;
        fileInfo->st_mtime   = statBuf.st_mtime;
        fileInfo->st_blksize = statBuf.st_blksize;
        fileInfo->st_blocks  = statBuf.st_blocks;
    }
    return (ret);
}

/**
 *******************************************************************************************
 *
 *  @brief brief The xfstat() function gets status information about a specified file
 *  and places it in the area of memory pointed to by the buf argument.
 *  Compared to fstat(), this function works with 64bit offsets
 *  xfstat() works with 32bit-fstat() until 64bit_fstat() will be supplied.
 *
 * @param fd
 * @param offset
 * @param result
 * @param whence
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xfstat(const int fd, XStoreFileInfo * fileInfo)
{
    int ret;
    struct stat statBuf;

    ret = fstat(fd, &statBuf);
    if (ret == 0)
    {
        fileInfo->st_mode    = statBuf.st_mode;
        fileInfo->st_uid     = statBuf.st_uid;
        fileInfo->st_gid     = statBuf.st_gid;
        fileInfo->st_rdev    = statBuf.st_rdev;
        fileInfo->st_size    = (xoff_t)i32_to_xint64_t(0, (uint32_t)statBuf.st_size);
        fileInfo->st_ctime   = statBuf.st_ctime;
        fileInfo->st_atime   = statBuf.st_atime;
        fileInfo->st_mtime   = statBuf.st_mtime;
        fileInfo->st_blksize = statBuf.st_blksize;
        fileInfo->st_blocks  = statBuf.st_blocks;
    }
    return (ret);
}

/**
 *******************************************************************************************
 *
 * @brief brief xftruncate() - truncate a file to a specified length
 * it is capable of manipulating files that are larger than 2 gigabytes
 * xftruncate() works with 32bit-ftruncate() until 64bit-ftruncate()
 * will be supplied.
 *
 * @param fd
 * @param length
 * @see
 *
 * @return 0/-1
 *
 *******************************************************************************************
 */
int xftruncate(const int fd, const xoff_t length)
{
    off_t length32 = 0;
    int ret = -1;

    if (length.high || ((int32_t)length.low < 0))
    {
        errno = EOVERFLOW;
        return (-1);
    }

    length32 = (off_t)length.low;
    ret = ftruncate(fd, length32);
    return (ret);
}


