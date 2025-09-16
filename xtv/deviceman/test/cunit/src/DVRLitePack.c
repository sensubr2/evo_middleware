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
#include "xtvser_common.h"
#include "xporting.h"

/* project include files */
#include "XDevmanTestCommon.h"
#include "XDevmanConmgrTestCfg.h"
#include "XDevmanXtvfsTestCfg.h"
#include "DVRLitePack.h"
#include "xdevman_xtv.h"
#include "xdevman_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XDEVMAN_DVRLITE_CONNECTION_TYPE
{
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NONE,
	
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL_REFORMAT,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_USE_DEVICE,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_WAIT_DEVICE_WITH_FORMAT,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISCONNECTED_BEFORE_PERMISSION,
	
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_BIND_UNSUCCESSFUL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_MOUNT_UNSUCCESSFUL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_LABEL_UNSUCCESSFUL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_DATA_UNSUCCESSFUL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORMAT_UNSUCCESSFUL,
	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISK_EXTRACTED,

	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORBID_CONNECTION,

	E_XDEVMAN_DVRLITE_CONNECTION_TYPE_LAST

}XDEVMAN_DVRLITE_CONNECTION_TYPE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int XDevmanDVRLiteNotifyStep = 0;

static int XDevmanDVRLiteExpectedLastNotifyStep = 0;

static XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceUnderTest = XDEVMAN_ILLEGAL_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XDevmanDVRLite_CheckStep();

PRVFUNC void XDevmanDVRLiteNotifyFuncNormal(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncUseDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncNormalReformat(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncBindError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncWaitDeviceWithFormat(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncMountError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncReadLabelError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncReadDataError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncFormatError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteNotifyFuncDiskExtracted(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanDVRLiteSetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify);

PRVFUNC void XDevmanDVRLite_TestPrepare(XDEVMAN_DVRLITE_CONNECTION_TYPE eType);

PRVFUNC void XDevmanDVRLite_TestFree(XDEVMAN_DVRLITE_CONNECTION_TYPE eType);

PRVFUNC void XDevmanDVRLiteConnectDeviceTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceBindErrorTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceBindErrorTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceMountErrorTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceMountErrorTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceReadLabelErrorTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceReadLabelErrorTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceReadDataErrorTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceReadDataErrorTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceFormatErrorTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceFormatErrorTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceFormatNormal();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceFormatNormalTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceDiskExtracted();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceDiskExtractedTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceUseDeviceTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceUseDeviceTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceInvalidParamsTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceInvalidParamsTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceWaitDeviceWithFormatTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceWaitDeviceWithFormatTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceCheckPhysicalDevice();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceCheckPhysicalDeviceTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceStopDeviceProcessTest();

PRVFUNC void XDevmanDVRLiteDisconnectDeviceStopDeviceProcessTest();

PRVFUNC void XDevmanDVRLiteConnectDeviceForbidConnectionTest();

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
PRVFUNC void XDevmanDVRLiteDisconnectDeviceForbidConnectionTest();

PRVFUNC void XDevmanDVRLiteConnectDisconnectBeforePermissionDeviceTest();

PRVFUNC void XDevmanDVRLiteNotifyFuncNoPermission(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
												  XDEVMAN_STATE_TYPE eStateType,
												  XUSHORT oldState,
												  XUSHORT newState,
												  XULONG nData);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEVMAN_AddDVRLiteTests(XBOOL bCheckErrors)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	pSuite = CU_add_suite("XDEVMAN DVR Lite project tests", XDEVMAN_SuiteInit, XDEVMAN_SuiteCleanup); 
    
	CU_add_test(pSuite, XDEVMAN_INIT_TEST, XDevmanInitTest);

	CU_add_test(pSuite, XDEVMAN_ADD_ALL_DEVICES_NATIVE_USER_TEST, XDevmanAddNativeUserTest);
	CU_add_test(pSuite, XDEVMAN_ADD_INTERNAL_DISK_ONLY_USER_TEST, XDevmanAddUserTest);

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	CU_add_test(pSuite, XDEVMAN_CONNECT_TEST, XDevmanDVRLiteConnectDeviceTest);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_TEST, XDevmanDVRLiteDisconnectDeviceTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_FORMAT_TEST, XDevmanDVRLiteConnectDeviceFormatNormal);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_FORMAT_TEST, XDevmanDVRLiteDisconnectDeviceFormatNormalTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_USE_DEVICE_TEST, XDevmanDVRLiteConnectDeviceUseDeviceTest);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_USED_DEVICE_TEST, XDevmanDVRLiteDisconnectDeviceUseDeviceTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_WAIT_FORMAT_TEST, XDevmanDVRLiteConnectDeviceWaitDeviceWithFormatTest);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_WAIT_TEST, XDevmanDVRLiteDisconnectDeviceWaitDeviceWithFormatTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_CHECK_API_TEST, XDevmanDVRLiteConnectDeviceCheckPhysicalDevice);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_API_CHECK_TEST, XDevmanDVRLiteDisconnectDeviceCheckPhysicalDeviceTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_RUN_DISCONNECT_TEST, XDevmanDVRLiteConnectDeviceStopDeviceProcessTest);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_DISCONNECT_PROCESS_TEST, XDevmanDVRLiteDisconnectDeviceStopDeviceProcessTest);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	CU_add_test(pSuite, XDEVMAN_CONNECT_FORBID_CONNECTION_TEST, XDevmanDVRLiteConnectDeviceForbidConnectionTest);
	CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_COONECTION_FORBID_TEST, XDevmanDVRLiteDisconnectDeviceForbidConnectionTest);

	CU_add_test(pSuite, XDEVMAN_CONNECT_DISCONNECT_TEST, XDevmanDVRLiteConnectDisconnectBeforePermissionDeviceTest);
