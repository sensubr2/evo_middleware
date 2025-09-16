/*****************************************************************************\
Copyright (C) 2009  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/

#ifndef _XTVFS_DRIVER_H_
#define _XTVFS_DRIVER_H_

#include "xtvhd.h"
#include "multiple_storage_device.h"

typedef XSTATUS (*DEVICE_CONNECTION_FUNC)(char *deviceName); 
typedef XSTATUS (*DEVICE_DISCONNECTION_FUNC)(unsigned long devId); 

/** @brief this method notifies the primary driver that it is time to register 
	itself. As drivers can not be unregistered, it will only register itself once,
	and calling the function again will not perform registration.

	@return X_OK if and only if the operation succeeded. 
*/
XSTATUS XtvfsDrivers_RegisterPrimaryDriver(void);

/** @brief this method notifies the primary driver that it should trigger the connection
		of the device with the given name.

	@param [in] deviceName the system device identifier of the device to connect.

	@return X_OK if and only if the operation succeeded. 

*/
XSTATUS XtvfsDrivers_ConnectDevice(char * deviceName);

/** @brief this methods notifies the primary driver that it should trigger the 
			disconnection of the device with the given device Id. 

	@param [in] devId the device id of the device to disconnect. 

	@return X_OK if and only if the operation succeeded. 
	
*/
XSTATUS XtvfsDrivers_DisconnectDevice(MSD_DEVICE_ID devId); 

/** @brief returns the primary driver ID

	@return the primary driver id
*/
DRIVER_ID XtvfsDrivers_GetPrimaryDriverId(void);

/** @brief tells the driver to assign the given device name with the given device id.
			This API should generally be avoided, as the deviceId is the responsibility 
			of the driver.  


	@param [in] deviceName the name (system device identifier) of the device
	@param [in] deviceId the device id as the MSD_DEVICE_ID as returned by MSD_DeviceConnected

	@return XTVFS_SUCCEED if and only if it is possible to add a device 
*/
XSTATUS XtvfsDrivers_RegisterDevice(char *deviceName, MSD_DEVICE_ID deviceId); 

/** @brief sets the device connection and disconnection functions

	@param [in] connection_function the operation to perform upon a call to device connection
	@param [in] disconnection_function the operation to perform upon a call to device disconnection
*/
void XtvfsDrivers_SetDeviceConnectionFunctions(DEVICE_CONNECTION_FUNC connection_function, DEVICE_DISCONNECTION_FUNC disconnection_function ); 


/** the following functions are prototypes for the different possible device connection and 
	disconnection functions. 
*/

/**
	These functions are declared only if we are in kernel or if XTVFS does not implement
	the connection manager (MOR and NWNP)
*/
XSTATUS XtvfsDrivers_ConnectDeviceDefault(char *deviceName) ; 
XSTATUS XtvfsDrivers_DisconnectDeviceDefault(MSD_DEVICE_ID devId); 

/**
	these function are always defined
*/
XSTATUS XtvfsDrivers_ConnectDevice_legacy(char *deviceName) ;
XSTATUS XtvfsDrivers_DisconnectDevice_legacy(MSD_DEVICE_ID devId) ;



#endif



