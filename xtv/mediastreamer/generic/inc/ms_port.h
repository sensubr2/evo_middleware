/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Porting layer header file

  NOTE: All functions is this layer return void.
        If an error occurs it will be raised via MS_FRONT_NfyFatalError().

  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef MS_PORT_H
#define MS_PORT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>    /* for MS_PRINT to printf */
#include <time.h>    /* for timespec structure*/

/* project include files */
#include "ms_types.h"

#ifdef POSIX_AND_CDI
#include "ms_port_posix.h"
#include "common.h"        /* CDI header file, required for NDS_MAX_DEV_LENGTH */
#else
#include "xtvtypes.h"
#ifndef XTVSER_CONFIG_OS_VXWORKS 
#include <stdint.h>
#endif
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* definition of the thread entry function */
typedef void *(*MS_PORT_THREAD_START_FUNC)(void *p_arg);

/* illegal thread handle */
#define MS_PORT_ILLEGAL_THREAD_HANDLE 0xFFFFFFFF

typedef enum
{
    E_MS_PORT_THREAD_TYPE_INVALID,
    E_MS_PORT_THREAD_TYPE_EVENT_MGR,
    E_MS_PORT_THREAD_TYPE_FS_WT,
    E_MS_PORT_THREAD_TYPE_DEV_RES_WT,
    E_MS_PORT_THREAD_TYPE_CDI_WT,
    E_MS_PORT_THREAD_TYPE_MDI_WT,
    E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT,
    E_MS_PORT_THREAD_TYPE_RANGE_WT,
    E_MS_PORT_THREAD_TYPE_CLIENT_NFY,
    E_MS_PORT_THREAD_TYPE_NETWORK,
    E_MS_PORT_THREAD_TYPE_GENERAL,
    E_MS_PORT_THREAD_TYPE_AVCU_WT,
    E_MS_PORT_THREAD_TYPE_DECODER_WRITER,
    E_MS_PORT_THREAD_TYPE_ABR_WT,
    E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT,
    E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT,
    E_MS_PORT_THREAD_TYPE_DLI_WT,
    E_MS_PORT_THREAD_TYPE_DRM_WT,
#ifdef SYSTEM_TYPE_MOR_CDI
    E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT,
#endif /*SYSTEM_TYPE_MOR_CDI*/
    E_MS_PORT_THREAD_TYPE_LAST
} MS_PORT_THREAD_TYPE;


PUBFUNC void MS_PORT_CreateRecursiveMutex (_out_ void ** recMutex);

PUBFUNC void MS_PORT_DestroyRecursiveMutex (_in_ void * recMutex);

PUBFUNC void MS_PORT_AcquireRecursiveMutex(_in_ void  *recMutex );

PUBFUNC void MS_PORT_ReleaseRecursiveMutex(_in_ void  *recMutex);

/* forward declaration needed for MS_PORT_Poll */
struct pollfd;

#define MS_PORT_O_NONBLOCK  O_NONBLOCK
#define MS_PORT_O_NDELAY    O_NONBLOCK

#if ((XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) && defined(MS_PRINTF_ENABLED))
#ifdef DRIVERS_API_HPK
#define MS_PRINT(msg) o_printf msg
#else  /* HDI or CDI */
#define MS_PRINT(msg) printf msg
#endif
#else  /* no debug */
#define MS_PRINT(msg)
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE && MS_PRINTF_ENABLED */

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_Init(void);
/*!<
  \Description: Init the MS_PORT module
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_CreateThread (
    const char                *p_thread_name,
    MS_PORT_THREAD_START_FUNC  thread_start_func,
    MS_PORT_THREAD_TYPE        thread_type,
    XBOOL                      create_msg_q,
    uint32_t                  *p_message_q_handle);
/*!<
  \Description: Creates a thread with a message queue.
  \Parameters:
  \- p_thread_name : Name of the thread.
  \- thread_start_func : Start function of the newly created thread.
  \- thread_type : Type of the thread. This defines the priority and the stack
  size that the thread will have.
  \- create_msg_q : True if the thread should have message queue. If this flag
                    is set to true, MS_PORT_SendMessage and MS_PORT_GetMessage
		    can later be called with the handle of the thread.
  \- p_message_q_handle : will store the message q handle for sending and
  receiving messages to and from the thread's message queue if message q was
  created, it is ignored otherwise.
\*===========================================================================*/

/**
 * @brief destruct the threads  message q.
 *
 * @param message_q_handle
 */
PUBFUNC void MS_PORT_DestructMsgQ(uint32_t   message_q_handle);

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetProcessID(void);
/*!<
  \Description: Returns the process id
  Note: This is mainly used for debugging purposes
  \Parameters:
  \Returns: Returns the process id of the current process
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetThreadID(void);
/*!<
  \Description: Returns the thread id of the current thread.
  Note: This is probably a diffrent value than the thread handle.
  \Parameters:
  \Returns: Returns the thread id of the current thread.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_SendMessage (uint32_t  message_q_handle,
				  void     *p_msg,
				  uint32_t  msg_size);
/*!<
  \Description: Sends message to the thread defined by thread_handle
  \Parameters:
  \- message_q_handle : handle of the thread's message queue
  \- p_msg : pointer to data to send
  \- msg_size : number of bytes to send
  \Prerequisites: The thread was created with a message queue.
                  See MS_PORT_CreateThread for more details
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_GetMessage(uint32_t  message_q_handle,
				void     *p_msg,
				uint32_t  msg_size);
/*!<
  \Description: Receives a message sent to the thread defined by message_q_handle.
  \Parameters:
  \- message_q_handle : Handle to the thread's message queue.
  \- p_msg : Pointer to the buffer to which the data will be read.
  \- msg_size : the amount of bytes that should be read.
  \Prerequisites: The thread was created with a message queue.
                  See MS_PORT_CreateThread for more details
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetTimeInMilli(void);
/*!<
  \Description: Returns the system time in milliseconds.
  \Parameters:
  \Returns: the system time in milliseconds.
  \*===========================================================================*/

