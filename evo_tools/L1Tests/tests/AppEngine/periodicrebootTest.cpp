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
 * periodicrebootTest.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 21-03-2025
 *
 * @brief This file contains the Test case implementation for AppEngine/code/periodicreboot.c file.
  it has UNIT test cases for PeriodicReboot_Init, ENGAPIPeriodicRebootRegisterStatusHandler,
  ENGAPISetPeriodicRebootControlStatus, PeriodicReboot_Handler, PeriodicReboot_HandleStandbyMode.
 *
 * @note Test change to verify conditional workflow execution (L1 ONLY mode).
 */

#include "periodicrebootMock.h"

#define MINIMUM_REBOOT_TIME_IN_DAYS        3
#define THRESHOLD_REBOOT_TIME_IN_DAYS      2
#define TIME_FROM_BOOTUP_IN_DAYS           4
#define INACTIVITY_PERIOD_IN_HOURS         2
#define SECONDS_IN_A_DAY                   86400
#define SECONDS_IN_AN_HOUR                 3600
#define REBOOT_START_TIME                  1 //1 AM
#define REBOOT_END_TIME                    5 //5 AM
#define TICKS_PER_SECOND                   (100)
#define INACTIVITY_PERIOD_IN_SECONDS       (INACTIVITY_PERIOD_IN_HOURS * SECONDS_IN_AN_HOUR)
#define INACTIVITY_PERIOD_IN_TICKS         (INACTIVITY_PERIOD_IN_SECONDS * TICKS_PER_SECOND)
#define REMINDER_ALERT_TIME                15
#define REMINDER_TIME_TO_START             5
#define TEST_STANDBY_INACTIVITY_TIME       (120)

// callback function to verify handler registration
static void testPeriodicRebootStatusCallback(PERIODIC_REBOOT_PERIOD reboot_period);
static void secondTestPeriodicRebootStatusCallback(PERIODIC_REBOOT_PERIOD reboot_period);

namespace {
class AppEnginePeriodicRebootMocks : public ::testing::NiceMock<AppEngine_periodicRebootMock>
{
public:
    AppEnginePeriodicRebootMocks() {}
    ~AppEnginePeriodicRebootMocks() {}
};

class AppEnginePeriodicRebootTest : public EvoBaseFixture<AppEnginePeriodicRebootMocks>
{
    public:
        void SetUp(){}
        void TearDown(){}

        void commonPeriodicRebootInit(void);
        static PERIODIC_REBOOT_PERIOD receivedRebootPeriod;
};
}
namespace { PERIODIC_REBOOT_PERIOD AppEnginePeriodicRebootTest::receivedRebootPeriod = PERIODIC_REBOOT_PERIOD_NONE; }

/**************************************************************************************************
* Unit Test functions for PeriodicReboot_Init function
*
* PeriodicReboot_Init:
*       This function initializes the periodic reboot feature by reading configurations
*       from client file and storing them in variables.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test PeriodicReboot_Init when CLIENT_GetDefaultPeriodicRebootSettings fails
* @details: Verify that when CLIENT_GetDefaultPeriodicRebootSettings returns ERROR,
*          the function handles the error properly and logs an error message.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_ClientGetSettingsFailsTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    /* The calling function do not Exit becuase of the error So Next call is added*/

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // The function under test is invoked
    PeriodicReboot_Init();
}

