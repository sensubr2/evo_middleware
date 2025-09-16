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
#include "xdevman_int.h"
#include "xdevman_xtv.h"
#include "xdev_manager.h"
#include "deviceman.h"
#include "deviceman_common.h"
#include "tdate.h"
#include "deviceman_version.h"
#include "xtvfsapi.h"
#include "xutils_low.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
#define XDEVMAN_INTERNAL_DISK_LABEL "INTERNAL.DSK"

#define XDEVMAN_INTERNAL_DRIVE_LETTER "A:"

typedef struct _XDEVMAN_WRAPPER_USER_INFO
{
	DEVICEMAN_CLIENT_HANDLE hClient;
	XDEVMAN_USER_HANDLE hXDevmanHandle;
	char	clientName[XDEVMAN_MAX_USER_NAME_LENGTH];		/* client name - for debug purposes */
	XDEVMAN_NATIVE_USER_CALLBACK	notifyFunc;		/* client notify function */
	XULONG nUserData;
}XDEVMAN_WRAPPER_USER_INFO;
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string for WHAT.COM */
const char *XDEV_VersionString = XTVSER_VERSION_STRING("DeviceMan", DEVICEMAN_VERSION);


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
XDEVMAN_WRAPPER_USER_INFO XDevmanWrapperUsers[DEVICEMAN_MAX_CLIENTS];
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER

PUBFUNC XSTATUS DEVICEMAN_RegisterClientInternal(_in_ XCHAR * clientName,
	_in_ XCLIENT_ID nClientID, _in_ XULONG notifyDevices,
	_in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc, _in_ void * clientData,
	_in_ XBOOL isXtvClient, _out_ DEVICEMAN_CLIENT_HANDLE * phClient);

XUSHORT ConvertPowerStateFormat(DEVICEMAN_POWER_STATE powerState);

void XDEVMAN_WRAPPER_Notify(void* XDevmanWrapperUser,
	XLONG eventData1, XLONG eventData2);

XSTATUS XDEVMAN_AddDevicesNativeUserCommon(XCHAR* pcUserName,
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
	XULONG nUserData,XUSHORT* pnStoredItem);

PUBFUNC XSTATUS DEVICEMAN_DiskSuspendClientNotified();
PUBFUNC XSTATUS NotifyClientsForDiskSuspend();


#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)		/* debug code needs to be generated */
static void SetDST(unsigned long minutes)
{
	XDEBUG_DEFINE_FUNC(SetDST)
	XDEBUG_LOW_REPORT_1(0u, "Calling SetDST to %d minutes", minutes);
	XDEVMAN_SetDSTInterval(minutes*TD_MINUTE);
}
#endif

XSTATUS XDEVMAN_Init()
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_Init)

	XSTATUS status = X_OK;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	int i = 0;
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)		/* debug code needs to be generated */
	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		XDEBUG_REGISTER(XDEV, XFALSE, NORMAL_DEBUG, XDEV_VersionString, SetDST);
	#else
		XDEBUG_REGISTER(XDEV, XTRUE, NORMAL_DEBUG, XDEV_VersionString, SetDST);
	#endif
	XDEBUG_LOW_REPORT_0(0u, "Registered UNIT test");
#endif
	XDEBUG_APIENTER_0(0u, "started");

	status = DEVICEMAN_Init();

	if(status == X_OK)
	{
		status = XDEVMAN_InitInternal();
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		XDevmanWrapperUsers[i].hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
		XDevmanWrapperUsers[i].hXDevmanHandle = XDEVMAN_ILLEGAL_HANDLE;
		strncpy(XDevmanWrapperUsers[i].clientName, "", XDEVMAN_MAX_USER_NAME_LENGTH);
		XDevmanWrapperUsers[i].notifyFunc = XNULL;
		XDevmanWrapperUsers[i].nUserData = 0;
	}
#endif
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}


XSTATUS XDEVMAN_Term()
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_Term)

	XSTATUS status = X_OK;

	XDEBUG_APIENTER_0(0u, "started");

	status = XDEVMAN_TermInternal();

	if(status == X_OK)
	{
		status = DEVICEMAN_Shut();
	}
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return status;
}


XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName,
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
							   XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesUser)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT nStoredItem = 0xFFFF;
#endif

#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_EAPIENTER_3(0u,"Entering: user: %s, deviceType: %d handle pointer: 0x%x", pcUserName, deviceType, phDeviceUser);
#else
	XDEBUG_EAPIENTER_3(0u,"Entering: user: %s, deviceType: %d handle pointer: 0x%x", pcUserName, deviceType, (unsigned int)phDeviceUser);
#endif

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(status == X_OK)
	{
		status = XDEVMAN_AddDevicesNativeUserCommon(pcUserName, deviceType,
			XNULL, 0, &nStoredItem);
	}
