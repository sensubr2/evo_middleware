/**
* @file serial_helper.c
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
* @mainpage Serial Helper API Reference
*
* @section intro Introduction
* Serial Helper library is part of FUSIONOS interface which provides api's for the client
* in an Operating System independent manner to use the serial devices.
*
* @section features Library Features
* The functionality offered by the API library is:
*  - Serial Device Discovery
*  - Serial Device Management.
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
* @section Transaction Model
* All the functions of this API library shall be transactional. They shall complete successfully or fail
* gracefully, maintaining the pre-call state.
*
* @section Memory Model
* The client shall be responsible for allocating and freeing any arrays or memory buffers supplied
* to the API library.
* The API library shall never pass a pointer to memory that it has allocated back to the client.
* The API library shall never modify the client supplied memory pointer.
*
* @section Error Handling
* Parameter checking is not required to be done by any function in this library except where
* explicitly mentioned. The clients of this API library can be trusted. If a client passes an invalid
* parameters to the function, the behavior is undefined.
*
* @section Debug Message Logging
* Serial Helper library shall output the debug messages on the console. It uses the standard printf calls
* to dump the debug messages.
*
*/

/**
* Include Files
*/

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>
#include "nds/xserial.h"

#ifdef FUSION_SERIAL_SUPPORTED
#include <termios.h>
#include "sys/ioctl.h"
#endif

#ifdef CDI_SERIAL_DEVICES_SUPPORTED
#include "serial.h"
#endif
#include "serial_priv.h"

