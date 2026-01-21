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
 * AppEngineRPCMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test 
 *        cases for dvbsimclient.c file. It uses Unique class object to 
 *        handle C to CPP call transition.
 */

#ifndef APPENGINERPC_MOCK_HEADER
#define APPENGINERPC_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original dvbsimclient.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

/* Define types needed for SafeC mocks */
typedef int errno_t;
typedef size_t rsize_t;

#define EOK 0
#define ESZEROL 1
#define ESLEMIN 2

#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"

/* AppEngine Specific */
#include "appbase.h"
#include "cfg.h"
#include "memcfg.h"
#include "dvbsim.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#ifdef __cplusplus
}
#endif

/*
* AppEngine_dvbsimclientMock
* This class contains mock functions for external dependencies
* used by dvbsimclient.c
*/
class AppEngine_dvbsimclientMock : public virtual EvoModuleMock
{
public:
    virtual ~AppEngine_dvbsimclientMock() {}

    /* Mock for APPLISTENER_RegisterCallback */
    MOCK_METHOD(void, APPLISTENER_RegisterCallback, (EPGE_EVENT_ID event, void *handler));

    /* Mock for APPENGRPCCLIENT_SendMsgToServer */
    MOCK_METHOD(STATUS, APPENGRPCCLIENT_SendMsgToServer, (IPC_MSG_TYPE msg_type, IPCUtil_Message *msg));

    /* Mock for IPCUtil functions */
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_AllocateMessage, (IPCUtil_Message *msg, uint32_t in_len, uint32_t out_len));
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_FreeMessage, (IPCUtil_Message *msg));
    MOCK_METHOD(const uint8_t *, IPCUtil_GetOutBuffer, (IPCUtil_Message *msg));
    MOCK_METHOD(const uint8_t *, IPCUtil_DeserializeUint8, (const uint8_t *buf, uint8_t *value));
    MOCK_METHOD(const uint8_t *, IPCUtil_DeserializeUint16, (const uint8_t *buf, uint16_t *value));
    MOCK_METHOD(const uint8_t *, IPCUtil_DeserializeUint32, (const uint8_t *buf, uint32_t *value));
    MOCK_METHOD(const uint8_t *, IPCUtil_DeserializeInt32, (const uint8_t *buf, int32_t *value));
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint8, (IPCUtil_Message *msg, uint8_t value));
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeData, (IPCUtil_Message *msg, uint8_t *data, uint16_t len));
    MOCK_METHOD(const uint8_t *, IPCUtil_DeSerializeData, (const uint8_t *buf, uint8_t *data, uint16_t len));

    /* SafeC stub functions */
    MOCK_METHOD(errno_t, strstr_s, (const char *dest, rsize_t dmax, const char *src, rsize_t slen, char **substring));
    MOCK_METHOD(errno_t, memcpy_s, (void *dest, rsize_t destsz, const void *src, rsize_t count));
    MOCK_METHOD(rsize_t, strnlen_s, (const char *s, rsize_t maxsize));
    MOCK_METHOD(errno_t, strcpy_s, (char *dest, rsize_t dmax, const char *src));
    MOCK_METHOD(errno_t, strncpy_s, (char *dest, rsize_t dmax, const char *src, rsize_t slen));
    MOCK_METHOD(errno_t, memset_s, (void *dest, rsize_t destsz, int ch, rsize_t count));
    MOCK_METHOD(errno_t, memcmp_s, (const void *dest, rsize_t dmax, const void *src, rsize_t slen, int *diff));
};

#endif /* APPENGINERPC_MOCK_HEADER */
