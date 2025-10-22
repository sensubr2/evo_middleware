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
*  Project Name        : APPEngine
*  Task/Module Name    : Engine interface for Genie test
*  File Name           : geniesupport.c
*  Author              : Basawaraj P
*  Originated          : 06/05/2014
*
*  Description         : This file contains the functions of MW to support Genie
*                        testing.
*
**************************************************************************/
/* General includes */
#include "type.h"
#include "stdlib.h"
#ifdef FEATURE_GENIE_SUPPORT

/* Middleware specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "x37_xdevman.h"
#include "apitype.h"
#include "core_genie.h"
#include "apicagen.h"
#include "apicaprv.h"




#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "locator.h"
#include "parental.h"
#include "apigui.h"
#include "apiprov.h"
#include "apiinit.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apievent.h"
#ifdef FEATURE_RF_RCU_SUPPORT
#include "apidev.h"
#include "rf4ce.h"
#endif
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "videoguard.h"
#include "geniesupport.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif


#define GENIE_REMOVE_CARD_OSD_1             (0) 
#define GENIE_INSERT_CARD_OSD_0             (1) 
#define GENIE_INSERT_WORNG_CARD_OSD_2       (2) 
#define GENIE_DEACTIVATE_CARD_OSD_6         (3)
#define GENIE_ACTIVATE_CARD_OSD_6           (4)


static BOOLEAN f_is_card_activated = TRUE;

static STATUS SetIsCardActivated(BOOLEAN is_card_activated);



STATUS ENGAPIGENIESUPPORTSetEthernetConnectionState(TAG config_data)
{
    STATUS ret_status = ERROR;

    EPGE_DBG(("ENGAPIGENIESUPPORTSetEthernetConnectionState, config_data:[%d]-- Entry",
                        (BOOLEAN)(ULONG)config_data));
        
    ret_status = APISetGenieConfigParam(SET_NW_MEDIA_CARRIER, config_data);

    EPGE_DBG(("ENGAPIGENIESUPPORTSetEthernetConnectionState, ret_status:[%u] -- Exit",
                        ret_status));

    return (ret_status);
}


LONG ENGAPIGENIESUPPORTSetUserIOKey(CORE_SHIM_DEVICE_INFO *device_info)
{
    LONG ret_status = ERROR;

    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserIOKey -- Entry"));

    if(device_info != NULL)
    {       
        ret_status = APIGenieSetDeviceInfo(device_info);
    }
    else
    {
        EPGE_DBG(("ENGAPIGENIESUPPORTSetUserIOKey, Invalid param passed")); 
    }

    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserIOKey, ret_status:[%d] -- Exit",
                ret_status));
    
    return (ret_status);
}


STATUS ENGAPIGENIESUPPORTBlockUnblockExternalKeys(BOOLEAN external_key_flag)
{
    STATUS ret_status = ERROR;

    EPGE_DBG(("ENGAPIGENIESUPPORTBlockUnblockExternalKeys, external_key_flag:[%d] -- Entry",
                                                external_key_flag));

    ret_status = APIGenieBlockUnblockExternalKeys(external_key_flag);

    EPGE_DBG(("ENGAPIGENIESUPPORTBlockUnblockExternalKeys, ret_status:[%u] -- Exit",
                                                ret_status));
    
    return (ret_status);
}


LONG ENGAPIGENIESUPPORTSetRfFrontEnd(CORE_SHIM_DEVICE_INFO *device_info)
{
    LONG ret_status = ERROR;

    EPGE_DBG(("ENGAPIGENIESUPPORTSetRfFrontEnd -- Entry"));

    if(device_info != NULL)
    {
        /* to simulate RF signal removed */
        if((device_info->device_type == CORE_RF_FRONT_END) &&
            (device_info->type.rf_front_end.event == CORE_FRONT_END_UNLOCKED))
        {
            ret_status = APIGenieSetDeviceInfo(device_info);
        }
        /* to simulate RF signal reset */
        else if((device_info->device_type == CORE_RF_FRONT_END) &&
            (device_info->type.rf_front_end.event == CORE_FRONT_END_LOCKED))
        {
            ret_status = APIGenieResetDeviceInfo(device_info);
        }
        else
        {
            EPGE_DBG(("ENGAPIGENIESUPPORTSetRfFrontEnd, Invalid device_type OR event"));
        }       
    }
    else
    {
        EPGE_DBG(("ENGAPIGENIESUPPORTSetRfFrontEnd, Invalid param passed"));    
    }

    EPGE_DBG(("ENGAPIGENIESUPPORTSetRfFrontEnd, ret_status:[%d] -- Exit",
                                                ret_status));
    
    return (ret_status);
}


