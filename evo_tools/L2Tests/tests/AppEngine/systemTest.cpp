/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "systemTest.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::SetArgPointee;

static const UBYTE g_enabled_fp_monitor_nit[] = { 0x05U, 0x01U, 0x0FU, 0x05U, 0x0AU };
static const UBYTE g_disabled_fp_monitor_nit[] = { 0x02U, 0x00U };

ULONG AppEngineSystemTest::s_callback_count = 0;
ULONG AppEngineSystemTest::s_last_listener_type = 0xFFFFFFFF;
ULONG AppEngineSystemTest::s_last_event = 0xFFFFFFFF;

AppEngineSystemMultiMock::AppEngineSystemMultiMock()
    : Core_4_0CommonMock(),
    AppEngineClientdefMock(),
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
#ifdef ENABLE_FP_MONITORING
    ENGAPIRegisterFPMonitorSanctionOSDHandler(NULL);
#endif

    ON_CALL(GetCoreMock(), APIMalloc(_))
        .WillByDefault([](size_t size) { return malloc(size); });
    ON_CALL(GetCoreMock(), APIFree(_))
        .WillByDefault([](void *ptr) { free(ptr); });
    ON_CALL(GetCoreMock(), APISetTimerCallback(_, _, _, _))
        .WillByDefault([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *timer_id) {
            if (timer_id != NULL)
            {
                *timer_id = 42UL;
            }
            return OK;
        });
    ON_CALL(GetCoreMock(), APIClearTimerCallback(_))
        .WillByDefault(Return(OK));
    ON_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .WillByDefault([](OPERATING_MODES *mode) {
            if (mode != NULL)
            {
                *mode = NORMAL_MODE;
            }
            return OK;
        });
}

