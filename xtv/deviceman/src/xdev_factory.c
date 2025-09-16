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
#include "xdebug_ng.h"


/* project include files */
#include "xdev_factory.h"
#include "deviceman_common.h"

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

XDEVMAN_PHYSICAL_DEVICE Devices[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void XDEV_FACTORY_InitPhysicalDevice(int nPDevice);

PRVFUNC void XDEV_FACTORY_InitLogicalDevice(int nPDevice, int nLDevice);

PRVFUNC XSTATUS XDEV_FACTORY_FindPhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
	XDEVMAN_PHYSICAL_DEVICE** ppDevice);

PRVFUNC XSTATUS XDEV_FACTORY_FindLogicalDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
   XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_LOGICAL_DEVICE** ppLDevice);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


XSTATUS XDEV_FACTORY_Init(void)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_Init)

	XSTATUS status = X_OK;
	int i=0;
	XDEBUG_LOW_REPORT_0(0u, "initialization started!");

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES;i++)
	{
		XDEV_FACTORY_InitPhysicalDevice(i);
	}
	
	XDEBUG_LOW_REPORT_1(0u, "initialization finished, status = %d!", status);

	return status;
}

XSTATUS XDEV_FACTORY_Term(void)
{
	return X_OK;
}

XBOOL XDEV_FACTORY_IsSupported(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_IsSupported)

	if(deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		return XTRUE;
#else
		return XFALSE;
#endif
	}
	else
	{
		return XFALSE;
	}
}

XSTATUS XDEV_FACTORY_IsPermissionRequired(XDEVMAN_PHYSICAL_DEVICE* pDevice, 
										  XBOOL *pIsPermissionRequired)
{
	if(pIsPermissionRequired == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(pDevice->deviceInfo.massStorage.bInternalDevice == XTRUE)
	{
		*pIsPermissionRequired = XFALSE;
	}
	else
	{
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
		*pIsPermissionRequired = XTRUE;
#else
		*pIsPermissionRequired = XFALSE;
#endif
	}

	return X_OK;
}

XSTATUS XDEV_FACTORY_AllocatePhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
											XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, 
											XDEVMAN_PHYSICAL_DEVICE** ppDevice)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_AllocatePhysicalDevice)

	XSTATUS status = X_OK;
	XBOOL bFound = XFALSE;
	int i =0;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_HIGH_REPORT_2(0u, "Physical device allocation started, handle = %d, type = %d", 
		hPDevice, deviceType);

	if((ppDevice==XNULL) || (hPDevice == XDEVMAN_ILLEGAL_HANDLE) || 
		(deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		*ppDevice = XNULL;
	
		status = XDEV_FACTORY_FindPhysicalDevice(hPDevice, ppDevice);
		if(status == X_OK)
		{
			if(*ppDevice!=XNULL)
			{
				if((*ppDevice)->deviceType != deviceType)
				{
					status = XDEVMAN_ERR_INCOMPATIBLE_DEVICE;
					XDEBUG_ASSERT_ZERO("Incompatible device type with the same device handle!!!");
				}
				else
				{
					bFound = XTRUE;
				}
			}
		}
		else
		{
			if(status != XDEVMAN_ERR_NOT_FOUND)
			{
				XDEBUG_ERROR_2(0u, "Error in XDEV_FACTORY_FindPhysicalDevice function, status = %d, device handle = %d",
					status, hPDevice);
			}
			/* if the device do not exist yet or another error 
			occured at find it is not relevant here */
			status = X_OK;
		}
	}

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && status == X_OK && bFound == XFALSE; i++)
	{
		if(Devices[i].hPDevice == XDEVMAN_ILLEGAL_HANDLE) 
		{
			Devices[i].hPDevice = hPDevice;
			Devices[i].deviceType = deviceType;
			Devices[i].isPermissionExpected = XFALSE;
			Devices[i].isPrepareDisconnection = XFALSE;
			*ppDevice = &(Devices[i]);
			bFound = XTRUE;
		}
	}

	if((status == X_OK) && (bFound == XFALSE))
	{
		*ppDevice = XNULL;
		status = XDEVMAN_ERR_NO_FREE_ENTRY;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Physical device allocation finished, status = %d!", status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEVMAN_Unlock(&lock_status);
	
	/* No assertion here, may be no free entry at the moment due to continuing disconnection*/
	return status;

}

