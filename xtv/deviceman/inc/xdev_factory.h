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

#ifndef _XDEV_FACTORY_H_
#define _XDEV_FACTORY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdevman_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_Init(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_Term(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_AllocatePhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
											XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, 
											XDEVMAN_PHYSICAL_DEVICE** ppDevice);
/*!<
  \Description: 
  \Parameters: 
      \- deviceType : 
      \- hPDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_ReleasePhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);
/*!<
  \Description: 
  \Parameters: 
      \- hPDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_AllocateLogicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
										   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
										   XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										   XDEVMAN_LOGICAL_DEVICE** ppDevice);
/*!<
  \Description: 
  \Parameters: 
      \- hPDevice : 
      \- deviceType : 
      \- hLDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_FACTORY_ReleaseLogicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice);
/*!<
  \Description: 
  \Parameters: 
      \- hLDevice : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XBOOL XDEV_FACTORY_IsSupported(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType);
/*!<
  \Description: 
  \Parameters: 
      \- deviceType : 
  \Returns: 
\*===========================================================================*/

XSTATUS XDEV_FACTORY_IsPermissionRequired(XDEVMAN_PHYSICAL_DEVICE* pDevice, 
										  XBOOL *pIsPermissionRequired);

#endif /*_XDEV_FACTORY_H_*/

