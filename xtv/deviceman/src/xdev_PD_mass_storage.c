/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h"


/* project include files */
#include "deviceman_common.h"
#include "xdev_PD_mass_storage.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

XDEVMAN_PowerChangeNotifyFunc PowerNotify;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


XSTATUS XDEVMAN_MASS_STORAGE_InitDevice(XDEVMAN_PHYSICAL_DEVICE* pDisk)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_MASS_STORAGE_InitDevice)

	if(pDisk==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Initialization for mass storage, handle = %d is requested", 
		pDisk->hPDevice);

	memset(pDisk->deviceInfo.massStorage.pcDeviceName, 0, XDEV_DEVICE_NAME_LENGTH);
	pDisk->deviceInfo.massStorage.nSectorSize = 0;
	pDisk->deviceInfo.massStorage.nSectorsNumberHi=0;
	pDisk->deviceInfo.massStorage.nSectorsNumberLo=0;
	
	/* power state machine should be initialized here */
	pDisk->powerState = E_XDEVMAN_POWER_STATE_UNDEF;

	return X_OK;
}

void XDEVMAN_MASS_STORAGE_SetPowerNotifyFunc(XDEVMAN_PowerChangeNotifyFunc pNotify)
{
	PowerNotify = pNotify;
}


XSTATUS XDEVMAN_MASS_STORAGE_SetDevicePower(XDEVMAN_PHYSICAL_DEVICE* pDisk,
										 XDEVMAN_POWER_STATE powerRequired)
{

    XDEBUG_DEFINE_FUNC(XDEVMAN_MASS_STORAGE_SetDevicePower)
	XDEVMAN_POWER_STATE oldState = E_XDEVMAN_POWER_STATE_UNDEF;

	if(pDisk==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	/* No implementation for power state machine at Phase 1 */

	XDEBUG_HIGH_REPORT_2(0u, "Set power for mass storage, handle = %d, power state %d is requested", 
		pDisk->hPDevice, powerRequired);

	/* Send FSM input here */
	
	/* At this stage just notify that the device is ON*/
	/* this code should be removed to the FSM OnTurnedOn state transition*/
	oldState = pDisk->powerState;
	pDisk->powerState = E_XDEVMAN_POWER_STATE_ON;

	if(PowerNotify!=XNULL)
	{
		PowerNotify(pDisk, (short)oldState, (short)pDisk->powerState, XTRUE);
		return X_OK;
	}
	else
	{
		return XDEVMAN_ERR_INIT_FAILURE;
	}
}