#endif

	if(status == X_OK)
	{
		status = XDEVMAN_AddDevicesUserInternal(pcUserName, deviceType,phDeviceUser);
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((status == X_OK) && (nStoredItem != 0xFFFF) &&
		(*phDeviceUser != XDEVMAN_ILLEGAL_HANDLE))
	{
		XDevmanWrapperUsers[nStoredItem].hXDevmanHandle = *phDeviceUser;
	}
#endif

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Device user handle = %ld",
		status, *phDeviceUser);

	return status;
}

XSTATUS XDEVMAN_AddDevicesNativeUser(XCHAR* pcUserName,
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesNativeUser)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT nStoredItem = 0xFFFF;
#endif

	XDEBUG_APIENTER_4(0u, "User name = %s, Device type = %d, User data = %ld cbkNotify = 0x%x\n",
		pcUserName==XNULL?"XNULL":(char*)pcUserName, deviceType, nUserData, cbkNotify );

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST) ||
		(cbkNotify == XNULL))
	{
		XDEBUG_APIEXIT_1(0u, "Invalid parameter is supplied, status = %d", XDEVMAN_ERR_INVALID_PARAM);

		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(status == X_OK)
	{
		status = XDEVMAN_AddDevicesNativeUserCommon(pcUserName, deviceType,
			cbkNotify, nUserData, &nStoredItem);
	}
#endif

	if(status == X_OK)
	{
		status = XDEVMAN_AddDevicesNativeUserInternal(pcUserName, deviceType,
			cbkNotify, nUserData, XTRUE,phDeviceUser);
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((status == X_OK) && (nStoredItem != 0xFFFF) &&
		(*phDeviceUser != XDEVMAN_ILLEGAL_HANDLE))
	{
		XDevmanWrapperUsers[nStoredItem].hXDevmanHandle = *phDeviceUser;
	}
#endif

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, User handle = %ld", status, *phDeviceUser);

	return status;
}



XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser,
								  XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RemoveDevicesUser)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
#endif

	XDEBUG_EAPIENTER_2(0u,"Device user handle: %d, deviceType: %d", hDeviceUser, deviceType);

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL))
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(XDevmanWrapperUsers[i].hXDevmanHandle == hDeviceUser))
			{
				status = DEVICEMAN_UnregisterClient(XDevmanWrapperUsers[i].hClient);
				if(status == X_OK)
				{
					XDevmanWrapperUsers[i].hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
					XDevmanWrapperUsers[i].hXDevmanHandle = XDEVMAN_ILLEGAL_HANDLE;
					memset(XDevmanWrapperUsers[i].clientName, 0, XDEVMAN_MAX_USER_NAME_LENGTH);
					XDevmanWrapperUsers[i].notifyFunc=XNULL;
					XDevmanWrapperUsers[i].nUserData = 0;
					break;
				}
			}
		}
	}
#endif

	if(status == X_OK)
	{
		status = XDEVMAN_RemoveDevicesUserInternal(hDeviceUser, deviceType);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices,
									XUSHORT* pReturnedDevicesNum)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedDevices)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_HIGH_REPORT_1(0u,"Device Type: %d", deviceType);

	if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST) ||
		(phLDevices == XNULL) || (pReturnedDevicesNum == XNULL))
	{
		XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pReturnedDevicesNum = 0;

	if(status == X_OK)
	{
		status = XDEVMAN_GetConnectedDevicesInternal(deviceType, phLDevices,
			pReturnedDevicesNum);
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL))
	{
		phLDevices[*pReturnedDevicesNum]=XDEVMAN_INTERNAL_DISK_HANDLE;
		(*pReturnedDevicesNum)++;
	}
#endif

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, Devices number = %d",
		status, *pReturnedDevicesNum);

	return status;
}

#ifdef XTVSER_CONFIG_PROJECT_MOR
XSTATUS XDEVMAN_GetDeviceExtendedErrorInfo (
													 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
													 _in_ XSTATUS last_operation_error,
													 _out_ XSTATUS *extended_error_code )
{

	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedDevices)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_HIGH_REPORT_1(0u,"Device handle: %d", hLDevice);


	XERR_CHECK_RAISE_S(((hLDevice != XDEVMAN_ILLEGAL_HANDLE) && (extended_error_code != XNULL)), status, XDEVMAN_ERR_INVALID_PARAM);
	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
		if ( hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE )
		{
			*extended_error_code = XUTIL_GetFatalExtendedError();
		}
		else
#endif /*!XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER */
		{
			status = XDEVMAN_EXPANSION_DISK_GetExtendedError(hLDevice,last_operation_error,extended_error_code);
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_3(0u, "Finished with status = %d, last_operation_error = %d, extended_error_code = %d",
		status, last_operation_error, *extended_error_code);

	return status;
}
#endif /* XTVSER_CONFIG_PROJECT_MOR */


XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceInfo)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;
#endif

	XDEBUG_HIGH_REPORT_1(0u,"Device handle: %d", hLDevice);

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE) || (pDeviceInfo == XNULL))
	{
		XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		if(status == X_OK)
		{
			status = DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1, &powerState);
		}

		if(status == X_OK)
		{
			pDeviceInfo->deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL;
			pDeviceInfo->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE|
				XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR;
			pDeviceInfo->nLastErrorStatus = X_OK;
			pDeviceInfo->isPrepareDisconnection = XFALSE;
			pDeviceInfo->DeviceStates.DiskStates.ActivationState = XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE;
			pDeviceInfo->DeviceStates.DiskStates.ExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
			if(powerState == E_DEVICEMAN_POWER_STATE_ON)
			{
				pDeviceInfo->DeviceStates.DiskStates.PowerState = E_XDEVMAN_POWER_STATE_ON;
			}
			else
			{
				pDeviceInfo->DeviceStates.DiskStates.PowerState = E_XDEVMAN_POWER_STATE_SAVE;
			}
			strncpy((char*)(pDeviceInfo->deviceSpec.diskInfo.driveLetter),
				XDEVMAN_INTERNAL_DRIVE_LETTER, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
			strncpy((char*)(pDeviceInfo->deviceSpec.diskInfo.diskLabel),
				XDEVMAN_INTERNAL_DISK_LABEL, XTV_DISK_LABEL_LENGTH);
		}
	}
	else
#endif
	{
		status = XDEVMAN_GetDeviceInfoInternal(hLDevice,pDeviceInfo);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_HIGH_REPORT_5(0u, "Finished with status = %d, Devices type = %d, Capabilities = 0x%x, \
		Last error = %d, isPrepareDisconnection = %d", status, pDeviceInfo->deviceType,
		pDeviceInfo->nCapabilitiesFlags, pDeviceInfo->nLastErrorStatus, pDeviceInfo->isPrepareDisconnection);

	return status;
}

XSTATUS XDEVMAN_GetLogicalDeviceProp(
                 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, /* Logical device handle */
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop, /* value of the property being  queried */
                 _in_out_ XDATA *value)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetLogicalDeviceProp)

    XSTATUS status = X_OK;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_HIGH_REPORT_1(0u,"Device handle: %d", hLDevice);

    if(hLDevice == XDEVMAN_ILLEGAL_HANDLE)
    {
        XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
        return XDEVMAN_ERR_INVALID_PARAM;
    }

    XDEVMAN_Lock(&lock_status, &status);

    status = XDEVMAN_GetLogicalDevicePropInternal(hLDevice, prop, value);


    XDEVMAN_Unlock(&lock_status);
    XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", status);
#else
    if(prop == XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL)
    {
		XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo = { 0 };

        status = XDEVMAN_GetDeviceInfo(hLDevice, &deviceInfo );
        if(XSTATUS_OK == status)
        {
            strncpy((char*)value->data,
                   (char*)deviceInfo.deviceSpec.diskInfo.diskLabel,
                   XTV_DISK_LABEL_LENGTH);
        }
    }
    else
	{
        status = XSTATUS_NOT_SUPPORTED;
    }
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
    return status;
}


XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo,
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandle)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_HIGH_REPORT_1(0u,"Search key: %d", pInfo->key);

	if((pInfo == XNULL)||(phLDevice == XNULL))
	{
		XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((pInfo->key == E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER) &&
		(strncmp((char*)(pInfo->value.driveLetter), XDEVMAN_INTERNAL_DRIVE_LETTER,
		XDEVMAN_MAX_DRIVE_LETTER_LENGTH)==0))
	{
		*phLDevice = XDEVMAN_INTERNAL_DISK_HANDLE;
	}
	else if((pInfo->key == E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL)&&
		(strncmp((char*)(pInfo->value.diskLabel), XDEVMAN_INTERNAL_DISK_LABEL,
		XTV_DISK_LABEL_LENGTH)==0))
	{
		*phLDevice = XDEVMAN_INTERNAL_DISK_HANDLE;
	}
	else
#endif
	{
		status = XDEVMAN_FindLogicalDeviceHandleInternal(pInfo, phLDevice);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, Devices handle = %d", status, *phLDevice);

	return status;
}

XSTATUS XDEVMAN_SetPowerSaveMode(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
								 XDEVMAN_POWER_SAVE_MODE powerSaveMode)
{
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	return X_OK;
#else
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetPowerSaveMode)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
	XUSHORT nFoundItem = 0;
	XBOOL bFound = XFALSE;
#endif

	XDEBUG_APIENTER_2(0u, "hLDevice: %d powerSaveMode: %d\n", hLDevice, powerSaveMode);

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE)||
		(powerSaveMode == E_XDEVMAN_POWER_SAVE_MODE_UNDEF) ||
		(powerSaveMode >= E_XDEVMAN_POWER_SAVE_MODE_LAST))
	{
		XDEBUG_APIEXIT_1(0u, "Invalid parameter is supplied,  status = %d", status);

		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if(XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID)
			{
				nFoundItem = i;
				bFound = XTRUE;
				break;
			}
		}

		if(bFound == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("At least one device user should exist before power save mode set!");
		}
		else
		{
			if(powerSaveMode == E_XDEVMAN_POWER_SAVE_MODE_ON)
			{
				status = DEVICEMAN_SetClientPowerSave(XDevmanWrapperUsers[nFoundItem].hClient,
					E_DEVICEMAN_DEVICE_DISK1,XTRUE);
			}
			else if(powerSaveMode == E_XDEVMAN_POWER_SAVE_MODE_OFF)
			{
				status = DEVICEMAN_SetClientPowerSave(XDevmanWrapperUsers[nFoundItem].hClient,
					E_DEVICEMAN_DEVICE_DISK1,XFALSE);
			}
			else
			{
				XDEBUG_ASSERT_ZERO("Not supported power save mode is requested!");
			}
		}
	}
	else