void AppEngineSystemTest::TearDown()
{
    ENGAPISystemRegisterHDMIEventHandler(NULL);
#ifdef ENABLE_FP_MONITORING
    ENGAPIRegisterFPMonitorSanctionOSDHandler(NULL);
    FPMONITOR_StopTimer();
    SetUpFPMonitorMocks(g_disabled_fp_monitor_nit, sizeof(g_disabled_fp_monitor_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL);
    ENGAPIFPMonitorClearSanctionState();
#endif
}

Core_4_0CommonMock &AppEngineSystemTest::GetCoreMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

storage_utilCommonMock &AppEngineSystemTest::GetStorageMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

core_4_0Client_cfgMock &AppEngineSystemTest::GetClientCfgMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

AppEngineClientdefMock &AppEngineSystemTest::GetClientdefMock()
{
    return GetInstance<AppEngineSystemMultiMock>();
}

#ifdef ENABLE_FP_MONITORING
void AppEngineSystemTest::SetUpFPMonitorMocks(const UBYTE *nit_data, size_t nit_size)
{
    static ULONG ca_exemption_list[] = {
        APP_CA_MSG_INSERT_CARD,
        APP_CA_MSG_CARD_INVALID,
        APP_CA_MSG_SERVICE_BLOCKED,
        APP_CA_MSG_CARD_NOT_AUTHORISED,
        APP_CA_MSG_SECURITY_PROBLEM,
        APP_CA_MSG_WRONG_VIEWING_CARD,
        APP_CA_MSG_WRONG_CARD_TYPE
    };
    const UBYTE *captured_data = nit_data;
    size_t captured_size = nit_size;

    ON_CALL(GetClientCfgMock(),
            CLIENT_GetLinkageTypePerFeature(_, _, _))
        .WillByDefault([](TABLE_TYPE_LINKAGE_DESC,
                          LINKAGE_DESC_DATA linkage_data,
                          UBYTE *linkage_type) -> STATUS {
            if (linkage_type != NULL)
            {
                *linkage_type =
                    (linkage_data == LINKAGE_DESC_DATA_FP_MONITOR) ? 0xBEU : 0xFFU;
            }
            return OK;
        });
    ON_CALL(GetClientCfgMock(),
            CLIENT_GetFPMonitorCAOSDExemptionList(_, _))
        .WillByDefault([](ULONG **ca_msg_list, UBYTE *list_size) -> STATUS {
            if (ca_msg_list != NULL && list_size != NULL)
            {
                *ca_msg_list = ca_exemption_list;
                *list_size = sizeof(ca_exemption_list) / sizeof(ca_exemption_list[0]);
            }
            return OK;
        });
    ON_CALL(GetStorageMock(), STORAGE_API_GetGeneralSettings(_))
        .WillByDefault([](_NVRAM_GENERAL_SETTINGS *settings) -> STATUS {
            if (settings != NULL)
            {
                settings->region_id = 1U;
            }
            return OK;
        });
    ON_CALL(GetClientCfgMock(), CLIENT_GetPrimaryBroadcasterNetworkId())
        .WillByDefault(Return((USHORT)1U));
    ON_CALL(GetCoreMock(),
            APIGetNITLinkageDescriptor(_, _, _, _, _))
        .WillByDefault([captured_data, captured_size](USHORT,
                                                      UBYTE,
                                                      UBYTE *buffer,
                                                      USHORT *length,
                                                      SERVICE_REF *) -> STATUS {
            if (buffer != NULL && length != NULL)
            {
                (void)memcpy(buffer, captured_data, captured_size);
                *length = (USHORT)captured_size;
            }
            return OK;
        });
}

void AppEngineSystemTest::ApplySanctionState()
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};
    TIMER_NODE *mtr_timer_node = NULL;
    TIMER_NODE *tt_timer_node = NULL;

    ENGAPIRegisterFPMonitorSanctionOSDHandler([](UBYTE) -> STATUS {
        return OK;
    });

    EXPECT_CALL(GetCoreMock(), APIMalloc(sizeof(TIMER_NODE)))
        .Times(1)
        .WillOnce(Invoke([&mtr_timer_node](size_t size) -> void * {
            mtr_timer_node = (TIMER_NODE *)malloc(size);
            return mtr_timer_node;
        }));

    SetUpFPMonitorMocks(g_enabled_fp_monitor_nit, sizeof(g_enabled_fp_monitor_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    ASSERT_EQ(OK, status);
    ASSERT_NE(nullptr, mtr_timer_node);
    ASSERT_NE(nullptr, mtr_timer_node->timer_proc);

    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());

    EXPECT_CALL(GetCoreMock(), APIMalloc(sizeof(TIMER_NODE)))
        .Times(1)
        .WillOnce(Invoke([&tt_timer_node](size_t size) -> void * {
            tt_timer_node = (TIMER_NODE *)malloc(size);
            return tt_timer_node;
        }));

    AP_EV_TIMER_PAYLOAD mtr_payload = {
        mtr_timer_node->timer_id, mtr_timer_node->user_data
    };
    ASSERT_EQ(OK, TIMERUTIL_Handler(AP_EV_MISC_TIMER_EXPIRED, &mtr_payload));
    ASSERT_NE(nullptr, tt_timer_node);
    ASSERT_NE(nullptr, tt_timer_node->timer_proc);

    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());

    AP_EV_TIMER_PAYLOAD tt_payload = {
        tt_timer_node->timer_id, tt_timer_node->user_data
    };
    ASSERT_EQ(OK, TIMERUTIL_Handler(AP_EV_MISC_TIMER_EXPIRED, &tt_payload));

    EXPECT_EQ((BOOLEAN)TRUE, ENGAPIFPMonitorIsSanctionApplied());
}

void AppEngineSystemTest::ClearSanctionState()
{
    ApplySanctionState();

    EXPECT_CALL(GetCoreMock(), APISetTimerCallback(_, _, _, _))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *timer_id) {
            if (timer_id != NULL)
            {
                *timer_id = 2UL;
            }
            return OK;
        });

    ENGAPIFPMonitorClearSanctionState();

    EXPECT_EQ((BOOLEAN)FALSE, ENGAPIFPMonitorIsSanctionApplied());
}

