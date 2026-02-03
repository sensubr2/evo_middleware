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
 * ipc_fwCommonMock.h
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for IPCUtil_Message external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef IPCUTIL_MSG_MOCK_HEADER
#define IPCUTIL_MSG_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "nds/xstd.h"
#include "type.h"
#include "device.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"

#include "systemconfig_common.h"
#include "system_common.h"
#include "systemconfig.h"
#include "ipcutil_msg.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class ipc_fwCommonMock : public EvoModuleMock
{
public:
    virtual ~ipc_fwCommonMock(){}

    /* Mock APIs for IPCUtil_Message functions */
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_AllocateMessage, (IPCUtil_Message *msg, uint32_t in_size, uint32_t out_size), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_FreeMessage, (IPCUtil_Message *msg), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_GetOutBuffer, (IPCUtil_Message *msg), ());
    MOCK_METHOD(uint32_t, IPCUtil_GetOutBufferSize, (IPCUtil_Message *msg), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint8, (IPCUtil_Message *msg, uint8_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeUint8, (const uint8_t *ptr, uint8_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint16, (IPCUtil_Message *msg, uint16_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeUint16, (const uint8_t *ptr, uint16_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint32, (IPCUtil_Message *msg, uint32_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeUint32, (const uint8_t *ptr, uint32_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeInt32, (IPCUtil_Message *msg, int32_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeInt32, (const uint8_t *ptr, int32_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeInt, (IPCUtil_Message *msg, int value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeInt, (const uint8_t *ptr, int *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeString, (IPCUtil_Message *msg, uint8_t *value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeSerializeString, (const uint8_t *ptr, uint8_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeData, (IPCUtil_Message *msg, uint8_t *value, uint16_t len), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeSerializeData, (const uint8_t *ptr, uint8_t *value, uint16_t len), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUintptr_t, (IPCUtil_Message *message, uintptr_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeUintptr_t, (const uint8_t *ptr, uintptr_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeIntptr_t, (IPCUtil_Message *message, intptr_t value), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_Deserializeintptr_t, (const uint8_t *ptr, intptr_t *value), ());
};

#endif /* IPCUTIL_MSG_MOCK_HEADER */