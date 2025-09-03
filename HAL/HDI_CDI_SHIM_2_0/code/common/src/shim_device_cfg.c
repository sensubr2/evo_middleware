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
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name     :  HDI to CDI Conversion Layer
*  File Name                  :  shim_device_cfg.c
*  Author                      :  vedhanayagamg
*  Originated                 :  04/Sep/2011
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vedhanayagamg $$Date:   04 09 2012   $*
******************************************************************************/
/*
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254, CI_255
CQ=>ULive01467869-> D2D compilation issue resolved for GET v3.29_CI_261
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_287
CQ=>ULive01487465 - removing klocwork warnings CI_300
CQ=>ULive01500585 - seg fault with device.cfg CI_309
Warning removal using CQ=>ULive01471113 -  CI_313
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=>ULive01467901-If few parameters deleted /entered junk characters in the device info of device.cfg file, segmentation fault is observed -CI_398
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "osw_pnp.h"
#include "shim_debug.h"

#include "serial.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(DEVICE_CFG_SHIM)
XDEBUG_DEFINE_FILE("shim_debug_cfg.c", DEVICE_CFG_SHIM)
static const char *shim_ver = "DEVICE_CFG_SHIM 2.0";
SHIM_XDebugLog(deviceCfg, DEVICE_CFG_SHIM)    
#endif

SHIM_DEVICE_CFG gstDeviceCfg;
BOOLEAN isDeviceCfgRead = FALSE;

#if defined(SHIM_CONFIG_RS232_SUPPORTED) && !defined(SHIM_USE_CDI_SERIAL_DEVICE)
SHIM_SERIAL_CFG gstSerialCfg;
#endif

static void DeviceCfg_ParseDeviceConfigToken(const char *leftString, const char *rightString);
static void DeviceCfg_GetPrimaryToken(const char *str,pfn_ParseDeviceConfigToken *parseToken);
static void DeviceCfg_GetDeviceConfigToken(DEVICE_CFG_TOKEN_TYPE tokenType, const char *str, USHORT *secondaryToken);

#ifdef SHIM_CONFIG_RS232_SUPPORTED
static void DeviceCfg_ParseSerialConfigToken(const char *leftString, const char *rightString);
static void DeviceCfg_GetSerialConfigToken(SERIAL_CFG_TOKEN_TYPE tokenType, const char *str, UBYTE *secondaryToken);
static void DeviceCfg_GetSerialConfigBaudRateToken(SERIAL_CFG_TOKEN_TYPE tokenType, const char *str, USHORT *secondaryToken);
#endif
static void DeviceCfg_GetStringLR(const char *line, char *leftString, char *rightString);
static char *DeviceCfg_GetStringConfig(char *str, char *new_str);
static char *DeviceCfg_GetHexDigitConfig(char *str, USHORT *value);
static char *DeviceCfg_GetDecimalDigitConfig(char *str, USHORT *value);

#ifdef BOGUS /* future use */
static char *DeviceCfg_GetDecimalSignedIntegerConfig(char *str, int *value);
#endif

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
extern void SHIMUpdateUsbDeviceConfig(ULONG dev_index, OSW_USB_DEVICE_CONFIG_INFO usbConfig);
extern void SHIMUpdateMaxPnpDevices(USHORT numOfDevices);
extern void SHIMResetUsbConfig(void);
#if defined(SHIM_USB_MODEM_SUPPORT)
extern void SHIMUpdateUsbModemDeviceConfig(USHORT dev_index, OSW_USB_DEVICE_CONFIG_INFO usbModemConfig);
#endif /* SHIM_USB_MODEM_SUPPORT*/
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT || SHIM_USB_TUNER_SUPPORT*/            

void SHIMReadDeviceConfig(void);