void AppEngineSystemTest::ExpectMuteToggleFlow(BOOLEAN initially_muted)
{
    EXPECT_CALL(GetCoreMock(), APIGetMuteStatus(_))
        .Times(3)
        .WillOnce(DoAll(SetArgPointee<0>(initially_muted), Return(OK)))
        .WillOnce(DoAll(SetArgPointee<0>(initially_muted), Return(OK)))
        .WillOnce(DoAll(SetArgPointee<0>(initially_muted ? (BOOLEAN)FALSE : (BOOLEAN)TRUE), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APISetMuteStatus(initially_muted ? (BOOLEAN)FALSE : (BOOLEAN)TRUE))
        .Times(1)
        .WillOnce(Return(OK));
}

void AppEngineSystemTest::ExpectVolumeChangeFlow(APP_KEY_STATE key_state, BYTE current_level)
{
    const BYTE min_level = 0;
    const BYTE max_level = 100;
    const LONG step_value = (100 * (max_level - min_level)) / CLIENT_AUDIO_STEP_COUNT;
    const LONG current_step_count = ((100 * (current_level - min_level)) + 50) / step_value;
    const LONG next_step_count = (key_state == APP_KEY_UP)
        ? (current_step_count + 1)
        : (current_step_count - 1);
    const BYTE expected_level = (BYTE)((((next_step_count * step_value) + 50) / 100) + min_level);
    const BOOLEAN balance = (BOOLEAN)FALSE;

    EXPECT_CALL(GetCoreMock(), APIGetVolume(_, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(current_level),
                        SetArgPointee<1>(current_level),
                        Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIEnquireAudioLimits(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(min_level),
                        SetArgPointee<1>(max_level),
                        SetArgPointee<2>(balance),
                        Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetMuteStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>((BOOLEAN)FALSE), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APISetMuteStatus(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetVolume(expected_level, expected_level))
        .Times(1)
        .WillOnce(Return(OK));
}
#endif /* ENABLE_FP_MONITORING */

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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    OPERATING_MODES stb_mode = STANDBY_MODE;
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, (BOOLEAN)FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, (BOOLEAN)FALSE))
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { (BOOLEAN)FALSE, (BOOLEAN)FALSE };
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, (BOOLEAN)FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, (BOOLEAN)FALSE))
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    OPERATING_MODES stb_mode = NORMAL_MODE;
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, (BOOLEAN)FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, (BOOLEAN)FALSE))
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
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, (BOOLEAN)FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, (BOOLEAN)FALSE))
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
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = { (BOOLEAN)TRUE, (BOOLEAN)FALSE };
    PL_HDMI_DVI_HOTPLUG hotplug = { HDMI_AV_PORT, (BOOLEAN)FALSE };

    EXPECT_CALL(GetStorageMock(), STORAGE_API_GetHDMICECSettings(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cec_settings), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIEnableAVOutputPort(HDMI_AV_PORT, (BOOLEAN)FALSE))
        .Times(1)
        .WillOnce(Return(OK));

    ENGAPISystemRegisterHDMIEventHandler(&AppEngineSystemTest::CaptureHdmiEvent);

    EXPECT_EQ(OK, SYSTEM_HDMIEventHandler(EV_HDMI_DVI_HOTPLUG, &hotplug));
    EXPECT_EQ(1u, s_callback_count);
    EXPECT_EQ(static_cast<ULONG>(LISTENR_TYPE_HDMI), s_last_listener_type);
    EXPECT_EQ(static_cast<ULONG>(HDMI_DVI_HOTPLUG_DISCONNECTED), s_last_event);
}

