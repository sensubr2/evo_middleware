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
#include "xporting.h"
#include "xdebug_ng.h"
/* project include files */
#include "deviceman_common.h"
#include "xdevman_xtv.h"
#include "xdevman_int.h"
#include "x37_deviceman.h"
#include "deviceman.h"
#include "xdev_manager.h"
#include "deviceman_version.h"
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#include "xtvfsapi.h"
#include "tdate.h"
#endif  /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#include "systemconfig.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

#define WAIT_POWER_STATE_SLEEP_MILI		(300)

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#define DEVICEMAN_LAST_HDD_FORMAT_FILE "hddfmt.dat"
#define XDEVMAN_ILLEGAL_FILE_HANDLE (0xFFFFFFFF)
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

typedef struct _DEVICEMAN_WRAPPER_USER_INFO
{
	DEVICEMAN_CLIENT_HANDLE hClient;
	XDEVMAN_USER_HANDLE hXDevmanHandle;
	char clientName[XDEVMAN_MAX_USER_NAME_LENGTH];
	DEVICEMAN_NOTIFY_CALLBACK	notifyFunc;		/* client notify function */
	void* clientData;
	XCLIENT_ID nClientID;
}DEVICEMAN_WRAPPER_USER_INFO;

#define PACK_NOTIFY_DATA_BYTE(b1, b2, b3, b4)		( ((b1) & 0xff) | (((b2) & 0xff) << 8) | (((b3) & 0xff) << 16) | (((b4) & 0xff) << 24) )
#define PACK_NOTIFY_DATA_SHORT(s1, s2)		( ((s1) & 0xffff) | (((s2) & 0xffff) << 16) )

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define DEVMAN_SYSTEMCOMMON_CONFIG_FILE                      "systemcommon.cfg"
#define DEVMAN_SYSTEMCOMMON_CONFIG_FILE_STORAGE_SECTION  	"STORAGE"
#define DEVMAN_SYSTEMCOMMON_CONFIG_FILE_PVR_PATH_STR         "PVR_PATH"

#define PVR_PATH_URL_LEN			256
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XULONG LastClientHandle = 1;

DEVICEMAN_NOTIFY_CALLBACK DefaultNotifyFunc;

DEVICEMAN_WRAPPER_USER_INFO DevicemanClients[DEVICEMAN_MAX_CLIENTS];

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
static char * mountpath = NULL;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void DevicemanWrapper_InitInfo(DEVICEMAN_WRAPPER_USER_INFO* pDevicemanWrapperInfo);

PRVFUNC XBOOL DevicemanWrapper_IsEntryFree(DEVICEMAN_WRAPPER_USER_INFO* pDevicemanWrapperInfo);

#if 0
PRVFUNC XSTATUS DevicemanWrapper_FindEntryByXDevmanHandle(XDEVMAN_USER_HANDLE hXDevmanHandle,
	DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo);
#endif

PRVFUNC XSTATUS DevicemanWrapper_FindEntryByDevicemanHandle(DEVICEMAN_CLIENT_HANDLE hClient,
	DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo);

PRVFUNC XSTATUS DevicemanWrapper_FindFreeEntry(DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo);

PRVFUNC XSTATUS DevicemanWrapper_GetDeviceDisk1(XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices);

PRVFUNC XSTATUS DEVICEMAN_RegisterClientInternal(XCHAR * clientName, XULONG notifyDevices,
	DEVICEMAN_NOTIFY_CALLBACK notifyFunc, void * clientData, XCLIENT_ID nClientID,
	DEVICEMAN_CLIENT_HANDLE * phClient);

PRVFUNC void DEVICEMAN_WRAPPER_Notify(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState,XULONG nData);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Init(void)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_Init)
	int i = 0;

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	SYSTEM_STATUS sys_status;
	SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
	size_t length = PVR_PATH_URL_LEN;
	char buffer[PVR_PATH_URL_LEN];
#endif

	XDEBUG_APIENTER_0(0u, "started");
	LastClientHandle = 1;

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		DevicemanWrapper_InitInfo(DevicemanClients+i);
	}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	/* Open the SYSTEMCOMMON config file*/
	sys_status = SYSTEMCONFIG_OpenFile(DEVMAN_SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
		XDEBUG_ERROR_1(0u, "Failed to open systemconfig status= 0x%X\n", sys_status);
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)sys_status);
		return sys_status;
	}

	/* Get the path*/
	sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
											 DEVMAN_SYSTEMCOMMON_CONFIG_FILE_STORAGE_SECTION,
						DEVMAN_SYSTEMCOMMON_CONFIG_FILE_PVR_PATH_STR,
						(uint32_t *)&length,
						buffer);
	if ((!SYSTEM_STATUS_IS_OK(sys_status)) || (length > PVR_PATH_URL_LEN - 1))
	{
		XDEBUG_ERROR_1(0u, "Failed to read section status= 0x%X\n", sys_status);
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)sys_status);
		return sys_status;
	}

	mountpath = malloc(PVR_PATH_URL_LEN);

	DEVICEMAN_SetPVRPath(buffer);