static void DeviceCfg_ParseDeviceConfigToken(const char *leftString, const char *rightString)
{
    USHORT secondaryToken;
    char deviceType[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char bustype[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0}; 
    char devName[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) && defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)
	char msgContent[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
	char serialDevice[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
#endif	

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT)  || defined(SHIM_USBCAM_DEVICE_SUPPORT)
#ifdef SHIM_USB_MODEM_SUPPORT
    static ULONG usbModemDeviceCount = 0;
#endif    
    OSW_USB_DEVICE_CONFIG_INFO usbConfig;
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT || SHIM_USB_TUNER_SUPPORT*/            

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"DEVICE_CONFIG: L[%s] R[%s]",leftString, rightString);
    DeviceCfg_GetDeviceConfigToken(TOKEN_DEVICE_CONFIG, leftString, &secondaryToken);
        
    switch(secondaryToken)
    {
        case NUMBER_OF_DEVICE_INFO:
            rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.NumOfDevices);       
            DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"%s file: number of device(s): %d",DEVICE_CFG_FILE_NAME,gstDeviceCfg.NumOfDevices);
            
#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
            SHIMUpdateMaxPnpDevices(gstDeviceCfg.NumOfDevices);
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT || SHIM_USB_TUNER_SUPPORT*/

            gstDeviceCfg.pstDeviceConfig = (SHIM_DEVICE_CFG_INFO*) malloc(gstDeviceCfg.NumOfDevices *sizeof(SHIM_DEVICE_CFG_INFO));
            gstDeviceCfg.deviceReadIndex = 0;                     
            break;
            
        case DEVICE_INFO:
			if(gstDeviceCfg.deviceReadIndex < gstDeviceCfg.NumOfDevices)
			{
				DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"DEVICE INDEX IS %d",gstDeviceCfg.deviceReadIndex);

				rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, deviceType);
				 
				DeviceCfg_GetDeviceConfigToken(
						 TOKEN_DEVICE_TYPE,
						 deviceType,
						 (USHORT*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype);
			 
				rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, bustype);
		 
				DeviceCfg_GetDeviceConfigToken(
						 TOKEN_BUS_TYPE,
						 bustype,
						 &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.busType);

				rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, devName);
				 
				strcpy((char*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].deviceName,devName);

				rightString = (char*)DeviceCfg_GetHexDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.vendor_id);
				rightString = (char*)DeviceCfg_GetHexDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.product_id);
				rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.device_class);
				rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.sub_class);
				rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.protocol);            

				if (OSW_USB_DEV_TYPE_MODEM == gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype)
				{
					rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.configIndex);
					DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH," ********DEVICE_INFO:configIndex:[%d]*****",
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.configIndex);

#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) && defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)							
					rightString = (char*)DeviceCfg_GetHexDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_vendor_id);
					rightString = (char*)DeviceCfg_GetHexDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_product_id);							
					rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.active_interface);
					rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, msgContent);
					strcpy((char*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.message_content,msgContent);
					rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, serialDevice);
					strcpy((char*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.serial_device,serialDevice);
					DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH," ********DEVICE_INFO:target_vendor_id:[0x%X] target_product_id:[0x%X] active_interface:[0x%X]*****",
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_vendor_id,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_product_id,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.active_interface);
							
					DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH," ********DEVICE_INFO:message_content:[%s]*****",
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.message_content);		
#endif							
				}	
				 
				DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH," ********DEVICE_INFO:devName:[%s],DevType[%d],busType[%d],%lx,%lx,%d,%d,%d *******",
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].deviceName,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.busType,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.vendor_id,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.product_id,   
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.device_class,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.sub_class,        
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.protocol);

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
				DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"DEVICE INDEX IS %d",gstDeviceCfg.deviceReadIndex);
				
				usbConfig.usb_devtype = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype;
				usbConfig.vendor_id = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.vendor_id;
				usbConfig.product_id = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.product_id;
				usbConfig.device_class = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.device_class;
				usbConfig.sub_class = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.sub_class;
				usbConfig.protocol = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.protocol;
				
				if (OSW_USB_DEV_TYPE_MODEM == gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype)
				{
					usbConfig.configIndex = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.configIndex;
#if defined(SHIM_USB_HOTPLUG_NETWORK_SUPPORT) && defined(SHIM_USB_MODEM_INFO_IN_SHIM_CONFIG)					
					usbConfig.modem_config_data.target_vendor_id = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_vendor_id;
					usbConfig.modem_config_data.target_product_id = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_product_id;
					usbConfig.modem_config_data.active_interface = gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.active_interface;
					strcpy((char*)&usbConfig.modem_config_data.message_content, (char*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.message_content);					
					strcpy((char*)&usbConfig.modem_config_data.serial_device, (char*)&gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.serial_device);					
			
				DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH," ********MODE SWITCH_DATA******* target_vendor_id [0x%X]  target_product_id [0x%X] active_interface [%d] message_content [%s]",
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_vendor_id,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.target_product_id,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.active_interface,
							gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.modem_config_data.message_content);					
#endif							
				}				
				else
				{
					usbConfig.configIndex = 0;
				}				
				
				SHIMUpdateUsbDeviceConfig(gstDeviceCfg.deviceReadIndex, usbConfig);

