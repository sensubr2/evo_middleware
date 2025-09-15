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
 * main.cpp
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 05-05-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
 * for main.cpp file. This file contains the mock definitions for external calls in main.cpp.
 * It uses GMock to mock the external functions for unit testing.
 */

#include "mainMock.h"

#ifdef __cplusplus
extern "C" {
#endif

void Notify_Presentation_Status(char* status, char* statusInfo)
{
    (GetInstance<processes_mainMock>().Notify_Presentation_Status(status, statusInfo));
}
void Notify_BroadcastData_Status(char* type, char* status)
{
    (GetInstance<processes_mainMock>().Notify_BroadcastData_Status(type, status));
}
void Notify_TdtUpdate_Status(char* status)
{
    (GetInstance<processes_mainMock>().Notify_TdtUpdate_Status(status));
}
void Notify_TotUpdate_Status(int offset)
{
    (GetInstance<processes_mainMock>().Notify_TotUpdate_Status(offset));
}
void Notify_Record_Status(char* type, char* reason, char* content_id)
{
    (GetInstance<processes_mainMock>().Notify_Record_Status(type, reason, content_id));
}
void Notify_CA_Status(char* type, char* status)
{
    (GetInstance<processes_mainMock>().Notify_CA_Status(type, status));
}
void Notify_Conflict_Status(char* type, char* conflict_info)
{
    (GetInstance<processes_mainMock>().Notify_Conflict_Status(type, conflict_info));
}
void Notify_Interactive_Status(char* type, char* interactive_info)
{
    (GetInstance<processes_mainMock>().Notify_Interactive_Status(type, interactive_info));
}
void Notify_MediaGateway_Status(char* state, char* mgwStatusInfo) {
    (GetInstance<processes_mainMock>().Notify_MediaGateway_Status(state, mgwStatusInfo));
}
void Notify_Wifi_Status(char* wifi_status)
{
    (GetInstance<processes_mainMock>().Notify_Wifi_Status(wifi_status));
}
void Notify_Network_Status(char* network_status)
{
    (GetInstance<processes_mainMock>().Notify_Network_Status(network_status));
}
void Notify_nwm_state_Update(char* state)
{
    (GetInstance<processes_mainMock>().Notify_nwm_state_Update(state));
}
void Notify_DeviceInfo_Status(char* state, char* deviceInfo)
{
    (GetInstance<processes_mainMock>().Notify_DeviceInfo_Status(state, deviceInfo));
}
void Notify_Ping_Status(char* state, char* pingStatusInfo)
{
    (GetInstance<processes_mainMock>().Notify_Ping_Status(state, pingStatusInfo));
}
void Notify_AutoStandby_Status(char* autoStandbyInfo)
{
    (GetInstance<processes_mainMock>().Notify_AutoStandby_Status(autoStandbyInfo));
}
void Notify_Snooze_Status(char* snooze_status)
{
    (GetInstance<processes_mainMock>().Notify_Snooze_Status(snooze_status));
}
void Notify_Bluetooth_Status(char* state, char* bluetoothInfo)
{
    (GetInstance<processes_mainMock>().Notify_Bluetooth_Status(state, bluetoothInfo));
}
void Notify_SignalQuality_Status(char* signalQualityInfo)
{
    (GetInstance<processes_mainMock>().Notify_SignalQuality_Status(signalQualityInfo));
}
void Notify_Signal_Status(char* signalStatusInfo)
{
    (GetInstance<processes_mainMock>().Notify_Signal_Status(signalStatusInfo));
}
void Notify_MediaGateway_SystemState(char* state)
{
    (GetInstance<processes_mainMock>().Notify_MediaGateway_SystemState(state));
}
void Notify_Device_Thermal_State(char* thermal_status)
{
    (GetInstance<processes_mainMock>().Notify_Device_Thermal_State(thermal_status));
}
void Notify_CA_System_Status(char* type, char* event, char* state)
{
    (GetInstance<processes_mainMock>().Notify_CA_System_Status(type, event, state));
}
void Notify_System_State(char* state)
{
    (GetInstance<processes_mainMock>().Notify_System_State(state));
}
void Notify_Device_Connection_Status(char* devConnectionStatus)
{
    (GetInstance<processes_mainMock>().Notify_Device_Connection_Status(devConnectionStatus));
}
void Notify_Storage_Device_Status(char* storageDeviceStatus)
{
    (GetInstance<processes_mainMock>().Notify_Storage_Device_Status(storageDeviceStatus));
}
void Notify_SE_Status(char* type, char* thresholdType)
{
    (GetInstance<processes_mainMock>().Notify_SE_Status(type, thresholdType));
}
void Notify_Settings_Change_status(char* settingsChangeStatus)
{
    (GetInstance<processes_mainMock>().Notify_Settings_Change_status(settingsChangeStatus));
}
void Notify_Settings_Initialized_Notify(char* settingsList)
{
    (GetInstance<processes_mainMock>().Notify_Settings_Initialized_Notify(settingsList));
}
void Notify_Reminder_Event(char* eventDetails)
{
    (GetInstance<processes_mainMock>().Notify_Reminder_Event(eventDetails));
}
void Notify_Bmail_Status(char* bmailStatus)
{
    (GetInstance<processes_mainMock>().Notify_Bmail_Status(bmailStatus));
}
void Notify_Dcss_Reprogram_Status(char* reprogramStatus) {
    (GetInstance<processes_mainMock>().Notify_Dcss_Reprogram_Status(reprogramStatus));
}
void Notify_Network_Scan_State(char* scanState)
{
    (GetInstance<processes_mainMock>().Notify_Network_Scan_State(scanState));
}
void Notify_New_Program_Status(char* serviceDetails)
{
    (GetInstance<processes_mainMock>().Notify_New_Program_Status(serviceDetails));
}
void Notify_Provision_Status(char* provisionInfo)
{
    (GetInstance<processes_mainMock>().Notify_Provision_Status(provisionInfo));
}
void Notify_Customer_Info_Changed(char* customerInfo)
{
    (GetInstance<processes_mainMock>().Notify_Customer_Info_Changed(customerInfo));
}
void Notify_Battery_Status_Changed(char* status)
{
    (GetInstance<processes_mainMock>().Notify_Battery_Status_Changed(status));
}
void Notify_Rcu_Ota_Info_Changed(char* info)
{
    (GetInstance<processes_mainMock>().Notify_Rcu_Ota_Info_Changed(info));
}
void Notify_Tune_To_Brodcaster_Network(char* state)
{
    (GetInstance<processes_mainMock>().Notify_Tune_To_Brodcaster_Network(state));
}
void Notify_QR_Code_Response(char* respInfo)
{
    (GetInstance<processes_mainMock>().Notify_QR_Code_Response(respInfo));
}
void Notify_Watermark_Event(char* event)
{
    (GetInstance<processes_mainMock>().Notify_Watermark_Event(event));
}
void Notify_VWS_Event_Changed(char* status)
{
    (GetInstance<processes_mainMock>().Notify_VWS_Event_Changed(status));
}
void Notify_Commercial_Icon_Info_Changed(char* info)
{
    (GetInstance<processes_mainMock>().Notify_Commercial_Icon_Info_Changed(info));
}
void Notify_Transient_Signal_Status(char* info)
{
    (GetInstance<processes_mainMock>().Notify_Transient_Signal_Status(info));
}
void RegisterForNSNotifications()
{
    (GetInstance<processes_mainMock>().RegisterForNSNotifications());
}
NS_STATUS APINSUnRegsiterEventListener(NS_MSG_EVENT_LISTENER_H handle)
{
    return (GetInstance<processes_mainMock>().APINSUnRegsiterEventListener(handle));
}
SYSTEM_STATUS IPCClient_Term(IPCUTIL_CLIENT_HANDLE handle)
{
    return (GetInstance<processes_mainMock>().IPCClient_Term(handle));
}
SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message* msg, uint32_t msg_id, uint32_t msg_size)
{
    return (GetInstance<processes_mainMock>().IPCUtil_AllocateMessage(msg, msg_id, msg_size));
}
SYSTEM_STATUS IPCUtil_SerializeInt32(IPCUtil_Message* msg, int32_t value)
{
    return (GetInstance<processes_mainMock>().IPCUtil_SerializeInt32(msg, value));
}
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char* filename, SYSTEMCONFIG_HANDLE* handle)
{
    return (GetInstance<processes_mainMock>().SYSTEMCONFIG_OpenFile(filename, handle));
}
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle, const char* section,
              const char* key, uint32_t* bufferlen, char* buffer)
{
    return (GetInstance<processes_mainMock>().SYSTEMCONFIG_GetStringValue(handle, section, key, bufferlen, buffer));
}
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle, const char* section,
              const char* keyword, uint32_t *value)
{
    return (GetInstance<processes_mainMock>().SYSTEMCONFIG_GetIntegerValue(handle, section, keyword, value));
}
IPCUTIL_CLIENT_HANDLE IPCClient_Create(IPC_CLIENT_INFO* client_info)
{
    return (GetInstance<processes_mainMock>().IPCClient_Create(client_info));
}
SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return (GetInstance<processes_mainMock>().SYSTEMCONFIG_CloseFile(handle));
}
SYSTEM_STATUS DIAG_LOG_Init()
{
    return (GetInstance<processes_mainMock>().DIAG_LOG_Init());
}
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char* segment_name, uint32_t segment_name_len,
              void* callback, DIAG_LOG_uiSegmentId_t* segment_id)
{
    return (GetInstance<processes_mainMock>().DIAG_LOG_RegisterTraceSegment(segment_name, segment_name_len,
            callback, segment_id));
}
SYSTEM_STATUS DIAG_LOG_FormatTraceSegment(DIAG_LOG_uiSegmentId_t segment_id, const char* format,
              const char* prefix, const char* suffix)
{
    return (GetInstance<processes_mainMock>().DIAG_LOG_FormatTraceSegment(segment_id, format, prefix, suffix));
}

#ifdef __cplusplus
}
#endif
