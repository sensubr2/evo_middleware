#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "nds/xusb.h"
#include "usb_helper_ex.h"
#include "usb_config.h"
#ifdef __cplusplus
extern "C"
{
#endif


#define PROC_USB_DEV_PATH "/proc/bus/usb/devices"

/**
*   @brief Bit in the port status to check if device is connected or not
*/
#define STATUS_BIT_PORT_CONNECTION          0x0001  

/**
*   @brief Bit in the port status to check if port is enabled or not
*/
#define STATUS_BIT_PORT_ENABLED             0x0002

/**
*   @brief  Bit in the port status to check if device connected to the port is suspended or not
*/
#define STATUS_BIT_PORT_DEVICE_SUSPENDED    0x0004

/**
*   @brief  Bit in the port status to check if there is over current in the port
*/
#define STATUS_BIT_PORT_OVER_CURRENT        0x0008

/**
*   @brief Bit in the device status to check if the device is self powered or bus powered
*/
#define STATUS_BIT_DEVICE_SELF_POWERED      0x01


/**
*   @brief represents the space
*/
#define ASCII_SPACE 32


/**
*   @brief length of the usb string descriptor header   
*/
#define USB_STRING_DESC_HEADER_LENGTH 2

/**
    @brief macro to value of usb class hub
*/
#define USB_CLASS_HUB   9

#ifdef USB_TOPOLOGY_FROM_USBFS
static void parse_proc_usb_tags(char *procUsbBuf,int length,long *tags);
#endif /*USB_TOPOLOGY_FROM_USBFS*/
static int usb_get_descriptor_value(libusb_device_handle *handle,uint16_t languageID,int descriptorIndex,XUSBUnicodeString *stringDescriptor);
static uint16_t usb_get_default_language_id(libusb_device_handle *handle);
static uint32_t usb_get_device_status(int index);
#ifdef USB_HELPER_DEBUG
static int validateLanguageId(const DeviceName *const device,int languageID);
#endif
static int usb_get_bulk_endpoints(struct libusb_device *dev,uint8_t *msgEndPoint, uint8_t *responseEndPoint);
static void ascii_to_hex(const uint8_t * source,  uint8_t * dest);

#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int usb_unbind_interface(uint8_t devNum, uint8_t ifaceNum);
extern int usb_unbind_interface(uint8_t devNum, uint8_t ifaceNum);
extern 	int32_t usb_get_num_interfaces(void);
int32_t usb_device_num_from_interface(uint32_t  interfaceNum);
USBIfaceInfo * usb_interface_from_interface_num(uint32_t interfaceNum);
int usbhelper_getIfaceIndexByIfaceName(const DeviceName * const ifaceName);
void usbhelper_getClassString(uint8_t class,char** classString);
int usb_validate_interface_index(int ifaceIndex);
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int usb_unbind_interface(libusb_device_handle *devHandle);
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

extern USB_DEVICE_INFO_INT *s_deviceInfoInt;
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
extern unsigned int s_numOfDevices;
#endif



#ifdef USB_TOPOLOGY_FROM_USBFS
/**
    @brief This variable is an array of type ProcUSBTagInfo storing the values of the topology tags 
           which we are interested in parsing.
*/

static ProcUSBTagInfo proc_usb_tag_names[] = {
    {.id = USB_DEV_BUS_NO,      .tag = "Bus="},
    {.id = USB_DEV_LEVEL_NO,    .tag = "Lev="},
    {.id = USB_DEV_PARENT_ID,   .tag = "Prnt="},
    {.id = USB_DEV_PORT_NO,     .tag = "Port="},
    {.id = USB_DEV_DEVICE_NO,   .tag = "Dev#="},
};
#endif /*USB_TOPOLOGY_FROM_USBFS*/



/**
*   @brief 
*/

static usbModeSwitchData usbModeSwitchList[] = {
   
    #ifdef HUAWEI_EC152_USB_MODEM
    {
        .defaultVendorId = 0x12d1,
        .defaultProductId = 0x1446,
        .targerVendorId = 0x12d1,
        .targetProductId = 0x1001,
        .messageContent = "55534243000000000000000000000011060000000000000000000000000000"
    },
    #endif /* HUAWEI_EC152_USB_MODEM */
	#ifdef HUAWEI_EC156_USB_MODEM
    {
        .defaultVendorId = 0x12d1,
        .defaultProductId = 0x1505,
        .targerVendorId = 0x12d1,
        .targetProductId = 0x140b,
        .messageContent = "55534243000000000000000000000011060000000000000000000000000000"
    },
    #endif /* HUAWEI_EC156_USB_MODEM */
	#ifdef RELIANCE_3G_USB_MODEM
    {
        .defaultVendorId = 0x19d2,
        .defaultProductId = 0x0154,
        .targerVendorId = 0x19d2,
        .targetProductId = 0x0117,
        .messageContent = "55534243123456782000000080000c85010101180101010101000000000000"
    },
    #endif /* RELIANCE_3G_USB_MODEM */
	#ifdef TATA_PHOTON_ZTE_USB_MODEM
    {
        .defaultVendorId = 0x19d2,
        .defaultProductId = 0xfff5,
        .targerVendorId = 0x19d2,
        .targetProductId = 0xfff1,
        .messageContent = "5553424312345678c00000008000069f030000000000000000000000000000"
    },
   #endif /* TATA_PHOTON_ZTE_USB_MODEM */
 	#ifdef VODAFONE_ZTE_K4201I_USB_MODEM
    {
        .defaultVendorId = 0x19d2,
        .defaultProductId = 0x1237,
        .targerVendorId = 0x19d2,
        .targetProductId = 0x0017,
        .messageContent = "5553424312345679000000000000061b000000020000000000000000000000"
    }
   #endif /* VODAFONE_ZTE_K4201I_USB_MODEM */

};

#ifdef USB_TOPOLOGY_FROM_SYSFS

#define SYS_PATH "/sys/bus/usb/devices"
#define SYS_BUS_NUM "busnum"
#define SYS_DEV_ADDR "devnum"


void usb_fill_extra_dev_info(int busNum, int deviceAddr, int levelNum, int parentId, int portNumber);
int usb_extract_subdev_topology(char *path,int busNum,int deviceAddr,int parentId,int levelNum,int portNum);  
int get_val_from_sysfs(char *path);



void usb_fill_extra_dev_info(int busNum, int deviceAddr, int levelNum, int parentId, int portNumber)
{
	char temp[255];
	char name[255];
	DeviceName deviceName;
	int parentIndex = -1;
	int deviceIndex = -1;
	char *ptr;
	
	memset(temp,0,sizeof(temp));
	snprintf(temp,USBHELPER_MAX_PATH_SIZE,"%03d/%03d",busNum,deviceAddr);
	strncpy(name,temp,USBHELPER_MAX_PATH_SIZE);
	name[USBHELPER_MAX_PATH_SIZE-1]='\0';
						
	/* get the device index from the device list for the found device */
	deviceName.name = name;
	deviceName.length = strlen(name);			
	deviceIndex = usbhelper_getDeviceIndexByDeviceName(&deviceName);
	USBH_INFO(("deviceIndex = %d",deviceIndex));
	if(deviceIndex != -1)
	{   
		/* store the level number, parentid and portNo */
		s_deviceInfoInt[deviceIndex].extraDevInfo.deviceLevel = levelNum;
		s_deviceInfoInt[deviceIndex].extraDevInfo.parentId = parentId;
		s_deviceInfoInt[deviceIndex].extraDevInfo.portNumber = portNumber;
						
		if(s_deviceInfoInt[deviceIndex].extraDevInfo.parentId != 0)
		{
			/*need to get the index of the parent of this usb device */
				ptr = strstr(name,"/");
				ptr++;
				snprintf(temp,USBHELPER_MAX_PATH_SIZE,"%03d",parentId);
				if(strlen(temp) == 2)
				{
					*ptr = '0';
					ptr++;
				}

				strcpy(ptr,temp);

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
			s_deviceInfoInt[parentIndex].extraDevInfo.deviceStatus &= ~((uint32_t) XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED);

			/* clear the device status flag of this device */
			s_deviceInfoInt[deviceIndex].extraDevInfo.deviceStatus = 0;

		}
		USBH_INFO(("level = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.deviceLevel));
		USBH_INFO(("parentId = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.parentId));
		USBH_INFO(("portNo = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.portNumber));
		USBH_INFO(("deviceStatus = %d",s_deviceInfoInt[deviceIndex].extraDevInfo.deviceStatus));
	}

}

int get_val_from_sysfs(char *path)
{
	char buf[255];
	int fd,len;
	fd = open(path,O_RDONLY);
	if(fd<0)
	{
		USBH_ERROR(("Error opening the file : %s,errno = %d ,%s\n",path,errno,strerror(errno)));
		return -1;
	}
	
	len=read(fd,buf,sizeof(buf));

	if(len<0)
	{
		USBH_ERROR(("error reading file : %s,errno = %d ,%s\n",path,errno,strerror(errno)));
		close(fd);
		return -1;
	}
	close(fd);
	return (atoi(buf));
}

int usb_extract_subdev_topology(char *path,int busNum,int deviceAddr,int parentId,int levelNum,int portNum)
{
	DIR *dir_sub;
	struct dirent  *entry_sub;
	char path_sub[255];
	char *ptr;
	int temp;
	temp = levelNum;
	temp = temp+1;
	parentId=deviceAddr;	
	dir_sub = opendir(path);
			if (dir_sub == NULL) 
			{
				USBH_ERROR(("error opening dir : %s,errno = %d ,%s\n",path,errno,strerror(errno)));
				return -1;
			}
			while ((entry_sub = readdir(dir_sub))!= NULL) 
			{
				if ((strcmp(entry_sub->d_name, ".") == 0) || (strcmp(entry_sub->d_name, "..") == 0))
				{
					continue;
				}
				snprintf(path_sub,USBHELPER_MAX_PATH_SIZE,"%d-",busNum);
				if(strstr(entry_sub->d_name,path_sub))
				{
					if (strstr(entry_sub->d_name,":") == NULL)
					{

						if(strstr(entry_sub->d_name,"."))
						{
							ptr = entry_sub->d_name + 4;
						}
						else
						{
							ptr = entry_sub->d_name + 2;
						}
						
						portNum = atoi(ptr) - 1;
						snprintf(path_sub,USBHELPER_MAX_PATH_SIZE,"%s/%s/%s",path,entry_sub->d_name,SYS_BUS_NUM);
						busNum = get_val_from_sysfs(path_sub);
						if(busNum != -1)
						{
							snprintf(path_sub,USBHELPER_MAX_PATH_SIZE,"%s/%s/%s",path,entry_sub->d_name,SYS_DEV_ADDR);
							deviceAddr = get_val_from_sysfs(path_sub);
							if(deviceAddr != -1) 
							{
								levelNum = temp;
								usb_fill_extra_dev_info(busNum,deviceAddr,levelNum,parentId,portNum);	
								snprintf(path_sub,USBHELPER_MAX_PATH_SIZE,"%s/%s",path,entry_sub->d_name);
								usb_extract_subdev_topology(path_sub,busNum,deviceAddr,parentId,levelNum,portNum);
							}
						}
					}
				}
					
			}

	closedir(dir_sub);
	return 0;
}

/**
*   @brief extracts the usb device topology from the sysfs filesystem - /sys/bus/usb/devices
*
*   Topology information record is in various files under sysfs .
*
*   This function reads these files to get the parent name, level and  port number of the usb device.
*   This information is stored in the internal structure XUSBExtraDeviceInfo of USB_DEVICE_INFO_INT for each of the usb device 
*   in the device list.
*
*   This function is called by xusb_get_num_devices.
*
*   @sa xusb_get_num_devices
*
*   @return returns 0 on successful parsing
*           returns -1 on some error
*/

int usb_extract_device_topology_from_sysfs(void)
{   
    
	DIR *dir;
	struct dirent *entry;
	int levelNum;
	int portNum;
	int busNum;
    int deviceAddr;
    int parentId;
	int res;
	char path[255];
    USBH_ENTER();


    dir = opendir(SYS_PATH);
	if (dir == NULL) 
	{
		USBH_ERROR(("Error opening %s file",SYS_PATH));
        return -1;
	}

	while ((entry = readdir(dir))!= NULL) 
	{
		if ((strcmp(entry->d_name, ".") == 0) || (strcmp(entry->d_name, "..") == 0))
		{
			continue;
		}

		if(!strncmp(entry->d_name,"usb",3))
		{
			parentId=0;
	 		levelNum=0;
			portNum=0;
			snprintf(path,USBHELPER_MAX_PATH_SIZE,"%s/%s/%s",SYS_PATH,entry->d_name,SYS_BUS_NUM);
			busNum = get_val_from_sysfs(path);
			if(busNum != -1)
			{
				snprintf(path,USBHELPER_MAX_PATH_SIZE,"%s/%s/%s",SYS_PATH,entry->d_name,SYS_DEV_ADDR);
				deviceAddr = get_val_from_sysfs(path);
				if(deviceAddr != -1) 
				{				
					usb_fill_extra_dev_info(busNum,deviceAddr,levelNum,parentId,portNum);								
					snprintf(path,USBHELPER_MAX_PATH_SIZE,"%s/%s",SYS_PATH,entry->d_name);
					res = usb_extract_subdev_topology(path,busNum,deviceAddr,parentId,levelNum,portNum);
					if(res < 0)
					{
						closedir(dir);
						return -1;
					}
				}
			}
		}
	}
	closedir(dir);
	return 0;
}

#else /*USB_TOPOLOGY_FROM_SYSFS*/
int usb_extract_device_topology_from_sysfs(void)
{  
	USBH_ERROR(("USB_TOPOLOGY_FROM_SYSFS is not defined"));
    return -1;
}
#endif /*USB_TOPOLOGY_FROM_SYSFS*/

#ifdef USB_TOPOLOGY_FROM_USBFS
/**
*   @brief stores the address of the topology tag values 
*/
static long proc_usb_tags[USB_DEV_MAX_TAGS];

/**
*   @brief parses the usb device topology information
*
*   @param[in] procUsbBuf - buffer storing the topology information
*   @param[in] length - length of the buffer
*   @param[out] tags - out parameter in which the address of the topology tag values are stored
*
*   Example:
*   If the topology buffer has
*   Bus=02
*
*   then 'tags[USB_DEV_BUS_NO]' will store the address in the procUsbBuf parameter which points to "02" 
*
*   Other functions which want to get the value of USB_DEV_BUS_NO has to do the following
*   char *data = (char *)tags[USB_DEV_BUS_NO]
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
        /*printf("buf[%d] = %d",*/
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

                if(procUsbBuf[bufIndex + 1] == ASCII_SPACE) {
                    procUsbBuf[bufIndex + 1] = '0';
				}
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
                tags[proc_usb_tag_names[i].id] = (long) (ptr + (strlen(proc_usb_tag_names[i].tag)));
                break;
            }
        }

        bufIndex += strlen(procUsbBuf + bufIndex) + 1;
    }
}

/**
*   @brief extracts the usb device topology from the usbfs file - /proc/bus/usb/devices
*
*   Topology information record in the file starts with 'T'.
*
*   This function parses this line to get the parent name, level and  port number of the usb device.
*   This information is stored in the internal structure XUSBExtraDeviceInfo of USB_DEVICE_INFO_INT for each of the usb device 
*   in the device list.
*
*   This function is called by xusb_get_num_devices.
*
*   @sa xusb_get_num_devices
*
*   @return returns 0 on successful parsing
*           returns -1 on some error
*/

int usb_extract_device_topology(void)
{   
    char buf[100];
    char *ptr;
    int deviceIndex;
    int parentIndex;
    DeviceName deviceName;
    char name[255];
	char temp[255];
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
        if(buf[0] == 'T')
        {
        
			USBH_INFO(("Topology information found : %s",buf));

			length = strlen(buf) - 1;
			buf[length] = 0;
			
			memset(proc_usb_tags,0,sizeof(proc_usb_tags));

			/* parse the topology information */
			parse_proc_usb_tags(buf + 4, length - 4,proc_usb_tags);

			ptr = (char *)(proc_usb_tags[USB_DEV_BUS_NO]);

			if(ptr) {
			

				/* construct the device name to get the device index from the device list */
				
				memset(name,0,sizeof(name));
				name[0] = '0';
				
				/*MSCQ1480468 - Removing klocwork critical warnings in USB helper*/
				memset(temp,0,sizeof(temp));
				snprintf(temp,USBHELPER_MAX_PATH_SIZE,"%s%s",name,ptr);
				strncpy(name,temp,USBHELPER_MAX_PATH_SIZE);
				name[USBHELPER_MAX_PATH_SIZE-1]='\0';
				memset(temp,0,sizeof(temp));
				snprintf(temp,USBHELPER_MAX_PATH_SIZE,"%s/",name);
				strncpy(name,temp,USBHELPER_MAX_PATH_SIZE);
				name[USBHELPER_MAX_PATH_SIZE-1]='\0';
				
				ptr = (char *)proc_usb_tags[USB_DEV_DEVICE_NO];

				if(ptr) {
			
					memset(temp,0,sizeof(temp));
					snprintf(temp,USBHELPER_MAX_PATH_SIZE,"%s%s",name,ptr);
					strncpy(name,temp,USBHELPER_MAX_PATH_SIZE);
					name[USBHELPER_MAX_PATH_SIZE-1]='\0';
					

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
							s_deviceInfoInt[parentIndex].extraDevInfo.deviceStatus &= ~((uint32_t) XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED);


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
			}
		}
	}
	fclose(file);
	return 0;
}
#else /*USB_TOPOLOGY_FROM_USBFS*/
int usb_extract_device_topology(void)
{  
	USBH_ERROR(("USB_TOPOLOGY_FROM_USBFS is not defined"));
    return -1;
}
#endif /*USB_TOPOLOGY_FROM_USBFS*/

/**
*   @brief gets the string descriptor value of the usb device. 
*   @param [in] handle - libusb_device_handle object of the usb device
*   @param [in] languageID - language id to get the string descriptor
*   @param[ in] descriptorIndex - index of the string descriptor
*   @param [out] stringDescriptor - string descriptor information is stored in this parameter
*
*   @return returns 0 on success
*           returns -1 on failure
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
        *   Structure of the data returned by libusb_get_string_descriptor is
        *   byte 0 - total length (N) of the data
        *   byte 1 - type of the descriptor
        *   byte 2 to (N - 1) - descriptor data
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
*   @brief retrievs the default langauge id of the usb device
*   @param[in] usbDevice - libusb_device object
*
*   This function calls the libusb_get_string_descriptor function to get the langauge id.
*   
*   @return - returns langauge Id on success
*             return 0 on failure*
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
        langId = (uint16_t)((uint16_t)(langBuf[2]) | (uint16_t) (((uint16_t)langBuf[3]) << 8));    
        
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
    uint32_t deviceStatus = 0; 
    unsigned short status = 0;
    unsigned short change = 0;
    int res;
    libusb_device_handle *handle = NULL;
    uint8_t bmRequestType;
    int portIndex;
    struct libusb_port_status
    {
        unsigned short Status, Change;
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
            if(((uint32_t)( s_deviceInfoInt[devIndex].extraDevInfo.deviceStatus)) & ((uint32_t) (XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED))) {      	deviceStatus |= (uint32_t) XUSB_DEVICE_STATUS_NO_DEVICE_CONNECTED;
            }
			deviceStatus |= ((uint32_t) (XUSB_DEVICE_STATUS_ACTIVE));
			deviceStatus |= ((uint32_t) (XUSB_DEVICE_STATUS_SELF_POWERED));
            break;
        }

        /*
            In order to get the device status of a usb device, the parent hub of this device has to be queried with the appropriate 
            port number.
        */
        
        res = s_deviceInfoInt[devIndex].extraDevInfo.parentId;  
        bmRequestType = (uint8_t) (((uint8_t)(LIBUSB_ENDPOINT_IN)) | ((uint8_t)(LIBUSB_REQUEST_TYPE_CLASS)) | ((uint8_t)(LIBUSB_RECIPIENT_OTHER)));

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

        status = libusb_le16_to_cpu(portStatus.Status);
        change = libusb_le16_to_cpu(portStatus.Change);

        USBH_INFO(("status = 0x%x : change = 0x%x",status,change));

        deviceStatus = 0;
        
        /* check if the port is enabled or not*/
        if((status & (unsigned short) STATUS_BIT_PORT_ENABLED) && (status &  (unsigned short) STATUS_BIT_PORT_CONNECTION))
        {
            deviceStatus |= (uint32_t) XUSB_DEVICE_STATUS_ACTIVE;
        }

        /* check if the port is over powered */
        if(status & (uint32_t) STATUS_BIT_PORT_OVER_CURRENT)
        {
            deviceStatus |= (uint32_t) XUSB_DEVICE_STATUS_ERROR_PORT_OVERCURRENT;
        }
		
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE            
        if(s_deviceInfoInt[devIndex].usbDevInfo.devClass != USB_CLASS_HUB)
#else
        if(s_deviceInfoInt[devIndex].devInfo.class != USB_CLASS_HUB)
#endif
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
            if(status & (uint32_t) STATUS_BIT_DEVICE_SELF_POWERED)
            {
                deviceStatus |= (uint32_t) XUSB_DEVICE_STATUS_SELF_POWERED;
            }
        }
        
            
    }while(0);

    if(handle) {
        libusb_close(handle);
	}
    USBH_EXIT(deviceStatus);
    return deviceStatus;
}

