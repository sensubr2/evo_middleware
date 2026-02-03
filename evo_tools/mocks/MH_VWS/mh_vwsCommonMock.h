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
#include"type.h"



#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apirtc.h"
#include "netutils.h"
//#include "nwtype.h"
//#include "nwapi.h"
#include <http_libcurl.h>
#include <http_api_async.h>

#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "api_upnp.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

#include "memcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "dvbsim.h"
#include "streamstate.h"

#include "systemutil_json.h"
#include "systemutil_xml_private.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "vwss_conv.h"
#include "nwm.h"
#include "vwsc_api.h"
#include "csdsc.h"
#include "csds_internal.h"

#include "remoteaction.h"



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
    MOCK_METHOD(void, VWSS_API_Enable_RequestsBlock, (), ());
    MOCK_METHOD(void, VWSS_API_Disable_RequestsBlock, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_formatUtcTime, (SYSTEMTIME_TIMEDATE timedate, DOMString str_buf), ());
    MOCK_METHOD(void, VWSS_SP_REF_REMOTEACTIONNotifyResponse, (REMOTE_ACTION_RESPONSE_EVENT *response_event), ());

    // Mock APIs for systemutil_json.h public functions
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, VWSS_UTIL_InitSystemUtilJson, (SYSTEMUTIL_CTX_Context *sysutil_ctx, const char *payload), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_UTIL_GetStringValueFromJSON, (SYSTEMUTIL_JSON_Item json_payload, const char *get_item, char *destination, size_t dest_size), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_UTIL_GetItemValueFromJSON, (SYSTEMUTIL_JSON_Item json_payload, const char *get_item, void *destination), ());
    MOCK_METHOD(void, VWSS_UTIL_TermSystemUtilJson, (SYSTEMUTIL_CTX_Context *sysutil_ctx), ());
    
    // Mock APIs for CSDSC and VWSC UHE functions
    MOCK_METHOD(SYSTEM_STATUS, CSDSC_RegisterUrl_Callback, (CSDSC_SERVICE_TYPE service_type, SERVICE_URL_CB service_url_cb_func, uint32_t *cb_handle), ());
    MOCK_METHOD(USHORT, VWSC_UHE_GetDctapReqFailedCounter, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_UHE_UpdateTimeZone, (const char *time_zone, uint32_t len), ());
};

#endif /* MH_VWS_MOCK_HEADER */