#ifdef SHIM_USB_MODEM_SUPPORT
				if(gstDeviceCfg.pstDeviceConfig[gstDeviceCfg.deviceReadIndex].device.devtype == OSW_USB_DEV_TYPE_MODEM)
				{
					SHIMUpdateUsbModemDeviceConfig(usbModemDeviceCount, usbConfig);
					++usbModemDeviceCount;
				}
#endif 
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT || SHIM_USB_TUNER_SUPPORT*/
				
				++gstDeviceCfg.deviceReadIndex;
			}
			else
			{
				DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_ERROR,
					"cant read!deviceReadIndex:%d NumOfDevices:%d", gstDeviceCfg.deviceReadIndex,gstDeviceCfg.NumOfDevices);
			}
            break;
        case DEVICE_CFG_INVALID_TOKEN:
        default:
            break;
    }

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,""); 
    return; 
}


#ifdef SHIM_CONFIG_RS232_SUPPORTED
static void DeviceCfg_ParseSerialConfigToken(const char *leftString, const char *rightString)
{
    UBYTE secondaryToken;
    char parityType[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char dataBitType[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char stopBitType [DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char baudRateType[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char flowControlType[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
    char serialDevName[DEVICE_CFG_MAX_TOKEN_STR_LEN] = {0};
            
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"SERIAL_CONFIG: L[%s] R[%s]",leftString, rightString);
    
    DeviceCfg_GetSerialConfigToken(TOKEN_SERIAL_CONFIG, leftString, &secondaryToken);
    
    switch(secondaryToken)
    {
        case NUMBER_OF_SERIAL_INFO:                    
            rightString = (char*)DeviceCfg_GetDecimalDigitConfig((char*)rightString, &gstSerialCfg.NumOfDevices); 
            DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"%s file: number of device(s): %d",DEVICE_CFG_FILE_NAME,gstSerialCfg.NumOfDevices);
  
            gstSerialCfg.pstSerialConfig = (SHIM_SERIAL_DEVICE_CFG*) malloc(gstSerialCfg.NumOfDevices *sizeof(SHIM_SERIAL_DEVICE_CFG));
            gstSerialCfg.deviceReadIndex = 0;
            break;
        case SERIAL_INFO:
            if(gstSerialCfg.deviceReadIndex < gstSerialCfg.NumOfDevices)
            {
                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, serialDevName);
                strcpy((char*)&gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].deviceName,serialDevName);

                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, parityType);                    
                DeviceCfg_GetSerialConfigToken(
                        TOKEN_PARITY_TYPE,
                                parityType,
                                &gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.parities);
                             
                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, dataBitType);                
                DeviceCfg_GetSerialConfigToken(
                        TOKEN_DATABIT_TYPE,
                                dataBitType,
                                &gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.dataBits);
                             
                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, stopBitType);                          
                DeviceCfg_GetSerialConfigToken(
                        TOKEN_STOPBIT_TYPE,
                        stopBitType,
                        &gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.stopBits); 

                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, baudRateType);
                DeviceCfg_GetSerialConfigBaudRateToken(
                        TOKEN_BAUDRATE_TYPE,
                        baudRateType,
                        &gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.baudRates); 

                rightString = (char*)DeviceCfg_GetStringConfig((char*)rightString, flowControlType);
                DeviceCfg_GetSerialConfigToken(
                        TOKEN_FLOWCONTROL_TYPE,
                                flowControlType,
                                &gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.flowControls); 

                DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"\n\n ********SERIAL_INFO:devName:[%s], parities[%#x], dataBits[%#x], stopBits[%#x], flowControls[%#x], baudRates[%#x]*******\n\n",
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].deviceName,
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.parities,
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.dataBits,
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.stopBits,
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.flowControls,
                            gstSerialCfg.pstSerialConfig[gstSerialCfg.deviceReadIndex].serialConfig.baudRates);
                    
                ++gstSerialCfg.deviceReadIndex;
            }
            else
            {
                DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_ERROR,
                            "cant read!deviceReadIndex:%d NumOfDevices:%d", gstDeviceCfg.deviceReadIndex,gstDeviceCfg.NumOfDevices);
            }
            break;

        case DEVICE_CFG_INVALID_TOKEN:
        default:
        break;
    }
    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,""); 
    return; 
}
#endif
    

