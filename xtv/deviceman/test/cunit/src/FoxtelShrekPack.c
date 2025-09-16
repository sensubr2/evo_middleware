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
#include "FoxtelShrekPack.h"
#include "xdevman_xtv.h"
#include "xdevman_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XDEVMAN_SHREK_CONNECTION_TYPE
{
	E_XDEVMAN_SHREK_CONNECTION_TYPE_NONE,
	
	E_XDEVMAN_SHREK_FLASH_DETECTED_NORMAL,

	E_XDEVMAN_SHREK_FLASH_FORMAT_NORMAL,

	E_XDEVMAN_SHREK_FLASH_BIND_UNSUCCESSFUL,

	E_XDEVMAN_SHREK_FLASH_MOUNT_UNSUCCESSFUL,

	E_XDEVMAN_SHREK_FLASH_READ_LABEL_UNSUCCESSFUL,

	E_XDEVMAN_SHREK_FLASH_READ_DATA_UNSUCCESSFUL,

	E_XDEVMAN_SHREK_FLASH_FORMAT_UNSUCCESSFUL,

	E_XDEVMAN_SHREK_CONNECTION_TYPE_LAST

}XDEVMAN_SHREK_CONNECTION_TYPE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int XDevmanShrekNotifyStep = 0;

static int XDevmanShrekExpectedLastNotifyStep = 0;

static XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceUnderTest = XDEVMAN_ILLEGAL_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XDevmanShrek_CheckStep();

PRVFUNC void XDevmanShrekNotifyFuncNormal(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

PRVFUNC void XDevmanShrekSetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify);

PRVFUNC void XDevmanShrek_TestPrepare(XDEVMAN_SHREK_CONNECTION_TYPE eType);

PRVFUNC void XDevmanShrek_TestFree(XDEVMAN_SHREK_CONNECTION_TYPE eType);

PRVFUNC void XDevmanShrekFlashDetectedNormalTest();

PRVFUNC void XDevmanShrekDeviceInfoTest();

PRVFUNC void XDevmanShrekSearchDeviceTest();

PRVFUNC void XDevmanShrekFlashDisconnectNormalTest();

PRVFUNC void XDevmanShrekFlashFormatNormalTest();

PRVFUNC void XDevmanShrekFlashFormatNormalTestWithoutSetDefaults();

PRVFUNC void XDevmanShrekFlashBindErrorTest();

PRVFUNC void XDevmanShrekFlashDisconnectErrorTest();

PRVFUNC void XDevmanShrekFlashMountErrorTest();

PRVFUNC void XDevmanShrekFlashReadLabelErrorTest();

PRVFUNC void XDevmanShrekFlashReadDataErrorTest();

PRVFUNC void XDevmanShrekFlashFormatErrorTest();

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEVMAN_AddShrekTests(XBOOL bCheckErrors)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	pSuite = CU_add_suite("XDEVMAN Foxtel Shrek 2 project tests", XDEVMAN_SuiteInit, XDEVMAN_SuiteCleanup); 
    
	CU_add_test(pSuite, XDEVMAN_INIT_TEST, XDevmanInitTest);

	CU_add_test(pSuite, XDEVMAN_ADD_ALL_DEVICES_NATIVE_USER_TEST, XDevmanAddNativeUserTest);
	CU_add_test(pSuite, XDEVMAN_ADD_INTERNAL_DISK_ONLY_USER_TEST, XDevmanAddUserTest);

