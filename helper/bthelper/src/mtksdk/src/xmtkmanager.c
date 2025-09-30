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
    * Task/Module Name         : Bthelper
    * File Name                : xmtkmanager.c
    * Author                   : Bhanu Swaroop H R
    * Description              : Interfaces between Bthelper and BT Process.
    ***********************************************************************/

#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h> 


#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "xmtkmanager.h"
#include "xbthandler.h"
#include "xmtkmanager.h"
#include "xbtipc.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

/**
 * Master information of Bluetooth stack over Bluez 5.22 and above (XB5)
 */
typedef struct tag_xmtk_master
{
    uint8_t  num_adapters;       /*< Number of bluetooth devices attached in the system. */
    XMTK_ADAPTER *adapters;
}XMTK_MASTER;

static XBT_STACK_STATE  f_xmtk_state = XBT_STACK_UNINITIALISED;  /* Bluez stack state */
static XMTK_SETUP    f_xmtk_setup;    /* application setup */
static XMTK_MASTER  f_xmtk_master;    /* master record of bluez stack */
static XMTK_DISCOVERY_FILTER f_xmtk_discovery_filter = XMTK_DISCOVERY_FILTER_ALL;
uint32_t g_bt_request_id = 0;

/* MTK SDK stack related functions */
static int32_t  xmtk_start_adapter(XBT_ADAPTER_IFACE iface);
static int32_t  xmtk_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO * properties);
static int32_t  xmtk_get_paired_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t   *num_remote_devices);
static int32_t  xmtk_get_connected_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t   *num_remote_devices);
static int32_t  xmtk_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services);
static int32_t  xmtk_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val);
static int32_t  xmtk_start_device_discovery(XBT_ADAPTER_IFACE iface);
static int32_t  xmtk_stop_device_discovery(XBT_ADAPTER_IFACE iface);
static int32_t  xmtk_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device,uint32_t *req_id);
static int32_t  xmtk_cancel_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device);
static int32_t  xmtk_remove_device(XBT_ADAPTER_IFACE iface, char *remote_device);
static int32_t  xmtk_remove_all_devices(XBT_ADAPTER_IFACE iface);
static int32_t  xmtk_stop_adapter(XBT_ADAPTER_IFACE iface);
static int32_t  xmtk_start(XBT_SETUP *setup);
static int32_t  xmtk_stop(void);
static int32_t xmtk_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response);
static int32_t xmtk_get_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info);
static int32_t xmtk_set_device_discovery_filter(const XBT_ADAPTER_IFACE iface, XBT_SCAN_FILTER *filter);
static int32_t xmtk_set_remote_device_property(const XBT_ADAPTER_IFACE ifName, char *remote_address, 
                          XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val);
static int32_t xmtk_connect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id);
static int32_t xmtk_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id);
static int32_t xmtk_get_media_transport_profile_remote_device(XBT_ADAPTER_IFACE iface, char *remote_addr,char *profile_uuid,char *profile_status);

#ifdef XBT_ENABLE_VOICE_SERVICE
static int32_t xmtk_acquire_remote_voice_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
static int32_t xmtk_start_mic(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);
static int32_t xmtk_stop_mic(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);

#endif

#ifdef XBT_ENABLE_BATTERY_SERVICE
static int32_t xmtk_get_device_battery_percentage(XBT_ADAPTER_IFACE iface, char *remoteAddr, uint8_t *val);
#endif

static XBT_BTSTACK_OP f_xmtk_stack =
{
    .start = xmtk_start,
    .stop = xmtk_stop
};

static XBT_ADAPTER_OP f_xmtk_adapter =
{
    .start_adapter = xmtk_start_adapter,
    .get_adapter_properties = xmtk_get_adapter_properties,
    .get_remote_devices = xmtk_get_paired_remote_devices,
    .get_paired_remote_devices = xmtk_get_paired_remote_devices,
    .get_connected_remote_devices = xmtk_get_connected_remote_devices,
    .get_adapter_services = xmtk_get_adapter_services,
    .set_adapter_property = xmtk_set_adapter_property,
    .start_discovery = xmtk_start_device_discovery,
    .stop_discovery = xmtk_stop_device_discovery,
    .set_pin = NULL,
    .pair_device = xmtk_pair_device,    
    .cancel_pair_device = xmtk_cancel_pair_device,
    .remove_device = xmtk_remove_device,
    .remove_all_devices = xmtk_remove_all_devices,
    .stop_adapter = xmtk_stop_adapter,
    .send_response = xmtk_agent_send_repsonse,
    .send_pincode = NULL,
    .send_passkey = NULL,
    .get_remote_device_addr = NULL,
#if 0  // this is handled in xbthandler.  
    .get_num_scan_results = xmtk_get_num_scan_results,
    .retrieve_scan_results = xmtk_retrieve_scan_results,
#endif    
    .set_device_discovery_filter=xmtk_set_device_discovery_filter,
#ifdef XBT_ENABLE_VOICE_SERVICE
    .acquire_remote_voice_fd = xmtk_acquire_remote_voice_fd,
    .start_mic = xmtk_start_mic,
    .stop_mic = xmtk_stop_mic
#endif
};