/**
*   Get the additional information for an attached USB Device by index number.
*   @param [IN] index - The index number of USB Device whose details have to be returned.
*   @param [in] languageID - language Id to be used to getr the string descriptors
*   @param [IN/OUT] extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
* 
*   @prerequisites
*   The name of attached devices is known via a call to xsub_get_num_devices().
*   If the client is interested in string descriptors for a specific language it has to first query the list of 
*   supported LANGID's by calling xusb_get_device_language_ids and check if the languageID is supported or not.
*
*   If languageID is set to XUSB_DEFAULT_LANGUAGE, this function will use the first language in the list of supported 
*   LANGID's of the device and returns the string descriptors in that language. 
*   The function would set the extraUSBDeviceInfo.languageID to the languageID in which the string descriptors are 
*   returned.
*
*   If the USB device does not support any LANGIDs, the function will ignore the languageID field as the 
*   device does not support string descriptors. 
*
*   If a particular string descriptor is not supported by the device then XUSBUnicodeString.bufStrLen 
*   corresponding to that string descriptor would be set to 0.
*   If the specified device has been disconnected before the call, or is disconnected during the call, 
*   the function shall return -1 with errno set to ENODEV.
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_extra_device_info_by_num(const uint32_t ifaceIndex,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
#else
int32_t xusb_extra_device_info_by_num(const uint32_t Index,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
#endif
{
    int32_t res;
    struct libusb_device_descriptor desc;
    libusb_device_handle *handle;
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
	uint32_t Index;
#endif
    
    USBH_ENTER();

    do
    {
        res = -1;   
        #ifdef USB_HELPER_DEBUG
            E_CND_BREAK((extraUSBDeviceInfo == NULL));
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
            res = usb_validate_interface_index(ifaceIndex);
#else
            res = usb_validate_device_index(Index);
#endif
            E_CND_BREAK(res);       
        #endif

#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
		Index = usb_device_num_from_interface(ifaceIndex);
#endif

        handle = NULL;

        /* open the usb device */
        libusb_open(s_deviceInfoInt[Index].libUsbDev, &handle);
        if(!handle)
        {
            errno = ENODEV;
            break;
        }                 
        
        /* get the device status of the usb device */
        s_deviceInfoInt[Index].extraDevInfo.deviceStatus = usb_get_device_status(Index);

        /* copy the device status in to the extraUSBDeviceInfo object */
        
        extraUSBDeviceInfo->deviceStatus = s_deviceInfoInt[Index].extraDevInfo.deviceStatus;

        /*copy the topology information to the extraUSBDeviceInfo object*/
        extraUSBDeviceInfo->deviceLevel = s_deviceInfoInt[Index].extraDevInfo.deviceLevel;
        extraUSBDeviceInfo->portNumber = s_deviceInfoInt[Index].extraDevInfo.portNumber;
        extraUSBDeviceInfo->parentId = s_deviceInfoInt[Index].extraDevInfo.parentId;            

        if(languageID == XUSB_DEFAULT_LANGUAGE)
        {
            /* get the default language id of the usb device */
            extraUSBDeviceInfo->languageID = usb_get_default_language_id(handle);
        }
        else
        {
            #ifdef USB_HELPER_DEBUG
                /*  validate the language id */
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE				
                if(validateLanguageId(&s_deviceInfoInt[Index].usbDevInfo.ifaceList[0].device,languageID) == -1)
#else
                if(validateLanguageId(&s_deviceInfoInt[Index].devInfo.device,languageID) == -1)
#endif				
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
        res = libusb_get_device_descriptor(s_deviceInfoInt[Index].libUsbDev, &desc);
        E_CND_BREAK(res != 0);
        
        
        /* get string desriptor of serial number of the usb device*/
        res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iSerialNumber,&extraUSBDeviceInfo->uSerialNumber);
        
        /* get string desriptor of manufacturer of the usb device*/
        res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iManufacturer,&extraUSBDeviceInfo->uManufacturer);
        
        /* get string desriptor of product of the usb device*/
        res = usb_get_descriptor_value(handle,extraUSBDeviceInfo->languageID,desc.iProduct,&extraUSBDeviceInfo->uProduct);

        res = 0;        
    }while(0);

    if(handle) {
        libusb_close(handle);
	}
    
    USBH_EXIT(res);
    return res;
}

