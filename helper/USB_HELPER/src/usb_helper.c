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


#ifdef USB_SUPPORTED
#include "usb_helper_ex.h"
#include "hotplug_usb_priv.h"
#include "usb_config.h"
#endif

#include <errno.h>
#include <stdio.h>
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
#define USB_HELPER_VERSION_STRING   "F79.0.REL"

#define DATE_OF_RELEASE "14/Jun/2016" 

#ifndef USB_SUPPORTED
    #define USBH_STUB_INFO(fmt) \
        do { \
            printf("USB_SUPPORTED macro not defined : function stubbed \n"); \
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
	int32_t xusb_switch_mode(const DeviceName *const device){USBH_STUB_INFO();  return -1; }
	int32_t xusb_bind_driver_setleds(const uint32_t red_led, const uint32_t green_led ) { USBH_STUB_INFO();  return -1; }	
#else

/**
* @brief This macro returns the usb device name which is a combination of bus_number and device_address
*/
#define sysfs_get_device_dir_name(dev, filename, size)\
        snprintf((filename), (size), "%03d/%03d", ((dev)->bus_number), ((dev)->device_address));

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

#define USBHELPER_MAX_DEVNAME_LENGTH 64

/*****************************************************************************
*  Variables
*****************************************************************************/

#ifdef SKYD_HDD_LED_MANAGEMENT
/**
*	@brief this variable stores the USB Device Name which will be used in the function xusb_bind_driver_setleds
*/
char hddUSBDeviceName[NDS_MAX_DEV_LENGTH];

#endif

USB_DEVICE_INFO_INT *s_deviceInfoInt = NULL;

/**
* @brief brief Internal variable used by USB_Helper which holds the number of discovered usb devices
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
unsigned int s_numOfDevices = 0;
#else
static unsigned int s_numOfDevices = 0;
#endif

/**
* @brief brief Boolean flag to check if the USB_Helper initialization is properly done or not.
*/
static bool s_isUsbHelperInitialised = false;

#ifdef SKIP_WIFIDIRECT_RCU_ENUMERATION
static int VendorIDList[] =  {WIFI_ADAPTER_VENDOR_ID};
static int ProductIDList[] =  {WIFI_ADAPTER_PRODUCT_ID};
#endif

/*****************************************************************************
*  Private (static) Functions Definitions
*****************************************************************************/
static int usbHelper_AutoUnBindMSD(void);
static int usbhelper_fillIntDeviceInfoArrayFromLibusbDevList(
USB_DEVICE_INFO_INT *devInfoInt, libusb_device **libusbDevList, unsigned int *size);
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
static int usbhelper_fillDeviceInfoFromLibusbDev(USBDevInfo *usbDevInfo, libusb_device *libusbDev);
#else
static int usbhelper_fillDeviceInfoFromLibusbDev(XUSBDeviceInfo *devInfo, libusb_device *libusbDev);
#endif
static void usbhelper_freeIntDeviceInfoArray(void);
int sysfs_get_device_speed(char const *deviceName,uint8_t *speed);
#ifdef USB_HELPER_DEBUG
static void usbhelper_debugDisplay(void);
#endif
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
extern int usb_unbind_interface(uint8_t devNum, uint8_t ifaceNum);
extern 	int32_t usb_get_num_interfaces(void);
int32_t usb_device_num_from_interface(uint32_t  interfaceNum);
USBIfaceInfo * usb_interface_from_interface_num(uint32_t interfaceNum);
int usbhelper_getIfaceIndexByIfaceName(const DeviceName * const ifaceName);
void usbhelper_getClassString(uint8_t class,char** classString);
int usb_validate_interface_index(int ifaceIndex);
#else
extern int usb_unbind_interface(libusb_device_handle *devHandle);
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
#ifdef SKIP_USB_EVENT
static int check_vendor_product_id(uint32_t VendorId,uint32_t ProductId);

#endif
#ifdef SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION
static int validate_vendor_product_id(uint32_t VendorId,uint32_t ProductId);
#endif

/*****************************************************************************
* API Functions Implementations
*****************************************************************************/


/**
**********************************************************************************************************************
* @brief brief API which un-binds the Mass Storage Devices.
* This API would be called during the initilization phase (xusb_initialise) and is
* required to auto-unbind the cold-plugged devices.
* We are doing this because kernel auto-binds a device to the driver if a suitable driver
* is already present. But as per the middleware requirements until middleware is interested
* in the device, a driver should not be binded to the device.
*
* @numans : The functionality of this function is changed a bit. Now this function unbinds the driver for all the non MSD devices 
*			and unbinds the driver for the MSD device only if AUTO_UNBIND_SUPPORT macro is defined
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static int usbHelper_AutoUnBindMSD(void)
{
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
    int devIndex = 0, ifaceIndex;
    uint32_t num_ifaces = 0,num_devices = 0;
	uint8_t unbind;
	USB_DEVICE_INFO_INT *deviceInfoInt = s_deviceInfoInt;
	USBIfaceInfo *ifaceInfo;

    USBH_ENTER();
	/*Create internal device and interface list*/
    if(xusb_get_num_devices(&num_ifaces) != 0){
        return -1;
    }
    /* once enumeration is done assigning getting number of devices and device list from Global variables */
    num_devices = s_numOfDevices;
    deviceInfoInt = s_deviceInfoInt;

	/*Unbind interfaces*/
    while(devIndex < num_devices){

		if(deviceInfoInt[devIndex].usbDevInfo.devClass != 9)
		{
			unbind = 1;
			for(ifaceIndex=0;ifaceIndex<deviceInfoInt[devIndex].usbDevInfo.numIfaces;++ifaceIndex) {
				
				ifaceInfo = &(deviceInfoInt[devIndex].usbDevInfo.ifaceList[ifaceIndex]);

				#ifdef SKIP_UNBIND_OF_USB_MSD_DEVICES
				if((ifaceInfo->ifaceClass == 8) && (ifaceInfo->ifaceSubClass == 6) && (ifaceInfo->ifaceProtocol == 80))
				{
					/* its a storage device.  Unbind the driver for the storage device only if SKIP_UNBIND_OF_USB_MSD_DEVICES is not defined */					
					USBH_INFO(("SKIP_UNBIND_OF_USB_MSD_DEVICES defined. Not unbinding the storage device"));
					unbind = 0;										
				}
				#endif
				#ifdef SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION
				  if((ifaceInfo->ifaceClass == 0xff) && (validate_vendor_product_id(deviceInfoInt[devIndex].usbDevInfo.vendorID,deviceInfoInt[devIndex].usbDevInfo.productID) == 1))
				        
						 	{
								USBH_INFO(("If defined SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION skip unbinding of the USB to Ethernet device"));
								unbind = 0;										
							}
				#endif				
				#ifdef SKIP_USB_EVENT
					if (check_vendor_product_id(deviceInfoInt[devIndex].usbDevInfo.vendorID,deviceInfoInt[devIndex].usbDevInfo.productID) == 1){
						USBH_INFO(("Skipping the unbind"));
						unbind =0;	
					}
				#endif
				if(unbind)
				{
					usb_unbind_interface(devIndex, ifaceInfo->ifaceNum);
				}
			}
		}        
        
        devIndex++;
    }
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
    int loop = 0;
    uint32_t num_devices = 0;
    XUSBDeviceInfo dev_info;
    char dev_name[64];
	uint8_t unbind;
	
	USBH_ENTER();
    if(xusb_get_num_devices(&num_devices) != 0){
        return -1;
    }
    dev_info.device.name = dev_name;
    while(loop < num_devices){
		unbind = 1;
        if(xusb_device_info_by_num(loop, &dev_info) == 0)
        {   
            /* unbind the driver for all the devices except the USB Hub */
            if(dev_info.class != 9)
            {
				#if !defined (AUTO_UNBIND_SUPPORT) || defined (SKIP_UNBIND_OF_USB_MSD_DEVICES)
				if(dev_info.class == 8)
				{
					/* its a storage device.  Unbind the driver for the storage device only if AUTO_UNBIND_SUPPORT is defined */					
					USBH_INFO(("AUTO_UNBIND_SUPPORT is not defined or SKIP_UNBIND_OF_USB_MSD_DEVICES is defined. Not unbinding the storage device"));
					unbind = 0;										
				}
				#endif
				#ifdef SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION
				  if((dev_info.class == 0xff) && (validate_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1))
				        
						 	{
								USBH_INFO(("If defined SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION skip unbinding of the USB to Ethernet device"));
								unbind = 0;										
							}
				#endif
				#ifdef SKIP_USB_EVENT
					if (check_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1){
						USBH_INFO(("Skipping the unbind"));
						unbind =0;	
					}
				#endif
				if(unbind)
				{
					xusb_unbind_driver(&dev_info.device);
				}
            }
        }
        loop++;
    }
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE  */
    return 0;
}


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
	do {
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

		usbHelper_AutoUnBindMSD();

		USBH_INFO(("Initialization completed successfully"));
		USBH_EXIT(0);
		return 0;
	}while(0);

	
	/* print the Helper Customization flags */
	#ifdef HUAWEI_EC152_USB_MODEM
		USBH_INFO(("HUAWEI_EC152_USB_MODEM support enabled"));
	#endif
	
	#ifdef HUAWEI_EC156_USB_MODEM
		USBH_INFO(("HUAWEI_EC156_USB_MODEM support enabled"));
	#endif
	
	#ifdef RELIANCE_3G_USB_MODEM
		USBH_INFO(("RELIANCE_3G_USB_MODEM support enabled"));
	#endif
	
	#ifdef TATA_PHOTON_ZTE_USB_MODEM
		USBH_INFO(("TATA_PHOTON_ZTE_USB_MODEM support enabled"));
	#endif
	
    #ifdef VODAFONE_ZTE_K4201I_USB_MODEM
		USBH_INFO(("VODAFONE_ZTE_K4201I_USB_MODEM support enabled"));
	#endif
	#ifdef SKIP_UNBIND_OF_USB_MSD_DEVICES
		USBH_INFO(("SKIP_UNBIND_OF_USB_MSD_DEVICES support enabled"));
	#endif
	
	#ifdef USB_TOPOLOGY_FROM_USBFS
    USBH_INFO(("USB_TOPOLOGY_FROM_USBFS is defined"));
    #else
    USBH_INFO(("USB_TOPOLOGY_FROM_USBFS is NOT defined"));
    #endif

    #ifdef USB_TOPOLOGY_FROM_SYSFS
    USBH_INFO(("USB_TOPOLOGY_FROM_SYSFS is defined"));
    #else
    USBH_INFO(("USB_TOPOLOGY_FROM_SYSFS is NOT defined"));
    #endif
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
		
		if ((s_isUsbHelperInitialised == false)) 
		{
			printf("USB_HELPER: error: %s(%d): s_isUsbHelperInitialised == false \n", __FUNCTION__, __LINE__);
			USBH_EXIT(0);
			return;
		}
		usbhelper_freeIntDeviceInfoArray();
		libusb_exit(USB_HELPER_LIBUSB_DEFAULT_CONTEXT);

		s_deviceInfoInt = NULL;
		s_numOfDevices = 0;

		s_isUsbHelperInitialised = false;

		USBH_INFO(("Termination completed successfully"));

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
	/*To resolve compiler warning*/
	unsigned int temp_cnt = 0;
    int ret = 0;
	struct utsname unameData;
    char *ptr;
    int version;

	int count=2;
	do {
		USBH_ENTER();
		
		/*MSCQ746627:child of Performance: Boot to standby takes long time,usb_helper calls sleep*/
		/*sleep(2);*/

	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(numDevices==NULL || !s_isUsbHelperInitialised);
	#endif

		cnt = libusb_get_device_list(USB_HELPER_LIBUSB_DEFAULT_CONTEXT, &newDevList);
		USBH_INFO(("libusb_get_device_list returned %d", cnt));
		E_SET(cnt == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
		E_SET(cnt<0, errno, ENODEV);

		if (cnt > 0){
			newDeviceInfoInt = (USB_DEVICE_INFO_INT*) usb_malloc(sizeof(USB_DEVICE_INFO_INT) * cnt);
			E_SET(newDeviceInfoInt==NULL, errno, ENOMEM);
			temp_cnt = (unsigned int) cnt;
			ret = usbhelper_fillIntDeviceInfoArrayFromLibusbDevList(newDeviceInfoInt, newDevList, &temp_cnt);
			E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
			E_SET(ret != 0, errno, ENODEV);
		}
		libusb_free_device_list(newDevList, 0 /* dont unref devices */);
		newDevList = NULL;
		usbhelper_freeIntDeviceInfoArray(); /* free the old array */
		s_deviceInfoInt = newDeviceInfoInt;
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
		s_numOfDevices = cnt;
		*numDevices = usb_get_num_interfaces();
#else
		*numDevices = s_numOfDevices = temp_cnt;
#endif
		/* Checking the kernel version as for older kernels (< 2.6.32), we  continue to get topology information from usbfs
			and for newer kernels (> 2.6.32), we need to extract topology information from sysfs*/

		memset(&unameData,0,sizeof(unameData));
        ret = uname(&unameData);
		E_CND_BREAK((ret == -1));

        ret = -1;
        /* check if its a 2.6 kernel or not */

        USBH_INFO(("Kernel release is [%s]",unameData.release));
		
        if(!strncmp(unameData.release,"2.6",3))
        {
            /* its a 2.6 kernel. Get the version number */
			ptr = unameData.release;
			while(ptr && count)
			{
				ptr = strstr(ptr,".");
				if(!ptr){
					break;
				}

				count--;
				ptr = ptr + 1;
			}
				version = atoi(ptr);

				if(version < 32)
				{                
					usb_extract_device_topology();
				}
				else
				{
					usb_extract_device_topology_from_sysfs();
				}        
        }
        /* check if it is 3+ kernel */
        else if(!strncmp(unameData.release,"3.",2))
        {
			usb_extract_device_topology_from_sysfs();
        }
        else
        {
			/*Its neither 3+ nor 2.6 kernel . Read topology from sysfs*/
            usb_extract_device_topology_from_sysfs();
        }    
		/* extract the device topology information*/
		
		
		USBH_INFO(("Finished successfully, found [%d] devices:", s_numOfDevices));

	#ifdef USB_HELPER_DEBUG
		usbhelper_debugDisplay();
	#endif

		USBH_EXIT(0);
		return 0;
	}while(0);

    
    /* release resorces */
    if (newDeviceInfoInt != NULL){
        usb_free(newDeviceInfoInt);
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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_device_info_by_num(const uint32_t ifaceIndex, XUSBDeviceInfo * const devInfo){
    int ret,numIfaces,devIndex;
    libusb_device_handle *devHandle = NULL;
	USBIfaceInfo *ifaceInfo = NULL;
	USBDevInfo *usbDevInfo = NULL;
	
	do {
		USBH_ENTER();
		USBH_INFO(("ifaceIndex[%d]", ifaceIndex));

		numIfaces = usb_get_num_interfaces();
	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(ifaceIndex >= numIfaces || devInfo == NULL || !s_isUsbHelperInitialised);
		usbhelper_debugDisplay();
	#endif

		devIndex =  usb_device_num_from_interface(ifaceIndex);
		usbDevInfo = &(s_deviceInfoInt[devIndex].usbDevInfo);
		ifaceInfo = usb_interface_from_interface_num(ifaceIndex);
		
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

				USBH_INFO(("Copying the device information from device list"));
				devInfo->vendorId = usbDevInfo->vendorID;
				devInfo->productId =usbDevInfo->productID;
				strcpy(devInfo->serialNumber, usbDevInfo->serialNumber);
				devInfo->flags = usbDevInfo->flags;
				devInfo->features = usbDevInfo->features;
				devInfo->busSpeed = usbDevInfo->busSpeed;
				
				strncpy(devInfo->device.name,ifaceInfo->device.name,NDS_MAX_DEV_LENGTH);
				devInfo->device.length = ifaceInfo->device.length;
				devInfo->class = ifaceInfo->ifaceClass;
				devInfo->subClass = ifaceInfo->ifaceSubClass;
				devInfo->protocol = ifaceInfo->ifaceProtocol;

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
				break;
			}
		}
		else
		{
			USBH_INFO(("ERROR: s_deviceInfoInt[i].libUsbDev is NULL \n"));
		    break;
		}
	}while(0);
	
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_device_info_by_num(const uint32_t devIndex, XUSBDeviceInfo * const usbDeviceInfo){
    int ret;
    libusb_device_handle *devHandle = NULL;
	do {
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
				break;
			}
		}
		else
		{
			USBH_INFO(("ERROR: s_deviceInfoInt[i].libUsbDev is NULL \n"));
		    break;
		}
	}while(0);
	
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_device_info_by_name(const DeviceName * const ifaceName, XUSBDeviceInfo * const devInfo){

    int ifaceIndex = 0;
    int32_t ret = 0;
	do{
		USBH_ENTER();
		USBH_INFO(("device.name[%s]", ifaceName->name));

	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(ifaceName == NULL || devInfo == NULL || !s_isUsbHelperInitialised);
		usbhelper_debugDisplay();
	#endif

		ifaceIndex = usbhelper_getIfaceIndexByIfaceName(ifaceName);
		E_CND(ifaceIndex<0);
		ret = xusb_device_info_by_num(ifaceIndex, devInfo);
		USBH_EXIT(ret);
		return ret;
	}while(0);
	
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_device_info_by_name(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo){

    int i = 0;
    int32_t ret = 0;
	do{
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
	}while(0);
	
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

/**
**********************************************************************************************************************
* @brief brief Returns the USB device information from the operating system device name.
* This function will take operating system device name as an argument and returns the USB device information
* if it is a USB Device, else it returns failure. This is one way of checking if the storage device is a USB Storage Device
* or an SATA/eSATA device.
* @param [in] operating system device name(ex, /dev/sda) - Pointer to the name of the USB device whose details are to be returned.
* @param [out] usbDeviceInfo - Pointer to a structure containing the information about the specified USB device.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_query_device(const DeviceName * const systemDeviceName, XUSBDeviceInfo * const devInfo )
{
    int ret,i;
	DeviceName usbIfaceName;
	do{	
		USBH_ENTER();
		memset(&usbIfaceName, 0, sizeof(DeviceName));

	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(systemDeviceName == NULL ||  devInfo == NULL || !s_isUsbHelperInitialised);
	#endif

		USBH_INFO(("device.name[%s]", systemDeviceName->name));
	#ifdef USB_HELPER_DEBUG
		if(s_numOfDevices == 0)
		{
			USBH_INFO(("s_numOfDevices is zero. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
			break;
		}
		if(s_deviceInfoInt == NULL)
		{
			USBH_INFO(("s_deviceInfoInt is NULL. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
			break;
		}

		usbhelper_debugDisplay();	
	#endif /* #ifdef USB_HELPER_DEBUG */

		usbIfaceName.name = usb_malloc(NDS_MAX_DEV_LENGTH);
		usbIfaceName.length = NDS_MAX_DEV_LENGTH;
		memset(usbIfaceName.name,0,NDS_MAX_DEV_LENGTH);
		
		ret = hotplug_priv_get_device_info(systemDeviceName,  HOTPLUG_PRIV_GET_USB_DEVICE_NAME, &usbIfaceName);
		E_CND(ret<0);

		i = usbhelper_getIfaceIndexByIfaceName(&usbIfaceName);
		E_CND(i<0);
		ret = xusb_device_info_by_num(i, devInfo);
		
		if(usbIfaceName.name != NULL) {usb_free(usbIfaceName.name);}
		USBH_EXIT(ret);
		return ret;
	}while(0);

	if(usbIfaceName.name != NULL) {usb_free(usbIfaceName.name);}		
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;	

}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_query_device(const DeviceName * const device, XUSBDeviceInfo * const usbDeviceInfo )
{
    char  cDeviceInfo[USBHELPER_MAX_PATH_SIZE];
    int ret,i;
	DeviceName usbDevice;
	do{	
		USBH_ENTER();
		memset(&usbDevice, 0, sizeof(DeviceName));
		memset(cDeviceInfo,0,USBHELPER_MAX_PATH_SIZE);

	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(device == NULL ||  usbDeviceInfo == NULL || !s_isUsbHelperInitialised);
	#endif

		USBH_INFO(("device.name[%s]", device->name));
	#ifdef USB_HELPER_DEBUG
		if(s_numOfDevices == 0)
		{
			USBH_INFO(("s_numOfDevices is zero. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
			break;
		}
		if(s_deviceInfoInt == NULL)
		{
			USBH_INFO(("s_deviceInfoInt is NULL. xusb_get_num_devices has to be called by the clients before calling this api.\n"));
			break;
		}

		usbhelper_debugDisplay();	
	#endif

		usbDevice.name = usb_malloc(NDS_MAX_DEV_LENGTH);
		usbDevice.length = NDS_MAX_DEV_LENGTH;
		memset(usbDevice.name,0,NDS_MAX_DEV_LENGTH);
		
		ret = hotplug_priv_get_device_info(device,  HOTPLUG_PRIV_GET_USB_DEVICE_NAME, &usbDevice);
		E_CND(ret<0);

	#if 0
		if(xusb_get_num_devices(&num_devices) != 0){
			return -1;
		}
	#endif
		i = usbhelper_getDeviceIndexByDeviceName(&usbDevice);
		E_CND(i<0);
		ret = xusb_device_info_by_num(i, usbDeviceInfo);
		
		if(usbDevice.name != NULL) {usb_free(usbDevice.name);}
		USBH_EXIT(ret);
		return ret;
	}while(0);

	if(usbDevice.name != NULL) {usb_free(usbDevice.name);}		
    errno = ENODEV;
    USBH_EXIT(-1);
    return -1;	

}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_bind_driver(const DeviceName * const ifaceName){
    int ifaceNum,devNum;
    int ret = 0;
    libusb_device_handle *devHandle = NULL;
	USBIfaceInfo *ifaceInfo;

	USBH_ENTER();
	do {
		#ifdef USB_HELPER_DEBUG
			/* check in params */
			E_CND(!s_isUsbHelperInitialised);
		#endif

		USBH_INFO(("ifaceName:%s", ifaceName->name));
		ifaceNum = usbhelper_getIfaceIndexByIfaceName(ifaceName);
		devNum = usb_device_num_from_interface(ifaceNum);
		USBH_INFO(("devNum:%d ifaceNum:%d", devNum,ifaceNum));
		
		E_SET(devNum<0, errno, ENODEV);
		E_SET(!(s_deviceInfoInt[devNum].usbDevInfo.flags & (uint32_t) XUSB_DEVICE_FLAG_DRIVER_AVAILABLE), errno, ENOSYS);

		/*MSCQ2369385: BSKYB Ethan Kernel crash when unbinding the usb wifi device*/
		/*Similar changes have been added in hotplug Helper*/
		#ifdef SKIP_USB_EVENT
		    XUSBDeviceInfo dev_info;
			char dev_name[USBHELPER_MAX_DEVNAME_LENGTH];
			dev_info.device.name = dev_name;
			ret = xusb_device_info_by_num(ifaceNum, &dev_info);
			USBH_EXIT(ret);
			if (check_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1)	{	
						USBH_INFO(("The device with vendor ID [0x%x] and product ID [0x%x] is not suppossed to be binded through USB Helper",dev_info.vendorId,dev_info.productId));		
				break;
			}
		#endif /* #ifdef SKIP_USB_EVENT */


		ret = libusb_open(s_deviceInfoInt[devNum].libUsbDev, &devHandle);
		E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
		E_SET(ret == LIBUSB_ERROR_NO_DEVICE, errno, ENODEV);
		E_SET(ret != 0, errno, ENODEV);

		ifaceInfo = usb_interface_from_interface_num(ifaceNum);
		
		/* Do we need to call libusb_set_configuration(dev, 1); to make sure configuration 1 is active before? */
		ret = libusb_attach_kernel_driver(devHandle, ifaceInfo->ifaceNum);
		USBH_INFO(("libusb_attach_kernel_driver returned:%d", ret));

		/* Do we need to check that configuration 1 and interface 0 exists at all? */
		E_SET(ret == LIBUSB_ERROR_NO_MEM, errno, ENOMEM);
		E_SET(ret == LIBUSB_ERROR_NO_DEVICE, errno, ENODEV);

		/* Somehow libusb on success is returning LIBUSB_ERROR_NOT_FOUND and not 0. Hence this change */
		E_SET(((ret != LIBUSB_ERROR_NOT_FOUND) && (ret!= 0)), errno, ENODEV);
		
		#ifdef SKYD_HDD_LED_MANAGEMENT
		/* copy the usb device name. This device name will be used in the xusb_bind_driver_setleds */
		memset(hddUSBDeviceName,0,NDS_MAX_DEV_LENGTH);
		strncpy(hddUSBDeviceName,ifaceName->name,NDS_MAX_DEV_LENGTH);
		#endif /* #ifdef SKYD_HDD_LED_MANAGEMENT */
		
		libusb_close(devHandle);
		return 0;
	} while(0);

    if (devHandle != NULL){
        libusb_close(devHandle);
    }
    return -1;
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_bind_driver(const DeviceName * const device){
    int i = 0;
    int ret = 0;
    libusb_device_handle *devHandle = NULL;
	do {
		USBH_ENTER();

		i = usbhelper_getDeviceIndexByDeviceName(device);
		E_SET(i<0, errno, ENODEV);
		E_SET(!(s_deviceInfoInt[i].devInfo.flags & (uint32_t) XUSB_DEVICE_FLAG_DRIVER_AVAILABLE), errno, ENOSYS);
		/*MSCQ2369385: BSKYB Ethan Kernel crash when unbinding the usb wifi device*/
		/*Similar changes have been added in hotplug Helper*/
		#ifdef SKIP_USB_EVENT
		    XUSBDeviceInfo dev_info;
			char dev_name[USBHELPER_MAX_DEVNAME_LENGTH];
			dev_info.device.name = dev_name;
			ret = xusb_device_info_by_num(i, &dev_info);
			USBH_EXIT(ret);
			if (check_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1)	{	
						USBH_INFO(("The device with vendor ID [0x%x] and product ID [0x%x] is not suppossed to be binded through USB Helper",dev_info.vendorId,dev_info.productId));		
				break;
			}
		#endif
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
		
		#ifdef SKYD_HDD_LED_MANAGEMENT
		/* copy the usb device name. This device name will be used in the xusb_bind_driver_setleds */
		memset(hddUSBDeviceName,0,NDS_MAX_DEV_LENGTH);
		strncpy(hddUSBDeviceName,device->name,NDS_MAX_DEV_LENGTH);
		#endif
		
		libusb_close(devHandle);
		USBH_EXIT(0);
		return 0;
	} while(0);

    if (devHandle != NULL){
        libusb_close(devHandle);
    }
	USBH_EXIT(-1);
    return -1;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

#ifdef SKYD_HDD_LED_MANAGEMENT
/**
*	@brief This function is added for [ SKYD VENUSP ] HDD LED MANAGEMENT
*/
int32_t xusb_bind_driver_setleds(const uint32_t red_led, const uint32_t green_led ){
	int i = 0;
	int ret = 0;
	libusb_device_handle *devHandle = NULL;
	DeviceName hddDevName;
	do {
		USBH_ENTER();

		hddDevName.name = hddUSBDeviceName;
		hddDevName.length = strlen(hddUSBDeviceName);

		USBH_INFO(("hddUSBDeviceName = [%s]",hddUSBDeviceName));
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
		ifaceNum = usbhelper_getIfaceIndexByIfaceName(&hddDevName);
		i = usb_device_num_from_interface(ifaceNum);

		
		E_SET(i<0, errno, ENODEV);
		E_SET(!(s_deviceInfoInt[i].usbDevInfo.flags & XUSB_DEVICE_FLAG_DRIVER_AVAILABLE), errno, ENOSYS);
#else
		i = usbhelper_getDeviceIndexByDeviceName(&hddDevName);
		E_SET(i<0, errno, ENODEV);
		E_SET(!(s_deviceInfoInt[i].devInfo.flags & XUSB_DEVICE_FLAG_DRIVER_AVAILABLE), errno, ENOSYS);

#endif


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

		USBH_INFO(("calling usbhdd_set_led"));
		usbhdd_set_led( devHandle,  red_led , green_led);  

		libusb_close(devHandle);
		return 0;
	} while(0);

    if (devHandle != NULL){
        libusb_close(devHandle);
    }
    return -1;
}
#endif

/**
**********************************************************************************************************************
* @brief brief Un-bind the usb driver..
* This function will un-bind the usb driver from the device.
* @sa xusb_get_num_devices
* @param [in] device - The USB Device for which the driver has to be un-binded.
* @return 0 on success and -1 on failure with errno set to appropriate values.
**********************************************************************************************************************
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_unbind_driver(const DeviceName * const ifaceName)
{
    int devIndex , ifaceIndex;
    uint32_t num_devices = s_numOfDevices;
	USB_DEVICE_INFO_INT *deviceInfoInt = s_deviceInfoInt;
	USBIfaceInfo *ifaceInfo;

	USBH_ENTER();
	do{	
	#ifdef USB_HELPER_DEBUG
		/* check in params */
		E_CND(!s_isUsbHelperInitialised);
	#endif

	USBH_INFO((" ifaceName:%s", ifaceName->name));
	
	/*MSCQ2369385: BSKYB Ethan Kernel crash when unbinding the usb wifi device*/
	/*Similar changes have been added in hotplug Helper*/
	#ifdef SKIP_USB_EVENT
	    XUSBDeviceInfo dev_info;
		char dev_name[USBHELPER_MAX_DEVNAME_LENGTH];
		int ifaceNum = usbhelper_getIfaceIndexByIfaceName(ifaceName);
		dev_info.device.name = dev_name;
		ret = xusb_device_info_by_num(ifaceNum, &dev_info);
		USBH_EXIT(ret);
		if (check_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1)	{	
			USBH_INFO(("The device with vendor ID [0x%x] and product ID [0x%x] is not suppossed to be unbinded through USB Helper",dev_info.vendorId,dev_info.productId));	
			break;
		}
	#endif	/* #ifdef SKIP_USB_EVENT */

	/*get device number from interface name*/
	for(devIndex = 0;devIndex < num_devices;devIndex++){

		if(deviceInfoInt[devIndex].usbDevInfo.devClass != 9)
		{

			for(ifaceIndex=0;ifaceIndex<deviceInfoInt[devIndex].usbDevInfo.numIfaces;++ifaceIndex) {
				
				ifaceInfo = &(deviceInfoInt[devIndex].usbDevInfo.ifaceList[ifaceIndex]);
				
				if(strncmp(ifaceInfo->device.name,ifaceName->name,ifaceInfo->device.length)==0)
				{
					USBH_INFO((" devIndex:%d ifaceIndex:%d ifaceNum:%d", \
						devIndex, ifaceIndex, ifaceInfo->ifaceNum));
					usb_unbind_interface(devIndex, ifaceInfo->ifaceNum);
					return 0;
				}

			}
		}
	}
	USBH_INFO(("xusb_unbind_driver  interface:%s not found in the list", ifaceName->name));
	}while(0);

    return -1;
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_unbind_driver(const DeviceName * const device)
{
    int i = 0;
    int ret = 0;
    libusb_device_handle *devHandle = NULL;

	do {
		USBH_ENTER();
		i = usbhelper_getDeviceIndexByDeviceName(device);
		E_CND(i<0);
		E_CND(!(s_deviceInfoInt[i].devInfo.flags & (uint32_t) XUSB_DEVICE_FLAG_DRIVER_AVAILABLE));
		
		/*MSCQ2369385: BSKYB Ethan Kernel crash when unbinding the usb wifi device*/
		/*Similar changes have been added in hotplug Helper*/
		#ifdef SKIP_USB_EVENT
		    XUSBDeviceInfo dev_info;
			char dev_name[USBHELPER_MAX_DEVNAME_LENGTH];
			dev_info.device.name = dev_name;
			ret = xusb_device_info_by_num(i, &dev_info);
			USBH_EXIT(ret);
			if (check_vendor_product_id(dev_info.vendorId,dev_info.productId) == 1)	{	
				USBH_INFO(("The device with vendor ID [0x%x] and product ID [0x%x] is not suppossed to be unbinded through USB Helper",dev_info.vendorId,dev_info.productId));	
				break;
			}
		#endif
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

		ret = usb_unbind_interface(devHandle);

		libusb_close(devHandle);
		USBH_EXIT(0);
		return 0;
	} while(0);

    if (devHandle != NULL){
        libusb_close(devHandle);
    }
    errno = EAGAIN;
	USBH_EXIT(-1);
    return -1;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE  */

/**
**********************************************************************************************************************
* @brief brief Returns the USB Device Speed.
* This function returns the device speed of the attached usb device.
* @param [in] deviceName - USB device name
* @param [out] speed -USB device speed.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
int sysfs_get_device_speed(char const *deviceName,uint8_t *speed)
{
    char buffer[100];
    int busNumber;
    FILE *fd;

    *speed=0;
    if (!deviceName) {
		return -1;
	}
	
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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
        USBH_INFO(("device name[%d]=[%s]", i, s_deviceInfoInt[i].usbDevInfo.device.name));
        if (strncmp(device->name, s_deviceInfoInt[i].usbDevInfo.device.name, NDS_MAX_DEV_LENGTH) == 0){
            USBH_INFO(("device found at[%d]", i));
            return i;
		}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
        USBH_INFO(("device name[%d]=[%s]", i, s_deviceInfoInt[i].devInfo.device.name));
        if(s_deviceInfoInt[i].devInfo.device.name)
        {
            if (strncmp(device->name, s_deviceInfoInt[i].devInfo.device.name, NDS_MAX_DEV_LENGTH) == 0){
                USBH_INFO(("device found at[%d]", i));
                return i;
            }
		}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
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
libusb_device **libusbDevList, unsigned int *size)
{
    unsigned int i = 0,devCount=0;
    int ret = 0;
	int flag = 0;
	do {
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
		/* reset all the names to NULL */
		for (i=0; i<*size; ++i){
			devInfoInt[i].usbDevInfo.device.name = NULL;
		}
#else
		/* reset all the names to NULL */
		for (i=0; i<*size; ++i){
			devInfoInt[i].devInfo.device.name = NULL;
		}
#endif

		for (i=0; i<*size; ++i){
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE		
			ret = usbhelper_fillDeviceInfoFromLibusbDev(&(devInfoInt[devCount].usbDevInfo), libusbDevList[i]);
#else
			ret = usbhelper_fillDeviceInfoFromLibusbDev(&(devInfoInt[devCount].devInfo), libusbDevList[i]);
#endif			
            /* Ignore the devices if the ret value is -2*/
            if( ret == -2)
			{
                continue;
			}
			if(ret != 0)
			{
				flag = 1;
				break;
			}
            /*  Update the device count appropriately*/
			devInfoInt[devCount].libUsbDev = libusbDevList[i];
			memset(&devInfoInt[devCount].extraDevInfo,0,sizeof(XUSBExtraDeviceInfo));
			devInfoInt[devCount].extraDevInfo.deviceStatus = XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED;
            devCount++;
		}
		
		if(flag) {
			break;
		}
			
        *size = devCount;
		return 0;
	} while(0);

    /* release resources */
    for (i=0; i<*size; ++i){
        devInfoInt[i].libUsbDev = NULL;
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE 		
        if (devInfoInt[i].usbDevInfo.device.name != NULL){
            usb_free(devInfoInt[i].usbDevInfo.device.name);
        }
#else
        if (devInfoInt[i].devInfo.device.name != NULL){
            usb_free(devInfoInt[i].devInfo.device.name);
        }
#endif		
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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE

#define sysfs_get_interface_dir_name(dev, configNum,ifaceNum,filename, size)\
			snprintf((filename), (size), "%03d/%03d/%03d/%03d", ((dev)->bus_number), ((dev)->device_address), configNum,ifaceNum);
	
static int usbhelper_fillDeviceInfoFromLibusbDev(USBDevInfo *usbDevInfo, libusb_device *libusbDev)
{
	int ret = 0;
	char devNameStr[NDS_MAX_DEV_LENGTH];
	libusb_device_handle *handle = NULL;
	struct libusb_device_descriptor desc;
	struct libusb_config_descriptor *configDesc = NULL;
	int chk_drv_avail = 0;
	int count;
	
	USBIfaceInfo *ifaceInfo;
	
	do {
		usbDevInfo->device.name = NULL;
		ret = libusb_open(libusbDev, &handle);
		E_SET(ret != 0, handle, NULL);

		ret = libusb_get_device_descriptor(libusbDev, &desc);
		E_CND(ret != 0);

		#ifdef SKIP_WIFIDIRECT_RCU_ENUMERATION
			int numVendorIds=0;
			int numProductIds=0;
			int i;
			int flag = 0;
			numVendorIds = sizeof(VendorIDList)/sizeof(VendorIDList[0]);
			numProductIds = sizeof(ProductIDList)/sizeof(ProductIDList[0]);
			if(numVendorIds == numProductIds)
			{
				
				for(i = 0; i < numVendorIds; i++)
				{
			
				/* check if the device is ignored or not */
					if((desc.idVendor == VendorIDList[i] && desc.idProduct == ProductIDList[i]))
					{
						ret = -2;
						USBH_INFO(("Ignoring the WIFIDIRECT RCU device with vendor id : [0x%x] and product id : [0x%x]",desc.idVendor,desc.idProduct));
								flag =1;
						break;							
					}
				}
				if(flag)
				{
					break;
				}
			}
		#endif /* #ifdef SKIP_WIFIDIRECT_RCU_ENUMERATION */



		memset(&(usbDevInfo->serialNumber),'\0',sizeof(usbDevInfo->serialNumber));
		libusb_get_string_descriptor_ascii(
		handle, desc.iSerialNumber, (unsigned char*)(&(usbDevInfo->serialNumber)), USB_MAX_SERIAL_NUM_LEN);


		/* get the device name string (dev name format: root_hub-hub_port-hub_port...) */
		sysfs_get_device_dir_name(libusbDev, devNameStr, NDS_MAX_DEV_LENGTH);
		devNameStr[NDS_MAX_DEV_LENGTH-1] = '\0';
		usbDevInfo->device.length = strnlen(devNameStr,NDS_MAX_DEV_LENGTH)+1;
		usbDevInfo->device.name = (char*) usb_malloc(sizeof(char) * usbDevInfo->device.length);
		E_SET(usbDevInfo->device.name == NULL, ret, LIBUSB_ERROR_NO_MEM);
		strncpy(usbDevInfo->device.name, devNameStr, usbDevInfo->device.length);
		usbDevInfo->device.name[usbDevInfo->device.length-1] = '\0';
		
		/* The default USB configuration is configuration 1
		http://docs.oracle.com/cd/E19963-01/html/821-1459/devusbtasks-37.html */
		
		/* set class, subclass, and protocol */
		usbDevInfo->devClass = desc.bDeviceClass;
		usbDevInfo->devSubClass = desc.bDeviceSubClass;
		usbDevInfo->devProtocol = desc.bDeviceProtocol;
		usbDevInfo->vendorID = desc.idVendor;
		usbDevInfo->productID = desc.idProduct;
		usbDevInfo->numConfigs = desc.bNumConfigurations;
		usbDevInfo->features = (uint32_t)0;


		sysfs_get_device_speed(usbDevInfo->device.name,&(usbDevInfo->busSpeed));


		/* check if the device is switchable or not */
		if(usb_is_device_switchable(usbDevInfo->vendorID,usbDevInfo->productID))
		{
			usbDevInfo->flags |= (uint32_t) XUSB_DEVICE_FLAG_SWITCHABLE;
		}

		/*	Get the USB configuration descriptor for the currently active configuration. */
		ret = libusb_get_active_config_descriptor (libusbDev, &configDesc);
		if(ret != 0)
		{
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

			
		}
		usbDevInfo->activeConfigNum = configDesc->bConfigurationValue;
		usbDevInfo->numIfaces = configDesc->bNumInterfaces;
		usbDevInfo->ifaceList = malloc(usbDevInfo->numIfaces * sizeof(USBIfaceInfo));
		for(count=0; count< usbDevInfo->numIfaces; count++)
		{
			ifaceInfo = &(usbDevInfo->ifaceList[count]);
			/*Only end points vary between alternate settings of an interface, other param values will be same*/
			ifaceInfo->ifaceClass = configDesc->interface[count].altsetting[0].bInterfaceClass;
			ifaceInfo->ifaceSubClass = configDesc->interface[count].altsetting[0].bInterfaceSubClass;
			ifaceInfo->ifaceProtocol = configDesc->interface[count].altsetting[0].bInterfaceProtocol;			
			ifaceInfo->ifaceNum = configDesc->interface[count].altsetting[0].bInterfaceNumber;

			/* get the interface name string (dev name format: ) */
			sysfs_get_interface_dir_name(libusbDev, usbDevInfo->activeConfigNum,ifaceInfo->ifaceNum, \
										devNameStr, NDS_MAX_DEV_LENGTH);
			devNameStr[NDS_MAX_DEV_LENGTH-1] = '\0';
			ifaceInfo->device.length = strnlen(devNameStr,NDS_MAX_DEV_LENGTH)+1;
			ifaceInfo->device.name = (char*) usb_malloc(sizeof(char) * ifaceInfo->device.length);
			E_SET(ifaceInfo->device.name == NULL, ret, LIBUSB_ERROR_NO_MEM);
			strncpy(ifaceInfo->device.name, devNameStr, ifaceInfo->device.length);
			ifaceInfo->device.name[ifaceInfo->device.length-1] = '\0';	

			if(!chk_drv_avail)
			{
				if ((ifaceInfo->ifaceClass == 0x8 || ifaceInfo->ifaceClass == 0x9) ||
						(ifaceInfo->ifaceClass == 0xff ) ||        /*network */
#ifdef CDC_ETHERNET_SUPPORT
                        (ifaceInfo->ifaceClass == 0x2 ) ||
#endif
						((ifaceInfo->ifaceClass == 0x3 || ifaceInfo->ifaceClass == 0x1)) ||(ifaceInfo->ifaceClass == 0xe0 ) || ((ifaceInfo->ifaceClass == 0xEF) && (ifaceInfo->ifaceSubClass == 0x2))){	
					/* 0x8 is mass storage class 0x9 is hub class.
				For the EED project, the only devices that should be used are of class - mass storage/hubs.
				The only class kernel drivers that are availble in this projects kernel are mass storage class driver and hub class driver.
				In future projects we might need to enhance this for suporting also other classes/drivers */
					usbDevInfo->flags |= (uint32_t)XUSB_DEVICE_FLAG_DRIVER_AVAILABLE;
					chk_drv_avail = 1;
				}				
			}
		}

	 } while(0);   

	/* cleanup resources */
	if (configDesc != NULL){
		libusb_free_config_descriptor(configDesc);
	}
	if (handle != NULL){
		libusb_close(handle);
	}
	if (ret != 0 && usbDevInfo->device.name != NULL){
		usb_free(usbDevInfo->device.name);
		usbDevInfo->device.name = NULL;
	}
	return ret;
}

#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
static int usbhelper_fillDeviceInfoFromLibusbDev(XUSBDeviceInfo *devInfo, libusb_device *libusbDev)
{
    int ret = 0;
    char devNameStr[NDS_MAX_DEV_LENGTH];
    libusb_device_handle *handle = NULL;
    struct libusb_device_descriptor desc;
    struct libusb_config_descriptor *configDesc = NULL;
	do {
		devInfo->device.name = NULL;
		ret = libusb_open(libusbDev, &handle);
		E_SET(ret != 0, handle, NULL);

		ret = libusb_get_device_descriptor(libusbDev, &desc);
		E_CND(ret != 0);
		#ifdef SKIP_WIFIDIRECT_RCU_ENUMERATION
		int numVendorIds=0;
		int numProductIds=0;
		int i;
		int flag = 0;
		numVendorIds = sizeof(VendorIDList)/sizeof(VendorIDList[0]);
		numProductIds = sizeof(ProductIDList)/sizeof(ProductIDList[0]);
		if(numVendorIds == numProductIds)
		{
			
			for(i = 0; i < numVendorIds; i++)
			{
			
			/* check if the device is ignored or not */
				if((desc.idVendor == VendorIDList[i] && desc.idProduct == ProductIDList[i]))
				{
					ret = -2;
					USBH_INFO(("Ignoring the WIFIDIRECT RCU device with vendor id : [0x%x] and product id : [0x%x]",desc.idVendor,desc.idProduct));
					flag =1;
					break;							
				}
			}
			if(flag)
			{
				break;
			}
		}
		#endif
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
		devInfo->device.length = strnlen(devNameStr,NDS_MAX_DEV_LENGTH)+1;
		devInfo->device.name = (char*) usb_malloc(sizeof(char) * devInfo->device.length);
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

		if ((devInfo->class == 0x8 || devInfo->class == 0x9 ) ||
				(devInfo->class == 0xff ) ||        /*network */
#ifdef CDC_ETHERNET_SUPPORT
                (devInfo->class == 0x2 ) ||
#endif
				((devInfo->class == 0x3 || devInfo->class == 0x1)) || (devInfo->class == 0xe0 ) || ((devInfo->class == 0xEF) && (devInfo->subClass == 0x2))){	
			/* 0x8 is mass storage class 0x9 is hub class.
		For the EED project, the only devices that should be used are of class - mass storage/hubs.
		The only class kernel drivers that are availble in this projects kernel are mass storage class driver and hub class driver.
		In future projects we might need to enhance this for suporting also other classes/drivers */
			devInfo->flags |= (uint32_t)XUSB_DEVICE_FLAG_DRIVER_AVAILABLE;
		}

		/* check if the device is switchable or not */
		if(usb_is_device_switchable(devInfo->vendorId,devInfo->productId))
		{
			devInfo->flags |= (uint32_t) XUSB_DEVICE_FLAG_SWITCHABLE;
		}
	 } while(0);   
	
    /* cleanup resources */
    if (configDesc != NULL){
        libusb_free_config_descriptor(configDesc);
    }
    if (handle != NULL){
        libusb_close(handle);
    }
    if (ret != 0 && devInfo->device.name != NULL){
        usb_free(devInfo->device.name);
        devInfo->device.name = NULL;
    }
    return ret;
}
#endif	/* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

/**
**********************************************************************************************************************
* @brief brief Internal function used by USB Helper code.
* This function will un-reference the usb device and free the associated memory.
* @return 0 on success and -1 on failure.
**********************************************************************************************************************
*/
static void usbhelper_freeIntDeviceInfoArray(void)
{
    unsigned int i = 0, count = 0;

    if (s_deviceInfoInt == NULL) {
		return;
	}
	
    for (i=0; i<s_numOfDevices; ++i){
        /* free the device reference */
        if (s_deviceInfoInt[i].libUsbDev != NULL){
            libusb_unref_device(s_deviceInfoInt[i].libUsbDev);
        }

#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
        /* free the device name */
        if (s_deviceInfoInt[i].usbDevInfo.device.name != NULL){
            usb_free(s_deviceInfoInt[i].usbDevInfo.device.name);
        }

		 for (count=0; count<s_deviceInfoInt[i].usbDevInfo.numIfaces; ++count){
		 	usb_free(s_deviceInfoInt[i].usbDevInfo.ifaceList[count].device.name);
		 }	
		 usb_free(s_deviceInfoInt[i].usbDevInfo.ifaceList);
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

        /* free the device name */
        if (s_deviceInfoInt[i].devInfo.device.name != NULL){
            usb_free(s_deviceInfoInt[i].devInfo.device.name);
        }
		
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
    }
    usb_free(s_deviceInfoInt);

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
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE

void usbhelper_getClassString(uint8_t class,char** classString)
{

	switch (class){
	case 0x0: *classString = "Vendor Specific"; break;			
	case 0x1: *classString = "Audio"; break;
	case 0x2: *classString = "Communications and CDC Control"; break;
	case 0x3: *classString = "Human Interface Device"; break;
	case 0x5: *classString = "Physical"; break;
	case 0x6: *classString = "Image"; break;
	case 0x7: *classString = "Printer"; break;
	case 0x8: *classString = "Mass Storage"; break;
	case 0x9: *classString = "Hub"; break;
	case 0xA: *classString = "CDC-Data"; break;
	case 0xB: *classString = "Smart Card"; break;
	case 0xD: *classString = "Content Security"; break;
	case 0xE: *classString = "Video"; break;
	case 0xF: *classString = "Personal Healthcare"; break;
	case 0xDC: *classString = "Diagnostic Device"; break;
	case 0xE0: *classString = "Wireless Controller"; break;
	case 0xEF: *classString = "Miscellaneous"; break;
	case 0xFE: *classString = "Application Specific"; break;
	case 0xFF: *classString = "Vendor Specific"; break;
	
	default: *classString = "Unknown"; break;
	}

}

static void usbhelper_debugDisplay(void){
    USBDevInfo* pDevInfo = NULL;
	char* classSrt = NULL;

    int hubs = 0;
    int i = 0,ifaceCount;
	USBIfaceInfo *ifaceInfo;

    /* count the usb hubs that are present */
    for ( i=0; i<s_numOfDevices; ++i){
        if (s_deviceInfoInt[i].usbDevInfo.devClass == 0x9)
        ++hubs;
    }
    USBH_INFO(("Total number of hubs:%d",hubs)); 
	USBH_INFO(("Total number of devices connected(not including hubs):%d",  s_numOfDevices - hubs));

    for (i=0; i<s_numOfDevices; ++i){
        pDevInfo = &(s_deviceInfoInt[i].usbDevInfo);
		usbhelper_getClassString(pDevInfo->devClass,&classSrt);
		switch (pDevInfo->devClass){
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

        USBH_INFO(("Device Info: device[%d]%s: name[%s] devClass[0x%2x:%s] devSubClass[0x%2x] devProtocol[0x%2x] vendorID[0x%4x] productID[0x%4x]",
        i, (pDevInfo->devClass==0x9 ? "(Hub)" : ""), pDevInfo->device.name, pDevInfo->devClass, classSrt, \
        pDevInfo->devSubClass, pDevInfo->devProtocol, pDevInfo->vendorID, pDevInfo->productID));
        USBH_INFO(("    flags[0x%8x] features[0x%8x] busSpeed[0x%2x] serialNumber[%s] device.length[%d]",
        pDevInfo->flags, pDevInfo->features, pDevInfo->busSpeed, pDevInfo->serialNumber, pDevInfo->device.length));
		USBH_INFO(("    numConfigs[%d] activeConfigNum[%d] numIfaces[%d] ",pDevInfo->numConfigs, pDevInfo->activeConfigNum, pDevInfo->numIfaces));		

		if (s_deviceInfoInt[i].usbDevInfo.devClass != 0x9){
	        for (ifaceCount=0; ifaceCount<s_deviceInfoInt[i].usbDevInfo.numIfaces; ++ifaceCount){
				ifaceInfo = &(s_deviceInfoInt[i].usbDevInfo.ifaceList[ifaceCount]);
				classSrt = NULL;
				usbhelper_getClassString(ifaceInfo->ifaceClass,&classSrt);
				USBH_INFO(("Interface Info: index[%d] InterfaceNumber[%d] InterfaceName[%s] InterfaceClass[0x%2x:%s] InterfaceSubClass[0x%2x] InterfaceProtocol[0x%2x]",
				ifaceCount,ifaceInfo->ifaceNum,ifaceInfo->device.name,ifaceInfo->ifaceClass,classSrt,ifaceInfo->ifaceSubClass,ifaceInfo->ifaceProtocol));
	        }
		}
    }
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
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
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */


/**
*   @brief checks if the device index is a valid device index or not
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

/**
*   @brief checks if the interface index is a valid interface index or not
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE

int usb_validate_interface_index(int ifaceIndex)
{
    int res = -1;

    do
    {
        E_CND_BREAK(((ifaceIndex < 0) || (ifaceIndex >= usb_get_num_interfaces()) || (!s_isUsbHelperInitialised)));
		
        usbhelper_debugDisplay();
        res = 0;
		
    }while(0);

    return res;
}
#endif /*  #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

#endif /* #ifdef USB_HELPER_DEBUG */


#ifdef SKIP_USB_EVENT
static int check_vendor_product_id(uint32_t VendorId,uint32_t ProductId)
{
	uint32_t VendorIdList[]={WIFI_RCU_VENDOR_ID};
	uint32_t ProductIdList[]={WIFI_RCU_PRODUCT_ID};
	
	uint32_t VendorListCount,ProductListCount;
	int res = -1;

	VendorListCount = sizeof(VendorIdList)/sizeof(VendorIdList[0]);
	ProductListCount = sizeof(ProductIdList)/sizeof(ProductIdList[0]);

	if(VendorListCount == ProductListCount)
	{
		uint32_t i;
		for(i =0 ;i < VendorListCount ;i++)
		{
			if( (VendorId == VendorIdList[i]) && (ProductId == ProductIdList[i]))
			{
				USBH_INFO(("Vendor and Product ID's are matched\n"));
				res = 1;
				break;
			}
		}
	}
	else
	{
		USBH_INFO(("Vendor List And Product List are not in Sync please check Helper_config.mk\n"));		
	}
return res;	
}
#endif

#ifdef SKIP_HELPER_USB_DEVICE_UNBIND_OPERATION
static int validate_vendor_product_id(uint32_t VendorId,uint32_t ProductId)
{
         uint32_t VendorList[]={SKIP_UNBIND_USB_DEV_VENDOR_ID};
	  uint32_t ProductList[]={SKIP_UNBIND_USB_DEV_PRODUCT_ID};
	  uint32_t VendorCount,ProductCount;

	  int result = -1;
	  
	  VendorCount = sizeof(VendorList)/sizeof(VendorList[0]);
	  ProductCount = sizeof(ProductList)/sizeof(ProductList[0]);

	  if(VendorCount == ProductCount)
	  {
		uint32_t i;
		for(i =0 ;i < VendorCount ;i++)
		{
		    
			if( (VendorId == VendorList[i]) && (ProductId == ProductList[i]))
			{
			          
				USBH_INFO(("Vendor and Product ID's are matched\n"));
				result = 1;
				break;
			}
		}
	  }
	else
	{
		USBH_INFO(("SKIP_UNBIND_USB_DEV_VENDOR_ID List And SKIP_UNBIND_USB_DEV_PRODUCT_ID List are not in Sync please check Helper_config.mk\n"));		
	}
	return result;
}
#endif
/*This function is never used. It is commented out to avoid compiler warning*/
#if 0
/**
*   @brief converts a string stored in hex to an integer
*   @param buf - string containing the hexadecimal number
*   @return returns the integer value of the hex string
*   
*   @example if buf contains "1024", then this function returns 4132
*/
static int hexstring_to_int(char const *buf)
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
*   @brief function to get the power of a number
*/
static int powi(int number, int exponent)
{
    int i, product = 1;
    for (i = 0; i < exponent; i++) {
        product *= number;
	}
    return product;
}
#endif

#endif /* USB_SUPPORTED */

#ifdef __cplusplus
};
#endif