#endif
	{
#ifdef XTVSER_CONFIG_PROJECT_MOR
		XDEVMAN_SetPowerSaveInternal( hLDevice,powerSaveMode );
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return status;
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
}

XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser,
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
							  XDEVMAN_DEVICE_NEED deviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDeviceNeed)

	XSTATUS status = X_OK;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
	XUSHORT nFoundItem = 0;
	XBOOL bFound = XFALSE;
#endif

	XDEBUG_EAPIENTER_3(0u, "hDeviceUser: %ld hLDevice: %ld deviceNeed: %d\n",
		hDeviceUser, hLDevice, deviceNeed);

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE)||
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE)||
		(deviceNeed == XDEVMAN_DEVICE_NEED_UNDEF) ||
		(deviceNeed >= XDEVMAN_DEVICE_NEED_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(XDevmanWrapperUsers[i].hXDevmanHandle == hDeviceUser))
			{
				nFoundItem = i;
				bFound = XTRUE;
				break;
			}
		}

		if(bFound == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("Device user should exist before request to internal disk need!");
		}
		else
		{
			if(deviceNeed == XDEVMAN_DEVICE_NEED_NONE)
			{
				status = DEVICEMAN_SetClientPowerNeed(XDevmanWrapperUsers[nFoundItem].hClient,
					E_DEVICEMAN_DEVICE_DISK1,XFALSE);
			}
			else if(deviceNeed == XDEVMAN_DEVICE_NEED_SHARE)
			{
				status = DEVICEMAN_SetClientPowerNeed(XDevmanWrapperUsers[nFoundItem].hClient,
					E_DEVICEMAN_DEVICE_DISK1,XTRUE);
			}
			else
			{
				XDEBUG_ASSERT_ZERO("In current version internal disk cannot be requested for exclusive use");
			}

		}
	}
	else
#endif
	{
		status = XDEVMAN_SetDeviceNeedInternal(hDeviceUser, hLDevice, deviceNeed);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);
#endif
	return status;
}

XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser,
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
							  XDEVMAN_DEVICE_NEED* pDeviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceNeed)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
	XUSHORT nFoundItem = 0;
	XBOOL bFound = XFALSE;
	XBOOL isPowerNeeded = XFALSE;
#endif

	XDEBUG_HIGH_REPORT_2(0u, "hDeviceUser: %d hLDevice: %d", hDeviceUser, hLDevice);

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE)||
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE)||
		(pDeviceNeed == XNULL))
	{
		XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pDeviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(XDevmanWrapperUsers[i].hXDevmanHandle == hDeviceUser))
			{
				nFoundItem = i;
				bFound = XTRUE;
				break;
			}
		}

		if(bFound == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("Device user should exist before request to internal disk need!");
		}
		else
		{
			status = DEVICEMAN_GetClientPowerNeed(XDevmanWrapperUsers[nFoundItem].hClient,
				E_DEVICEMAN_DEVICE_DISK1,&isPowerNeeded);

			if(status == X_OK)
			{
				if(isPowerNeeded == XTRUE)
				{
					*pDeviceNeed = XDEVMAN_DEVICE_NEED_SHARE;
				}
				else
				{
					*pDeviceNeed = XDEVMAN_DEVICE_NEED_NONE;
				}
			}
		}
	}
	else
#endif
	{
		status = XDEVMAN_GetDeviceNeedInternal(hDeviceUser, hLDevice, pDeviceNeed);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, Device need = %d", status, *pDeviceNeed);

	return status;

}

XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
									 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
									 XBOOL* pIsReady)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceIsReadyForUser)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
	XBOOL bFound = XFALSE;
	DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;
#endif
	XDEBUG_EAPIENTER_2(0u, "hDeviceUser: %d hLDevice: %d", hDeviceUser, hLDevice);

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE)||
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE)||
		(pIsReady == XNULL))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pIsReady = XFALSE;

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(XDevmanWrapperUsers[i].hXDevmanHandle == hDeviceUser))
			{
				bFound = XTRUE;
				break;
			}
		}

		if(bFound == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("Device user should exist before request to internal disk need!");
		}
		else
		{
			status = DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1,&powerState);

			if(status == X_OK)
			{
				if(powerState == E_DEVICEMAN_POWER_STATE_ON)
				{
					*pIsReady = XTRUE;
				}
				else
				{
					*pIsReady = XFALSE;
				}
			}
		}
	}
	else
