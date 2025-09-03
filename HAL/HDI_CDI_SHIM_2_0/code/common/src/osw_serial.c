/*****************************************************************************

*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name                  :  osw_serial.c
*  Author                      :  vedhanayagamg
*  Originated                 :  Jan 3 2012
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vedhanayagamg    $$Date:   Jan 3 2012 14:14:00  $
******************************************************************************/
/*
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM -v2.48
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
*/
#ifdef STBS
#include <stdio.h>				/* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif

#if defined (SHIM_USB_MODEM_SUPPORT) || defined (SHIM_CONFIG_RS232_SUPPORTED)

#include "osw_serial.h"
#include "ucos.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "shim_modem.h"

#include <net/if.h>
#include "nds/xserial.h"


XSerialDeviceInfo tmpDeviceInfo;


HDI_STATUS SHIM_InitialiseSerialDevices(void)
{
    HDI_STATUS status=OK;
    int res =0;
    static bool serial_initialised = FALSE;
    
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");    
    do
    {

        if (serial_initialised == TRUE)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"serial device initialised");
			break;
        }
        /* Initialize the serial helper */
        res = xserial_initialise(SERIAL_HELPER_DEVICE_PRIORITY);
        if(res != 0)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xserial_initialise failed, returned %d",res);
            status = NOT_OK;
            break;
        }
        if (tmpDeviceInfo.device.name == NULL)
        {
            tmpDeviceInfo.device.name = (char*) malloc (NDS_MAX_DEV_LENGTH);
			tmpDeviceInfo.device.length = NDS_MAX_DEV_LENGTH;
            if (tmpDeviceInfo.device.name == NULL)
            {
                USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"malloc failed, size %d",(NDS_MAX_DEV_LENGTH));
                status = NOT_OK;
                break;                
            }
			serial_initialised = TRUE;
        }
    }while (0);
	
    
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status :%d",status);
    return status;
}

HDI_STATUS SHIM_SerialGetNumberOfDevices(ULONG* numDevices)
{
    int32_t errCode = OK;  
    uint32_t tmpNumDevices;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    

    if (NULL == numDevices)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments");                        
        errCode = NOT_OK;               
    }
    
    errCode = xserial_get_num_devices(&tmpNumDevices);

    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get number of serial devices, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    
    *numDevices = tmpNumDevices;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"tmpNumDevices: %d, errCode: %d", *numDevices, errCode);    

    return errCode;    
}

HDI_STATUS SHIM_SerialGetDeviceInfoByNumber(ULONG deviceNumber, OSW_PNP_SERIAL_DEVICE_INFO* deviceInfo)
{
    int32_t errCode = OK;  

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"deviceNumber: %d", deviceNumber);    

    if (NULL == deviceInfo)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: deviceInfo");
        return NOT_OK;               
    }

    if (NULL == deviceInfo->device.name)            
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: deviceInfo-> device");
        return NOT_OK;               
    }

    if (tmpDeviceInfo.device.name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tmpDeviceInfo is NULL");
        return NOT_OK;                   
    }
   
    errCode = xserial_get_device_info_by_num(deviceNumber, &tmpDeviceInfo);

    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get serial device info by device number, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        deviceInfo->stopBits   = tmpDeviceInfo.stopBits;
        deviceInfo->parities   = tmpDeviceInfo.parities;
        deviceInfo->dataBits   = tmpDeviceInfo.dataBits;
        deviceInfo->flowControls   = tmpDeviceInfo.flowControls;
        deviceInfo->baudRates   = tmpDeviceInfo.baudRates;
        deviceInfo->readableLines   = tmpDeviceInfo.readableLines;
        deviceInfo->writeableLines   = tmpDeviceInfo.writeableLines;
#ifdef ENABLE_LP64_SUPPORT
		strncpy (deviceInfo->device.name, (char*)tmpDeviceInfo.device.name, strlen(tmpDeviceInfo.device.name)+1);//unterminated string copy
#else
        strncpy (deviceInfo->device.name, (char*)tmpDeviceInfo.device.name, strlen(tmpDeviceInfo.device.name));
#endif /*ENABLE_LP64_SUPPORT */
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo: deviceName[%s] stopBits[%#x] parities[%#x] dataBits[%#x]",
            deviceInfo->device.name, deviceInfo->stopBits, deviceInfo->parities, deviceInfo->dataBits);        

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo: flowControls[%#x] baudRates[%#x] readableLines[%#x] writeableLines[%#x]", 
            deviceInfo->flowControls, deviceInfo->baudRates, deviceInfo->readableLines, deviceInfo->writeableLines);        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d",  errCode);    

    return errCode;    
}    

