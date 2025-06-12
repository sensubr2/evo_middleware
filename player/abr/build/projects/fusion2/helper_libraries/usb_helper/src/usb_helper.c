/**
* @file usb_helper.c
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
*/

/**
* @mainpage USB Helper API Reference
*
* @section intro Introduction
* USB Helper library is part of FUSIONOS interface which provides api's for the client
* in an Operating System independent manner.
*
* The USB Management API library uses calls to the underlying native operating system
* to provide the required functionality.
*
* @section features Library Features
* The functionality offered by the API library is:
*  - USB Device Discovery
*  - USB Device Management.
*
* @section Implementation
*
* @section Thread Safety.
* All functions provided in the API library shall be serialised, unless explicitly stated
* in the description section for a specific group of functions.
*
* The functionality of this API library shall be provided in the form of a library,
* bound to a single Fusion-OS Client process. Any other client process requiring this functionality
* shall access it through this Client process using an inter process communication mechanism.
*
* @section transactionModel Transaction Model
* All the functions of this API library shall be transactional. They shall complete successfully or fail
* gracefully, maintaining the pre-call state.
*
* @section memoryModel Memory Model
* The client shall be responsible for allocating and freeing any arrays or memory buffers supplied
* to the API library.
* The API library shall never pass a pointer to memory that it has allocated back to the client.
* The API library shall never modify the client supplied memory pointer.
*
* @section errorhandling Error Handling
* Parameter checking is not required to be done by any function in this library except where
* explicitly mentioned. The clients of this API library can be trusted. If a client passes an invalid
* parameters to the function, the behavior is undefined.
*
* @section msglog Debug Message Logging
* USB Helper library shall output the debug messages on the console. It uses the standard printf calls
* to dump the debug messages.
*
* @section limitations Limitations
* The USB Management API's :
*   - Shall not provide enumeration of USB interface descriptors.
*   - Shall only support devices which have a single device configuration.
*   - Shall not provide support to manage alternate settings.
*   - Shall report the class, subclass and protocol found in the USB Device descriptor.
*      However if the class reported in the device descriptor is 0 (meaning that the class
*      information is determined by the interface descriptor) than the API shall instead report
*      the class, subclass and protocol found in the first interface descriptor. Any further interface
*      descriptors provided by the device shall be ignored.
*/

/**
* Include Files
*/
#include "nds/xusb.h"


#ifdef FUSION_HOTPLUG_SUPPORTED
#include "libusb/libusb.h"
#include "libusb/libusbi.h"
#include "usb_helper_ex.h"
#endif

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>


#ifdef __cplusplus
extern "C"
{
#endif

	/**
* @brief USB Helper baseline Version
*/
#define USB_HELPER_VERSION_STRING   "26.2.16"

#define DATE_OF_RELEASE "27/Sep/2011" 

#ifndef FUSION_HOTPLUG_SUPPORTED
	#define USBH_STUB_INFO(fmt) \
		do { \
			printf("FUSION_HOTPLUG_SUPPORTED macro not defined : function stubbed \n"); \
		}while(0)
	
	/* empty implementation for all the usb helper API functions */
	int32_t xusb_initialise(const int priority) { return -1; }
	void xusb_terminate(void) { return; }
	int32_t xusb_get_num_devices(uint32_t * const numDevices) { USBH_STUB_INFO(); return -1; }
	int32_t xusb_device_info_by_num(const uint32_t index, XUSBDeviceInfo * const usbDeviceInfo)  {USBH_STUB_INFO(); return -1; }
	int32_t xusb_device_info_by_name(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo)  { USBH_STUB_INFO(); return -1; }
	int32_t xusb_bind_driver(const DeviceName * const device)  { USBH_STUB_INFO(); return -1; }
	int32_t xusb_unbind_driver(const DeviceName * const device)  { USBH_STUB_INFO(); return -1; }
	int32_t xusb_query_device(const DeviceName * const storageDevice, XUSBDeviceInfo * const usbDeviceInfo ) { USBH_STUB_INFO(); return -1; }
	int32_t xusb_extra_device_info_by_num(const uint32_t index,const uint16_t languageID,
											XUSBExtraDeviceInfo * const extraUSBDeviceInfo) { USBH_STUB_INFO(); return -1;}
	int32_t xusb_extra_device_info_by_name(const DeviceName * const device,const uint16_t languageID,
											XUSBExtraDeviceInfo * const extraUSBDeviceInfo){USBH_STUB_INFO();  return -1;}
	int32_t xusb_get_device_language_ids(const DeviceName *const device,uint16_t * const languageIDs, uint8_t  numlanguageIDs,          
										uint8_t * const numLanguageIDsAvailable){USBH_STUB_INFO();  return -1; }
#else

/**
* @brief This macro returns the usb device name which is a combination of bus_number and device_address
*/
#define sysfs_get_device_dir_name(dev, filename, size)\
		snprintf(filename, size, "%03d/%03d", dev->bus_number, dev->device_address);

/**
* @brief max length of the device serial number string
*/
#define USB_MAX_SERIAL_NUM_LEN (256)

/**
* @brief The USB Device folder under sysfs
*/
#define SYSFS_DEVICE_PATH "/sys/bus/usb/devices"

/**
* @brief Default context for libusb usage
*/
#define USB_HELPER_LIBUSB_DEFAULT_CONTEXT (NULL)

/**
* @brief Customised macro to copy n number of bytes from src to dest buffer
*/
#define usbhelperstrcpymax(to, from, max) \
		do { \
			to[max-1] = '\0'; \
			strncpy(to, from, max-1); \
		} while (0)

/**
* @brief Customised macro to concatenate two strings
*/
#define usbhelperstrcatmax(to, from, max) \
		do { \
			to[max-1] = '\0'; \
			strncat(to, from, max - strlen(to)-1); \
		} while (0)

	/**
* @brief Max size of the USB device path.
*/
#define USBHELPER_MAX_PATH_SIZE 255






/*****************************************************************************
*  Variables
*****************************************************************************/
USB_DEVICE_INFO_INT *s_deviceInfoInt = NULL;

/**
* @brief brief Internal variable used by USB_Helper which holds the number of discovered usb devices
*/
static unsigned int s_numOfDevices = 0;

/**
* @brief brief Boolean flag to check if the USB_Helper initialization is properly done or not.
*/
static bool s_isUsbHelperInitialised = false;

/*****************************************************************************
*  Private (static) Functions Definitions
*****************************************************************************/
static int usbHelper_AutoUnBindMSD(void);
static int usbhelper_fillIntDeviceInfoArrayFromLibusbDevList(
USB_DEVICE_INFO_INT *devInfoInt, libusb_device **libusbDevList, unsigned int size);
static int usbhelper_fillDeviceInfoFromLibusbDev(XUSBDeviceInfo *devInfo, libusb_device *libusbDev);
static void usbhelper_freeIntDeviceInfoArray(void);
static int usbhelper_get_absolute_link_path (const char *softLink, char *realPath);
static int usbhelper_get_name_from_path(const char *path, char *name, size_t len);
static int usbhelper_getDeviceInfo(const DeviceName * const storageDevice, char  *buf,int bufSize, uint8_t bSerialNo );
static int usbhelper_getDeviceProductInfo(char *path,char *buf,int buf_size);
static int usbhelper_getDeviceIndexBySerialNumber(char *buf);
static int usbhelper_getDeviceIndexByProductInfo(int idProduct,int idVendor);
int sysfs_get_device_speed(char *deviceName,uint8_t *speed);
static int hexstring_to_int(char *buf);
static int powi(int number, int exponent);
#ifdef USB_HELPER_DEBUG
static void usbhelper_debugDisplay(void);
#endif

/*****************************************************************************
* API Functions Implementations
*****************************************************************************/
#ifdef AUTO_UNBIND_SUPPORT

/**
**********************************************************************************************************************
* @brief brief API which un-binds the Mass Storage Devices.
* This API would be called during the initilization phase (xusb_initialise) and is
* required to auto-unbind the cold-plugged devices.
* We are doing this because kernel auto-binds a device to the driver if a suitable driver
* is already present. But as per the middleware requirements until middleware is interested
* in the device, a driver should not be binded to the device.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbHelper_AutoUnBindMSD(void)
{
	int loop = 0;
	uint32_t num_devices = 0;
	XUSBDeviceInfo dev_info;
	char dev_name[64];

	if(xusb_get_num_devices(&num_devices) != 0){
		return -1;
	}
	dev_info.device.name = dev_name;
	while(loop < num_devices){
		if(xusb_device_info_by_num(loop, &dev_info) == 0)
		{	
			/* unbind the driver for all the devices except the USB Hub */
			if(dev_info.class != 9)
			{
				xusb_unbind_driver(&dev_info.device);
			}
		}
		loop++;
	}
	return 0;
}
#endif