#endif
	{
		status = XDEVMAN_DeviceIsReadyForUserInternal(hDeviceUser, hLDevice, pIsReady);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Device is ready = %d", status, *pIsReady);

	return status;
}

XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
						   XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RunProcess)

	XSTATUS status = X_OK;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifdef XTVSER_CONFIG_PROJECT_MOR
	XTVFSSTATUS errorStatus;
	XBOOL	partitionVisibilty = XTRUE;
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
#endif /*XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER*/
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
	int hFormatPBag = -1;
#ifdef XTVSER_USE_HDD_FOR_CI
	XUCHAR partName[16] = "/dev/sda1";
#else
	XUCHAR partName[16] = "/dev/sda2";
#endif /*XTVSER_USE_HDD_FOR_CI*/
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/

	XDEBUG_EAPIENTER_2(0u, "hLDevice: %d, Process type: %d", hLDevice, pProcessInfo->type);

	if((pProcessInfo == XNULL)||(hLDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		switch(pProcessInfo->type)
		{
			case E_XDEVMAN_PROCESS_TYPE_FORMAT:
			{
				XDEVMAN_Lock(&lock_status, &status);
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
				if(status == XSTATUS_OK)
				{
					status =  XTVFS_UnMount(XDEVMAN_INTERNAL_DRIVE_LETTER,XFALSE);
				}
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_UnBind(XDEVMAN_INTERNAL_DRIVE_LETTER);
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_CreatePpartInfoBag(XDEVMAN_INTERNAL_DRIVE_LETTER,&hFormatPBag);
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_BindInfoSetManageVolumeAsPartition(hFormatPBag);
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_SetPpartInfoPartitionType(hFormatPBag, E_XPARTITION_TYPE_STREAM_AND_DATA);
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_Bind ((char*)partName,(char*)partName,(char*)XDEVMAN_INTERNAL_DRIVE_LETTER,hFormatPBag);
				XERR_GO(XTVFS_SUCCEED == status);

				status = XTVFS_FormatEx(XDEVMAN_INTERNAL_DRIVE_LETTER, hFormatPBag);

				if(status != XSTATUS_OK)
				{
					status = XDEVMAN_ERR_DRIVE_FORMAT_FAILED;
				}
				XTVFS_DestroyPpartInfoBag(hFormatPBag);
				hFormatPBag = -1;
#else
				status = XTVFS_Format(XDEVMAN_INTERNAL_DRIVE_LETTER);
#endif /*#define XTVSER_ENABLE_CI_EVERYWHERE*/

#ifdef XTVSER_CONFIG_PROJECT_MOR
				if ( status == XSTATUS_OK )
				{
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
					status = DEVICEMAN_UpdateLastHDDFormatTime( );
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
#ifdef XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS
	/*
	 * When build is not debug_selected or debug.i.e. only in
	 * release mode set partition visibility to false
	 */
#ifndef DEBUG
					partitionVisibilty = XFALSE;
#endif /*!DEBUG*/
#endif /* XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS */
					errorStatus = XTVFS_SetPartitionVisibility(
											(char*)XDEVMAN_INTERNAL_DRIVE_LETTER,
											partitionVisibilty );
					XDEBUG_LOW_REPORT_2(0u,"Partition Visiblity stat for [%s]= %d\n",
												XDEVMAN_INTERNAL_DRIVE_LETTER,
												errorStatus );
					status |= errorStatus;
				}
#endif /* XTVSER_CONFIG_PROJECT_MOR */
				XDEVMAN_Unlock(&lock_status);
			}
			break;

			case E_XDEVMAN_PROCESS_TYPE_DISK_SUSPEND:
			status = NotifyClientsForDiskSuspend(E_XDEVMAN_ACTIVITY_TYPE_DISK_SUSPENDED);
			break;

			case E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK:
			status = NotifyClientsForDiskSuspend(E_XDEVMAN_ACTIVITY_TYPE_RELEASE_DISK);
			break;

			default:
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
		}
	}
	else
#endif
	{
		status = XDEVMAN_RunProcessInternal(hLDevice, pProcessInfo);
	}
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
XDEBUG_EXIT_POINT;
	if ( hFormatPBag != -1 )
	{
		XTVFS_DestroyPpartInfoBag(hFormatPBag);
	}
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/
	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);

	return status;
}

XSTATUS XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
											XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											XULONG nTimeout)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_WaitForDeviceIsReadyForUser)

	XSTATUS status = X_OK;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return status;
#endif
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XUSHORT i = 0;
	XBOOL bFound = XFALSE;
