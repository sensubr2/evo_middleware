/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : core genie functions to support Genie test
*  File Name           : core_genie.c
*  Author              : Basawaraj P
*  Originated          : 06/05/2014
*
*  Description         : This file contains the functions of MW to support Genie
*                        testing.
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <time.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* HDI_CDI_SHIM_2_0 included */
#ifdef CDI
#include "shim_genie.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apidev.h"

/* cmc-f includes */
#ifdef ENABLE_CMCF_SYSTEMCONFIG
#include "systemconfig.h"
#endif

/* Intermodule includes */
#include "coredbg.h"
#include "rtc.h"

/* Intramodule includes */
#include "core_genie.h"


#define GENIE_BOOTUP_CONFIG_FILE                      "bootConfig.cfg"

#define GENIE_BOOTUP_CONFIG_SECTION                       "bootConfig"
#define GENIE_BOOTUP_CONFIG_USB_MASS_STROAGE_KEY          "USBMS"
#define GENIE_BOOTUP_CONFIG_RF_KEY                        "RF"
#define GENIE_BOOTUP_CONFIG_ETHERNET_KEY                  "ETHERNET"

#define GENIE_BOOTUP_CONFIG_DEVICE_UNCONNECTED            "OFF"

#define GENIE_BOOTUP_CONFIG_MAX_VALUE_LEN    (32)
#define GENIE_ALL_PNP_DEVICES                (0xFF)


GENIE_CONFIG_PARAMS genie_config_params =   {
                                                TRUE /* SET_NW_MEDIA_CARRIER: to simulate ethernet removal use case */
                                            };

static BOOLEAN f_genie_bootup_rf_connected = TRUE;
static BOOLEAN f_genie_bootup_usb_ms_connected = TRUE;

static STATUS SimulateApiKeyToCdiKey(CORE_SHIM_KEY_TYPE key_type, 
                                    ULONG *api_key);
static STATUS SimulateDeviceInfo(CORE_SHIM_DEVICE_INFO *device_info);




