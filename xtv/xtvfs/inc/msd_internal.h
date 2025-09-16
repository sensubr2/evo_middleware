/*****************************************************************************\
Copyright (C) 2009  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/

#ifndef _MSD_INTERNAL_H_
#define _MSD_INTERNAL_H_

#include "multiple_storage_device.h"

/** @brief Callback types
*/
typedef enum MSD_CALLBACK_TYPE_INTERNAL_
{
	E_CALLBACK_TYPE_INTERNAL_UNDEF = 0,			/*!< @brief Undefined value */
	E_CALLBACK_TYPE_INTERNAL_GET_DEVICE_SIZE,	/*!< @brief Callback type #MSD_GetNumSectors */
	E_CALLBACK_TYPE_INTERNAL_WRITE,				/*!< @brief Callback type #MSD_Write */
	E_CALLBACK_TYPE_INTERNAL_READ,				/*!< @brief Callback type #MSD_Read */
	E_CALLBACK_TYPE_INTERNAL_FLUSH,				/*!< @brief Callback type #MSD_Flush */
	E_CALLBACK_TYPE_INTERNAL_OPEN,				/*!< @brief Callback type #MSD_Open */
	E_CALLBACK_TYPE_INTERNAL_GET_SERIAL_NUMBER, /*!< @brief Callback type #MSD_GetSerialNumber */
	E_CALLBACK_TYPE_INTERNAL_EXAC_ATA_CMD,		/*!< @brief Callback type #MSD_ExacATACommand */
	E_CALLBACK_TYPE_INTERNAL_LAST				/*!< @brief last value */

} MSD_CALLBACK_TYPE_INTERNAL;
/** @brief the size of a buffer for the internal device name
*/
#define MSD_INTERNAL_DEVICE_NAME_BUFFER 19 

/** @brief Perform a flush operation on a device.
@param [in] deviceId		the device on which to perform the operation.
*/
typedef XSTATUS (*MSD_Flush)(MSD_DEVICE_ID deviceId);

/** @brief See definition of #XHddLowOpen.
*/
typedef XSTATUS (*MSD_Open)(MSD_DEVICE_ID deviceId, XHddLow_DRIVE_INFO* pinfo); 

/** @brief See definition of #XHddLowGetSerialNumber.
*/
typedef XSTATUS (*MSD_GetSerialNumber)(MSD_DEVICE_ID deviceId, char *pSerialNumber); 

/** @brief See definition of #XHddLowExecATACommand.
*/
typedef XSTATUS (*MSD_ExacATACommand)(int driveno, XHDDLOW_ATA_CMD *  pATACmd, 
                char * pBuf, unsigned int BufSize, unsigned int * pResultSize, XHddLow_ATA_finished_cb_ptr pcb);

/** @brief Registers callbacks for the driver. 

@param [in] driverId As returned from MSD_RegisterDriver
@param [in] cbType Type of callback being registered
@param [in] cb	Callback being registered

@return  XSTATUS@n  See expected values in @ref suberr.

*/
XSTATUS MSD_SetCallbackInternal(DRIVER_ID driverId, MSD_CALLBACK_TYPE_INTERNAL cbType, void *cb);


/** @brief Allows driver to notify of the availability of a device, with a known device name.

@param [in]  driverId Driver that reports the availability of the device
@param [in]  deviceName  a string representation of the System Device Identifier
@param [out] pDeviceID System-level unique ID of the device, used later for accessing the device

@return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS MSD_DeviceConnectedByName(DRIVER_ID driverId, char * deviceName, MSD_DEVICE_ID *pDeviceID);


#endif
