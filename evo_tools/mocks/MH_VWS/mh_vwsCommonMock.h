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
 * mh_vwsCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for nwm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef MH_VWS_MOCK_HEADER
#define MH_VWS_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "nwm.h"
#include "vwsc_api.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class mh_vwsCommonMock
 * @brief Mock class for all public APIs in nwm.h
 */
class mh_vwsCommonMock : public EvoModuleMock
{
public:
    virtual ~mh_vwsCommonMock(){}

    // Mock APIs for nwm.h public functions
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterConnectionStatusHandler, (NWM_CONNECTION_STATUS_CLIENT handler), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterTMSConnectToCloudNotification, (VWSNWMConnectToCloudCallback handler), ());
    MOCK_METHOD(void, VWS_NWM_HandleHTTPResponseStatus, (int http_code, uint16_t ovp_ccpm_errors, char *plugin_version, char *url, uint16_t ext_be_auth_errors), ());
    MOCK_METHOD(BOOLEAN, VWS_NWM_IsConnected, (BOOLEAN allow_requests_during_sync), ());
    MOCK_METHOD(void, VWS_NWM_GetWRMState, (BOOLEAN *in_waiting_room, BOOLEAN *bkgd_wrm), ());
    MOCK_METHOD(void, VWS_NWM_UpdateDisconnectURL, (char *path), ());
    MOCK_METHOD(BOOLEAN, VWS_NWM_IsHttpServerError, (int httpCode), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterSynchronizationCallback, (VWSNWMSynchronizationCallback callback, VWS_NWM_SYNCHRONIZATION_HANDLE *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_SynchronizationConfirmed, (VWS_NWM_SYNCHRONIZATION_HANDLE handle), ());
    MOCK_METHOD(SYSTEM_STATUS, PostEventToVWSNWMThread, (uintptr_t event, void *payload, size_t payload_size), ());
    MOCK_METHOD(VWS_NWM_CONN_STATUS, VWS_NWM_GetConnectionState, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_SetAppMode, (VWS_NWM_CONN_STATUS state), ());
    MOCK_METHOD(STATUS, VWS_NWM_RegisterWaitingRoomStatusHandler, (VWSNWMWaitingRoomStatusCallback handler), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_SetConnectionMode, (BOOLEAN connected, BOOLEAN persist), ());
    MOCK_METHOD(uint32_t, VWS_NWM_CheckCTAPAboutStatus, (), ());
    MOCK_METHOD(void, VWS_NWM_UpdateOAUTHStatus, (VWSC_NWM_OAUTH_STATUS oauth_status), ());
	// Mock APIs for vwsc_api.h public functions
    MOCK_METHOD(SYSTEM_STATUS, VWS_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_API_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_API_Terminate, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_API_Register_HTTP_Server_Alias, (const char *url_path, const char *physical_path), ());
    MOCK_METHOD(void, VWSC_API_RegisterEventStatus, (bool vws_event_status), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_API_RegisterTMSEventStatusHandler, (VWSCEventStatusHandler handler), ());
};

#endif /* MH_VWS_MOCK_HEADER */