/* This function checks the token string and returns a token integer */
static void DeviceCfg_GetPrimaryToken(const char *str, pfn_ParseDeviceConfigToken *parseToken)
{
    UBYTE tokenIndex;
    DEVICE_CFG_PRIMARY_TOKEN acPrimaryToken[] = /* Token information to parse the device.cfg file */
            {
              {"DEVICE_CONFIG", (pfn_ParseDeviceConfigToken)DeviceCfg_ParseDeviceConfigToken}
#ifdef SHIM_CONFIG_RS232_SUPPORTED
            , {"SERIAL_CONFIG",(pfn_ParseDeviceConfigToken)DeviceCfg_ParseSerialConfigToken}
#endif
            };
   
    for (tokenIndex=0;tokenIndex<(sizeof(acPrimaryToken)/sizeof(acPrimaryToken[0]));tokenIndex++)
    {
        if (strstr (str,acPrimaryToken[tokenIndex].tokenName) != NULL)
        {
            *parseToken = acPrimaryToken[tokenIndex].parseFunc;
            break;
        }
    }    

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_LOW,"primaryToken:%s, size:%d",
        acPrimaryToken[tokenIndex].tokenName,(sizeof(acPrimaryToken)/sizeof(acPrimaryToken[0]))); 
    return;
}