#endif

	if(bCheckErrors)
	{
		CU_add_test(pSuite, XDEVMAN_CONNECT_BIND_ERROR_TEST, XDevmanDVRLiteConnectDeviceBindErrorTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_BIND_ERROR_TEST, XDevmanDVRLiteDisconnectDeviceBindErrorTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_MOUNT_ERROR_TEST, XDevmanDVRLiteConnectDeviceMountErrorTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_MOUNT_ERROR_TEST, XDevmanDVRLiteDisconnectDeviceMountErrorTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_READ_LABEL_ERROR_TEST, XDevmanDVRLiteConnectDeviceReadLabelErrorTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_READ_LABEL_ERROR_TEST, XDevmanDVRLiteDisconnectDeviceReadLabelErrorTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_READ_DATA_ERROR_TEST, XDevmanDVRLiteConnectDeviceReadDataErrorTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_READ_DATA_ERROR_TEST, XDevmanDVRLiteDisconnectDeviceReadDataErrorTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_FORMAT_ERROR_TEST, XDevmanDVRLiteConnectDeviceFormatErrorTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_AFTER_FORMAT_ERROR_TEST, XDevmanDVRLiteDisconnectDeviceFormatErrorTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_NORMAL_TEST, XDevmanDVRLiteConnectDeviceDiskExtracted);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_DISK_EXTRACTED_TEST, XDevmanDVRLiteDisconnectDeviceDiskExtractedTest);

		CU_add_test(pSuite, XDEVMAN_CONNECT_INVALID_PARAMS_TEST, XDevmanDVRLiteConnectDeviceInvalidParamsTest);
		CU_add_test(pSuite, XDEVMAN_DISCONNECT_INVALID_PARAMS_TEST, XDevmanDVRLiteDisconnectDeviceInvalidParamsTest);
	}
