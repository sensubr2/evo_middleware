/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite level interface is an adaptation layer for NDS XTV system drivers testing.
  It provides a simple complication-free interface to the play/record drivers.
  and should be implemented by the platform manufacturer.

  Created by Avi Fruchter May 2005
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
#include <stdint.h>
#ifndef STBS
#include <sys/ioctl.h>
#else
#include <stropts.h>
#endif
#include "CDL_temp.h"
#include "CDL_cdiCommon.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/
#define MODULE_VER  "1.1"
#define MODULE_NAME "CDI 2.0 cdiproxy"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


static int videoDecoderHandleList[5];
static int audioDecoderHandleList[5];
static int clockSyncHandleList[5];
static int demuxRemuxHandleList[5];

extern int CDL_proxy_init(int numVideoDecoders, int numAudioDecoders, int numClockSync, int numDemuxRemux);
extern int CDL_proxy_setHandle(CDL_DEVICE_TYPE handleType, int deviceId, int handle);


/*============================================================================*/
int CDL_proxy_init(int numVideoDecoders, int numAudioDecoders, int numClockSync, int numDemuxRemux)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	int handleIndex;
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < numVideoDecoders; handleIndex++)
	{
		videoDecoderHandleList[handleIndex] = 0;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < numAudioDecoders; handleIndex++)
	{
		audioDecoderHandleList[handleIndex] = 0;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < numClockSync; handleIndex++)
	{
		clockSyncHandleList[handleIndex] = 0;
	}
	/* reset all handles */
	for ( handleIndex = 0; handleIndex < numDemuxRemux; handleIndex++)
	{
		demuxRemuxHandleList[handleIndex] = 0;
	}
	return 0;
}

/*============================================================================*/
int CDL_proxy_setHandle(CDL_DEVICE_TYPE handleType, int deviceId, int handle)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	switch (handleType)
	{
		case CDL_DEVICE_VIDEO_DECODER:
		    videoDecoderHandleList[deviceId] = handle;
		    break;
		case CDL_DEVICE_AUDIO_DECODER:
		    audioDecoderHandleList[deviceId] = handle;
		    break;
		case CDL_DEVICE_CLOCK_SYNC:
		    clockSyncHandleList[deviceId] = handle;
		    break;
	        case CDL_DEVICE_DEMUX_REMUX:
		    demuxRemuxHandleList[deviceId] = handle;
		    break;
		default:
		    break;
	}
	return 0;
}



/*============================================================================*/
int iCDIP_open(char *name, int mode)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	int deviceId;
	int demuxId;
	CDL_DEVICE_TYPE handleType;
	
	if (strstr(name, "videodecoder"))
		handleType = CDL_DEVICE_VIDEO_DECODER;
	else if (strstr(name, "audiodecoder"))
		handleType = CDL_DEVICE_AUDIO_DECODER;
	else if (strstr(name, "clocksync"))
		handleType = CDL_DEVICE_CLOCK_SYNC;
	else if (strstr(name, "remux"))
		handleType = CDL_DEVICE_DEMUX_REMUX;
	else
		return -1;
		
	switch (handleType)
	{
		case CDL_DEVICE_VIDEO_DECODER:
			sscanf(name, CDL_DEVICE_ENTRY_VIDEO_DECODER, &deviceId);
			return videoDecoderHandleList[deviceId];
			break;
		case CDL_DEVICE_AUDIO_DECODER:
			sscanf(name, CDL_DEVICE_ENTRY_AUDIO_DECODER, &deviceId);
			return audioDecoderHandleList[deviceId];
			break;
		case CDL_DEVICE_CLOCK_SYNC:
			sscanf(name, CDL_DEVICE_ENTRY_CLOCK_SYNC, &deviceId);
			return clockSyncHandleList[deviceId];
			break;
		case CDL_DEVICE_DEMUX_REMUX:
			sscanf(name, CDL_DEVICE_ENTRY_DEMUX_REMUX, &demuxId, &deviceId);
			return demuxRemuxHandleList[deviceId];
			break;
		default:
			return -1;
			break;
	}
	return 0;
}

/*============================================================================*/
int iCDIP_close(int fd)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
	return 0;
}
/*============================================================================*/
int iCDIP_ioctl_wait(int d, int request, void* p_arg)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
{
    return ioctl(d, request, p_arg);
}

