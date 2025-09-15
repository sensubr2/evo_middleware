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
 * main_Mock.h
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 05-05-2025
 *
 * @brief This file contains the Mock Class header file for GTest L1 Test cases
 * This file contains the mock class for external calls in main.cpp.
 * It uses GMock to mock the external functions for unit testing.
 */

#ifndef NSCLIENT_MAIN_MOCK_H
#define NSCLIENT_MAIN_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"
#include "apidev.h"
#include "process.h"
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "clienteventlistener.h"

#include "EvoMockBase.h"

#define NSEVENTS_LISTENER_CB_PRV_DATA 0

extern "C" void NSEventsListener_CB(void* event_msg, uint32_t msg_size, uint32_t prv_data);

using namespace ::testing;

class processes_mainMock : public EvoModuleMock {
public:
    virtual ~processes_mainMock() {}

    MOCK_METHOD(void, Notify_Presentation_Status, (char* status, char* statusInfo), ());
    MOCK_METHOD(void, Notify_BroadcastData_Status, (char* type, char* status), ());
    MOCK_METHOD(void, Notify_TdtUpdate_Status, (char* status), ());
    MOCK_METHOD(void, Notify_TotUpdate_Status, (int offset), ());
    MOCK_METHOD(void, Notify_Record_Status, (char* type, char* reason, char* content_id), ());
    MOCK_METHOD(void, Notify_CA_Status, (char* type, char* status), ());
    MOCK_METHOD(void, Notify_Conflict_Status, (char* type, char* conflict_info), ());
    MOCK_METHOD(void, Notify_Interactive_Status, (char* type, char* interactive_info), ());
    MOCK_METHOD(void, Notify_MediaGateway_Status, (char* state, char* mgwStatusInfo), ());
    MOCK_METHOD(void, Notify_Wifi_Status, (char* wifi_status), ());
    MOCK_METHOD(void, Notify_Network_Status, (char* network_status), ());
    MOCK_METHOD(void, Notify_nwm_state_Update, (char* state), ());
    MOCK_METHOD(void, Notify_DeviceInfo_Status, (char* state, char* deviceInfo), ());
    MOCK_METHOD(void, Notify_Ping_Status, (char* state, char* pingStatusInfo), ());
    MOCK_METHOD(void, Notify_AutoStandby_Status, (char* autoStandbyInfo), ());
    MOCK_METHOD(void, Notify_Snooze_Status, (char* snooze_status), ());
    MOCK_METHOD(void, Notify_Bluetooth_Status, (char* state, char* bluetoothInfo), ());
    MOCK_METHOD(void, Notify_SignalQuality_Status, (char* signalQualityInfo), ());
    MOCK_METHOD(void, Notify_Signal_Status, (char* signalStatusInfo), ());
    MOCK_METHOD(void, Notify_MediaGateway_SystemState, (char* state), ());
    MOCK_METHOD(void, Notify_Device_Thermal_State, (char* thermal_status), ());
    MOCK_METHOD(void, Notify_CA_System_Status, (char* type, char* event, char* state), ());
    MOCK_METHOD(void, Notify_System_State, (char* state), ());
    MOCK_METHOD(void, Notify_Device_Connection_Status, (char* devConnectionStatus), ());
    MOCK_METHOD(void, Notify_Storage_Device_Status, (char* storageDeviceStatus), ());
    MOCK_METHOD(void, Notify_SE_Status, (char* type, char* thresholdType), ());
    MOCK_METHOD(void, Notify_Settings_Change_status, (char* settingsChangeStatus), ());
    MOCK_METHOD(void, Notify_Settings_Initialized_Notify, (char* settingsList), ());
    MOCK_METHOD(void, Notify_Reminder_Event, (char* eventDetails), ());
    MOCK_METHOD(void, Notify_Bmail_Status, (char* bmailStatus), ());
    MOCK_METHOD(void, Notify_Dcss_Reprogram_Status, (char* reprogramStatus), ());
    MOCK_METHOD(void, Notify_Network_Scan_State, (char* scanState), ());
    MOCK_METHOD(void, Notify_New_Program_Status, (char* serviceDetails), ());
    MOCK_METHOD(void, Notify_Provision_Status, (char* provisionInfo), ());
    MOCK_METHOD(void, Notify_Customer_Info_Changed, (char* customerInfo), ());
    MOCK_METHOD(void, Notify_Battery_Status_Changed, (char* status), ());
    MOCK_METHOD(void, Notify_Rcu_Ota_Info_Changed, (char* info), ());
    MOCK_METHOD(void, Notify_Tune_To_Brodcaster_Network, (char* state), ());
    MOCK_METHOD(void, Notify_QR_Code_Response, (char* respInfo), ());
    MOCK_METHOD(void, Notify_Watermark_Event, (char* event), ());
    MOCK_METHOD(void, Notify_VWS_Event_Changed, (char* status), ());
    MOCK_METHOD(void, Notify_Commercial_Icon_Info_Changed, (char* info), ());
    MOCK_METHOD(void, Notify_Transient_Signal_Status, (char* status), ());
    MOCK_METHOD(void, RegisterForNSNotifications, (), ());
    MOCK_METHOD(NS_STATUS, APINSUnRegsiterEventListener, (NS_MSG_EVENT_LISTENER_H handle), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCClient_Term, (IPCUTIL_CLIENT_HANDLE handle), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_AllocateMessage, (IPCUtil_Message* msg, uint32_t msg_id, uint32_t msg_size), ());
    MOCK_METHOD(SYSTEM_STATUS, IPCUtil_SerializeInt32, (IPCUtil_Message* msg, int32_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_OpenFile, (const char* filename, SYSTEMCONFIG_HANDLE* handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetStringValue, (SYSTEMCONFIG_HANDLE handle, const char* section,
                     const char* key, uint32_t* bufferlen, char* buffer), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetIntegerValue, (SYSTEMCONFIG_HANDLE handle, const char* section,
                     const char* keyword, uint32_t *value), ());
    MOCK_METHOD(IPCUTIL_CLIENT_HANDLE, IPCClient_Create, (IPC_CLIENT_INFO* client_info), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_CloseFile, (SYSTEMCONFIG_HANDLE handle), ());
    MOCK_METHOD(SYSTEM_STATUS, DIAG_LOG_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DIAG_LOG_RegisterTraceSegment, (const char* segment_name, uint32_t segment_name_len,
                     void* callback, DIAG_LOG_uiSegmentId_t* segment_id), ());
    MOCK_METHOD(SYSTEM_STATUS, DIAG_LOG_FormatTraceSegment, (DIAG_LOG_uiSegmentId_t segment_id, const char* format,
                     const char* prefix, const char* suffix), ());
};

#endif // NSCLIENT_MAIN_MOCK_H
