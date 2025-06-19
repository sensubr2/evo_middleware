/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngine RPC Client
*  File Name           :  wificlient.c
*  Author              :  Akshay R
*  Originated          :
*
*  Description         :  Client(Applications(EPG/ITV/BROWSER/NF)) APIs to communicate
*                         with Server through IPC and engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT

/* System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apiipc.h"
#include "apiofs.h"
#include "apidev.h"
#include "api_ffs.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* AppEngine includes */
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#include "appengrpc.h"
#include "appengrpcclient.h"

/* For Logging */
#include "applog.h"


#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)


BOOLEAN ENGAPIWifiIsConnected(void)
{
    IPCUtil_Message msg = {0};
    USHORT outLen   = 0;
    BOOLEAN isConnected = FALSE;

    EPGE_DBG(("ENGAPIWifiIsConnected"));

    outLen += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, 0, outLen);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_WIFI_IS_CONNECTED;

    isConnected = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIWifiIsConnected Exit, isConnected=%u", isConnected));

    /* this method will return whether WIFI is connected */
    return isConnected;
}

UBYTE ENGAPIWifiGetWifiDeviceHandle(void)
{
    IPCUtil_Message msg = {0};
    USHORT outLen   = 0;
    UBYTE deviceHandle = 0;

    EPGE_DBG(("ENGAPIWifiGetWifiDeviceHandle"));

    outLen += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, 0, outLen);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_WIFI_GET_DEVICE_HANDLE;

    deviceHandle = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIWifiGetWifiDeviceHandle Exit, deviceHandle=%u", deviceHandle));

    /* this method will return wifi device handle */
    return deviceHandle;
}

STATUS ENGAPIWifiGetConnectedAPInfo(_in_ UBYTE device_handle,
                                    _out_ WIFI_AP *connected_ap_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_out_len    = 0u;
    uint32_t msg_in_len = 0;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    EPGE_DBG((" ENGAPIWifiGetConnectedAPInfo "));

    if (NULL != connected_ap_info)
    {
        msg_in_len += IPCUtil_SizeofUint8();
        msg_out_len += sizeof(WIFI_AP);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_WIFI_GET_CONNECTED_AP_INFO;

        /*Serialize device_handle as input parameter */
        stat = IPCUtil_SerializeUint8(&msg, device_handle);

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)&connected_ap_info->access_point_name, 
                                           SAFE_ARRAY_SIZE(WIFI_ACCESS_POINT_NAME_MAX_LENGTH));
            args = IPCUtil_DeSerializeData(args, (uint8_t*)&connected_ap_info->mac_address, 
                                           SAFE_ARRAY_SIZE(WIFI_MAC_ADDR_MAX_LENGTH));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIWifiGetConnectedAPInfo. Called Client_SendMsg function and returned status %d.", status));

    return status;
}

STATUS ENGAPIWifiGetAccessPointInfo(_in_ UBYTE device_handle,
                                    _in_out_ WIFI_GET_AP_INFO_EX * wifi_ap_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_out_len    = 0u;
    uint32_t msg_in_len = 0;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    EPGE_DBG((" ENGAPIWifiGetAccessPointInfo "));

    if (NULL != wifi_ap_info)
    {
        msg_in_len = sizeof(UBYTE);
        msg_in_len += WIFI_MAC_ADDR_MAX_LENGTH;
        msg_out_len += sizeof(WIFI_GET_AP_INFO_EX);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_WIFI_GET_ACCESS_POINT_INFO;

        /* Serialize device_handle and mac-address and input parameters */
        stat = IPCUtil_SerializeData(&msg, (uint8_t*) &device_handle, sizeof(UBYTE));
        stat = IPCUtil_SerializeData(&msg, (uint8_t*) &wifi_ap_info->mac_addr, WIFI_MAC_ADDR_MAX_LENGTH);

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)wifi_ap_info, sizeof(WIFI_GET_AP_INFO_EX));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIWifiGetAccessPointInfo. Called Client_SendMsg function and returned status %d.", status));

    return status;
}

#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