STATUS ENGAPIGENIESUPPORTSetUserQuotaSize(SHORT percentage)
{
    STATUS ret_status = ERROR;
#ifndef STB_ZAPPER	
    STATUS xstatus = XSTATUS_ERROR;
    XUSHORT device_count = 0;
    XUSHORT no_of_devices = 0;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_handle[XDEVMAN_MAX_DEVICES];
    XDEVMAN_LOGICAL_DEVICE_HANDLE local_dev_handle = 0;
    XDEVMAN_LOGICAL_DEVICE_INFO logical_device_info = { 0 };
    XCHAR drvLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] = "";
    ULONG total_disk_size = 0;
    ULONG network_quota_size = 0;
    ULONG user_quota_size = 0;
    ULONG local = 0;
    XQUOTA_PART_HANDLE part_handle = 0;


    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, percentage:[%d] -- Entry",
                                                percentage));

    /* Get all the connected device list */
    xstatus = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
                                        &logical_handle[0],
                                        &no_of_devices);
    if((xstatus == XSTATUS_OK) && (no_of_devices > 0))
    {
        for(device_count = 0; device_count < no_of_devices; device_count++)
        {
            /* get device info & check device is PVR capable */
            xstatus = XDEVMAN_GetDeviceInfo(logical_handle[device_count], 
                                            &logical_device_info);
            if((xstatus == XSTATUS_OK) && 
                ((logical_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR))
            {
                /* get the part handle */
                xstatus = XQUOTA_GetPartHandle(logical_handle[device_count],
                                                XQUOTA_ID_NETWORK,
                                                &part_handle);
                if(xstatus == XSTATUS_OK)
                {
                    local_dev_handle = logical_handle[device_count];
                    break;
                }
                else
                {
                    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, XQUOTA_GetPartHandle, xstatus:[%d]", 
                                                                xstatus));
                    xstatus = XSTATUS_ERROR;
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, XDEVMAN_GetDeviceInfo, device_count:[%d], xstatus:[%d], nCapabilitiesFlags:[0x%x]", 
                                    device_count, xstatus, 
                                    (logical_device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)));
                xstatus = XSTATUS_ERROR;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            /* get total disk size */
            strncpy((char *)drvLetter,
                    (char *)logical_device_info.deviceSpec.diskInfo.driveLetter, 
                    XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
            xstatus = XUTIL_DriveSizeInKB(drvLetter, &total_disk_size);
            if(xstatus == XSTATUS_OK)
            {
                /* calculate network quota size from given user quota(in percentage) */
                local = total_disk_size/100;
                user_quota_size = percentage * local;
                network_quota_size = (total_disk_size - user_quota_size);                   

                /* set network quota size(user quota size will also be set from below func) */
                xstatus = XQUOTA_SetNetworkQuotaSize_PerDevice(
                                                        local_dev_handle,
                                                        network_quota_size,
                                                        part_handle);
                if(xstatus != XSTATUS_OK)
                {
                    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, XQUOTA_SetNetworkQuotaSize_PerDevice, xstatus:[%d]", 
                                                                    xstatus));
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, XUTIL_DriveSizeInKB, xstatus:[%d]", 
                                                                    xstatus));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, no part handle, xstatus:[%d]", 
                                                                    xstatus));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, XDEVMAN_GetConnectedDevices, xstatus:[%d], no_of_devices:[%d]", 
                                                    xstatus, no_of_devices));
        xstatus = XSTATUS_ERROR;
    }
                                    
    if(xstatus == XSTATUS_OK)
    {
        ret_status = OK;
    }

    EPGE_DBG(("ENGAPIGENIESUPPORTSetUserQuotaSize, xstatus:[%d], xstatus:[%d] -- Exit",
                                                xstatus, xstatus));
