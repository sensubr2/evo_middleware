/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/
#ifndef _NDS_CDL_COMPLEXSERVICES_H_
#define _NDS_CDL_COMPLEXSERVICES_H_

/* Open All devices in the media connection */
int CDL_OpenAllDevices(int MediaConnection);

/* Open All devices in the media connection - For Client VOD*/
int CDL_ClientVOD_OpenDevices(int MediaConnection);

/* Close All devices in the media connection - For Client VOD*/
int CDL_ClientVOD_CloseDevices(int MediaConnection);

/* Attach And Configure in the media connection - For Client VOD*/
int CDL_attachAndConfigurePlaybackDevices(int MediaConnection);

#endif /* _NDS_CDL_COMPLEXSERVICES_H_ */


