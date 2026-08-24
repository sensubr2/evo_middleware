/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "systemTest.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Return;
using ::testing::SetArgPointee;

ULONG AppEngineSystemTest::s_callback_count = 0;
ULONG AppEngineSystemTest::s_last_listener_type = 0xFFFFFFFF;
ULONG AppEngineSystemTest::s_last_event = 0xFFFFFFFF;

AppEngineSystemMultiMock::AppEngineSystemMultiMock()
    : Core_4_0CommonMock(),
      storage_utilCommonMock(),
      AppEngineCommonMock()
{
}

AppEngineSystemMultiMock::~AppEngineSystemMultiMock() = default;

void AppEngineSystemTest::SetUp()
{
    s_callback_count = 0;
    s_last_listener_type = 0xFFFFFFFF;
    s_last_event = 0xFFFFFFFF;
    ENGAPISystemRegisterHDMIEventHandler(NULL);
}

void AppEngineSystemTest::TearDown()
{
    ENGAPISystemRegisterHDMIEventHandler(NULL);
}

Core_4_0CommonMock &AppEngineSystemTest::GetCoreMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

storage_utilCommonMock &AppEngineSystemTest::GetStorageMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

STATUS AppEngineSystemTest::CaptureHdmiEvent(ULONG listener_type, ULONG event)
{
    ++s_callback_count;
    s_last_listener_type = listener_type;
    s_last_event = event;
    return OK;
}

/**
 * @Test Case Number: 1
 * @brief Negative - HDMI disconnect in standby with CEC enabled suppresses EPG notification.
 * @details Verify that SYSTEM_HDMIEventHandler disables the HDMI AV output port
 *          but does not notify the registered HDMI listener when all of the
 *          following are true:
 *            - hotplug payload reports HDMI disconnect
 *            - HDMI CEC is enabled in storage settings
 *            - the STB operating mode is STANDBY_MODE
 *          This covers the wake-from-standby regression path where the
 *          resolution-change OSD must not be queued.
 * @param[in]  : EV_HDMI_DVI_HOTPLUG with HDMI_AV_PORT disconnect payload
 * @return     : STATUS OK, no registered HDMI callback invocation
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_HDMIEventHandler_DisconnectedInStandbyWithCecEnabled_SuppressesNotification_TestNegative)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { TRUE, FALSE };
    OPERATING_MODES stb_mode = STANDBY_MODE;
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(0u, s_callback_count);
}

/**
 * @Test Case Number: 2
 * @brief Positive - HDMI disconnect with CEC disabled notifies the EPG listener.
 * @details Verify that SYSTEM_HDMIEventHandler follows the normal disconnect
 *          notification path when HDMI CEC is disabled. The handler should:
 *            - read the CEC settings
 *            - skip the standby-mode query because CEC is disabled
 *            - disable the HDMI AV output port
 *            - notify the registered HDMI listener with the disconnect event
 * @param[in]  : EV_HDMI_DVI_HOTPLUG with HDMI_AV_PORT disconnect payload
 * @return     : STATUS OK, registered HDMI callback invoked once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_HDMIEventHandler_DisconnectedWithCecDisabled_NotifiesEpg_TestPositive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { FALSE, FALSE };
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(1u, s_callback_count);
    EXPECT_EQ(static_cast<ULONG>(LISTENR_TYPE_HDMI), s_last_listener_type);
    EXPECT_EQ(static_cast<ULONG>(HDMI_DVI_HOTPLUG_DISCONNECTED), s_last_event);
}

/**
 * @Test Case Number: 3
 * @brief Positive - HDMI disconnect with CEC enabled in normal mode notifies the EPG listener.
 * @details Verify that SYSTEM_HDMIEventHandler keeps the normal disconnect
 *          notification path when HDMI CEC is enabled but the STB is in
 *          NORMAL_MODE. The handler should:
 *            - read the CEC settings
 *            - read the operating mode
 *            - disable the HDMI AV output port
 *            - notify the registered HDMI listener with the disconnect event
 * @param[in]  : EV_HDMI_DVI_HOTPLUG with HDMI_AV_PORT disconnect payload
 * @return     : STATUS OK, registered HDMI callback invoked once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_HDMIEventHandler_DisconnectedInNormalModeWithCecEnabled_NotifiesEpg_TestPositive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { TRUE, FALSE };
    OPERATING_MODES stb_mode = NORMAL_MODE;
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(1u, s_callback_count);
    EXPECT_EQ(static_cast<ULONG>(LISTENR_TYPE_HDMI), s_last_listener_type);
    EXPECT_EQ(static_cast<ULONG>(HDMI_DVI_HOTPLUG_DISCONNECTED), s_last_event);
}

/**
 * @Test Case Number: 4
 * @brief Positive - HDMI disconnect notifies the EPG listener when CEC settings read fails.
 * @details Verify that SYSTEM_HDMIEventHandler preserves the existing disconnect
 *          notification path if ENGAPIStorageGetHDMICECSettings fails. The
 *          handler should short-circuit the standby check by:
 *            - attempting to read the CEC settings
 *            - skipping the operating-mode query because the settings read failed
 *            - disabling the HDMI AV output port
 *            - notifying the registered HDMI listener with the disconnect event
 * @param[in]  : EV_HDMI_DVI_HOTPLUG with HDMI_AV_PORT disconnect payload
 * @return     : STATUS OK, registered HDMI callback invoked once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_HDMIEventHandler_DisconnectedWhenCecSettingsReadFails_NotifiesEpg_TestPositive)
{
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(1u, s_callback_count);
    EXPECT_EQ(static_cast<ULONG>(LISTENR_TYPE_HDMI), s_last_listener_type);
    EXPECT_EQ(static_cast<ULONG>(HDMI_DVI_HOTPLUG_DISCONNECTED), s_last_event);
}

/**
 * @Test Case Number: 5
 * @brief Positive - HDMI disconnect notifies the EPG listener when operating-mode read fails.
 * @details Verify that SYSTEM_HDMIEventHandler preserves the existing disconnect
 *          notification path if ENGAPISystemGetSTBOpertingMode fails after CEC
 *          has been confirmed as enabled. The handler should:
 *            - read the CEC settings
 *            - attempt to read the operating mode
 *            - disable the HDMI AV output port
 *            - notify the registered HDMI listener with the disconnect event
 * @param[in]  : EV_HDMI_DVI_HOTPLUG with HDMI_AV_PORT disconnect payload
 * @return     : STATUS OK, registered HDMI callback invoked once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_HDMIEventHandler_DisconnectedWhenOperatingModeReadFails_NotifiesEpg_TestPositive)
{
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { TRUE, FALSE };
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(1u, s_callback_count);
    EXPECT_EQ(static_cast<ULONG>(LISTENR_TYPE_HDMI), s_last_listener_type);
    EXPECT_EQ(static_cast<ULONG>(HDMI_DVI_HOTPLUG_DISCONNECTED), s_last_event);
}
