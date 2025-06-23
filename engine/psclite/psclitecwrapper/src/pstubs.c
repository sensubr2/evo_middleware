/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  PSCLITE                                           *
*  Task/Module Name    :  Stubs for Zapper Box                *
*  File Name           :  Pstubs.c                                            *
*  Author              :  Pranay Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This Module provides the XTV two step initialization functionality for zapper boxes.                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   pranayJ  $$Date:   Dec 30 2010 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "xtv1_037.h"
#include "deviceman.h"

XSTATUS XCLIENT_RegisterBroadcast(_in_ XUCHAR * client_name ,
										_in_ XCLIENT_NOTIFY_TYPE notify_type,
										_in_ XCLIENT_notifyFUNC func)
{
  return XSTATUS_OK;
}

XSTATUS XINIT_RegisterStateNotifyFunc(_in_ XINIT_STATE_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
  return XSTATUS_OK;
}

XSTATUS XINIT_RegisterPvrStatusNotifyFunc(_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
  return XSTATUS_OK;
}

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser)
{
  *phXinitUser = 0;
  return XSTATUS_OK;
}

XSTATUS XINIT_ClientEnteredMode(
			_in_	XINIT_USER_HANDLE		hXinitUser,
			_in_	XINIT_MODE_BITMASK 		required_mode,
			_in_	XSTATUS					mode_status)
{
  return XSTATUS_OK;
}

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices, 
									_out_ XUSHORT* pReturnedDevicesNum ) 
{
  *pReturnedDevicesNum = 0;
  *phLDevices = 0;
  return XSTATUS_OK;
}

XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName , 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   _out_ XDEVMAN_USER_HANDLE* phDeviceUser)
{
  *phDeviceUser = 0;
  return XSTATUS_OK;
}

XSTATUS XDEVMAN_GetConnectedPhysicalDevices(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, 
											_out_ XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices , 
											_out_ XUSHORT* pReturnedDevicesNum )
{
  *pReturnedDevicesNum = 0;
  *phPDevices = 0;
  return XSTATUS_OK;
}

XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
  return XSTATUS_OK;
}

XSTATUS XINIT_GetState(_out_ XINIT_STATE *pState)
{
  *pState = E_XINIT_STATE_LIVE_MODE;
  return XSTATUS_OK;
}

XSTATUS XINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *mode)
{
    *mode = XINIT_MODE_FULL_PVR;
    return XSTATUS_OK;
}