#ifdef __cplusplus
extern "C"
{
#endif


/**
* @brief SERIAL Helper baseline Version
*/
#define SERIAL_HELPER_VERSION_STRING   "OS6.1.16"
/**
* @brief Date on which the baseline was released (DD/MM/YYYY)
*/
#define DATE_OF_RELEASE "14/Dec/2010"

#ifdef FUSION_SERIAL_SUPPORTED

static int32_t g_serialHelperApiInit=0;
static int32_t g_serialDeviceCount;

static pthread_mutex_t  serial_helper_lock;

#define SERIAL_LOCK()    pthread_mutex_lock(&serial_helper_lock);
#define SERIAL_UNLOCK()  pthread_mutex_unlock(&serial_helper_lock);

static serial_device_info_int_t *g_SerialDeviceList = NULL;

/**---------------------------------------------------------------------------------
 * @brief API which maps the interface defines/values to the OS values.
 * @param [In] stopbits  - The Number of stopbits to be used for serial port communication.
 * Return values and error checking:
 *    Return the OS value of stopbits on success and -1 otherwise.
 *-------------------------------------------------------------------------------*/
static int serial_map_stopbits(uint8_t stopBits)
{
    switch (stopBits)
    {
         case XSERIAL_STOP_BITS_1: return 0;
         case XSERIAL_STOP_BITS_2: return CSTOPB;
         case XSERIAL_STOP_BITS_0_5:
         case XSERIAL_STOP_BITS_1_5:
         default:
             SERIAL_ERROR(("Stopbits not supported (0x%x) ",stopBits));
             return -1;
     }
}

/**---------------------------------------------------------------------------------
 * @brief API which maps the interface defines/values to the OS values.
 * @param [In] databits  - The Number of databits to be used for serial port communication.
 * Return values and error checking:
 *    Return the OS value of databits on success and -1 otherwise.
 *-------------------------------------------------------------------------------*/
static int serial_map_databits(uint8_t dataBits)
{
      switch (dataBits)
      {
           case XSERIAL_DATA_BITS_7: return CS7;
           case XSERIAL_DATA_BITS_8: return CS8;
           default:
               SERIAL_ERROR(("Invalid databits passed (0x%x) ",dataBits));
               return -1;
       }
}

/**---------------------------------------------------------------------------------
 * @brief API which maps the interface defines/values to the OS values.
 * @param [In] baudRate  - The value of baudRate to be used for serial port communication.
 * Return values and error checking:
 *    Return the OS value of baudRate on success and -1 otherwise.
 *-------------------------------------------------------------------------------*/
static int serial_map_baudrate(uint16_t baudRate)
{
       switch (baudRate)
       {
            case XSERIAL_BAUD_RATE_110: return B110;
            case XSERIAL_BAUD_RATE_300: return B300;
            case XSERIAL_BAUD_RATE_600: return B600;
            case XSERIAL_BAUD_RATE_1200: return B1200;
            case XSERIAL_BAUD_RATE_2400: return B2400;
            case XSERIAL_BAUD_RATE_4800: return B4800;
            case XSERIAL_BAUD_RATE_9600: return B9600;
            case XSERIAL_BAUD_RATE_19200: return B19200;
            case XSERIAL_BAUD_RATE_38400: return B38400;
            case XSERIAL_BAUD_RATE_57600: return B57600;
            case XSERIAL_BAUD_RATE_115200: return B115200;
#if (__MAX_BAUD > B115200)
            /* MSCQ561478: bits/termios.h header file of AMS_NXP_ARM9_LNUX_DARWIN_03
             * platform has these values commented out. 
             * The __MAX_BAUD supported in that platform is only B115200. 
             * Since we are getting compilation errors (unresolved symbols) 
             * for B230400 and B460800, the following change was done. */
            case XSERIAL_BAUD_RATE_230400: return B230400;
            case XSERIAL_BAUD_RATE_460800: return B460800;
#endif
            default:
                SERIAL_ERROR(("Invalid baud rate passed (0x%x) ",baudRate));
                return -1;
        }
}


/**---------------------------------------------------------------------------------
 * @brief Get the device info.
 * @param [In] device  - The serial device for which the information has to be returned
 * @param [In] serialFD  - The serial device file descriptor
 * Return values and error checking:
 *    Return 0 on SUCCESS and -1 on FAILURE.
 *-------------------------------------------------------------------------------*/
static int32_t serial_get_device_info(serial_device_info_int_t *list, int serialFD)
{
    if ((list->deviceType == INTERNAL_SERIAL_RS232) || (list->deviceType == USB_SERIAL_DEVICE))
    {
        tcgetattr(serialFD,&(list->originalConfiguration)); /* save the current serial port settings */

        list->deviceFD = DEVICE_NOT_OPENED;
        list->deviceInfo.stopBits=XSERIAL_STOP_BITS_1 |XSERIAL_STOP_BITS_2;
        list->deviceInfo.parities= XSERIAL_PARITY_EVEN | XSERIAL_PARITY_NONE | XSERIAL_PARITY_ODD;
        list->deviceInfo.dataBits = XSERIAL_DATA_BITS_7 | XSERIAL_DATA_BITS_8;
        list->deviceInfo.flowControls = XSERIAL_FLOW_CONTROL_NONE | XSERIAL_FLOW_CONTROL_XON_XOFF;
        list->deviceInfo.baudRates = XSERIAL_BAUD_RATE_115200 |XSERIAL_BAUD_RATE_38400 | XSERIAL_BAUD_RATE_9600;
        list->deviceInfo.readableLines = XSERIAL_LINE_CTS | XSERIAL_LINE_DSR;
        list->deviceInfo.writeableLines =  XSERIAL_LINE_DTR | XSERIAL_LINE_RTS;
    }
#ifdef CDI_SERIAL_DEVICES_SUPPORTED
    else if (list->deviceType == CDI_SERIAL_DEVICE)
    {
         SerialCaps sCaps;
         int retVal;

         retVal = ioctl(serialFD,SERIAL_GET_CAPS,&sCaps);
         if (retVal == -1)
         {
             SERIAL_ERROR(("ioctl SERIAL_GET_CAPS returned failure for device %s. errno = %d ",list->deviceInfo.device.name,errno));
             return -1;
         }

         list->deviceFD = DEVICE_NOT_OPENED;
         list->deviceInfo.stopBits= sCaps.stopBits;
         list->deviceInfo.parities= sCaps.parities;
         list->deviceInfo.dataBits = sCaps.dataBits;
         list->deviceInfo.flowControls = sCaps.flowControls;
         list->deviceInfo.baudRates = sCaps.baudRates;
         list->deviceInfo.readableLines = sCaps.readableLines;
         list->deviceInfo.writeableLines =  sCaps.writeableLines;
    }
#endif
    else
    {
         SERIAL_ERROR(("Invalid device passed to the api. Device type = 0x%x",list->deviceType));
         return -1;
    }
    return 0;
}

/**---------------------------------------------------------------------------------
 * @brief Configure the serial device.
 * @param [In] device  - The serial device for which the information has to be returned
 * @param [In] serialConfig  - SerialConfiguration with which the device has to be configured.
 * Return values and error checking:
 *    Return SUCCESS if the device is successfully -1 if there is any FAILURE.
 *-------------------------------------------------------------------------------*/
static int32_t serial_configure_device(serial_device_info_int_t *list, const XSerialConfiguration * const serialConfig)
{
    if ((list->deviceType == INTERNAL_SERIAL_RS232) || (list->deviceType == USB_SERIAL_DEVICE))
    {
        struct termios newConfiguration;
	unsigned int configValue;

        /* Configure Stopbits */
        configValue = serial_map_stopbits(serialConfig->stopBits);
	if (configValue == -1)
	{
	   /* The error message would be printed in the serial_map_stopbits api */ 	
           return -1;
	}

        newConfiguration.c_cflag = configValue;

        /* Configure Parity */
        if (serialConfig->parity == XSERIAL_PARITY_NONE)
        {
            newConfiguration.c_cflag &= ~PARENB;
        }
        else if (serialConfig->parity == XSERIAL_PARITY_ODD)
        {
            newConfiguration.c_cflag |= PARENB;
            newConfiguration.c_cflag |= PARODD;
        }
        else if (serialConfig->parity == XSERIAL_PARITY_EVEN)
        {
            newConfiguration.c_cflag |= PARENB;
            newConfiguration.c_cflag &= ~PARODD;
        }
	else
	{
            SERIAL_ERROR(("Invalid value of Parity passed as argument. Parity = 0x%x",serialConfig->parity));
            return -1;
	}

        /* Configure the data bits */
        configValue = serial_map_databits(serialConfig->dataBits);
	if (configValue == -1)
	{
	   /* The error message would be printed in the serial_map_databits api */ 	
           return -1;
	}

        newConfiguration.c_cflag |= configValue;

        /* Configure flow control */
        if ((serialConfig->flowControl == XSERIAL_FLOW_CONTROL_DSR_DTR) ||
            (serialConfig->flowControl == XSERIAL_FLOW_CONTROL_RTS_CTS))
        {
             /* Enable hardware flow control */
             newConfiguration.c_cflag |= CRTSCTS;
        }
        else
        {
            /* Disable hardware flow control */
             newConfiguration.c_cflag &= ~CRTSCTS;

            if (serialConfig->flowControl == XSERIAL_FLOW_CONTROL_XON_XOFF)
            {
                /* Enable software flow control */
                newConfiguration.c_iflag |= (IXON | IXOFF | IXANY);
            }
            else
            {
                /* Disable software flow control */
                newConfiguration.c_iflag &= ~(IXON | IXOFF | IXANY);
            }
        }

        /* Configure the output mode as raw mode */
        newConfiguration.c_oflag = 0;

        /* Copy the requested baud rate */
        /* We can also use cfsetispeed, cfsetospeed api's */
        configValue = serial_map_baudrate(serialConfig->baudRate);
	if (configValue == -1)
	{
	   /* The error message would be printed in the serial_map_baudrate api */ 	
           return -1;
	}

        newConfiguration.c_cflag |= configValue;

        tcflush(list->deviceFD, TCIFLUSH);
        tcsetattr(list->deviceFD,TCSANOW,&newConfiguration);

        /* If the configuration is successful, store it in the internal structures */
        list->deviceConfiguration = *serialConfig;
        return 0;
    }
#ifdef CDI_SERIAL_DEVICES_SUPPORTED
    else if (list->deviceType == CDI_SERIAL_DEVICE)
    {
         SerialConfiguration config;
         int retVal;

         config.stopBits = serialConfig->stopBits;
         config.parity = serialConfig->parity;
         config.dataBits = serialConfig->dataBits;
         config.flowControl = serialConfig->flowControl;
         config.baudRate = serialConfig->baudRate;
         retVal = ioctl(list->deviceFD,SERIAL_CONFIGURE,&config);
         if (retVal == -1)
         {
             SERIAL_ERROR(("ioctl SERIAL_CONFIGURE returned failure for device %s. errno = %d ",list->deviceInfo.device.name,errno));
             return -1;
         }

         /* If the configuration is successful, store it in the internal structures */
         list->deviceConfiguration = *serialConfig;
         return 0;
    }
#endif
    else
    {
        SERIAL_ERROR(("Invalid device passed to the api. Device type = 0x%x",list->deviceType));
        return -1;
    }

    return -1;
}

/**---------------------------------------------------------------------------------
 * @brief Check if the device is still connected.
 * @param [In] device  - The serial device number from the list.
 * Return values and error checking:
 *    Return SUCCESS if the device is connected and -1 if the device is removed from the system.
 *-------------------------------------------------------------------------------*/
static int32_t serial_is_device_present(serial_device_info_int_t *list)
{
    int serialFD;

    if (list->deviceType == USB_SERIAL_DEVICE)
    {
        /* Open and check if the device is present or not. */
        /* TODO: For CDI Devices, open in NONBLOCKING MODE */
        serialFD=open(list->deviceInfo.device.name,O_RDWR,O_NOCTTY);
        if (serialFD < 0)
        {
            SERIAL_INFO(("Serial device %s is not present in the system. (open returned errno = %d)",list->deviceInfo.device.name,errno));
            return -1;
        }
        else
        {
             SERIAL_INFO(("Opening the serial device (%s) is successful. So device is still connected.",list->deviceInfo.device.name));
             close(serialFD);
             return 0;
        }
    }
    /* Since all the other serial devices are internal serial devices, return success */
    return 0;
}

/**---------------------------------------------------------------------------------
 * @brief Return the deviceIndex corresponding to the deviceName.
 * @param [In] device  - The serial device name whose index in the list has to be returned.
 * Return values and error checking:
 *    Index of the serial device on success and -1 on failure.
 *-------------------------------------------------------------------------------*/
static serial_device_info_int_t * serial_get_device_info_by_name(DeviceName  *device)
{
    serial_device_info_int_t *list;

    SERIAL_INFO(("Searching for the device = %s",device->name));

    for (list=g_SerialDeviceList;list!=NULL;list=list->next)
    {
         if (strcmp(list->deviceInfo.device.name,device->name) ==0)
         return list;
    }

    SERIAL_INFO(("Device (%s) not found in the new device list (possibly it is removed)",device->name));
    return NULL;
}

/**---------------------------------------------------------------------------------
 * @brief Return the deviceIndex corresponding to the device fd.
 * @param [In] device  - The serial device fd whose index in the list has to be returned.
 * Return values and error checking:
 *    Index of the serial device on success and -1 on failure.
 *-------------------------------------------------------------------------------*/
static serial_device_info_int_t* serial_get_device_info_by_fd(int fd)
{
    serial_device_info_int_t *list;

    for (list=g_SerialDeviceList;list!=NULL;list=list->next)
    {
         if (fd == list->deviceFD)
         return list;
    }

    return NULL;
}

/**---------------------------------------------------------------------------------
 * @brief Add a new node to the device list.
 * @param [In] list  - The node pointing to the serial device info.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error.
 *-------------------------------------------------------------------------------*/
static int32_t serial_add_device_to_list(serial_device_info_int_t *list)
{
      serial_device_info_int_t *temp;
      SERIAL_INFO(("Adding a new device (%s) to the list. ",list->deviceInfo.device.name));
      if (g_SerialDeviceList == NULL)
      {
         /* Add to the head of the list */
         g_SerialDeviceList = list;
         g_serialDeviceCount=0;
      }
      else
      {
         /* Move to the end of the list */
         for (temp=g_SerialDeviceList;temp->next!=NULL;temp=temp->next);

         /* Add the node at the end of the list */
         temp->next=list;
      }

      /* Increment the count of serial devices discovered */
      g_serialDeviceCount++;
      return 0;
}

/**---------------------------------------------------------------------------------
 * @brief Initialises the Serial API Library.
 * Prerequisites: The API library has not previously been initialised, or the API
 * library has been terminated prior to being initialised again.
 * Definitions and types: No further definitions or types for this function
 * @param [In] priority - The priority to be used by serial helper for any internal threads.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int32_t xserial_initialise(const int priority)
{
    SERIAL_HELPER_ENTER();

    SERIAL_INFO(("Baseline: %s, Date: %s",SERIAL_HELPER_VERSION_STRING, DATE_OF_RELEASE));

    SERIAL_INFO(("Priority = %d",priority));

    /* Check if the API library has already been initilised */
    if (g_serialHelperApiInit)
    {
        SERIAL_INFO(("Serial Helper library has already been initialised"));
        SERIAL_HELPER_EXIT(-1);
        return -1;
    }

    /* Mark the API library as initialised */
    g_serialHelperApiInit=1;

    /* TODO Check the second argument */
    pthread_mutex_init(&serial_helper_lock, NULL);

    SERIAL_INFO(("Initialization completed successfully"));
    SERIAL_HELPER_EXIT(0);
    return 0;
}