XSTATUS XDEV_FACTORY_AllocateLogicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
										   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
										   XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										   XDEVMAN_LOGICAL_DEVICE** ppLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_AllocateLogicalDevice)

	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XBOOL bFound = XFALSE;
	int i =0;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;


	XDEBUG_HIGH_REPORT_3(0u, "Logical device allocation started, PHandle = %d, type = %d, LHandle = %d", 
		hPDevice, deviceType, hLDevice);

	if((ppLDevice==XNULL) || (hPDevice == XDEVMAN_ILLEGAL_HANDLE) || 
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE)||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		*ppLDevice = XNULL;
		status = XDEV_FACTORY_FindPhysicalDevice(hPDevice, &pPDevice);
	}

	if((status == X_OK) && (pPDevice != XNULL))
	{
		status = XDEV_FACTORY_FindLogicalDevice(pPDevice, hLDevice, ppLDevice);

		if((status == X_OK) && (*ppLDevice != XNULL))
		{
			/* already exists check type */
			if((*ppLDevice)->deviceType != deviceType)
			{
				status = XDEVMAN_ERR_INCOMPATIBLE_DEVICE; 
			}
			else
			{
				bFound = XTRUE;
				status = XDEVMAN_WARN_ALREADY_EXIST;
			}
		}
		else
		{
			/*allocate new one*/
			for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES && bFound == XFALSE;i++)
			{
				if(pPDevice->pLogicalDevices[i].hLDevice == XDEVMAN_ILLEGAL_HANDLE)
				{
					*ppLDevice = &(pPDevice->pLogicalDevices[i]);
					(*ppLDevice)->hLDevice = hLDevice;
					(*ppLDevice)->deviceType = deviceType;
					(*ppLDevice)->bStopped = XTRUE;
					(*ppLDevice)->nCapabilitiesFlags = 0;
					(*ppLDevice)->nLastErrorStatus = X_OK;
					(*ppLDevice)->bErrorReported = XFALSE;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT    
                   (*ppLDevice)->nSharing_STBs_Count = 0;
                   (*ppLDevice)->bIsNewStb = XFALSE;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/ 
					bFound = XTRUE;
					status = X_OK;
				}
			}
		}
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Physical device not found! Logical device cannot be allocated!");
	}

	if((status == X_OK) && (bFound == XFALSE))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Logical device allocation finished, status = %d!", status);

	XDEVMAN_Unlock(&lock_status);

	/* No assertion here, may be no free entry at the moment due to continuing disconnection*/
	return status;
}

XSTATUS XDEV_FACTORY_ReleaseLogicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_ReleaseLogicalDevice)

	XSTATUS status = X_OK;
	XBOOL bFound = XFALSE;
	int i = 0;
	int j = 0;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;


	XDEBUG_HIGH_REPORT_1(0u, "Logical device release started, LHandle = %d", hLDevice);

	if((hPDevice == XDEVMAN_ILLEGAL_HANDLE)||(hLDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && bFound == XFALSE; i++)
		{
			if(Devices[i].hPDevice == hPDevice)
			{
				for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES && bFound == XFALSE;j++)
				{
					if(Devices[i].pLogicalDevices[j].hLDevice == hLDevice)
					{
					#ifdef XDEVMAN_CONNECTION_MANAGER_ON
						status = XDEV_DISCOVERY_ResetLogicalDeviceHandle(hLDevice);
						if(status == X_OK)
						{
					#endif /*XDEVMAN_CONNECTION_MANAGER_ON*/
						XDEV_FACTORY_InitLogicalDevice(i,j);
						bFound = XTRUE;
					#ifdef XDEVMAN_CONNECTION_MANAGER_ON
						}
					#endif /*XDEVMAN_CONNECTION_MANAGER_ON*/
					}
				}
			}
		}

		if(bFound == XFALSE)
		{
			status = XDEVMAN_ERR_NOT_FOUND;
		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "Logical device release finished, status = %d!", status);

	XDEVMAN_Unlock(&lock_status);

	/* No assertion here, may be no free entry at the moment due to continuing disconnection*/
	return status;
}

