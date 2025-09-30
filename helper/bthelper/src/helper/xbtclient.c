/*****************************************************************************
        Copyright (c) Synamedia Limited 
     
        P R O P R I E T A R Y & C O N F I D E N T I A L
     
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
    *******************************************************************************
    *
    * Project Name             : EvoConnect
    * Task/Module Name         : BT Process
    * File Name                : xmtksdkmap.c
    * Author                   : Suman
    * Description              : Interfaces between Bthelper and BT Process.
    ***********************************************************************/

#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h> 


/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"
#include "process.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "xbt.h"
#include "xbtdebug.h"
#include "xbtstack.h"
#include "xbthandler.h"
#include "xbtipc.h"

#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
#include "mtk_audio.h"
#include "mtk_bt_service_gap_wrapper.h"
#include "mtk_bt_service_a2dp_wrapper.h"
#include "mtk_bt_service_hidh_wrapper.h"
#include "mtk_bt_service_gattc_wrapper.h"
#include "rw_init_mtk_bt_service.h"
#endif

#define MTK_RCU_COD 0x50c
#define MTK_RCU_APPERANCE 0x180
#define MTK_DEFAULT_BROADCASTER_VAL 1

#define MTK_DEFULT_ADAPTER_NAME "hci0"
#define MTK_INVALID_REQ_ID 0xFFFFFFFF
static IPCUTIL_CLIENT_HANDLE f_bt_ipc_client_handle ;
static BT_CLIENT_RCU_UPGRADE_EVENT_OP *f_rcu_client_intrf = NULL;

static SYSTEM_STATUS BTIPCClientRequestHandler(uint32_t req_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    XBT_D_INFO((" %s - %d req_id[%d]", __func__, __LINE__, req_id));
    return 0;
}