/**
* @Test Case Number: 2
* @brief: Test PeriodicReboot_Init when STORAGE_API_GetPeriodicRebootInfo fails
* @details: Verify that when STORAGE_API_GetPeriodicRebootInfo returns ERROR,
*          the function handles the error properly and logs an error message.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_StorageGetInfoFailsTestNegative)
{
    PERIODIC_REBOOT_SETTINGS settings = {0};

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    // The function under test
    PeriodicReboot_Init();
}

/**
* @Test Case Number: 3
* @brief: Test PeriodicReboot_Init when reboot reason is PERIODIC_REBOOT_REASON_AUTOMATIC
* @details: Verify that when reboot_reason is PERIODIC_REBOOT_REASON_AUTOMATIC,
*          it's cached and reset to PERIODIC_REBOOT_REASON_REGULAR in NVRAM
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_RebootReasonAutomaticCachedTestPositive)
{
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;
    STORAGE_PERIODIC_REBOOT_INFO expectedUpdatedInfo;

    memset(&nvInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    memset(&expectedUpdatedInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_AUTOMATIC;
    expectedUpdatedInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    // The important verification: PERIODIC_REBOOT_REASON_AUTOMATIC should be changed to REGULAR
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason was reset
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_REGULAR, info->reboot_reason);
                return OK;
            }),
            testing::Return(OK)));

    // The function under test
    PeriodicReboot_Init();

    // Verify the cached reboot reason via PeriodicReboot_GetCachedRebootReason
    EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, PeriodicReboot_GetCachedRebootReason());
}

/**
* @Test Case Number: 4
* @brief: Test PeriodicReboot_Init when STORAGE_API_PutPeriodicRebootInfo fails
* @details: Verify that when STORAGE_API_PutPeriodicRebootInfo returns ERROR,
*          the function handles the error properly.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_StoragePutInfoFailsTestNegative)
{
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;
    STORAGE_PERIODIC_REBOOT_INFO expectedUpdatedInfo;

    memset(&nvInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_AUTOMATIC;

    memset(&expectedUpdatedInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    expectedUpdatedInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    // The important verification: PERIODIC_REBOOT_REASON_AUTOMATIC should be changed to REGULAR
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
    STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason was reset
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_REGULAR, info->reboot_reason);
                return OK;
            }),
            testing::Return(ERROR)));//Still this return Error.

    // The function under test
    PeriodicReboot_Init();

    // Verify the cached reboot reason via PeriodicReboot_GetCachedRebootReason
    EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, PeriodicReboot_GetCachedRebootReason());
}

/**
* @Test Case Number: 5
* @brief: Test the happy path of PeriodicReboot_Init where all calls succeed
* @details: Verify that when all function calls succeed, settings are properly initialized
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_HappyPathTestPositive)
{
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    settings.periodic_reboot_start_time = 1;     // 1 AM
    settings.periodic_reboot_end_time = 5;       // 5 AM
    settings.minimun_periodic_reboot_time = 7;   // 7 days
    settings.threshold_reboot_time = 2;          // 2 days
    settings.inactivity_period = 3;              // 3 hours

    memset(&nvInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(1))
        .Times(1)
        .WillOnce(testing::Return(3600));  // 1 hour = 3600 seconds

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(5))
        .Times(1)
        .WillOnce(testing::Return(18000)); // 5 hours = 18000 seconds

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    // The function under test
    PeriodicReboot_Init();
}

/**
* @Test Case Number: 6
* @brief: Test PeriodicReboot_Init with AMS feature enabled
* @details: Verify that when FEATURE_AMS is defined and reboot_reason is AUTOMATIC,
*          AMS data is correctly posted
* @param[in]    :  None
* @return       :  None
**/
#ifdef FEATURE_AMS
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Init_WithAMSFeatureEnabledTestPositive)
{
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_AUTOMATIC;

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    // Mock AMS data posting
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        AMSDATA_PostBootUpData(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](AMS_BOOTUP_DATA *data) {
            EXPECT_EQ(AMS_REBOOT_REASON_AUTOMATIC, data->reboot_reason);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // The function under test
    PeriodicReboot_Init();
}
#endif /* FEATURE_AMS */

/**************************************************************************************************
* Unit Test functions for ENGAPIPeriodicRebootRegisterStatusHandler function
*
* ENGAPIPeriodicRebootRegisterStatusHandler:
*       API registers the notification handler to the EPG Periodic reboot listener
**************************************************************************************************/

/**
* @Test Case Number: 7
* @brief: Test registering a valid handler function
* @details: Verify that a handler can be registered without errors
* @param[in]: handler - Valid function pointer
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, ENGAPIPeriodicRebootRegisterStatusHandler_RegisterMultipleHandlerTestPositive)
{
    // Register a callback handler
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);

    // Register NULL handler to clean up after test
    ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
}

/**
* @Test Case Number: 8
* @brief: Test registering multiple handlers sequentially
* @details: Verify that registering a new handler replaces the previous one
* @param[in]: handler - Different function pointers
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, ENGAPIPeriodicRebootRegisterStatusHandler_RegisterMultipleHandlersTestPositive)
{

    // Register the first callback
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);

    // Register the second callback (should replace the first one)
    ENGAPIPeriodicRebootRegisterStatusHandler(secondTestPeriodicRebootStatusCallback);

    // Clean up by registering NULL
    ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
}

/**
* @Test Case Number: 9
* @brief: Test registering the same handler multiple times
* @details: Verify that registering the same handler multiple times works correctly
* @param[in]: handler - Same function pointer registered multiple times
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, ENGAPIPeriodicRebootRegisterStatusHandler_RegisterSameHandlerMultipleTimesTestPositive)
{
    // Register the same handler multiple times
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);

    // Clean up
    ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
}

/**
* @Test Case Number: 10
* @brief: Test unregistering without prior registration
* @details: Verify that unregistering (setting NULL) works even if no handler was registered
* @param[in]: handler - NULL function pointer
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, ENGAPIPeriodicRebootRegisterStatusHandler_UnregisterWithoutRegistrationTestNegative)
{
    // Directly unregister without registering first
    ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
}

/**
 * @Test Case Number: 11
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus triggers full reboot flow with ResetSTB
 * @details: With the reboot state set to AWAITING_CONFIRMATION, from PERIODIC_REBOOT_STATE_INIT
 *          PerformPeriodicReboot() to be invoked. which calls sub function to check complete flow
 *          The STB mode it is considered is in NORMAL_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 **/
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusTimeOutNormalModeTestPositive)
{
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    OPERATING_MODES stbMode = NORMAL_MODE;
    ULONG timeFromBootup = PERIODIC_REBOOT_INTERVAL_CHECK * 100; //Multiple of PERIODIC_REBOOT_INTERVAL_CHECK
    XCONNECTION xconnection = 1;
    STORAGE_PERIODIC_REBOOT_INFO prInfo;

    memset(&prInfo,0,sizeof(STORAGE_PERIODIC_REBOOT_INFO));

    /* Following Steps To Get
    f_periodic_reboot_state to PERIODIC_REBOOT_STATE_AWAITING_CONFIRMATION */

    /* Enabled Periodic Rebot Feature and Make Minimum periodic reboot time is completed */
    prInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(prInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_,testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no reimnder active.
        testing::Return(OK)))
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
        testing::Return(OK)));

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .Times(1)
        .WillOnce(testing::Return(A_ITV));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_ITV_EXIT_PERIODIC_REBOOT,testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Invoke PeriodicReboot_Handler to get it to call NotifyPeriodicReboot */
    PeriodicReboot_Handler(timeFromBootup);

    /* Set the channel number by calling
       PeriodicReboot_CachePseudoTunedChannel */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        CLIENT_GetInvalidPseudoChannelNumber())
        .Times(1)
        .WillOnce(testing::Return(TEST_MAX_CHANNEL));

    PeriodicReboot_CachePseudoTunedChannel(TEST_LAST_TUNED_CHANNEL);

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    // Expectations for SaveLastViewedPlaybackPosition chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<0>(xconnection),
        testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
        testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)FALSE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return Success.

    // Expectations for reboot actions: delay and reset of the STB.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(1);

    // Invoke the function; with TIMEOUT value
    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 12
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus triggers full reboot flow with ResetSTB
 * @details: With PerformPeriodicReboot() to be invoked. which calls sub function to check complete flow
 *          The STB mode it is considered is in STANDBY_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 **/
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusTimeOutStandbyModeTestPositive)
{
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    OPERATING_MODES stbMode = STANDBY_MODE;
    ULONG timeFromBootup = PERIODIC_REBOOT_INTERVAL_CHECK * 100;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    // Expectations for SaveLastViewedPlaybackPosition chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<0>(xconnection),
        testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
        testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)FALSE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);
                EXPECT_EQ(0, info->last_tuned_channel); //Since it is Standby Mode
                return OK;}),
            testing::Return(OK)));//return Success.

    // Expectations for reboot actions: delay and reset of the STB.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(1);

    // Invoke the function; with TIMEOUT value
    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 13
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus triggers full reboot flow with ResetSTB
 * @details: With PerformPeriodicReboot() to be invoked. which calls sub function to check complete flow
 *           The STB mode it is considered is in STANDBY_MODE by returning error for ENGAPISystemGetSTBOpertingMode
 *           function call.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 **/
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusTimeOutGetSB_OperatingModeErrorTestNegative)
{
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    OPERATING_MODES stbMode = STANDBY_MODE;
    ULONG timeFromBootup = PERIODIC_REBOOT_INTERVAL_CHECK * 100;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    // Expectations for SaveLastViewedPlaybackPosition chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<0>(xconnection),
        testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
        testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)TRUE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_MUTE, info->last_mute_status);//Since Mute was set to True.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);
                EXPECT_EQ(0, info->last_tuned_channel); //Since it is Standby Mode
                return OK;}),
            testing::Return(OK)));//return Success.

    // Expectations for reboot actions: delay and reset of the STB.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(1);

    // Invoke the function; with TIMEOUT value
    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 14
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when NVRAM update fail
 * @details: In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           in such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 *           The STB mode it is considered is in NORMAL_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 **/

TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusStoragePutFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)FALSE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Simulate NVRAM update failure
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(ERROR)));//return ERROR.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 15
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Audio volume, UTC and Mute fails
 * @details: In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR in such
 *           case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 *           The STB mode it is considered is in NORMAL_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetAudioMuteUTCFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 16
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Audio volume, UTC and Mute fails
 * @details: In the SaveLastViewedPlaybackPosition call any of the ENGAPIXt*** API fails the subsequent should not be
 *           called and In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           in such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 *           The STB mode it is considered is in NORMAL_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusSetXTVLastPlaybackPositionFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_ERROR));

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 17
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Audio volume, UTC and Mute fails
 * @details: In the SaveLastViewedPlaybackPosition call any of ENGAPIXt*** api fails subsequent call not to be made
 *           In this case ENGAPIStreamStateGetCurrentDecoderLocator is returning the error.
 *           In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           In such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 *           The STB mode it is considered is in NORMAL_MODE.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderLocatorFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_ERROR));

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,testing::_))
        .Times(0);

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 18
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Play Position fails
 * @details: In the SaveLastViewedPlaybackPosition call if ENGAPIStreamStateGetPlayPosition api fails
 *           In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           subsequent call not to be made.In such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 *           The STB mode it is considered is in NORMAL_MODE.
