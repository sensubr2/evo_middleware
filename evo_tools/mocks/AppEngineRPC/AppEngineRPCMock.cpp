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
 * AppEngineRPCMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 
 *        Test cases for dvbsimclient.c. It uses Unique class object to 
 *        handle C to CPP call transition.
 */

#include "AppEngineRPCMock.h"

extern "C"
{

/* Mock implementation for APPLISTENER_RegisterCallback */
void APPLISTENER_RegisterCallback(EPGE_EVENT_ID event, void *handler)
{
    GetInstance<AppEngine_dvbsimclientMock>()
        .APPLISTENER_RegisterCallback(event, handler);
}

/* Mock implementation for APPENGRPCCLIENT_SendMsgToServer */
STATUS APPENGRPCCLIENT_SendMsgToServer(_in_ IPC_MSG_TYPE msg_type, 
                                       _in_ IPCUtil_Message *msg)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .APPENGRPCCLIENT_SendMsgToServer(msg_type, msg);
}

/* Mock implementation for IPCUtil_AllocateMessage */
SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *msg, 
                                      uint32_t in_len, uint32_t out_len)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_AllocateMessage(msg, in_len, out_len);
}

/* Mock implementation for IPCUtil_FreeMessage */
SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *msg)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_FreeMessage(msg);
}

/* Mock implementation for IPCUtil_GetOutBuffer */
const uint8_t *IPCUtil_GetOutBuffer(IPCUtil_Message *msg)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_GetOutBuffer(msg);
}

/* Mock implementation for IPCUtil_DeserializeUint8 */
const uint8_t *IPCUtil_DeserializeUint8(const uint8_t *buf, 
                                        uint8_t *value)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_DeserializeUint8(buf, value);
}

/* Mock implementation for IPCUtil_DeserializeUint16 */
const uint8_t *IPCUtil_DeserializeUint16(const uint8_t *buf, 
                                         uint16_t *value)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_DeserializeUint16(buf, value);
}

/* Mock implementation for IPCUtil_DeserializeUint32 */
const uint8_t *IPCUtil_DeserializeUint32(const uint8_t *buf, 
                                         uint32_t *value)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_DeserializeUint32(buf, value);
}

/* Mock implementation for IPCUtil_DeserializeInt32 */
const uint8_t *IPCUtil_DeserializeInt32(const uint8_t *buf, 
                                        int32_t *value)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_DeserializeInt32(buf, value);
}

/* Mock implementation for IPCUtil_SerializeUint8 */
SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *msg, uint8_t value)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_SerializeUint8(msg, value);
}

/* Mock implementation for IPCUtil_SerializeData */
SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *msg, uint8_t *data, 
                                    uint16_t len)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_SerializeData(msg, data, len);
}

/* Mock implementation for IPCUtil_DeSerializeData */
const uint8_t *IPCUtil_DeSerializeData(const uint8_t *buf, 
                                       uint8_t *data, uint16_t len)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .IPCUtil_DeSerializeData(buf, data, len);
}

/* SafeC stub implementations */
errno_t strstr_s(const char *dest, rsize_t dmax, const char *src, 
                 rsize_t slen, char **substring)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .strstr_s(dest, dmax, src, slen, substring);
}

errno_t memcpy_s(void *dest, rsize_t destsz, const void *src, rsize_t count)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .memcpy_s(dest, destsz, src, count);
}

rsize_t strnlen_s(const char *s, rsize_t maxsize)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .strnlen_s(s, maxsize);
}

errno_t strcpy_s(char *dest, rsize_t dmax, const char *src)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .strcpy_s(dest, dmax, src);
}

errno_t strncpy_s(char *dest, rsize_t dmax, const char *src, rsize_t slen)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .strncpy_s(dest, dmax, src, slen);
}

errno_t memset_s(void *dest, rsize_t destsz, int ch, rsize_t count)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .memset_s(dest, destsz, ch, count);
}

errno_t memcmp_s(const void *dest, rsize_t dmax, const void *src, 
                 rsize_t slen, int *diff)
{
    return GetInstance<AppEngine_dvbsimclientMock>()
        .memcmp_s(dest, dmax, src, slen, diff);
}

} /* extern "C" */
