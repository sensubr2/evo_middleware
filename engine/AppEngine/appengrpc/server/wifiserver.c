/*****************************************************************************
*  Copyright (c) 2017  : Cisco Systmes
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngRPC Stub
*  File Name           :  wifiserver.c
*  Author              :  Akshay R
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server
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
#include "appengrpcserver.h"
#include "wifiserver.h"

/* For Logging */
#include "applog.h"


#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params) ENG_WIFI_DBG(params)
#else
#define EPGE_DBG(params)
#endif


/*****************************************************************************
*
* Function Name :   ENGAPIWifiIsConnected
* Description   :   function to  get the whether wifi is connected .
*
* Parameters    :   void
*
* Returns       :   device handle
*****************************************************************************/
SYSTEM_STATUS ENGAPIWifiIsConnected_Stub (uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    BOOLEAN is_connected = FALSE;

    is_connected = ENGAPIWifiIsConnected();

    APPENGRPC_FillReturnStatus(msg, is_connected);

    return status;
}


/*****************************************************************************
*
* Function Name :   ENGAPIWifiGetWifiDeviceHandle
* Description   :   function to  get the wifi device handle .
*
* Parameters    :   void
*
* Returns       :   device handle
*****************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetWifiDeviceHandle_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    UBYTE device_handle = 0;

    device_handle = ENGAPIWifiGetWifiDeviceHandle();

    APPENGRPC_FillReturnStatus(msg, device_handle);

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIWifiGetConnectedAPInfor_Stub
 *  Description : Stub
 *
 *  Parameters  : IPC arguments
 *  Returns     : SYSTEM_STATUS_OK success else failure
*******************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetConnectedAPInfo_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    WIFI_AP wifi_ap;
    UBYTE device_handle = 0;
    const uint8_t *arg  = pl;

    memset(&wifi_ap, 0, sizeof(WIFI_AP));

    arg = IPCUtil_DeserializeUint8(arg, &device_handle);

    api_status  = ENGAPIWifiGetConnectedAPInfo(device_handle, &wifi_ap);

    EPGE_DBG(("ENGAPIWifiGetConnectedAPInfo: api_status[%d]", api_status));
 
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(WIFI_AP);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)wifi_ap.access_point_name,
                                    SAFE_ARRAY_SIZE(WIFI_ACCESS_POINT_NAME_MAX_LENGTH));
    status |= IPCUtil_SerializeData(msg, (uint8_t *)wifi_ap.mac_address,
                                    SAFE_ARRAY_SIZE(WIFI_MAC_ADDR_MAX_LENGTH));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIWifiGetAccessPointInfo_Stub
 *  Description : Stub
 *
 *  Parameters  : IPC arguments
 *  Returns     : SYSTEM_STATUS_OK success else failure
*******************************************************************************/
SYSTEM_STATUS ENGAPIWifiGetAccessPointInfo_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    WIFI_GET_AP_INFO_EX wifi_ap_info_ex;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    UBYTE device_handle = 0;
    const uint8_t *arg  = pl;

    memset(&wifi_ap_info_ex, 0, sizeof(WIFI_GET_AP_INFO_EX));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&device_handle, sizeof(UBYTE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&wifi_ap_info_ex.mac_addr, WIFI_MAC_ADDR_MAX_LENGTH);

    api_status = ENGAPIWifiGetAccessPointInfo(device_handle,&wifi_ap_info_ex);
    EPGE_DBG(("ENGAPIWifiGetAccessPointInfo: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(WIFI_GET_AP_INFO_EX);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&wifi_ap_info_ex,
                                    sizeof(WIFI_GET_AP_INFO_EX));

    return status;
}

#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

