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
 * AppEngServerMock.h
 * ============================
 *
 * @Author - AI Generated
 * @Created date - 2025-01-20
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
   for dvbsimserver.c file. It uses a Unique class object to handle C to CPP 
   call transition.
 */

#ifndef APPENGSERVER_MOCK_HEADER
#define APPENGSERVER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original dvbsimserver.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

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
#include "apicontext.h"
#include "apiipc.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specific */
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "applog.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "dvbsimserver.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_AppEngServerMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_AppEngServerMock(){}

    /* Mock APIs for external dependencies called by dvbsimserver.c */
    
    /* IPC Utility functions */
    MOCK_METHOD(const uint8_t*, IPCUtil_DeSerializeData, 
        (const uint8_t *ptr, uint8_t *value, uint16_t len), ());
    MOCK_METHOD(const uint8_t*, IPCUtil_DeserializeUint8, 
        (const uint8_t *ptr, uint8_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_AllocateMessage, 
        (IPCUtil_Message *msg, uint32_t size, uint32_t reserved), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint32, 
        (IPCUtil_Message *msg, uint32_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint16, 
        (IPCUtil_Message *msg, uint16_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeUint8, 
        (IPCUtil_Message *msg, uint8_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeData, 
        (IPCUtil_Message *msg, uint8_t *value, uint16_t len), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_FreeMessage, (IPCUtil_Message *msg), ());

    /* DVB SIM API functions */
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetDefaultSiLanguagePref, 
        (ISO639 *arg_default_si_lang), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimSetSiLanguagePref, 
        (ISO639 si_lang), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetTimeOffset, (LONG *offset), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTOTUpdateHandler, 
        (void (*callback)(LONG)), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterSIChangeHandler, 
        (void (*callback)(USHORT, LOCATOR*, USHORT)), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterPATNotifyCallback, 
        (void (*callback)(USHORT, UBYTE)), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterServiceListUpdateHandler, 
        (void (*callback)(USHORT, USHORT, USHORT)), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceName, 
        (LOCATOR *serv_loc, UBYTE *service_name, USHORT *service_name_length), 
        ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceInfo, 
        (LOCATOR *serv_loc, DVB_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID, 
        (GROUP_ID_REF group_id_ref, ULONG *srv_group_id), ());
    MOCK_METHOD(void, ENGAPIDvbSimClearBroadcasterNetworkTuneTimer, (), ());

    /* AppEngine RPC Server functions */
    MOCK_METHOD(SYSTEM_STATUS, APPENGRPCSERVER_SendMsgToClient, 
        (IPC_MSG_TYPE msg_type, IPCUtil_Message *msg), ());
    MOCK_METHOD(SYSTEM_STATUS, APPENGRPC_FillReturnStatus, 
        (IPCUtil_Message *msg, STATUS api_status), ());
};

#endif /* APPENGSERVER_MOCK_HEADER */