/**
**********************************************************************************************************************
* @brief brief Initialises the USB API Library.
* This API would initialise the API library and if required to create threads, it will create them
* at the priority passed. Currently we are not creating any threads in usb helper hence not using the
* priority field.
* @param [in] priority - currently not used.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_initialise(const int priority){

	USBH_ENTER();
	USBH_INFO(("Initializing usb helper"));
	USBH_INFO(("Baseline: %s, Date: %s",USB_HELPER_VERSION_STRING, DATE_OF_RELEASE));    
    USBH_INFO(("priority: %d",priority));

	E_CND(s_isUsbHelperInitialised == true);

	E_CND(libusb_init(NULL) != 0);

#ifdef USB_HELPER_DEBUG
	libusb_set_debug(USB_HELPER_LIBUSB_DEFAULT_CONTEXT, 3);
#endif

	s_deviceInfoInt = NULL;
	s_numOfDevices = 0;

	s_isUsbHelperInitialised = true;

#ifdef AUTO_UNBIND_SUPPORT
	usbHelper_AutoUnBindMSD();
#endif

	USBH_INFO(("Initialization completed successfully"));
	USBH_EXIT(0);
	return 0;

	E_EXIT:
	errno = ENOMEM;
	USBH_EXIT(-1);
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Terminate the USB API Library.
* This API would terminate the API library.
* @return void
**********************************************************************************************************************
*/
void xusb_terminate(void)
{
	USBH_ENTER();
	USBH_INFO(("Terminating USB helper..."));

	E_CND(s_isUsbHelperInitialised == false);
	usbhelper_freeIntDeviceInfoArray();
	libusb_exit(USB_HELPER_LIBUSB_DEFAULT_CONTEXT);

	s_deviceInfoInt = NULL;
	s_numOfDevices = 0;

	s_isUsbHelperInitialised = false;

	USBH_INFO(("Termination completed successfully"));
	E_EXIT:
	USBH_EXIT(0);
	return;
}

/**
**********************************************************************************************************************
* @brief brief Returns the number of connected USB Devices.
* This API should be called after the API library is initialised. This function initiates a device discovery
* operation. It may re-index the currently attached devices and may change the device numbers.
* @param [out] numDevices - The number of USB Devices currently attached.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_get_num_devices(uint32_t * const numDevices){
	libusb_device **newDevList = NULL;
	USB_DEVICE_INFO_INT *newDeviceInfoInt = NULL;
	ssize_t cnt = 0;
	int ret = 0;

	USBH_ENTER();
	
#ifdef USB_HELPER_DEBUG
	/* check in params */
	E_CND(numDevices==NULL || !s_isUsbHelperInitialised);