/**--------------------------------------------------------------------------------
 * @brief Terminate the Serial API Library.
 * Prerequisites: The API library has been previously initialised and not been
 * terminated by a call to this function.
 * Definitions and types: No further definitions or types for this function
 * Return values and error checking:
 *    None
 *-------------------------------------------------------------------------------*/
void xserial_terminate(void)
{
    serial_device_info_int_t *list,*nextDevice;

    SERIAL_HELPER_ENTER();

    /* Check if the API library has already been initilised */
    if (g_serialHelperApiInit != 1)
    {
        SERIAL_INFO(("Serial Helper library has not been initialised"));
        SERIAL_HELPER_EXIT(-1);
        return;
    }

    SERIAL_LOCK();

    /* Check if any of the serial devices are still in the open state, close the open devices */
    for (list=g_SerialDeviceList;list!=NULL;list=list->next)
    {
         if (list->deviceFD != DEVICE_NOT_OPENED)
         {
            SERIAL_INFO(("xserial_terminate is called before closing the serial device %s, fd = %d",list->deviceInfo.device.name,list->deviceFD));
            /* Restore the original settings before closing the device */
            if ((list->deviceType == INTERNAL_SERIAL_RS232) || (list->deviceType == USB_SERIAL_DEVICE))
                 tcsetattr(list->deviceFD,TCSANOW,&(list->originalConfiguration));
            /* Close the serial device */
            SERIAL_CLOSE(list->deviceFD);
         }
    }

    /* Free the device list */
    list=nextDevice=g_SerialDeviceList;
    while (list!=NULL)
    {
        nextDevice = list->next;
        SERIAL_FREE(list->deviceInfo.device.name);
        SERIAL_FREE(list);
        list=nextDevice;
    }

    g_SerialDeviceList= NULL;
    /* Mark the API library as terminated */
    g_serialHelperApiInit = 0;

    SERIAL_UNLOCK();

    /* Destroy the mutex */
    if (pthread_mutex_destroy(&serial_helper_lock) == EBUSY)
    {
        SERIAL_ERROR(("lock is currently in use. Could not destroy the mutex."));
    }

    SERIAL_INFO(("Serial Helper library terminated successfully"));
    SERIAL_HELPER_EXIT(0);
    return;
}