#ifdef XDEVMAN_CONNECTION_MANAGER_ON

	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_NORMAL_ACTIVATION_TEST, XDevmanShrekFlashDetectedNormalTest);
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_INFO_TEST, XDevmanShrekDeviceInfoTest);
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_SEARCH_TEST, XDevmanShrekSearchDeviceTest);
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_DISCONNECT_TEST, XDevmanShrekFlashDisconnectNormalTest);
	
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_FORMAT_TEST, XDevmanShrekFlashFormatNormalTest);
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_DISCONNECT_AFTER_FORMAT_TEST, XDevmanShrekFlashDisconnectNormalTest);

	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_FORMAT_NO_DEFAUTL_TEST, XDevmanShrekFlashFormatNormalTestWithoutSetDefaults);
	CU_add_test(pSuite, XDEVMAN_SHREK_DEVICE_DISCONNECT_AFTER_FORMAT_NO_DEFAULT_TEST, XDevmanShrekFlashDisconnectNormalTest);

	if(bCheckErrors)
	{
		CU_add_test(pSuite, XDEVMAN_SHREK_CONNECT_BIND_ERROR_TEST, XDevmanShrekFlashBindErrorTest);
		CU_add_test(pSuite, XDEVMAN_SHREK_DISCONNECT_AFTER_BIND_ERROR_TEST, XDevmanShrekFlashDisconnectErrorTest);

		CU_add_test(pSuite, XDEVMAN_SHREK_CONNECT_MOUNT_ERROR_TEST, XDevmanShrekFlashMountErrorTest);
		CU_add_test(pSuite, XDEVMAN_SHREK_DISCONNECT_AFTER_MOUNT_ERROR_TEST, XDevmanShrekFlashDisconnectErrorTest);

		CU_add_test(pSuite, XDEVMAN_SHREK_CONNECT_READ_LABEL_ERROR_TEST, XDevmanShrekFlashReadLabelErrorTest);
		CU_add_test(pSuite, XDEVMAN_SHREK_DISCONNECT_AFTER_READ_LABEL_ERROR_TEST, XDevmanShrekFlashDisconnectNormalTest);

		CU_add_test(pSuite, XDEVMAN_SHREK_CONNECT_READ_DATA_ERROR_TEST, XDevmanShrekFlashReadDataErrorTest);
		CU_add_test(pSuite, XDEVMAN_SHREK_DISCONNECT_AFTER_READ_DATA_ERROR_TEST, XDevmanShrekFlashDisconnectNormalTest);

		CU_add_test(pSuite, XDEVMAN_SHREK_CONNECT_FORMAT_ERROR_TEST, XDevmanShrekFlashFormatErrorTest);
		CU_add_test(pSuite, XDEVMAN_SHREK_DISCONNECT_AFTER_FORMAT_ERROR_TEST, XDevmanShrekFlashDisconnectNormalTest);
	}
#endif
	CU_add_test(pSuite, XDEVMAN_REMOVE_USERS_TEST, XDevmanRemoveUserTest);

	CU_add_test(pSuite, XDEVMAN_TERM_TEST, XDevmanTermTest);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrek_CheckStep()
{
	XDEVMAN_CHECK(XDevmanShrekNotifyStep == XDevmanShrekExpectedLastNotifyStep);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncNormal(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
											XDEVMAN_STATE_TYPE eStateType,
											XUSHORT oldState,
											XUSHORT newState,
											XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncFormatNormal(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
												XDEVMAN_STATE_TYPE eStateType,
												XUSHORT oldState,
												XUSHORT newState,
												XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncBindError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
											   XDEVMAN_STATE_TYPE eStateType,
											   XUSHORT oldState,
											   XUSHORT newState,
											   XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncMountError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												XDEVMAN_STATE_TYPE eStateType,
												XUSHORT oldState,
												XUSHORT newState,
												XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncReadLabelError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
													XDEVMAN_STATE_TYPE eStateType,
													XUSHORT oldState,
													XUSHORT newState,
													XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncReadDataError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												   XDEVMAN_STATE_TYPE eStateType,
												   XUSHORT oldState,
												   XUSHORT newState,
												   XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekNotifyFuncFormatError(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
												 XDEVMAN_STATE_TYPE eStateType,
												 XUSHORT oldState,
												 XUSHORT newState,
												 XULONG nData)
{
	switch(XDevmanShrekNotifyStep)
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
	XDevmanShrekNotifyStep++;
}



/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekSetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify)
{
	XDEVMAN_PACK_SetNotifyFunc(pNotify);
	XDevmanShrekNotifyStep = 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrek_TestPrepare(XDEVMAN_SHREK_CONNECTION_TYPE eType)
{
	XTVFS_COMMON_INFO info;
	char xdevman_data[12];
	int nValue = 0;

	switch(eType)
	{
	case E_XDEVMAN_SHREK_FLASH_DETECTED_NORMAL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncNormal);
		XDevmanShrekExpectedLastNotifyStep = 6;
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
		nValue = XDEVMAN_LD_CAPABILITY_DATABASE;
		memcpy(xdevman_data+2*sizeof(int), &nValue, sizeof(int));

		XDEVMAN_XTVFS_FILE_SetConfig("XDEVMAN.DAT", xdevman_data, 12);
		break;

	case E_XDEVMAN_SHREK_FLASH_FORMAT_NORMAL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncFormatNormal);
		XDevmanShrekExpectedLastNotifyStep = 9;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	
	case E_XDEVMAN_SHREK_FLASH_BIND_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncBindError);
		XDevmanShrekExpectedLastNotifyStep = 3;
		info.m_bBindSucceeds = XFALSE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;

	case E_XDEVMAN_SHREK_FLASH_MOUNT_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncMountError);
		XDevmanShrekExpectedLastNotifyStep = 5;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_SHREK_FLASH_READ_LABEL_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncReadLabelError);
		XDevmanShrekExpectedLastNotifyStep = 10;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_SHREK_FLASH_READ_DATA_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncReadDataError);
		XDevmanShrekExpectedLastNotifyStep = 8;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XTRUE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_XDEVMAN_SHREK_FLASH_FORMAT_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XDevmanShrekNotifyFuncFormatError);
		XDevmanShrekExpectedLastNotifyStep = 6;
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XFALSE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "LABEL123.45");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	default:
		XDEVMAN_CHECK(0);
		break;
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrek_TestFree(XDEVMAN_SHREK_CONNECTION_TYPE eType)
{
	switch(eType)
	{
	case E_XDEVMAN_SHREK_FLASH_DETECTED_NORMAL:
	case E_XDEVMAN_SHREK_FLASH_FORMAT_NORMAL:
		XDevmanShrekSetNotifyFunc(XNULL);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		XDEVMAN_XTVFS_FILE_FreeConfig("XDEVMAN.DAT");
		break;
	case E_XDEVMAN_SHREK_FLASH_BIND_UNSUCCESSFUL:
		XDevmanShrekSetNotifyFunc(XNULL);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		break;
	default:
		XDEVMAN_CHECK(0);
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashDetectedNormalTest()
{

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_DETECTED_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 
}

PRVFUNC void XDevmanShrekDeviceInfoTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nReturnedDevicesNum=0;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_INFO physicalDeviceInfo;
	int i = 0;
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, phLDevices, &nReturnedDevicesNum)); 
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_CHECK(nReturnedDevicesNum == 1);
#else
	XDEVMAN_CHECK(nReturnedDevicesNum == 0);