#endif
	CU_add_test(pSuite, XDEVMAN_REMOVE_USERS_TEST, XDevmanRemoveUserTest);

	CU_add_test(pSuite, XDEVMAN_TERM_TEST, XDevmanTermTest);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLite_CheckStep()
{
	XDEVMAN_CHECK(XDevmanDVRLiteNotifyStep == XDevmanDVRLiteExpectedLastNotifyStep);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncNormal(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
											XDEVMAN_STATE_TYPE eStateType,
											XUSHORT oldState,
											XUSHORT newState,
											XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncUseDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
											   XDEVMAN_STATE_TYPE eStateType,
											   XUSHORT oldState,
											   XUSHORT newState,
											   XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncNormalReformat(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
													XDEVMAN_STATE_TYPE eStateType,
													XUSHORT oldState,
													XUSHORT newState,
													XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 6:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 7:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 8:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncBindError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
											   XDEVMAN_STATE_TYPE eStateType,
											   XUSHORT oldState,
											   XUSHORT newState,
											   XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		if(eStateType == XDEVMAN_STATE_TYPE_ERROR)
		{
			hLDeviceUnderTest = hDevice;
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncWaitDeviceWithFormat(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
														  XDEVMAN_STATE_TYPE eStateType,
														  XUSHORT oldState,
														  XUSHORT newState,
														  XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 6:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 7:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 8:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncMountError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												XDEVMAN_STATE_TYPE eStateType,
												XUSHORT oldState,
												XUSHORT newState,
												XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 2:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncReadLabelError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
													XDEVMAN_STATE_TYPE eStateType,
													XUSHORT oldState,
													XUSHORT newState,
													XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
		/* labelling stage - start*/
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
			/* labelling stage - end*/
			/* data storage stage - start*/
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
			/* data storage stage - end*/
	case 6:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 7:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 8:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 9:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;

	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncReadDataError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												   XDEVMAN_STATE_TYPE eStateType,
												   XUSHORT oldState,
												   XUSHORT newState,
												   XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
			/* data storage stage - start*/
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
			/* data storage stage - end*/
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 6:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 7:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;

	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncFormatError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												 XDEVMAN_STATE_TYPE eStateType,
												 XUSHORT oldState,
												 XUSHORT newState,
												 XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 2:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
		}
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;

	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncDiskExtracted(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												   XDEVMAN_STATE_TYPE eStateType,
												   XUSHORT oldState,
												   XUSHORT newState,
												   XULONG nData)
{
	switch(XDevmanDVRLiteNotifyStep)
	{
	case 0:
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			hLDeviceUnderTest = hDevice;
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
		}
		break;
	case 1:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
		}
		break;
	case 2:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		}
		break;
	case 3:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 4:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ERROR);
		break;
	case 5:
		XDEVMAN_CHECK(hDevice == hLDeviceUnderTest);
		XDEVMAN_CHECK(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION);
		if(eStateType == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			XDEVMAN_CHECK(oldState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
			XDEVMAN_CHECK(newState == XDEVMAN_DISK_ACTIVATION_STATE_UNDEF);
		}
		break;
	default:
		break;
	}
	XDevmanDVRLiteNotifyStep++;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteNotifyFuncNoPermission(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
												  XDEVMAN_STATE_TYPE eStateType,
												  XUSHORT oldState,
												  XUSHORT newState,
												  XULONG nData)
{
	XDevmanDVRLiteNotifyStep++;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteSetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify)
{
	XDEVMAN_PACK_SetNotifyFunc(pNotify);
	XDevmanDVRLiteNotifyStep = 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLite_TestPrepare(XDEVMAN_DVRLITE_CONNECTION_TYPE eType)
{
	XTVFS_COMMON_INFO info;
	char xdevman_data[12];
	int nValue = 0;

	switch(eType)
	{
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncNormal);
		XDevmanDVRLiteExpectedLastNotifyStep = 6;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "XDEVMAN.DAT");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);

		nValue = 2;
		memcpy(xdevman_data, &nValue, sizeof(int));
		nValue = 4;
		memcpy(xdevman_data+sizeof(int), &nValue, sizeof(int));
		nValue = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
		memcpy(xdevman_data+2*sizeof(int), &nValue, sizeof(int));

		XDEVMAN_XTVFS_FILE_SetConfig("XDEVMAN.DAT", xdevman_data, 12);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL_REFORMAT:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncNormalReformat);
		XDevmanDVRLiteExpectedLastNotifyStep = 9;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "XDEVMAN.DAT");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);

		nValue = 2;
		memcpy(xdevman_data, &nValue, sizeof(int));
		nValue = 4;
		memcpy(xdevman_data+sizeof(int), &nValue, sizeof(int));
		nValue = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
		memcpy(xdevman_data+2*sizeof(int), &nValue, sizeof(int));

		XDEVMAN_XTVFS_FILE_SetConfig("XDEVMAN.DAT", xdevman_data, 12);
		break;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISCONNECTED_BEFORE_PERMISSION:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncNoPermission);
		XDevmanDVRLiteExpectedLastNotifyStep = 0;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "XDEVMAN.DAT");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
