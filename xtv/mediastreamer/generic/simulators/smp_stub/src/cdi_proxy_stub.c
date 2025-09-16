/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  This file is a very simple implementation of CDI proxy. The first time iCDIP_open()
  is called on a device, it is opened and the file descriptor is saved.
  Subsequent calls to iCDIP_open() the same device, return the saved file descriptor
  and increment a reference count. iCDIP_close() does exactly the oppisite.
  NOTE: This module does not synchronize calls between multiple clients (no semaphore
  is taken), it assumes two clients won't access this module concurrently.

  ===========================================================================
\*****************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#ifndef STBS
#include <sys/ioctl.h>
#else
#include <stropts.h>
#endif
#include "ioctl_debug.h"
#include "cdi_proxy_stub.h"

/* #include "xtvtypes.h" */

/* project include files */


/******************************************************************************\
  \Definitions
\******************************************************************************/
#define MODULE_VER  "1.1"
#define MODULE_NAME "CDI 2.0 cdiproxy"

#define VIDEO_DECODER_ENTRY	"/dev/nds/videodecoder%d"
#define AUDIO_DECODER_ENTRY  	"/dev/nds/audiodecoder%d"
#define CLOCK_SYNC_ENTRY 	"/dev/nds/clocksync%d"
#define DEMUX_REMUX_ENTRY       "/dev/nds/demux0/remux%d"

#define NUM_VIDEO_DECODERS 	(2)
#define NUM_AUDIO_DECODERS 	(2)
#define NUM_CLOCK_SYNCS 	(2)
#define NUM_REMUXES 		(2)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

typedef struct _CDI_PROXY_DEVICEY_ENTRY
{
    int fd;
    int count;
} CDI_PROXY_DEVICEY_ENTRY;


static CDI_PROXY_DEVICEY_ENTRY *videoDecoderHandleList;
static CDI_PROXY_DEVICEY_ENTRY *audioDecoderHandleList;
static CDI_PROXY_DEVICEY_ENTRY *clockSyncHandleList;
static CDI_PROXY_DEVICEY_ENTRY *demuxRemuxHandleList;
static CDI_PROXY_DEVICEY_ENTRY *FindDeviceEntry(int fd);

/*============================================================================*/
int CDI_PROXY_STUB_Init(void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	int handleIndex;
	/* alocate memory for videoDecoderHandleList */
	videoDecoderHandleList = calloc(sizeof(CDI_PROXY_DEVICEY_ENTRY),
					NUM_VIDEO_DECODERS);
	if (!videoDecoderHandleList)
	{
		return -1;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < NUM_VIDEO_DECODERS; handleIndex++)
	{
		videoDecoderHandleList[handleIndex].fd = -1;
	}
	/* alocate memory for audioDecoderHandleList */
	audioDecoderHandleList = calloc(sizeof(CDI_PROXY_DEVICEY_ENTRY),
					NUM_AUDIO_DECODERS);
	if (!audioDecoderHandleList)
	{
		return -1;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < NUM_AUDIO_DECODERS; handleIndex++)
	{
		audioDecoderHandleList[handleIndex].fd = -1;
	}
	/* alocate memory for clockSyncHandleList */
	clockSyncHandleList = calloc(sizeof(CDI_PROXY_DEVICEY_ENTRY),
				     NUM_CLOCK_SYNCS);
	if (!clockSyncHandleList)
	{
		return -1;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < NUM_CLOCK_SYNCS; handleIndex++)
	{
		clockSyncHandleList[handleIndex].fd = -1;
	}
	/* alocate memory for demuxRemuxHandleList */
	demuxRemuxHandleList = calloc(sizeof(CDI_PROXY_DEVICEY_ENTRY),
				      NUM_REMUXES);
	if (!demuxRemuxHandleList)
	{
		return -1;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < NUM_REMUXES; handleIndex++)
	{
		demuxRemuxHandleList[handleIndex].fd = -1;
	}
	
	return 0;
}


void CDI_PROXY_STUB_Term(void)
{
    free(videoDecoderHandleList);
    free(audioDecoderHandleList);
    free(clockSyncHandleList);
    free(demuxRemuxHandleList);
}


