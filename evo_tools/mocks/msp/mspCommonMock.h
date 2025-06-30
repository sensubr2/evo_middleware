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
 * mspCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for MSP API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef MSP_API_MOCK_HEADER
#define MSP_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "mspif.h"
#include "msptypes.h"
#include "x37_xdevman.h"
#include "xtvtypes.h"
#include "xtvser_comp_ids.h"
#include "x37_common.h"
#include "x37_init.h"
#include "xt_t048.h"
#include "type.h"
#include "tv_core.h"
#include "x37_utils.h"



#ifdef __cplusplus
}
#endif

using namespace ::testing;

class mspCommonMock : public EvoModuleMock
{
public:
    virtual ~mspCommonMock(){}

    /* Mock APIs for MSP functions */
    MOCK_METHOD(MSP_STATUS, MSP_CreateSessionContextHandle, (UCHAR *session_context_name, SESSION_CONTEXT_HANDLE *session_context_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_GetContextSessions, (SESSION_CONTEXT_HANDLE session_context_handle, List session_handle_list), ());
    MOCK_METHOD(MSP_STATUS, MSP_DestroyContext, (SESSION_CONTEXT_HANDLE session_context_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_CreateSession, (const SESSION_INIT_INFO *session_init_info, SESSION_CONTEXT_HANDLE session_context_handle, MEDIA_SESSION_HANDLE *session_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_StartSession, (MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_START_OPTION start_option), ());
    MOCK_METHOD(MSP_STATUS, MSP_StopSession, (MEDIA_SESSION_HANDLE session_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_StopSessionEx, (MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_SUSPEND_REASON suspend_reason), ());
    MOCK_METHOD(MSP_STATUS, MSP_StartSuspendedSessions, (MSP_CLIENT_ID client_id, MEDIA_SESSION_SUSPEND_REASON suspend_reason), ());
    MOCK_METHOD(MSP_STATUS, MSP_DestroySession, (MEDIA_SESSION_HANDLE session_handle, MEDIA_SESSION_DESTROY_OPTION destroy_option), ());
    MOCK_METHOD(MSP_STATUS, MSP_GetMediaSessionProperty, (MEDIA_SESSION_HANDLE session_handle, SESSION_PROPERTY sess_prop, PVOID value), ());
    MOCK_METHOD(MSP_STATUS, MSP_SetMediaSessionProperty, (MEDIA_SESSION_HANDLE session_handle, SESSION_PROPERTY sess_prop, PVOID value), ());
    MOCK_METHOD(MSP_STATUS, MSP_GetProperty, (MSP_PROPERTY msp_prop, PVOID value), ());
    MOCK_METHOD(MSP_STATUS, MSP_SetProperty, (MSP_PROPERTY msp_prop, PVOID value), ());
    MOCK_METHOD(MSP_STATUS, MSP_RegNotifyFunc, (MSP_CLIENT_ID client_id, List sess_type_list, List sess_handle_list, MSP_NOTIFY_FUNC notify_func), ());
    MOCK_METHOD(MSP_STATUS, MSP_CreateSessionViewHandle, (MSP_VIEW_CREATE_PARAMS view_params, MSP_VIEW_HANDLE *view_handle, BOOL *is_reordering_allowed), ());
    MOCK_METHOD(MSP_STATUS, MSP_DestroySessionViewHandle, (MSP_VIEW_HANDLE view_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_GetSessionList, (MSP_VIEW_HANDLE view_handle, List sessions_list), ());
    MOCK_METHOD(MSP_STATUS, MSP_PromoteSession, (MSP_VIEW_HANDLE view_handle, MEDIA_SESSION_HANDLE session_handle, ULONG num_steps), ());
    MOCK_METHOD(MSP_STATUS, MSP_DemoteSession, (MSP_VIEW_HANDLE view_handle, MEDIA_SESSION_HANDLE session_handle, ULONG num_steps), ());
    MOCK_METHOD(void, MSP_FindSession, (MEDIA_SESSION_QUERY_INFO query_info, MEDIA_SESSION_HANDLE *session_handle), ());
    MOCK_METHOD(MSP_STATUS, MSP_SetSessionPosition, (MSP_VIEW_HANDLE view_handle, MEDIA_SESSION_HANDLE session_handle, ULONG new_posn, ULONG user_data), ());
    MOCK_METHOD(MSP_STATUS, MSP_DestoryAllSessions, (ULONG *handle, ULONG *no_of_trans_ids, MEDIA_SESSION_DESTROY_OPTION destroy_option, MSP_GROUP_DELETION_CONFIRMATION_CALLBACK callback_fun_ptr), ());
	/* Mock APIs for Device User Management */
    MOCK_METHOD(XSTATUS, XDEVMAN_AddDevicesUser, (XCHAR *pcUserName, XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, XDEVMAN_USER_HANDLE *phDeviceUser), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_RemoveDevicesUser, (XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_TYPE deviceType), ());

    /* Mock APIs for Logical Device Management */
    MOCK_METHOD(XSTATUS, XDEVMAN_GetConnectedDevices, (XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevices, XUSHORT *pReturnedDevicesNum), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetDeviceInfo, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_LOGICAL_DEVICE_INFO *pDeviceInfo), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_FindLogicalDeviceHandle, (XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO *pInfo, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevice), ());

    /* Mock APIs for Device Need Management */
    MOCK_METHOD(XSTATUS, XDEVMAN_SetDeviceNeed, (XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_DEVICE_NEED deviceNeed), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetDeviceNeed, (XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_DEVICE_NEED *pDeviceNeed), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_DeviceIsReadyForUser, (XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL *pIsReady), ());

    /* Mock APIs for Process Management */
    MOCK_METHOD(XSTATUS, XDEVMAN_SetDefaultProcessInfo, (XDEVMAN_PROCESS_TYPE eProcessType, XDEVMAN_PROCESS_INFO *pProcessInfo), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_RunProcess, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_PROCESS_INFO *pProcessInfo), ());

    /* Mock APIs for Physical Device Management */
    MOCK_METHOD(XSTATUS, XDEVMAN_GetConnectedPhysicalDevices, (XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType, XDEVMAN_PHYSICAL_DEVICE_HANDLE *phPDevices, XUSHORT *pReturnedDevicesNum), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetPhysicalDeviceInfo, (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_INFO *pDeviceInfo), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetPhysicalDeviceInfoEx, (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_INFO_EX *pDeviceInfo), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_RunPhysicalDeviceProcess, (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO *pProcessInfo), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_SetDefaultPhysicalProcessInfo, (XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE eProcessType, XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO *pProcessInfo), ());

    /* Mock APIs for Device Utility Functions */
    MOCK_METHOD(XSTATUS, XDEVMAN_GetDeviceSize, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XULONG *SizeInKB), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetDeviceExtendedErrorInfo, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XSTATUS last_operation_error, XSTATUS *extended_error_code), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_GetLogicalDeviceProp, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XDEVMAN_LOGICAL_DEVICE_PROP prop, XDATA *value), ());
    MOCK_METHOD(XSTATUS, XDEVMAN_FindLogicalDeviceHandleEx, (XDEVMAN_LOGICAL_DEVICE_PROP prop, XDATA *value, XDEVMAN_LOGICAL_DEVICE_HANDLE *phLDevice), ());
	