/* Async call. Client should notify internally and handle it */
static SYSTEM_STATUS BTIPCClientEventHandler(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD  ev_pl ;
    XBT_EVENT   event;

    XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD payload ;
    XBT_REMOTE_DEVICE_INFO dev_info ;
    uint16_t numEntries =0;
    uint32_t request_id =0;
    uint32_t dummy_request_id = MTK_INVALID_REQ_ID;
    tBTMW_GAP_STATE bt_event;
    BT_HIDH_CBK_STRUCT param;
    XBTH_SCANNED_DEVICE *new_device = NULL;
    tBTMW_GAP_DEVICE_INFO pt_result;
    XBT_EV_DEVICE_BATTERY_STATUS_PAYLOAD btry_status = {0};
    XBT_EV_DEVICE_GATT_STATUS_PAYLOAD gatt_sts_pld = {0};
    uint16_t len;
    errno_t err_status = EINVAL;

    XBT_D_INFO((" %s - %d event_id[%d]", __func__, __LINE__, event_id));
    memset(&ev_pl,0,sizeof(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD));
    memset(&payload,0,sizeof(XBT_EV_DEVICE_PROPERTY_STATUS_PAYLOAD));
    memset(&dev_info,0,sizeof(XBT_REMOTE_DEVICE_INFO));
#endif /*XBT_ENABLE_UEI_RCU_OTA_FEATURE*/
    switch(event_id)
    {
#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
        case BT_SERVER_TO_CLIENT_DEVICE_APPEARED:
            {
                len = (uint16_t)sizeof(pt_result);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&pt_result,len);
                new_device = (XBTH_SCANNED_DEVICE *)xbth_malloc(sizeof (XBTH_SCANNED_DEVICE));
                if(new_device != NULL)
                {
                    strcpy_s(new_device->device.address,MAX_BDADDR_LEN,pt_result.device.bdAddr);
                    strcpy_s(new_device->device.name,MAX_NAME_LEN, (char *)pt_result.device.name);
                    new_device->device.dev_class = pt_result.device.cod;
                    new_device->device.rssi = pt_result.device.rssi;
                    new_device->device.connected = 0;/*FALSE initially this is false*/
                    new_device->device.paired = 0;/* FIXME false if its a scanned device, but is paired if it is reboot scenario*/
                    /*
                    COD is mapped as below -as per android code
                        #define BTM_BLE_APPEARANCE_GENERIC_REMOTE 0X0180 ==> 
                        #define BTM_COD_MINOR_REMOTE_CONTROL        0x0C
                        #define BTM_COD_MAJOR_PERIPHERAL            0x05
                    */
                    if(pt_result.device.cod == MTK_RCU_COD)/* 0x50c is sent for Remote*/
                    {
                        new_device->device.appearance = MTK_RCU_APPERANCE;
                        new_device->device.broadcaster = MTK_DEFAULT_BROADCASTER_VAL;
                    }
                    new_device->device.legacy_pairing = 0;/*by default legacy pairing shall not be supproted.*/
                    new_device->device.battery_percentage = 0;/*FIXME this will be got explicitly but send zero as default*/

                    strcpy_s(new_device->device.friendly_name,MAX_NAME_LEN,(char *)pt_result.device.name);
                    new_device->device.icon[0] = '\0';
                    new_device->device.num_services = 0;
                    new_device->device.servicesresolved = 0;
                    new_device->pairReqId = MTK_INVALID_REQ_ID;
                    new_device->connectReqId = MTK_INVALID_REQ_ID;
                    new_device->removeReqId = MTK_INVALID_REQ_ID;
                    (void)xbth_update_scanned_device_info(MTK_DEFULT_ADAPTER_NAME,new_device);
                }
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_DISAPPEARED:
            {
                len = (uint16_t)sizeof(bt_event);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&bt_event,len);
                XBT_D_INFO(("BTIPCClientEventHandler::Invoking xbth_remove_scanned_device.for [%s]\n",bt_event.bd_addr));
                (void)xbth_remove_scanned_device(MTK_DEFULT_ADAPTER_NAME,bt_event.bd_addr);
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_PAIRED:
            {
                // Send paired event
                len = (uint16_t)sizeof(bt_event);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&bt_event,len);
                strcpy_s(payload.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH,MTK_DEFULT_ADAPTER_NAME);
                payload.property = XBT_REMOTE_DEV_PROPERTY_PAIRED;
                payload.status = 1;
                payload.reason = XBT_PAIRING_STATUS_SUCCEED;
                request_id =0;
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_GET_PAIR_REQUEST_ID,(uint8_t)0,&request_id);	
                payload.request_id = request_id;
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_PAIR, (uint8_t)1,&dummy_request_id);			  
                (void)_xbth_populate_device_info(bt_event.bd_addr,&dev_info);
                payload.deviceinfo = &dev_info;
                XBT_D_INFO(("BTIPCClientEventHandler:: XBT_PAIRING_STATUS_SUCCEED event for [%s]",dev_info.address));
                if((strlen(dev_info.address)) > 0)
                {
                    XBT_D_INFO(("BTIPCClientEventHandler:: XBT_PAIRING_STATUS_SUCCEED event sent for [%s]",dev_info.address));
                    (void)_xbth_send_property_change_event(&payload);
                }
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_SET_PAIR_REQUEST_ID,(uint8_t)0,&dummy_request_id);	
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_UNPAIRED:
            {
                len = (uint16_t)sizeof(bt_event);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&bt_event,len);
                strcpy_s(payload.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH,MTK_DEFULT_ADAPTER_NAME);
                payload.property = XBT_REMOTE_DEV_PROPERTY_PAIRED;
                payload.status = 0;
                payload.reason = XBT_PAIRING_STATUS_FAILED;
                request_id =MTK_INVALID_REQ_ID;
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_GET_PAIR_REQUEST_ID,(uint8_t)0,&request_id);
                payload.request_id = request_id;
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_PAIR, (uint8_t)0,&dummy_request_id);
                (void)_xbth_populate_device_info(bt_event.bd_addr,&dev_info);
                payload.deviceinfo = &dev_info;
                XBT_D_INFO(("BTIPCClientEventHandler:: XBT_PAIRING_STATUS_FAILED event for [%s]",dev_info.address));
                if((strlen(dev_info.address)) > 0)
                {
                    XBT_D_INFO(("BTIPCClientEventHandler:: XBT_PAIRING_STATUS_FAILED event sent for [%s]",dev_info.address));
                    (void)_xbth_send_property_change_event(&payload);
                }
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_SET_PAIR_REQUEST_ID,(uint8_t)0,&dummy_request_id);
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_CONNECTED:
            {
                len = (uint16_t)sizeof(param);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&param,len);
                payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
                payload.status = XBT_CONNECTION_STATUS_CONNECTED;
                request_id =0;
                (void)_xbth_update_scan_device_property_status(param.addr,XBT_SCANNED_DEVICE_PROPERTY_GET_CONNECT_REQUEST_ID,(uint8_t)0,&request_id);	
                payload.request_id = request_id;
                (void)_xbth_update_scan_device_property_status(param.addr,XBT_SCANNED_DEVICE_PROPERTY_CONNECT, (uint8_t)1,&dummy_request_id);			  
                (void)_xbth_populate_device_info(param.addr,&dev_info);
                payload.deviceinfo = &dev_info;
                XBT_D_INFO(("BTIPCClientEventHandler:: XBT_CONNECTION_STATUS_CONNECTED event for [%s]",dev_info.address));
                if((strlen(dev_info.address)) > 0)
                {
                    XBT_D_INFO(("BTIPCClientEventHandler:: XBT_CONNECTION_STATUS_CONNECTED event sent for [%s]",dev_info.address));
                    (void)_xbth_send_property_change_event(&payload);
                }
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_SET_CONNECT_REQUEST_ID,(uint8_t)0,&dummy_request_id);	
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_DISCONNECTED:
            {
                len = (uint16_t)sizeof(param);;
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&param,len);
                payload.property = XBT_REMOTE_DEV_PROPERTY_CONNECTED;
                payload.status = XBT_CONNECTION_STATUS_DISCONNECTED;
                request_id =0;
                (void)_xbth_update_scan_device_property_status(param.addr,XBT_SCANNED_DEVICE_PROPERTY_GET_CONNECT_REQUEST_ID,(uint8_t)0,&request_id);	
                payload.request_id = request_id;
                (void)_xbth_update_scan_device_property_status(param.addr,XBT_SCANNED_DEVICE_PROPERTY_CONNECT, (uint8_t)0,&dummy_request_id);			  
                (void)_xbth_populate_device_info(param.addr,&dev_info);
                payload.deviceinfo = &dev_info;
                XBT_D_INFO(("BTIPCClientEventHandler:: XBT_CONNECTION_STATUS_DISCONNECTED event for [%s]",dev_info.address));
                if((strlen(dev_info.address)) > 0)
                {
                    XBT_D_INFO(("BTIPCClientEventHandler:: XBT_CONNECTION_STATUS_DISCONNECTED event sent for [%s]",dev_info.address));
                    (void)_xbth_send_property_change_event(&payload);
                }
                (void)_xbth_update_scan_device_property_status(bt_event.bd_addr,XBT_SCANNED_DEVICE_PROPERTY_SET_CONNECT_REQUEST_ID,(uint8_t)0,&dummy_request_id);	
            }
            break;
        case BT_SERVER_TO_CLIENT_DISCOVERY_STARTED:
            {
                len = (uint16_t)sizeof(bt_event);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&bt_event,len);
                ev_pl.status = XBT_DEVICE_DISCOVERY_STARTED;
                strcpy_s(ev_pl.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH,MTK_DEFULT_ADAPTER_NAME);
                (void)xbth_get_num_scan_results(MTK_DEFULT_ADAPTER_NAME, &numEntries);
                ev_pl.num_scanned_devices = numEntries;
                event.event_id = XBT_EVENT_DEVICE_DISCOVERY_STATUS;
                event.payload = &ev_pl;
                event.payload_len = sizeof (XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD);
                if (xbth_send_event(&event) != 0)
                {
                    /* Sending message failed */
                    XBT_D_ERROR(("sending DISCOVERY STARTED event failed\n"));
                }
            }
            break;
        case BT_SERVER_TO_CLIENT_DISCOVERY_STOPPED:
            {
                len = (uint16_t)sizeof(bt_event);
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl,(uint8_t *)&bt_event,len);
                ev_pl.status = XBT_DEVICE_DISCOVERY_STOPPED;
                strcpy_s(ev_pl.if_name,XBT_DEVICE_INTERFACE_NAME_LENGTH,MTK_DEFULT_ADAPTER_NAME);
                (void)xbth_get_num_scan_results(MTK_DEFULT_ADAPTER_NAME, &numEntries);
                ev_pl.num_scanned_devices = numEntries;
                event.event_id = XBT_EVENT_DEVICE_DISCOVERY_STATUS;
                event.payload = &ev_pl;
                event.payload_len = sizeof (XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD);
                if (xbth_send_event(&event) != 0)
                {
                    /* Sending message failed */
                    XBT_D_ERROR(("sending DISCOVERY STOPPED event failed\n"));
                }
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE:
            {
                pl = (uint8_t *)IPCUtil_DeSerializeString(pl,btry_status.dev_addr);
                pl = (uint8_t *)IPCUtil_DeserializeUint8(pl,&(btry_status.battery_percentage));
                XBT_D_INFO(("BTIPCClientEventHandler::BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE::{%s}{val=%d}",btry_status.dev_addr,btry_status.battery_percentage));
                (void)_xbth_populate_device_info(btry_status.dev_addr,&dev_info);
                btry_status.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
                if(btry_status.deviceinfo)
                {
                    err_status = memcpy_s(btry_status.deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO),&dev_info,sizeof(XBT_REMOTE_DEVICE_INFO));
                    if(EOK == err_status)
                    {
                        event.event_id = XBT_EVENT_DEVICE_BATTERY_STATUS;
                        event.payload = &btry_status;
                        event.payload_len = sizeof (btry_status);
                        if (xbth_send_event(&event) != 0)
                        {
                            XBT_D_ERROR(("sending XBT_EVENT_DEVICE_BATTERY_STATUS event failed\n"));
                        }
                    }
                    else
                    {
                        xbth_free(btry_status.deviceinfo);
                    }
                }
            }
            break;
        case BT_SERVER_TO_CLIENT_DEVICE_GATT_STATUS:
            {
                char device_addr[MAX_BDADDR_LEN]={0};
                char app_uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH];
                uint32_t device_gatt_state;
                pl = (uint8_t *)IPCUtil_DeSerializeString(pl,device_addr);
                pl = (uint8_t *)IPCUtil_DeSerializeString(pl,app_uuid);
                pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&device_gatt_state);

                XBT_D_INFO(("BTIPCClientEventHandler::BT_SERVER_TO_CLIENT_DEVICE_GATT_STATUS::{%s}{%s}{state=%d}",device_addr,app_uuid,device_gatt_state));
                (void)_xbth_populate_device_info(device_addr,&dev_info);
                gatt_sts_pld.deviceinfo = (XBT_REMOTE_DEVICE_INFO*)xbth_malloc(sizeof(XBT_REMOTE_DEVICE_INFO));
                if(gatt_sts_pld.deviceinfo)
                {
                    memcpy_s(gatt_sts_pld.deviceinfo,sizeof(XBT_REMOTE_DEVICE_INFO),&dev_info,sizeof(XBT_REMOTE_DEVICE_INFO));
                }
                strcpy_s(gatt_sts_pld.uuid.gatt_uuid,XBT_DEVICE_SERVICE_UUIDS_LENGTH,app_uuid);
                gatt_sts_pld.uuid.uuid_property.state = XBT_GATT_UUID_STATE_ADDED;
                gatt_sts_pld.uuid.uuid_type = XBT_GATT_UUID_TYPE_SERVICE;
                gatt_sts_pld.uuid.uuid_property.primary = 0;
                event.event_id = XBT_EVENT_DEVICE_GATT_PROPERTY_STATUS;
                event.payload = &gatt_sts_pld;
                event.payload_len = sizeof(XBT_EV_DEVICE_GATT_STATUS_PAYLOAD);
                XBT_D_INFO(("BTIPCClientEventHandler::Sending: event send {=%d}",event.event_id));
                if( xbth_send_event(&event) == -1)
                {
                    XBT_D_ERROR(("Sending: event send failed{event.event_id = %d}", event.event_id));
                    if(gatt_sts_pld.deviceinfo)
                    {
                        xbth_free(gatt_sts_pld.deviceinfo);
                    }
                }
            }
            break;