/**
*   Get the additional information for an attached USB Device by device name
*   @param [in] device - Pointer to the name of the USB Device whose details have to be returned.
*   @param [in] languageID - language Id to be used to getr the string descriptors
*   @param [in/out] - extraUSBDeviceInfo - Pointer to the structure containing the extra USB device info.
*  
*   If the client is interested in string descriptors for a specific language it has to first query the list of 
*   supported LANGID's by calling xusb_get_device_language_ids and check if the languageID is supported or not.
*
*   If languageID is set to XUSB_DEFAULT_LANGUAGE, this function will use the first language in the list of supported 
*   LANGID's of the device and returns the string descriptors in that language. 
*   The function would set the extraUSBDeviceInfo.languageID to the languageID in which the string descriptors are 
*   returned.
*
*   If the USB device does not support any LANGIDs, the function will ignore the languageID field as the 
*   device does not support string descriptors. 
*
*   If a particular string descriptor is not supported by the device then XUSBUnicodeString.bufStrLen 
*   corresponding to that string descriptor would be set to 0.
*   If the specified device has been disconnected before the call, or is disconnected during the call, 
*   the function shall return -1 with errno set to ENODEV.
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_extra_device_info_by_name(const DeviceName * const ifaceName,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
{
    int32_t res = -1;
	uint32_t ifaceIndex;

    USBH_ENTER();
	ifaceIndex = usbhelper_getIfaceIndexByIfaceName(ifaceName);

    res = xusb_extra_device_info_by_num(ifaceIndex,languageID,extraUSBDeviceInfo);
    
    USBH_EXIT(res);
    return res;
}
#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
int32_t xusb_extra_device_info_by_name(const DeviceName * const device,const uint16_t languageID,
                                      XUSBExtraDeviceInfo * const extraUSBDeviceInfo)
{
    int32_t res = -1;

    USBH_ENTER();

    res = xusb_extra_device_info_by_num(usbhelper_getDeviceIndexByDeviceName(device),languageID,extraUSBDeviceInfo);
    
    USBH_EXIT(res);
    return res;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
                                      

/**
*   @brief Return the supported languages for a particular attached USB device, 
*   specified by a device name
*
*   @param [in] device - Pointer to the USB Device name whose list of supported language ids have to be returned
*   @param [out]languageIDs - Pointer to array of uint16_t language ids supported by the device
*   @param [in] numlanguageIDs - The number of uint16_t elements allocated in the languageIDs array
*   @param [out]numLanguageIDsAvailable - Pointer to the actual number of languages supported by the device.
*
*   This function returns the list of languageIDs and the total number of languages supported by the device.
*   String descriptors are optional according to USB2.0 spec. Devices that does not support any string descriptors, 
*   does not support any languages as well.
*   
*   The client may call xusb_get_device_language_ids with numlanguageIDs set to 1 to obtain the first 
*   supported language. 
*   
*   If the device does not support any languages, the function shall return 0 and set 
*   numLanguageIDsReturned to 0. This is also an indication that the device does not support any string descriptors.
*   
*   If the device supports only one language, the function will copy the language id to languageIDs array, 
*   set numLanguageIDsAvailable to 1 and return success.
*   If the value of numlanguageIDs passed is less than the total number of languages supported by the device, 
*   the function shall return -1 with errno set to EOVERFLOW. In this case the implementation shall copy 
*   numlanguageIDs elements into the languageIDs array and set numLanguageIDsReturned to the total number of 
*   supported languages. The client may then call this function again with a larger array to hold the entire list 
*   of languages.
*   
*   If the specified device has been disconnected before the call, or is disconnected during the call, 
*   the function shall return -1 with errno set to ENODEV.
*
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_get_device_language_ids(const DeviceName *const ifaceName,
                                       uint16_t * const languageIDs,
                                       uint8_t  numlanguageIDs,          
                                       uint8_t * const numLanguageIDsAvailable)
#else
int32_t xusb_get_device_language_ids(const DeviceName *const device,
                                       uint16_t * const languageIDs,
                                       uint8_t  numlanguageIDs,          
                                       uint8_t * const numLanguageIDsAvailable)
#endif
{
    int32_t res = -1;
    unsigned char langBuf[255];
    libusb_device_handle *handle = NULL;
    int devIndex,ifaceIndex;
    int noOfLanguagesSupported = 0;
    uint16_t *langIds;
    USBH_ENTER();
    do      
    {
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE	
	    ifaceIndex = usbhelper_getIfaceIndexByIfaceName(ifaceName);
		devIndex = usb_device_num_from_interface(ifaceIndex);
#else
        devIndex = usbhelper_getDeviceIndexByDeviceName(device);
#endif

        #ifdef USB_HELPER_DEBUG
            res = usb_validate_device_index(devIndex);
            E_CND_BREAK(res);       
        #else
            E_CND_BREAK((devIndex == -1));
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
            *langIds = (uint16_t)((uint16_t)(langBuf[devIndex]) | (uint16_t)((uint16_t)(langBuf[devIndex + 1]) << 8));
            devIndex += 2;
            langIds++;
            numlanguageIDs--;
        }

        *numLanguageIDsAvailable = noOfLanguagesSupported;

        USBH_INFO(("noOfLanguagesSupported = %d",noOfLanguagesSupported));
        
    }while(0);

    if(handle) {
        libusb_close(handle);
    }
	
    USBH_EXIT(res);
    return res;
}


/**
*   @brief This function does the usb modeswitch for multiple interface usb devices based
* 	on client supplied 'command string'
*   Todo: XUSBModeSwitchData has a constraint that the "targerVendorId" and "targetProductId" should be
*         verified for filtering/reporting once after mode switch.
*         But, as soon as "message content" gets written on to device endpoint, mode switch will
*		  happen and hotplug helper thread can process new device concurrently (before control returns out
* 		  of this function). Need to fix this!
*   @param[in] device - usb device name 
*   @return 0 on success, -1 on failure
*/

