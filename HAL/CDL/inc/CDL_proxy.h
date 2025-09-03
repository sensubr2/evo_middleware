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

#define X_ERROR 1
#define X_OK 0

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
/*============================================================================*/
int CDL_proxy_init(int numVideoDecoders, int numAudioDecoders, int numClockSync, int numDemuxRemux);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/

/*============================================================================*/
int CDL_proxy_close_playback();
/*!<
  \Description:
  \Parameters:
  \Returns:
\*=================================[deviceId] = handle;===========================================*/

/*============================================================================*/
int CDL_proxy_close_record();
/*!<
  \Description:
  \Parameters:
  \Returns:
\*=================================[deviceId] = handle;===========================================*/

/*============================================================================*/
int CDL_proxy_setHandle(CDL_DEVICE_TYPE handleType, int deviceId, int handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/

/*============================================================================*/
int CDL_iCDIP_open(char *name, int mode);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/

/*============================================================================*/
int CDL_iCDIP_close(int fd);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/

/*============================================================================*/
int CDL_iCDIP_ioctl_wait(int d, int request, void* p_arg);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*============================================================================*/