#endif /* STB_ZAPPER */    
    return (ret_status);
}


BOOLEAN ENGAPIGENIESUPPORTSetHdmiStatus(BOOLEAN hdmi_state)
{
    BOOLEAN ret_status = FALSE;
    LONG status = ERROR;
    CORE_SHIM_DEVICE_INFO hdmi_device_info = {0};


    EPGE_DBG(("ENGAPIGENIESUPPORTSetHdmiStatus, hdmi_state:[%d] -- Entry",
                                                        hdmi_state));

    hdmi_device_info.device_type = CORE_HDMI_DEV_OUTPUT;

    if(hdmi_state == FALSE)
    {
        /* hdmi disconnect simulation */
        hdmi_device_info.type.hdmi.event = CORE_HDMI_HOTUNPLUGGED;
        
        status = APIGenieSetDeviceInfo(&hdmi_device_info);
        EPGE_DBG(("ENGAPIGENIESUPPORTSetHdmiStatus, APIGenieSetDeviceInfo, status:[%d]",
                                                    status));
    }
    else
    {
        /* hdmi connect - reset */
        hdmi_device_info.type.hdmi.event = CORE_HDMI_HOTPLUGGED;
        
        status = APIGenieResetDeviceInfo(&hdmi_device_info);
        EPGE_DBG(("ENGAPIGENIESUPPORTSetHdmiStatus, APIGenieResetDeviceInfo, status:[%d]",
                                                    status));
    }

    if(status == OK)
    {
        ret_status = TRUE;
    }
    else
    {
        ret_status = FALSE;
    }
        
    EPGE_DBG(("ENGAPIGENIESUPPORTSetHdmiStatus, ret_status:[%d] -- Exit",
                                                ret_status));
    
    return (ret_status);
}


BOOLEAN ENGAPIGENIESUPPORTSetUsbStatus(USHORT device_id, BOOLEAN usb_state)
{
    BOOLEAN ret_status = FALSE;
    LONG status = ERROR;
    CORE_SHIM_DEVICE_INFO device_info = {0};


    EPGE_DBG(("ENGAPIGENIESUPPORTSetUsbStatus, device_id:[%u], usb_state:[%d] -- Entry",
                                                        device_id, usb_state));

    device_info.device_type = CORE_PNP_DEVICE;
    device_info.type.pnp_device.device_no = device_id;

    if(usb_state == FALSE)
    {
        /* usb device unplugged simulation */
        device_info.type.pnp_device.event = CORE_PNP_DEV_HOTUNPLUGGED;
        
        status = APIGenieSetDeviceInfo(&device_info);
        EPGE_DBG(("ENGAPIGENIESUPPORTSetUsbStatus, APIGenieSetDeviceInfo, status:[%d]",
                                                    status));
    }
    else
    {
        /* usb device plugged - reset */
        device_info.type.pnp_device.event = CORE_PNP_DEV_HOTPLUGGED;
        
        status = APIGenieResetDeviceInfo(&device_info);
        EPGE_DBG(("ENGAPIGENIESUPPORTSetUsbStatus, APIGenieResetDeviceInfo, status:[%d]",
                                                    status));
    }

    if(status == OK)
    {
        ret_status = TRUE;
    }
    else
    {
        ret_status = FALSE;
    }
        
    EPGE_DBG(("ENGAPIGENIESUPPORTSetUsbStatus, ret_status:[%d] -- Exit",
                                                ret_status));
    
    return (ret_status);
}


