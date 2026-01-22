/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * AppEngServerMock.cpp
 * ============================
 *
 * @Author - AI Generated
 * @Created date - 2025-01-20
 *
 * @brief This file contains the Mock Class implementation for GTest L1 Test cases
   for dvbsimserver.c file. It uses a Unique class object to handle C to CPP 
   call transition.
 */

#include "AppEngServerMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mock Function Implementation */

/* IPC Utility functions */
const uint8_t* IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, 
    uint16_t len)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_DeSerializeData(ptr, value, len));
}

const uint8_t* IPCUtil_DeserializeUint8(const uint8_t *ptr, uint8_t *value)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_DeserializeUint8(ptr, value));
}

SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *msg, uint32_t size, 
    uint32_t reserved)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_AllocateMessage(msg, size, reserved));
}

SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *msg, uint32_t value)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_SerializeUint32(msg, value));
}

SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *msg, uint16_t value)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_SerializeUint16(msg, value));
}

SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *msg, uint8_t value)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_SerializeUint8(msg, value));
}

SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *msg, uint8_t *value, 
    uint16_t len)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_SerializeData(msg, value, len));
}

SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *msg)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .IPCUtil_FreeMessage(msg));
}

/* DVB SIM API functions */
STATUS ENGAPIDvbSimGetDefaultSiLanguagePref(ISO639 *arg_default_si_lang)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimGetDefaultSiLanguagePref(arg_default_si_lang));
}

STATUS ENGAPIDvbSimSetSiLanguagePref(ISO639 si_lang)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimSetSiLanguagePref(si_lang));
}

STATUS ENGAPIDvbSimGetTimeOffset(LONG *offset)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimGetTimeOffset(offset));
}

void ENGAPIDvbSimRegisterTOTUpdateHandler(void (*callback)(LONG))
{
    GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimRegisterTOTUpdateHandler(callback);
}

void ENGAPIDvbSimRegisterSIChangeHandler(
    void (*callback)(USHORT, LOCATOR*, USHORT))
{
    GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimRegisterSIChangeHandler(callback);
}

void ENGAPIDvbSimRegisterPATNotifyCallback(void (*callback)(USHORT, UBYTE))
{
    GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimRegisterPATNotifyCallback(callback);
}

void ENGAPIDvbSimRegisterServiceListUpdateHandler(
    void (*callback)(USHORT, USHORT, USHORT))
{
    GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimRegisterServiceListUpdateHandler(callback);
}

STATUS ENGAPIDvbSimGetServiceName(LOCATOR *serv_loc, UBYTE *service_name, 
    USHORT *service_name_length)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimGetServiceName(serv_loc, service_name, 
            service_name_length));
}

STATUS ENGAPIDvbSimGetServiceInfo(LOCATOR *serv_loc, 
    DVB_SERVICE_INFO *service_info)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimGetServiceInfo(serv_loc, service_info));
}

STATUS ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(
    GROUP_ID_REF group_id_ref, ULONG *srv_group_id)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
            srv_group_id));
}

void ENGAPIDvbSimClearBroadcasterNetworkTuneTimer(void)
{
    GetInstance<AppEngine_AppEngServerMock>()
        .ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();
}

/* AppEngine RPC Server functions */
SYSTEM_STATUS APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE msg_type, 
    IPCUtil_Message *msg)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .APPENGRPCSERVER_SendMsgToClient(msg_type, msg));
}

SYSTEM_STATUS APPENGRPC_FillReturnStatus(IPCUtil_Message *msg, 
    STATUS api_status)
{
    return (GetInstance<AppEngine_AppEngServerMock>()
        .APPENGRPC_FillReturnStatus(msg, api_status));
}

#ifdef __cplusplus
}
#endif