static XBT_REMOTE_DEVICE_OP f_xmtk_remote_device =
{
    .get_properties = xmtk_get_properties,
    .connect_remote_device = xmtk_connect_remote_device,
    .disconnect_remote_device =xmtk_disconnect_remote_device,
    .set_remote_device_property = xmtk_set_remote_device_property,
    .get_media_transport_profile_remote_device = xmtk_get_media_transport_profile_remote_device,
#ifdef XBT_ENABLE_BATTERY_SERVICE
    .read_BatteryPercentage = xmtk_get_device_battery_percentage
#endif
};

static XBT_OP f_xmtk_ops =
{
    .stack = &f_xmtk_stack,
    .adapter = &f_xmtk_adapter,
    .remote_device = &f_xmtk_remote_device,
};

extern int BTtestfunc();
extern int32_t xmtk_bluetooth_init(void);
extern int32_t xmtk_bluetooth_stopscan(void);
extern int32_t xmtk_bluetooth_startscan(void);
extern int32_t xmtk_bluetooth_pair(char *pu8MacAddr, int *pu32DeviceType);
extern int32_t xmtk_bluetooth_unpair(char *pu8MacAddr);
extern int32_t xmtk_bluetooth_connect(int *pu32Profile, char *pu8MacAddr);
extern int32_t xmtk_bluetooth_disconnect(int *pu32Profile, char *pu8MacAddr);
void xbth_create_request_id(uint32_t *request_id);

void xbth_create_request_id(uint32_t *request_id)
{
    if(g_bt_request_id == 0xFFFFFFFF)
    {
        g_bt_request_id = 0;
    }
    g_bt_request_id++; /* start from ONE*/
    *request_id = g_bt_request_id;
}

int32_t xbt_stack_init(const int priority, XBT_OP **op)
{
    int32_t ret_val = 0;
    *op = &f_xmtk_ops;
    if((f_xmtk_state < XBT_STACK_RUNNING)||(f_xmtk_state == XBT_STACK_TERMINATED))
    {
        f_xmtk_state = XBT_STACK_INITIALISED;
        f_xmtk_master.num_adapters = 0;
        f_xmtk_setup.io_method = XBT_IO_NO_INPUT_NO_OUTPUT;
        f_xmtk_setup.dispatcher_priority = priority;
        xbth_init();

    }
    ret_val = BTIPCClient_Init();
    /*FIXME any data structure init to be done - check bluez4 code for init of scan device info.*/
    return ret_val;
}

int32_t xbt_stack_term(void)
{
    /* TO DO */
    return 0;
}
int32_t xbt_stack_get_capabilities(XBT_CAPABILITIES * const capabilities)
{
    int32_t ret_val = 0;
    capabilities->default_io = XBT_IO_CAPS_NO_INPUT_NO_OUTPUT;
    capabilities->io_caps    = 0;
    return ret_val;
}

int32_t xmtk_start(XBT_SETUP *setup)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    int32_t ret_val = -1;
    const uint8_t *args  = NULL;

    XBT_D_INFO(("Entry xmtk_start"));

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
    *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH; 
    ret_val = BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(ret_val != -1)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
    }
    else
    {
        XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

static int32_t  xmtk_stop(void)
{
    /* FIXME NOTHING TODO NOW */
    return 0;
}

static int32_t  xmtk_start_adapter(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = OK;
    /*xmtk_start would have already started the adapter of mtk - so here just send the event*/
    _xbth_send_adapter_added_event(iface);
   
    return ret_val;
}

int32_t  xmtk_stop_adapter(XBT_ADAPTER_IFACE iface)
{
    /* TODO */
    return 0;
}

static int32_t  xmtk_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO *properties)
{
    int32_t ret_val = -1;
    if(properties != NULL)
    {
        /* tbd */
    } 
    return ret_val;
}

