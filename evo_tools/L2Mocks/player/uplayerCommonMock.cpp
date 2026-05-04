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
 * uplayerCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for uplayer functions. It uses Unique class object to handle C to CPP call transition.
 */

#include "uplayerCommonMock.h"

extern "C" {

/* Mock Function Implementation - Client Registration Functions */
STATUS PLAYER_RegisterClient(UBYTE *client_name, PLAYER_CLIENT_CALLBACK_FUNC nCallback, LONG client_data, PLAYER_NOTIFY_EVENT_MASK event_group, PLAYER_CLIENT_HANDLE *hClient)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_RegisterClient(client_name, nCallback, client_data, event_group, hClient));
}

STATUS PLAYER_UnRegisterClient(PLAYER_CLIENT_HANDLE hClient)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_UnRegisterClient(hClient));
}

/* Mock Function Implementation - Session Management Functions */
STATUS PLAYER_StartSession(PLAYER_SESSION_START_PARAM start_param, PLAYER_SESSION_HANDLE *hPlayer)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_StartSession(start_param, hPlayer));
}

STATUS PLAYER_StopSession(PLAYER_SESSION_HANDLE hPlayer, PLAYER_STOP_MODE stop_mode, LONG stop_reason)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_StopSession(hPlayer, stop_mode, stop_reason));
}

/* Mock Function Implementation - Playback Control Functions */
STATUS PLAYER_SetSpeed(PLAYER_SESSION_HANDLE hPlayer, LONG pSpeed)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_SetSpeed(hPlayer, pSpeed));
}

STATUS PLAYER_SetPosition(PLAYER_SESSION_HANDLE hPlayer, PLAYER_OFFSET origin, LONG position)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_SetPosition(hPlayer, origin, position));
}

STATUS PLAYER_GetSpeed(PLAYER_SESSION_HANDLE hPlayer, LONG *pSpeed)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetSpeed(hPlayer, pSpeed));
}

STATUS PLAYER_GetPosition(PLAYER_SESSION_HANDLE hPlayer, PLAYER_OFFSET offset, LONG *pCurPosition)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetPosition(hPlayer, offset, pCurPosition));
}

/* Mock Function Implementation - Metadata and Information Functions */
STATUS PLAYER_GetAdList(PLAYER_SESSION_HANDLE hPlayer, PLAYER_AD_LIST *ad_list)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetAdList(hPlayer, ad_list));
}

STATUS PLAYER_GetMetadata(PLAYER_SESSION_HANDLE hPlayer, PLAYER_METADATA *player_metadata)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetMetadata(hPlayer, player_metadata));
}

STATUS PLAYER_GetBufferProgressMetadata(PLAYER_SESSION_HANDLE session_handle, void *buffer_progress)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetBufferProgressMetadata(session_handle, buffer_progress));
}

STATUS PLAYER_GetDuration(PLAYER_SESSION_HANDLE hPlayer, LONG *duration)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetDuration(hPlayer, duration));
}

STATUS PLAYER_GetPlayStatusInfo(PLAYER_SESSION_HANDLE hPlayer, PLAYER_PLAY_STATUS_INFO *play_status_info)
{
    return (GetInstance<uplayerCommonMock>().PLAYER_GetPlayStatusInfo(hPlayer, play_status_info));
}

/* Mock Function Implementation - MDRM API Functions */
MDRM_API_STATUS MDRM_API_DestroyRequest(MDRM_API_REQUEST_HANDLE request_handle)
{
    return (GetInstance<uplayerCommonMock>().MDRM_API_DestroyRequest(request_handle));
}

MDRM_API_HTTP_STATUS MDRM_API_MapMDRMResponseCodeToHTTPCode(MDRM_API_STATUS http_code)
{
    return (GetInstance<uplayerCommonMock>().MDRM_API_MapMDRMResponseCodeToHTTPCode(http_code));
}

MDRM_API_STATUS MDRM_API_PerformRequest(MDRM_API_REQUEST_PARAMETERS *request_params, MDRM_API_USER_TAG user_tag, MDRM_API_RESPONSE_CALLBACK response_callback, MDRM_API_REQUEST_HANDLE *request_handle)
{
    return (GetInstance<uplayerCommonMock>().MDRM_API_PerformRequest(request_params, user_tag, response_callback, request_handle));
}

MDRM_API_STATUS MDRM_API_SetConfigInfo(MDRM_API_CONFIG_INFO *config_info)
{
    return (GetInstance<uplayerCommonMock>().MDRM_API_SetConfigInfo(config_info));
}

/* Mock Function Implementation - DAI SDK API Functions */
DAI_SDK_STATUS DAI_SDK_API_GetDiagnosticsInfo(E_DAI_SDK_API_DIAGNOSTICS_TYPE diag_info_type, uint32_t diag_buffer_len, uint8_t *diag_buffer)
{
    return (GetInstance<uplayerCommonMock>().DAI_SDK_API_GetDiagnosticsInfo(diag_info_type, diag_buffer_len, diag_buffer));
}

DAI_SDK_STATUS DAI_SDK_API_RunLevelRequest(DAI_SDK_RUN_LEVEL dai_run_level_state)
{
    return (GetInstance<uplayerCommonMock>().DAI_SDK_API_RunLevelRequest(dai_run_level_state));
}

}
