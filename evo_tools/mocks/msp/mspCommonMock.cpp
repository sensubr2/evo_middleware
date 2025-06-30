/*
 * Copyright (c) Synamedia Limited 2024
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
 * mspCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for MSP API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "mspCommonMock.h"

extern "C" {

/* Mock Function Implementation */
MSP_STATUS MSP_CreateSessionContextHandle(UCHAR *session_context_name, SESSION_CONTEXT_HANDLE *session_context_handle)
{
    return (GetInstance<mspCommonMock>().MSP_CreateSessionContextHandle(session_context_name, session_context_handle));
}

MSP_STATUS MSP_GetContextSessions(SESSION_CONTEXT_HANDLE session_context_handle, List session_handle_list)
{
    return (GetInstance<mspCommonMock>().MSP_GetContextSessions(session_context_handle, session_handle_list));
}

MSP_STATUS MSP_DestroyContext(SESSION_CONTEXT_HANDLE session_context_handle)
{
    return (GetInstance<mspCommonMock>().MSP_DestroyContext(session_context_handle));
}

MSP_STATUS MSP_CreateSession(const SESSION_INIT_INFO *session_init_info,
                             SESSION_CONTEXT_HANDLE session_context_handle,
                             MEDIA_SESSION_HANDLE *session_handle)
{
    return (GetInstance<mspCommonMock>().MSP_CreateSession(session_init_info, session_context_handle, session_handle));
}

MSP_STATUS MSP_StartSession(MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_START_OPTION start_option)
{
    return (GetInstance<mspCommonMock>().MSP_StartSession(session_handle, start_option));
}

MSP_STATUS MSP_StopSession(MEDIA_SESSION_HANDLE session_handle)
{
    return (GetInstance<mspCommonMock>().MSP_StopSession(session_handle));
}

MSP_STATUS MSP_StopSessionEx(MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{
    return (GetInstance<mspCommonMock>().MSP_StopSessionEx(session_handle, suspend_reason));
}

MSP_STATUS MSP_StartSuspendedSessions(MSP_CLIENT_ID client_id, MEDIA_SESSION_SUSPEND_REASON suspend_reason)
{
    return (GetInstance<mspCommonMock>().MSP_StartSuspendedSessions(client_id, suspend_reason));
}

MSP_STATUS MSP_DestroySession(MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    return (GetInstance<mspCommonMock>().MSP_DestroySession(session_handle, destroy_option));
}

MSP_STATUS MSP_GetMediaSessionProperty(MEDIA_SESSION_HANDLE session_handle,
                                       SESSION_PROPERTY sess_prop,
                                       PVOID value)
{
    return (GetInstance<mspCommonMock>().MSP_GetMediaSessionProperty(session_handle, sess_prop, value));
}

MSP_STATUS MSP_SetMediaSessionProperty(MEDIA_SESSION_HANDLE session_handle,
                                       SESSION_PROPERTY sess_prop,
                                       PVOID value)
{
    return (GetInstance<mspCommonMock>().MSP_SetMediaSessionProperty(session_handle, sess_prop, value));
}

MSP_STATUS MSP_GetProperty(MSP_PROPERTY msp_prop, PVOID value)
{
    return (GetInstance<mspCommonMock>().MSP_GetProperty(msp_prop, value));
}

MSP_STATUS MSP_SetProperty(MSP_PROPERTY msp_prop, PVOID value)
{
    return (GetInstance<mspCommonMock>().MSP_SetProperty(msp_prop, value));
}

MSP_STATUS MSP_RegNotifyFunc(MSP_CLIENT_ID client_id,
                             List sess_type_list,
                             List sess_handle_list,
                             MSP_NOTIFY_FUNC notify_func)
{
    return (GetInstance<mspCommonMock>().MSP_RegNotifyFunc(client_id, sess_type_list, sess_handle_list, notify_func));
}

MSP_STATUS MSP_CreateSessionViewHandle(MSP_VIEW_CREATE_PARAMS view_params,
                                       MSP_VIEW_HANDLE *view_handle,
                                       BOOL *is_reordering_allowed)
{
    return (GetInstance<mspCommonMock>().MSP_CreateSessionViewHandle(view_params, view_handle, is_reordering_allowed));
}

MSP_STATUS MSP_DestroySessionViewHandle(MSP_VIEW_HANDLE view_handle)
{
    return (GetInstance<mspCommonMock>().MSP_DestroySessionViewHandle(view_handle));
}

MSP_STATUS MSP_GetSessionList(MSP_VIEW_HANDLE view_handle, List sessions_list)
{
    return (GetInstance<mspCommonMock>().MSP_GetSessionList(view_handle, sessions_list));
}

MSP_STATUS MSP_PromoteSession(MSP_VIEW_HANDLE view_handle,
                              MEDIA_SESSION_HANDLE session_handle,
                              ULONG num_steps)
{
    return (GetInstance<mspCommonMock>().MSP_PromoteSession(view_handle, session_handle, num_steps));
}

MSP_STATUS MSP_DemoteSession(MSP_VIEW_HANDLE view_handle,
                             MEDIA_SESSION_HANDLE session_handle,
                             ULONG num_steps)
{
    return (GetInstance<mspCommonMock>().MSP_DemoteSession(view_handle, session_handle, num_steps));
}

void MSP_FindSession(MEDIA_SESSION_QUERY_INFO query_info, MEDIA_SESSION_HANDLE *session_handle)
{
    GetInstance<mspCommonMock>().MSP_FindSession(query_info, session_handle);
}

MSP_STATUS MSP_SetSessionPosition(MSP_VIEW_HANDLE view_handle,
                                  MEDIA_SESSION_HANDLE session_handle,
                                  ULONG new_posn,
                                  ULONG user_data)
{
    return (GetInstance<mspCommonMock>().MSP_SetSessionPosition(view_handle, session_handle, new_posn, user_data));
}

MSP_STATUS MSP_DestoryAllSessions(ULONG *handle,
                                  ULONG *no_of_trans_ids,
                                  MEDIA_SESSION_DESTROY_OPTION destroy_option,
                                  MSP_GROUP_DELETION_CONFIRMATION_CALLBACK callback_fun_ptr)
{
    return (GetInstance<mspCommonMock>().MSP_DestoryAllSessions(handle, no_of_trans_ids, destroy_option, callback_fun_ptr));
}

/* Mock Function Implementation for Device User Management */
XSTATUS XDEVMAN_AddDevicesUser(XCHAR *pcUserName, XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, XDEVMAN_USER_HANDLE *phDeviceUser)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_AddDevicesUser(pcUserName, deviceType, phDeviceUser));
}

XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_RemoveDevicesUser(hDeviceUser, deviceType));
}

/* Mock Function Implementation for Logical Device Management */
XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevices, XUSHORT *pReturnedDevicesNum)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetConnectedDevices(deviceType, phLDevices, pReturnedDevicesNum));
}

XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_LOGICAL_DEVICE_INFO *pDeviceInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetDeviceInfo(hLDevice, pDeviceInfo));
}

XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO *pInfo, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevice)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_FindLogicalDeviceHandle(pInfo, phLDevice));
}

/* Mock Function Implementation for Device Need Management */
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_DEVICE_NEED deviceNeed)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_SetDeviceNeed(hDeviceUser, hLDevice, deviceNeed));
}

XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_DEVICE_NEED *pDeviceNeed)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetDeviceNeed(hDeviceUser, hLDevice, pDeviceNeed));
}

XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL *pIsReady)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_DeviceIsReadyForUser(hDeviceUser, hLDevice, pIsReady));
}

/* Mock Function Implementation for Process Management */
XSTATUS XDEVMAN_SetDefaultProcessInfo(XDEVMAN_PROCESS_TYPE eProcessType, XDEVMAN_PROCESS_INFO *pProcessInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_SetDefaultProcessInfo(eProcessType, pProcessInfo));
}

XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_PROCESS_INFO *pProcessInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_RunProcess(hLDevice, pProcessInfo));
}

/* Mock Function Implementation for Physical Device Management */
XSTATUS XDEVMAN_GetConnectedPhysicalDevices(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, XDEVMAN_PHYSICAL_DEVICE_HANDLE *phPDevices, XUSHORT *pReturnedDevicesNum)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetConnectedPhysicalDevices(deviceType, phPDevices, pReturnedDevicesNum));
}

XSTATUS XDEVMAN_GetPhysicalDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_INFO *pDeviceInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetPhysicalDeviceInfo(hPDevice, pDeviceInfo));
}

XSTATUS XDEVMAN_GetPhysicalDeviceInfoEx(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_INFO_EX *pDeviceInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetPhysicalDeviceInfoEx(hPDevice, pDeviceInfo));
}

XSTATUS XDEVMAN_RunPhysicalDeviceProcess(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO *pProcessInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_RunPhysicalDeviceProcess(hPDevice, pProcessInfo));
}

XSTATUS XDEVMAN_SetDefaultPhysicalProcessInfo(XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE eProcessType, XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO *pProcessInfo)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_SetDefaultPhysicalProcessInfo(eProcessType, pProcessInfo));
}

/* Mock Function Implementation for Device Utility Functions */
XSTATUS XDEVMAN_GetDeviceSize(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XULONG *SizeInKB)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetDeviceSize(hLDevice, SizeInKB));
}

XSTATUS XDEVMAN_GetDeviceExtendedErrorInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XSTATUS last_operation_error, XSTATUS *extended_error_code)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetDeviceExtendedErrorInfo(hLDevice, last_operation_error, extended_error_code));
}

XSTATUS XDEVMAN_GetLogicalDeviceProp(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_LOGICAL_DEVICE_PROP prop, XDATA *value)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_GetLogicalDeviceProp(hLDevice, prop, value));
}

XSTATUS XDEVMAN_FindLogicalDeviceHandleEx(XDEVMAN_LOGICAL_DEVICE_PROP prop, XDATA *value, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevice)
{
    return (GetInstance<mspCommonMock>().XDEVMAN_FindLogicalDeviceHandleEx(prop, value, phLDevice));
}

/* Mock Function Implementation for Notification Registration */
XSTATUS XINIT_RegisterStateNotifyFunc(XINIT_STATE_NOTIFY_FUNC notify_func, XULONG user_data)
{
    return (GetInstance<mspCommonMock>().XINIT_RegisterStateNotifyFunc(notify_func, user_data));
}

XSTATUS XINIT_RegisterRecoveryNotifyFunc(XINIT_RECOVERY_STATUS_NOTIFY_FUNC notify_func, XULONG user_data)
{
    return (GetInstance<mspCommonMock>().XINIT_RegisterRecoveryNotifyFunc(notify_func, user_data));
}

#ifdef XTVSER_CONFIG_MW_OPENTV
XSTATUS XINIT_RegisterEventNotifyFunc(XINIT_EVENT_NOTIFY_FUNC notify_func, XULONG user_data)
{
    return (GetInstance<mspCommonMock>().XINIT_RegisterEventNotifyFunc(notify_func, user_data));
}
#endif

XSTATUS XINIT_RegisterPvrStatusNotifyFunc(XINIT_PVR_STATUS_NOTIFY_FUNC notify_func, XULONG user_data)
{
    return (GetInstance<mspCommonMock>().XINIT_RegisterPvrStatusNotifyFunc(notify_func, user_data));
}

/* Mock Function Implementation for Command Function Registration */
XSTATUS XINIT_RegisterCommandFuncs(XCHAR* clientName, XINIT_COMMAND_FUNCS command_funcs, XULONG user_data, XINIT_USER_HANDLE* phXinitUser)
{
    return (GetInstance<mspCommonMock>().XINIT_RegisterCommandFuncs(clientName, command_funcs, user_data, phXinitUser));
}

XSTATUS XINIT_UnregisterCommandFuncs(XINIT_USER_HANDLE hXinitUser)
{
    return (GetInstance<mspCommonMock>().XINIT_UnregisterCommandFuncs(hXinitUser));
}

/* Mock Function Implementation for Client Status Update */
XSTATUS XINIT_ClientEnteredMode(XINIT_USER_HANDLE hXinitUser, XINIT_MODE_BITMASK required_mode, XSTATUS mode_status)
{
    return (GetInstance<mspCommonMock>().XINIT_ClientEnteredMode(hXinitUser, required_mode, mode_status));
}

XSTATUS XINIT_ClientStoppedDevice(XINIT_USER_HANDLE hXinitUser, XDEVMAN_PHYSICAL_DEVICE_HANDLE stopped_device, XSTATUS stop_status)
{
    return (GetInstance<mspCommonMock>().XINIT_ClientStoppedDevice(hXinitUser, stopped_device, stop_status));
}

/* Mock Function Implementation for State and Status Retrieval */
XSTATUS XINIT_GetState(XINIT_STATE *pState)
{
    return (GetInstance<mspCommonMock>().XINIT_GetState(pState));
}

