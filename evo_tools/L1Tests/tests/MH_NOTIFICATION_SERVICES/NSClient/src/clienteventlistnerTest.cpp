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
* clienteventlistenerTest.cpp
* ============================
*
* @Author - Rohan Alli
* @Created date - 2025-04-21
*
* @brief This file contains the Test case implementation for MH_NOTIFICATION_SERVICES/NSClient/src/clienteventlistener.c file.
it has UNIT test cases for RegisterForNSNotifications function.
*/

#include "appeng_tmsMock.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>


namespace {

class MH_NOTIFICATION_SERVICES_ClientEventListenerMocks
: public ::testing::NiceMock<MH_Notification_Serv_appengtmsMock>
{
public:
    MH_NOTIFICATION_SERVICES_ClientEventListenerMocks(){}
    ~MH_NOTIFICATION_SERVICES_ClientEventListenerMocks(){}
};


class MH_NOTIFICATION_SERVICES_ClientEventListenerTest : public EvoBaseFixture<MH_NOTIFICATION_SERVICES_ClientEventListenerMocks>
{
    public:
        void SetUp(){}
        void TearDown(){}
    };
}


//Create a vector to store the expected target IDs
//Update this vector if new target Ids' are added in RegisterForNSNotifications() of clienteventlistener.c
std::vector<TMS_MSG_TARGET_ID> expectedTargetIds = {
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
    TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST,
    TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO,
    TMS_MSG_TARGET_ID_TOT_UPDATE,
    TMS_MSG_TARGET_ID_TDT_UPDATE,
    TMS_MSG_TARGET_ID_RECORD_STOPPED,
    TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE,
    TMS_MSG_TARGET_ID_CA_STATUS_DISPLAY_MESSAGE,
    TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS,
    TMS_MSG_TARGET_ID_GENERIC_MSG,
    TMS_MSG_TARGET_ID_DEVICE_PING_STATUS,
    TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER,
    TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK,
    TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE,
    TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS,
    TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS,
    TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED,
    TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED,
    TMS_MSG_TARGET_ID_WIFI_STATUS,
#ifdef ALIGN_WITH_OVP
    TMS_MSG_TARGET_ID_NETWORK_STATUS,
    TMS_MSG_TARGET_ID_NWM_STATE_UPDATE,
#endif
    TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS,
    TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS,
    TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS,
    TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS,
    TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS,
    TMS_MSG_TARGET_ID_SIGNAL_STATUS,
    TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET,
    TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT,
    TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_COMPLETED,
    TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_FAILED,
    TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED,
    TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED,
#ifdef FEATURE_XTV_TWO_STEP_INIT
    TMS_MSG_TARGET_ID_SYSTEM_STATE,
#endif
    TMS_MSG_TARGET_ID_REMINDER,
    TMS_MSG_TARGET_ID_SE_STATUS,
    TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
    TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT,
#ifdef FEATURE_BMAIL
    TMS_MSG_TARGET_ID_BMAIL_STATUS,
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
    TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS,
#endif
#ifdef FEATURE_NETWORK_SCAN
    TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE,
#endif
    TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM,
    TMS_MSG_TARGET_ID_PROVISION_STATUS,
    TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED,
    TMS_MSG_TARGET_ID_BATTERY_STATUS,
    TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK,
    TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED,
    TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED,
    TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST
};

/**************************************************************************************************
* Unit Test functions for clienteventlistener.c of MH_NOTIFICATION_SERVICES evolution middleware component.
*  Registers event listeners from NSCLIENT process for MW events.
**************************************************************************************************/


