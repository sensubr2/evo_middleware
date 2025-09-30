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
* Task/Module Name         : BT HELPER
* File Name                : xomni_sdk_client.c
* Author                   : Prabhu Sammandam
* Description              : RCU OTA client functions
***********************************************************************/

#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "xbtdebug.h"
#include "xbt.h"
#include "xbtstack.h"
#include "xbtipc.h"
#include "xmtkmanager.h"
int32_t _xomni_rcu_ota_client_service_init(char* addr, char* name);
int32_t _xomni_rcu_ota_client_service_terminate(void);
int32_t _xomni_rcu_ota_client_register_device(char *addr, XBT_GATT_UUID* pst_acquire_uuid);
int32_t _xomni_rcu_ota_client_get_current_sw_version(char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
int32_t _xomni_rcu_ota_client_get_image_sw_version(char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id);
int32_t _xomni_rcu_ota_client_stop(char *addr);
int32_t _xomni_rcu_ota_client_close_session(char *addr);
int32_t _xomni_rcu_ota_client_get_device_sw_version_as_str ( char* pc_bt_addr, char* pc_ver_string );

static void _xomni_rcu_ota_client_async_event(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz);


static XBT_RCU_OTA_OP gst_rcu_ota_ops =
{
    .init                           = _xomni_rcu_ota_client_service_init,
    .terminate                      = _xomni_rcu_ota_client_service_terminate,
    .register_device                = _xomni_rcu_ota_client_register_device,
    .get_sw_version                 = _xomni_rcu_ota_client_get_current_sw_version,
    .get_image_sw_version           = _xomni_rcu_ota_client_get_image_sw_version,
    .stop                           = _xomni_rcu_ota_client_stop,
    .close_session                  = _xomni_rcu_ota_client_close_session,
    .get_device_sw_version_as_str   = _xomni_rcu_ota_client_get_device_sw_version_as_str
};
static BT_CLIENT_RCU_UPGRADE_EVENT_OP gst_rcu_ota_srv_event =
{
    .rcv_async_event = _xomni_rcu_ota_client_async_event
};
int32_t xbt_rcu_ota_stack_init( XBT_RCU_OTA_OP **ppst_rcu_ota_op )
{
    if(!ppst_rcu_ota_op)
    {
        XBT_D_ERROR(("OP func pointer NULL"));
        return -1;
    }
    *ppst_rcu_ota_op = &gst_rcu_ota_ops;

    return 0;
}

void xbt_rcu_ota_client_register_event_interface(BT_CLIENT_RCU_UPGRADE_EVENT_OP **op)
{
    if(!op)
    {
        XBT_D_ERROR(("OP func pointer NULL"));
        return;
    }
    *op = &gst_rcu_ota_srv_event;
    return;
}

static void _xomni_rcu_ota_client_async_event(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz)
{
    XBT_EVENT_RCU_OTA_PROGRESS_PAYLOAD   rcu_ota_download_percent_payload = { 0 };
    XBT_EVENT   event;
    switch(evt_id)
    {
        case BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS:
            {
                pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &rcu_ota_download_percent_payload.u32_download_percent);
                pl = (uint8_t *)IPCUtil_DeserializeInt32(pl, (int32_t*)&rcu_ota_download_percent_payload.i32_status);
                pl = (uint8_t *)IPCUtil_DeSerializeString(pl, &rcu_ota_download_percent_payload.au8_dev_addr[0]);

                XBT_D_INFO(("_xomni_rcu_ota_client_async_event::BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS::{val = %d}", rcu_ota_download_percent_payload.u32_download_percent));
                XBT_D_INFO(("_xomni_rcu_ota_client_async_event::BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS::{val = %d}", rcu_ota_download_percent_payload.i32_status));

                event.event_id    = XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS;
                event.payload     = &rcu_ota_download_percent_payload;
                event.payload_len = sizeof (rcu_ota_download_percent_payload);
                if (xbth_send_event(&event) != 0)
                {
                    XBT_D_ERROR(("sending XBT_EVENT_RCU_OTA_UPGRADE_STATUS event failed\n"));
                }
            }
            break;
        case BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE:
            {
                pl = (uint8_t *)IPCUtil_DeSerializeString(pl, &rcu_ota_download_percent_payload.au8_dev_addr[0]);
                rcu_ota_download_percent_payload.u32_download_percent = 0;
                rcu_ota_download_percent_payload.i32_status = XBT_RCU_OTA_STATUS_VERSION_AVAILABLE;

                XBT_D_INFO(("_xomni_rcu_ota_client_async_event::BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE::{val = %d}", rcu_ota_download_percent_payload.i32_status));

                event.event_id    = XBT_EVENT_RCU_OTA_DOWNLOAD_STATUS;
                event.payload     = &rcu_ota_download_percent_payload;
                event.payload_len = sizeof (rcu_ota_download_percent_payload);
                if (xbth_send_event(&event) != 0)
                {
                    XBT_D_ERROR(("sending XBT_EVENT_RCU_OTA_UPGRADE_STATUS event failed\n"));
                }
            }
            break;
        default:
            break;
    }
    return;
}

