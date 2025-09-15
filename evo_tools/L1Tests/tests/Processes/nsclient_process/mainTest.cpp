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
 * main_Test.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 05-05-2025
 *
 *@brief This file contains the Test case implementation for main.cpp file.
 * It has UNIT test cases for NSEventsListener_CB function.
 */

#include <gtest/gtest.h>
#include <regex>
#include "mainMock.h"

using namespace ::testing;

namespace {

class Processes_mainMock : public ::testing::NiceMock<processes_mainMock>
{
public:
    Processes_mainMock() {}
    ~Processes_mainMock() {}
};
}

class Processes_mainTest : public EvoBaseFixture<Processes_mainMock>
{
public:
    void SetUp(){}
    void TearDown(){}
};

/**************************************************************************************************
 * Unit Test functions for NSEventsListener_CB in main.cpp.
 * NSEventsListener_CB:
 *           Callback invoked from Notification services module when an event occurs.
 *           Processes events based on event->function_id.
 **************************************************************************************************/
/**
 * @Test Case Number: 1
 * @brief : NSEventsListener_CB function validation for SIGNAL_LOST event.
 *          Tests that Notify_Presentation_Status is called with "SIGNAL_LOST".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SignalLostTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event = {};
    event.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST;

    const char* testBuffer = "SignalLost";
    size_t testBufferLen = strlen(testBuffer);

    strncpy((char*)event.buffer, testBuffer, testBufferLen);
    event.buffer[testBufferLen] = '\0'; /* Null-terminate at the end of the string */
    event.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
         Notify_Presentation_Status(testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([&](const char* status, const char* buffer) {
            EXPECT_STREQ(status, "SIGNAL_LOST");
            EXPECT_STREQ(buffer, testBuffer);
        }));

    NSEventsListener_CB(&event, sizeof(event), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 2
 * @brief : NSEventsListener_CB function validation for SIGNAL_LOCK event.
 *          Tests that Notify_Presentation_Status is called with "SIGNAL_LOCKED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SignalLockTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event = {};
    event.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK;

    const char* testBuffer = "SignalLock";
    size_t testBufferLen = strlen(testBuffer);

    strncpy((char*)event.buffer, testBuffer, testBufferLen);
    event.buffer[testBufferLen] = '\0';
    event.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
         Notify_Presentation_Status(testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([&](const char* status, const char* buffer) {
            EXPECT_STREQ(status, "SIGNAL_LOCKED");
            EXPECT_STREQ(buffer, testBuffer);
        }));

    NSEventsListener_CB(&event, sizeof(event), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 3
 * @brief : NSEventsListener_CB function validation for SERVICE_LIST update.
 *          Tests that Notify_BroadcastData_Status is called with "LTV_SERVICE".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ServiceListUpdateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST;

    const char* testBuffer = "ServiceListData";
    size_t testBufferLen = strlen(testBuffer);

    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "LTV_SERVICE");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 4
 * @brief : NSEventsListener_CB function validation for SERVICE_LIST update with invalid buffer.
 *          Tests that Notify_BroadcastData_Status is called with "TIME_OUT".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD with invalid buffer.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ServiceListUpdateInvalidBufferTestNegative)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST;

    const char* testBuffer = "ServiceListData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = sizeof(event_payload.buffer) + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "LTV_SERVICE");
           EXPECT_STREQ(buffer, "TIME_OUT");
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 5
 * @brief : NSEventsListener_CB function validation for SERVICE_LOGO update.
 *          Tests that Notify_BroadcastData_Status is called with "LTV_SERVICE_LOGO".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ServiceLogoUpdateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO;

    const char* testBuffer = "ServiceLogoData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "LTV_SERVICE_LOGO");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 6
 * @brief : NSEventsListener_CB function validation for TDT update.
 *          Tests that Notify_TdtUpdate_Status is called with "TDT_UPDATED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_TdtUpdateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_TDT_UPDATE;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_TdtUpdate_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status) {
           EXPECT_STREQ(status, "TDT_UPDATED");
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 7
 * @brief : NSEventsListener_CB function validation for TOT update.
 *          Tests that Notify_TotUpdate_Status is called with the correct integer value.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_TotUpdateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_TOT_UPDATE;

    int testValue = 12345;
    memcpy(event_payload.buffer, &testValue, sizeof(testValue));
    event_payload.buffer_size = sizeof(testValue);

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_TotUpdate_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](int value) {
           EXPECT_EQ(value, testValue);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 8
 * @brief : NSEventsListener_CB function validation for RECORD_STOPPED event.
 *          Tests that Notify_Record_Status is called with "RECORD_STOPPED" and "NOT_SPECIFIED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_RecordStoppedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_RECORD_STOPPED;

    const char* testBuffer = "RecordStoppedData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Record_Status(testing::_, testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* status_spec, const char* buffer) {
           EXPECT_STREQ(status, "RECORD_STOPPED");
           EXPECT_STREQ(status_spec, "NOT_SPECIFIED");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 9
 * @brief : NSEventsListener_CB function validation for CA_STATUS_OSD_MESSAGE event.
 *          Tests that Notify_CA_Status is called with "CA_CODE".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CAStatusOSDMessageTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE;

    const char* testBuffer = "CAStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_CA_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "CA_CODE");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 10
 * @brief : NSEventsListener_CB function validation for CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED.
 *          Tests that Notify_CA_System_Status is called with "CA_SYSTEM" and "PVR_AUTHORIZATION_MODIFIED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CASystemXTVSubscriptionBitModifiedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED;

    const char* testBuffer = "XTVSubscriptionData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_CA_System_Status(testing::_, testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* status_auth, const char* buffer) {
           EXPECT_STREQ(status, "CA_SYSTEM");
           EXPECT_STREQ(status_auth, "PVR_AUTHORIZATION_MODIFIED");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 11
 * @brief : NSEventsListener_CB function validation for DEVICE_HDCP_STATUS.
 *          Tests that Notify_DeviceInfo_Status is called with "HDCP_CODE".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DeviceHDCPStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS;

    const char* testBuffer = "HDCPStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_DeviceInfo_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "HDCP_CODE");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 12
 * @brief : NSEventsListener_CB function validation for DEVICE_PING_STATUS.
 *          Tests that Notify_Ping_Status is called with "PING_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DevicePingStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DEVICE_PING_STATUS;

    const char* testBuffer = "PingStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Ping_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "PING_STATUS");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 13
 * @brief : NSEventsListener_CB function validation for CONFLICT_IMMINENT_DISK.
 *          Tests that Notify_Conflict_Status is called with "CONFLICT_IMMINENT_DISK".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ConflictImminentDiskTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK;

    const char* testBuffer = "ConflictDiskData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Conflict_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "CONFLICT_IMMINENT_DISK");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 14
 * @brief : NSEventsListener_CB function validation for CONFLICT_IMMINENT_TUNER.
 *          Tests that Notify_Conflict_Status is called with "CONFLICT_IMMINENT_TUNER".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ConflictImminentTunerTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER;

    const char* testBuffer = "ConflictTunerData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Conflict_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "CONFLICT_IMMINENT_TUNER");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 15
 * @brief : NSEventsListener_CB function validation for INTERACTIVE_APP_AVAILABLE.
 *          Tests that Notify_Interactive_Status is called with "APP_AVAILABLE".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_InteractiveAppAvailableTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE;

    const char* testBuffer = "InteractiveAppURL";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Interactive_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "APP_AVAILABLE");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 16
 * @brief : NSEventsListener_CB function validation for MGW_CLIENT_DRM_STATUS.
 *          Tests that Notify_MediaGateway_Status is called with "MGW_CLIENT_DRM_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWClientDRMStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS;

    const char* testBuffer = "DRMStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "MGW_CLIENT_DRM_STATUS");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 17
 * @brief : NSEventsListener_CB function validation for MGW_CLIENT_PROXIMITY_STATUS.
 *          Tests that Notify_MediaGateway_Status is called with "MGW_CLIENT_PROXIMITY_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWClientProximityStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS;

    const char* testBuffer = "ProximityStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "MGW_CLIENT_PROXIMITY_STATUS");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 18
 * @brief : NSEventsListener_CB function validation for MGW_STATUS_CONNECTED.
 *          Tests that Notify_MediaGateway_Status is called with "MGW_CONNECTED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWStatusConnectedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED;

    const char* testBuffer = "ConnectedStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "MGW_CONNECTED");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 19
 * @brief : NSEventsListener_CB function validation for MGW_STATUS_DISCONNECTED.
 *          Tests that Notify_MediaGateway_Status is called with "MGW_DISCONNECTED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWStatusDisconnectedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED;

    const char* testBuffer = "DisconnectedStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "MGW_DISCONNECTED");
           EXPECT_STREQ(buffer, testBuffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 20
 * @brief : NSEventsListener_CB function validation for WIFI_STATUS.
 *          Tests that Notify_Wifi_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_WifiStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_WIFI_STATUS;

    const char* testBuffer = "WifiStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Wifi_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

#ifdef ALIGN_WITH_OVP
/**
 * @Test Case Number: 21
 * @brief : NSEventsListener_CB function validation for NWM_STATE_UPDATE.
 *          Tests that Notify_nwm_state_Update is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_NWMStateUpdateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_NWM_STATE_UPDATE;

    const char* testBuffer = "NWMStateData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_nwm_state_Update(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

#if defined(ALIGN_WITH_OVP) || defined(FEATURE_HMC_NWMGR_SUPPORTED)
/**
 * @Test Case Number: 22
 * @brief : NSEventsListener_CB function validation for NETWORK_STATUS.
 *          Tests that Notify_Network_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_NetworkStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_NETWORK_STATUS;

    const char* testBuffer = "NetworkStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Network_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

/**
 * @Test Case Number: 23
 * @brief : NSEventsListener_CB function validation for AUTO_STANDBY_EVENTS.
 *          Tests that Notify_AutoStandby_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_AutoStandbyEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS;

    const char* testBuffer = "AutoStandbyData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_AutoStandby_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 24
 * @brief : NSEventsListener_CB function validation for DOWNLOAD_SNOOZE_STATUS.
 *          Tests that Notify_Snooze_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DownloadSnoozeStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS;

    const char* testBuffer = "SnoozeStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Snooze_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 25
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_PAIRING_STATUS_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "PAIRING_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothPairingStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS;

    const char* testBuffer = "PairingStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "PAIRING_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 26
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "DEVICE_DETAILS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothDeviceDiscoveryUpdateEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS;

    const char* testBuffer = "DeviceDiscoveryData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "DEVICE_DETAILS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 27
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_SCANNING_STATUS_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "SCANNING_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothScanningStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS;

    const char* testBuffer = "ScanningStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "SCANNING_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 28
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_CONNECTION_STATUS_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "CONNECTION_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothConnectionStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS;

    const char* testBuffer = "ConnectionStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "CONNECTION_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 29
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_DISCONNECTION_STATUS_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "DISCONNECTION_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothDisconnectionStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS;

    const char* testBuffer = "DisconnectionStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "DISCONNECTION_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 30
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_REMOVE_STATUS_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "REMOVE_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothRemoveStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS;

    const char* testBuffer = "RemoveStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "REMOVE_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 31
 * @brief : NSEventsListener_CB function validation for BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS.
 *          Tests that Notify_Bluetooth_Status is called with "AUTO_CONNECTION_REQUEST".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BluetoothAutoConnectRequestEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS;

    const char* testBuffer = "AutoConnectRequestData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bluetooth_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "AUTO_CONNECTION_REQUEST");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 32
 * @brief : NSEventsListener_CB function validation for RCU_OTA_STATUS_EVENTS.
 *          Tests that Notify_Rcu_Ota_Info_Changed is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_RcuOtaStatusEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS;

    const char* testBuffer = "RcuOtaStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Rcu_Ota_Info_Changed(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 33
 * @brief : NSEventsListener_CB function validation for SIGNAL_QUALITY_STATUS.
 *          Tests that Notify_SignalQuality_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SignalQualityStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS;

    const char* testBuffer = "SignalQualityData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_SignalQuality_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 34
 * @brief : NSEventsListener_CB function validation for SIGNAL_STATUS.
 *          Tests that Notify_Signal_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SignalStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SIGNAL_STATUS;

    const char* testBuffer = "SignalStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Signal_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 35
 * @brief : NSEventsListener_CB function validation for MGW_STATUS_NVRAM_RESET.
 *          Tests that Notify_MediaGateway_SystemState is called with "MGW_NVRAM_RESET_INPROGRESS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWStatusNvramResetTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_SystemState(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* state) {
           EXPECT_STREQ(state, "MGW_NVRAM_RESET_INPROGRESS");
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 36
 * @brief : NSEventsListener_CB function validation for MGW_STATUS_HDD_FORMAT.
 *          Tests that Notify_MediaGateway_SystemState is called with "MGW_HDD_FORMAT_INPROGRESS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_MGWStatusHddFormatTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_MediaGateway_SystemState(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* state) {
           EXPECT_STREQ(state, "MGW_HDD_FORMAT_INPROGRESS");
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

#ifdef FEATURE_THERMAL_SHUTDOWN
/**
 * @Test Case Number: 37
 * @brief : NSEventsListener_CB function validation for THERMAL_STATE.
 *          Tests that Notify_Device_Thermal_State is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ThermalStateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_THERMAL_STATE;

    const char* testBuffer = "ThermalStateData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Device_Thermal_State(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
/**
 * @Test Case Number: 38
 * @brief : NSEventsListener_CB function validation for SYSTEM_STATE.
 *          Tests that Notify_System_State is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SystemStateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SYSTEM_STATE;

    const char* testBuffer = "SystemStateData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_System_State(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
/**
 * @Test Case Number: 39
 * @brief : NSEventsListener_CB function validation for DEVICE_CONNECTION_STATUS.
 *          Tests that Notify_Device_Connection_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DeviceConnectionStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS;

    const char* testBuffer = "DeviceConnectionData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Device_Connection_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));
    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 40
 * @brief : NSEventsListener_CB function validation for DISK_STATUS.
 *          Tests that Notify_Storage_Device_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DiskStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DISK_STATUS;

    const char* testBuffer = "DiskStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Storage_Device_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));
    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

/**
 * @Test Case Number: 41
 * @brief : NSEventsListener_CB function validation for SE_STATUS.
 *          Tests that Notify_SE_Status is called with "SE_STATUS".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SEStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SE_STATUS;

    const char* testBuffer = "SEStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_SE_Status(testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* buffer) {
           EXPECT_STREQ(status, "SE_STATUS");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 42
 * @brief : NSEventsListener_CB function validation for SETTINGS_CHANGED_EVENT.
 *          Tests that Notify_Settings_Change_status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SettingsChangedEventTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT;

    const char* testBuffer = "SettingsChangedData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Settings_Change_status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 43
 * @brief : NSEventsListener_CB function validation for SETTINGS_INITIALIZED_NOTIFY_EVENT.
 *          Tests that Notify_Settings_Initialized_Notify is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_SettingsInitializedNotifyEventTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT;

    const char* testBuffer = "SettingsInitializedData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Settings_Initialized_Notify(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 44
 * @brief : NSEventsListener_CB function validation for REMINDER.
 *          Tests that Notify_Reminder_Event is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ReminderTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_REMINDER;

    const char* testBuffer = "ReminderData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Reminder_Event(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

#ifdef FEATURE_BMAIL
/**
 * @Test Case Number: 45
 * @brief : NSEventsListener_CB function validation for BMAIL_STATUS.
 *          Tests that Notify_Bmail_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BmailStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BMAIL_STATUS;

    const char* testBuffer = "BmailStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Bmail_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
/**
 * @Test Case Number: 46
 * @brief : NSEventsListener_CB function validation for DCSS_REPROGRAM_STATUS.
 *          Tests that Notify_Dcss_Reprogram_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DcssReprogramStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS;

    const char* testBuffer = "DcssReprogramStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Dcss_Reprogram_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

#ifdef FEATURE_NETWORK_SCAN
/**
 * @Test Case Number: 47
 * @brief : NSEventsListener_CB function validation for NETWORK_SCAN_STATE.
 *          Tests that Notify_Network_Scan_State is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_NetworkScanStateTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE;

    const char* testBuffer = "NetworkScanStateData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Network_Scan_State(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif

/**
 * @Test Case Number: 48
 * @brief : NSEventsListener_CB function validation for CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX.
 *          Tests that Notify_CA_System_Status is called with "CA_SYSTEM" and "CA_CARD_CONFIG_MODIFIED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CaCardConfigExTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX;

    const char* testBuffer = "CaCardConfigData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_CA_System_Status(testing::_, testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* status_auth, const char* buffer) {
           EXPECT_STREQ(status, "CA_SYSTEM");
           EXPECT_STREQ(status_auth, "CA_CARD_CONFIG_MODIFIED");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 49
 * @brief : NSEventsListener_CB function validation for CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED.
 *          Tests that Notify_CA_System_Status is called with "CA_SYSTEM" and "CA_CARD_PERSONAL_BIT_MODIFIED".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CaPersonalBitModifiedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED;

    const char* testBuffer = "CaPersonalBitData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_CA_System_Status(testing::_, testing::_, testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status, const char* status_auth, const char* buffer) {
           EXPECT_STREQ(status, "CA_SYSTEM");
           EXPECT_STREQ(status_auth, "CA_CARD_PERSONAL_BIT_MODIFIED");
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 50
 * @brief : NSEventsListener_CB function validation for PRESENTATION_STATUS_NEW_PROGRAM.
 *          Tests that Notify_New_Program_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_NewProgramStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM;

    const char* testBuffer = "NewProgramData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_New_Program_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 51
 * @brief : NSEventsListener_CB function validation for PROVISION_STATUS.
 *          Tests that Notify_Provision_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ProvisionStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_PROVISION_STATUS;

    const char* testBuffer = "ProvisionStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Provision_Status(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 52
 * @brief : NSEventsListener_CB function validation for CUSTOMER_INFO_CHANGED.
 *          Tests that Notify_Customer_Info_Changed is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CustomerInfoChangedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED;

    const char* testBuffer = "CustomerInfoData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Customer_Info_Changed(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 53
 * @brief : NSEventsListener_CB function validation for BATTERY_STATUS.
 *          Tests that Notify_Battery_Status_Changed is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_BatteryStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_BATTERY_STATUS;

    const char* testBuffer = "BatteryStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Battery_Status_Changed(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 54
 * @brief : NSEventsListener_CB function validation for TUNE_TO_BRODCASTER_NETWORK.
 *          Tests that Notify_Tune_To_Brodcaster_Network is called with "TUNE_TO_BAT".
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_TuneToBroadcasterNetworkTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Tune_To_Brodcaster_Network(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* status) {
           EXPECT_STREQ(status, "TUNE_TO_BAT");
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
/**
 * @Test Case Number: 55
 * @brief : NSEventsListener_CB function validation for QR_CODE_RESPONSE_STATUS.
 *          Tests that Notify_QR_Code_Response is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_QRCodeResponseStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS;

    const char* testBuffer = "QRCodeResponseData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_QR_Code_Response(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#if (defined(FEATURE_CMAF_2_0) && defined(ENABLED_WATER_MARKING_SUPPORT) && defined(CIVOL_WATER_MARKING_USED))
/**
 * @Test Case Number: 56
 * @brief : NSEventsListener_CB function validation for WATERMARK_EVENTS.
 *          Tests that Notify_Watermark_Event is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_WatermarkEventsTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_WATERMARK_EVENTS;

    const char* testBuffer = "WatermarkEventData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_Watermark_Event(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}
#endif /* FEATURE_CMAF_2_0 && ENABLED_WATER_MARKING_SUPPORT && CIVOL_WATER_MARKING_USED */

/**
 * @Test Case Number: 57
 * @brief : NSEventsListener_CB function validation for VWS_EVENT_CHANGED.
 *          Tests that Notify_VWS_Event_Changed is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_VWSEventChangedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED;

    const char* testBuffer = "VWSEventData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_VWS_Event_Changed(testing::_))
       .Times(1)
       .WillOnce(Invoke([&](const char* buffer) {
           EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
       }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 58
 * @brief : NSEventsListener_CB function validation for COMMERCIAL_ICON_INFO_CHANGED.
 *          Tests that Notify_Commercial_Icon_Info_Changed is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_CommercialIconInfoChangedTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED;

    const char* testBuffer = "CommercialIconInfoData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
         Notify_Commercial_Icon_Info_Changed(testing::_))
        .Times(1)
        .WillOnce(Invoke([&](const char* buffer) {
         EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
        }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 59
 * @brief : NSEventsListener_CB function validation for TRANSIENT_SIGNAL_STATUS.
 *          Tests that Notify_Transient_Signal_Status is called with the correct buffer.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_TransientSignalStatusTestPositive)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST;

    const char* testBuffer = "TransientSignalStatusData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
         Notify_Transient_Signal_Status(testing::_))
        .Times(1)
        .WillOnce(Invoke([&](const char* buffer) {
         EXPECT_STREQ(buffer, (const char*)event_payload.buffer);
        }));

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 61
 * @brief : NSEventsListener_CB negative case for SERVICE_LOGO update with invalid buffer size.
 *          Tests that Notify_BroadcastData_Status is **not** called when buffer_size > sizeof(buffer).
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD with invalid buffer_size.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_ServiceLogoUpdateInvalidBufferTestNegative)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO;

    const char* testBuffer = "ServiceLogoData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    /* Set buffer_size to an invalid value (greater than buffer) */
    event_payload.buffer_size = sizeof(event_payload.buffer) + 10;

    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
       .Times(0);

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 61
 * @brief : NSEventsListener_CB negative case for Default function_id.
 *          Tests that no notification function is called for Default event.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD with unknown function_id.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_DefaultEventDataTestNegative)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = 0xFFFF; /* invalid function_id for uint16_t */

    /* Optionally fill buffer with some data */
    const char* testBuffer = "DefaultEventData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    /* No notification function should be called */
    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
        .Times(0);

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}