#endif
	XDEBUG_APIENTER_3(0u, "User handle = %d, Device handle = %d, Timeout = %d",
		hDeviceUser, hLDevice, nTimeout);

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE)||
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		XDEBUG_APIEXIT_1(0u, "Invalid parameter is supplied, status = %d", status);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if(hLDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(XDevmanWrapperUsers[i].hXDevmanHandle == hDeviceUser))
			{
				bFound = XTRUE;
				break;
			}
		}

		if(bFound == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("Device user should exist before request to internal disk need!");
		}
		else
		{
			status = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1, E_DEVICEMAN_POWER_STATE_ON);
		}
	}
	else
#endif
	{
		status = XDEVMAN_WaitForDeviceIsReadyForUserInternal(hDeviceUser, hLDevice, nTimeout);
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return status;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetConnectedPhysicalDevices(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType,
											XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices /* \XRPC OUT */,
											XUSHORT* pReturnedDevicesNum /* \XRPC OUT */)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedPhysicalDevices)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_EAPIENTER_1(0u, "Device Type: %d", deviceType);

	if((deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_PHYSICAL_DEVICE_TYPE_LAST) ||
		(phPDevices == XNULL) || (pReturnedDevicesNum == XNULL))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	*pReturnedDevicesNum = 0;

	if(status == X_OK)
	{
		status = XDEVMAN_GetConnectedPhysicalDevicesInternal(deviceType, phPDevices, pReturnedDevicesNum);
	}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL))
	{
		phPDevices[*pReturnedDevicesNum]= XDEVMAN_INTERNAL_DISK_HANDLE;
		(*pReturnedDevicesNum)++;
	}
#endif

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Devices number = %d", status, *pReturnedDevicesNum);

	return status;

}

