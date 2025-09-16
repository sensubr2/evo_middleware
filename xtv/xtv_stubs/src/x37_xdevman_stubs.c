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
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_xdevman.h"

#include "xdevman_tr_stubs.h"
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

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef XDEVMAN_LABRAT_BUILD
#endif

/*===========================================================================*/
PUBFUNC void X37_XDEVMAN_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName , 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   XDEVMAN_USER_HANDLE* phDeviceUser )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesUser)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_AddDevicesUser(pcUserName, deviceType, phDeviceUser);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
								XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RemoveDevicesUser)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_RemoveDevicesUser(hDeviceUser, deviceType);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices , 
									XUSHORT* pReturnedDevicesNum )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedDevices)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_GetConnectedDevices(deviceType, phLDevices, pReturnedDevicesNum);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_GetDeviceInfo(hLDevice, pDeviceInfo);
			break;
		case E_XTV_STUBS_TYPE_MANUAL_SETUP:
            if(hLDevice <= 4)
            {
			    ret = DEVICEMAN_MS_STUB_GetDeviceInfo(pDeviceInfo);
            }
            else if((hLDevice > 4) && (hLDevice <= 8))
            {
   			    ret = DEVICEMAN_MS_STUB_GetExternalDeviceInfo(pDeviceInfo); 
            }
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetLogicalDeviceProp(
                 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, /* Logical device handle */
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop, /* value of the property being  queried */
                 _in_out_ XDATA *value)
{
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	if(prop == XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL)
	{
		XDEVMAN_GetDeviceInfo(hLDevice,&deviceInfo);
	
		strcpy((char*)value->data,(char*)deviceInfo.deviceSpec.diskInfo.diskLabel);
	}

 return X_OK;
}

/*===========================================================================*/

XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo  , 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice  )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandle)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_FindLogicalDeviceHandle(pInfo, phLDevice);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED deviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDeviceNeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			XDEVMAN_TR_STUB_SetDeviceNeed(hDeviceUser, hLDevice, deviceNeed);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED* pDeviceNeed  )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceNeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			XDEVMAN_TR_STUB_GetDeviceNeed(hDeviceUser, hLDevice, pDeviceNeed);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
									 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									 XBOOL* pIsReady  )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceIsReadyForUser)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XDEVMAN_TR_STUB_DeviceIsReadyForUser(hDeviceUser, hLDevice, pIsReady);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
						   XDEVMAN_PROCESS_INFO* pProcessInfo  )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RunProcess)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

