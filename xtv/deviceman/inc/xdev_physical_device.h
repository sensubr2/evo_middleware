/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEV_PHYSICAL_DEVICE_H_
#define _XDEV_PHYSICAL_DEVICE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdevman_int.h"
#include "xdevman_xtv.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS XDEVMAN_PHYSICAL_DEVICE_Init(XDEVMAN_PowerChangeNotifyFunc pFunc);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_Term(void);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_ReceiveMessage(_in_ XMSG *msg);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_InitDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_StartDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_StopDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
										   XBOOL bExtracted);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_TermDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_CheckDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
											XDEVMAN_STATE_TYPE state);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo);

XSTATUS XDEVMAN_PHYSICAL_DEVICE_DeviceIsReady(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											  XBOOL* pIsReady);

#endif /*_XDEV_PHYSICAL_DEVICE_H_*/