/*===========================================================================*/
XSTATUS XDEVMAN_GetPhysicalDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetPhysicalDeviceInfo)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_EAPIENTER_1(0u, "hPDevice %d", hPDevice);

	if((hPDevice == XDEVMAN_ILLEGAL_HANDLE) || (pDeviceInfo == XNULL))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
		if(hPDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
		{
			pDeviceInfo->deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC;
			pDeviceInfo->isPermissionExpected = XFALSE;
			pDeviceInfo->isPrepareDisconnection = XFALSE;
			pDeviceInfo->isGenericInfoValid = XFALSE;
			pDeviceInfo->phLDevices[0]=XDEVMAN_INTERNAL_DISK_HANDLE;
			pDeviceInfo->nLogicalDevicesNum=1;
		}
		else
#endif
		{
			status = XDEVMAN_GetPhysicalDeviceInfoInternal(hPDevice,pDeviceInfo);
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_6(0u, "Finished with status = %d, Device type = %d, Is permission expected = %d, \
						  is prepare disconnection = %d, Is generic info valid = %d, logical devices number = %d",
						  status, pDeviceInfo->deviceType,pDeviceInfo->isPermissionExpected,
						  pDeviceInfo->isPrepareDisconnection, pDeviceInfo->isGenericInfoValid,
						  pDeviceInfo->nLogicalDevicesNum);
	return status;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetPhysicalDeviceInfoEx(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO_EX* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetPhysicalDeviceInfoEx)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_EAPIENTER_1(0u, "hPDevice %d", hPDevice);

	if((hPDevice == XDEVMAN_ILLEGAL_HANDLE) || (pDeviceInfo == XNULL))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
		if(hPDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
		{
			pDeviceInfo->deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC;
			pDeviceInfo->isPermissionExpected = XFALSE;
			pDeviceInfo->isPrepareDisconnection = XFALSE;
			pDeviceInfo->isExtraInfoValid = XFALSE;
			pDeviceInfo->phLDevices[0]=XDEVMAN_INTERNAL_DISK_HANDLE;
			pDeviceInfo->nLogicalDevicesNum=1;
		}
		else
#endif
		{
			status = XDEVMAN_GetPhysicalDeviceInfoInternalEx(hPDevice,pDeviceInfo);
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_6(0u, "Finished with status = %d, Device type = %d, Is permission expected = %d, \
						  is prepare disconnection = %d, Is generic info valid = %d, logical devices number = %d",
						  status, pDeviceInfo->deviceType,pDeviceInfo->isPermissionExpected,
						  pDeviceInfo->isPrepareDisconnection, pDeviceInfo->isExtraInfoValid,
						  pDeviceInfo->nLogicalDevicesNum);
	return status;
}

/*===========================================================================*/
XSTATUS XDEVMAN_RunPhysicalDeviceProcess(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RunPhysicalDeviceProcess)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEBUG_EAPIENTER_2(0u, "process %d requested for device, handle = %d",
		pProcessInfo->type, hPDevice);

	if((pProcessInfo == XNULL)||(hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
		if(hPDevice == XDEVMAN_INTERNAL_DISK_HANDLE)
		{
			status = XDEVMAN_ERR_NOT_SUPPORTED;
		}
		else
#endif
		{
			status = XDEVMAN_RunPhysicalDeviceProcessInternal(hPDevice, pProcessInfo);
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);

	return status;

}

XSTATUS XDEVMAN_GetDeviceSize(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,XULONG *SizeInKB)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceSize)

	XSTATUS status = X_OK;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XTVFSSpaceInfo diskSpaceInfo;
	XLONG high;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                XDEVMAN_PHYSICAL_DEVICE*ppPDevice;
                XDEVMAN_LOGICAL_DEVICE*ppLDevice;
                XI64 logicalDeviceSize;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

	XDEBUG_EAPIENTER_1(0u, "hLDevice %d", hLDevice);
	XERR_CHECK_RAISE_S(((hLDevice != XDEVMAN_ILLEGAL_HANDLE) && (SizeInKB != XNULL)), status, XDEVMAN_ERR_INVALID_PARAM);

	*SizeInKB = 0;
	status = XDEVMAN_GetDeviceInfo(hLDevice,&deviceInfo);
	XERR_CHECK_RAISE_S((status == XSTATUS_OK), status, XDEVMAN_ERR_INVALID_PARAM);

	/* only for hard disk types */
	status = !((deviceInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) &&
	(deviceInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION));

	XERR_CHECK_RAISE_S((status), status, XDEVMAN_ERR_INVALID_PARAM);

	XERR_CHECK_RAISE_S((deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE),
		status,
		XDEVMAN_ERR_INVALID_PARAM);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                                status = XDEVMAN_GetLogicalDevice( hLDevice,&ppPDevice,&ppLDevice);
                                XERR_CHECK_RAISE_S((status == XSTATUS_OK), status, XDEVMAN_ERR_INVALID_PARAM);
                                XI64SetLong(&logicalDeviceSize,
                                            ppLDevice->device.expansionDisk.nSectorsNumberHi,
                                            ppLDevice->device.expansionDisk.nSectorsNumberLo);
                                XI64ShiftR(&logicalDeviceSize,&logicalDeviceSize, 1);
                                XI64GetLong(&logicalDeviceSize,&high,SizeInKB);
#else
	status = XTVFS_DiskFreeSpace((char *)deviceInfo.deviceSpec.diskInfo.driveLetter, &diskSpaceInfo);

	/* check if we get disk off error */
	XERR_CHECK_RAISE_S((status == XSTATUS_OK), status, XDEVMAN_ERR_DEVICE_DATA_READ);

	XI64ShiftR(&diskSpaceInfo.disktotalspace, &diskSpaceInfo.disktotalspace, 10);
	XI64GetLong(&diskSpaceInfo.disktotalspace, &high, SizeInKB);
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Device type = %d", status, deviceInfo.deviceType);
	return status;
}

XSTATUS XDEVMAN_FindLogicalDeviceHandleEx(
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop,
                 _in_ XDATA *value,
                 _in_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandleEx)
    XSTATUS status = XSTATUS_OK;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_HIGH_REPORT_1(0u,"Search prop: %d", prop);

    if(phLDevice == XNULL)
    {
        XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
        return XDEVMAN_ERR_INVALID_PARAM;
    }

    XDEVMAN_Lock(&lock_status, &status);

    if(XSTATUS_OK == status)    {
        status = XDEVMAN_FindLogicalDeviceHandleInternalEx(
                                        prop, value,phLDevice);
    }
    XDEVMAN_Unlock(&lock_status);

	XDEBUG_EAPIEXIT_2(0u,
        "Finished with status = %d, Device handle = %d",
        status, *phLDevice);
#else
    status = XSTATUS_NOT_SUPPORTED;
#endif
	return status;
}


#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
XUSHORT ConvertPowerStateFormat(DEVICEMAN_POWER_STATE powerState)
{
	XDEBUG_DEFINE_FUNC(ConvertPowerStateFormat)

	switch(powerState)
	{
		case E_DEVICEMAN_POWER_STATE_UNDEF:
			return (XUSHORT)E_XDEVMAN_POWER_STATE_UNDEF;
		case E_DEVICEMAN_POWER_STATE_ON:
			return (XUSHORT)E_XDEVMAN_POWER_STATE_ON;
		case E_DEVICEMAN_POWER_STATE_OFF:
		case E_DEVICEMAN_POWER_STATE_TURNING_ON:
		case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
		case E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF:
			return (XUSHORT)E_XDEVMAN_POWER_STATE_SAVE;
		default:
			XDEBUG_ERROR_1(0u, "Unexpexted power state = %d", powerState);
			XDEBUG_ASSERT_ZERO("Unexpected power state!");
			return (XUSHORT)E_XDEVMAN_POWER_STATE_UNDEF;
	}
}

void XDEVMAN_WRAPPER_Notify(void* XDevmanWrapperUser,
							XLONG eventData1,
							XLONG eventData2)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_WRAPPER_Notify)

	DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;
	XUSHORT oldState = 0;
	XUSHORT newState = 0;
	XNOTIFY_PAYLOAD msg;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;
	XUSHORT notifyType = 0;
	XDEVMAN_WRAPPER_USER_INFO* XDevmanWrapperUserInternal = XNULL;
	DEVICEMAN_NOTIFY eventType;
	XDEVMAN_STATE_TYPE statetype;

	if(XDevmanWrapperUser != XNULL)
	{
		XDevmanWrapperUserInternal=(XDEVMAN_WRAPPER_USER_INFO*)XDevmanWrapperUser;

		if((XDevmanWrapperUserInternal->hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
			(XDevmanWrapperUserInternal->hXDevmanHandle != XDEVMAN_ILLEGAL_HANDLE))
		{
			eventType = DEVICEMAN_NOTIFY_EVENT_TYPE(eventData1, eventData2);

			if(eventType == E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS || eventType == E_DEVICEMAN_NOTIFY_RELEASE_DISK)
			{
				if(XDevmanWrapperUserInternal->notifyFunc != XNULL)
				{
					XDEBUG_LOW_REPORT_3(0U, "\t\t\tXDEVMAN_WRAPPER_Notify: Disk Suspend Calling client %s by callback, client hndl %d, command tag %d\n",
													XDevmanWrapperUserInternal->clientName,
													XDevmanWrapperUserInternal->hClient,
													DEVICEMAN_NOTIFY_COMMAND_TAG(eventData2));

					if( eventType == E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
					{
						statetype = XDEVMAN_STATE_TYPE_DISK_SUSPEND;
					}
					else
					{
						statetype = XDEVMAN_STATE_TYPE_RELEASE_DISK;
					}

					XDevmanWrapperUserInternal->notifyFunc(XDEVMAN_INTERNAL_DISK_HANDLE,
													statetype,
													DEVICEMAN_NOTIFY_COMMAND_TAG(eventData2),
													newState,
													XDevmanWrapperUserInternal->nUserData);

				}
				else
				{
					DEVICEMAN_DiskSuspendDecrementClientNotified();
				}
			}
			else
			{
				powerState = DEVICEMAN_NOTIFY_PREV_POWER_STATE(eventData1, eventData2);

				oldState = ConvertPowerStateFormat(powerState);

				powerState = DEVICEMAN_NOTIFY_POWER_STATE(eventData1, eventData2);

				newState = ConvertPowerStateFormat(powerState);

				if(XDevmanWrapperUserInternal->notifyFunc != XNULL)
				{
					XDevmanWrapperUserInternal->notifyFunc(XDEVMAN_INTERNAL_DISK_HANDLE,
						XDEVMAN_STATE_TYPE_POWER, oldState, newState,
						XDevmanWrapperUserInternal->nUserData);
				}
				else
				{
					notifyType = E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED;
					msg.result.unsigned_short_val[0] = oldState;
					msg.result.unsigned_short_val[1] = newState;
					notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
					XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID,XCLIENT_ILLEGAL_ID,
						notifyType, XDEVMAN_INTERNAL_DISK_HANDLE,
						msg.result.unsigned_val, &notify_filter_data);
				}
			}
		}
	}
}

