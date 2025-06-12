#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "nds/xusb.h"
#include "usb_helper_ex.h"

#ifdef __cplusplus
extern "C"
{
#endif


#define PROC_USB_DEV_PATH "/proc/bus/usb/devices"

/**
*	@brief Bit in the port status to check if device is connected or not
*/
#define STATUS_BIT_PORT_CONNECTION 			0x0001  

/**
*	@brief Bit in the port status to check if port is enabled or not
*/
#define STATUS_BIT_PORT_ENABLED				0x0002

/**
*	@brief 	Bit in the port status to check if device connected to the port is suspended or not
*/
#define STATUS_BIT_PORT_DEVICE_SUSPENDED	0x0004

/**
*	@brief 	Bit in the port status to check if there is over current in the port
*/
#define STATUS_BIT_PORT_OVER_CURRENT		0x0008

/**
*	@brief Bit in the device status to check if the device is self powered or bus powered
*/
#define STATUS_BIT_DEVICE_SELF_POWERED		0x01


/**
*	@brief represents the space
*/
#define ASCII_SPACE	32


/**
*	@brief length of the usb string descriptor header	
*/
#define USB_STRING_DESC_HEADER_LENGTH 2

/**
	@brief macro to value of usb class hub
*/
#define USB_CLASS_HUB	9

static void parse_proc_usb_tags(char *procUsbBuf,int length,long *tags);
static int usb_get_descriptor_value(libusb_device_handle *handle,uint16_t languageID,int descriptorIndex,XUSBUnicodeString *stringDescriptor);
static uint16_t usb_get_default_language_id(libusb_device_handle *handle);
static uint32_t usb_get_device_status(int index);
static int validateLanguageId(const DeviceName *const device,int languageID);

extern USB_DEVICE_INFO_INT *s_deviceInfoInt;


/**
	@brief This variable is an array of type ProcUSBTagInfo storing the values of the topology tags 
		   which we are interested in parsing.
*/

static ProcUSBTagInfo proc_usb_tag_names[] = {
	{.id = USB_DEV_BUS_NO, 		.tag = "Bus="},
	{.id = USB_DEV_LEVEL_NO, 	.tag = "Lev="},
	{.id = USB_DEV_PARENT_ID, 	.tag = "Prnt="},
	{.id = USB_DEV_PORT_NO, 	.tag = "Port="},
	{.id = USB_DEV_DEVICE_NO, 	.tag = "Dev#="},
};


/**
*	@brief stores the address of the topology tag values 
*/
static long proc_usb_tags[USB_DEV_MAX_TAGS];

/**
*	@brief parses the usb device topology information
*
*	@param[in] procUsbBuf - buffer storing the topology information
*	@param[in] length - length of the buffer
*	@param[out] tags - out parameter in which the address of the topology tag values are stored
*
*	Example:
*	If the topology buffer has
*	Bus=02
*
*	then 'tags[USB_DEV_BUS_NO]' will store the address in the procUsbBuf parameter which points to "02"	
*
*	Other functions which want to get the value of USB_DEV_BUS_NO has to do the following
*	char *data = (char *)tags[USB_DEV_BUS_NO]
*/
static void parse_proc_usb_tags(char *procUsbBuf,int length,long *tags)
{
	int noOfTags =  sizeof(proc_usb_tag_names) / sizeof(proc_usb_tag_names[0]);
	int bufIndex;
	int i;
	char *ptr;
	
	/* first run through the buffer and replace spaces with new line, so that it becomes easy to parse*/
	bufIndex = 0;
	while(bufIndex < length)
	{
		//printf("buf[%d] = %d",
		if(procUsbBuf[bufIndex] == 32)
		{
			/* check if the next character is space or not */
			if(procUsbBuf[bufIndex - 1] != '=')
			{
				procUsbBuf[bufIndex] = 0;
			}
			else
			{
				procUsbBuf[bufIndex] = '0';

				if(procUsbBuf[bufIndex + 1] == ASCII_SPACE)
					procUsbBuf[bufIndex + 1] = '0';
				bufIndex++;
			}
		}

		bufIndex++;
	}

	
	bufIndex = 0;

	while(bufIndex < length)
	{
		for(i = 0; i < noOfTags; i++)
		{
			if(!strncmp(procUsbBuf + bufIndex, proc_usb_tag_names[i].tag,strlen(proc_usb_tag_names[i].tag)))
			{
				ptr = procUsbBuf + bufIndex;
				tags[proc_usb_tag_names[i].id] = (long) ptr + (strlen(proc_usb_tag_names[i].tag));
				break;
			}
		}

		bufIndex += strlen(procUsbBuf + bufIndex) + 1;
	}
}

/**
*	@brief extracts the usb device topology from the usbfs file - /proc/bus/usb/devices
*
*	Topology information record in the file starts with 'T'.
*
*	This function parses this line to get the parent name, level and  port number of the usb device.
*	This information is stored in the internal structure XUSBExtraDeviceInfo of USB_DEVICE_INFO_INT for each of the usb device 
*	in the device list.
*
*	This function is called by xusb_get_num_devices.
*
*	@sa xusb_get_num_devices
*
*	@return returns 0 on successful parsing
*			returns -1 on some error
*/

int usb_extract_device_topology(void)
{	
	char buf[100];
	char *ptr;
	int deviceIndex;
	int parentIndex;
	DeviceName deviceName;
	char name[255];
	FILE *file;
	int length;
	USBH_ENTER();


	file = fopen(PROC_USB_DEV_PATH,"r");

	if(!file)
	{
		USBH_ERROR(("Error opening %s file",PROC_USB_DEV_PATH));
		return -1;
	}
	
	
	memset(buf,0,sizeof(buf));
	while(fgets(buf,sizeof(buf),file))
	{
		/* check if the line starts with T, if not ignore and continue */
		if(buf[0] != 'T')
		{
			memset(buf,0,sizeof(buf));
			continue;
		}
		
		USBH_INFO(("Topology information found : %s",buf));

		length = strlen(buf) - 1;
		buf[length] = 0;
		
		memset(proc_usb_tags,0,sizeof(proc_usb_tags));

		/* parse the topology information */
		parse_proc_usb_tags(buf + 4, length - 4,proc_usb_tags);

		ptr = (char *)proc_usb_tags[USB_DEV_BUS_NO];

		if(!ptr)
			continue;


		/* construct the device name to get the device index from the device list */
		
		memset(name,0,sizeof(name));
		name[0] = '0';
		usbhelperstrcat(name,ptr);
		usbhelperstrcat(name,"/");

		ptr = (char *)proc_usb_tags[USB_DEV_DEVICE_NO];

		if(!ptr)
			continue;
		
		usbhelperstrcat(name,ptr);
		

		/* get the device index from the device list for the found device */
		deviceName.name = name;
		deviceName.length = strlen(name);
		
		deviceIndex = usbhelper_getDeviceIndexByDeviceName(&deviceName);
		USBH_INFO(("deviceIndex = %d",deviceIndex));
		

		if(deviceIndex != -1)
		{	
			/* store the level number, parentid and portNo */
			s_deviceInfoInt[deviceIndex].extraDevInfo.deviceLevel = atoi((char *)proc_usb_tags[USB_DEV_LEVEL_NO]);
			s_deviceInfoInt[deviceIndex].extraDevInfo.parentId = atoi((char *)proc_usb_tags[USB_DEV_PARENT_ID]);
			s_deviceInfoInt[deviceIndex].extraDevInfo.portNumber = atoi((char *)proc_usb_tags[USB_DEV_PORT_NO]);
			
			
			if(s_deviceInfoInt[deviceIndex].extraDevInfo.parentId != 0)
			{
				/*need to get the index of the parent of this usb device */
				ptr = strstr(name,"/");
				ptr++;

				if(strlen((char *)proc_usb_tags[USB_DEV_PARENT_ID]) == 2)
				{
					*ptr = '0';
					ptr++;
				}

				strcpy(ptr,(char *)proc_usb_tags[USB_DEV_PARENT_ID]);

				USBH_INFO(("Parent Name = [%s] : getting the parent index",name));
				
				parentIndex = usbhelper_getDeviceIndexByDeviceName(&deviceName);
				
				USBH_INFO(("deviceIndex = %d",deviceIndex));
				USBH_INFO(("parentIndex = %d",parentIndex));
				if(parentIndex != -1)
				{
					s_deviceInfoInt[deviceIndex].extraDevInfo.parentId = parentIndex;
				}

				/* 
					clear the XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED flag from the parent node, since it has device 
				   	connected
				*/
				s_deviceInfoInt[parentIndex].extraDevInfo.deviceStatus &= ~(XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED);


				/* clear the device status flag of this device */
				s_deviceInfoInt[deviceIndex].extraDevInfo.deviceStatus = 0;

			}
			
			
			USBH_INFO(("level = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.deviceLevel));
			USBH_INFO(("parentId = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.parentId));
			USBH_INFO(("portNo = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.portNumber));
			USBH_INFO(("deviceStatus = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.deviceStatus));
		}

		memset(buf,0,sizeof(buf));
	}
	
	fclose(file);
	return 0;
}


/**
*	@brief gets the string descriptor value of the usb device. 
*	@param [in] handle - libusb_device_handle object of the usb device
*	@param [in] languageID - language id to get the string descriptor
*	@param[ in] descriptorIndex - index of the string descriptor
*	@param [out] stringDescriptor - string descriptor information is stored in this parameter
*
*	@return returns 0 on success
*			returns -1 on failure
*/
static int usb_get_descriptor_value(libusb_device_handle *handle,uint16_t languageID,int descriptorIndex,XUSBUnicodeString *stringDescriptor)
{
	int res;
	unsigned char descBuf[255];	
	
	USBH_ENTER();

	res = -1;
	do
	{
		stringDescriptor->bufStrLen = 0;
		/* index of the descriptor cannot be zero */
		E_CND_BREAK((!descriptorIndex));

		/* language ID cannot be zero */
		E_CND_BREAK((!languageID));
		
		memset(descBuf,0,sizeof(descBuf));		
		res = libusb_get_string_descriptor(handle, descriptorIndex, languageID, descBuf,sizeof(descBuf));
		
		USBH_INFO(("libusb_get_string_descriptor for descIndex [ %d] returned %d",descriptorIndex,res));

		E_CND_BREAK((res < 0));

		/* check if the descriptor received is string descriptor or not */
		if(descBuf[1] != LIBUSB_DT_STRING)
		{
		
			USBH_INFO(("String descriptor not received"));
			res = -1;
			break;
		}

		if(descBuf[0] > res)
		{
			USBH_INFO(("String descriptor not received correctly"));
			res = -1;
			break;
		}
			
		/**
		*
		*	Structure of the data returned by libusb_get_string_descriptor is
		*	byte 0 - total length (N) of the data
		*	byte 1 - type of the descriptor
		*	byte 2 to (N - 1) - descriptor data
		*/

		/* copy the string descriptor information */
		stringDescriptor->bufStrLen = descBuf[0] - USB_STRING_DESC_HEADER_LENGTH;		
		memcpy(stringDescriptor->buf,&descBuf[2],stringDescriptor->bufStrLen);
		res = 0;

		
	}while(0);

	USBH_EXIT(res);
	return res;
}



/**
*	@brief retrievs the default langauge id of the usb device
*	@param[in] usbDevice - libusb_device object
*
*	This function calls the libusb_get_string_descriptor function to get the langauge id.
*	
*	@return - returns langauge Id on success
*			  return 0 on failure*
*/
static uint16_t usb_get_default_language_id(libusb_device_handle *handle)
{
	int rc;
	uint16_t langId;
	unsigned char langBuf[255];

	langId = 0;

	USBH_ENTER();
	do
	{
		memset(langBuf,0,sizeof(langBuf));
		rc = libusb_get_string_descriptor(handle, 0, 0, langBuf,sizeof(langBuf));
		USBH_INFO(("libusb_get_string_descriptor for descIndex 0 returned %d",rc));
		E_CND_BREAK((rc < 4));

		/* index 2 and 3 stores the first/default langauge id supported by the usb device */
		langId = langBuf[2] | (langBuf[3] << 8);	
		
	}while(0);

	USBH_EXIT(langId);
	return langId;
}

/**
	@brief gets the usb device status 

	ROOT USB HUB: For a root usb hub, if the hub does not have devices connected to it, XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED is set.
			 No call to the libusb_control_transfer function is made for the usb hub.
			 
	USB DEVICE :This function calls the libusb_control_transfer function with  LIBUSB_REQUEST_GET_STATUS to 
	get the status of the device. 
	
	@param[in] devIndex -  index of the usb device in the device list

	@return returns the usb device status with the appropriate XUSB_DEVICE_STATUS* bits set
*/
static uint32_t usb_get_device_status(int devIndex)
{
	int32_t deviceStatus = -1; 
	unsigned short status = 0;
	unsigned short change = 0;
	int res;
	libusb_device_handle *handle = NULL;
	uint8_t bmRequestType;
	int portIndex;
	struct libusb_port_status
	{
		unsigned short status, change;
	}portStatus;

	USBH_ENTER();

	do
	{
		USBH_INFO(("portNumber = %d : parent Id = %d",s_deviceInfoInt[devIndex].extraDevInfo.portNumber,s_deviceInfoInt[devIndex].extraDevInfo.parentId));
		
		/* check if it a root hub or not */
		if(s_deviceInfoInt[devIndex].extraDevInfo.parentId == 0)
		{
			/* 
				For a root hub, set the XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED bit if no devices are connected.
				set the XUSB_DEVICE_STATUS_ACTIVE and XUSB_DEVICE_STATUS_SELF_POWERED bits
			*/
			deviceStatus = 0;
			if(s_deviceInfoInt[devIndex].extraDevInfo.deviceStatus & XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED)				
				deviceStatus |= XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED;
			
			deviceStatus |= XUSB_DEVICE_STATUS_ACTIVE;
			deviceStatus |= XUSB_DEVICE_STATUS_SELF_POWERED;
			break;
		}

		/*
			In order to get the device status of a usb device, the parent hub of this device has to be queried with the appropriate 
			port number.
		*/
		
		res = s_deviceInfoInt[devIndex].extraDevInfo.parentId;	
		bmRequestType = LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_CLASS | LIBUSB_RECIPIENT_OTHER;

		/* need to increment the port Number by 1 */
		portIndex = (s_deviceInfoInt[devIndex].extraDevInfo.portNumber + 1);
		
		/* open the parent hub */
		libusb_open(s_deviceInfoInt[res].libUsbDev, &handle);

		E_CND_BREAK((!handle));
		memset(&portStatus,0,sizeof(portStatus));
		res =  libusb_control_transfer(handle,bmRequestType,LIBUSB_REQUEST_GET_STATUS, 0, portIndex, 
									   (unsigned char *)&portStatus,sizeof(portStatus), 1000);

		USBH_INFO(("libusb_control_transfer returned : %d",res));

		E_CND_BREAK((res < 0));

		status = libusb_le16_to_cpu(portStatus.status);
        change = libusb_le16_to_cpu(portStatus.change);

		USBH_INFO(("status = 0x%x : change = 0x%x",status,change));

		deviceStatus = 0;

		
		/* check if the port is enabled or not*/
		if((status & STATUS_BIT_PORT_ENABLED) && (status &  STATUS_BIT_PORT_CONNECTION))
		{
			deviceStatus |= XUSB_DEVICE_STATUS_ACTIVE;
		}

		/* check if the port is over powered */
		if(status & STATUS_BIT_PORT_OVER_CURRENT)
		{
			deviceStatus |= XUSB_DEVICE_STATUS_ERROR_PORT_OVERCURRENT;
		}
			
		if(s_deviceInfoInt[devIndex].devInfo.class != USB_CLASS_HUB)
		{
			/* 
				If the device is not a hub, check if it is self powered or bus powered.
				To get this information, we need to opent the device, and call the libusb_control_transfer
				with LIBUSB_REQUEST_GET_STATUS.

				Bit 0 of the returned status will tell if it is self powered or bus powered.
				If bit 0 is set it is self powered device
			*/
			
			libusb_close(handle);

			handle = NULL;
			libusb_open(s_deviceInfoInt[devIndex].libUsbDev,&handle);

			E_CND_BREAK((!handle));

			bmRequestType = LIBUSB_ENDPOINT_IN;
			status = 0;
			res =  libusb_control_transfer(handle,bmRequestType,LIBUSB_REQUEST_GET_STATUS, 0, 0, 
									   (unsigned char *)&status,sizeof(status), 1000);
			
			USBH_INFO(("libusb_control_transfer[2] returned : %d : status = %d",res,status));	

			/* check if the port is self powered or externally powered */
			if(status & STATUS_BIT_DEVICE_SELF_POWERED)
			{
				deviceStatus |= XUSB_DEVICE_STATUS_SELF_POWERED;
			}
		}
		
			
	}while(0);

	if(handle)
		libusb_close(handle);
	USBH_EXIT(deviceStatus);
	return deviceStatus;
}

/**
* 	Get the additional information for an attached USB Device by index number.
* 	@param [IN] index - The index number of USB Device whose details have to be returned.
*	@param [in] languageID - language Id to be used to getr the string descriptors
* 	@param [IN/OUT] extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
* 
*	@prerequisites
* 	The name of attached devices is known via a call to xsub_get_num_devices().
*	If the client is interested in string descriptors for a specific language it has to first query the list of 
*	supported LANGID's by calling xusb_get_device_language_ids and check if the languageID is supported or not.
*
* 	If languageID is set to XUSB_DEFAULT_LANGUAGE, this function will use the first language in the list of supported 
*	LANGID's of the device and returns the string descriptors in that language. 
*	The function would set the extraUSBDeviceInfo.languageID to the languageID in which the string descriptors are 
*	returned.
*
*	If the USB device does not support any LANGIDs, the function will ignore the languageID field as the 
*	device does not support string descriptors. 
*
*	If a particular string descriptor is not supported by the device then XUSBUnicodeString.bufStrLen 
*	corresponding to that string descriptor would be set to 0.
*	If the specified device has been disconnected before the call, or is disconnected during the call, 
*	the function shall return -1 with errno set to ENODEV.
*/
int32_t xusb_extra_device_info_by_num(const uint32_t index,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
{
	int32_t res;
	struct libusb_device_descriptor desc;
	libusb_device_handle *handle;
	
	USBH_ENTER();

	do
	{
		res = -1;	
		#ifdef USB_HELPER_DEBUG
			E_CND_BREAK((extraUSBDeviceInfo == NULL));
			res = usb_validate_device_index(index);
			E_CND_BREAK(res);		
		#endif

		handle = NULL;

		/* open the usb device */
		libusb_open(s_deviceInfoInt[index].libUsbDev, &handle);
		if(!handle)
		{
			errno = ENODEV;
			break;
		}
					
		
		/* get the device status of the usb device */
		res = usb_get_device_status(index);

		if(res != -1)
		{
			/* if there is no error getting the device status, then store it */
			s_deviceInfoInt[index].extraDevInfo.deviceStatus = res;
		}

		/* copy the device status in to the extraUSBDeviceInfo object */
		
		extraUSBDeviceInfo->deviceStatus = s_deviceInfoInt[index].extraDevInfo.deviceStatus;

		/*copy the topology information to the extraUSBDeviceInfo object*/
		extraUSBDeviceInfo->deviceLevel = s_deviceInfoInt[index].extraDevInfo.deviceLevel;
		extraUSBDeviceInfo->portNumber = s_deviceInfoInt[index].extraDevInfo.portNumber;
		extraUSBDeviceInfo->parentId = s_deviceInfoInt[index].extraDevInfo.parentId;			

		if(languageID == XUSB_DEFAULT_LANGUAGE)
		{
			/* get the default language id of the usb device */
			extraUSBDeviceInfo->languageID = usb_get_default_language_id(handle);
		}
		else
		{
			#ifdef USB_HELPER_DEBUG
				/*  validate the language id */
				if(validateLanguageId(&s_deviceInfoInt[index].devInfo.device,languageID) == -1)
				{
					USBH_INFO(("Invalid languageID specified : please specify one of the language Ids returned by the \n xusb_get_device_language_ids function.. Asserting the applicaiton"));
					DEBUG_ASSERT();
				}
			#endif
			extraUSBDeviceInfo->languageID = languageID;
		}
		
		USBH_INFO(("language id = 0x%x",extraUSBDeviceInfo->languageID));
		
		/* get the device decriptor information */
		memset(&desc,0,sizeof(desc));
		res = libusb_get_device_descriptor(s_deviceInfoInt[index].libUsbDev, &desc);
    	E_CND_BREAK(res != 0);
		
		
		/* get string desriptor of serial number of the usb device*/
		res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iSerialNumber,&extraUSBDeviceInfo->uSerialNumber);
		
		/* get string desriptor of manufacturer of the usb device*/
		res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iManufacturer,&extraUSBDeviceInfo->uManufacturer);
		
		/* get string desriptor of product of the usb device*/
		res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iProduct,&extraUSBDeviceInfo->uProduct);

		res = 0;		
	}while(0);

	if(handle)
		libusb_close(handle);
	
	USBH_EXIT(res);
	return res;
}

/**
*	Get the additional information for an attached USB Device by device name
* 	@param [in] device - Pointer to the name of the USB Device whose details have to be returned.
*	@param [in] languageID - language Id to be used to getr the string descriptors
* 	@param [in/out] - extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
*  
*	If the client is interested in string descriptors for a specific language it has to first query the list of 
*	supported LANGID's by calling xusb_get_device_language_ids and check if the languageID is supported or not.
*
* 	If languageID is set to XUSB_DEFAULT_LANGUAGE, this function will use the first language in the list of supported 
*	LANGID's of the device and returns the string descriptors in that language. 
*	The function would set the extraUSBDeviceInfo.languageID to the languageID in which the string descriptors are 
*	returned.
*
*	If the USB device does not support any LANGIDs, the function will ignore the languageID field as the 
*	device does not support string descriptors. 
*
*	If a particular string descriptor is not supported by the device then XUSBUnicodeString.bufStrLen 
*	corresponding to that string descriptor would be set to 0.
*	If the specified device has been disconnected before the call, or is disconnected during the call, 
*	the function shall return -1 with errno set to ENODEV.
*/
int32_t xusb_extra_device_info_by_name(const DeviceName * const device,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
{
	int32_t res = -1;

	USBH_ENTER();

	res = xusb_extra_device_info_by_num(usbhelper_getDeviceIndexByDeviceName(device),languageID,extraUSBDeviceInfo);
	
	USBH_EXIT(res);
	return res;
}
                                      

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
				                       uint8_t * const numLanguageIDsAvailable)
{
	int32_t res = -1;
	unsigned char langBuf[255];
	libusb_device_handle *handle = NULL;
	int devIndex;
	int noOfLanguagesSupported = 0;
	uint16_t *langIds;
	USBH_ENTER();
	do		
	{
		devIndex = usbhelper_getDeviceIndexByDeviceName(device);
		#ifdef USB_HELPER_DEBUG
			res = usb_validate_device_index(devIndex);
			E_CND_BREAK(res);		
		#endif 
		
		handle = NULL;
		libusb_open(s_deviceInfoInt[devIndex].libUsbDev, &handle);

		if(!handle)
		{
			errno = ENODEV;
			break;
		}
		
		memset(langBuf,0,sizeof(langBuf));
		res = libusb_get_string_descriptor(handle, 0, 0, langBuf,sizeof(langBuf));
		USBH_INFO(("libusb_get_string_descriptor returned %d",res));
		
		E_CND_BREAK((res < 4));

		noOfLanguagesSupported = (langBuf[0] - 2) / 2;

		USBH_INFO(("noOfLanguagesSupported = %d",noOfLanguagesSupported));
		if(noOfLanguagesSupported == 0)
		{
			*numLanguageIDsAvailable = 0;
			res = 0;
			break;
		}

		USBH_INFO(("numlanguageIDs = %d",numlanguageIDs));
		
		res = 0;
		if(numlanguageIDs >= noOfLanguagesSupported)
		{			
			numlanguageIDs = noOfLanguagesSupported;
		}
		else
		{
			res = -1;
			errno = EOVERFLOW;
		}
		

		/* reusing the devIndex variable, semantic meaning does not apply */
		devIndex = 2;
		USBH_INFO(("numlanguageIDs = %d",numlanguageIDs));
		langIds = languageIDs;
		while(numlanguageIDs)
		{
			*langIds = langBuf[devIndex] | (langBuf[devIndex + 1] << 8);
			devIndex += 2;
			langIds++;
			numlanguageIDs--;
		}

		*numLanguageIDsAvailable = noOfLanguagesSupported;

		USBH_INFO(("noOfLanguagesSupported = %d",noOfLanguagesSupported));
		
	}while(0);

	if(handle)
		libusb_close(handle);
	
	USBH_EXIT(res);
	return res;
}

/**
*	@brief checks whether the usb device supports the language specified language id.
*
*	This function calls the xusb_get_device_language_ids function to get the supported languages by 
*	the device and compares the returned language ids with the languageID parameter 
*	
*	@param [in] device - name of the usb device
*	@param [in] languageID - id of the language to be checked
*	
*	@return returns -1 if the language is not supported by the usb device,
*			return 0 if it is supported by the usb device
*/
static int validateLanguageId(const DeviceName *const device,int languageID)
{
	int res;
	uint16_t langIds[10];
	int noOfLangReturned;
	int i;

	USBH_ENTER();
	memset(langIds,0,sizeof(langIds));
	noOfLangReturned = 0;

	/* get the supported language ids of the usb device */
	
	res = xusb_get_device_language_ids(device,langIds,10,&noOfLangReturned);

	if(res == -1)
		return -1;

	res = -1;
	USBH_INFO(("No Of languages supported by the device = %d",noOfLangReturned));

	/* check if the language id is supported or not */
	for(i = 0; i < noOfLangReturned; i++)
	{
		if(languageID == langIds[i])
		{
			USBH_INFO(("languageId 0x%x is supported by the device",languageID));
			res = 0;
			break;
		}
	}

	USBH_EXIT(res);
	return res;
}
#ifdef __cplusplus
};
#endif