#endif
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_BIND_UNSUCCESSFUL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncBindError);
		XDevmanDVRLiteExpectedLastNotifyStep = 3;
		info.m_bBindSucceeds = XFALSE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_MOUNT_UNSUCCESSFUL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncMountError);
		XDevmanDVRLiteExpectedLastNotifyStep = 5;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_LABEL_UNSUCCESSFUL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncReadLabelError);
		XDevmanDVRLiteExpectedLastNotifyStep = 10;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_DATA_UNSUCCESSFUL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncReadDataError);
		XDevmanDVRLiteExpectedLastNotifyStep = 8;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORMAT_UNSUCCESSFUL:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncFormatError);
		XDevmanDVRLiteExpectedLastNotifyStep = 6;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XFALSE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISK_EXTRACTED:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncDiskExtracted);
		XDevmanDVRLiteExpectedLastNotifyStep = 6;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XFALSE;
		info.m_bUnbindSucceeds = XFALSE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "XDEVMAN.DAT");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);

		nValue = 2;
		memcpy(xdevman_data, &nValue, sizeof(int));
		nValue = 4;
		memcpy(xdevman_data+sizeof(int), &nValue, sizeof(int));
		nValue = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
		memcpy(xdevman_data+2*sizeof(int), &nValue, sizeof(int));
		XDEVMAN_XTVFS_FILE_SetConfig("XDEVMAN.DAT", xdevman_data, 12);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_USE_DEVICE:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncUseDevice);
		XDevmanDVRLiteExpectedLastNotifyStep = 6;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "XDEVMAN.DAT");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);

		nValue = 2;
		memcpy(xdevman_data, &nValue, sizeof(int));
		nValue = 4;
		memcpy(xdevman_data+sizeof(int), &nValue, sizeof(int));
		nValue = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
		memcpy(xdevman_data+2*sizeof(int), &nValue, sizeof(int));
		XDEVMAN_XTVFS_FILE_SetConfig("XDEVMAN.DAT", xdevman_data, 12);
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_WAIT_DEVICE_WITH_FORMAT:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncWaitDeviceWithFormat);
		XDevmanDVRLiteExpectedLastNotifyStep = 9;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORBID_CONNECTION:
		XDevmanDVRLiteSetNotifyFunc(XDevmanDVRLiteNotifyFuncNoPermission);
		XDevmanDVRLiteExpectedLastNotifyStep = 0;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
