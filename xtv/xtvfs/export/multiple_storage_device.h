/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  \*****************************************************************************/

#ifndef _MSD_H_
#define _MSD_H_

#include "xtvhd.h"
#include "xsector.h"

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup MULTIPLE_STORAGE_DEVICES Multiple Storage Devices

@section purpose Purpose of the Multiple Storage Devices API
  Originally, XTV assumed a single HDD driver and a single HDD in the PVR.
  The Multiple Storage Devices (MSD) module expands the ability of XTV to allow 
  multiple drivers to register. In addition, it allows each driver to register more 
  than one device at a time and unregister those devices.

@section definitions Definitions
The following definitions are required for understanding the Multiple Storage Devices API:

  - @b Storage @b device: A device used for storing data.
  In the context of this document, the device represents contiguous area of storage. This contiguous area 
  may be a partition on a disk, a portion of a flash device (external or on board), the entire disk, or 
  theoretically, even an abstaction over more than a single physical device. 
  A Storage Device may be an entire physical device. In this case, power management functionality 
  may be supported by the driver.

  - @b Driver: A software unit that provides access and other functionality to one or more storage devices.


@section extensible Extensible API

  The Multiple Storage Devices API is defined as an extensible API. The functions that a driver can register are defined 
  "on demand" and added through a mechanism of a single registration function accompanied by a
  set of function definitions and matching enumeration values to identify them.

  As more functions will be required, new function definitions and enumeration values will be added.

  The enumeration values will always be backward compatible, i.e., will be added to the end and not removed from the middle.
  If a value needs to be deprecated, its name may be changed to indicate it is deprecated, but it 
  will remain in the list to maintain the values of later enum definitions. 

@section old_xhddlow Compatibility with XHddLow API

  The Multiple Storage Devices API attempts to be compatible with the existing XHddLow functionality.
  This allows the drivers that existed under the original scheme of a single driver to register the 
  same set of functions.

  It will be configurable whether the drivers should actively perform registration of 
  the internal HDD drivers or not. The default is not, so the drivers may assume that 
  no change is required regarding the internal HDD and HDD drivers.

  A slight change that is "declarative," rather than effective is changing the name of the first parameter 
  in functions from 'driveno' to 'devno'. While a 'drive' is conceived to be a physical device, 
  a 'device' has a clear definition in this API and it is not necessarily a physical device.


 */




/*! @addtogroup MULTIPLE_STORAGE_DEVICES */
/* @{ */


typedef unsigned long DRIVER_ID; /*!< @brief Driver Identification Number. */
typedef unsigned long MSD_DEVICE_ID; /*!< @brief Device Identification Number. */

#define INVALID_DRIVER_ID	(0U)	/*!< @brief Invalid ID for driver */
#define DRIVER_NAME_SIZE	(20)	/*!< @brief Maximum size of driver name, INCLUDING null termination */

#define INVALID_DEVICE_ID	(0xFFFFFFFFU) /* @brief Invalid device ID.*/


/** @brief Retrieve Number of 512 bytes blocks on the volume.
    @param [in]		deviceId Device Identifier as returned from MSD_DeviceConnected
	@param [out]	numSectors	Size of volume in 512 bytes units
*/
typedef XSTATUS (*MSD_GetNumSectors)(MSD_DEVICE_ID deviceId, XSECTOR *numSectors);

/** @brief See definition of #XHddLowWrite.
*/
typedef XSTATUS (*MSD_Write)(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count);

/** @brief See definition of #XHddLowRead.
*/
typedef XSTATUS (*MSD_Read)(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count);


/** @brief Callback types
*/
typedef enum MSD_CALLBACK_TYPE_
{
	E_CALLBACK_TYPE_UNDEF = 0,			/*!< @brief Undefined value */
	E_CALLBACK_TYPE_GET_DEVICE_SIZE,	/*!< @brief Callback type #MSD_GetNumSectors */
	E_CALLBACK_TYPE_WRITE,				/*!< @brief Callback type #MSD_Write */
	E_CALLBACK_TYPE_READ,				/*!< @brief Callback type #MSD_Read */
	E_CALLBACK_TYPE_LAST				/*!< @brief last value */

} MSD_CALLBACK_TYPE;


/** @brief Registers a driver with MSD

     @param [in] driverName For debug purposes only.
	
     @return Driver identifier, if successful
	 @return INVALID_DRIVER_ID if too many drivers are already registered

*/
DRIVER_ID MSD_RegisterDriver(char *driverName);

/** @brief Registers callbacks for the driver. 

     @param [in] driverId As returned from MSD_RegisterDriver
	 @param [in] cbType Type of callback being registered
	 @param [in] cb	Callback being registered
	
	@return  XSTATUS@n  See expected values in @ref suberr.

*/
XSTATUS MSD_SetCallback(DRIVER_ID driverId, MSD_CALLBACK_TYPE cbType, void *cb);


/** @brief Finalizes the registration of the drivers after all driver settings have been made 
(e.g., registering callbacks).

     @param [in] driverId Driver for which the registration is finalized
	
	@return  XSTATUS@n  See expected values in @ref suberr.

	@post Driver can notify of the existence of devices. 

*/
XSTATUS MSD_FinalizeRegistration(DRIVER_ID driverId);


/** @brief Allows driver to notify of the availability of a device.

    @param [in]  driverId Driver that reports the availability of the device
	@param [out] pDeviceID System-level unique ID of the device, used later for accessing the device
	
	@return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS MSD_DeviceConnected(DRIVER_ID driverId, MSD_DEVICE_ID *pDeviceID);

/** @brief Allows driver to notify that a device has become unavailable.

	@param [in] deviceId System-level unique ID of the device that has become unavailable
	
	@return  XSTATUS@n  See expected values in @ref suberr.

	@post once this function has RETURNED to the driver, the driver can be confident
	that no call shall be made to it with this device.

	The function shall be delayed while there is still an operation done on the device. 
	The driver should make sure to handle that last operation either by gracefully 
	failing it, or in case where the operation is still possible - complete it.
	Once the driver completed that last operation and the call returned to the MSD, the
	disconnection shall be completed. 

*/
XSTATUS MSD_DeviceDisconnected(MSD_DEVICE_ID deviceId);

/* @} */
/* end of MULTIPLE_STORAGE_DEVICES group */

#endif /* _MSD_H_ */