/**
 * @Test Case Number: 62
 * @brief : NSEventsListener_CB negative case for unknown function_id (default case, just above last known ID).
 *          Tests that no notification function is called for unknown event.
 * @param[in] event_msg - Pointer to NS_EVENT_NOTIFY_PAYLOAD with unknown function_id.
 * @param[in] msg_size - Arbitrary message size.
 * @param[in] prv_data - Arbitrary private data.
 * @return : void
 */
TEST_F(Processes_mainTest, NSEventsListener_CB_UnknownFunctionIdTestNegative)
{
    NS_EVENT_NOTIFY_PAYLOAD event_payload = {};
    event_payload.function_id = TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED + 1;

    const char* testBuffer = "UnknownEventData";
    size_t testBufferLen = strlen(testBuffer);
    strncpy((char*)event_payload.buffer, testBuffer, testBufferLen);
    event_payload.buffer[testBufferLen] = '\0';
    event_payload.buffer_size = testBufferLen + 1;

    /* No notification function should be called for unknown function_id. */
    EXPECT_CALL(GetInstance<processes_mainMock>(),
        Notify_BroadcastData_Status(testing::_, testing::_))
        .Times(0);

    NSEventsListener_CB(&event_payload, sizeof(event_payload), NSEVENTS_LISTENER_CB_PRV_DATA);
}