#ifdef ENABLE_FP_MONITORING
/**
 * @Test Case Number: 6
 * @brief Positive - Mute key in normal mode triggers volume mute.
 * @details Verify that SYSTEM_KeyHandler reads the operating mode and calls
 *          STORAGE_VolumeMute when EV_IR_KEY_MUTE is received in NORMAL_MODE
 *          with no active FP-monitor sanction.
 * @param[in]  : EV_IR_KEY_MUTE
 * @return     : STATUS OK, mute action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_MuteInNormalMode_CallsVolumeMute_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectMuteToggleFlow((BOOLEAN)FALSE);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_MUTE, NULL));
}

/**
 * @Test Case Number: 7
 * @brief Positive - Mute key after sanction clear restores normal mute behaviour.
 * @details Verify that SYSTEM_KeyHandler resumes the normal mute path after the
 *          real FP-monitor sanction state has been applied and then cleared via
 *          ENGAPIFPMonitorClearSanctionState.
 * @param[in]  : EV_IR_KEY_MUTE after sanction-cleared state setup
 * @return     : STATUS OK, mute action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_MuteWithSanctionCleared_CallsVolumeMute_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ClearSanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectMuteToggleFlow((BOOLEAN)FALSE);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_MUTE, NULL));
}

/**
 * @Test Case Number: 8
 * @brief Positive - Mute key in standby suppresses volume mute.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeMute when EV_IR_KEY_MUTE is received while the box is
 *          in STANDBY_MODE.
 * @param[in]  : EV_IR_KEY_MUTE in standby mode
 * @return     : STATUS OK, mute action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_MuteInStandbyMode_SuppressesVolumeMute_TestPositive)
{
    OPERATING_MODES mode = STANDBY_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetMuteStatus(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetMuteStatus(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_MUTE, NULL));
}

/**
 * @Test Case Number: 9
 * @brief Positive - Mute key with sanction applied is suppressed.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeMute when the real FP-monitor flow has set the
 *          sanction-applied state and EV_IR_KEY_MUTE is received in NORMAL_MODE.
 * @param[in]  : EV_IR_KEY_MUTE with sanction-applied state setup
 * @return     : STATUS OK, mute action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_MuteWithSanctionApplied_SuppressesVolumeMute_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ApplySanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetMuteStatus(_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetMuteStatus(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_MUTE, NULL));
}

/**
 * @Test Case Number: 10
 * @brief Positive - Volume-up key in normal mode increments volume.
 * @details Verify that SYSTEM_KeyHandler reads the operating mode and calls
 *          STORAGE_VolumeChange(APP_KEY_UP) when EV_IR_KEY_VOLUME_UP is
 *          received in NORMAL_MODE with no active sanction.
 * @param[in]  : EV_IR_KEY_VOLUME_UP
 * @return     : STATUS OK, volume-up action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeUpInNormalMode_CallsVolumeChangeUp_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectVolumeChangeFlow(APP_KEY_UP, 10);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_UP, NULL));
}

/**
 * @Test Case Number: 11
 * @brief Positive - Volume-up key after sanction clear restores normal handling.
 * @details Verify that SYSTEM_KeyHandler resumes the normal volume-up path
 *          after the sanction state has been cleared through the real
 *          FP-monitor clear-sanction flow.
 * @param[in]  : EV_IR_KEY_VOLUME_UP after sanction-cleared state setup
 * @return     : STATUS OK, volume-up action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeUpWithSanctionCleared_CallsVolumeChangeUp_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ClearSanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectVolumeChangeFlow(APP_KEY_UP, 10);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_UP, NULL));
}

/**
 * @Test Case Number: 12
 * @brief Positive - Volume-up key in standby is suppressed.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeChange when EV_IR_KEY_VOLUME_UP is received while the
 *          operating mode is STANDBY_MODE.
 * @param[in]  : EV_IR_KEY_VOLUME_UP in standby mode
 * @return     : STATUS OK, volume-up action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeUpInStandbyMode_SuppressesVolumeChange_TestPositive)
{
    OPERATING_MODES mode = STANDBY_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetClientdefMock(), CLIENT_GetAudioStepCount(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_UP, NULL));
}

/**
 * @Test Case Number: 13
 * @brief Positive - Volume-up key with sanction applied is suppressed.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeChange when the real FP-monitor flow has applied a
 *          sanction and EV_IR_KEY_VOLUME_UP is received in NORMAL_MODE.
 * @param[in]  : EV_IR_KEY_VOLUME_UP with sanction-applied state setup
 * @return     : STATUS OK, volume-up action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeUpWithSanctionApplied_SuppressesVolumeChange_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ApplySanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetClientdefMock(), CLIENT_GetAudioStepCount(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_UP, NULL));
}

/**
 * @Test Case Number: 14
 * @brief Positive - Volume-down key in normal mode decrements volume.
 * @details Verify that SYSTEM_KeyHandler reads the operating mode and calls
 *          STORAGE_VolumeChange(APP_KEY_DOWN) when EV_IR_KEY_VOLUME_DN is
 *          received in NORMAL_MODE with no active sanction.
 * @param[in]  : EV_IR_KEY_VOLUME_DN
 * @return     : STATUS OK, volume-down action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeDownInNormalMode_CallsVolumeChangeDown_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectVolumeChangeFlow(APP_KEY_DOWN, 10);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_DN, NULL));
}

/**
 * @Test Case Number: 15
 * @brief Positive - Volume-down key after sanction clear restores normal handling.
 * @details Verify that SYSTEM_KeyHandler resumes the normal volume-down path
 *          after the sanction state has been cleared through the real
 *          FP-monitor clear-sanction flow.
 * @param[in]  : EV_IR_KEY_VOLUME_DN after sanction-cleared state setup
 * @return     : STATUS OK, volume-down action forwarded to storage once
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeDownWithSanctionCleared_CallsVolumeChangeDown_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ClearSanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    ExpectVolumeChangeFlow(APP_KEY_DOWN, 10);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_DN, NULL));
}

/**
 * @Test Case Number: 16
 * @brief Positive - Volume-down key in standby is suppressed.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeChange when EV_IR_KEY_VOLUME_DN is received while the
 *          operating mode is STANDBY_MODE.
 * @param[in]  : EV_IR_KEY_VOLUME_DN in standby mode
 * @return     : STATUS OK, volume-down action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeDownInStandbyMode_SuppressesVolumeChange_TestPositive)
{
    OPERATING_MODES mode = STANDBY_MODE;

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetClientdefMock(), CLIENT_GetAudioStepCount(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_DN, NULL));
}

/**
 * @Test Case Number: 17
 * @brief Positive - Volume-down key with sanction applied is suppressed.
 * @details Verify that SYSTEM_KeyHandler returns OK without calling
 *          STORAGE_VolumeChange when the real FP-monitor flow has applied a
 *          sanction and EV_IR_KEY_VOLUME_DN is received in NORMAL_MODE.
 * @param[in]  : EV_IR_KEY_VOLUME_DN with sanction-applied state setup
 * @return     : STATUS OK, volume-down action suppressed
 **/
TEST_F(AppEngineSystemTest,
    SYSTEM_KeyHandler_VolumeDownWithSanctionApplied_SuppressesVolumeChange_TestPositive)
{
    OPERATING_MODES mode = NORMAL_MODE;

    ApplySanctionState();

    EXPECT_CALL(GetCoreMock(), APIGetSTBOperatingMode(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mode), Return(OK)));
    EXPECT_CALL(GetCoreMock(), APIGetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetCoreMock(), APISetVolume(_, _))
        .Times(0);
    EXPECT_CALL(GetClientdefMock(), CLIENT_GetAudioStepCount(_))
        .Times(0);

    EXPECT_EQ(OK, SYSTEM_KeyHandler(EV_IR_KEY_VOLUME_DN, NULL));
}
#endif /* ENABLE_FP_MONITORING */