#endif

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Shut(void)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_Shut)

	XDEBUG_APIENTER_0(0u, "started");

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	/* free resources */
	free(mountpath);
	mountpath = NULL;
#endif

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
/*===========================================================================*/
PUBFUNC char * DEVICEMAN_GetPVRPath(void)
{
	return mountpath;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPVRPath(char *pvrpath)
{
	strncpy(mountpath, pvrpath, PVR_PATH_URL_LEN-1);
	return DEVICEMAN_OK;
}
#endif


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetDefaultNotifyCallback(_in_ DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetDefaultNotifyCallback)

	XDEBUG_APIENTER_1(0u, "defaultNotifyFunc= 0x%x", defaultNotifyFunc);

	DefaultNotifyFunc = defaultNotifyFunc;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc,
										 _in_ void * clientData,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_RegisterClient)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_3(0u, "Client name = %s, Notify devices = 0x%x, notify callback = 0x%x",
		clientName, notifyDevices, notifyFunc);

	stat = DEVICEMAN_RegisterClientInternal(clientName, notifyDevices, notifyFunc, clientData,
		XCLIENT_ILLEGAL_ID, phClient);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_UnregisterClient)

	XSTATUS status = DEVICEMAN_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	DEVICEMAN_WRAPPER_USER_INFO* pInfo = XNULL;

	XDEBUG_APIENTER_1(0u, "hClient= %d\n", hClient);

	XDEVMAN_Lock(&lock_status, &status);

	status = DevicemanWrapper_FindEntryByDevicemanHandle(hClient, &pInfo);
	XERR_GO(status == DEVICEMAN_OK);

	if(pInfo == XNULL)
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == DEVICEMAN_OK);

	status = XDEVMAN_RemoveDevicesUser(pInfo->hXDevmanHandle, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
	XERR_GO(status == DEVICEMAN_OK);

	DevicemanWrapper_InitInfo(pInfo);

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == DEVICEMAN_OK);
	if(status != DEVICEMAN_OK)
	{
		status = DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL isPowerSaving)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerSave)

	XSTATUS stat = DEVICEMAN_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;
	XUSHORT i = 0;
	XDEVMAN_POWER_SAVE_MODE eRequestedMode = E_XDEVMAN_POWER_SAVE_MODE_UNDEF;

	XDEBUG_APIENTER_3(0u, "hClient= %d, device= %d, isPowerSaving= %d\n",
		hClient, device, isPowerSaving);

	XDEVMAN_Lock(&lock_status, &stat);

	if(isPowerSaving == XTRUE)
	{
		eRequestedMode = E_XDEVMAN_POWER_SAVE_MODE_ON;
	}
	else
	{
		eRequestedMode = E_XDEVMAN_POWER_SAVE_MODE_OFF;
	}

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phLDevices, &nReturnedDevicesNum);
		XERR_GO(stat == DEVICEMAN_OK);

		for(i = 0; i<nReturnedDevicesNum && stat == DEVICEMAN_OK; i++)
		{
			stat = XDEVMAN_SetPowerSaveMode(phLDevices[i], eRequestedMode);
		}
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		stat = DevicemanWrapper_GetDeviceDisk1(phLDevices);
		XERR_GO(stat == DEVICEMAN_OK);
		stat = XDEVMAN_SetPowerSaveMode(phLDevices[0], eRequestedMode);
	}
	else
	{
		stat = DEVICEMAN_ERROR;
	}
	XERR_GO(stat == DEVICEMAN_OK);

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	if(stat != DEVICEMAN_OK)
	{
		stat = DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL * pIsPowerSaving)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerSave)

	XDEBUG_APIENTER_2(0u, "hClient= %d, device= %d", hClient, device);
	if(pIsPowerSaving != XNULL)
	{
		*pIsPowerSaving = XTRUE;
	}
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL isPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerNeed)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	DEVICEMAN_WRAPPER_USER_INFO* pInfo = XNULL;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;
	XDEVMAN_DEVICE_NEED deviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;
	XUSHORT i = 0;

	XDEBUG_APIENTER_3(0u, "hClient= %d, device= %d, isPowerNeeded= %d\n",
		hClient, device, isPowerNeeded);

	XDEVMAN_Lock(&lock_status, &status);

	status = DevicemanWrapper_FindEntryByDevicemanHandle(hClient, &pInfo);
	XERR_GO(status == X_OK);

	if(pInfo == XNULL)
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	if(isPowerNeeded == XTRUE)
	{
		deviceNeed = XDEVMAN_DEVICE_NEED_SHARE;
	}
	else
	{
		deviceNeed = XDEVMAN_DEVICE_NEED_NONE;
	}

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phLDevices, &nReturnedDevicesNum);
		XERR_GO(status == X_OK);

		for(i = 0; i<nReturnedDevicesNum && status == X_OK; i++)
		{
			status = XDEVMAN_SetDeviceNeed(pInfo->hXDevmanHandle, phLDevices[i], deviceNeed);
		}
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
		XERR_GO(status == X_OK);

		status = XDEVMAN_SetDeviceNeed(pInfo->hXDevmanHandle, phLDevices[0], deviceNeed);
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL * pIsPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerNeed)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	DEVICEMAN_WRAPPER_USER_INFO* pInfo = XNULL;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;
	XDEVMAN_DEVICE_NEED deviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;

	XDEBUG_APIENTER_2(0u, "hClient= %d, device= %d", hClient, device);

	if(pIsPowerNeeded == XNULL)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	XDEVMAN_Lock(&lock_status, &status);

	status = DevicemanWrapper_FindEntryByDevicemanHandle(hClient, &pInfo);
	XERR_GO(status == X_OK);

	if(pInfo == XNULL)
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
			phLDevices, &nReturnedDevicesNum);
		XERR_GO(status == X_OK);

		/* the old API supposes only one answer here, so will take only the first one */
		if(nReturnedDevicesNum > 0)
		{
			status = XDEVMAN_GetDeviceNeed(pInfo->hXDevmanHandle, phLDevices[0], &deviceNeed);
		}
		else
		{
			status = DEVICEMAN_ERROR;
		}
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
		XERR_GO(status == X_OK);

		status = XDEVMAN_GetDeviceNeed(pInfo->hXDevmanHandle, phLDevices[0], &deviceNeed);
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	if(deviceNeed <= XDEVMAN_DEVICE_NEED_NONE)
	{
		*pIsPowerNeeded = XFALSE;
	}
	else if(deviceNeed == XDEVMAN_DEVICE_NEED_SHARE)
	{
		*pIsPowerNeeded = XTRUE;
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_IsOtherClientsNeedPower(DEVICEMAN_CLIENT_HANDLE hClient,
												  DEVICEMAN_DEVICE device,
												  XBOOL * pIsLast)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_IsOtherClientsNeedPower)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum = 0;
	XDEVMAN_DEVICE_NEED deviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;
	XUSHORT i = 0;
	XUSHORT j = 0;

	XDEBUG_APIENTER_2(0u, "hClient= %d, device= %d", hClient, device);

	if(pIsLast == XNULL)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pIsLast = XFALSE;

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phLDevices, &nReturnedDevicesNum);
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
		XERR_GO(status == X_OK);

		nReturnedDevicesNum = 1;
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	if(nReturnedDevicesNum > 0)
	{
		for(i = 0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
			{
				if(DevicemanClients[i].hClient != hClient)
				{
					for(j=0; j<nReturnedDevicesNum; j++)
					{
						status = XDEVMAN_GetDeviceNeed(DevicemanClients[i].hXDevmanHandle,
							phLDevices[j], &deviceNeed);
						XERR_GO(status == X_OK);

						if(deviceNeed == XDEVMAN_DEVICE_NEED_SHARE)
						{
							*pIsLast = XTRUE;
							break;
						}
					}
					if(*pIsLast == XTRUE)
					{
						break;
					}
				}
			}
		}
	}

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPowerControl(DEVICEMAN_DEVICE device,
										  XBOOL isPowerControl)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetPowerControl)

	XDEBUG_APIENTER_2(0u, "device= %d, isPowerControl= %d\n",
		device, isPowerControl);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerControl(DEVICEMAN_DEVICE device,
										  XBOOL * pIsPowerControl)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerControl)

	XDEBUG_APIENTER_1(0u, "device= %d",	device);

	if(pIsPowerControl != XNULL)
	{
		*pIsPowerControl = XTRUE;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerSaveMode(DEVICEMAN_DEVICE device,
										   DEVICEMAN_POWER_SAVE * pPowerSaveMode)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerSaveMode)

	XDEBUG_APIENTER_1(0u, "device= %d",	device);
	if(pPowerSaveMode != XNULL)
	{
		*pPowerSaveMode = XTRUE;
	}
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
										DEVICEMAN_POWER_STATE * pPowerState)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerState)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XBOOL bReady = XFALSE;
	XUSHORT i = 0;

	XDEBUG_APIENTER_1(0u, "device= %d",	device);

	if(pPowerState == XNULL)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pPowerState = E_DEVICEMAN_POWER_STATE_UNDEF;

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		status = DEVICEMAN_ERROR;
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	/* take first client to check */
	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
		{
			status = XDEVMAN_DeviceIsReadyForUser(DevicemanClients[i].hXDevmanHandle,
				phLDevices[0], &bReady);
			XERR_GO(status == X_OK);

			if(bReady)
			{
				*pPowerState = E_DEVICEMAN_POWER_STATE_ON;
			}
			else
			{
				*pPowerState = E_DEVICEMAN_POWER_STATE_OFF;
			}
			break;
		}
	}
	XERR_GO(status == X_OK);

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_WaitPowerState(DEVICEMAN_DEVICE device,
										 DEVICEMAN_POWER_STATE powerState)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_WaitPowerState)
	XSTATUS status = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_USER_HANDLE hXDevmanUser = XDEVMAN_ILLEGAL_HANDLE;
	int i = 0;

	XDEBUG_APIENTER_2(0u, "device= %d, wait powerState= %d\n", device, powerState);

	if(device == E_DEVICEMAN_DEVICE_ALL)
	{
		status = DEVICEMAN_ERROR;
	}
	else if (device == E_DEVICEMAN_DEVICE_DISK1)
	{
		status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if((!DevicemanWrapper_IsEntryFree(DevicemanClients+i)) &&
			(DevicemanClients[i].hXDevmanHandle != XDEVMAN_ILLEGAL_HANDLE))
		{
			hXDevmanUser = DevicemanClients[i].hXDevmanHandle;
			break;
		}
	}

	if(hXDevmanUser != XDEVMAN_ILLEGAL_HANDLE)
	{
		status = XDEVMAN_WaitForDeviceIsReadyForUser(hXDevmanUser,phLDevices[0],60000);
		if(status != X_OK)
		{
			status = DEVICEMAN_ERROR;
		}
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	XDEBUG_EXIT_POINT;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return status;
}
/*===========================================================================*/
/*================= XDEVICEMAN API functions ================================*/
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_RegisterClient(XCHAR * clientName,
										  XCLIENT_ID clientID,
										  XULONG notifyDevices,
										  DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_RegisterClient)

	XSTATUS stat = X_OK;
	XULONG notifyDevicesInternal = 0;

	XDEBUG_EAPIENTER_3(0u,"Client name = %s, XClientID = %d, NotifyDevices = %d",
		clientName, clientID, notifyDevices);

	if ((phClient == XNULL) || (notifyDevices >= E_DEVICEMAN_DEVICE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		XDEBUG_ASSERT_ZERO("Invalid parameter is supplied!");
		return DEVICEMAN_ERROR;
	}

	if(notifyDevices == E_DEVICEMAN_DEVICE_ALL)
	{
		notifyDevicesInternal = F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES;
	}
	else
	{
		notifyDevicesInternal = F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(notifyDevices);
	}

	stat = DEVICEMAN_RegisterClientInternal(clientName, notifyDevicesInternal, XNULL,
		XNULL, clientID, phClient);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Client handle = %d", stat, *phClient);

	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_UnregisterClient(DEVICEMAN_CLIENT_HANDLE hClient)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_UnregisterClient)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u,"Deviceman client handle = %d", hClient);

	stat = DEVICEMAN_UnregisterClient(hClient);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											  DEVICEMAN_DEVICE device,
											  XBOOL isPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_SetClientPowerNeed)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_3(0u,"Deviceman client handle = %d, Device = %d, Is power needed = %d",
		hClient, device, isPowerNeeded);

	stat = DEVICEMAN_SetClientPowerNeed(hClient, device, isPowerNeeded);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											  DEVICEMAN_DEVICE device,
											  XBOOL * pIsPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetClientPowerNeed)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_2(0u,"Deviceman client handle = %d, Device = %d", hClient, device);

	stat = DEVICEMAN_GetClientPowerNeed(hClient, device, pIsPowerNeeded);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, is power needed = %d", stat, *pIsPowerNeeded);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
										 DEVICEMAN_POWER_STATE * pPowerState)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetPowerState)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u,"Device = %d", device);

	stat = DEVICEMAN_GetPowerState(device, pPowerState);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, power state = %d", stat, *pPowerState);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_SetDSTInterval(XULONG nDSTInterval)
{
	return X_OK;
}