BOOLEAN ENGAPIGENIESUPPORTSetSmartCardStatus(UBYTE card_state)
{
    BOOLEAN status = FALSE;
    STATUS ret_val = ERROR;
    PL_CA_CARD_STATUS payload = {0};

  
	
    static CA_CARD_CONFIG_TYPE1 card_config = {0};
    void *loc_pl = NULL;    
    static BOOLEAN card_config_flag = FALSE; 

    
    EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus card_state:[%d] -- Entry", card_state));
    
    switch(card_state)
    {
        case GENIE_REMOVE_CARD_OSD_1:
            /* read card config data at once */
            if(card_config_flag == FALSE)
            {
                VIDEOGUARD_GetSmartCardID(&(card_config.card_id));
                card_config_flag = TRUE;
            }
            
            /* payload for remove card */       
            payload.card_type = CA_VIEWING_CARD;
            payload.card_status = CA_CARD_REMOVED;
            loc_pl = &payload;
            
            /* remove card */
            ret_val = VIDEOGUARD_Handler(EV_CA_CARD_STATUS, loc_pl);
            if(ret_val == OK)
            {           
                status = TRUE;
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus, GENIE_REMOVE_CARD ret_val:[%u]", ret_val));
                status = FALSE;
            }
            
            break;
            
        case GENIE_INSERT_CARD_OSD_0:
            /* payload for card insert */
            payload.card_type = CA_VIEWING_CARD;
            payload.card_status = CA_CARD_INSERTED;
            loc_pl = &payload;

            /* insert card */
            ret_val = VIDEOGUARD_Handler(EV_CA_CARD_STATUS, loc_pl);
			memset(&payload, 0, sizeof(payload));
			VIDEOGUARD_SetSmartCardIDForGenieSimulation(card_config.card_id);
            /* payload for card ready */
			payload.card_type = CA_VIEWING_CARD;
            payload.card_status = CA_CARD_READY;
            loc_pl = &payload;
			/* card ready */
			ret_val = VIDEOGUARD_Handler(EV_CA_CARD_STATUS, loc_pl);
            status = TRUE;            
            break;
        
        case GENIE_INSERT_WORNG_CARD_OSD_2:
#if 0 /* commented as user has to first remove card and than insert wrong card */           
            /* read card config data at once */
            if(card_config_flag == FALSE)
            {
                VIDEOGUARD_GetSmartCardID(&(card_config.card_id));
                card_config_flag = TRUE;
            }

            /* payload for remove card */       
            payload.card_type = CA_VIEWING_CARD;
            payload.card_status = CA_CARD_REMOVED;
            loc_pl = &payload;

            /* remove card */
            ret_val = VIDEOGUARD_Handler(EV_CA_CARD_STATUS, loc_pl);
            if(ret_val == OK)
            {           
                status = TRUE;
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus, GENIE_INSERT_WORNG_CARD ret_val:[%u]", ret_val));
                status = FALSE;
            }

            memset(&payload, 0, sizeof(payload));
#endif
            /* payload for wrong card */
            payload.card_type = CA_VIEWING_CARD;
            payload.card_status = CA_CARD_FAILURE;
            loc_pl = &payload;

            /* worng card */
            ret_val = VIDEOGUARD_Handler(EV_CA_CARD_STATUS, loc_pl);    
            if(ret_val == OK)
            {           
                status = TRUE;          
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus, GENIE_INSERT_WORNG_CARD, ret_val:[%u]", ret_val));
                status = FALSE;
            }

            break;

            case GENIE_DEACTIVATE_CARD_OSD_6:
                 SetIsCardActivated(FALSE);
            break;

            case GENIE_ACTIVATE_CARD_OSD_6:
                 SetIsCardActivated(TRUE);
            break;
        
        default:
            EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus wrong card_state set, set either 0, 1, 2, card_state:[%d]", card_state));
    }
    
    EPGE_DBG(("ENGAPIGENIESUPPORTSetSmartCardStatus status:[%d] -- Exit", status));
    
    return status;
}

