/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: CDI simulator header file

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef CDI_SIM_H
#define CDI_SIM_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#include <fcntl.h>     /* for flags 
			  values definition (used in open) */
#include <sys/types.h> /* for off_t and size_t 
			  types definition (used in mmap) */
#include <sys/mman.h>  /* for prot and flags 
			  values definition (used in mmap) */

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
int CDI_SIM_Init(void);
/*!<
  \Description: Initialize the CDI simulator
  \Temporal Properties: Synchronous, Long
  \Returns: 0 on success, -1 on failure
\*===========================================================================*/

/*TODO: I don't remember - why we need this one?????*/
/*===========================================================================*/
int CDI_SIM_Configure(void);
/*!<
  \Description: Configure the CDI simulator
  \Temporal Properties: Synchronous, Long
  \Returns: 0 on success, -1 on failure
\*===========================================================================*/

/*TDOO: implemented by open(pipe_fd) for a CDI device*/
/*===========================================================================*/
int CDI_SIM_Open(const char *pathname,
		 int flags);
/*!<
  \Description: Simulates the CDI open() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- pathname: path name of the device to open 
    \- flags: open mode flags (O_RDONLY, O_WRONLY, O_RDWR, etc.)
  \Returns: file descriptor of the opened device on success, -1 on failure
\*===========================================================================*/

/*TODO: implemented by close(pipe_fd)*/
/*===========================================================================*/
int CDI_SIM_Close(int fd);
/*!<
  \Description: Simulates the CDI close() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- fd: file descriptor of the device to close
  \Returns: 0 on success, -1 on failure
\*===========================================================================*/

/*TODO: implemented by calling an CDI_SIM_ioctl directly using each device's 
 FSM*/
/*===========================================================================*/
int CDI_SIM_Ioctl(int fd,
		  int request,
		  .../* param */);
/*!<
  \Description: Simulates the CDI ioctl() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- fd: device file descriptor
    \- request: DEVICE_IOCTL_COMMAND
  \Returns: 0 on success, -1 on failure
\*===========================================================================*/

/*TODO: currently I decided to replace the CDI calls in the cdi proxy stub
instead simulating the cdi proxy */
/* /\*===========================================================================*\/ */
/* int CDI_SIM_iCDIP_open(const char *pathname, */
/* 		       int flags); */
/* /\*!< */
/*   \Description: Simulates the CDI proxy iCDIP_open() function  */
/*   \Temporal Properties: Synchronous, Long */
/*   \Parameters: */
/*     \- pathname: path name of the device to open  */
/*     \- flags: open mode flags (O_RDONLY, O_WRONLY, O_RDWR, etc.) */
/*   \Returns: file descriptor of the opened device on success, -1 on failure */
/* \*===========================================================================*\/ */

/* /\*===========================================================================*\/ */
/* int CDI_SIM_iCDIP_close(int fd); */
/* /\*!< */
/*   \Description: Simulates the CDI proxy iCDIP_close() function  */
/*   \Temporal Properties: Synchronous, Long */
/*   \Parameters: */
/*     \- fd: file descriptor of the device to close */
/*   \Returns: 0 on success, -1 on failure */
/* \*===========================================================================*\/ */

/* /\*===========================================================================*\/ */
/* int CDI_SIM_iCDIP_ioctl_wait(int fd, */
/* 			      int request, */
/* 			      .../\* param *\/); */
/* /\*!< */
/*   \Description: Simulates the CDI proxy iCDIP_ioctl_wait() function  */
/*   \Temporal Properties: Synchronous, Long */
/*   \Parameters: */
/*     \- fd: device file descriptor */
/*     \- request: DEVICE_IOCTL_COMMAND */
/*   \Returns: 0 on success, -1 on failure */
/* \*===========================================================================*\/ */

/*TODO: implemented by malloc(pipe_fd)*/
/*===========================================================================*/
void *CDI_SIM_Mmap(void *addr,
		   size_t len,
		   int prot,
		   int flags,
		   int fd,
		   off_t off);
/*!<
  \Description: Simulates the CDI mmap() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- addr: process address to try and create the mapping to.
             this value must be NULL
    \- len: length in bytes of data space to create mapping for
    \- prot: desired memory protection flags.             
             bitwise-inclusive OR of:
             PROT_READ - data can be read
	     PROT_WRITE - data can be written
	     PROT_EXEC - data can be executed
	     PROT_NONE - data cannot be accessed

	     to keep non-MMU compatibility, this field must be a
	     combination of PROT_READ | PROTE_WRITE
    \- flags: mapping mode flags.
              can only be MAP_SHARED - changes are shared
    \- fd: device instance file descriptor, as returned by open().
    \- off: offset from start of device memory for beginning of mapping.
            this value must be zero
  \Returns: memory pointer on success, MAP_FAILED on failure
\*===========================================================================*/

/*TODO: implemented by free(pipe_fd)*/
/*===========================================================================*/
int CDI_SIM_Munmap(void *addr, 
		   size_t len);
/*!<
  \Description: Simulates the CDI munmap() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- addr: start address of adress-space to be unmapped
    \- len: length in bytes of data space to unmap
  \Returns: 0 on success, -1 on failure
\*===========================================================================*/


/*TODO: wrap the posix poll() with CDI_SIM_poll and converting 
POLLPRI to POLLIN inside wrapper.
This convertion is needed because we are going to simulate CDI device using 
pipes who create only POLLIN event when we'll write the event enum into them.
Moreover, we'll need to read this event enum from the pipe to free the poll
within the ioctl(GET_EVENT) implementation.*/
/*===========================================================================*/
int CDI_SIM_Poll(struct pollfd fds[], 
		 nfds_t nfds, 
		 int timeout);
/*!<
  \Description: Simulates the CDI poll() function 
  \Temporal Properties: Synchronous, Long
  \Parameters:
    \- fds: array of file descriptors to be examined and the events of 
            interest for each file descriptor.
	    the array's members are pollfd structures within which fd
	    specifies an open file descriptor and events (requested events)
	    and revents (returned events) are bitmasks constructed by 
	    bitwise-inclusive OR of:
	    POLLIN - data other than high-priority data may be read without 
	             blocking (i.e. there is data to read).
		     Supports the CDI read() system call.
	    POLLOUT - normal data may be written without blocking
	              (i.e. writing now will not block).
		      Supports the CDI write() system call.
	    POLLPRI - high-priority data may be read without blocking
	              (i.e. there is urgent data to read).
		      Supports the CDI ioctl(DEVICE_GET_EVENTS) system call.
	    POLLNVAL - the specified fd value is invalid
	               (i.e. invalid request: fd not opened). 
	               this flag is only valid in the revents member;
		       it shall ignored in the events member
    \- nfds: number of pollfd structures in the fds array
    \- timeout: if none of the defined events have occurred on any selected
                file descriptor, poll() shall wait at least timeout 
		milliseconds for an event to occur on any of the selected 
		file descriptors. 
		if the value of timeout is 0, poll() shall retuxrn immediately.
		if the value of timeout is -1, poll() shall block until a 
		requested event occurs or until the call is interrupted.
  \Returns: non-negative value on success, -1 on failure.
            a positive value indicates the total number of file descriptors
	    that have been selected (that is, file descriptors for which the
	    revents member is non-zero). 
	    a value of 0 indicates that the call timed out and no file 
	    descriptors have been selected
\*===========================================================================*/

/*TODO: sockets which enable us to control bitrate of stream flow will be 
simulated using an application which use regular socket API and control
the bitrate of the streaming as requested*/

#endif  /* CDI_SIM_H */