* @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetPlayPositionFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,testing::_))
        .Times(0);

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 19
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Current Decoder Info returns Live
 * @details: In the SaveLastViewedPlaybackPosition call if ENGAPIStreamStateGetCurrentDecoderInfo api returns Live
 *           In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           In such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderInfoLiveTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;
    XCONNECTION xconnection = 1;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_LIVE),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,testing::_))
        .Times(0);

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 20
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Current Decoder Info fails
 * @details: In the SaveLastViewedPlaybackPosition call if ENGAPIStreamStateGetCurrentDecoderInfo api fails
 *           In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           In such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderInfoFailureTestNegative)
{
    OPERATING_MODES stbMode = NORMAL_MODE;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_ERROR));

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(testing::_, testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,testing::_))
        .Times(0);

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 21
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus aborts reboot chain when Get Engine State returns Live
 * @details: In the SaveLastViewedPlaybackPosition call if SYSTEM_GetEngineState api returns Live
 *           In the SavePeriodicRebootStateInNVRAM path, if any of the GET API fails then it returns ERROR
 *           In such case no delay (OSTimeDly) or reset (APIResetSTB) should be invoked.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusGetEngineStateLiveTestNegative)
{
        OPERATING_MODES stbMode = NORMAL_MODE;
        LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_LIVE));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    /* This should not be called for LIVE STATE */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(testing::_, testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(0);

    /* This should not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,testing::_))
        .Times(0);

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));//SetArgPointee with value not done since error is returned

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(stbMode),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(0, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_TUNED_CHANNEL, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // No reboot actions should occur.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 22
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus handles AUTO_SNOOZE correctly
 * @details: When ENGAPISetPeriodicRebootControlStatus is called with PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE,
 *           it verifies that no reboot actions are triggered. Specifically, it ensures that there are no calls to
 *           STORAGE_API_PutPeriodicRebootInfo, OSTimeDly, or APIResetSTB, indicating that the reboot sequence is
 *           correctly aborted and the system enters an auto-snooze state.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusAutoSnoozeTestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    // Auto snooze
    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE);
}

/**
 * @Test Case Number: 23
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus handles MANUAL_SNOOZE correctly
 * @details: When ENGAPISetPeriodicRebootControlStatus is called with PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE,
 *           it verifies that no reboot actions are triggered. Specifically, it ensures that there are no calls to
 *           STORAGE_API_PutPeriodicRebootInfo, OSTimeDly, or APIResetSTB, indicating that the reboot sequence is
 *           correctly aborted and the system enters a manual-snooze state.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusManualSnoozeTestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    // Manual snooze
    ENGAPISetPeriodicRebootControlStatus(PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE);
}

/**
 * @Test Case Number: 24
 * @brief: Verify ENGAPISetPeriodicRebootControlStatus handles out-of-range input correctly
 * @details: When ENGAPISetPeriodicRebootControlStatus is called with an invalid, out-of-range value (e.g., 99),
 *           it verifies that no reboot actions are triggered. Specifically, it ensures that there are no calls to
 *           STORAGE_API_PutPeriodicRebootInfo, OSTimeDly, or APIResetSTB, indicating that the invalid input is
 *           correctly ignored and the system remains in its current state without initiating a reboot sequence.
 * @param[in]: ack - acknowlegment status from EPG
 * @return: None
 */
TEST_F(AppEnginePeriodicRebootTest, ENGAPISetPeriodicRebootControlStatusOutOffRangeTestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                OSTimeDly(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                APIResetSTB())
        .Times(0);
    // Out of range value
    ENGAPISetPeriodicRebootControlStatus(TEST_PERIODIC_REBOOT_CONTROL_STATUS_OUT_OFF_RANGE);
}


/**
* @Test Case Number: 25
* @brief: Test PeriodicReboot_Handler when time_from_bootup is a multiple of f_periodic_reboot_interval_time
* @details: Verify that when time_from_bootup is a multiple of f_periodic_reboot_interval_time,
*          PeriodicRebootHandling is indirectly tested.
* @param[in]    :  time_from_bootup - time from bootup
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_MultipleOfIntervalTestPositive)
{
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater then min periodic time
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;
    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();

    // Register a callback handler
    AppEnginePeriodicRebootTest::receivedRebootPeriod = PERIODIC_REBOOT_PERIOD_NONE;
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    // Mock APIGetTicksSinceLastKeyPress to return a value greater than inactivity_period in seconds
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIGetTicksSinceLastKeyPress(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)INACTIVITY_PERIOD_IN_TICKS),
            testing::Return(OK)));

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no reimnder active.
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .Times(1)
        .WillOnce(testing::Return(A_EPG));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(testing::_, testing::_, testing::_))
      .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
    EXPECT_EQ(AppEnginePeriodicRebootTest::receivedRebootPeriod, PERIODIC_REBOOT_PERIOD_WARNING);
}

/**
* @Test Case Number: 26
* @brief: Test PeriodicReboot_Handler when time_from_bootup is not a multiple of f_periodic_reboot_interval_time
* @details: Verify that when time_from_bootup is not a multiple of f_periodic_reboot_interval_time,
*          PeriodicRebootHandling is not called.
* @param[in]    :  time_from_bootup - time from bootup
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_NotMultipleOfIntervalTestNegative)
{
    ULONG timeFromBootup = 10; // Not a multiple of PERIODIC_REBOOT_INTERVAL_CHECK (300)

    this->commonPeriodicRebootInit();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(0);
    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
* @Test Case Number: 27
* @brief: Test PeriodicReboot_Handler when IsPeriodicRebootEnabled returns false
* @details: Verify that when IsPeriodicRebootEnabled returns false,
*          PeriodicRebootHandling is not called.
* @param[in]    :  time_from_bootup - time from bootup
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsPeriodicRebootEnabledFalseTestNegative)
{
    ULONG timeFromBootup = PERIODIC_REBOOT_INTERVAL_CHECK * 2; // Multiple of PERIODIC_REBOOT_INTERVAL_CHECK
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_DISABLED;

    // Setup expectations for PeriodicReboot_Init
    this->commonPeriodicRebootInit();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(0);
    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
* @Test Case Number: 28
* @brief: Test PeriodicReboot_Handler when IsMinPeriodicRebootTimeCompleted returns false
* @details: Verify that when IsMinPeriodicRebootTimeCompleted returns false,
*          PeriodicRebootHandling is not called.
* @param[in]    :  time_from_bootup - time from bootup
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsMinPeriodicRebootTimeCompletedFalseTestNegative)
{
    ULONG timeFromBootup = (MINIMUM_REBOOT_TIME_IN_DAYS - 1) * SECONDS_IN_A_DAY; // Less then min periodic time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Setup expectations for PeriodicReboot_Init
    this->commonPeriodicRebootInit();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(0);
    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
* @Test Case Number: 29
* @brief: Test PeriodicReboot_Handler when APPBASE_IsSystemTimeAvailable returns false
* @details: Verify that when APPBASE_IsSystemTimeAvailable returns false,
*          PeriodicRebootHandling is indirectly tested.
*          Also verify that APPBASE_IsBoxWithinOperatingPeriod is not called when APPBASE_IsSystemTimeAvailable returns false.
* @param[in]    :  time_from_bootup - time from bootup
* @return       :  None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsSystemTimeAvailableFalseTestNegative)
{
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater then min periodic time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::SetArgPointee<0>(nvInfo),
        testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 30
 * @brief: Test PeriodicReboot_Handler when IsMaxPeriodicRebootTimeCompleted returns TRUE
 * @details: Verify that when IsMaxPeriodicRebootTimeCompleted returns false,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that f_periodic_reboot_period is set to PERIODIC_REBOOT_PERIOD_WARNING.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsMaxPeriodicRebootTimeCompletedTrueTestPositive) {
    // Set timeFromBootup to be greater than minimun_periodic_reboot_time
    ULONG timeFromBootup = (MINIMUM_REBOOT_TIME_IN_DAYS + THRESHOLD_REBOOT_TIME_IN_DAYS + 1) * SECONDS_IN_A_DAY;
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    // Register a callback handler
    AppEnginePeriodicRebootTest::receivedRebootPeriod = PERIODIC_REBOOT_PERIOD_NONE;
    ENGAPIPeriodicRebootRegisterStatusHandler(testPeriodicRebootStatusCallback);

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no reimnder active.
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
      .Times(1)
      .WillOnce(testing::Return(A_EPG));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(testing::_, testing::_, testing::_))
        .Times(0);
    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
    EXPECT_EQ(AppEnginePeriodicRebootTest::receivedRebootPeriod, PERIODIC_REBOOT_PERIOD_THRESHOLD);
}

/**
 * @Test Case Number: 31
 * @brief: Test PeriodicReboot_Handler when IsBoxWithinRebootWindowPeriod returns false and no conflicts exist
 * @details: Verify that when IsBoxWithinRebootWindowPeriod returns false,
 *           PeriodicRebootHandling is indirectly tested.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsBoxWithinRebootWindowPeriodFalseTestNegative) // Test case to verify PeriodicReboot_Handler when IsBoxWithinRebootWindowPeriod returns false
{
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater then min periodic time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo; // Declare nvInfo

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    // Control the flow to enter the relevant block
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the start and end time
            testing::Invoke([](ULONG start_time, ULONG end_time) {
                EXPECT_EQ(REBOOT_START_TIME * SECONDS_IN_AN_HOUR, start_time);
                EXPECT_EQ(REBOOT_END_TIME * SECONDS_IN_AN_HOUR, end_time);
                return OK;}),
            testing::Return((BOOLEAN)FALSE)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 32
 * @brief: Test PeriodicReboot_Handler when IsBoxInStandbyOperatingMode returns true
 * @details: Verify that when IsBoxInStandbyOperatingMode returns true,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that AttemptPeriodicRebootInStandbyMode is called.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsBoxInStandbyOperatingModeTrueTestPositive) {
    // Set timeFromBootup to be greater than maximum_periodic_reboot_time
    ULONG timeFromBootup = (MINIMUM_REBOOT_TIME_IN_DAYS + THRESHOLD_REBOOT_TIME_IN_DAYS + 1) * SECONDS_IN_A_DAY;
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;
    OPERATING_MODES stbMode = STANDBY_MODE;
    XCONNECTION xconnection = 1;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

#ifndef STB_ZAPPER
#ifdef FEATURE_XTV_TWO_STEP_INIT
        /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            SYSTEM_GetEngineState())
            .Times(2) // for IsRecordingConflictExist() and SaveLastViewedPlaybackPosition()
            .WillRepeatedly(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
           XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
           .Times(1)
           .WillOnce(testing::DoAll(
               testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
               testing::Return(OK)));
#endif /* STB_ZAPPER */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    /* Save playback postion for PVR BOX */
#ifndef STB_ZAPPER
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));
#endif /* STB_ZAPPER */

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)FALSE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_tuned_channel);
                return OK;}),
            testing::Return(OK)));//return OK.

    // Expectations for reboot actions: delay and reset of the STB.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(1);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}


