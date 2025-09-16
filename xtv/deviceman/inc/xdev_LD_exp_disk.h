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

#ifndef _XDEV_LD_EXPANSION_DISK_H_
#define _XDEV_LD_EXPANSION_DISK_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdevman_int.h"
#include "xdev_discovery.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS XDEVMAN_EXPANSION_DISK_Init(XDEVMAN_StateChangeNotifyFunc pNotify,
									XBOOL* bDriveLetters,
									XUSHORT* pNextDriveLetter);


XSTATUS XDEVMAN_EXPANSION_DISK_Term(void);

/*===========================================================================*/
XSTATUS XDEVMAN_EXPANSION_DISK_InitDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice);
/*!<
  \Description: 
  \Parameters: 
      \- pLDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEVMAN_EXPANSION_DISK_StartDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										   XDEV_DISCOVERY_LOGICAL_DEVICE* pDLDevice);
/*!<
  \Description: 
  \Parameters: 
      \- pLDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEVMAN_EXPANSION_DISK_StopDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										  XBOOL bExtracted);
/*!<
  \Description: 
  \Parameters: 
      \- pLDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEVMAN_EXPANSION_DISK_TermDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice);
/*!<
  \Description: 
  \Parameters: 
      \- pLDevice : 
  \Returns: 
\*===========================================================================*/

XSTATUS XDEVMAN_EXPANSION_DISK_ReceiveMessage(_in_ XMSG *msg);

XSTATUS XDEVMAN_EXPANSION_DISK_GetState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										XUSHORT* pState);

XSTATUS XDEVMAN_EXPANSION_DISK_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											 XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo);

XSTATUS XDEVMAN_EXPANSION_DISK_IsEqual(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
									   XDEVMAN_LOGICAL_DEVICE* pLDevice, 
									   XBOOL* pbEqual);
XSTATUS XDEVMAN_EXPANSION_DISK_Format(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
									  XDEVMAN_PROCESS_FORMAT_DATA* pData);

XSTATUS XDEVMAN_EXPANSION_DISK_IsFinalState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											XBOOL* pIsFinalState);

#endif /*_XDEV_LD_EXPANSION_DISK_H_*/