#endif /*XBT_ENABLE_UEI_RCU_OTA_FEATURE*/
        case BT_SERVER_TO_CLIENT_RCU_DEVICE_REGISTRATION_SUCCESS:
        case BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE:
        case BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS:
        case BT_SERVER_TO_CLIENT_RCU_OTA_CLEANUP_RESOURCE:
        case BT_SERVER_TO_CLIENT_RCU_OTA_WRITE_DATA_PKT:
            if(f_rcu_client_intrf != NULL)
            {
                f_rcu_client_intrf->rcv_async_event(event_id,pl,pl_sz);
            }
            break;
        default:
            break;
    }
    return 0;
}

int32_t BTIPCClient_SendMsgToServer(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg)
{
    int32_t status = -1;
    if (msg)
    {
        if ((IPC_MSG_TYPE_SYNC == msg_type) && (f_bt_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE))
        {
            if(0 == IPCClient_SendSyncMsg(f_bt_ipc_client_handle, msg))
            {
                status = 0;
            }
            else
            {
                XBT_D_ERROR(("IPCClient_SendSyncMsg Failed \n"));
            }
        }
        else
        {
            XBT_D_ERROR(("BTIPCClient_SendMsgToServer::msg_type not supported or invalid client handler"));
        }
    }
    return status;
}