/******************************************************************************
*
*  Function Name : SimulateApiKeyToCdiKey
*
*  Description   : function maps API key to CDI key.
*                   
*  Param[in]     : CORE_SHIM_KEY_TYPE key_type
*  Param[in/out] : ULONG *api_key
*
*  Return        : return status(OK on success, NOT_OK on fail)
*                          
******************************************************************************/
static STATUS SimulateApiKeyToCdiKey(CORE_SHIM_KEY_TYPE key_type, 
                                    ULONG *api_key)
{
    STATUS status = OK;
    ULONG temp_key = 0;


    temp_key = ((*api_key) & 0xFFFFF);  

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "SimulateApiKeyToCdiKey", 
                "*api_key:[0x%x] temp_key:[0x%x] -- Entry", *api_key, temp_key));
    
    switch(temp_key)
    {       
        case EV_IR_KEY_STANDBY:
            temp_key = USER_INPUT_KEY_STANDBY;
            break;

        case EV_IR_KEY_SELECT:
            temp_key = USER_INPUT_KEY_SELECT;
            break;

        case EV_IR_KEY_VOLUME_UP:
            temp_key = USER_INPUT_KEY_VOLUME_UP;
            break;

        case EV_IR_KEY_VOLUME_DN:
            temp_key = USER_INPUT_KEY_VOLUME_DOWN;
            break;

        case EV_IR_KEY_MUTE:
            temp_key = USER_INPUT_KEY_MUTE;
            break;

        case EV_IR_KEY_CHANNEL_UP:
            temp_key = USER_INPUT_KEY_CHANNEL_UP;
            break;

        case EV_IR_KEY_CHANNEL_DN:
            temp_key = USER_INPUT_KEY_CHANNEL_DOWN;
            break;

        case EV_IR_KEY_INTERACTIVE:
            temp_key = USER_INPUT_KEY_INTERACTIVE;
            break;

        case EV_IR_KEY_HELP:
            temp_key = USER_INPUT_KEY_HELP;
            break;

        case EV_IR_KEY_GUIDE:
            temp_key = USER_INPUT_KEY_GUIDE;
            break;

        case EV_IR_KEY_MOSAIC:
            temp_key = USER_INPUT_KEY_MOSAIC;
            break;

        case EV_IR_KEY_CANCEL:
            temp_key = USER_INPUT_KEY_CANCEL;
            break;

        case EV_IR_KEY_INFO:
            temp_key = USER_INPUT_KEY_INFO;
            break;

        case EV_IR_KEY_TV:
            temp_key = USER_INPUT_KEY_TV;
            break;

        case EV_IR_KEY_UP:
            temp_key = USER_INPUT_KEY_UP;
            break;

        case EV_IR_KEY_DOWN:
            temp_key = USER_INPUT_KEY_DOWN;
            break;

        case EV_IR_KEY_LEFT:
            temp_key = USER_INPUT_KEY_LEFT;
            break;

        case EV_IR_KEY_RIGHT:
            temp_key = USER_INPUT_KEY_RIGHT;
            break;

        case EV_IR_KEY_RED:
            temp_key = USER_INPUT_KEY_RED;
            break;

        case EV_IR_KEY_GREEN:
            temp_key = USER_INPUT_KEY_GREEN;
            break;

        case EV_IR_KEY_YELLOW:
            temp_key = USER_INPUT_KEY_YELLOW;
            break;

        case EV_IR_KEY_BLUE:
            temp_key = USER_INPUT_KEY_BLUE;
            break;

        case EV_IR_KEY_ZERO:
            temp_key = USER_INPUT_KEY_NUMERIC_ZERO;
            break;

        case EV_IR_KEY_ONE:
            temp_key = USER_INPUT_KEY_NUMERIC_ONE;
            break;

        case EV_IR_KEY_TWO:
            temp_key = USER_INPUT_KEY_NUMERIC_TWO;
            break;

        case EV_IR_KEY_THREE:
            temp_key = USER_INPUT_KEY_NUMERIC_THREE;
            break;

        case EV_IR_KEY_FOUR:
            temp_key = USER_INPUT_KEY_NUMERIC_FOUR;
            break;

        case EV_IR_KEY_FIVE:
            temp_key = USER_INPUT_KEY_NUMERIC_FIVE;
            break;

        case EV_IR_KEY_SIX:
            temp_key = USER_INPUT_KEY_NUMERIC_SIX;
            break;

        case EV_IR_KEY_SEVEN:
            temp_key = USER_INPUT_KEY_NUMERIC_SEVEN;
            break;

        case EV_IR_KEY_EIGHT:
            temp_key = USER_INPUT_KEY_NUMERIC_EIGHT;
            break;

        case EV_IR_KEY_NINE:
            temp_key = USER_INPUT_KEY_NUMERIC_NINE;
            break;

        case EV_IR_KEY_PLAY:
            temp_key = USER_INPUT_KEY_PLAY;
            break;

        case EV_IR_KEY_PAUSE:
            temp_key = USER_INPUT_KEY_PAUSE;
            break;

        case EV_IR_KEY_STOP:
            temp_key = USER_INPUT_KEY_STOP;
            break;

        case EV_IR_KEY_RECORD:
            temp_key = USER_INPUT_KEY_RECORD;
            break;

        case EV_IR_KEY_FASTFORWARD:
            temp_key = USER_INPUT_KEY_FAST_FORWARD;
            break;

        case EV_IR_KEY_PRIVATE_000:
            temp_key = USER_INPUT_KEY_PRIVATE_000;
            break;

        case EV_IR_KEY_PRIVATE_001:
            temp_key = USER_INPUT_KEY_PRIVATE_001;
            break;

        case EV_IR_KEY_PRIVATE_002:
            temp_key = USER_INPUT_KEY_PRIVATE_002;
            break;

        case EV_IR_KEY_PRIVATE_003:
            temp_key = USER_INPUT_KEY_PRIVATE_003;
            break;

        case EV_IR_KEY_PRIVATE_004:
            temp_key = USER_INPUT_KEY_PRIVATE_004;
            break;

        case EV_IR_KEY_PRIVATE_005:
            temp_key = USER_INPUT_KEY_PRIVATE_005;
            break;

        case EV_IR_KEY_PRIVATE_006:
            temp_key = USER_INPUT_KEY_PRIVATE_006;
            break;

        case EV_IR_KEY_PRIVATE_007:
            temp_key = USER_INPUT_KEY_PRIVATE_007;
            break;

        case EV_IR_KEY_PRIVATE_008:
            temp_key = USER_INPUT_KEY_PRIVATE_008;
            break;

        case EV_IR_KEY_PRIVATE_009:
            temp_key = USER_INPUT_KEY_PRIVATE_009;
            break;

        case EV_IR_KEY_PRIVATE_010:
            temp_key = USER_INPUT_KEY_PRIVATE_010;
            break;

        default:
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "SimulateApiKeyToCdiKey", "default: wrong api_key...."));
            
            status = NOT_OK;
            break;

    }

    if(0x000100000 & (*api_key))
    {
        temp_key |= 0x0010000;
    }   

    *api_key = temp_key;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "SimulateApiKeyToCdiKey", 
                "*api_key:[0x%x] status:[%u] -- Exit", *api_key, status));

    return (status);
}


