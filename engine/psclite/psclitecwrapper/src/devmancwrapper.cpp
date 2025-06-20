/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  devmanCWrapper.cpp
*  Author              :  ramanan m
*  Originated          :  09/07/2008 7:00:00 GMT
*
******************************************************************************/

extern "C" {
#include "xtv1_037.h"
#include "deviceman.h"
#include "x37_xdevman.h"
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
										 _in_ void * clientData                           /* \XRPC IN */ ,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ )
/*!<
  \Description: Register a device manager client with a callback function for notifications of devices events
  NOTE: A new client registeration does not cause devices to change their state - e.g. their
  power save mode or power state.
  \Parameters:
      \- clientName : client name - for debug purposes
	  \- notifyDevices : a list of devices on which the client wants to receive notifications - a bitwise OR of
		F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(device) values, or
		F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES if client wants notifications on all devices
      \- notifyFunc : client callback function for notifications about devices events, or
		DEVICEMAN_NOTIFY_CALLBACK_NONE if the client does not want notifications, or
		DEVICEMAN_NOTIFY_CALLBACK_DEFAULT if the client uses the default callback function
      \- clientData : pointer to data that will be passed in calls to the client callback function
      \- phClient : pointer to return a client handle
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/
{
  return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerSaving)
/*!<
  \Description: Set the device power save requirement of a registered client.
  This call may cause the device to change its power state. The device manager decides
  the power up/down policy of a device according to the registered clients power need and
  power save settings.

  \Parameters:
      \- hClient : client handle
	  \- device : device id (or E_DEVICEMAN_DEVICE_ALL for all devices)
      \- isPowerSaving : TRUE if the client wants the device to save power, FALSE if not
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/
{
  return XSTATUS_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerNeeded)
/*!<
  \Description: Set the device power requirement of a registered client.
  This call may cause the device to change its power state. The device manager decides
  the power up/down policy of a device according to the registered clients power need and
  power save settings.

  When the device is in power-save mode:
  If ANY of the registered clients sets isPowerNeeded = TRUE, then :
  - if the device is powered up it will not power down
  - if the device is not powered up it will start its power up sequence. The
  device state change is asynchronous. Before accessing the device the client
  must wait for a "power is on" state notification via its notify function.

  If ALL the registered components set isPowerNeeded = FALSE, the device will
  power down (after a possible timeout or other internal logic).

  \Parameters:
      \- hClient : client handle
	  \- device : device id (or E_DEVICEMAN_DEVICE_ALL for all devices)
      \- isPowerNeeded : TRUE if the client needs device access, FALSE if not
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/
{
	return XSTATUS_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
										_out_ DEVICEMAN_POWER_STATE * pPowerState             /* \XRPC OUT */ )
/*!<
  \Description: get the device current power state
  \Parameters:
      \- device : device id
      \- pPowerState : pointer to return the device current power state
  \Returns:
\*===========================================================================*/
{
	return XSTATUS_OK;
}

/*===========================================================================*/

PUBFUNC XSTATUS XDEVMAN_GetDeviceExtendedErrorInfo (_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE handle,
									_in_ XSTATUS last_operation_error,
									_out_ XSTATUS *extended_error_code)
/*
\Description: get the disk failure reason
\Parameters:
	\-input : handle of the failed device
	\-input :last error code reported for the failed device
	\-output : extended error which describes the failure reason
\Returns: xstatus

*/
{
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												_in_ XUSHORT commandTag,
												_in_ DEVICEMAN_COMMAND_STATUS commandStatus)
/*!<
  \Description: Command Status callback from deviceman clients on execution
   of Disk Suspend Access command from deviceman before format
  \Parameters:
      \- hClient : client Handle
      \- commandTag : Id of the client for unique identification
      \- commandStatus : status of command execution is Successful or failure
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

{
	return XSTATUS_OK;
}