static int32_t  xmtk_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;
    
    return ret_val;
}

static int32_t  xmtk_get_paired_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *paired_device, uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;
    /* TODO - this needs to done using the SCANNED_INFO */
    return ret_val;
}

static int32_t  xmtk_get_connected_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *connected_device, uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;
    /* TODO - this needs to done using the SCANNED_INFO */

    return ret_val;
}

static int32_t  xmtk_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services)
{
    return -1;
}

static int32_t xmtk_set_device_discovery_filter(const XBT_ADAPTER_IFACE iface, XBT_SCAN_FILTER *filter)
{
    int32_t ret_val = OK;
    int32_t index = 0;
    int32_t strcmp_rslt = 0;
    // TODO - store the filter criteria and match with MTK ones
    f_xmtk_discovery_filter = XMTK_DISCOVERY_FILTER_ALL;
    if(filter->filter_by & XBT_SCAN_FILTER_BY_SERVICE_UUID)
    {
        f_xmtk_discovery_filter = 0;
        for(index = 0;index < XBT_MAX_SERVICE_FILTERS; index++)
        {
            strcmp_s((const char*)filter->uuids[index],XBT_DEVICE_SERVICE_UUIDS_LENGTH,XMTK_HOG_UUID,&strcmp_rslt);
            if(strcmp_rslt == 0)
            {
                f_xmtk_discovery_filter |= XMTK_DISCOVERY_FILTER_HID;
                continue;
            }
            strcmp_s((const char*)filter->uuids[index],XBT_DEVICE_SERVICE_UUIDS_LENGTH,XMTK_HSP_HS_UUID,&strcmp_rslt);
            if(strcmp_rslt == 0)
            {
                f_xmtk_discovery_filter |= XMTK_DISCOVERY_FILTER_HFP;
                continue;
            }
            strcmp_s((const char*)filter->uuids[index],XBT_DEVICE_SERVICE_UUIDS_LENGTH,XMTK_A2DP_SINK_UUID,&strcmp_rslt);
            if(strcmp_rslt == 0)
            {
                f_xmtk_discovery_filter |= XMTK_DISCOVERY_FILTER_A2DP_SINK;
                continue;
            }
            strcmp_s((const char*)filter->uuids[index],XBT_DEVICE_SERVICE_UUIDS_LENGTH,XMTK_A2DP_SOURCE_UUID,&strcmp_rslt);
            if(strcmp_rslt == 0)
            {
                f_xmtk_discovery_filter |= XMTK_DISCOVERY_FILTER_A2DP_SRC;
            }
        }
    }
    return ret_val;
}

static int32_t  xmtk_start_device_discovery(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;

    XBT_D_INFO(("Entry xmtk_start_device_discovery"));

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofInt32();

    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
    stat = IPCUtil_SerializeUint32(&msg, f_xmtk_discovery_filter);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_START_SCAN;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg); //ret_val = xmtk_bluetooth_startscan();
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
            
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return OK;
}

static int32_t  xmtk_stop_device_discovery(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;

    XBT_D_INFO(("Entry xmtk_stop_device_discovery"));

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_STOP_SCAN;
    ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(ret_val != -1)
    {
        f_xmtk_discovery_filter = XMTK_DISCOVERY_FILTER_ALL;
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
    }
    else
    {
        XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
    }
    IPCUtil_FreeMessage(&msg);
    return OK;
}

static int32_t  xmtk_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device, uint32_t *req_id)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    const uint8_t *args  = NULL;
    int pu32DeviceType = 0x02;
    uint8_t val = 0;
    /* 0x01:BREDR, 0x02:BLE or 0x03:DUAL Mode */

    XBT_D_INFO(("Entry xmtk_pair_device"));

    xbth_create_request_id(req_id);
    (void)_xbth_update_scan_device_property_status(remote_device,XBT_SCANNED_DEVICE_PROPERTY_SET_PAIR_REQUEST_ID,val,req_id);
    msg_len += XBT_DEVICE_ADDRESS_LENGTH;
    msg_len += IPCUtil_SizeofUint32();

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)remote_device);
    stat |= IPCUtil_SerializeUint32(&msg,(uint32_t)pu32DeviceType);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return OK;
}

static int32_t  xmtk_cancel_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device)
{
    return xmtk_remove_device(iface,remote_device);
}