#endif

	cnt = libusb_get_device_list(USB_HELPER_LIBUSB_DEFAULT_CONTEXT, &newDevList);
	USBH_INFO(("libusb_get_device_list returned %d", cnt));
	E_SET(cnt == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
	E_SET(cnt<0, errno, ENODEV);

	if (cnt > 0){
		newDeviceInfoInt = (USB_DEVICE_INFO_INT*) malloc(sizeof(USB_DEVICE_INFO_INT) * cnt);
		E_SET(newDeviceInfoInt==NULL, errno, ENOMEM);

		ret = usbhelper_fillIntDeviceInfoArrayFromLibusbDevList(newDeviceInfoInt, newDevList, cnt);
		E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
		E_SET(ret != 0, errno, ENODEV);
	}
	libusb_free_device_list(newDevList, 0 /* dont unref devices */);
	newDevList = NULL;
	usbhelper_freeIntDeviceInfoArray(); /* free the old array */
	s_deviceInfoInt = newDeviceInfoInt;
	*numDevices = s_numOfDevices = cnt;


	/* extract the device topology information*/
	usb_extract_device_topology();
	
	USBH_INFO(("Finished successfully, found [%d] devices:", s_numOfDevices));

#ifdef USB_HELPER_DEBUG
	usbhelper_debugDisplay();
#endif

	USBH_EXIT(0);
	return 0;

	E_EXIT:
	/* release resorces */
	if (newDeviceInfoInt != NULL){
		free(newDeviceInfoInt);
	}
	if (newDevList != NULL){
		libusb_free_device_list(newDevList, 1 /* unref devices */);
	}

	/* reset out params */
	if (numDevices!=NULL){
		*numDevices = 0;
	}
	USBH_EXIT(-1);
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Returns the USB Device information.
* This function returns the device details for a particular attached USB Device, specified by the device
* index number. The devices are number from 0 to (N-1) where n is the number returned by the last call
* to xusb_get_num_devices.
* @sa xusb_get_num_devices
* @param [in] devIndex - The index number of USB Device whose details are to be returned.
* @param [out] usbDeviceInfo - The usb device information.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_device_info_by_num(const uint32_t devIndex, XUSBDeviceInfo * const usbDeviceInfo){
	int ret;
	libusb_device_handle *devHandle = NULL;

	USBH_ENTER();
	USBH_INFO(("devIndex[%d]", devIndex));
#ifdef USB_HELPER_DEBUG
	/* check in params */
	E_CND(devIndex >= s_numOfDevices || usbDeviceInfo == NULL || !s_isUsbHelperInitialised);
	usbhelper_debugDisplay();
#endif

	
	if(s_deviceInfoInt[devIndex].libUsbDev != NULL)
	{
		USBH_INFO(("opening the device : index = %d",devIndex));
		ret = libusb_open(s_deviceInfoInt[devIndex].libUsbDev, &devHandle);
		if( ret == 0)
		{
			if (devHandle != NULL)
			{
				libusb_close(devHandle);
			}

			USBH_INFO(("Copying the device information"));
			usbDeviceInfo->vendorId = 2;

			USBH_INFO(("Copying the device information from device list"));
			usbDeviceInfo->vendorId = s_deviceInfoInt[devIndex].devInfo.vendorId;
			usbDeviceInfo->productId = s_deviceInfoInt[devIndex].devInfo.productId;
			usbDeviceInfo->class = s_deviceInfoInt[devIndex].devInfo.class;
			usbDeviceInfo->subClass = s_deviceInfoInt[devIndex].devInfo.subClass;
			usbDeviceInfo->protocol = s_deviceInfoInt[devIndex].devInfo.protocol;
			strcpy(usbDeviceInfo->serialNumber, s_deviceInfoInt[devIndex].devInfo.serialNumber);
			strncpy(usbDeviceInfo->device.name,s_deviceInfoInt[devIndex].devInfo.device.name,NDS_MAX_DEV_LENGTH);
			usbDeviceInfo->device.length = s_deviceInfoInt[devIndex].devInfo.device.length;
			usbDeviceInfo->flags = s_deviceInfoInt[devIndex].devInfo.flags;
			usbDeviceInfo->features = s_deviceInfoInt[devIndex].devInfo.features;
			usbDeviceInfo->busSpeed = s_deviceInfoInt[devIndex].devInfo.busSpeed;

			USBH_EXIT(0);
			return 0;
		}
		else
		{
			USBH_INFO(("opening the device with index [%d] failed",devIndex));
			if (devHandle != NULL)
			{
				libusb_close(devHandle);
			}
			USBH_INFO(("INFO: Device with num = %d does not exist. \n",devIndex));
			goto E_EXIT;
		}
	}
	else
	{
		USBH_INFO(("ERROR: s_deviceInfoInt[i].libUsbDev is NULL \n"));
		goto E_EXIT;
	}

	E_EXIT:
	errno = ENODEV;
	USBH_EXIT(-1);
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Returns the USB Device information.
* This function returns the device details for a particular attached USB Device, specified by the device
* name.
* @sa xusb_get_num_devices
* @param [in] device - The name of USB Device whose details are to be returned.
* @param [out] usbDeviceInfo - USB Device information.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_device_info_by_name(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo){

	int i = 0;
	int32_t ret = 0;

	USBH_ENTER();
	USBH_INFO(("device.name[%s]", device->name));

#ifdef USB_HELPER_DEBUG
	/* check in params */
	E_CND(device == NULL || usbDeviceInfo == NULL || !s_isUsbHelperInitialised);
	usbhelper_debugDisplay();
#endif

	i = usbhelper_getDeviceIndexByDeviceName(device);
	E_CND(i<0);
	ret = xusb_device_info_by_num(i, usbDeviceInfo);
	USBH_EXIT(ret);
	return ret;

	E_EXIT:
	errno = ENODEV;
	USBH_EXIT(-1);
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Returns the USB device information from the storage device name.
* This function will take storage device name as an argument and returns the USB device information
* if it is a USB Device, else it returns failure. This is one way of checking if the storage device is a USB Storage Device
* or an SATA/eSATA device.
* @param [in] storageDevice - Pointer to the name of the USB device whose details are to be returned.
* @param [out] usbDeviceInfo - Pointer to a structure containing the information about the specified USB device.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
int32_t xusb_query_device(const DeviceName * const storageDevice, XUSBDeviceInfo * const usbDeviceInfo )
{
	char  cDeviceInfo[USBHELPER_MAX_PATH_SIZE];
	int ret,i;
	int idProduct;
	int idVendor;
	
	memset(cDeviceInfo,0,USBHELPER_MAX_PATH_SIZE);

#ifdef USB_HELPER_DEBUG
	/* check in params */
	E_CND(storageDevice == NULL ||  usbDeviceInfo == NULL || !s_isUsbHelperInitialised);
#endif

	if( storageDevice->name == NULL )
	{
		USBH_INFO(("storageDevice->name is NULL. Returning error.\n"));
		return -1;
	}

	USBH_INFO(("storageDevice.name = [%s] storageDevice->length = %d\n", storageDevice->name,storageDevice->length));

#ifdef USB_HELPER_DEBUG
	if(s_numOfDevices == 0)
	{
		USBH_INFO(("s_numOfDevices is zero. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
		goto E_EXIT;
	}
	if(s_deviceInfoInt == NULL)
	{
		USBH_INFO(("s_deviceInfoInt is NULL. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
		goto E_EXIT;
	}

	usbhelper_debugDisplay();
#endif

	idProduct = idVendor = 0;
	i = -1;

	/* first try to get the serial number of the storage device */
	ret = usbhelper_getDeviceInfo(storageDevice,cDeviceInfo,USBHELPER_MAX_PATH_SIZE,1);

	if(ret == -1)
	{
		/* No serial information present, try to get the vendor id and product id */
		ret = usbhelper_getDeviceInfo(storageDevice,cDeviceInfo,USBHELPER_MAX_PATH_SIZE,0);

		if(ret != -1)
		{
			char *ptr;
			ptr = strstr(cDeviceInfo,"|");

			if(ptr)
			{
				*ptr = 0;
				ptr++;
				idVendor = atoi(cDeviceInfo);
				idProduct = atoi(ptr);

				USBH_INFO(("idVendor = 0x%x : idProduct = 0x%x",idVendor,idProduct));
				i = usbhelper_getDeviceIndexByProductInfo(idProduct,idVendor);
			}
		}
	}
	else
	{	
		i = usbhelper_getDeviceIndexBySerialNumber(cDeviceInfo); 
	}
	
	E_CND(i<0);
	ret = xusb_device_info_by_num(i, usbDeviceInfo);
	USBH_EXIT(ret);
	return ret;

E_EXIT:
	errno = ENODEV;
	USBH_EXIT(-1);
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Bind the appropriate usb driver..
* This function will bind the appropriate USB Device driver to the specified USB Device.
* We will always bind the driver to the first interface (=0) of the first configuration (=1)
* @sa xusb_get_num_devices
* @param [in] device - The USB Device for which the driver has to be binded.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_bind_driver(const DeviceName * const device){
	int i = 0;
	int ret = 0;
	libusb_device_handle *devHandle = NULL;

	i = usbhelper_getDeviceIndexByDeviceName(device);
	E_SET(i<0, errno, ENODEV);
	E_SET(!(s_deviceInfoInt[i].devInfo.flags & XUSB_DEVICE_FLAG_DRIVER_AVAILABLE), errno, ENOSYS);

	ret = libusb_open(s_deviceInfoInt[i].libUsbDev, &devHandle);
	E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
	E_SET(ret == LIBUSB_ERROR_NO_DEVICE, errno, ENODEV);
	E_SET(ret != 0, errno, ENODEV);

	/* Do we need to call libusb_set_configuration(dev, 1); to make sure configuration 1 is active before? */
	ret = libusb_attach_kernel_driver(devHandle, 0);
	USBH_INFO(("libusb_attach_kernel_driver returned:%d", ret));

	/* Do we need to check that configuration 1 and interface 0 exists at all? */
	E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
	E_SET(ret == LIBUSB_ERROR_NO_DEVICE, errno, ENODEV);

	/* Somehow libusb on success is returning LIBUSB_ERROR_NOT_FOUND and not 0. Hence this change */
	E_SET(((ret != LIBUSB_ERROR_NOT_FOUND) && (ret!= 0)), errno, ENODEV);

	libusb_close(devHandle);
	return 0;

	E_EXIT:
	if (devHandle != NULL){
		libusb_close(devHandle);
	}
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Un-bind the usb driver..
* This function will un-bind the usb driver from the device.
* @sa xusb_get_num_devices
* @param [in] device - The USB Device for which the driver has to be un-binded.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
int32_t xusb_unbind_driver(const DeviceName * const device)
{
	int i = 0;
	int ret = 0;
	libusb_device_handle *devHandle = NULL;

	i = usbhelper_getDeviceIndexByDeviceName(device);
	E_CND(i<0);
	E_CND(!(s_deviceInfoInt[i].devInfo.flags & XUSB_DEVICE_FLAG_DRIVER_AVAILABLE));

	ret = libusb_open(s_deviceInfoInt[i].libUsbDev, &devHandle);

	/* It is noticed that after usb device removal if xusb_unbind_driver is called, libusb_open is returning LIBUSB_ERROR_NO_DEVICE. Revisit */
	if (ret == LIBUSB_ERROR_NO_DEVICE)
	{
		if (devHandle != NULL){
			libusb_close(devHandle);
		}
		return 0;
	}

	E_CND(ret !=0);

	/* Do we need to call libusb_set_configuration(dev, 1); to make sure configuration 1 is active before? */
	ret = libusb_detach_kernel_driver(devHandle, 0);
	USBH_INFO(("libusb_detach_kernel_driver returned:%d", ret));

	E_CND(ret != 0);

	libusb_close(devHandle);
	return 0;

	E_EXIT:
	if (devHandle != NULL){
		libusb_close(devHandle);
	}
	errno = EAGAIN;
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Returns the absolute link path.
* This function will return the abosolute link path pointed to by the soft link.
*     Example: if softLink = /sys/block/sda/device
*                    then it will return /sys/devices/pci0000:00/0000:00:1f.2/host0/target0:0:0/0:0:0:0
* @param [in] softLink - Soft link.
* @param [out] realPath - Actual link of the device.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_get_absolute_link_path (const char *softLink, char *realPath)
{

	char value[USBHELPER_MAX_PATH_SIZE] = {0 };
	char temp_path[USBHELPER_MAX_PATH_SIZE] = { 0};
	char *dot_slash= NULL, *endof_softlink = NULL, *remaining_readlink_path;
	int iteration=0,ret;


	USBH_INFO(("usbhelper_get_absolute_link_path\n"));


	if(softLink == NULL)
	{
		USBH_INFO(("ERROR: usbhelper_get_absolute_link_path: memory is not allocated for softlink"));
		USBH_EXIT(-1);
		return -1;
	}
	if(realPath == NULL)
	{
		USBH_INFO(("ERROR: usbhelper_get_absolute_link_path: memory is not allocated for realPath"));
		USBH_EXIT(-1);
		return -1;
	}

	while (iteration++ < 5)
	{
		/* Get the actual link pointed by the softlink. If the softLink(path) is not a softlink then readlink will return failure */
		ret = readlink(softLink, value, USBHELPER_MAX_PATH_SIZE);
		if (ret < 0)
		{
			USBH_INFO(("readlink failed.errno = %d. softLink = %s\n",errno,softLink));
			if ((errno == 2 )&& (iteration <5))
			{
				sleep(2);
				USBH_INFO(("Sysfs node is not yet created. Sleeping for 2 seconds. iteration = %d \r\n",iteration));
				continue;
			}
			else
			{
				USBH_EXIT(-1);
				return -1;
			}
		}
		else
		{
			break;
		}
	}

	dot_slash = value;      remaining_readlink_path = value;

	if( *dot_slash == '/')
	{
		usbhelperstrcpymax(realPath, value, USBHELPER_MAX_PATH_SIZE);
	}
	else
	{

		while(*remaining_readlink_path== '.' || *remaining_readlink_path == '/'  )
		{
			remaining_readlink_path ++;
		}

		usbhelperstrcpy(temp_path, softLink);
		endof_softlink = &temp_path[strlen(temp_path)-1];
		while(endof_softlink--)
		{
			if (*endof_softlink == '/')
			break;
		}

		dot_slash ++;

		if (*dot_slash == '.')
		{
			while (dot_slash++)
			{
				if(*dot_slash == '/')
				{
					while(endof_softlink--)
					{
						if (*endof_softlink == '/')
						break;
					}
				}

				if ((*dot_slash != '/') && (*dot_slash != '.') )
				break;
			}
		}

		if (endof_softlink != NULL)
		{
			*(endof_softlink+1) = '\0';
			usbhelperstrcat(temp_path, remaining_readlink_path);
		}
		else
		{
			usbhelperstrcpy(temp_path, remaining_readlink_path);
		}

		usbhelperstrcpymax(realPath,temp_path, USBHELPER_MAX_PATH_SIZE);
	}

	USBH_EXIT(0);
	return 0;
}

/**
**********************************************************************************************************************
* @brief brief Returns the device name from path.
* This function will return the actual device name from the complete path.
*     Example: If path = /dev/hda
*                    then it will return hda
* @param [in] path - The device path.
* @param [out] name - Null terminated actual device name.
* @param [in] len - length of the device path.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_get_name_from_path(const char *path, char *name, size_t len)
{
	char tmp[USBHELPER_MAX_PATH_SIZE];
	char *n = NULL;

	USBH_INFO(("usbhelper_get_name_from_path"));


	if (!path || !name || len == 0) {
		USBH_EXIT(-1);
		return -1;
	}
	memset(tmp, 0, USBHELPER_MAX_PATH_SIZE);
	usbhelperstrcpy(tmp, path);
	n = strrchr(tmp, '/');
	if (n == NULL) {
		USBH_EXIT(-1);
		return -1;

	}
	if (*(n+1) == '\0') {
		*n = '\0';
		n = strrchr(tmp, '/');
		if (n == NULL) {
			USBH_EXIT(-1);
			return -1;
		}
	}
	n++;
	usbhelperstrcpymax(name, n, len);
	USBH_EXIT(0);
	return 0;
}

/**
**********************************************************************************************************************
* @brief brief Returns the USB device information.
* This function will return the USB Device Serial number identified by the "storage" device name if the variable bSerialNo is 1,
* else it will return the vendor id and product id.
* @param [in] storageDevice - Storage Device name (/dev/sda, /dev/sdb etc).
* @param [out] buf -USB device serial number or vendor id and product id in the format <vendor id>|<product id>
* @param [in] bufSize - size of the buf
* @param [in] bSerialNo - if this variable is set to 1, serial number of the storage device is stored in the buf, else vendor id and product id is stored 
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_getDeviceInfo(const DeviceName * const storageDevice, char  *buf,int bufSize, uint8_t bSerialNo )
{
	char        *path = NULL;
	char        *pathname  = NULL;
	char        *temp_path = NULL;
	char        *realPath = NULL;
	char        *temp = NULL;
	char *s = NULL;
	int fd,ret;

	path = malloc(USBHELPER_MAX_PATH_SIZE);
	if(path == NULL)
	{
		USBH_INFO(("malloc for path for %d bytes failed.",USBHELPER_MAX_PATH_SIZE));
		goto E_EXIT;
	}
	pathname = malloc(USBHELPER_MAX_PATH_SIZE);
	if(pathname == NULL)
	{
		USBH_INFO(("malloc for pathname for %d bytes failed.",USBHELPER_MAX_PATH_SIZE));
		goto E_EXIT;
	}
	temp_path = malloc(USBHELPER_MAX_PATH_SIZE);
	if(temp_path == NULL)
	{
		USBH_INFO(("malloc for temp_path for %d bytes failed.",USBHELPER_MAX_PATH_SIZE));
		goto E_EXIT;
	}
	realPath = malloc(USBHELPER_MAX_PATH_SIZE);
	if(realPath == NULL)
	{
		USBH_INFO(("malloc for realPath for %d bytes failed.",USBHELPER_MAX_PATH_SIZE));
		goto E_EXIT;
	}
	temp = malloc(USBHELPER_MAX_PATH_SIZE);
	if(temp == NULL)
	{
		USBH_INFO(("malloc for temp for %d bytes failed.",USBHELPER_MAX_PATH_SIZE));
		goto E_EXIT;
	}

	memset(path, 0, USBHELPER_MAX_PATH_SIZE);
	memset(pathname, 0, USBHELPER_MAX_PATH_SIZE);
	memset(temp_path,0,USBHELPER_MAX_PATH_SIZE);
	memset(realPath,0,USBHELPER_MAX_PATH_SIZE);
	memset(temp,0,USBHELPER_MAX_PATH_SIZE);

	ret = usbhelper_get_name_from_path ( storageDevice->name, pathname, USBHELPER_MAX_PATH_SIZE);
	if(ret == -1)
	{
		USBH_INFO(("name = %s USBHELPER_MAX_PATH_SIZE = %d\n",storageDevice->name,USBHELPER_MAX_PATH_SIZE));
		USBH_INFO(("usbhelper_get_name_from_path failed. Invalid input to usbhelper_get_name_from_path."));
		goto E_EXIT;
	}
	usbhelperstrcpymax(path, "/sys/block/", USBHELPER_MAX_PATH_SIZE);

	USBH_INFO((" device name extracted from device pathname given by client. For Ex. It should be sda or sdb or sdc. device name = %s \n",pathname));
	usbhelperstrcatmax(path, pathname, USBHELPER_MAX_PATH_SIZE);

	usbhelperstrcatmax(path, "/device", USBHELPER_MAX_PATH_SIZE);

	USBH_INFO((" Path of the usb deivce. This is symlink. Ex. /sys/block/sda/device or /sys/block/sdb/device. path = %s \n",path));
	ret = usbhelper_get_absolute_link_path(path, realPath);
	if(ret == 0)
	{
		char * substring;
		USBH_INFO((" Actual Path of the usb device. realPath = %s\n",realPath));

		strcpy(temp,realPath);

		/* 
			MSCQ162782 : Fix for this CQ.
			Its better to search for "/usb" instead of "usb" since for Sky Mexico boxes, the absolute path
			of the device has usb string. Searching with "/usb" will go just after the hub path

		*/
		substring = strstr(temp, "/usb");
		if(substring != NULL)
		{
			substring++; /* MSCQ162782 : Fix for this CQ */
			s=strchr(substring,'/'); /*skip the first directory after 'usb' string. */
			if(s != NULL)
			{
				s++;

				while((s=strchr(s,'/')) != NULL)
				{
					*s = '\0';
					strcpy(temp_path,temp);

					ret = -1;
					if(bSerialNo)
					{
						/* get the serial number of the storage device */
						strcat(temp_path,"/serial");
						USBH_INFO(("Looking for file 'serail'.  Absolute Path =  %s\n",temp_path));
						fd = open(temp_path,O_RDONLY);
						if(fd != -1)
						{
							ret = read(fd,buf,USBHELPER_MAX_PATH_SIZE);
							if(ret == -1)
							{
								USBH_INFO(("ERROR: read failed. errno = %d\n",errno));
								close(fd);
								goto E_EXIT;
							}
							close(fd);
							USBH_INFO(("Serial number as read from ' %s ' is '( %s )' buf_len = %d \n",temp_path,buf,strlen(buf)));
							ret = 0;

						}
						else
						{
							USBH_INFO(("File 'serail'  does not exist at the Absolute path %s. errno =%d. Try searching in other folders. \n",temp_path,errno));
							*s = '/';
							s++;
						}
					}
					else
					{
						/* need to get the product id and vendor id */
						ret = usbhelper_getDeviceProductInfo(temp_path,buf,bufSize);						

						if(ret == -1)
						{
							*s = '/';
							s++;
						}
					}

					if(!ret)
					{
						free(path);
						free(pathname);
						free(temp_path);
						free(realPath);
						free(temp);
						USBH_EXIT(0);
						return 0;
					}

				}
				printf("file %s not found in any subdirectories of the path = %s \n",(bSerialNo) ? "serial" : "bDeviceClass", temp);
			}
			else
			{
				USBH_INFO(("ERROR: No '/' after substring 'usb'. \n"));
				goto E_EXIT;
			}
		}
		else
		{
			USBH_INFO((" substring 'usb' didn't find in the path. This is not usb device.\n"));
			goto E_EXIT;
		}
	}
	else
	{

		USBH_INFO(("ERROR: usbhelper_get_absolute_link_path failed\n"));
		goto E_EXIT;
	}

	E_EXIT:

	free(path);
	free(pathname);
	free(temp_path);
	free(realPath);
	free(temp);
	errno = ENODEV;
	USBH_EXIT(-1);
	return -1;
}

/**
*	@brief	This function returns the vendor id and product id. This function looks for the files idProduct and idVendor inside the path
*		specified in the path variable. If these files are not present, it returns -1. If these files are present, it opens these files 
*		and stores the vendor id and product id in the output param buf
*	@param [in] path - system path in which in which idVendor and idProduct files have to looked. 			
*	@param [out] buf - buffer in which the vendor id and product id are stored in the format <vendor id>|<product id>
*	@param [in] buf_size - size of the output buffer 
*	@return returns 0 on success, -1 on error
*/

static int usbhelper_getDeviceProductInfo(char *path,char *buf,int buf_size)
{
	char temp_path[USBHELPER_MAX_PATH_SIZE];
	int fd;
	int idVendor;
	int idProduct;
	int result = -1;
	int ret = -1;
	do
	{
		memset(temp_path,0,sizeof(temp_path));
		strcpy(temp_path,path);
		
		strcat(temp_path,"/bDeviceClass");
		USBH_INFO(("Looking for file 'bDeviceClass'.  Absolute Path =  %s\n",temp_path));
		fd = open(temp_path,O_RDONLY);
		if(fd == -1)
		{
			break;
		}

		memset(buf,0,buf_size);
		ret = read(fd,buf,buf_size);
		if(ret == -1)
		{
			USBH_INFO(("ERROR: read failed. errno = %d\n",errno));
			close(fd);
			break;
		}
		close(fd);
		USBH_INFO(("bDeviceClass as read from ' %s ' is '( %s )' buf_len = %d \n",temp_path,buf,strlen(buf)));

		if(atoi(buf) == 9)
		{
			break;						
		}

		memset(temp_path,0,sizeof(temp_path));
		strcpy(temp_path,path);
		strcat(temp_path,"/idProduct");

		fd = open(temp_path,O_RDONLY);
		if(fd == -1)
		{
			break;
		}

		memset(buf,0,buf_size);
		ret = read(fd,buf,buf_size);
		if(ret == -1)
		{
			USBH_INFO(("ERROR: read failed. errno = %d\n",errno));
			close(fd);
			break;
		}

		close(fd);

		idProduct = hexstring_to_int(buf);

		memset(temp_path,0,USBHELPER_MAX_PATH_SIZE);
		strcpy(temp_path,path);
		strcat(temp_path,"/idVendor");

		fd = open(temp_path,O_RDONLY);
		if(fd == -1)
		{
			break;
		}

		memset(buf,0,buf_size);
		ret = read(fd,buf,buf_size);
		if(ret == -1)
		{
			USBH_INFO(("ERROR: read failed. errno = %d\n",errno));
			close(fd);
			break;
		}

		close(fd);

		idVendor = hexstring_to_int(buf);

		
		USBH_INFO(("idVendor = 0x%x : idProduct = 0x%x",idVendor,idProduct));	

		memset(buf,0,buf_size);
		sprintf(buf,"%d|%d",idVendor,idProduct);
		result = 0;

	}while(0);

	USBH_EXIT(result);
	return result;
}

/**
**********************************************************************************************************************
* @brief Returns the device index from the usb serial number.
* This function will return the USB Device Index which matches the serial number.
* @param [in] buf - USB Serial Number.
* @return SerialNumber on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_getDeviceIndexBySerialNumber(char *buf)
{
	int i = 0;

	USBH_INFO(("looking for serial number [%s]", buf));
	for (i=0; i<s_numOfDevices; ++i)
	{
		USBH_INFO(("device name[%d]=[%s]", i, s_deviceInfoInt[i].devInfo.device.name));
		USBH_INFO(("file content = %s  len = %d\n",buf, strlen(buf)));
		USBH_INFO(("s_deviceInfoInt[ %d ].devInfo.serialNumber = %s  len = %d\n",i,s_deviceInfoInt[i].devInfo.serialNumber,strlen(s_deviceInfoInt[i].devInfo.serialNumber)));
		if (strncmp(buf, s_deviceInfoInt[i].devInfo.serialNumber,strlen(s_deviceInfoInt[i].devInfo.serialNumber)) == 0)
		{
			USBH_INFO(("serial number  found at [%d]", i));
			return i;
		}
	}
	USBH_INFO(("serial number not found"));
	return -1;
}

/**
*	@brief 	This function returns the device index from the product id and vendor id
*		 This function searches the usb device list for the matching product id and vendor id as recieved in the
*		input parameters. If found, returns the index of the device in the usb device list
*	@param [in] idProduct - product id of the usb device
*	@param [in] idVendor - vendor id of the usb device
*	@return returns the device indec on success, returns -1 on no match found.
*/
static int usbhelper_getDeviceIndexByProductInfo(int idProduct, int idVendor)
{
	int i = 0;

	USBH_INFO(("looking for Product Info [%x : %x]",idProduct,idVendor));
	for (i=0; i<s_numOfDevices; ++i)
	{
		USBH_INFO(("device name[%d]=[%s]", i, s_deviceInfoInt[i].devInfo.device.name));
		
		USBH_INFO(("s_deviceInfoInt[ %d ].devInfo.Product Info [%x : %x]\n",i,s_deviceInfoInt[i].devInfo.productId,s_deviceInfoInt[i].devInfo.vendorId));
		

		if(s_deviceInfoInt[i].devInfo.productId == idProduct && s_deviceInfoInt[i].devInfo.vendorId == idVendor)
		{
			USBH_INFO(("Product Info  found at [%d]", i));
			return i;
		}
	}
	USBH_INFO(("Product info not found"));
	return -1;
}


/**
**********************************************************************************************************************
* @brief brief Returns the USB Device Speed.
* This function returns the device speed of the attached usb device.
* @param [in] deviceName - USB device name
* @param [out] speed -USB device speed.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
int sysfs_get_device_speed(char *deviceName,uint8_t *speed)
{
	char buffer[100];
	int busNumber;
	FILE *fd;

	*speed=0;
	if (!deviceName)
	return -1;

	busNumber=atoi(deviceName);

	sprintf(buffer,"%s/usb%d/speed",SYSFS_DEVICE_PATH,busNumber);
	fd=fopen(buffer,"r");
	if (!fd)
	{
		USBH_INFO(("Failed to open the devicePath %s \r\n",buffer));
		return -1;
	}

	if (fgets(buffer,100,fd))
	{
		if (!strncmp(buffer,"1.5",strlen("1.5")))
		{
			*speed = XUSB_DEVICE_BUS_SPEED_LOW;
		}
		else if (!strncmp(buffer,"12",strlen("12")))
		{
			*speed = XUSB_DEVICE_BUS_SPEED_FULL;
		}
		else if (!strncmp(buffer,"480",strlen("480")))
		{
			*speed = XUSB_DEVICE_BUS_SPEED_HIGH;
		}
		else if(!strncmp(buffer,"5000",strlen("5000"))) /* TODO : Need to check the actual value*/
		{
			*speed = XUSB_DEVICE_BUS_SPEED_SUPER;
		}
		else
		{
			*speed = 0;
		}
	}
	else
	{
		USBH_INFO(("Could not read the information from the device. errno = %d \r\n",errno));
	}

	fclose(fd);
	return 0;
}

/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will return the device index associated to the device name.
* @param [in] device - USB device name
* @return Device Index on success and -1 on failure.
**********************************************************************************************************************
*/
int usbhelper_getDeviceIndexByDeviceName(const DeviceName * const device){
	int i = 0;

	if(!device->name){
		USBH_INFO(("device->name is NULL\n"));
		return -1;
	}
	USBH_INFO(("looking for device name[%s]", device->name));
	for (i=0; i<s_numOfDevices; ++i){
		USBH_INFO(("device name[%d]=[%s]", i, s_deviceInfoInt[i].devInfo.device.name));
		if (strncmp(device->name, s_deviceInfoInt[i].devInfo.device.name, NDS_MAX_DEV_LENGTH) == 0){
			USBH_INFO(("device found at[%d]", i));
			return i;
		}
	}
	USBH_INFO(("device not found"));
	return -1;
}

/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will copy the device list from libusb device list to internal device list.
* @param [out] devInfoInt - Internal device list
* @param [in] libusbDevList - libusb device list.
* @param [in] size - The number of discovered usb devices (present in the libusb device list).
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_fillIntDeviceInfoArrayFromLibusbDevList(USB_DEVICE_INFO_INT *devInfoInt,
libusb_device **libusbDevList, unsigned int size)
{
	unsigned int i = 0;
	int ret = 0;

	/* reset all the names to NULL */
	for (i=0; i<size; ++i){
		devInfoInt[i].devInfo.device.name = NULL;
	}

	for (i=0; i<size; ++i){
		ret = usbhelper_fillDeviceInfoFromLibusbDev(&(devInfoInt[i].devInfo), libusbDevList[i]);
		E_CND(ret != 0);
		devInfoInt[i].libUsbDev = libusbDevList[i];
		memset(&devInfoInt[i].extraDevInfo,0,sizeof(XUSBExtraDeviceInfo));
		devInfoInt[i].extraDevInfo.deviceStatus = XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED;
	}
	return 0;

	E_EXIT:
	/* release resources */
	for (i=0; i<size; ++i){
		devInfoInt[i].libUsbDev = NULL;
		if (devInfoInt[i].devInfo.device.name != NULL){
			free(devInfoInt[i].devInfo.device.name);
		}
	}

	return ret;
}

/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will copy the device list from libusb device list to internal device list.
* @param [out] devInfo - Internal device.
* @param [in] libusbDev - libusb device.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbhelper_fillDeviceInfoFromLibusbDev(XUSBDeviceInfo *devInfo, libusb_device *libusbDev)
{
	int ret = 0;
	char devNameStr[NDS_MAX_DEV_LENGTH];
	libusb_device_handle *handle = NULL;
	struct libusb_device_descriptor desc;
	struct libusb_config_descriptor *configDesc = NULL;

	devInfo->device.name = NULL;
	ret = libusb_open(libusbDev, &handle);
	E_SET(ret != 0, handle, NULL);

	ret = libusb_get_device_descriptor(libusbDev, &desc);
	E_CND(ret != 0);

#if 0
	ret = libusb_get_string_descriptor_ascii(
	handle, desc.iSerialNumber, (unsigned char*)(&(devInfo->serialNumber)), USB_MAX_SERIAL_NUM_LEN);
	if (ret != 0){
		devInfo->serialNumber[0] = '\0';
		ret = 0;
	}
#else
	memset(&(devInfo->serialNumber),'\0',sizeof(devInfo->serialNumber));
	libusb_get_string_descriptor_ascii(
	handle, desc.iSerialNumber, (unsigned char*)(&(devInfo->serialNumber)), USB_MAX_SERIAL_NUM_LEN);
#endif


	/* get the device name string (dev name format: root_hub-hub_port-hub_port...) */
	sysfs_get_device_dir_name(libusbDev, devNameStr, NDS_MAX_DEV_LENGTH);
	devNameStr[NDS_MAX_DEV_LENGTH-1] = '\0';
	devInfo->device.length = strlen(devNameStr)+1;
	devInfo->device.name = (char*) malloc(sizeof(char) * devInfo->device.length);
	E_SET(devInfo->device.name == NULL, ret, LIBUSB_ERROR_NO_MEM);
	strncpy(devInfo->device.name, devNameStr, devInfo->device.length);
	devInfo->device.name[devInfo->device.length-1] = '\0';

	/* set class, subclass, and protocol */
	if (desc.bDeviceClass != LIBUSB_CLASS_PER_INTERFACE){
		devInfo->class = desc.bDeviceClass;
		devInfo->subClass = desc.bDeviceSubClass;
		devInfo->protocol = desc.bDeviceProtocol;
	}
	else {
		/* get this data from the first interface of the first device configuration */
		ret = libusb_get_config_descriptor(libusbDev, (uint8_t)1, &configDesc);
		if (ret!=0){
			USBH_INFO(("cant get config 1 trying to get config 0"));
			/* fallback that will try to get config 0 if we cant get config 1 (the USB spec say that 0 is invalid but there are buggy devices ...) */
			ret = libusb_get_config_descriptor(libusbDev, (uint8_t)0, &configDesc);
		}
		E_SET(ret != 0, configDesc, NULL);
		E_SET(configDesc->bNumInterfaces <= 0, ret, LIBUSB_ERROR_NOT_FOUND);
		E_SET(configDesc->interface[0].num_altsetting <= 0, ret, LIBUSB_ERROR_NOT_FOUND);

		devInfo->class = configDesc->interface[0].altsetting[0].bInterfaceClass;
		devInfo->subClass = configDesc->interface[0].altsetting[0].bInterfaceSubClass;
		devInfo->protocol = configDesc->interface[0].altsetting[0].bInterfaceProtocol;
	}

	devInfo->vendorId = desc.idVendor;
	devInfo->productId = desc.idProduct;
	devInfo->features = (uint32_t)0;

	sysfs_get_device_speed(devInfo->device.name,&(devInfo->busSpeed));

	/* set the flags */
	devInfo->flags = (uint32_t)0;
	if ((devInfo->class == 0x8 || devInfo->class == 0x9) ||
			(devInfo->class == 0xff ) ||        /*network */
			((devInfo->class == 0x3 || devInfo->class == 0x1))){
		/* 0x8 is mass storage class 0x9 is hub class.
	For the EED project, the only devices that should be used are of class - mass storage/hubs.
	The only class kernel drivers that are availble in this projects kernel are mass storage class driver and hub class driver.
	In future projects we might need to enhance this for suporting also other classes/drivers */
		devInfo->flags |= XUSB_DEVICE_FLAG_DRIVER_AVAILABLE;
	}

	E_EXIT:
	/* cleanup resources */
	if (configDesc != NULL){
		libusb_free_config_descriptor(configDesc);
	}
	if (handle != NULL){
		libusb_close(handle);
	}
	if (ret != 0 && devInfo->device.name != NULL){
		free(devInfo->device.name);
		devInfo->device.name = NULL;
	}
	return ret;
}

/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will un-reference the usb device and free the associated memory.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static void usbhelper_freeIntDeviceInfoArray(void)
{
	unsigned int i = 0;

	if (s_deviceInfoInt == NULL)
	return;

	for (i=0; i<s_numOfDevices; ++i){
		/* free the device reference */
		if (s_deviceInfoInt[i].libUsbDev != NULL){
			libusb_unref_device(s_deviceInfoInt[i].libUsbDev);
		}

		/* free the device name */
		if (s_deviceInfoInt[i].devInfo.device.name != NULL){
			free(s_deviceInfoInt[i].devInfo.device.name);
		}
	}
	free(s_deviceInfoInt);

	s_deviceInfoInt = NULL;
	s_numOfDevices = 0;
}

#ifdef USB_HELPER_DEBUG
/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will print the debug messages on the console in a readable format.
* @return void
**********************************************************************************************************************
*/
static void usbhelper_debugDisplay(void){
	XUSBDeviceInfo* pDevInfo = NULL;
	char* classSrt = NULL;
	int cnt = 0;
	int i = 0;

	/* count the usb hubs that are present */
	for (cnt=0, i=0; i<s_numOfDevices; ++i){
		if (s_deviceInfoInt[i].devInfo.class != 0x9)
		++cnt;
	}
	USBH_INFO(("Total number of devices connected not including hubs:%d (+%d hubs)", cnt, s_numOfDevices - cnt));

	for (i=0; i<s_numOfDevices; ++i){
		pDevInfo = &(s_deviceInfoInt[i].devInfo);
		switch (pDevInfo->class){
		case 0x1: classSrt = "Audio"; break;
		case 0x2: classSrt = "Communications and CDC Control"; break;
		case 0x3: classSrt = "Human Interface Device"; break;
		case 0x5: classSrt = "Physical"; break;
		case 0x6: classSrt = "Image"; break;
		case 0x7: classSrt = "Printer"; break;
		case 0x8: classSrt = "Mass Storage"; break;
		case 0x9: classSrt = "Hub"; break;
		case 0xA: classSrt = "CDC-Data"; break;
		case 0xB: classSrt = "Smart Card"; break;
		case 0xD: classSrt = "Content Security"; break;
		case 0xE: classSrt = "Video"; break;
		case 0xF: classSrt = "Personal Healthcare"; break;
		case 0xDC: classSrt = "Diagnostic Device"; break;
		case 0xE0: classSrt = "Wireless Controller"; break;
		case 0xEF: classSrt = "Miscellaneous"; break;
		case 0xFE: classSrt = "Application Specific"; break;
		case 0xFF: classSrt = "Vendor Specific"; break;

		default: classSrt = "Unknown"; break;
		}
		USBH_INFO(("device[%d]%s: name[%s] class[0x%2x:%s] subClass[0x%2x] protocol[0x%2x] vendorId[0x%4x] productId[0x%4x]",
		i, (pDevInfo->class==0x9 ? "(Hub)" : ""), pDevInfo->device.name, pDevInfo->class, classSrt, pDevInfo->subClass, pDevInfo->protocol, pDevInfo->vendorId, pDevInfo->productId));
		USBH_INFO(("    flags[0x%8x] features[0x%8x] busSpeed[0x%2x] serialNumber[%s] device.length[%d]",
		pDevInfo->flags, pDevInfo->features, pDevInfo->busSpeed, pDevInfo->serialNumber, pDevInfo->device.length));
	}
}


/**
*	@brief checks if the device index is a valid device index or not
*/
int usb_validate_device_index(int devIndex)
{
	int res = -1;

	do
	{
		E_CND_BREAK((devIndex < 0 || devIndex >= s_numOfDevices || !s_isUsbHelperInitialised));
		usbhelper_debugDisplay();

		res = 0;
	}while(0);

	return res;
}

#endif

/**
*	@brief converts a string stored in hex to an integer
*	@param buf - string containing the hexadecimal number
*	@return returns the integer value of the hex string
*	
*	@example if buf contains "1024", then this function returns 4132
*/
static int hexstring_to_int(char *buf)
{
	int hexValue;
	int numValue;
	int i;
	int rem;
	double d;
	hexValue = atoi(buf);

	i = 0;
	numValue = 0;
	USBH_INFO(("buf = %s : hexValue = %d",buf,hexValue));
	while(hexValue)
	{
		rem = hexValue % 10;
		rem *= powi(16,i);
		i++;
		numValue += rem;
		hexValue = (hexValue / 10);
	}

	USBH_INFO(("numValue = %d",numValue));

	return numValue;
}


/**
*	@brief function to get the power of a number
*/
static int powi(int number, int exponent)
{
	int i, product = 1;
	for (i = 0; i < exponent; i++)
		product *= number;

	return product;
}

#endif /* FUSION_HOTPLUG_SUPPORTED */

#ifdef __cplusplus
};
#endif