#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetTimeInMicroSecs(void);
/*!<
  \Description: Returns the system time in micro seconds.
  \Parameters:
  \Returns: the system time in micro seconds.
  \*===========================================================================*/
#endif /* ENABLE_DYNAMIC */

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeCreate(_out_ int *p_read_fd,
				_out_ int *p_write_fd);
/*!<
  \Description: Creates an unamed pipe and returns handle (file descriptor) to the
  read and write ends of the pipe.
  \Parameters:
  \- p_read_fd : Handle (file descriptor) to the read end of the pipe.
  Data can only be read from the pipe using this handle.
  \- p_read_fd : Handle (file descriptor) to the write end of the pipe.
  Data can only be written to the pipe using this handle.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeClose(_in_ int fd);
/*!<
  \Description: Closes one end of a previous created pipe
  \Parameters:
  \- p_handle : handle to the read or write end of the pipe.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeRead(_in_  int       read_fd,
			      _in_  void     *p_buffer,
			      _in_  uint32_t  number_of_bytes);
/*!<
  \Description: Reads from the pipe to the given amount of bytes to the given
  buffer. Calling the function may block until the requested amount of bytes
  are available.
  \Parameters:
  \- p_read_handle : Handle to the read end of the pipe.
  \- p_buffer : Pointer to the buffer to which the data will be read.
  \- number_of_bytes : the number of bytes that should be read.
  \Returns:
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeWrite(_in_  int          write_fd,
			       _in_  const void   *p_buffer,
			       _in_  uint32_t      number_of_bytes);
/*!<
  \Description: Writes up to the given number of bytes from the buffer into the pipe.
  Calling the function may block until the requested amount of bytes
  are written.
  \Parameters:
  \- p_write_handle : Handle to the write end of the pipe.
  \- p_buffer : Pointer to the buffer from which the data is written.
  \- number_of_bytes : the amount of bytes that should be written.
  NOTE: If an error occurs it will not be signaled in this function, instead
  a general error will be raised via MS_FRONT_NfyFatalError().
  \Returns:
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_SetOption(_in_ XLONG handle, _in_ XLONG flags);
/*!<
  \Description: Adds the given option flags to the current option
  flags for this handle (file descriptor)
  This can be used to set the handle to non-blocking,
  by calling this function with flags == MS_PORT_O_NONBLOCK
  \Parameters:
  \- handle : handle to the open pipe
  \- flags : the flags which should be added to the current options flags
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
#ifdef ENABLE_LP64_SUPPORT
PUBFUNC void MS_PORT_MemSync(_in_ void *start, uintptr_t length);
#else
PUBFUNC void MS_PORT_MemSync(_in_ void *start, XULONG length);
#endif /* ENABLE_LP64_SUPPORT */
/*!<
  \Description: flushes  changes  made  to the in-core copy of a file that was
  mapped into memory using mmap(2) back to disk. Without use  of  this
  call  there is no guarantee that changes are written back before mun-
  map(2) is called.
  \Parameters:
  \- start : Start address of the memory to sync.
  \- length : number of bytes to sync.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_CreateSemaphore(void **sem_handle,
				     int  init_val);
/*!<
  \Description: create a semaphore.
  \Parameters:
  \- sem_handle : pointer to the created semaphore
  \- init_val : Initial value of the semaphore. 0 to create the semaphore
                locked.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_DestroySemaphore(void *sem_handle);
/*!<
  \Description: Destory a semaphore.
  \Parameters:
  \- sem_handle : pointer to the semaphore
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_AcquireSemaphore(void *sem_handle);
/*!<
  \Description: request semaphore.
  \Parameters:
  \- sem_handle : pointer to the semaphore
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_ReleaseSemaphore(void *sem_handle);
/*!<
  \Description: release semaphore.
  \Parameters:
  \- sem_handle : pointer to the semaphore
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_AcquireSemaphoreWithTimeout(void *sem_handle,
						      const struct timespec *ts);
/*!<
  \Description: take semaphore with timeout.
  \Parameters:
  \- sem_handle : pointer to the semaphore
  \- timeout : timeout in miliseconds.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_Recursive_Mutext_Init(void);
/*!<
  \Description: initialize a recursive mutex
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC int MS_PORT_Poll(struct pollfd *ufds, unsigned int nfds, int timeout);
/*!<
  \Description: wait for some events on file descriptors. see poll man page.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC int MS_PORT_Fsync(int fd);
/*!<
  \Description:  synchronize a file. see fsync man page
  \Returns: On success, zero is returned.  On error, -1 is returned
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char *MS_PORT_ErrnumToString(int errnum);
/*!<
  \Description: returns a string representing errno using the thread safe
                strerror_r function.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_JoinThreads(void);
/*!<
  \Description: Request to join all joinable threads (when applicable), in order
  to free all resources used by them.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC unsigned long MS_PORT_GetPageSize(void);
/*!<
  \Description: Get platform system page size
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC XULONG MS_PORT_GetMaxOsMessageSize(void);
/*!<
  \Description: Get max message size allowed by OS
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_Term(void);
/*!<
  \Description: Terminate the MS_PORT module
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC const char *MS_PORT_GetThreadName(_in_ MS_PORT_THREAD_TYPE 	 thread_type);
/*!<
  \Description: Gets the name of the thread
  \Parameters:
  \- thread_type : Type of the thread (event manager, fs worker thread, etc.)
  \*===========================================================================*/

#endif /* MS_PORT_H */