/**
* @Test Case Number: 1
* @breif : RegisterForNSNotifications function validation
*   To test RegisterForNSNotifications function for successful registration
* @param[in]    :  none
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_ClientEventListenerTest, RegisterForNSNotificationsTestPositive)
{
    // Arrange
    // Expect APINSRegsiterEventListener to be called multiple times
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        APINSRegsiterEventListener(testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(MAX_EVENT_LISTENER_REGISTER_COUNT))
        .WillRepeatedly(testing::Return(NS_STATUS_OK));

    // Act
    RegisterForNSNotifications();

}

/**
* @Test Case Number: 2
* @breif : RegisterForNSNotifications function validation
*   To test RegisterForNSNotifications function for failure registration
* @param[in]    :  none
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_ClientEventListenerTest, RegisterForNSNotificationsTestNegative)
{
    testing::Sequence seq;
    TMS_MSG_TARGET_ID firstTargetId;
    bool targetIdfound = false;
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        APINSRegsiterEventListener(testing::_, testing::_, testing::_, testing::_))
        .Times(MAX_EVENT_LISTENER_REGISTER_COUNT)
        .WillRepeatedly(testing::Invoke(
            [&](TMS_MSG_TARGET_ID targetId, void (*callback)(void *,
                uint32_t, uint32_t), uint32_t userTag,
                    NS_MSG_EVENT_LISTENER_H *handle) -> NS_STATUS
            {
                // Parameter validation
                EXPECT_NE(callback, nullptr);
                EXPECT_EQ(userTag, 0x00);
                EXPECT_NE(handle, nullptr);
                firstTargetId = targetId;
                return NS_STATUS_FAILURE;
            }));
    // Act
    RegisterForNSNotifications();

    for (TMS_MSG_TARGET_ID expectedId : expectedTargetIds) {
        if (firstTargetId == expectedId) {
            targetIdfound = true;
            break;
        }
    }
    EXPECT_TRUE(targetIdfound) << "Unexpected targetId: " << firstTargetId;

}

/**
* @Test Case Number: 3
* @breif : RegisterForNSNotifications function validation
*   To test RegisterForNSNotifications function for correct parameter validation
* @param[in]    :  none
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_ClientEventListenerTest, RegisterForNSNotificationsParameterValidationTestPositive)
{
// Expect APINSRegsiterEventListener to be called multiple times with correct parameters
    EXPECT_CALL(GetInstance<MH_NOTIFICATION_SERVICES_ClientEventListenerMocks>(),
    APINSRegsiterEventListener(
        testing::_, // TMS_MSG_TARGET_ID
        testing::_, // Callback function
        0x00,        // User tag
        testing::_  // NS_MSG_EVENT_LISTENER_H *
    )).Times(MAX_EVENT_LISTENER_REGISTER_COUNT)
    .WillRepeatedly(testing::Invoke(
        [&](TMS_MSG_TARGET_ID targetId, void (*callback)(void *, uint32_t, uint32_t),
            uint32_t userTag, NS_MSG_EVENT_LISTENER_H *handle) -> NS_STATUS {
            // Parameter validation
            EXPECT_NE(callback, nullptr);
            EXPECT_EQ(userTag, 0x00);
            EXPECT_NE(handle, nullptr);

            // Check if the targetId is in the expected list
            bool found = false;
            for (TMS_MSG_TARGET_ID expectedId : expectedTargetIds) {
                if (targetId == expectedId) {
                    found = true;
                    break;
                }
            }
            EXPECT_TRUE(found) << "Unexpected targetId: " << targetId;
            return NS_STATUS_OK;
        }));

    // Act
    RegisterForNSNotifications();

}

/**
* @Test Case Number: 4
* @breif : RegisterForNSNotifications function validation for TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED
*   To test RegisterForNSNotifications function for failure registration of TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED
* @param[in]    :  none
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_ClientEventListenerTest, RegisterForNSNotifications_COMMERCIAL_ICON_INFO_CHANGED_TargetIdTestNegative)
{
    // Arrange
    TMS_MSG_TARGET_ID failureTargetId = TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED;
    bool commercialIconFailureCalled = false;
    int otherRegistrationsCount = 0;

    // Set up flexible mock expectations
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        APINSRegsiterEventListener(testing::_, testing::_, testing::_, testing::_))
        .Times(MAX_EVENT_LISTENER_REGISTER_COUNT)
        .WillRepeatedly(testing::Invoke(
            [&](TMS_MSG_TARGET_ID targetId, void (*callback)(void *, uint32_t, uint32_t),
                uint32_t userTag, NS_MSG_EVENT_LISTENER_H *handle) -> NS_STATUS {
                // Parameter validation
                EXPECT_NE(callback, nullptr);
                EXPECT_EQ(userTag, 0x00);
                EXPECT_NE(handle, nullptr);

                // Check if the targetId is in the expected list
                bool found = false;
                for (TMS_MSG_TARGET_ID expectedId : expectedTargetIds) {
                    if (targetId == expectedId) {
                        found = true;
                        break;
                    }
                }
                EXPECT_TRUE(found) << "Unexpected targetId: " << targetId;

                // Return failure only for COMMERCIAL_ICON_INFO_CHANGED, success for others
                if (targetId == failureTargetId) {
                    commercialIconFailureCalled = true;
                    return NS_STATUS_FAILURE;
                } else {
                    otherRegistrationsCount++;
                    return NS_STATUS_OK;
                }
            }));

    // Act
    RegisterForNSNotifications();

    // Assert - Verify that the specific target ID registration was attempted and failed
    EXPECT_TRUE(commercialIconFailureCalled) << "COMMERCIAL_ICON_INFO_CHANGED registration should have been attempted";
    EXPECT_GT(otherRegistrationsCount, 0) << "At least some other registrations should have succeeded";
}

/**
* @Test Case Number: 5
* @breif : RegisterForNSNotifications function validation
*   To test RegisterForNSNotifications function for successful registration of TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED
* @param[in]    :  none
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_ClientEventListenerTest, RegisterForNSNotifications_COMMERCIAL_ICON_INFO_CHANGED_TargetIdTestPositive)
{
    TMS_MSG_TARGET_ID expectedTargetId = TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED;

    // Expect APINSRegsiterEventListener to be called multiple times with correct parameters
    EXPECT_CALL(GetInstance<MH_NOTIFICATION_SERVICES_ClientEventListenerMocks>(),
        APINSRegsiterEventListener(
        testing::_, // TMS_MSG_TARGET_ID
        testing::_, // Callback function
        0x00,        // User tag
        testing::_  // NS_MSG_EVENT_LISTENER_H *
    )).Times(MAX_EVENT_LISTENER_REGISTER_COUNT)
    .WillRepeatedly(testing::Invoke(
        [&](TMS_MSG_TARGET_ID targetId, void (*callback)(void *, uint32_t, uint32_t),
            uint32_t userTag, NS_MSG_EVENT_LISTENER_H *handle) -> NS_STATUS {
            // Parameter validation
            EXPECT_NE(callback, nullptr);
            EXPECT_EQ(userTag, 0x00);
            EXPECT_NE(handle, nullptr);

            // Check if the targetId is in the expected list
            bool found = false;
            for (TMS_MSG_TARGET_ID expectedId : expectedTargetIds) {
                if (targetId == expectedId) {
                    found = true;
                    break;
                }
            }
            EXPECT_TRUE(found) << "Unexpected targetId: " << targetId;
            return NS_STATUS_OK;
        }));

    // Act
    RegisterForNSNotifications();

}