XSTATUS XDEVMAN_AddDevicesNativeUserCommon(XCHAR* pcUserName,
										   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
										   XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
										   XULONG nUserData,
										   XUSHORT* pnStoredItem)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesNativeUserCommon)

	XSTATUS status = X_OK;

	XUSHORT i = 0;
	XBOOL bFound = XFALSE;

	if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL))
	{
		for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
		{
			if((XDevmanWrapperUsers[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID) &&
				(strcmp((char*)(pcUserName), (char*)(XDevmanWrapperUsers[i].clientName))==0))
			{
				*pnStoredItem = i;
				bFound = XTRUE;
			}
		}
		if(bFound == XFALSE)
		{
			for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
			{
				if(XDevmanWrapperUsers[i].hClient == DEVICEMAN_CLIENT_HANDLE_INVALID)
				{
					*pnStoredItem = i;
					break;
				}
			}

			status = DEVICEMAN_RegisterClientInternal(pcUserName,
														XCLIENT_ILLEGAL_ID,
														F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(E_DEVICEMAN_DEVICE_DISK1),
														XDEVMAN_WRAPPER_Notify,
														XDevmanWrapperUsers+(*pnStoredItem),
														XTRUE,
														&(XDevmanWrapperUsers[*pnStoredItem].hClient));
			if(status == X_OK)
			{
				strncpy((char*)(XDevmanWrapperUsers[*pnStoredItem].clientName), (char*)(pcUserName),
					XDEVMAN_MAX_USER_NAME_LENGTH);
				XDevmanWrapperUsers[*pnStoredItem].notifyFunc = cbkNotify;
				XDevmanWrapperUsers[*pnStoredItem].nUserData = nUserData;
			}
		}
	}

	return status;
}
#endif