XSTATUS XINIT_GetLastPvrStatus(XINIT_PVR_STATUS *pStatus)
{
    return (GetInstance<mspCommonMock>().XINIT_GetLastPvrStatus(pStatus));
}

XSTATUS XINIT_GetCurrentMode(XINIT_MODE_BITMASK *pMode)
{
    return (GetInstance<mspCommonMock>().XINIT_GetCurrentMode(pMode));
}

/* Mock Function Implementation for Device and System Management */
XSTATUS XINIT_RemoveDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
    return (GetInstance<mspCommonMock>().XINIT_RemoveDevice(hPDevice));
}

XSTATUS XINIT_XTV_Shutdown(void)
{
    return (GetInstance<mspCommonMock>().XINIT_XTV_Shutdown());
}

XSTATUS XINIT_EnableMode(XINIT_MODE_BITMASK mode, XBOOL enable)
{
    return (GetInstance<mspCommonMock>().XINIT_EnableMode(mode, enable));
}

XSTATUS XINIT_EnablePvrMode(void)
{
    return (GetInstance<mspCommonMock>().XINIT_EnablePvrMode());
}

/* Mock Function Implementation for XTV Services Initialization and Shutdown */
XSTATUS X48_XTVServicesMWInit(void)
{
    return (GetInstance<mspCommonMock>().X48_XTVServicesMWInit());
}

void X48_XTVServicesMWShutdown(void *reserved)
{
    GetInstance<mspCommonMock>().X48_XTVServicesMWShutdown(reserved);
}

void XMW_XTVServicesMWShutdownComplete(void *reserved)
{
    GetInstance<mspCommonMock>().XMW_XTVServicesMWShutdownComplete(reserved);
}

void X48_Notify_Record_Permitted(void)
{
    GetInstance<mspCommonMock>().X48_Notify_Record_Permitted();
}

/* Mock Function Implementation for Application Management */
void X48_Notify_Application_Starting(const MW_APPLICATION_DESC *pMW_appl_desc)
{
    GetInstance<mspCommonMock>().X48_Notify_Application_Starting(pMW_appl_desc);
}

void X48_Notify_Application_Stopped(const MW_APPLICATION_DESC *pMW_appl_desc)
{
    GetInstance<mspCommonMock>().X48_Notify_Application_Stopped(pMW_appl_desc);
}

/* Mock Function Implementation for Platform Information and Utilities */
XSTATUS XMW_GetPlatformInfo(XPLATFORM_INFO *pPlatform_info)
{
    return (GetInstance<mspCommonMock>().XMW_GetPlatformInfo(pPlatform_info));
}

void XMW_Printf(XUCHAR *string)
{
    GetInstance<mspCommonMock>().XMW_Printf(string);
}

void XMW_WarmBoot(void)
{
    GetInstance<mspCommonMock>().XMW_WarmBoot();
}

XSTATUS XMW_CreateVirtualPMT(XCDATA *pOriginal_pmt, XDATA *pVirtual_pmt)
{
    return (GetInstance<mspCommonMock>().XMW_CreateVirtualPMT(pOriginal_pmt, pVirtual_pmt));
}

XSTATUS XMW_ActivateIdleTuningMode(void)
{
    return (GetInstance<mspCommonMock>().XMW_ActivateIdleTuningMode());
}

/* Mock Function Implementation for Setup and Configuration */
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_SetFavoriteAudioLangs(pLangs));
}

XSTATUS XMW_SETUP_GetFavoriteAudioLangs(XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_GetFavoriteAudioLangs(pLangs));
}

XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_SetFavoriteSubtitleLangs(pLangs));
}

XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_GetFavoriteSubtitleLangs(pLangs));
}

XSTATUS XMW_SETUP_SetClosedCaptions(XBOOL on)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_SetClosedCaptions(on));
}

XSTATUS XMW_SETUP_GetClosedCaptions(XBOOL *pOn)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_GetClosedCaptions(pOn));
}

XSTATUS XMW_SETUP_SetShowRedundantSubtitle(XBOOL show)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_SetShowRedundantSubtitle(show));
}

XSTATUS XMW_SETUP_GetShowRedundantSubtitle(XBOOL *pShow)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_GetShowRedundantSubtitle(pShow));
}

XSTATUS XMW_SETUP_SetLangsInfo(XUCHAR *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_SetLangsInfo(pLangs));
}

XSTATUS XMW_SETUP_GetLangsInfo(XUCHAR *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_SETUP_GetLangsInfo(pLangs));
}

/* Mock Function Implementation for Connection Management */
XSTATUS XMW_CONN_Configure(XCONNID conn_id, const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg, XCONNECTION *pNew_connection, XCONNECTION existing_connection, XRESOURCE_TYPE resource_to_share)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_Configure(conn_id, src_cfg, dest_cfg, pNew_connection, existing_connection, resource_to_share));
}

XSTATUS XMW_CONN_ConfigConn(const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg, XCONN_CONFIG_INFO *pConfig_info, XCONNECTION *pNew_connection)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_ConfigConn(src_cfg, dest_cfg, pConfig_info, pNew_connection));
}

XSTATUS XMW_CONN_Id_Possible(XCONNID conn_id, XBOOL *pPossible)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_Id_Possible(conn_id, pPossible));
}

XSTATUS XMW_CONN_GetConnID(XCONNECTION connection, XCONNID *pConn_id)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetConnID(connection, pConn_id));
}

XSTATUS XMW_CONN_Run(XCONNECTION connection)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_Run(connection));
}

XSTATUS XMW_CONN_IsRunning(XCONNECTION connection, XBOOL *pRunning)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_IsRunning(connection, pRunning));
}

XSTATUS XMW_CONN_Stop(XCONNECTION connection, XSTOP_MODE stop_mode)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_Stop(connection, stop_mode));
}

XSTATUS XMW_CONN_StopEx(XCONNECTION connection, XSTOP_MODE stop_mode, XULONG stop_reason)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_StopEx(connection, stop_mode, stop_reason));
}

XSTATUS XMW_CONN_FreeConn(XCONNECTION connection)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_FreeConn(connection));
}

XSTATUS XMW_CONN_IsPending(XCONNECTION connection, XBOOL *pPending)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_IsPending(connection, pPending));
}

/* Mock Function Implementation for Connection Language and Stream Management */
XSTATUS XMW_CONN_GetAvailableAudioLangs(XCONNECTION connection, XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetAvailableAudioLangs(connection, pLangs));
}

XSTATUS XMW_CONN_GetAvailableSubtitleLangs(XCONNECTION connection, XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetAvailableSubtitleLangs(connection, pLangs));
}

XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(XCONNECTION connection, XDATA *pLangs)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetAvailableClosedCaptionLangs(connection, pLangs));
}

XSTATUS XMW_CONN_QueryStreamComponent(XCONNECTION connection, const MW_STREAM_COMPONENT_REF *component_ref, XBOOL *pIs_running, MW_STREAM_COMPONENT_DATA *pComponent_data)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_QueryStreamComponent(connection, component_ref, pIs_running, pComponent_data));
}

XSTATUS XMW_CONN_GetMWInfo(XCONNECTION connection, MW_XCONN_INFO *pMw_xconn_info)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetMWInfo(connection, pMw_xconn_info));
}

XSTATUS XMW_CONN_GetFromTag(XCONN_MW_TAG tag, XCONNECTION *pConnection)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetFromTag(tag, pConnection));
}

XSTATUS XMW_CONN_GetTag(XCONNECTION connection, XCONN_MW_TAG *pTag)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetTag(connection, pTag));
}

XSTATUS XMW_CONN_AllowMWStop(XCONNECTION connection, XBOOL is_stop_allowed)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_AllowMWStop(connection, is_stop_allowed));
}

/* Mock Function Implementation for PVR Functions - Position, Speed, Duration */
XSTATUS XMW_CONN_SetPosition(XCONNECTION connection, XPOSITION_OFFSET from_where, XDURATION position_milli, XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_SetPosition(connection, from_where, position_milli, request_tag));
}

XSTATUS XMW_CONN_GetPosition(XCONNECTION connection, XULONG request_tag, XDURATION *pPosition_milli)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetPosition(connection, request_tag, pPosition_milli));
}

XSTATUS XMW_CONN_SetSpeed(XCONNECTION connection, XLONG speed, XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_SetSpeed(connection, speed, request_tag));
}

XSTATUS XMW_CONN_GetSpeed(XCONNECTION connection, XULONG request_tag, XLONG *pSpeed)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetSpeed(connection, request_tag, pSpeed));
}

XSTATUS XMW_CONN_IsSpeedSupported(XCONNECTION connection, XLONG *pSpeed, XBOOL *pIs_supported)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_IsSpeedSupported(connection, pSpeed, pIs_supported));
}

XSTATUS XMW_CONN_GetDuration(XCONNECTION connection, XDURATION *pPosition_milli)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_GetDuration(connection, pPosition_milli));
}

XSTATUS XMW_GetExpectedTranscodeSize(XULONG transcode_profile_id, XULONG src_duration, XULONG *expected_size_kb)
{
    return (GetInstance<mspCommonMock>().XMW_GetExpectedTranscodeSize(transcode_profile_id, src_duration, expected_size_kb));
}

XSTATUS XMW_SetXconnExtendedInfo(XCONNECTION connection, XCONN_EXT_INFO_TYPE info_type, XCONN_EXT_INFO *xconn_ext_info)
{
    return (GetInstance<mspCommonMock>().XMW_SetXconnExtendedInfo(connection, info_type, xconn_ext_info));
}

/* Mock Function Implementation for Extended Connection Information */
XSTATUS XMW_GetXconnExtendedInfo(XCONNECTION connection, XCONN_EXT_INFO_TYPE info_type, XCONN_EXT_INFO *xconn_ext_info)
{
    return (GetInstance<mspCommonMock>().XMW_GetXconnExtendedInfo(connection, info_type, xconn_ext_info));
}

/* Mock Function Implementation for Connection Notification Functions */
XSTATUS X48_CONN_Notify_Connected(XCONNECTION connection, XCONN_CONNECT_RESULT reason)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Connected(connection, reason));
}

XSTATUS X48_CONN_Notify_Running(XCONNECTION connection, XCONN_RUN_RESULT reason)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Running(connection, reason));
}

XSTATUS X48_CONN_Notify_Stopped(XCONNECTION connection, XCONN_STOP_RESULT reason)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Stopped(connection, reason));
}

XSTATUS X48_CONN_Notify_Disconnected(XCONNECTION connection, XCONN_DISCONNECT_RESULT reason)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Disconnected(connection, reason));
}

XSTATUS X48_CONN_Notify_Eof(XCONNECTION connection, XEOF_POSITION begin_or_end)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Eof(connection, begin_or_end));
}

XSTATUS X48_CONN_Notify_Speed(XCONNECTION connection, XLONG speed, XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Speed(connection, speed, request_tag));
}

XSTATUS X48_CONN_Notify_Position(XCONNECTION connection, XDURATION position_milli, XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_Position(connection, position_milli, request_tag));
}

XSTATUS X48_CONN_Notify_PMTVersionChange(XCONNECTION connection, XI64 packet_num, void *reserved)
{
    return (GetInstance<mspCommonMock>().X48_CONN_Notify_PMTVersionChange(connection, packet_num, reserved));
}

/* Mock Function Implementation for Connection Event Functions */
XSTATUS XMW_XCONN_EVENT_Monitor(XCONNECTION connection)
{
    return (GetInstance<mspCommonMock>().XMW_XCONN_EVENT_Monitor(connection));
}

XSTATUS X48_XCONN_EVENT_Notify_Status(XCONNECTION connection, XLOCATOR_EVENT *pEvent_reference, XCONN_EVENT_STATUS event_status)
{
    return (GetInstance<mspCommonMock>().X48_XCONN_EVENT_Notify_Status(connection, pEvent_reference, event_status));
}

XSTATUS X48_XCONN_EVENT_Notify_Info(XCONNECTION connection, const XCONN_EVENT_INFO *info)
{
    return (GetInstance<mspCommonMock>().X48_XCONN_EVENT_Notify_Info(connection, info));
}

XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(XCONNECTION connection, const XLOCATOR_EVENT *linked_event, const XCONN_EVENT_INFO *event_info)
{
    return (GetInstance<mspCommonMock>().X48_XCONN_EVENT_Notify_LinkedInfo(connection, linked_event, event_info));
}

/* Mock Function Implementation for SEMS Functions */
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(XUSHORT *pMax)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_GetMaxTotalMonitoredEvents(pMax));
}

XSTATUS XMW_SEMS_GetTotalMonitoredEvents(XUSHORT *pNum)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_GetTotalMonitoredEvents(pNum));
}

XSTATUS XMW_SEMS_MonitorOn(const XLOCATOR_EVENT *event_ref, const XSEMS_WINDOW *nominal_schedule, XSEMS_MONITOR_TYPE monitor_type, MW_SEMS_HANDLE *pMw_event_handle)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_MonitorOn(event_ref, nominal_schedule, monitor_type, pMw_event_handle));
}