HDI_STATUS SHIM_SerialGetDeviceInfoByName(DeviceName device, OSW_PNP_SERIAL_DEVICE_INFO* deviceInfo)
{
    int32_t errCode = OK;  

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    

    if (NULL == deviceInfo)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: deviceInfo");
        return NOT_OK;               
    }

    if (NULL == deviceInfo->device.name )            
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: deviceInfo->device.name");
        return NOT_OK;               
    }

    if (tmpDeviceInfo.device.name == NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tmpDeviceInfo is NULL");
        return NOT_OK;                   
    }

    errCode = xserial_get_device_info_by_name(&device, &tmpDeviceInfo);

    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get serial device info by device name, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        deviceInfo->stopBits   = tmpDeviceInfo.stopBits;
        deviceInfo->parities   = tmpDeviceInfo.parities;
        deviceInfo->dataBits   = tmpDeviceInfo.dataBits;
        deviceInfo->flowControls   = tmpDeviceInfo.flowControls;
        deviceInfo->baudRates   = tmpDeviceInfo.baudRates;
        deviceInfo->readableLines   = tmpDeviceInfo.readableLines;
        deviceInfo->writeableLines   = tmpDeviceInfo.writeableLines;

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo: flowControls[%#x] baudRates[%#x] readableLines[%#x] writeableLines[%#x]", 
            deviceInfo->flowControls, deviceInfo->baudRates, deviceInfo->readableLines, deviceInfo->writeableLines);  
#ifdef ENABLE_LP64_SUPPORT
        strncpy (deviceInfo->device.name, (char*)tmpDeviceInfo.device.name, strlen(tmpDeviceInfo.device.name)+1);
#else /*illegal cause of memaccess voilation*/
		strncpy (deviceInfo->device.name, (char*)tmpDeviceInfo.device.name, sizeof(tmpDeviceInfo.device.name));
#endif /*ENABLE_LP64_SUPPORT */
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo: deviceName[%s] stopBits[%#x] parities[%#x] dataBits[%#x]",
            deviceInfo->device.name, deviceInfo->stopBits, deviceInfo->parities, deviceInfo->dataBits);        

        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo: flowControls[%#x] baudRates[%#x] readableLines[%#x] writeableLines[%#x]", 
            deviceInfo->flowControls, deviceInfo->baudRates, deviceInfo->readableLines, deviceInfo->writeableLines);        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);    

    return errCode;    
}    


HDI_STATUS SHIM_SerialOpenDevice(DeviceName device, int32_t *fd)
{
    int32_t errCode = OK;
    int32_t tmpFd = -1;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"" );    
  
    tmpFd = xserial_open(&device);

    if (tmpFd < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open serial device, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        *fd = tmpFd;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Serial device Opened! fd[%d]", *fd );        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status[%d]", errCode); 

    return errCode;    
}

HDI_STATUS SHIM_SerialConfigureDevice(int32_t fd, OSW_PNP_SERIAL_DEVICE_CONFIG* serialConfig)
{
    int32_t errCode = OK;  
    XSerialConfiguration tmpDeviceConfigInfo;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    

    if (NULL == serialConfig)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: deviceInfo");
        return NOT_OK;               
    }

    if (-1 == fd )            
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Device fd");
        return NOT_OK;               
    }

    memset(&tmpDeviceConfigInfo,0,sizeof(tmpDeviceConfigInfo));

    tmpDeviceConfigInfo.stopBits        =   serialConfig->stopBits;
    tmpDeviceConfigInfo.parity          =   serialConfig->parity;
    tmpDeviceConfigInfo.dataBits        =   serialConfig->dataBits;
    tmpDeviceConfigInfo.flowControl     =   serialConfig->flowControl;
    tmpDeviceConfigInfo.baudRate        =   serialConfig->baudRate;
    
    errCode = xserial_configure_device(fd, &tmpDeviceConfigInfo);
    
    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure serial device info by device name, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DeviceInfo:  stopBits[%#x] parity[%#x] dataBits[%#x] flowControl[%#x] baudRate[%#x]", 
            serialConfig->stopBits, serialConfig->parity, serialConfig->dataBits,serialConfig->flowControl, serialConfig->baudRate);        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);    

    return errCode;    
}

HDI_STATUS SHIM_SerialGetLines(int32_t fd, UBYTE* lines)
{
    int32_t errCode = OK;
    uint8_t tmpLines;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    

    if (NULL == lines)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: lines");
        return NOT_OK;               
    }
    
    if (-1 == fd ) 
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Device fd");
        return NOT_OK;               
    }
    
    errCode = xserial_get_lines(fd, &tmpLines);
    
    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get number of lines, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        *lines = tmpLines;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," lines[0x%X] tmpLines[0x%X]", *lines, tmpLines);        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);    

    return errCode;    
}

HDI_STATUS SHIM_SerialSetLines(int32_t fd, UBYTE* lines)
{
    int32_t errCode = OK;
    uint8_t tmpLines;

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    

    if (NULL == lines)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL value passed as arguments: lines");
        return NOT_OK;               
    }
    
    if (-1 == fd ) 
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Device fd");
        return NOT_OK;               
    }

    tmpLines = *lines;
    USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lines to set [0x%X]", *lines );        

    errCode = xserial_set_lines(fd, lines);
    
    if (errCode < 0)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set number of lines, errno:%d(%s)", errno, strerror(errno));
        errCode = NOT_OK;            
    }
    else
    {
        *lines = tmpLines;
        USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lines[0x%X]", *lines );        
    }

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"errCode: %d", errCode);    

    return errCode;    
}
    
HDI_STATUS SHIM_SerialCloseDevice(int32_t fd)
{
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"" );    

    if (-1 == fd)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device fd");
        return NOT_OK;               
    }
    
    xserial_close(fd);

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Serial device Closed!"); 

    return OK;    
}    

#endif /* SHIM_USB_MODEM_SUPPORT */


