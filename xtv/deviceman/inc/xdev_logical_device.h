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

#ifndef _XDEV_LOGICAL_DEVICE_H_
#define _XDEV_LOGICAL_DEVICE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdevman_xtv.h"
#include "xdev_discovery.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS XDEVMAN_LOGICAL_DEVICE_Init(XDEVMAN_StateChangeNotifyFunc pFunc,
									XDEVMAN_NeedChangeNotifyFunc pNeedFunc);

XSTATUS XDEVMAN_LOGICAL_DEVICE_Term(void);


XSTATUS XDEVMAN_LOGICAL_DEVICE_InitDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice);

XSTATUS XDEVMAN_LOGICAL_DEVICE_StartDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										   XDEV_DISCOVERY_LOGICAL_DEVICE* pDLDevice);

XSTATUS XDEVMAN_LOGICAL_DEVICE_StopDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										  XBOOL bExtracted);

XSTATUS XDEVMAN_LOGICAL_DEVICE_TermDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice);

XSTATUS XDEVMAN_LOGICAL_DEVICE_ReceiveMessage(_in_ XMSG *msg);

XSTATUS XDEVMAN_LOGICAL_DEVICE_CheckDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
										   XDEVMAN_STATE_TYPE state,
										   XDEVMAN_POWER_STATE powerState);

XSTATUS XDEVMAN_LOGICAL_DEVICE_SetDeviceNeed(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											 XUSHORT nUserIndex,
											 XDEVMAN_DEVICE_NEED deviceNeed);

XSTATUS XDEVMAN_LOGICAL_DEVICE_GetDeviceNeed(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											 XUSHORT nUserIndex, 
											 XDEVMAN_DEVICE_NEED* pDeviceNeed);

XSTATUS XDEVMAN_LOGICAL_DEVICE_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											 XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo);

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsEqual(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
									   XDEVMAN_LOGICAL_DEVICE* pLDevice, 
									   XBOOL *pbEqual);

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsReadyForUser(XUSHORT nUserIndex, 
											  XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											  XBOOL* pIsReady);

XSTATUS XDEVMAN_LOGICAL_DEVICE_RunProcess(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
										  XDEVMAN_PROCESS_INFO* pProcessInfo);

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsFinalState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											XBOOL* pIsFinalState);


#endif /*_XDEV_LOGICAL_DEVICE_H_*/