int32_t _xomni_rcu_ota_client_service_init(char* addr, char* name)
{
    int32_t         ret_val     = -1;
    IPCUtil_Message msg         = { 0 };
    SYSTEM_STATUS   stat        = SERIALIZE_FAILURE;

    XBT_D_INFO(("Entry xomni_rcu_ota_client_service_init"));

    if(!addr)
    {
        XBT_D_ERROR(("Invalid BT address"));
        return ret_val;
    }
    if(!name)
    {
        XBT_D_ERROR(("Invalid BT name"));
        return ret_val;
    }
    IPCUtil_AllocateMessage(&msg, XBT_DEVICE_ADDRESS_LENGTH + XBT_DEVICE_NAME_LENGTH, IPCUtil_SizeofInt32());

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
    stat |= IPCUtil_SerializeString(&msg, (uint8_t *)name);

    *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE;

    if((ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg)) != -1)
    {
        IPCUtil_DeserializeInt32(IPCUtil_GetOutBuffer(&msg), &ret_val);
        XBT_D_INFO(("successfully sent msg to server, ret_value=%d", ret_val));
    }
    else
    {
        XBT_D_ERROR(("Failed to send msg to server "));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

int32_t _xomni_rcu_ota_client_service_terminate(void)
{
    return 0;
}

int32_t _xomni_rcu_ota_client_register_device(char *addr, XBT_GATT_UUID* pst_acquire_uuid)
{
    int32_t         ret_val     = -1;
    IPCUtil_Message msg         = {0};
    int32_t strcmp_rslt = 0;

    XBT_D_INFO(("Entry _xomni_rcu_ota_client_register_device"));

    if(!addr)
    {
        XBT_D_ERROR(("Invalid BT address"));
        return ret_val;
    }
    if(!pst_acquire_uuid)
    {
        XBT_D_ERROR(("Invalid BT UUID"));
        return ret_val;
    }
    strcmp_s(pst_acquire_uuid->gatt_uuid,XMTK_MULTI_GATTC_APP_UUID_MAX_LEN,XMTK_MULTI_GATTC_APP_UUID,&strcmp_rslt);
    if(strcmp_rslt)
    {
        XBT_D_ERROR(("Wrong BT UUID request"));
        return ret_val;
    }
    IPCUtil_AllocateMessage(&msg, XBT_DEVICE_ADDRESS_LENGTH, IPCUtil_SizeofInt32());

    if(IPCUtil_SerializeString(&msg, (uint8_t *)addr) == SERIALIZE_OK)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE;
        if((ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg)) != -1)
        {
            IPCUtil_DeserializeInt32(IPCUtil_GetOutBuffer(&msg), &ret_val);
            XBT_D_INFO(("successfully sent msg to server, ret_value=%d", ret_val));
        }
        else
        {
            XBT_D_ERROR(("Failed to send msg to server "));
        }
    }
    else
    {
        XBT_D_ERROR(("Failed to serialize"));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

int32_t _xomni_rcu_ota_client_get_current_sw_version(char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
    int32_t         ret_val     = -1;
    IPCUtil_Message msg         = {0};
    SYSTEM_STATUS   stat        = SERIALIZE_FAILURE;

    XBT_D_INFO(("Entry xomni_rcu_ota_client_get_current_sw_version"));

    if(!addr)
    {
        XBT_D_ERROR(("Invalid BT address"));
        return ret_val;
    }
    if(!pu32_sw_version)
    {
        XBT_D_ERROR(("pu32_sw_version NULL"));
        return ret_val;
    }
    if(!pu32_sw_id)
    {
        XBT_D_ERROR(("pu32_sw_id NULL"));
        return ret_val;
    }
    IPCUtil_AllocateMessage(&msg, XBT_DEVICE_ADDRESS_LENGTH, IPCUtil_SizeofInt32() * 3);

    if((stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr)) == SERIALIZE_OK)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION;

        if((ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg)) != -1)
        {
            const uint8_t *args  = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            args = IPCUtil_DeserializeUint32(args, pu32_sw_version);
            args = IPCUtil_DeserializeUint32(args, pu32_sw_id);
            XBT_D_INFO(("successfully sent msg to server, sw_version = %d, sw_id = %d, ret_value = %d", *pu32_sw_version, *pu32_sw_id, ret_val));
        }
        else
        {
            XBT_D_ERROR(("Failed to send msg to server "));
        }
    }
    else
    {
        XBT_D_ERROR(("Failed to serialize"));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

int32_t _xomni_rcu_ota_client_get_image_sw_version(char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
    int32_t         ret_val     = -1;
    IPCUtil_Message msg         = {0};
    SYSTEM_STATUS   stat        = SERIALIZE_FAILURE;

    XBT_D_INFO(("Entry xomni_rcu_ota_client_get_current_sw_version"));

    if(!addr)
    {
        XBT_D_ERROR(("Invalid BT address"));
        return ret_val;
    }
    if(!pc_file_name)
    {
        XBT_D_ERROR(("pc_file_name NULL"));
        return ret_val;
    }
    if(!pu32_sw_version)
    {
        XBT_D_ERROR(("pu32_sw_version NULL"));
        return ret_val;
    }
    if(!pu32_sw_id)
    {
        XBT_D_ERROR(("pu32_sw_id NULL"));
        return ret_val;
    }
    IPCUtil_AllocateMessage(&msg, XBT_DEVICE_ADDRESS_LENGTH + XBT_RCU_SOFTWARE_FILE_NAME_LENGTH, IPCUtil_SizeofInt32() * 3);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)addr);
    stat |= IPCUtil_SerializeString(&msg, (uint8_t *)pc_file_name);
    
    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_GET_OTA_IMAGE_VERSION;

        if((ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg)) != -1)
        {
            const uint8_t *args  = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            args = IPCUtil_DeserializeUint32(args, pu32_sw_version);
            args = IPCUtil_DeserializeUint32(args, pu32_sw_id);
            XBT_D_INFO(("successfully sent msg to server, sw_version = %d, sw_id = %d, ret_value = %d", *pu32_sw_version, *pu32_sw_id, ret_val));
        }
        else
        {
            XBT_D_ERROR(("Failed to send msg to server "));
        }
    }
    else
    {
        XBT_D_ERROR(("Failed to serialize"));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

int32_t _xomni_rcu_ota_client_stop(char *addr)
{
    int32_t         ret_val     = -1;
    IPCUtil_Message msg         = {0};

    XBT_D_INFO(("Entry xomni_rcu_ota_client_stop"));

    if(!addr)
    {
        XBT_D_ERROR(("Invalid BT address"));
        return ret_val;
    }
    IPCUtil_AllocateMessage(&msg, XBT_DEVICE_ADDRESS_LENGTH, IPCUtil_SizeofInt32());

    if(IPCUtil_SerializeString(&msg, (uint8_t *)addr) == SERIALIZE_OK)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP;
        
        if((ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg)) != -1)
        {
            IPCUtil_DeserializeInt32(IPCUtil_GetOutBuffer(&msg), &ret_val);

            XBT_D_INFO(("successfully sent msg to server, ret_value=%d", ret_val));
        }
        else
        {
            XBT_D_ERROR(("Failed to send msg to server "));
        }
    }
    else
    {
        XBT_D_ERROR(("Failed to serialize"));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

int32_t _xomni_rcu_ota_client_close_session(char *addr)
{
    return 0;
}

int32_t _xomni_rcu_ota_client_get_device_sw_version_as_str ( char* pc_bt_addr, char* pc_ver_string )
{
    int32_t  ret_val        = -1;
    uint32_t u32_sw_version = 0;
    uint32_t u32_sw_id      = 0;
    ret_val = _xomni_rcu_ota_client_get_current_sw_version(pc_bt_addr, &u32_sw_version, &u32_sw_id);
    if(!ret_val)
    {
        /* OMNI Library returns RCU version number in 2 bytes. MSB represents minior number & LSB represents major number */
        sprintf(&pc_ver_string[0], "OMNI_%d.%d",(uint8_t)(u32_sw_version & 0xFF),(uint8_t)((u32_sw_version >> 8) & 0xFF));
    }
    return ret_val;
}