/******************************************************************************
*
*  Function Name : SimulateDeviceInfo
*
*  Description   : function print or copies device info details.
*                   
*  Param[in]     : CORE_SHIM_DEVICE_INFO *device_info
*
*  Return        : return status(OK on success, NOT_OK on fail)
*                          
******************************************************************************/
static STATUS SimulateDeviceInfo(CORE_SHIM_DEVICE_INFO *device_info)
{
    STATUS status = NOT_OK;


    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "SimulateDeviceInfo", "device_type:[%d] -- Entry", 
            device_info->device_type));

    switch(device_info->device_type)
    {
        case CORE_USER_INPUT_DEVICE:
            status = SimulateApiKeyToCdiKey(
                        device_info->type.user_io_key.key_type,
                        (ULONG *)&(device_info->type.user_io_key.key_value));
            if(status != OK)
            {
                GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "SimulateDeviceInfo", 
                        "SimulateApiKeyToCdiKey, status:[%u]", status));
            }
            else
            {
                GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                        "SimulateDeviceInfo, user io key info", 
                        "device_type:[%d], key_value:[0x%x], key_type:[%d]", 
                        device_info->device_type,
                        device_info->type.user_io_key.key_value,
                        device_info->type.user_io_key.key_type));           
            }
            
            break;

        case CORE_RF_FRONT_END:
            /* CQ02380656: If on boot-up, RF was simulated to be not-connected,
               then override the RF event to connected. */
            if ((f_genie_bootup_rf_connected == FALSE) &&
                (device_info->type.rf_front_end.event == CORE_FRONT_END_LOCKED))
            {
                f_genie_bootup_rf_connected = TRUE;
                device_info->type.rf_front_end.event = CORE_FRONT_END_CONNECTED;
            }
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "SimulateDeviceInfo, RF front end info", 
                    "device_type:[%d], device_no:[%u], mode:[%u], event:[%d]", 
                    device_info->device_type,
                    device_info->type.rf_front_end.device_no,
                    device_info->type.rf_front_end.mode,
                    device_info->type.rf_front_end.event));

            status = OK;
            break;

        case CORE_HDMI_DEV_OUTPUT:
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "SimulateDeviceInfo, HDMI device output", 
                    "device_type:[%d], hdmi event:[%d]", 
                    device_info->device_type,
                    device_info->type.hdmi.event));

            status = OK;
            break;

        case CORE_PNP_DEVICE:
            /* CQ02380656: If on boot-up, PnP was simulated to be un-plugged,
               then override the device-no to 0xFF (GENIE_ALL_PNP_DEVICES) 
               so that SHIM can send all queued PnP events since boot-up. */
            if ((f_genie_bootup_usb_ms_connected == FALSE) &&
                (device_info->type.pnp_device.event == CORE_PNP_DEV_HOTPLUGGED))
            {
                f_genie_bootup_usb_ms_connected = TRUE;
                device_info->type.pnp_device.device_no = GENIE_ALL_PNP_DEVICES;
            }
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "SimulateDeviceInfo, pnp device info", 
                    "device_type:[%d], device_no:[%u], event:[%d]", 
                    device_info->device_type,
                    device_info->type.pnp_device.device_no,
                    device_info->type.pnp_device.event));

            status = OK;
            break;

        default:
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "SimulateDeviceInfo", "Invalid device_type"));
            break;
    }

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "SimulateDeviceInfo", "status:[%u] -- Exit", status));

    return (status);
}

