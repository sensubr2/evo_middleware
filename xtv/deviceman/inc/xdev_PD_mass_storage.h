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

#ifndef _XDEV_PD_HARD_DISK_H_
#define _XDEV_PD_HARD_DISK_H_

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

XSTATUS XDEVMAN_MASS_STORAGE_InitDevice(XDEVMAN_PHYSICAL_DEVICE* pDisk);

XSTATUS XDEVMAN_MASS_STORAGE_StartDevice(XDEVMAN_PHYSICAL_DEVICE* pDisk);

void XDEVMAN_MASS_STORAGE_SetPowerNotifyFunc(XDEVMAN_PowerChangeNotifyFunc pNotify);

XSTATUS XDEVMAN_MASS_STORAGE_StopDevice(XDEVMAN_PHYSICAL_DEVICE* pDisk);

XSTATUS XDEVMAN_MASS_STORAGE_TermDevice(XDEVMAN_PHYSICAL_DEVICE* pDisk);

XSTATUS XDEVMAN_MASS_STORAGE_SetDevicePower(XDEVMAN_PHYSICAL_DEVICE* pDisk,
										 XDEVMAN_POWER_STATE powerRequired);

#endif /*_XDEV_PD_HARD_DISK_H_*/

