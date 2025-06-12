/**
 ******************************************************************
 *
 * @file xusb.h
 *
 * Copyright (c) NDS Limited 2009
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 *
 *
 */

#ifndef _XUSB_H_
#define _XUSB_H_

/*****************************************************************************\
  Include dependencies
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

/* CDI headers */
#include <common.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************\
  Definitions and types
\*****************************************************************************/
/* device flags definitions */
#define XUSB_DEVICE_FLAG_DRIVER_AVAILABLE (0x00000001)
/* This device has an alternate device mode (e.g. storage -> comms) */
#define XUSB_DEVICE_FLAG_SWITCHABLE       (0x00000002)

/* device bus speed definitions */
#define XUSB_DEVICE_BUS_SPEED_LOW	(0x01) /**< device operates at low speed data rate (1.5Mbit/s) */
#define XUSB_DEVICE_BUS_SPEED_FULL	(0x02) /**< device operates at full speed data rate (12Mbit/s) */
#define XUSB_DEVICE_BUS_SPEED_HIGH	(0x03) /**< device operates at high speed data rate (480Mbit/s) */
#define XUSB_DEVICE_BUS_SPEED_SUPER (0x04) /**< device operates at super speed data rate (5 gigabits/s)*/


/**
* The device is active (that is, powered, and not suspended 
*/
#define   XUSB_DEVICE_STATUS_ACTIVE  0x00000001

/**
* The device is a USB hub and no USB devices are connected to it.
*/
#define   XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED  0x00000002

/**
* 	The device is self powered. If this flag is not set, the device is bus powered.
*/
#define   XUSB_DEVICE_STATUS_SELF_POWERED 0x00000004

/**
* 	The overcurrent condition has been detected on the port (that is, the current drain
*	on the port exceeds the specified maximum 		
*/
#define   XUSB_DEVICE_STATUS_ERROR_PORT_OVERCURRENT  0x00000008


/**
*	@brief  Use the default langauge(that is, in the first language supported by the USB device)
*			for unicode string descriptors
*
*	@note 	The complete list of currently defined language ids are available on-line at http://www.usb.org/developers/docs/USB_LANGIDs.pdf	
*/
#define XUSB_DEFAULT_LANGUAGE    0x0000
	

typedef struct
{
	uint16_t	vendorId;  	/**< vendor id of the usb device */
	uint16_t	productId;	/**< product id of the usb device */
	uint8_t		class;		/**< class of the usb device */
	uint8_t		subClass;	/**< sub class of the device */
	uint8_t		protocol;	/**< protocol of the device */
	char		serialNumber[256];	/**< NULL terminated string representing the serial number of the device */
	DeviceName	device;		/**< name of the usb device */
	uint32_t	flags;		/**<  Zero or more of the XUSB_DEVICE_FLAG_* constants */
	uint32_t	features;	
	uint8_t		busSpeed; 	/**< one of the XUSB_DEVICE_BUS_SPEED_* constants */
} XUSBDeviceInfo;



/**
*	@brief represents a unicode string descriptor
*/
typedef struct
{
    uint8_t buf[256];      /**< 16 bit little-endian Unicode transformation format (Unicode UTF-16LE) encoded string descriptor. This is not NULL terminated */
    uint8_t bufStrLen;       /**< Length of the encoded string descriptor, in bytes */
}XUSBUnicodeString;



/**
*	@brief extra details of an attached USB device
*/
typedef struct
{  
    uint32_t                parentId;                              /**< Parent Index in the USB device list */
	uint8_t                 deviceLevel;                           /**< Level of the device in the USB device hierarchy. Device level 0 indicates that the device is a root hub */
    uint32_t                deviceStatus;                      /**< One or more of XUSB_DEVICE_STATUS_* flags */
    uint8_t                 portNumber;                       /**< Port number of the hub in which the device is connected */    
    uint16_t                languageID;                          /**< language id corresponding to the string descriptors. This value applies to all the string descriptors in the structure. If no languages are supported by this device, this value shall be 0 */
    XUSBUnicodeString  	uSerialNumber;     /**< Optional Unicode String descriptor containing the device serial number. If the device does not support this descriptor, uSerialNumber.bufStrLen shall be 0 */
    XUSBUnicodeString 	uManufacturer;     /**< Optional Unicode String descriptor containing the device manufactor. If the device does not support this descriptor, uSerialNumber.bufStrLen shall be 0 */
    XUSBUnicodeString  	uProduct;          /**< Optional Unicode String descriptor containing the device product. If the device does not support this descriptor, uSerialNumber.bufStrLen shall be 0 */
} XUSBExtraDeviceInfo;