/* This function checks the token string and returns a token integer */
static void DeviceCfg_GetDeviceConfigToken(DEVICE_CFG_TOKEN_TYPE tokenType, const char *str, USHORT *secondaryToken)
{
    UBYTE tokenIndex;
    DEVICE_CFG_TOKEN_MAPPING acDeviceConfigToken[] = /* Token information to parse the device.cfg file */
                                                    {
                                                        {"NUMBER_OF_DEVICE_INFO",NUMBER_OF_DEVICE_INFO},
                                                        {"DEVICE_INFO",DEVICE_INFO}
                                                    };
    
    DEVICE_CFG_TOKEN_MAPPING astDeviceBusTokens[] = {
                                /* USB devices */
                                {"BUS_USB",OSW_BUS_TYPE_USB},    
                                {"BUS_SATA",OSW_BUS_TYPE_SATA},
                                {"BUS_RGMII",OSW_BUS_TYPE_RGMII}
                            };

    DEVICE_CFG_TOKEN_MAPPING astDeviceTypeTokens[] = {
                            /* USB devices */
                            {"USB_INVALID",OSW_USB_DEV_TYPE_INVALID},   
                            {"USB_MSD",OSW_USB_DEV_TYPE_MSD},
                            {"USB_WIFI",OSW_USB_DEV_TYPE_WIFI},     
                            {"USB_MODEM",OSW_USB_DEV_TYPE_MODEM},   
                            {"USB_ETHERNET",OSW_USB_DEV_TYPE_NETWORK},  
                            {"USB_TUNER",OSW_USB_DEV_TYPE_TUNER},   
                            {"USB_MIKE",OSW_USB_DEV_TYPE_SOUND},
                            {"USB_CAM",OSW_USB_DEV_TYPE_CAM},
                            /* internal devices */
                            {"INTERNAL_WIFI",DEVICE_CFG_TYPE_INTERNAL_WIFI},
                            {"INTERNAL_SERIAL",DEVICE_CFG_TYPE_INTERNAL_SERIAL}                                    
                            };
    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"tokenType:%d", tokenType);    

    *secondaryToken = DEVICE_CFG_INVALID_TOKEN;
    switch(tokenType)
    {
        case TOKEN_DEVICE_CONFIG:
            for (tokenIndex=0;tokenIndex<(sizeof(acDeviceConfigToken)/sizeof(acDeviceConfigToken[0]));tokenIndex++)
            {
                if (strstr (str,acDeviceConfigToken[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = acDeviceConfigToken[tokenIndex].tokenId;
                    
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_CONFIG-secondaryToken:%s\n", acDeviceConfigToken[tokenIndex].tokenName);
                    break;
                }
            }    
            break;  

        case TOKEN_BUS_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astDeviceBusTokens)/sizeof(astDeviceBusTokens[0]));tokenIndex++)
            {
                if (strstr (str,astDeviceBusTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astDeviceBusTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_BUS_TYPE-secondaryToken:%s\n", astDeviceBusTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;  

        case TOKEN_DEVICE_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astDeviceTypeTokens)/sizeof(astDeviceTypeTokens[0]));tokenIndex++)
            {
                if (strstr (str,astDeviceTypeTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astDeviceTypeTokens[tokenIndex].tokenId;
                     DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_TYPE-secondaryToken:%s\n", astDeviceTypeTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;  

        default:
            DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_WARNING,"token type : undefined!");
            break;
    }

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,"secondaryToken:%d", *secondaryToken);    
    return;
}