	/* Mock APIs for Notification Registration */
    MOCK_METHOD(XSTATUS, XINIT_RegisterStateNotifyFunc, (XINIT_STATE_NOTIFY_FUNC notify_func, XULONG user_data), ());
    MOCK_METHOD(XSTATUS, XINIT_RegisterRecoveryNotifyFunc, (XINIT_RECOVERY_STATUS_NOTIFY_FUNC notify_func, XULONG user_data), ());
#ifdef XTVSER_CONFIG_MW_OPENTV
    MOCK_METHOD(XSTATUS, XINIT_RegisterEventNotifyFunc, (XINIT_EVENT_NOTIFY_FUNC notify_func, XULONG user_data), ());
#endif
    MOCK_METHOD(XSTATUS, XINIT_RegisterPvrStatusNotifyFunc, (XINIT_PVR_STATUS_NOTIFY_FUNC notify_func, XULONG user_data), ());

    /* Mock APIs for Command Function Registration */
    MOCK_METHOD(XSTATUS, XINIT_RegisterCommandFuncs, (XCHAR* clientName, XINIT_COMMAND_FUNCS command_funcs, XULONG user_data, XINIT_USER_HANDLE* phXinitUser), ());
    MOCK_METHOD(XSTATUS, XINIT_UnregisterCommandFuncs, (XINIT_USER_HANDLE hXinitUser), ());

