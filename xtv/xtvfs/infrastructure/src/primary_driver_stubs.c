/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  File System primary driver stubs
*  Task/Module Name    :
*  File Name           :
*  Author              :
*
*  Description         :
*                      :
*
******************************************************************************
*
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "xtvdisk.h"
#include "xtvfs.h"
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvfs_driver.h"
#include "msd_internal.h"
#include "msd_high.h"
#include "xtvfs_xdebug.h"

#ifndef __KERNEL__
#include "xtvhdtests.h"
#endif /*__KERNEL__*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("primary_driver_stubs.c",XFS)
 

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static DRIVER_ID s_primary_driver_id = INVALID_DRIVER_ID; /* The ID of the primary driver */
static DEVICE_CONNECTION_FUNC		s_device_connection_func = NULL;
static DEVICE_DISCONNECTION_FUNC	s_device_disconnection_func = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
	According to the design, the drivers are notifying the MSD about a device connection
	only in the case that a disk that is to be connected is the internal disk. This is because
	this is the only disk that its connection is notified by XTVFS (in XTVFS_Bind) and not by the drivers. 
	As disks can not be disconnected in legacy platforms, the internal disk can only be connected once.

	For a more elaborate explanation including a sequence diagram, see the design document. 
*/

XSTATUS XtvfsDrivers_ConnectDevice_legacy(char *deviceName) 
{
	/**
		This function is called from XTVFS_Bind.
		Only the first time that the internal disk is bound, we connect the 
		through the MSD. For all other calls, the function does nothing.
	*/
	static int s_already_connected_internal_device = 0 ; 
	XSTATUS status = X_ERROR; 
	MSD_DEVICE_ID deviceId; 
	char internalDeviceName[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_ConnectDevice_legacy); 

	/* the internal disk can only be connected once*/
	if (0 == s_already_connected_internal_device) {
		MSD_HIGH_GetInternalDeviceName(internalDeviceName,MSD_INTERNAL_DEVICE_NAME_BUFFER);
		/* Connect the device only if it is the internal device */
		if (0 == strcmp(internalDeviceName,deviceName)) {
			XDEBUG_ASSERT(INVALID_DRIVER_ID != s_primary_driver_id);

			status = MSD_DeviceConnectedByName(s_primary_driver_id, deviceName,&deviceId);
			XERR_GO(X_OK == status);
			s_already_connected_internal_device = 1 ; 
		}
	} 
	status = X_OK ; 
XDEBUG_EXIT_POINT
	return status ; 
}

XSTATUS XtvfsDrivers_DisconnectDevice_legacy(MSD_DEVICE_ID devId)
{
	ARGSUSED_INT((int)devId);
	return X_OK; 
}


XSTATUS XtvfsDrivers_RegisterPrimaryDriver(void)
{
	XSTATUS status = X_ERROR; 

	XDEBUG_DEFINE_FUNC(XtvfsDrivers_RegisterPrimaryDriver); 
	if (INVALID_DRIVER_ID == s_primary_driver_id) {
		s_primary_driver_id = MSD_RegisterDriver("Primary Driver"); 
		XERR_GO(INVALID_DRIVER_ID != s_primary_driver_id); 

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_WRITE, (void*) XHddLowWrite); 
		XERR_GO_P(X_OK,status);

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_READ, (void*) XHddLowRead); 
		XERR_GO_P(X_OK,status);

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_OPEN, (void*) XHddLowOpen); 
		XERR_GO_P(X_OK,status);

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_FLUSH, (void*) XHddLowFlush); 
		XERR_GO_P(X_OK,status);

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_GET_SERIAL_NUMBER, (void*) XHddLowGetSerialNumber); 
		XERR_GO_P(X_OK,status);

		status = MSD_SetCallbackInternal(s_primary_driver_id, E_CALLBACK_TYPE_INTERNAL_EXAC_ATA_CMD, (void*) XHddLowExecATACommand); 
		XERR_GO_P(X_OK,status);

		status = MSD_FinalizeRegistration(s_primary_driver_id); 
		XERR_GO_P(X_OK,status);

	/**
		If we are in legacy, we need to register the legacy driver connection and disconnection
		functions. Otherwise, we register the default functions - here we utilize compile time polymorphism, 
		as XtvfsDrivers_ConnectDeviceDefault is implemented in xtvhdlinux.c and in bda.c which do not compile together.
	*/

#ifdef MODERN_PLATFORM
		s_device_connection_func = XtvfsDrivers_ConnectDeviceDefault ; 
		s_device_disconnection_func = XtvfsDrivers_DisconnectDeviceDefault ; 
#else
		s_device_connection_func = XtvfsDrivers_ConnectDevice_legacy ; 
		s_device_disconnection_func = XtvfsDrivers_DisconnectDevice_legacy ; 
#endif
	} else {
		XDEBUG_LOW_REPORT_0(0u,"Primary driver already registered");
	}

	status = X_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}

DRIVER_ID XtvfsDrivers_GetPrimaryDriverId(void)
{
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_GetPrimaryDriverId);
	XDEBUG_ASSERT(INVALID_DRIVER_ID != s_primary_driver_id);

	return s_primary_driver_id;
}

XSTATUS XtvfsDrivers_ConnectDevice(char *deviceName) 
{
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_ConnectDevice);
	if (s_device_connection_func)
    {
		return s_device_connection_func(deviceName); 
	}
	else
	{
		XDEBUG_WARNING_0(0u,"s_device_connection_func is not initialized");
		return X_ERROR;
	}
}

XSTATUS XtvfsDrivers_DisconnectDevice(MSD_DEVICE_ID devId)
{
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_DisconnectDevice);
	if (s_device_disconnection_func)
	{
		return s_device_disconnection_func(devId); 
	}
	else
	{
		XDEBUG_WARNING_0(0u,"s_device_disconnection_func is not initialized");
		return X_ERROR;
	}
}

void XtvfsDrivers_SetDeviceConnectionFunctions(DEVICE_CONNECTION_FUNC connection_function, DEVICE_DISCONNECTION_FUNC disconnection_function )
{
	s_device_connection_func = connection_function ; 
	s_device_disconnection_func = disconnection_function ; 
}



