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
 * ipc_fwCommonMock.cpp
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for IPCUtil_Message external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "ipc_fwCommonMock.h"

extern "C" {

/* Mock Function Implementation */
SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *msg, uint32_t in_size, uint32_t out_size)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_AllocateMessage(msg, in_size, out_size));
}

SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *msg)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_FreeMessage(msg));
}

const uint8_t* IPCUtil_GetOutBuffer(IPCUtil_Message *msg)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_GetOutBuffer(msg));
}

uint32_t IPCUtil_GetOutBufferSize(IPCUtil_Message *msg)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_GetOutBufferSize(msg));
}

SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *msg, uint8_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeUint8(msg, value));
}

const uint8_t* IPCUtil_DeserializeUint8(const uint8_t *ptr, uint8_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeUint8(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *msg, uint16_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeUint16(msg, value));
}

const uint8_t* IPCUtil_DeserializeUint16(const uint8_t *ptr, uint16_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeUint16(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *msg, uint32_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeUint32(msg, value));
}

const uint8_t* IPCUtil_DeserializeUint32(const uint8_t *ptr, uint32_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeUint32(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeInt32(IPCUtil_Message *msg, int32_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeInt32(msg, value));
}

const uint8_t* IPCUtil_DeserializeInt32(const uint8_t *ptr, int32_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeInt32(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeInt(IPCUtil_Message *msg, int value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeInt(msg, value));
}

const uint8_t* IPCUtil_DeserializeInt(const uint8_t *ptr, int *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeInt(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeString(IPCUtil_Message *msg, uint8_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeString(msg, value));
}

const uint8_t* IPCUtil_DeSerializeString(const uint8_t *ptr, uint8_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeSerializeString(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *msg, uint8_t *value, uint16_t len)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeData(msg, value, len));
}

const uint8_t* IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, uint16_t len)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeSerializeData(ptr, value, len));
}

SYSTEM_STATUS IPCUtil_SerializeUintptr_t(IPCUtil_Message *message, uintptr_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeUintptr_t(message, value));
}

const uint8_t* IPCUtil_DeserializeUintptr_t(const uint8_t *ptr, uintptr_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_DeserializeUintptr_t(ptr, value));
}

SYSTEM_STATUS IPCUtil_SerializeIntptr_t(IPCUtil_Message *message, intptr_t value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_SerializeIntptr_t(message, value));
}

const uint8_t* IPCUtil_Deserializeintptr_t(const uint8_t *ptr, intptr_t *value)
{
    return (GetInstance<ipc_fwCommonMock>().IPCUtil_Deserializeintptr_t(ptr, value));
}

} /* extern "C" */