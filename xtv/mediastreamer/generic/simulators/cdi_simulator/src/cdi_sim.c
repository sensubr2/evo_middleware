/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ============================================================================
  \Implementation details: CDI simulator implementation.

  ============================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xdebug.h"         /* for debug messages */
#include "ms_port.h"        /* for pipe use */
#include "common.h"         /* for using 'NDS_MAX_DEV_LENGTH' */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define AUDIO_DECODER_FIXED_FD 0

typedef struct _CDI_DEVICE
{
    char dev_name[NDS_MAX_DEV_LENGTH];
    int read_fd;
    int write_fd; /* relevant ONLY for polled devices */ 
    void* mmaped_buffer; /* relevant ONLY for mmaped devices */
} CDI_DEVICE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

CDI_DEVICE ChunkInput;
CDI_DEVICE VideoDecoder;
CDI_DEVICE AudioDecoder;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC int CDI_Sim_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_Sim_Init");

    MS_STATUS stat = MS_STATUS_OK;
    int res = 0; /* return success */

    /* initialize simulated CDI devices */
    
    /* Chunk Input Device */
    ChunkInput.read_fd = -1;
    ChunkInput.write_fd = -1;
    ChunkInput.mmaped_buffer = 0;
    strcpy(ChunkInput.dev_name, "/dev/nds/demux0/chunkinput0");
    stat = MS_PORT_PipeCreate(
               &ChunkInput.read_fd,
               &ChunkInput.write_fd);
    XERR_AB(stat == MS_STATUS_OK);

    /* Video Decoder Device */
    VideoDecoder.read_fd = -1;
    VideoDecoder.write_fd = -1;
    VideoDecoder.mmaped_buffer = 0;
    strcpy(VideoDecoder.dev_name, "/dev/nds/videodecoder0");
    stat = MS_PORT_PipeCreate(
               &VideoDecoder.read_fd,
               &VideoDecoder.write_fd);
    XERR_AB(stat == MS_STATUS_OK);

    /* Audio Decoder Device */
    AudioDecoder.read_fd = AUDIO_DECODER_FIXED_FD;/* device is not polled =>
						     given a fixed fd */
    AudioDecoder.write_fd = -1;
    AudioDecoder.mmaped_buffer = 0;
    strcpy(AudioDecoder.dev_name, "/dev/nds/audiodecoder0");   

XDEBUG_EXIT_POINT:
    if(stat != MS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Pipe creation failed - could not initialize CDI simulator");
	res = -1; /* return failure */
    }
    else
    {
	XDEBUG_TRACE3_0("CDI simulator initiated");
    }    
    return res;
}

/*===========================================================================*/
int CDI_SIM_Configure(void)
{
    return 0;
}

/*TDOO: implemented by open(pipe_fd) for a CDI device*/
/*===========================================================================*/
int CDI_SIM_Open(const char *pathname,
		 int flags)
{
    XDEBUG_DEFINE_FUNC_INFO("CDI_Sim_Open");

    int fd = -1; /* return failure */

    if(strcmp(pathname, ChunkInput.dev_name) == 0)
    {
	fd = ChunkInput.read_fd;
	XDEBUG_TRACE3_0("Simulated chunk input CDI device opened");
    }    
    else if(strcmp(pathname, VideoDecoder.dev_name) == 0)
    {
	fd = VideoDecoder.read_fd;
	XDEBUG_TRACE3_0("Simulated video decoder CDI device opened");
    }
    else if(strcmp(pathname, AudioDecoder.dev_name) == 0)
    {
	fd = AudioDecoder.read_fd;
	XDEBUG_TRACE3_0("Simulated audio decoder CDI device opened");
    }    
    XDEBUG_ASSERT(fd != -1);
    return fd;
}

/*TODO: implemented by close(pipe_fd)*/
/*===========================================================================*/
int CDI_SIM_Close(int fd)
{
}

/*TODO: implemented by calling an CDI_SIM_ioctl directly using each device's 
 FSM*/
/*===========================================================================*/
int CDI_SIM_Ioctl(int fd,
		  int request,
		  .../* param */)

/*TODO: implemented by malloc(pipe_fd)*/
/*===========================================================================*/
void *CDI_SIM_Mmap(void *addr,
		   size_t len,
		   int prot,
		   int flags,
		   int fd,
		   off_t off)

/*TODO: implemented by free(pipe_fd)*/
/*===========================================================================*/
int CDI_SIM_Munmap(void *addr, 
		   size_t len)

/*TODO: wrap the posix poll() with CDI_SIM_poll and converting 
POLLPRI to POLLIN inside wrapper.
This convertion is needed because we are going to simulate CDI device using 
pipes who create only POLLIN event when we'll write the event enum into them.
Moreover, we'll need to read this event enum from the pipe to free the poll
within the ioctl(GET_EVENT) implementation.*/
/*===========================================================================*/
int CDI_SIM_Poll(struct pollfd fds[], 
		 nfds_t nfds, 
		 int timeout)