#ifdef SHIM_CONFIG_RS232_SUPPORTED
/* This function checks the token string and returns a token integer */
static void DeviceCfg_GetSerialConfigToken(SERIAL_CFG_TOKEN_TYPE tokenType, const char *str, UBYTE *secondaryToken)
{
    UBYTE tokenIndex;
    DEVICE_CFG_TOKEN_MAPPING acSerialConfigToken[] = /* Token information to parse the device.cfg file */
          {
            {"NUMBER_OF_SERIAL_INFO",NUMBER_OF_SERIAL_INFO},
            {"SERIAL_INFO",SERIAL_INFO}
          };
    
    DEVICE_CFG_TOKEN_MAPPING astSerialParityTokens[] = {
            {"SERIAL_PARITY_NONE",SERIAL_PARITY_NONE},     
             {"SERIAL_PARITY_ODD",SERIAL_PARITY_ODD},
            {"SERIAL_PARITY_EVEN",SERIAL_PARITY_EVEN}
          };

    DEVICE_CFG_TOKEN_MAPPING astSerialDataBitTokens[] = {
            {"SERIAL_DATA_BITS_7",SERIAL_DATA_BITS_7},     
            {"SERIAL_DATA_BITS_8",SERIAL_DATA_BITS_8}
          };

    DEVICE_CFG_TOKEN_MAPPING astSerialStopBitTokens[] = {
            {"SERIAL_STOP_BITS_0_5",SERIAL_STOP_BITS_0_5},     
            {"SERIAL_STOP_BITS_1",SERIAL_STOP_BITS_1},
            {"SERIAL_STOP_BITS_1_5",SERIAL_STOP_BITS_1_5},
            {"SERIAL_STOP_BITS_2",SERIAL_STOP_BITS_2}                     
          };

    DEVICE_CFG_TOKEN_MAPPING astSerialFlowControlTokens[] = {
                    {"SERIAL_FLOW_CONTROL_NONE", SERIAL_FLOW_CONTROL_NONE},
                    {"SERIAL_FLOW_CONTROL_XON_XOFF", SERIAL_FLOW_CONTROL_XON_XOFF},
                    {"SERIAL_FLOW_CONTROL_RTS_CTS", SERIAL_FLOW_CONTROL_RTS_CTS},
                    {"SERIAL_FLOW_CONTROL_DSR_DTR", SERIAL_FLOW_CONTROL_DSR_DTR}
                  };
    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"tokenType:%d", tokenType);    

    *secondaryToken = DEVICE_CFG_INVALID_TOKEN;
    switch(tokenType)
    {
        case TOKEN_SERIAL_CONFIG:
            for (tokenIndex=0;tokenIndex<(sizeof(acSerialConfigToken)/sizeof(acSerialConfigToken[0]));tokenIndex++)
            {
                if (strstr (str,acSerialConfigToken[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = acSerialConfigToken[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_CONFIG-secondaryToken:%s\n", acSerialConfigToken[tokenIndex].tokenName);
                    break;
                }
            }    
            break;    

        case TOKEN_PARITY_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astSerialParityTokens)/sizeof(astSerialParityTokens[0]));tokenIndex++)
            {
                if (strstr (str,astSerialParityTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astSerialParityTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_BUS_TYPE-secondaryToken:%s\n", astSerialParityTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;    

        case TOKEN_DATABIT_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astSerialDataBitTokens)/sizeof(astSerialDataBitTokens[0]));tokenIndex++)
            {
                if (strstr (str,astSerialDataBitTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astSerialDataBitTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_TYPE-secondaryToken:%s\n", astSerialDataBitTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;


        case TOKEN_STOPBIT_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astSerialStopBitTokens)/sizeof(astSerialStopBitTokens[0]));tokenIndex++)
            {
                if (strstr (str,astSerialStopBitTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astSerialStopBitTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_TYPE-secondaryToken:%s\n", astSerialStopBitTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;

        case TOKEN_FLOWCONTROL_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astSerialFlowControlTokens)/sizeof(astSerialFlowControlTokens[0]));tokenIndex++)
            {
                if (strstr (str,astSerialFlowControlTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken = astSerialFlowControlTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_TYPE-secondaryToken:%s\n", astSerialFlowControlTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;

        default:
            DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_WARNING,"token type : undefined!");
            break;
    }

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,"secondaryToken:%d", *secondaryToken);
    return;
}

