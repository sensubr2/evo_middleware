/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef _XBT_CLIENT_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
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


#define _XBT_CLIENT_H_

#define XMTK_DEV_CNCT_PROF_AUTO 0x0000
#define XMTK_DEV_CNCT_PROF_A2DP 0x0001
#define XMTK_DEV_CNCT_PROF_HID  0x0010
#define XMTK_DEV_CNCT_PROF_GATT 0x0100

typedef enum _BT_CLIENT_TO_SERVER_IPC_EVENT
{
    BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH            = 0x00000001,
    BT_CLIENT_TO_SERVER_IPC_SET_DISCOVERY_FLITER      = 0x00000002,
    BT_CLIENT_TO_SERVER_IPC_START_SCAN                = 0x00000003,
    BT_CLIENT_TO_SERVER_IPC_STOP_SCAN                 = 0x00000004,
    BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE               = 0x00000005,
    BT_CLIENT_TO_SERVER_IPC_CANCEL_PAIRING            = 0x00000006,
    BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE      = 0x00000007,
    BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE     = 0x00000008,
    BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE  = 0x00000009,
    BT_CLIENT_TO_SERVER_IPC_GET_BATTERY_PERCENTAGE    = 0x0000000A,
    BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE          = 0x0000000B,
    BT_CLIENT_TO_SERVER_IPC_RCU_TERMINATE_SERVICE     = 0x0000000C,
    BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE       = 0x0000000D,
    BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION   = 0x0000000E,
    BT_CLIENT_TO_SERVER_IPC_RCU_GET_OTA_IMAGE_VERSION = 0x0000000F,
    BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP              = 0x00000010,
    BT_CLIENT_TO_SERVER_IPC_RCU_CLOSE_SESSION         = 0x00000011,
    BT_CLIENT_TO_SERVER_IPC_RCU_DEVICE_DATA_AVAILABLE = 0x00000012
}BT_CLIENT_TO_SERVER_IPC_EVENT;

typedef enum _BT_SERVER_TO_CLIENT_IPC_EVENT
{
    BT_SERVER_TO_CLIENT_DEVICE_APPEARED                 = 0x00000001,
    BT_SERVER_TO_CLIENT_DEVICE_DISAPPEARED              = 0x00000002,
    BT_SERVER_TO_CLIENT_DEVICE_PAIRED                   = 0x00000003,
    BT_SERVER_TO_CLIENT_DEVICE_UNPAIRED                 = 0x00000004,
    BT_SERVER_TO_CLIENT_DEVICE_CONNECTED                = 0x00000005,
    BT_SERVER_TO_CLIENT_DEVICE_DISCONNECTED             = 0x00000006,
    BT_SERVER_TO_CLIENT_DEVICE_SET_BATTERY_PERCENTAGE   = 0x00000007,
    BT_SERVER_TO_CLIENT_DISCOVERY_STARTED               = 0x00000008,
    BT_SERVER_TO_CLIENT_DISCOVERY_STOPPED               = 0x00000009,
    BT_SERVER_TO_CLIENT_DEVICE_GATT_STATUS              = 0x0000000A,
    BT_SERVER_TO_CLIENT_RCU_DEVICE_REGISTRATION_SUCCESS = 0x0000000B,
    BT_SERVER_TO_CLIENT_RCU_OTA_VRSION_INFO_AVAILABLE   = 0x0000000C,
    BT_SERVER_TO_CLIENT_RCU_OTA_UPGRADE_STATUS          = 0x0000000D,
    BT_SERVER_TO_CLIENT_RCU_OTA_CLEANUP_RESOURCE        = 0x0000000E,
    BT_SERVER_TO_CLIENT_RCU_OTA_WRITE_DATA_PKT          = 0x0000000F
}BT_SERVER_TO_CLIENT_IPC_EVENT;

typedef struct tag_bt_client_rcu_upgrade_event_op
{
    void (*rcv_async_event)(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz);
}BT_CLIENT_RCU_UPGRADE_EVENT_OP;

int32_t BTIPCClient_Init(void);
int32_t BTIPCClient_SendMsgToServer(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg);
void xbt_rcu_ota_client_register_event_interface(BT_CLIENT_RCU_UPGRADE_EVENT_OP **op);


#endif /*_XBT_CLIENT_H_*/

