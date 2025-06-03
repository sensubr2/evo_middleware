Processes mainTest.cpp Test Cases Documentation
================================================

This document provides detailed documentation for the test cases implemented in `mainTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Processes/nsclient_process
*   **Source File:** `main.cpp`
*   **Test File:** `mainTest.cpp`

Test Suite Overview
-------------------

The test suite for `mainTest.cpp` focuses on verifying the correct operation of the `NSEventsListener_CB` function.

This includes:
*   **Positive Scenarios:** Testing the function's ability to handle valid inputs and trigger the correct notifications.
*   **Negative Scenarios:** Validating the function's behavior when invalid inputs are provided or unexpected conditions occur.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios Covered
     - Expected Result
   * - 1
     - ``NSEventsListener_CB_SignalLostTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Presentation_Status` with "SIGNAL_LOST" for `TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST`.
     - `Notify_Presentation_Status` is called with "SIGNAL_LOST"
   * - 2
     - ``NSEventsListener_CB_SignalLockTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Presentation_Status` with "SIGNAL_LOCKED" for `TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK`.
     - `Notify_Presentation_Status` is called with "SIGNAL_LOCKED"
   * - 3
     - ``NSEventsListener_CB_ServiceListUpdateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_BroadcastData_Status` with "LTV_SERVICE" for `TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST`.
     - `Notify_BroadcastData_Status` is called with "LTV_SERVICE"
   * - 4
     - ``NSEventsListener_CB_ServiceListUpdateInvalidBufferTestNegative``
     - Verify that `NSEventsListener_CB` calls `Notify_BroadcastData_Status` with "LTV_SERVICE" and "TIME_OUT" when the buffer size is invalid for `TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST`.
     - `Notify_BroadcastData_Status` is called with "LTV_SERVICE" and "TIME_OUT"
   * - 5
     - ``NSEventsListener_CB_ServiceLogoUpdateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_BroadcastData_Status` with "LTV_SERVICE_LOGO" for `TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO`.
     - `Notify_BroadcastData_Status` is called with "LTV_SERVICE_LOGO"
   * - 6
     - ``NSEventsListener_CB_TdtUpdateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_TdtUpdate_Status` with "TDT_UPDATED" for `TMS_MSG_TARGET_ID_TDT_UPDATE`.
     - `Notify_TdtUpdate_Status` is called with "TDT_UPDATED"
   * - 7
     - ``NSEventsListener_CB_TotUpdateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_TotUpdate_Status` with the correct integer value from the buffer for `TMS_MSG_TARGET_ID_TOT_UPDATE`.
     - `Notify_TotUpdate_Status` is called with the integer value from the buffer
   * - 8
     - ``NSEventsListener_CB_RecordStoppedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Record_Status` with "RECORD_STOPPED", "NOT_SPECIFIED", and the buffer content for `TMS_MSG_TARGET_ID_RECORD_STOPPED`.
     - `Notify_Record_Status` is called with "RECORD_STOPPED", "NOT_SPECIFIED", and the buffer content
   * - 9
     - ``NSEventsListener_CB_CAStatusOSDMessageTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_CA_Status` with "CA_CODE" and the buffer content for `TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE`.
     - `Notify_CA_Status` is called with "CA_CODE" and the buffer content
   * - 10
     - ``NSEventsListener_CB_CASystemXTVSubscriptionBitModifiedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_CA_System_Status` with "CA_SYSTEM", "PVR_AUTHORIZATION_MODIFIED", and the buffer content for `TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED`.
     - `Notify_CA_System_Status` is called with "CA_SYSTEM", "PVR_AUTHORIZATION_MODIFIED", and the buffer content
   * - 11
     - ``NSEventsListener_CB_DeviceHDCPStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_DeviceInfo_Status` with "HDCP_CODE" and the buffer content for `TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS`.
     - `Notify_DeviceInfo_Status` is called with "HDCP_CODE" and the buffer content
   * - 12
     - ``NSEventsListener_CB_DevicePingStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Ping_Status` with "PING_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_DEVICE_PING_STATUS`.
     - `Notify_Ping_Status` is called with "PING_STATUS" and the buffer content
   * - 13
     - ``NSEventsListener_CB_ConflictImminentDiskTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Conflict_Status` with "CONFLICT_IMMINENT_DISK" and the buffer content for `TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK`.
     - `Notify_Conflict_Status` is called with "CONFLICT_IMMINENT_DISK" and the buffer content
   * - 14
     - ``NSEventsListener_CB_ConflictImminentTunerTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Conflict_Status` with "CONFLICT_IMMINENT_TUNER" and the buffer content for `TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER`.
     - `Notify_Conflict_Status` is called with "CONFLICT_IMMINENT_TUNER" and the buffer content
   * - 15
     - ``NSEventsListener_CB_InteractiveAppAvailableTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Interactive_Status` with "APP_AVAILABLE" and the buffer content for `TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE`.
     - `Notify_Interactive_Status` is called with "APP_AVAILABLE" and the buffer content
   * - 16
     - ``NSEventsListener_CB_MGWClientDRMStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_Status` with "MGW_CLIENT_DRM_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS`.
     - `Notify_MediaGateway_Status` is called with "MGW_CLIENT_DRM_STATUS" and the buffer content
   * - 17
     - ``NSEventsListener_CB_MGWClientProximityStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_Status` with "MGW_CLIENT_PROXIMITY_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS`.
     - `Notify_MediaGateway_Status` is called with "MGW_CLIENT_PROXIMITY_STATUS" and the buffer content
   * - 18
     - ``NSEventsListener_CB_MGWStatusConnectedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_Status` with "MGW_CONNECTED" and the buffer content for `TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED`.
     - `Notify_MediaGateway_Status` is called with "MGW_CONNECTED" and the buffer content
   * - 19
     - ``NSEventsListener_CB_MGWStatusDisconnectedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_Status` with "MGW_DISCONNECTED" and the buffer content for `TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED`.
     - `Notify_MediaGateway_Status` is called with "MGW_DISCONNECTED" and the buffer content
   * - 20
     - ``NSEventsListener_CB_WifiStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Wifi_Status` with the buffer content for `TMS_MSG_TARGET_ID_WIFI_STATUS`.
     - `Notify_Wifi_Status` is called with the buffer content
   * - 21
     - ``NSEventsListener_CB_NWMStateUpdateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_nwm_state_Update` with the buffer content for `TMS_MSG_TARGET_ID_NWM_STATE_UPDATE`.
     - `Notify_nwm_state_Update` is called with the buffer content
   * - 22
     - ``NSEventsListener_CB_NetworkStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Network_Status` with the buffer content for `TMS_MSG_TARGET_ID_NETWORK_STATUS`.
     - `Notify_Network_Status` is called with the buffer content
   * - 23
     - ``NSEventsListener_CB_AutoStandbyEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_AutoStandby_Status` with the buffer content for `TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS`.
     - `Notify_AutoStandby_Status` is called with the buffer content
   * - 24
     - ``NSEventsListener_CB_DownloadSnoozeStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Snooze_Status` with the buffer content for `TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS`.
     - `Notify_Snooze_Status` is called with the buffer content
   * - 25
     - ``NSEventsListener_CB_BluetoothPairingStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "PAIRING_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "PAIRING_STATUS" and the buffer content
   * - 26
     - ``NSEventsListener_CB_BluetoothDeviceDiscoveryUpdateEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "DEVICE_DETAILS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "DEVICE_DETAILS" and the buffer content
   * - 27
     - ``NSEventsListener_CB_BluetoothScanningStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "SCANNING_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "SCANNING_STATUS" and the buffer content
   * - 28
     - ``NSEventsListener_CB_BluetoothConnectionStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "CONNECTION_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "CONNECTION_STATUS" and the buffer content
   * - 29
     - ``NSEventsListener_CB_BluetoothDisconnectionStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "DISCONNECTION_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "DISCONNECTION_STATUS" and the buffer content
   * - 30
     - ``NSEventsListener_CB_BluetoothRemoveStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "REMOVE_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "REMOVE_STATUS" and the buffer content
   * - 31
     - ``NSEventsListener_CB_BluetoothAutoConnectRequestEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bluetooth_Status` with "AUTO_CONNECTION_REQUEST" and the buffer content for `TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS`.
     - `Notify_Bluetooth_Status` is called with "AUTO_CONNECTION_REQUEST" and the buffer content
   * - 32
     - ``NSEventsListener_CB_RcuOtaStatusEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Rcu_Ota_Info_Changed` with the buffer content for `TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS`.
     - `Notify_Rcu_Ota_Info_Changed` is called with the buffer content
   * - 33
     - ``NSEventsListener_CB_SignalQualityStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_SignalQuality_Status` with the buffer content for `TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS`.
     - `Notify_SignalQuality_Status` is called with the buffer content
   * - 34
     - ``NSEventsListener_CB_SignalStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Signal_Status` with the buffer content for `TMS_MSG_TARGET_ID_SIGNAL_STATUS`.
     - `Notify_Signal_Status` is called with the buffer content
   * - 35
     - ``NSEventsListener_CB_MGWStatusNvramResetTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_SystemState` with "MGW_NVRAM_RESET_INPROGRESS" for `TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET`.
     - `Notify_MediaGateway_SystemState` is called with "MGW_NVRAM_RESET_INPROGRESS"
   * - 36
     - ``NSEventsListener_CB_MGWStatusHddFormatTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_MediaGateway_SystemState` with "MGW_HDD_FORMAT_INPROGRESS" for `TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT`.
     - `Notify_MediaGateway_SystemState` is called with "MGW_HDD_FORMAT_INPROGRESS"
   * - 37
     - ``NSEventsListener_CB_ThermalStateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Device_Thermal_State` with the buffer content for `TMS_MSG_TARGET_ID_THERMAL_STATE`.
     - `Notify_Device_Thermal_State` is called with the buffer content
   * - 38
     - ``NSEventsListener_CB_SystemStateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_System_State` with the buffer content for `TMS_MSG_TARGET_ID_SYSTEM_STATE`.
     - `Notify_System_State` is called with the buffer content
   * - 39
     - ``NSEventsListener_CB_DeviceConnectionStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Device_Connection_Status` with the buffer content for `TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS`.
     - `Notify_Device_Connection_Status` is called with the buffer content
   * - 40
     - ``NSEventsListener_CB_DiskStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Storage_Device_Status` with the buffer content for `TMS_MSG_TARGET_ID_DISK_STATUS`.
     - `Notify_Storage_Device_Status` is called with the buffer content
   * - 41
     - ``NSEventsListener_CB_SEStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_SE_Status` with "SE_STATUS" and the buffer content for `TMS_MSG_TARGET_ID_SE_STATUS`.
     - `Notify_SE_Status` is called with "SE_STATUS" and the buffer content
   * - 42
     - ``NSEventsListener_CB_SettingsChangedEventTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Settings_Change_status` with the buffer content for `TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT`.
     - `Notify_Settings_Change_status` is called with the buffer content
   * - 43
     - ``NSEventsListener_CB_SettingsInitializedNotifyEventTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Settings_Initialized_Notify` with the buffer content for `TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT`.
     - `Notify_Settings_Initialized_Notify` is called with the buffer content
   * - 44
     - ``NSEventsListener_CB_ReminderTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Reminder_Event` with the buffer content for `TMS_MSG_TARGET_ID_REMINDER`.
     - `Notify_Reminder_Event` is called with the buffer content
   * - 45
     - ``NSEventsListener_CB_BmailStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Bmail_Status` with the buffer content for `TMS_MSG_TARGET_ID_BMAIL_STATUS`.
     - `Notify_Bmail_Status` is called with the buffer content
   * - 46
     - ``NSEventsListener_CB_DcssReprogramStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Dcss_Reprogram_Status` with the buffer content for `TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS`.
     - `Notify_Dcss_Reprogram_Status` is called with the buffer content
   * - 47
     - ``NSEventsListener_CB_NetworkScanStateTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Network_Scan_State` with the buffer content for `TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE`.
     - `Notify_Network_Scan_State` is called with the buffer content
   * - 48
     - ``NSEventsListener_CB_CaCardConfigExTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_CA_System_Status` with "CA_SYSTEM", "CA_CARD_CONFIG_MODIFIED", and the buffer content for `TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX`.
     - `Notify_CA_System_Status` is called with "CA_SYSTEM", "CA_CARD_CONFIG_MODIFIED", and the buffer content
   * - 49
     - ``NSEventsListener_CB_CaPersonalBitModifiedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_CA_System_Status` with "CA_SYSTEM", "CA_CARD_PERSONAL_BIT_MODIFIED", and the buffer content for `TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED`.
     - `Notify_CA_System_Status` is called with "CA_SYSTEM", "CA_CARD_PERSONAL_BIT_MODIFIED", and the buffer content
   * - 50
     - ``NSEventsListener_CB_NewProgramStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_New_Program_Status` with the buffer content for `TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM`.
     - `Notify_New_Program_Status` is called with the buffer content
   * - 51
     - ``NSEventsListener_CB_ProvisionStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Provision_Status` with the buffer content for `TMS_MSG_TARGET_ID_PROVISION_STATUS`.
     - `Notify_Provision_Status` is called with the buffer content
   * - 52
     - ``NSEventsListener_CB_CustomerInfoChangedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Customer_Info_Changed` with the buffer content for `TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED`.
     - `Notify_Customer_Info_Changed` is called with the buffer content
   * - 53
     - ``NSEventsListener_CB_BatteryStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Battery_Status_Changed` with the buffer content for `TMS_MSG_TARGET_ID_BATTERY_STATUS`.
     - `Notify_Battery_Status_Changed` is called with the buffer content
   * - 54
     - ``NSEventsListener_CB_TuneToBroadcasterNetworkTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Tune_To_Brodcaster_Network` with "TUNE_TO_BAT" for `TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK`.
     - `Notify_Tune_To_Brodcaster_Network` is called with "TUNE_TO_BAT"
   * - 55
     - ``NSEventsListener_CB_QRCodeResponseStatusTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_QR_Code_Response` with the buffer content for `TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS`.
     - `Notify_QR_Code_Response` is called with the buffer content
   * - 56
     - ``NSEventsListener_CB_WatermarkEventsTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Watermark_Event` with the buffer content for `TMS_MSG_TARGET_ID_WATERMARK_EVENTS`.
     - `Notify_Watermark_Event` is called with the buffer content
   * - 57
     - ``NSEventsListener_CB_VWSEventChangedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_VWS_Event_Changed` with the buffer content for `TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED`.
     - `Notify_VWS_Event_Changed` is called with the buffer content
   * - 58
     - ``NSEventsListener_CB_CommercialIconInfoChangedTestPositive``
     - Verify that `NSEventsListener_CB` calls `Notify_Commercial_Icon_Info_Changed` with the buffer content for `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED`.
     - `Notify_Commercial_Icon_Info_Changed` is called with the buffer content
   * - 59
     - ``NSEventsListener_CB_ServiceLogoUpdateInvalidBufferTestNegative``
     - Verify that `NSEventsListener_CB` does not call `Notify_BroadcastData_Status` when `buffer_size` is greater than the actual buffer size for `TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO`.
     - `Notify_BroadcastData_Status` is not called
   * - 60
     - ``NSEventsListener_CB_DefaultEventDataTestNegative``
     - Verify that `NSEventsListener_CB` does not call any notification function for Default event.
     - No notification function is called
   * - 61
     - ``NSEventsListener_CB_UnknownFunctionIdTestNegative``
     - Verify that `NSEventsListener_CB` does not call any notification function for an unknown `function_id`.
     - No notification function is called