/*****************************************************************************\
  Function declarations
\*****************************************************************************/
/* general functionality */
extern int32_t xusb_initialise(const int priority);
extern void xusb_terminate(void);

/* device discovery */
extern int32_t xusb_get_num_devices(uint32_t * const numDevices);
extern int32_t xusb_device_info_by_num(const uint32_t index, XUSBDeviceInfo * const usbDeviceInfo);
extern int32_t xusb_device_info_by_name(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo);
extern int32_t xusb_query_device(const DeviceName * const systemDevice, XUSBDeviceInfo * const usbDeviceInfo );
	
/* device management */
extern int32_t xusb_bind_driver(const DeviceName * const device);
extern int32_t xusb_unbind_driver(const DeviceName * const device);
/**
* Cause the USB device to change mode.
* @param [IN] device - Pointer to the name of the USB Device whose details have to be returned.
* Before calling this function, device has been recognised as a hot plugged device that is designed
* to support two modes. For example, a GSM dongle that identifies itself as Mass Storage on device
* insertion.
*/
extern int32_t xusb_switch_mode(const DeviceName * const device);

/**
* Get the additional information for an attached USB Device by index number.
* @param [IN] index - The index number of USB Device whose details have to be returned.
* @param [IN/OUT] extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
* 1. Before calling this api, Client has to set the usbDeviceInfo.languageID to either XUSB_DEFAULT_LANGUAGE
*      or one of the supported language ids retrieved using the API xusb_get_device_language_ids.
* 2. If client calls this api with languageID set to XUSB_DEFAULT_LANGUAGE, then while returning this API will set the
*      extraUSBDeviceInfo.languageID to the actual languageID in which the string descriptors were queried.
*/
extern int32_t xusb_extra_device_info_by_num(
                                      const uint32_t index,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo);

/**
* Get the additional information for an attached USB Device by device name
* @param [IN] device - Pointer to the name of the USB Device whose details have to be returned.
* @param [IN/OUT] - extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
* 1. Before calling this api, Client has to set the usbDeviceInfo.languageID to either XUSB_DEFAULT_LANGUAGE
*      or one of the supported language ids retrieved using the API xusb_get_device_language_ids.
* 2. If client calls this api with languageID set to XUSB_DEFAULT_LANGUAGE, then while returning this API will set the
*      extraUSBDeviceInfo.languageID to the actual languageID in which the string descriptors were queried.
*/
extern int32_t xusb_extra_device_info_by_name(
                                      const DeviceName * const device,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo);



/**
*	@brief Return the supported languages for a particular attached USB device, 
*	specified by a device name
*
*	@param [in] device - Pointer to the USB Device name whose list of supported language ids have to be returned
*	@param [out]languageIDs - Pointer to array of uint16_t language ids supported by the device
*	@param [in] numlanguageIDs - The number of uint16_t elements allocated in the languageIDs array
*	@param [out]numLanguageIDsAvailable - Pointer to the actual number of languages supported by the device.
*
*	This function returns the list of languageIDs and the total number of languages supported by the device.
*	String descriptors are optional according to USB2.0 spec. Devices that does not support any string descriptors, 
*	does not support any languages as well.
*	
*	The client may call xusb_get_device_language_ids with numlanguageIDs set to 1 to obtain the first 
*	supported language. 
*	
*	If the device does not support any languages, the function shall return 0 and set 
*	numLanguageIDsReturned to 0. This is also an indication that the device does not support any string descriptors.
*	
*	If the device supports only one language, the function will copy the language id to languageIDs array, 
*	set numLanguageIDsAvailable to 1 and return success.
*	If the value of numlanguageIDs passed is less than the total number of languages supported by the device, 
*	the function shall return -1 with errno set to EOVERFLOW. In this case the implementation shall copy 
*	numlanguageIDs elements into the languageIDs array and set numLanguageIDsReturned to the total number of 
*	supported languages. The client may then call this function again with a larger array to hold the entire list 
*	of languages.
*	
*	If the specified device has been disconnected before the call, or is disconnected during the call, 
*	the function shall return -1 with errno set to ENODEV.
*
*/
int32_t xusb_get_device_language_ids(const DeviceName *const device,
				                       uint16_t * const languageIDs,
                				       uint8_t  numlanguageIDs,          
				                       uint8_t * const numLanguageIDsAvailable);

#ifdef __cplusplus
};
#endif

#endif /* _XUSB_H_  */