XSTATUS XMW_SEMS_GetChangedEventInfo(MW_SEMS_HANDLE *pMw_event_handle, XSEMS_EVENT_INFO *pEvent_info, XSEMS_CHANGE *pChange_reason)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_GetChangedEventInfo(pMw_event_handle, pEvent_info, pChange_reason));
}

XSTATUS XMW_SEMS_MonitorOff(MW_SEMS_HANDLE mw_event_handle)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_MonitorOff(mw_event_handle));
}

XSTATUS XMW_SEMS_ClearAll(void)
{
    return (GetInstance<mspCommonMock>().XMW_SEMS_ClearAll());
}

XSTATUS X48_SEMS_Notify_Changed(void)
{
    return (GetInstance<mspCommonMock>().X48_SEMS_Notify_Changed());
}

/* Mock Function Implementation for Time Functions */
XSTATUS X48_TIME_Notify_Available(const XTIME *current_time)
{
    return (GetInstance<mspCommonMock>().X48_TIME_Notify_Available(current_time));
}

XSTATUS XMW_TIME_ConvertToLocal(XTIME utc_time, XTIME *pLocal_time)
{
    return (GetInstance<mspCommonMock>().XMW_TIME_ConvertToLocal(utc_time, pLocal_time));
}

XSTATUS XMW_TIME_ConvertToUTC(XTIME local_time, XTIME *pUtc_time)
{
    return (GetInstance<mspCommonMock>().XMW_TIME_ConvertToUTC(local_time, pUtc_time));
}

/* Mock Function Implementation for Alarm Functions */
XSTATUS XMW_ALARM_Set(const XDURATION time_offset, MW_ALARM_CALLBACK *pCb_function, MW_ALARM_TAG *pAlarm_tag)
{
    return (GetInstance<mspCommonMock>().XMW_ALARM_Set(time_offset, pCb_function, pAlarm_tag));
}

XSTATUS XMW_ALARM_SetTicksAlarm(const XDURATION time_offset, MW_ALARM_CALLBACK *pCb_function, MW_ALARM_TAG *pAlarm_tag)
{
    return (GetInstance<mspCommonMock>().XMW_ALARM_SetTicksAlarm(time_offset, pCb_function, pAlarm_tag));
}

XSTATUS XMW_ALARM_Cancel(MW_ALARM_TAG alarm_tag)
{
    return (GetInstance<mspCommonMock>().XMW_ALARM_Cancel(alarm_tag));
}

XSTATUS XMW_ALARM_Query(MW_ALARM_TAG alarm_tag, XDURATION *remaining_time, MW_ALARM_CALLBACK **ppCb_function)
{
    return (GetInstance<mspCommonMock>().XMW_ALARM_Query(alarm_tag, remaining_time, ppCb_function));
}

XSTATUS XMW_ALARM_CancelAll(void)
{
    return (GetInstance<mspCommonMock>().XMW_ALARM_CancelAll());
}

/* Mock Function Implementation for LED Functions */
XSTATUS XMW_LED_Request(XLED_REQUEST request)
{
    return (GetInstance<mspCommonMock>().XMW_LED_Request(request));
}

/* Mock Function Implementation for Program Functions */
XSTATUS XMW_PROGRAM_Create(const XLOCATOR_FILE *pFile)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_Create(pFile));
}

XSTATUS XMW_PROGRAM_Delete(const XLOCATOR_FILE *pFile)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_Delete(pFile));
}

XSTATUS XMW_PROGRAM_GetSize(const XLOCATOR_FILE *pFile, XULONG *pSize)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_GetSize(pFile, pSize));
}

XSTATUS XMW_PROGRAM_IsExist(const XLOCATOR_FILE *pFile, XBOOL *pIs_exist)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_IsExist(pFile, pIs_exist));
}

XSTATUS XMW_PROGRAM_GetDuration(const XLOCATOR_FILE *pFile, XDURATION *pDuration)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_GetDuration(pFile, pDuration));
}

XSTATUS XMW_PROGRAM_Cut(const XLOCATOR_FILE *pFile, XPOSITION_OFFSET from_where, XDURATION cut_position, XDURATION *pReal_cut_position)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_Cut(pFile, from_where, cut_position, pReal_cut_position));
}

XSTATUS XMW_PROGRAM_CutAndSave(const XLOCATOR_FILE *pFile, const XLOCATOR_FILE *pSave_file, XPOSITION_OFFSET from_where, XDURATION cut_position, XDURATION *pReal_cut_position)
{
    return (GetInstance<mspCommonMock>().XMW_PROGRAM_CutAndSave(pFile, pSave_file, from_where, cut_position, pReal_cut_position));
}

/* Mock Function Implementation for Locator Functions */
XSTATUS XMW_LOCATOR_GetType(const XLOCATOR *pLocator, XUCHAR *pLocator_type)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_GetType(pLocator, pLocator_type));
}

XSTATUS XMW_LOCATOR_GetMWInfo(const XLOCATOR *pLocator, MW_XLOCATOR_INFO *pMw_locator_info)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_GetMWInfo(pLocator, pMw_locator_info));
}

XSTATUS XMW_LOCATOR_IsSame(const XLOCATOR *pFirst_locator, const XLOCATOR *pSecond_locator, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IsSame(pFirst_locator, pSecond_locator, pIs_same));
}

XSTATUS XMW_LOCATOR_IsLegal(XLOCATOR *pLocator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IsLegal(pLocator, pIs_legal));
}

XSTATUS XMW_LOCATOR_Copy(XLOCATOR *pDest_locator, const XLOCATOR *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_Copy(pDest_locator, pSource_locator));
}

XSTATUS XMW_LOCATOR_Serialize(const XLOCATOR *pLocator, XDATA *pSerialize_buffer)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_Serialize(pLocator, pSerialize_buffer));
}

XSTATUS XMW_LOCATOR_Deserialize(XCDATA *pBuffer, XLOCATOR *pLocator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_Deserialize(pBuffer, pLocator));
}

/* Mock Function Implementation for Event Locator Functions */
XSTATUS XMW_LOCATOR_MakeEvent(XBOOL valid_event_id, MW_EVENT_REF mw_event_ref, XLOCATOR *pEvent_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeEvent(valid_event_id, mw_event_ref, pEvent_ref));
}

XSTATUS XMW_LOCATOR_ReadEvent(const XLOCATOR *event_ref, XBOOL *pValid_event_id, MW_EVENT_REF *pMw_event_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_ReadEvent(event_ref, pValid_event_id, pMw_event_ref));
}