/******************************************************************************
*
*  Function Name : GenieBootupConfigInit
*
*  Description   : Initializes devices based on boot-up configurations: 
*                  RF Front-End, PnP Devices and Ethernet
*                   
*  Param         : none
*
*  Return        :void
*                          
******************************************************************************/
void GenieBootupConfigInit (void)
{
#ifdef ENABLE_CMCF_SYSTEMCONFIG
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif
    char buffer[GENIE_BOOTUP_CONFIG_MAX_VALUE_LEN] = {0};
    uint32_t buffer_len = GENIE_BOOTUP_CONFIG_MAX_VALUE_LEN;
    SHIM_DEVICE_INFO shim_dev = {0};
    int ret_val = 0;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"GenieBootupConfigInit" , "Entry"));

#ifdef ENABLE_CMCF_SYSTEMCONFIG
    do
    {
        sys_status = SYSTEMCONFIG_Init();
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit",
                         "SYSTEMCONFIG_Init failed with status: [%u]", sys_status));
            break;
        }

        sys_status = SYSTEMCONFIG_OpenFile(GENIE_BOOTUP_CONFIG_FILE, &file_handle);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit"
                         "SYSTEMCONFIG_OpenFile failed: [%u], file: %s", 
                         sys_status, GENIE_BOOTUP_CONFIG_FILE));
            break;
        }

        /* Read RF Key Value */
        sys_status = SYSTEMCONFIG_GetStringValue(file_handle, GENIE_BOOTUP_CONFIG_SECTION, 
                                                 GENIE_BOOTUP_CONFIG_RF_KEY, 
                                                 &buffer_len, buffer);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit"
                         "SYSTEMCONFIG_GetStringValue failed for RF key: %s with status: [%u], file: %s",
                         sys_status, GENIE_BOOTUP_CONFIG_FILE));
        }
        else 
        {
            /* Check if RF FrontEnd needs to simulated to be disconnected. Set flag if required. */
            if (strcmp(buffer, GENIE_BOOTUP_CONFIG_DEVICE_UNCONNECTED) == 0)
            {
                f_genie_bootup_rf_connected = FALSE;
                GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit", 
                             "RF set to disconnected state"));
            }
        }

        /* Read Ethernet Key Value */
        buffer_len = GENIE_BOOTUP_CONFIG_MAX_VALUE_LEN;
        sys_status = SYSTEMCONFIG_GetStringValue(file_handle, GENIE_BOOTUP_CONFIG_SECTION, 
                                                 GENIE_BOOTUP_CONFIG_ETHERNET_KEY, 
                                                 &buffer_len, buffer);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit"
                         "SYSTEMCONFIG_GetStringValue for ethernet key failed: [%u], file: %s",
                         sys_status, GENIE_BOOTUP_CONFIG_FILE));
        }
        else
        {
            /* Check if ethernet needs to simulated to be disconnected. Set flag if required. */
            if (strcmp(buffer, GENIE_BOOTUP_CONFIG_DEVICE_UNCONNECTED) == 0)
            {
                GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit"
                             "Ethernet disconnected. Setting nw carrier off"));
                genie_config_params.set_nw_media_carrier = FALSE;   /* Existing ethernet flag to simulate Ethernet-Removal */
            }
        }

        /* Read USB-Mass Storage Key Value */
        buffer_len = GENIE_BOOTUP_CONFIG_MAX_VALUE_LEN;
        sys_status = SYSTEMCONFIG_GetStringValue(file_handle, GENIE_BOOTUP_CONFIG_SECTION, 
                                                 GENIE_BOOTUP_CONFIG_USB_MASS_STROAGE_KEY, 
                                                 &buffer_len, buffer);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit", 
                         "SYSTEMCONFIG_GetStringValue failed: [%u], file: %s",
                    sys_status, GENIE_BOOTUP_CONFIG_FILE));
        }
        else
        {
            /* Check if PnP device needs to simulated to be disconnected. Call SHIM-API with device-no 0xFF
               (GENIE_ALL_PNP_DEVICES) to mark all PnP device as unplugged. */
            if (strcmp(buffer, GENIE_BOOTUP_CONFIG_DEVICE_UNCONNECTED) == 0)
            {
                f_genie_bootup_usb_ms_connected = FALSE;
                GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit", 
                             "USB disconnected. Calling SHIM API to simualte UNPLUGGED"));

                shim_dev.DevType = PNP_DEVICE;
                shim_dev.u.PNPDevice.DeviceNo = GENIE_ALL_PNP_DEVICES;
                shim_dev.u.PNPDevice.Event = PNP_DEV_HOTUNPLUGGED;
                ret_val = SHIM_GenerateDeviceEvent(&shim_dev);
                if (ret_val != OK)
                {
                    GENIE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GenieBootupConfigInit", 
                                 "SHIM_GenerateDeviceEvent failed with status :%u", ret_val));
                }
            }
        }
    }while(0);
