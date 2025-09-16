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
#include "xdevman_xtv.h"
#include "deviceman.h"
#include "xdevman_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _DEVICEMAN_WRAPPER_CONNECTION_TYPE
{
	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NONE,
	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NORMAL,
	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_FOREIGN_FORMAT,
	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_REFORMAT,
	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_WAIT_FOR_DEVICE_AT_FORMAT,

	E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_LAST
}DEVICEMAN_WRAPPER_CONNECTION_TYPE;

typedef void (* DEVICEMAN_WRAPPER_NOTIFY_CALLBACK)  /* \XRPC_CB ASYNC */  (void * clientData   /* \XRPC IN */ , 
																		   XLONG eventData1, 
																		   XLONG eventData2,
																		   int nStep);

#define PACK_NOTIFY_DATA_BYTE(b1, b2, b3, b4)		( ((b1) & 0xff) | (((b2) & 0xff) << 8) | (((b3) & 0xff) << 16) | (((b4) & 0xff) << 24) )
#define PACK_NOTIFY_DATA_SHORT(s1, s2)		( ((s1) & 0xffff) | (((s2) & 0xffff) << 16) )

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static DEVICEMAN_CLIENT_HANDLE hClient;

static DEVICEMAN_CLIENT_HANDLE hClient2;

static DEVICEMAN_CLIENT_HANDLE hClient3;

static DEVICEMAN_WRAPPER_NOTIFY_CALLBACK DevicemanWrapper_Pack_NotifyFunc = XNULL;

static DEVICEMAN_WRAPPER_NOTIFY_CALLBACK DevicemanWrapper_Pack_DefaultNotifyFunc = XNULL;

static int DevicemanWrapperNotifyStep = 0;

static int DevicemanWrapperDefaultNotifyStep = 0;

static int DevicemanWrapperExpectedLastNotifyStep = 0;

static XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceUnderTest = XDEVMAN_ILLEGAL_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void DevicemanWrapper_TestNotify(void * clientData, XLONG eventData1, XLONG eventData2);

PRVFUNC void DevicemanWrapper_DefaultTestNotify(void * clientData, XLONG eventData1, 
	XLONG eventData2);

PRVFUNC void DevicemanWrapper_SetNotifyFunc(DEVICEMAN_WRAPPER_NOTIFY_CALLBACK pNotify, 
	int nExpectedLastStep);

PRVFUNC void DevicemanWrapper_CheckStep();

PRVFUNC void DevicemanWrapperNotifyFuncNormal(void * clientData, XLONG eventData1, 
	XLONG eventData2, int nStep);

PRVFUNC void DevicemanWrapperNotifyFuncForeignFormat(void * clientData, 
	XLONG eventData1, XLONG eventData2, int nStep);

PRVFUNC void DevicemanWrapperNotifyFuncReformat(void * clientData, XLONG eventData1, 
	XLONG eventData2, int nStep);

PRVFUNC void DevicemanWrapperNotifyFuncWaitWithFormat(void * clientData, 
	XLONG eventData1, XLONG eventData2, int nStep);

PRVFUNC void DevicemanWrapper_TestPrepare(DEVICEMAN_WRAPPER_CONNECTION_TYPE eType);

PRVFUNC void DevicemanWrapper_TestFree(DEVICEMAN_WRAPPER_CONNECTION_TYPE eType);

PRVFUNC void DevicemanWrapperConnectDeviceTest();

PRVFUNC void DevicemanWrapperAPIsCheckTest();

PRVFUNC void DevicemanWrapperDisconnectDeviceTest();

PRVFUNC void DevicemanWrapperConnectForeignFormatDeviceTest();

PRVFUNC void DevicemanWrapperDisconnectForeignFormatDeviceTest();

PRVFUNC void DevicemanWrapperConnectReformatDeviceTest();

PRVFUNC  void DevicemanWrapperDisconnectReformatDeviceTest();

PRVFUNC void DevicemanWrapperConnectWaitWithFormatDeviceTest();

PRVFUNC void DevicemanWrapperDisconnectWaitWithFormatDeviceTest();

PRVFUNC void DevicemanWrapperRegisterAllDevicesClientTest();

PRVFUNC void DevicemanWrapperRegisterInternalDiksClientTest();

PRVFUNC void DevicemanWrapperRegisterAllDevicesClientDefaultFuncTest();