static void DeviceCfg_GetSerialConfigBaudRateToken(SERIAL_CFG_TOKEN_TYPE tokenType, const char *str, USHORT *secondaryToken)
{
    UBYTE tokenIndex;
    
    DEVICE_CFG_TOKEN_MAPPING astSerialBaudRateTokens[] = {
                    {"SERIAL_BAUD_RATE_110", SERIAL_BAUD_RATE_110},
                    {"SERIAL_BAUD_RATE_300", SERIAL_BAUD_RATE_300},
                    {"SERIAL_BAUD_RATE_600", SERIAL_BAUD_RATE_600},
                    {"SERIAL_BAUD_RATE_1200", SERIAL_BAUD_RATE_1200},
                    {"SERIAL_BAUD_RATE_2400", SERIAL_BAUD_RATE_2400},
                    {"SERIAL_BAUD_RATE_4800", SERIAL_BAUD_RATE_4800},
                    {"SERIAL_BAUD_RATE_9600", SERIAL_BAUD_RATE_9600},
                    {"SERIAL_BAUD_RATE_19200", SERIAL_BAUD_RATE_19200},
                    {"SERIAL_BAUD_RATE_38400", SERIAL_BAUD_RATE_38400},
                    {"SERIAL_BAUD_RATE_57600", SERIAL_BAUD_RATE_57600},
                    {"SERIAL_BAUD_RATE_115200", SERIAL_BAUD_RATE_115200},
                    {"SERIAL_BAUD_RATE_230400", SERIAL_BAUD_RATE_230400},
                    {"SERIAL_BAUD_RATE_460800", SERIAL_BAUD_RATE_460800}
                  };    

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"tokenType:%d", tokenType);    

    *secondaryToken = DEVICE_CFG_INVALID_TOKEN;        
    switch(tokenType)
    {
        case TOKEN_BAUDRATE_TYPE:
            for (tokenIndex=0;tokenIndex<(sizeof(astSerialBaudRateTokens)/sizeof(astSerialBaudRateTokens[0]));tokenIndex++)
            {
                if (strstr (str,astSerialBaudRateTokens[tokenIndex].tokenName) != NULL)
                {
                    *secondaryToken= astSerialBaudRateTokens[tokenIndex].tokenId;
                    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"TOKEN_DEVICE_TYPE-secondaryToken:%s\n", astSerialBaudRateTokens[tokenIndex].tokenName);
                    break;
                }
            }    
            break;
        default:
            DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_WARNING,"token type : undefined!");
            break;
    }

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,"secondaryToken:%d", *secondaryToken);
    return;    
}

#endif


static void DeviceCfg_GetStringLR(const char *pcString, char *leftString, char *rightString)
{
    while(*pcString != '\0' && *pcString!= '=')
    {
        *leftString = *pcString;
        leftString++;
        pcString++;
    }

    if(*pcString== '=')
    {
        pcString++;
    }

    *leftString = '\0';
        
    while(*pcString != '\0'
        && *pcString != 0xA 
        && *pcString != 0xD) 
    {
        *rightString = *pcString;
        rightString++;
        pcString++;
    }  

    *rightString = '\0';
    return;
}

static char * DeviceCfg_GetStringConfig(char *str, char *new_str)
{
    char *tempNewStr = new_str;
    BOOLEAN isStringFound =FALSE;
       
    if(*str == '\"')
    {
        isStringFound = TRUE;
        str++;
    }
 
    if(isStringFound == FALSE)
    {
        *new_str = '\0';
        
        DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_FATAL,"wrong config!!   String shall be configured by \"\"   new_str: %s str:%s\n",new_str,str);
        
        return str;
    }

    while (*str != '\"' && *str != '\0')
    {
        *new_str = *str;
        new_str++;
        str++;
    }

    if (*str == '\"')
    {
        str++;
    }
    
    if(*str == ',')
    {
        str++;
    }
    
    *new_str = '\0';
    new_str = tempNewStr; 
   
    return str;
}

static char *DeviceCfg_GetHexDigitConfig(char *str, USHORT *value)
{
    BOOLEAN isHexFormatFound =FALSE;
    UBYTE hexMap[6] = {0xA,0xB,0xC,0xD,0xE,0xF};

    *value = 0;    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"");
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"INITIALLY STRING CONTAINS %s",str);
    if (*str == '0' && ((*(str +1) == 'X') ||(*(str +1) == 'x')))
    {
        isHexFormatFound = TRUE;
        str+=2;
    }

    if (isHexFormatFound == FALSE)
    {
        DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_FATAL,"wrong config!!   hex shall be configured by 0x or 0X  value: %d str:%s\n",*value,str);    
        return str;
    }
    
    while (*str != ',' && *str != '\0')
    {
        if ((*str <= '9') && (*str >= '0'))
        {
            *value = (*value <<4) + *str - '0';
        }
        else if (((*str >= 'A')||(*str >= 'a')) && ((*str <='F') || (*str <='f')))
        {
            if((*str >='a')&&(*str <= 'f'))
            {
                *str=*str-32;
            }

            if((*str-'A') < sizeof(hexMap))
            {    
            *value = (*value <<4) + hexMap[*str-'A'];
        }
        }
        else
        {
            break;
        }
        str++;
    }

    if(*str == ',')
    {
        str++;
    }
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"value is %d; STRING:%s",*value,str);
    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,"");
    return str;
}

