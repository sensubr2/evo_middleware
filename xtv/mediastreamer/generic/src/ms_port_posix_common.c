
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implement the functions in ms_port.h that are 
                           always implemented over POSIX when POSIX
                           is supported.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
 
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <sys/types.h> /* for mkfifo */
#include <sys/stat.h> /* for mkfifo */
#include <sys/time.h> /* for gettimeofday */
#include <string.h>
#include <errno.h>
#include <unistd.h> 
#include <fcntl.h>
#include <sys/mman.h> /* for msync() */

/* project include files */
#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_port.h"
#include "ms_error.h"
#include "ms_common.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_POSIX_COMMON_FILE_ID, \
			"MS_PORT_POSIX_COMMON");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetProcessID(void)
{   
    return getpid();
}

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetTimeInMilli(void)
{
    uint32_t   os_time_in_milli = 0;
#ifdef SET_TIME_IN_KERNEL
    struct  timespec ts;
    int     res;
    res = clock_gettime(CLOCK_MONOTONIC, &ts);
    if (res != -1)
    {
        os_time_in_milli  = ts.tv_sec * 1000UL; 
        os_time_in_milli += ts.tv_nsec / 1000000UL;  
    }
#else   
   /* TODO: remove after the GetTime server is ready */
    struct timeval tv;

    gettimeofday(&tv, 0);
    os_time_in_milli = (uint32_t)((tv.tv_sec*1000) + (tv.tv_usec/1000));
#endif
    return os_time_in_milli;
}

#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetTimeInMicroSecs(void)
{
    uint32_t   os_time_in_micro_sec = 0;
#ifdef SET_TIME_IN_KERNEL
    struct  timespec ts;
    int     res;
    res = clock_gettime(CLOCK_MONOTONIC, &ts);
    if (res != -1)
    {
        os_time_in_micro_sec = ts.tv_sec * 1000000UL;
        os_time_in_micro_sec += ts.tv_nsec / 1000UL;
    }
#else
    struct timeval tv;

    gettimeofday(&tv, 0);
    os_time_in_micro_sec = (uint32_t)((tv.tv_sec*1000000) + (tv.tv_usec));
#endif
    return os_time_in_micro_sec;
}
#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
PUBFUNC int MS_PORT_Poll(struct MS_PORT_POLLFD *ufds, unsigned int nfds, int timeout)
{
    return poll(ufds, nfds, timeout);
}