STATUS ENGAPIGENIESUPPORTGetMediaConnectionDetails(_in_  MEDIA_CONN_PARAM *media_conn_param, 
                                                                      _out_ XCONN_DETAILS *xconn_details)
{
    STATUS ret_status = ERROR;
    XCONNECTION xconn_id = 0;

    EPGE_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails -- Entry"));

    if((NULL != media_conn_param) && (NULL != xconn_details))
    {
        switch(media_conn_param->media_conn_type)
        {
            case MEDIA_CONNECTION_TYPE_LIVE:
                ret_status = APIGetXconnByType(&xconn_id, XCONNTYPE_LIVE_VIEWING);
                if(OK != ret_status)
                {
                    EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails, APIGetXconnByType failed"));
                }
                break;
            case MEDIA_CONNECTION_TYPE_SI:
                ret_status = APIGetCommonXconnId(&xconn_id);
                if(OK != ret_status)
                {
                    EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails, APIGetCommonXconnId failed"));
                }
                break;
            case MEDIA_CONNECTION_TYPE_RECORD:
                ret_status = APIGetRecordXconnIdByServRef(&media_conn_param->media_conn_type_param.service_ref, &xconn_id);
                if(OK != ret_status)
                {
                    EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails, APIGetRecordXconnIdByServRef failed"));
                }
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails Invalid media conn type"));
                break;
        }

        if(OK == ret_status)
        {
            ret_status = APIGetXconnDetailsById(xconn_id, xconn_details);
            if(OK != ret_status)
            {
                EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails, APIGetXconnDetailsById failed"));
            }
            else
            {
                EPGE_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails xconn_details => xconn = %d, xconn_type = %d, prod_dev_no = %d, prod_frontend_type = %d, demux_dev_no = %d, cons_dev_no = %d", 
                    xconn_details->xconn,
                    xconn_details->xconn_type,
                    xconn_details->prod_dev_no,
                    xconn_details->prod_frontend_type,
                    xconn_details->demux_dev_no,
                    xconn_details->cons_dev_no));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails -- ((NULL == xconn_param) OR (NULL == xconn_details)) "));
    }

    EPGE_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails ret_status:[%d] -- Exit", ret_status));
    return (ret_status);
}

/*	 The API will save current NDS UTC time (mutc, mjd) on a file outside box in bin folder used for mounting
	 This is used in EIT Canning to remember box time after reboot as the TDT is acquired from a stored TDT 
	 section(not through RF stream) after reboot.
*/
STATUS ENGAPIGENIESUPPORTSaveCurrentTime()
{
    STATUS ret_status = ERROR;

    EPGE_DBG(("ENGAPIGENIESUPPORTSaveCurrentTime, -- Entry"));

    ret_status = APIGenieSaveCurrentTime();

    EPGE_DBG(("ENGAPIGENIESUPPORTSaveCurrentTime, ret_status:[%u] -- Exit",
                                                ret_status));
    
    return (ret_status);
}

/* set card status*/
static STATUS SetIsCardActivated(BOOLEAN is_card_activated)
{
      f_is_card_activated =is_card_activated;
}
/* get card status*/
BOOLEAN ENGAPIGENIESUPPORTIsCardActivated(void)
{
  return f_is_card_activated;
} 

BOOLEAN ENGAPIGENIESUPPORTSetRFRemoteBatteryLevel(UBYTE battery_level)
{
    BOOLEAN status = FALSE;
    #ifdef FEATURE_RF_RCU_SUPPORT
    STATUS ret_val = ERROR;
    PL_RF_DEVICE_BATTERY_INFO payload = {0};

    payload.battery_level = battery_level;
    payload.device_handle = 0;
    ret_val = HandleBatteryStatusEvent(&payload);
    if(ret_val == OK)
    {
        status = TRUE;
    }
    else
    {
        EPGE_DBG(("ENGAPIGENIESUPPORTSetRFRemoteBatteryLevel, GENIE_RF_REMOTE_SIMULATE_LOW_BATT_EVENT ret_val:[%u]", ret_val));
        status = FALSE;
    }
	#endif
    return status;
}

const char * ENGAPIGetEnvValue(const char* test_name)
{
    const char * value = getenv(test_name);
    if (value != NULL) {
        EPGE_DBG(("ENGAPIGetEnvValue testname: value:[%s] ,[%s]", test_name, value));
    } else {
        EPGE_DBG(("ENGAPIGetEnvValue testname: [%s] not set", test_name));
    }

    return value;
}

#endif /* FEATURE_GENIE_SUPPORT */