PRVFUNC void DevicemanWrapperUnregisterClientsTest();

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEVMAN_AddDevicemanWrapperTests(XBOOL bCheckErrors)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	pSuite = CU_add_suite("DEVICEMAN WRAPPER tests", XDEVMAN_SuiteInit, XDEVMAN_SuiteCleanup); 
    
	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_INIT_TEST, XDevmanInitTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_ADD_ALL_DEVICES_CLIENT_TEST, DevicemanWrapperRegisterAllDevicesClientTest);
	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_ADD_INTERNAL_DISK_CLIENT_TEST, DevicemanWrapperRegisterInternalDiksClientTest);
	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_ADD_ALL_DEVICES_CLIENT_DEF_FUNC_TEST, 
		DevicemanWrapperRegisterAllDevicesClientDefaultFuncTest);
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_CONNECTION_TEST, DevicemanWrapperConnectDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_API_CHECK_AFTER_CONNECTION_TEST, DevicemanWrapperAPIsCheckTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_ADD_DEVICE_DISCONNECTION_TEST, DevicemanWrapperDisconnectDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_WITH_FOREIGN_FORMAT_CONNECTION_TEST, DevicemanWrapperConnectForeignFormatDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_WITH_FOREIGN_FORMAT_DISCONNECTION_TEST, DevicemanWrapperDisconnectForeignFormatDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_CONNECTION_REFORMAT_TEST, DevicemanWrapperConnectReformatDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DEVICE_DISCONNECTION_AFTER_REFORMAT_TEST, DevicemanWrapperDisconnectReformatDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_WAIT_DEVCIE_TEST, DevicemanWrapperConnectWaitWithFormatDeviceTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_DISCONNECT_AFTER_WAIT_DEVICE_TEST, DevicemanWrapperDisconnectWaitWithFormatDeviceTest);
#endif	
	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_UNREGISTER_CLIENTS_TEST, DevicemanWrapperUnregisterClientsTest);

	CU_add_test(pSuite, XDEVMAN_DEVICEMAN_WRAPPER_TERM_TEST, XDevmanTermTest);
}