XSTATUS XMW_LOCATOR_EVENT_Make(XBOOL valid_event_id, MW_EVENT_REF mw_event_ref, XLOCATOR_EVENT *pEvent_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, pEvent_ref));
}

XSTATUS XMW_LOCATOR_EVENT_Read(const XLOCATOR_EVENT *event_ref, XBOOL *pValid_event_id, MW_EVENT_REF *pMw_event_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_Read(event_ref, pValid_event_id, pMw_event_ref));
}

XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(const XLOCATOR_EVENT *event, XLOCATOR *pEvent_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorEvent(event, pEvent_ref));
}

XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(const XLOCATOR_EVENT *event, XLOCATOR *pEvent_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorEvent_External(event, pEvent_ref));
}

XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(const XLOCATOR *event, XLOCATOR_EVENT *pEvent_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_MakeFromLocator(event, pEvent_ref));
}

XSTATUS XMW_LOCATOR_EVENT_IsSame(const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_IsSame(pFirst_locator, pSecond_locator, pIs_same));
}

XSTATUS XMW_LOCATOR_EVENT_IsLegal(XLOCATOR_EVENT *pLocator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_IsLegal(pLocator, pIs_legal));
}

XSTATUS XMW_LOCATOR_EVENT_Copy(XLOCATOR_EVENT *pDest_locator, const XLOCATOR_EVENT *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_Copy(pDest_locator, pSource_locator));
}

XSTATUS XMW_LOCATOR_IsSameService(const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same_service)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IsSameService(pFirst_locator, pSecond_locator, pIs_same_service));
}

XSTATUS XMW_LOCATOR_IsSameTransportStream(const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same_transport_stream)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IsSameTransportStream(pFirst_locator, pSecond_locator, pIs_same_transport_stream));
}

XSTATUS XMW_LOCATOR_EVENT_IsEventBookable(const XLOCATOR_EVENT *pEvent_locator, XBOOL *pIs_bookable)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_IsEventBookable(pEvent_locator, pIs_bookable));
}

/* Mock Function Implementation for File Locator Functions */
XSTATUS XMW_LOCATOR_MakeFile(const XCDATA *file_name, XUCHAR file_open_type, XLOCATOR *pFile_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFile(file_name, file_open_type, pFile_ref));
}

XSTATUS XMW_LOCATOR_ReadFile(const XLOCATOR *file_ref, XUCHAR *pFile_open_type, XDATA *pFile_name)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_ReadFile(file_ref, pFile_open_type, pFile_name));
}

XSTATUS XMW_LOCATOR_FILE_Make(const XCDATA *file_name, XUCHAR file_open_type, XLOCATOR_FILE *pFile_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_Make(file_name, file_open_type, pFile_ref));
}

XSTATUS XMW_LOCATOR_FILE_Read(const XLOCATOR_FILE *file_ref, XUCHAR *pFile_open_type, XDATA *pFile_name)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_Read(file_ref, pFile_open_type, pFile_name));
}

XSTATUS XMW_LOCATOR_MakeFromLocatorFile(const XLOCATOR_FILE *pFile, XLOCATOR *pXloc)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorFile(pFile, pXloc));
}

XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(const XLOCATOR *pXloc, XLOCATOR_FILE *pFile)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_MakeFromLocator(pXloc, pFile));
}

XSTATUS XMW_LOCATOR_FILE_IsSame(const XLOCATOR_FILE *pFirst_locator, const XLOCATOR_FILE *pSecond_locator, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_IsSame(pFirst_locator, pSecond_locator, pIs_same));
}

XSTATUS XMW_LOCATOR_FILE_IsLegal(XLOCATOR_FILE *pLocator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_IsLegal(pLocator, pIs_legal));
}

XSTATUS XMW_LOCATOR_FILE_Copy(XLOCATOR_FILE *pDest_locator, const XLOCATOR_FILE *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_FILE_Copy(pDest_locator, pSource_locator));
}

/* Mock Function Implementation for Decoder Locator Functions */
XSTATUS XMW_LOCATOR_MakeDecoder(const XULONG decoder_id, XLOCATOR *pDecoder_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeDecoder(decoder_id, pDecoder_locator));
}

XSTATUS XMW_LOCATOR_ReadDecoder(const XLOCATOR *decoder_locator, XULONG *pDecoder_id)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_ReadDecoder(decoder_locator, pDecoder_id));
}

XSTATUS XMW_LOCATOR_DECODER_Make(const XULONG decoder_id, XLOCATOR_DECODER *pDecoder_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_Make(decoder_id, pDecoder_locator));
}

XSTATUS XMW_LOCATOR_DECODER_Read(const XLOCATOR_DECODER *decoder_locator, XULONG *pDecoder_id)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_Read(decoder_locator, pDecoder_id));
}

XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(const XLOCATOR_DECODER *pDecoder, XLOCATOR *pXloc)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorDecoder(pDecoder, pXloc));
}

/* Mock Function Implementation for Decoder Locator Functions */
XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(const XLOCATOR *pXloc, XLOCATOR_DECODER *pDecoder)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_MakeFromLocator(pXloc, pDecoder));
}

XSTATUS XMW_LOCATOR_DECODER_IsSame(const XLOCATOR_DECODER *pFirst_locator, const XLOCATOR_DECODER *pSecond_locator, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_IsSame(pFirst_locator, pSecond_locator, pIs_same));
}

XSTATUS XMW_LOCATOR_DECODER_IsLegal(XLOCATOR_DECODER *pLocator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_IsLegal(pLocator, pIs_legal));
}

XSTATUS XMW_LOCATOR_DECODER_Copy(XLOCATOR_DECODER *pDest_locator, const XLOCATOR_DECODER *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_DECODER_Copy(pDest_locator, pSource_locator));
}

/* Mock Function Implementation for IP Program Locator Functions */
XSTATUS XMW_LOCATOR_MakeIpProgram(MW_IP_PROGRAM_REF mw_ip_program_ref, XLOCATOR *pIp_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeIpProgram(mw_ip_program_ref, pIp_program_ref));
}

XSTATUS XMW_LOCATOR_ReadIpProgram(const XLOCATOR *pIp_program_ref, MW_IP_PROGRAM_REF *pMw_ip_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_ReadIpProgram(pIp_program_ref, pMw_ip_program_ref));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(MW_IP_PROGRAM_REF mw_ip_program_ref, XLOCATOR_IP_PROGRAM *pIp_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_program_ref, pIp_program_ref));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_Read(const XLOCATOR_IP_PROGRAM *pIp_program_ref, MW_IP_PROGRAM_REF *pMw_ip_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_Read(pIp_program_ref, pMw_ip_program_ref));
}

XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(const XLOCATOR_IP_PROGRAM *pIp_program, XLOCATOR *pIp_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorIpProgram(pIp_program, pIp_program_ref));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(const XLOCATOR *pIp_program, XLOCATOR_IP_PROGRAM *pIp_program_ref)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(pIp_program, pIp_program_ref));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame(const XLOCATOR_IP_PROGRAM *pFirst_ip_program, const XLOCATOR_IP_PROGRAM *pSecond_ip_program, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_IsSame(pFirst_ip_program, pSecond_ip_program, pIs_same));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal(const XLOCATOR_IP_PROGRAM *pIp_program_locator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_IsLegal(pIp_program_locator, pIs_legal));
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy(XLOCATOR_IP_PROGRAM *pDest_locator, const XLOCATOR_IP_PROGRAM *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_IP_PROGRAM_Copy(pDest_locator, pSource_locator));
}

/* Mock Function Implementation for Null Locator Functions */
XSTATUS XMW_LOCATOR_MakeNull(XLOCATOR *pNull_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeNull(pNull_locator));
}

/* Mock Function Implementation for CA Functions */
XSTATUS XMW_CA_Request(XMW_CA_REQUEST_INFO *pRequest_info, XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().XMW_CA_Request(pRequest_info, request_tag));
}

XSTATUS XMW_CA_CancelRequest(XULONG request_tag)
{
    return (GetInstance<mspCommonMock>().XMW_CA_CancelRequest(request_tag));
}

void X48_Notify_CA_Request(XMW_CA_REQUEST_RESPONSE *pResponse, XULONG request_tag)
{
    GetInstance<mspCommonMock>().X48_Notify_CA_Request(pResponse, request_tag);
}

XSTATUS X48_GetXconnExtendedInfo(XCONNECTION xconnection, XCONN_EXT_INFO_TYPE xcon_type, XCONN_EXT_INFO *xconn_ext_info)
{
    return (GetInstance<mspCommonMock>().X48_GetXconnExtendedInfo(xconnection, xcon_type, xconn_ext_info));
}

XSTATUS X48_SetXconnExtendedInfo(XCONNECTION xconnection, XCONN_EXT_INFO_TYPE xcon_type, XCONN_EXT_INFO *xconn_ext_info)
{
    return (GetInstance<mspCommonMock>().X48_SetXconnExtendedInfo(xconnection, xcon_type, xconn_ext_info));
}

void X48_Notify_CA_Message(XULONG event_id, XULONG event_payload_handle)
{
    GetInstance<mspCommonMock>().X48_Notify_CA_Message(event_id, event_payload_handle);
}

/* Mock Function Implementation for Connection Manager Functions */
XSTATUS XMW_CONMGR_Init(void)
{
    return (GetInstance<mspCommonMock>().XMW_CONMGR_Init());
}

XSTATUS X48_CONMGR_NotifyEvent(XCONMGR_MESSAGE *msg)
{
    return (GetInstance<mspCommonMock>().X48_CONMGR_NotifyEvent(msg));
}

void XMW_CONMGR_FreeEvent(XCONMGR_MESSAGE *msg)
{
    GetInstance<mspCommonMock>().XMW_CONMGR_FreeEvent(msg);
}

void XMW_CONMGR_Close(void)
{
    GetInstance<mspCommonMock>().XMW_CONMGR_Close();
}

/* Mock Function Implementation for Additional Functions */
#ifdef XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE
XSTATUS XMW_GetDisappearedLocator(XLOCATOR_EVENT old_event_ref, XSEMS_WINDOW event_details, XLOCATOR_EVENT *new_event_ref)
{
    return (GetInstance<mspCommonMock>().XMW_GetDisappearedLocator(old_event_ref, event_details, new_event_ref));
}
#endif

XSTATUS XMW_LOCATOR_EVENT_Compare(const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XLONG *pAnswer)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_EVENT_Compare(pFirst_locator, pSecond_locator, pAnswer));
}

XSTATUS XMW_GetTotalFrontendsOfType(const XFRONTEND_TYPE front_end_type, XUCHAR *number_of_frontends)
{
    return (GetInstance<mspCommonMock>().XMW_GetTotalFrontendsOfType(front_end_type, number_of_frontends));
}

XSTATUS XMW_LOCATOR_GetFrontEndType(const XLOCATOR *src_locator, XFRONTEND_TYPE *frontend_type)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_GetFrontEndType(src_locator, frontend_type));
}

XSTATUS XMW_SelectAVService(XCONNECTION xconnection, XLOCATOR *src_cfg)
{
    return (GetInstance<mspCommonMock>().XMW_SelectAVService(xconnection, src_cfg));
}

XSTATUS XMW_CONN_SessionConfigure(XULONG handle, XPLAYER_CONFIG_PARAM *config_param)
{
    return (GetInstance<mspCommonMock>().XMW_CONN_SessionConfigure(handle, config_param));
}

/* Mock Function Implementation for Context Locator Functions */
XSTATUS XMW_LOCATOR_CONTEXT_Copy(XLOCATOR_CONTEXT *pDest_locator, const XLOCATOR_CONTEXT *pSource_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_Copy(pDest_locator, pSource_locator));
}

XSTATUS XMW_LOCATOR_CONTEXT_Make(const XULONG context_id, XLOCATOR_CONTEXT *pContext_locator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_Make(context_id, pContext_locator));
}

XSTATUS XMW_LOCATOR_MakeContext(const XULONG context_id, XLOCATOR *pLocator)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeContext(context_id, pLocator));
}

XSTATUS XMW_LOCATOR_ReadContext(const XLOCATOR *context_locator, XULONG *pContext_id)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_ReadContext(context_locator, pContext_id));
}

XSTATUS XMW_LOCATOR_CONTEXT_Read(const XLOCATOR_CONTEXT *context_locator, XULONG *pContext_id)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_Read(context_locator, pContext_id));
}

XSTATUS XMW_LOCATOR_MakeFromLocatorContext(const XLOCATOR_CONTEXT *pContext, XLOCATOR *pXloc)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_MakeFromLocatorContext(pContext, pXloc));
}

XSTATUS XMW_LOCATOR_CONTEXT_MakeFromLocator(const XLOCATOR *pXloc, XLOCATOR_CONTEXT *pContext)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_MakeFromLocator(pXloc, pContext));
}

