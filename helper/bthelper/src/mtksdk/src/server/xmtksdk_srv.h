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
* File Name                : xmtksdk_srv.h
* Author                   : Suman
* Description              : MTK API handler Prototype.
***********************************************************************/
#ifndef _XMTK_SDK_SERVER_H_

#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif

#define _XMTK_SDK_SERVER_H_

#define MI_BLUETOOTH_DEVICE_MT7663S 1
#define XMTK_SDK_BATTERY_SERVICE_UUID "0000180F-0000-1000-8000-00805F9B34FB"
#define XMTK_SDK_BATTERY_LEVEL_UUID "00002A19-0000-1000-8000-00805F9B34FB"
#define XMTK_SDK_BATTERY_DESCP_UUID "00002902-0000-1000-8000-00805F9B34FB"

#ifdef MTK_MULTI_CLIENT_GATT_SUPPORT
int32_t xmtk_bluetooth_register_secondary_gatt_client(void);
#endif
int32_t xmtk_bluetooth_init(void);
int32_t xmtk_bluetooth_startscan(uint32_t filter);
int32_t xmtk_bluetooth_stopscan(void);
int32_t xmtk_bluetooth_pair(char *pu8MacAddr, int32_t pu32DeviceType);
int32_t xmtk_bluetooth_unpair(char *pu8MacAddr);
int32_t xmtk_bluetooth_connect(int32_t *pu32Profile, char *pu8MacAddr);
int32_t xmtk_bluetooth_disconnect(int32_t *pu32Profile, char *pu8MacAddr);

#endif /*_XMTK_SDK_SERVER_H_*/