/**
 * @Test Case Number: 33
 * @brief: Test PeriodicReboot_Handler when StoragePutInfoFailsTestNegative fails
 * @details: Verify that when IsBoxInStandbyOperatingMode returns true,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that AttemptPeriodicRebootInStandbyMode is called.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_StoragePutInfoFailsTestNegative) {
    // Set timeFromBootup to be greater than maximum_periodic_reboot_time
    ULONG timeFromBootup = (MINIMUM_REBOOT_TIME_IN_DAYS + THRESHOLD_REBOOT_TIME_IN_DAYS + 1) * SECONDS_IN_A_DAY;
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;
    OPERATING_MODES stbMode = STANDBY_MODE;
    XCONNECTION xconnection = 1;
    LONG lastViewedPosition = TEST_LAST_VIEWED_POSITION;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

#ifndef STB_ZAPPER
#ifdef FEATURE_XTV_TWO_STEP_INIT
        /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            SYSTEM_GetEngineState())
            .Times(2) // for IsRecordingConflictExist() and SaveLastViewedPlaybackPosition()
            .WillRepeatedly(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
           XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
           .Times(1)
           .WillOnce(testing::DoAll(
               testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
               testing::Return(OK)));
#endif /* STB_ZAPPER */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_REBOOT_TIME),
            testing::Return(OK)));

    /* Save playback postion for PVR BOX */