XSTATUS XMW_LOCATOR_CONTEXT_IsSame(const XLOCATOR_CONTEXT *pFirst_locator, const XLOCATOR_CONTEXT *pSecond_locator, XBOOL *pIs_same)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_IsSame(pFirst_locator, pSecond_locator, pIs_same));
}

XSTATUS XMW_LOCATOR_CONTEXT_IsLegal(XLOCATOR_CONTEXT *pLocator, XBOOL *pIs_legal)
{
    return (GetInstance<mspCommonMock>().XMW_LOCATOR_CONTEXT_IsLegal(pLocator, pIs_legal));
}

/* Mock Function Implementation for Verifier Operations */
XSTATUS XMW_PerformVerifierOperation(VERIFIER_OPERATION_TYPE operation_type, VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data, XUCHAR *input_data, XULONG input_data_size, XUCHAR *output_data, XULONG *output_data_size)
{
    return (GetInstance<mspCommonMock>().XMW_PerformVerifierOperation(operation_type, key_data, input_data, input_data_size, output_data, output_data_size));
}

XSTATUS XKEYWORDS_Open(XKEYWORDS_TABLE keywords_table, XKEYWORDS_HANDLE *p_keywords_handle, XCHAR *keywords_name)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_Open(keywords_table, p_keywords_handle, keywords_name));
}

XSTATUS XKEYWORDS_Close(XKEYWORDS_HANDLE keywords_handle)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_Close(keywords_handle));
}

XSTATUS XKEYWORDS_AddKeyword(XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_DATA *p_keyword_data, XKEYWORDS_KEY *p_keyword_key)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_AddKeyword(keywords_handle, p_keyword_data, p_keyword_key));
}

XSTATUS XKEYWORDS_DeleteKeyword(XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_keyword_key)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_DeleteKeyword(keywords_handle, p_keyword_key));
}

XSTATUS XKEYWORDS_GetKeyword(XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_keyword_key, XKEYWORDS_DATA *p_keyword_data)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_GetKeyword(keywords_handle, p_keyword_key, p_keyword_data));
}

XSTATUS XKEYWORDS_SetFilterSortData(XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_FILTER_DATA *p_filter_data, XKEYWORDS_SORT_DATA *p_sort_data)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_SetFilterSortData(keywords_handle, p_filter_data, p_sort_data));
}

XSTATUS XKEYWORDS_FindNextInView(XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_prev_keyword_key, XKEYWORDS_KEY *p_next_keyword_key, XKEYWORDS_DATA *p_next_keyword_data)
{
    return (GetInstance<mspCommonMock>().XKEYWORDS_FindNextInView(keywords_handle, p_prev_keyword_key, p_next_keyword_key, p_next_keyword_data));
}

XSTATUS XUTIL_DiskSizeInSeconds(XDURATION *pDuration)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskSizeInSeconds(pDuration));
}

XSTATUS XUTIL_DiskUsedSizeInSeconds(XDURATION *pDuration)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskUsedSizeInSeconds(pDuration));
}

XSTATUS XUTIL_DiskFreeSizeInSeconds(XDURATION *pDuration)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskFreeSizeInSeconds(pDuration));
}

XSTATUS XUTIL_DiskSizeInKB(XULONG *pSize)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskSizeInKB(pSize));
}

XSTATUS XUTIL_DiskFreeSizeInKB(XULONG *pSize)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskFreeSizeInKB(pSize));
}

XSTATUS XUTIL_DiskUsedSizeInKB(XULONG *pSize)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskUsedSizeInKB(pSize));
}

XSTATUS XUTIL_DiskFormat(void)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskFormat());
}

XSTATUS XUTIL_GetCaHandleByCaServiceId(XDATA caServiceId, XDATA *pCaHandle)
{
    return (GetInstance<mspCommonMock>().XUTIL_GetCaHandleByCaServiceId(caServiceId, pCaHandle));
}

XSTATUS XUTIL_GetVersionString(XSTRING version_string)
{
    return (GetInstance<mspCommonMock>().XUTIL_GetVersionString(version_string));
}

XSTATUS XUTIL_DiskCleanUp(void)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiskCleanUp());
}

XSTATUS XUTIL_Delay(XULONG value)
{
    return (GetInstance<mspCommonMock>().XUTIL_Delay(value));
}

XSTATUS XUTIL_XTV_Term(void)
{
    return (GetInstance<mspCommonMock>().XUTIL_XTV_Term());
}

XSTATUS XUTIL_DISK_GetDefaultDriveId(XUCHAR *pDrive_id)
{
    return (GetInstance<mspCommonMock>().XUTIL_DISK_GetDefaultDriveId(pDrive_id));
}

XSTATUS XUTIL_DISK_GetInfo(XUCHAR* pDrive_id, XULONG info_id, XCDATA pInParams, XDATA* pOutParams)
{
    return (GetInstance<mspCommonMock>().XUTIL_DISK_GetInfo(pDrive_id, info_id, pInParams, pOutParams));
}

XSTATUS XUTIL_DISK_ExecuteTest(XUCHAR* drive_id, XULONG test_id, XCDATA *pInParams)
{
    return (GetInstance<mspCommonMock>().XUTIL_DISK_ExecuteTest(drive_id, test_id, pInParams));
}

XSTATUS XUTIL_DISK_AbortTest(XUCHAR* drive_id, XULONG *pResult)
{
    return (GetInstance<mspCommonMock>().XUTIL_DISK_AbortTest(drive_id, pResult));
}

XSTATUS XUTIL_WarmBoot(void)
{
    return (GetInstance<mspCommonMock>().XUTIL_WarmBoot());
}

XSTATUS XUTIL_GetFatalErrorStatus(XDATA* pFatal_error_status)
{
    return (GetInstance<mspCommonMock>().XUTIL_GetFatalErrorStatus(pFatal_error_status));
}

XSTATUS XUTIL_Restart(void)
{
    return (GetInstance<mspCommonMock>().XUTIL_Restart());
}

#ifdef XTVSER_FEATURE_HDD_EXTENDER
XSTATUS XUTIL_FormatLogicalDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle, XULONG Capability_Flag)
{
    return (GetInstance<mspCommonMock>().XUTIL_FormatLogicalDevice(hLDeviceHandle, Capability_Flag));
}
#endif

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
XSTATUS XUTIL_DiagnosticInfo(XUTILS_DIAGNOSTIC_FEATURE_ID feature_id, XDATA diag_info)
{
    return (GetInstance<mspCommonMock>().XUTIL_DiagnosticInfo(feature_id, diag_info));
}
#endif

} /* extern "C" */