/*===========================================================================*/
PUBFUNC int MS_PORT_Fsync(int fd)
{
    return fsync(fd);
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeCreate(_out_ int *p_read_fd,
				_out_ int *p_write_fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeCreate");

    int res 	       = -1;
    char file_name[32] = FIFO_NAME;
    MS_STATUS status = MS_STATUS_OK;
    
/* create fifo */
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
    int uniq_id        = 0;    
    while (((res = mkfifo(file_name, S_IRWXU)) < 0) 
	   && (errno == EEXIST))  /* while it fails because of existing file */
    {
	
	uniq_id++;
	/* create new file name */
	sprintf(file_name, "%s%d", FIFO_NAME, uniq_id);
    }
#endif
    if (res < 0)   /* if have an error other than EEXIST */
    {
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }

    *p_read_fd = open(file_name, (unsigned)O_RDONLY | (unsigned)O_NONBLOCK);
    if (*p_read_fd == -1)
    {
	XDEBUG_ERR1_1("fifo open for read failed: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }
    res = fcntl(*p_read_fd, F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
	XDEBUG_ERR1_1("changing fifo read to blocking failed: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }

    *p_write_fd = open(file_name,(unsigned) O_WRONLY |(unsigned) O_NONBLOCK);
    if (*p_write_fd == -1)
    {
	XDEBUG_ERR1_1("fifo open for write failed: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }
    res = fcntl(*p_write_fd, F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
	XDEBUG_ERR1_1("changing fifo write to blocking failed: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }

    /* unlink the file */
    res = unlink(file_name);
    if (res < 0)
    {
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }

XDEBUG_EXIT_POINT:
    if (status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to create pipe");
	MS_ERROR_NfyFatalError(status, "Failed to create pipe");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeClose(_in_ int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeClose");

    int res = close(fd);
    if (res < 0)
    {
	XDEBUG_ERR1_2("close file descriptor %d  failed: %s", fd, MS_PORT_ErrnumToString(errno));
	MS_ASSERT_ZERO("Failed to close pipe");
	/* TODO: Should we raise fatal error here as well */
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "Failed to close pipe");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeRead(_in_  int       read_fd,
			      _in_  void     *p_buffer,
			      _in_  uint32_t  number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeRead");    

    XLONG amount_read;
    MS_STATUS ms_status = MS_STATUS_OK;

    amount_read = read(read_fd, p_buffer, number_of_bytes);
    if (amount_read < 0)
    {
	XDEBUG_ERR1_1("failed to read from pipe: %s", MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    
    if (amount_read != (XLONG) number_of_bytes)
    {
	MS_ASSERT_ZERO("failed to read all data from pipe");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "failed to read from a pipe");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeWrite(_in_  int    		 write_fd,
			       _in_  const  void   	*p_buffer,
			       _in_  uint32_t 		 number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeWrite");

    MS_STATUS ms_status = MS_STATUS_OK; 
    XLONG amount_written;

    amount_written = write(write_fd, p_buffer, number_of_bytes);
    if (amount_written < 0)
    {		
	XDEBUG_ERR1_2("failed to write to pipe fd %d: %s", write_fd,MS_PORT_ErrnumToString(errno));
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    
    if (amount_written != (XLONG) number_of_bytes)
    {
	MS_ASSERT_ZERO("failed to write all data to pipe");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "failed to write to a pipe");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_SetOption(_in_ XLONG handle, _in_ XLONG flags)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_SetOption");

    XLONG current_flags;
    MS_STATUS status = MS_STATUS_OK;

    if ( (current_flags = fcntl(handle, F_GETFL, 0)) < 0)
    {
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }
    current_flags = (unsigned) flags | (unsigned)current_flags;
    if (fcntl(handle, F_SETFL, current_flags) < 0)
    {
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }
XDEBUG_EXIT_POINT:
    if (status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(status,
			       "filed to set option on file descriptor");
    }
}

/*===========================================================================*/
#ifdef ENABLE_LP64_SUPPORT
PUBFUNC void MS_PORT_MemSync(_in_ void *start, _in_ uintptr_t length)
#else
PUBFUNC void MS_PORT_MemSync(_in_ void *start, _in_ XULONG length)
#endif /* ENABLE_LP64_SUPPORT */
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_MemSync");

    MS_STATUS status = MS_STATUS_OK;

    /* TODO: uncomment these lines, when we're convinced that msync is
       harmless. check if the MS_SYNC flag doesn't pose a problem to our
       'super fast' event manager thread */
    if (msync(start, (size_t)length, MS_SYNC) != 0)
    {
	XDEBUG_ERR1_3("msync start = %p, length = %lu, returned error %s",
		      start, length, MS_PORT_ErrnumToString(errno));
	XERR_RAISE(status, MS_STATUS_OS_ERROR);
    }
XDEBUG_EXIT_POINT:
    if (status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(status,
			       "filed to sync memroy");
    }    
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
PUBFUNC char *MS_PORT_ErrnumToString(int errnum)
{
#ifndef _SC_PAGE_SIZE
    return strerror(errnum);
#else
    static char err_msg[256];

    if (strerror_r(errnum, err_msg, 256) != 0)
    {
        strcpy(err_msg, "Could not convert errno.");
    }
    return err_msg;
#endif
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*===========================================================================*/
PUBFUNC unsigned long MS_PORT_GetPageSize(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetPageSize");
    long page_size = 0;

#ifndef _SC_PAGE_SIZE
    /* if there is no _SC_PAGE_SIZE defined, there is also 
       no sysconf defined.
       @todo not sure what is PAGESIZE. was taken from old
       define in ms_utils.h */
    XDEBUG_WARN1_1("Wired, _SC_PAGE_SIZE is not defined! using PAGESIZE=%d.",
		   PAGESIZE);
    page_size = (unsigned long)PAGESIZE;

#else /* _SC_PAGE_SIZE */
    
    page_size = sysconf((int)_SC_PAGE_SIZE);
    
    if (page_size < 0)
    {
	page_size = 1;
	XDEBUG_ERR1_1("Failed to get page size from sysconf, page_size=%d.", 
		      page_size);
	MS_ASSERT_ZERO("Failed to get page size from sysconf");
    }

#endif /* _SC_PAGE_SIZE */

    return (unsigned long)page_size;
}

/*===========================================================================*/
PUBFUNC XULONG MS_PORT_GetMaxOsMessageSize(void)
{
    return (XULONG)(4*1024); /* at posix platforms the pipe (mkfifo) is 4KB */
}