/**--------------------------------------------------------------------------------
 * @brief Return the number of serial devices attached to the system.
 * Prerequisites: The API library is initialised
 * Definitions and types: No further definitions or types for this function
 * @param [Out] *numDevices - The number of serial devices attached to the STB.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: A device is connected or disconnected during the call.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int32_t xserial_get_num_devices(uint32_t * const numDevices)
{
    serial_device_info_int_t *list,*nextDevice;
    int32_t result=0;
    int serialFD,serialIndex;
    serial_device_info_int_t *backupSerialDeviceList;

    SERIAL_HELPER_ENTER();

    /* Check if the API library has already been initilised */
    if (g_serialHelperApiInit != 1)
    {
         SERIAL_INFO(("Serial Helper library has not been initialised"));
         SERIAL_HELPER_EXIT(-1);
         *numDevices=0;
         return -1;
    }

    SERIAL_LOCK();

    /* We would be re-enumerating the device list in this api, store the pointer in some variable */
    backupSerialDeviceList = g_SerialDeviceList;
    g_SerialDeviceList = NULL;

    serialIndex=0;
    while (devList[serialIndex].deviceName != NULL)
    {
        /* Open and check if the device is present or not. */
        serialFD=open(devList[serialIndex].deviceName,O_RDWR,O_NOCTTY);
        if (serialFD < 0)
        {
            SERIAL_INFO(("Serial device %s is not present in the system. (open returned errno = %d)",devList[serialIndex].deviceName,errno));
            serialIndex++;
            continue;
        }
        else
        {
             SERIAL_INFO(("Opening the device (%s) is successful. fd = %d \n",devList[serialIndex].deviceName,serialFD));
        }

        list = SERIAL_MALLOC(sizeof(serial_device_info_int_t));
        if (!list)
        {
             errno=ENOMEM;
             result=-1;
             SERIAL_ERROR(("Could not allocate memory of size (%d bytes) for holding the list. errno = %d ",sizeof(serial_device_info_int_t),errno));
             close(serialFD);
             break;
        }

        memset(list,0,sizeof(serial_device_info_int_t));

        list->deviceInfo.device.name=SERIAL_MALLOC(NDS_MAX_DEV_LENGTH);
        if (!list->deviceInfo.device.name)
        {
            errno=ENOMEM;
            result=-1;
            SERIAL_ERROR(("Could not allocate memory of size (%d bytes) for holding the devicename. errno = %d ",sizeof(NDS_MAX_DEV_LENGTH),errno));
            close(serialFD);
            break;
        }

        memset(list->deviceInfo.device.name,0,NDS_MAX_DEV_LENGTH);

        list->deviceInfo.device.length=NDS_MAX_DEV_LENGTH;
        strncpy(list->deviceInfo.device.name,devList[serialIndex].deviceName,strlen(devList[serialIndex].deviceName));
        list->deviceType = devList[serialIndex].deviceType;
        list->next=NULL;

        serial_get_device_info(list,serialFD);

        /* Close the device. If clients are interested in using the device they open it using xserial_open api */
        close(serialFD);
        SERIAL_INFO(("Serial device (%s) is closed. If clients are interested in using it they will call xserial_open to use the device",devList[serialIndex].deviceName));

        result=serial_add_device_to_list(list);
        if (result == -1)
        {
            SERIAL_ERROR(("Failed to add the device (%s) to the list of serial devices. ",devList[serialIndex].deviceName));
            break;
        }

        /* Increment the serialIndex, so that we can move to the next device in the list */
        serialIndex++;
     }while (0);

     /* We now have to check if there are some open serial devices and copy that device configuration
     to the new deviceList */
     for (list=backupSerialDeviceList;list!=NULL;list=list->next)
     {
          if (list->deviceFD != DEVICE_NOT_OPENED)
          {
            serial_device_info_int_t *pSerialDevice;
            pSerialDevice=serial_get_device_info_by_name(&(list->deviceInfo.device));
            if (pSerialDevice ==  NULL)
            {
                SERIAL_ERROR(("Device (%s) is removed from the system, but client has not called xserial_close ",list->deviceInfo.device.name));
                SERIAL_CLOSE(list->deviceFD);
                continue;
            }

            /* Copy the previous information to the new list */
            pSerialDevice->deviceFD = list->deviceFD;
            pSerialDevice->originalConfiguration = list->originalConfiguration;
            pSerialDevice->deviceConfiguration = list->deviceConfiguration;
          }
     }

     /* Free the old device list */
     list=nextDevice=backupSerialDeviceList;
     while (list!=NULL)
     {
         nextDevice = list->next;
         SERIAL_FREE(list->deviceInfo.device.name);
         SERIAL_FREE(list);
         list=nextDevice;
     }

     /* Print the device list */
     list=g_SerialDeviceList;
     serialIndex=0;
     SERIAL_INFO(("Total Number of serial devices discovered: %d",g_serialDeviceCount));
     while (list)
     {
         SERIAL_INFO(("------------------------------------------------------------------------------------------"));
         SERIAL_INFO(("Device Index [%d]: %s, Stopbits[0x%x], parities[0x%x], databits[0x%x], flowControls[0x%x]",
                    serialIndex,list->deviceInfo.device.name,list->deviceInfo.stopBits,list->deviceInfo.parities,
                    list->deviceInfo.dataBits,list->deviceInfo.flowControls));
         SERIAL_INFO(("baudRates[0x%x], readableLines[0x%x], writableLines[0x%x]",list->deviceInfo.baudRates,
                      list->deviceInfo.readableLines,list->deviceInfo.writeableLines));
         serialIndex++;
         list=list->next;
     }

     *numDevices=g_serialDeviceCount;

     SERIAL_UNLOCK();

     SERIAL_HELPER_EXIT(result);
     return result;
}