    /* Mock APIs for Client Status Update */
    MOCK_METHOD(XSTATUS, XINIT_ClientEnteredMode, (XINIT_USER_HANDLE hXinitUser, XINIT_MODE_BITMASK required_mode, XSTATUS mode_status), ());
    MOCK_METHOD(XSTATUS, XINIT_ClientStoppedDevice, (XINIT_USER_HANDLE hXinitUser, XDEVMAN_PHYSICAL_DEVICE_HANDLE stopped_device, XSTATUS stop_status), ());

    /* Mock APIs for State and Status Retrieval */
    MOCK_METHOD(XSTATUS, XINIT_GetState, (XINIT_STATE *pState), ());
    MOCK_METHOD(XSTATUS, XINIT_GetLastPvrStatus, (XINIT_PVR_STATUS *pStatus), ());
    MOCK_METHOD(XSTATUS, XINIT_GetCurrentMode, (XINIT_MODE_BITMASK *pMode), ());

    /* Mock APIs for Device and System Management */
    MOCK_METHOD(XSTATUS, XINIT_RemoveDevice, (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice), ());
    MOCK_METHOD(XSTATUS, XINIT_XTV_Shutdown, (void), ());
    MOCK_METHOD(XSTATUS, XINIT_EnableMode, (XINIT_MODE_BITMASK mode, XBOOL enable), ());
    MOCK_METHOD(XSTATUS, XINIT_EnablePvrMode, (void), ());
	
	/* Mock APIs for XTV Services Initialization and Shutdown */
    MOCK_METHOD(XSTATUS, X48_XTVServicesMWInit, (), ());
    MOCK_METHOD(void, X48_XTVServicesMWShutdown, (void *reserved), ());
    MOCK_METHOD(void, XMW_XTVServicesMWShutdownComplete, (void *reserved), ());
    MOCK_METHOD(void, X48_Notify_Record_Permitted, (), ());

    /* Mock APIs for Application Management */
    MOCK_METHOD(void, X48_Notify_Application_Starting, (const MW_APPLICATION_DESC *pMW_appl_desc), ());
    MOCK_METHOD(void, X48_Notify_Application_Stopped, (const MW_APPLICATION_DESC *pMW_appl_desc), ());

    /* Mock APIs for Platform Information and Utilities */
    MOCK_METHOD(XSTATUS, XMW_GetPlatformInfo, (XPLATFORM_INFO *pPlatform_info), ());
    MOCK_METHOD(void, XMW_Printf, (XUCHAR *string), ());
    MOCK_METHOD(void, XMW_WarmBoot, (), ());
    MOCK_METHOD(XSTATUS, XMW_CreateVirtualPMT, (XCDATA *pOriginal_pmt, XDATA *pVirtual_pmt), ());
    MOCK_METHOD(XSTATUS, XMW_ActivateIdleTuningMode, (), ());

