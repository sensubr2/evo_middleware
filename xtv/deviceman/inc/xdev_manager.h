/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEV_MANAGER_H_
#define _XDEV_MANAGER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdevman_xtv.h"
#include "xdevman_int.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS XDEVMAN_InitInternal(void);

XSTATUS XDEVMAN_TermInternal(void);

XSTATUS XDEVMAN_AddDevicesUserInternal(XCHAR* pcUserName, 
									   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									   XDEVMAN_USER_HANDLE* phDeviceUser);

XSTATUS XDEVMAN_AddDevicesNativeUserInternal(XCHAR* pcUserName, 
											 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
											 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
											 XULONG nUserData,
											 XBOOL   isXtvClient,
											 XDEVMAN_USER_HANDLE* phDeviceUser);

XSTATUS XDEVMAN_RemoveDevicesUserInternal(XDEVMAN_USER_HANDLE hDeviceUser, 
										  XDEVMAN_LOGICAL_DEVICE_TYPE deviceType);

XSTATUS XDEVMAN_GetConnectedDevicesInternal(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
											XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices, 
											XUSHORT* pReturnedDevicesNum);

XSTATUS XDEVMAN_GetDeviceInfoInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo);
									  
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT  
XSTATUS XDEVMAN_GetLogicalDevicePropInternal(
                                     XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
                                     XDEVMAN_LOGICAL_DEVICE_PROP prop, 
                                     XDATA *value);
									 
XSTATUS XDEVMAN_FindLogicalDeviceHandleInternalEx(XDEVMAN_LOGICAL_DEVICE_PROP prop, 
                                          XDATA *value,
                                          XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice);
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
XSTATUS XDEVMAN_FindLogicalDeviceHandleInternal(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
												XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice);

XSTATUS XDEVMAN_SetDeviceNeedInternal(XDEVMAN_USER_HANDLE hDeviceUser, 
									  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									  XDEVMAN_DEVICE_NEED deviceNeed);

XSTATUS XDEVMAN_SetPowerSaveInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
										XDEVMAN_POWER_SAVE_MODE powerSaveMode);

XSTATUS XDEVMAN_GetDeviceNeedInternal(XDEVMAN_USER_HANDLE hDeviceUser, 
									  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									  XDEVMAN_DEVICE_NEED* pDeviceNeed);

XSTATUS XDEVMAN_DeviceIsReadyForUserInternal(XDEVMAN_USER_HANDLE hDeviceUser,
											 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
											 XBOOL* pIsReady);

XSTATUS XDEVMAN_RunProcessInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
								   XDEVMAN_PROCESS_INFO* pProcessInfo);

XSTATUS XDEVMAN_WaitForDeviceIsReadyForUserInternal(XDEVMAN_USER_HANDLE hDeviceUser,
													XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
													XULONG nTimeout);

XSTATUS XDEVMAN_GetConnectedPhysicalDevicesInternal(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, 
													XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices, 
													XUSHORT* pReturnedDevicesNum);

XSTATUS XDEVMAN_GetPhysicalDeviceInfoInternal(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
											  XDEVMAN_PHYSICAL_DEVICE_INFO* pDeviceInfo);

XSTATUS XDEVMAN_GetPhysicalDeviceInfoInternalEx(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
											  XDEVMAN_PHYSICAL_DEVICE_INFO_EX* pDeviceInfo);

XSTATUS XDEVMAN_RunPhysicalDeviceProcessInternal(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
												 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo);

PUBFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Push(XULONG reason, XCLIENT_ID nClientID,
	XULONG identifier, NOTIFY_RESULT result, XULONG *pnNotificationID);

PUBFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Pop(XULONG nNotificationID, 
	XCLIENT_ID *pDestClientID, XNOTIFY_PAYLOAD* pPayload);

PUBFUNC void XDEVMAN_ManipulateClientNotification4DiskSuspend(XBOOL isIncrement);

#endif /*_XDEV_MANAGER_H_*/