#ifndef STB_ZAPPER
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderInfo(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(xconnection),
            testing::SetArgPointee<1>(STREAM_TYPE_PLAYBACK),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetPlayPosition(xconnection, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(lastViewedPosition),
            testing::Return(XSTATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStreamStateGetCurrentDecoderLocator(testing::_))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIXtvEimSetXTVLastPlaybackPosition(testing::_,lastViewedPosition))
        .Times(1)
        .WillOnce(testing::Return(XSTATUS_OK));
#endif /* STB_ZAPPER */

    // Expectations for SavePeriodicRebootStateInNVRAM chain
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((BOOLEAN)FALSE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetAudioVolume(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_LAST_AUDIO_OUTPUT_LEVEL),
            testing::Return(OK)));

    // Consider NVRAM update Success
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_PutPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            // Verify the reboot reason is Automatic
            testing::Invoke([](STORAGE_PERIODIC_REBOOT_INFO *info) {
                EXPECT_EQ(PERIODIC_REBOOT_REASON_AUTOMATIC, info->reboot_reason);
                EXPECT_EQ(PERIODIC_REBOOT_STATUS_UNMUTE, info->last_mute_status);//Since Mute was set to false.
                EXPECT_EQ(TEST_LAST_AUDIO_OUTPUT_LEVEL, info->last_audio_output_level);//Since value not set through GET so it is 0
                EXPECT_EQ(TEST_LAST_REBOOT_TIME, info->last_reboot_time);//Since value not set through GET so it is 0
                EXPECT_EQ(0, info->last_tuned_channel);
                return OK;}),
            testing::Return(ERROR)));//return OK.

    // Expectations for reboot actions: delay and reset of the STB.
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        OSTimeDly(PERIODIC_REBOOT_TIME_DLY))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIResetSTB())
        .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 34
 * @brief: Test PeriodicReboot_Handler when IsBoxInactive returns false
 * @details: Verify that when IsBoxInactive returns false,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that AttemptPeriodicRebootInNormalMode is not called.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsBoxInactiveFalseTestNegative) {
    // Set timeFromBootup to be greater than minimun_periodic_reboot_time
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater then min periodic time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    // Mock APIGetTicksSinceLastKeyPress to return a value less than inactivity_period in seconds
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIGetTicksSinceLastKeyPress(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)INACTIVITY_PERIOD_IN_TICKS -1),
            testing::Return(OK)));

    // Mock XTVEIM_GetCurrentXTVEventInfo to not be called
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
           XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
           .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 35
 * @brief: Test PeriodicReboot_Handler when IsReminderConflictExist returns true and no conflicts exist
 * @details: Verify that when IsConflictExist returns true,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that NotifyPeriodicReboot is not called.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsReminderConflictExistTrueTestNegative) {
    // Set timeFromBootup to be greater than minimun_periodic_reboot_time
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater then min periodic time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    // Mock APIGetTicksSinceLastKeyPress to return a value greater than inactivity_period in seconds
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIGetTicksSinceLastKeyPress(testing::_))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)INACTIVITY_PERIOD_IN_TICKS),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
           XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
           .Times(1)
           .WillOnce(testing::DoAll(
               testing::SetArgPointee<1>((BOOLEAN)TRUE),//To return  active reminder_conflict.
               testing::SetArgPointee<2>(REMINDER_TIME_TO_START),
               testing::Return(OK)));

    // Mock ENGAPIStorageGetBookedProgramAlertTime to not be called
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStorageGetBookedProgramAlertTime(testing::_))
      .Times(1)
      .WillOnce(testing::DoAll(
           testing::SetArgPointee<0>(REMINDER_ALERT_TIME),
           testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 36
 * @brief: Test PeriodicReboot_Handler when IsRecordingConflictExist returns true and no conflicts exist
 * @details: Verify that when IsRecordingConflictExist returns true,
 *           PeriodicRebootHandling is indirectly tested.
 *           Also verify that NotifyPeriodicReboot is not called.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_IsRecordingConflictExistTrueTestNegative) {
    // Set timeFromBootup to be greater than minimun_periodic_reboot_time
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY;
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    // Mock APIGetTicksSinceLastKeyPress to return a value greater than inactivity_period in seconds
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APIGetTicksSinceLastKeyPress(testing::_))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)INACTIVITY_PERIOD_IN_TICKS),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
       XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
       .Times(2)
       .WillOnce(testing::DoAll(
           testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no reimnder active.
           testing::Return(OK)))
       .WillOnce(testing::DoAll(
           testing::SetArgPointee<1>((BOOLEAN)TRUE),//To return active recording_conflict.
           testing::Return(OK)));