/**--------------------------------------------------------------------------------
 * @brief Return the details associated with a particular serial device, specified
 * by a device index number.
 * Prerequisites: The number of attached devices is known via a call to
 * xserial_get_num_devices
 * Definitions and types: No further definitions or types for this function
 * @param [In] deviceNumber - The index number of serial device whose details are to
 *                    be returned.
 * @param [Out] deviceInfo  - Pointer to the structure containing the information
 *                about the specified serial device.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *-------------------------------------------------------------------------------*/
int32_t xserial_get_device_info_by_num(const uint32_t deviceNumber, XSerialDeviceInfo * const serialDeviceInfo)
{
     serial_device_info_int_t *pSerialDevice;
     uint32_t count;
     SERIAL_HELPER_ENTER();

     SERIAL_INFO(("deviceNumber = %d",deviceNumber));

     /* Check if the API library has already been initilised */
     if (g_serialHelperApiInit != 1)
     {
         SERIAL_ERROR(("Serial Helper library has not been initialised"));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (serialDeviceInfo == NULL)
     {
         SERIAL_ERROR(("NULL value (deviceInfo) passed as argument."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (g_SerialDeviceList == NULL)
     {
         SERIAL_ERROR(("xserial_get_num_devices() should be called prior to calling this api."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (serialDeviceInfo->device.name == NULL)
     {
         SERIAL_ERROR(("NULL value (deviceInfo.device.name) passed as argument."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (deviceNumber > g_serialDeviceCount)
     {
         SERIAL_ERROR(("deviceNumber passed (%d) is greater than the total number of serial devices (%d)",deviceNumber,g_serialDeviceCount));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     SERIAL_LOCK();

     /* Traverse through the list to reach the corresponding device node */
     for (count=0,pSerialDevice=g_SerialDeviceList;((count<deviceNumber) && pSerialDevice);count++,pSerialDevice=pSerialDevice->next);

     /* Check if the device is still present or not */
     if (serial_is_device_present(pSerialDevice) == -1)
     {
         SERIAL_ERROR(("Serial device (%s) is no longer present in the system",pSerialDevice->deviceInfo.device.name));
         errno= ENODEV;
         SERIAL_HELPER_EXIT(-1);
         SERIAL_UNLOCK();
         return -1;
     }

     serialDeviceInfo->stopBits = pSerialDevice->deviceInfo.stopBits;
     serialDeviceInfo->parities = pSerialDevice->deviceInfo.parities;
     serialDeviceInfo->dataBits = pSerialDevice->deviceInfo.dataBits;
     serialDeviceInfo->flowControls = pSerialDevice->deviceInfo.flowControls;
     serialDeviceInfo->baudRates = pSerialDevice->deviceInfo.baudRates;
     serialDeviceInfo->readableLines = pSerialDevice->deviceInfo.readableLines;
     serialDeviceInfo->writeableLines = pSerialDevice->deviceInfo.writeableLines;
     strncpy(serialDeviceInfo->device.name,pSerialDevice->deviceInfo.device.name,serialDeviceInfo->device.length);
     serialDeviceInfo->device.length = strlen(pSerialDevice->deviceInfo.device.name);

     SERIAL_UNLOCK();

     SERIAL_HELPER_EXIT(0);
     return 0;
}

/**--------------------------------------------------------------------------------
 * @brief Return the details associated with a particular serial device, specified
 * by a device name.
 * Prerequisites: The API library is initialised.
 * Definitions and types: No further definitions or types for this function
 * @param [In] device - The serial device whose details are to be returned.
 * @param [Out] deviceInfo  - Pointer to the structure containing the information
 *                about the specified serial device.
 * Action: If any removable serial device is connected or disconnected during the
 * call, the function shall return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *-------------------------------------------------------------------------------*/
int32_t xserial_get_device_info_by_name(const DeviceName * const device, XSerialDeviceInfo * const serialDeviceInfo)
{
     serial_device_info_int_t *list;

     SERIAL_HELPER_ENTER();

     /* Check if the API library has already been initilised */
     if (g_serialHelperApiInit != 1)
     {
         SERIAL_ERROR(("Serial Helper library has not been initialised"));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (serialDeviceInfo == NULL || device == NULL)
     {
         SERIAL_ERROR(("NULL value (serialDeviceInfo or device) passed as argument."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if ((device->name == NULL) || (serialDeviceInfo->device.name == NULL))
     {
         SERIAL_ERROR(("NULL value (device.name) passed as argument."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     if (g_SerialDeviceList == NULL)
     {
         SERIAL_ERROR(("xserial_get_num_devices() should be called prior to calling this api."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     SERIAL_INFO(("Args: DeviceName = %s, length = %d ",device->name,device->length));

     SERIAL_LOCK();

     for (list=g_SerialDeviceList;list!=NULL;list=list->next)
     {
          if (strcmp(list->deviceInfo.device.name,device->name) == 0)
          {
              /* Check if the device is still present or not */
              if (serial_is_device_present(list) == -1)
              {
                  SERIAL_ERROR(("Serial device (%s) is no longer present in the system",list->deviceInfo.device.name));
                  errno= ENODEV;
                  SERIAL_UNLOCK();
                  SERIAL_HELPER_EXIT(-1);
                  return -1;
              }

              serialDeviceInfo->stopBits = list->deviceInfo.stopBits;
              serialDeviceInfo->parities = list->deviceInfo.parities;
              serialDeviceInfo->dataBits = list->deviceInfo.dataBits;
              serialDeviceInfo->flowControls = list->deviceInfo.flowControls;
              serialDeviceInfo->baudRates = list->deviceInfo.baudRates;
              serialDeviceInfo->readableLines = list->deviceInfo.readableLines;
              serialDeviceInfo->writeableLines = list->deviceInfo.writeableLines;
              strncpy(serialDeviceInfo->device.name,list->deviceInfo.device.name,list->deviceInfo.device.length);
              serialDeviceInfo->device.length = strlen(list->deviceInfo.device.name);
              SERIAL_UNLOCK();

              SERIAL_HELPER_EXIT(0);
              return 0;
          }
     }

     SERIAL_UNLOCK();

     SERIAL_ERROR(("Invalid DeviceName = %s passed. Device is not present in the list",device->name));
     /* Have to set the error no above whereever failure occurs */
     SERIAL_HELPER_EXIT(-1);
     return -1;
}

/**--------------------------------------------------------------------------------
 * @brief Open the serial device and return the file descriptor to the client.
 * Prerequisites: The API library is initialised.
 * Definitions and types: No further definitions or types for this function
 * @param [In] device - The serial device which has to be opened.
 * Action: If the removable serial device is disconnected during the call, the
 * function shall return -1 with errno set to ENODEV.
 * Open the serial device and return a file descriptor to the client. The file
 * descriptor can be used for reading/writing/polling on the serial device.
 * The API library should take care of setting the appropriate flags while opening the device.
 * Ex: O_NOCTTY, O_NDELAY etc.
 * Return values and error checking:
 *    Return a non-negative file descriptor to indicate SUCCESS or -1 to indicate an error,
 *    with errno set to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int xserial_open(const DeviceName * const device)
{
     int serialFD;
     serial_device_info_int_t *list;

     SERIAL_HELPER_ENTER();

     /* Check if the API library has already been initilised */
     if (g_serialHelperApiInit != 1)
     {
        SERIAL_ERROR(("Serial Helper library has not been initialised"));
        SERIAL_HELPER_EXIT(-1);
        return -1;
     }

     if (device == NULL)
     {
        SERIAL_ERROR(("NULL value (device) passed as argument."));
        SERIAL_HELPER_EXIT(-1);
        return -1;
     }

     if (device->name == NULL)
     {
         SERIAL_ERROR(("NULL value (device.name) passed as argument."));
         SERIAL_HELPER_EXIT(-1);
         return -1;
     }

     SERIAL_INFO(("Args: DeviceName = %s, length = %d ",device->name,device->length));

     SERIAL_LOCK();

     for (list=g_SerialDeviceList;list!=NULL;list=list->next)
     {
          if (strcmp(list->deviceInfo.device.name,device->name) == 0)
          {

              if (list->deviceFD != DEVICE_NOT_OPENED)
              {
                  SERIAL_ERROR(("Serial device (%s) is already opened fd = %d",list->deviceInfo.device.name,list->deviceFD));
                  SERIAL_UNLOCK();
                  errno = EPERM;
                  SERIAL_HELPER_EXIT(-1);
                  return -1;
              }

              /* TODO: For CDI Devices, we have to open them in NON_BLOCKING MODE */
              serialFD=SERIAL_OPEN(device->name,O_RDWR,O_NOCTTY);
              if (serialFD < 0)
              {
                  SERIAL_ERROR(("Opening the serial device (%s) failed. errno = %d",device->name,errno));
                  SERIAL_UNLOCK();
                  errno = ENODEV;
                  SERIAL_HELPER_EXIT(-1);
                  return -1;
              }

              list->deviceFD = serialFD;
              SERIAL_UNLOCK();
              SERIAL_HELPER_EXIT(serialFD);
              return serialFD;
          }
     }

     errno = ENODEV;
     SERIAL_UNLOCK();
     SERIAL_HELPER_EXIT(-1);
     return -1;
}

/*TODO: The return value of this api is changed to void from int32_t */
/**--------------------------------------------------------------------------------
 * @brief Close the previously opened serial device.
 * Prerequisites: The API library is initialised.
 *                The fd corresponds to a previously opened serial device using the
 *                api xserial_open.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * Action: Close the file descriptor obtained from a previous call to xserial_open
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
void xserial_close(const int fd)
{
    serial_device_info_int_t *list;

    SERIAL_HELPER_ENTER();

    SERIAL_INFO(("Args: Device fd = %d ",fd));

    /* Add code here */
    /* Check if the fd passed is valid - compare it with the fd's we are maintaining. */
    /* If valid, close it and reset the status of device in our deviceList */

    /* Check if the API library has already been initilised */
    if (g_serialHelperApiInit != 1)
    {
       SERIAL_ERROR(("Serial Helper library has not been initialised"));
       SERIAL_HELPER_EXIT(-1);
       return;
    }

    SERIAL_LOCK();

    for (list=g_SerialDeviceList;list!=NULL;list=list->next)
    {
         if (fd == list->deviceFD)
         {
              if ((list->deviceType == INTERNAL_SERIAL_RS232) ||(list->deviceType == USB_SERIAL_DEVICE))
              {
                  /* We have to restore the originnal settings before closing the device. */
                  tcsetattr(fd,TCSANOW,&(list->originalConfiguration));
              }
              SERIAL_CLOSE(list->deviceFD);
              SERIAL_UNLOCK();
              SERIAL_HELPER_EXIT(0);
              return;
         }
    }

    SERIAL_UNLOCK();

    /* Have to set the error no above whereever failure occurs */
    SERIAL_ERROR(("The fd (%d) passed to the function is invalid (does not match with our list of fds).",fd));
    SERIAL_HELPER_EXIT(-1);
    return;
}

/**--------------------------------------------------------------------------------
 * @brief Configure the serial device with the supplied params.
 * Prerequisites: The API library is initialised.
 *                The fd corresponds to the file descriptor returned in a call to
 *                the api xserial_open.
 *                The configuration parameters are queried previously in a call to
 *                xserial_get_device_info_by_num or xserial_get_device_info_by_name
 *                and only supported values are used.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [In] serialConfig - Pointer to the structure containing the configuration info.
 * Action: Configure the serial device with the supplied parameters.
 * If the serial device is disconnected during the call, the function shall
 * return -1 with errno set to ENODEV.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int32_t xserial_configure_device(const int fd, const XSerialConfiguration * const serialConfig)
{
    serial_device_info_int_t *list=NULL;
    int8_t isValidDevice = 0;
    int retVal=-1;

    SERIAL_HELPER_ENTER();

    if (g_serialHelperApiInit != 1)
    {
       SERIAL_ERROR(("Serial Helper library has not been initialised"));
       SERIAL_HELPER_EXIT(-1);
       return -1;
    }

    if (serialConfig == NULL)
    {
        SERIAL_ERROR(("NULL value (serialConfig) passed as argument."));
        SERIAL_HELPER_EXIT(-1);
        return -1;
    }

    SERIAL_LOCK();

    /* This code should not be commented/enabled in debug build alone, as we depend on the list */
    for (list=g_SerialDeviceList;list!=NULL;list=list->next)
    {
         if (fd == list->deviceFD)
         {
             isValidDevice = 1;
             break;
         }
    }

    do
    {
        if (isValidDevice == 0)
        {
            SERIAL_ERROR(("Invalid handle (fd = %d) passed as argument to the function (xserial_configure_device).",fd));
            break;
        }

        SERIAL_INFO(("Configuring the device: %s ",list->deviceInfo.device.name));
        SERIAL_INFO(("Args: Device fd = %d, stopBits = 0x%x, parity= 0x%x, dataBits =0x%x, flowcontrol = 0x%x, baudRate = 0x%x ",\
            fd,serialConfig->stopBits,serialConfig->parity,serialConfig->dataBits,serialConfig->flowControl,serialConfig->baudRate));

        if (!(serialConfig->stopBits & list->deviceInfo.stopBits))
        {
            SERIAL_ERROR(("Device (%s) :: Invalid value of stopBits (0x%x) passed as argument to the function (xserial_configure_device).",list->deviceInfo.device.name,serialConfig->stopBits));
            break;
        }

        if (!(serialConfig->parity & list->deviceInfo.parities))
        {
            SERIAL_ERROR(("Device (%s) :: Invalid value of parity (0x%x) passed as argument to the function (xserial_configure_device).",list->deviceInfo.device.name,serialConfig->parity));
            break;
        }

        if (!(serialConfig->dataBits & list->deviceInfo.dataBits))
        {
            SERIAL_ERROR(("Device (%s) :: Invalid value of databits (0x%x) passed as argument to the function (xserial_configure_device).",list->deviceInfo.device.name,serialConfig->dataBits));
            break;
        }

        if (!(serialConfig->flowControl & list->deviceInfo.flowControls))
        {
            SERIAL_ERROR(("Device (%s) :: Invalid value of flowcontrol (0x%x) passed as argument to the function (xserial_configure_device).",list->deviceInfo.device.name,serialConfig->flowControl));
            break;
        }

        if (!(serialConfig->baudRate & list->deviceInfo.baudRates))
        {
            SERIAL_ERROR(("Device (%s) :: Invalid value of baudRates (0x%x) passed as argument to the function (xserial_configure_device).",list->deviceInfo.device.name,serialConfig->baudRate));
            break;
        }

        retVal=serial_configure_device(list,serialConfig);

    }while(0);

    SERIAL_HELPER_EXIT(retVal);
    SERIAL_UNLOCK();
    return retVal;
}

/**--------------------------------------------------------------------------------
 * @brief Queries the state of serial port lines.
 * Prerequisites: The API library is initialised.
 *                The device is opened.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [Out] lines  - The status of the different serial lines.
 *                       Only those lines which are reported in device capabilities
 *                       as readable are valid.
 * Action: Returns the status of the Serial lines.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int32_t xserial_get_lines(const int fd, uint8_t * const lines)
{
    serial_device_info_int_t *pSerialDevice;
    SERIAL_HELPER_ENTER();

    SERIAL_INFO(("Args: lines  = 0x%x ",lines));

    *lines=0;

    SERIAL_LOCK();

    /* Get the serial device index corresponding to the serial device fd */
    pSerialDevice = serial_get_device_info_by_fd(fd);
    if ( pSerialDevice == NULL)
    {
        SERIAL_ERROR(("fd (%d) does not match with any of the device in the list of serial devices ",fd));
        SERIAL_HELPER_EXIT(-1);
        SERIAL_UNLOCK();
        errno=ENODEV;
        return -1;
    }

    if ((pSerialDevice->deviceType == INTERNAL_SERIAL_RS232) ||(pSerialDevice->deviceType == USB_SERIAL_DEVICE))
    {
        int status=0;
        int retVal;

        /* Get the current status of the serial port lines */
        retVal = ioctl(fd,TIOCMGET,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("Retrieving the serial line (fd = %d) status failed (TIOCMGET). errno = %d ",fd,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Serial line status = 0x%x ",status));

        /* We only have to return the status of readable lines here. Check if CTS is readable */
        if (pSerialDevice->deviceInfo.readableLines & XSERIAL_LINE_CTS)
        {
            if (status & TIOCM_CTS)
                *lines |= XSERIAL_LINE_CTS;
        }

        /* We only have to return the status of readable lines here. Check if DSR is readable */
        if (pSerialDevice->deviceInfo.readableLines & XSERIAL_LINE_DSR)
        {
            if (status & TIOCM_DSR)
                *lines |= XSERIAL_LINE_DSR;
        }
    }
#ifdef CDI_SERIAL_DEVICES_SUPPORTED
    else if (pSerialDevice->deviceType == CDI_SERIAL_DEVICE)
    {
        uint8_t status;
        int retVal;

        retVal = ioctl(fd,SERIAL_GET_LINES,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("ioctl SERIAL_GET_LINES returned failure for device (%s). errno = %d ",pSerialDevice->deviceInfo.device.name,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Serial line status = 0x%x ",status));

        /* We only have to return the status of readable lines here. Check if CTS is readable */
        if (pSerialDevice->deviceInfo.readableLines & XSERIAL_LINE_CTS)
        {
            if (status & SERIAL_LINE_CTS)
                *lines |= XSERIAL_LINE_CTS;
        }

        /* We only have to return the status of readable lines here. Check if DSR is readable */
        if (pSerialDevice->deviceInfo.readableLines & XSERIAL_LINE_DSR)
        {
            if (status & SERIAL_LINE_DSR)
                *lines |= XSERIAL_LINE_DSR;
        }
    }
#endif

    SERIAL_INFO(("Returning the serial line status. lines  = 0x%x ",lines));
    SERIAL_UNLOCK();
    SERIAL_HELPER_EXIT(0);
    return 0;
}

/*---------------------------------------------------------------------------------
 * @brief Sets the state of serial port lines.
 * Prerequisites: The API library is initialised.
 *                The device is opened and configured using the call xserial_configure_device.
 * Definitions and types: No further definitions or types for this function
 * @param [In] fd  - The file descriptor associated with the serial device.
 * @param [Out] lines  - Pointer to the required line values. This shall be a
 *                       combination of XSERIAL_LINE_* constants.
 *                       Only those lines which are reported in the device capabilities as
 *                       writable are valid.
 * Action: Set the status of the Serial lines.
 * Return values and error checking:
 *    Return 0 to indicate SUCCESS or -1 to indicate an error, with errno set
 *    to one of the following error conditions.
 *    ENODEV: No such device.
 *    EIO: I/O error.
 *    ENOMEM: Insufficient memory to complete the operation
 *-------------------------------------------------------------------------------*/
int32_t xserial_set_lines(const int fd, const uint8_t * const lines)
{
    int retVal=0;
    serial_device_info_int_t *pSerialDevice;

    SERIAL_HELPER_ENTER();
    SERIAL_INFO(("Args: lines  = 0x%x ",*lines));

    SERIAL_LOCK();

    /* Get the serial device index corresponding to the serial device fd */
    pSerialDevice = serial_get_device_info_by_fd(fd);
    if ( pSerialDevice == NULL)
    {
        SERIAL_ERROR(("fd (%d) does not match with any of the device in the list of serial devices ",fd));
        SERIAL_HELPER_EXIT(-1);
        SERIAL_UNLOCK();
        errno = ENODEV;
        return -1;
    }

    if (pSerialDevice->deviceConfiguration.flowControl & XSERIAL_FLOW_CONTROL_DSR_DTR)
    {
        SERIAL_ERROR(("When hardware flowcontrol (DSR_DTR) is enabled, clients cannot set the status of DTR line "));
        SERIAL_HELPER_EXIT(-1);
        SERIAL_UNLOCK();
        errno=EIO;
        return -1;
    }

    if (!(pSerialDevice->deviceInfo.writeableLines & *lines))
    {
        SERIAL_ERROR(("Invalid argument. Valid writable lines are 0x%x ",pSerialDevice->deviceInfo.writeableLines));
        SERIAL_HELPER_EXIT(-1);
        SERIAL_UNLOCK();
        errno=EIO;
        return -1;
    }

    if (pSerialDevice->deviceConfiguration.flowControl & XSERIAL_FLOW_CONTROL_RTS_CTS)
    {
        SERIAL_ERROR(("When hardware flowcontrol (RTS_CTS) is enabled, clients cannot set the status of RTS line "));
        SERIAL_HELPER_EXIT(-1);
        SERIAL_UNLOCK();
        errno=EIO;
        return -1;
    }

    if ((pSerialDevice->deviceType == INTERNAL_SERIAL_RS232) ||(pSerialDevice->deviceType == USB_SERIAL_DEVICE))
    {
        int status=0;

        /* Get the current line status of the serial port */
        retVal = ioctl(fd,TIOCMGET,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("Retrieving the serial line (fd = %d) status failed (TIOCMGET). errno = %d ",fd,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Current serial line status = 0x%x ",status));

        /* Check if the DTR pin is SET, if so raise the pin */
        if (*lines & (XSERIAL_LINE_DTR))
            status |= TIOCM_DTR;
        else
            status &= ~TIOCM_DTR;

        /* Check if the RTS pin is SET, if so raise the pin */
        if (*lines & XSERIAL_LINE_RTS)
            status |= TIOCM_RTS;
        else
            status &= ~TIOCM_RTS;

        /* Set the state of the Serial Port pins */
        retVal = ioctl(fd,TIOCMSET,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("Setting the serial line (fd = %d) failed (TIOCMSET). errno = %d ",fd,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Updated serial line status = 0x%x ",status));
    }
#ifdef CDI_SERIAL_DEVICES_SUPPORTED
    else if (pSerialDevice->deviceType == CDI_SERIAL_DEVICE)
    {
        uint8_t status=0;

        retVal = ioctl(fd,SERIAL_GET_LINES,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("ioctl SERIAL_GET_LINES returned failure for device (%s). errno = %d ",pSerialDevice->deviceInfo.device.name,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Current serial line status = 0x%x ",status));

        if (*lines & (XSERIAL_LINE_DTR))
            status |= SERIAL_LINE_DTR;
        else
            status &= ~SERIAL_LINE_DTR;

        if (*lines & XSERIAL_LINE_RTS)
            status |= SERIAL_LINE_RTS;
        else
            status &= ~SERIAL_LINE_RTS;

         retVal = ioctl(fd,SERIAL_SET_LINES,&status);
        if (retVal == -1)
        {
            SERIAL_ERROR(("ioctl SERIAL_SET_LINES returned failure for device (%s). errno = %d ",pSerialDevice->deviceInfo.device.name,errno));
            SERIAL_HELPER_EXIT(-1);
            SERIAL_UNLOCK();
            errno=EIO;
            return -1;
        }

        SERIAL_INFO(("Updated serial line status = 0x%x ",status));
    }
#endif

    SERIAL_UNLOCK();
    SERIAL_HELPER_EXIT(0);
    return 0;
}

#else  /* STUBS -> Compiled when FUSION_SERIAL_SUPPORTED is not defined */

#define SERIAL_STUB_INFO() \
    do { \
        printf("SERIAL_HELPER: Baseline %s ",SERIAL_HELPER_VERSION_STRING); \
        printf("FUSION_SERIAL_SUPPORTED macro not defined : Function is stubbed \n"); \
    }while(0)

/* empty implementation for all the serial helper API functions */
int32_t xserial_initialise(const int priority)  { SERIAL_STUB_INFO(); return -1;}
void xserial_terminate(void) { SERIAL_STUB_INFO(); return;}
int32_t xserial_get_num_devices(uint32_t * const numDevices) { SERIAL_STUB_INFO(); return -1;}
int32_t xserial_get_device_info_by_num(const uint32_t deviceNumber, XSerialDeviceInfo * const deviceInfo)
{
    SERIAL_STUB_INFO();
    return -1;
}
int32_t xserial_get_device_info_by_name(const DeviceName * const device, XSerialDeviceInfo * const serialDeviceInfo)
{
    SERIAL_STUB_INFO();
    return -1;
}
int xserial_open(const DeviceName * const device)  { SERIAL_STUB_INFO(); return -1;}
void xserial_close(const int fd) { SERIAL_STUB_INFO(); return;}
int32_t xserial_configure_device(const int fd, const XSerialConfiguration * const serialConfig)
{
    SERIAL_STUB_INFO();
    return -1;
}
int32_t xserial_get_lines(const int fd, uint8_t * const lines) { SERIAL_STUB_INFO(); return -1;}
int32_t xserial_set_lines(const int fd, const uint8_t * const lines) { SERIAL_STUB_INFO(); return -1;}
#endif

#ifdef __cplusplus
};
#endif

