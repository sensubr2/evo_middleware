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
 * mh_vwsCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for nwm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "mh_vwsCommonMock.h"

extern "C" {

/* Mock Function Implementation */
SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(NWM_CONNECTION_STATUS_CLIENT handler)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_RegisterConnectionStatusHandler(handler));
}

SYSTEM_STATUS VWS_NWM_RegisterTMSConnectToCloudNotification(VWSNWMConnectToCloudCallback handler)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_RegisterTMSConnectToCloudNotification(handler));
}

void VWS_NWM_HandleHTTPResponseStatus(int http_code, uint16_t ovp_ccpm_errors, char *plugin_version, char *url, uint16_t ext_be_auth_errors)
{
    GetInstance<mh_vwsCommonMock>().VWS_NWM_HandleHTTPResponseStatus(http_code, ovp_ccpm_errors, plugin_version, url, ext_be_auth_errors);
}

BOOLEAN VWS_NWM_IsConnected(BOOLEAN allow_requests_during_sync)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_IsConnected(allow_requests_during_sync));
}

void VWS_NWM_GetWRMState(BOOLEAN *in_waiting_room, BOOLEAN *bkgd_wrm)
{
    GetInstance<mh_vwsCommonMock>().VWS_NWM_GetWRMState(in_waiting_room, bkgd_wrm);
}

void VWS_NWM_UpdateDisconnectURL(char *path)
{
    GetInstance<mh_vwsCommonMock>().VWS_NWM_UpdateDisconnectURL(path);
}

BOOLEAN VWS_NWM_IsHttpServerError(int httpCode)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_IsHttpServerError(httpCode));
}

SYSTEM_STATUS VWS_NWM_Init(void)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_Init());
}

SYSTEM_STATUS VWS_NWM_RegisterSynchronizationCallback(VWSNWMSynchronizationCallback callback, VWS_NWM_SYNCHRONIZATION_HANDLE *handle)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_RegisterSynchronizationCallback(callback, handle));
}

SYSTEM_STATUS VWS_NWM_SynchronizationConfirmed(VWS_NWM_SYNCHRONIZATION_HANDLE handle)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_SynchronizationConfirmed(handle));
}

SYSTEM_STATUS PostEventToVWSNWMThread(uintptr_t event, void *payload, size_t payload_size)
{
    return (GetInstance<mh_vwsCommonMock>().PostEventToVWSNWMThread(event, payload, payload_size));
}

VWS_NWM_CONN_STATUS VWS_NWM_GetConnectionState(void)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_GetConnectionState());
}

SYSTEM_STATUS VWS_NWM_SetAppMode(VWS_NWM_CONN_STATUS state)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_SetAppMode(state));
}

STATUS VWS_NWM_RegisterWaitingRoomStatusHandler(VWSNWMWaitingRoomStatusCallback handler)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_RegisterWaitingRoomStatusHandler(handler));
}

SYSTEM_STATUS VWS_NWM_SetConnectionMode(BOOLEAN connected, BOOLEAN persist)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_SetConnectionMode(connected, persist));
}

uint32_t VWS_NWM_CheckCTAPAboutStatus(void)
{
    return (GetInstance<mh_vwsCommonMock>().VWS_NWM_CheckCTAPAboutStatus());
}

void VWS_NWM_UpdateOAUTHStatus(VWSC_NWM_OAUTH_STATUS oauth_status)
{
    GetInstance<mh_vwsCommonMock>().VWS_NWM_UpdateOAUTHStatus(oauth_status);
}

SYSTEM_STATUS VWS_Init(void)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWS_Init());
}

SYSTEM_STATUS VWS_Term(void)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWS_Term());
}

SYSTEM_STATUS VWSC_API_Init(void)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWSC_API_Init());
}

SYSTEM_STATUS VWSC_API_Terminate(void)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWSC_API_Terminate());
}

SYSTEM_STATUS VWSC_API_Register_HTTP_Server_Alias(const char *url_path, const char *physical_path)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWSC_API_Register_HTTP_Server_Alias(url_path, physical_path));
}

void VWSC_API_RegisterEventStatus(bool vws_event_status)
{
    GetInstance<MH_VWS_vwsc_apiMock>().VWSC_API_RegisterEventStatus(vws_event_status);
}

SYSTEM_STATUS VWSC_API_RegisterTMSEventStatusHandler(VWSCEventStatusHandler handler)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWSC_API_RegisterTMSEventStatusHandler(handler));
}

void VWSS_API_Disable_RequestsBlock()
{
    GetInstance<MH_VWS_vwsc_apiMock>().VWSS_API_Disable_RequestsBlock();
}

void VWSS_API_Enable_RequestsBlock()
{
    GetInstance<MH_VWS_vwsc_apiMock>().VWSS_API_Enable_RequestsBlock();
}

SYSTEM_STATUS VWSS_formatUtcTime(ULONG utc_time, uint8_t *time_str)
{
    return (GetInstance<MH_VWS_vwsc_apiMock>().VWSS_formatUtcTime(utc_time, time_str));
}

void VWSS_SP_REF_REMOTEACTIONNotifyResponse(REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    GetInstance<MH_VWS_vwsc_apiMock>().VWSS_SP_REF_REMOTEACTIONNotifyResponse(response_event);
}

}