    /* Mock APIs for Setup and Configuration */
    MOCK_METHOD(XSTATUS, XMW_SETUP_SetFavoriteAudioLangs, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_GetFavoriteAudioLangs, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_SetFavoriteSubtitleLangs, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_GetFavoriteSubtitleLangs, (XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_SetClosedCaptions, (XBOOL on), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_GetClosedCaptions, (XBOOL *pOn), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_SetShowRedundantSubtitle, (XBOOL show), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_GetShowRedundantSubtitle, (XBOOL *pShow), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_SetLangsInfo, (XUCHAR *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_SETUP_GetLangsInfo, (XUCHAR *pLangs), ());

    /* Mock APIs for Connection Management */
    MOCK_METHOD(XSTATUS, XMW_CONN_Configure, (XCONNID conn_id, const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg, XCONNECTION *pNew_connection, XCONNECTION existing_connection, XRESOURCE_TYPE resource_to_share), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_ConfigConn, (const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg, XCONN_CONFIG_INFO *pConfig_info, XCONNECTION *pNew_connection), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_Id_Possible, (XCONNID conn_id, XBOOL *pPossible), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetConnID, (XCONNECTION connection, XCONNID *pConn_id), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_Run, (XCONNECTION connection), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_IsRunning, (XCONNECTION connection, XBOOL *pRunning), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_Stop, (XCONNECTION connection, XSTOP_MODE stop_mode), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_StopEx, (XCONNECTION connection, XSTOP_MODE stop_mode, XULONG stop_reason), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_FreeConn, (XCONNECTION connection), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_IsPending, (XCONNECTION connection, XBOOL *pPending), ());

    /* Mock APIs for Connection Language and Stream Management */
    MOCK_METHOD(XSTATUS, XMW_CONN_GetAvailableAudioLangs, (XCONNECTION connection, XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetAvailableSubtitleLangs, (XCONNECTION connection, XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetAvailableClosedCaptionLangs, (XCONNECTION connection, XDATA *pLangs), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_QueryStreamComponent, (XCONNECTION connection, const MW_STREAM_COMPONENT_REF *component_ref, XBOOL *pIs_running, MW_STREAM_COMPONENT_DATA *pComponent_data), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetMWInfo, (XCONNECTION connection, MW_XCONN_INFO *pMw_xconn_info), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetFromTag, (XCONN_MW_TAG tag, XCONNECTION *pConnection), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetTag, (XCONNECTION connection, XCONN_MW_TAG *pTag), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_AllowMWStop, (XCONNECTION connection, XBOOL is_stop_allowed), ());

    /* Mock APIs for PVR Functions - Position, Speed, Duration */
    MOCK_METHOD(XSTATUS, XMW_CONN_SetPosition, (XCONNECTION connection, XPOSITION_OFFSET from_where, XDURATION position_milli, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetPosition, (XCONNECTION connection, XULONG request_tag, XDURATION *pPosition_milli), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_SetSpeed, (XCONNECTION connection, XLONG speed, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetSpeed, (XCONNECTION connection, XULONG request_tag, XLONG *pSpeed), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_IsSpeedSupported, (XCONNECTION connection, XLONG *pSpeed, XBOOL *pIs_supported), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_GetDuration, (XCONNECTION connection, XDURATION *pPosition_milli), ());
    MOCK_METHOD(XSTATUS, XMW_GetExpectedTranscodeSize, (XULONG transcode_profile_id, XULONG src_duration, XULONG *expected_size_kb), ());
    MOCK_METHOD(XSTATUS, XMW_SetXconnExtendedInfo, (XCONNECTION connection, XCONN_EXT_INFO_TYPE info_type, XCONN_EXT_INFO *xconn_ext_info), ());
	
	 /* Mock APIs for Extended Connection Information */
    MOCK_METHOD(XSTATUS, XMW_GetXconnExtendedInfo, (XCONNECTION connection, XCONN_EXT_INFO_TYPE info_type, XCONN_EXT_INFO *xconn_ext_info), ());

    /* Mock APIs for Connection Notification Functions */
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Connected, (XCONNECTION connection, XCONN_CONNECT_RESULT reason), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Running, (XCONNECTION connection, XCONN_RUN_RESULT reason), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Stopped, (XCONNECTION connection, XCONN_STOP_RESULT reason), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Disconnected, (XCONNECTION connection, XCONN_DISCONNECT_RESULT reason), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Eof, (XCONNECTION connection, XEOF_POSITION begin_or_end), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Speed, (XCONNECTION connection, XLONG speed, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_Position, (XCONNECTION connection, XDURATION position_milli, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, X48_CONN_Notify_PMTVersionChange, (XCONNECTION connection, XI64 packet_num, void *reserved), ());

    /* Mock APIs for Connection Event Functions */
    MOCK_METHOD(XSTATUS, XMW_XCONN_EVENT_Monitor, (XCONNECTION connection), ());
    MOCK_METHOD(XSTATUS, X48_XCONN_EVENT_Notify_Status, (XCONNECTION connection, XLOCATOR_EVENT *pEvent_reference, XCONN_EVENT_STATUS event_status), ());
    MOCK_METHOD(XSTATUS, X48_XCONN_EVENT_Notify_Info, (XCONNECTION connection, const XCONN_EVENT_INFO *info), ());
    MOCK_METHOD(XSTATUS, X48_XCONN_EVENT_Notify_LinkedInfo, (XCONNECTION connection, const XLOCATOR_EVENT *linked_event, const XCONN_EVENT_INFO *event_info), ());

    /* Mock APIs for SEMS Functions */
    MOCK_METHOD(XSTATUS, XMW_SEMS_GetMaxTotalMonitoredEvents, (XUSHORT *pMax), ());
    MOCK_METHOD(XSTATUS, XMW_SEMS_GetTotalMonitoredEvents, (XUSHORT *pNum), ());
    MOCK_METHOD(XSTATUS, XMW_SEMS_MonitorOn, (const XLOCATOR_EVENT *event_ref, const XSEMS_WINDOW *nominal_schedule, XSEMS_MONITOR_TYPE monitor_type, MW_SEMS_HANDLE *pMw_event_handle), ());
    MOCK_METHOD(XSTATUS, XMW_SEMS_GetChangedEventInfo, (MW_SEMS_HANDLE *pMw_event_handle, XSEMS_EVENT_INFO *pEvent_info, XSEMS_CHANGE *pChange_reason), ());
    MOCK_METHOD(XSTATUS, XMW_SEMS_MonitorOff, (MW_SEMS_HANDLE mw_event_handle), ());
    MOCK_METHOD(XSTATUS, XMW_SEMS_ClearAll, (), ());
    MOCK_METHOD(XSTATUS, X48_SEMS_Notify_Changed, (), ());

    /* Mock APIs for Time Functions */
    MOCK_METHOD(XSTATUS, X48_TIME_Notify_Available, (const XTIME *current_time), ());
    MOCK_METHOD(XSTATUS, XMW_TIME_ConvertToLocal, (XTIME utc_time, XTIME *pLocal_time), ());
    MOCK_METHOD(XSTATUS, XMW_TIME_ConvertToUTC, (XTIME local_time, XTIME *pUtc_time), ());

    /* Mock APIs for Alarm Functions */
    MOCK_METHOD(XSTATUS, XMW_ALARM_Set, (const XDURATION time_offset, MW_ALARM_CALLBACK *pCb_function, MW_ALARM_TAG *pAlarm_tag), ());
    MOCK_METHOD(XSTATUS, XMW_ALARM_SetTicksAlarm, (const XDURATION time_offset, MW_ALARM_CALLBACK *pCb_function, MW_ALARM_TAG *pAlarm_tag), ());
    MOCK_METHOD(XSTATUS, XMW_ALARM_Cancel, (MW_ALARM_TAG alarm_tag), ());
    MOCK_METHOD(XSTATUS, XMW_ALARM_Query, (MW_ALARM_TAG alarm_tag, XDURATION *remaining_time, MW_ALARM_CALLBACK **ppCb_function), ());
    MOCK_METHOD(XSTATUS, XMW_ALARM_CancelAll, (), ());

    /* Mock APIs for LED Functions */
    MOCK_METHOD(XSTATUS, XMW_LED_Request, (XLED_REQUEST request), ());

    /* Mock APIs for Program Functions */
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_Create, (const XLOCATOR_FILE *pFile), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_Delete, (const XLOCATOR_FILE *pFile), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_GetSize, (const XLOCATOR_FILE *pFile, XULONG *pSize), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_IsExist, (const XLOCATOR_FILE *pFile, XBOOL *pIs_exist), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_GetDuration, (const XLOCATOR_FILE *pFile, XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_Cut, (const XLOCATOR_FILE *pFile, XPOSITION_OFFSET from_where, XDURATION cut_position, XDURATION *pReal_cut_position), ());
    MOCK_METHOD(XSTATUS, XMW_PROGRAM_CutAndSave, (const XLOCATOR_FILE *pFile, const XLOCATOR_FILE *pSave_file, XPOSITION_OFFSET from_where, XDURATION cut_position, XDURATION *pReal_cut_position), ());

    /* Mock APIs for Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_GetType, (const XLOCATOR *pLocator, XUCHAR *pLocator_type), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_GetMWInfo, (const XLOCATOR *pLocator, MW_XLOCATOR_INFO *pMw_locator_info), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IsSame, (const XLOCATOR *pFirst_locator, const XLOCATOR *pSecond_locator, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IsLegal, (XLOCATOR *pLocator, XBOOL *pIs_legal), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_Copy, (XLOCATOR *pDest_locator, const XLOCATOR *pSource_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_Serialize, (const XLOCATOR *pLocator, XDATA *pSerialize_buffer), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_Deserialize, (XCDATA *pBuffer, XLOCATOR *pLocator), ());

    /* Mock APIs for Event Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeEvent, (XBOOL valid_event_id, MW_EVENT_REF mw_event_ref, XLOCATOR *pEvent_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_ReadEvent, (const XLOCATOR *event_ref, XBOOL *pValid_event_id, MW_EVENT_REF *pMw_event_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_Make, (XBOOL valid_event_id, MW_EVENT_REF mw_event_ref, XLOCATOR_EVENT *pEvent_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_Read, (const XLOCATOR_EVENT *event_ref, XBOOL *pValid_event_id, MW_EVENT_REF *pMw_event_ref), ());
    MOCK_METHOD(XLOCATOR*, XMW_LOCATOR_MakeFromLocatorEvent, (const XLOCATOR_EVENT *event, XLOCATOR *pEvent_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFromLocatorEvent_External, (const XLOCATOR_EVENT *event, XLOCATOR *pEvent_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_MakeFromLocator, (const XLOCATOR *event, XLOCATOR_EVENT *pEvent_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_IsSame, (const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_IsLegal, (XLOCATOR_EVENT *pLocator, XBOOL *pIs_legal), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_Copy, (XLOCATOR_EVENT *pDest_locator, const XLOCATOR_EVENT *pSource_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IsSameService, (const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same_service), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IsSameTransportStream, (const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XBOOL *pIs_same_transport_stream), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_IsEventBookable, (const XLOCATOR_EVENT *pEvent_locator, XBOOL *pIs_bookable), ());

    /* Mock APIs for File Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFile, (const XCDATA *file_name, XUCHAR file_open_type, XLOCATOR *pFile_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_ReadFile, (const XLOCATOR *file_ref, XUCHAR *pFile_open_type, XDATA *pFile_name), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_Make, (const XCDATA *file_name, XUCHAR file_open_type, XLOCATOR_FILE *pFile_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_Read, (const XLOCATOR_FILE *file_ref, XUCHAR *pFile_open_type, XDATA *pFile_name), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFromLocatorFile, (const XLOCATOR_FILE *pFile, XLOCATOR *pXloc), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_MakeFromLocator, (const XLOCATOR *pXloc, XLOCATOR_FILE *pFile), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_IsSame, (const XLOCATOR_FILE *pFirst_locator, const XLOCATOR_FILE *pSecond_locator, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_IsLegal, (XLOCATOR_FILE *pLocator, XBOOL *pIs_legal), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_FILE_Copy, (XLOCATOR_FILE *pDest_locator, const XLOCATOR_FILE *pSource_locator), ());

    /* Mock APIs for Decoder Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeDecoder, (const XULONG decoder_id, XLOCATOR *pDecoder_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_ReadDecoder, (const XLOCATOR *decoder_locator, XULONG *pDecoder_id), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_Make, (const XULONG decoder_id, XLOCATOR_DECODER *pDecoder_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_Read, (const XLOCATOR_DECODER *decoder_locator, XULONG *pDecoder_id), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFromLocatorDecoder, (const XLOCATOR_DECODER *pDecoder, XLOCATOR *pXloc), ());
	
	/* Mock APIs for Decoder Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_MakeFromLocator, (const XLOCATOR *pXloc, XLOCATOR_DECODER *pDecoder), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_IsSame, (const XLOCATOR_DECODER *pFirst_locator, const XLOCATOR_DECODER *pSecond_locator, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_IsLegal, (XLOCATOR_DECODER *pLocator, XBOOL *pIs_legal), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_DECODER_Copy, (XLOCATOR_DECODER *pDest_locator, const XLOCATOR_DECODER *pSource_locator), ());

    /* Mock APIs for IP Program Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeIpProgram, (MW_IP_PROGRAM_REF mw_ip_program_ref, XLOCATOR *pIp_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_ReadIpProgram, (const XLOCATOR *pIp_program_ref, MW_IP_PROGRAM_REF *pMw_ip_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_Make, (MW_IP_PROGRAM_REF mw_ip_program_ref, XLOCATOR_IP_PROGRAM *pIp_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_Read, (const XLOCATOR_IP_PROGRAM *pIp_program_ref, MW_IP_PROGRAM_REF *pMw_ip_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFromLocatorIpProgram, (const XLOCATOR_IP_PROGRAM *pIp_program, XLOCATOR *pIp_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_MakeFromLocator, (const XLOCATOR *pIp_program, XLOCATOR_IP_PROGRAM *pIp_program_ref), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_IsSame, (const XLOCATOR_IP_PROGRAM *pFirst_ip_program, const XLOCATOR_IP_PROGRAM *pSecond_ip_program, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_IsLegal, (const XLOCATOR_IP_PROGRAM *pIp_program_locator, XBOOL *pIs_legal), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_IP_PROGRAM_Copy, (XLOCATOR_IP_PROGRAM *pDest_locator, const XLOCATOR_IP_PROGRAM *pSource_locator), ());

    /* Mock APIs for Null Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeNull, (XLOCATOR *pNull_locator), ());

    /* Mock APIs for CA Functions */
    MOCK_METHOD(XSTATUS, XMW_CA_Request, (XMW_CA_REQUEST_INFO *pRequest_info, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, XMW_CA_CancelRequest, (XULONG request_tag), ());
    MOCK_METHOD(void, X48_Notify_CA_Request, (XMW_CA_REQUEST_RESPONSE *pResponse, XULONG request_tag), ());
    MOCK_METHOD(XSTATUS, X48_GetXconnExtendedInfo, (XCONNECTION xconnection, XCONN_EXT_INFO_TYPE xcon_type, XCONN_EXT_INFO *xconn_ext_info), ());
    MOCK_METHOD(XSTATUS, X48_SetXconnExtendedInfo, (XCONNECTION xconnection, XCONN_EXT_INFO_TYPE xcon_type, XCONN_EXT_INFO *xconn_ext_info), ());
    MOCK_METHOD(void, X48_Notify_CA_Message, (XULONG event_id, XULONG event_payload_handle), ());

    /* Mock APIs for Connection Manager Functions */
    MOCK_METHOD(XSTATUS, XMW_CONMGR_Init, (), ());
    MOCK_METHOD(XSTATUS, X48_CONMGR_NotifyEvent, (XCONMGR_MESSAGE *msg), ());
    MOCK_METHOD(void, XMW_CONMGR_FreeEvent, (XCONMGR_MESSAGE *msg), ());
    MOCK_METHOD(void, XMW_CONMGR_Close, (), ());

    /* Mock APIs for Additional Functions */
#ifdef XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE
    MOCK_METHOD(XSTATUS, XMW_GetDisappearedLocator, (XLOCATOR_EVENT old_event_ref, XSEMS_WINDOW event_details, XLOCATOR_EVENT *new_event_ref), ());
#endif
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_EVENT_Compare, (const XLOCATOR_EVENT *pFirst_locator, const XLOCATOR_EVENT *pSecond_locator, XLONG *pAnswer), ());
    MOCK_METHOD(XSTATUS, XMW_GetTotalFrontendsOfType, (const XFRONTEND_TYPE front_end_type, XUCHAR *number_of_frontends), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_GetFrontEndType, (const XLOCATOR *src_locator, XFRONTEND_TYPE *frontend_type), ());
    MOCK_METHOD(XSTATUS, XMW_SelectAVService, (XCONNECTION xconnection, XLOCATOR *src_cfg), ());
    MOCK_METHOD(XSTATUS, XMW_CONN_SessionConfigure, (XULONG handle, XPLAYER_CONFIG_PARAM *config_param), ());

    /* Mock APIs for Context Locator Functions */
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_Copy, (XLOCATOR_CONTEXT *pDest_locator, const XLOCATOR_CONTEXT *pSource_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_Make, (const XULONG context_id, XLOCATOR_CONTEXT *pContext_locator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeContext, (const XULONG context_id, XLOCATOR *pLocator), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_ReadContext, (const XLOCATOR *context_locator, XULONG *pContext_id), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_Read, (const XLOCATOR_CONTEXT *context_locator, XULONG *pContext_id), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_MakeFromLocatorContext, (const XLOCATOR_CONTEXT *pContext, XLOCATOR *pXloc), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_MakeFromLocator, (const XLOCATOR *pXloc, XLOCATOR_CONTEXT *pContext), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_IsSame, (const XLOCATOR_CONTEXT *pFirst_locator, const XLOCATOR_CONTEXT *pSecond_locator, XBOOL *pIs_same), ());
    MOCK_METHOD(XSTATUS, XMW_LOCATOR_CONTEXT_IsLegal, (XLOCATOR_CONTEXT *pLocator, XBOOL *pIs_legal), ());

    /* Mock APIs for Verifier Operations */
    MOCK_METHOD(XSTATUS, XMW_PerformVerifierOperation, (VERIFIER_OPERATION_TYPE operation_type, VERIFIER_OPERATION_CRYPTO_KEY_DATA *key_data, XUCHAR *input_data, XULONG input_data_size, XUCHAR *output_data, XULONG *output_data_size), ());
	
	// Mock APIs for x37_utils.h public functions
    MOCK_METHOD(XSTATUS, XKEYWORDS_Open, (XKEYWORDS_TABLE keywords_table, XKEYWORDS_HANDLE *p_keywords_handle, XCHAR *keywords_name), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_Close, (XKEYWORDS_HANDLE keywords_handle), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_AddKeyword, (XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_DATA *p_keyword_data, XKEYWORDS_KEY *p_keyword_key), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_DeleteKeyword, (XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_keyword_key), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_GetKeyword, (XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_keyword_key, XKEYWORDS_DATA *p_keyword_data), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_SetFilterSortData, (XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_FILTER_DATA *p_filter_data, XKEYWORDS_SORT_DATA *p_sort_data), ());
    MOCK_METHOD(XSTATUS, XKEYWORDS_FindNextInView, (XKEYWORDS_HANDLE keywords_handle, XKEYWORDS_KEY *p_prev_keyword_key, XKEYWORDS_KEY *p_next_keyword_key, XKEYWORDS_DATA *p_next_keyword_data), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskSizeInSeconds, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskUsedSizeInSeconds, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskFreeSizeInSeconds, (XDURATION *pDuration), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskSizeInKB, (XULONG *pSize), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskFreeSizeInKB, (XULONG *pSize), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskUsedSizeInKB, (XULONG *pSize), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskFormat, (), ());
    MOCK_METHOD(XSTATUS, XUTIL_GetCaHandleByCaServiceId, (XDATA caServiceId, XDATA *pCaHandle), ());
    MOCK_METHOD(XSTATUS, XUTIL_GetVersionString, (XSTRING version_string), ());
    MOCK_METHOD(XSTATUS, XUTIL_DiskCleanUp, (), ());
    MOCK_METHOD(XSTATUS, XUTIL_Delay, (XULONG value), ());
    MOCK_METHOD(XSTATUS, XUTIL_XTV_Term, (), ());
    MOCK_METHOD(XSTATUS, XUTIL_DISK_GetDefaultDriveId, (XUCHAR *pDrive_id), ());
    MOCK_METHOD(XSTATUS, XUTIL_DISK_GetInfo, (XUCHAR* pDrive_id, XULONG info_id, XCDATA pInParams, XDATA* pOutParams), ());
    MOCK_METHOD(XSTATUS, XUTIL_DISK_ExecuteTest, (XUCHAR* drive_id, XULONG test_id, XCDATA *pInParams), ());
    MOCK_METHOD(XSTATUS, XUTIL_DISK_AbortTest, (XUCHAR* drive_id, XULONG *pResult), ());
    MOCK_METHOD(XSTATUS, XUTIL_WarmBoot, (), ());
    MOCK_METHOD(XSTATUS, XUTIL_GetFatalErrorStatus, (XDATA* pFatal_error_status), ());
    MOCK_METHOD(XSTATUS, XUTIL_Restart, (), ());
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    MOCK_METHOD(XSTATUS, XUTIL_FormatLogicalDevice, (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle, XULONG Capability_Flag), ());
#endif
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
    MOCK_METHOD(XSTATUS, XUTIL_DiagnosticInfo, (XUTILS_DIAGNOSTIC_FEATURE_ID feature_id, XDATA diag_info), ());
#endif
};

#endif /* MSP_API_MOCK_HEADER */