XSTATUS XDEV_FACTORY_ReleasePhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_ReleasePhysicalDevice)

	XSTATUS status = X_OK;
	XBOOL bFound = XFALSE;
	int i =0;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;


	XDEBUG_HIGH_REPORT_1(0u, "Physical device release started, Handle = %d", hPDevice);

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && bFound == XFALSE; i++)
		{
			if(Devices[i].hPDevice == hPDevice)
			{
				XDEV_FACTORY_InitPhysicalDevice(i);
				bFound = XTRUE;
			}
		}

		if(bFound == XFALSE)
		{
			status = XDEVMAN_ERR_NOT_FOUND;
		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "Physical device release finished, status = %d!", status);

	XDEVMAN_Unlock(&lock_status);

	/* No assertion here, may be no free entry at the moment due to continuing disconnection*/
	return status;
}

/*---------------------------------------------------------------------------*/
/*---------------------internal static functions-----------------------------*/
/*---------------------------------------------------------------------------*/
/* the function should be called from the locked section*/
PRVFUNC void XDEV_FACTORY_InitPhysicalDevice(int nPDevice)
{
	int j=0;

	Devices[nPDevice].hPDevice=XDEVMAN_ILLEGAL_HANDLE;
	Devices[nPDevice].deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;
	Devices[nPDevice].powerState = E_XDEVMAN_POWER_STATE_UNDEF;
	Devices[nPDevice].isPermissionExpected = XFALSE;
	Devices[nPDevice].isPrepareDisconnection = XFALSE;
	for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;j++)
	{
		XDEV_FACTORY_InitLogicalDevice(nPDevice,j);
	}
}

/* the function should be called from the locked section*/
PRVFUNC void XDEV_FACTORY_InitLogicalDevice(int nPDevice, 
											int nLDevice)
{
	int k=0;
	Devices[nPDevice].pLogicalDevices[nLDevice].hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	Devices[nPDevice].pLogicalDevices[nLDevice].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF;
	Devices[nPDevice].pLogicalDevices[nLDevice].bStopped = XTRUE;
	Devices[nPDevice].pLogicalDevices[nLDevice].nCapabilitiesFlags = 0;
	Devices[nPDevice].pLogicalDevices[nLDevice].nLastErrorStatus = X_OK;
	Devices[nPDevice].pLogicalDevices[nLDevice].bErrorReported = XFALSE;
	
	for(k=0; k<XDEVMAN_MAX_USERS; k++)
	{
		Devices[nPDevice].pLogicalDevices[nLDevice].pDeviceNeed[k] = XDEVMAN_DEVICE_NEED_UNDEF;
		Devices[nPDevice].pLogicalDevices[nLDevice].bNeedChangeRequested[k] = XFALSE;
	}
}

/* the function should be called from the locked section*/
PRVFUNC XSTATUS XDEV_FACTORY_FindPhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
												XDEVMAN_PHYSICAL_DEVICE** ppDevice)
{
	int i =0;

	if((ppDevice==XNULL) || (hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		if(Devices[i].hPDevice == hPDevice)
		{
			*ppDevice = &(Devices[i]);
			return X_OK;
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

PRVFUNC XSTATUS XDEV_FACTORY_FindLogicalDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											   XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											   XDEVMAN_LOGICAL_DEVICE** ppLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEV_FACTORY_FindLogicalDevice)

	int i = 0;

	if((pPDevice == XNULL) || (hLDevice == XDEVMAN_ILLEGAL_HANDLE) ||
		(ppLDevice == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppLDevice = XNULL;

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;i++)
	{
		if(pPDevice->pLogicalDevices[i].hLDevice == hLDevice)
		{
			*ppLDevice = &(pPDevice->pLogicalDevices[i]);
			return X_OK;
		}
	}
	
	return XDEVMAN_ERR_NOT_FOUND;
}