/*---------------------------------------------------------------------------*/
/*----------------- private functions ---------------------------------------*/
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_InitInfo(DEVICEMAN_WRAPPER_USER_INFO* pDevicemanWrapperInfo)
{
	if(pDevicemanWrapperInfo != XNULL)
	{
		pDevicemanWrapperInfo->hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
		pDevicemanWrapperInfo->hXDevmanHandle = XDEVMAN_ILLEGAL_HANDLE;
		strcpy(pDevicemanWrapperInfo->clientName,"");
		pDevicemanWrapperInfo->notifyFunc = XNULL;
		pDevicemanWrapperInfo->nClientID = XCLIENT_ILLEGAL_ID;
		pDevicemanWrapperInfo->clientData = XNULL;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL DevicemanWrapper_IsEntryFree(DEVICEMAN_WRAPPER_USER_INFO* pDevicemanWrapperInfo)
{
	if(pDevicemanWrapperInfo == XNULL)
	{
		return XFALSE;
	}

	if(pDevicemanWrapperInfo->hClient == DEVICEMAN_CLIENT_HANDLE_INVALID)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

#if 0
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DevicemanWrapper_FindEntryByXDevmanHandle(XDEVMAN_USER_HANDLE hXDevmanHandle,
														  DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo)
{
	int i = 0;

	if((hXDevmanHandle == XDEVMAN_ILLEGAL_HANDLE) || (ppDevicemanWrapperInfo == XNULL))
	{
		return DEVICEMAN_ERROR;
	}

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
		{
			if(DevicemanClients[i].hXDevmanHandle == hXDevmanHandle)
			{
				*ppDevicemanWrapperInfo = DevicemanClients+i;
				return X_OK;
			}
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DevicemanWrapper_FindEntryByDevicemanHandle(DEVICEMAN_CLIENT_HANDLE hClient,
															DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo)
{
	int i = 0;

	if((hClient == DEVICEMAN_CLIENT_HANDLE_INVALID) || (ppDevicemanWrapperInfo == XNULL))
	{
		return DEVICEMAN_ERROR;
	}

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
		{
			if(DevicemanClients[i].hClient == hClient)
			{
				*ppDevicemanWrapperInfo = DevicemanClients+i;
				return X_OK;
			}
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DevicemanWrapper_FindFreeEntry(DEVICEMAN_WRAPPER_USER_INFO** ppDevicemanWrapperInfo)
{
	int i = 0;

	if(ppDevicemanWrapperInfo == XNULL)
	{
		return DEVICEMAN_ERROR;
	}

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XTRUE)
		{
			*ppDevicemanWrapperInfo = DevicemanClients+i;
			return X_OK;
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DevicemanWrapper_GetDeviceDisk1(XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices)
{
	XDEBUG_DEFINE_FUNC(DevicemanWrapper_GetDeviceDisk1)

	XSTATUS status = X_OK;
	XUSHORT nReturnedDevicesNum = 0;

	if(phLDevices == XNULL)
	{
		return DEVICEMAN_ERROR;
	}

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
		phLDevices, &nReturnedDevicesNum);
	XERR_GO(status == X_OK);

	if(nReturnedDevicesNum < 1)
	{
		status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
			phLDevices, &nReturnedDevicesNum);
	}
	XERR_GO(status == X_OK);

	XDEBUG_EXIT_POINT;

	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}
	else if(nReturnedDevicesNum < 1)
	{
		status = DEVICEMAN_ERROR;
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_RegisterClientInternal(XCHAR * clientName,
												 XULONG notifyDevices,
												 DEVICEMAN_NOTIFY_CALLBACK notifyFunc,
												 void * clientData,
												 XCLIENT_ID nClientID,
												 DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_RegisterClientInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	char * clientName2;
	XDEVMAN_USER_HANDLE hUser = XDEVMAN_ILLEGAL_HANDLE;
	DEVICEMAN_WRAPPER_USER_INFO* pInfo = XNULL;
	int i = 0;

	XDEVMAN_Lock(&lock_status, &status);

	clientName2 = ((char *) clientName == XNULL) ? "(NULL)" : (char *) clientName; /* protect against NULL names */

	*phClient = DEVICEMAN_CLIENT_HANDLE_INVALID;


	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
		{
			if(strcmp(DevicemanClients[i].clientName, clientName2) == 0)
			{
				pInfo = DevicemanClients+i;
				break;
			}
		}
	}

	if(pInfo == XNULL)
	{
		status = DevicemanWrapper_FindFreeEntry(&pInfo);
	}
	XERR_GO(status == X_OK);

	if(pInfo == XNULL)
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);

	if(pInfo->hClient == DEVICEMAN_CLIENT_HANDLE_INVALID)
	{
		pInfo->hClient=LastClientHandle++;
	}
	*phClient = pInfo->hClient;

	if(notifyDevices == F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES)
	{
		status = XDEVMAN_AddDevicesNativeUserInternal(clientName, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
			DEVICEMAN_WRAPPER_Notify, pInfo->hClient,XFALSE, &hUser);
	}
	else if((notifyDevices &
		F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(E_DEVICEMAN_DEVICE_DISK1)) != 0)
	{
		status = XDEVMAN_AddDevicesNativeUserInternal(clientName, E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
			DEVICEMAN_WRAPPER_Notify, pInfo->hClient,XFALSE, &hUser);
		XERR_GO(status == X_OK);

		status = XDEVMAN_AddDevicesNativeUserInternal(clientName, E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
			DEVICEMAN_WRAPPER_Notify, 0, XFALSE,&hUser);
	}
	else
	{
		status = DEVICEMAN_ERROR;
	}
	XERR_GO(status == X_OK);



	pInfo->hXDevmanHandle = hUser;
	pInfo->notifyFunc = notifyFunc;
	strncpy(pInfo->clientName, clientName2, XDEVMAN_MAX_USER_NAME_LENGTH);
	pInfo->clientData = clientData;
	pInfo->nClientID = nClientID;

	XDEBUG_EXIT_POINT;

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	if(status != X_OK)
	{
		status = DEVICEMAN_ERROR;
	}
	return status;
}

PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
												XUSHORT commandTag,
												DEVICEMAN_COMMAND_STATUS commandStatus)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_CommandStatusCallback)

	XDEBUG_LOW_REPORT_3(0u, "%x  %d  %d \n",hClient,commandTag,commandStatus);
	XDEVMAN_ManipulateClientNotification4DiskSuspend(XFALSE);

	return XSTATUS_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DEVICEMAN_WRAPPER_Notify(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									  XDEVMAN_STATE_TYPE eStateType,
									  XUSHORT oldState,
									  XUSHORT newState,
									  XULONG nData)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_WRAPPER_Notify)

	XSTATUS status = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	int i = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;
	DEVICEMAN_POWER_STATE prevPowerState = E_DEVICEMAN_POWER_STATE_UNDEF;
	XNOTIFY_PAYLOAD payload;
	XMSG msg;
	XULONG nNotificationID = XDEVMAN_ILLEGAL_HANDLE;
	XLONG eventData1, eventData2; /* for clients notify function */
	DEVICEMAN_NOTIFY notifytype;

	status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
	XERR_GO(status == X_OK);


	/*Need to check both logical device handle,to avoid notification skipping in case of ext2*/
	if( (phLDevices[0] == hDevice) || (phLDevices[1] == hDevice))
	{
		status = XDEVMAN_GetDeviceInfo(hDevice, &deviceInfo);
		XERR_GO(status == X_OK);
		if ( eStateType == XDEVMAN_STATE_TYPE_DISK_SUSPEND || eStateType == XDEVMAN_STATE_TYPE_RELEASE_DISK)
		{

		if ( eStateType == XDEVMAN_STATE_TYPE_DISK_SUSPEND )
		{
				notifytype = E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS;
			}
			else
			{
				notifytype = E_DEVICEMAN_NOTIFY_RELEASE_DISK;
			}

			eventData1 = PACK_NOTIFY_DATA_BYTE(notifytype, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
			eventData2 = 100;

			for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
			{
				if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
				{
					XDEBUG_LOW_REPORT_4(0u,"hClient[%d]= %d,name[%d]=%s\n",i,DevicemanClients[i].hClient,
																		i,DevicemanClients[i].clientName );
					if(DevicemanClients[i].hClient == nData)
					{
						XDEBUG_LOW_REPORT_2(0u,"notifyFunc=0x%x,newState=0x%x\n",
														DevicemanClients[i].notifyFunc,
														eventData1 );
						/* TBD do we want to filter by event type also ? */
						if (DevicemanClients[i].notifyFunc != XNULL) /* client does not have a notify function */
						{
							XDEVMAN_ManipulateClientNotification4DiskSuspend(XTRUE);
							/* call client notify function */
							if (DevicemanClients[i].notifyFunc == DEVICEMAN_NOTIFY_CALLBACK_DEFAULT) /* client uses default notify function */
							{
								if (DefaultNotifyFunc != XNULL)
								{
									(* DefaultNotifyFunc) (DevicemanClients[i].clientData,eventData1,eventData2);
								}
							}
							else /* client has a notify function */
							{
								(* DevicemanClients[i].notifyFunc)(DevicemanClients[i].clientData, eventData1,eventData2);
							}
						}
						break;
					}
				}
			}
		}
		else if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			/* do not take to the account possible errors nLastErrorStatus if device already in the ON state
			otherwise the device in any case will be not accessible due to OFF state*/
			if((deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON) &&
				((XDEVMAN_DISK_ACTIVATION_STATE)(oldState) == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE))
			{
				prevPowerState = E_DEVICEMAN_POWER_STATE_ON;
			}
			else
			{
				prevPowerState = E_DEVICEMAN_POWER_STATE_OFF;
			}
			if((deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON) &&
				(deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE))
			{
				powerState = E_DEVICEMAN_POWER_STATE_ON;
			}
			else
			{
				powerState = E_DEVICEMAN_POWER_STATE_OFF;
			}
		}
		else if (eStateType == XDEVMAN_STATE_TYPE_POWER)
		{
			prevPowerState = oldState;
			powerState = newState;
		}
		else
		{
			prevPowerState = powerState;
		}

		/* we do not want to send notification on every activation state change */
		if(prevPowerState != powerState)/*!((prevPowerState == E_DEVICEMAN_POWER_STATE_OFF)&&(powerState == E_DEVICEMAN_POWER_STATE_OFF))*/
		{
			for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
			{
				if(DevicemanWrapper_IsEntryFree(DevicemanClients+i) == XFALSE)
				{
					if(DevicemanClients[i].hClient == nData)
					{
						payload.result.unsigned_short_val[0] = prevPowerState;
						payload.result.unsigned_short_val[1] = powerState;
						status = XDEVMAN_NOTIFICATION_QUEUE_Push(E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED,
							DevicemanClients[i].nClientID, E_DEVICEMAN_DEVICE_DISK1, payload.result,
							&nNotificationID);

						if(status == X_OK)
						{
							msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
							msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
							msg.info.l[0] = nNotificationID;
							status = XDEVMAN_SendMessage(&msg);
						}

						/* TBD do we want to filter by event type also ? */
						if (DevicemanClients[i].notifyFunc != XNULL) /* client does not have a notify function */
						{
							eventData1 = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0); /* for event notify */
							eventData2 = PACK_NOTIFY_DATA_SHORT(powerState, prevPowerState); /* save states for event notify */

							/* call client notify function */
							if (DevicemanClients[i].notifyFunc == DEVICEMAN_NOTIFY_CALLBACK_DEFAULT) /* client uses default notify function */
							{
								if (DefaultNotifyFunc != XNULL)
								{
									(* DefaultNotifyFunc) (DevicemanClients[i].clientData, eventData1, eventData2);
								}
							}
							else /* client has a notify function */
							{
								(* DevicemanClients[i].notifyFunc) (DevicemanClients[i].clientData, eventData1, eventData2);
							}
						}
						break;
					}
				}
			}
		}
	}

	XDEBUG_EXIT_POINT;

}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: This API is to get the PVR capable Logical device info from physical connected devices
  \Parameters:
      \- phDeviceInfo : physical device info in which logical devices are found
      \- logDeviceInfo : logical device info for which pvr capbility is found
      \-.logicalDevIndex: Index at which logical device is found for the corresponding physical device
  \Returns: DEVICEMAN_ERROR if device is not found or XSTATUS_OK if device si found
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS DEVICEMAN_GetPVRCapableDevInfo ( XDEVMAN_PHYSICAL_DEVICE_INFO *phDeviceInfo, XDEVMAN_LOGICAL_DEVICE_INFO *logDeviceInfo, XUSHORT *logicalDevIndex)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPVRCapableDevInfo);
    XSTATUS status = DEVICEMAN_ERROR;

    if((phDeviceInfo != XNULL) && (logDeviceInfo != XNULL) && (logicalDevIndex != XNULL))
    {
        XBOOL isLogicalDevFound = XFALSE;
        XUSHORT returnedDevicesNum = 0;
        XUSHORT nPhysicalDevNum = 0;
        XUSHORT nLogicalDevNum = 0;
        XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevices[XDEVMAN_MAX_DEVICES];

        status = XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC, hPDevices, &returnedDevicesNum);
        XERR_GO(status == XSTATUS_OK);

        for (nPhysicalDevNum = 0; nPhysicalDevNum < returnedDevicesNum; nPhysicalDevNum++)
        {
            if (hPDevices[nPhysicalDevNum] == XDEVMAN_ILLEGAL_HANDLE)
            {
                XDEBUG_WARNING_1 (0u,"Got illegal device handle in index %d for physical device. contiune to next device ",nPhysicalDevNum);
                XDEBUG_ASSERT_ZERO("hPDevices[nPhysicalDevNum] == XDEVMAN_ILLEGAL_HANDLE");
                continue;
            }
            status = XDEVMAN_GetPhysicalDeviceInfo(hPDevices[nPhysicalDevNum], phDeviceInfo);
            XERR_GO(status == XSTATUS_OK);

            XDEBUG_LOW_REPORT_3(0u, "Physical device handle =%d, number of logical devices =%d, stat =%d\n", 
                                                    hPDevices[nPhysicalDevNum], phDeviceInfo->nLogicalDevicesNum, status);
            for (nLogicalDevNum = 0; nLogicalDevNum < phDeviceInfo->nLogicalDevicesNum; nLogicalDevNum++)
            {
                if (phDeviceInfo->phLDevices[nLogicalDevNum] != XDEVMAN_ILLEGAL_HANDLE)
                {
                    status = XDEVMAN_GetDeviceInfo(phDeviceInfo->phLDevices[nLogicalDevNum], logDeviceInfo);
                    if (status == X_OK)
                    {
                        XDEBUG_LOW_REPORT_5(0u,"Dev Info: handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,stat =%d\n", 
                                                               phDeviceInfo->phLDevices[nLogicalDevNum],
                                                               logDeviceInfo->deviceSpec.diskInfo.diskLabel, 
                                                               logDeviceInfo->deviceSpec.diskInfo.driveLetter, 
                                                               logDeviceInfo->nCapabilitiesFlags,
                                                               status);
                        if (((logDeviceInfo->nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR))
                        {
                            isLogicalDevFound = XTRUE;
                            *logicalDevIndex = nLogicalDevNum;
                            break;
                        }
                    }
                }
            }
            if(isLogicalDevFound == XTRUE)
            {
                status = XSTATUS_OK;
                break;
            }
            else
            {
                status = DEVICEMAN_ERROR;
            }
        }
    }

    XDEBUG_EXIT_POINT;
    return status;
}

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO

PUBFUNC XSTATUS DEVICEMAN_GetLastDiskSpinDownTime( DEVICEMAN_DEVICE device, XTIME* last_disk_spin_down )
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastDiskSpinDownTime);
    XSTATUS	status = DEVICEMAN_ERROR;

    if ( last_disk_spin_down != XNULL )
    {
        status = XDEVMAN_RetrieveLastDiskSpinDownTime( (XULONG)device,(void*)last_disk_spin_down);
    }
    return status;
}

PUBFUNC XSTATUS DEVICEMAN_GetLastHDDFormatTime ( DEVICEMAN_DEVICE device, XTIME* last_hdd_format_time )
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastHDDFormatTime);
    XSTATUS status = DEVICEMAN_ERROR;

    if ( last_hdd_format_time != XNULL )
    {
        XTVFSSTATUS fsStat = XTVFS_SUCCEED;
        xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
        char xfsDevmanFileName[28] = "";
        int numBytesRead = 0;
        XBOOL isDir = XFALSE;
        XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
        XDEVMAN_PHYSICAL_DEVICE_INFO phDeviceInfo = {0};
        XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo = {0};
        XUSHORT logicalDevIndex = 0;

        status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
        XERR_GO(status == XSTATUS_OK);

    /*This need to be checked later as API is returning error when DEVICEMAN_CLIENT_HANDLE hClient is passed as 0 
    Also this API is to be called to wake up the hdd from spin down state. During HDD format, HDD will not be in spin down state hence commented*/
#if 0
        status = DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XTRUE);
        XERR_GO(status == XSTATUS_OK);