#else
    GENIE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GenieBootupConfigInit", 
                 "CMC-F System Config utility is required for Genie Boot-Up Config"));
#endif

    GENIE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GenieBootupConfigInit", "Exit"));
}


/******************************************************************************
*
*  Function Name : GenieRFFrontEndInit
*
*  Description   : Initializes RF-Frontend device status simulation based on boot-up configuration.
*                   
*  Param         : none
*
*  Return        :void
*                          
******************************************************************************/
void GenieRFFrontEndInit (void)
{
    SHIM_DEVICE_INFO dev_info = {0};
    int ret_val = 0;
    STATUS status  = ERROR;
    UBYTE total_num_tuners = 0, num_active_tuners = 0;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GenieRFFrontEndInit",
                 "Entry"));

    /* CQ: 2380656: Set RF Front-end to Unconnected state in SHIM if boot-up flag is false.
       Currently supporting only Satellite Front-end. */
    if (f_genie_bootup_rf_connected == FALSE)
    {
        status = APIGetNumberOfTuners(SATELLITE_FRONTEND, &num_active_tuners, &total_num_tuners);
        if ((status == OK) && (total_num_tuners > 0))
        {
            dev_info.DevType = RF_FRONT_END;
            dev_info.u.FrontEnd.payload = NULL;
            dev_info.u.FrontEnd.payload_size = 0;
            dev_info.u.FrontEnd.Event = FRONT_END_NOT_CONNECTED;
            dev_info.u.FrontEnd.Mode = TUNER_MODE_SAT_DVB_S;   /* Exact tuner-mode is not required */
            dev_info.u.FrontEnd.Device_no = 0;                 /* Exact Device-no is not required */

            ret_val = SHIM_GenerateDeviceEvent(&dev_info);
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GenieRFFrontEndInit",
                         "SHIM_GenerateDeviceEvent returned: [%u] for device: [%u], mode: [%u]",
                         ret_val, dev_info.u.FrontEnd.Device_no,
                         dev_info.u.FrontEnd.Mode));
        }
        else
        {
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GenieRFFrontEndInit",
                         "Not setting RF Unconnected state. APIGetNumberOfTuners ret status :%u, total satellite tuners: %u",
                         status, total_num_tuners));
        }
    }

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GenieRFFrontEndInit",
                 "Exit"));
}

/******************************************************************************
*
*  Function Name : SimulateGetEthernetConnectionState
*
*  Description   : function to return network media carrier.
*                   
*  Param         : none
*
*  Return        : return carrier status
*                          
******************************************************************************/
BOOLEAN SimulateGetEthernetConnectionState()
{
    return (genie_config_params.set_nw_media_carrier);
}


/******************************************************************************
*
*  Function Name : APISetGenieConfigParam
*
*  Description   : API to set core configuration parameters for genie test.
*                   
*  Param[in]     : GENIE_CONFIG_PARAM param, config parameter.
*  Param[in]     : TAG config_data, data to be configured.
*
*  Return        : STATUS ret_status -  OK on success
*                                       NOT_OK on fail
*                          
******************************************************************************/
STATUS APISetGenieConfigParam(GENIE_CONFIG_PARAM param, TAG config_data)
{
    STATUS ret_status = OK;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APISetGenieConfigParam", "param:[%d] -- Entry", param));

    switch(param)
    {
        case SET_NW_MEDIA_CARRIER:
        {
            GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "APISetGenieConfigParam", 
                    "SET_NW_MEDIA_CARRIER config_data:[%d]",
                    (BOOLEAN)(ULONG)config_data));
            
            genie_config_params.set_nw_media_carrier = 
                                                    (BOOLEAN)(ULONG)config_data;
        }
        break;
            
        default:
            ret_status = NOT_OK;
            break;
    }

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APISetGenieConfigParam", "ret_status:[%u] -- Exit", ret_status));

    return (ret_status);
}