#endif
	default:
		XDEVMAN_CHECK(0);
		break;
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLite_TestFree(XDEVMAN_DVRLITE_CONNECTION_TYPE eType)
{
	switch(eType)
	{
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL_REFORMAT:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_LABEL_UNSUCCESSFUL:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_DATA_UNSUCCESSFUL:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORMAT_UNSUCCESSFUL:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISK_EXTRACTED:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_USE_DEVICE:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_WAIT_DEVICE_WITH_FORMAT:
		XDevmanDVRLiteSetNotifyFunc(XNULL);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		XDEVMAN_XTVFS_FILE_FreeConfig("XDEVMAN.DAT");
		break;
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_BIND_UNSUCCESSFUL:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_MOUNT_UNSUCCESSFUL:
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORBID_CONNECTION:
	case E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISCONNECTED_BEFORE_PERMISSION:
#endif
		XDevmanDVRLiteSetNotifyFunc(XNULL);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		break;
	default:
		XDEVMAN_CHECK(0);
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceTest()
{
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10); /* wait 3 seconds*/

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceBindErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_BIND_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);/* wait 10 seconds, give time for XDEBUG_ASSERT timeout*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceBindErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 1 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_BIND_UNSUCCESSFUL);
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceMountErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_MOUNT_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceMountErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 1 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_MOUNT_UNSUCCESSFUL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceReadLabelErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_LABEL_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceReadLabelErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 1 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_LABEL_UNSUCCESSFUL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceReadDataErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_DATA_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceReadDataErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 1 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_READ_DATA_UNSUCCESSFUL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceFormatErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XDEVMAN_PROCESS_INFO process_info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORMAT_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|
		XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceFormatErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORMAT_UNSUCCESSFUL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceFormatNormal()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XDEVMAN_PROCESS_INFO process_info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL_REFORMAT);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|
		XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceFormatNormalTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL_REFORMAT);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceDiskExtracted()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISK_EXTRACTED);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceDiskExtractedTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*40); /* wait 40 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISK_EXTRACTED);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceUseDeviceTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XBOOL isReady = XFALSE;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_USE_DEVICE);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);

	XDEVMAN_TEST_TRY(XDEVMAN_DeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),phLDevices[nDevicesNum-1], &isReady));
	XDEVMAN_CHECK(isReady == XTRUE);

	XDEVMAN_TEST_TRY(XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), phLDevices[nDevicesNum-1], 
		XDEVMAN_DEVICE_NEED_SHARE));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);

	XDEVMAN_TEST_TRY(XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),
		phLDevices[nDevicesNum-1], 1000));

	XDEVMAN_TEST_TRY(XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), phLDevices[nDevicesNum-1], 
		XDEVMAN_DEVICE_NEED_NONE));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceUseDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_USE_DEVICE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceInvalidParamsTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XBOOL isReady = XFALSE;
	XSTATUS status = X_OK;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	status = XDEVMAN_GetDeviceInfo(1234, &info);
	XDEVMAN_CHECK(status == (XDEVMAN_ERR_NOT_FOUND));

	status = XDEVMAN_DeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),phLDevices[nDevicesNum-1], XNULL);
	XDEVMAN_CHECK(status == (XDEVMAN_ERR_INVALID_PARAM));

	status = XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), XDEVMAN_ILLEGAL_HANDLE, XDEVMAN_DEVICE_NEED_SHARE);
	XDEVMAN_CHECK(status == (XDEVMAN_ERR_INVALID_PARAM));

	status = XDEVMAN_WaitForDeviceIsReadyForUser(1234, XDEVMAN_ILLEGAL_HANDLE, 0);
	XDEVMAN_CHECK(status == (XDEVMAN_ERR_INVALID_PARAM));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceInvalidParamsTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceWaitDeviceWithFormatTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XBOOL isReady = XFALSE;
	XDEVMAN_PROCESS_INFO process_info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_WAIT_DEVICE_WITH_FORMAT);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);

	XDEVMAN_TEST_TRY(XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), phLDevices[nDevicesNum-1], 
		XDEVMAN_DEVICE_NEED_SHARE));

	XDEVMAN_TEST_TRY(XDEVMAN_DeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),phLDevices[nDevicesNum-1], &isReady));
	XDEVMAN_CHECK(isReady == XFALSE);

	XDEVMAN_CHECK((XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),
		phLDevices[nDevicesNum-1], 1000)) == XDEVMAN_ERR_TIMEOUT);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|
		XDEVMAN_LD_CAPABILITY_PVR|XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[nDevicesNum-1], &process_info));

	XDEVMAN_TEST_TRY(XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),
		phLDevices[nDevicesNum-1], 5000));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceWaitDeviceWithFormatTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); 

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_WAIT_DEVICE_WITH_FORMAT);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceCheckPhysicalDevice()
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_INFO info;
	XSTATUS status = X_OK;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_CHECK((XDEVMAN_GetConnectedPhysicalDevices(8, 
		phPDevices, &nDevicesNum))==XDEVMAN_ERR_INVALID_PARAM);

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	status = XDEVMAN_GetPhysicalDeviceInfo(1234, &info);
	XDEVMAN_CHECK(status == (XDEVMAN_ERR_NOT_FOUND));

	XDEVMAN_TEST_TRY(XDEVMAN_GetPhysicalDeviceInfo(phPDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC);
	XDEVMAN_CHECK(info.isPermissionExpected == XFALSE);
	XDEVMAN_CHECK(info.isPrepareDisconnection == XFALSE);
	XDEVMAN_CHECK(info.isGenericInfoValid == XTRUE);
	XDEVMAN_CHECK(info.nLogicalDevicesNum == 1);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceCheckPhysicalDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceStopDeviceProcessTest()
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;
	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE_INFO pd_info;
	XDEVMAN_LOGICAL_DEVICE_INFO ld_info;
	int i = 0;

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetPhysicalDeviceInfo(phPDevices[nDevicesNum-1], &pd_info));
	XDEVMAN_CHECK(pd_info.deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC);
	XDEVMAN_CHECK(pd_info.isPermissionExpected == XFALSE);
	XDEVMAN_CHECK(pd_info.isPrepareDisconnection == XFALSE);
	XDEVMAN_CHECK(pd_info.isGenericInfoValid == XTRUE);
	XDEVMAN_CHECK(pd_info.nLogicalDevicesNum == 1);

	for(i=0; i<pd_info.nLogicalDevicesNum; i++)
	{
		XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(pd_info.phLDevices[i], &ld_info));
		XDEVMAN_CHECK(ld_info.nLastErrorStatus == X_OK);
		XDEVMAN_CHECK(ld_info.isPrepareDisconnection == XFALSE);
		XDEVMAN_CHECK(ld_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
	}

	info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
	info.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_PREPARE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &info));

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetPhysicalDeviceInfo(phPDevices[nDevicesNum-1], &pd_info));
	XDEVMAN_CHECK(pd_info.deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC);
	XDEVMAN_CHECK(pd_info.isPermissionExpected == XFALSE);
	XDEVMAN_CHECK(pd_info.isPrepareDisconnection == XTRUE);
	XDEVMAN_CHECK(pd_info.isGenericInfoValid == XTRUE);
	XDEVMAN_CHECK(pd_info.nLogicalDevicesNum == 1);

	for(i=0; i<pd_info.nLogicalDevicesNum; i++)
	{
		XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(pd_info.phLDevices[i], &ld_info));
		XDEVMAN_CHECK(ld_info.nLastErrorStatus == X_OK);
		XDEVMAN_CHECK(ld_info.isPrepareDisconnection == XTRUE);
		XDEVMAN_CHECK(ld_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
	}

	info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
	info.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_EXECUTE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceStopDeviceProcessTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_NORMAL);
}

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDeviceForbidConnectionTest()
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;
	XSTATUS status = X_OK;

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORBID_CONNECTION);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	info.data.permissionData.bConnectionAllowed = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteDisconnectDeviceForbidConnectionTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_FORBID_CONNECTION);
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanDVRLiteConnectDisconnectBeforePermissionDeviceTest()
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;

	XDevmanDVRLite_TestPrepare(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISCONNECTED_BEFORE_PERMISSION);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10); 

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8); /* wait 10 seconds for assertions*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 0);

	XDevmanDVRLite_CheckStep();

	XDevmanDVRLite_TestFree(E_XDEVMAN_DVRLITE_CONNECTION_TYPE_DISCONNECTED_BEFORE_PERMISSION);
}
#endif