#endif
        status = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON);
        XERR_GO(status == XSTATUS_OK);

        status = DEVICEMAN_GetPVRCapableDevInfo(&phDeviceInfo, &logDeviceInfo, &logicalDevIndex);
        XERR_GO(status == XSTATUS_OK);

        sprintf ( xfsDevmanFileName,"%s\\%s",logDeviceInfo.deviceSpec.diskInfo.driveLetter,DEVICEMAN_LAST_HDD_FORMAT_FILE);
        fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
        XERR_GO(fsStat == XTVFS_SUCCEED);

        /* do not check status here, because it is possible that the file does not exist */
        fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_RD_ONLY,0, &xfsDevmanFile) ;
        XERR_GO(fsStat == XTVFS_SUCCEED);

        fsStat = XTVFS_ReadEx(xfsDevmanFile,(char *)last_hdd_format_time,sizeof(XTIME),&numBytesRead);
        XERR_GO(fsStat == XTVFS_SUCCEED);
        XERR_GO(numBytesRead == sizeof(XTIME));
        XDEBUG_LOW_REPORT_1(0U,"Last HDD Format Time in UTC = %d\n",last_hdd_format_time->time);

        XDEBUG_EXIT_POINT;
        if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
        {
            XTVFS_Close(xfsDevmanFile);
        }

    /*This need to be checked later as API is returning error when DEVICEMAN_CLIENT_HANDLE hClient is passed as 0 
    Reset power need to False*/
