/**
 * @file    utils_dirio.c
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
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 *
 */

/********************************************************************************/
/*** I N C L U D E S *********************************************************/
/********************************************************************************/
/* storage headers */
#ifdef _STORAGE_UTILITIES_DEBUG
#include <stdio.h>
#endif
#if defined(__linux__) || defined(STBS)
#include <nds/xstd.h>
#include <nds/xdirect.h>

/* posix headers */
/*fcntl.h dependency: man page says to define _GNU_SOURCE for O_DIRECT*/
#ifndef _GNU_SOURCE
#define _GNU_SOURCE  /*for O_DIRECT*/
#endif

/*fcntl.h dependency: In many platforms fcntl.h needs __USE_GNU for O_DIRECT*/
#ifndef __USE_GNU
#define __USE_GNU
#endif
/*fcntl.h dependency: x86 linux platforms need __USE_LARGEFILE64 for O_LARGEFILE*/
#ifndef __USE_LARGEFILE64
#define __USE_LARGEFILE64
#endif
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>

#include <sys/types.h>
#include <sys/stat.h>

#ifdef __linux__
#include <linux/version.h>
#ifdef __mips__
#include <asm/cachectl.h>
#include <sys/cachectl.h>
#endif
#endif

/* private include */
#include <utils_priv_int.h>

#define DBUG_ENTER(a)
#define DBUG_RETURN(a) return(a)
#define DBUG_PRINT(a,b)

/********************************************************************************/
/*** E X T E R N *************************************************************/
/********************************************************************************/

/********************************************************************************/
/*** S T A T I C ***************************************************************/
/********************************************************************************/

/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/

/**
 *******************************************************************************************
 *
 * @brief xdirect_open() opens a file for direct I/O access and returns a file descriptor.
 *
 * The file descriptor can be saftely used by Other Operating System Interface
 * functions to refer to that file.The syntax used is similar to that of POSIX open.
 *
 * @param[in] path pathname of the file to be opened
 * @param[in] oflag bitwise-or of file access mode, creation and status flag
 *
 *
 * @return On success,Returns a non-negative integer representing the lowest
 * numbered unused file descriptor.Otherwise the funtion shall return -1 with the
 * errno set to any one of the standard POSIX open() function error codes or one
 * of the following error conditions:
 * @return ENOTSUP:Operation not supported by the implementation.
 *
 *******************************************************************************************
 */
 /* Our xdirect_open() copies the syntax of POSIX open() */
/* Steve Taylor approval for exclusion Tue 03-Feb-09 4:08 PM */
int xdirect_open(const char * path, int oflag, ...) /*lint !e960 */
{
    int fd;
    unsigned int unflag;
    mode_t mode = 0U;
    va_list ap;

	
	display_baseline_version();
    DBUG_ENTER("xdirect_open");


	va_start(ap, oflag);
    mode = va_arg(ap, mode_t);
    va_end(ap);

#ifdef __linux__
    unflag = ((unsigned int )oflag) |((unsigned int)O_LARGEFILE) | ( (unsigned int)STORAGE_O_DIRECT);
    oflag = (int)unflag;
#else
    unflag = ((unsigned int )oflag) | ( (unsigned int)STORAGE_O_DIRECT);
    oflag = (int)unflag;
#endif

    fd = open((char *)path, oflag, mode);

    DBUG_RETURN(fd);
}

/**
 *******************************************************************************************
 *
 * @brief xdirect_close() closes a file that has previously been opened
 * for direct I/O and deallocates the file descriptor.
 *
 * @param[in] fd filedescriptor of a file which has been previously opened
 *
 * @return 0/-1
 * @return Return 0 to indicate success or -1 to indicate an error, with errno set
 * to one of following error conditions:
 * @return EBADF:The fd argument is not a vaild file descriptor.
  *@return EIO:An I/O error occured while reading from or writing to a file system.
 *
 *******************************************************************************************
 */
int xdirect_close(int fd)
{
    DBUG_ENTER("xdirect_close");
    DBUG_RETURN(close(fd));
}

/**
 *******************************************************************************************
 *
 * @brief xdirect_write() writes data to a file that has been previously been opened for direct I/O
 *
 * @param[in] fd filedescriptor of a file which has been previously opened
 * @param[in] buf A pointer to the data which should be written
 * @param[in] nbytes The no of bytes of buf to written to the file
 *
 * @return Upon successful Completion, A non-negative integer indicating the number ot bytes
 * actually written,Otherwise the function shall return -1 to indicate an error, with errno set
 * to one of following error conditions:
 * @return EBADF: The fd argument is not a vaild file descriptor.
 * @return EIO: An I/O error occured while reading from or writing to a file system.
 * @return ENOSPC:There are no free space remaining on the device containing the file.
 *
 *******************************************************************************************
 */
ssize_t xdirect_write ( int fd, const void *buf, size_t nbyte )
{

    DBUG_ENTER("xdirect_write");
	 
#if defined (__linux__) && defined (__mips__ )
	#if (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,21))  
		if (  cacheflush( (char *)buf, (int)nbyte, DCACHE ) ) 
		{
		  DBUG_PRINT("xdirect_write", ("Error in flushing the cache"));
		}
	#endif
#endif
    DBUG_RETURN(write(fd, (char *)buf, nbyte ) );

}

/**
 *******************************************************************************************
 *
 * @brief xdirect_read() reads data from a file that has been previously been
 * opened for direct I/O
 *
 * @param[in] fd filedescriptor of a file which has been previously opened
 * @param[out] buf A pointer to the buffer where data should be updated
 * @param[in] nbytes The no of bytes of buf to be read from a file
 *
 * @return Upon Successful Completion, A non-negative integer indicating the number ot bytes
 * actually read.Otherwise the function shall return -1 to indicate an error, with errno set
 * to one of following error conditions:
 * @return EBADF:The fd argument is not a vaild file descriptor.
 * @return EIO: An I/O error occured while reading from the file system.
 *
 *******************************************************************************************
 */
ssize_t xdirect_read ( int fd, void *buf, size_t nbyte )
{
    DBUG_ENTER("xdirect_read");

#if defined (__linux__) && defined (__mips__ )
	#if (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,21))
		if (  cacheflush( (char *)buf, (int)nbyte, DCACHE ) ) 
		{
		  DBUG_PRINT("xdirect_write", ("Error in flushing the cache"));
		}
	#endif
#endif

    DBUG_RETURN(read(fd, (char *)buf, nbyte ) );

}

#endif