static int32_t  xmtk_remove_device(XBT_ADAPTER_IFACE iface, char *remote_dev_addr)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    uint32_t req_id = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    const uint8_t *args  = NULL;

    XBT_D_INFO(("Entry xmtk_remove_device"));

    xbth_create_request_id(&req_id);
    (void)_xbth_update_scan_device_property_status(remote_dev_addr,XBT_SCANNED_DEVICE_PROPERTY_SET_REMOVE_REQUEST_ID,0,&req_id);
    msg_len += XBT_DEVICE_ADDRESS_LENGTH;

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)remote_dev_addr);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return OK;
}

static int32_t  xmtk_remove_all_devices(XBT_ADAPTER_IFACE iface)
{
    /*TODO */
    return OK;
}

static int32_t xmtk_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response)
{
    return OK;
}

static int32_t xmtk_get_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info)
{
    int32_t ret_val = -1;
    /* TODO Use the scan_info data structure */
    if(remote!=NULL && device_info!= NULL)
    {
        ret_val = _xbth_populate_device_info(remote,device_info);
    }
    return ret_val;
}

static int32_t xmtk_set_remote_device_property(const XBT_ADAPTER_IFACE ifName, char *remote_address, 
                          XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;
    return ret_val;
}
static int32_t xmtk_connect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    const uint8_t *args  = NULL;
    uint32_t  pu32Profile = (XMTK_DEV_CNCT_PROF_HID | XMTK_DEV_CNCT_PROF_GATT);
    uint8_t val = 0;
    
    XBT_D_INFO(("Entry xmtk_pair_device"));

    xbth_create_request_id(req_id);
    (void)_xbth_update_scan_device_property_status(remote_address,XBT_SCANNED_DEVICE_PROPERTY_SET_CONNECT_REQUEST_ID,val,req_id);
    msg_len += XBT_DEVICE_ADDRESS_LENGTH;
    msg_len += IPCUtil_SizeofUint32();

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)remote_address);
    stat |= IPCUtil_SerializeUint32(&msg,pu32Profile);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}
static int32_t xmtk_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    const uint8_t *args  = NULL;
    uint32_t  pu32Profile = (XMTK_DEV_CNCT_PROF_HID | XMTK_DEV_CNCT_PROF_GATT); // 2 is for HID Profile in MTK

    XBT_D_INFO(("Entry xmtk_pair_device"));
    
    msg_len += XBT_DEVICE_ADDRESS_LENGTH;
    msg_len += IPCUtil_SizeofUint32();

    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)remote_address);
    stat |= IPCUtil_SerializeUint32(&msg,pu32Profile);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d",ret_val));
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

static int32_t xmtk_get_media_transport_profile_remote_device(const XBT_ADAPTER_IFACE iface, char *remote_addr,char *profile_uuid,char *profile_status)
{
    int32_t ret_val = -1;
    return ret_val;
}

#ifdef XBT_ENABLE_VOICE_SERVICE
static int32_t xmtk_acquire_remote_voice_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t ret_val = -1;
    return ret_val;
}

static int32_t xmtk_start_mic(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
    int32_t ret_val = -1;
    return ret_val;
}

static int32_t xmtk_stop_mic(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
    int32_t ret_val = -1;
    return ret_val;
}
#endif

#ifdef XBT_ENABLE_BATTERY_SERVICE
static int32_t xmtk_get_device_battery_percentage(XBT_ADAPTER_IFACE iface, char *remoteAddr, uint8_t *val)
{
    int32_t ret_val = -1;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    const uint8_t *args  = NULL;
    uint8_t btry_prcnt = 0;

    XBT_D_INFO(("Entry xmtk_get_device_battery_percentage"));

    msg_len += XBT_DEVICE_ADDRESS_LENGTH;

    msg_out_len += IPCUtil_SizeofInt32();
    msg_out_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeString(&msg, (uint8_t *)remoteAddr);
    *val = 0;
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = BT_CLIENT_TO_SERVER_IPC_GET_BATTERY_PERCENTAGE;
        ret_val= BTIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(ret_val != -1)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            args = IPCUtil_DeserializeUint8(args, &btry_prcnt);
            *val = btry_prcnt;
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC successfully sent reurn value from server =%d btry_prcnt=%d for dev=%s",ret_val,*val,remoteAddr));
        }
        else
        {
            XBT_D_INFO(("IPC_MSG_TYPE_SYNC msg failed for BTIPCClient_SendMsgToServer "));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}
#endif