#endif

	if(nReturnedDevicesNum>0)
	{
		XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[0], &deviceInfo));
		XDEVMAN_CHECK(deviceInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL);
		XDEVMAN_CHECK(deviceInfo.nCapabilitiesFlags == (XDEVMAN_LD_CAPABILITY_DATABASE|
			XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR));
		XDEVMAN_CHECK(deviceInfo.nLastErrorStatus == X_OK);
		XDEVMAN_CHECK(deviceInfo.isPrepareDisconnection == XFALSE);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_EXCLUSIVE_FREE);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
		XDEVMAN_CHECK(strcmp(deviceInfo.deviceSpec.diskInfo.driveLetter, "A:")==0);
		XDEVMAN_CHECK(strcmp(deviceInfo.deviceSpec.diskInfo.diskLabel, "INTERNAL.DSK")==0);
	}
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION, phLDevices, &nReturnedDevicesNum)); 
	XDEVMAN_CHECK(nReturnedDevicesNum == 0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, phLDevices, &nReturnedDevicesNum)); 
	XDEVMAN_CHECK(nReturnedDevicesNum == 1);

	if(nReturnedDevicesNum>0)
	{
		XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[0], &deviceInfo));
		XDEVMAN_CHECK(deviceInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL);
		XDEVMAN_CHECK(deviceInfo.nCapabilitiesFlags == XDEVMAN_LD_CAPABILITY_DATABASE);
		XDEVMAN_CHECK(deviceInfo.nLastErrorStatus == X_OK);
		XDEVMAN_CHECK(deviceInfo.isPrepareDisconnection == XFALSE);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_EXCLUSIVE_FREE);
		XDEVMAN_CHECK(deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
		XDEVMAN_CHECK(strcmp(deviceInfo.deviceSpec.diskInfo.driveLetter, "B:")==0);
#else
		XDEVMAN_CHECK(strcmp(deviceInfo.deviceSpec.diskInfo.driveLetter, "A:")==0);
#endif
		XDEVMAN_CHECK(strcmp(deviceInfo.deviceSpec.diskInfo.diskLabel, "LABEL123.45")==0);
	}

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phLDevices, &nReturnedDevicesNum)); 
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_CHECK(nReturnedDevicesNum == 2);
#else
	XDEVMAN_CHECK(nReturnedDevicesNum == 1);
#endif

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, phPDevices, &nReturnedDevicesNum)); 
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_CHECK(nReturnedDevicesNum == 2);
#else
	XDEVMAN_CHECK(nReturnedDevicesNum == 1);
#endif
	
	for(i=0; i<nReturnedDevicesNum; i++)
	{
		XDEVMAN_TEST_TRY(XDEVMAN_GetPhysicalDeviceInfo(phPDevices[i], &physicalDeviceInfo));
		XDEVMAN_CHECK(physicalDeviceInfo.deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC);
		XDEVMAN_CHECK(physicalDeviceInfo.isPermissionExpected == XFALSE);
		XDEVMAN_CHECK(physicalDeviceInfo.isPrepareDisconnection == XFALSE);
		XDEVMAN_CHECK(physicalDeviceInfo.isGenericInfoValid == XFALSE);
		XDEVMAN_CHECK(physicalDeviceInfo.nLogicalDevicesNum == 1);
	}
}

