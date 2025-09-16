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
#include "DVRLitePack.h"
#include "xdevman_xtv.h"
#include "xtvfsapi_tr_iface.h"
#include "xdevman_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XDEVMAN_USER_HANDLE hDeviceUser;

static XDEVMAN_USER_HANDLE hDeviceUser2;

static XDEVMAN_NATIVE_USER_CALLBACK XDEVMAN_PACK_NotifyFunc = XNULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void TestNotify(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
	XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XDEVMAN_USER_HANDLE XDEVMAN_GetDeviceUser()
{
	return hDeviceUser;
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_PACK_SetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify)
{
	XDEVMAN_PACK_NotifyFunc = pNotify;
}

/*===========================================================================*/
PUBFUNC int XDEVMAN_SuiteInit(void){
	return 0; /* SUCCESS */
}

/*===========================================================================*/
PUBFUNC int XDEVMAN_SuiteCleanup(void){
	return 0; /* SUCCESS */
}

#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
PRVFUNC XDevmanInitPrepareInternalDisk()
{
	int hPBag = 0;
	XI64 nTotalSectors;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	void* pPos = XNULL;

	pDrive = XTVFS_RES_FindDrive("A:", &pPos);
	if(pDrive == XNULL)
	{
	XTVFS_CreatePpartInfoBag("A:",&hPBag);
	XTVFS_SetPpartInfoSectorSize(hPBag, 512);
	XI64SetLong(&nTotalSectors, 0, 500000000);
	XTVFS_SetPpartInfoTotalSectors(hPBag, &nTotalSectors);
	XTVFS_Bind ("/dev/sda", "/dev/sda", "A:",hPBag);
	XTVFS_Mount ("A:");
	pDrive = XTVFS_RES_FindDrive("A:", &pPos);
	if(pDrive != XNULL)
	{
		pDrive->m_flagsPowerStates = E_XTV_POWER_STATE_OFF|E_XTV_POWER_STATE_ON;
		pDrive->m_ePowerState = E_XTV_POWER_STATE_ON;
	}
}
}
#endif

/*===========================================================================*/
PUBFUNC void XDevmanInitTest() 
{
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
	XDevmanInitPrepareInternalDisk();
#endif
	XDEVMAN_TEST_TRY(XDEVMAN_Init());
}

/*===========================================================================*/
PUBFUNC void XDevmanTermTest() 
{
	XDEVMAN_TEST_TRY(XDEVMAN_Term());
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*2); /* wait for 2 seconds */
}

/*===========================================================================*/
PUBFUNC void XDevmanAddNativeUserTest()
{
	XDEVMAN_TEST_TRY(XDEVMAN_AddDevicesNativeUser("USER1", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,  
		TestNotify, 0, &hDeviceUser));
}

/*===========================================================================*/
PUBFUNC void XDevmanAddUserTest()
{
	XDEVMAN_TEST_TRY(XDEVMAN_AddDevicesUser("USER2", E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, &hDeviceUser2)); 
}

/*===========================================================================*/
PUBFUNC void XDevmanRemoveUserTest()
{
	XDEVMAN_TEST_TRY(XDEVMAN_RemoveDevicesUser(hDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)); 
	XDEVMAN_TEST_TRY(XDEVMAN_RemoveDevicesUser(hDeviceUser2, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)); 
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_AddCommonTests(XBOOL bCheckErrors)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	pSuite = CU_add_suite("XDEVMAN tests", XDEVMAN_SuiteInit, XDEVMAN_SuiteCleanup); 
    
	CU_add_test(pSuite, XDEVMAN_INIT_TEST, XDevmanInitTest);

	CU_add_test(pSuite, XDEVMAN_ADD_ALL_DEVICES_NATIVE_USER_TEST, XDevmanAddNativeUserTest);
	CU_add_test(pSuite, XDEVMAN_ADD_INTERNAL_DISK_ONLY_USER_TEST, XDevmanAddUserTest);
	CU_add_test(pSuite, XDEVMAN_REMOVE_USERS_TEST, XDevmanRemoveUserTest);

	CU_add_test(pSuite, XDEVMAN_TERM_TEST, XDevmanTermTest);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void TestNotify(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
						XDEVMAN_STATE_TYPE eStateType,
						XUSHORT oldState,
						XUSHORT newState,
						XULONG nData)
{
	if(XDEVMAN_PACK_NotifyFunc)
	{
		XDEVMAN_PACK_NotifyFunc(hDevice, eStateType, oldState, newState, nData);
	}
}