int32_t BTIPCClient_Init()
{
    SYSTEM_STATUS       status          = 0;
    SYSTEMCONFIG_HANDLE cfg_file        = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            bufferlen       = MAX_IPC_NAME_LENGTH;;
    int32_t              api_status      = -1;
    IPC_CLIENT_INFO     ipc_client_info = {{0}};

    XBT_D_INFO(("BTIPCClient_Init Enter!!!"));
    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            XBT_D_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                    (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char*)ipc_client_info.process_name );
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            XBT_D_ERROR(("Can't Read process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)BT_PROCESS_CONFIG_SECTION_ID,
            (const char *)BT_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            XBT_D_ERROR(("Can't Read BT_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)BT_PROCESS_CONFIG_SECTION_ID,
            (const char *)BT_PROCESS_MW_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            XBT_D_ERROR(("Can't Read BT_SERVER_MW_INTERFACE interface name \n"));
            break;
        }

         /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              BT_PROCESS_CONFIG_SECTION_ID,
                                              BT_SERVER_COMP_INDEX_ID,
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            XBT_D_ERROR(("Can't Read BT_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }


        XBT_D_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        XBT_D_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        XBT_D_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        XBT_D_INFO(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (IPC_ComponentVersion)getpid(); /* Need to modify */
        ipc_client_info.req_handler  = BTIPCClientRequestHandler;
        ipc_client_info.event_handle = BTIPCClientEventHandler;

        f_bt_ipc_client_handle = IPCClient_Create(&ipc_client_info);
        XBT_D_INFO((" %s - %d Handle[0x%x]", __func__, __LINE__, f_bt_ipc_client_handle));

        if (f_bt_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
        {
            api_status = 0;
            XBT_D_INFO(("BTIPCClient_Init: IPCClient_Create: Initialized"));
        }
        else
        {
            XBT_D_ERROR(("BTIPCClient_Init: IPCClient_Create: Failed"));
        }
    }while(0);

    if (cfg_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    xbt_rcu_ota_client_register_event_interface(&f_rcu_client_intrf);
    return api_status;
}