#if 0
            status |= DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XFALSE);
#endif
    }

    return status;
}

PUBFUNC XSTATUS DEVICEMAN_UpdateLastHDDFormatTime ( void )
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_UpdateLastHDDFormatTime);
    XSTATUS status = DEVICEMAN_ERROR;
    XTVFSSTATUS fsStat = XTVFS_SUCCEED;
    xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
    char xfsDevmanFileName[28] = "";
    int numBytesWritten = 0;
    XBOOL isDir = XFALSE;
    XTIME lastHDDFormatTimeInUTC = {0,0};
    XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
    XDEVMAN_PHYSICAL_DEVICE_INFO phDeviceInfo = {0};
    XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo = {0};
    XUSHORT logicalDevIndex = 0;

    status = DevicemanWrapper_GetDeviceDisk1(phLDevices);
    XERR_GO(status == XSTATUS_OK);

    /*This need to be checked later as API is returning error when DEVICEMAN_CLIENT_HANDLE, hClient is passed as 0 
    Also this API is to be called to wake up the hdd from spin down state. During HDD format, HDD will not be in spin down state hence commented*/
#if 0
    status = DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XTRUE);
    XERR_GO(status == XSTATUS_OK);
#endif
    status = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON);
    XERR_GO(status == XSTATUS_OK);

    status = DEVICEMAN_GetPVRCapableDevInfo(&phDeviceInfo, &logDeviceInfo, &logicalDevIndex);
    XERR_GO(status == XSTATUS_OK);

    sprintf ( xfsDevmanFileName,"%s\\%s",logDeviceInfo.deviceSpec.diskInfo.driveLetter,DEVICEMAN_LAST_HDD_FORMAT_FILE);
    fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
    if(fsStat == XTVFS_SUCCEED)
    {
        XTVFS_Delete(xfsDevmanFileName);
    }

    /* do not check status here, because it is possible that the file does not exist */
    fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanFile) ;
    XERR_GO(fsStat == XTVFS_SUCCEED);

    status = TDATE_GetCurrent(&lastHDDFormatTimeInUTC);
    XERR_GO(status == XSTATUS_OK);

    fsStat = XTVFS_WriteEx(xfsDevmanFile, (char *)&lastHDDFormatTimeInUTC, sizeof(XTIME),&numBytesWritten);
    XERR_GO(fsStat == XTVFS_SUCCEED);
    XERR_GO(numBytesWritten == sizeof(XTIME));

    /* just try to flush it without errors check */
    XTVFS_Flush(xfsDevmanFile);

    XDEBUG_EXIT_POINT;
    if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
    {
        XTVFS_Close(xfsDevmanFile);
    }

    /*This need to be checked later as API is returning error when DEVICEMAN_CLIENT_HANDLE, hClient is passed as 0 
    Reset power need to False*/
#if 0
        status |= DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XFALSE);
#endif

    return status;
}
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

