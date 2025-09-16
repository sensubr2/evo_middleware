/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XDEVMAN_TR_STUBS_H_
#define _XDEVMAN_TR_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef XTV_STUBS_XDEVMAN_TR_STUBS_ON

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
#include "xdevman_xtv.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_AddDevicesUser(XCHAR* pcUserName , 
											   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
	XDEVMAN_USER_HANDLE* phDeviceUser );

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
													XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices , 
													XUSHORT* pReturnedDevicesNum);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
	XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
	XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
	XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL* pIsReady);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_AddDevicesNativeUser(XCHAR* pcUserName, 
													 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
													 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
													 XULONG nUserData, 
													 XDEVMAN_USER_HANDLE* phDeviceUser);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
											  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											  XDEVMAN_DEVICE_NEED pDeviceNeed);

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TR_STUB_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
											  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											  XDEVMAN_DEVICE_NEED* pDeviceNeed);

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_TR_STUB_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
													 _in_ DEVICEMAN_DEVICE device,
													 _out_ XBOOL * pIsPowerNeeded);

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_TR_STUB_GetPowerState(_in_ DEVICEMAN_DEVICE device,
												_out_ DEVICEMAN_POWER_STATE * pPowerState);

#else
	
#define XDEVMAN_TR_STUB_AddDevicesUser(a,b,c)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_RemoveDevicesUser(a,b)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_GetConnectedDevices(a,b,c)			XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_GetDeviceInfo(a,b)					XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_FindLogicalDeviceHandle(a,b)		XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_DeviceIsReadyForUser(a,b,c)			XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_AddDevicesNativeUser(a,b,c,d,e)		XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_SetDeviceNeed(a,b,c)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XDEVMAN_TR_STUB_GetDeviceNeed(a,b,c)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define DEVICEMAN_TR_STUB_GetClientPowerNeed(a,b,c)			XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define DEVICEMAN_TR_STUB_GetPowerState(a,b)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")

#endif /* XTV_STUBS_XDEVMAN_TR_STUBS_ON */

#endif /* _XDEVMAN_TR_STUBS_H_ */