#ifdef FEATURE_XTV_TWO_STEP_INIT
        /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            SYSTEM_GetEngineState())
            .Times(1)
            .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    // Mock ENGAPIStatesGetApplicationType to not be called
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .Times(0);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
 * @Test Case Number: 37
 * @brief: Test PeriodicReboot_Handler when ENGAPIStatesGetApplicationType returns A_ITV
 * @details: Verify that when ENGAPIStatesGetApplicationType returns A_ITV,
 *           PeriodicRebootHandling will send notification to ITV.
 *           Also verify that f_periodic_reboot_period is set to PERIODIC_REBOOT_PERIOD_WARNING.
 * @param[in]    :  time_from_bootup - time from bootup
 * @return       :  None
 **/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_Handler_NotifyPeriodicRebootToItvTestPositive) {
    // Set timeFromBootup to be greater than minimun_periodic_reboot_time
    ULONG timeFromBootup = (MINIMUM_REBOOT_TIME_IN_DAYS + THRESHOLD_REBOOT_TIME_IN_DAYS + 1) * SECONDS_IN_A_DAY;
    PERIODIC_REBOOT_SETTINGS settings = {0};
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Initialize the static global variables
    this->commonPeriodicRebootInit();//this function will call PeriodicReboot_Init()

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

#ifdef FEATURE_XTV_TWO_STEP_INIT
    /* Return current Engine state ENGINE_SYSTEM_STATE_PVR*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        SYSTEM_GetEngineState())
        .Times(1)
        .WillOnce(testing::Return(ENGINE_SYSTEM_STATE_PVR));
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        XTVEIM_GetCurrentXTVEventInfo(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no reimnder active.
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((BOOLEAN)FALSE),//To return no active recording_conflict.
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
      .Times(1)
      .WillOnce(testing::Return(A_ITV));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(testing::_, testing::_, testing::_))
        .Times(1);

    // The function under test is invoked
    PeriodicReboot_Handler(timeFromBootup);
}

/**
* @Test Case Number: 38
* @brief: Test PeriodicReboot_HandleStandbyMode when STB enters standby mode
* @details: Verify that when STB enters standby mode, the current UTC time is captured.
* @param[in]: new_opr_mode - STANDBY_MODE
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_HandleStandbyMode_EnterStandbyTestPositive)
{
    OPERATING_MODES newOprMode = STANDBY_MODE;
    ULONG currentAnsiTime = TEST_LAST_REBOOT_TIME;
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_DISABLED;

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(currentAnsiTime),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_GetTimeFromBootup())
        .Times(1)
        .WillOnce(testing::Return(0));

    // Setup expectations for functions called within PeriodicRebootHandling
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
    STORAGE_API_GetPeriodicRebootInfo(testing::_))
    .Times(1)
    .WillOnce(testing::DoAll(
       testing::SetArgPointee<0>(nvInfo),
       testing::Return(OK)));

    // Call the function under test
    PeriodicReboot_HandleStandbyMode(newOprMode);
}

/**
* @Test Case Number: 39
* @brief: Test PeriodicReboot_HandleStandbyMode when STB enters standby mode and getting UTC time fails
* @details: Verify that when ENGAPIAppBaseGetCurrentUTCTimeAsLong returns an error, the function handles it correctly.
* @param[in]: new_opr_mode - STANDBY_MODE
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_HandleStandbyMode_EnterStandbyGetUtcFailsTestNegative)
{
    OPERATING_MODES newOprMode = STANDBY_MODE;

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(0);

    // Call the function under test
    PeriodicReboot_HandleStandbyMode(newOprMode);
}

/**
* @Test Case Number: 40
* @brief: Test PeriodicReboot_HandleStandbyMode when STB enters normal mode and reboot timer is not available
* @details: Verify that when STB enters normal mode, the standby inactivity timer is cleared.
* @param[in]: new_opr_mode - NORMAL_MODE
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_HandleStandbyMode_EnterNormalModeTimerNotRunningTestPositive)
{
    OPERATING_MODES newOprMode = NORMAL_MODE;

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    // Call the function under test
    PeriodicReboot_HandleStandbyMode(newOprMode);
}

/**
* @Test Case Number: 41
* @brief: Test PeriodicReboot_HandleStandbyMode when STB enters normal mode and timer is running
* @details: Verify that when STB enters normal mode and the standby inactivity timer is running, the timer is cleared and the running status is reset.
* @param[in]: new_opr_mode - NORMAL_MODE
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_HandleStandbyMode_EnterNormalModeTimerRunningTestPositive)
{
    OPERATING_MODES newOprMode = NORMAL_MODE;
    ULONG timeFromBootup = TIME_FROM_BOOTUP_IN_DAYS * SECONDS_IN_A_DAY; // Greater than minimum reboot time
    STORAGE_PERIODIC_REBOOT_INFO nvInfo;

    memset(&nvInfo, 0, sizeof(STORAGE_PERIODIC_REBOOT_INFO));
    nvInfo.reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    nvInfo.feature_status = PERIODIC_REBOOT_STATUS_ENABLED;

    // Call PeriodicReboot_Handler to setup the f_standby_inactivity_reboot_timer_running timer
    // Initialize the static global variables
    this->commonPeriodicRebootInit();

    // Mock STORAGE_API_GetPeriodicRebootInfo to return feature enabled
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvInfo),
            testing::Return(OK)));

    // Mock APPBASE_IsSystemTimeAvailable to return TRUE
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsSystemTimeAvailable())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    // Mock APPBASE_IsBoxWithinOperatingPeriod to return TRUE
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)TRUE));

    // Mock ENGAPISystemGetSTBOpertingMode to return STANDBY_MODE
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

    // Mock ENGAPIAppBaseGetCurrentUTCTimeAsLong to return a time indicating STB has been in standby for longer than STANDBY_INACTIVITY_TIME
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_STANDBY_INACTIVITY_TIME - 1),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    PeriodicReboot_Handler(timeFromBootup);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(1);

    // Call the function under test
    PeriodicReboot_HandleStandbyMode(newOprMode);

}

/**
* @Test Case Number: 42
* @brief: Test PeriodicReboot_HandleStandbyMode when STB operating mode is invalid
* @details: Verify that when STB operating mode is invalid, no action is taken.
* @param[in]: new_opr_mode - INVALID_MODE
* @return: None
**/
TEST_F(AppEnginePeriodicRebootTest, periodicReboot_HandleStandbyMode_InvalidModeTestNegative)
{
    OPERATING_MODES newOprMode = SHUTDOWN_MODE; // Invalid mode

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    // Call the function under test
    PeriodicReboot_HandleStandbyMode(newOprMode);
}

void AppEnginePeriodicRebootTest::commonPeriodicRebootInit(void)
{
    // Common setup for PeriodicReboot_Handler test cases
    PERIODIC_REBOOT_SETTINGS settings = {0};

    // Set minimun_periodic_reboot_time and threshold_reboot_time in days
    settings.minimun_periodic_reboot_time = MINIMUM_REBOOT_TIME_IN_DAYS; // 3 days
    settings.threshold_reboot_time = THRESHOLD_REBOOT_TIME_IN_DAYS;       // 2 days
    settings.inactivity_period = INACTIVITY_PERIOD_IN_HOURS; // 2 hours
    settings.periodic_reboot_start_time = REBOOT_START_TIME;
    settings.periodic_reboot_end_time = REBOOT_END_TIME;

    // Setup expectations for PeriodicReboot_Init
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), CLIENT_GetDefaultPeriodicRebootSettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(settings), testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(REBOOT_START_TIME))
        .Times(1)
        .WillOnce(testing::Return(3600));  // 1 hour = 3600 seconds

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_ConvertHoursToSeconds(REBOOT_END_TIME))
        .Times(1)
        .WillOnce(testing::Return(18000)); // 5 hours = 18000 seconds

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        STORAGE_API_GetPeriodicRebootInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Initialize the static global variables
    PeriodicReboot_Init();
}

// Test callback function to register with ENGAPIPeriodicRebootRegisterStatusHandler
static void testPeriodicRebootStatusCallback(PERIODIC_REBOOT_PERIOD reboot_period)
{
    //Necessary Counter to be added once Test case with callback is expected.
    AppEnginePeriodicRebootTest::receivedRebootPeriod = reboot_period;
}

static void secondTestPeriodicRebootStatusCallback(PERIODIC_REBOOT_PERIOD reboot_period)
{
    //Necessary Counter to be added once Test case with callback is expected.
}