/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_TestNotify(void * clientData, 
										 XLONG eventData1, 
										 XLONG eventData2)
{
	if(DevicemanWrapper_Pack_NotifyFunc)
	{
		DevicemanWrapper_Pack_NotifyFunc(clientData, eventData1, eventData2, DevicemanWrapperNotifyStep);
		DevicemanWrapperNotifyStep++;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_DefaultTestNotify(void * clientData, 
												XLONG eventData1, 
												XLONG eventData2)
{
	if(DevicemanWrapper_Pack_DefaultNotifyFunc)
	{
		DevicemanWrapper_Pack_DefaultNotifyFunc(clientData, eventData1, eventData2, DevicemanWrapperDefaultNotifyStep);
		DevicemanWrapperDefaultNotifyStep++;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_SetNotifyFunc(DEVICEMAN_WRAPPER_NOTIFY_CALLBACK pNotify, 
											int nExpectedLastStep)
{
	DevicemanWrapper_Pack_NotifyFunc = pNotify;
	DevicemanWrapper_Pack_DefaultNotifyFunc = pNotify;
	DevicemanWrapperNotifyStep = 0;
	DevicemanWrapperDefaultNotifyStep = 0;
	DevicemanWrapperExpectedLastNotifyStep = nExpectedLastStep;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_CheckStep()
{
	XDEVMAN_CHECK(DevicemanWrapperNotifyStep == DevicemanWrapperExpectedLastNotifyStep);
	XDEVMAN_CHECK(DevicemanWrapperDefaultNotifyStep == DevicemanWrapperExpectedLastNotifyStep);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperNotifyFuncNormal(void * clientData, 
											  XLONG eventData1, 
											  XLONG eventData2, 
											  int nStep)
{
	XLONG eventDataTemp;
	switch(nStep)
	{
	case 0: /* active state reached */
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_ON, E_DEVICEMAN_POWER_STATE_OFF);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	case 1: /* power change after active state is reached */
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_OFF, E_DEVICEMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperNotifyFuncForeignFormat(void * clientData, 
													 XLONG eventData1, 
													 XLONG eventData2, 
													 int nStep)
{
	switch(nStep)
	{
	default:
		break;
	}
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperNotifyFuncReformat(void * clientData, 
												XLONG eventData1, 
												XLONG eventData2, 
												int nStep)
{
	XLONG eventDataTemp;
	switch(nStep)
	{
	case 0:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_ON, E_DEVICEMAN_POWER_STATE_OFF);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	case 1:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_OFF, E_DEVICEMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	case 2:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_ON, E_DEVICEMAN_POWER_STATE_OFF);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	case 3:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_OFF, E_DEVICEMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperNotifyFuncWaitWithFormat(void * clientData, 
													  XLONG eventData1, 
													  XLONG eventData2, 
													  int nStep)
{
	XLONG eventDataTemp;
	switch(nStep)
	{
	case 0:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_ON, E_DEVICEMAN_POWER_STATE_OFF);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	case 1:
		eventDataTemp = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
		XDEVMAN_CHECK(eventData1 == eventDataTemp);
		eventDataTemp = PACK_NOTIFY_DATA_SHORT(E_DEVICEMAN_POWER_STATE_OFF, E_DEVICEMAN_POWER_STATE_ON);
		XDEVMAN_CHECK(eventData2 == eventDataTemp);
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_TestPrepare(DEVICEMAN_WRAPPER_CONNECTION_TYPE eType)
{
	XTVFS_COMMON_INFO info;
	char xdevman_data[12];
	int nValue = 0;

	switch(eType)
	{
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NORMAL:
		DevicemanWrapper_SetNotifyFunc(DevicemanWrapperNotifyFuncNormal, 2);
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
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_FOREIGN_FORMAT:
		DevicemanWrapper_SetNotifyFunc(DevicemanWrapperNotifyFuncForeignFormat, 0);
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_REFORMAT:
		DevicemanWrapper_SetNotifyFunc(DevicemanWrapperNotifyFuncReformat, 4);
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
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_WAIT_FOR_DEVICE_AT_FORMAT:
		DevicemanWrapper_SetNotifyFunc(DevicemanWrapperNotifyFuncWaitWithFormat, 2);
		info.m_bBindSucceeds = XTRUE;
		info.m_bMountSucceeds = XFALSE;
		info.m_bFormatSucceeds = XTRUE;
		info.m_bUnmountSucceeds = XTRUE;
		info.m_bUnbindSucceeds = XTRUE;
		strcpy(info.m_pcDiskLabel, "");
		strcpy(info.m_pcDeviceCfgFileName, "");
		XDEVMAN_XTVFS_COMMON_SetConfig(&info);
		break;
	default:
		XDEVMAN_CHECK(0);
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapper_TestFree(DEVICEMAN_WRAPPER_CONNECTION_TYPE eType)
{
	switch(eType)
	{
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NORMAL:
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_REFORMAT:
	case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_WAIT_FOR_DEVICE_AT_FORMAT:
		DevicemanWrapper_SetNotifyFunc(XNULL, 0);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		XDEVMAN_XTVFS_FILE_FreeConfig("XDEVMAN.DAT");
		break;
		case E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_FOREIGN_FORMAT:
		DevicemanWrapper_SetNotifyFunc(XNULL, 0);
		XDEVMAN_XTVFS_COMMON_FreeConfig();
		break;
	default:
		XDEVMAN_CHECK(0);
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperConnectDeviceTest()
{
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;
#endif

	DevicemanWrapper_TestPrepare(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NORMAL);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);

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
PRVFUNC void DevicemanWrapperAPIsCheckTest()
{
	XBOOL isPowerNeeded = XFALSE;
	XBOOL isLast = XFALSE;
	DEVICEMAN_POWER_STATE ePowerState = E_DEVICEMAN_POWER_STATE_UNDEF;

	XDEVMAN_TEST_TRY(DEVICEMAN_GetClientPowerNeed(hClient, E_DEVICEMAN_DEVICE_DISK1, 
		&isPowerNeeded));
	XDEVMAN_CHECK(isPowerNeeded == XFALSE);

	XDEVMAN_TEST_TRY(DEVICEMAN_IsOtherClientsNeedPower(hClient, E_DEVICEMAN_DEVICE_DISK1,
		&isLast));
	XDEVMAN_CHECK(isLast == XFALSE);

	XDEVMAN_TEST_TRY(DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1,&ePowerState));
	XDEVMAN_CHECK(ePowerState == E_DEVICEMAN_POWER_STATE_ON);

	XDEVMAN_TEST_TRY(DEVICEMAN_SetClientPowerNeed(hClient2, E_DEVICEMAN_DEVICE_DISK1,XTRUE));

	XDEVMAN_TEST_TRY(DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1, E_DEVICEMAN_POWER_STATE_ON));

	XDEVMAN_TEST_TRY(DEVICEMAN_GetClientPowerNeed(hClient, E_DEVICEMAN_DEVICE_DISK1, 
		&isPowerNeeded));
	XDEVMAN_CHECK(isPowerNeeded == XFALSE);

	XDEVMAN_TEST_TRY(DEVICEMAN_GetClientPowerNeed(hClient2, E_DEVICEMAN_DEVICE_DISK1, 
		&isPowerNeeded));
	XDEVMAN_CHECK(isPowerNeeded == XTRUE);

	XDEVMAN_TEST_TRY(DEVICEMAN_IsOtherClientsNeedPower(hClient2, E_DEVICEMAN_DEVICE_DISK1,
		&isLast));
	XDEVMAN_CHECK(isLast == XFALSE);

	XDEVMAN_TEST_TRY(DEVICEMAN_IsOtherClientsNeedPower(hClient, E_DEVICEMAN_DEVICE_DISK1,
		&isLast));
	XDEVMAN_CHECK(isLast == XTRUE);

}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperDisconnectDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	DevicemanWrapper_CheckStep();

	DevicemanWrapper_TestFree(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_NORMAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperConnectForeignFormatDeviceTest()
{
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO info;
#endif

	DevicemanWrapper_TestPrepare(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_FOREIGN_FORMAT);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);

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
PRVFUNC void DevicemanWrapperDisconnectForeignFormatDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	DevicemanWrapper_CheckStep();

	DevicemanWrapper_TestFree(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_FOREIGN_FORMAT);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperConnectReformatDeviceTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XDEVMAN_PROCESS_INFO process_info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	DevicemanWrapper_TestPrepare(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_REFORMAT);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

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

}

/*---------------------------------------------------------------------------*/
PRVFUNC  void DevicemanWrapperDisconnectReformatDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	DevicemanWrapper_CheckStep();

	DevicemanWrapper_TestFree(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_REFORMAT);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperConnectWaitWithFormatDeviceTest()
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO info;
	XDEVMAN_PROCESS_INFO process_info;
#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices[XDEVMAN_MAX_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO ph_process_info;
#endif

	DevicemanWrapper_TestPrepare(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_WAIT_FOR_DEVICE_AT_FORMAT);

	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);

#ifdef XTVSER_FEATURE_DEVICES_WHITE_LIST
	XDEVMAN_TEST_TRY(XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL, 
		phPDevices, &nDevicesNum));
	XDEVMAN_CHECK(nDevicesNum == 1);

	ph_process_info.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION;
	ph_process_info.data.permissionData.bConnectionAllowed = XTRUE;
	XDEVMAN_TEST_TRY(XDEVMAN_RunPhysicalDeviceProcess(phPDevices[nDevicesNum-1], &ph_process_info));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5);
#endif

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

	XDEVMAN_TEST_TRY(DEVICEMAN_SetClientPowerNeed(hClient2, E_DEVICEMAN_DEVICE_DISK1,XTRUE));

	XDEVMAN_TEST_TRY(DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1, E_DEVICEMAN_POWER_STATE_ON));

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*10);/* wait 5 seconds*/

}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperDisconnectWaitWithFormatDeviceTest()
{
	XDEVMAN_CONMGR_TEST_SetConfig(E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*5); 

	DevicemanWrapper_CheckStep();

	DevicemanWrapper_TestFree(E_DEVICEMAN_WRAPPER_CONNECTION_TYPE_WAIT_FOR_DEVICE_AT_FORMAT);
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperRegisterAllDevicesClientTest()
{
	XDEVMAN_TEST_TRY(DEVICEMAN_RegisterClient("CLIENT1", 
		F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES, 
		DevicemanWrapper_TestNotify, XNULL, &hClient));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperRegisterInternalDiksClientTest()
{
	XDEVMAN_TEST_TRY(XDEVICEMAN_RegisterClient("CLIENT2", 1, 
		E_DEVICEMAN_DEVICE_DISK1, &hClient2));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperRegisterAllDevicesClientDefaultFuncTest()
{
	XDEVMAN_TEST_TRY(DEVICEMAN_SetDefaultNotifyCallback(DevicemanWrapper_DefaultTestNotify));
	XDEVMAN_TEST_TRY(DEVICEMAN_RegisterClient("CLIENT3", 
		F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES, 
		DEVICEMAN_NOTIFY_CALLBACK_DEFAULT, XNULL, &hClient3));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DevicemanWrapperUnregisterClientsTest()
{
	XDEVMAN_TEST_TRY(DEVICEMAN_UnregisterClient(hClient3));
	XDEVMAN_TEST_TRY(XDEVICEMAN_UnregisterClient(hClient2));
	XDEVMAN_TEST_TRY(DEVICEMAN_UnregisterClient(hClient));
}

