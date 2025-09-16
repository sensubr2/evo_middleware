#include "XPSchedXDevmanConfig.h"

static int LastDeviceHandle = 1;

XDEVMAN_LOGICAL_DEVICE_HANDLE XPschedXDevman_AddDeviceConfig(XDEV_RES_INFO* pInfo)
{
	pInfo->m_hDevice = LastDeviceHandle++;

	XDEV_RES_AddDeviceInfo(pInfo);

	return pInfo->m_hDevice;
}

void XPSchedXDevman_RemoveDeviceConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice)
{
	void* pPos=XNULL;
	XDEV_RES_INFO* pExistingInfo = XNULL;

	pExistingInfo = XDEV_RES_FindEntry(hDevice, &pPos);
	if(pExistingInfo != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), pPos);
	}
}

/**********************************/ 
void XPSchedXDevman_SetDeviceConfig(XDEV_RES_INFO* pInfo)
{
	void* pPos = XNULL;
	XDEV_RES_INFO* pExistingInfo = XNULL;

	pExistingInfo = XDEV_RES_FindEntry(pInfo->m_hDevice, &pPos);
	if(pExistingInfo != XNULL)
	{
		pExistingInfo->m_eDeviceType = pInfo->m_eDeviceType;
		pExistingInfo->ActivationState = pInfo->ActivationState;
		pExistingInfo->ExclusiveState = pInfo->ExclusiveState;
		pExistingInfo->PowerState = pInfo->PowerState;
		strncpy(pExistingInfo->m_pcDiskLabel, pInfo->m_pcDiskLabel, XTV_DISK_LABEL_LENGTH);
		strncpy(pExistingInfo->m_pcDriveLetter, pInfo->m_pcDriveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	}
}

XDEV_RES_INFO* XPSchedXDevman_GetDeviceConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice)
{
	void* pPos = XNULL;
	return XDEV_RES_FindEntry(hDevice, &pPos);
}

void XPSchedXDevman_SetEventConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
								   XDEVMAN_STATE_TYPE eEventType,
								   XUSHORT nValue)

{
	void* pos=XNULL;
	XDEV_RES_INFO* pDevice = XNULL;
	XDEV_USER_INFO* pUser = XNULL;
	XUSHORT nPrevValue = 0;
	void* pPos2 = XNULL;

	pDevice = XDEV_RES_FindEntry(hDevice, &pPos2);

	if(pDevice != XNULL)
	{
		switch(eEventType)
		{
		case XDEVMAN_STATE_TYPE_NEED:
			nPrevValue = pDevice->ExclusiveState;
			pDevice->ExclusiveState = nValue;
			break;
		case XDEVMAN_STATE_TYPE_POWER:
			nPrevValue = pDevice->PowerState;
			pDevice->PowerState = nValue;
			break;
		case XDEVMAN_STATE_TYPE_ACTIVATION:
			nPrevValue = pDevice->ActivationState;
			pDevice->ActivationState = nValue;
			break;
		default:
			//XDEBUG_ASSERT_ZERO("Unexpected type");
			return;
		}

		pUser = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pos);

		while(pUser != XNULL)
		{
			if(pUser->m_pCallback != XNULL)
			{
				pUser->m_pCallback(pDevice->m_hDevice, eEventType, nPrevValue, nValue, pUser->m_nUserData);
			}

			pUser = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), &pos);
		}
	}
}



void XPSchedXDevman_ClearTestConfig(void)
{
	TEST_RESOURCE_ClearType(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID());
	TEST_RESOURCE_ClearType(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID());
}