/******************************************************************************
*
*  Function Name : APIGenieSetDeviceInfo
*
*  Description   : API to Simulate devices(IR/FP key, RF removed)for genie test.
*                   
*  Param[in]     : CORE_SHIM_DEVICE_INFO * in_device_info,
*
*  Return        : STATUS ret_status -  OK on success
*                                       NOT_OK on fail
*                          
******************************************************************************/
LONG APIGenieSetDeviceInfo(CORE_SHIM_DEVICE_INFO * device_info)
{
    LONG ret_status = NOT_OK;
    STATUS status = NOT_OK;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieSetDeviceInfo", "-- Entry"));

    status = SimulateDeviceInfo(device_info);
    if(status == OK)
    {
        ret_status = SHIM_GenerateDeviceEvent((SHIM_DEVICE_INFO *)device_info);
    }   

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieSetDeviceInfo", 
            "status:[%u], ret_status:[%d] -- Exit", status, ret_status));

    return (ret_status);
}


/******************************************************************************
*
*  Function Name : APIGenieBlockUnblockExternalKeys
*
*  Description   : API to Block and unblock Remote IR and  Front panel FP key
*                   
*  Param[in]     : BOOLEAN external_key_flag(TRUE to Block, FALSE to unblock)
*
*  Return        : STATUS ret_status -  OK on success
*                                       NOT_OK on fail
*                          
******************************************************************************/
STATUS APIGenieBlockUnblockExternalKeys(BOOLEAN external_key_flag)
{
    STATUS ret_status = NOT_OK;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieBlockUnblockExternalKeys", 
            "external_key_flag:[%d] -- Entry", external_key_flag));

    ret_status = SHIM_StopExternalKeys(external_key_flag);

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieBlockUnblockExternalKeys", 
            "ret_status:[%u] -- Exit", ret_status));

    return (ret_status);    
}


/******************************************************************************
*
*  Function Name : APIGenieResetDeviceInfo
*
*  Description   : API to reset devices(RF Front end .. etc)for genie test.
*                   
*  Param[in]     : CORE_SHIM_DEVICE_INFO * in_device_info,
*
*  Return        : STATUS ret_status -  OK on success
*                                       NOT_OK on fail
*                          
******************************************************************************/
LONG APIGenieResetDeviceInfo(CORE_SHIM_DEVICE_INFO * device_info)
{
    LONG ret_status = NOT_OK;
    STATUS status = NOT_OK;

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieResetDeviceInfo", "-- Entry"));

    status = SimulateDeviceInfo(device_info);
    if(status == OK)
    {
        /* CQ02380656: In-case RF event is CONNECTED or all PnP devices are plugged,
           (after Boot-Up config simulation) SHIM-Generate API is called instead of SHIM-Stop API. */
        if ((device_info->device_type == CORE_RF_FRONT_END) && 
            (device_info->type.rf_front_end.event == CORE_FRONT_END_CONNECTED))
        {
            ret_status = SHIM_GenerateDeviceEvent((SHIM_DEVICE_INFO *)device_info);
        }
        else if ((device_info->device_type == CORE_PNP_DEVICE) && 
                 (device_info->type.pnp_device.device_no == GENIE_ALL_PNP_DEVICES))
        {
            ret_status = SHIM_GenerateDeviceEvent((SHIM_DEVICE_INFO *)device_info);
        }
        else
        {
            ret_status = SHIM_StopDeviceEvent((SHIM_DEVICE_INFO *)device_info);
        }
    }

    GENIE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "APIGenieResetDeviceInfo", "status:[%u], ret_status:[%d] -- Exit", 
            status, ret_status));

    return (ret_status);
}

/******************************************************************************
*
*  Function Name : APIGenieSaveCurrentTime
*
*  Description   : API to save current time to the file outside box in bin folder
*                   
*  Param[in]     : no param
*
*  Return        : STATUS ret_status -  OK on success
*                                       NOT_OK on fail
*                          
******************************************************************************/

STATUS APIGenieSaveCurrentTime()
{
     NDS_TIME   tdt_time;
     FILE *fp;
     STATUS status = NOT_OK;

     status = GetUtcNdsCurrentTime (&tdt_time);
     if(status == OK)
     {
         fp = fopen ("tdt_after_reboot.txt", "w");
         if (fp != NULL)
         {
             fwrite((UBYTE *)&tdt_time , 6,1  , fp );                    
             fclose(fp);         
         }
     }
     return status;
}