int32_t xusb_switch_mode_ex(const DeviceName *const device, const XUSBModeSwitchData *switchData)
{
    int32_t res = -1;
    int devIndex,ifaceIndex;
    int i;
    uint8_t matchFound = 0;
    libusb_device_handle *handle;
    uint8_t msgEndPoint;
    uint8_t *hexMsgContent;
    uint8_t *msgPointer;
    int length;
    int transferedLength;
    uint8_t responseEndPoint;
    
    USBH_ENTER();
    do
    {
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE		
    	ifaceIndex = usbhelper_getIfaceIndexByIfaceName(device);
		devIndex = usb_device_num_from_interface(ifaceIndex);
#else
		devIndex = usbhelper_getDeviceIndexByDeviceName(device);
#endif	
	
        #ifdef USB_HELPER_DEBUG
            res = usb_validate_device_index(devIndex);
            E_CND_BREAK(res);       
        #else
            E_CND_BREAK((devIndex == -1));
        #endif
        res = -1;

        /* get the default output endpoint */
        res = usb_get_bulk_endpoints(s_deviceInfoInt[devIndex].libUsbDev,&msgEndPoint,&responseEndPoint);
        E_CND_BREAK((res == -1));

        USBH_INFO(("Message End point = [%u] : Response End Point = [%u]",msgEndPoint,responseEndPoint));
        /* open the usb device */
        libusb_open(s_deviceInfoInt[devIndex].libUsbDev, &handle);
        if(!handle)
        {
            USBH_INFO(("libusb_open failed. errno = [%d][%s]",errno,strerror(errno)));
            errno = ENODEV;
            break;
        }
        
        /* detach the kernel driver for the device */
        res = libusb_kernel_driver_active(handle,0);
        usbhelper_print_libusb_error_codes(res,"libusb_kernel_driver_active");

        if(res)
        {
            /* kernel driver is active, detach the driver */
            USBH_INFO(("Detaching the kernel driver"));
            res = libusb_detach_kernel_driver(handle,0);
            usbhelper_print_libusb_error_codes(res,"libusb_detach_kernel_driver");
        }

        USBH_INFO(("Halting the endpoint"));
        res = libusb_clear_halt(handle,msgEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");
        
        /* now send the messageContent */
#ifdef ENABLE_LP64_SUPPORT
        length = (int)strlen((const char *)switchData->messageContent) / 2;
#else
        length = strlen(switchData->messageContent) / 2;
#endif /* ENABLE_LP64_SUPPORT */
		
        hexMsgContent = usb_malloc(length + 1);
        memset(hexMsgContent,0,length + 1);
        ascii_to_hex((uint8_t *)switchData->messageContent, hexMsgContent);

        USBH_INFO(("Writing the message content to the mes endpoint : length = [%d]",length));
         /*Write the hex message */
        
        msgPointer = hexMsgContent;
        transferedLength = 0;
        do
        {
            res = libusb_bulk_transfer(handle,msgEndPoint,msgPointer,length,&transferedLength,3000);
            usbhelper_print_libusb_error_codes(res,"libusb_bulk_transfer");
            USBH_INFO(("transferedLength = [%d]",transferedLength));
            
            
            length -= transferedLength;
            
            if(!res || res != LIBUSB_ERROR_TIMEOUT) {
                break;
			}

            msgPointer += transferedLength;
            USBH_INFO(("Remaining data length to transfer is [%d] : calling libusb_bulk_tranfer",length));
        }while(length > 0);
        
        usb_free(hexMsgContent);
        
        E_CND_BREAK((res));

        USBH_INFO(("Halting the endpoint"));
        res = libusb_clear_halt(handle,responseEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");

        res = libusb_clear_halt(handle,msgEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");
        
        usleep(200000);

         /* release the interface */
        USBH_INFO(("releasing the interface"));
    //    res = libusb_release_interface(handle,0);
     //   usbhelper_print_libusb_error_codes(res,"libusb_release_interface");
        
        /* close the device handle */
        USBH_INFO(("Closing the device handle"));
        libusb_close(handle);

        res = 0;
        
        
    }while(0);


    USBH_EXIT(res);
    return res;
}


/**
*   @brief This function does the usb modeswitch for multiple interface usb devices
*   @param[in] device - usb device name 
*   @return 0 on success, -1 on failure
*/
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t xusb_switch_mode(const DeviceName *const ifaceName)
#else
int32_t xusb_switch_mode(const DeviceName *const device)
#endif
{
    int32_t res = -1;
    int devIndex,ifaceIndex;
    int i;
    int noOfmodeSwitchList;
    uint8_t matchFound = 0;
    libusb_device_handle *handle;
    uint8_t msgEndPoint;
    uint8_t *hexMsgContent;
    uint8_t *msgPointer;
    int length;
    int transferedLength;
    uint8_t responseEndPoint;
    
    USBH_ENTER();
    do
    {
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE	
    	ifaceIndex = usbhelper_getIfaceIndexByIfaceName(ifaceName);
		devIndex = usb_device_num_from_interface(ifaceIndex);
#else
        devIndex = usbhelper_getDeviceIndexByDeviceName(device);
#endif
       #ifdef USB_HELPER_DEBUG
            res = usb_validate_device_index(devIndex);
            E_CND_BREAK(res);       
        #else
            E_CND_BREAK((devIndex == -1));
        #endif
        res = -1;

        /* check if the device is in the usb modeswitch list or not */        
        noOfmodeSwitchList = sizeof(usbModeSwitchList) / sizeof(usbModeSwitchList[0]);

        for(i = 0; i < noOfmodeSwitchList; i++)
        {
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE		
            if((s_deviceInfoInt[devIndex].usbDevInfo.vendorID == usbModeSwitchList[i].defaultVendorId) &&
                (s_deviceInfoInt[devIndex].usbDevInfo.productID == usbModeSwitchList[i].defaultProductId))
#else
            if((s_deviceInfoInt[devIndex].devInfo.vendorId == usbModeSwitchList[i].defaultVendorId) &&
                (s_deviceInfoInt[devIndex].devInfo.productId == usbModeSwitchList[i].defaultProductId))
#endif				
            {
                /* match found */
                matchFound = 1;
                break;
            }
        }
              
        if(!matchFound)
        {
            USBH_INFO(("Mode switch cannot be done, as it is not in the Modeswitch list."));
            break;
        }

        USBH_INFO(("Match found : device is present in the usb mode switch list in the index [%d]",i));

        /* need to switch the mode */

        /* get the default output endpoint */
        res = usb_get_bulk_endpoints(s_deviceInfoInt[devIndex].libUsbDev,&msgEndPoint,&responseEndPoint);
        E_CND_BREAK((res == -1));

        USBH_INFO(("Message End point = [%u] : Response End Point = [%u]",msgEndPoint,responseEndPoint));
        /* open the usb device */
        libusb_open(s_deviceInfoInt[devIndex].libUsbDev, &handle);
        if(!handle)
        {
            USBH_INFO(("libusb_open for the usb failed. errno = [%d][%s]",errno,strerror(errno)));
            errno = ENODEV;
            break;
        }

        
        
        /* detach the kernel driver for the device */
        res = libusb_kernel_driver_active(handle,0);
        usbhelper_print_libusb_error_codes(res,"libusb_kernel_driver_active");

        if(res)
        {
            /* kernel driver is active, detach the driver */
            USBH_INFO(("Detaching the kernel driver"));
            res = libusb_detach_kernel_driver(handle,0);
            usbhelper_print_libusb_error_codes(res,"libusb_detach_kernel_driver");
        }


        USBH_INFO(("Halting the endpoint"));
        res = libusb_clear_halt(handle,msgEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");
        
        /* now send the messageContent */
        length = strlen(usbModeSwitchList[i].messageContent) / 2;
        
        hexMsgContent = usb_malloc(length + 1);
        memset(hexMsgContent,0,length + 1);
        ascii_to_hex((uint8_t *)usbModeSwitchList[i].messageContent, hexMsgContent);

        USBH_INFO(("Writing the message content to the mes endpoint : length = [%d]",length));
         /*Write the hex message */
        
        msgPointer = hexMsgContent;
        transferedLength = 0;
        do
        {
            res = libusb_bulk_transfer(handle,msgEndPoint,msgPointer,length,&transferedLength,3000);
            usbhelper_print_libusb_error_codes(res,"libusb_bulk_transfer");
            USBH_INFO(("transferedLength = [%d]",transferedLength));
            
            
            length -= transferedLength;
            
            if(!res || res != LIBUSB_ERROR_TIMEOUT) {
                break;
			}

            msgPointer += transferedLength;
            USBH_INFO(("Remaining data length to transfer is [%d] : calling libusb_bulk_tranfer",length));
        }while(length > 0);
        
        usb_free(hexMsgContent);
        
        E_CND_BREAK((res));

        USBH_INFO(("Halting the endpoint"));
        res = libusb_clear_halt(handle,responseEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");

        res = libusb_clear_halt(handle,msgEndPoint);
        usbhelper_print_libusb_error_codes(res,"libusb_clear_halt");
        
        usleep(200000);

         /* release the interface */
        USBH_INFO(("releasing the interface"));
        res = libusb_release_interface(handle,0);
        usbhelper_print_libusb_error_codes(res,"libusb_release_interface");
        
        /* close the device handle */
        USBH_INFO(("Closing the device handle"));
        libusb_close(handle);

        res = 0;
        
        
    }while(0);


    USBH_EXIT(res);
    return res;
}

int usb_is_device_switchable(uint16_t vendorId, uint16_t productId)
{
    int noOfmodeSwitchList;
    int isDeviceSwitchable;
    int i;
    
    USBH_ENTER();
    
    isDeviceSwitchable = 0;
    /* check if the device is in the usb modeswitch list or not */
    noOfmodeSwitchList = sizeof(usbModeSwitchList) / sizeof(usbModeSwitchList[0]);

    for(i = 0; i < noOfmodeSwitchList; i++)
    {
        if((usbModeSwitchList[i].defaultVendorId == vendorId) &&
            (usbModeSwitchList[i].defaultProductId == productId))
        {
            /* match found */
            isDeviceSwitchable = 1;
            break;
        }
    }
    
    USBH_EXIT(isDeviceSwitchable);
    return isDeviceSwitchable;
}


#ifdef USB_HELPER_DEBUG
/**
*   @brief checks whether the usb device supports the language specified language id.
*
*   This function calls the xusb_get_device_language_ids function to get the supported languages by 
*   the device and compares the returned language ids with the languageID parameter 
*   
*   @param [in] device - name of the usb device
*   @param [in] languageID - id of the language to be checked
*   
*   @return returns -1 if the language is not supported by the usb device,
*           return 0 if it is supported by the usb device
*/
static int validateLanguageId(const DeviceName *const device,int languageID)
{
    int res;
    uint16_t langIds[10];
    uint8_t noOfLangReturned;
    int i;

    USBH_ENTER();
    memset(langIds,0,sizeof(langIds));
    noOfLangReturned = 0;

    /* get the supported language ids of the usb device */
    
    res = xusb_get_device_language_ids(device,langIds,10,&noOfLangReturned);

    if(res == -1) {
        return -1;
	}
	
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
#endif

/**
*   @brief This function finds the first bulk output endpoint and returns it
*/
static int usb_get_bulk_endpoints(struct libusb_device *dev,uint8_t *msgEndPoint, uint8_t *responseEndPoint)
{
    int i;
    int res;
    struct libusb_interface_descriptor *alt;
    struct libusb_endpoint_descriptor *ep;
    struct libusb_config_descriptor *config_descriptor;

    USBH_ENTER();
    do
    {
        res = libusb_get_config_descriptor(dev,0,&config_descriptor);
        usbhelper_print_libusb_error_codes(res,"libusb_get_config_descriptor");

        E_CND_BREAK((res));

        alt = (struct libusb_interface_descriptor *)(config_descriptor->interface[0].altsetting);
        
        for(i = 0; i < alt->bNumEndpoints; i++)
        {
            ep = (struct libusb_endpoint_descriptor *) &(alt->endpoint[i]);
            if( ((ep->bmAttributes & (uint8_t) LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_BULK) &&
                ( (ep->bEndpointAddress & (uint8_t)LIBUSB_ENDPOINT_DIR_MASK) == LIBUSB_ENDPOINT_OUT ) ) 
            {
                *msgEndPoint = ep->bEndpointAddress;
                break;
            }

        }

        if(i >= alt->bNumEndpoints)
        {
            res = -1;
            break;
        }
        
        for(i = 0; i < alt->bNumEndpoints; i++)
        {
            ep = (struct libusb_endpoint_descriptor *) &(alt->endpoint[i]);
            
            if( ((ep->bmAttributes & (uint8_t)LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_BULK) &&
                ( (ep->bEndpointAddress & (uint8_t) LIBUSB_ENDPOINT_DIR_MASK) == LIBUSB_ENDPOINT_IN ) ) 
            {
                *responseEndPoint = ep->bEndpointAddress;
                break;
            }

        }

        if(i >= alt->bNumEndpoints)
        {
            res = -1;
            break;
        }
        res = 0;
    
    }while(0);

    if(res) {
        res = -1;
    }
	
    USBH_EXIT((res));
    return res;
}


static void ascii_to_hex(const uint8_t * source, uint8_t * dest)
{
    unsigned char shift = 1;
    while(*source)
    {
        if(*source >= '0' && *source <= '9')
        {
            *dest |= (uint8_t)((*source - 0x30));
        }
        else if(*source >= 'A' && *source <= 'F')
        {
            *dest |= (uint8_t)((*source - 0x37));
        }
        else if(*source >= 'a' && *source <= 'f')
        {
            *dest |= (uint8_t) ((*source - 0x57));
        }
        else
        {
            /*invalid character, just return*/
            return;
        }

        if(shift)
        {
            *dest <<= 4;
        }
        else
        {
            dest++;
        }

        shift ^= (unsigned char)1;
        source++;
    }
    
}



#ifdef USB_HELPER_DEBUG
void usbhelper_print_libusb_error_codes(int errorCode, char *functionName)
{
 
    switch(errorCode)
    {
        case LIBUSB_SUCCESS:
            USBH_INFO(("[%s] returned [%d] : LIBUSB_SUCCESS",functionName,errorCode));
            break;

        case LIBUSB_ERROR_IO:
            USBH_INFO(("[%s] returned [%d] : LIBUSB_ERROR_IO",functionName,errorCode));
            break;

        case LIBUSB_ERROR_INVALID_PARAM:
            USBH_INFO(("[%s] returned [%d]: LIBUSB_ERROR_INVALID_PARAM",functionName,errorCode));
            break;

        case LIBUSB_ERROR_ACCESS:
            USBH_INFO(("[%s] returned [%d]: LIBUSB_ERROR_ACCESS",functionName,errorCode));
            break;

        case LIBUSB_ERROR_NO_DEVICE:
            USBH_INFO(("[%s] returned [%d] : LIBUSB_ERROR_NO_DEVICE",functionName,errorCode));
            break;

        case LIBUSB_ERROR_NOT_FOUND:
            USBH_INFO(("[%s] returned [%d] : LIBUSB_ERROR_NOT_FOUND",functionName,errorCode));
            break;

        case LIBUSB_ERROR_BUSY:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_BUSY",functionName,errorCode));
            break;

        case LIBUSB_ERROR_TIMEOUT:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_TIMEOUT",functionName,errorCode));
            break;

        case LIBUSB_ERROR_OVERFLOW:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_OVERFLOW",functionName,errorCode));
            break;

        case LIBUSB_ERROR_PIPE:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_PIPE",functionName,errorCode));
            break;

        case LIBUSB_ERROR_INTERRUPTED:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_INTERRUPTED",functionName,errorCode));
            break;

        case LIBUSB_ERROR_NO_MEM:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_NO_MEM",functionName,errorCode));
            break;

        case LIBUSB_ERROR_NOT_SUPPORTED:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_NOT_SUPPORTED",functionName,errorCode));
            break;

        case LIBUSB_ERROR_OTHER:
            USBH_INFO(("[%s] returned [%d] LIBUSB_ERROR_OTHER",functionName,errorCode));
            break;

        default:
             USBH_INFO(("[%s] returned [%d] : Unknown error code",functionName,errorCode));
            break;
    }

}
#endif

#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int usb_unbind_interface(uint8_t devNum, uint8_t ifaceNum)
{
	int ret;
    libusb_device_handle *devHandle = NULL;

	do {
	
		ret = libusb_open(s_deviceInfoInt[devNum].libUsbDev, &devHandle);
		
		/* It is noticed that after usb device removal if xusb_unbind_driver is called, libusb_open is returning LIBUSB_ERROR_NO_DEVICE. Revisit */
		if (ret == LIBUSB_ERROR_NO_DEVICE)
		{
			if (devHandle != NULL){
				libusb_close(devHandle);
			}
			return 0;
		}
		
		E_CND(ret !=0);

		ret = libusb_detach_kernel_driver(devHandle, ifaceNum);
		USBH_INFO(("libusb_detach_kernel_driver returned:%d", ret));

		libusb_close(devHandle);
		return 0;

	} while(0);

	return ret;
}

#else /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

int usb_unbind_interface(libusb_device_handle *devHandle)
{
	struct libusb_config_descriptor *actCfgDesc;
	int ifaceNum;
	int audioDev = 0,ret;
	int altSettingNum;
	struct libusb_interface *iface;
	struct libusb_interface_descriptor *altsetting;

	ret = libusb_get_active_config_descriptor(devHandle->dev, &actCfgDesc);
	/* for some usb devices like usb dtt device, this function could return failure. Unbind the other interfaces of an audio device only if get_active_config_descriptor is successful */
	
	if (ret >= 0) 
	{
		USBH_INFO(("libusb_get_active_config_descriptor returned success. unbinding the audio interfaces if this is an audio device"));
		/*For Audio devices, we will unbind all audio interfaces*/
		for (ifaceNum = 0; ifaceNum < actCfgDesc->bNumInterfaces; ifaceNum++)
		{
			iface = (struct libusb_interface *)&actCfgDesc->interface[ifaceNum];

			for (altSettingNum = 0; altSettingNum < iface->num_altsetting;altSettingNum++)
			{
				altsetting	= (struct libusb_interface_descriptor *)&iface->altsetting[altSettingNum];

				if(altsetting->bInterfaceClass == 1)
				{
					ret = libusb_detach_kernel_driver(devHandle, altsetting->bInterfaceNumber);
					USBH_INFO(("libusb_detach_kernel_driver returned:%d", ret));
					audioDev = 1;
				}
			}
		}
		
		libusb_free_config_descriptor(actCfgDesc);
	}
	
    /*For other devices, we will unbind only the first interface*/
	if(!audioDev)
	{
		ret = libusb_detach_kernel_driver(devHandle, 0);
		USBH_INFO(("libusb_detach_kernel_driver returned:%d", ret));
	}

	return ret;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */


#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
int32_t usb_get_num_interfaces(void){

	int numInfaces = 0, i;
	
	if(!s_deviceInfoInt){
        USBH_INFO(("device list not initilised.\n"));
        return -1;
	}
		
	if(!s_numOfDevices){
		USBH_INFO(("num of devices is zero.\n"));
		return -1;
	}

	for (i=0; i<s_numOfDevices; ++i){
		numInfaces += s_deviceInfoInt[i].usbDevInfo.numIfaces;
	}
	
		
	return numInfaces;
}


int32_t usb_device_num_from_interface(uint32_t  interfaceNum)
{
	int prevNumInfaces = 0, i;

	for (i=0; i<s_numOfDevices; ++i){
		prevNumInfaces += s_deviceInfoInt[i].usbDevInfo.numIfaces;
		if(prevNumInfaces > interfaceNum)
			return i;
	}
	return 0;
}

USBIfaceInfo * usb_interface_from_interface_num(uint32_t interfaceNum)
{
	USBIfaceInfo *ifaceInfo = NULL;
	int ifaceIndex = 0;

	int prevNumInfaces = 0, i;

	for (i=0; i<s_numOfDevices; ++i){
		if(prevNumInfaces + s_deviceInfoInt[i].usbDevInfo.numIfaces > interfaceNum)
		{
			for (; (prevNumInfaces + s_deviceInfoInt[i].usbDevInfo.numIfaces) > interfaceNum; ifaceIndex++)
			{
				if(ifaceIndex+prevNumInfaces == interfaceNum)
				{
					ifaceInfo= &(s_deviceInfoInt[i].usbDevInfo.ifaceList[ifaceIndex]);
					return ifaceInfo;
				}
			}
		}
		else
		{
			prevNumInfaces += s_deviceInfoInt[i].usbDevInfo.numIfaces;
		}		
	}
	return ifaceInfo;
}

int usbhelper_getIfaceIndexByIfaceName(const DeviceName * const ifaceName){
    int i = 0, j = 0, ifaceIndex = 0;

    if(!ifaceName->name){
        USBH_INFO(("device->name is NULL\n"));
        return -1;
    }
    USBH_INFO(("looking for interface name[%s]", ifaceName->name));
    for (i=0; i<s_numOfDevices; ++i){

		for(j=0;j<s_deviceInfoInt[i].usbDevInfo.numIfaces;j++){

			USBH_INFO(("interface name[%d]=[%s]", ifaceIndex, s_deviceInfoInt[i].usbDevInfo.ifaceList[j].device.name));
			if (strncmp(ifaceName->name, s_deviceInfoInt[i].usbDevInfo.ifaceList[j].device.name, NDS_MAX_DEV_LENGTH) == 0){
				USBH_INFO(("interface found at[%d]. devIndex:%d ifaceIndex:%d", ifaceIndex,i,ifaceIndex));
				return ifaceIndex;
			}
			
			ifaceIndex++;
		}
    }
    USBH_INFO(("device not found"));
    return -1;
}
#endif /* #ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */





#ifdef __cplusplus
};
#endif