/*============================================================================*/
int CDI_PROXY_STUB_Open(const char *name, int mode)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	int deviceId;
	CDI_PROXY_DEVICEY_ENTRY *p_device_entry;
	
	
	if (strstr(name, "videodecoder"))
	{
		sscanf(name, VIDEO_DECODER_ENTRY, &deviceId);
		p_device_entry = &videoDecoderHandleList[deviceId];
	}
	else if (strstr(name, "audiodecoder"))
	{
		sscanf(name, AUDIO_DECODER_ENTRY, &deviceId);
		p_device_entry = &audioDecoderHandleList[deviceId];
	}
	else if (strstr(name, "clocksync"))
	{
		sscanf(name, CLOCK_SYNC_ENTRY, &deviceId);
		p_device_entry = &clockSyncHandleList[deviceId];
	}
	else if (strstr(name, "remux"))
	{
		sscanf(name, DEMUX_REMUX_ENTRY, &deviceId);
		p_device_entry = &demuxRemuxHandleList[deviceId];
	}
	else
	{
	    /* not a proxied device, open regularly */
	    return open(name, mode);
	}
	
	if (p_device_entry->count == 0) /* hasen't been opened */
	{
	    /* open device */
	    p_device_entry->fd = MS_open(name, mode);
	    printf("iCDIP_open: really opened %s for the first time, fd = %d\n",
		   name, p_device_entry->fd);
	    
	    if (p_device_entry->fd == -1) /* failed to open */
	    {
		printf ("iCDIP failed to open %s, errno = %s\n",
			name, strerror(errno));
		return -1;
	    }
	}
	else
	{
	    printf("iCDIP_open: device %s has now been opened %d times\n",
		   name, p_device_entry->count+1);
	}
	
	/* increment refernce count */
	p_device_entry->count++;
	
	return p_device_entry->fd;
}

/*============================================================================*/
int CDI_PROXY_STUB_Close(int fd)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
    CDI_PROXY_DEVICEY_ENTRY *p_device_entry = FindDeviceEntry(fd);
    int res = 0;

    if (p_device_entry == NULL)
    {
/* 	printf("iCDIP failed to find device entry for fd = %d\n", fd);	 */
/* 	printf("assuming it's not a proxied device, closing with regular close()\n"); */
	return MS_close(fd);
    }

    /* decrement reference count */
    p_device_entry->count--;
    /* if all clients have closed device, really close it */
    if (p_device_entry->count == 0)
    {
	res = MS_close(fd);
	printf("iCDIP_close: really closed fd = %d, res = %d\n",
	       fd, res);

	if (res == -1)
	{
	    printf ("iCDIP failed to close fd = %d, errno = %s\n",
		    fd, strerror(errno));
	}
    }
    else
    {
	printf("iCDIP_close: fd = %d, after (not really) closing reference "
	       "count = %d\n",
	       fd, p_device_entry->count);
    }

    return res;
}

/*============================================================================*/
int CDI_PROXY_STUB_IoctlWait(int d, int request, void* p_arg)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
    return ioctl(d, request, p_arg);
}


/*============================================================================*/
static CDI_PROXY_DEVICEY_ENTRY *FindDeviceEntry(int fd)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
    int handleIndex;
    
    for ( handleIndex = 0; handleIndex < NUM_VIDEO_DECODERS; handleIndex++)
    {
	if (videoDecoderHandleList[handleIndex].fd == fd)
	{
	    return &videoDecoderHandleList[handleIndex];
	}
    }
    
    for ( handleIndex = 0; handleIndex < NUM_AUDIO_DECODERS; handleIndex++)
    {
	if (audioDecoderHandleList[handleIndex].fd == fd)
	{
	    return &audioDecoderHandleList[handleIndex];
	}
    }
    for ( handleIndex = 0; handleIndex < NUM_CLOCK_SYNCS; handleIndex++)
    {
	if (clockSyncHandleList[handleIndex].fd == fd)
	{
	    return &clockSyncHandleList[handleIndex];
	}
    }
    for ( handleIndex = 0; handleIndex < NUM_REMUXES; handleIndex++)
    {
	if (demuxRemuxHandleList[handleIndex].fd == fd)
	{
	    return &demuxRemuxHandleList[handleIndex];
	}
    }

    return NULL;
}
