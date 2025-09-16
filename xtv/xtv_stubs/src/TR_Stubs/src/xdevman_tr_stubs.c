/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdevman_tr_stubs.h"
#include "xdevman_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int LastUserHandle = 1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
                                                                
/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_AddDevicesUser(XCHAR* pcUserName /* \XRPC IN SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH) */, 
									   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									   XDEVMAN_USER_HANDLE* phDeviceUser /* \XRPC OUT */)
{
	XDEV_USER_INFO user;
	void* pUsersPos=0;
	XDEV_USER_INFO* pUser = 0;
	int i = 0;
	int MinAvailableNumber = 0;
	XBOOL bFound = XFALSE;

	/* Find min available number */
	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		bFound = XFALSE;
		pUser = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pUsersPos);
		while(pUser != 0)
		{
			if(MinAvailableNumber == pUser->m_nSequentialNumber)
			{
				bFound = XTRUE;
				break;
			}
			pUser = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pUsersPos);
		}

		if(bFound)
		{
			MinAvailableNumber++;
		}
		else
		{
			break;
		}
	}
	if(MinAvailableNumber < XDEVMAN_MAX_USERS)
	{
		user.m_hUser = LastUserHandle++;
		user.m_pCallback = 0;
		user.m_nUserData = 0;
		user.m_nSequentialNumber = MinAvailableNumber;
		TEST_RESOURCE_AddEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &user, sizeof(user));
		*phDeviceUser = user.m_hUser;
		return XSTATUS_OK;
	}
	else
	{
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
										  XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
	void* pUsersPos=0;
	XDEV_USER_INFO* pUser = 0;
	XBOOL bFound = XFALSE;
	void* pDevicesPos=0;
	XDEV_RES_INFO* pDev = 0;


	pUser = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pUsersPos);
	while(pUser != 0)
	{
		if(hDeviceUser == pUser->m_hUser)
		{
			bFound = XTRUE;
			break;
		}
		pUser = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pUsersPos);
	}

	if(bFound == XTRUE)
	{
		pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
		while(pDev != 0)
		{
			pDev->pDeviceNeed[pUser->m_nSequentialNumber] = XDEVMAN_DEVICE_NEED_UNDEF;
			pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
		}

		TEST_RESOURCE_RemoveEntryByPos(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), pUsersPos);
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
											XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices , 
											XUSHORT* pReturnedDevicesNum)
{
	void* pDevicesPos=0;
	XDEV_RES_INFO* pDev = 0;

	*pReturnedDevicesNum = 0;

	pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	while(pDev != 0)
	{
		if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) || (deviceType == pDev->m_eDeviceType))
		{
			phLDevices[*pReturnedDevicesNum] = pDev->m_hDevice;
			(*pReturnedDevicesNum)++;
		}
		pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	void* pDevicesPos=XNULL;
	XDEV_RES_INFO* pDev = 0;

	pDev = XDEV_RES_FindEntry(hLDevice, &pDevicesPos);

	if(pDev != 0)
	{
		pDeviceInfo->deviceType = pDev->m_eDeviceType;
		pDeviceInfo->DeviceStates.DiskStates.ActivationState = pDev->ActivationState;
		pDeviceInfo->DeviceStates.DiskStates.ExclusiveState = pDev->ExclusiveState;
		pDeviceInfo->DeviceStates.DiskStates.PowerState = pDev->PowerState;
		strncpy(pDeviceInfo->deviceSpec.diskInfo.driveLetter, 
			pDev->m_pcDriveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
		strncpy(pDeviceInfo->deviceSpec.diskInfo.diskLabel, 
			pDev->m_pcDiskLabel, XTV_DISK_LABEL_LENGTH);

		return X_OK;
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
												XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{

	void* pDevicesPos=0;
	XDEV_RES_INFO* pDev = 0;

	pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	while(pDev != 0)
	{
		if((pInfo->key == E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER) &&
			(strncmp(pInfo->value.driveLetter, pDev->m_pcDriveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH)==0))
		{
			*phLDevice = pDev->m_hDevice;
			return X_OK;
		}
		else if((pInfo->key == E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL)&&
			(strncmp(pInfo->value.diskLabel, pDev->m_pcDiskLabel, XTV_DISK_LABEL_LENGTH)==0))
		{
			*phLDevice = pDev->m_hDevice;
			return X_OK;
		}
		pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
											 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											 XBOOL* pIsReady)
{
	void* pDevicesPos=XNULL;
	XDEV_RES_INFO* pDev = 0;
	
	*pIsReady = XFALSE;
	pDev = XDEV_RES_FindEntry(hLDevice, &pDevicesPos);
	if(pDev != 0)
	{
		if((pDev->ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) && 
			(pDev->PowerState == E_XDEVMAN_POWER_STATE_ON) && 
			(pDev->ExclusiveState == E_XDEVMAN_EXCLUSIVE_FREE))
		{
			*pIsReady = XTRUE;
			return X_OK;
		}
	}
	return XDEVMAN_ERR_NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_AddDevicesNativeUser(XCHAR* pcUserName, 
											 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
											 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
											 XULONG nUserData,
											 XDEVMAN_USER_HANDLE* phDeviceUser)
{
	void* pUsersPos = XNULL;
	XDEV_USER_INFO* pUser;
	XDEVMAN_AddDevicesUser(pcUserName, deviceType, phDeviceUser);
	pUser = XDEV_RES_FindUser(*phDeviceUser, &pUsersPos);
	if(pUser != 0)
	{
		pUser->m_pCallback=cbkNotify;
		pUser->m_nUserData=nUserData;
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
											  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											  XDEVMAN_DEVICE_NEED pDeviceNeed  )
{
	XDEV_RES_INFO* pDev = 0;
	XDEV_USER_INFO* pUser = 0;
	void* pUsersPos=XNULL;
	void* pDevicesPos=XNULL;

	pUser = XDEV_RES_FindUser(hDeviceUser, &pUsersPos);

	if(pUser != 0)
	{
		pDev = XDEV_RES_FindEntry(hLDevice, &pDevicesPos);
		if(pDev != 0)
		{
			pDev->pDeviceNeed[pUser->m_nSequentialNumber] = pDeviceNeed;
			return X_OK;
		}
	}
	return XDEVMAN_ERR_NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
											  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											  XDEVMAN_DEVICE_NEED* pDeviceNeed  )
{
	XDEV_RES_INFO* pDev = 0;
	XDEV_USER_INFO* pUser = 0;
	void* pUsersPos=XNULL;
	void* pDevicesPos=XNULL;

	pUser = XDEV_RES_FindUser(hDeviceUser, &pUsersPos);

	if(pUser != 0)
	{
		pDev = XDEV_RES_FindEntry(hLDevice, &pDevicesPos);
		if(pDev != 0)
		{
			*pDeviceNeed = pDev->pDeviceNeed[pUser->m_nSequentialNumber];
			return X_OK;
		}
	}
	return XDEVMAN_ERR_NOT_FOUND;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_TR_STUB_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
													 _in_ DEVICEMAN_DEVICE device,
													 _out_ XBOOL * pIsPowerNeeded)
{
	void* pUsersPos=XNULL;
	void* pDevicesPos=XNULL;
	XDEV_RES_INFO* pDev = 0;
	XDEV_USER_INFO* pUser = 0;

	/* We will suppose deviceman client and Xdevman users have the same id*/
	pUser = XDEV_RES_FindUser(hClient, &pUsersPos);

	if(pUser != XNULL)
	{
		*pIsPowerNeeded = XFALSE;

		pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
		while(pDev != 0)
		{
			if((device == E_DEVICEMAN_DEVICE_ALL) || ((device == E_DEVICEMAN_DEVICE_DISK1) && 
				(pDev->m_eDeviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)))
			{
				/* take to the account only first suitable device */
				if((pDev->pDeviceNeed[pUser->m_nSequentialNumber] == XDEVMAN_DEVICE_NEED_SHARE) ||
					(pDev->pDeviceNeed[pUser->m_nSequentialNumber] == XDEVMAN_DEVICE_NEED_EXCLUSIVE))
				{
					*pIsPowerNeeded = XTRUE;
				}
				else
				{
					*pIsPowerNeeded = XFALSE;
				}
				return X_OK;
			}
			pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_TR_STUB_GetPowerState(_in_ DEVICEMAN_DEVICE device,
												_out_ DEVICEMAN_POWER_STATE * pPowerState)
{
	void* pDevicesPos=XNULL;
	XDEV_RES_INFO* pDev = 0;

	*pPowerState = E_DEVICEMAN_POWER_STATE_UNDEF;

	pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	while(pDev != 0)
	{
		if((device == E_DEVICEMAN_DEVICE_ALL) || ((device == E_DEVICEMAN_DEVICE_DISK1) && 
			(pDev->m_eDeviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)))
		{
			/* take to the account only first suitable device */
			if((pDev->ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) &&
				(pDev->PowerState == E_XDEVMAN_POWER_STATE_ON))
			{
				*pPowerState = E_DEVICEMAN_POWER_STATE_ON;
			}
			else
			{
				*pPowerState = E_DEVICEMAN_POWER_STATE_OFF;
			}
			return X_OK;
		}
		pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), &pDevicesPos);
	}

	return X_ERROR;
}