static char *DeviceCfg_GetDecimalDigitConfig(char *str, USHORT *value)
{
    *value = 0;
    
    while (*str != ',' && *str != '\0')
    {
        if (*str <= '9' && *str >= '0')
        {
            *value = (*value *10) + *str - '0';
        }
        else
        {
            break;
        }
    
        str++;
    }
    
    if(*str == ',')
    {
        str++;
    }
    
    return str;
}

#ifdef BOGUS /* future use */
static char *DeviceCfg_GetDecimalSignedIntegerConfig(char *str, int *value)
{
    BOOLEAN negate = FALSE;
    *value = 0;

    if (*str == '-')
    {
        negate = TRUE;
        str++;
    }
    
    while (*str != ',' && *str != '\0')
    {
        if (*str <= '9' && *str >= '0')
        {
            *value = (*value *10) + *str - '0';
        }
        else
        {
            break;
        }
    
        str++;
    }
    
    if (negate)
    {
        *value = -1 * (*value);
    }

    if(*str == ',')
    {
        str++;
    }
    
    return str;
}
#endif


void SHIMReadDeviceConfig(void)
{  
    int errStatus = OK; 
    FILE *fp;
    char *str;
    char line[DEVICE_CFG_FILE_LINE_LEN];
    char rightString[DEVICE_CFG_FILE_LINE_LEN];    
    char leftString[DEVICE_CFG_MAX_TOKEN_STR_LEN];
    pfn_ParseDeviceConfigToken parseToken = NULL; 

    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_ENTRY,"");
    fp = fopen(DEVICE_CFG_FILE_NAME,"r");   
    if (!fp)
    {
      DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_WARNING,"Opening the %s file failed", DEVICE_CFG_FILE_NAME);
      errStatus = NOT_OK; 
    }

    if (errStatus != NOT_OK)   
    {
        DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_DEBUG_HIGH,"Successfully opened the %s file",DEVICE_CFG_FILE_NAME);

#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) || defined(SHIM_USB_TUNER_SUPPORT) || defined(SHIM_USBCAM_DEVICE_SUPPORT)
        SHIMResetUsbConfig();
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT || SHIM_USB_MODEM_SUPPORT || SHIM_USB_TUNER_SUPPORT*/            

        while(fgets(line,DEVICE_CFG_FILE_LINE_LEN,fp))
        {
            str=line;
            
            if (*line == '#') /* comments */
            {
              continue; /* skip the line */
            }
            else if(*line == '[') /* primary token */
            {
               DeviceCfg_GetPrimaryToken(str,&parseToken);
            }
            else if (*line == '{' 
                        || *line == '(' 
                        || *line == '<') /* secondary token  */
            {           
                DeviceCfg_GetStringLR(str,leftString,rightString);
                if(parseToken != NULL)
                {
                    (*parseToken)(leftString,rightString);
                }
            }
            else
            {
                continue; /* skip the line - for empty line or unreadable config */
            }
        }
      
        fclose(fp);        
        isDeviceCfgRead = TRUE;
    }
    
    DEVICE_CFG_DBG(COMPONENT_DEVICE_CFG,SHIM_LOG_INTERNAL_EXIT,"errStatus:%d, isDeviceCfgRead:%d", errStatus,isDeviceCfgRead);       
    return;
}