PRVFUNC void XDevmanShrekSearchDeviceTest()
{
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO search_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;


	search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER;
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	strcpy(search_info.value.driveLetter, "B:");
#else
	strcpy(search_info.value.driveLetter, "A:");
#endif
	XDEVMAN_TEST_TRY(XDEVMAN_FindLogicalDeviceHandle(&search_info, &hLDevice));
	XDEVMAN_CHECK(hLDevice != XDEVMAN_ILLEGAL_HANDLE);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(hLDevice, &deviceInfo));
	XDEVMAN_CHECK(deviceInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL);

	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
	strcpy(search_info.value.diskLabel, "INTERNAL.DSK");
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDEVMAN_TEST_TRY(XDEVMAN_FindLogicalDeviceHandle(&search_info, &hLDevice));
	XDEVMAN_CHECK(hLDevice != XDEVMAN_ILLEGAL_HANDLE);
	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(hLDevice, &deviceInfo));
	XDEVMAN_CHECK(deviceInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL);
#else
	XDEVMAN_CHECK(XDEVMAN_FindLogicalDeviceHandle(&search_info, &hLDevice) == XDEVMAN_ERR_NOT_FOUND);
#endif

	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
	strcpy(search_info.value.diskLabel, "ERROR.DSK");
	XDEVMAN_CHECK(XDEVMAN_FindLogicalDeviceHandle(&search_info, &hLDevice) == XDEVMAN_ERR_NOT_FOUND);
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashDisconnectNormalTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

	XDevmanShrek_CheckStep();

	XDevmanShrek_TestFree(E_XDEVMAN_SHREK_FLASH_DETECTED_NORMAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashFormatNormalTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XBOOL isReady = XFALSE;
	XDEVMAN_PROCESS_INFO process_info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_FORMAT_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum==1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[0], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);

	XDEVMAN_TEST_TRY(XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), phLDevices[0], XDEVMAN_DEVICE_NEED_SHARE));

	XDEVMAN_TEST_TRY(XDEVMAN_DeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),phLDevices[0], &isReady));
	XDEVMAN_CHECK(isReady == XFALSE);

	XDEVMAN_CHECK((XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),
		phLDevices[0], 1000)) == XDEVMAN_ERR_TIMEOUT);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);

	XDEVMAN_TEST_TRY(XDEVMAN_SetDefaultProcessInfo(E_XDEVMAN_PROCESS_TYPE_FORMAT, &process_info));  

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	process_info.data.formatData.ePartitionType = E_XPARTITION_TYPE_DATA_ONLY;
	process_info.data.formatData.bForbidUpdateModificationTime = XTRUE;

	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[0], &process_info));

	XDEVMAN_TEST_TRY(XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(), phLDevices[0], 5000));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashFormatNormalTestWithoutSetDefaults()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XBOOL isReady = XFALSE;
	XDEVMAN_PROCESS_INFO process_info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_FORMAT_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum==1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[0], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);

	XDEVMAN_TEST_TRY(XDEVMAN_SetDeviceNeed(XDEVMAN_GetDeviceUser(), phLDevices[0], XDEVMAN_DEVICE_NEED_SHARE));

	XDEVMAN_TEST_TRY(XDEVMAN_DeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),phLDevices[0], &isReady));
	XDEVMAN_CHECK(isReady == XFALSE);

	XDEVMAN_CHECK((XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(),
		phLDevices[0], 1000)) == XDEVMAN_ERR_TIMEOUT);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[0], &process_info));

	XDEVMAN_TEST_TRY(XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_GetDeviceUser(), phLDevices[0], 5000));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashBindErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_BIND_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);/* wait 10 seconds, give time for XDEBUG_ASSERT timeout*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum>0);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashDisconnectErrorTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

	XDevmanShrek_CheckStep();

	XDevmanShrek_TestFree(E_XDEVMAN_SHREK_FLASH_BIND_UNSUCCESSFUL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashMountErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_MOUNT_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashReadLabelErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_READ_LABEL_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashReadDataErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_READ_DATA_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus == X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDevmanShrekFlashFormatErrorTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XDEVMAN_PROCESS_INFO process_info;

	XDevmanShrek_TestPrepare(E_XDEVMAN_SHREK_FLASH_FORMAT_UNSUCCESSFUL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*8);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL, 
		phLDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);

	process_info.type=E_XDEVMAN_PROCESS_TYPE_FORMAT;
	process_info.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
	process_info.data.formatData.bRebootRequired = XFALSE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunProcess(phLDevices[nDevicesNum-1], &process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);/* wait 5 seconds*/

	XDEVMAN_TEST_TRY(XDEVMAN_GetDeviceInfo(phLDevices[nDevicesNum-1], &info));
	XDEVMAN_CHECK(info.nLastErrorStatus != X_OK);
	XDEVMAN_CHECK(info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); /* wait 3 seconds*/

}

